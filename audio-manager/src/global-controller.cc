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
#include <regex>
#include <tuple>
#include <fstream>
#include <cstdlib>

using namespace std::placeholders;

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
    if(!fout)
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

void GlobalController::GPIOInit(int gpio_num, std::string dir, std::string edge, std::string value) {
    /// Create gpio for Mic Mute.
    int res = FileWrite("/sys/class/gpio/export", std::to_string(gpio_num));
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

    // Set GPIO Value.
    res = FileWrite("/sys/class/gpio/gpio" + std::to_string(gpio_num) + "/value", value);
    if (res < 0)
        ADK_LOG_ERROR("Unable to open gpio value file\n");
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

void GlobalController::UpdateVolumeChange(double volume) {
    AdkMessage send_message;
    auto volume_change_message = send_message.mutable_audio_volume_updated();
    volume_change_message->set_volume(volume);

    audio_manager_.SendMessageSignal(send_message);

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

    audio_manager_.SendMessageSignal(send_message);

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

    // Use default sink for volume if we are auto selecting
    if (gc->volume_sink_.auto_select_) {
        gc->volume_sink_.sink_name_ = i->default_sink_name;
    }

    // Load values of volume and mute from database for selected sink.
    gc->volume_sink_.volume_ = gc->db_volume_;
    gc->volume_sink_.mute_ = gc->db_mute_;
    pa_operation_unref(pa_context_get_sink_info_by_name(
        c, i->default_sink_name, set_def_sink_info_callback, userdata));

    //  gc->sink_name_ = default_sink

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

    if (mainloop_) {
        ret = pa_threaded_mainloop_start(mainloop_);
        if (ret < 0)
            ADK_LOG_ERROR("pa_threaded_mainloop_start() failed\n");
    }

    return ret;
}

GlobalController::~GlobalController() = default;
