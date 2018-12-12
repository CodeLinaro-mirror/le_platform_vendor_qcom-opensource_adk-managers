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
#include <mutex>
#include <set>
#include <thread>

#include "audio-manager.h"

#include "adk/mediaplayer.h"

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

#ifdef UNIT_TESTS
    void *GetPlayerObject() {
        return player_.get();
    }
#endif

 private:
    std::string active_player_;
    std::unique_ptr<adk::MediaPlayer> player_;
    std::map<std::string, std::string> player_list_;

    adk::audiomanager::IAudioManager &audio_manager_;

    void HandleAudioTrackNext(const AdkMessage &command);
    void HandleAudioTrackPrev(const AdkMessage &command);
    void HandleAudioTrackPlay(const AdkMessage &command);
    void HandleAudioTrackPause(const AdkMessage &command);
    void HandleAudioTrackStop(const AdkMessage &command);
    void HandleAudioTrackPlayPause(const AdkMessage &command);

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
    sd_bus *sdbus_ = NULL, *sys_bus_ = NULL;

    std::thread dbus_thread_;
    int stop_fd_;
    bool mediaplayer1_available = false;
    bool mediacontrol1_available = false;
    bool adapter1_state = false;
    std::string object_path_;
    std::string player_intf_;
    std::mutex mtx;
    std::map<adk::MediaPlayer::Tag, std::string> metadata_;
    std::map<std::string, std::string> mp1_paths_;  //objpath:playerpath
    std::set<std::string> mc1_paths_;               //objpath
    std::string connected_device_path_;
    std::string adapter_path_;

    int AddPlayerToList(std::string player_name, bool async);
    int RemovePlayerFromList(std::string unique_name);

    static int nameowner_changed_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *err);
    static int properties_changed_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *err);
    static int playback_status_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);

    //AVRCP Controller operations
    void BluezInterfaceHelper();
    void ProcessRequest();
    void BluezInterfaceUpdated();
    void BluezPlayerStatusUpdated(const char *status);

    //AVRCP PlaybackControl Requests
    void PlaybackRequestHandler(adk::MediaPlayer::State);
    void OnNext();
    void OnPrevious();

    //bluez interfaces query function
    static int get_managed_objects_cb(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);

    //bluez signal handler functions
    static int on_bluez_interface_added(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);
    static int on_bluez_interface_removed(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);
    static int bluez_properties_changed_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *err);

    //bluez property callback functions
    static int bluez_mp1_intf_properties_cb(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);
};
#endif  // AUDIOMANAGER_SRC_PLAYER_CONTROLLER_H_
