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

#include "audio-manager.h"
#include "global-controller.h"
#include "player-controller.h"
#include "prompt-controller.h"

#ifdef BASEMACHINE_qcs40x
#    include "device-bluetooth-handler.h"
#    include "device-controller.h"
#    include "effect-controller.h"
#    include "ringtone-controller.h"
#    include "pp-config.h"
#endif

#include <adk/config/config.h>
#include <unistd.h>  // sleep()
#include <csignal>
#include <map>
#include <regex>
#include <tuple>
#include <utility>
#include <vector>
#include <future>
#include "adk/log.h"
#include "adk/message-service/adk-message-service.h"

using adk::msg::AdkMessage;
using adk::msg::AdkMessageService;
namespace adk {
namespace audiomanager {

struct AudioManager::Private {
    explicit Private(adk::audiomanager::AudioManager& impl)
        : message_service_("audio_manager"), global_controller_(impl), player_controller_(impl), prompt_controller_(impl), am_dbus_ctx_(&impl)
#ifdef BASEMACHINE_qcs40x
        , device_controller_(impl)
        , effect_controller_(impl)
        , device_bluetooth_handler_(impl)
        , ringtone_controller_(impl)
        , pp_config_(impl)
#endif
    {
        config_ = adk::config::Config::Create(CONFIG_FILENAME);
    }

    bool running_;
    std::unique_ptr<adk::config::Config> config_;
    std::map<int, std::pair<IAudioManager::Event, std::function<void(std::shared_ptr<adk::audiomanager::EventMsg>)>>> event_map_;
    AudioManagerDBus am_dbus_ctx_;

    AdkMessageService message_service_;
    // Extend the controllers that are managed by audio manager
    GlobalController global_controller_;
    PlayerController player_controller_;
    PromptController prompt_controller_;

#ifdef BASEMACHINE_qcs40x
    DeviceController device_controller_;
    EffectsController effect_controller_;
    BluetoothHandler device_bluetooth_handler_;
    RingtoneController ringtone_controller_;
    PPConfig pp_config_;
#endif
};

EventMsg::EventMsg() {
}

EventMsg::~EventMsg() = default;

AudioManager::~AudioManager() = default;

AudioManager::AudioManager()
    : priv_(new Private(*this)) {
    priv_->am_dbus_ctx_.AudioManagerDBusInit();
}

#if defined UNIT_TESTS && defined HAVE_SYSTEMD
void* AudioManager::GetPromptControllerObject() {
    return &(priv_->prompt_controller_);
}

void* AudioManager::GetPlayerControllerObject() {
    return &(priv_->player_controller_);
}

void* AudioManager::GetBluetoothHandlerObject() {
    return &(priv_->device_bluetooth_handler_);
}
#endif

void AudioManager::Stop() {
    priv_->prompt_controller_.Deinit();
    priv_->player_controller_.Deinit();
    priv_->global_controller_.Deinit();

#ifdef BASEMACHINE_qcs40x
    priv_->device_bluetooth_handler_.Deinit();
    priv_->effect_controller_.Deinit();
    priv_->device_controller_.Deinit();
    priv_->ringtone_controller_.Deinit();
    priv_->pp_config_.Deinit();
#endif
    priv_->am_dbus_ctx_.AudioManagerDBusDeInit();
}

void AudioManager::Start() {
    /**Returns valid pointer to a Config Object if database initialisation is
    * successful
    * otherwise will return nullptr.*/
    if (priv_->config_ == nullptr) {
        ADK_LOG_ERROR("Unable to load database\n");
    }

    if (!Load(kTimestampMode, &timestamp_mode_)) {
        ADK_LOG_ERROR("Unable to load time-stamp mode from database");
        timestamp_mode_ = true;
    } else {
        ADK_LOG_INFO("Loaded time-stamp mode from database as %d\n", timestamp_mode_);
    }

    priv_->message_service_.Initialise();
    priv_->global_controller_.Init();
    priv_->player_controller_.Init();
    priv_->prompt_controller_.Init();

#ifdef BASEMACHINE_qcs40x
    priv_->device_controller_.Init();
    priv_->effect_controller_.Init();
    priv_->device_bluetooth_handler_.Init();
    priv_->ringtone_controller_.Init();
    priv_->pp_config_.Init();
#endif

    priv_->am_dbus_ctx_.ProcessDBusRequest();
    RunReceiver();
    RunSender();
}

bool AudioManager::Save(const std::string key, double value) {
    if (priv_->config_)
        return priv_->config_->Write(value, key);
    else
        return false;
}

bool AudioManager::Save(const std::string key, int value) {
    if (priv_->config_)
        return priv_->config_->Write(value, key);
    else
        return false;
}

bool AudioManager::Save(const std::string key, bool value) {
    if (priv_->config_)
        return priv_->config_->Write(value, key);
    else
        return false;
}

bool AudioManager::Save(const std::string key, std::string value) {
    if (priv_->config_)
        return priv_->config_->Write(value, key);
    else
        return false;
}

bool AudioManager::Save(const std::string key, const char* value) {
    if (priv_->config_)
        return priv_->config_->Write(value, key);
    else
        return false;
}

bool AudioManager::Load(const std::string key, double* value) {
    if (priv_->config_)
        return priv_->config_->Read(value, key);
    else
        return false;
}

bool AudioManager::Load(const std::string key, int* value) {
    if (priv_->config_)
        return priv_->config_->Read(value, key);
    else
        return false;
}

bool AudioManager::Load(const std::string key, bool* value) {
    if (priv_->config_)
        return priv_->config_->Read(value, key);
    else
        return false;
}

bool AudioManager::Load(const std::string key, std::string* value) {
    if (priv_->config_)
        return priv_->config_->Read(value, key);
    else
        return false;
}

bool AudioManager::Load(const std::string key, int index, const std::string subkey, double* value) {
    if (priv_->config_)
        return priv_->config_->Read(value, index, key, subkey);
    else
        return false;
}

bool AudioManager::Load(const std::string key, int index, const std::string subkey, int* value) {
    if (priv_->config_)
        return priv_->config_->Read(value, index, key, subkey);
    else
        return false;
}

bool AudioManager::Load(const std::string key, int index, const std::string subkey, bool* value) {
    if (priv_->config_)
        return priv_->config_->Read(value, index, key, subkey);
    else
        return false;
}

bool AudioManager::Load(const std::string key, int index, const std::string subkey, std::string* value) {
    if (priv_->config_)
        return priv_->config_->Read(value, index, key, subkey);
    else
        return false;
}

int AudioManager::RegisterEvent(IAudioManager::Event event, std::function<void(std::shared_ptr<adk::audiomanager::EventMsg>)> EventHanlder) {
    int key;

    if (priv_->event_map_.size() == 0)
        key = priv_->event_map_.size();
    else
        key = (priv_->event_map_.rbegin())->first + 1;

    priv_->event_map_[key].first = event;
    priv_->event_map_[key].second = EventHanlder;

    return key;
}

void AudioManager::UnRegisterEvent(int key) {
    if (!priv_->event_map_.empty()) {
        for (auto it = priv_->event_map_.begin(); it != priv_->event_map_.end(); ++it) {
            if (it->first == key) {
                priv_->event_map_.erase(it);
                break;
            }
        }
    } else {
        ADK_LOG_ERROR("Event is not Registered\n");
    }
}

void AudioManager::PostEvent(IAudioManager::Event event, std::shared_ptr<adk::audiomanager::EventMsg> event_msg) {
    for (auto it = priv_->event_map_.begin(); it != priv_->event_map_.end(); ++it) {
        if ((it->second).first == event) {
            std::async(std::launch::async, (it->second).second, event_msg);
        }
    }
}

bool AudioManager::IsTimestampModeEnabled() {
    return timestamp_mode_;
}

bool AudioManager::RunReceiver() {
    ADK_LOG_INFO("AudioManager::RunReceiver()\n");
    // Initialise the IPC Listener with each of the Controllers interested message handlers
    priv_->global_controller_.AddListeners();
    priv_->player_controller_.AddListeners();
    priv_->prompt_controller_.AddListeners();
#ifdef BASEMACHINE_qcs40x
    priv_->device_controller_.AddListeners();
    priv_->effect_controller_.AddListeners();
    priv_->device_bluetooth_handler_.AddListeners();
    priv_->ringtone_controller_.AddListeners();
#endif
    return true;
}

void AudioManager::RunSender() {
    ADK_LOG_INFO("AudioManager::StartSender()\n");
    priv_->global_controller_.AddSender();
    priv_->player_controller_.AddSender();
    priv_->prompt_controller_.AddSender();
#ifdef BASEMACHINE_qcs40x
    priv_->device_controller_.AddSender();
    priv_->effect_controller_.AddSender();
    priv_->device_bluetooth_handler_.AddSender();
    priv_->ringtone_controller_.AddSender();
#endif
}

void AudioManager::AddMessageListener(adk::msg::AdkMessage::AdkMsgCase message_case,
    IController::message_handler handler) {
    auto it = adk::msg::msg_name_to_oneof_id.begin();
    for (; it != adk::msg::msg_name_to_oneof_id.end(); it++) {
        if (it->second == message_case)
            break;
    }
    if (it == adk::msg::msg_name_to_oneof_id.end()) {
        ADK_LOG_ERROR("Not able to find Message Case provided %d\n", message_case);
        return;
    }

    priv_->message_service_.Subscribe(
        message_case,
        [handler](AdkMessage& command) {
            ADK_LOG_DEBUG("AdkMessage (audio) has been received with argument: %s",
                command.DebugString().c_str());
            (handler)(command);
        });
}

bool AudioManager::SendMessageSignal(const msg::AdkMessage& payload) {
    ADK_LOG_DEBUG("AudioManager send AdkMessageSignal with arguments %s",
        payload.DebugString().c_str());
    return priv_->message_service_.Send(payload);
}

void* AudioManager::GetDBusConnection(DBusConnectionType type) {
    return priv_->am_dbus_ctx_.GetDBusConnection(type);
}

void* AudioManager::GetDBusThreadContext() {
    return priv_->am_dbus_ctx_.GetDBusThreadContext();
}

void* AudioManager::GetDBusProcessThreadMutex(DBusConnectionType type) {
    return priv_->am_dbus_ctx_.GetDBusProcessThreadMutex(type);
}

}  // namespace audiomanager
}  // namespace adk
