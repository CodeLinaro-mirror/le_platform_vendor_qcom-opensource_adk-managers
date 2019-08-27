/*
 * Copyright (c) 2018-2019, The Linux Foundation. All rights reserved.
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
#include "effect-controller.h"
#include "global-controller.h"
#ifdef HAVE_SYSTEMD
#    include <poll.h>
#    include <sys/eventfd.h>
#    include <systemdq/sd-bus.h>
#    include "device-bluetooth-handler.h"
#    include "device-controller.h"
#    include "player-controller.h"
#    include "prompt-controller.h"
#endif

#include <adk/config/config.h>
#include <unistd.h>  // sleep()
#include <csignal>
#include <map>
#include <regex>
#include <tuple>
#include <utility>
#include <vector>

#include "adk/log.h"
#include "adk/message-service/adk-message-service.h"
using adk::msg::AdkMessage;
using adk::msg::AdkMessageService;
namespace adk {
namespace audiomanager {

struct AudioManager::Private {
    explicit Private(adk::audiomanager::AudioManager& impl)
        : message_service_("audio_manager"), global_controller_(impl)
#ifdef HAVE_SYSTEMD
        , player_controller_(impl)
        , prompt_controller_(impl)
        , device_controller_(impl)
        , effect_controller_(impl)
        , device_bluetooth_handler_(impl)
#endif
    {
        config_ = adk::config::Config::Create(CONFIG_FILENAME);
    }

    bool running_;
    std::unique_ptr<adk::config::Config> config_;
    std::map<int, std::pair<IAudioManager::Event, std::function<void(std::shared_ptr<adk::audiomanager::EventMsg>)>>> event_map_;

    AdkMessageService message_service_;
    // Extend the controllers that are managed by audio manager
    GlobalController global_controller_;
#ifdef HAVE_SYSTEMD
    PlayerController player_controller_;
    PromptController prompt_controller_;
    DeviceController device_controller_;
    EffectsController effect_controller_;
    BluetoothHandler device_bluetooth_handler_;

    std::thread dbus_thread_;
    sd_bus* dbus_conn_;
    int stop_fd_;
#endif
};

EventMsg::EventMsg() {
}

EventMsg::~EventMsg() = default;

AudioManager::~AudioManager() = default;

AudioManager::AudioManager()
    : priv_(new Private(*this)) {
#ifdef HAVE_SYSTEMD
    if (sd_bus_open_user(&priv_->dbus_conn_) < 0) {
        ADK_LOG_ERROR("D-Bus is not Initialised\n");
    }

    if (sd_bus_request_name(priv_->dbus_conn_, "com.qualcomm.qti.adk.audiomanager", 0) < 0) {
        ADK_LOG_ERROR("Failed to acquire name on user bus\n");
    }

    int r = sd_bus_add_object_manager(priv_->dbus_conn_, NULL, "/");
    if (r < 0) {
        ADK_LOG_ERROR( "Failed to add object manager on root object path: %d - %s\n",
         -r, strerror(-r));
    }
#endif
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

void AudioManager::ProcessRequest() {
#ifdef HAVE_SYSTEMD
    struct pollfd fds_[2];

    priv_->stop_fd_ = eventfd(0, 0);

    fds_[0].fd = priv_->stop_fd_;
    fds_[0].events = POLLIN;

    fds_[1].fd = sd_bus_get_fd(priv_->dbus_conn_);
    fds_[1].events = POLLIN;

    for (;;) {
        /* Process requests */
        int r = sd_bus_process(priv_->dbus_conn_, NULL);
        if (r < 0) {
            ADK_LOG_ERROR("Failed to process bus: %s\n", strerror(-r));
        }

        /* we processed a request, try to process another one, right-away */
        if (r > 0) {
            continue;
        }

        /// Wait for the next request to process
        poll(fds_, 2, -1);
        if (fds_[0].revents & POLLIN) {
            break;
        }
    }
#endif
}

void AudioManager::Stop() {
#ifdef HAVE_SYSTEMD
    priv_->device_bluetooth_handler_.Deinit();
    priv_->effect_controller_.Deinit();
    priv_->device_controller_.Deinit();
    priv_->prompt_controller_.Deinit();
    priv_->player_controller_.Deinit();
    priv_->global_controller_.Deinit();

    eventfd_write(priv_->stop_fd_, 1ULL);
    priv_->stop_fd_ = -1;
    priv_->dbus_thread_.join();
    sd_bus_flush_close_unref(priv_->dbus_conn_);
#endif
}

void AudioManager::Start() {
    /**Returns valid pointer to a Config Object if database initialisation is
    * successful
    * otherwise will return nullptr.*/
    if (priv_->config_ == nullptr) {
        ADK_LOG_ERROR("Unable to load database\n");
    }

    priv_->message_service_.Initialise();

#ifdef HAVE_SYSTEMD
    priv_->global_controller_.Init();
    priv_->player_controller_.Init();
    priv_->prompt_controller_.Init();
    priv_->device_controller_.Init();
    priv_->effect_controller_.Init();
    priv_->device_bluetooth_handler_.Init();
#endif

#ifdef HAVE_SYSTEMD
    priv_->dbus_thread_ = std::move(std::thread(&AudioManager::ProcessRequest, this));
#endif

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

bool AudioManager::RunReceiver() {
    ADK_LOG_INFO("AudioManager::RunReceiver()\n");
    // Initialise the IPC Listener with each of the Controllers interested message handlers
    priv_->global_controller_.AddListeners();
#ifdef HAVE_SYSTEMD
    priv_->player_controller_.AddListeners();
    priv_->prompt_controller_.AddListeners();
    priv_->device_controller_.AddListeners();
    priv_->effect_controller_.AddListeners();
    priv_->device_bluetooth_handler_.AddListeners();
#endif
    return true;
}

void AudioManager::RunSender() {
    ADK_LOG_INFO("AudioManager::StartSender()\n");
    priv_->global_controller_.AddSender();
#ifdef HAVE_SYSTEMD
    priv_->player_controller_.AddSender();
    priv_->prompt_controller_.AddSender();
    priv_->device_controller_.AddSender();
    priv_->effect_controller_.AddSender();
    priv_->device_bluetooth_handler_.AddSender();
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

void* AudioManager::GetDBusConnection() {
#ifdef HAVE_SYSTEMD
    return priv_->dbus_conn_;
#endif
    return nullptr;
}

}  // namespace audiomanager
}  // namespace adk
