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

#include "audio-manager.h"
#include "global-controller.h"

#ifdef HAVE_SYSTEMD
#    include <poll.h>
#    include <sys/eventfd.h>
#    include <systemd/sd-bus.h>
#    include "player-controller.h"
#    include "prompt-controller.h"
#endif

#include <unistd.h>  // sleep()
#include <csignal>
#include <functional>
#include <iostream>  // std::cout
#include <regex>
#include <tuple>

#include "adk/ipc/servicefactory.h"

#define DEBUG

namespace adk {
namespace audiomanager {

struct AudioManager::Private {
    explicit Private(adk::audiomanager::AudioManager& impl,
        adk::ipc::Emitter& sender, adk::ipc::Listener& receiver)
        : global_controller_(impl)
#ifdef HAVE_SYSTEMD
        , player_controller_(impl)
        , prompt_controller_(impl)
#endif
        , ipc_sender_service_(sender)
        , ipc_receiver_service_(receiver) {
    }

    adk::ipc::Emitter& ipc_sender_service_;
    adk::ipc::Listener& ipc_receiver_service_;

    bool running_;
    std::thread thread_ipc_;

    // Extend the controllers that are managed by audio manager
    GlobalController global_controller_;

#ifdef HAVE_SYSTEMD
    PlayerController player_controller_;
    PromptController prompt_controller_;

    std::thread dbus_thread_;
    sd_bus* dbus_conn_;
    int stop_fd_;
#endif
};

AudioManager::~AudioManager() = default;

AudioManager::AudioManager(ipc::Emitter& ipc_sender,
    ipc::Listener& ipc_receiver)
    : priv_(new Private(*this, ipc_sender, ipc_receiver)) {
#ifdef HAVE_SYSTEMD
    if (sd_bus_open_user(&priv_->dbus_conn_) < 0) {
        std::cout << "D-Bus not Initialised" << std::endl;
    }

    if (sd_bus_request_name(priv_->dbus_conn_, "com.qualcomm.qti.adk.audiomanager", 0) < 0) {
        std::cout << "D-Bus not Initialised" << std::endl;
    }
#endif
}

#if defined UNIT_TESTS && defined HAVE_SYSTEMD
void* AudioManager::GetPromptControllerObject() {
    return &(priv_->prompt_controller_);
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
            std::cout << "Failed to process bus: " << strerror(-r) << std::endl;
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
    priv_->global_controller_.Deinit();
#ifdef HAVE_SYSTEMD
    priv_->player_controller_.Deinit();
    priv_->prompt_controller_.Deinit();

    eventfd_write(priv_->stop_fd_, 1ULL);
    priv_->stop_fd_ = -1;
    priv_->dbus_thread_.join();

    sd_bus_flush_close_unref(priv_->dbus_conn_);
#endif
    // FIXME: get some API for a proper shutdown
    auto hand = priv_->thread_ipc_.native_handle();
    pthread_kill(hand, SIGTERM);

    priv_->thread_ipc_.join();
}

void AudioManager::Start() {
#ifdef HAVE_SYSTEMD
    priv_->dbus_thread_ = std::move(std::thread(&AudioManager::ProcessRequest, this));

    priv_->player_controller_.Init();
    priv_->prompt_controller_.Init();

#endif

    priv_->global_controller_.Init();
    priv_->thread_ipc_ = std::move(std::thread{[this]() {
        priv_->ipc_receiver_service_.LaunchConnection();
    }});

    priv_->ipc_sender_service_.LaunchConnection();
}

bool AudioManager::RunReceiver() {
    std::cout << "AudioManager::RunReceiver()" << std::endl;
    // Initialise the IPC Listener with each of the Controllers interested message handlers
    priv_->global_controller_.AddListeners();
#ifdef HAVE_SYSTEMD
    priv_->player_controller_.AddListeners();
    priv_->prompt_controller_.AddListeners();
#endif
    return true;
}

void AudioManager::RunSender() {
    std::cout << "AudioManager::StartSender()" << std::endl;
    priv_->global_controller_.AddSender();
#ifdef HAVE_SYSTEMD
    priv_->player_controller_.AddSender();
    priv_->prompt_controller_.AddSender();
#endif
}

void AudioManager::AddMessageListener(std::string cmd,
    IController::message_handler handler) {
    adk::ipc::Listener::DBusMatchRuleArgs match_arg_cmd_namespace{{0, AM_IPC_NAMESPACE},
        {1, cmd}};

    priv_->ipc_receiver_service_.ListenMessageSignalWithArgs(
        [handler](adk::ipc::Emitter::AdkMessageSignalPayload command) {
            std::cout << "AdkMessage (audio) has been received with argument:"
                      << std::get<0>(command).c_str() << " "
                      << std::get<1>(command).c_str() << std::endl;
            (handler)(command);
        },
        match_arg_cmd_namespace);
}

void AudioManager::SendMessageSignal(
    const adk::ipc::Service::AdkMessageSignalPayload& payload) {
    std::cout << "AudioManager send AdkMessageSignal with arguments "
              << std::get<0>(payload) << " " << std::get<1>(payload) << std::endl;
    priv_->ipc_sender_service_.EmitMessageSignal(payload);
}

void* AudioManager::GetDBusConnection() {
#ifdef HAVE_SYSTEMD
    return priv_->dbus_conn_;
#endif
    return nullptr;
}

}  // namespace audiomanager
}  // namespace adk
