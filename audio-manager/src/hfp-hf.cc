/*
 * Copyright (c) 2020, The Linux Foundation. All rights reserved.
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

#include "hfp-hf.h"
#include "adk/log.h"
#include "device-bluetooth-handler.h"


#define LOGTAG "HFP_HF "

static constexpr const char kUuidHfpHf[] = "0000111e-0000-1000-8000-00805f9b34fb";
static constexpr const char kHfpHfProfilePath[] = "/Profiles/HFP/HF";

HfpHf::HfpHf(adk::audiomanager::IAudioManager &audio_manager,
    std::pair<sd_bus *, std::mutex *> sys_bus)
    : audio_manager_(audio_manager),
      sys_bus_(sys_bus.first),
      sys_bus_mtx_(sys_bus.second),
      sdbusSlot_(nullptr) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
}

HfpHf::~HfpHf() {
    ADK_LOG_DEBUG("%s", __func__);
    if (sys_bus_mtx_) {
      sys_bus_mtx_ = NULL;
    }
    sd_bus_slot_unref(sdbusSlot_);
    sdbusSlot_ = nullptr;
}

void HfpHf::SetAsyncSystemd(bool status) {
    ADK_LOG_DEBUG(LOGTAG "%s %d", __func__, status);
    sd_async_ = status;
}

void HfpHf::RegisterProfile() {
    ADK_LOG_DEBUG(LOGTAG "%s ", __func__);
    int r = 0;
    sd_bus_message *msg = NULL;
    sd_bus_error error = SD_BUS_ERROR_NULL;

    if (!sys_bus_) {
        ADK_LOG_ERROR(LOGTAG "System bus not available");
        return;
    }

    // The hfp_vtable object, implements the org.bluez.Profile1 interface
    static const sd_bus_vtable hfp_vtable[]= {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("Release", NULL, NULL, &HfpHf::sd_release, 0),
    SD_BUS_METHOD("NewConnection", "oha{sv}", NULL, &HfpHf::sd_newConnection, 0),
    SD_BUS_METHOD("RequestDisconnection", "o", NULL, &HfpHf::sd_requestDisconnection, 0),
    SD_BUS_VTABLE_END};
    do {
        r = sd_bus_add_object_vtable(sys_bus_, &sdbusSlot_,
            kHfpHfProfilePath, BLUEZ_PROFILE1_INTF, hfp_vtable, this);

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to create vtable object");
        } else {
            r = sd_bus_message_new_method_call(sys_bus_, &msg, BLUEZ_SERVICE,
                BLUEZ_SERVICE_PATH, BLUEZ_PROFILEMANAGER1_INTF,
                "RegisterProfile");
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG
                    "Failed to create method call message object for RegisterProfile");
                break;
            }

            r = sd_bus_message_append_basic(msg, 'o', kHfpHfProfilePath);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to append HfpHf profile object path");
                break;
            }

            r = sd_bus_message_append_basic(msg, 's', kUuidHfpHf);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to append HfpHf profile UUID");
                break;
            }

            /* Also sending name of profile as a string variant.
            This is not strictly needed for HFP HF profile, however
            helps with exercising the ProfileManager1 interface.
            */
            r = sd_bus_message_append(msg, "a{sv}", 1,
                                     "Name", "s", "Hands Free Profile - Hands Free");
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to append profile properties\n");
                break;
            }

            if (sd_async_) {
                r = sd_bus_call_async(sys_bus_, NULL, msg,
                    sd_profilemgrHandlerCb, NULL, 0);
            } else {
                r = sd_bus_call(sys_bus_, msg, 0, &error, NULL);
            }
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG
                    "Failed to issue RegisterProfile method call: %s\n",
                    error.message);
                break;
            }
        }
    } while(0);

    if (r < 0) {
        if (sdbusSlot_) {
            sd_bus_slot_unref(sdbusSlot_);
            sdbusSlot_ = NULL;
        }
    } else {
        auto mic_mute_event_handler = std::bind(
            std::mem_fn(&HfpHf::HandleCallVolumeMicMuteEvent), this, std::placeholders::_1);
        mic_mute_event_key_ = audio_manager_.RegisterEvent(
            adk::audiomanager::IAudioManager::Event::UpdateHfpMicMutedStatus, mic_mute_event_handler);
        auto speaker_volume_event_handler = std::bind(
            std::mem_fn(&HfpHf::HandleCallVolumeSpeakerVolumeEvent), this, std::placeholders::_1);
        speaker_vol_event_key_ = audio_manager_.RegisterEvent(
            adk::audiomanager::IAudioManager::Event::UpdateHfpSpeakerVolume, speaker_volume_event_handler);
    }

    if (NULL != msg)
        sd_bus_message_unref(msg);
    sd_bus_error_free(&error);
}


void HfpHf::HandleCallVolumeMicMuteEvent(std::shared_ptr<adk::audiomanager::EventMsg> msg) {
    bool muted = msg->data.update_bt_hfp_mic_muted_status.muted;
    ADK_LOG_DEBUG(LOGTAG "%s, muted: %d", __func__, muted ? 1:0);
    // Commented out for now as Volume changes in btsco_out seem to affect speaker volume rather than Mic
    // std::string command = "hfp_volume=" + std::to_string(vol);
    // SetParamPABtHfpDevice(command.c_str(), "/org/pulseaudio/ext/qahw/port/btsco_out");
}

void HfpHf::HandleCallVolumeSpeakerVolumeEvent(std::shared_ptr<adk::audiomanager::EventMsg> msg){
    uint8_t vol = msg->data.update_bt_hfp_speaker_volume.volume;
    ADK_LOG_DEBUG(LOGTAG "%s, volume: %d", __func__, vol);
    std::string command = "hfp_volume=" + std::to_string(vol);
    SetParamPABtHfpDevice(command.c_str(), "/org/pulseaudio/ext/qahw/port/btsco_in");

    AdkMessage send_message;
    auto volume_change_message = send_message.mutable_audio_volume_updated();
    volume_change_message->set_volume(vol);
    audio_manager_.SendMessageSignal(send_message);
}

void HfpHf::UnregisterProfile() {
    ADK_LOG_DEBUG(LOGTAG "%s ", __func__);

    audio_manager_.UnRegisterEvent(mic_mute_event_key_);
    audio_manager_.UnRegisterEvent(speaker_vol_event_key_);

    sd_bus_message *msg = NULL;
    sd_bus_error error = SD_BUS_ERROR_NULL;

    if (!sys_bus_) {
        ADK_LOG_ERROR(LOGTAG "System bus not available");
        return;
    }
    do {
        if (sdbusSlot_) {
            sd_bus_slot_unref(sdbusSlot_);
            sdbusSlot_ = NULL;
        }
        int r = sd_bus_message_new_method_call(sys_bus_, &msg, BLUEZ_SERVICE,
            BLUEZ_SERVICE_PATH, BLUEZ_PROFILEMANAGER1_INTF, "UnregisterProfile");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to create method call message.");
            break;
        }

        r = sd_bus_message_append_basic(msg, 'o', kHfpHfProfilePath);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to append HfpHf profile object path.");
            break;
        }

        if (sd_async_) {
            r = sd_bus_call_async(sys_bus_, NULL, msg,
                sd_profilemgrHandlerCb, NULL, 0);
        } else {
            r = sd_bus_call(sys_bus_, msg, 0, &error, NULL);
        }

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to issue UnRegisterProfile method call: %s\n",
                error.message);
            break;
        }
    } while(0);

    if (NULL != msg)
        sd_bus_message_unref(msg);
    sd_bus_error_free(&error);
}

int HfpHf::CreatePABtHfpDevice(const char *encoding, uint32_t rate,
                                const char *format, const char *map, const char *path){
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    int r;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;
    sd_bus *pa_add_bus;

    pa_add_bus =  static_cast<sd_bus *>(audio_manager_.GetDBusConnection(adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));
    if (!pa_add_bus) {
         ADK_LOG_ERROR(LOGTAG " PA Address Bus connection is not available\n");
         return -1;
    }
    std::mutex* pa_addr_mutex = static_cast<std::mutex*>(audio_manager_.GetDBusProcessThreadMutex(adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));
    do {
        r = sd_bus_message_new_method_call(pa_add_bus, &m,
            "org.pulseaudio.Server",
            path,
            "org.PulseAudio.Ext.Qahw.Module",
            "StartStream");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to create method call message object for StartStream "
                "error %d - %s\n",
                r, strerror(-r));
            break;
        }
        r = sd_bus_message_append(m, "(suss)", encoding, rate, format, map);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "%s failed to append args to StartStream call, error %d - %s\n",
                __func__, r, strerror(-r));
            break;
        }
        std::lock_guard<std::mutex> bus_lock(*pa_addr_mutex);
        r = sd_bus_call(pa_add_bus, m, 0, &error, NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "%s sd_bus_call_method failed error %d - %s:%s\n",
                __func__, r, strerror(-r), error.message);
            break;
        }
    } while (0);
    if (NULL != m)
        sd_bus_message_unref(m);
    sd_bus_error_free(&error);

    return r;
}

int HfpHf::SetParamPABtHfpDevice(const char *param, const char *path)
{
    ADK_LOG_DEBUG(LOGTAG "%s %s %s", __func__, param, path);
    int r;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;
    sd_bus *pa_add_bus;

    pa_add_bus =  static_cast<sd_bus *>(audio_manager_.GetDBusConnection(adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));
    if (!pa_add_bus) {
         ADK_LOG_ERROR(LOGTAG " PA Address Bus connection is not available\n");
         return -1;
    }
    std::mutex* pa_addr_mutex = static_cast<std::mutex*>(audio_manager_.GetDBusProcessThreadMutex(adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));
    do {
        r = sd_bus_message_new_method_call(pa_add_bus, &m,
            "org.pulseaudio.Server",
            path,
            "org.PulseAudio.Ext.Qahw.Module",
            "SetParam");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to create method call message object for SetParam "
                "error %d - %s\n",
                r, strerror(-r));
            break;
        }
        r = sd_bus_message_append(m, "s", param);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "%s failed to append args to SetParam call, error %d - %s\n",
                __func__, r, strerror(-r));
            break;
        }
        std::lock_guard<std::mutex> bus_lock(*pa_addr_mutex);
        r = sd_bus_call(pa_add_bus, m, 0, &error, NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "%s sd_bus_call_method failed error %d - %s:%s\n",
                __func__, r, strerror(-r), error.message);
            break;
        }
    } while (0);
    if (NULL != m)
        sd_bus_message_unref(m);
    sd_bus_error_free(&error);

    return r;
}

int HfpHf::RemovePABtHfpDevice(const char *path) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    int r;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;
    sd_bus *pa_add_bus;

    pa_add_bus =  static_cast<sd_bus *>(audio_manager_.GetDBusConnection(adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));
    if (!pa_add_bus) {
         ADK_LOG_ERROR(LOGTAG " PA Address Bus connection is not available\n");
         return -1;
    }

    std::mutex* pa_addr_mutex = static_cast<std::mutex*>(audio_manager_.GetDBusProcessThreadMutex(adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));
    do {
        std::lock_guard<std::mutex> bus_lock(*pa_addr_mutex);
        r = sd_bus_call_method(pa_add_bus, NULL,
            path,
            "org.PulseAudio.Ext.Qahw.Module", "StopStream", &error, &m,
            NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                " %s sd_bus_call_method failed error %d - %s:%s\n",
                __func__, r, strerror(-r), error.message);
        }
    } while (0);

    sd_bus_error_free(&error);
    if (NULL != m)
        sd_bus_message_unref(m);

    return r;
}

int HfpHf::sd_release(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    // Profile has already been unregistered so nothing to do!
    return sd_bus_reply_method_return(m, NULL);
}

int HfpHf::sd_newConnection(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s -------->", __func__);
    HfpHf *hfpHf = static_cast<HfpHf *>(userdata);
    uint32_t fd = 0;

    // We read fd from the message even though it is unused for this implementation where data is tunnelled
    int r = sd_bus_message_read(m, "oh", &hfpHf->device_path_, &fd);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Invalid args \n");
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_INVALID_ARGS, "org.bluez.Error.InvalidArguments");
    } else {
        ADK_LOG_NOTICE(LOGTAG "Logging hfphf connection on device path: %s ", hfpHf->device_path_);
    }

    char *key1; // to read the Key of the {"Version", version} pair
    char *key2; // to read the Key of the {"wbs", int_wbs} pair
    uint16_t version;
    int int_wbs;
    r = sd_bus_message_read(m, "a{sv}", 2, &key1, "q", &version, &key2, "b", &int_wbs);
    if ((r < 0) || strcmp(key1, "Version") || strcmp(key2, "wbs") || (version != 1)) {
        ADK_LOG_ERROR(LOGTAG "Invalid args - key1: %s key2: %s version: %d\n", key1, key2, version);
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_INVALID_ARGS, "org.bluez.Error.InvalidArguments");
    }

    bool wbs =  int_wbs ? true : false;
    ADK_LOG_NOTICE(LOGTAG "---> int_wbs was %d wbs: %s ", int_wbs, wbs ? "true":"false");
    // It seems "bt_wbs=on" must be set before creating sco device, hence the following three lines
    if (wbs) {
        hfpHf->CreatePABtHfpDevice("pcm", 8000, "s16le", "front-left,front-right","/org/pulseaudio/ext/qahw/port/btsco_out");
        hfpHf->SetParamPABtHfpDevice("bt_wbs=on", "/org/pulseaudio/ext/qahw/port/btsco_out");
        hfpHf->RemovePABtHfpDevice("/org/pulseaudio/ext/qahw/port/btsco_out");
    }

    hfpHf->CreatePABtHfpDevice("pcm", 16000, "s16le", "front-left,front-right", "/org/pulseaudio/ext/qahw/port/btsco_in");
    hfpHf->SetParamPABtHfpDevice("hfp_set_sampling_rate=16000", "/org/pulseaudio/ext/qahw/port/btsco_in");
    // Some default Vol setting seems required before enabling hfp
    // TODO: Ideally this default initial volume should not be hardcoded, it should be read obtained from either BTD or AM
    hfpHf->SetParamPABtHfpDevice("hfp_volume=10", "/org/pulseaudio/ext/qahw/port/btsco_in");
    hfpHf->SetParamPABtHfpDevice("hfp_enable=true", "/org/pulseaudio/ext/qahw/port/btsco_in");

    // Once hfp_enable flag is set there is not need to open the btsco_out stream.
    // Also note that Volume changes in btsco_out seem to affect speaker volume rather than Mic
    // hfpHf->CreatePABtHfpDevice("pcm", 16000, "s16le", "front-left,front-right", "/org/pulseaudio/ext/qahw/port/btsco_out");
    // hfpHf->SetParamPABtHfpDevice("hfp_set_sampling_rate=16000", "/org/pulseaudio/ext/qahw/port/btsco_out");
    // hfpHf->SetParamPABtHfpDevice("hfp_volume=10", "/org/pulseaudio/ext/qahw/port/btsco_out");
    // hfpHf->SetParamPABtHfpDevice("hfp_enable=true", "/org/pulseaudio/ext/qahw/port/btsco_out");

    ADK_LOG_DEBUG(LOGTAG "%s <--------", __func__);
    return sd_bus_reply_method_return(m, NULL);
}

int HfpHf::sd_requestDisconnection(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s -------->", __func__);
    HfpHf *hfpHf = static_cast<HfpHf *>(userdata);
    const char* device_path;
    int res = sd_bus_message_read_basic(m, SD_BUS_TYPE_OBJECT_PATH, &device_path);
    if (res < 0) {
        ADK_LOG_ERROR(LOGTAG "Invalid args\n");
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_INVALID_ARGS, "org.bluez.Error.InvalidArguments");
    }

    if (strcmp(hfpHf->device_path_, device_path) != 0) {
        ADK_LOG_ERROR(LOGTAG "Invalid device path: %s, was expecting %s !!!!!!!\n",
                      device_path, hfpHf->device_path_);
    }
    // In the current implementation we are only supporting a single call we clean regardless of check above
    hfpHf->SetParamPABtHfpDevice("hfp_enable=false", "/org/pulseaudio/ext/qahw/port/btsco_in");
    hfpHf->RemovePABtHfpDevice("/org/pulseaudio/ext/qahw/port/btsco_in");

    // With the current implementation setting "hfp_enable=true" establishes both btsco_out and btsco_in.
    // There was not explicit creation of btsco_out stream in sd_newConnection => therefore no need to close it!
    // hfpHf->RemovePABtHfpDevice("/org/pulseaudio/ext/qahw/port/btsco_out");

    ADK_LOG_DEBUG(LOGTAG "%s <--------", __func__);
    return sd_bus_reply_method_return(m, NULL);
}

int HfpHf::sd_profilemgrHandlerCb(sd_bus_message *reply, void *userdata, sd_bus_error *ret_error) {
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);
  if (sd_bus_error_is_set(ret_error)) {
    ADK_LOG_NOTICE(LOGTAG "DBus error completing ProfileManager1 request: %d - %s\n",
                   sd_bus_error_get_errno(ret_error), ret_error->name);
    return sd_bus_error_get_errno(ret_error);
  }
  const sd_bus_error *reply_error = sd_bus_message_get_error(reply);
  if (sd_bus_error_is_set(reply_error)) {
    ADK_LOG_NOTICE(LOGTAG "Profile async request callback errorno %d reply error: %d - %s (%s)\n",
                    sd_bus_error_get_errno(reply_error), reply_error->name,
                    reply_error->message);
    return sd_bus_error_get_errno(reply_error);
  }
  return 1;
}
