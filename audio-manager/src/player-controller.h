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

/*************************************************************
 *  @file    player-controller.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef AUDIOMANAGER_SRC_PLAYER_CONTROLLER_H_
#define AUDIOMANAGER_SRC_PLAYER_CONTROLLER_H_

#include <stdio.h>
#include <stdlib.h>
#include <map>
#include <cutils/memory.h>

#include "audio-manager.h"

#define MPRIS_NAME "org.mpris.MediaPlayer2"
#define MPRIS_PLAYER_NAME_POS_START 23

enum class PlayerStatus {
    STOPPED,
    PAUSED,
    PLAYING
};

typedef struct Private Private;
class PlayerController;

class PlayerControllerDBus {
 public:
    PlayerControllerDBus(PlayerController *pc);
    ~PlayerControllerDBus() {}

    // Methods to access parent objects members of methods
    void PlayerControllerDBusInit();
    void CallMPRISMethod(std::string method_name);
    void SetRateMPRIS(double rate);
    int AddPlayerToList(std::string player_name, bool async);
    void PlayerControllerDBusDeInit();

    int RemovePlayerFromList(std::string unique_name);
    void UpdatePlayerList(std::string old_owner, std::string name);
    void UpdatePlayerChange(std::string player_name);
    void UpdateTrackPlayStatus(const char *status);
    void UpdateTrackMetadataChange();
    std::string GetActivePlayer();
    void SetPlaybackRate(double rate);
    void UpdateGSTPipelineDelay(std::string unique_name, uint64_t delay);
    void SetTTPOffset(std::string unique_name, uint64_t ttp_offset, uint64_t pipeline_delay);
    void SetDriftValue(std::string unique_name, double drift_value);

    std::shared_ptr<Private> priv_;
};

class PlayerController : public adk::audiomanager::IController {
 public:
    PlayerController(adk::audiomanager::IAudioManager &audio_manager);
    ~PlayerController();

    virtual void AddListeners();
    virtual void AddSender();
    virtual void Init();
    virtual void Deinit();

    friend class PlayerControllerDBus;

 private:
    double rate_ = 1.0;
    std::string active_player_;
    std::map<std::string, std::string> player_list_;

    adk::audiomanager::IAudioManager &audio_manager_;
    PlayerControllerDBus pc_dbus_ctx_;

    void HandleAudioTrackNext(const AdkMessage &command);
    void HandleAudioTrackPrev(const AdkMessage &command);
    void HandleAudioTrackPlay(const AdkMessage &command);
    void HandleAudioTrackPause(const AdkMessage &command);
    void HandleAudioTrackStop(const AdkMessage &command);
    void HandleAudioTrackPlayPause(const AdkMessage &command);
    void HandleAudioTrackFastForward(const AdkMessage &command);
    void HandleAudioTrackRewind(const AdkMessage &command);

    void TrackNext();
    void TrackPrevious();
    void TrackPlay();
    void TrackPause();
    void TrackStop();
    void TrackPlayToggle();
    void TrackFastForward();
    void TrackRewind();

    void UpdateTrackPlayStatus(const char *status);
    void UpdatePlayerChange(std::string player_name);
    void UpdateTrackMetadataChange();
    void UpdateGSTPipelineDelay(std::string unique_name, uint64_t delay);
    void SetTTPOffset(std::string unique_name, uint64_t ttp_offset, uint64_t pipeline_delay);
    void SetDriftValue(std::string unique_name, double drift_value);

    int AddPlayerToList(std::string player_name, bool async);
    int RemovePlayerFromList(std::string unique_name);
};
#endif  // AUDIOMANAGER_SRC_PLAYER_CONTROLLER_H_
