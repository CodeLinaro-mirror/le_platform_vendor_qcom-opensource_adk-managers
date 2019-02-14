/*
 * Copyright (c) 2018, The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 *       copyright notice, this list of conditions and the following
 *       disclaimer in the documentation and/or other materials provided
 *       with the distribution.
 *     * Neither the name of The Linux Foundation nor the names of its
 *       contributors may be used to endorse or promote products derived
 *       from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 * IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "device-dsp-loopback.h"
#include <thread>
#include "adk/log.h"
#include "adk/mediaplayer.h"
#include "device-controller.h"

#define PA_QTI_LOOPBACK_SOURCE_PORT_ID 0x4C00
#define PA_QTI_LOOPBACK_SINK_PORT_ID 0x4D00

DSPLoopback::DSPLoopback(
    DeviceController &device_controller)
    : device_controller_(device_controller) {
}

DSPLoopback::~DSPLoopback() {
    TeardownLoopback();
    Deinit();
}

void DSPLoopback::Init() {
    ADK_LOG_INFO("dsp loopback Init called\n");
    if (device_controller_.GetPAContext()) {
        ADK_LOG_INFO("PA context available\n");
        WaitForPAOperationComplete(pa_context_load_module(device_controller_.GetPAContext(), "module-null-source", "source_name=dsp_null_src", dsp_null_src_callback, this));
        WaitForPAOperationComplete(pa_context_load_module(device_controller_.GetPAContext(), "module-null-sink", "sink_name=dsp_null_sink", dsp_null_sink_callback, this));
    } else {
        ADK_LOG_INFO("PA context not available\n");
    }
}

void DSPLoopback::Deinit() {
    ADK_LOG_INFO("dsp loopback DeInit called\n");
    if (dsp_null_sink_id_ != PA_INVALID_INDEX) {
        ADK_LOG_INFO("Null sink module exist\n");
        WaitForPAOperationComplete(pa_context_unload_module(device_controller_.GetPAContext(), dsp_null_sink_id_, pa_null_sink_unload_cb, this));
    }
    if (dsp_null_src_id_ != PA_INVALID_INDEX) {
        ADK_LOG_INFO("Null source module exist\n");
        WaitForPAOperationComplete(pa_context_unload_module(device_controller_.GetPAContext(), dsp_null_src_id_, pa_null_src_unload_cb, this));
    }
}

void DSPLoopback::CreateLoopback(std::string src_name, std::list<std::string> &snk_names) {
    TeardownLoopback();
    ADK_LOG_INFO("Creating DSP loopback\n");
    int status, num_srcs, num_sinks, i, r;
    struct pa_qti_loopback_port_config cfg;
    struct pa_qti_loopback_port_config sink_cfg[MAX_SUPPORTED_SINK];
    std::string loopback_args = "source=" + dsp_src_ + " sink=" + dsp_sink_ + " sink_input_properties=media.role=music";

    if (src_name != "none") {
        ADK_LOG_INFO("Initializing GDBus for loopback usecase\n");
        status = pa_qti_loopback_init(PA_QTI_LOOPBACK_MODULE_ID_PRIMARY);
        if (status < 0) {
            ADK_LOG_INFO("Loopback Library Init failed\n");
            pa_qti_loopback_deinit();
            return;
        }

        num_sinks = snk_names.size();
        ADK_LOG_INFO("size of sinks is %d\n", num_sinks);
        /* Initialize with default port configs */
        loopback_init_port_config(&num_srcs, &src_cfg, &num_sinks, sink_cfg, src_name);

        loopback_handle = pa_qti_loopback_create(num_srcs, &src_cfg, num_sinks, sink_cfg, pa_qti_loopback_event_detection_callback);
        if (loopback_handle == PA_QTI_LOOPBACK_PATCH_HANDLE_NONE) {
            ADK_LOG_INFO("pa_qti_loopback_create failed\n");
            // exit_loopback = true;
        } else {
            ADK_LOG_INFO("pa_qti_loopback_create success\n");
            //currSource = src_name;
            int status;
            struct pa_qti_loopback_port_config cfg;
            status = pa_qti_loopback_get_port_config(&cfg, PA_QTI_LOOPBACK_SOURCE_PORT_ID,
                PA_QTI_LOOPBACK_PORT_ROLE_SOURCE);

            for (i = 0; i < num_sinks; i++) {
                sink_cfg[i].sample_rate = cfg.sample_rate;
                sink_cfg[i].num_channels = cfg.num_channels;
                sink_cfg[i].format = cfg.format;
                sink_cfg[i].bitwidth = cfg.bitwidth;
                status = pa_qti_loopback_set_port_config(&sink_cfg[i]);

                if (!status)
                    ADK_LOG_INFO("pa_qti_loopback_set_port_config success\n");
                else
                    ADK_LOG_INFO("pa_qti_loopback_set_port_config failed\n");
            }

            WaitForPAOperationComplete(pa_context_load_module(device_controller_.GetPAContext(), "module-loopback", loopback_args.c_str(), load_module_cb, this));

            if (mirror_loopback_id_ != PA_INVALID_INDEX) {
                dsp_player_ = device_controller_.AcquirePlayer(src_name);
                if (!dsp_player_) {
                    //media player creation failed
                    ADK_LOG_ERROR("Media player instance creation failed");
                } else {
                    dsp_player_->SetOnStateChangedCb(std::bind(std::mem_fn(&DSPLoopback::OnStateChange), this, std::placeholders::_1));
                    dsp_player_->Play();
                    ADK_LOG_INFO("player created\n");
                }
            }
        }
    }
}

void DSPLoopback::pa_qti_loopback_event_detection_callback(pa_qti_loopback_event_t event,
    struct pa_qti_loopback_event_data event_data) {
    int i = 0;

    printf("Event %d received\n", event);

    if (event != PA_QTI_LOOPBACK_ERROR_EVENT) {
        printf("%s: portname - %s, sample rate - %u, channels - %u, format - %s\n", __func__, event_data.port_name,
            event_data.sample_rate, event_data.channels, event_data.encoding_string);

        for (i = 0; i < NUM_CHANNEL_POSITIONS; i++)
            printf("%s: channel maps position %d - %s\n", __func__, i, event_data.channel_maps[i]);
    }
}

void DSPLoopback::loopback_init_port_config(int *num_srcs,
    struct pa_qti_loopback_port_config *src_cfg,
    int *num_sinks,
    struct pa_qti_loopback_port_config *sink_cfg,
    std::string src_to_set) {
    int i;

    ADK_LOG_INFO("Initializing default configs\n");

    *num_srcs = 1;
    src_cfg->id = PA_QTI_LOOPBACK_SOURCE_PORT_ID;
    src_cfg->role = PA_QTI_LOOPBACK_PORT_ROLE_SOURCE;
    src_cfg->config_mask = PA_QTI_LOOPBACK_PORT_CONFIG_AUTO;
    src_cfg->sample_rate = 48000;
    src_cfg->format = PA_ENCODING_PCM;
    src_cfg->num_channels = 2;
    src_cfg->bitwidth = PA_SAMPLE_S24LE;
    src_cfg->gain = 4.0;
    src_cfg->port_name = (char *)src_to_set.c_str();

    for (i = 0; i < *num_sinks; i++) {
        sink_cfg[i].id = PA_QTI_LOOPBACK_SINK_PORT_ID;
        sink_cfg[i].role = PA_QTI_LOOPBACK_PORT_ROLE_SINK;
        sink_cfg[i].config_mask = (PA_QTI_LOOPBACK_PORT_CONFIG_ALL ^ PA_QTI_LOOPBACK_PORT_CONFIG_GAIN);
        sink_cfg[i].sample_rate = 48000;
        sink_cfg[i].format = PA_ENCODING_PCM;
        sink_cfg[i].num_channels = 2;
        sink_cfg[i].bitwidth = PA_SAMPLE_S24LE;
        sink_cfg[i].gain = 4.0;
        sink_cfg[i].port_name = "lineout";
    }

    ADK_LOG_INFO("Done initializing default configs\n");
}

void DSPLoopback::WaitForPAOperationComplete(pa_operation *o) {
    ADK_LOG_INFO("Inside WaitForPAOperationComplete\n");
    while (pa_operation_get_state(o) == PA_OPERATION_RUNNING)
        pa_threaded_mainloop_wait(device_controller_.GetPAMainloop());

    pa_operation_unref(o);
    return;
}

void DSPLoopback::load_module_cb(pa_context *c, uint32_t idx, void *userdata) {
    DSPLoopback *dc = static_cast<DSPLoopback *>(userdata);
    if (idx == PA_INVALID_INDEX) {
        ADK_LOG_INFO("Loopback Module load Failure %s\n", pa_strerror(pa_context_errno(c)));
        return;
    }
    dc->mirror_loopback_id_ = idx;
    ADK_LOG_INFO("Loopback Module load Successfull with ID %u\n", idx);
    pa_threaded_mainloop_signal(dc->device_controller_.GetPAMainloop(), false);
}

void DSPLoopback::dsp_null_sink_callback(pa_context *c, uint32_t idx, void *userdata) {
    DSPLoopback *dc = static_cast<DSPLoopback *>(userdata);
    if (idx == PA_INVALID_INDEX) {
        ADK_LOG_ERROR("Connection failure: %s\n", pa_strerror(pa_context_errno(c)));
        return;
    }

    dc->dsp_null_sink_id_ = idx;
    ADK_LOG_INFO("module null sink id%u\n", idx);
    pa_threaded_mainloop_signal(dc->device_controller_.GetPAMainloop(), false);
}

void DSPLoopback::dsp_null_src_callback(pa_context *c, uint32_t idx, void *userdata) {
    DSPLoopback *dc = static_cast<DSPLoopback *>(userdata);
    if (idx == PA_INVALID_INDEX) {
        ADK_LOG_ERROR("Connection failure: %s\n", pa_strerror(pa_context_errno(c)));
        return;
    }

    dc->dsp_null_src_id_ = idx;
    ADK_LOG_INFO("module null source id%u\n", idx);
    pa_threaded_mainloop_signal(dc->device_controller_.GetPAMainloop(), false);
}

void DSPLoopback::pa_null_src_unload_cb(pa_context *c, int success, void *userdata) {
    DSPLoopback *dc = static_cast<DSPLoopback *>(userdata);
    if (success) {
        ADK_LOG_INFO("%s Success\n", __func__);
        dc->dsp_null_src_id_ = PA_INVALID_INDEX;
    } else {
        ADK_LOG_INFO("%s Failure\n", __func__);
    }
    pa_threaded_mainloop_signal(dc->device_controller_.GetPAMainloop(), false);
}

void DSPLoopback::pa_null_sink_unload_cb(pa_context *c, int success, void *userdata) {
    DSPLoopback *dc = static_cast<DSPLoopback *>(userdata);
    if (success) {
        ADK_LOG_INFO("%s Success\n", __func__);
        dc->dsp_null_sink_id_ = PA_INVALID_INDEX;
    } else {
        ADK_LOG_INFO("%s Failure\n", __func__);
    }
    pa_threaded_mainloop_signal(dc->device_controller_.GetPAMainloop(), false);
}

void DSPLoopback::pa_mirror_unload_lb(pa_context *c, int success, void *userdata) {
    DSPLoopback *dc = static_cast<DSPLoopback *>(userdata);
    if (success) {
        ADK_LOG_INFO("%s Success\n", __func__);
        dc->mirror_loopback_id_ = PA_INVALID_INDEX;
    } else {
        ADK_LOG_INFO("%s Failure\n", __func__);
    }
    pa_threaded_mainloop_signal(dc->device_controller_.GetPAMainloop(), false);
}

void DSPLoopback::OnStateChange(adk::MediaPlayer::State new_state) {
    ADK_LOG_INFO("On state change\n");
    //pa_operation *o;
    int status;
    if (new_state == adk::MediaPlayer::State::Paused) {
        ADK_LOG_INFO("Play to Pause\n");
        status = pa_qti_loopback_get_port_config(&src_cfg, PA_QTI_LOOPBACK_SOURCE_PORT_ID,
            PA_QTI_LOOPBACK_PORT_ROLE_SOURCE);
        if (!status)
            ADK_LOG_INFO("pa_qti_loopback_get_port_config success\n");
        else
            ADK_LOG_INFO("pa_qti_loopback_get_port_config failed\n");

        volume_level = src_cfg.gain * 4;

        src_cfg.gain = 0.0;
        src_cfg.config_mask = PA_QTI_LOOPBACK_PORT_CONFIG_GAIN;
        status = pa_qti_loopback_set_port_config(&src_cfg);
        if (!status)
            ADK_LOG_INFO("pa_qti_loopback_set_port_config success\n");
        else
            ADK_LOG_INFO("pa_qti_loopback_set_port_config failed\n");

        if (dsp_player_)
            dsp_player_->Pause();
    } else if (new_state == adk::MediaPlayer::State::Playing) {
        ADK_LOG_INFO("Pause to play\n");
        status = pa_qti_loopback_get_port_config(&src_cfg, PA_QTI_LOOPBACK_SOURCE_PORT_ID,
            PA_QTI_LOOPBACK_PORT_ROLE_SOURCE);
        if (!status)
            ADK_LOG_INFO("pa_qti_loopback_get_port_config success\n");
        else
            ADK_LOG_INFO("pa_qti_loopback_get_port_config failed\n");

        src_cfg.gain = volume_level;
        src_cfg.config_mask = PA_QTI_LOOPBACK_PORT_CONFIG_GAIN;
        status = pa_qti_loopback_set_port_config(&src_cfg);
        if (!status)
            ADK_LOG_INFO("pa_qti_loopback_set_port_config success\n");
        else
            ADK_LOG_INFO("pa_qti_loopback_set_port_config failed\n");

        if (dsp_player_)
            dsp_player_->Pause();
    }
}

void DSPLoopback::sink_input_info_cb(pa_context *c, const pa_sink_input_info *i, int eol, void *userdata) {
    DSPLoopback *dc = static_cast<DSPLoopback *>(userdata);
    int status;
    struct pa_qti_loopback_port_config sink_cfg[MAX_SUPPORTED_SINK];
    if (eol)
        return;

    ADK_LOG_DEBUG("callback for sink input info\n");
    ADK_LOG_DEBUG("mute status is %d\n", i->mute);
    ADK_LOG_DEBUG("corked status is %d", i->corked);

    dc->volume_level = (double)pa_cvolume_avg(&(i->volume)) / (double)PA_VOLUME_NORM;
    ADK_LOG_INFO("index of sink input is : %u and dummy loopback id is %u\n", i->owner_module, dc->mirror_loopback_id_);
    if (i->owner_module == dc->mirror_loopback_id_) {
        ADK_LOG_DEBUG("same index");
        if (i->corked) {
            ADK_LOG_INFO("To cork\n");
            status = pa_qti_loopback_get_port_config(&dc->src_cfg, PA_QTI_LOOPBACK_SOURCE_PORT_ID, PA_QTI_LOOPBACK_PORT_ROLE_SOURCE);
            if (!status)
                ADK_LOG_INFO("pa_qti_loopback_get_port_config success\n");
            else
                ADK_LOG_INFO("pa_qti_loopback_get_port_config failed\n");

            dc->volume_level = dc->src_cfg.gain * 4;
            dc->src_cfg.gain = 0.0;
            dc->src_cfg.config_mask = PA_QTI_LOOPBACK_PORT_CONFIG_GAIN;
            status = pa_qti_loopback_set_port_config(&dc->src_cfg);
            if (!status)
                ADK_LOG_INFO("pa_qti_loopback_set_port_config success\n");
            else
                ADK_LOG_INFO("pa_qti_loopback_set_port_config failed\n");
        } else if (i->mute) {
            ADK_LOG_INFO("To mute\n");
            status = pa_qti_loopback_get_port_config(&dc->src_cfg, PA_QTI_LOOPBACK_SOURCE_PORT_ID, PA_QTI_LOOPBACK_PORT_ROLE_SOURCE);
            if (!status)
                ADK_LOG_INFO("pa_qti_loopback_get_port_config success\n");
            else
                ADK_LOG_INFO("pa_qti_loopback_get_port_config failed\n");

            dc->volume_level = dc->src_cfg.gain * 4;
            dc->src_cfg.gain = 0.0;
            dc->src_cfg.config_mask = PA_QTI_LOOPBACK_PORT_CONFIG_GAIN;
            status = pa_qti_loopback_set_port_config(&dc->src_cfg);
            if (!status)
                ADK_LOG_INFO("pa_qti_loopback_set_port_config success\n");
            else
                ADK_LOG_INFO("pa_qti_loopback_set_port_config failed\n");

        } else if (!(i->mute) || !(i->corked)) {
            //chnage volume
            ADK_LOG_INFO("Pause to play\n");
            status = pa_qti_loopback_get_port_config(&dc->src_cfg, PA_QTI_LOOPBACK_SOURCE_PORT_ID, PA_QTI_LOOPBACK_PORT_ROLE_SOURCE);
            if (!status)
                ADK_LOG_INFO("pa_qti_loopback_get_port_config success\n");
            else
                ADK_LOG_INFO("pa_qti_loopback_get_port_config failed\n");

            dc->src_cfg.gain = dc->volume_level * 4;
            dc->src_cfg.config_mask = PA_QTI_LOOPBACK_PORT_CONFIG_GAIN;
            status = pa_qti_loopback_set_port_config(&dc->src_cfg);
            if (!status)
                ADK_LOG_INFO("pa_qti_loopback_set_port_config success\n");
            else
                ADK_LOG_INFO("pa_qti_loopback_set_port_config failed\n");
        }
    }
}

void DSPLoopback::TeardownLoopback() {
    ADK_LOG_INFO("Tearing down loopback\n");
    ADK_LOG_INFO("Main thread loop exit\n");
    // destroy silence stream
    // set port config is failing for cork and mute

    if (loopback_handle != PA_QTI_LOOPBACK_PATCH_HANDLE_NONE) {
        if (pa_qti_loopback_stop(loopback_handle) < 0) {
            ADK_LOG_INFO("pa_qti_loopback_stop failed\n");
        } else {
            loopback_handle = PA_QTI_LOOPBACK_PATCH_HANDLE_NONE;
        }
        device_controller_.ReleasePlayer(std::move(dsp_player_));
    }
    if (mirror_loopback_id_ != PA_INVALID_INDEX) {
        ADK_LOG_INFO("loopback module exist");
        WaitForPAOperationComplete(pa_context_unload_module(device_controller_.GetPAContext(), mirror_loopback_id_, pa_mirror_unload_lb, this));
    }
}
