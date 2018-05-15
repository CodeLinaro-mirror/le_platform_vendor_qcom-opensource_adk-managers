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
        : global_controller_(impl),
#ifdef HAVE_SYSTEMD
        player_controller_(impl),
        prompt_controller_(impl),
#endif
        ipc_sender_service_(sender),
        ipc_receiver_service_(receiver) {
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
#endif
};

AudioManager::~AudioManager() = default;

AudioManager::AudioManager(ipc::Emitter& ipc_sender,
    ipc::Listener& ipc_receiver)
    : priv_(new Private(*this, ipc_sender, ipc_receiver)) {

}

#if defined UNIT_TESTS && defined HAVE_SYSTEMD
void* AudioManager::GetPromptControllerObject() {
    return &(priv_->prompt_controller_);
}
#endif

void AudioManager::Stop() {
    priv_->global_controller_.Deinit();
#ifdef HAVE_SYSTEMD
    priv_->player_controller_.Deinit();
    priv_->prompt_controller_.Deinit();
#endif
    // FIXME: get some API for a proper shutdown
    auto hand = priv_->thread_ipc_.native_handle();
    pthread_kill(hand, SIGTERM);

    priv_->thread_ipc_.join();
}

void AudioManager::Start() {
    priv_->global_controller_.Init();
#ifdef HAVE_SYSTEMD

    priv_->player_controller_.Init();
    priv_->prompt_controller_.Init();

#endif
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

}  // namespace audiomanager
}  // namespace adk
