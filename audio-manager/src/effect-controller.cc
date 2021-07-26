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
#include "effect-controller.h"

#include <fstream>
#include <iostream>
#include <mutex>
#include <tuple>
#include <utility>

#define UUID_NODE_ARRAY_SIZE 6
std::mutex pa1;

/** desc_uuid_to_string helper function to convert uuid into string
 */
std::string EffectsController::desc_uuid_to_string(
    pa_qti_effect_descriptor_t desc[], int index) {
    std::string returnstring = "";
    for (int temp = 0; temp < UUID_NODE_ARRAY_SIZE; temp++)
        returnstring += std::to_string(desc[index].uuid.node[temp]);
    std::string effect_uuid = std::to_string(desc[index].uuid.timeLow) + std::to_string(desc[index].uuid.timeMid) + std::to_string(desc[index].uuid.timeHiAndVersion) + std::to_string(desc[index].uuid.clockSeq) + returnstring;
    return effect_uuid;
}

/** EffectsController constructor
 */
EffectsController::EffectsController(
    adk::audiomanager::IAudioManager &audio_manager)
    : audio_manager_(audio_manager) {

    gst_volume_ = 0.13;
    gst_volume_range_.min = 0.00;
    gst_volume_range_.max = 10.00;
}

void EffectsController::EmitPropertyChange(const std::string &property_name, int &r) {
    if (dbus_conn_) {
        r = sd_bus_emit_properties_changed(dbus_conn_,
            kEffectsDbusObjPath,
            kEffectsDbusIface, property_name.c_str(),
            NULL);
        if (r < 0) {
            ADK_LOG_ERROR("EffectsController::%s, Failed to emit for property %s, error %d - %s",
                __func__, property_name, r, strerror(-r));
        }
    }
}

/** AddListeners and AddSender are empty functions
 */
void EffectsController::AddSender() {
    PARun();
    return;
}

void EffectsController::AddListeners() {
    if (equalizer_)
        equalizer_->AddListeners();
    if (presetreverb_)
        presetreverb_->AddListeners();
    else {
        ADK_LOG_ERROR("EffectsController::%s, preset reverb is not initialized", __func__);
    }
    return;
}

sd_bus *EffectsController::GetDbusConn() {
    return dbus_conn_;
}

uint32_t EffectsController::GetSinkId() {
    return sink_.index;
}

adk::audiomanager::IAudioManager &EffectsController::GetAudioManger() {
    return audio_manager_;
}

std::unordered_map<std::string, std::string> EffectsController::ListPAEffects() {
    uint32_t num_effects = 0;
    int r = -1;
    std::string effect_uuid;
    pa_qti_effect_descriptor_t desc[MAX_SUPPORTED_EFFECTS + 1] = {0};
    pa1.lock();
    r = pa_qti_module_get_supported_effects(&num_effects, desc);
    pa1.unlock();
    std::unordered_map<std::string, std::string> effect_list;
    if (r < 0) {
        ADK_LOG_ERROR("line %d %s:", __LINE__, __func__);
        ADK_LOG_ERROR(" pa_qti_module_get_supported_effects failed %d\n", r);
        return effect_list;
    }
    for (int i = 0; i < num_effects; i++) {
        effect_uuid = desc_uuid_to_string(desc, i);
        effect_list.emplace(effect_uuid, std::string(desc[i].name));
    }
    return effect_list;
}

// Init is called from Audio Manager
void EffectsController::Init() {
    ADK_LOG_INFO("%s: Enter ", __func__);
    if (!PAInit()) {
        PAQuit();
        ADK_LOG_ERROR("Line %d EffectsController::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("PAInit failed\n", __LINE__, __func__);
        return;
    }

    sink_.index = 0;
    int r = -1, i = 0;
    r = pa_qti_effect_init();
    if (r < 0) {
        ADK_LOG_ERROR("%s: pa_qti_effect_init failed\n ", __func__);
        return;
    }
    ADK_LOG_DEBUG("%s: pa_qti_effect_init success %d \n ", __func__, r);

    dbus_conn_ = static_cast<sd_bus *>(audio_manager_.GetDBusConnection(adk::audiomanager::DBusConnectionType::SESSION_BUS));
    session_bus_mtx_ = static_cast<std::mutex *>(audio_manager_.GetDBusProcessThreadMutex(adk::audiomanager::DBusConnectionType::SESSION_BUS));

    static const sd_bus_vtable effects_dbus_vtable[] = {
        SD_BUS_VTABLE_START(0),
        SD_BUS_PROPERTY("SupportedEffects", "a{s(sb)}",
            EffectsController::PropertyGetSupportedEffects, 0,
            SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
        SD_BUS_WRITABLE_PROPERTY("GstVolume", "d",
            EffectsController::PropertyGetGstVolume,
            EffectsController::PropertySetGstVolume, 0,
            SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
        SD_BUS_METHOD("EnableEffect", "s", NULL,
            EffectsController::MethodEnableEffect, 0),
        SD_BUS_METHOD("DisableEffect", "s", NULL,
            EffectsController::MethodDisableEffect, 0),
        SD_BUS_METHOD("ListEffects", NULL, "a{ss}",
            EffectsController::MethodListEffects, 0),
        SD_BUS_VTABLE_END};

    if (dbus_conn_) {
        int r = sd_bus_add_object_vtable(dbus_conn_, NULL,
            kEffectsDbusObjPath,  // object path
            kEffectsDbusIface,    // interface name
            effects_dbus_vtable, this);

        if (r < 0) {
            ADK_LOG_ERROR("Line %d EffectsController::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("Effects VTable creation failed: %d %s\n", r, strerror(-r));
            return;
        }
        ADK_LOG_DEBUG("Effects VTable creation success \n");
        InitSupportedEffects();
        r = sd_bus_emit_object_added(dbus_conn_, kEffectsDbusObjPath);
        if (r < 0) {
            ADK_LOG_ERROR("Line %d EffectsController::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("Object added emission failed\n ");
        }
    }

    ADK_LOG_INFO("EffectsController::%s Exit ", __func__);
}


int EffectsController::PropertyGetGstVolume(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("EffectsController::%s\n", __func__);
    EffectsController *ec = reinterpret_cast<EffectsController *>(userdata);

    return sd_bus_message_append(reply, "d", ec->gst_volume_);
}

void EffectsController::EmitChange(const char property_name[], int &r) {
    if (GetDbusConn()) {
        r = sd_bus_emit_properties_changed(GetDbusConn(),
            kEffectsDbusObjPath,
            kEffectsDbusIface, property_name,
            NULL);
        if (r < 0) {
            ADK_LOG_ERROR("EffectsController::%s, Failed to emit for property %s, error %d - %s",
                __func__, property_name, r, strerror(-r));
        }
    }
}

int EffectsController::PropertySetGstVolume(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("EffectsController::%s\n", __func__);
    EffectsController *ec = reinterpret_cast<EffectsController *>(userdata);

    double gst_volume;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &gst_volume);
    if (r < 0) {
        return r;
    }
    if (ec->InRange(ec->gst_volume_range_, gst_volume) == 0) {
        //ec->SaveToDB(kDpVirtualizationMode, static_cast<double>(gst_volume));
        ec->gst_volume_ = gst_volume;
        ec->EmitChange("GstVolume", r);
    }
    return r;
}

void EffectsController::InitSupportedEffects() {
    // Init the supported effects structure based on supported pa_qti_effects
    std::unordered_map<std::string, std::string> pa_effects = ListPAEffects();
    for (auto &pa_effect : pa_effects) {
        if (std::string(kTrumpetUuid) == pa_effect.first) {
            trumpet_ = std::make_shared<Trumpet>(this);
            trumpet_->Init();

            EffectInfo trumpet_info;
            trumpet_info.name = pa_effect.second;
            trumpet_info.db_key = std::string(kTpEnabled);
            trumpet_info.update_effect_status = [this](bool status) {
                int result = trumpet_->SetEnable(static_cast<int32_t>(status));
                if (result < 0) {
                    return false;
                }
                return true;
            };

            bool status = false;
            LoadFromDB(trumpet_info.db_key.c_str(), status);
            supported_effects_.emplace(std::string(kTrumpetUuid), std::make_tuple(trumpet_info, status));
            trumpet_info.update_effect_status(status);
        } else if (std::string(kBassboostUuid) == pa_effect.first) {
            bassboost_ = std::make_shared<Bassboost>(this);
            bassboost_->Init();

            EffectInfo bb_info;
            bb_info.name = pa_effect.second;
            bb_info.db_key = std::string(kTpEnabled);
            bb_info.update_effect_status = [this](bool status) {
                if (status) {
                    return bassboost_->Enable();
                }
                return bassboost_->Disable();
            };

            bool status = false;
            LoadFromDB(bb_info.db_key.c_str(), status);
            supported_effects_.emplace(std::string(kBassboostUuid), std::make_tuple(bb_info, status));
            bb_info.update_effect_status(status);
        } else if (std::string(kEqualizerUuid) == pa_effect.first) {
            equalizer_ = std::make_shared<Equalizer>(this);
            equalizer_->Init();

            EffectInfo eq_info;
            eq_info.name = pa_effect.second;
            eq_info.db_key = std::string(kEqEnabled);
            eq_info.update_effect_status = [this](bool status) {
                if (status) {
                    return equalizer_->Enable();
                }
                return equalizer_->Disable();
            };

            bool status = false;
            LoadFromDB(eq_info.db_key.c_str(), status);
            supported_effects_.emplace(std::string(kEqualizerUuid), std::make_tuple(eq_info, status));
            eq_info.update_effect_status(status);
        } /*else if (std::string(kPresetReverbUuid) == pa_effect.first) {
            presetreverb_ = std::make_shared<PresetReverb>(this);
            presetreverb_->Init();

            EffectInfo pr_info;
            pr_info.name = pa_effect.second;
            pr_info.db_key = std::string(kPrEnabled);
            pr_info.update_effect_status = [this](bool status) {
                if (status) {
                    return presetreverb_->Enable();
                }
                return presetreverb_->Disable();
            };

            bool status = false;
            LoadFromDB(pr_info.db_key.c_str(), status);
            supported_effects_.emplace(std::string(kPresetReverbUuid), std::make_tuple(pr_info, status));
            pr_info.update_effect_status(status);
        }*/
    }
#ifdef CONTROLLER_MELOD_EFFECTS
    {
        dap_ = std::make_shared<Dap>(this);
        dap_->Init();

        bool status = false;
        EffectInfo dap_info = {"Dap", kDpEnabled, nullptr};
        LoadFromDB(dap_info.db_key.c_str(), status);
        supported_effects_.emplace(kDapUuid, std::make_tuple(dap_info, status));
    }
    {
        virtualx_soundx_ = std::make_shared<VirtualXSoundX>(this);
        virtualx_soundx_->Init();

        bool status = false;
        EffectInfo soundx_info = {"VirtualX SoundX", kVsEnabled, nullptr};
        LoadFromDB(soundx_info.db_key.c_str(), status);
        supported_effects_.emplace(kVirtualXSoundXUuid, std::make_tuple(soundx_info, status));
    }
    {
        virtualx_mcdynamics_ = std::make_shared<VirtualXMCDynamics>(this);
        virtualx_mcdynamics_->Init();

        bool status = false;
        EffectInfo mcdyn_info = {"VirtualX MCDynamics", kVmEnabled, nullptr};
        LoadFromDB(mcdyn_info.db_key.c_str(), status);
        supported_effects_.emplace(kVirtualXMCDynamicsUuid, std::make_tuple(mcdyn_info, status));
    }
    {
        neuralx_ = std::make_shared<NeuralX>(this);
        neuralx_->Init();

        bool status = false;
        EffectInfo neuralx_info = {"NeuralX", kNxEnabled, nullptr};
        LoadFromDB(neuralx_info.db_key.c_str(), status);
        supported_effects_.emplace(kNeuralXUuid, std::make_tuple(neuralx_info, status));
    }
    {
        dtsximax_ = std::make_shared<DtsXimax>(this);
        dtsximax_->Init();

        bool status = false;
        EffectInfo dtsx_imax_info = {"Dtsx iMAX", kDiEnabled, nullptr};
        LoadFromDB(dtsx_imax_info.db_key.c_str(), status);
        supported_effects_.emplace(kDtsXImaxUuid, std::make_tuple(dtsx_imax_info, status));
    }
    {
        meloD_ = std::make_shared<MeloD>(this);
        meloD_->Init(pa_effects);

        bool status = false;
        EffectInfo melod_info = {"MeloD", kMdEnabled, nullptr};
        LoadFromDB(melod_info.db_key.c_str(), status);
        supported_effects_.emplace(kMeloDUuid, std::make_tuple(melod_info, status));
    }
#endif
    {
        audiosphere_ = std::make_shared<AudioSphere>(this);
        audiosphere_->Init();

        bool status = false;
        EffectInfo asphere_info = {"AudioSphere", kAsEnabled, nullptr};
        LoadFromDB(asphere_info.db_key.c_str(), status);
        supported_effects_.emplace(kAudioSphereUuid, std::make_tuple(asphere_info, status));
    }
}

bool EffectsController::PAInit() {
    mainloop_ = pa_threaded_mainloop_new();

    if (!mainloop_) {
        ADK_LOG_ERROR("EffectsController::%s pa_mainloop_new() failed\n ",
            __func__);
        return false;
    }

    mainloop_api_ = pa_threaded_mainloop_get_api(mainloop_);
    context_ = pa_context_new(mainloop_api_, CONTEXT);
    if (!context_) {
        ADK_LOG_ERROR("EffectsController::%s pa_context_new() failed\n ", __func__);
        return false;
    }

    pa_context_set_state_callback(context_, context_state_callback, this);
    if (pa_context_connect(context_, NULL, PA_CONTEXT_NOAUTOSPAWN, NULL) < 0) {
        ADK_LOG_ERROR("EffectsController::%s pa_context_connect() failed: %s\n",
            __func__, pa_strerror(pa_context_errno(context_)));
        return false;
    }
    ADK_LOG_DEBUG("EffectsController::%s success\n ", __func__);
    return true;
}

void EffectsController::PAQuit(int ret) {
    if (context_) {
        pa_context_unref(context_);
        context_ = NULL;
    }

    if (mainloop_) {
        pa_threaded_mainloop_stop(mainloop_);
        pa_threaded_mainloop_free(mainloop_);
        mainloop_ = NULL;
    }
    ADK_LOG_DEBUG("EffectsController::%s success\n ", __func__);
}

void EffectsController::context_state_callback(pa_context *c, void *userdata) {
    assert(c && userdata);
    EffectsController *pa = static_cast<EffectsController *>(userdata);
    switch (pa_context_get_state(c)) {
        case PA_CONTEXT_CONNECTING:
        case PA_CONTEXT_AUTHORIZING:
        case PA_CONTEXT_SETTING_NAME:
            break;

        case PA_CONTEXT_READY:
            ADK_LOG_INFO("EffectsController::PulseAudio connection established\n");
            pa_operation_unref(
                pa_context_get_sink_info_list(c, get_sink_info_callback, userdata));
            break;

        case PA_CONTEXT_TERMINATED:
            pa->PAQuit(0);
            ADK_LOG_INFO("EffectsController::PulseAudio connection terminated\n");
            break;

        case PA_CONTEXT_FAILED:
            ADK_LOG_ERROR("%s: Connection failure: %s\n", __func__,
                pa_strerror(pa_context_errno(c)));
            break;
    }
}

void EffectsController::get_sink_info_callback(pa_context *c,
    const pa_sink_info *i, int eol,
    void *userdata) {
    EffectsController *ec = static_cast<EffectsController *>(userdata);
    if (eol)
        return;
    if (strcmp(i->name, "offload0") == 0) {
        ec->sink_.name = i->name;
        ec->sink_.index = i->index;
        ec->sink_.mute = (i->mute) ? true : false;
        ADK_LOG_DEBUG("EffectsController::%s Stored sink_id is %u sink_name %s",
            __func__, ec->sink_.index, ec->sink_.name);
    }
}

int EffectsController::PARun() {
    int r = 1;
    if (mainloop_) {
        r = pa_threaded_mainloop_start(mainloop_);
        if (r < 0)
            ADK_LOG_ERROR("EffectsController::%s pa_threaded_mainloop_start() failed\n",
                __func__);
    }
    return r;
}

void EffectsController::Deinit() {
    int r = -1;
    if (bassboost_) {
        bassboost_->Release();
    }
    if (equalizer_) {
        equalizer_->Release();
    }
    if (presetreverb_) {
        presetreverb_->Release();
    } else {
        ADK_LOG_ERROR("EffectsController::%s, preset reverb is not initialized");
    }
#ifdef CONTROLLER_MELOD_EFFECTS
    if (meloD_) {
        meloD_->Deinit();
    }
#endif
    pa_qti_effect_deinit();
    PAQuit();

    if (session_bus_mtx_)
        session_bus_mtx_ = NULL;
}

int EffectsController::PropertyGetSupportedEffects(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply,
    void *userdata,
    sd_bus_error *error) {
    EffectsController *ec = reinterpret_cast<EffectsController *>(userdata);
    int r = 0;
    r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "{s(sb)}");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d EffectsController :: %s ", __LINE__, __func__);
        ADK_LOG_ERROR("failed to open container r = %d\n", r);
        return r;
    }

    for (auto &effect : ec->supported_effects_) {
        r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "s(sb)");
        if (r < 0) {
            ADK_LOG_ERROR("Line %d EffectsController :: %s ", __LINE__, __func__);
            ADK_LOG_ERROR("failed to open dict container r = %d\n", r);
            break;
        }

        sd_bus_message_append_basic(reply, SD_BUS_TYPE_STRING, effect.first.c_str());

        bool status;
        EffectInfo info;
        std::tie(info, status) = effect.second;
        r = sd_bus_message_open_container(reply, SD_BUS_TYPE_STRUCT, "sb");
        if (r < 0) {
            ADK_LOG_ERROR("Line %d EffectsController :: %s ", __LINE__, __func__);
            ADK_LOG_ERROR("failed to open struct container r = %d\n", r);
            // close dict container
            sd_bus_message_close_container(reply);
            break;
        }
        sd_bus_message_append(reply, "sb", info.name.c_str(), static_cast<uint32_t>(status));
        // close struct container
        sd_bus_message_close_container(reply);
        // close dict container
        sd_bus_message_close_container(reply);
    }
    // close array container
    sd_bus_message_close_container(reply);
    return r;
}

// Legacy dbus method
int EffectsController::MethodListEffects(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    EffectsController *ec = reinterpret_cast<EffectsController *>(userdata);
    int r = 0;
    sd_bus_message *reply = NULL;
    r = sd_bus_message_new_method_return(m, &reply);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d EffectsController :: %s ", __LINE__, __func__);
        ADK_LOG_ERROR("failed to create new bus message r = %d\n", r);
        return sd_bus_send(NULL, reply, NULL);
    }
    r = sd_bus_message_open_container(reply, 'a', "{ss}");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d EffectsController :: %s ", __LINE__, __func__);
        ADK_LOG_ERROR("failed to open container r = %d\n", r);
        return sd_bus_send(NULL, reply, NULL);
    }
    for (auto &effect : ec->supported_effects_) {
        r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "ss");
        if (r < 0) {
            ADK_LOG_ERROR("Line %d EffectsController :: %s ", __LINE__, __func__);
            ADK_LOG_ERROR("failed to open dict container r = %d\n", r);
            break;
        }

        bool status;
        EffectInfo info;
        std::tie(info, status) = effect.second;
        sd_bus_message_append(reply, "ss", info.name.c_str(), effect.first.c_str());
        // close dict container
        sd_bus_message_close_container(reply);
    }

    // close array container
    r = sd_bus_message_close_container(reply);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d EffectsController::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("failed to close container r = %d\n ", r);
        return sd_bus_send(NULL, reply, NULL);
    }
    return sd_bus_send(NULL, reply, NULL);
}

int EffectsController::MethodEnableEffect(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    EffectsController *ec = reinterpret_cast<EffectsController *>(userdata);
    int r = 0;
    char *uuid;
    r = sd_bus_message_read_basic(m, SD_BUS_TYPE_STRING, &uuid);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d EffectsController :: %s ", __LINE__, __func__);
        ADK_LOG_ERROR("failed to read message r = %d\n", r);
        return r;
    }

    if (ec->UpdateEffectStatus(std::string(uuid), true)) {
        ec->EmitPropertyChange("SupportedEffects", r);
    }
    return r;
}

int EffectsController::MethodDisableEffect(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    EffectsController *ec = reinterpret_cast<EffectsController *>(userdata);
    int r = 0;
    char *uuid;
    r = sd_bus_message_read_basic(m, SD_BUS_TYPE_STRING, &uuid);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d EffectsController :: %s ", __LINE__, __func__);
        ADK_LOG_ERROR("failed to read message r = %d\n", r);
        return r;
    }

    if (ec->UpdateEffectStatus(std::string(uuid), false)) {
        ec->EmitPropertyChange("SupportedEffects", r);
    }
    return r;
}

bool EffectsController::UpdateEffectStatus(const std::string &uuid, bool status) {
    if (supported_effects_.find(uuid) == supported_effects_.end()) {
        return false;
    }
    EffectInfo info;
    bool current_status;
    std::tie(info, current_status) = supported_effects_[uuid];
    if (info.update_effect_status) {
        if (info.update_effect_status(status)) {
            SaveToDB(info.db_key.c_str(), status);
            supported_effects_[uuid] = std::make_tuple(info, status);
            return true;
        }
        return false;
    }
    SaveToDB(info.db_key.c_str(), status);
    supported_effects_[uuid] = std::make_tuple(info, status);
    return true;
}
