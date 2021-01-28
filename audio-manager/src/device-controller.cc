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

#include "device-controller.h"
#include "adk/log.h"
#include "device-ioevents-handler.h"

#include <condition_variable>
#include <regex>
#include <thread>
#include <tuple>

#include "adk/wakelock.h"

#define LOGTAG "DEVICE_CONTROLLER "
#define PA_RENDER_QUEUE_DELAY 5000
#define RECOVERY_ITERATION 5

typedef struct sink_volume_info {
    pa_threaded_mainloop *mainloop_;
    std::string name_;
    int id_;
    double volume_;
    unsigned int channels_;
    bool mute_;
} SinkVolumeInfo;

static std::string bt_src_search_pattern1, bt_src_search_pattern2;

static std::string parse_pa_property(std::string proplist, std::string key, const char *sep) {
    ADK_LOG_INFO(LOGTAG "%s key=*%s* sep=*%s* proplist=*%s*", __func__, key.c_str(), sep, proplist.c_str());
    std::string value;
    if (proplist.size()) {
        std::size_t prop_pos = proplist.find(key);
        if (prop_pos != std::string::npos) {
            std::size_t value_start_pos = prop_pos + key.size() + 2;
            std::size_t value_end_pos = proplist.find(sep, value_start_pos);
            if (value_end_pos != std::string::npos) {
                value = proplist.substr(value_start_pos, value_end_pos - value_start_pos - 1);
            } else {
                value = proplist.substr(value_start_pos);
                value.erase(value.end() - 1, value.end());
            }
        }
    }
    return value;
}

static std::list<std::string> parse_pa_sink_slaves(std::string proplist, const char *sep) {
    std::list<std::string> s_list;
    std::string slaves;
    std::string master_key = "device.master_device =";
    std::string slaves_key = "combine.slaves =";
    std::string prop_key;
    std::string word;
    if (proplist.size()) {
        if ((proplist.find(master_key) != std::string::npos) || (proplist.find(slaves_key) != std::string::npos)) {
            prop_key = (proplist.find(master_key) != std::string::npos) ? master_key : slaves_key;
            slaves = parse_pa_property(proplist, prop_key, sep);
            ADK_LOG_INFO(LOGTAG "%s slaves:%s", __func__, slaves.c_str());

            for (auto x : slaves) {
                if (x == ',') {
                    s_list.push_back(word);
                    word.clear();
                } else {
                    word = word + x;
                }
            }
            s_list.push_back(word);
        }
    }

    return s_list;
}

static void simple_callback(pa_context *c, int success,
    void *userdata) {
    if (!success)
        ADK_LOG_ERROR(LOGTAG "Failure: %s\n", pa_strerror(pa_context_errno(c)));
    else
        ADK_LOG_INFO(LOGTAG "Success simple_callback");
}

// TO-DO: Refactor HDMI-OUT code to follow design consideration like SPDIF-OUT
void DeviceController::SetHDMISinkPort(bool enabled) {
    if ( enabled && !hdmi_out_pref_ ) {
        hdmi_out_pref_ = true;
        if (snk_graph_.GetSinkIndex(kOffloadHdmiSinkName) != PA_INVALID_INDEX) {
            ReloadHDMIRemapModule(kOffloadHdmiSinkName);
        }
    } else if ( !enabled && hdmi_out_pref_) {
        hdmi_out_pref_ = false;
        ReloadHDMIRemapModule(kHdmiTxProxySinkName);
    }
    ADK_LOG_INFO(LOGTAG "%s hdmi_out_pref_ = %d", __func__, hdmi_out_pref_);
}

static std::vector<am_format_info_t> get_pa_device_format_info (pa_format_info **formats) {
    std::vector<am_format_info_t> finfo;
    for (auto p = formats; *p; p++) {
        am_format_info_t format_info;
        const char *e_str = pa_encoding_to_string((*p)->encoding);
        if (e_str) {
            format_info.encoding_format_ = e_str;
        } else {
            ADK_LOG_ERROR(LOGTAG "%s Invalid format", __func__);
            break;
        }

        if ((*p)->plist) {
            char *p_str = pa_proplist_to_string_sep((*p)->plist, ",");
            if (p_str)
                format_info.format_proplist_ = p_str;
        }
        finfo.push_back(format_info);
    }
    return finfo;
}

static std::vector<std::string> get_pa_device_channel_map(const pa_channel_position_t *map, uint8_t channels) {
    std::vector<std::string> channel_map;
    for (uint8_t i = 0; i < channels; i++) {
        const char *m_str = pa_channel_position_to_string(map[i]);
        if (m_str) {
            channel_map.push_back(m_str);
        } else {
            ADK_LOG_ERROR(LOGTAG "%s Invalid channel position", __func__);
            channel_map.clear();
            break;
        }
    }
    return channel_map;
}

static void read_pa_device_info(const pa_source_info *si, std::shared_ptr<PASourceDeviceInfo> src_info) {
    src_info->name_ = si->name;
    src_info->id_ = si->index;
    src_info->sample_spec_.format_ = pa_sample_format_to_string(si->sample_spec.format);
    src_info->sample_spec_.rate_ = si->sample_spec.rate;
    src_info->sample_spec_.channels_ = si->sample_spec.channels;
    src_info->format_info_ = get_pa_device_format_info(si->formats);
    src_info->channels_ = si->channel_map.channels;
    src_info->channel_map_ = get_pa_device_channel_map(si->channel_map.map, si->channel_map.channels);
    if (si->proplist) {
        std::string value = parse_pa_property(pa_proplist_to_string_sep(si->proplist, "/"), "buffer-size =", "/");
        if (!value.empty())
            sscanf(value.c_str(), "%" SCNu64, &(src_info->buffer_size_));
        else
            src_info->buffer_size_ = UINT64_MAX;
    }
}

static int playback_on_root_sink(bool enable) {
    std::string command, file(kLoopBackAppHdmiArgumentsFilePath), sink(kLoopBackAppHdmiArgumentsArg1);
    if(enable) {
        command=command+"echo "+sink+" > "+file;
    } else {
        command=command+"echo "+" > "+file;
    }
    return system(command.c_str());
}
DeviceController::DeviceController(
    adk::audiomanager::IAudioManager &audio_manager)
    : audio_manager_(audio_manager)
    , io_event_handler_(audio_manager, *this)
    , arm_loopback_(audio_manager, *this)
    , dsp_loopback_(*this)
    , snk_graph_(this, audio_manager) {
}

void DeviceController::Init() {
    ADK_LOG_INFO(LOGTAG "DeviceController::Init");

    SetPropertiesFromDB();
    io_event_handler_.Init();
    arm_loopback_.Init();
    snk_graph_.Init(&latency_mtx_);

    isAllplay_ = true;

    auto player_changed_event_handler = std::bind(
        std::mem_fn(&DeviceController::UpdateSourceOnPlayerChangedEvt),
        this, std::placeholders::_1);
    player_changed_event_key = audio_manager_.RegisterEvent(
        adk::audiomanager::IAudioManager::Event::PlayerChanged, player_changed_event_handler);

    auto bt_source_unmute_event_handler = std::bind(
        std::mem_fn(&DeviceController::HandleBtSourcePlayResumedEvent), this,
        std::placeholders::_1);
    bt_src_unmuted_event_key = audio_manager_.RegisterEvent(
        adk::audiomanager::IAudioManager::Event::BtSourcePlayResumed,
        bt_source_unmute_event_handler);

    auto split_mode_event_handler = std::bind(
        std::mem_fn(&DeviceController::HandleSplitModeStatusEvent), this,
        std::placeholders::_1);
    split_mode_event_key = audio_manager_.RegisterEvent(
        adk::audiomanager::IAudioManager::Event::SplitModeStatus,
        split_mode_event_handler);

    auto bt_output_control_event_handler = std::bind(
        std::mem_fn(&DeviceController::HandleBtOutputControlEvent), this,
        std::placeholders::_1);
    bt_output_control_event_key = audio_manager_.RegisterEvent(
        adk::audiomanager::IAudioManager::Event::BtOutputControl,
        bt_output_control_event_handler);

    auto update_bt_sink_volume_event_handler = std::bind(std::mem_fn(&DeviceController::SetBtSinkVolume), this, std::placeholders::_1);
    update_bt_sink_volume_event_key = audio_manager_.RegisterEvent(adk::audiomanager::IAudioManager::Event::UpdateBtSinkVolume, update_bt_sink_volume_event_handler);

    auto update_bt_sink_mute_status_event_handler = std::bind(std::mem_fn(&DeviceController::SetBtSinkMuteStatus), this, std::placeholders::_1);
    update_bt_sink_mute_status_event_key = audio_manager_.RegisterEvent(adk::audiomanager::IAudioManager::Event::UpdateBtSinkMuteStatus, update_bt_sink_mute_status_event_handler);

    auto bt_sink_delay_update_event_handler = std::bind(std::mem_fn(&DeviceController::OnBTSinkDelayUdpate), this, std::placeholders::_1);
    bt_sink_delay_update_event_key = audio_manager_.RegisterEvent(adk::audiomanager::IAudioManager::Event::UpdateDelayFromRemoteSink, bt_sink_delay_update_event_handler);

    //Currently pipeline delay is only applicable for live sources and
    //media player do not support pipeline delay calculations for livesources
#if 0
    if (isLiveSourceService_) {
        auto gst_delay_update_event_handler =
                std::bind(std::mem_fn(&DeviceController::OnGSTPipelineDelayUpdate),
                        this, std::placeholders::_1);
        gst_delay_update_event_key = audio_manager_.RegisterEvent(
                adk::audiomanager::IAudioManager::Event::GSTPipelineDelayUpdate,
                gst_delay_update_event_handler);
    }
#endif

    //Start listening for PA signals
    InitListeningForPASignals();

    if (!PAInit())
        PAQuit();
    PARun();
}

void DeviceController::InitializeSinks() {
    for (uint32_t i = 0; i < sinks_info_.size(); i++) {
        SetSinkEnable(sinks_info_[i].name, sinks_info_[i].enabled, true);
        SetSinkMute(sinks_info_[i].name, sinks_info_[i].muted, true);
        SetSinkPort(sinks_info_[i].name, sinks_info_[i].port, true);
    }
}

void DeviceController::SetPropertiesFromDB() {
    ADK_LOG_INFO(LOGTAG "DeviceController::SetPropertiesFromDB");

    /// Get latency level from DB
    int level = 1;  //same as adk::audiomanager::LatencyLevel::LOW

    // Load latency level from the database only if time-stamping is disabled.
    if (!audio_manager_.IsTimestampModeEnabled()) {
        if (!audio_manager_.Load(kLatencyLevel, &level)) {
            ADK_LOG_ERROR(LOGTAG "Unable to load latency level from DB - %d\n", level);
        } else {
            ADK_LOG_INFO(LOGTAG "Loaded latency level from DB as %d\n", level);
        }
    }

    latency_level_ = static_cast<adk::audiomanager::LatencyLevel>(level);

    // Update the low-latency level sink if time-stamping is enabled.
    if (audio_manager_.IsTimestampModeEnabled()) {
        adk::audiomanager::LatencySinkNames[adk::audiomanager::LatencyLevel::LOW] =
            "offload-low-latency-ttp";
    }

    // If enabled, use livesource service or else use legacy loopback app
    if (audio_manager_.Load(kIsLiveSourceService, &isLiveSourceService_))
        ADK_LOG_INFO("LiveSourceService is %s\n", (isLiveSourceService_ ? "enabled" : "disabled"));
    else {
        ADK_LOG_INFO("Unable to load LiveSourceService value from database, default disabled\n");
        isLiveSourceService_ = false;
    }

    std::string source_name, sink_name, selected_sink_name;

#ifdef CONFIG_LSS_RESTART
    /// Get the Supported Sources from the DB as per OEM configuration
    int tmp;
    if (audio_manager_.Load(kSourceListCount, &tmp)) {
        sources_cnt_ = tmp;
        ADK_LOG_INFO(LOGTAG "Number of sources in database : %d\n", sources_cnt_);

        for (int i = 0; i < sources_cnt_; i++) {
            audio_manager_.Load(kSourceList, i, kSourceName, &source_name);
            sources_.push_back(source_name);
        }
    } else {
        ADK_LOG_INFO(LOGTAG "Unable to load sources list from database\n");
        sources_cnt_ = 5;
        sources_.push_back("none");
        sources_.push_back("hdmi-in");
        sources_.push_back("spdif-in");
        sources_.push_back("linein");
        sources_.push_back("bluetooth");
    }
#else
    if (isLiveSourceService_) {
        ADK_LOG_INFO("initialize sources list as empty\n");
        sources_cnt_ = 0;
        sources_.clear();
    } else {
        /// Get the Supported Sources from the DB as per OEM configuration
        int tmp;
        if (audio_manager_.Load(kSourceListCount, &tmp)) {
            sources_cnt_ = tmp;
            ADK_LOG_INFO(LOGTAG "Number of sources in database : %d\n", sources_cnt_);

            for (int i = 0; i < sources_cnt_; i++) {
                audio_manager_.Load(kSourceList, i, kSourceName, &source_name);
                sources_.push_back(source_name);
            }
        } else {
            ADK_LOG_INFO(LOGTAG "Unable to load sources list from database\n");
            sources_cnt_ = 5;
            sources_.push_back("none");
            sources_.push_back("hdmi-in");
            sources_.push_back("spdif-in");
            sources_.push_back("linein");
            sources_.push_back("bluetooth");
        }
    }
#endif

    // Check whether source csi update is required or not
    is_csi_signal_needed_ = IsSourceSupported("spdif-in");
    ADK_LOG_INFO(LOGTAG "Source CSI update is %s",
            ((is_csi_signal_needed_) ? "enabled" : "disabled"));

    // Check whether external mclock is enabled/disabled.
    if (audio_manager_.Load(kExtMClock, &is_ext_mclock_available_)) {
        ADK_LOG_INFO(LOGTAG "External mclock: %d", is_ext_mclock_available_);
    } else {
        ADK_LOG_INFO(LOGTAG "Unable to load external mclock from db");
        is_ext_mclock_available_ = false;
    }
    active_clock_type_ = kClockInternal;
    active_clock_frequency_ = 0;

    if (audio_manager_.Load(kSelectedSource, &selected_source_)) {
        ADK_LOG_INFO(LOGTAG "Current Selected Source Name: %s\n",
            selected_source_.c_str());
    } else {
        ADK_LOG_INFO(LOGTAG "Unable to load Current Selected Source Name from database selected_source_:none\n");
        selected_source_ = "none";
    }

    /// Get the Supported Sinks from the DB as per OEM configuration
    std::string str;

    /// Get the sinks list from the DB as per OEM configuration
    if(audio_manager_.Load(kSinkSpeaker, &str)){
        if (str != kUnsupported) {
            sinks_.push_back(kSpeaker);
            if (str == kSpeaker) {
                sinks_info_[ID_SPEAKER].enabled = true;
                sinks_info_[ID_SPEAKER].port = kSpeaker;
            } else if (str == kLineout) {
                sinks_info_[ID_SPEAKER].enabled = true;
                sinks_info_[ID_SPEAKER].port = kLineout;
            } else if (str == kDisabled) {
                sinks_info_[ID_SPEAKER].enabled = false;
            }
        }
    }

    if(audio_manager_.Load(kSinkHdmiOut, &str)){
        if(str != kUnsupported) {
            sinks_.push_back(kHdmiOut);
            if (str == kEnabled) {
                sinks_info_[ID_HDMI].enabled = true;
            } else if (str == kDisabled) {
                sinks_info_[ID_HDMI].enabled = false;
            }
        }
    }

    if(audio_manager_.Load(kSinkSpdifOptical, &str)){
        if (str != kUnsupported) {
            sinks_.push_back(kSpdifOptical);
            if (str == kEnabled) {
                sinks_info_[ID_OPTICAL].enabled = true;
            } else if (str == kDisabled) {
                sinks_info_[ID_OPTICAL].enabled = false;
            }
        }
    }

    if(audio_manager_.Load(kSinkSpdifCoaxial, &str)){
        if (str != kUnsupported) {
            sinks_.push_back(kSpdifCoaxial);
            if (str == kEnabled) {
                sinks_info_[ID_COAXIAL].enabled = true;
            } else if (str == kDisabled) {
                sinks_info_[ID_COAXIAL].enabled = false;
            }
        }
    }

    if(audio_manager_.Load(kSinkBT, &str)){
        if (str != kUnsupported) {
            sinks_.push_back(kBluetooth);
            if (str == kEnabled)
                sinks_info_[ID_BT].enabled = true;
            else if (str == kDisabled)
                sinks_info_[ID_BT].enabled = false;
        }
    }

    sinks_cnt_ = sinks_.size();

    bool boolean;
    if (audio_manager_.Load(kSinkMuteOptical, &boolean)) {
        sinks_info_[ID_OPTICAL].muted = boolean;
    }

    if (audio_manager_.Load(kSinkMuteCoaxial, &boolean)) {
        sinks_info_[ID_COAXIAL].muted = boolean;
    }

    if (audio_manager_.Load(kSinkMuteSpeaker, &boolean)) {
        sinks_info_[ID_SPEAKER].muted = boolean;
    }

    if (audio_manager_.Load(kSinkMuteHdmiOut, &boolean)) {
        sinks_info_[ID_HDMI].muted = boolean;
    }

    for(uint32_t i = 0; i < sinks_info_.size(); i++){
        if(sinks_info_[i].enabled && !IsSinkSupported(sinks_info_[i].name)) {
            selected_sinks_.push_back(sinks_info_[i].name);
        }
    }
    selected_sinks_cnt_ = selected_sinks_.size();

    /// Bt as switch is enabled or disabled.
    if (audio_manager_.Load(kAutoBtSwitch, &is_auto_switch_))
        ADK_LOG_INFO(LOGTAG "Auto Bt Switch is %s\n", (is_auto_switch_ ? "enabled" : "disabled"));
    else {
        ADK_LOG_INFO(LOGTAG "Unable to load Ato switch value from database\n");
        is_auto_switch_ = true;
    }

    // Arm loopback if dolby dts enabled or else dsp loopback
    if (audio_manager_.Load(kIsDtsDolby, &isDtsDolby_))
        ADK_LOG_INFO("Dolby dts is %s\n", (isDtsDolby_ ? "enabled" : "disabled"));
    else {
        ADK_LOG_INFO("Unable to load dolby dts value from database\n");
        isDtsDolby_ = true;
    }

    // Get loopback mode from DB
    int mode;
    if (audio_manager_.Load(kLoopbackMode, &mode)) {
        loopback_mode_ = static_cast<LoopbackMode>(mode);
        ADK_LOG_INFO(LOGTAG "Loaded loopback mode from DB as %d\n", loopback_mode_);
    } else {
        loopback_mode_ = LoopbackMode::ARM;
        ADK_LOG_ERROR(LOGTAG "Unable to read loopback mode from DB, default - %d\n",
                loopback_mode_);
    }
}

void DeviceController::Deinit() {
    audio_manager_.UnRegisterEvent(player_changed_event_key);
    audio_manager_.UnRegisterEvent(bt_src_unmuted_event_key);
    audio_manager_.UnRegisterEvent(split_mode_event_key);
    audio_manager_.UnRegisterEvent(update_bt_sink_volume_event_key);
    audio_manager_.UnRegisterEvent(update_bt_sink_mute_status_event_key);
    audio_manager_.UnRegisterEvent(bt_sink_delay_update_event_key);
    audio_manager_.UnRegisterEvent(gst_delay_update_event_key);
    audio_manager_.UnRegisterEvent(bt_output_control_event_key);
    // Unload PA's Bluetooth module that is loaded incase of Non-Split mode
    if (bt_discover_id_ != PA_INVALID_INDEX) {
        pa_threaded_mainloop_lock(mainloop_);
        pa_operation_unref(pa_context_unload_module(context_, bt_discover_id_, pa_simple_cb, NULL));
        pa_threaded_mainloop_unlock(mainloop_);
    }

    //Stop listening for PA signals
    DeInitListeningForPASignals();

    PAQuit();
    snk_graph_.Deinit();
}

void DeviceController::AddListeners() {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    // Add the Command and Status messages which are of interest to the
    // DeviceController with audio manager object
    io_event_handler_.AddIPCListeners();
}

void DeviceController::AddSender() {
}

bool DeviceController::IsLatencyLevelValid(adk::audiomanager::LatencyLevel level) {
    bool isValid = true;

    //Validate input value
    if ((level < adk::audiomanager::LatencyLevel::NORMAL) || (level > adk::audiomanager::LatencyLevel::LOW)) {
        isValid = false;
    }

    return isValid;
}

std::string DeviceController::GetQahwSinkName(adk::audiomanager::LatencyLevel level) {
    //Validate input value
    if (!IsLatencyLevelValid(level)) {
        ADK_LOG_ERROR(LOGTAG "%s Invalid latency level %d\n", __func__, level);
        return {};
    }

    return adk::audiomanager::LatencySinkNames.at(level);
}

adk::audiomanager::LatencyLevel DeviceController::GetLatencyLevel() {
    ADK_LOG_INFO(LOGTAG "%s latency level : %d\n", __func__, latency_level_);
    return latency_level_;
}

void DeviceController::SetLatencyLevel(adk::audiomanager::LatencyLevel level) {
    //Validate input value
    if (!IsLatencyLevelValid(level)) {
        ADK_LOG_ERROR(LOGTAG "%s Invalid latency level %d\n", __func__, level);
        return;
    }

    //Ignore if no change in latency level
    if (latency_level_ == level) {
        ADK_LOG_ERROR(LOGTAG "%s trying to set same latency level %d\n", __func__, level);
        return;
    }

    //update DB
    if (!audio_manager_.Save(kLatencyLevel, static_cast<int>(level))) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to save latency level as %d\n", __func__, level);
        return;
    }

    //update global value
    latency_level_ = level;

    //update sink graph
    if (io_event_handler_.IsZoneCfgEnabled()) {
        //update user_remap_config with user configuration
        uint16_t zoneCount = io_event_handler_.GetZoneCount();
        for (uint16_t i = 1; i <= zoneCount; i++) {
            UpdateUserChannelConfig(io_event_handler_.GetActiveUserConfiguration(i), i);
        }
    } else {
        //update user_remap_config only with master sink name
        UpdateUserChannelConfig(NULL, 0);
    }

    //update listeners
    io_event_handler_.LatencyLevelUpdated(level);
}

bool DeviceController::IsLiveSourceServiceConfigured() {
    return isLiveSourceService_;
}

void DeviceController::SetSupportedSources(std::vector<std::string> sources) {
    const std::lock_guard<std::mutex> lock(m_mutex_sources_info_);
    sources_.clear();
    for (const auto& iter : sources) {
        sources_.push_back(iter);
    }
    sources_cnt_ = sources_.size();
}

std::list<std::string> &DeviceController::GetSupportedSources() {
    const std::lock_guard<std::mutex> lock(m_mutex_sources_info_);
    return sources_;
}

std::list<std::string> &DeviceController::GetSupportedSinks() {
    return sinks_;
}

std::string DeviceController::GetSelectedSource() {
    return selected_source_;
}

std::list<std::string> &DeviceController::GetSelectedSinks() {
    return selected_sinks_;
}

std::vector<DeviceController::SinkInfo> DeviceController::GetSinksInfo() {
    return sinks_info_;
}


DeviceController::SinkInfo DeviceController::GetSinkInfoByName(std::string sink_name) {
    int id = GetSinkID(sink_name);
    if (id != -1) {
        return sinks_info_[id];
    }
    DeviceController::SinkInfo empty{"NA", false, false, "NA"};
    return empty;
}

bool DeviceController::IsSinkSupported(std::string sink_name) {
    if (std::find(sinks_.begin(), sinks_.end(), sink_name) != sinks_.end()) {
        return true;
    }
    return false;
}

int DeviceController::GetSinkID(std::string sink_name) {
    for (int i = 0; i < ID_CNT; i++) {
        if (sink_name == sinks_info_[i].name)
            return i;
    }
    ADK_LOG_ERROR(LOGTAG "%s sink name \"%s\" not found", __func__, sink_name);
    return -1;
}

void DeviceController::LoadSpdifOptical() {
    pa_threaded_mainloop_lock(mainloop_);
    uint32_t module_index = snk_graph_.GetSinkModuleIndex(kRemapSpdifOptical);
    ADK_LOG_INFO(LOGTAG "%s module_index %d", __func__, module_index);
    if (module_index == PA_INVALID_INDEX) {
        std::string modarg = "sink_name=" + std::string(kRemapSpdifOptical) +
        " master=" + std::string(kOffloadSpdifOptical) +
        " remix=no channels=2 channel_map=front-left,front-right";

        WaitForPAOperationComplete(pa_context_load_module(context_, "module-remap-sink",
            modarg.c_str(), load_module_spdif_optical_remap_cb, this));
    } else {
        ADK_LOG_DEBUG(LOGTAG "%s %s already loaded", __func__, kRemapSpdifOptical);
    }
    pa_threaded_mainloop_unlock(mainloop_);
}

void DeviceController::UnloadSpdifOptical() {
    pa_threaded_mainloop_lock(mainloop_);
    uint32_t module_index = snk_graph_.GetSinkModuleIndex(kRemapSpdifOptical);
    ADK_LOG_INFO(LOGTAG "%s module_index_ %d", __func__, module_index);
    if (module_index != PA_INVALID_INDEX) {
        WaitForPAOperationComplete(
            pa_context_unload_module(
                context_, module_index, unload_module_spdif_optical_remap_cb, this));
    } else {
        ADK_LOG_DEBUG(LOGTAG "%s %s already unloaded", __func__, kRemapSpdifOptical);
    }
    pa_threaded_mainloop_unlock(mainloop_);
}

void DeviceController::LoadSpdifCoaxial() {
    pa_threaded_mainloop_lock(mainloop_);
    uint32_t module_index = snk_graph_.GetSinkModuleIndex(kRemapSpdifCoaxial);
    ADK_LOG_INFO(LOGTAG "%s module_index %d", __func__, module_index);
    if (module_index == PA_INVALID_INDEX) {
        std::string modarg = "sink_name=" + std::string(kRemapSpdifCoaxial) +
         " master=" + std::string(kOffloadSpdifCoaxial) +
         " remix=no channels=2 channel_map=front-left,front-right";

        WaitForPAOperationComplete(
            pa_context_load_module(context_, "module-remap-sink",
            modarg.c_str(), load_module_spdif_coaxial_remap_cb, this));
    } else {
        ADK_LOG_DEBUG(LOGTAG "%s %s already loaded", __func__, kRemapSpdifCoaxial);
    }
    pa_threaded_mainloop_unlock(mainloop_);
}

void DeviceController::UnloadSpdifCoaxial() {
    pa_threaded_mainloop_lock(mainloop_);
    uint32_t module_index = snk_graph_.GetSinkModuleIndex(kRemapSpdifCoaxial);
    ADK_LOG_INFO(LOGTAG "%s module_index_ %d", __func__, module_index);
    if (module_index != PA_INVALID_INDEX) {
        WaitForPAOperationComplete(
            pa_context_unload_module(
                context_, module_index, unload_module_spdif_coaxial_remap_cb, this));
    } else {
        ADK_LOG_DEBUG(LOGTAG "%s %s already unloaded", __func__, kRemapSpdifCoaxial);
    }
    pa_threaded_mainloop_unlock(mainloop_);
}

void DeviceController::SaveSinkInfo(std::string sink_name, std::string flag) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    // Do Not removed below check
    // Only Update DB values for Supported Sinks, we do not want to overright UNSUPPORTED value
    if (!IsSinkSupported(sink_name)) {
        ADK_LOG_ERROR(LOGTAG "%s , %s is not supported\n", __func__, sink_name.c_str());
        return;
    }
    if (sink_name == kSpeaker) {
        if (flag == kEnable || flag == kPort) {
            if (sinks_info_[ID_SPEAKER].enabled)
                audio_manager_.Save(kSinkSpeaker, sinks_info_[ID_SPEAKER].port);
            else
                audio_manager_.Save(kSinkSpeaker, kDisabled);
        } else if (flag == kMute1) {
            audio_manager_.Save(kSinkMuteSpeaker, sinks_info_[ID_SPEAKER].muted);
        }
    }

    if (sink_name == kHdmiOut) {
        if (flag == kEnable) {
            if (sinks_info_[ID_HDMI].enabled)
                audio_manager_.Save(kSinkHdmiOut, kEnabled);
            else
                audio_manager_.Save(kSinkHdmiOut, kDisabled);
        } else if (flag == kMute1) {
            audio_manager_.Save(kSinkMuteHdmiOut, sinks_info_[ID_HDMI].muted);
        }
    }

    if (sink_name == kSpdifOptical) {
        if (flag == kEnable) {
            if (sinks_info_[ID_OPTICAL].enabled)
                audio_manager_.Save(kSinkSpdifOptical, kEnabled);
            else
                audio_manager_.Save(kSinkSpdifOptical, kDisabled);
        } else if (flag == kMute1) {
            audio_manager_.Save(kSinkMuteOptical, sinks_info_[ID_OPTICAL].muted);
        }
    }

    if (sink_name == kSpdifCoaxial) {
        if (flag == kEnable) {
            if (sinks_info_[ID_COAXIAL].enabled)
                audio_manager_.Save(kSinkSpdifCoaxial, kEnabled);
            else
                audio_manager_.Save(kSinkSpdifCoaxial, kDisabled);
        } else if (flag == kMute1) {
            audio_manager_.Save(kSinkMuteCoaxial, sinks_info_[ID_COAXIAL].muted);
        }
    }

    if (sink_name == kBluetooth) {
        if (flag == kEnable) {
            if (sinks_info_[ID_BT].enabled)
                audio_manager_.Save(kSinkBT, kEnabled);
            else
                audio_manager_.Save(kSinkBT, kDisabled);
        }
    }
}

void DeviceController::SetSinkEnable(std::string sink_name, bool value, bool flag) {
    ADK_LOG_INFO(LOGTAG "DeviceController::%s", __func__);
    if (!IsSinkSupported(sink_name)) {
        ADK_LOG_ERROR(LOGTAG "%s , %s is not supported\n", __func__, sink_name.c_str());
        return;
    }
    if ((value == sinks_info_[GetSinkID(sink_name)].enabled) && !flag) {
        ADK_LOG_INFO(LOGTAG "%s , %s is already %s\n",
         __func__, sink_name.c_str(), value ? "enabled" : "disabled");
        return;
    }
    if (sink_name == kSpdifCoaxial) {
        if (value) {
            LoadSpdifCoaxial();
        } else {
            UnloadSpdifCoaxial();
        }
    } else if (sink_name == kSpdifOptical) {
        if (value) {
            LoadSpdifOptical();
        } else {
            UnloadSpdifOptical();
        }
    } else if (sink_name == kSpeaker) {
        if (value) {
            LoadUserConfig();
        } else {
            UnloadUserConfig();
        }
    } else if (sink_name == kHdmiOut) {
        SetHDMISinkPort(value);
        // Since hdmi load/unload callbacks doesn't give 1-1 mapping for enable/disable
        // unlike others, sinks_info_ is being updated here
        sinks_info_[ID_HDMI].enabled = value;
    } else {
        ADK_LOG_ERROR(LOGTAG "%s not supported for sink %s\n", __func__, sink_name.c_str());
        return;
    }

    std::list<std::string> snk_names;
    for (int i = 0; i < ID_CNT; i++) {
        if (sinks_info_[i].enabled && IsSinkSupported(sinks_info_[i].name)) {
            snk_names.push_back(sinks_info_[i].name);
        }
    }

    selected_sinks_ = snk_names;
    selected_sinks_cnt_ = selected_sinks_.size();
    SaveSinkInfo(sink_name, kEnable);
    io_event_handler_.SinkInfoUpdated(sink_name, kEnable);
}

void DeviceController::SetMuteSpdifOptical(bool value) {
    pa_threaded_mainloop_lock(mainloop_);
    uint32_t index = snk_graph_.GetSinkIndex(kOffloadSpdifOptical);
    if (index != PA_INVALID_INDEX) {
        WaitForPAOperationComplete(
            pa_context_set_sink_mute_by_index(
                context_, index, static_cast<int>(value), spdif_optical_mute_cb, this));
    } else {
        ADK_LOG_ERROR(LOGTAG "%s %s is not loaded can't update mute",
         __func__, kOffloadSpdifOptical);
    }
    pa_threaded_mainloop_unlock(mainloop_);
}

void DeviceController::SetMuteSpdifCoaxial(bool value) {
    pa_threaded_mainloop_lock(mainloop_);
    uint32_t index = snk_graph_.GetSinkIndex(kOffloadSpdifCoaxial);
    if (index != PA_INVALID_INDEX) {
        WaitForPAOperationComplete(
            pa_context_set_sink_mute_by_index(
                context_, index, static_cast<int>(value), spdif_coaxial_mute_cb, this));
    } else {
        ADK_LOG_ERROR(LOGTAG "%s %s is not loaded can't update mute",
         __func__, kOffloadSpdifCoaxial);
    }
    pa_threaded_mainloop_unlock(mainloop_);
}

void DeviceController::SetMuteSpeaker(bool value) {
    pa_threaded_mainloop_lock(mainloop_);
    uint32_t index = snk_graph_.GetSinkIndex(GetQahwSinkName(GetLatencyLevel()));
    if (index != PA_INVALID_INDEX) {
        WaitForPAOperationComplete(
            pa_context_set_sink_mute_by_name(
                context_, GetQahwSinkName(GetLatencyLevel()).c_str(),
                 static_cast<int>(value), speaker_sink_mute_cb, this));
    } else {
        ADK_LOG_ERROR(LOGTAG "%s %s is not loaded can't update mute", __func__, kOffloadSpdifCoaxial);
    }
    pa_threaded_mainloop_unlock(mainloop_);
}

void DeviceController::SetMuteHdmi(bool value) {
    pa_threaded_mainloop_lock(mainloop_);
    uint32_t index = snk_graph_.GetSinkIndex(kOffloadHdmiSinkName);
    if (index != PA_INVALID_INDEX) {
        WaitForPAOperationComplete(
            pa_context_set_sink_mute_by_name(
                context_, kOffloadHdmiSinkName, static_cast<int>(value), hdmi_sink_mute_cb, this));
    } else {
        ADK_LOG_ERROR(LOGTAG "%s %s is not loaded can't update mute", __func__, kOffloadHdmiSinkName);
    }
    pa_threaded_mainloop_unlock(mainloop_);
}

void DeviceController::SetSinkMute(std::string sink_name, bool value, bool flag) {
    ADK_LOG_INFO(LOGTAG "DeviceController::%s", __func__);
    if (!IsSinkSupported(sink_name)) {
        ADK_LOG_ERROR(LOGTAG "%s , %s is not supported\n",
         __func__, sink_name.c_str());
        return;
    }
    if ((value == sinks_info_[GetSinkID(sink_name)].muted) && !flag) {
        ADK_LOG_INFO(LOGTAG "%s , %s is already %s\n",
         __func__, sink_name.c_str(), value ? "muted" : "unmuted");
        return;
    }

    input_mute_ = value;
    if (sink_name == kSpdifOptical) {
        SetMuteSpdifOptical(value);
    } else if (sink_name == kSpdifCoaxial) {
        SetMuteSpdifCoaxial(value);
    } else if (sink_name == kSpeaker) {
        SetMuteSpeaker(value);
    } else if (sink_name == kHdmiOut) {
        SetMuteHdmi(value);
    } else {
        ADK_LOG_ERROR(LOGTAG "%s not supported for sink %s\n", __func__, sink_name.c_str());
        return;
    }
    SaveSinkInfo(sink_name, kMute1);
    io_event_handler_.SinkInfoUpdated(sink_name, kMute1);
}

bool DeviceController::SetPortHdmi(std::string value) {
    if (value == kLineout) {
        pa_threaded_mainloop_lock(mainloop_);
        WaitForPAOperationComplete(
            pa_context_set_sink_port_by_name(context_, GetQahwSinkName(GetLatencyLevel()).c_str(),
                value.c_str(), speaker_sink_port_lineout_cb, this));
        pa_threaded_mainloop_unlock(mainloop_);
    } else if (value == kSpeaker) {
        pa_threaded_mainloop_lock(mainloop_);
        WaitForPAOperationComplete(
            pa_context_set_sink_port_by_name(context_, GetQahwSinkName(GetLatencyLevel()).c_str(),
                value.c_str(), speaker_sink_port_speaker_cb, this));
        pa_threaded_mainloop_unlock(mainloop_);
    } else {
        return false;
    }
    return true;
}

void DeviceController::SetSinkPort(std::string sink_name, std::string value, bool flag) {
    ADK_LOG_INFO(LOGTAG "DeviceController::%s", __func__);
    if (!IsSinkSupported(sink_name)) {
        ADK_LOG_ERROR(LOGTAG "%s , %s is not supported\n", __func__, sink_name.c_str());
        return;
    }
    if ((value == sinks_info_[GetSinkID(sink_name)].port) && !flag) {
        ADK_LOG_INFO(LOGTAG "%s , %s already set to port %s\n", __func__, sink_name.c_str(), value.c_str());
        return;
    }
    if (sink_name == kSpeaker) {
        if (!SetPortHdmi(value)) {
            ADK_LOG_ERROR(LOGTAG "%s %s not supported\n", __func__, value.c_str());
            return;
        }
    } else {
        ADK_LOG_ERROR(LOGTAG "%s not supported for sink %s\n", __func__, sink_name.c_str());
        return;
    }
    SaveSinkInfo(sink_name, kPort);
    io_event_handler_.SinkInfoUpdated(sink_name, kPort);
}

std::string DeviceController::GetBluetoothSourceDevice() {
    if (bt_src_id_ != PA_INVALID_INDEX)
        return bt_src_name_;
    return "";
}

inline bool DeviceController::IsSourceAlreadySet(std::string src_name, std::string clock_type, uint64_t clock_frequency) {
    // Check if Setsource was called on boot or pa_connection
    // In such case, proceed with creation of loopback
    // TODO: on reboot, we dont store the extMLCK details yet on the database
    if(updatesrc_on_startup_)
        return false;

    //Check for source name
    if (src_name == GetSelectedSource()) {
        if(!is_ext_mclock_available_)
            return true;
        else {
            //If external mclock is enabled, check if the clocktype and frequency are already set
            if((active_clock_type_.compare(clock_type) == 0) && (active_clock_frequency_ == clock_frequency))
                return true;
        }
    }
    return false;
}
inline bool DeviceController::IsClockSwitchRequired(std::string src_name, std::string clock_type, uint64_t clock_frequency) {
    //Clock switch is not needed if external MLCK is not enabled
    if(!is_ext_mclock_available_)
        return false;

    //Clock switch is not needed when source is hdmi-in and active clock and frequency are the same
    if((active_clock_type_.compare(clock_type) == 0) && (active_clock_frequency_ == clock_frequency)) {
        return false;
    }
    return true;
}

void DeviceController::UpdateSource(std::string src_name, std::string clock_type, uint64_t clock_frequency, bool src_from_mcu) {
    ADK_LOG_INFO(LOGTAG "%s %s %s %" PRIu64, __func__, src_name.c_str(), clock_type.c_str(), clock_frequency);
    LoopbackMode mode = LoopbackMode::DSP;
    is_setsource_from_mcu_ = src_from_mcu;

    if(!IsSourceSupported(src_name)){
        if(is_ext_mclock_available_)
            io_event_handler_.SetSourceEvent(kSetSourceNotSupported);
        ADK_LOG_INFO(LOGTAG "Trying to set Unsupported Source\n");
        return;
    }
    //check is the current src is same as previous src
    if (IsSourceAlreadySet(src_name, clock_type, clock_frequency)) {
        ADK_LOG_INFO(LOGTAG "Trying to set same source\n");
        return;
    }
    //Predict the Mode for current Sink configuration + selected source
    if ((LoopbackMode::ARM == PredictForSource(src_name)) || (LoopbackMode::ARM == PredictForSinks(selected_sinks_))) {
        mode = LoopbackMode::ARM;
    }

    switch (mode) {
        case LoopbackMode::ARM: {
            ADK_LOG_INFO(LOGTAG "%s CreateLoopback on ARM for %s", __func__, src_name.c_str());
            pa_threaded_mainloop_lock(mainloop_);
            if (active_mode_ == LoopbackMode::DSP)
                dsp_loopback_.TeardownLoopback();
            arm_loopback_.TeardownLoopback();
            pa_threaded_mainloop_unlock(mainloop_);
            active_mode_ = mode;
            selected_source_ = src_name;
            if (IsClockSwitchRequired(src_name, clock_type, clock_frequency) ) {
                //Stop the playback of active player only for live sources
                //Other sources would have already become active
                if(src_name == "hdmi-in") {
                    io_event_handler_.StopPlaybackOfActivePlayer(player_info_.unique_name, player_info_.player_name);
                }
                UpdateClockParams(clock_type, clock_frequency);
            }else {
                pa_threaded_mainloop_lock(mainloop_);
                arm_loopback_.CreateLoopback(src_name, GetSelectedSinks());
                pa_threaded_mainloop_unlock(mainloop_);
                io_event_handler_.SourceUpdated();
                if(is_ext_mclock_available_ && (src_name == "hdmi-in")) {
                    //even if clock switch is not required, signal MCU that set source was sucessful
                    //This is to maintain parity with other SetSources coming from MCU
                    if(is_setsource_from_mcu_)
                        io_event_handler_.SetSourceEvent(kSetSourceSuccessful);
                }
            }
        } break;

        case LoopbackMode::DSP: {
            ADK_LOG_INFO(LOGTAG "%s CreateLoopback on DSP for %s", __func__, src_name.c_str());
            pa_threaded_mainloop_lock(mainloop_);
            if (active_mode_ == LoopbackMode::ARM)
                arm_loopback_.TeardownLoopback();
            dsp_loopback_.TeardownLoopback();
            pa_threaded_mainloop_unlock(mainloop_);
            active_mode_ = mode;
            selected_source_ = src_name;
            if (IsClockSwitchRequired(src_name, clock_type, clock_frequency) ) {
                //Stop the playback of active player only for live sources
                //Other sources would have already become active
                if(src_name == "hdmi-in") {
                    io_event_handler_.StopPlaybackOfActivePlayer(player_info_.unique_name, player_info_.player_name);
                }
                UpdateClockParams(clock_type, clock_frequency);
            } else {
                pa_threaded_mainloop_lock(mainloop_);
                dsp_loopback_.CreateLoopback(src_name, GetSelectedSinks());
                pa_threaded_mainloop_unlock(mainloop_);
                io_event_handler_.SourceUpdated();
            }
        } break;
    }

    ADK_LOG_INFO(LOGTAG "%s selected_source: %s active mode: %d\n", __func__, selected_source_.c_str(), active_mode_);
}

void DeviceController::UpdateLoopbackMode() {
    LoopbackMode mode = LoopbackMode::DSP;
    // Predict the Mode for current Sink configuration + selected source
    if ((LoopbackMode::ARM == PredictForSource(selected_source_)) || (LoopbackMode::ARM == PredictForSinks(selected_sinks_))) {
        mode = LoopbackMode::ARM;
    }

    // Set the Sink Hierarchy to cater other system application
    // UpdateSinkHierarchy();

    pa_threaded_mainloop_lock(mainloop_);
    switch (mode) {
        case LoopbackMode::ARM: {
            //dsp_loopback_.TeardownLoopback();
            ADK_LOG_INFO(LOGTAG "%s CreateLoopback for %s", __func__, GetSelectedSource().c_str());
            arm_loopback_.TeardownLoopback();
            arm_loopback_.CreateLoopback(GetSelectedSource(), selected_sinks_);
        } break;
        case LoopbackMode::DSP: {
            ADK_LOG_INFO(LOGTAG "%s TeardownLoopback for %s", __func__, GetSelectedSource().c_str());
            arm_loopback_.TeardownLoopback();
            //dsp_loopback_.CreateLoopback(src_name);
        } break;
    }
    pa_threaded_mainloop_unlock(mainloop_);
    active_mode_ = mode;
}

void DeviceController::UpdateSourceOnPlayerChangedEvt(
    std::shared_ptr<adk::audiomanager::EventMsg> msg) {
    ADK_LOG_INFO(LOGTAG "UpdateSourceOnPlayerChangedEvt\n");
    std::string pname = msg->data.player_changed.player_name;
    std::string uname = msg->data.player_changed.unique_name;
    if(sizeof(player_info_.player_name) > pname.length()){
        std::size_t plength = pname.copy(player_info_.player_name, pname.length());
        player_info_.player_name[plength] = '\0';
    }
    if(sizeof(player_info_.unique_name) > uname.length()){
        std::size_t ulength = uname.copy(player_info_.unique_name, uname.length());
        player_info_.unique_name[ulength] = '\0';
    }

    /** TODO: The source needs to be updated to none on
    * if it is not a player created for the live source.*/
    ADK_LOG_INFO("Player name is %s\n", player_info_.player_name);
    if ((IsSourceSupported(player_info_.player_name)) || (strcmp(player_info_.player_name, "am_a2dp_sink") == 0)
        || (strcmp(player_info_.player_name, "LSSGlobalPlayerName") == 0)
        || (strcmp(player_info_.player_name, "")== 0)) {
        ADK_LOG_INFO("Player changed for Live Source\n");
    } else {
        ADK_LOG_INFO("Player changed new player is : %s\n", player_info_.player_name);
        UpdateSource("none");
    }
}

std::unique_ptr<adk::MediaPlayer> DeviceController::AcquirePlayer(std::string src_name) {
    std::unique_ptr<adk::MediaPlayer> player = adk::MediaPlayer::Create(src_name, adk::MediaPlayer::StreamType::ControlOnly);
    if (!player) {
        //media player creation failed. signal the poll;
        ADK_LOG_ERROR("Media player instance creation failed");
        return NULL;
    }
    ADK_LOG_INFO("Player created for source %s\n", src_name);
    return player;
}

void DeviceController::ReleasePlayer(std::unique_ptr<adk::MediaPlayer> player) {
    ADK_LOG_INFO("Releasing player\n");
    //player->Stop();
    player.reset();
    if (player.get() == nullptr)
        ADK_LOG_INFO("player released\n");
}

void DeviceController::HandleBtSourcePlayResumedEvent(
    std::shared_ptr<adk::audiomanager::EventMsg> msg) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    //Change device sink input mute state to unmuted(1)
    if (PA_INVALID_INDEX != bt_src_sink_input_id_ && bt_src_sink_input_muted) {
        ADK_LOG_INFO(LOGTAG "%s sink-input:%" PRIu32, __func__, bt_src_sink_input_id_);
        pa_threaded_mainloop_lock(mainloop_);
        pa_operation_unref(pa_context_set_sink_input_mute(context_, bt_src_sink_input_id_,
            0, simple_callback, NULL));
        pa_threaded_mainloop_unlock(mainloop_);
    } else {
        ADK_LOG_INFO(LOGTAG "%s sink input not available or not in mute", __func__);
    }
}

void DeviceController::HandleSplitModeStatusEvent(
    std::shared_ptr<adk::audiomanager::EventMsg> msg) {
    ADK_LOG_INFO(LOGTAG "%s splitmode: %d", __func__, msg->data.split_mode);

    bt_mode_ = msg->data.split_mode ? BtMode::SPLIT : BtMode::NON_SPLIT;
    if (context_) {
        pa_threaded_mainloop_lock(mainloop_);
        if ((bt_discover_id_ == PA_INVALID_INDEX) && (bt_mode_ == BtMode::NON_SPLIT)) {
            std::string modarg;
            modarg += "timestamp_mode=";
            modarg += (audio_manager_.IsTimestampModeEnabled() ? "true" : "false");
            pa_operation_unref(pa_context_load_module(context_, "module-bluetooth-discover", modarg.c_str(), load_module_cb, this));
        }
        if ((bt_discover_id_ != PA_INVALID_INDEX) && (bt_mode_ == BtMode::SPLIT)) {
            pa_operation_unref(pa_context_unload_module(context_, bt_discover_id_, pa_simple_cb, NULL));
            bt_discover_id_ = PA_INVALID_INDEX;
        }
        pa_threaded_mainloop_unlock(mainloop_);
    }
}

LoopbackMode DeviceController::PredictForSource(std::string src_name) {
    // Currently only BT SPLIT source could be over DSP loopback as well,
    // rest all sources are always ARM based.
    if (loopback_mode_ == LoopbackMode::DSP) {
        if ((bt_mode_ == BtMode::SPLIT) && (src_name == "bluetooth"))
            return LoopbackMode::DSP;
    }

    if (isAllplay_)
        return LoopbackMode::ARM;
    if (src_name == "hdmi-in" || src_name == "spdif-in") {
        if (isDtsDolby_) {
            return LoopbackMode::ARM;
        }
    }
    if (src_name == "bluetooth") {
        switch (bt_mode_) {
            case BtMode::SPLIT:
                return LoopbackMode::DSP;
                break;
            case BtMode::NON_SPLIT:
                return LoopbackMode::ARM;
                break;
        }
    }
    return LoopbackMode::DSP;
}

LoopbackMode DeviceController::PredictForSinks(
    std::list<std::string> &snk_names) {
    if (isAllplay_)
        return LoopbackMode::ARM;
    auto it = snk_names.begin();
    if (snk_names.size() == 1) {
        if (*it == kSpeaker) {
            return LoopbackMode::DSP;
        }
    }
    it = std::find(snk_names.begin(), snk_names.end(), "bluetooth");
    if (it != snk_names.end()) {
        switch (bt_mode_) {
            case BtMode::SPLIT:
                return LoopbackMode::DSP;
                break;
            case BtMode::NON_SPLIT:
                return LoopbackMode::ARM;
                break;
        }
    }
    return LoopbackMode::DSP;
}

void DeviceController::BluetoothSinkDeviceAdded(std::string bt_snk_name,
    uint32_t index, uint32_t card) {
    ADK_LOG_INFO(LOGTAG "%s : %s id:%" PRIu32, __func__, bt_snk_name.c_str(), index);
    bt_snk_name_ = bt_snk_name;
    bt_snk_id_ = index;
    std::get<0>(bt_snk_card_info_) = card;
    auto itr = cards_.find(card);
    if (itr != cards_.end()) {
        std::get<1>(bt_snk_card_info_) = itr->second;
        ADK_LOG_INFO(LOGTAG "%s card id:%" PRIu32 "  activeprofile:%s",
            __func__, card, itr->second.c_str());
    }

    std::thread bt_th(&DeviceController::ReloadBTRemapModule, this, bt_snk_name_);
    bt_th.detach();
}

void DeviceController::BluetoothSinkDeviceSuspended(std::string bt_snk_name, uint32_t index) {
    ADK_LOG_INFO(LOGTAG "%s : %s id:%" PRIu32, __func__, bt_snk_name.c_str(), index);
}

void DeviceController::LoadSinkGraph() {
    ADK_LOG_INFO("Line: %d %s called!", __LINE__, __func__);
    std::string modarg = "";
    modarg =
        "sink_name=offload0_remap remix=no master=offload0 channels=2 "
        "master_channel_map=front-left,front-right "
        "channel_map=front-left,front-right";
    pa_threaded_mainloop_lock(mainloop_);
    WaitForPAOperationComplete(
        pa_context_load_module(context_, "module-remap-sink", modarg.c_str(),
            load_module_cb2, this));
    modarg = "sink_name=bt_proxy";
    WaitForPAOperationComplete(
        pa_context_load_module(context_, "module-null-sink", modarg.c_str(),
            load_module_cb2, this));
    modarg =
        "sink_name=bt_proxy_remap remix=no master=bt_proxy channels=2 "
        "master_channel_map=front-left,front-right "
        "channel_map=front-left,front-right";
    WaitForPAOperationComplete(
        pa_context_load_module(context_, "module-remap-sink", modarg.c_str(),
            load_module_cb2, this));
    modarg = "slaves=offload0_remap,bt_proxy_remap sink_name=splitter_music";
    WaitForPAOperationComplete(
        pa_context_load_module(context_, "module-combine-sink", modarg.c_str(),
            load_module_cb2, this));
    pa_operation_unref(pa_context_set_default_sink(
        context_, "module-combine-sink", NULL, this));
    pa_threaded_mainloop_unlock(mainloop_);
}

void DeviceController::BluetoothSinkDeviceRemoved(std::string bt_snk_name,
    uint32_t index) {
    ADK_LOG_INFO(LOGTAG "%s : %s id:%" PRIu32, __func__, bt_snk_name.c_str(), index);
    bt_snk_name_ = "";
    bt_snk_id_ = PA_INVALID_INDEX;
    std::get<0>(bt_snk_card_info_) = PA_INVALID_INDEX;
    std::get<1>(bt_snk_card_info_) = "";

    std::thread bt_th(&DeviceController::ReloadBTRemapModule, this, kBtProxySinkName);
    bt_th.detach();
}

void DeviceController::BluetoothSourceDeviceAdded(std::string bt_src_name,
    uint32_t index, uint32_t card) {
    ADK_LOG_INFO(LOGTAG "%s : %s id:%" PRIu32, __func__, bt_src_name.c_str(), index);
    // Update the name and index of the new BT Source
    bt_src_name_ = bt_src_name;
    bt_src_id_ = index;
    bt_src_card_id_ = card;
    bt_src_search_pattern1 = bt_src_name;
    bt_src_search_pattern2 = "source=" + std::to_string(bt_src_id_);
    ADK_LOG_INFO(LOGTAG " Bt device search patterns: %s, %s ", bt_src_search_pattern1.c_str(),
        bt_src_search_pattern2.c_str());

    // Check if the current source is BT or there's a auto source option set then
    // create a loopback for the Added Device
    LoopbackMode predict_mode = PredictForSource("bluetooth");
    if ((selected_source_ == "bluetooth" || is_auto_switch_)) {
        if (predict_mode == LoopbackMode::ARM) {
            if (active_mode_ == LoopbackMode::DSP) {
                dsp_loopback_.TeardownLoopback();
            }
            arm_loopback_.TeardownLoopback();
            active_mode_ = predict_mode;
            selected_source_ = "bluetooth";
            if (is_ext_mclock_available_ && (active_clock_type_.compare(kClockExternal) == 0)) {
                UpdateClockParams(kClockInternal, 0);
            } else {
                arm_loopback_.CreateLoopback("bluetooth", GetSelectedSinks());
                io_event_handler_.SourceUpdated();
            }
        } else {
            if (active_mode_ == LoopbackMode::ARM) {
                arm_loopback_.TeardownLoopback();
            }
            dsp_loopback_.TeardownLoopback();
            active_mode_ = predict_mode;
            selected_source_ = "bluetooth";
            if (is_ext_mclock_available_ && (active_clock_type_.compare(kClockExternal) == 0)) {
                UpdateClockParams(kClockInternal, 0);
            } else {
               dsp_loopback_.CreateLoopback("bluetooth", GetSelectedSinks());
               io_event_handler_.SourceUpdated();
            }
        }
    }
}

void DeviceController::BluetoothSourceDeviceRemoved(std::string bt_src_name,
    uint32_t index) {
    ADK_LOG_INFO(LOGTAG "%s : %s", __func__, bt_src_name.c_str(), " id:%" PRIu32 "", index);
    // Update the name and index of the new BT Source
    bt_src_name_ = "";
    bt_src_id_ = PA_INVALID_INDEX;
    bt_src_search_pattern1 = "";
    bt_src_search_pattern2 = "";

    // Check if the current source is BT or there's a auto source option set then
    // teardown the loopback for the removed Device
    if (selected_source_ == "bluetooth") {
        if (active_mode_ == LoopbackMode::ARM) {
            arm_loopback_.TeardownLoopback();
        } else {
            dsp_loopback_.TeardownLoopback();
        }
    } else {
        ADK_LOG_INFO(LOGTAG "%s : no teardown for %s", __func__, selected_source_.c_str());
    }
}

void DeviceController::HdmiSinkDeviceAdded(std::string hdmi_snk_name) {
    ADK_LOG_INFO(LOGTAG "%s : %s ", __func__, hdmi_snk_name.c_str());
    std::thread hdmi_th(&DeviceController::ReloadHDMIRemapModule, this, hdmi_snk_name);
    hdmi_th.detach();
}

void DeviceController::HdmiSinkDeviceRemoved() {
    ADK_LOG_INFO(LOGTAG "%s ", __func__);

    std::thread hdmi_th(&DeviceController::ReloadHDMIRemapModule, this, kHdmiTxProxySinkName);
    hdmi_th.detach();
}

pa_context *DeviceController::GetPAContext() {
    if (bPAReady_) {
        return context_;
    }
    return NULL;
}
#if 1
pa_threaded_mainloop *DeviceController::GetPAMainloop() {
    if (bPAReady_) {
        return mainloop_;
    }
    return NULL;
}
#endif

void DeviceController::get_server_info_cb(pa_context *c, const pa_server_info *i, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    if (i) {
        dc->is_server_info_available_ = true;
        dc->snk_graph_.SetDefaultSink(i->default_sink_name);
    }
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
}

void DeviceController::get_sink_info_cb(pa_context *c, const pa_sink_info *i, int eol, void *userdata) {
    ADK_LOG_INFO(LOGTAG " %s eol:%d\n", __func__, eol);
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    std::string prop_key = "device.bus =";
    std::string bus_name;
    std::string p_list;
    if (i) {
        std::string snk_name = i->name;

        if (snk_name.compare("bt_proxy_remap") == 0) {
            ADK_LOG_INFO(LOGTAG "bt_remap_owner_id_ %d", i->owner_module);
            dc->bt_remap_owner_id_ = i->owner_module;
        }

        if (snk_name.compare(kHdmiRemapProxyName) == 0) {
            ADK_LOG_INFO(LOGTAG "hdmi_remap_owner_id_ %d", i->owner_module);
            dc->hdmi_remap_owner_id_ = i->owner_module;
        }

        else if (snk_name.compare(kOffloadHdmiSinkName) == 0) {
            ADK_LOG_INFO(LOGTAG "%s id %d\n", snk_name, i->index);
        }

        else if (snk_name.compare("user_config_remap") == 0) {
            ADK_LOG_INFO(LOGTAG "user_config_remap_module_id %d", i->owner_module);
            dc->user_config_remap_module_id = i->owner_module;
        }

        else if (snk_name.compare("downmix_remap") == 0) {
            ADK_LOG_INFO(LOGTAG "downmix_remap_module_id %d", i->owner_module);
            dc->downmix_remap_module_id = i->owner_module;
        }

        else {
        }

        if (i->proplist) {
            p_list = pa_proplist_to_string_sep(i->proplist, "/");
        }
        dc->snk_graph_.CreateSinkNode(i->name, i->index, i->driver, i->owner_module, parse_pa_sink_slaves(p_list, "/"));

    }

    if (eol) {
        pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
        return;
    }
}

void DeviceController::get_sink_input_info_cb(pa_context *c, const pa_sink_input_info *i, int eol, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (eol) {
        pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
        return;
    }
    if (i) {
        dc->snk_graph_.UpdateSinkNodeOnSinkInputNew(i->index, i->sink);
    }
}

void DeviceController::get_src_info_list_cb(pa_context *c, const pa_source_info *i, int eol, void *userdata) {
    ADK_LOG_INFO(LOGTAG " %s eol:%d", __func__, eol);
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    if (eol) {
        pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
        return;
    }

    if (i) {
        std::string src_name = i->name;
        if (src_name.find(".monitor") != std::string::npos)
            return;

        ADK_LOG_INFO(LOGTAG "%s name: %s", __func__, i->name);
        dc->src_list_[i->name] = i->index;
        if (dc->IsLiveTTPSource(i->name)) {
            LiveSrcInfo src_info = {};
            src_info.index_ = i->index;
            src_info.state_ = i->state;
            dc->live_src_.emplace(i->name, src_info);
        }
    }
}

void DeviceController::get_src_info_by_name_cb(pa_context *c, const pa_source_info *i, int eol, void *userdata) {
    ADK_LOG_INFO(LOGTAG "%s eol:%d", __func__, eol);
    std::shared_ptr<PASourceDeviceInfo> *pa_si = static_cast<std::shared_ptr<PASourceDeviceInfo> *>(userdata);

    if (eol || (!i)) {
        pa_threaded_mainloop_signal((*pa_si)->mainloop_, false);
    } else {
        read_pa_device_info(i, *pa_si);
        ADK_LOG_INFO(LOGTAG " %s Device available", __func__);
    }
}

void DeviceController::ReloadBTRemapModule(std::string sink_name) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    if (bt_remap_owner_id_ != PA_INVALID_INDEX) {
        pa_threaded_mainloop_lock(mainloop_);
        WaitForPAOperationComplete(pa_context_unload_module(context_, bt_remap_owner_id_, unload_module_bt_proxy_remap_cb, this));
        std::string modarg = "sink_name=bt_proxy_remap remix=no master=" + sink_name + " channels=2 master_channel_map=front-left,front-right channel_map=front-left,front-right";
        WaitForPAOperationComplete(pa_context_load_module(context_, "module-remap-sink", modarg.c_str(), load_module_bt_proxy_remap_cb, this));
        pa_threaded_mainloop_unlock(mainloop_);
    }
}

void DeviceController::ReloadHDMIRemapModule(std::string sink_name) {
    if (sink_name.empty()) {
        ADK_LOG_ERROR(LOGTAG "%s :: sink name is empty\n", __func__);
        return;
    }

    if ((sink_name == kOffloadHdmiSinkName) && !hdmi_out_pref_) {
        ADK_LOG_INFO(LOGTAG "%s :: improper combination, pref %s for sink name %s\n", __func__,
                (hdmi_out_pref_) ? "enabled" : "disabled", sink_name.c_str());
        return;
    }

    ADK_LOG_INFO(LOGTAG "%s :: sink name :%s && hdmi_remap_owner_id_ :%" PRIu32, __func__,
            sink_name.c_str(), hdmi_remap_owner_id_);
    pa_threaded_mainloop_lock(mainloop_);
    /* Unload only if there is any such instance */
    if (hdmi_remap_owner_id_ != PA_INVALID_INDEX) {
        WaitForPAOperationComplete(pa_context_unload_module(context_,
            hdmi_remap_owner_id_, unload_module_hdmi_proxy_remap_cb, this));
    }

    /* Load only if there is no such instance */
    if (hdmi_remap_owner_id_ == PA_INVALID_INDEX) {
        std::string modarg = "sink_name=hdmi_proxy_remap remix=no master="
            + sink_name +
            " channels=2 master_channel_map=front-left,front-right "
            "channel_map=front-left,front-right";
        WaitForPAOperationComplete(
            pa_context_load_module(context_, "module-remap-sink",
                modarg.c_str(), load_module_hdmi_proxy_remap_cb, this));
    }
    pa_threaded_mainloop_unlock(mainloop_);
}

void DeviceController::WaitForPAOperationComplete(pa_operation *o) {
    while (pa_operation_get_state(o) == PA_OPERATION_RUNNING)
        pa_threaded_mainloop_wait(mainloop_);
    pa_operation_unref(o);
    return;
}

void DeviceController::context_state_callback(pa_context *c, void *userdata) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    assert(c && userdata);
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    switch (pa_context_get_state(c)) {
        case PA_CONTEXT_CONNECTING:
        case PA_CONTEXT_AUTHORIZING:
        case PA_CONTEXT_SETTING_NAME:
            break;
        case PA_CONTEXT_READY: {
            ADK_LOG_INFO(LOGTAG "PulseAudio connection established\n");
            dc->bPAReady_ = true;
            pa_context_set_subscribe_callback(dc->context_, pa_subscribe_cb,
                userdata);
            pa_operation_unref(pa_context_subscribe(
                dc->context_, PA_SUBSCRIPTION_MASK_ALL, pa_simple_cb, userdata));

            if (dc->bt_mode_ == BtMode::NON_SPLIT) {
                std::string modarg;
                modarg += "timestamp_mode=";
                modarg += (dc->audio_manager_.IsTimestampModeEnabled() ? "true" : "false");
                pa_operation_unref(pa_context_load_module(c, "module-bluetooth-discover", modarg.c_str(), load_module_cb, dc));
            }

            std::thread th(&DeviceController::OnPAConnection, dc);
            th.detach();
        } break;
        case PA_CONTEXT_TERMINATED:
            dc->PAQuit(0);
            ADK_LOG_INFO(LOGTAG "PulseAudio connection terminated\n");
            break;

        case PA_CONTEXT_FAILED:
            ADK_LOG_ERROR(LOGTAG "Connection failure: %s\n",
                pa_strerror(pa_context_errno(c)));
            dc->bPAReady_ = false;
            break;
    }
}

void DeviceController::OnPAConnection() {
    /*LoadSinkGraph();*/
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    snk_graph_.PauseLatencyFramework();

    pa_threaded_mainloop_lock(mainloop_);
    for (auto i = 0; i < RECOVERY_ITERATION; i++) {
        ADK_LOG_INFO("%s get_server_info:%d\n", __func__, i);
        WaitForPAOperationComplete(pa_context_get_server_info(context_, get_server_info_cb, this));
        if (is_server_info_available_)
            break;
    }

    WaitForPAOperationComplete(pa_context_get_sink_info_list(context_, get_sink_info_cb, this));
    snk_graph_.ResumeLatencyFramework();
    snk_graph_delay_ = snk_graph_.GetSinkGraphDelay() + PA_RENDER_QUEUE_DELAY;
    WaitForPAOperationComplete(pa_context_get_source_info_list(context_, get_src_info_list_cb, this));
    WaitForPAOperationComplete(pa_context_get_sink_input_info_list(context_, get_sink_input_info_cb, this));
    pa_threaded_mainloop_unlock(mainloop_);

    updatesrc_on_startup_ = true;
    UpdateSource(selected_source_);
    updatesrc_on_startup_ = false;
    io_event_handler_.SinksUpdated();

    if (io_event_handler_.IsZoneCfgEnabled()) {
        UpdateQahwConfiguration();
    } else {
        //update user_remap_config only with master sink name
        //        UpdateUserChannelConfig(NULL, 0); //TODO: Need to re-consider
    }

    //update listeners about latency level
    io_event_handler_.LatencyLevelUpdated(GetLatencyLevel());
    // For Persistance, setting sinks to previously stored state
    InitializeSinks();
}

bool DeviceController::PAInit() {
    mainloop_ = pa_threaded_mainloop_new();

    if (!mainloop_) {
        ADK_LOG_ERROR(LOGTAG "%s pa_mainloop_new() failed\n", __func__);
        return false;
    }

    mainloop_api_ = pa_threaded_mainloop_get_api(mainloop_);
    context_ = pa_context_new(mainloop_api_, "AM-DeviceController");
    if (!context_) {
        ADK_LOG_ERROR(LOGTAG "%s pa_context_new() failed\n", __func__);
        return false;
    }
    pa_context_set_state_callback(context_, context_state_callback, this);
    if (pa_context_connect(context_, NULL, PA_CONTEXT_NOAUTOSPAWN, NULL) < 0) {
        ADK_LOG_ERROR(LOGTAG "%s pa_context_connect() failed: %s\n", __func__,
            pa_strerror(pa_context_errno(context_)));
        return false;
    }
    return true;
}

void DeviceController::PAQuit(int ret) {
    if (context_) {
        pa_context_unref(context_);
        context_ = NULL;
    }

    if (mainloop_) {
        pa_threaded_mainloop_stop(mainloop_);
        pa_threaded_mainloop_free(mainloop_);
        mainloop_ = NULL;
    }
    bPAReady_ = false;
}

int DeviceController::PARun() {
    int ret = 1;

    if (mainloop_) {
        ret = pa_threaded_mainloop_start(mainloop_);
        if (ret < 0)
            ADK_LOG_ERROR(LOGTAG "%s pa_threaded_mainloop_start() failed\n", __func__);
    }
    return ret;
}

void DeviceController::pa_simple_cb(pa_context *c, int success,
    void *userdata) {
    if (success) {
        ADK_LOG_INFO(LOGTAG "%s Success\n", __func__);
    } else {
        ADK_LOG_INFO(LOGTAG "%s Failure\n", __func__);
    }
}

void DeviceController::pa_sink_new_cb(pa_context *c, const pa_sink_info *si,
    int eol, void *userdata) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    std::string p_list;
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    if (eol || (!si))
        return;

    std::string sink_name = si->name;
    ADK_LOG_INFO(LOGTAG "%s: name: %s index: %" PRIu32 " owner module: %" PRIu32 " state: %d", __func__,
        si->name, si->index, si->owner_module, si->state);

    if (si->proplist) {
        p_list = pa_proplist_to_string_sep(si->proplist, "/");
    }
    dc->snk_graph_.CreateSinkNode(si->name, si->index, si->driver, si->owner_module, parse_pa_sink_slaves(p_list, "/"));

    if ((sink_name.find("bluez_sink") != std::string::npos) || (sink_name.find("offload-bta2dp") != std::string::npos)) {
        // BT source device is Added/Connected
        dc->bt_snk_state_ = si->state;
        dc->BluetoothSinkDeviceAdded(sink_name, si->index, si->card);
    }
    // HDMI added
    if (sink_name.compare(kOffloadHdmiSinkName) == 0) {
        dc->HdmiSinkDeviceAdded(kOffloadHdmiSinkName);
    }
}

void DeviceController::pa_sink_change_cb(pa_context *c, const pa_sink_info *si,
    int eol, void *userdata) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    if (eol) {
        return;
    }

    ADK_LOG_INFO(LOGTAG "%s sinks_name %s, mute %d, port ", __func__, si->name, si->mute);

    if (si->state == PA_SINK_RUNNING && dc->sink_wake_locks_.find(si->name) == dc->sink_wake_locks_.end()) {
        dc->sink_wake_locks_.insert(si->name);
        system_wake_lock_toggle(true, si->name, 0);
    } else if (si->state == PA_SINK_SUSPENDED && dc->sink_wake_locks_.find(si->name) != dc->sink_wake_locks_.end()) {
        dc->sink_wake_locks_.erase(si->name);
        system_wake_lock_toggle(false, si->name, 0);
    }

    // As of now the cb is used only for Non split bt policy handling
    // If the method is reused for any other functionlity, please take care !
    if (dc->bt_mode_ == BtMode::SPLIT)
        return;
    ADK_LOG_INFO(LOGTAG "%s: name: %s index: %" PRIu32 " owner module: %" PRIu32 " state: %d", __func__,
        si->name, si->index, si->owner_module, si->state);
    std::string snk_name = si->name;
    if (0 == snk_name.compare(dc->bt_snk_name_)) {
        dc->bt_snk_state_ = si->state;
        dc->bt_snk_volume = (double)pa_cvolume_avg(&(si->volume)) / (double)PA_VOLUME_NORM;
        ADK_LOG_DEBUG("BtSinkVolumeSet: %lf\n", dc->bt_snk_volume);
    }
}

void DeviceController::pa_src_new_cb(pa_context *c, const pa_source_info *si,
    int eol, void *userdata) {
    ADK_LOG_INFO(LOGTAG "%s eol:%d", __func__, eol);
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    if (eol || (!si))
        return;

    std::string src_name = si->name;
    ADK_LOG_INFO(LOGTAG "%s: name: %s index: %" PRIu32 " owner module: %" PRIu32 " state: %d", __func__,
        si->name, si->index, si->owner_module, si->state);

    if (src_name.find(".monitor") != std::string::npos)
        return;

    std::shared_ptr<PASourceDeviceInfo> pa_si(new PASourceDeviceInfo());
    read_pa_device_info(si, pa_si);
    std::thread pa_th(&IOEventsHandler::PASourceDeviceAdded, &(dc->io_event_handler_), pa_si);
    pa_th.detach();

    dc->src_list_.emplace(si->name, si->index);
    if (dc->IsLiveTTPSource(si->name)) {
        LiveSrcInfo src_info = {};
        src_info.index_ = si->index;
        src_info.state_ = si->state;
        dc->live_src_.emplace(si->name, src_info);
        if (PA_SOURCE_RUNNING == si->state &&
            (dc->IsLiveSourceServiceConfigured() == false )) {
            std::thread up_th(&DeviceController::UpdateTTPOffset, dc, si->name);
            up_th.detach();
        }
    }

    if (((src_name.find("bluez_source") != std::string::npos) && (src_name.find("monitor") == std::string::npos))
        || (src_name.find("regular-bta2dp") != std::string::npos)) {
        // BT source device is Added/Connected
        dc->BluetoothSourceDeviceAdded(src_name, si->index, si->card);
    }
}

void DeviceController::pa_src_change_cb(pa_context *c, const pa_source_info *si,
    int eol, void *userdata) {
    ADK_LOG_INFO(LOGTAG "%s eol:%d", __func__, eol);
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    if ((dc->bt_mode_ == BtMode::SPLIT) || eol || (!si))
        return;

    ADK_LOG_INFO(LOGTAG "%s: name: %s index: %" PRIu32 " owner module: %" PRIu32 " state: %d", __func__,
        si->name, si->index, si->owner_module, si->state);

    std::string src_name = si->name;
    if (src_name.find(".monitor") != std::string::npos)
        return;

    std::shared_ptr<PASourceDeviceInfo> pa_si(new PASourceDeviceInfo());
    read_pa_device_info(si, pa_si);
    std::thread pa_th(&IOEventsHandler::PASourceDeviceUpdated, &(dc->io_event_handler_), pa_si);
    pa_th.detach();

    if (dc->IsLiveTTPSource(si->name)) {
        auto it = dc->live_src_.find(si->name);
        if (it != dc->live_src_.end()) {
            it->second.state_ = si->state;
        } else {
            LiveSrcInfo src_info = {};
            src_info.index_ = si->index;
            src_info.state_ = si->state;
            dc->live_src_.emplace(si->name, src_info);
        }

        if (PA_SOURCE_RUNNING == si->state &&
            (dc->IsLiveSourceServiceConfigured() == false )) {
            std::thread up_th(&DeviceController::UpdateTTPOffset, dc, si->name);
            up_th.detach();
        }
    }

    if (0 == src_name.compare(dc->bt_src_name_)) {
        if (PA_SOURCE_SUSPENDED == si->state) {
            std::shared_ptr<adk::audiomanager::EventMsg> msg(
                new adk::audiomanager::EventMsg());
            dc->audio_manager_.PostEvent(
                adk::audiomanager::IAudioManager::Event::BtSourceSuspended, msg);

            //Update the card profile to off
            ADK_LOG_INFO(LOGTAG "Bt Source Suspended, set card profile to off");
            pa_operation_unref(pa_context_set_card_profile_by_index(dc->context_,
                si->card, "off", simple_callback, NULL));
        }
    } else {
        //Source not of interest
    }
}

void DeviceController::pa_module_new_cb(pa_context *c, const pa_module_info *si,
    int eol, void *userdata) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    if (eol)
        return;

    ADK_LOG_INFO(LOGTAG "%s: index:%" PRIu32 " name: %s", __func__, si->index, si->name);

    if (si->argument != NULL) {
        std::string module_arg = si->argument;

        if ((!bt_src_search_pattern1.empty()
                && (module_arg.find(bt_src_search_pattern1) != std::string::npos))
            || (!bt_src_search_pattern2.empty()
                   && (module_arg.find(bt_src_search_pattern2)
                          != std::string::npos))) {
            dc->bt_src_module_id_ = si->index;
            ADK_LOG_INFO(LOGTAG "%s bt src module loopback found! Fetch all SI",
                __func__);
            pa_operation_unref(pa_context_get_sink_input_info_list(dc->context_,
                pa_sink_input_new_cb, userdata));
        } else {
            //module not of interest
        }
    } else {
        //module not of interest
    }
}

void DeviceController::pa_module_change_cb(pa_context *c, const pa_module_info *si,
    int eol, void *userdata) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    if (eol)
        return;

    ADK_LOG_INFO(LOGTAG "%s: index:%" PRIu32 " name: %s", __func__, si->index, si->name);
}

void DeviceController::pa_sink_input_new_cb(pa_context *c, const pa_sink_input_info *si,
    int eol, void *userdata) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    if (eol || (!si))
        return;

    if (dc->active_mode_ == LoopbackMode::ARM) {
        ARMLoopback::sink_input_info_cb(c, si, eol, &dc->arm_loopback_);
    } else {
        DSPLoopback::sink_input_info_cb(c, si, eol, &dc->dsp_loopback_);
    }

    ADK_LOG_INFO(LOGTAG "%s: index:%" PRIu32 " name: %s, mute: %d, corked: %d owner_module: %" PRIu32,
        __func__, si->index, si->name, si->mute, si->corked, si->owner_module);

    if (si->owner_module == dc->bt_src_module_id_) {
        //Track this Sink Input
        dc->bt_src_sink_input_id_ = si->index;
        dc->bt_src_sink_input_muted = si->mute;
        //Send the mute status update to btcontrol
        if (si->mute) {
            std::shared_ptr<adk::audiomanager::EventMsg> msg(
                new adk::audiomanager::EventMsg());
            dc->audio_manager_.PostEvent(
                adk::audiomanager::IAudioManager::Event::BtSourceMuted, msg);
        }
    }

    dc->snk_graph_.UpdateSinkNodeOnSinkInputNew(si->index, si->sink);
}

void DeviceController::pa_sink_input_change_cb(pa_context *c, const pa_sink_input_info *si,
    int eol, void *userdata) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    if (eol || (!si))
        return;

    ADK_LOG_INFO(LOGTAG "%s: index:%" PRIu32 " name: %s, mute: %d, corked: %d owner_module: %" PRIu32,
        __func__, si->index, si->name, si->mute, si->corked, si->owner_module);

    if (dc->active_mode_ == LoopbackMode::ARM) {
        ARMLoopback::sink_input_info_cb(c, si, eol, &dc->arm_loopback_);
    } else {
        DSPLoopback::sink_input_info_cb(c, si, eol, &dc->dsp_loopback_);
    }

    if (si->owner_module == dc->bt_src_module_id_) {
        //Send the mute status update to btcontrol
        if (dc->bt_src_sink_input_muted != si->mute) {
            dc->bt_src_sink_input_muted = si->mute;
            if (si->mute) {
                std::shared_ptr<adk::audiomanager::EventMsg> msg(
                    new adk::audiomanager::EventMsg());
                dc->audio_manager_.PostEvent(
                    adk::audiomanager::IAudioManager::Event::BtSourceMuted, msg);
            }
        }
    }
    dc->snk_graph_.UpdateSinkNodeOnSinkInputChange(si->index, si->sink);
}

void DeviceController::pa_subscribe_cb(pa_context *c,
    pa_subscription_event_type_t type,
    uint32_t idx, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    unsigned facility = type & PA_SUBSCRIPTION_EVENT_FACILITY_MASK;
    unsigned evt_type = type & PA_SUBSCRIPTION_EVENT_TYPE_MASK;

    switch (facility) {
        case PA_SUBSCRIPTION_EVENT_SINK: {
            switch (evt_type) {
                case PA_SUBSCRIPTION_EVENT_NEW:
                    // Get the new sink's information
                    pa_operation_unref(pa_context_get_sink_info_by_index(
                        dc->context_, idx, pa_sink_new_cb, userdata));
                    break;
                case PA_SUBSCRIPTION_EVENT_CHANGE:
                    pa_operation_unref(pa_context_get_sink_info_by_index(
                        dc->context_, idx, pa_sink_change_cb, userdata));
                    break;
                case PA_SUBSCRIPTION_EVENT_REMOVE:
                    if (dc->bt_snk_id_ == idx) {
                        ADK_LOG_INFO(LOGTAG "pa bt sink :%s removed, id:%" PRIu32, dc->bt_snk_name_.c_str(), idx);
                        dc->BluetoothSinkDeviceRemoved(dc->bt_snk_name_, idx);
                    } else if (dc->snk_graph_.GetSinkIndex(kOffloadHdmiSinkName) == idx) {
                        ADK_LOG_INFO(LOGTAG
                            "pa hdmi sink removed,"
                            " id:%" PRIu32,
                            idx);
                        dc->HdmiSinkDeviceRemoved();
                    }
                    dc->snk_graph_.RemoveSinkNode(idx);
                    break;
                default:
                    break;
            }
        } break;
        case PA_SUBSCRIPTION_EVENT_SOURCE: {
            switch (evt_type) {
                case PA_SUBSCRIPTION_EVENT_NEW:
                    // Get the new source's information
                    pa_operation_unref(pa_context_get_source_info_by_index(
                        dc->context_, idx, pa_src_new_cb, userdata));
                    break;
                case PA_SUBSCRIPTION_EVENT_CHANGE:
                    pa_operation_unref(pa_context_get_source_info_by_index(
                        dc->context_, idx, pa_src_change_cb, userdata));
                    break;
                case PA_SUBSCRIPTION_EVENT_REMOVE: {
                    if (dc->bt_src_id_ == idx) {
                        ADK_LOG_INFO(LOGTAG "pa source:%s id:%" PRIu32 " removed", dc->bt_src_name_.c_str(), idx);
                        dc->BluetoothSourceDeviceRemoved(dc->bt_src_name_, idx);
                    }

                    for (auto it = dc->src_list_.begin(); it != dc->src_list_.end(); it++) {
                        if (it->second == idx) {
                            dc->src_list_.erase(it);
                            std::thread pa_th(&IOEventsHandler::PASourceDeviceRemoved, &(dc->io_event_handler_), idx);
                            pa_th.detach();
                            break;
                        }
                    }

                    for (auto it = dc->live_src_.begin(); it != dc->live_src_.end(); it++) {
                        if (it->second.index_ == idx) {
                            dc->live_src_.erase(it);
                            break;
                        }
                    }
                } break;
                default:
                    break;
            }
        } break;
        case PA_SUBSCRIPTION_EVENT_SINK_INPUT: {
            switch (evt_type) {
                case PA_SUBSCRIPTION_EVENT_NEW:
                    pa_operation_unref(pa_context_get_sink_input_info(
                        dc->context_, idx, pa_sink_input_new_cb, userdata));
                    break;
                case PA_SUBSCRIPTION_EVENT_CHANGE:
                    pa_operation_unref(pa_context_get_sink_input_info(
                        dc->context_, idx, pa_sink_input_change_cb, userdata));
                    break;
                case PA_SUBSCRIPTION_EVENT_REMOVE:
                    if (idx == dc->bt_src_sink_input_id_) {
                        dc->bt_src_sink_input_id_ = PA_INVALID_INDEX;
                    }
                    dc->snk_graph_.UpdateSinkNodeOnSinkInputRemoval(idx);
                    break;
                default:
                    break;
            }
        } break;
        case PA_SUBSCRIPTION_EVENT_MODULE: {
            switch (evt_type) {
                case PA_SUBSCRIPTION_EVENT_NEW:
                    pa_operation_unref(pa_context_get_module_info(
                        dc->context_, idx, pa_module_new_cb, userdata));
                    break;
                case PA_SUBSCRIPTION_EVENT_CHANGE:
                    pa_operation_unref(pa_context_get_module_info(
                        dc->context_, idx, pa_module_change_cb, userdata));
                    break;
                case PA_SUBSCRIPTION_EVENT_REMOVE:
                    if (dc->bt_src_module_id_ == idx) {
                        ADK_LOG_INFO(LOGTAG "bt source module :%" PRIu32 " removed", idx);
                        dc->bt_src_module_id_ = PA_INVALID_INDEX;
                    }
                    dc->arm_loopback_.ModuleRemoved(idx);
                    break;
                default:
                    break;
            }
        } break;
        case PA_SUBSCRIPTION_EVENT_CARD: {
            switch (evt_type) {
                case PA_SUBSCRIPTION_EVENT_NEW:
                    pa_operation_unref(pa_context_get_card_info_by_index(
                        dc->context_, idx, pa_card_new_cb, userdata));
                    break;
                case PA_SUBSCRIPTION_EVENT_CHANGE:
                    pa_operation_unref(pa_context_get_card_info_by_index(
                        dc->context_, idx, pa_card_change_cb, userdata));
                    break;
                case PA_SUBSCRIPTION_EVENT_REMOVE:
                    ADK_LOG_INFO(LOGTAG "bt card :%" PRIu32 " removed", idx);
                    if (dc->bt_mode_ == BtMode::NON_SPLIT) {
                        dc->cards_.erase(idx);
                        if (idx == dc->bt_src_card_id_)
                            dc->bt_src_card_id_ = PA_INVALID_INDEX;
                    }
                    break;
                default:
                    break;
            }
        } break;
        case PA_SUBSCRIPTION_EVENT_SOURCE_OUTPUT: {
            switch (evt_type) {
                case PA_SUBSCRIPTION_EVENT_NEW:
                    pa_operation_unref(pa_context_get_source_output_info(
                        dc->context_, idx, pa_src_output_new_cb, userdata));
                    break;
                case PA_SUBSCRIPTION_EVENT_CHANGE:
                    pa_operation_unref(pa_context_get_source_output_info(
                        dc->context_, idx, pa_src_output_change_cb, userdata));
                    break;
                case PA_SUBSCRIPTION_EVENT_REMOVE:
                    break;
                default:
                    break;
            }
        } break;
        default:
            // Got event we aren't expecting.
            break;
    }
}

void DeviceController::pa_card_new_cb(pa_context *c, const pa_card_info *si,
    int eol, void *userdata) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    if ((dc->bt_mode_ == BtMode::SPLIT) || eol)
        return;

    ADK_LOG_INFO(LOGTAG "%s: index:%" PRIu32 " name: %s, active_profile: %s avail: %d", __func__,
        si->index, si->name, si->active_profile2->name, si->active_profile2->available);

    for (auto p = si->profiles2; *p; p++) {
        ADK_LOG_INFO(LOGTAG "%s profiles name: %s: priority:%" PRIu32 " avail: %d", __func__,
            (*p)->name, (*p)->priority, (*p)->available);
    }

    dc->cards_[si->index] = si->active_profile2->name;
}

void DeviceController::pa_card_change_cb(pa_context *c, const pa_card_info *si,
    int eol, void *userdata) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    if ((dc->bt_mode_ == BtMode::SPLIT) || eol)
        return;

    ADK_LOG_INFO(
        LOGTAG "%s: index:%" PRIu32 " name: %s, active_profile: %s avail: %d n_ports:%" PRIu32,
        __func__, si->index, si->name, si->active_profile2->name,
        si->active_profile2->available, si->n_ports);

    if ((strcmp(si->active_profile2->name, "off") == 0)
        && (si->index == dc->bt_src_card_id_)) {
        for (auto p = si->profiles2; *p; p++) {
            ADK_LOG_INFO(
                LOGTAG "%s profiles name: %s: priority:%" PRIu32 " avail: %d",
                __func__, (*p)->name, (*p)->priority, (*p)->available);

            if ((strcmp((*p)->name, "a2dp_source") == 0) && (*p)->available) {
                for (auto p = si->ports; *p; p++) {
                    ADK_LOG_INFO(LOGTAG "%s ports name: %s: avail: %d: direction: %d",
                        __func__, (*p)->name, (*p)->available, (*p)->direction);
                    if ((PA_DIRECTION_INPUT == (*p)->direction)
                        && ((*p)->available)) {
                        ADK_LOG_INFO(
                            LOGTAG "%s bt card profile is available, set the profile to a2dp_source",
                            __func__);
                        pa_operation_unref(pa_context_set_card_profile_by_index(
                            dc->context_, si->index, "a2dp_source",
                            simple_callback, NULL));
                        break;
                    }
                }
                break;
            }
        }
    }
}

void DeviceController::pa_src_output_new_cb(pa_context *c, const pa_source_output_info *si,
    int eol, void *userdata) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    if ((dc->bt_mode_ == BtMode::SPLIT) || eol)
        return;

    ADK_LOG_INFO(LOGTAG "%s: index:%" PRIu32 " name: %s, source: %" PRIu32 " mute: %d, corked: %d", __func__,
        si->index, si->name, si->source, si->mute, si->corked);

    if ((PA_INVALID_INDEX != dc->bt_src_id_) && (dc->bt_src_id_ == si->source)) {
        //Update the card profile to off
        for (auto const &card : dc->cards_) {
            ADK_LOG_INFO(LOGTAG "Active profile: %s, index:%" PRIu32, card.second.c_str(), card.first);

            if (card.first == dc->bt_src_card_id_) {
                ADK_LOG_INFO(LOGTAG "%s bt card found update the profile to a2dp_source", __func__);
                pa_operation_unref(pa_context_set_card_profile_by_index(
                    dc->context_, card.first, "a2dp_source", simple_callback, NULL));
                break;
            }
        }
    }
}

void DeviceController::pa_src_output_change_cb(pa_context *c, const pa_source_output_info *si,
    int eol, void *userdata) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    if ((dc->bt_mode_ == BtMode::SPLIT) || eol)
        return;

    ADK_LOG_INFO(LOGTAG "%s: index:%" PRIu32 " name: %s, source: %" PRIu32 " mute: %d, corked: %d", __func__,
        si->index, si->name, si->source, si->mute, si->corked);
}

void DeviceController::load_module_bt_proxy_remap_cb(pa_context *c, uint32_t idx, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (idx == PA_INVALID_INDEX) {
        ADK_LOG_INFO(LOGTAG "BT Proxy Remap Module load Failure %s\n", pa_strerror(pa_context_errno(c)));
        pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
        return;
    }
    ADK_LOG_INFO(LOGTAG "%s Success id %d", __func__, idx);
    dc->bt_remap_owner_id_ = idx;
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
}

void DeviceController::unload_module_bt_proxy_remap_cb(pa_context *c, int success, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (success) {
        ADK_LOG_INFO(LOGTAG "%s Success\n", __func__);
    } else {
        ADK_LOG_INFO(LOGTAG "%s Failure\n", __func__);
    }
    dc->bt_remap_owner_id_ = PA_INVALID_INDEX;
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
}

void DeviceController::load_module_hdmi_proxy_remap_cb(
    pa_context *c, uint32_t idx, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (idx == PA_INVALID_INDEX) {
        ADK_LOG_ERROR(LOGTAG "HDMI Proxy Remap Module load Failure %s\n",
            pa_strerror(pa_context_errno(c)));
    } else {
        ADK_LOG_INFO(LOGTAG "%s Success idx %" PRIu32, __func__, idx);
    }
    dc->hdmi_remap_owner_id_ = idx;
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
    return;
}

void DeviceController::unload_module_hdmi_proxy_remap_cb(pa_context *c, int success, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    ADK_LOG_INFO(LOGTAG "%s completed %d\n", __func__, success);
    dc->hdmi_remap_owner_id_ = PA_INVALID_INDEX;
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
    return;
}

void DeviceController::load_module_cb2(pa_context *c, uint32_t idx, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (idx == PA_INVALID_INDEX) {
        ADK_LOG_INFO(LOGTAG "BT Proxy Remap Module load Failure %s\n", pa_strerror(pa_context_errno(c)));
        return;
    }
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
}

void DeviceController::load_module_cb(pa_context *c, uint32_t idx, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (idx == PA_INVALID_INDEX) {
        ADK_LOG_INFO(LOGTAG "Bluetooth discover Module load Failure %s\n", pa_strerror(pa_context_errno(c)));
        return;
    }
    dc->bt_discover_id_ = idx;
    ADK_LOG_INFO(LOGTAG "Bluetooth discover Module load Successfull with ID %u\n", idx);
}

void DeviceController::load_module_user_config_remap(pa_context *c, uint32_t idx, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (idx == PA_INVALID_INDEX) {
        ADK_LOG_INFO(LOGTAG "User Config Remap Module load Failure %s\n", pa_strerror(pa_context_errno(c)));
        pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
        return;
    }
    ADK_LOG_INFO(LOGTAG "%s Success id %d", __func__, idx);
    dc->user_config_remap_module_id = idx;
    dc->sinks_info_[ID_SPEAKER].enabled = true;
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
}

void DeviceController::load_module_spdif_optical_remap_cb(pa_context *c, uint32_t idx, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (idx == PA_INVALID_INDEX) {
        ADK_LOG_INFO(LOGTAG "%s %s\n", __func__, pa_strerror(pa_context_errno(c)));
    } else {
        ADK_LOG_INFO(LOGTAG "%s Success id %d", __func__, idx);
        dc->sinks_info_[ID_OPTICAL].enabled = true;
    }
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
}

void DeviceController::unload_module_spdif_optical_remap_cb(pa_context *c, int success, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (success) {
        ADK_LOG_INFO(LOGTAG "%s Success\n", __func__);
        dc->sinks_info_[ID_OPTICAL].enabled = false;
    } else {
        ADK_LOG_INFO(LOGTAG "%s Failure %s\n", __func__, pa_strerror(pa_context_errno(c)));
    }
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
}

void DeviceController::load_module_spdif_coaxial_remap_cb(pa_context *c, uint32_t idx, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (idx == PA_INVALID_INDEX) {
        ADK_LOG_INFO(LOGTAG "%s %s\n", __func__, pa_strerror(pa_context_errno(c)));
    } else {
        ADK_LOG_INFO(LOGTAG "%s Success id %d", __func__, idx);
        dc->sinks_info_[ID_COAXIAL].enabled = true;
    }
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
}

void DeviceController::unload_module_spdif_coaxial_remap_cb(pa_context *c, int success, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (success) {
        ADK_LOG_INFO(LOGTAG "%s Success\n", __func__);
        dc->sinks_info_[ID_COAXIAL].enabled = false;
    } else {
        ADK_LOG_INFO(LOGTAG "%s Failure %s\n", __func__, pa_strerror(pa_context_errno(c)));
    }
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
}

void DeviceController::spdif_optical_mute_cb(pa_context *c, int success, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (success) {
        ADK_LOG_INFO(LOGTAG "%s Success\n", __func__);
        dc->sinks_info_[ID_OPTICAL].muted = dc->input_mute_;
    } else {
        ADK_LOG_INFO(LOGTAG "%s Failure %s\n", __func__, pa_strerror(pa_context_errno(c)));
    }
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
}

void DeviceController::spdif_coaxial_mute_cb(pa_context *c, int success, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (success) {
        ADK_LOG_INFO(LOGTAG "%s Success\n", __func__);
        dc->sinks_info_[ID_COAXIAL].muted = dc->input_mute_;
    } else {
        ADK_LOG_INFO(LOGTAG "%s Failure %s\n", __func__, pa_strerror(pa_context_errno(c)));
    }
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
}

void DeviceController::speaker_sink_mute_cb(pa_context *c, int success, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (success) {
        ADK_LOG_INFO(LOGTAG "%s Success\n", __func__);
        dc->sinks_info_[ID_SPEAKER].muted = dc->input_mute_;
    } else {
        ADK_LOG_INFO(LOGTAG "%s Failure %s\n", __func__, pa_strerror(pa_context_errno(c)));
    }
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
}

void DeviceController::hdmi_sink_mute_cb(pa_context *c, int success, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (success) {
        ADK_LOG_INFO(LOGTAG "%s Success\n", __func__);
        dc->sinks_info_[ID_HDMI].muted = dc->input_mute_;
    } else {
        ADK_LOG_INFO(LOGTAG "%s Failure %s\n", __func__, pa_strerror(pa_context_errno(c)));
    }
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
}

void DeviceController::speaker_sink_port_speaker_cb(pa_context *c, int success, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (success) {
        ADK_LOG_INFO(LOGTAG "%s Success\n", __func__);
        dc->sinks_info_[ID_SPEAKER].port = kSpeaker;
    } else {
        ADK_LOG_INFO(LOGTAG "%s Failure %s\n", __func__, pa_strerror(pa_context_errno(c)));
    }
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
}

void DeviceController::speaker_sink_port_lineout_cb(pa_context *c, int success, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (success) {
        ADK_LOG_INFO(LOGTAG "%s Success\n", __func__);
        dc->sinks_info_[ID_SPEAKER].port = "lineout";
    } else {
        ADK_LOG_INFO(LOGTAG "%s Failure %s\n", __func__, pa_strerror(pa_context_errno(c)));
    }
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
}

void DeviceController::load_module_downmix_remap(pa_context *c, uint32_t idx, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (idx == PA_INVALID_INDEX) {
        ADK_LOG_INFO(LOGTAG "Downmix Remap Module load Failure %s\n", pa_strerror(pa_context_errno(c)));
        pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
        return;
    }
    ADK_LOG_INFO(LOGTAG "%s Success id %d", __func__, idx);
    dc->downmix_remap_module_id = idx;
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
}

void DeviceController::unload_module_user_config_remap(pa_context *c, int success, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (success) {
        dc->sinks_info_[ID_SPEAKER].enabled = false;
        ADK_LOG_INFO(LOGTAG "%s Success\n", __func__);
    } else {
        ADK_LOG_INFO(LOGTAG "%s Failure\n", __func__);
    }
    dc->user_config_remap_module_id = PA_INVALID_INDEX;
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
}

void DeviceController::unload_module_downmix_remap(pa_context *c, int success, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    if (success) {
        ADK_LOG_INFO(LOGTAG "%s Success\n", __func__);
    } else {
        ADK_LOG_INFO(LOGTAG "%s Failure\n", __func__);
    }
    dc->downmix_remap_module_id = PA_INVALID_INDEX;
    pa_threaded_mainloop_signal(dc->GetPAMainloop(), false);
}

void DeviceController::SetBtSinkVolume(std::shared_ptr<adk::audiomanager::EventMsg> msg) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    if (!bt_snk_name_.empty()) {
        pa_operation *o = NULL;
        SinkVolumeInfo sink_info;
        pa_cvolume cv;

        sink_info.mainloop_ = mainloop_;
        double volume = msg->data.update_bt_sink_volume.volume;

        pa_threaded_mainloop_lock(mainloop_);

        o = pa_context_get_sink_info_by_name(context_, bt_snk_name_.c_str(), get_sink_volume_callback, &sink_info);
        while (o && pa_operation_get_state(o) != PA_OPERATION_DONE)
            pa_threaded_mainloop_wait(mainloop_);
        pa_operation_unref(o);

        pa_cvolume_set(&cv, sink_info.channels_, volume * (double)PA_VOLUME_NORM);
        pa_operation_unref(pa_context_set_sink_volume_by_name(context_, bt_snk_name_.c_str(), &cv, NULL, NULL));

        pa_threaded_mainloop_unlock(mainloop_);
    } else {
        ADK_LOG_INFO(LOGTAG "BT sink not available\n");
    }
}

void DeviceController::get_sink_volume_callback(pa_context *c, const pa_sink_info *i, int eol, void *userdata) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    SinkVolumeInfo *sink_info = (SinkVolumeInfo *)userdata;

    if (eol)
        return;

    sink_info->name_ = i->name;
    sink_info->id_ = i->index;
    sink_info->volume_ = (double)pa_cvolume_avg(&(i->volume)) / (double)PA_VOLUME_NORM;
    sink_info->channels_ = i->channel_map.channels;
    sink_info->mute_ = (i->mute) ? true : false;

    pa_threaded_mainloop_signal(sink_info->mainloop_, 0);
}

void DeviceController::HandleBtOutputControlEvent(std::shared_ptr<adk::audiomanager::EventMsg> msg) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);

    bt_snk_audio_disabled = msg->data.bt_output_control.disable_audio;

    if (!bt_snk_name_.empty()) {
        uint32_t si_index = snk_graph_.GetSinkInputIndex(bt_snk_name_);

        if (si_index != PA_INVALID_INDEX) {
            pa_threaded_mainloop_lock(mainloop_);
            pa_operation_unref(pa_context_set_sink_input_mute(context_,
                si_index, bt_snk_audio_disabled, simple_callback, this));
            pa_threaded_mainloop_unlock(mainloop_);
        }
    } else {
        ADK_LOG_INFO(LOGTAG "BT sink not available\n");
    }
}

void DeviceController::SetBtSinkMuteStatus(std::shared_ptr<adk::audiomanager::EventMsg> msg) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    if (!bt_snk_name_.empty()) {

        bool mute = msg->data.update_bt_sink_mute_status.mute;

        pa_threaded_mainloop_lock(mainloop_);
        pa_operation_unref(pa_context_set_sink_mute_by_name(context_,
            bt_snk_name_.c_str(), mute, simple_callback, this));
        pa_threaded_mainloop_unlock(mainloop_);
    } else {
        ADK_LOG_INFO(LOGTAG "BT sink not available\n");
    }
}

void DeviceController::UpdateQahwConfiguration() {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    uint16_t zoneCount = io_event_handler_.GetZoneCount();
    for (uint16_t i = 1; i <= zoneCount; i++) {
        UpdateHWChannelConfig(io_event_handler_.GetActiveProfileConfiguration(i), i);
        if (io_event_handler_.IsIntraI2SEnabled(i)) {
            UpdateIntraI2SChannelConfig(i);
        }
    }
}

void DeviceController::UpdateHWChannelConfig(ChannelConfigInfo *config, uint16_t zone_id) {
    int r;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;
    sd_bus *pa_add_bus;
    std::string obj_path("/org/pulseaudio/ext/qahw/primary");
    uint16_t channel_count = config->count;
    std::vector<std::string> channel_list = config->channelList;
    std::string bus_name = "";

    if ((io_event_handler_.IsIntraI2SEnabled(zone_id)) || (io_event_handler_.GetIntraI2SChannelCount(zone_id))) {
        if ((channel_count) % 2) {
            channel_count += 1;
            channel_list.push_back("aux31");
        }

        uint16_t i2s_channel_count = io_event_handler_.GetIntraI2SChannelCount(zone_id);
        std::vector<std::string> intra_zone_list = io_event_handler_.GetIntraI2SChannelList(zone_id);

        if (i2s_channel_count) {
            channel_count += 2;
            if (i2s_channel_count == 2) {
                channel_list.insert(channel_list.end(), intra_zone_list.begin(), intra_zone_list.end());
            } else {
                channel_list.insert(channel_list.end(), intra_zone_list.end() - 2, intra_zone_list.end());
            }
        }
    }

    ADK_LOG_INFO(LOGTAG "%s Channel Count: %" PRIu16 " ZoneId: %" PRIu16, __func__, channel_count, zone_id);

    if (channel_count == 0)
        return;


    pa_add_bus =  static_cast<sd_bus *>(audio_manager_.GetDBusConnection(adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));
    if (!pa_add_bus) {
         ADK_LOG_ERROR(LOGTAG " PA Address Bus connection is not available\n");
         return;
    }

    std::mutex* pa_addr_mutex = static_cast<std::mutex*>(audio_manager_.GetDBusProcessThreadMutex(adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));

    do {
        r = sd_bus_message_new_method_call(pa_add_bus, &m,
            kPulseAudioConnectionName,
            obj_path.c_str(),
            kPulseAudioQAHWModuleInterfaceName, "SetChannelConfig");

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to create method call message object for channel_config "
                "error %d - %s\n",
                r, strerror(-r));
            break;
        }

        r = sd_bus_message_open_container(m, SD_BUS_TYPE_STRUCT, "suas");
        if (r < 0)
            break;

        bus_name = "I2S" + std::to_string(zone_id);

        r = sd_bus_message_append(m, "s", bus_name.c_str());
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to append bus group %d - %s", r, strerror(-r));
            break;
        }

        r = sd_bus_message_append(m, "u", (uint32_t)channel_count);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to append channel count %d - %s", r, strerror(-r));
            break;
        }

        r = sd_bus_message_open_container(m, SD_BUS_TYPE_ARRAY, "s");
        if (r < 0)
            break;

        for (auto it = channel_list.begin(); it != channel_list.end(); it++) {
            r = sd_bus_message_append_basic(m, 's', ((*it).c_str()));
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to append channel list %d - %s", r, strerror(-r));
                return;
            }
        }

        r = sd_bus_message_close_container(m);
        if (r < 0)
            break;
        r = sd_bus_message_close_container(m);
        if (r < 0)
            break;
        std::lock_guard<std::mutex> bus_lock(*pa_addr_mutex);
        r = sd_bus_call(pa_add_bus, m, 0, &error, NULL);

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "%s sd_bus_call_method failed error %d - %s:%s\n",
                __func__, r, strerror(-r), error.message);
            break;
        }

        UpdateUserChannelConfig(io_event_handler_.GetActiveUserConfiguration(zone_id), zone_id);
    } while (0);

    if (NULL != m)
        sd_bus_message_unref(m);
    sd_bus_error_free(&error);
}

void DeviceController::UnloadUserConfig() {
    if (user_config_remap_module_id == PA_INVALID_INDEX) {
        ADK_LOG_ERROR(LOGTAG "%s invalid user_config_remap_module_id %d\n", __func__, user_config_remap_module_id);
        return;
    }
    pa_threaded_mainloop_lock(mainloop_);
    //Unload user config remap module
    WaitForPAOperationComplete(pa_context_unload_module(context_, user_config_remap_module_id, unload_module_user_config_remap, this));
    pa_threaded_mainloop_unlock(mainloop_);
    return;
}

void DeviceController::LoadUserConfig() {
    std::string snk_name = GetQahwSinkName(GetLatencyLevel());
    modarg_ = "sink_name=user_config_remap master=" + snk_name + " remix=no channels=2 channel_map=front-left,front-right";
    ADK_LOG_INFO(LOGTAG "Remap sink configuration for %s: %s", snk_name.c_str(), modarg_.c_str());
    pa_threaded_mainloop_lock(mainloop_);
    if (user_config_remap_module_id == PA_INVALID_INDEX) {
        WaitForPAOperationComplete(pa_context_load_module(context_, "module-remap-sink", modarg_.c_str(), load_module_user_config_remap, this));
    }
    pa_threaded_mainloop_unlock(mainloop_);
}

void DeviceController::UpdateUserChannelConfig(ChannelConfigInfo *config, uint16_t zone_id) {
    ADK_LOG_INFO(LOGTAG "%s user_config_remap_module_id %d\n", __func__, user_config_remap_module_id);

    if (user_config_remap_module_id == PA_INVALID_INDEX) {
        ADK_LOG_ERROR(LOGTAG "%s invalid user_config_remap_module_id %d\n", __func__, user_config_remap_module_id);
        return;
    }

    pa_threaded_mainloop_lock(mainloop_);
    //Unload user config remap module
    WaitForPAOperationComplete(pa_context_unload_module(context_, user_config_remap_module_id, unload_module_user_config_remap, this));

    std::string snk_name = GetQahwSinkName(GetLatencyLevel());
    modarg_ = "sink_name=user_config_remap master=" + snk_name;

    if ((config) && (config->count)) {
        std::string channels = " remix=no channels=" + std::to_string(config->count) + " ";
        std::string channel_map = "channel_map=";
        std::string master_channel_map = "master_channel_map=";
        std::vector<std::string> list = config->channelList;

        for (auto i = 0; i < list.size(); i++) {
            master_channel_map.append(list[i]);
            channel_map.append(list[i]);
            if (i == (list.size() - 1)) {
                break;
            }
            master_channel_map.append(",");
            channel_map.append(",");
        }

        modarg_ = modarg_ + channels + master_channel_map + " " + channel_map;
    }

    ADK_LOG_INFO(LOGTAG "Remap sink configuration for %s: %s", snk_name.c_str(), modarg_.c_str());
    WaitForPAOperationComplete(pa_context_load_module(context_, "module-remap-sink", modarg_.c_str(), load_module_user_config_remap, this));
    pa_threaded_mainloop_unlock(mainloop_);
}

void DeviceController::UpdateIntraI2SChannelConfig(uint16_t zone_id) {
    uint16_t i2s_channel_count = io_event_handler_.GetIntraI2SChannelCount(zone_id);
    ADK_LOG_INFO(LOGTAG "%s IntraZone Channel Count:%" PRIu16 " downmix_remap_module_id %d", __func__, i2s_channel_count, downmix_remap_module_id);

    if ((i2s_channel_count) && (downmix_remap_module_id != PA_INVALID_INDEX)) {
        pa_threaded_mainloop_lock(mainloop_);
        WaitForPAOperationComplete(pa_context_unload_module(context_, downmix_remap_module_id, unload_module_downmix_remap, this));

        std::string snk_name = (io_event_handler_.IsIntraI2SEnabled(zone_id)) ? ((audio_manager_.IsTimestampModeEnabled()) ? "offload0-downmix-ttp" : "offload0-downmix") : "downmix_proxy";
        std::string modarg = "sink_name=downmix_remap remix=no master=" + snk_name + " channels=2 channel_map=front-left,front-right ";
        std::string master_channel_map = "master_channel_map=";
        std::vector<std::string> list = io_event_handler_.GetIntraI2SChannelList(zone_id);

        for (auto i = list.size() - 2; i < list.size(); i++) {
            master_channel_map.append(list[i]);
            if (i == (list.size() - 1)) {
                break;
            }
            master_channel_map.append(",");
        }

        modarg = modarg + master_channel_map;
        ADK_LOG_INFO(LOGTAG "Remap sink configuration for %s: %s", snk_name.c_str(), modarg.c_str());
        WaitForPAOperationComplete(pa_context_load_module(context_, "module-remap-sink", modarg.c_str(), load_module_downmix_remap, this));
        pa_threaded_mainloop_unlock(mainloop_);
    }
}

std::map<std::string, uint32_t> DeviceController::GetPASourcesList() {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    return src_list_;
}

void DeviceController::GetPASourceDeviceInfo(std::string name, std::shared_ptr<PASourceDeviceInfo> pa_si) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    if (context_) {
        pa_threaded_mainloop_lock(mainloop_);
        WaitForPAOperationComplete(pa_context_get_source_info_by_name(context_, name.c_str(), get_src_info_by_name_cb, &pa_si));
        pa_threaded_mainloop_unlock(mainloop_);
    } else
        ADK_LOG_INFO(LOGTAG "%s pa context is NULL", __func__);
}

void DeviceController::OnBTSinkDelayUdpate(std::shared_ptr<adk::audiomanager::EventMsg> msg) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    uint64_t delay = (uint64_t)msg->data.bt_delay_update.delay;
    UpdateSinkDelay(bt_snk_name_, delay);
}

void DeviceController::OnGSTPipelineDelayUpdate(std::shared_ptr<adk::audiomanager::EventMsg> msg) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
#if 0
    std::lock_guard<std::mutex> compute_delay_lock(latency_mtx_);
    const char *name = msg->data.src_pipeline_delay_update.src_name;
    std::string pa_src_name = GetQahwSourceName(name);
    auto it = gst_pipeline_delay_.find(pa_src_name);
    if (it != gst_pipeline_delay_.end()) {
        it->second = msg->data.src_pipeline_delay_update.src_delay;
        std::thread up_th(&DeviceController::UpdateTTPOffset, this, pa_src_name);
        up_th.detach();
    }
#endif
}

void DeviceController::SinkGraphDelayUpdate(uint64_t delay) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    delay = delay + PA_RENDER_QUEUE_DELAY;
    ADK_LOG_DEBUG(LOGTAG "%s old delay:%" PRIu64 " new delay:%" PRIu64, __func__, snk_graph_delay_, delay);
    if (snk_graph_delay_ == delay)
        return;
    snk_graph_delay_ = delay;
    std::thread emit_th(&IOEventsHandler::PADelayUpdated, &io_event_handler_);
    emit_th.detach();

    if(DeviceController::IsLiveSourceServiceConfigured() == false) {
        std::thread up_th(&DeviceController::UpdateTTPOffsetToLiveSources, this);
        up_th.detach();
    }
}

void DeviceController::UpdateSinkDelay(std::string snk_name, uint64_t delay) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    snk_graph_.UpdateSinkNodeDelay(snk_name, delay);
}

uint64_t DeviceController::ComputeTTPOffset(uint64_t pipeline_delay) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    std::lock_guard<std::mutex> compute_delay_lock(latency_mtx_);
    return snk_graph_.ComputeTTPOffset(pipeline_delay);
}

void DeviceController::UpdateTTPOffsetToLiveSources() {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    UpdateTTPOffset("regular-linein");
    UpdateTTPOffset("regular-spdif-in");
    UpdateTTPOffset("regular-hdmi-in");
    UpdateTTPOffset("regular-hdmi-arc");
    UpdateTTPOffset("iec61937-spdif-in");
    UpdateTTPOffset("iec61937-hdmi-in");
    UpdateTTPOffset("iec61937-hdmi-arc");
}

void DeviceController::UpdateTTPOffset(std::string pa_src_name) {
    ADK_LOG_DEBUG(LOGTAG "%s %s", __func__, pa_src_name.c_str());

    if (!audio_manager_.IsTimestampModeEnabled())
        return;

    int r;
    auto it = live_src_.find(pa_src_name);

    if (it != live_src_.end()) {
        if (PA_SOURCE_RUNNING != it->second.state_) {
            ADK_LOG_DEBUG(LOGTAG "%s %s not in running state", __func__, pa_src_name.c_str());
            return;
        }

        uint64_t TTPOffset = gst_pipeline_delay_.at(pa_src_name) + snk_graph_delay_;
        ADK_LOG_INFO(LOGTAG "%s TTP(%" PRIu64 " us) = GST(%" PRIu64 " us) +  PA(%" PRIu64 " us)", __func__, TTPOffset, gst_pipeline_delay_.at(pa_src_name), snk_graph_delay_);

        uint32_t pa_src_index = it->second.index_;
        sd_bus_error error = SD_BUS_ERROR_NULL;
        sd_bus_message *m = NULL;
        sd_bus *pa_add_bus;
        std::string obj_path("/org/pulseaudio/ext/qahw/source");

        pa_add_bus =  static_cast<sd_bus *>(audio_manager_.GetDBusConnection(adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));
        if (!pa_add_bus) {
            ADK_LOG_ERROR(LOGTAG " PA Address Bus connection is not available\n");
            return;
        }

        std::mutex* pa_addr_mutex = static_cast<std::mutex*>(audio_manager_.GetDBusProcessThreadMutex(adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));
        do {
            ADK_LOG_DEBUG(LOGTAG "%s PA source index: %" PRIu32, __func__, pa_src_index);
            obj_path = obj_path + std::to_string(pa_src_index);

            r = sd_bus_message_new_method_call(pa_add_bus, &m,
                kPulseAudioConnectionName,
                obj_path.c_str(),
                kPulseAudioQAHWSourceInterfaceName, "SetTTPOffset");

            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG
                    "Failed to create method call message object for channel_config "
                    "error %d - %s\n",
                    r, strerror(-r));
                break;
            }

            r = sd_bus_message_append(m, "t", TTPOffset);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to append delay %d - %s", r, strerror(-r));
                break;
            }
            std::lock_guard<std::mutex> bus_lock(*pa_addr_mutex);
            r = sd_bus_call(pa_add_bus, m, 0, &error, NULL);

            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG
                    "%s sd_bus_call_method failed error %d - %s:%s\n",
                    __func__, r, strerror(-r), error.message);
                break;
            }

        } while (0);

        if (NULL != m)
            sd_bus_message_unref(m);
        sd_bus_error_free(&error);
    }
    ADK_LOG_DEBUG(LOGTAG "%s EXIT", __func__);
}

uint64_t DeviceController::GetSinkGraphDelay() {
    return snk_graph_delay_;
}

std::string DeviceController::GetQahwSourceName(std::string src_name) {
    ADK_LOG_INFO(LOGTAG "%s %s", __func__, src_name.c_str());

    // To remove "-in" from source name in order to address all hdmi and spdif source devices.
    if ((src_name.compare("hdmi-in") == 0) || (src_name.compare("spdif-in") == 0)) {
        src_name.erase(src_name.end() - 3, src_name.end());
    }

    for (auto i : live_src_) {
        if (i.first.find(src_name) != std::string::npos) {
            return i.first;
        }
    }

    return {};
}

bool DeviceController::IsLiveTTPSource(std::string src_name) {
    ADK_LOG_INFO(LOGTAG "%s %s", __func__, src_name.c_str());
    if (src_name.compare("regular-linein") == 0)
        return true;
    else if (src_name.compare("regular-spdif-in") == 0)
        return true;
    else if (src_name.compare("regular-hdmi-in") == 0)
        return true;
    else if (src_name.compare("regular-hdmi-arc") == 0)
        return true;
    else if (src_name.compare("iec61937-spdif-in") == 0)
        return true;
    else if (src_name.compare("iec61937-hdmi-in") == 0)
        return true;
    else if (src_name.compare("iec61937-hdmi-arc") == 0)
        return true;
    else
        return false;
}

int DeviceController::update_clock_params_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_INFO(LOGTAG "ASYNC:%s", __func__);
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    const sd_bus_error *e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR(LOGTAG "clock switch failed %d : %s\n", sd_bus_error_get_errno(e), e->message);
        dc->selected_source_ = "none";
        if(dc->is_setsource_from_mcu_)
            dc->io_event_handler_.SetSourceEvent(kSetSourceFailed);
        return -1;
    }
    dc->active_clock_type_ = dc->transient_clock_type_;
    dc->active_clock_frequency_ = dc->transient_clock_frequency_;
    return 1;
}
void DeviceController::UpdateClockParams(std::string clock_type, uint64_t clock_frequency) {
    ADK_LOG_INFO(LOGTAG "%s %s %" PRIu64, __func__, clock_type.c_str(), clock_frequency);
    std::string clk_params;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;
    sd_bus *pa_add_bus;
    int r;
    transient_clock_type_ = clock_type;
    transient_clock_frequency_ = clock_frequency;

    if (clock_type.compare(kClockExternal) == 0) {
        clk_params = "clock=1;";
    } else {
        clk_params = "clock=0;";
    }

    clk_params += "clock_frequency=" + std::to_string(clock_frequency) + ";bus=I2S1";

    pa_add_bus = static_cast<sd_bus *>(audio_manager_.GetDBusConnection(adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));
    do {
        r = sd_bus_message_new_method_call(pa_add_bus, &m,
            kPulseAudioConnectionName,
            kPulseAudioQAHWPrimaryObjectPath,
            kPulseAudioQAHWModuleInterfaceName, "SetParametersAsync");

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to create method call message object for SetParametersAsync "
                "error %d - %s\n",
                r, strerror(-r));
            break;
        }

        r = sd_bus_message_append(m, "s", clk_params.c_str());
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to append clock params %d - %s", r, strerror(-r));
            break;
        }
        r = sd_bus_call_async(pa_add_bus, NULL, m, update_clock_params_cb, this, 0);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "%s sd_bus_call_method failed error %d - %s:%s\n",
                __func__, r, strerror(-r), error.message);
            break;
        }
    } while (0);

    if (NULL != m)
        sd_bus_message_unref(m);
    sd_bus_error_free(&error);
    ADK_LOG_DEBUG(LOGTAG "%s EXIT", __func__);
}

void DeviceController::OnClockSwitchDone(void* userdata) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);

    switch (active_mode_) {
        case LoopbackMode::ARM: {
            ADK_LOG_INFO(LOGTAG "%s CreateLoopback on ARM for %s", __func__, selected_source_.c_str());

            //if clock is external do playback on root-sink
            if(active_clock_type_.compare(kClockExternal) == 0) {
                if(playback_on_root_sink(true)) {
                    ADK_LOG_ERROR(LOGTAG "%s Cannot set playback on root sink", __func__);
                    DeviceController *dc = static_cast<DeviceController *>(userdata);
                    if(dc->is_setsource_from_mcu_)
                        dc->io_event_handler_.SetSourceEvent(kSetSourceFailed);
                    dc->UpdateSource("none");
                    return;
                }
            } else {
                //if clock is internal do playback on default sink
                if(playback_on_root_sink(false)) {
                    ADK_LOG_ERROR(LOGTAG "%s Cannot set playback on default sink", __func__);
                    DeviceController *dc = static_cast<DeviceController *>(userdata);
                    if(dc->is_setsource_from_mcu_)
                        dc->io_event_handler_.SetSourceEvent(kSetSourceFailed);
                    dc->UpdateSource("none");
                    return;
                }
            }

            pa_threaded_mainloop_lock(mainloop_);
            arm_loopback_.CreateLoopback(selected_source_, selected_sinks_);
            pa_threaded_mainloop_unlock(mainloop_);
        } break;
        case LoopbackMode::DSP: {
            ADK_LOG_INFO(LOGTAG "%s CreateLoopback on DSP for %s", __func__, selected_source_.c_str());
            pa_threaded_mainloop_lock(mainloop_);
            dsp_loopback_.CreateLoopback(selected_source_, selected_sinks_);
            pa_threaded_mainloop_unlock(mainloop_);
        } break;
    }
    io_event_handler_.SourceUpdated();
    io_event_handler_.EmitPropertyChangedSignalOnSessionBus(DBUS_PROP_CLOCK);
    if(is_setsource_from_mcu_)
        io_event_handler_.SetSourceEvent(kSetSourceSuccessful);
}
std::string DeviceController::GetActiveClockType() {
    return active_clock_type_;
}

bool DeviceController::IsSourceSupported(std::string source){
    if(std::find(sources_.begin(), sources_.end(), source) != sources_.end())
        return true;
    else
        return false;
}
int DeviceController::on_clock_switch_cb(sd_bus_message *m, void *userdata, sd_bus_error *err) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    int32_t status;
    int r = sd_bus_message_read_basic(m, 'i', &status);
    if(r < 0){
        ADK_LOG_ERROR(LOGTAG "%s Failed to parse response message:%s\n", __func__, strerror(-r));
        return r;
    }
    ADK_LOG_INFO(LOGTAG "%s %d", __func__, status);
    if (status == 0) {
        dc->OnClockSwitchDone(userdata);
    } else {
        ADK_LOG_ERROR(LOGTAG "%s Clock switch failed", __func__);
        if(dc->is_setsource_from_mcu_)
            dc->io_event_handler_.SetSourceEvent(kSetSourceFailed);
        dc->UpdateSource("none");
    }
    return r;
}

int DeviceController::on_spdif_in_csi_update_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *err) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    const uint8_t *value_array = NULL;
    size_t array_size;

    int r = sd_bus_message_read_array(m, 'y' /*SD_BUS_TYPE_BYTE*/,
            reinterpret_cast<const void **>(&value_array), &array_size);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to parse signal message %d-%s",
                __func__, r, strerror(-r));
    } else {
        dc->io_event_handler_.PASourceChannelStatusUpdate("spdif-in", value_array, array_size);
    }

    return r;
}

int DeviceController::on_minimum_latency_update_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *err) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    const char *sink_name;
    std::uint64_t latency;

    int r = sd_bus_message_read(m, "ts", &latency, &sink_name);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to parse signal message %d-%s",
                __func__, r, strerror(-r));
    } else {
        ADK_LOG_INFO(LOGTAG "%s sink_name: %s and latency %"PRIu64, __func__, sink_name, latency);
        std::string s_name = std::string(sink_name);
        //spawn a thread so that this callback will not be blocked during Dbus calls
        std::thread th(&SinkGraph::UpdateSinkLatency, &(dc->snk_graph_), s_name, latency);
        th.detach();
    }
    //todo unref dbus message (and sink_name?)
    return r;
}

int DeviceController::StartListenForPASignal(sd_bus *dbus_conn, const char *obj_path,
    const char *sig_name) {
    ADK_LOG_INFO(LOGTAG "%s :: Enter", __func__);
    if ( (!dbus_conn) || (!sig_name) || (!obj_path)) {
        ADK_LOG_ERROR(LOGTAG "%s :: Empty dbus connection, empty signal name or "
                "empty object path is currently not supported", __func__);
        return -1;
    }

    sd_bus_message *msg = nullptr;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int r = 0;

    do {
        ADK_LOG_INFO(LOGTAG "%s :: Send ListenForSignal for %s from %s", __func__,
                sig_name, obj_path);
        r = sd_bus_message_new_method_call(dbus_conn, &msg,
                kPulseAudioConnectionName,
                kPulseAudioCoreObjectPath,
                kPulseAudioCoreInterfaceName, "ListenForSignal");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s :: Create method call for ListenForSignal failed %d - %s",
                     __func__, r, strerror(-r));
            break;
        }

        r = sd_bus_message_append_basic(msg, 's', sig_name);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s :: Failed to append signal %s", __func__, sig_name);
            break;
        }

        //Receive signal from object thats sending this
        r = sd_bus_message_append(msg, "ao", 1, obj_path);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s :: Failed to append object path %s", __func__, obj_path);
            break;
        }

        r = sd_bus_call(dbus_conn, msg, 0, &error, nullptr);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s :: sd_bus_call_method for ListenForSignal failed %d - %s",
                    __func__, r, strerror(-r));
            break;
        }

        ADK_LOG_INFO(LOGTAG "%s :: ListenForSignal successful", __func__);
    } while(0);

    sd_bus_message_unref(msg);
    sd_bus_error_free(&error);

    ADK_LOG_INFO(LOGTAG "%s :: Exit", __func__);
    return r;
}

int DeviceController::StopListenForPASignal(sd_bus *dbus_conn, const char *sig_name) {
    ADK_LOG_INFO(LOGTAG "%s :: Enter", __func__);
    if (!dbus_conn) {
        ADK_LOG_ERROR(LOGTAG "%s :: Empty dbus connection, not supported", __func__);
        return -1;
    }

    sd_bus_message *msg = nullptr;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int r = 0;

    do {
        r = sd_bus_message_new_method_call(dbus_conn, &msg,
                kPulseAudioConnectionName,
                kPulseAudioCoreObjectPath,
                kPulseAudioCoreInterfaceName, "StopListeningForSignal");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s :: Create method call for StopListeningForSignal "
                    "failed %d - %s", __func__, r, strerror(-r));
            break;
        }

        ADK_LOG_INFO(LOGTAG "%s :: Send StopListeningForSignal for %s", __func__,
                (sig_name ? sig_name : "all signals"));
        r = sd_bus_message_append_basic(msg, 's', sig_name);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s :: Failed to append signal for StopListeningForSignal "
                    "%d - %s", __func__, r, strerror(-r));
            break;
        }

        r = sd_bus_call(dbus_conn, msg, 0, &error, nullptr);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s :: sd_bus_call_method for StopListeningForSignal failed "
                     "%d - %s", __func__, r, strerror(-r));
            break;
        }

        ADK_LOG_INFO(LOGTAG "%s :: StopListeningForSignal successful", __func__);
    } while(0);

    sd_bus_message_unref(msg);
    sd_bus_error_free(&error);

    ADK_LOG_INFO(LOGTAG "%s :: Exit", __func__);
    return r;
}

void DeviceController::InitListeningForPASignals() {
    if ((!is_ext_mclock_available_) && (!is_csi_signal_needed_)) {
        ADK_LOG_ERROR(LOGTAG "%s :: Not listening for any pulseaudio signals\n", __func__);
        return;
    }

    auto pa_bus = static_cast<sd_bus *>(audio_manager_.GetDBusConnection(
            adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));

    if (is_ext_mclock_available_) {
        int ret = StartListenForPASignal(pa_bus, kPulseAudioQAHWPrimaryObjectPath,
                kClockSetParamsAsyncDoneSignalName);
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "%s :: Failed to register for SetParamsAsyncEventDone signal"
                    "%d - %s\n", __func__, ret, strerror(-ret));
            return;
        }

        // add callback for external clock set params done signal
        ret = sd_bus_match_signal(pa_bus, NULL, NULL, kPulseAudioQAHWPrimaryObjectPath,
                kPulseAudioQAHWModuleInterfaceName, kClockSetParamsAsyncDoneSignal,
                DeviceController::on_clock_switch_cb, this);
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "%s :: Failed to register callback for SetParamsAsyncEventDone"
                    "signal %d - %s\n", __func__, ret, strerror(-ret));
        } else {
            ADK_LOG_INFO(LOGTAG "%s :: registered for SetParamsAsyncEventDone signal\n", __func__);
        }
    }

    if (is_csi_signal_needed_) {
        int ret = StartListenForPASignal(pa_bus, kSPDIFRXObjectPath,
                kSPDIFRXChannelStatusUpdateSignalName);
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "%s :: Failed to register for SPDIF RX ChannelStatusUpdate"
                    " signal %d - %s", __func__, ret, strerror(-ret));
            return;
        }

        // add callback for source csi update signal
        ret = sd_bus_match_signal(pa_bus, NULL, NULL, kSPDIFRXObjectPath,
                kPulseAudioQAHWModuleInterfaceName, kSPDIFRXChannelStatusUpdateSignal,
                DeviceController::on_spdif_in_csi_update_cb, this);
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "%s :: Failed to register callback for SPDIF RX"
                    " ChannelStatusUpdate signal %d - %s", __func__, ret, strerror(-ret));
        } else {
            ADK_LOG_INFO(LOGTAG "%s :: registered for SPDIF RX ChannelStatusUpdate signal",
                    __func__);
        }
    }

    return;
}

void DeviceController::StartListenforMinimumLatenyUpdateSignal(uint32_t sink_index) {
    ADK_LOG_INFO(LOGTAG "%s :: Enter", __func__);
    int ret;
    auto pa_bus = static_cast<sd_bus *>(audio_manager_.GetDBusConnection(
            adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));
    std::string obj_path = kDbusMinimumLatencyUpdatePathPrefix + std::to_string(sink_index);
    ret = StartListenForPASignal(pa_bus, obj_path.c_str(), kDbusMinimumLatencyUpdateSignalName);
    if (ret < 0) {
        ADK_LOG_ERROR(LOGTAG "%s :: Failed to register for MinimumLatencyUpdate"
                " signal %d - %s", __func__, ret, strerror(-ret));
        return;
    }

    // add callback for minimum latency update signal
    ret = sd_bus_match_signal(pa_bus, NULL, NULL, obj_path.c_str(),
            kDbusMinimumLatencyUpdatePathIntf, kDbusMinimumLatencyUpdateSignal,
            DeviceController::on_minimum_latency_update_cb, this);
    if (ret < 0) {
        ADK_LOG_ERROR(LOGTAG "%s :: Failed to register callback for MinimumLatencyUpdate"
                " signal %d for sink %d - %s", __func__, ret, sink_index, strerror(-ret));
    } else {
        ADK_LOG_INFO(LOGTAG "%s :: registered for MinimumLatencyUpdate signal for sink %d",
                __func__, sink_index);
    }

    ADK_LOG_INFO(LOGTAG "%s :: Exit", __func__);
    return;
}

void DeviceController::DeInitListeningForPASignals() {
    ADK_LOG_INFO(LOGTAG "%s :: Enter", __func__);
    auto pa_bus = static_cast<sd_bus *>(audio_manager_.GetDBusConnection(
            adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));

    if(is_ext_mclock_available_) {
        int ret = StopListenForPASignal(pa_bus, kClockSetParamsAsyncDoneSignalName);
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "%s :: Failed to unregister for SetParamsAsyncEventDone "
                    "signal %d - %s\n", __func__, ret, strerror(-ret));
        } else {
            ADK_LOG_INFO(LOGTAG "%s :: unregistered for SetParamsAsyncEventDone signal\n",
                    __func__);
        }
    }

    if (is_csi_signal_needed_) {
        int ret = StopListenForPASignal(pa_bus, kSPDIFRXChannelStatusUpdateSignalName);
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "%s :: Failed to unregister for SPDIF RX "
                    "ChannelStatusUpdate signal %d - %s", __func__, ret, strerror(-ret));
        } else {
            ADK_LOG_INFO(LOGTAG "%s :: unregistered for SPDIF RX ChannelStatusUpdate signal",
                    __func__);
        }
    }
    ADK_LOG_INFO(LOGTAG "%s :: Exit", __func__);
    return;
}

void DeviceController::StopListenforMinimumLatenyUpdateSignal(uint32_t sink_index) {
    ADK_LOG_INFO(LOGTAG "%s :: Enter", __func__);
    int ret;
    auto pa_bus = static_cast<sd_bus *>(audio_manager_.GetDBusConnection(
            adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));
    ret = StopListenForPASignal(pa_bus, kDbusMinimumLatencyUpdateSignalName);
    if (ret < 0) {
        ADK_LOG_ERROR(LOGTAG "%s :: Failed to unregister for Minimum Latency "
                "Update signal %d for sink %d - %s", __func__, ret, sink_index, strerror(-ret));
    } else {
        ADK_LOG_INFO(LOGTAG "%s :: unregistered for MinimumLatencyUpdate signal for sink %d",
                __func__, sink_index);
    }
    ADK_LOG_INFO(LOGTAG "%s :: Exit", __func__);
}

int DeviceController::SetPAMethodCallForBytesArray(const char *obj_path, const char *iface_path,
    const char *method_name, const uint8_t *value, size_t length) {
    if ((!obj_path) || (!iface_path) || (!method_name)) {
        ADK_LOG_ERROR(LOGTAG "%s :: Empty input variable is currently not supported", __func__);
        return -1;
    }
    ADK_LOG_INFO(LOGTAG "%s :: Enter obj_path : %s, interface : %s, method : %s",
            __func__, obj_path, iface_path, method_name);

    sd_bus_message *msg = nullptr;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int r = 0;
    auto pa_bus = static_cast<sd_bus *>(audio_manager_.GetDBusConnection(
            adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));
    auto pa_mutex = static_cast<std::mutex*>(audio_manager_.GetDBusProcessThreadMutex(
            adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));

    do {
        r = sd_bus_message_new_method_call(pa_bus, &msg,
                kPulseAudioConnectionName,
                obj_path, iface_path, method_name);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s :: Create method call for %s failed %d - %s",
                    __func__, method_name, r, strerror(-r));
            break;
        }

        r = sd_bus_message_append_array(msg, SD_BUS_TYPE_BYTE, value, length);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s :: Failed to append data for %s", __func__, method_name);
            break;
        }

        std::lock_guard<std::mutex> bus_lock(*pa_mutex);
        r = sd_bus_call(pa_bus, msg, 0, &error, nullptr);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s :: sd_bus_call_method for %s failed %d - %s",
                    __func__, method_name, r, strerror(-r), error.message);
            break;
        }

        ADK_LOG_INFO(LOGTAG "%s :: sd_bus_call_method for %s successful", __func__, method_name);
    } while(0);

    sd_bus_message_unref(msg);
    sd_bus_error_free(&error);

    ADK_LOG_INFO(LOGTAG "%s :: Exit", __func__);
    return r;
}

uint32_t DeviceController::GetSinkIndex(std::string snk_name) {
    ADK_LOG_INFO(LOGTAG "%s %s", __func__, snk_name.c_str());
    return snk_graph_.GetSinkIndex(snk_name);
}

DeviceController::~DeviceController() = default;
