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

#include "ringtone-controller.h"

#include <dirent.h>
#include <poll.h>
#include <sys/eventfd.h>
#include <unistd.h>
#include <condition_variable>
#include <functional>
#include <regex>
#include <string>
#include <tuple>
#include <unistd.h>

#include "adk/mediaplayer.h"
#include "adk/log.h"

using namespace std::placeholders;

#define LOGTAG "RINGTONE_CONTROLLER "


struct RingtoneController::PCPlayer {
    PCPlayer(std::string pc_thread_id) {
        player_ = adk::MediaPlayer::Create(pc_thread_id, adk::MediaPlayer::StreamType::Tone);
        if (!player_) {
            ADK_LOG_ERROR("Media player instance creation failed");
        }
        player_->SetOnErrorCb(std::bind(std::mem_fn(&PCPlayer::OnError), this, _1, _2, _3));
        player_->SetOnAsyncDoneCb(std::bind(std::mem_fn(&PCPlayer::OnAsyncDone), this));
        player_->SetOnEndOfStreamCb(std::bind(std::mem_fn(&PCPlayer::OnEndOfStream), this));
    }

    ~PCPlayer() {
        player_.reset(nullptr);
    }

    void OnError(adk::MediaPlayer::ErrorType error_type,
        const std::string &error_msg, const std::string &debug_msg) {
            ADK_LOG_ERROR("Media player error while trying to play Ringtone, error_msg %s",
                error_msg.c_str());
    }

    void OnAsyncDone(void) {
         ADK_LOG_INFO("Player async operation completed");
    }

    void OnEndOfStream(void) {
        ADK_LOG_DEBUG(LOGTAG "%s", __func__);
        bool res = player_->SetSource(source_name_);
        player_->Play();
    }

    std::unique_ptr<adk::MediaPlayer> player_;
    std::string source_name_;
};

RingtoneController::RingtoneController(adk::audiomanager::IAudioManager &audio_manager)
    : audio_manager_(audio_manager) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
}

RingtoneController::~RingtoneController() = default;

void RingtoneController::AddListeners() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    audio_manager_.AddMessageListener(AdkMessage::kAudioRingtonePlay,
        std::bind(&RingtoneController::HandleAudioRingTonePlay, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioRingtoneStop,
        std::bind(&RingtoneController::HandleAudioRingToneStop, this, _1));
}

void RingtoneController::Init() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    // The ringtone file name could be configurable and read from the Config database here.
    // For now use a default file in hardcoded path location: "/data/audio-manager/Ring_Classic_01.ogg"
    dir_loc_ = "/data/audio-manager/";
    file_name_ = "Ring_Classic_01";
    file_format_ = "ogg";
}

void RingtoneController::Deinit() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    StopRingTone();
}

void RingtoneController::RingtoneHandler() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    std::string ringtone_file(dir_loc_ + file_name_ + "." + file_format_);
    if (access(ringtone_file.c_str(), F_OK ) != 0 ) {
       ADK_LOG_WARNING("Invalid Ringtone file %s", ringtone_file.c_str());
       return;
    }
    unsigned int des_length;
    std::string unique_id;
    auto myid = std::this_thread::get_id();
    std::stringstream ss;
    ss << myid;
    std::string thread_id = ss.str();
    if (file_name_.length() + thread_id.length() > kMaxDbusNameLength - 1) {
        des_length = kMaxDbusNameLength - thread_id.length() - 1;
        unique_id = file_name_.substr(0, (des_length - 1)) + "_" + thread_id;
    } else {
        unique_id = file_name_ + "_" + thread_id;
    }

    pc_player_ = std::unique_ptr<PCPlayer>(new PCPlayer(unique_id));
    if (!pc_player_->player_) {
        ADK_LOG_ERROR("Media player instance creation failed");
        return;
    }

    pc_player_->source_name_ = "file://" + ringtone_file;
    ADK_LOG_INFO("source_name %s", pc_player_->source_name_.c_str());
    bool res = pc_player_->player_->SetSource(pc_player_->source_name_);
    pc_player_->player_->Play();
}

void RingtoneController::HandleAudioRingTonePlay(const AdkMessage &command) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    // Create a new thread to play the ring tone
    playerthread_ = std::move(std::thread(&RingtoneController::RingtoneHandler, this));
}

void RingtoneController::HandleAudioRingToneStop(const AdkMessage &command) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    StopRingTone();
}

void RingtoneController::StopRingTone() {
    if (pc_player_->player_ != nullptr) {
        pc_player_->player_->Stop();
        pc_player_->player_.reset(nullptr);
    }
    if (playerthread_.joinable()) {
        playerthread_.join();
    }
}
