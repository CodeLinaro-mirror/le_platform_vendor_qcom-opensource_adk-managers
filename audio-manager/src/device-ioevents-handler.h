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
/*
 * Changes from Qualcomm Innovation Center are provided under the following license:
 *
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

/*************************************************************
 *  @file    device-ioevents-handler.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef AUDIOMANAGER_SRC_DEVICE_IOEVENTS_HANDLER_H_
#define AUDIOMANAGER_SRC_DEVICE_IOEVENTS_HANDLER_H_

#include <climits>
#ifdef HAVE_SYSTEMD
#    include <systemd/sd-bus.h>
#endif
#include "audio-manager.h"

static constexpr const char kEnableZonesConfig[] = "audio.manager.enable_zones_cfg";
static constexpr const char kZonesCount[] = "audio.manager.zones_cnt";
static constexpr const char kZone[] = "audio.manager.zone";
static constexpr const char kZoneName[] = ".zone_name";
static constexpr const char kZoneIntraI2S[] = ".intra_i2s";
static constexpr const char kZoneIntraI2SChCnt[] = ".intra_i2s_ch_cnt";
static constexpr const char kZoneIntraI2SChList[] = ".intra_i2s_ch_list";
static constexpr const char kProfilesCnt[] = ".profiles_cnt";
static constexpr const char kActiveProfileId[] = ".active_profile_id";
static constexpr const char kProfile[] = ".profile";
static constexpr const char kProfileName[] = ".profile_name";
static constexpr const char kChCnt[] = ".ch_cnt";
static constexpr const char kChList[] = ".ch_list";
static constexpr const char kUserConfigCnt[] = ".user_configs_cnt";
static constexpr const char kActiveUserConfigId[] = ".active_user_config_id";
static constexpr const char kUserConfig[] = ".user_config_";
static constexpr const char kUserConfigName[] = ".user_name";

using adk::msg::AdkMessage;

class DeviceController;
class IOEventsHandler;
struct Zones;
struct ZoneConfig;

struct ChannelConfigInfo {
    uint16_t count;
    std::string name;
    std::vector<std::string> channelList;
    ChannelConfigInfo()
        : count(2) {
    }
    ~ChannelConfigInfo() {
    }
};

struct ProfileConfig {
    ZoneConfig *parent;
    std::string userName;
    uint16_t userConfigCount;
    uint16_t activeUserConfigId;
    std::map<uint16_t, ChannelConfigInfo *> userConfigs;  // UserConfig ID and its Configuration with ID's starting from 0 which is default profile configuration.
    ProfileConfig(ZoneConfig *p)
        : parent(p), userConfigCount(0), activeUserConfigId(0) {}
    ~ProfileConfig() {
        for (auto it = userConfigs.begin(); it != userConfigs.end(); it++) {
            delete (it->second);
        }
        userConfigs.clear();
        parent = nullptr;
    }
};

struct ZoneConfig {
    Zones *parent;
    std::string userName;
    uint16_t zoneId;
    bool isIntraI2S;
    uint16_t intraI2SChannelCount;
    std::vector<std::string> intraI2SChannelList;
    uint16_t profileCount;
    uint16_t activeProfileId;
    std::map<uint16_t, ProfileConfig *> profiles;  // Profile ID and its Configuration with ID's starting from 1.
    ZoneConfig(Zones *p)
        : parent(p), isIntraI2S(false), intraI2SChannelCount(0), profileCount(1), activeProfileId(1) {}
    ~ZoneConfig() {
        for (auto it = profiles.begin(); it != profiles.end(); it++) {
            delete (it->second);
        }
        profiles.clear();
        parent = nullptr;
    }
};

struct Zones {
    IOEventsHandler *io_evnt;
    bool isZoneCfgEnabled;
    uint16_t zoneCount;
    std::map<uint16_t, ZoneConfig *> zoneList;  // Zone ID and its Configuration with ID's starting from 1.
    Zones(IOEventsHandler *p)
        : io_evnt(p), zoneCount(0), isZoneCfgEnabled(false) {}
    ~Zones() {
        for (auto it = zoneList.begin(); it != zoneList.end(); it++) {
            delete (it->second);
        }
        zoneList.clear();
        io_evnt = nullptr;
    }
};

typedef struct PADeviceSampleSpec_ {
    std::string format_;
    uint32_t rate_;
    uint8_t channels_;
} PADeviceSampleSpec;



/* Structure for format info in Audio_manager */
typedef struct {
    std::string encoding_format_;
    std::string format_proplist_;
} am_format_info_t;


typedef struct PASourceDeviceInfo_ {
    pa_threaded_mainloop *mainloop_;
    std::string name_;
    uint32_t id_;
    PADeviceSampleSpec sample_spec_;
    std::vector<am_format_info_t> format_info_;
    uint8_t channels_;
    std::vector<std::string> channel_map_;
    uint64_t buffer_size_ = UINT64_MAX;
    pa_source_state_t state_;
    uint32_t card_;
    uint32_t owner_module_;
} PASourceDeviceInfo;

typedef struct PASinkDeviceInfo_ {
    //Currenly using only sink device name. we can add some more in future if needed.
    std::string name_;
} PASinkDeviceInfo;

class IOEventsHandler {
 public:
    IOEventsHandler(adk::audiomanager::IAudioManager &, DeviceController &device_controller);
    ~IOEventsHandler();
    void Init();
    void Deinit();
    void AddIPCListeners();

    void SourceUpdated();
    void SinksUpdated();
    void LatencyLevelUpdated(adk::audiomanager::LatencyLevel level);
    bool RegisterZonesObject();
    bool RegisterZoneConfigObject(uint16_t zone_id);
    void RegisterProfileConfigObject(uint16_t zone_id);
    void UpdateProfileConfig(uint16_t zone_id);
    void UpdateUserConfig(uint16_t zone_id);
    void EnableIntraI2S(uint16_t zone_id);
    void LoadZoneConfig();
    ChannelConfigInfo *GetActiveProfileConfiguration(uint16_t zone_id);
    ChannelConfigInfo *GetActiveUserConfiguration(uint16_t zone_id);
    bool IsZoneCfgEnabled();
    uint16_t GetZoneCount();
    bool IsIntraI2SEnabled(uint16_t zone_id);
    uint16_t GetIntraI2SChannelCount(uint16_t zone_id);
    std::vector<std::string> GetIntraI2SChannelList(uint16_t zone_id);
    void PASourceDeviceAdded(std::shared_ptr<PASourceDeviceInfo> pa_si);
    void PASourceDeviceUpdated(std::shared_ptr<PASourceDeviceInfo> pa_si);
    void PASourceDeviceRemoved(uint32_t id);
    void PASinkDeviceAdded(std::shared_ptr<PASinkDeviceInfo> pa_sink);
    void SetSourceEvent(std::string source_event);

    void PADelayUpdated();
    void UserLatencyUpdated();
    void StopPlaybackOfActivePlayer(std::string unique_name, std::string player_name);
    void EmitPropertyChangedSignalOnSessionBus(std::string property);
    void SinkInfoUpdated(std::string sink_name, std::string value_changed);

    void PASourceChannelStatusUpdate(const char *src_name, const uint8_t *value_array,
        size_t array_size);
    void PauseBTSource();
    void EmitSinksRoleMapping();
    void EmitDriftValue();
 private:
    adk::audiomanager::IAudioManager &audio_manager_;
    DeviceController &device_controller_;

    //Zone and Channel Configuration private data
    Zones *zone_controller;
    std::string zone_obj_path;
    std::string profile_obj_path;

    sd_bus *dbus_conn_ = NULL, *sys_bus_ = NULL;
    std::mutex *session_bus_mtx_ = NULL, *sys_bus_mtx_ = NULL;

    static int property_get_available_sources(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_get_available_sinks(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_get_selected_source(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_set_selected_source(sd_bus *bus, const char *path, const char *interface,
         const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_get_selected_sinks(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_set_sinks(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_set_userconfig(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_get_pa_delay(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_get_active_clock(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int method_set_bt_src_sink_input_mute(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int method_pa_src_list(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int method_pa_src_device_info(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int method_set_sink_delay(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);
    static int method_set_source(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);
    static int method_set_pa_src_csi_mask(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int method_set_pa_sink_csi(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);
    static int property_get_user_latency(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_set_user_latency(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_get_current_e2e_latency(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int method_set_participation_flag(sd_bus_message *msg, void *userdata, sd_bus_error *ret_error);
    static int method_get_participation_flag(sd_bus_message *msg, void *userdata, sd_bus_error *ret_error);
    static int method_get_network_latency(sd_bus_message *msg, void *userdata, sd_bus_error *ret_error);
    static int method_set_network_latency(sd_bus_message *msg, void *userdata, sd_bus_error *ret_error);
    static int method_get_role_min_latency(sd_bus_message *msg, void *userdata, sd_bus_error *ret_error);
    static int property_get_sinks_role_mapping(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_get_current_drift_value(sd_bus *bus, const char *path,
        const char *interface, const char *property, sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    /* live source service related */
    static int livesource_interface_added_cb(sd_bus_message *msg, void *userdata,
        sd_bus_error *err);
    bool IsLiveSourceServiceRunning();
    void SupportedSourcesUpdated();
    void UpdateSupportedSourcesInfo(sd_bus_message *msg);
    static int method_update_split_mode(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);
    static int method_set_card_profile_by_index(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int method_update_bt_switch(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);

    void HandleSourceSet(const AdkMessage &command);
    void HandleSourceNext(const AdkMessage &command);
    void HandleSourcePrev(const AdkMessage &command);

    static int property_get_latency_level(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_set_latency_level(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);

    static int GetSinkInfo(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);

    static int SetSinkVolume(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);
    static int SetSinkInputMute(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);
    static int SetSinkMute(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);
    static int SetSinkPort(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);
};
#endif  //AUDIOMANAGER_SRC_DEVICE_IOEVENTS_HANDLER_H_
