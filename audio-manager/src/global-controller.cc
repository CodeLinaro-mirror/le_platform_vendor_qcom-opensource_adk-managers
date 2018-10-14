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
#include "adk/ipc/servicefactory.h"
#include "adk/log.h"

#include <condition_variable>
#include <regex>
#include <tuple>

using namespace std::placeholders;

GlobalController::GlobalController(
    adk::audiomanager::IAudioManager &audio_manager)
    : audio_manager_(audio_manager) {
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

    return sd_bus_message_append(reply, "d", gc->default_sink_.volume_);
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

    return sd_bus_message_append(reply, "b", gc->default_sink_.mute_);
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

void GlobalController::Init() {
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
    }
#endif
}

void GlobalController::Deinit() {
#ifdef HAVE_SYSTEMD
    if (slot_)
        sd_bus_slot_unref(slot_);
#endif

    PAQuit();
}

void GlobalController::AddListeners() {
    // Add the Command and Status messages which are of interest to the
    // GlobalController with audio manager object
    audio_manager_.AddMessageListener(COMMAND_MUTE_SET,
        std::bind(&GlobalController::HandleAudioMuteSet, this, _1));
    audio_manager_.AddMessageListener(COMMAND_MUTE_TOGGLE,
        std::bind(&GlobalController::HandleAudioMuteToggle, this, _1));
    audio_manager_.AddMessageListener(COMMAND_VOLUME_SET,
        std::bind(&GlobalController::HandleAudioVolumeSet, this, _1));
    audio_manager_.AddMessageListener(COMMAND_VOLUME_UP,
        std::bind(&GlobalController::HandleAudioVolumeUp, this, _1));
    audio_manager_.AddMessageListener(COMMAND_VOLUME_DOWN,
        std::bind(&GlobalController::HandleAudioVolumeDown, this, _1));
}

void GlobalController::AddSender() {
    PARun();
}

void GlobalController::HandleAudioMuteSet(
    adk::ipc::Emitter::AdkMessageSignalPayload &command) {
    auto name_value_map = std::get<2>(command);
    bool mute = false;

    if (name_value_map.find("mute") != name_value_map.end()) {
        mute = name_value_map.at("mute").as<bool>();
        ADK_LOG_DEBUG("Received Set Mute with: %d\n", mute);
        AudioMuteSet(mute);
    }
}

void GlobalController::HandleAudioMuteToggle(
    adk::ipc::Emitter::AdkMessageSignalPayload &command) {
    ADK_LOG_DEBUG("Received Mute Toggle\n");
    AudioMuteToggle();
}

void GlobalController::HandleAudioVolumeSet(
    adk::ipc::Emitter::AdkMessageSignalPayload &command) {
    auto name_value_map = std::get<2>(command);
    double value;

    if (name_value_map.find("value") != name_value_map.end()) {
        value = name_value_map.at("value").as<double>();
        ADK_LOG_DEBUG("Received Set volume with: %lf\n", value);
        AudioVolumeSet(value);
    }
}

void GlobalController::HandleAudioVolumeUp(
    adk::ipc::Emitter::AdkMessageSignalPayload &command) {
    auto name_value_map = std::get<2>(command);
    double step;

    if (name_value_map.find("step") != name_value_map.end()) {
        step = name_value_map.at("step").as<double>();
        ADK_LOG_DEBUG("Received Volume Up with step: %lf\n", step);
        AudioVolumeUp(step);
    }
}

void GlobalController::HandleAudioVolumeDown(
    adk::ipc::Emitter::AdkMessageSignalPayload &command) {
    auto name_value_map = std::get<2>(command);
    double step;

    if (name_value_map.find("step") != name_value_map.end()) {
        step = name_value_map.at("step").as<double>();
        ADK_LOG_DEBUG("Received Volume Down with step: %lf\n", step);
        AudioVolumeDown(step);
    }
}

void GlobalController::AudioMuteSet(bool mute) {
    ADK_LOG_DEBUG("AudioMuteSet: %d\n", mute);
    pa_operation *o = NULL;

    pa_threaded_mainloop_lock(mainloop_);
    o = pa_context_set_sink_mute_by_name(context_,
        default_sink_.sink_name_.c_str(), mute, simple_callback, this);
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
        default_sink_.sink_name_.c_str(),
        get_sink_volume_callback, &sink_info);
    while (o && pa_operation_get_state(o) != PA_OPERATION_DONE)
        pa_threaded_mainloop_wait(mainloop_);
    pa_operation_unref(o);

    pa_operation_unref(pa_context_set_sink_mute_by_name(
        context_, default_sink_.sink_name_.c_str(), !sink_info.mute_,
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
        default_sink_.sink_name_.c_str(),
        get_sink_volume_callback, &sink_info);
    while (o && pa_operation_get_state(o) != PA_OPERATION_DONE)
        pa_threaded_mainloop_wait(mainloop_);
    pa_operation_unref(o);

    pa_cvolume_set(&cv, sink_info.channels_, volume * (double)PA_VOLUME_NORM);
    pa_operation_unref(pa_context_set_sink_volume_by_name(context_,
        default_sink_.sink_name_.c_str(), &cv, NULL, NULL));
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
        default_sink_.sink_name_.c_str(),
        get_sink_volume_callback, &sink_info);
    while (o && pa_operation_get_state(o) != PA_OPERATION_DONE)
        pa_threaded_mainloop_wait(mainloop_);
    pa_operation_unref(o);

    step = step * (double)PA_VOLUME_NORM;
    double volume = sink_info.volume_ * PA_VOLUME_NORM;
    volume = (volume + step > PA_VOLUME_NORM) ? PA_VOLUME_NORM : (volume + step);

    pa_cvolume_set(&cv, sink_info.channels_, volume);
    pa_operation_unref(pa_context_set_sink_volume_by_name(context_,
        default_sink_.sink_name_.c_str(), &cv, NULL, NULL));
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
        default_sink_.sink_name_.c_str(),
        get_sink_volume_callback, &sink_info);
    while (o && pa_operation_get_state(o) != PA_OPERATION_DONE)
        pa_threaded_mainloop_wait(mainloop_);
    pa_operation_unref(o);

    step = step * (double)PA_VOLUME_NORM;
    double volume = sink_info.volume_ * PA_VOLUME_NORM;
    volume = (volume - step < 0) ? 0 : volume - step;

    pa_cvolume_set(&cv, sink_info.channels_, volume);
    pa_operation_unref(pa_context_set_sink_volume_by_name(context_,
        default_sink_.sink_name_.c_str(), &cv, NULL, NULL));
    pa_threaded_mainloop_unlock(mainloop_);
}

void GlobalController::UpdateVolumeChange(double volume) {
    //  sink_volume_ = volume;
    std::map<std::string, adk::ipc::Service::AdkVariant> event_map;
    std::tuple<std::string, std::string,
        std::map<std::string, adk::ipc::Service::AdkVariant>>
        arg_br;

    default_sink_.volume_ = volume;
    event_map["volume"] = adk::ipc::Service::AdkVariant::encode<double>(volume);
    arg_br = std::make_tuple(AM_IPC_NAMESPACE, STATUS_VOLUME_UPDATED, event_map);
    audio_manager_.SendMessageSignal(arg_br);

#ifdef HAVE_SYSTEMD
    if (dbus_conn_) {
        sd_bus_emit_properties_changed(dbus_conn_, GC_DBUS_OBJ_PATH,
            GC_DBUS_IF_NAME, "Volume", NULL);
    }
#endif
}

void GlobalController::UpdateMuteChange(bool mute) {
    //  sink_mute_status_ = mute;
    std::map<std::string, adk::ipc::Service::AdkVariant> event_map;
    std::tuple<std::string, std::string,
        std::map<std::string, adk::ipc::Service::AdkVariant>>
        arg_br;

    default_sink_.mute_ = mute;
    event_map["mute"] = adk::ipc::Service::AdkVariant::encode<bool>(mute);
    arg_br = std::make_tuple(AM_IPC_NAMESPACE, STATUS_MUTE_UPDATED, event_map);
    audio_manager_.SendMessageSignal(arg_br);

#ifdef HAVE_SYSTEMD
    if (dbus_conn_) {
        sd_bus_emit_properties_changed(dbus_conn_, GC_DBUS_OBJ_PATH,
            GC_DBUS_IF_NAME, "Mute", NULL);
    }
#endif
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

    if (gc->default_sink_.sink_name_ == i->name) {
        ADK_LOG_INFO("percent volume: %lf\n", volume);
        gc->default_sink_.sink_id_ = i->index;

        if (volume != gc->default_sink_.volume_) {
            // Update the volume change
            gc->UpdateVolumeChange(volume);
        }

        bool mute = i->mute ? true : false;

        if (mute != gc->default_sink_.mute_) {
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

void GlobalController::server_info_callback(pa_context *c,
    const pa_server_info *i, void *userdata) {
    GlobalController *gc = (GlobalController *)userdata;

    ADK_LOG_INFO("default sink name = %s\n", i->default_sink_name);

    gc->default_sink_.sink_name_ = i->default_sink_name;

    //  gc->sink_name_ = default_sink;
    pa_operation_unref(pa_context_get_sink_info_by_name(
        c, i->default_sink_name, sink_info_callback, userdata));

    // Subscribe to sink events from the server to get volume change notifications
    // from the server.
    pa_context_set_subscribe_callback(c, subscribe_callback, userdata);
    pa_operation_unref(
        pa_context_subscribe(c, PA_SUBSCRIPTION_MASK_SINK, NULL, NULL));
}

void GlobalController::context_state_callback(pa_context *c, void *userdata) {
    assert(c && userdata);
    GlobalController *pa = (GlobalController *)userdata;

    switch (pa_context_get_state(c)) {
        case PA_CONTEXT_CONNECTING:
        case PA_CONTEXT_AUTHORIZING:
        case PA_CONTEXT_SETTING_NAME:
            break;

        case PA_CONTEXT_READY:
            ADK_LOG_INFO("PulseAudio connection established\n");
            pa_operation_unref(
                pa_context_get_server_info(c, server_info_callback, userdata));
            // pa_context_get_sink_info_list(c, get_sink_info_callback, userdata);
            break;

        case PA_CONTEXT_TERMINATED:
            pa->PAQuit(0);
            ADK_LOG_INFO("PulseAudio connection terminated\n");
            break;

        case PA_CONTEXT_FAILED:
            ADK_LOG_ERROR("Connection failure: %s\n", pa_strerror(pa_context_errno(c)));
            pa->PAQuit(1);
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

    ret = pa_threaded_mainloop_start(mainloop_);
    if (ret < 0)
        ADK_LOG_ERROR("pa_threaded_mainloop_start() failed\n");

    return ret;
}

GlobalController::~GlobalController() = default;
