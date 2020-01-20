/*
 * Copyright (c) 2019, The Linux Foundation. All rights reserved.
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

#include <iostream>
#include <mutex>
#include <tuple>
#include "adk/ipc/servicefactory.h"
#include "adk/log.h"
#include "effect-controller.h"
using namespace std::placeholders;

const sd_bus_vtable DtsXimax::dtsximax_dbus_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_WRITABLE_PROPERTY("T1CCMode", "i",
        DtsXimax::property_get_t1ccmode,
        DtsXimax::property_set_t1ccmode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("T1CCModeRange", "a{sv}",
        DtsXimax::property_get_t1ccmoderange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("GetInputLayout", "i",
        DtsXimax::property_get_inputlayout, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("GetT1CCState", "i",
        DtsXimax::property_get_t1ccstate, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("ExtppChannelEnable", "i",
        DtsXimax::property_get_extppchannelenable,
        DtsXimax::property_set_extppchannelenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("ExtppChannelEnableRange", "a{sv}",
        DtsXimax::property_get_extppchannelenablerange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("ExtppBasslevel", "d",
        DtsXimax::property_get_extppbasslevel,
        DtsXimax::property_set_extppbasslevel, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("ExtppBasslevelRange", "a{sv}",
        DtsXimax::property_get_extppbasslevelrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("ExtppDynamics", "d",
        DtsXimax::property_get_extppdynamics,
        DtsXimax::property_set_extppdynamics, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("ExtppDynamicsRange", "a{sv}",
        DtsXimax::property_get_extppdynamicsrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("ExtppSpeakersize", "i",
        DtsXimax::property_get_extppspeakersize,
        DtsXimax::property_set_extppspeakersize, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("ExtppSpeakersizeRange", "a{sv}",
        DtsXimax::property_get_extppspeakersizerange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("SmallSpeakerMask", "i",
        DtsXimax::property_get_smallspeakermask,
        DtsXimax::property_set_smallspeakermask, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("SmallSpeakerMaskRange", "a{sv}",
        DtsXimax::property_get_smallspeakermaskrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_VTABLE_END};

//DtsXimax constructor
DtsXimax::DtsXimax(EffectsController *effect_controller)
    : effect_controller_{effect_controller} {
    ADK_LOG_DEBUG("constructor :  %s", __func__);
}

template <typename T1, typename T2>
bool DtsXimax::InRange(T1 range, T2 value, int &r) {
    if (value < range.min || range.max < value) {
        ADK_LOG_ERROR("DtsXimax::%s, value - %lu is not in range, range of accepted values"
           " is [%lu, %lu] ", __func__, value, range.min, range.max);
        r = -1;
        return false;
    }
    r = 0;
    return true;
}

template <typename T>
bool DtsXimax::SaveToDB(const char key[], T value, int &r) {
    if (effect_controller_->GetAudioManger().Save(key, value)) {
        ADK_LOG_INFO("key %s saved to database ", key);
        r = 0;
        return true;
    } else {
        ADK_LOG_ERROR("key %s failed to save to database ", key);
        r = -1;
        return false;
    }
}

template <typename T>
bool DtsXimax::LoadFromDB(const char key[], T &value) {
    if (effect_controller_->GetAudioManger().Load(key, &value)) {
        ADK_LOG_INFO("key %s read from database ", key);
        return true;
    }
    ADK_LOG_ERROR("key %s failed to read from database", key);
    return false;
}

template <typename T>
bool DtsXimax::ReadMsg(sd_bus_message *m, const char sig[], T &value, int &r) {
    r = sd_bus_message_read(m, sig, &value);
    if (r < 0) {
        ADK_LOG_ERROR(
            "DtsXimax :: %s sd_bus_message_read failed error %d - %s\n",
            __func__, r, strerror(-r));
        return false;
    }
    return true;
}

template <typename T>
bool DtsXimax::ReadMsg(sd_bus_message *m, const char sigv[], const char sig[],
    T &value, int &r) {
    r = sd_bus_message_read(m, sigv, sig, &value);
    if (r < 0) {
        ADK_LOG_ERROR(
            "DtsXimax :: %s sd_bus_message_read failed error %d - %s\n",
            __func__, r, strerror(-r));
        return false;
    }
    return true;
}

template <typename T>
bool DtsXimax::SetProperty(const char property_name[], const char sig[], T value,
    sd_bus_error *error, int &r) {
    ADK_LOG_INFO("DtsXimax :: %s called for %s ", __func__, property_name);
    r = sd_bus_call_method(bus_di_, BE_DTSXIMAX_SERVICE_NAME, BE_DTSXIMAX_DBUS_OBJ_PATH,
        BE_DTSXIMAX_IF_NAME, "Set", error, nullptr, "ssv",
        BE_DTSXIMAX_DBUS_IF_NAME,
        property_name, sig, value);
    if (r < 0) {
        ADK_LOG_ERROR(
            "DtsXimax :: %s sd_bus_call_method for property - %s failed error %d - %s\n",
            __func__, property_name, r, strerror(-r));
        if (error != NULL) {
            ADK_LOG_ERROR("error.message = %s", error->message);
        }
        return false;
    }
    return true;
}

bool DtsXimax::GetProperty(const char property_name[], sd_bus_message **m,
    sd_bus_error *error, int &r) {
    ADK_LOG_INFO("DtsXimax :: %s called for %s ", __func__, property_name);
    r = sd_bus_call_method(bus_di_, BE_DTSXIMAX_SERVICE_NAME, BE_DTSXIMAX_DBUS_OBJ_PATH,
        BE_DTSXIMAX_IF_NAME, "Get", error, m, "ss",
        BE_DTSXIMAX_DBUS_IF_NAME, property_name);
    if (r < 0) {
        ADK_LOG_ERROR(
            "DtsXimax :: %s sd_bus_call_method for property - %s failed error %d - %s\n",
            __func__, property_name, r, strerror(-r));
        return false;
    }
    return true;
}

void DtsXimax::EmitChange(const char property_name[], int &r) {
    if (effect_controller_->GetDbusConn()) {
        r = sd_bus_emit_properties_changed(effect_controller_->GetDbusConn(),
            DTSXIMAX_DBUS_OBJ_PATH,
            DTSXIMAX_DBUS_IF_NAME, property_name,
            NULL);
        if (r < 0)
            ADK_LOG_ERROR("DtsXimax::%s, failed for property - %s, erorr %d - %s",
                __func__, property_name, r, strerror(-r));
    }
}

int DtsXimax::Init() {
    ADK_LOG_DEBUG("Line %d %s", __LINE__, __func__);
    // registering vtable with bus
    int r = 0;
    r = sd_bus_open_user(&bus_di_);
    if (r < 0) {
        ADK_LOG_ERROR("Failed to connect to system bus: %s\n", strerror(-r));
        return r;
    }

    if (effect_controller_->GetDbusConn()) {
        r = sd_bus_add_object_vtable(effect_controller_->GetDbusConn(), NULL,
            DTSXIMAX_DBUS_OBJ_PATH,  // object path
            DTSXIMAX_DBUS_IF_NAME,   // interface name
            dtsximax_dbus_vtable, this);

        if (r < 0) {
            ADK_LOG_ERROR("Line %d DtsXimax::%s, VTable creation failed, error %d - %s",
                __LINE__, __func__, r, strerror(-r));
            return r;
        }
        ADK_LOG_DEBUG("DtsXimax::%s VTable creation success \n", __func__);
        SetPropertiesFromDB();
        sd_bus_emit_object_added(effect_controller_->GetDbusConn(), DTSXIMAX_DBUS_OBJ_PATH);
    } else {
        ADK_LOG_ERROR("No effect controller dbus connection");
        sd_bus_unref(bus_di_);
        return -1;
    }

    return r;
}

void DtsXimax::SetPropertiesFromDB() {
    int value_int;
    double value_double;
    int r;

    if (LoadFromDB(kdi_t1ccmoderange_min, value_int)) {
        t1ccmoderange_.min = static_cast<int32_t>(value_int);
    }

    if (LoadFromDB(kdi_t1ccmoderange_max, value_int)) {
        t1ccmoderange_.max = static_cast<int32_t>(value_int);
    }

    if (LoadFromDB(kdi_extppchannelenablerange_min, value_int)) {
        extppchannelenablerange_.min = static_cast<int32_t>(value_int);
    }

    if (LoadFromDB(kdi_extppchannelenablerange_max, value_int)) {
        extppchannelenablerange_.max = static_cast<int32_t>(value_int);
    }

    if (LoadFromDB(kdi_extppbasslevelrange_min, value_double)) {
        extppbasslevelrange_.min = value_double;
    }

    if (LoadFromDB(kdi_extppbasslevelrange_max, value_double)) {
        extppbasslevelrange_.max = value_double;
    }

    if (LoadFromDB(kdi_extppdynamicsrange_min, value_double)) {
        extppdynamicsrange_.min = value_double;
    }

    if (LoadFromDB(kdi_extppdynamicsrange_max, value_double)) {
        extppdynamicsrange_.max = value_double;
    }

    if (LoadFromDB(kdi_extppspeakersizerange_min, value_int)) {
        extppspeakersizerange_.min = static_cast<int32_t>(value_int);
    }

    if (LoadFromDB(kdi_extppspeakersizerange_max, value_int)) {
        extppspeakersizerange_.max = static_cast<int32_t>(value_int);
    }

    if (LoadFromDB(kdi_smallspeakermaskrange_min, value_int)) {
        smallspeakermaskrange_.min = static_cast<int32_t>(value_int);
    }

    if (LoadFromDB(kdi_smallspeakermaskrange_max, value_int)) {
        smallspeakermaskrange_.max = static_cast<int32_t>(value_int);
    }

    if (LoadFromDB(kdi_t1ccmode, value_int)) {
        if (InRange(t1ccmoderange_, static_cast<int32_t>(value_int), r)){
            SetProperty(DBUS_SetT1CCMode, "i", static_cast<int32_t>(value_int),
                nullptr, r);
        }
    }

    if (LoadFromDB(kdi_extppchannelenable, value_int)) {
        if (InRange(extppchannelenablerange_, static_cast<int32_t>(value_int), r)){
            SetProperty(DBUS_SetExtppChannelEnable, "i", static_cast<int32_t>(value_int),
                nullptr, r);
        }
    }

    if (LoadFromDB(kdi_extppbasslevel, value_double)) {
        if (InRange(extppbasslevelrange_, value_double, r)){
            SetProperty(DBUS_SetExtppBasslevel, "d", value_double, nullptr, r);
        }
    }

    if (LoadFromDB(kdi_extppdynamics, value_double)) {
        if (InRange(extppdynamicsrange_, value_double, r)){
            SetProperty(DBUS_SetExtppDynamics, "d", value_double, nullptr, r);
        }
    }

    if (LoadFromDB(kdi_extppspeakersize, value_int)) {
        if (InRange(extppspeakersizerange_, static_cast<int32_t>(value_int), r)){
            SetProperty(DBUS_SetExtppSpeakersize, "i", static_cast<int32_t>(value_int),
                nullptr, r);
        }
    }

    if (LoadFromDB(kdi_smallspeakermask, value_int)) {
        if (InRange(smallspeakermaskrange_, static_cast<int32_t>(value_int), r)){
            SetProperty(DBUS_SetSmallSpeakerMask, "i", static_cast<int32_t>(value_int),
                nullptr, r);
        }
    }
}

int DtsXimax::property_get_t1ccmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    int r;
    sd_bus_message *m = nullptr;
    if (di->GetProperty(DBUS_GetT1CCMode, &m, error, r)) {
        int32_t t1ccmode;
        if (di->ReadMsg(m, "v", "i", t1ccmode, r)) {
            if (di->SaveToDB(kdi_t1ccmode, t1ccmode, r)) {
                r = sd_bus_message_append(reply, "i", t1ccmode);
            }
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int DtsXimax::property_set_t1ccmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    int32_t t1ccmode;
    int r;
    if (di->ReadMsg(reply, "i", t1ccmode, r)) {
        if (di->InRange(di->t1ccmoderange_, t1ccmode, r)){
            if (di->SetProperty(DBUS_SetT1CCMode, "i", t1ccmode, error, r)) {
                di->EmitChange("T1CCMode", r);
            }
        }
    }
    return r;
}

int DtsXimax::property_get_t1ccmoderange(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    int r = sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", di->t1ccmoderange_.min,
        "Max", "i", di->t1ccmoderange_.max);
    return r;
}

int DtsXimax::property_get_inputlayout(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    int r;
    sd_bus_message *m = nullptr;
    if (di->GetProperty(DBUS_GetInputLayout, &m, error, r)) {
        int32_t getinputlayout;
        if (di->ReadMsg(m, "v", "i", getinputlayout, r)) {
            r = sd_bus_message_append(reply, "i", getinputlayout);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int DtsXimax::property_get_t1ccstate(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    int r;
    sd_bus_message *m = nullptr;
    if (di->GetProperty(DBUS_GetT1CCState, &m, error, r)) {
        int32_t gett1ccstate;
        if (di->ReadMsg(m, "v", "i", gett1ccstate, r)) {
            r = sd_bus_message_append(reply, "i", gett1ccstate);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int DtsXimax::property_get_extppchannelenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    int32_t extppchannelenable;
    di->LoadFromDB(kdi_extppchannelenable, extppchannelenable);
    return sd_bus_message_append(reply, "i", extppchannelenable);
}

int DtsXimax::property_set_extppchannelenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    int32_t extppchannelenable;
    int r;
    if (di->ReadMsg(reply, "i", extppchannelenable, r)) {
        if (di->InRange(di->extppchannelenablerange_, extppchannelenable, r)){
            if (di->SetProperty(DBUS_SetExtppChannelEnable, "i", extppchannelenable,
                error, r)) {
                if (di->SaveToDB(kdi_extppchannelenable, extppchannelenable, r)) {
                    di->EmitChange("ExtppChannelEnable", r);
                }
            }
        }
    }
    return r;
}

int DtsXimax::property_get_extppchannelenablerange(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", di->extppchannelenablerange_.min,
        "Max", "i", di->extppchannelenablerange_.max);
}

int DtsXimax::property_get_extppbasslevel(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    double extppbasslevel;
    di->LoadFromDB(kdi_extppbasslevel, extppbasslevel);
    return sd_bus_message_append(reply, "d", extppbasslevel);
}

int DtsXimax::property_set_extppbasslevel(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    double extppbasslevel;
    int r;
    if (di->ReadMsg(reply, "d", extppbasslevel, r)) {
        if (di->InRange(di->extppbasslevelrange_, extppbasslevel, r)){
            if (di->SetProperty(DBUS_SetExtppBasslevel, "d", extppbasslevel, error, r)) {
                if (di->SaveToDB(kdi_extppbasslevel, extppbasslevel, r)) {
                    di->EmitChange("ExtppBasslevel", r);
                }
            }
        }
    }
    return r;
}

int DtsXimax::property_get_extppbasslevelrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", di->extppbasslevelrange_.min,
        "Max", "d", di->extppbasslevelrange_.max);
}

int DtsXimax::property_get_extppdynamics(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    double extppdynamics;
    di->LoadFromDB(kdi_extppdynamics, extppdynamics);
    return sd_bus_message_append(reply, "d", extppdynamics);
}

int DtsXimax::property_set_extppdynamics(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    double extppdynamics;
    int r;
    if (di->ReadMsg(reply, "d", extppdynamics, r)) {
        if (di->InRange(di->extppdynamicsrange_, extppdynamics, r)){
            if (di->SetProperty(DBUS_SetExtppDynamics, "d", extppdynamics, error, r)) {
                if (di->SaveToDB(kdi_extppdynamics, extppdynamics, r)) {
                    di->EmitChange("ExtppDynamics", r);
                }
            }
        }
    }
    return r;
}

int DtsXimax::property_get_extppdynamicsrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", di->extppdynamicsrange_.min,
        "Max", "d", di->extppdynamicsrange_.max);
}

int DtsXimax::property_get_extppspeakersize(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    int32_t extppspeakersize;
    di->LoadFromDB(kdi_extppspeakersize, extppspeakersize);
    return sd_bus_message_append(reply, "i", extppspeakersize);
}

int DtsXimax::property_set_extppspeakersize(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    int32_t extppspeakersize;
    int r;
    if (di->ReadMsg(reply, "i", extppspeakersize, r)) {
        if (di->InRange(di->extppspeakersizerange_, extppspeakersize, r)){
            if (di->SetProperty(DBUS_SetExtppSpeakersize, "i", extppspeakersize, error, r)) {
                if (di->SaveToDB(kdi_extppspeakersize, extppspeakersize, r)) {
                    di->EmitChange("ExtppSpeakersize", r);
                }
            }
        }
    }
    return r;
}

int DtsXimax::property_get_extppspeakersizerange(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", di->extppspeakersizerange_.min,
        "Max", "i", di->extppspeakersizerange_.max);
}

int DtsXimax::property_get_smallspeakermask(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    int32_t smallspeakermask;
    di->LoadFromDB(kdi_smallspeakermask, smallspeakermask);
    return sd_bus_message_append(reply, "i", smallspeakermask);
}

int DtsXimax::property_set_smallspeakermask(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    int32_t smallspeakermask;
    int r;
    if (di->ReadMsg(reply, "i", smallspeakermask, r)) {
        if (di->InRange(di->smallspeakermaskrange_, smallspeakermask, r)){
            if (di->SetProperty(DBUS_SetSmallSpeakerMask, "i", smallspeakermask, error, r)) {
                if (di->SaveToDB(kdi_smallspeakermask, smallspeakermask, r)) {
                    di->EmitChange("SmallSpeakerMask", r);
                }
            }
        }
    }
    return r;
}

int DtsXimax::property_get_smallspeakermaskrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", di->smallspeakermaskrange_.min,
        "Max", "i", di->smallspeakermaskrange_.max);
}
