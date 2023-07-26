/*
 * Copyright (c) 2019-2021, The Linux Foundation. All rights reserved.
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
/*
 * Changes from Qualcomm Innovation Center are provided under the following license:
 *
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

/*************************************************************
 *  @file    bt-control.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#ifndef BTMANAGER_SRC_BT_CONTROL_H_
#define BTMANAGER_SRC_BT_CONTROL_H_

#include <systemd/sd-bus.h>

#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <utility>

#include "adk/log.h"
#include "device-bluetooth-handler.h"
#include "adk/mediaplayer.h"

enum class A2dpTypes {
    SOURCE,
    SINK,
    INVALID
};

enum class TransportState {
    IDLE,
    PENDING,
    ACTIVE
};

typedef struct MprisProxyProperties_ {
    std::string playbackStatus_;
    std::string loopStatus_;
    double rate_;
    int shuffle_;
    std::map<adk::MediaPlayer::Tag, std::string> trackMetadata_;
    double volume_;
    int64_t position_;
    double minRate_;
    double maxRate_;
    int bCanNext_;
    int bCanPrev_;
    int bCanPlay_;
    int bCanPause_;
    int bCanSeek_;
    int bCanControl_;
    MprisProxyProperties_()
        : playbackStatus_("Stopped"), loopStatus_("None"), rate_(1.0), shuffle_(1), volume_(1.0), position_(0), minRate_(1.0), maxRate_(1.0), bCanNext_(1), bCanPrev_(1), bCanPlay_(1), bCanPause_(1), bCanSeek_(1), bCanControl_(1) {}

    ~MprisProxyProperties_() {}
} MprisProxyProperties;

typedef struct a2dp_transport_info_t {
    A2dpTypes profile;
    uint16_t transport_volume;  //In 0-127 scale representation of BlueZ's transport volume
    bool abs_volume_support;
    bool volume_update_in_que;
    bool volume_update_in_progress;
    bool mute;
    TransportState state;
    uint16_t delay;
    uint8_t codec;
    const uint8_t *config;
    std::size_t config_size;
    a2dp_transport_info_t()
        : transport_volume(0), abs_volume_support(false), volume_update_in_que(false), volume_update_in_progress(false), mute(false), state(TransportState::IDLE), delay(0), codec(UINT8_MAX), config(NULL), config_size(0) {}
    ~a2dp_transport_info_t() {}
} a2dp_transport_info;

class BtControl {
 public:
    BtControl(adk::btmanager::BluetoothHandler &bt_handler);
    ~BtControl() {
        ADK_LOG_DEBUG("%s", __func__);
    }

    void Init(std::pair<sd_bus *, std::mutex *> sys_bus);
    void Deinit();
    void HandlePowerOn();
    void HandlePowerOff();
    void SetAsyncSystemd(bool status);
    void UpdateActivePlayerEvent(std::string unique_name);
    void OnDelayUpdate(uint16_t delay);
    void UpdateBtSinkInputMuteStatus(bool status);
    void HandleBtSourceMuteEvent();
    void initializeSourceInfo(adk::MediaPlayer::StreamType PlayerType,
                              adk::btmanager::TrackedSourceType type,
                              std::string name);
    bool SetSource(setup_info_t dev_info_);
    void DeviceRemoved();
    bool IsPlayerAvailable();
    void PlayerReset();
    void OnTTPOffsetUpdate(uint64_t ttpoffset);
    void UpdatePASinkVolume();
    int get_selected_sinks(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    void PropagateRemoteBtSinkDelay(uint16_t delay);

    /**
     * In Case we recieve audio_track_play event when no active_mpris_player available to player-controller
     * Pass Play request to Bluez Interface
     */
    void AudioTrackPlay();

    //variable to save TTPoffset.
    uint64_t local_ttpoffset;

#ifdef UNIT_TESTS
    void *GetPlayerObject() {
        return player_.get();
    }
#endif

 private:
    //AVRCP Controller operations
    void InitBluezIntfChangeHandlers();
    void BluezInterfaceUpdated(std::string dev_path);
    void BluezPlayerStatusUpdated(const char *status);
    void PlaybackRequestHandler(adk::MediaPlayer::State);
    void OnNext();
    void OnPrevious();
    void OnSystemVolumeUpdated(double volume);
    void OnSystemMuteStatusUpdated(bool status);
    void OnPlaybackRateUpdateRequest(double rate);
    void OnTransportVolumeChange(const char *path, uint16_t volume);
    void OnTransportMuteStatusChange(const char *path, bool status);
    void OnHfpMicMuteStatusChange(const char *path, bool status);
    void OnHfpSpeakerVolumeChange(const char *path, uint8_t volume);
    bool IsDeviceAlreadyConnected(std::string path);
    A2dpTypes GetDeviceProfile(std::string dev_path);
    std::string GetDevPathFromTransportPath(std::string path);

    //callbacks for music player instance.
    void onPlay();
    void onPause();
    void onStop();
    void onPlayPauseToggle();

    //void PrintTransportDetails();

    template <typename T>
    void UpdateBtTransport(const char *obj_path, const char *property, const char *type, const T &value);

    void UpdateBtPulseSinkVolume(double bt_pa_snk_volume);
    void UpdateBtSinkMuteStatus(bool status);
    void GetSelectedSinks();
    void SendCodecInfoOfTransport(std::string path);

    //AVRCP TG
    void RegisterMPRISObject();
    void UnregisterMPRISObject();
    void PostMPRISPlaybackControlCmd(std::string command);
    int AppendCurrentMetadata(sd_bus_message *reply);

    template <typename T, typename U>
    int parse_property(sd_bus_message *m, const char *type, U &value);

    int append_mpris_properties_on_registration(sd_bus_message *msg);
    int append_metadata_on_registration(sd_bus_message *msg);
    int parse_mpris_property(sd_bus_message *m, const char *property);
    int parse_mpris_metadata(sd_bus_message *m);
    //AVRCP TG Callback functions
    static int method_next(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int method_previous(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int method_pause(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int method_play_pause(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int method_stop(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int method_play(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int method_seek(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int method_set_position(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int method_open_uri(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);

    static int mpris_player_seeked(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);

    static int property_get_playback_status(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_get_loop_status(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_set_loop_status(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_get_rate(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_set_rate(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_get_shuffle(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_set_shuffle(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_get_metadata(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_get_volume(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_set_volume(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_get_position(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_get_max_rate(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_get_min_rate(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_get_can_go_next(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_get_can_go_previous(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_get_can_play(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_get_can_pause(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_get_can_seek(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_get_can_control(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);

    static int property_set_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);

    static int get_managed_objects_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);

    static int on_bluez_interface_added(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int on_bluez_interface_removed(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int bluez_properties_changed_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *err);
    static int bluez_mp1_intf_properties_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int mpris_properties_changed_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *err);
    static int get_selected_sinks_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int active_player_get_all_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);

    std::unique_ptr<adk::MediaPlayer> player_;
    adk::btmanager::BluetoothHandler &bt_handler_;

    bool is_player_controlonly_;
    bool is_unmute_requested_;
    sd_bus *sdbus_ = NULL, *sys_bus_ = NULL;
    std::mutex *session_bus_mtx_ = NULL, *sys_bus_mtx_ = NULL;
    bool sd_async_;

    sd_bus_slot *mpris_slot_ = NULL, *mpris_player_slot_ = NULL;

    bool adapter1_state_;
    //This is to save all connected remote source and sink devices device paths.
    std::set<std::string> connected_device_paths_;

    //bluez player interface properties
    std::string bluez_player_obj_path_;
    std::string bluez_player_intf_;
    std::mutex player_prop_mtx_;
    std::map<std::string, std::string> mp1_paths_;  //objpath:playerpath
    std::set<std::string> mc1_paths_;               //objpath
    std::map<adk::MediaPlayer::Tag, std::string> track_metadata_;
    MprisProxyProperties btProxyPlayerProps;
    std::mutex mpris_prop_mtx;
    std::string bluez_player_status_;

    //MPRIS properties
    std::string active_mpris_player_;  //unique name

    std::string track_id_;
    std::map<std::string, a2dp_transport_info> transports;
    //This is to maintain profile type of dev path till the connected device
    //completly disconnected. "transports" consists of MediaTransport path
    //and corresponding profile but it will be erased immediately when MediaTransport
    //removed before device completly disconnected. This "dev_path_profiles_" will be updated when
    //MediaTransport1 added and erased when device disconnected completely.
    std::map<std::string, A2dpTypes> dev_path_profiles_;  //objpath:profile
    double remote_bt_snk_volume;
    bool is_speaker_as_sink = true;
};

#endif /* BTMANAGER_SRC_BT_CONTROL_H_ */
