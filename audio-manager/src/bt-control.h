/*
 * Copyright (c) 2019, The Linux Foundation. All rights reserved.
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
 *  @file    bt-control.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#ifndef AUDIOMANAGER_SRC_BT_CONTROL_H_
#define AUDIOMANAGER_SRC_BT_CONTROL_H_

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

#include "adk/log.h"
#include "adk/mediaplayer.h"
#include "audio-manager.h"

enum class A2dpTypes {
    SOURCE,
    SINK
};

typedef struct a2dp_transport_info_t {
    A2dpTypes profile;
    uint16_t transport_volume;  //In 0-127 scale representation of BlueZ's transport volume
    bool abs_volume_support;
    bool mute;
} a2dp_transport_info;

class BtControl {
 public:
    BtControl(adk::audiomanager::IAudioManager &audio_manager);
    ~BtControl() {
        ADK_LOG_DEBUG("%s", __func__);
    }

    void Init(sd_bus *sys_bus);
    void Deinit();
    void HandlePowerOn();
    void HandlePowerOff();

#ifdef UNIT_TESTS
    void *GetPlayerObject() {
        return player_.get();
    }
#endif

 private:
    //AVRCP Controller operations
    void InitBluezIntfChangeHandlers();
    void BluezInterfaceUpdated();
    void BluezPlayerStatusUpdated(const char *status);
    void UpdateActivePlayerEvent(
        std::shared_ptr<adk::audiomanager::EventMsg> msg);
    void HandleBtSourceMuteEvent(
        std::shared_ptr<adk::audiomanager::EventMsg> msg);
    void PlaybackRequestHandler(adk::MediaPlayer::State);
    void OnNext();
    void OnPrevious();
    void OnSystemVolumeUpdated(double volume);
    void OnSystemMuteStatusUpdated(bool status);
    void OnTransportVolumeChange(const char *path, uint16_t volume);
    void OnTransportMuteStatusChange(const char *path, bool status);
    //void PrintTransportDetails();
    void OnSinkListUpdate(std::shared_ptr<adk::audiomanager::EventMsg> msg);
    void OnDelayUpdate(std::shared_ptr<adk::audiomanager::EventMsg> msg);

    template <typename T>
    void UpdateBtTransport(const char *obj_path, const char *property, const char *type, const T &value);

    void UpdateBtPulseSinkVolume(double bt_pa_snk_volume);
    void UpdateBtSinkMuteStatus(bool status);
    void GetSelectedSinks();

    bool isPropertyReady() {
        return mpris_player_prop_ready_;
    }

    bool isPropertyUpdated() {
        return mpris_player_prop_updated_;
    }
    //AVRCP TG
    void RegisterMPRISObject();
    void UnregisterMPRISObject();
    void EmitMPRISPlayerPropChangedSignal();
    void PostMPRISPlaybackControlCmd(std::string command);
    int AppendCurrentMetadata(sd_bus_message *reply);

    template <typename T, typename U>
    int parse_property(sd_bus_message *m, const char *type, U &value);

    static int append_default_mpris_properties(sd_bus_message *msg);
    static int append_default_metadata(sd_bus_message *msg);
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

    static int playback_status_get_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int loopstatus_get_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int rate_get_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int shuffle_get_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int metadata_get_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int volume_get_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int position_get_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int minrate_get_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int maxrate_get_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int can_go_nxt_get_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int can_go_prev_get_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int can_play_get_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int can_pause_get_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int can_seek_get_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int can_control_get_cb(sd_bus_message *m, void *userdata,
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
    static int get_selected_sinks_cb(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);

    std::unique_ptr<adk::MediaPlayer> player_;
    adk::audiomanager::IAudioManager &audio_manager_;
    sd_bus *sdbus_ = NULL, *sys_bus_ = NULL;
    bool sd_async_;

    sd_bus_slot *bluez_prop_slot_ = NULL, *mpris_slot_ = NULL,
                *mpris_player_slot_ = NULL;

    bool adapter1_state_;
    std::string connected_device_path_;

    //bluez player interface properties
    bool mp1_intf_available_;
    bool mc1_intf_available_;
    std::string bluez_player_obj_path_;
    std::string bluez_player_intf_;
    std::mutex player_prop_mtx_;
    std::map<std::string, std::string> mp1_paths_;  //objpath:playerpath
    std::set<std::string> mc1_paths_;               //objpath
    std::map<adk::MediaPlayer::Tag, std::string> track_metadata_;

    //Variables to synchronize mpris player property get/set requests
    std::mutex mpris_player_prop_mutex_;
    std::condition_variable mpris_player_prop_cv_;
    bool mpris_player_prop_ready_;

    //Variables to handle mpris player property change notification and player track seeked update
    std::mutex emit_mpris_prop_mutex_;
    std::condition_variable emit_mpris_prop_cv_;
    std::string updated_mrpis_property_;
    int64_t seeked_position_;
    bool mpris_player_prop_updated_;
    std::thread prop_change_notif_thread_;
    volatile bool run_prop_notif_thread_ = true;

    //MPRIS properties
    std::string active_mpris_player_;  //unique name
    int player_changed_event_key;
    int bt_src_muted_event_key;
    int bt_src_suspended_event_key;

    std::string track_id_;
    int property_set_status_;
    std::map<std::string, a2dp_transport_info> transports;
    double remote_bt_snk_volume;
    bool is_speaker_as_sink = true;
    int sink_list_updated_event_key;
    int delay_update_event_key;
};

#endif /* AUDIOMANAGER_SRC_BT_CONTROL_H_ */
