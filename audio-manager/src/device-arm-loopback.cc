/*
 * Copyright (c) 2018-2020, The Linux Foundation. All rights reserved.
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

#include "device-arm-loopback.h"
#include <thread>
#include "adk/log.h"
#include "device-controller.h"

#define LOGTAG "DEVICE_ARM_LOOPBACK "

ARMLoopback::ARMLoopback(
    adk::audiomanager::IAudioManager &audio_manager,
    DeviceController &device_controller)
    : audio_manager_(audio_manager), device_controller_(device_controller) {
}

ARMLoopback::~ARMLoopback() {
    TeardownLoopback();
    sd_bus_unref(bus_);

    if (sys_bus_mtx_)
        sys_bus_mtx_ = NULL;

#ifdef CONFIG_LSS_RESTART
    sd_bus_unref(lss_restart_sys_bus_);

    if (lss_restart_sys_bus_mtx_)
        lss_restart_sys_bus_mtx_ = NULL;
#endif
}

void ARMLoopback::Init() {
    bool enabled = device_controller_.IsLiveSourceServiceConfigured();
    adk::audiomanager::DBusConnectionType type = (enabled) ?
            adk::audiomanager::DBusConnectionType::SESSION_BUS :
            adk::audiomanager::DBusConnectionType::SYSTEM_BUS;

    ADK_LOG_INFO(LOGTAG "%s using %s bus\n", __func__, (enabled) ? "user" : "system");
    bus_ = static_cast<sd_bus *>(audio_manager_.GetDBusConnection(type));

    if (type == adk::audiomanager::DBusConnectionType::SYSTEM_BUS) {
        sys_bus_mtx_ = static_cast<std::mutex *>(audio_manager_.GetDBusProcessThreadMutex(adk::audiomanager::DBusConnectionType::SYSTEM_BUS));
    }

#ifdef CONFIG_LSS_RESTART
    if (enabled) {
        ADK_LOG_INFO(LOGTAG "%s lss enabled, using system bus\n", __func__);
        lss_restart_sys_bus_ = static_cast<sd_bus *>(audio_manager_.GetDBusConnection(adk::audiomanager::DBusConnectionType::SYSTEM_BUS));
        lss_restart_sys_bus_mtx_ = static_cast<std::mutex *>(audio_manager_.GetDBusProcessThreadMutex(adk::audiomanager::DBusConnectionType::SYSTEM_BUS));
    }
#endif
}

#ifdef CONFIG_LSS_RESTART
/* Assumption :: all required checks for initiating this restart are taken care by caller */
int ARMLoopback::RestartLss(std::string src_name, std::string command_type) {
    int r = -1;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;

    if (command_type == "RestartUnit") {
        ADK_LOG_INFO("%s calling RestartUnit for %s source\n", __func__, src_name.c_str());
        std::lock_guard<std::mutex> sys_bus_lock(*lss_restart_sys_bus_mtx_);
        r = sd_bus_call_method(lss_restart_sys_bus_,
                "org.freedesktop.systemd1",
                "/org/freedesktop/systemd1",
                "org.freedesktop.systemd1.Manager",
                "RestartUnit",
                &error,
                &m,
                "ss",
                "livesource-service.service",
                "replace");
        if (r < 0) {
             ADK_LOG_ERROR("%s RestartUnit for %s source failed with error= %s r=%s\n",
                     __func__, src_name.c_str(), error.message, strerror(-r));
        } else {
            ADK_LOG_INFO("%s RestartUnit for %s source is successful\n", __func__, src_name.c_str());
        }
    } else if (command_type == "StopUnit") {
        ADK_LOG_INFO("%s calling StopUnit for %s source\n", __func__, src_name.c_str());
        std::lock_guard<std::mutex> sys_bus_lock(*lss_restart_sys_bus_mtx_);
        r = sd_bus_call_method(lss_restart_sys_bus_,
                "org.freedesktop.systemd1",
                "/org/freedesktop/systemd1",
                "org.freedesktop.systemd1.Manager",
                "StopUnit",
                &error,
                &m,
                "ss",
                "livesource-service.service",
                "replace");
        if (r < 0) {
             ADK_LOG_ERROR("%s StopUnit for %s source failed with error= %s r=%s\n",
                     __func__, src_name.c_str(), error.message, strerror(-r));
        } else {
            ADK_LOG_INFO("%s StopUnit for %s source is successful\n", __func__, src_name.c_str());
        }
    } else {
        ADK_LOG_WARNING("%s Unknown command type %s received\n", __func__, command_type.c_str());
    }
    sd_bus_error_free(&error);
    if (m != NULL)
        sd_bus_message_unref(m);
    return r;
}
#endif

/*NOTE: While calling this API need to take mainloop lock and release it later*/
void ARMLoopback::CreateLoopback(std::string src_name, std::list<std::string> &snk_names) {
    int r = 0;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;

    if (src_name.compare("none") == 0)
        return;

    if (device_controller_.IsLiveSourceServiceConfigured()) {
        if ((src_name == kLineIn) || (src_name == kHdmiIn) || (src_name == kSpdifIn)) {
#ifdef CONFIG_LSS_RESTART
            RestartLss(src_name, "RestartUnit");
#else

            r = sd_bus_call_method(bus_,
                    "com.qualcomm.qti.adk.livesourceservice",
                    "/com/qualcomm/qti/adk/livesourceservice",
                    "com.qualcomm.qti.adk.livesourceservice",
                    "SetCurrentSource",
                    &error,
                    &m,
                    "s",
                    src_name.c_str());
            if (r < 0) {
                ADK_LOG_INFO(LOGTAG "Failed to start %s via livesource service - %s - %s\n",
                        src_name.c_str(), error.message, strerror(-r));
            } else {
               ADK_LOG_INFO(LOGTAG "Started %s via livesource service\n", src_name.c_str());
            }
            sd_bus_error_free(&error);
            if (m != NULL)
                sd_bus_message_unref(m);
#endif
            return;
        }
    }

    // Set the Source Device port to selected src incase of linein/hdmi/spdif
    // if the source is BT, it has to be setup upon availability of the bt source device

    /*if (src_name == "linein") {
        // Set the qahw source device active port to the selected port
        // TODO: need to wait for set port cb
        // Create a Loopback module from Selected Source to the default sink
        std::string modarg = "source=regular-linein sink_input_properties=media.role=music";
        if (audio_manager_.IsTimestampModeEnabled()) {
            modarg += " adjust_time=0";
        }
        pa_operation_unref(pa_context_load_module(device_controller_.GetPAContext(), "module-loopback", modarg.c_str(), load_module_cb, this));
    } else*/
    if (src_name == "bluetooth") {
        // Get the Bluetooth Source Device and create a loopback
        std::string pa_bt_dev_name = device_controller_.GetBluetoothSourceDevice();
        if (!pa_bt_dev_name.empty()) {
            std::string modarg = "source=" + pa_bt_dev_name + " source_dont_move=true sink_input_properties=media.role=music latency_msec=375";
            if (audio_manager_.IsTimestampModeEnabled()) {
                modarg += " adjust_time=0";
            }
            pa_operation_unref(pa_context_load_module(device_controller_.GetPAContext(), "module-loopback", modarg.c_str(), load_module_cb, this));
            //Post the delay update event
            std::shared_ptr<adk::audiomanager::EventMsg> msg(new adk::audiomanager::EventMsg());
            msg->data.bt_delay_update.delay = 200;
            audio_manager_.PostEvent(adk::audiomanager::IAudioManager::Event::UpdateDelayToRemoteSource, msg);
        }
    } else if (src_name == "hdmi-in") {
        std::lock_guard<std::mutex> sys_bus_lock(*sys_bus_mtx_);
        r = sd_bus_call_method(bus_,
            "org.freedesktop.systemd1",
            "/org/freedesktop/systemd1",
            "org.freedesktop.systemd1.Manager",
            "StartUnit",
            &error,
            &m,
            "ss",
            "hdmi-player.service",
            "replace");
        if (r < 0) {
            ADK_LOG_INFO("Failed to issue start unit method call for hdmi with error= %s r=%s\n", error.message, strerror(-r));
        }
    } else if (src_name == "spdif-in") {
        std::lock_guard<std::mutex> sys_bus_lock(*sys_bus_mtx_);
        r = sd_bus_call_method(bus_,
            "org.freedesktop.systemd1",
            "/org/freedesktop/systemd1",
            "org.freedesktop.systemd1.Manager",
            "StartUnit",
            &error,
            &m,
            "ss",
            "spdif-player.service",
            "replace");
        if (r < 0) {
            ADK_LOG_INFO("Failed to issue start unit method call for spdif with error= %s r=%s\n", error.message, strerror(-r));
        }
    } else if (src_name == "linein") {
        std::lock_guard<std::mutex> sys_bus_lock(*sys_bus_mtx_);
        r = sd_bus_call_method(bus_,
            "org.freedesktop.systemd1",
            "/org/freedesktop/systemd1",
            "org.freedesktop.systemd1.Manager",
            "StartUnit",
            &error,
            &m,
            "ss",
            "linein-player.service",
            "replace");
        if (r < 0) {
            ADK_LOG_INFO("Failed to issue start unit method call for linein with error= %s r=%s\n", error.message, strerror(-r));
        }
    }
    if ((loopback_id_ != PA_INVALID_INDEX) || (r == 1)) {
        player_arm_ = device_controller_.AcquirePlayer(src_name);
        if (!player_arm_) {
            //media player creation failed
            ADK_LOG_ERROR("Media player instance creation failed");
        } else {
            player_arm_->SetOnStateChangedCb(std::bind(std::mem_fn(&ARMLoopback::OnStateChange), this, std::placeholders::_1));
            player_arm_->Play();
            ADK_LOG_INFO("player created\n");
        }
    }
    sd_bus_error_free(&error);
    if (m != NULL)
        sd_bus_message_unref(m);
}

/*NOTE: While calling this API need to take mainloop lock and release it later*/
void ARMLoopback::TeardownLoopback() {
    int r = 0;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;

    if (device_controller_.IsLiveSourceServiceConfigured()) {
        std::string src_name = device_controller_.GetSelectedSource();
        if ((src_name == kLineIn) || (src_name == kHdmiIn) || (src_name == kSpdifIn)) {
#ifdef CONFIG_LSS_RESTART
            RestartLss(src_name, "StopUnit");
#else
            r = sd_bus_call_method(bus_,
                    "com.qualcomm.qti.adk.livesourceservice",
                    "/com/qualcomm/qti/adk/livesourceservice",
                    "com.qualcomm.qti.adk.livesourceservice",
                    "SetCurrentSource",
                    &error,
                    &m,
                    "s",
                    "none");
            if (r < 0) {
                ADK_LOG_INFO(LOGTAG "Failed to stop %s playback via livesource service -"
                    "%s - %s\n", src_name.c_str(), error.message, strerror(-r));
            } else {
               ADK_LOG_INFO(LOGTAG "Stopped %s playback via livesource service\n",
                   src_name.c_str());
            }
            sd_bus_error_free(&error);
            if (m != NULL)
                sd_bus_message_unref(m);
#endif
            return;
        }
    }

    if (loopback_id_ != PA_INVALID_INDEX) {
        // There is a existing ARM loopback which first needs to the removed
        ADK_LOG_INFO("unloading module %u\n", loopback_id_);
        pa_context *context = device_controller_.GetPAContext();
        if (context)
            pa_operation_unref(pa_context_unload_module(device_controller_.GetPAContext(), loopback_id_, simple_cb, NULL));
        loopback_id_ = PA_INVALID_INDEX;
    }
    std::string src = device_controller_.GetSelectedSource();
    if (src == "hdmi-in") {
        std::lock_guard<std::mutex> sys_bus_lock(*sys_bus_mtx_);
        r = sd_bus_call_method(bus_,
            "org.freedesktop.systemd1",
            "/org/freedesktop/systemd1",
            "org.freedesktop.systemd1.Manager",
            "StopUnit",
            &error,
            &m,
            "ss",
            "hdmi-player.service",
            "replace");
        if (r < 0) {
            ADK_LOG_INFO("Failed to issue stop unit method call with error= %s r=%s\n", error.message, strerror(-r));
        }
    } else if (src == "spdif-in") {
        std::lock_guard<std::mutex> sys_bus_lock(*sys_bus_mtx_);
        r = sd_bus_call_method(bus_,
            "org.freedesktop.systemd1",
            "/org/freedesktop/systemd1",
            "org.freedesktop.systemd1.Manager",
            "StopUnit",
            &error,
            &m,
            "ss",
            "spdif-player.service",
            "replace");
        if (r < 0) {
            ADK_LOG_INFO("Failed to issue stop unit method call with error= %s r=%s\n", error.message, strerror(-r));
        }
    } else if (src == "linein") {
        std::lock_guard<std::mutex> sys_bus_lock(*sys_bus_mtx_);
        r = sd_bus_call_method(bus_,
            "org.freedesktop.systemd1",
            "/org/freedesktop/systemd1",
            "org.freedesktop.systemd1.Manager",
            "StopUnit",
            &error,
            &m,
            "ss",
            "linein-player.service",
            "replace");
        if (r < 0) {
            ADK_LOG_INFO("Failed to issue stop unit method call with error= %s r=%s\n", error.message, strerror(-r));
        }
    }
    if (player_arm_) {
        player_arm_->Stop();
        device_controller_.ReleasePlayer(std::move(player_arm_));
    }
    sd_bus_error_free(&error);
    if (m != NULL)
        sd_bus_message_unref(m);
}

void ARMLoopback::OnStateChange(adk::MediaPlayer::State new_state) {
    ADK_LOG_INFO("On state change\n");
    pa_threaded_mainloop_lock(device_controller_.GetPAMainloop());
    if (new_state == adk::MediaPlayer::State::Paused) {
        ADK_LOG_INFO("Play to Pause\n");
        pa_operation_unref(pa_context_set_sink_input_mute(device_controller_.GetPAContext(), sink_input_index_, 1, simple_cb, NULL));
        if (player_arm_) {
            player_arm_->Pause();
        }
    } else if (new_state == adk::MediaPlayer::State::Playing) {
        ADK_LOG_INFO("Pause to play\n");
        pa_operation_unref(pa_context_set_sink_input_mute(device_controller_.GetPAContext(), sink_input_index_, 0, simple_cb, NULL));
        if (player_arm_) {
            player_arm_->Pause();
        }
    }
    pa_threaded_mainloop_unlock(device_controller_.GetPAMainloop());
}

void ARMLoopback::sink_input_info_cb(pa_context *c, const pa_sink_input_info *i, int eol, void *userdata) {
    ARMLoopback *alb = static_cast<ARMLoopback *>(userdata);
    if (eol)
        return;

    ADK_LOG_INFO("index is %d and owner module is %d and loopback_id is %d", i->index, i->owner_module, alb->loopback_id_);
    alb->sink_input_index_ = i->index;
    if (alb->loopback_id_ == i->owner_module) {
        if (i->mute && (alb->player_arm_)) {
            ADK_LOG_INFO("Mute called on the sink input\n");
            alb->player_arm_->Pause();
        } else if (!(i->mute) && (alb->player_arm_)) {
            ADK_LOG_INFO("Unmute called on the sink input\n");
            alb->player_arm_->Play();
        }
    } else {
        const char *name = pa_proplist_gets(i->proplist, "application.name");
        if (name && strcmp(name, "loop_back_app") == 0) {
            if (i->mute && (alb->player_arm_)) {
                ADK_LOG_INFO("Mute called on the sink input for loopback_app\n");
                alb->player_arm_->Pause();
            } else if (!(i->mute) && (alb->player_arm_)) {
                ADK_LOG_INFO("Unmute called on the sink input for loopback_app\n");
                alb->player_arm_->Play();
            }
        }
    }
}

void ARMLoopback::ModuleRemoved(uint32_t id) {
    ADK_LOG_INFO("%s", __func__);
    if (id == loopback_id_) {
        loopback_id_ = PA_INVALID_INDEX;
    }
}

void ARMLoopback::load_module_cb(pa_context *c, uint32_t idx, void *userdata) {
    ARMLoopback *alb = static_cast<ARMLoopback *>(userdata);
    if (idx == PA_INVALID_INDEX) {
        ADK_LOG_INFO("Loopback Module load Failure %s\n", pa_strerror(pa_context_errno(c)));
        if (alb->player_arm_) {
            alb->player_arm_->Stop();
            alb->device_controller_.ReleasePlayer(std::move(alb->player_arm_));
            return;
        }
    }
    alb->loopback_id_ = idx;
    ADK_LOG_INFO("Loopback Module load Successfull with ID %u\n", idx);
}

void ARMLoopback::simple_cb(pa_context *c, int success, void *userdata) {
    if (success) {
        ADK_LOG_INFO("%s Success\n", __func__);
    } else {
        ADK_LOG_INFO("%s Failure\n", __func__);
    }
}
