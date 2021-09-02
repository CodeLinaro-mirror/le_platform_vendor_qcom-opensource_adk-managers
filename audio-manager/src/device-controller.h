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
 *  @file    device-controller.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef AUDIOMANAGER_SRC_DEVICE_CONTROLLER_H_
#define AUDIOMANAGER_SRC_DEVICE_CONTROLLER_H_

#include <pulse/pulseaudio.h>
#include <string.h>
#include <algorithm>
#include <list>
#include <mutex>
#include <tuple>
#include <set>

#include "adk/mediaplayer.h"
#include "audio-manager.h"
#include "device-arm-loopback.h"
#include "device-dsp-loopback.h"
#include "device-ioevents-handler.h"
#include "pa-sink-graph.h"

#define DEFAULT_PCM_PIPELINE_DELAY_IN_MS 40
#define DEFAULT_HDMI_PCM_PIPELINE_DELAY_IN_MS 40
#define DEFAULT_SPDIF_PCM_PIPELINE_DELAY_IN_MS 30
#define DEFAULT_HDMI_IEC_PIPELINE_DELAY_IN_MS 80
#define DEFAULT_HDMI_ARC_IEC_PIPELINE_DELAY_IN_MS 40
#define DEFAULT_SPDIF_IEC_PIPELINE_DELAY_IN_MS 40
#define DEFAULT_SINK_GRAPH_DELAY_IN_MS 20

#define DBUS_PROP_CLOCK "Clock"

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
static constexpr const char kIsDtsDolby[] = "audio.manager.dolby_dts";
static constexpr const char kBtProxySinkName[] = "bt_proxy";
static constexpr const char kHdmiTxProxySinkName[] = "hdmi_proxy";
static constexpr const char kOffloadHdmiSinkName[] = "offload-hdmi-out";
static constexpr const char kHdmiRemapProxyName[] = "hdmi_proxy_remap";
static constexpr const char kExtMClock[] = "audio.manager.external_mclock_enabled";
static constexpr const char kSetSourceNotSupported[] = "Not Supported";
static constexpr const char kSetSourceFailed[] = "Failed";
static constexpr const char kSetSourceSuccessful[] = "Successful";
static constexpr const char kClockExternal[] = "external";
static constexpr const char kClockInternal[] = "internal";

static constexpr const char kOffloadSpdifOptical[] = "offload-spdif-out-optical-ttp";
static constexpr const char kRemapSpdifOptical[] = "spdif_optical_remap";
static constexpr const char kOffloadSpdifCoaxial[] = "offload-spdif-out-coaxial-ttp";
static constexpr const char kRemapSpdifCoaxial[] = "spdif_coaxial_remap";

static constexpr const char kSinkSpeaker[] = "audio.manager.sink.0.speaker";
static constexpr const char kSinkHdmiOut[] = "audio.manager.sink.0.hdmi_out";
static constexpr const char kSinkSpdifOptical[] = "audio.manager.sink.0.spdif_optical";
static constexpr const char kSinkSpdifCoaxial[] = "audio.manager.sink.0.spdif_coaxial";
static constexpr const char kSinkBT[] = "audio.manager.sink.0.bt";
static constexpr const char kSinkMuteSpeaker[] = "audio.manager.sink_mute.0.speaker";
static constexpr const char kSinkMuteHdmiOut[] = "audio.manager.sink_mute.0.hdmi_out";
static constexpr const char kSinkMuteOptical[] = "audio.manager.sink_mute.0.spdif_optical";
static constexpr const char kSinkMuteCoaxial[] = "audio.manager.sink_mute.0.spdif_coaxial";

static constexpr const char kPulseAudioConnectionName[] = "org.pulseaudio.Server";
static constexpr const char kPulseAudioCoreObjectPath[] = "/org/pulseaudio/core1";
static constexpr const char kPulseAudioQAHWPrimaryObjectPath[] = "/org/pulseaudio/ext/qahw/primary";
static constexpr const char kPulseAudioCoreInterfaceName[] = "org.PulseAudio.Core1";
static constexpr const char kPulseAudioQAHWModuleInterfaceName[] = "org.PulseAudio.Ext.Qahw.Module";
static constexpr const char kPulseAudioQAHWSourceInterfaceName[] = "org.PulseAudio.Ext.Qahw.Source";
static constexpr const char kPulseAudioQAHWSinkInterfaceName[] = "org.PulseAudio.Ext.Qahw.Sink";

//Object path is provided via <kPulseAudioQAHWPrimaryObjectPath>
//Interface name is provided via <kPulseAudioQAHWModuleInterfaceName>
static constexpr const char kClockSetParamsAsyncDoneSignal[] = "SetParamsAsyncEventDone";
static constexpr const char kClockSetParamsAsyncDoneSignalName[] = "org.PulseAudio.Ext.Qahw.Module.SetParamsAsyncEventDone";

static constexpr const char kSPDIFRXObjectPath[] = "/org/pulseaudio/ext/qahw/port/spdif_in";
//Interface name is provided via <kPulseAudioQAHWModuleInterfaceName>
static constexpr const char kSPDIFRXChannelStatusUpdateSignal[] = "ChannelStatusUpdate";
static constexpr const char kSPDIFRXChannelStatusUpdateSignalName[] = "org.PulseAudio.Ext.Qahw.Module.ChannelStatusUpdate";
static constexpr const char kSPDIFRXSetChBitMaskMethod[] = "SetChBitMask";

static constexpr const char kPulseAudioQAHWSinkObjectPathPrefix[] = "/org/pulseaudio/ext/qahw/sink";
//Interface name is provided via <kPulseAudioQAHWSinkInterfaceName>
static constexpr const char kSPDIFTXSetChStatusInfoMethod[] = "SetChStatusInfo";

static constexpr const char kLoopBackAppHdmiArgumentsFilePath[] = "/tmp/loop_back_app-hdmi_args";
static constexpr const char kLoopBackAppHdmiArgumentsArg1[] = "ARG1=--sink-name=offload-low-latency";

static constexpr const char kLoopbackMode[] = "audio.manager.loopback_mode";
static constexpr const char kIsLiveSourceService[] = "audio.manager.livesource_service";
static constexpr const char kDbusMinimumLatencyUpdateSignal[] = "MinimumLatencyUpdate";
static constexpr const char kDbusMinimumLatencyUpdateSignalName[] = "org.PulseAudio.Ext.Latency.Sink.MinimumLatencyUpdate";
static constexpr const char kDbusMinimumLatencyUpdatePathPrefix[] = "/org/pulseaudio/ext/latency/sink";
static constexpr const char kDbusMinimumLatencyUpdatePathIntf[] = "org.PulseAudio.Ext.Latency.Sink";

// user friendly sink names
static const std::string kSpeaker = "speaker";
static const std::string kHdmiOut = "hdmi-out";
static const std::string kSpdifOptical = "spdif-optical";
static const std::string kSpdifCoaxial = "spdif-coaxial";
static const std::string kBluetooth = "bluetooth";

static const std::string kUnsupported = "UNSUPPORTED";
static const std::string kEnabled = "Enabled";
static const std::string kDisabled = "Disabled";
static const std::string kLineout = "lineout";
static const std::string kEnable = "Enable";
static const std::string kPort = "Port";
static const std::string kMute1 = "Mute";

//user friendly source names
static const std::string kHdmiIn = "hdmi-in";
static const std::string kSpdifIn = "spdif-in";
static const std::string kLineIn = "linein";
static const std::string kSrcBluetooth = "bluetooth";

enum class BtMode {
    UNKNOWN,
    SPLIT,
    NON_SPLIT
};

enum class LoopbackMode {
    ARM = 0,
    DSP,
};

typedef struct LiveSrcInfo_ {
    uint32_t index_;
    pa_source_state_t state_;
} LiveSrcInfo;

class DeviceController : public adk::audiomanager::IController {
 public:
    DeviceController(adk::audiomanager::IAudioManager &audio_manager);
    ~DeviceController();
    // NOTE: Do note change order in enum SinkID
    // add new sink ids just above ID_CNT
    enum SinkID {
        ID_SPEAKER = 0,
        ID_HDMI,
        ID_OPTICAL,
        ID_COAXIAL,
        ID_BT,
        ID_CNT // size of enum
    };

    typedef struct SinkInfo_ {
        const std::string name;
        bool enabled;
        bool muted;
        std::string port;
    } SinkInfo;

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
    void SetPropertiesFromDB();
    bool IsSourceAlreadySet(std::string src_name, std::string clock_type = kClockInternal, uint64_t clock_frequency = 0);
    bool IsClockSwitchRequired(std::string src_name, std::string clock_type = kClockInternal, uint64_t clock_frequency = 0);
    void UpdateSource(std::string src_name, std::string clock_type = kClockInternal, uint64_t clock_frequency = 0, bool src_from_mcu = false);
    void UpdateLoopbackMode();
    void UpdateSourceOnPlayerChangedEvt(std::shared_ptr<adk::audiomanager::EventMsg> msg);
    void HandleBtSourcePlayResumedEvent();
    void HandleSplitModeStatusEvent(int32_t split_mode);
    void HandleBtOutputControlEvent(bool bt_snk_audio_disabled);
    void SetBtSinkVolume(double volume);
    void SetBtSinkMuteStatus(bool mute);
    void SetCardProfileByIndex(uint32_t card, const char *profile);
    void SetAutoBtSwitch(bool auto_bt_switch);
    void SetHDMISinkPort(bool enabled);
    void UpdateQahwConfiguration();
    void UpdateHWChannelConfig(ChannelConfigInfo *config, uint16_t zone_id);
    void UpdateUserChannelConfig(ChannelConfigInfo *config, uint16_t zone_id);
    void UpdateIntraI2SChannelConfig(uint16_t zone_id);
    bool IsLatencyLevelValid(adk::audiomanager::LatencyLevel level);
    void SetLatencyLevel(adk::audiomanager::LatencyLevel level);
    adk::audiomanager::LatencyLevel GetLatencyLevel();
    std::string GetQahwSinkName(adk::audiomanager::LatencyLevel level);
    std::map<std::string, uint32_t> GetPASourcesList();
    void GetPASourceDeviceInfo(std::string name, std::shared_ptr<PASourceDeviceInfo> pa_si);
    std::unique_ptr<adk::MediaPlayer> AcquirePlayer(std::string src_name);
    void ReleasePlayer(std::unique_ptr<adk::MediaPlayer> player);
    void OnPAConnection();
    void OnGSTPipelineDelayUpdate(std::shared_ptr<adk::audiomanager::EventMsg> msg);
    void SinkGraphDelayUpdate(uint64_t delay);
    void UserLatencyUpdate(uint64_t latency);
    void UpdateSinkDelay(std::string snk_name, uint64_t delay);
    void UpdateTTPOffsetToLiveSources();
    void UpdateTTPOffset(std::string pa_src_name);
    uint64_t GetSinkGraphDelay();
    uint64_t GetUserLatency();
    std::string GetQahwSourceName(std::string src_name);
    bool IsLiveTTPSource(std::string src_name);
    void UpdateClockParams(std::string clock_type, uint64_t clock_frequency);
    void OnClockSwitchDone(void* user_data);
    std::string GetActiveClockType();
    bool IsSourceSupported(std::string source);
    // Get sink index by its name
    uint32_t GetSinkIndex(std::string snk_name);
    int SetPAMethodCallForBytesArray(const char *obj_path, const char *iface_path,
            const char *method_name, const uint8_t *value, size_t length);

    void LoadUserConfig();
    void UnloadUserConfig();

    void LoadSpdifOptical();
    void UnloadSpdifOptical();
    void LoadSpdifCoaxial();
    void UnloadSpdifCoaxial();

    std::vector<SinkInfo> GetSinksInfo();
    SinkInfo GetSinkInfoByName(std::string sink_name);
    // optinal parameter flag to be use by InitializeSinks to bypass certain check
    void SetSinkEnable(std::string sink_name, bool value, bool flag = false);
    void SetSinkMute(std::string sink_name, bool value, bool flag = false);
    void SetSinkPort(std::string sink_name, std::string value, bool flag = false);
    // use IsSinkSupported before performing any operation on sink.
    bool IsSinkSupported(std::string sink_name);
    // GetSinkID should called after IsSinkSupported to avoid dereferencing
    // vector with -1.
    int GetSinkID(std::string sink_name);
    // Note: We never want to update Unsupported sink set by OEM, since it might
    // lead to loss of OEM configuration of Unsupported sink.
    void SaveSinkInfo(std::string sink_name, std::string flag);

    bool IsLiveSourceServiceConfigured();
    void SetSupportedSources(std::vector<std::string> sources);

    void StartListenforMinimumLatenyUpdateSignal(uint32_t sink_index);
    void StopListenforMinimumLatenyUpdateSignal(uint32_t sink_index);
    void OnTTPOffsetUpdate(std::shared_ptr<adk::audiomanager::EventMsg> msg);
    void OnDriftValueUpdate(std::shared_ptr<adk::audiomanager::EventMsg> msg);
    bool SetUserLatency(uint64_t user_latency);
    uint64_t GetCurrentE2ELatency();
    bool SetRoleParticipation(const std::string &role, bool flag);
    bool GetRoleParticipation(const std::string &role);
    bool SetNetworkLatency(const std::string &sink_name, uint64_t latency);
    bool GetNetworkLatency(const std::string &sink_name, uint64_t* latency);
    uint64_t GetRoleMinLatency(const std::string &role_name);
    std::set<std::string> GetRoleSinks(const std::string &role);
    std::list<std::string> GetRoles();
    void RoleParticipationUpdated();
    std::string GetCurrentActivePlayerUniqueName();

 private:
    adk::audiomanager::IAudioManager &audio_manager_;
    IOEventsHandler io_event_handler_;

    // user_config_remap settings
    std::string modarg_;

    // NOTE: Maintain order of enum SinkID in sinks_info_
    // These default values are in sync with pulse-graph initialization for supported sinks
    std::vector<SinkInfo> sinks_info_{
    //   sink_name,       enabled, muted, port
        {kSpeaker,        true,    false, "speaker"},
        {kHdmiOut,        true,    false, "NA"},
        {kSpdifOptical,   true,    false, "NA"},
        {kSpdifCoaxial,   true,    false, "NA"},
        {kBluetooth,      true,    false, "NA"}
    };
    // stores input values to make available in callback functions
    bool input_mute_;

    uint32_t sources_cnt_;
    uint32_t sinks_cnt_;
    uint32_t selected_sinks_cnt_;
    std::mutex m_mutex_sources_info_;
    std::list<std::string> sources_;
    std::list<std::string> sinks_;

    std::string selected_source_;
    std::list<std::string> selected_sinks_;

    std::set<std::string> sink_wake_locks_;

    bool is_setsource_from_mcu_;
    bool updatesrc_on_startup_ = false;
    // Clock params
    bool is_ext_mclock_available_;
    std::string active_clock_type_;
    uint64_t active_clock_frequency_;
    std::string transient_clock_type_;
    uint64_t transient_clock_frequency_;

    std::unique_ptr<adk::MediaPlayer> player_;

    std::string bt_snk_name_;
    uint32_t bt_snk_id_ = PA_INVALID_INDEX;
    pa_sink_state bt_snk_state_ = PA_SINK_INVALID_STATE;
    std::tuple<uint32_t, std::string> bt_snk_card_info_;  //id, active profile name

    // Player names
    adk::audiomanager::PlayerChanged player_info_;

    std::string bt_src_name_;
    uint32_t bt_src_id_ = PA_INVALID_INDEX;
    uint32_t bt_src_card_id_ = PA_INVALID_INDEX;
    uint32_t default_sink_id_ = PA_INVALID_INDEX;
    uint32_t bt_src_sink_input_id_ = PA_INVALID_INDEX;
    std::string default_sink_name_ = " ";
    int bt_src_sink_input_muted = 0;
    int player_changed_event_key;
    int gst_delay_update_event_key;
    int ttp_offset_update_event_key;
    int drift_value_update_event_key;
    double bt_snk_volume;
    bool bt_snk_audio_disabled = false;
    bool bt_src_snk_input_unmute_requested = false;

    //Static Configurations
    BtMode bt_mode_;
    bool isDtsDolby_;
    bool is_auto_switch_;
    LoopbackMode loopback_mode_;
    bool isLiveSourceService_;

    //Runtime Configurations
    bool isAllplay_;

    /// Pulse audio specific members
    pa_threaded_mainloop *mainloop_ = NULL;
    pa_mainloop_api *mainloop_api_ = NULL;
    uint32_t bt_discover_id_ = PA_INVALID_INDEX;
    pa_context *context_ = NULL;

    bool bPAReady_ = false;
    int default_sink_id = 0;

    std::map<uint32_t, std::string> cards_;     //id, activeprofile
    std::map<std::string, uint32_t> src_list_;  //name, id

    LoopbackMode active_mode_;
    DSPLoopback dsp_loopback_;
    ARMLoopback arm_loopback_;

    bool hdmi_out_pref_ = false;
    uint32_t hdmi_remap_owner_id_ = PA_INVALID_INDEX;

    //latency configuration
    adk::audiomanager::LatencyLevel latency_level_ = adk::audiomanager::LatencyLevel::LOW;

    uint32_t bt_remap_owner_id_ = PA_INVALID_INDEX;
    uint32_t user_config_remap_module_id = PA_INVALID_INDEX;
    uint32_t downmix_remap_module_id = PA_INVALID_INDEX;

    //SinkGraph handler object
    SinkGraph snk_graph_;

    //Latency variables
    uint64_t snk_graph_delay_ = DEFAULT_SINK_GRAPH_DELAY_IN_MS * 1000;
    uint64_t user_latency_ = 0;
    std::map<std::string, LiveSrcInfo> live_src_;  // Temporary change. Need to re-visit.
    std::mutex latency_mtx_;
    std::map<std::string, uint64_t> gst_pipeline_delay_{
        {std::string{"regular-linein"}, DEFAULT_PCM_PIPELINE_DELAY_IN_MS*1000},
        {std::string{"regular-spdif-in"}, DEFAULT_SPDIF_PCM_PIPELINE_DELAY_IN_MS*1000},
        {std::string{"regular-hdmi-in"}, DEFAULT_HDMI_PCM_PIPELINE_DELAY_IN_MS*1000},
        {std::string{"regular-hdmi-arc"}, DEFAULT_HDMI_PCM_PIPELINE_DELAY_IN_MS*1000},
        {std::string{"iec61937-spdif-in"}, DEFAULT_SPDIF_IEC_PIPELINE_DELAY_IN_MS*1000},
        {std::string{"iec61937-hdmi-in"}, DEFAULT_HDMI_IEC_PIPELINE_DELAY_IN_MS*1000},
        {std::string{"iec61937-hdmi-arc"}, DEFAULT_HDMI_ARC_IEC_PIPELINE_DELAY_IN_MS*1000}};

    // CSI signal required?
    bool is_csi_signal_needed_ = false;

    bool is_server_info_available_ = false;

    bool PAInit();
    void PAQuit(int ret = 0);
    int PARun();

    void SetUpPADefaults();
    void LoadSinkGraph();
    void WaitForPAOperationComplete(pa_operation *o);
    void ReloadBTRemapModule(std::string sink_name);
    void ReloadHDMIRemapModule(std::string sink_name);

    LoopbackMode PredictForSource(std::string src_name);
    LoopbackMode PredictForSinks(std::list<std::string> &snk_names);

    void BluetoothSinkDeviceAdded(std::string bt_snk_name, uint32_t index, uint32_t card);
    void BluetoothSinkDeviceSuspended(std::string bt_snk_name, uint32_t index);
    void BluetoothSinkDeviceRemoved(std::string bt_snk_name, uint32_t index);

    void BluetoothSourceDeviceAdded(std::string bt_src_name, uint32_t index, uint32_t card);
    void BluetoothSourceDeviceRemoved(std::string bt_src_name, uint32_t index);

    void HdmiSinkDeviceAdded(std::string hdmi_snk_name);
    void HdmiSinkDeviceRemoved();

    void InitializeSinks();
    void SetMuteSpdifOptical(bool value);
    void SetMuteSpdifCoaxial(bool value);
    void SetMuteSpeaker(bool value);
    void SetMuteHdmi(bool value);
    bool SetPortHdmi(std::string value);

    // These members are to handle signals from pulse audio
    int StartListenForPASignal(sd_bus *dbus_conn, const char *obj_path, const char *sig_name);
    int StopListenForPASignal(sd_bus *dbus_conn, const char *sig_name);
    void InitListeningForPASignals();
    void DeInitListeningForPASignals();
    static int on_spdif_in_csi_update_cb(sd_bus_message *m, void *userdata, sd_bus_error *err);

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
    static void load_module_bt_proxy_remap_cb(pa_context *c, uint32_t idx, void *userdata);
    static void unload_module_bt_proxy_remap_cb(pa_context *c, int success, void *userdata);
    static void load_module_hdmi_proxy_remap_cb(pa_context *c, uint32_t idx, void *userdata);
    static void unload_module_hdmi_proxy_remap_cb(pa_context *c, int success, void *userdata);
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
    static void get_server_info_cb(pa_context *c, const pa_server_info *i, void *userdata);
    static int on_clock_switch_cb(sd_bus_message *m, void *userdata, sd_bus_error *err);
    //Callback method to handle async call to QAHW to switch the clock
    static int update_clock_params_cb(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);

    static void load_module_spdif_optical_remap_cb(pa_context *c, uint32_t idx, void *userdata);
    static void unload_module_spdif_optical_remap_cb(pa_context *c, int success, void *userdata);
    static void load_module_spdif_coaxial_remap_cb(pa_context *c, uint32_t idx, void *userdata);
    static void unload_module_spdif_coaxial_remap_cb(pa_context *c, int success, void *userdata);

    static void speaker_sink_mute_cb(pa_context *c, int success, void *userdata);
    static void hdmi_sink_mute_cb(pa_context *c, int success, void *userdata);
    static void spdif_coaxial_mute_cb(pa_context *c, int success, void *userdata);
    static void spdif_optical_mute_cb(pa_context *c, int success, void *userdata);
    static void speaker_sink_port_speaker_cb(pa_context *c, int success, void *userdata);
    static void speaker_sink_port_lineout_cb(pa_context *c, int success, void *userdata);
    static int on_minimum_latency_update_cb(sd_bus_message *m, void *userdata, sd_bus_error *err);

    static int start_listen_pa_signal_cb(sd_bus_message *m, void *userdata, sd_bus_error *err);
    static int stop_listen_pa_signal_cb(sd_bus_message *m, void *userdata, sd_bus_error *err);
};

#endif  // AUDIOMANAGER_SRC_DEVICE_CONTROLLER_H_
