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
 *  @file    GlobalController.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef AUDIOMANAGER_SRC_GLOBAL_CONTROLLER_H_
#define AUDIOMANAGER_SRC_GLOBAL_CONTROLLER_H_

#include <pulse/pulseaudio.h>
#include <list>
#include <map>
#include <vector>
#ifdef HAVE_SYSTEMD
#    include <systemdq/sd-bus.h>
#endif

#include "audio-manager.h"

#ifdef HAVE_SYSTEMD
#    define GC_DBUS_OBJ_PATH "/com/qualcomm/qti/adk/audiomanager/global_controller"
#    define GC_DBUS_IF_NAME "com.qualcomm.qti.adk.audiomanager.global_controller"
#    define GC_DBUS_PROP_VOLUME "Volume"
#    define GC_DBUS_PROP_MUTE "Mute"
#endif
using adk::msg::AdkMessage;

const char kVolume[] = "audio.manager.volume";
const char kMute[] = "audio.manager.mute";
const char kMicMute[] = "audio.manager.mic_mute";
const char kMicMuteGPIO[] = "audio.manager.mic_mute_gpio";

#define RolesCount 7
const char kTriggerRole[RolesCount][50] = {"trigger_role_music",
    "trigger_role_call",
    "trigger_role_tone",
    "trigger_role_cue",
    "trigger_role_alarm",
    "trigger_role_voiceui",
    "trigger_role_voice-ui-session"};
const char kActiveRole[RolesCount][50] = {"audio.manager.active_role_music",
    "audio.manager.active_role_call",
    "audio.manager.active_role_tone",
    "audio.manager.active_role_cue",
    "audio.manager.active_role_alarm",
    "audio.manager.active_role_voiceui",
    "audio.manager.active_role_voice-ui-session"};

const char kExclusiveRoleCount[] = "audio.manager.exclusive_role.count";
const char kExclusiveRole[] = "audio.manager.exclusive_role";
const char kExclusiveRoleName[] = "exclusive_role_name";

const char kCorkActiveRolesCount[] = "audio.manager.cork_active_roles.count";
const char kCorkTriggerRolesCount[] = "audio.manager.cork_trigger_roles.count";
const char kCorkActiveRoles[] = "audio.manager.cork_active_roles";
const char kCorkTriggerRoles[] = "audio.manager.cork_trigger_roles";
const char kRoleName[] = "role_name";

class SinkInfo {
 public:
    bool auto_select_;
    std::string sink_name_;
    int sink_id_;
    double volume_;
    bool mute_;
};

typedef struct _sink_volume_info {
    pa_threaded_mainloop *mainloop_;
    std::string name_;
    int id_;
    double volume_;
    unsigned int channels_;
    bool mute_;
} SinkVolumeInfo;

class GlobalController : public adk::audiomanager::IController {
 public:
    GlobalController(adk::audiomanager::IAudioManager &audio_manager);
    ~GlobalController();

    virtual void AddListeners();
    virtual void AddSender();
    virtual void Init();
    virtual void Deinit();

 private:
    std::list<SinkInfo> sink_list_;
    SinkInfo volume_sink_;
    std::string default_source_;
    std::string default_sink_;

    adk::audiomanager::IAudioManager &audio_manager_;

#ifdef HAVE_SYSTEMD
    sd_bus *dbus_conn_;
    sd_bus_slot *slot_;
#endif

    void HandleAudioMuteSet(const AdkMessage &command);
    void HandleAudioMuteToggle(const AdkMessage &command);
    void HandleAudioVolumeSet(const AdkMessage &command);
    void HandleAudioVolumeUp(const AdkMessage &command);
    void HandleAudioVolumeDown(const AdkMessage &command);
    void HandleAudioMicMuteSet(const AdkMessage &command);
    void HandleAudioMicMuteToggle(const AdkMessage &command);
    void HandleVoiceuiListening(const AdkMessage &command);
    void HandleVoiceuiSpeechDone(const AdkMessage &command);
    void HandleVoiceuiIdle(const AdkMessage &command);

    double db_volume_;
    bool db_mute_;
    bool db_mic_mute_;
    int db_mic_mute_gpio_;

    std::list<std::string> global_cmd_list_;

    void AudioMuteSet(bool mute);
    void AudioMuteToggle();
    void AudioVolumeSet(double volume);
    void AudioVolumeUp(double step);
    void AudioVolumeDown(double step);
    void AudioMicMuteSet(bool mute);
    void AudioMicMuteToggle();
    void VoiceuiListening();
    void VoiceuiSpeechDone();
    void VoiceuiIdle();

    void UpdateVolumeChange(double volume);
    void UpdateMuteChange(bool mute);
    void UpdateMicMuteChange(bool mute);
    void UpdateDefaultSinkInfo(std::string sink_name);

#ifdef HAVE_SYSTEMD
    /** D-Bus Controller property method handlers */
    static int property_get_volume(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_set_volume(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_get_mute(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_set_mute(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
#endif

    /// Pulse audio specific members
    pa_threaded_mainloop *mainloop_ = NULL;
    pa_mainloop_api *mainloop_api_ = NULL;
    pa_context *context_ = NULL;
    std::map<std::string, std::vector<std::string>> role_mix_map_, role_duck_map_, role_cork_map_, role_ignore_map_;
    uint32_t voiceui_session_loopback_id_ = PA_INVALID_INDEX;
    std::string module_role_exclusive_, module_role_duck_, module_role_cork_, module_role_ignore_, module_role_mix_;
    std::vector<uint32_t> module_list_, unload_module_list_;

    bool PAInit();
    void PAQuit(int ret = 0);
    int PARun();
    void PolicyConfigInit();
    void SetUpPADefaults();
    void WaitForPAOperationComplete(pa_operation *o);

    // These are members so they have access to private members
    static void sink_info_callback(pa_context *c, const pa_sink_info *i, int eol,
        void *userdata);
    static void subscribe_callback(pa_context *c,
        pa_subscription_event_type_t type,
        uint32_t idx, void *userdata);
    static void server_info_callback(pa_context *c, const pa_server_info *i,
        void *userdata);
    static void context_state_callback(pa_context *c, void *userdata);
    static void get_sink_volume_callback(pa_context *c, const pa_sink_info *i,
        int is_last, void *userdata);
    static void get_sink_info_callback(pa_context *c, const pa_sink_info *i,
        int eol, void *userdata);
    static void simple_callback(pa_context *c, int success, void *userdata);
    static void set_def_sink_info_callback(pa_context *c, const pa_sink_info *i,
        int eol, void *userdata);
    static void GPIOInit(int gpio_num, std::string dir, std::string edge, std::string value);
    static int FileWrite(std::string filename, std::string data);
    static std::string FileRead(std::string filename);
    static std::string MapToString(std::map<std::string, std::vector<std::string>> m, std::string action);
    static void load_module_cb(pa_context *c, uint32_t idx, void *userdata);
    static void success_cb(pa_context *c, int success, void *userdata);
    static void pa_module_info_cb(pa_context *c, const pa_module_info *i, int eol, void *userdata);
    static void load_module_loopback_cb(pa_context *c, uint32_t idx, void *userdata);
};

#endif  // AUDIOMANAGER_SRC_GLOBAL_CONTROLLER_H_
