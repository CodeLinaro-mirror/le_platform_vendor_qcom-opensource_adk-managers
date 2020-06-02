/*
 * Copyright (c) 2018-2020, The Linux Foundation. All rights reserved.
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
static constexpr const char kSelectedSinks[] = "audio.manager.selected_sinks";
static constexpr const char kSelectedSinkName[] = "selected_sink_name";
static constexpr const char kAutoBtSwitch[] = "audio.manager.auto_bt_switch";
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

static constexpr const char kPulseAudioConnectionName[] = "org.pulseaudio.Server";
static constexpr const char kPulseAudioCoreObjectPath[] = "/org/pulseaudio/core1";
static constexpr const char kPulseAudioQAHWPrimaryObjectPath[] = "/org/pulseaudio/ext/qahw/primary";
static constexpr const char kPulseAudioCoreInterfaceName[] = "org.PulseAudio.Core1";
static constexpr const char kPulseAudioQAHWModuleInterfaceName[] = "org.PulseAudio.Ext.Qahw.Module";
static constexpr const char kPulseAudioQAHWSourceInterfaceName[] = "org.PulseAudio.Ext.Qahw.Source";

//Object path is provided via <kPulseAudioQAHWPrimaryObjectPath>
//Interface name is provided via <kPulseAudioQAHWModuleInterfaceName>
static constexpr const char kClockSetParamsAsyncDoneSignal[] = "SetParamsAsyncEventDone";
static constexpr const char kClockSetParamsAsyncDoneSignalName[] = "org.PulseAudio.Ext.Qahw.Module.SetParamsAsyncEventDone";

static constexpr const char kLoopBackAppHdmiArgumentsFilePath[] = "/tmp/loop_back_app-hdmi_args";
static constexpr const char kLoopBackAppHdmiArgumentsArg1[] = "ARG1=--sink-name=offload-low-latency";

static constexpr const char kLoopbackMode[] = "audio.manager.loopback_mode";
static constexpr const char kIsLiveSourceService[] = "audio.manager.livesource_service";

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
    void SetPropertiesFromDB();
    bool IsSourceAlreadySet(std::string src_name, std::string clock_type = kClockInternal, uint64_t clock_frequency = 0);
    bool IsClockSwitchRequired(std::string src_name, std::string clock_type = kClockInternal, uint64_t clock_frequency = 0);
    void UpdateSource(std::string src_name, std::string clock_type = kClockInternal, uint64_t clock_frequency = 0, bool src_from_mcu = false);
    void UpdateSinks(std::list<std::string> &snk_names);
    void UpdateSourceOnPlayerChangedEvt(std::shared_ptr<adk::audiomanager::EventMsg> msg);
    void HandleBtSourcePlayResumedEvent(std::shared_ptr<adk::audiomanager::EventMsg> msg);
    void HandleSplitModeStatusEvent(std::shared_ptr<adk::audiomanager::EventMsg> msg);
    void HandleBtOutputControlEvent(std::shared_ptr<adk::audiomanager::EventMsg> msg);
    void SetBtSinkVolume(std::shared_ptr<adk::audiomanager::EventMsg> msg);
    void SetBtSinkMuteStatus(std::shared_ptr<adk::audiomanager::EventMsg> msg);
    void SetHDMISinkPort();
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
    void OnBTSinkDelayUdpate(std::shared_ptr<adk::audiomanager::EventMsg> msg);
    void OnGSTPipelineDelayUpdate(std::shared_ptr<adk::audiomanager::EventMsg> msg);
    void SinkGraphDelayUpdate(uint64_t delay);
    void UpdateSinkDelay(std::string snk_name, uint64_t delay);
    void UpdateTTPOffsetToLiveSources();
    void UpdateTTPOffset(std::string pa_src_name);
    uint64_t GetSinkGraphDelay();
    std::string GetQahwSourceName(std::string src_name);
    bool IsLiveTTPSource(std::string src_name);
    void UpdateClockParams(std::string clock_type, uint64_t clock_frequency);
    void OnClockSwitchDone(void* user_data);
    std::string GetActiveClockType();
    bool IsSourceSupported(std::string source);

 private:
    adk::audiomanager::IAudioManager &audio_manager_;
    IOEventsHandler io_event_handler_;

    uint32_t sources_cnt_;
    uint32_t sinks_cnt_;
    uint32_t selected_sinks_cnt_;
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
    uint32_t bt_src_module_id_ = PA_INVALID_INDEX;
    uint32_t bt_src_sink_input_id_ = PA_INVALID_INDEX;
    int bt_src_sink_input_muted = 0;
    int player_changed_event_key;
    int bt_src_unmuted_event_key;
    int split_mode_event_key;
    int update_bt_sink_volume_event_key;
    int update_bt_sink_mute_status_event_key;
    int bt_sink_delay_update_event_key;
    int gst_delay_update_event_key;
    int bt_output_control_event_key;
    double bt_snk_volume;
    bool bt_snk_audio_disabled = false;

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

    uint32_t hdmi_snk_id_ = PA_INVALID_INDEX;  // actual hdmi sink index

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
    uint64_t snk_graph_delay_ = DEFAULT_SINK_GRAPH_DELAY_IN_MS;
    std::map<std::string, LiveSrcInfo> live_src_;  // Temporary change. Need to re-visit.
    std::mutex latency_mtx_;
    std::map<std::string, uint64_t> gst_pipeline_delay_{
        {std::string{"regular-linein"}, DEFAULT_PCM_PIPELINE_DELAY_IN_MS},
        {std::string{"regular-spdif-in"}, DEFAULT_SPDIF_PCM_PIPELINE_DELAY_IN_MS},
        {std::string{"regular-hdmi-in"}, DEFAULT_HDMI_PCM_PIPELINE_DELAY_IN_MS},
        {std::string{"regular-hdmi-arc"}, DEFAULT_HDMI_PCM_PIPELINE_DELAY_IN_MS},
        {std::string{"iec61937-spdif-in"}, DEFAULT_SPDIF_IEC_PIPELINE_DELAY_IN_MS},
        {std::string{"iec61937-hdmi-in"}, DEFAULT_HDMI_IEC_PIPELINE_DELAY_IN_MS},
        {std::string{"iec61937-hdmi-arc"}, DEFAULT_HDMI_ARC_IEC_PIPELINE_DELAY_IN_MS}};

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

    void HdmiSinkDeviceAdded(std::string hdmi_snk_name, uint32_t index);
    void HdmiSinkDeviceRemoved(uint32_t index);

    // These members are to handle signals from pulse audio
    int StartListenForPASignal(sd_bus *dbus_conn, const char *obj_path, const char *sig_name);
    int StopListenForPASignal(sd_bus *dbus_conn, const char *sig_name);
    void InitListeningForPASignals();
    void DeInitListeningForPASignals();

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
};

#endif  // AUDIOMANAGER_SRC_DEVICE_CONTROLLER_H_
