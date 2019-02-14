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

/*************************************************************
 *  @file    device-dsp-loopback.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef AUDIOMANAGER_SRC_DEVICE_DSPLOOPBACK_H_
#define AUDIOMANAGER_SRC_DEVICE_DSPLOOPBACK_H_

extern "C" {
#include "mm-audio/pa_qti_loopback/pa_qti_loopback.h"
}

#include <pulse/pulseaudio.h>
#include <list>
#include <string>
#include "adk/mediaplayer.h"

#define MAX_SUPPORTED_SOURCE 3
#define MAX_SUPPORTED_SINK 1

class DeviceController;

class DSPLoopback {
 public:
    DSPLoopback(DeviceController &device_controller);
    ~DSPLoopback();
    void Init();
    void Deinit();
    void CreateLoopback(std::string src_name, std::list<std::string> &snk_names);
    void TeardownLoopback();
    static void sink_input_info_cb(pa_context *c, const pa_sink_input_info *i, int eol, void *userdata);

 private:
    DeviceController &device_controller_;
    struct pa_qti_loopback_port_config src_cfg;
    pa_qti_loopback_handle_t loopback_handle = PA_QTI_LOOPBACK_PATCH_HANDLE_NONE;
    std::unique_ptr<adk::MediaPlayer> dsp_player_;
    uint32_t dsp_null_sink_id_ = PA_INVALID_INDEX;
    uint32_t dsp_null_src_id_ = PA_INVALID_INDEX;
    double volume_level;
    uint32_t mirror_loopback_id_ = PA_INVALID_INDEX;
    std::string dsp_src_ = "dsp_null_src";
    std::string dsp_sink_ = "dsp_null_sink";

    void WaitForPAOperationComplete(pa_operation *o);
    void loopback_init_port_config(int *num_srcs, struct pa_qti_loopback_port_config *src_cfg, int *num_sinks, struct pa_qti_loopback_port_config *sink_cfg, std::string src_to_set);
    static void playback_callback(pa_stream *s, size_t length, void *userdata);
    void OnStateChange(adk::MediaPlayer::State new_state);
    static void dsp_null_sink_callback(pa_context *c, uint32_t idx, void *userdata);
    static void dsp_null_src_callback(pa_context *c, uint32_t idx, void *userdata);
    static void pa_null_src_unload_cb(pa_context *c, int success, void *userdata);
    static void pa_null_sink_unload_cb(pa_context *c, int success, void *userdata);
    static void pa_mirror_unload_lb(pa_context *c, int success, void *userdata);
    static void pa_qti_loopback_event_detection_callback(pa_qti_loopback_event_t event, struct pa_qti_loopback_event_data event_data);
    static void load_module_cb(pa_context *c, uint32_t idx, void *userdata);
};

#endif  //AUDIOMANAGER_SRC_DEVICE_DSPLOOPBACK_H_
