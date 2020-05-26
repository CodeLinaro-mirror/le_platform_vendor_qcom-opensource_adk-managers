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
#include "effect-controller.h"
#include <fstream>
#include <iostream>
#include <mutex>
#include <tuple>
#include <utility>
#include "adk/ipc/servicefactory.h"

#define UUID_NODE_ARRAY_SIZE 6
using namespace std::placeholders;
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
    virtualx_sink_ = 3;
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
    if (dap_)
        dap_->AddListeners();
    return;
}

void EffectsController::EmitPropertyChange(const std::string &property_name, int &r) {
    if (dbus_conn_) {
        r = sd_bus_emit_properties_changed(dbus_conn_,
            kEffectsDbusObjPath,
            kEffectsDbusIface, property_name.c_str(),
            NULL);
        if (r < 0) {
            ADK_LOG_ERROR("EffectsController::%s, Failed to emit for property %s, error %d - %s ",
             __func__, property_name, r, strerror(-r));
        }
    }
}

#ifdef HAVE_SYSTEMD
sd_bus *EffectsController::GetDbusConn() {
    return dbus_conn_;
}

std::string EffectsController::get_virtualx_sink() {
    return std::to_string(virtualx_sink_);
}
uint32_t EffectsController::GetSinkId() {
    return sink_.index;
}

adk::audiomanager::IAudioManager &EffectsController::GetAudioManger() {
    return audio_manager_;
}
/** method_listeffects will store effects in a{ss} container and
append it to reply*/
int EffectsController::ListEffects() {
    uint32_t num_effects = 0;
    int r = -1;
    std::string effect_uuid;
    pa_qti_effect_descriptor_t desc[MAX_SUPPORTED_EFFECTS + 1] = {0};
    pa1.lock();
    r = pa_qti_module_get_supported_effects(&num_effects, desc);
    pa1.unlock();
    if (r < 0) {
        ADK_LOG_ERROR("line %d %s:", __LINE__, __func__);
        ADK_LOG_ERROR(" pa_qti_module_get_supported_effects failed %d\n", r);
        return r;
    }
    for (int i = 0; i < num_effects; i++) {
        effect_uuid = desc_uuid_to_string(desc, i);
        effect_list_.insert(
            std::pair<std::string, std::string>(effect_uuid, desc[i].name));
    }
    return r;
}

int EffectsController::method_listeffects(sd_bus_message *m, void *userdata,
    sd_bus_error *error) {
    EffectsController *ec = static_cast<EffectsController *>(userdata);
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
    for (auto itr = ec->effect_list_.begin(); itr != ec->effect_list_.end();
         ++itr) {
        if (itr->first == BASSBOOST_UUID || itr->first == EQUALIZER_UUID || itr->first == PRESETREVERB_UUID || itr->first == TRUMPET_UUID) {
            r = sd_bus_message_append(reply, "{ss}", itr->first.c_str(),
                itr->second.c_str());
        }
        if (r < 0) {
            ADK_LOG_ERROR("Line %d EffectsController::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("failed to append message r = %d\n ", r);
            return sd_bus_send(NULL, reply, NULL);
        }
    }
    // adding DAP effect in list
    r = sd_bus_message_append(reply, "{ss}", DAP_UUID, "DAP");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d EffectsController::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("failed to append message r = %d\n ", r);
        return sd_bus_send(NULL, reply, NULL);
    }

    // adding virtualx effect in list
    r = sd_bus_message_append(reply, "{ss}",
        VIRTUALX_MCDYNAMICS_UUID, "Virtualx MCDynamics");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d EffectsController::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("failed to append message r = %d\n ", r);
        return sd_bus_send(NULL, reply, NULL);
    }

    r = sd_bus_message_append(reply, "{ss}",
        VIRTUALX_SOUNDX_UUID, "Virtualx Soundx");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d EffectsController::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("failed to append message r = %d\n ", r);
        return sd_bus_send(NULL, reply, NULL);
    }

    // adding melod to list
    r = sd_bus_message_append(reply, "{ss}",
        kMeloDUuid, "meloD");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d EffectsController::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("failed to append message r = %d\n ", r);
        return sd_bus_send(NULL, reply, NULL);
    }

    // adding dtsximax to list
    r = sd_bus_message_append(reply, "{ss}",
        DTSXIMAX_UUID, "DTSX iMAX");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d EffectsController::%s, failed to append message, error %d - %s ",
            __LINE__, __func__, r, strerror(-r));
        return sd_bus_send(NULL, reply, NULL);
    }

    r = sd_bus_message_close_container(reply);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d EffectsController::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("failed to close container r = %d\n ", r);
        return sd_bus_send(NULL, reply, NULL);
    }
    return sd_bus_send(NULL, reply, NULL);
}

#endif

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
    r = ListEffects();
    if (r < 0)
        return;
#ifdef HAVE_SYSTEMD

    dbus_conn_ = static_cast<sd_bus *>(audio_manager_.GetDBusConnection(adk::audiomanager::DBusConnectionType::SESSION_BUS));
    session_bus_mtx_ = static_cast<std::mutex *>(audio_manager_.GetDBusProcessThreadMutex(adk::audiomanager::DBusConnectionType::SESSION_BUS));

    static const sd_bus_vtable effects_dbus_vtable[] = {
        SD_BUS_VTABLE_START(0),
        SD_BUS_METHOD("ListEffects", NULL, "a{ss}",
            EffectsController::method_listeffects, 0),
        SD_BUS_VTABLE_END};

    if (dbus_conn_) {
        int r = sd_bus_add_object_vtable(dbus_conn_, NULL,
            kEffectsDbusObjPath,  // object path
            kEffectsDbusIface,   // interface name
            effects_dbus_vtable, this);

        if (r < 0) {
            ADK_LOG_ERROR("Line %d EffectsController::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("Effects VTable creation failed\n");
            return;
        }
        ADK_LOG_DEBUG("Effects VTable creation success \n");
    }
    for (auto itr = effect_list_.begin(); itr != effect_list_.end(); ++itr) {
        if (itr->first == TRUMPET_UUID) {
            ADK_LOG_DEBUG("Tumpet Effect Supported \n");
            trumpet_ = std::make_shared<Trumpet>(this);
            trumpet_->Init();
        }
        if (itr->first == BASSBOOST_UUID) {
            ADK_LOG_DEBUG("BassBoost Effect Supported \n");
            bassboost_ = std::make_shared<Bassboost>(this);
            bassboost_->Init();
        }
        if (itr->first == EQUALIZER_UUID) {
            ADK_LOG_DEBUG("Equalizer Effect Supported \n");
            equalizer_ = std::make_shared<Equalizer>(this);
            equalizer_->Init();
        }
        if (itr->first == PRESETREVERB_UUID) {
            ADK_LOG_DEBUG("PresetReverb Effect Supported \n ");
            presetreverb_ = std::make_shared<PresetReverb>(this);
            presetreverb_->Init();
        }
    }

    ADK_LOG_DEBUG("Dap Effect Supported\n ");
    dap_ = std::make_shared<Dap>(this);
    dap_->Init();

    ADK_LOG_DEBUG("VirtualXSoundX \n ");
    virtualx_soundx_ = std::make_shared<VirtualXSoundX>(this);
    // virtualx_soundx_->Init();
    // moving this call after virtualx_sink_ is updated

    ADK_LOG_DEBUG("VirtualXMcdynamics \n ");
    virtualx_mcdynamics_ = std::make_shared<VirtualXMCDynamics>(this);
    // virtualx_mcdynamics_->Init();
    // moving this call after virtualx_sink_ is updated

    ADK_LOG_DEBUG("meloD \n ");
    meloD_ = std::make_shared<MeloD>(this);
    meloD_->Init();

    ADK_LOG_DEBUG("DtsXimax \n ");
    dtsximax_ = std::make_shared<DtsXimax>(this);
    dtsximax_->Init();
#endif
    ADK_LOG_INFO("EffectsController::%s Exit ", __func__);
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

    if (strcmp(i->name, virtualx_sink_name) == 0) {
        ec->virtualx_sink_ = i->index;
        if (ec->soundx_init_ == false) {
            ec->virtualx_soundx_->Init();
            ec->soundx_init_ = true;
        }
        if (ec->mcdynamic_init_ == false) {
            ec->virtualx_mcdynamics_->Init();
            ec->mcdynamic_init_ = true;
        }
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
    }
    pa_qti_effect_deinit();
    PAQuit();

    if (session_bus_mtx_)
        session_bus_mtx_ = NULL;
}
