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

#include "global-controller.h"
#include "adk/log.h"

#include <algorithm>
#include <condition_variable>
#include <cstdlib>
#include <fstream>
#include <regex>
#include <thread>
#include <tuple>

using namespace std::placeholders;

#define LOGTAG "GLOBAL_CONTROLLER "

#define ACTIVE_ROLE_NAME_START_POS 26
#define TRIGGER_ROLE_NAME_START_POS 13
#define RECOVERY_ITERATION 5

static constexpr const char kOffloadHdmiSinkName[] = "offload-hdmi-out";
std::mutex sink_list_lock;

GlobalController::GlobalController(
    adk::audiomanager::IAudioManager &audio_manager)
    : audio_manager_(audio_manager), gc_dbus_ctx_(this) {
}

int GlobalController::FileWrite(std::string filename, std::string data) {
    std::ofstream fout(filename.c_str());
    if (!fout)
        return -1;

    fout << data;
    fout.close();

    return 1;
}

std::string GlobalController::FileRead(std::string filename) {
    std::string buffer;
    std::ifstream fin(filename.c_str());
    if (!fin)
        return buffer;

    fin >> buffer;
    fin.close();
    return buffer;
}

void GlobalController::WaitForPAOperationComplete(pa_operation *o) {
    while (pa_operation_get_state(o) == PA_OPERATION_RUNNING)
        pa_threaded_mainloop_wait(mainloop_);

    pa_operation_unref(o);
    return;
}

void GlobalController::GPIOInit(int gpio_num, std::string dir, std::string edge, std::string value) {
    // Check if the GPIO sysfs entry is available prior to export
    int res = 0;
    std::string mute_value = FileRead("/sys/class/gpio/gpio" + std::to_string(gpio_num) + "/value");
    if (mute_value.empty()) {
        ADK_LOG_ERROR("Unable to open gpio value file\n");
        // Create gpio for Mic Mute.
        res = FileWrite("/sys/class/gpio/export", std::to_string(gpio_num));
        if (res < 0)
            ADK_LOG_ERROR("Unable to open export file\n");

        // Set GPIO Direction.
        res = FileWrite("/sys/class/gpio/gpio" + std::to_string(gpio_num) + "/direction", dir);
        if (res < 0)
            ADK_LOG_ERROR("Unable to open gpio direction file\n");

        // Set GPIO Edge.
        res = FileWrite("/sys/class/gpio/gpio" + std::to_string(gpio_num) + "/edge", edge);
        if (res < 0)
            ADK_LOG_ERROR("Unable to open gpio edge file\n");
    }

    if (mute_value != value) {
        // Set GPIO Value.
        res = FileWrite("/sys/class/gpio/gpio" + std::to_string(gpio_num) + "/value", value);
        if (res < 0)
            ADK_LOG_ERROR("Unable to open gpio value file\n");
    }
}

std::string GlobalController::MapToString(std::map<std::string, std::vector<std::string>> m, std::string action) {
    std::string trigger_role, active_role;
    int groups = 0;

    for (auto elem : m) {
        active_role = active_role + elem.first + '/';
        groups++;
        for (auto sec_elem : elem.second) {
            trigger_role = trigger_role + sec_elem + ',';
        }
        trigger_role[trigger_role.length() - 1] = '/';
    }

    if (active_role[active_role.length() - 1] == '/')
        active_role = active_role.substr(0, active_role.length() - 1);

    if (trigger_role[trigger_role.length() - 1] == '/')
        trigger_role = trigger_role.substr(0, trigger_role.length() - 1);

    if (active_role.empty() && trigger_role.empty())
        return std::string();

    // Create string for PA Role module mix
    if (action == "mix") {
        active_role = "active_roles=" + active_role;
        trigger_role = "trigger_roles=" + trigger_role;

        return (trigger_role + ' ' + active_role + ' ' + "global=true");
    }

    // Create string for PA Role module duck
    if (action == "duck") {
        active_role = "ducking_roles=" + active_role;
        trigger_role = "trigger_roles=" + trigger_role;

        std::string volume_str = "volume=";
        for (int i = 0; i < groups; i++) {
            volume_str = volume_str + "-20dB/";
        }

        if (volume_str[volume_str.length() - 1] == '/')
            volume_str = volume_str.substr(0, volume_str.length() - 1);

        return (trigger_role + ' ' + active_role + ' ' + volume_str + ' ' + "global=true");
    }

    // Create string for PA Role module ignore
    if (action == "ignore") {
        active_role = "active_roles=" + active_role;
        trigger_role = "ignore_roles=" + trigger_role;

        return (trigger_role + ' ' + active_role + ' ' + "global=true");
    }

    return std::string();
}

void GlobalController::PolicyConfigInit() {
    std::string action;

    for (int i = 0; i < RolesCount; i++) {
        for (int j = 0; j < RolesCount; j++) {
            if (audio_manager_.Load(kActiveRole[i], 0, kTriggerRole[j], &action)) {
                /** Put active role and trigger role in corresponding map<active_role, trigger_roles>
                 * according to selected action. */
                if (action.compare("mix") == 0) {
                    role_mix_map_[std::string(kActiveRole[i]).substr(ACTIVE_ROLE_NAME_START_POS)].push_back(std::string(kTriggerRole[j]).substr(TRIGGER_ROLE_NAME_START_POS));
                } else if (action.compare("duck") == 0) {
                    role_duck_map_[std::string(kActiveRole[i]).substr(ACTIVE_ROLE_NAME_START_POS)].push_back(std::string(kTriggerRole[j]).substr(TRIGGER_ROLE_NAME_START_POS));
                } else if (action.compare("ignore") == 0) {
                    role_ignore_map_[std::string(kActiveRole[i]).substr(ACTIVE_ROLE_NAME_START_POS)].push_back(std::string(kTriggerRole[j]).substr(TRIGGER_ROLE_NAME_START_POS));
                } else {
                    ADK_LOG_DEBUG("Incorrect PA role module selected\n");
                }
            } else {
                ADK_LOG_DEBUG("Unable to load PA role module when active role: %s and trigger role: %s from database. Setting default values\n",
                    std::string(kActiveRole[i]).substr(ACTIVE_ROLE_NAME_START_POS).c_str(),
                    std::string(kTriggerRole[j]).substr(TRIGGER_ROLE_NAME_START_POS).c_str());

                role_mix_map_[std::string(kActiveRole[i]).substr(ACTIVE_ROLE_NAME_START_POS)].push_back(std::string(kTriggerRole[j]).substr(TRIGGER_ROLE_NAME_START_POS));
            }
        }
    }

    ADK_LOG_INFO("PA Role Module Mix: ");
    module_role_mix_ = MapToString(role_mix_map_, "mix");
    ADK_LOG_INFO("%s\n", module_role_mix_.c_str());

    ADK_LOG_INFO("PA Role Module Duck: ");
    module_role_duck_ = MapToString(role_duck_map_, "duck");
    ADK_LOG_INFO("%s\n", module_role_duck_.c_str());

    ADK_LOG_INFO("PA Role Module Ignore: ");
    module_role_ignore_ = MapToString(role_ignore_map_, "ignore");
    ADK_LOG_INFO("%s\n", module_role_ignore_.c_str());

    ADK_LOG_INFO("PA Role Module Exclusive: ");
    std::string role_name;
    int count;
    if (audio_manager_.Load(kExclusiveRoleCount, &count)) {
        for (int i = 0; i < count; i++) {
            audio_manager_.Load(kExclusiveRole, i, kExclusiveRoleName, &role_name);
            module_role_exclusive_ = module_role_exclusive_ + role_name + ',';
        }
    } else {
        ADK_LOG_INFO("Unable to load Exclusive Roles from database. Setting default values\n");
        module_role_exclusive_ = "music";
    }

    if (module_role_exclusive_.empty())
        module_role_exclusive_ = std::string();
    else
        module_role_exclusive_ = "exclusive_roles=" + module_role_exclusive_ + ' ' + "global=true";

    if (module_role_exclusive_[module_role_exclusive_.length() - 1] == ',')
        module_role_exclusive_ = module_role_exclusive_.substr(0, module_role_exclusive_.length() - 1);

    ADK_LOG_INFO("%s\n", module_role_exclusive_.c_str());

    ADK_LOG_INFO("PA Role Module Cork: ");
    std::string cork_active_role, cork_trigger_role;
    count = 0;
    if (audio_manager_.Load(kCorkActiveRolesCount, &count)) {
        for (int i = 0; i < count; i++) {
            audio_manager_.Load(kCorkActiveRoles, i, kRoleName, &role_name);
            if (cork_active_role.find(role_name) == std::string::npos)
                cork_active_role = cork_active_role + role_name + ',';
        }
    } else {
        ADK_LOG_INFO("Unable to load Cork Active Roles from database. Setting default values\n");
    }

    count = 0;
    if (audio_manager_.Load(kCorkTriggerRolesCount, &count)) {
        for (int i = 0; i < count; i++) {
            audio_manager_.Load(kCorkTriggerRoles, i, kRoleName, &role_name);
            if ((cork_active_role.find(role_name) == std::string::npos) && (cork_trigger_role.find(role_name) == std::string::npos))
                cork_trigger_role = cork_trigger_role + role_name + ',';
        }
    } else {
        ADK_LOG_INFO("Unable to load Cork Trigger Roles from database. Setting default values\n");
    }

    if (cork_active_role[cork_active_role.length() - 1] == ',')
        cork_active_role = cork_active_role.substr(0, cork_active_role.length() - 1);

    if (cork_trigger_role[cork_trigger_role.length() - 1] == ',')
        cork_trigger_role = cork_trigger_role.substr(0, cork_trigger_role.length() - 1);

    if (cork_active_role.empty() && cork_trigger_role.empty())
        module_role_cork_ = std::string();
    else {
        cork_active_role = "cork_roles=" + cork_active_role;
        cork_trigger_role = "trigger_roles=" + cork_trigger_role;

        module_role_cork_ = cork_trigger_role + ' ' + cork_active_role + ' ' + "global=true";
    }

    ADK_LOG_INFO("%s\n", module_role_cork_.c_str());
}

void GlobalController::load_module_cb(pa_context *c, uint32_t idx, void *userdata) {
    GlobalController *gc = static_cast<GlobalController *>(userdata);
    if (idx == PA_INVALID_INDEX) {
        pa_threaded_mainloop_signal(gc->mainloop_, false);
        ADK_LOG_INFO("Pulse Module load Failure %s\n", pa_strerror(pa_context_errno(c)));
        return;
    }

    pa_threaded_mainloop_signal(gc->mainloop_, false);
    gc->module_list_.push_back(idx);
    ADK_LOG_INFO("Pulse Module load Successfull with ID %u\n", idx);
}

void GlobalController::load_module_loopback_cb(pa_context *c, uint32_t idx, void *userdata) {
    GlobalController *gc = static_cast<GlobalController *>(userdata);
    if (idx == PA_INVALID_INDEX) {
        pa_threaded_mainloop_signal(gc->mainloop_, false);
        ADK_LOG_INFO("Pulse Module load Failure %s\n", pa_strerror(pa_context_errno(c)));
        return;
    }

    pa_threaded_mainloop_signal(gc->mainloop_, false);
    gc->voiceui_session_loopback_id_ = idx;
    gc->module_list_.push_back(idx);
    ADK_LOG_INFO("Pulse Module load Successfull with ID %u\n", idx);
}

void GlobalController::success_cb(pa_context *c, int success, void *userdata) {
    GlobalController *gc = static_cast<GlobalController *>(userdata);
    if (success == 0) {
        pa_threaded_mainloop_signal(gc->mainloop_, false);
        ADK_LOG_INFO("Pulse Module Unload Failure %s\n", pa_strerror(pa_context_errno(c)));
        return;
    }

    pa_threaded_mainloop_signal(gc->mainloop_, false);
    ADK_LOG_INFO("Pulse Module Unload Successfull");
}

void GlobalController::Init() {
    // Load database values.
    if (audio_manager_.Load(kVolume, &db_volume_)) {
        db_volume_ = (db_volume_ < 0.0) ? 0.0 : (db_volume_ > 1.0) ? 1.0 : db_volume_;
        ADK_LOG_INFO("Initial Volume: %lf\n", db_volume_);
    } else {
        ADK_LOG_INFO("Unable to load initial volume from database\n");
        db_volume_ = 0.5;
    }

    if (audio_manager_.Load(kMute, &db_mute_))
        ADK_LOG_INFO("Initial Mute: %d\n", db_mute_);
    else {
        ADK_LOG_INFO("Unable to load initial mute from database\n");
        db_mute_ = false;
    }

    if (audio_manager_.Load(kMicMute, &db_mic_mute_))
        ADK_LOG_INFO("Initial Mic Mute: %d\n", db_mic_mute_);
    else {
        ADK_LOG_INFO("Unable to load initial mic mute from database\n");
        db_mic_mute_ = false;
    }

    if (audio_manager_.Load(kMicMuteGPIO, &db_mic_mute_gpio_)) {
        ADK_LOG_INFO("Mic Mute GPIO value: %d\n", db_mic_mute_gpio_);
    } else {
        ADK_LOG_INFO("Unable to load mic mute gpio value from database\n");
        db_mic_mute_gpio_ = 79;
    }

    //register for latency level changed event
    auto latency_level_changed_handler = std::bind(
        std::mem_fn(&GlobalController::HandleLatencyLevelChangedEvent), this,
        std::placeholders::_1);
    latency_level_changed_event_key = audio_manager_.RegisterEvent(
        adk::audiomanager::IAudioManager::Event::LatencyLevelChanged,
        latency_level_changed_handler);

    GPIOInit(db_mic_mute_gpio_, "out", "none", (db_mic_mute_ == true) ? "0" : "1");

    // Update the low-latency level sink if time-stamping is enabled.
    if (audio_manager_.IsTimestampModeEnabled()) {
        adk::audiomanager::LatencySinkNames[adk::audiomanager::LatencyLevel::LOW] = "offload-low-latency-ttp";
    }
    volume_sink_.sink_name_ = adk::audiomanager::LatencySinkNames[adk::audiomanager::LatencyLevel::LOW];

    PolicyConfigInit();

    if (!PAInit())
        PAQuit();

    gc_dbus_ctx_.GlocalControllerDBusInit();
}

void GlobalController::Deinit() {
    //Unregister listening to latency level changes
    audio_manager_.UnRegisterEvent(latency_level_changed_event_key);

    pa_threaded_mainloop_lock(mainloop_);
    // Unload PA modules.
    for (auto i = 0; i < module_list_.size(); i++) {
        WaitForPAOperationComplete(pa_context_unload_module(context_, module_list_[i], GlobalController::success_cb, this));
    }
    pa_threaded_mainloop_unlock(mainloop_);

    gc_dbus_ctx_.GlocalControllerDBusDeInit();

    PAQuit();
}

void GlobalController::AddListeners() {
    // Add the Command and Status messages which are of interest to the
    // GlobalController with audio manager object
    audio_manager_.AddMessageListener(AdkMessage::kAudioMuteSet,
        std::bind(&GlobalController::HandleAudioMuteSet, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioMuteToggle,
        std::bind(&GlobalController::HandleAudioMuteToggle, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioVolumeSet,
        std::bind(&GlobalController::HandleAudioVolumeSet, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioVolumeUp,
        std::bind(&GlobalController::HandleAudioVolumeUp, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioVolumeDown,
        std::bind(&GlobalController::HandleAudioVolumeDown, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioMicMuteSet,
        std::bind(&GlobalController::HandleAudioMicMuteSet, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioMicMuteToggle,
        std::bind(&GlobalController::HandleAudioMicMuteToggle, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kVoiceuiStatusListening,
        std::bind(&GlobalController::HandleVoiceuiListening, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kVoiceuiStatusSpeechDone,
        std::bind(&GlobalController::HandleVoiceuiSpeechDone, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kVoiceuiStatusIdle,
        std::bind(&GlobalController::HandleVoiceuiIdle, this, _1));
}

void GlobalController::AddSender() {
    PARun();
}

void GlobalController::HandleAudioMuteSet(const AdkMessage &command) {
    bool mute = command.audio_mute_set().mute();
    ADK_LOG_DEBUG("Received Set Mute with: %d\n", mute);
    AudioMuteSet(mute);
}

void GlobalController::HandleAudioMuteToggle(const AdkMessage &command) {
    ADK_LOG_DEBUG("Received Mute Toggle\n");
    AudioMuteToggle();
}

void GlobalController::HandleAudioVolumeSet(const AdkMessage &command) {
    double value = command.audio_volume_set().value();

    ADK_LOG_DEBUG("Received Set volume with: %lf\n", value);
    AudioVolumeSet(value);
}

void GlobalController::HandleAudioVolumeUp(const AdkMessage &command) {
    double step = command.audio_volume_up().step();

    ADK_LOG_DEBUG("Received Volume Up with step: %lf\n", step);
    AudioVolumeUp(step);
}

void GlobalController::HandleAudioVolumeDown(const AdkMessage &command) {
    double step = command.audio_volume_down().step();

    ADK_LOG_DEBUG("Received Volume Down with step: %lf\n", step);
    AudioVolumeDown(step);
}

void GlobalController::HandleAudioMicMuteSet(const AdkMessage &command) {
    bool mute = command.audio_mic_mute_set().mute();
    ADK_LOG_DEBUG("Received Set Mic Mute with: %d\n", mute);
    AudioMicMuteSet(mute);
}

void GlobalController::HandleAudioMicMuteToggle(const AdkMessage &command) {
    ADK_LOG_DEBUG("Received Mic Mute Toggle\n");
    AudioMicMuteToggle();
}

void GlobalController::HandleVoiceuiListening(const AdkMessage &command) {
    ADK_LOG_DEBUG("Received voice ui status listening\n");
    VoiceuiListening();
}

void GlobalController::HandleVoiceuiSpeechDone(const AdkMessage &command) {
    ADK_LOG_DEBUG("Received voi ui status speech done\n");
    VoiceuiSpeechDone();
}

void GlobalController::HandleVoiceuiIdle(const AdkMessage &command) {
    ADK_LOG_DEBUG("Received voi ui status idle\n");
    VoiceuiIdle();
}

void GlobalController::HandleLatencyLevelChangedEvent(
    std::shared_ptr<adk::audiomanager::EventMsg> msg) {
    adk::audiomanager::LatencyLevel level = msg->data.latency_level.level;

    //Validate latency level value
    if ((level < adk::audiomanager::LatencyLevel::NORMAL) || (level > adk::audiomanager::LatencyLevel::LOW)) {
        ADK_LOG_ERROR("%s Received invalid latency level %d\n", __func__, level);
        return;
    }

    //Depending on the latency level, the reference sink changes.
    volume_sink_.sink_name_ = adk::audiomanager::LatencySinkNames.at(level);
    ADK_LOG_INFO("%s Reference sink:%s", __func__, volume_sink_.sink_name_.c_str());
}

void GlobalController::AudioMuteSet(bool mute) {
    ADK_LOG_DEBUG("AudioMuteSet: %d\n", mute);
    bool volume_sink_found = false;

    pa_threaded_mainloop_lock(mainloop_);

    // Apply mute to all root sinks
    for (auto it = sink_list_.cbegin(); it != sink_list_.cend(); it++) {
        if (volume_sink_.sink_name_ == *it) {
            volume_sink_found = true;
        }
        pa_operation_unref(pa_context_set_sink_mute_by_name(context_, it->c_str(), mute, NULL, NULL));
    }

    pa_threaded_mainloop_unlock(mainloop_);

    /* If volume sink is absent, then emit mute change indication */
    if (!volume_sink_found && (mute != volume_sink_.mute_)) {
        ADK_LOG_DEBUG("%s :: volume sink not found, calling UpdateMuteChange\n", __func__);
        UpdateMuteChange(mute);
    }
}

void GlobalController::AudioMuteToggle() {
    ADK_LOG_DEBUG("AudioMuteToggle\n");

    bool volume_sink_found = false;
    SinkVolumeInfo sink_info;
    sink_info.mainloop_ = mainloop_;

    pa_threaded_mainloop_lock(mainloop_);

    // Apply mute toggle to all root sinks
    for (auto it = sink_list_.cbegin(); it != sink_list_.cend(); it++) {
        if (volume_sink_.sink_name_ == *it) {
            volume_sink_found = true;
        }
        WaitForPAOperationComplete(pa_context_get_sink_info_by_name(context_, it->c_str(), get_sink_volume_callback, &sink_info));
        pa_operation_unref(pa_context_set_sink_mute_by_name(context_, it->c_str(), !sink_info.mute_, NULL, NULL));
    }

    pa_threaded_mainloop_unlock(mainloop_);

    /* If volume sink is absent, then emit mute change indication */
    if (!volume_sink_found) {
        ADK_LOG_DEBUG("%s :: volume sink not found, calling UpdateMuteChange\n", __func__);
        UpdateMuteChange(!volume_sink_.mute_);
    }
}

void GlobalController::AudioVolumeSet(double volume) {
    ADK_LOG_DEBUG("AudioVolumeSet: %lf\n", volume);

    SinkVolumeInfo sink_info;
    pa_cvolume cv;
    bool volume_sink_found = false;
    sink_info.mainloop_ = mainloop_;
    volume = (volume < 0.0) ? 0.0 : (volume > 1.0) ? 1.0 : volume;

    pa_threaded_mainloop_lock(mainloop_);

    // Apply volume to all root sinks
    for (auto it = sink_list_.cbegin(); it != sink_list_.cend(); it++) {
        if (volume_sink_.sink_name_ == *it) {
            volume_sink_found = true;
        }
        WaitForPAOperationComplete(pa_context_get_sink_info_by_name(context_, it->c_str(), get_sink_volume_callback, &sink_info));
        pa_cvolume_set(&cv, sink_info.channels_, volume * (double)PA_VOLUME_NORM);
        pa_operation_unref(pa_context_set_sink_volume_by_name(context_, it->c_str(), &cv, NULL, NULL));
    }

    pa_threaded_mainloop_unlock(mainloop_);

    /* If volume sink is absent, then emit volume change indication */
    if (!volume_sink_found && (volume != volume_sink_.volume_)) {
        ADK_LOG_DEBUG("%s :: volume sink not found, calling UpdateVolumeChange\n", __func__);
        UpdateVolumeChange(volume);
    }
}

void GlobalController::AudioVolumeUp(double step) {
    ADK_LOG_DEBUG("AudioVolumeUp: %lf\n", step);

    SinkVolumeInfo sink_info;
    pa_cvolume cv;
    double volume;
    bool volume_sink_found = false;

    sink_info.mainloop_ = mainloop_;

    pa_threaded_mainloop_lock(mainloop_);

    // Apply volume to all root sinks
    for (auto it = sink_list_.cbegin(); it != sink_list_.cend(); it++) {
        if (volume_sink_.sink_name_ == *it) {
            volume_sink_found = true;
        }
        WaitForPAOperationComplete(pa_context_get_sink_info_by_name(context_, it->c_str(), get_sink_volume_callback, &sink_info));

        volume = std::max(0.0, std::min((sink_info.volume_ + step), 1.0));
        volume = volume * (double)PA_VOLUME_NORM;

        pa_cvolume_set(&cv, sink_info.channels_, volume);
        pa_operation_unref(pa_context_set_sink_volume_by_name(context_, it->c_str(), &cv, NULL, NULL));
    }

    pa_threaded_mainloop_unlock(mainloop_);

    /* If volume sink is absent, then emit volume change indication */
    if (!volume_sink_found) {
        volume = std::max(0.0, std::min((volume_sink_.volume_ + step), 1.0));
        if (volume != volume_sink_.volume_) {
            ADK_LOG_DEBUG("%s :: volume sink not found, calling UpdateVolumeChange\n", __func__);
            UpdateVolumeChange(volume);
        }
    }
}

void GlobalController::AudioVolumeDown(double step) {
    ADK_LOG_DEBUG("AudioVolumeDown: %lf\n", step);

    SinkVolumeInfo sink_info;
    pa_cvolume cv;
    double volume;
    bool volume_sink_found = false;

    sink_info.mainloop_ = mainloop_;

    pa_threaded_mainloop_lock(mainloop_);

    // Apply volume to all root sinks
    for (auto it = sink_list_.cbegin(); it != sink_list_.cend(); it++) {
        if (volume_sink_.sink_name_ == *it) {
            volume_sink_found = true;
        }
        WaitForPAOperationComplete(pa_context_get_sink_info_by_name(context_, it->c_str(), get_sink_volume_callback, &sink_info));

        volume = std::max(0.0, std::min((sink_info.volume_ - step), 1.0));
        volume = volume * (double)PA_VOLUME_NORM;

        pa_cvolume_set(&cv, sink_info.channels_, volume);
        pa_operation_unref(pa_context_set_sink_volume_by_name(context_, it->c_str(), &cv, NULL, NULL));
    }

    pa_threaded_mainloop_unlock(mainloop_);

    /* If volume sink is absent, then emit volume change indication */
    if (!volume_sink_found) {
        volume = std::max(0.0, std::min((volume_sink_.volume_ - step), 1.0));
        if (volume != volume_sink_.volume_) {
            ADK_LOG_DEBUG("%s :: volume sink not found, calling UpdateVolumeChange\n", __func__);
            UpdateVolumeChange(volume);
        }
    }
}

void GlobalController::AudioMicMuteSet(bool mic_mute) {
    ADK_LOG_DEBUG("AudioMicMuteSet: %d\n", mic_mute);

    // Set GPIO Value.
    int res = FileWrite("/sys/class/gpio/gpio" + std::to_string(db_mic_mute_gpio_) + "/value", (mic_mute == true) ? "0" : "1");
    if (res < 0)
        ADK_LOG_ERROR("Unable to open gpio value file\n");
    else
        UpdateMicMuteChange(mic_mute);
}

void GlobalController::AudioMicMuteToggle() {
    ADK_LOG_DEBUG("AudioMicMuteToggle\n");

    std::string mute_value = FileRead("/sys/class/gpio/gpio" + std::to_string(db_mic_mute_gpio_) + "/value");
    if (mute_value.empty())
        ADK_LOG_ERROR("Unable to open gpio value file\n");
    else {
        // Set GPIO Value.
        int res = FileWrite("/sys/class/gpio/gpio" + std::to_string(db_mic_mute_gpio_) + "/value", (mute_value == "1") ? "0" : "1");
        if (res < 0)
            ADK_LOG_ERROR("Unable to open gpio value file\n");
        else
            UpdateMicMuteChange((mute_value == "1") ? true : false);
    }
}

void GlobalController::VoiceuiListening() {
    if (voiceui_session_loopback_id_ == PA_INVALID_INDEX) {
        pa_threaded_mainloop_lock(mainloop_);
        WaitForPAOperationComplete(pa_context_load_module(context_, "module-loopback",
            "source=AM_VoiceUI_session_source sink=AM_VoiceUI_session_sink sink_input_properties=media.role=voice-ui-session",
            GlobalController::load_module_loopback_cb, this));
        pa_threaded_mainloop_unlock(mainloop_);
    }
}

void GlobalController::VoiceuiSpeechDone() {
    if (voiceui_session_loopback_id_ != PA_INVALID_INDEX) {
        pa_threaded_mainloop_lock(mainloop_);
        WaitForPAOperationComplete(pa_context_unload_module(context_, voiceui_session_loopback_id_, GlobalController::success_cb, this));
        voiceui_session_loopback_id_ = PA_INVALID_INDEX;
        pa_threaded_mainloop_unlock(mainloop_);
    }
}

void GlobalController::VoiceuiIdle() {
    if (voiceui_session_loopback_id_ != PA_INVALID_INDEX) {
        pa_threaded_mainloop_lock(mainloop_);
        WaitForPAOperationComplete(pa_context_unload_module(context_, voiceui_session_loopback_id_, GlobalController::success_cb, this));
        voiceui_session_loopback_id_ = PA_INVALID_INDEX;
        pa_threaded_mainloop_unlock(mainloop_);
    }
}

void GlobalController::UpdateVolumeChange(double volume) {
    ADK_LOG_DEBUG("%s OldVolume:%lf NewVolume:%lf", __func__, volume_sink_.volume_, volume);
    AdkMessage send_message;
    auto volume_change_message = send_message.mutable_audio_volume_updated();
    volume_change_message->set_volume(volume);

    volume_sink_.volume_ = volume;
    db_volume_ = volume;
    if (audio_manager_.Save(kVolume, volume_sink_.volume_))
        ADK_LOG_INFO("Update volume in database: %lf\n", volume_sink_.volume_);
    else
        ADK_LOG_INFO("Unable to save volume to database\n");

    gc_dbus_ctx_.EmitDbusPropertyChangeSignal("Volume");

    audio_manager_.SendMessageSignal(send_message);
}

void GlobalController::UpdateMuteChange(bool mute) {
    ADK_LOG_DEBUG("%s OldMute:%d NewMute:%d", __func__, volume_sink_.mute_, mute);
    AdkMessage send_message;
    auto volume_change_message = send_message.mutable_audio_mute_updated();
    volume_change_message->set_mute(mute);

    volume_sink_.mute_ = mute;
    db_mute_ = mute;
    if (audio_manager_.Save(kMute, volume_sink_.mute_))
        ADK_LOG_INFO("Update mute status in database: %d\n", volume_sink_.mute_);
    else
        ADK_LOG_INFO("Unable to save mute status to database\n");

    gc_dbus_ctx_.EmitDbusPropertyChangeSignal("Mute");

    audio_manager_.SendMessageSignal(send_message);
}

void GlobalController::UpdateMicMuteChange(bool mic_mute) {
    if (db_mic_mute_ != mic_mute) {
        AdkMessage send_message;
        auto mic_mute_change_message = send_message.mutable_audio_mic_mute_updated();
        mic_mute_change_message->set_mute(mic_mute);

        audio_manager_.SendMessageSignal(send_message);

        db_mic_mute_ = mic_mute;

        if (audio_manager_.Save(kMicMute, db_mic_mute_))
            ADK_LOG_INFO("Update mic mute status in database: %d\n", db_mic_mute_);
        else
            ADK_LOG_INFO("Unable to save mic mute status to database\n");
    }
}

void GlobalController::UpdateVolumeMuteToRootSinks() {
#ifdef BASEMACHINE_IPQx
    volume_sink_.sink_name_ = gc->default_sink_;  // Assuming default sink to be a root sink for Cypress.
#endif
    ADK_LOG_INFO("%s Reference sink:%s dbVolume:%lf dbMute:%d", __func__, volume_sink_.sink_name_.c_str(), db_volume_, db_mute_);
    SinkVolumeInfo sink_info;
    pa_cvolume cv;
    sink_info.mainloop_ = mainloop_;
    volume_sink_.volume_ = db_volume_;
    volume_sink_.mute_ = db_mute_;

    pa_threaded_mainloop_lock(mainloop_);

    // Apply the volume and mute from db to all the addl sinks
    for (auto it = sink_list_.cbegin(); it != sink_list_.cend(); it++) {
        WaitForPAOperationComplete(pa_context_get_sink_info_by_name(context_, it->c_str(), get_sink_volume_callback, &sink_info));
        pa_cvolume_set(&cv, sink_info.channels_, volume_sink_.volume_ * (double)PA_VOLUME_NORM);
        pa_operation_unref(pa_context_set_sink_volume_by_name(context_, it->c_str(), &cv, NULL, NULL));
        pa_operation_unref(pa_context_set_sink_mute_by_name(context_, it->c_str(), volume_sink_.mute_, NULL, NULL));
    }

    pa_threaded_mainloop_unlock(mainloop_);
}

void GlobalController::simple_callback(pa_context *c, int success,
    void *userdata) {
    if (!success)
        ADK_LOG_ERROR("Failure: %s\n", pa_strerror(pa_context_errno(c)));
}

void GlobalController::get_sink_volume_callback(pa_context *c,
    const pa_sink_info *i, int eol, void *userdata) {
    SinkVolumeInfo *sink_info = (SinkVolumeInfo *)userdata;

    if (!eol) {
        sink_info->name_ = i->name;
        sink_info->id_ = i->index;
        sink_info->volume_ = (double)pa_cvolume_avg(&(i->volume)) / (double)PA_VOLUME_NORM;
        sink_info->channels_ = i->channel_map.channels;
        sink_info->mute_ = (i->mute) ? true : false;
    }
    pa_threaded_mainloop_signal(sink_info->mainloop_, false);
}

void GlobalController::get_sink_info_list_cb(pa_context *c, const pa_sink_info *i, int eol, void *userdata) {
    GlobalController *gc = static_cast<GlobalController *>(userdata);
    if (eol) {
        pa_threaded_mainloop_signal(gc->mainloop_, false);
        return;
    }

    if (i) {
        std::string snk_name = i->name;
        // Qahw to provide flag in differentiating root sinks.
        if ((snk_name.find("offload") != std::string::npos) || (snk_name.find("low-latency") != std::string::npos)) {
            sink_list_lock.lock();
            gc->sink_list_.emplace_back(snk_name);
            sink_list_lock.unlock();
            if (snk_name.compare(kOffloadHdmiSinkName) == 0)
                gc->hdmi_snk_id_ = i->index;
        }
    }
}

void GlobalController::sink_info_callback(pa_context *c, const pa_sink_info *i,
    int eol, void *userdata) {
    GlobalController *gc = (GlobalController *)userdata;

    if (!i || eol)
        return;

    double volume = (double)pa_cvolume_avg(&(i->volume)) / (double)PA_VOLUME_NORM;

    if (gc->volume_sink_.sink_name_.compare(i->name) == 0) {
        gc->volume_sink_.sink_id_ = i->index;

        if (volume != gc->volume_sink_.volume_) {
            gc->UpdateVolumeChange(volume);
        }

        bool mute = i->mute ? true : false;

        if (mute != gc->volume_sink_.mute_) {
            gc->UpdateMuteChange(mute);
        }
    }
}

void GlobalController::subscribe_callback(pa_context *c,
    pa_subscription_event_type_t type, uint32_t idx, void *userdata) {
    GlobalController *gc = static_cast<GlobalController *>(userdata);

    unsigned facility = type & PA_SUBSCRIPTION_EVENT_FACILITY_MASK;
    unsigned evt_type = type & PA_SUBSCRIPTION_EVENT_TYPE_MASK;
    switch (facility) {
        case PA_SUBSCRIPTION_EVENT_SINK:
            switch (evt_type) {
                case PA_SUBSCRIPTION_EVENT_NEW:
                    pa_operation_unref(pa_context_get_sink_info_by_index(
                        gc->context_, idx, pa_sink_new_cb, userdata));
                    break;
                case PA_SUBSCRIPTION_EVENT_CHANGE:
                    pa_operation_unref(pa_context_get_sink_info_by_index(
                        c, idx, sink_info_callback, userdata));
                    break;
                case PA_SUBSCRIPTION_EVENT_REMOVE:
                    if (idx == gc->hdmi_snk_id_) {
                        auto it = std::find(gc->sink_list_.begin(),
                            gc->sink_list_.end(), kOffloadHdmiSinkName);
                        if (it != gc->sink_list_.end()) {
                            sink_list_lock.lock();
                            gc->sink_list_.erase(it);
                            sink_list_lock.unlock();
                        }
                        gc->hdmi_snk_id_ = PA_INVALID_INDEX;
                    }
                    break;
                default:
                    break;
            }
            break;
        default:
            // Got event we aren't expecting.
            assert(0);
            break;
    }
}

void GlobalController::server_info_callback(pa_context *c,
    const pa_server_info *i, void *userdata) {
    GlobalController *gc = (GlobalController *)userdata;

    if (i) {
        ADK_LOG_INFO("default sink name = %s\n", i->default_sink_name);
        ADK_LOG_INFO("default source name = %s\n", i->default_source_name);

        gc->is_server_info_available_ = true;
        gc->default_sink_ = i->default_sink_name;
        gc->default_source_ = i->default_source_name;
    }
    pa_threaded_mainloop_signal(gc->mainloop_, false);
}

/** This callback should not be reused for any other functionality over the
 * process life time as it will result in unloading of the policy modules.*/
void GlobalController::pa_module_info_cb(pa_context *c, const pa_module_info *i, int eol, void *userdata) {
    GlobalController *gc = (GlobalController *)userdata;

    if (!i || eol) {
        pa_threaded_mainloop_signal(gc->mainloop_, false);
        return;
    }

    if ((strcmp(i->name, "module-role-ducking") == 0)
        || (strcmp(i->name, "module-role-cork") == 0)
        || (strcmp(i->name, "module-role-ignore") == 0)
        || (strcmp(i->name, "module-role-exclusive") == 0)
        || ((strcmp(i->name, "module-null-source") == 0)
               && (strcmp(i->argument, "source_name=AM_VoiceUI_session_source") == 0))
        || ((strcmp(i->name, "module-null-sink") == 0)
               && (strcmp(i->argument, "sink_name=AM_VoiceUI_session_sink") == 0))) {
        ADK_LOG_INFO("%s previously loaded, Unloading it", i->name);
        gc->unload_module_list_.push_back(i->index);
    }
}

void GlobalController::SetUpPADefaults() {
    pa_threaded_mainloop_lock(mainloop_);

    // Wait till server info gets updated.
    for (auto i = 0; i < RECOVERY_ITERATION; i++) {
        ADK_LOG_INFO("%s get_server_info:%d\n", __func__, i);
        WaitForPAOperationComplete(pa_context_get_server_info(context_, GlobalController::server_info_callback, this));
        if (is_server_info_available_)
            break;
    }

    // Get list of all root sinks
    WaitForPAOperationComplete(pa_context_get_sink_info_list(context_, GlobalController::get_sink_info_list_cb, this));

    pa_context_set_subscribe_callback(context_, subscribe_callback, this);
    pa_operation_unref(pa_context_subscribe(context_, PA_SUBSCRIPTION_MASK_SINK, NULL, NULL));

    // Get list of Modules which were previously loaded.
    WaitForPAOperationComplete(pa_context_get_module_info_list(context_, GlobalController::pa_module_info_cb, this));

    // Unload Previously loaded modules.
    for (int i = 0; i < unload_module_list_.size(); i++)
        WaitForPAOperationComplete(pa_context_unload_module(context_, unload_module_list_[i], GlobalController::success_cb, this));

    // Load Pulse Modules.
    if (!module_role_duck_.empty())
        WaitForPAOperationComplete(pa_context_load_module(context_, "module-role-ducking", module_role_duck_.c_str(), GlobalController::load_module_cb, this));
    if (!module_role_cork_.empty())
        WaitForPAOperationComplete(pa_context_load_module(context_, "module-role-cork", module_role_cork_.c_str(), GlobalController::load_module_cb, this));
    if (!module_role_ignore_.empty())
        WaitForPAOperationComplete(pa_context_load_module(context_, "module-role-ignore", module_role_ignore_.c_str(), GlobalController::load_module_cb, this));
    if (!module_role_exclusive_.empty())
        WaitForPAOperationComplete(pa_context_load_module(context_, "module-role-exclusive", module_role_exclusive_.c_str(), GlobalController::load_module_cb, this));

    // Create NULL Source and Sink for VoiceUI Session.
    WaitForPAOperationComplete(pa_context_load_module(context_, "module-null-source", "source_name=AM_VoiceUI_session_source", GlobalController::load_module_cb, this));
    WaitForPAOperationComplete(pa_context_load_module(context_, "module-null-sink", "sink_name=AM_VoiceUI_session_sink", GlobalController::load_module_cb, this));

    // Create NULL Source and Sink for DSP Mirroring for policy handling, have to update device controller code upon change in the device names used !
    WaitForPAOperationComplete(pa_context_load_module(context_, "module-null-source", "source_name=dsp_null_src format=u8 channels=1 rate=4000 latency_time=2000", GlobalController::load_module_cb, this));
    WaitForPAOperationComplete(pa_context_load_module(context_, "module-null-sink", "sink_name=dsp_null_sink format=u8 channels=1 rate=4000", GlobalController::load_module_cb, this));

    // Set previous default source and sink.
    pa_operation_unref(pa_context_set_default_sink(context_, default_sink_.c_str(), GlobalController::simple_callback, this));
    pa_operation_unref(pa_context_set_default_source(context_, default_source_.c_str(), GlobalController::simple_callback, this));

    pa_threaded_mainloop_unlock(mainloop_);

    UpdateVolumeMuteToRootSinks();
}

void GlobalController::context_state_callback(pa_context *c, void *userdata) {
    assert(c && userdata);
    GlobalController *pa = (GlobalController *)userdata;

    switch (pa_context_get_state(c)) {
        case PA_CONTEXT_CONNECTING:
        case PA_CONTEXT_AUTHORIZING:
        case PA_CONTEXT_SETTING_NAME:
            break;

        case PA_CONTEXT_READY: {
            ADK_LOG_INFO("PulseAudio connection established\n");
            pa->bPAReady_ = true;
            std::thread th(&GlobalController::SetUpPADefaults, pa);
            th.detach();
        } break;

        case PA_CONTEXT_TERMINATED:
            pa->PAQuit(0);
            ADK_LOG_INFO("PulseAudio connection terminated\n");
            break;

        case PA_CONTEXT_FAILED:
            ADK_LOG_ERROR("Connection failure: %s\n", pa_strerror(pa_context_errno(c)));
            pa->bPAReady_ = false;
            break;
    }
}

void GlobalController::SetSinkVolume(
    std::string sink_name, uint8_t channels) {
    ADK_LOG_DEBUG("%s sink_name = %s volume = %lf\n", __func__, sink_name,
        db_volume_);
    pa_cvolume cv;
    pa_threaded_mainloop_lock(mainloop_);
    // set volume
    pa_cvolume_set(&cv, channels, db_volume_ * (double)PA_VOLUME_NORM);
    pa_operation_unref(pa_context_set_sink_volume_by_name(
        context_, sink_name.c_str(), &cv, NULL, NULL));
    //set mute
    pa_operation_unref(pa_context_set_sink_mute_by_name(
        context_, sink_name.c_str(), db_mute_, NULL, NULL));
    pa_threaded_mainloop_unlock(mainloop_);
}

void GlobalController::pa_sink_new_cb(
    pa_context *c, const pa_sink_info *si, int eol, void *userdata) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    GlobalController *gc = static_cast<GlobalController *>(userdata);

    if (eol || !si)
        return;

    std::string sink_name = si->name;
    ADK_LOG_INFO(LOGTAG "%s: name: %s index: %" PRIu32 " owner module: %" PRIu32
                        " state: %d",
        __func__, si->name, si->index, si->owner_module, si->state);
    // HDMI added
    if (sink_name.compare(kOffloadHdmiSinkName) == 0) {
        auto it =
            std::find(gc->sink_list_.begin(), gc->sink_list_.end(), sink_name);
        if (it == gc->sink_list_.end()) {
            sink_list_lock.lock();
            gc->sink_list_.emplace_back(sink_name);
            sink_list_lock.unlock();
            gc->hdmi_snk_id_ = si->index;
            std::thread th(&GlobalController::SetSinkVolume, gc, sink_name, si->channel_map.channels);
            th.detach();
        }
    }
}

bool GlobalController::PAInit() {
    mainloop_ = pa_threaded_mainloop_new();

    if (!mainloop_) {
        ADK_LOG_ERROR("pa_mainloop_new() failed\n");
        return false;
    }

    mainloop_api_ = pa_threaded_mainloop_get_api(mainloop_);
    context_ = pa_context_new(mainloop_api_, "AudioManager");
    if (!context_) {
        ADK_LOG_ERROR("pa_context_new() failed\n");
        return false;
    }

    pa_context_set_state_callback(context_, context_state_callback, this);
    if (pa_context_connect(context_, NULL, PA_CONTEXT_NOAUTOSPAWN, NULL) < 0) {
        ADK_LOG_ERROR("pa_context_connect() failed: %s\n", pa_strerror(pa_context_errno(context_)));
        return false;
    }

    return true;
}

void GlobalController::PAQuit(int ret) {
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

int GlobalController::PARun() {
    int ret = 1;

    if (mainloop_) {
        ret = pa_threaded_mainloop_start(mainloop_);
        if (ret < 0)
            ADK_LOG_ERROR("pa_threaded_mainloop_start() failed\n");
    }

    return ret;
}

GlobalController::~GlobalController() = default;
