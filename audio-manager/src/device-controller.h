/*
 * Copyright (c) 2018, 2019, The Linux Foundation. All rights reserved.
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
 *  @file    device-controller.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef AUDIOMANAGER_SRC_DEVICE_CONTROLLER_H_
#define AUDIOMANAGER_SRC_DEVICE_CONTROLLER_H_

#include <pulse/pulseaudio.h>
#include <list>
#include <tuple>

#include "adk/mediaplayer.h"
#include "audio-manager.h"
#include "device-arm-loopback.h"
#include "device-dsp-loopback.h"
#include "device-ioevents-handler.h"

static constexpr const char kSourceListCount[] = "audio.manager.sources_list.count";
static constexpr const char kSourceList[] = "audio.manager.sources_list";
static constexpr const char kSourceName[] = "source_name";
static constexpr const char kSourceValue[] = "source_value";
static constexpr const char kSelectedSource[] = "audio.manager.selected_source";
static constexpr const char kSinkListCount[] = "audio.manager.sinks_list.count";
static constexpr const char kSinkList[] = "audio.manager.sinks_list";
static constexpr const char kSinkName[] = "sink_name";
static constexpr const char kSinkValue[] = "sink_value";
static constexpr const char kSelectedSinksCount[] = "audio.manager.selected_sinks.count";
static constexpr const char kSelectedSinks[] = "audio.manager.selected_sinks";
static constexpr const char kSelectedSinkName[] = "selected_sink_name";
static constexpr const char kAutoBtSwitch[] = "audio.manager.auto_bt_switch";
static constexpr const char kIsDtsDolby[] = "audio.manager.dolby_dts";
static constexpr const char kBtProxySinkName[] = "bt_proxy";

enum class BtMode {
    UNKNOWN,
    SPLIT,
    NON_SPLIT
};

enum class LoopbackMode {
    ARM = 0,
    DSP,
};

class DeviceController : public adk::audiomanager::IController {
 public:
    DeviceController(adk::audiomanager::IAudioManager &audio_manager);
    ~DeviceController();

    virtual void AddListeners();
    virtual void AddSender();
    virtual void Init();
    virtual void Deinit();

    pa_context *GetPAContext();
    pa_threaded_mainloop *GetPAMainloop();

    std::list<std::string> &GetSupportedSources();
    std::list<std::string> &GetSupportedSinks();
    std::string GetSelectedSource();
    std::list<std::string> &GetSelectedSinks();
    std::string GetBluetoothSourceDevice();
    void UpdateSource(std::string src_name);
    void UpdateSinks(std::list<std::string> &snk_names);
    void UpdateSourceOnPlayerChangedEvt(std::shared_ptr<adk::audiomanager::EventMsg> msg);
    void HandleBtSourcePlayResumedEvent(std::shared_ptr<adk::audiomanager::EventMsg> msg);
    void HandleSplitModeStatusEvent(std::shared_ptr<adk::audiomanager::EventMsg> msg);
    void SetBtSinkVolume(std::shared_ptr<adk::audiomanager::EventMsg> msg);
    void SetBtSinkMuteStatus(std::shared_ptr<adk::audiomanager::EventMsg> msg);
    void UpdateQahwConfiguration();
    void UpdateHWChannelConfig(ChannelConfigInfo *config, uint16_t zone_id);
    void UpdateUserChannelConfig(ChannelConfigInfo *config, uint16_t zone_id);
    void UpdateIntraI2SChannelConfig(uint16_t zone_id);
    bool IsLatencyLevelValid(adk::audiomanager::LatencyLevel level);
    void SetLatencyLevel(adk::audiomanager::LatencyLevel level);
    adk::audiomanager::LatencyLevel GetLatencyLevel();
    std::string GetQahwSinkName(adk::audiomanager::LatencyLevel level);
    void GetPASourcesList(std::shared_ptr<PASourceDeviceInfo> pa_si);
    void GetPASourceDeviceInfo(std::string name, std::shared_ptr<PASourceDeviceInfo> pa_si);
    std::unique_ptr<adk::MediaPlayer> AcquirePlayer(std::string src_name);
    void ReleasePlayer(std::unique_ptr<adk::MediaPlayer> player);
    void OnPAConnection();

 private:
    adk::audiomanager::IAudioManager &audio_manager_;
    IOEventsHandler io_event_handler_;

#ifdef HAVE_SYSTEMD
    sd_bus *dbus_conn_;
    sd_bus_slot *slot_;
#endif

    uint32_t sources_cnt_;
    uint32_t sinks_cnt_;
    uint32_t selected_sinks_cnt_;
    std::list<std::string> sources_;
    std::list<std::string> sinks_;

    std::string selected_source_;
    std::list<std::string> selected_sinks_;
    std::map<std::string, std::list<std::string>> groups_;

    std::unique_ptr<adk::MediaPlayer> player_;

    std::string bt_snk_name_;
    uint32_t bt_snk_id_ = PA_INVALID_INDEX;
    pa_sink_state bt_snk_state_ = PA_SINK_INVALID_STATE;
    std::tuple<uint32_t, std::string> bt_snk_card_info_;  //id, active profile name

    std::string bt_src_name_;
    uint32_t bt_src_id_ = PA_INVALID_INDEX;
    uint32_t bt_src_card_id_ = PA_INVALID_INDEX;
    uint32_t bt_src_module_id_ = PA_INVALID_INDEX;
    uint32_t bt_src_sink_input_id_ = PA_INVALID_INDEX;
    int bt_src_sink_input_muted = 0;
    int player_changed_event_key;
    int bt_src_unmuted_event_key;
    int split_mode_event_key;
    int update_bt_sink_volume_event_key;
    int update_bt_sink_mute_status_event_key;
    double bt_snk_volume;

    //Static Configurations
    BtMode bt_mode_;
    bool isDtsDolby_;
    bool is_auto_switch_;

    //Runtime Configurations
    bool isAllplay_;

    /// Pulse audio specific members
    pa_threaded_mainloop *mainloop_ = NULL;
    pa_mainloop_api *mainloop_api_ = NULL;
    uint32_t bt_discover_id_ = PA_INVALID_INDEX;
    pa_context *context_ = NULL;

    bool bPAReady_ = false;
    int default_sink_id = 0;

    std::map<uint32_t, std::string> cards_;  //id, activeprofile

    LoopbackMode active_mode_;
    DSPLoopback dsp_loopback_;
    ARMLoopback arm_loopback_;

    int bt_proxy_sink_id_ = PA_INVALID_INDEX;
    int bt_proxy_sink_input_id_ = PA_INVALID_INDEX;
    int bt_remap_owner_id_ = PA_INVALID_INDEX;

    //latency configuration
    adk::audiomanager::LatencyLevel latency_level_ = adk::audiomanager::LatencyLevel::LOW;

    uint32_t user_config_remap_module_id = PA_INVALID_INDEX;
    uint32_t downmix_remap_module_id = PA_INVALID_INDEX;

    bool PAInit();
    void PAQuit(int ret = 0);
    int PARun();

    void SetUpPADefaults();
    void LoadSinkGraph();
    void WaitForPAOperationComplete(pa_operation *o);
    void MoveSinkInput(std::string sink_name);

    LoopbackMode PredictForSource(std::string src_name);
    LoopbackMode PredictForSinks(std::list<std::string> &snk_names);

    void BluetoothSinkDeviceAdded(std::string bt_snk_name, uint32_t index, uint32_t card);
    void BluetoothSinkDeviceSuspended(std::string bt_snk_name, uint32_t index);
    void BluetoothSinkDeviceRemoved(std::string bt_snk_name, uint32_t index);

    void BluetoothSourceDeviceAdded(std::string bt_src_name, uint32_t index, uint32_t card);
    void BluetoothSourceDeviceRemoved(std::string bt_src_name, uint32_t index);

    // These are members so they have access to private members
    static void context_state_callback(pa_context *c, void *userdata);
    static void pa_simple_cb(pa_context *c, int success, void *userdata);
    static void pa_subscribe_cb(pa_context *c, pa_subscription_event_type_t t, uint32_t idx, void *userdata);
    static void pa_sink_new_cb(pa_context *c, const pa_sink_info *si, int eol, void *userdata);
    static void pa_sink_change_cb(pa_context *c, const pa_sink_info *si, int eol, void *userdata);
    static void pa_src_new_cb(pa_context *c, const pa_source_info *si, int eol, void *userdata);
    static void pa_src_change_cb(pa_context *c, const pa_source_info *si, int eol, void *userdata);
    static void pa_module_new_cb(pa_context *c, const pa_module_info *si, int eol, void *userdata);
    static void pa_module_change_cb(pa_context *c, const pa_module_info *si, int eol, void *userdata);
    static void pa_sink_input_new_cb(pa_context *c, const pa_sink_input_info *si, int eol, void *userdata);
    static void pa_sink_input_change_cb(pa_context *c, const pa_sink_input_info *si, int eol, void *userdata);
    static void pa_card_new_cb(pa_context *c, const pa_card_info *si, int eol, void *userdata);
    static void pa_card_change_cb(pa_context *c, const pa_card_info *si, int eol, void *userdata);
    static void pa_src_output_new_cb(pa_context *c, const pa_source_output_info *si, int eol, void *userdata);
    static void pa_src_output_change_cb(pa_context *c, const pa_source_output_info *si, int eol, void *userdata);
    static void load_module_cb(pa_context *c, uint32_t idx, void *userdata);
    static void load_module_cb1(pa_context *c, uint32_t idx, void *userdata);
    static void load_module_cb2(pa_context *c, uint32_t idx, void *userdata);
    static void load_module_user_config_remap(pa_context *c, uint32_t idx, void *userdata);
    static void load_module_downmix_remap(pa_context *c, uint32_t idx, void *userdata);
    static void unload_module_user_config_remap(pa_context *c, int success, void *userdata);
    static void unload_module_downmix_remap(pa_context *c, int success, void *userdata);
    static void get_sink_info_cb(pa_context *c, const pa_sink_info *i, int eol, void *userdata);
    static void get_sink_input_info_cb(pa_context *c, const pa_sink_input_info *i, int eol, void *userdata);
    static void get_sink_volume_callback(pa_context *c, const pa_sink_info *i, int eol, void *userdata);
    static void get_src_info_list_cb(pa_context *c, const pa_source_info *i, int eol, void *userdata);
    static void get_src_info_by_name_cb(pa_context *c, const pa_source_info *i, int eol, void *userdata);
};

#endif  // AUDIOMANAGER_SRC_DEVICE_CONTROLLER_H_
