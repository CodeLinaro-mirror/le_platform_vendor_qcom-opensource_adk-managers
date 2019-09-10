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

#include "global-controller.h"
#include "adk/log.h"

#include <condition_variable>
#include <cstdlib>
#include <fstream>
#include <regex>
#include <thread>
#include <tuple>

using namespace std::placeholders;

#define ACTIVE_ROLE_NAME_START_POS 26
#define TRIGGER_ROLE_NAME_START_POS 13

GlobalController::GlobalController(
    adk::audiomanager::IAudioManager &audio_manager)
    : audio_manager_(audio_manager) {
#if defined(CONFIG_AUDIO_VOLUME_SINK)
    volume_sink_.auto_select_ = false;
    volume_sink_.sink_name_ = CONFIG_AUDIO_VOLUME_SINK;
#else
    volume_sink_.auto_select_ = true;
#endif
}

#ifdef HAVE_SYSTEMD
int GlobalController::property_get_volume(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply,
    void *userdata,
    sd_bus_error *error) {
    GlobalController *gc = static_cast<GlobalController *>(userdata);

    return sd_bus_message_append(reply, "d", gc->volume_sink_.volume_);
}

int GlobalController::property_set_volume(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply,
    void *userdata,
    sd_bus_error *error) {
    GlobalController *gc = static_cast<GlobalController *>(userdata);

    double volume_level;

    int r = sd_bus_message_read(reply, "d", &volume_level);
    if (r < 0) {
        ADK_LOG_ERROR("SD_BUS message reading failed\n");
    }

    volume_level = (volume_level < 0.0) ? 0.0 : (volume_level > 1.0) ? 1.0 : volume_level;

    gc->AudioVolumeSet(volume_level);

    return 1;
}

int GlobalController::property_get_mute(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply,
    void *userdata,
    sd_bus_error *error) {
    GlobalController *gc = static_cast<GlobalController *>(userdata);

    return sd_bus_message_append(reply, "b", gc->volume_sink_.mute_);
}

int GlobalController::property_set_mute(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply,
    void *userdata,
    sd_bus_error *error) {
    GlobalController *gc = static_cast<GlobalController *>(userdata);

    int mute_status;

    int r = sd_bus_message_read(reply, "b", &mute_status);
    if (r < 0) {
        ADK_LOG_ERROR("SD_BUS message reading failed\n");
    }

    bool mute = mute_status ? true : false;
    gc->AudioMuteSet(mute);

    return 1;
}
#endif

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

    if(mute_value != value) {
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
    /// Load database vlaues.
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

    GPIOInit(db_mic_mute_gpio_, "out", "none", (db_mic_mute_ == true) ? "0" : "1");

    PolicyConfigInit();

    if (!PAInit())
        PAQuit();

#ifdef HAVE_SYSTEMD
    dbus_conn_ = (sd_bus *)audio_manager_.GetDBusConnection();

    // The vtable implements the com.qualcomm.qti.adk.audiomanager.global-controller interface
    static const sd_bus_vtable gc_dbus_vtable[] = {
        SD_BUS_VTABLE_START(0),
        SD_BUS_WRITABLE_PROPERTY(GC_DBUS_PROP_VOLUME, "d", GlobalController::property_get_volume, GlobalController::property_set_volume, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
        SD_BUS_WRITABLE_PROPERTY(GC_DBUS_PROP_MUTE, "b", GlobalController::property_get_mute, GlobalController::property_set_mute, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
        SD_BUS_VTABLE_END};

    if (dbus_conn_) {
        int r = sd_bus_add_object_vtable(dbus_conn_,
            &slot_,
            GC_DBUS_OBJ_PATH,  // object path
            GC_DBUS_IF_NAME,   // interface name
            gc_dbus_vtable,
            this);

        if (r < 0) {
            ADK_LOG_ERROR("VTable creation failed\n");
        }

        r = sd_bus_emit_object_added(dbus_conn_, GC_DBUS_OBJ_PATH);
        if (r < 0) {
            ADK_LOG_ERROR( "object manager failed to signal new path %s: %d - %s\n", GC_DBUS_OBJ_PATH, -r, strerror(-r));
        }
    }
#endif
}

void GlobalController::Deinit() {
    // Unload PA modules.
    for (auto i = 0; i < module_list_.size(); i++) {
        WaitForPAOperationComplete(pa_context_unload_module(context_, module_list_[i], GlobalController::success_cb, this));
    }

#ifdef HAVE_SYSTEMD
    if (slot_)
        sd_bus_slot_unref(slot_);
#endif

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

void GlobalController::AudioMuteSet(bool mute) {
    ADK_LOG_DEBUG("AudioMuteSet: %d\n", mute);
    pa_operation *o = NULL;

    pa_threaded_mainloop_lock(mainloop_);
    o = pa_context_set_sink_mute_by_name(context_,
        volume_sink_.sink_name_.c_str(), mute, simple_callback, this);
    if (o)
        pa_operation_unref(o);
    pa_threaded_mainloop_unlock(mainloop_);
}

void GlobalController::AudioMuteToggle() {
    ADK_LOG_DEBUG("AudioMuteToggle\n");
    pa_operation *o = NULL;
    SinkVolumeInfo sink_info;

    sink_info.mainloop_ = mainloop_;

    pa_threaded_mainloop_lock(mainloop_);
    o = pa_context_get_sink_info_by_name(context_,
        volume_sink_.sink_name_.c_str(),
        get_sink_volume_callback, &sink_info);
    while (o && pa_operation_get_state(o) != PA_OPERATION_DONE)
        pa_threaded_mainloop_wait(mainloop_);
    pa_operation_unref(o);

    pa_operation_unref(pa_context_set_sink_mute_by_name(
        context_, volume_sink_.sink_name_.c_str(), !sink_info.mute_,
        simple_callback, NULL));
    pa_threaded_mainloop_unlock(mainloop_);
}

void GlobalController::AudioVolumeSet(double volume) {
    ADK_LOG_DEBUG("AudioVolumeSet: %lf\n", volume);
    pa_operation *o = NULL;
    SinkVolumeInfo sink_info;
    pa_cvolume cv;

    sink_info.mainloop_ = mainloop_;
    volume = (volume < 0.0) ? 0.0 : (volume > 1.0) ? 1.0 : volume;

    pa_threaded_mainloop_lock(mainloop_);
    o = pa_context_get_sink_info_by_name(context_,
        volume_sink_.sink_name_.c_str(),
        get_sink_volume_callback, &sink_info);
    while (o && pa_operation_get_state(o) != PA_OPERATION_DONE)
        pa_threaded_mainloop_wait(mainloop_);
    pa_operation_unref(o);

    pa_cvolume_set(&cv, sink_info.channels_, volume * (double)PA_VOLUME_NORM);
    pa_operation_unref(pa_context_set_sink_volume_by_name(context_,
        volume_sink_.sink_name_.c_str(), &cv, NULL, NULL));
    pa_threaded_mainloop_unlock(mainloop_);
}

void GlobalController::AudioVolumeUp(double step) {
    ADK_LOG_DEBUG("AudioVolumeUp: %lf\n", step);
    pa_operation *o = NULL;
    SinkVolumeInfo sink_info;
    pa_cvolume cv;

    sink_info.mainloop_ = mainloop_;

    pa_threaded_mainloop_lock(mainloop_);
    o = pa_context_get_sink_info_by_name(context_,
        volume_sink_.sink_name_.c_str(),
        get_sink_volume_callback, &sink_info);
    while (o && pa_operation_get_state(o) != PA_OPERATION_DONE)
        pa_threaded_mainloop_wait(mainloop_);
    pa_operation_unref(o);

    step = step * (double)PA_VOLUME_NORM;
    double volume = sink_info.volume_ * PA_VOLUME_NORM;
    volume = (volume + step > PA_VOLUME_NORM) ? PA_VOLUME_NORM : (volume + step);

    pa_cvolume_set(&cv, sink_info.channels_, volume);
    pa_operation_unref(pa_context_set_sink_volume_by_name(context_,
        volume_sink_.sink_name_.c_str(), &cv, NULL, NULL));
    pa_threaded_mainloop_unlock(mainloop_);
}

void GlobalController::AudioVolumeDown(double step) {
    ADK_LOG_DEBUG("AudioVolumeDown: %lf\n", step);
    pa_operation *o = NULL;
    SinkVolumeInfo sink_info;
    pa_cvolume cv;

    sink_info.mainloop_ = mainloop_;

    pa_threaded_mainloop_lock(mainloop_);
    o = pa_context_get_sink_info_by_name(context_,
        volume_sink_.sink_name_.c_str(),
        get_sink_volume_callback, &sink_info);
    while (o && pa_operation_get_state(o) != PA_OPERATION_DONE)
        pa_threaded_mainloop_wait(mainloop_);
    pa_operation_unref(o);

    step = step * (double)PA_VOLUME_NORM;
    double volume = sink_info.volume_ * PA_VOLUME_NORM;
    volume = (volume - step < 0) ? 0 : volume - step;

    pa_cvolume_set(&cv, sink_info.channels_, volume);
    pa_operation_unref(pa_context_set_sink_volume_by_name(context_,
        volume_sink_.sink_name_.c_str(), &cv, NULL, NULL));
    pa_threaded_mainloop_unlock(mainloop_);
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
    if (voiceui_session_loopback_id_ == PA_INVALID_INDEX)
        WaitForPAOperationComplete(pa_context_load_module(context_, "module-loopback",
            "source=AM_VoiceUI_session_source sink=AM_VoiceUI_session_sink sink_input_properties=media.role=voice-ui-session",
            GlobalController::load_module_loopback_cb, this));
}

void GlobalController::VoiceuiSpeechDone() {
    if (voiceui_session_loopback_id_ != PA_INVALID_INDEX) {
        WaitForPAOperationComplete(pa_context_unload_module(context_, voiceui_session_loopback_id_, GlobalController::success_cb, this));
        voiceui_session_loopback_id_ = PA_INVALID_INDEX;
    }
}

void GlobalController::VoiceuiIdle() {
    if (voiceui_session_loopback_id_ != PA_INVALID_INDEX) {
        WaitForPAOperationComplete(pa_context_unload_module(context_, voiceui_session_loopback_id_, GlobalController::success_cb, this));
        voiceui_session_loopback_id_ = PA_INVALID_INDEX;
    }
}

void GlobalController::UpdateVolumeChange(double volume) {
    AdkMessage send_message;
    auto volume_change_message = send_message.mutable_audio_volume_updated();
    volume_change_message->set_volume(volume);

    volume_sink_.volume_ = volume;
    db_volume_ = volume;
    if (audio_manager_.Save(kVolume, volume_sink_.volume_))
        ADK_LOG_INFO("Update volume in database: %lf\n", volume_sink_.volume_);
    else
        ADK_LOG_INFO("Unable to save volume to database\n");

#ifdef HAVE_SYSTEMD
    if (dbus_conn_) {
        sd_bus_emit_properties_changed(dbus_conn_, GC_DBUS_OBJ_PATH,
            GC_DBUS_IF_NAME, "Volume", NULL);
    }
#endif

    audio_manager_.SendMessageSignal(send_message);
}

void GlobalController::UpdateMuteChange(bool mute) {
    AdkMessage send_message;
    auto volume_change_message = send_message.mutable_audio_mute_updated();
    volume_change_message->set_mute(mute);

    volume_sink_.mute_ = mute;
    db_mute_ = mute;
    if (audio_manager_.Save(kMute, volume_sink_.mute_))
        ADK_LOG_INFO("Update mute status in database: %d\n", volume_sink_.mute_);
    else
        ADK_LOG_INFO("Unable to save mute status to database\n");

#ifdef HAVE_SYSTEMD
    if (dbus_conn_) {
        sd_bus_emit_properties_changed(dbus_conn_, GC_DBUS_OBJ_PATH,
            GC_DBUS_IF_NAME, "Mute", NULL);
    }
#endif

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

void GlobalController::simple_callback(pa_context *c, int success,
    void *userdata) {
    if (!success)
        ADK_LOG_ERROR("Failure: %s\n", pa_strerror(pa_context_errno(c)));
}

void GlobalController::get_sink_volume_callback(pa_context *c,
    const pa_sink_info *i, int eol, void *userdata) {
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

void GlobalController::get_sink_info_callback(pa_context *c,
    const pa_sink_info *i, int eol, void *userdata) {
    if (eol)
        return;

    double volume = (double)pa_cvolume_avg(&(i->volume)) / (double)PA_VOLUME_NORM;
    SinkInfo sink;

    sink.sink_name_ = i->name;
    sink.sink_id_ = i->index;
    sink.volume_ = volume;
    sink.mute_ = (i->mute) ? true : false;

    //  sink_list_.push_back(sink);
}

void GlobalController::sink_info_callback(pa_context *c, const pa_sink_info *i,
    int eol, void *userdata) {
    GlobalController *gc = (GlobalController *)userdata;

    if (!i || eol)
        return;

    double volume = (double)pa_cvolume_avg(&(i->volume)) / (double)PA_VOLUME_NORM;

    if (gc->volume_sink_.sink_name_ == i->name) {
        ADK_LOG_INFO("percent volume: %lf\n", volume);
        gc->volume_sink_.sink_id_ = i->index;

        if (volume != gc->volume_sink_.volume_) {
            // Update the volume change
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
    unsigned facility = type & PA_SUBSCRIPTION_EVENT_FACILITY_MASK;
    pa_operation *o = NULL;

    // type &= PA_SUBSCRIPTION_EVENT_TYPE_MASK;
    switch (facility) {
        case PA_SUBSCRIPTION_EVENT_SINK:
            pa_operation_unref(pa_context_get_sink_info_by_index(
                c, idx, sink_info_callback, userdata));
            break;

        default:
            // Got event we aren't expecting.
            assert(0);
            break;
    }

    if (o)
        pa_operation_unref(o);
}

void GlobalController::set_def_sink_info_callback(pa_context *c, const pa_sink_info *i,
    int eol, void *userdata) {
    GlobalController *gc = (GlobalController *)userdata;

    if (!i || eol)
        return;

    pa_cvolume cv;

    pa_cvolume_set(&cv, i->channel_map.channels, gc->volume_sink_.volume_ * (double)PA_VOLUME_NORM);
    pa_operation_unref(pa_context_set_sink_volume_by_name(c,
        gc->volume_sink_.sink_name_.c_str(), &cv, NULL, NULL));

    pa_operation_unref(pa_context_set_sink_mute_by_name(c,
        gc->volume_sink_.sink_name_.c_str(), gc->volume_sink_.mute_, NULL, NULL));
}

void GlobalController::server_info_callback(pa_context *c,
    const pa_server_info *i, void *userdata) {
    GlobalController *gc = (GlobalController *)userdata;

    ADK_LOG_INFO("default sink name = %s\n", i->default_sink_name);
    ADK_LOG_INFO("default source name = %s\n", i->default_source_name);

    // Use default sink for volume if we are auto selecting
    if (gc->volume_sink_.auto_select_) {
        gc->volume_sink_.sink_name_ = i->default_sink_name;
    }
    gc->default_sink_ = i->default_sink_name;
    gc->default_source_ = i->default_source_name;
    // Load values of volume and mute from database for selected sink.
    gc->volume_sink_.volume_ = gc->db_volume_;
    gc->volume_sink_.mute_ = gc->db_mute_;
    pa_threaded_mainloop_signal(gc->mainloop_, false);

    pa_operation_unref(pa_context_get_sink_info_by_name(
        c, i->default_sink_name, set_def_sink_info_callback, userdata));

    //  gc->sink_name_ = default_sink

    // Subscribe to sink events from the server to get volume change notifications
    // from the server.
    pa_context_set_subscribe_callback(c, subscribe_callback, userdata);
    pa_operation_unref(
        pa_context_subscribe(c, PA_SUBSCRIPTION_MASK_SINK, NULL, NULL));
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
    // Wait till server info gets updated.
    WaitForPAOperationComplete(pa_context_get_server_info(context_, GlobalController::server_info_callback, this));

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
    WaitForPAOperationComplete(pa_context_set_default_sink(context_, default_sink_.c_str(), GlobalController::simple_callback, this));
    WaitForPAOperationComplete(pa_context_set_default_source(context_, default_source_.c_str(), GlobalController::simple_callback, this));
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
            std::thread th(&GlobalController::SetUpPADefaults, pa);
            th.detach();
        }
        // pa_context_get_sink_info_list(c, get_sink_info_callback, userdata);
        break;

        case PA_CONTEXT_TERMINATED:
            pa->PAQuit(0);
            ADK_LOG_INFO("PulseAudio connection terminated\n");
            break;

        case PA_CONTEXT_FAILED:
            ADK_LOG_ERROR("Connection failure: %s\n", pa_strerror(pa_context_errno(c)));
            break;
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
