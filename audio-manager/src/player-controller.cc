/*
 * Copyright (c) 2018-2021, The Linux Foundation. All rights reserved.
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

#include "player-controller.h"
#include "adk/log.h"

#include <stdlib.h>
#include <condition_variable>
#include <regex>
#include <tuple>

using namespace std::placeholders;

#define LOGTAG "PLAYER_CONTROLLER "

PlayerController::PlayerController(
    adk::audiomanager::IAudioManager &audio_manager)
    : audio_manager_(audio_manager), pc_dbus_ctx_(this) {
}

void PlayerController::AddListeners() {
    // Add the Command and Status messages which are of interest to the
    // PlayerController with audio manager object
    audio_manager_.AddMessageListener(AdkMessage::kAudioTrackNext,
        std::bind(&PlayerController::HandleAudioTrackNext, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioTrackPrevious,
        std::bind(&PlayerController::HandleAudioTrackPrev, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioTrackPlay,
        std::bind(&PlayerController::HandleAudioTrackPlay, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioTrackPause,
        std::bind(&PlayerController::HandleAudioTrackPause, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioTrackStop,
        std::bind(&PlayerController::HandleAudioTrackStop, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioTrackPlayPauseToggle,
        std::bind(&PlayerController::HandleAudioTrackPlayPause, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioTrackFastForward,
        std::bind(&PlayerController::HandleAudioTrackFastForward, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioTrackRewind,
        std::bind(&PlayerController::HandleAudioTrackRewind, this, _1));
}

void PlayerController::AddSender() {
}

void PlayerController::HandleAudioTrackNext(const adk::msg::AdkMessage &command) {
    ADK_LOG_DEBUG(LOGTAG "HandleAudioTrackNext\n");
    TrackNext();
}

void PlayerController::HandleAudioTrackPrev(const AdkMessage &command) {
    ADK_LOG_DEBUG(LOGTAG "HandleAudioTrackPrev\n");
    TrackPrevious();
}

void PlayerController::HandleAudioTrackPlay(const AdkMessage &command) {
    ADK_LOG_DEBUG(LOGTAG "HandleAudioTrackPlay\n");
    TrackPlay();
}

void PlayerController::HandleAudioTrackPause(const AdkMessage &command) {
    ADK_LOG_DEBUG(LOGTAG "HandleAudioTrackPause\n");
    TrackPause();
}

void PlayerController::HandleAudioTrackStop(const AdkMessage &command) {
    ADK_LOG_DEBUG(LOGTAG "HandleAudioTrackStop\n");
    TrackStop();
}

void PlayerController::HandleAudioTrackPlayPause(const AdkMessage &command) {
    ADK_LOG_DEBUG(LOGTAG "HandleAudioTrackPlayPause\n");
    TrackPlayToggle();
}

void PlayerController::HandleAudioTrackFastForward(const AdkMessage &command) {
    ADK_LOG_DEBUG(LOGTAG "HandleAudioTrackFastForward\n");
    TrackFastForward();
}

void PlayerController::HandleAudioTrackRewind(const AdkMessage &command) {
    ADK_LOG_DEBUG(LOGTAG "HandleAudioTrackRewind\n");
    TrackRewind();
}

void PlayerController::TrackNext() {
    pc_dbus_ctx_.CallMPRISMethod("Next");
}

void PlayerController::TrackPrevious() {
    pc_dbus_ctx_.CallMPRISMethod("Previous");
}

void PlayerController::TrackPlay() {
    pc_dbus_ctx_.CallMPRISMethod("Play");
}

void PlayerController::TrackPause() {
    pc_dbus_ctx_.CallMPRISMethod("Pause");
}

void PlayerController::TrackStop() {
    pc_dbus_ctx_.CallMPRISMethod("Stop");
}

void PlayerController::TrackPlayToggle() {
    pc_dbus_ctx_.CallMPRISMethod("PlayPause");
}

void PlayerController::TrackFastForward() {
    int ret = 0;
    double rate = (rate_ < 0) ? 1.0 : rate_ + 1.0;

    pc_dbus_ctx_.SetRateMPRIS(rate);
}

void PlayerController::TrackRewind() {
    int ret = 0;
    double rate = (rate_ > 0) ? -1.0 : rate_ - 1.0;

    pc_dbus_ctx_.SetRateMPRIS(rate);
}

void PlayerController::UpdateTrackPlayStatus(const char *status) {
    AdkMessage message;
    auto mutable_message = message.mutable_audio_player_status_update();
    mutable_message->set_status(status);
    audio_manager_.SendMessageSignal(message);
}

void PlayerController::UpdateTrackMetadataChange() {
    const auto &iter = player_list_.find(active_player_);
    AdkMessage message;
    auto mutable_message = message.mutable_audio_player_metadata_updated();
    mutable_message->set_player(active_player_);
    mutable_message->set_player_name((iter != player_list_.end()) ? iter->second : "");
    audio_manager_.SendMessageSignal(message);
}

void PlayerController::UpdatePlayerChange(std::string unique_name) {
    const auto &iter = player_list_.find(unique_name);
    active_player_ = unique_name;
    std::string player_name = (iter != player_list_.end()) ? iter->second : "";

    AdkMessage message;
    auto mutable_message = message.mutable_audio_player_updated();
    mutable_message->set_unique_name(unique_name);
    mutable_message->set_player_name(player_name);
    audio_manager_.SendMessageSignal(message);

    std::shared_ptr<adk::audiomanager::EventMsg> msg(new adk::audiomanager::EventMsg());
    strcpy(msg->data.player_changed.player_name, player_name.c_str());
    strcpy(msg->data.player_changed.unique_name, unique_name.c_str());
    audio_manager_.PostEvent(adk::audiomanager::IAudioManager::Event::PlayerChanged, msg);
}

void PlayerController::UpdateGSTPipelineDelay(std::string unique_name, uint64_t delay) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    auto iter = player_list_.find(unique_name);
    std::string player_name = (iter != player_list_.end()) ? iter->second : "";
    if (!player_name.empty()) {
        std::shared_ptr<adk::audiomanager::EventMsg> msg(new adk::audiomanager::EventMsg());
        if (player_name.length() < sizeof(msg->data.src_pipeline_delay_update.src_name)) {
            std::size_t length = player_name.copy(msg->data.src_pipeline_delay_update.src_name, player_name.length());
            msg->data.src_pipeline_delay_update.src_name[length] = '\0';
            msg->data.src_pipeline_delay_update.src_delay = delay;
            audio_manager_.PostEvent(adk::audiomanager::IAudioManager::Event::GSTPipelineDelayUpdate, msg);
        } else {
            ADK_LOG_ERROR("Size of destination string is less than source string");
        }
    }
}

void PlayerController::SetTTPOffset(std::string unique_name, uint64_t ttp_offset, uint64_t pipeline_delay) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    auto msg = std::make_shared<adk::audiomanager::EventMsg>();
    size_t max_len = sizeof(msg->data.ttp_offset_data.player_unique_name);
    strlcpy(msg->data.ttp_offset_data.player_unique_name, unique_name.c_str(), max_len);
    msg->data.ttp_offset_data.ttp_offset = ttp_offset;
    msg->data.ttp_offset_data.pipeline_delay = pipeline_delay;
    audio_manager_.PostEvent(adk::audiomanager::IAudioManager::Event::TTPOffsetUpdate, msg);
}

void PlayerController::SetDriftValue(std::string unique_name, double drift_value) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    auto msg = std::make_shared<adk::audiomanager::EventMsg>();
    size_t max_len = sizeof(msg->data.drift_value_data.player_unique_name);
    strlcpy(msg->data.drift_value_data.player_unique_name, unique_name.c_str(), max_len);
    msg->data.drift_value_data.drift_value = drift_value;
    audio_manager_.PostEvent(adk::audiomanager::IAudioManager::Event::DriftValueUpdate, msg);
}

int PlayerController::AddPlayerToList(std::string player_name, bool async) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    return pc_dbus_ctx_.AddPlayerToList(player_name, async);
}

int PlayerController::RemovePlayerFromList(std::string unique_name) {
    const auto &iter = player_list_.find(unique_name);
    if (iter != std::end(player_list_)) {
        player_list_.erase(iter);
        if (active_player_.compare(unique_name) == 0) {
            active_player_ = "";
            UpdatePlayerChange(active_player_);
        }
    }
    return 0;
}

void PlayerController::Init() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    pc_dbus_ctx_.PlayerControllerDBusInit();
}

void PlayerController::Deinit() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    player_list_.clear();

    pc_dbus_ctx_.PlayerControllerDBusDeInit();
}

PlayerController::~PlayerController() = default;
