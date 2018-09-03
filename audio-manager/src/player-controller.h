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
 *  @file    player-controller.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef AUDIOMANAGER_SRC_PLAYER_CONTROLLER_H_
#define AUDIOMANAGER_SRC_PLAYER_CONTROLLER_H_

#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/eventfd.h>
#include <systemd/sd-bus.h>
#include <map>

#include "audio-manager.h"

// Command Signals

#define COMMAND_TRACK_NEXT "track_next"
#define COMMAND_TRACK_PREV "track_prev"

#define COMMAND_TRACK_PLAY "track_play"
#define COMMAND_TRACK_PAUSE "track_pause"
#define COMMAND_TRACK_STOP "track_stop"
#define COMMAND_TRACK_PLAYPAUSE "track_playpause"

#define STATUS_PLAYER_UPDATED "player_updated"
#define STATUS_PLAYER_STATUS_UPDATE "player_status_update"
#define STATUS_PLAYER_METADATA_UPDATED "player_metadata_updated"

enum class PlayerStatus {
    STOPPED,
    PAUSED,
    PLAYING
};

class PlayerController : public adk::audiomanager::IController {
 public:
    PlayerController(adk::audiomanager::IAudioManager &audio_manager);
    ~PlayerController();

    virtual void AddListeners();
    virtual void AddSender();
    virtual void Init();
    virtual void Deinit();

 private:
    //    std::list<PlayerInfo*> player_list_;
    std::string active_player_;
    std::vector<std::string> player_list_;

    adk::audiomanager::IAudioManager &audio_manager_;

    void HandleAudioTrackNext(
        adk::ipc::Emitter::AdkMessageSignalPayload &command);
    void HandleAudioTrackPrev(
        adk::ipc::Emitter::AdkMessageSignalPayload &command);
    void HandleAudioTrackPlay(
        adk::ipc::Emitter::AdkMessageSignalPayload &command);
    void HandleAudioTrackPause(
        adk::ipc::Emitter::AdkMessageSignalPayload &command);
    void HandleAudioTrackStop(
        adk::ipc::Emitter::AdkMessageSignalPayload &command);
    void HandleAudioTrackPlayPause(
        adk::ipc::Emitter::AdkMessageSignalPayload &command);

    void TrackNext();
    void TrackPrevious();
    void TrackPlay();
    void TrackPause();
    void TrackStop();
    void TrackPlayToggle();

    void UpdateTrackPlayStatus(const char *status);
    void UpdatePlayerChange(std::string player_name);
    void UpdateTrackMetadataChange();

    // sdbus specific members
    sd_bus *sdbus_ = NULL;
    sd_bus_slot *noc_slot_ = NULL, *prop_changed_slot_ = NULL;

    int AddPlayerToList(std::string player_name, bool async);
    int RemovePlayerFromList(std::string unique_name);

    static int nameowner_changed_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *err);
    static int properties_changed_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *err);
    static int playback_status_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
};
#endif  // AUDIOMANAGER_SRC_GLOBAL_CONTROLLER_H_
