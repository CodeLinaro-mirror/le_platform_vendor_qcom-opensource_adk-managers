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
#include <iostream>
#include <mutex>
#include <tuple>
#include "adk/ipc/servicefactory.h"
#include "adk/log.h"
#include "effect-controller.h"  // SOUNDX HEADER FILE
using namespace std::placeholders;
std::mutex pa6;
const sd_bus_vtable VirtualXMCDynamics::virtualx_mcdynamics_dbus_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_WRITABLE_PROPERTY("Enabled", "b",
        VirtualXMCDynamics::property_get_enabled,
        VirtualXMCDynamics::property_set_enabled, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlIoModeRange", "a{sv}",
        VirtualXMCDynamics::property_get_mbhliomoderange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlIoMode", "u",
        VirtualXMCDynamics::property_get_mbhliomode,
        VirtualXMCDynamics::property_set_mbhliomode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlMVolEnable", "b",
        VirtualXMCDynamics::property_get_mbhlmvolenable,
        VirtualXMCDynamics::property_set_mbhlmvolenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlMVolRange", "a{sv}",
        VirtualXMCDynamics::property_get_mbhlmvolrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlMVol", "u",
        VirtualXMCDynamics::property_get_mbhlmvol,
        VirtualXMCDynamics::property_set_mbhlmvol, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlMVolMute", "b",
        VirtualXMCDynamics::property_get_mbhlmvolmute,
        VirtualXMCDynamics::property_set_mbhlmvolmute, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlEnable", "b",
        VirtualXMCDynamics::property_get_mbhlenable,
        VirtualXMCDynamics::property_set_mbhlenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlOutputGainRange", "a{sv}",
        VirtualXMCDynamics::property_get_mbhloutputgainrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlOutputGain", "d",
        VirtualXMCDynamics::property_get_mbhloutputgain,
        VirtualXMCDynamics::property_set_mbhloutputgain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlAntiClipRange", "a{sv}",
        VirtualXMCDynamics::property_get_mbhlanticliprange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlAntiClip", "d",
        VirtualXMCDynamics::property_get_mbhlanticlip,
        VirtualXMCDynamics::property_set_mbhlanticlip, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlCompAttacksRange", "a{sv}",
        VirtualXMCDynamics::property_get_mbhlcompattacksrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlCompAttacks", "u",
        VirtualXMCDynamics::property_get_mbhlcompattacks,
        VirtualXMCDynamics::property_set_mbhlcompattacks,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlLowCompDecayRange", "a{sv}",
        VirtualXMCDynamics::property_get_mbhllowcompdecayrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlLowCompDecay", "u",
        VirtualXMCDynamics::property_get_mbhllowcompdecay,
        VirtualXMCDynamics::property_set_mbhllowcompdecay,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlMidCompDecayRange", "a{sv}",
        VirtualXMCDynamics::property_get_mbhlmidcompdecayrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlMidCompDecay", "u",
        VirtualXMCDynamics::property_get_mbhlmidcompdecay,
        VirtualXMCDynamics::property_set_mbhlmidcompdecay,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlHighCompDecayRange", "a{sv}",
        VirtualXMCDynamics::property_get_mbhlhighcompdecayrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlHighCompDecay", "u",
        VirtualXMCDynamics::property_get_mbhlhighcompdecay,
        VirtualXMCDynamics::property_set_mbhlhighcompdecay,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlCompRatioRange", "a{sv}",
        VirtualXMCDynamics::property_get_mbhlcompratiorange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlCompRatio", "d",
        VirtualXMCDynamics::property_get_mbhlcompratio,
        VirtualXMCDynamics::property_set_mbhlcompratio, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlModeRange", "a{sv}",
        VirtualXMCDynamics::property_get_mbhlmoderange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlMode", "u",
        VirtualXMCDynamics::property_get_mbhlmode,
        VirtualXMCDynamics::property_set_mbhlmode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlBoostRange", "a{sv}",
        VirtualXMCDynamics::property_get_mbhlboostrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlBoost", "d",
        VirtualXMCDynamics::property_get_mbhlboost,
        VirtualXMCDynamics::property_set_mbhlboost, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlLowCrossRange", "a{sv}",
        VirtualXMCDynamics::property_get_mbhllowcrossrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlLowCross", "u",
        VirtualXMCDynamics::property_get_mbhllowcross,
        VirtualXMCDynamics::property_set_mbhllowcross, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlMidCrossRange", "a{sv}",
        VirtualXMCDynamics::property_get_mbhlmidcrossrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlMidCross", "u",
        VirtualXMCDynamics::property_get_mbhlmidcross,
        VirtualXMCDynamics::property_set_mbhlmidcross, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlLowCompThreshRange", "a{sv}",
        VirtualXMCDynamics::property_get_mbhllowcompthreshrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlLowCompThresh", "d",
        VirtualXMCDynamics::property_get_mbhllowcompthresh,
        VirtualXMCDynamics::property_set_mbhllowcompthresh,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlMidCompThreshRange", "a{sv}",
        VirtualXMCDynamics::property_get_mbhlmidcompthreshrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlMidCompThresh", "d",
        VirtualXMCDynamics::property_get_mbhlmidcompthresh,
        VirtualXMCDynamics::property_set_mbhlmidcompthresh,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlHighCompThreshRange", "a{sv}",
        VirtualXMCDynamics::property_get_mbhlhighcompthreshrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "MbhlHighCompThresh", "d",
        VirtualXMCDynamics::property_get_mbhlhighcompthresh,
        VirtualXMCDynamics::property_set_mbhlhighcompthresh, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlCompMakeUpGainRange", "a{sv}",
        VirtualXMCDynamics::property_get_mbhlcompmakeupgainrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "MbhlCompMakeUpGain", "d",
        VirtualXMCDynamics::property_get_mbhlcompmakeupgain,
        VirtualXMCDynamics::property_set_mbhlcompmakeupgain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY(
        "SoundXAppFrtMcdynLowCrossRange", "a{sv}",
        VirtualXMCDynamics::property_get_soundxappfrtmcdynlowcrossrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "SoundXAppFrtMcdynLowCross", "d",
        VirtualXMCDynamics::property_get_soundxappfrtmcdynlowcross,
        VirtualXMCDynamics::property_set_soundxappfrtmcdynlowcross, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY(
        "SoundXAppFrtMcdynMidCrossRange", "a{sv}",
        VirtualXMCDynamics::property_get_soundxappfrtmcdynmidcrossrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "SoundXAppFrtMcdynMidCross", "d",
        VirtualXMCDynamics::property_get_soundxappfrtmcdynmidcross,
        VirtualXMCDynamics::property_set_soundxappfrtmcdynmidcross, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_VTABLE_END};

bool VirtualXMCDynamics::InRange(range_uint32 range, uint32_t value) {
    if (value < range.min || range.max < value) {
        ADK_LOG_ERROR("VirtualXMCDynamics :: %lu out of range", value);
        ADK_LOG_ERROR("accepted values are in range [%lu, %lu] ", range.min, range.max);
        return false;
    }
    return true;
}

bool VirtualXMCDynamics::InRange(range_double range, double value) {
    if (value < range.min || range.max < value) {
        ADK_LOG_ERROR("VirtualXMCDynamics :: %f out of range", value);
        ADK_LOG_ERROR("accepted values are in range [%f, %f] ", range.min, range.max);
        return false;
    }
    return true;
}

template <typename T>
bool VirtualXMCDynamics::LoadFromDB(const char key[], T &value) {
    if (effect_controller_->GetAudioManger().Load(key, &value)) {
        ADK_LOG_INFO("key %s read from database ", key);
        return true;
    }
    ADK_LOG_ERROR("key %s failed to read from database", key);
    return false;
}

template <typename T>
void VirtualXMCDynamics::SaveToDB(const char key[], T value) {
    if (effect_controller_->GetAudioManger().Save(key, value)) {
        ADK_LOG_INFO("key %s saved to database ", key);
    } else {
        ADK_LOG_ERROR("key %s failed to save to database ", key);
    }
    std::cout << "value " << value << std::endl;
}

template <typename T>
bool VirtualXMCDynamics::ReadMsg(sd_bus_message *m, const char sig[], T &value) {
    int r = sd_bus_message_read(m, sig, &value);
    if (r < 0) {
        ADK_LOG_ERROR(
            "VirtualXMCDynamics :: %s sd_bus_message_read failed error %d - %s\n",
            __func__, r, strerror(-r));
        return false;
    }
    return true;
}

template <typename T>
bool VirtualXMCDynamics::ReadMsg(sd_bus_message *m, const char UNUSED(sigv[]), const char sig[], T &value) {
    int r = sd_bus_message_read(m, "v", sig, &value);
    if (r < 0) {
        ADK_LOG_ERROR(
            "VirtualXMCDynamics :: %s sd_bus_message_read failed error %d - %s\n",
            __func__, r, strerror(-r));
        return false;
    }
    return true;
}

template <typename T>
bool VirtualXMCDynamics::SetProperty(const char property_name[], const char sig[], T value) {
    ADK_LOG_INFO("VirtualXMCDynamics :: %s called for %s ", __func__, property_name);
    std::string object_path =
        BE_VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH + effect_controller_->get_virtualx_sink();
    int r = -1;
    r = sd_bus_call_method(bus_vx_, nullptr, object_path.c_str(),
        BE_VIRTUALX_IF_NAME, "Set", nullptr, nullptr, "ssv",
        BE_VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
        property_name, sig, value);
    if (r < 0) {
        ADK_LOG_ERROR(
            "VirtualXMCDynamics :: %s sd_bus_set_property failed error %d - %s\n",
            __func__, r, strerror(-r));
        return false;
    }
    return true;
}

bool VirtualXMCDynamics::GetProperty(const char property_name[], sd_bus_message *m) {
    ADK_LOG_INFO("VirtualXMCDynamics :: %s called for %s ", __func__, property_name);
    std::string object_path =
        BE_VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH + effect_controller_->get_virtualx_sink();
    int r = sd_bus_call_method(bus_vx_, nullptr, object_path.c_str(),
        BE_VIRTUALX_IF_NAME, "Get", NULL, &m, "ss",
        BE_VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, property_name);
    if (r < 0) {
        ADK_LOG_ERROR(
            "VirtualXMCDynamics :: %s sd_bus_set_property failed error %d - %s\n",
            __func__, r, strerror(-r));
        return false;
    }
    return true;
}

void VirtualXMCDynamics::EmitChange(const char property_name[]) {
    if (effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(effect_controller_->GetDbusConn(),
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, property_name,
            NULL);
    }
}

/** VirtualXMCDynamics Constructor*/

VirtualXMCDynamics::VirtualXMCDynamics(EffectsController *effect_controller)
    : effect_controller_{effect_controller} {
    ADK_LOG_DEBUG("%s", __func__);
    mbhliomoderange_.min = 0;
    mbhliomoderange_.max = 5;

    mbhlmvolrange_.min = 0;
    mbhlmvolrange_.max = 100;

    mbhloutputgainrange_.min = 0.0000;
    mbhloutputgainrange_.max = 1.0000;

    mbhlanticliprange_.min = 0.0000;
    mbhlanticliprange_.max = 1.0000;

    mbhlcompattacksrange_.min = 0;
    mbhlcompattacksrange_.max = 100;

    mbhllowcompdecayrange_.min = 100;
    mbhllowcompdecayrange_.max = 2000;

    mbhlmidcompdecayrange_.min = 100;
    mbhlmidcompdecayrange_.max = 2000;

    mbhlhighcompdecayrange_.min = 100;
    mbhlhighcompdecayrange_.max = 2000;

    mbhlcompratiorange_.min = 1.0000;
    mbhlcompratiorange_.max = 20.0000;

    mbhlmoderange_.min = 0;
    mbhlmoderange_.max = 3;

    mbhlboostrange_.min = 0.00025;
    mbhlboostrange_.max = 4000.0000;

    mbhllowcrossrange_.min = 0;
    mbhllowcrossrange_.max = 16;

    mbhlmidcrossrange_.min = 0;
    mbhlmidcrossrange_.max = 9;

    mbhllowcompthreshrange_.min = 0.000065;
    mbhllowcompthreshrange_.max = 1.0000;

    mbhlmidcompthreshrange_.min = 0.000065;
    mbhlmidcompthreshrange_.max = 1.0000;

    mbhlhighcompthreshrange_.min = 0.000065;
    mbhlhighcompthreshrange_.max = 1.0000;

    mbhlcompmakeupgainrange_.min = 1.0000;
    mbhlcompmakeupgainrange_.max = 8.0000;

    soundxappfrtmcdynlowcrossrange_.min = 40.0000;
    soundxappfrtmcdynlowcrossrange_.max = 600.0000;

    soundxappfrtmcdynmidcrossrange_.min = 800.0000;
    soundxappfrtmcdynmidcrossrange_.max = 10000.0000;
}

int VirtualXMCDynamics::Init() {
    if (effect_controller_->GetDbusConn()) {
        int r = sd_bus_add_object_vtable(
            effect_controller_->GetDbusConn(), NULL,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,  // object path
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,   // interface name
            virtualx_mcdynamics_dbus_vtable, this);

        if (r < 0) {
            ADK_LOG_ERROR("Line %d VirtualXMCDynamics::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("VTable creation failed\n ");
        } else {
            ADK_LOG_DEBUG("VirtualXMCDynamics::%s VTable creation success \n",
                __func__);
        }
    }

    // initializing the backend bus
    int r = sd_bus_new(&bus_vx_);
    if (r < 0) {
        ADK_LOG_ERROR("Failed create new bus: %d - %s", r, strerror(-r));
    }
    r = sd_bus_set_address(bus_vx_, "unix:path=/var/run/pulse/dbus-socket");
    if (r < 0) {
        ADK_LOG_ERROR("Failed to set bus address: %d - %s", r, strerror(-r));
    }
    r = sd_bus_set_anonymous(bus_vx_, TRUE);
    if (r < 0) {
        ADK_LOG_ERROR("Failed to set bus to anonymous: %d - %s", r, strerror(-r));
        return r;
    }
    if (sd_bus_start(bus_vx_) < 0) {
        ADK_LOG_ERROR("D-Bus is not Initialised for virtualx\n");
        return r;
    }

    SetPropertiesFromDB();
    return r;
}

int VirtualXMCDynamics ::SetPropertiesFromDB() {
    int value_int;
    uint32_t value_uint32;
    double value_double;


    if(LoadFromDB(kvm_enabled, value_int)){
        SetProperty("mcd-process-en", "b", static_cast<int>(value_int));
    }

    if (LoadFromDB(kvm_mbhliomode, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(mbhliomoderange_, value_uint32)) {
            SetProperty("mcd-mbhl-io-mode", "u", value_uint32);
        }
    }

    if(LoadFromDB(kvm_mbhlmvolenable, value_int)){
        SetProperty("mcd-mbhl-mvol-en", "b", static_cast<int>(value_int));
    }

    if (LoadFromDB(kvm_mbhlmvol, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(mbhlmvolrange_, value_uint32)) {
            SetProperty("mcd-mbhl-mvol-step", "u", value_uint32);
        }
    }

    if(LoadFromDB(kvm_mbhlmvolmute, value_int)){
        SetProperty("mcd-mbhl-mvol-mute", "b", static_cast<int>(value_int));
    }

    if(LoadFromDB(kvm_mbhlenable, value_int)){
        SetProperty("mcd-mbhl-en", "b", static_cast<int>(value_int));
    }

    if (LoadFromDB(kvm_mbhloutputgain, value_double)) {
        if (InRange(mbhloutputgainrange_, value_double)) {
            SetProperty("mcd-mbhl-output-gain", "d", value_double);
        }
    }

    if (LoadFromDB(kvm_mbhlanticlip, value_double)) {
        if (InRange(mbhlanticliprange_, value_double)) {
            SetProperty("mcd-mbhl-anticlip-lvl", "d", value_double);
        }
    }

    if (LoadFromDB(kvm_mbhlcompattacks, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(mbhlcompattacksrange_, value_uint32)) {
            SetProperty("mcd-mbhl-comp-attacks", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvm_mbhllowcompdecay, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(mbhllowcompdecayrange_, value_uint32)) {
            SetProperty("mcd-mbhl-lowcomp-decay", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvm_mbhlmidcompdecay, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(mbhlmidcompdecayrange_, value_uint32)) {
            SetProperty("mcd-mbhl-midcomp-decay", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvm_mbhlhighcompdecay, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(mbhlhighcompdecayrange_, value_uint32)) {
            SetProperty("mcd-mbhl-highcomp-decay", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvm_mbhlcompratio, value_double)) {
        if (InRange(mbhlcompratiorange_, value_double)) {
            SetProperty("mcd-mbhl-comp-ratio", "d", value_double);
        }
    }

    if (LoadFromDB(kvm_mbhlmode, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(mbhlmoderange_, value_uint32)) {
            SetProperty("mcd-mbhl-mode", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvm_mbhlboost, value_double)) {
        if (InRange(mbhlboostrange_, value_double)) {
            SetProperty("mcd-mbhl-boost", "d", value_double);
        }
    }

    if (LoadFromDB(kvm_mbhllowcross, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(mbhllowcrossrange_, value_uint32)) {
            SetProperty("mcd-mbhl-lowcross", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvm_mbhlmidcross, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(mbhlmidcrossrange_, value_uint32)) {
            SetProperty("mcd-mbhl-midcross", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvm_mbhllowcompthresh, value_double)) {
        if (InRange(mbhllowcompthreshrange_, value_double)) {
            SetProperty("mcd-mbhl-lowcompthresh", "d", value_double);
        }
    }

    if (LoadFromDB(kvm_mbhlmidcompthresh, value_double)) {
        if (InRange(mbhlmidcompthreshrange_, value_double)) {
            SetProperty("mcd-mbhl-midcompthresh", "d", value_double);
        }
    }

    if (LoadFromDB(kvm_mbhlhighcompthresh, value_double)) {
        if (InRange(mbhlhighcompthreshrange_, value_double)) {
            SetProperty("mcd-mbhl-highcompthresh", "d", value_double);
        }
    }

    if (LoadFromDB(kvm_mbhlcompmakeupgain, value_double)) {
        if (InRange(mbhlcompmakeupgainrange_, value_double)) {
            SetProperty("mcd-mbhl-compmakeupgain", "d", value_double);
        }
    }

    if (LoadFromDB(kvm_soundxappfrtmcdynlowcross, value_double)) {
        if (InRange(soundxappfrtmcdynlowcrossrange_, value_double)) {
            SetProperty("soundx-app-frt-mcdyn-lowcross", "d", value_double);
        }
    }

    if (LoadFromDB(kvm_soundxappfrtmcdynmidcross, value_double)) {
        if (InRange(soundxappfrtmcdynmidcrossrange_, value_double)) {
            SetProperty("soundx-app-frt-mcdyn-midcross", "d", value_double);
        }
    }

    if (effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed_strv(effect_controller_->GetDbusConn(),
            VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
            VIRTUALX_SOUNDX_DBUS_IF_NAME, NULL);
    }

    return 0;
}

int VirtualXMCDynamics::property_get_enabled(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    int enabled;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-process-en", m)) {
        if (vm->ReadMsg(m, "v", "b", enabled)) {
            vm->SaveToDB(kvm_enabled, enabled);
            success = true;
        }
    }
    if (!success) {
        vm->LoadFromDB(kvm_enabled, enabled);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", enabled);
}

int VirtualXMCDynamics::property_set_enabled(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    int enabled;
    if (vm->ReadMsg(reply, "b", enabled)) {
        if (vm->SetProperty("mcd-process-en", "b", enabled)) {
            vm->EmitChange("Enabled");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhliomoderange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vm->mbhliomoderange_.min,
        "Max", "u", vm->mbhliomoderange_.max);
}

int VirtualXMCDynamics::property_get_mbhliomode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    uint32_t mbhliomode_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-io-mode", m)) {
        if (vm->ReadMsg(m, "v", "u", mbhliomode_uint32)) {
            vm->SaveToDB(kvm_mbhliomode, static_cast<int>(mbhliomode_uint32));
            success = true;
        }
    }
    if (!success) {
        int mbhliomode_int;
        vm->LoadFromDB(kvm_mbhliomode, mbhliomode_int);
        mbhliomode_uint32 = static_cast<uint32_t>(mbhliomode_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", mbhliomode_uint32);
}

int VirtualXMCDynamics::property_set_mbhliomode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    uint32_t mbhliomode;
    if (vm->ReadMsg(reply, "u", mbhliomode)) {
        if (vm->InRange(vm->mbhliomoderange_, mbhliomode)) {
            if (vm->SetProperty("mcd-mbhl-io-mode", "u", mbhliomode)) {
                vm->EmitChange("MbhlIoMode");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhlmvolenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    int mbhlmvolenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-mvol-en", m)) {
        if (vm->ReadMsg(m, "v", "b", mbhlmvolenable)) {
            vm->SaveToDB(kvm_mbhlmvolenable, mbhlmvolenable);
            success = true;
        }
    }
    if (!success) {
        vm->LoadFromDB(kvm_mbhlmvolenable, mbhlmvolenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", mbhlmvolenable);
}

int VirtualXMCDynamics::property_set_mbhlmvolenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    int mbhlmvolenable;
    if (vm->ReadMsg(reply, "b", mbhlmvolenable)) {
        if (vm->SetProperty("mcd-mbhl-mvol-en", "b", mbhlmvolenable)) {
            vm->EmitChange("MbhlMVolEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhlmvolrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vm->mbhlmvolrange_.min,
        "Max", "u", vm->mbhlmvolrange_.max);
}

int VirtualXMCDynamics::property_get_mbhlmvol(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    uint32_t mbhlmvol_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-mvol-step", m)) {
        if (vm->ReadMsg(m, "v", "u", mbhlmvol_uint32)) {
            vm->SaveToDB(kvm_mbhlmvol, static_cast<int>(mbhlmvol_uint32));
            success = true;
        }
    }
    if (!success) {
        int mbhlmvol_int;
        vm->LoadFromDB(kvm_mbhlmvol, mbhlmvol_int);
        mbhlmvol_uint32 = static_cast<uint32_t>(mbhlmvol_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", mbhlmvol_uint32);
}

int VirtualXMCDynamics::property_set_mbhlmvol(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    uint32_t mbhlmvol;
    if (vm->ReadMsg(reply, "u", mbhlmvol)) {
        if (vm->InRange(vm->mbhlmvolrange_, mbhlmvol)) {
            if (vm->SetProperty("mcd-mbhl-mvol-step", "u", mbhlmvol)) {
                vm->EmitChange("MbhlMVol");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhlmvolmute(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    int mbhlmvolmute;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-mvol-mute", m)) {
        if (vm->ReadMsg(m, "v", "b", mbhlmvolmute)) {
            vm->SaveToDB(kvm_mbhlmvolmute, mbhlmvolmute);
            success = true;
        }
    }
    if (!success) {
        vm->LoadFromDB(kvm_mbhlmvolmute, mbhlmvolmute);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", mbhlmvolmute);
}

int VirtualXMCDynamics::property_set_mbhlmvolmute(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    int mbhlmvolmute;
    if (vm->ReadMsg(reply, "b", mbhlmvolmute)) {
        if (vm->SetProperty("mcd-mbhl-mvol-mute", "b", mbhlmvolmute)) {
            vm->EmitChange("MbhlMVolMute");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhlenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    int mbhlenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-en", m)) {
        if (vm->ReadMsg(m, "v", "b", mbhlenable)) {
            vm->SaveToDB(kvm_mbhlenable, mbhlenable);
            success = true;
        }
    }
    if (!success) {
        vm->LoadFromDB(kvm_mbhlenable, mbhlenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", mbhlenable);
}

int VirtualXMCDynamics::property_set_mbhlenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    int mbhlenable;
    if (vm->ReadMsg(reply, "b", mbhlenable)) {
        if (vm->SetProperty("mcd-mbhl-en", "b", mbhlenable)) {
            vm->EmitChange("MbhlEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhloutputgainrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->mbhloutputgainrange_.min,
        "Max", "d", vm->mbhloutputgainrange_.max);
}

int VirtualXMCDynamics::property_get_mbhloutputgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double mbhloutputgain;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-output-gain", m)) {
        if (vm->ReadMsg(m, "v", "d", mbhloutputgain)) {
            vm->SaveToDB(kvm_mbhloutputgain, static_cast<double>(mbhloutputgain));
            success = true;
        }
    }
    if (!success) {
        vm->LoadFromDB(kvm_mbhloutputgain, mbhloutputgain);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", mbhloutputgain);
}

int VirtualXMCDynamics::property_set_mbhloutputgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double mbhloutputgain;
    if (vm->ReadMsg(reply, "d", mbhloutputgain)) {
        if (vm->InRange(vm->mbhloutputgainrange_, mbhloutputgain)) {
            if (vm->SetProperty("mcd-mbhl-output-gain", "d", static_cast<double>(mbhloutputgain))) {
                vm->EmitChange("MbhlOutputGain");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhlanticliprange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->mbhlanticliprange_.min,
        "Max", "d", vm->mbhlanticliprange_.max);
}

int VirtualXMCDynamics::property_get_mbhlanticlip(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double mbhlanticlip;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-anticlip-lvl", m)) {
        if (vm->ReadMsg(m, "v", "d", mbhlanticlip)) {
            vm->SaveToDB(kvm_mbhlanticlip, static_cast<double>(mbhlanticlip));
            success = true;
        }
    }
    if (!success) {
        vm->LoadFromDB(kvm_mbhlanticlip, mbhlanticlip);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", mbhlanticlip);
}

int VirtualXMCDynamics::property_set_mbhlanticlip(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double mbhlanticlip;
    if (vm->ReadMsg(reply, "d", mbhlanticlip)) {
        if (vm->InRange(vm->mbhlanticliprange_, mbhlanticlip)) {
            if (vm->SetProperty("mcd-mbhl-anticlip-lvl", "d", static_cast<double>(mbhlanticlip))) {
                vm->EmitChange("MbhlAntiClip");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhlcompattacksrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vm->mbhlcompattacksrange_.min,
        "Max", "u", vm->mbhlcompattacksrange_.max);
}

int VirtualXMCDynamics::property_get_mbhlcompattacks(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    uint32_t mbhlcompattacks_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-comp-attacks", m)) {
        if (vm->ReadMsg(m, "v", "u", mbhlcompattacks_uint32)) {
            vm->SaveToDB(kvm_mbhlcompattacks, static_cast<int>(mbhlcompattacks_uint32));
            success = true;
        }
    }
    if (!success) {
        int mbhlcompattacks_int;
        vm->LoadFromDB(kvm_mbhlcompattacks, mbhlcompattacks_int);
        mbhlcompattacks_uint32 = static_cast<uint32_t>(mbhlcompattacks_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", mbhlcompattacks_uint32);
}

int VirtualXMCDynamics::property_set_mbhlcompattacks(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    uint32_t mbhlcompattacks;
    if (vm->ReadMsg(reply, "u", mbhlcompattacks)) {
        if (vm->InRange(vm->mbhlcompattacksrange_, mbhlcompattacks)) {
            if (vm->SetProperty("mcd-mbhl-comp-attacks", "u", mbhlcompattacks)) {
                vm->EmitChange("MbhlCompAttacks");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhllowcompdecayrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vm->mbhllowcompdecayrange_.min,
        "Max", "u", vm->mbhllowcompdecayrange_.max);
}

int VirtualXMCDynamics::property_get_mbhllowcompdecay(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    uint32_t mbhllowcompdecay_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-lowcomp-decay", m)) {
        if (vm->ReadMsg(m, "v", "u", mbhllowcompdecay_uint32)) {
            vm->SaveToDB(kvm_mbhllowcompdecay, static_cast<int>(mbhllowcompdecay_uint32));
            success = true;
        }
    }
    if (!success) {
        int mbhllowcompdecay_int;
        vm->LoadFromDB(kvm_mbhllowcompdecay, mbhllowcompdecay_int);
        mbhllowcompdecay_uint32 = static_cast<uint32_t>(mbhllowcompdecay_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", mbhllowcompdecay_uint32);
}

int VirtualXMCDynamics::property_set_mbhllowcompdecay(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    uint32_t mbhllowcompdecay;
    if (vm->ReadMsg(reply, "u", mbhllowcompdecay)) {
        if (vm->InRange(vm->mbhllowcompdecayrange_, mbhllowcompdecay)) {
            if (vm->SetProperty("mcd-mbhl-lowcomp-decay", "u", mbhllowcompdecay)) {
                vm->EmitChange("MbhlLowCompDecay");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhlmidcompdecayrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vm->mbhlmidcompdecayrange_.min,
        "Max", "u", vm->mbhlmidcompdecayrange_.max);
}

int VirtualXMCDynamics::property_get_mbhlmidcompdecay(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    uint32_t mbhlmidcompdecay_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-midcomp-decay", m)) {
        if (vm->ReadMsg(m, "v", "u", mbhlmidcompdecay_uint32)) {
            vm->SaveToDB(kvm_mbhlmidcompdecay, static_cast<int>(mbhlmidcompdecay_uint32));
            success = true;
        }
    }
    if (!success) {
        int mbhlmidcompdecay_int;
        vm->LoadFromDB(kvm_mbhlmidcompdecay, mbhlmidcompdecay_int);
        mbhlmidcompdecay_uint32 = static_cast<uint32_t>(mbhlmidcompdecay_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", mbhlmidcompdecay_uint32);
}

int VirtualXMCDynamics::property_set_mbhlmidcompdecay(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    uint32_t mbhlmidcompdecay;
    if (vm->ReadMsg(reply, "u", mbhlmidcompdecay)) {
        if (vm->InRange(vm->mbhlmidcompdecayrange_, mbhlmidcompdecay)) {
            if (vm->SetProperty("mcd-mbhl-midcomp-decay", "u", mbhlmidcompdecay)) {
                vm->EmitChange("MbhlMidCompDecay");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhlhighcompdecayrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vm->mbhlhighcompdecayrange_.min,
        "Max", "u", vm->mbhlhighcompdecayrange_.max);
}

int VirtualXMCDynamics::property_get_mbhlhighcompdecay(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    uint32_t mbhlhighcompdecay_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-highcomp-decay", m)) {
        if (vm->ReadMsg(m, "v", "u", mbhlhighcompdecay_uint32)) {
            vm->SaveToDB(kvm_mbhlhighcompdecay, static_cast<int>(mbhlhighcompdecay_uint32));
            success = true;
        }
    }
    if (!success) {
        int mbhlhighcompdecay_int;
        vm->LoadFromDB(kvm_mbhlhighcompdecay, mbhlhighcompdecay_int);
        mbhlhighcompdecay_uint32 = static_cast<uint32_t>(mbhlhighcompdecay_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", mbhlhighcompdecay_uint32);
}

int VirtualXMCDynamics::property_set_mbhlhighcompdecay(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    uint32_t mbhlhighcompdecay;
    if (vm->ReadMsg(reply, "u", mbhlhighcompdecay)) {
        if (vm->InRange(vm->mbhlhighcompdecayrange_, mbhlhighcompdecay)) {
            if (vm->SetProperty("mcd-mbhl-highcomp-decay", "u", mbhlhighcompdecay)) {
                vm->EmitChange("MbhlHighCompDecay");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhlcompratiorange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->mbhlcompratiorange_.min,
        "Max", "d", vm->mbhlcompratiorange_.max);
}

int VirtualXMCDynamics::property_get_mbhlcompratio(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double mbhlcompratio;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-comp-ratio", m)) {
        if (vm->ReadMsg(m, "v", "d", mbhlcompratio)) {
            vm->SaveToDB(kvm_mbhlcompratio, static_cast<double>(mbhlcompratio));
            success = true;
        }
    }
    if (!success) {
        vm->LoadFromDB(kvm_mbhlcompratio, mbhlcompratio);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", mbhlcompratio);
}

int VirtualXMCDynamics::property_set_mbhlcompratio(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double mbhlcompratio;
    if (vm->ReadMsg(reply, "d", mbhlcompratio)) {
        if (vm->InRange(vm->mbhlcompratiorange_, mbhlcompratio)) {
            if (vm->SetProperty("mcd-mbhl-comp-ratio", "d", static_cast<double>(mbhlcompratio))) {
                vm->EmitChange("MbhlCompRatio");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhlmoderange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vm->mbhlmoderange_.min,
        "Max", "u", vm->mbhlmoderange_.max);
}

int VirtualXMCDynamics::property_get_mbhlmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    uint32_t mbhlmode_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-mode", m)) {
        if (vm->ReadMsg(m, "v", "u", mbhlmode_uint32)) {
            vm->SaveToDB(kvm_mbhlmode, static_cast<int>(mbhlmode_uint32));
            success = true;
        }
    }
    if (!success) {
        int mbhlmode_int;
        vm->LoadFromDB(kvm_mbhlmode, mbhlmode_int);
        mbhlmode_uint32 = static_cast<uint32_t>(mbhlmode_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", mbhlmode_uint32);
}

int VirtualXMCDynamics::property_set_mbhlmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    uint32_t mbhlmode;
    if (vm->ReadMsg(reply, "u", mbhlmode)) {
        if (vm->InRange(vm->mbhlmoderange_, mbhlmode)) {
            if (vm->SetProperty("mcd-mbhl-mode", "u", mbhlmode)) {
                vm->EmitChange("MbhlMode");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhlboostrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->mbhlboostrange_.min,
        "Max", "d", vm->mbhlboostrange_.max);
}

int VirtualXMCDynamics::property_get_mbhlboost(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double mbhlboost;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-boost", m)) {
        if (vm->ReadMsg(m, "v", "d", mbhlboost)) {
            vm->SaveToDB(kvm_mbhlboost, static_cast<double>(mbhlboost));
            success = true;
        }
    }
    if (!success) {
        vm->LoadFromDB(kvm_mbhlboost, mbhlboost);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", mbhlboost);
}

int VirtualXMCDynamics::property_set_mbhlboost(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double mbhlboost;
    if (vm->ReadMsg(reply, "d", mbhlboost)) {
        if (vm->InRange(vm->mbhlboostrange_, mbhlboost)) {
            if (vm->SetProperty("mcd-mbhl-boost", "d", static_cast<double>(mbhlboost))) {
                vm->EmitChange("MbhlBoost");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhllowcrossrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vm->mbhllowcrossrange_.min,
        "Max", "u", vm->mbhllowcrossrange_.max);
}

int VirtualXMCDynamics::property_get_mbhllowcross(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    uint32_t mbhllowcross_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-lowcross", m)) {
        if (vm->ReadMsg(m, "v", "u", mbhllowcross_uint32)) {
            vm->SaveToDB(kvm_mbhllowcross, static_cast<int>(mbhllowcross_uint32));
            success = true;
        }
    }
    if (!success) {
        int mbhllowcross_int;
        vm->LoadFromDB(kvm_mbhllowcross, mbhllowcross_int);
        mbhllowcross_uint32 = static_cast<uint32_t>(mbhllowcross_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", mbhllowcross_uint32);
}

int VirtualXMCDynamics::property_set_mbhllowcross(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    uint32_t mbhllowcross;
    if (vm->ReadMsg(reply, "u", mbhllowcross)) {
        if (vm->InRange(vm->mbhllowcrossrange_, mbhllowcross)) {
            if (vm->SetProperty("mcd-mbhl-lowcross", "u", mbhllowcross)) {
                vm->EmitChange("MbhlLowCross");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhlmidcrossrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vm->mbhlmidcrossrange_.min,
        "Max", "u", vm->mbhlmidcrossrange_.max);
}

int VirtualXMCDynamics::property_get_mbhlmidcross(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    uint32_t mbhlmidcross_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-midcross", m)) {
        if (vm->ReadMsg(m, "v", "u", mbhlmidcross_uint32)) {
            vm->SaveToDB(kvm_mbhlmidcross, static_cast<int>(mbhlmidcross_uint32));
            success = true;
        }
    }
    if (!success) {
        int mbhlmidcross_int;
        vm->LoadFromDB(kvm_mbhlmidcross, mbhlmidcross_int);
        mbhlmidcross_uint32 = static_cast<uint32_t>(mbhlmidcross_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", mbhlmidcross_uint32);
}

int VirtualXMCDynamics::property_set_mbhlmidcross(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    uint32_t mbhlmidcross;
    if (vm->ReadMsg(reply, "u", mbhlmidcross)) {
        if (vm->InRange(vm->mbhlmidcrossrange_, mbhlmidcross)) {
            if (vm->SetProperty("mcd-mbhl-midcross", "u", mbhlmidcross)) {
                vm->EmitChange("MbhlMidCross");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhllowcompthreshrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->mbhllowcompthreshrange_.min,
        "Max", "d", vm->mbhllowcompthreshrange_.max);
}

int VirtualXMCDynamics::property_get_mbhllowcompthresh(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double mbhllowcompthresh;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-lowcompthresh", m)) {
        if (vm->ReadMsg(m, "v", "d", mbhllowcompthresh)) {
            vm->SaveToDB(kvm_mbhllowcompthresh, static_cast<double>(mbhllowcompthresh));
            success = true;
        }
    }
    if (!success) {
        vm->LoadFromDB(kvm_mbhllowcompthresh, mbhllowcompthresh);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", mbhllowcompthresh);
}

int VirtualXMCDynamics::property_set_mbhllowcompthresh(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double mbhllowcompthresh;
    if (vm->ReadMsg(reply, "d", mbhllowcompthresh)) {
        if (vm->InRange(vm->mbhllowcompthreshrange_, mbhllowcompthresh)) {
            if (vm->SetProperty("mcd-mbhl-lowcompthresh", "d", static_cast<double>(mbhllowcompthresh))) {
                vm->EmitChange("MbhlLowCompThresh");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhlmidcompthreshrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->mbhlmidcompthreshrange_.min,
        "Max", "d", vm->mbhlmidcompthreshrange_.max);
}

int VirtualXMCDynamics::property_get_mbhlmidcompthresh(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double mbhlmidcompthresh;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-midcompthresh", m)) {
        if (vm->ReadMsg(m, "v", "d", mbhlmidcompthresh)) {
            vm->SaveToDB(kvm_mbhlmidcompthresh, static_cast<double>(mbhlmidcompthresh));
            success = true;
        }
    }
    if (!success) {
        vm->LoadFromDB(kvm_mbhlmidcompthresh, mbhlmidcompthresh);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", mbhlmidcompthresh);
}

int VirtualXMCDynamics::property_set_mbhlmidcompthresh(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double mbhlmidcompthresh;
    if (vm->ReadMsg(reply, "d", mbhlmidcompthresh)) {
        if (vm->InRange(vm->mbhlmidcompthreshrange_, mbhlmidcompthresh)) {
            if (vm->SetProperty("mcd-mbhl-midcompthresh", "d", static_cast<double>(mbhlmidcompthresh))) {
                vm->EmitChange("MbhlMidCompThresh");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhlhighcompthreshrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->mbhlhighcompthreshrange_.min,
        "Max", "d", vm->mbhlhighcompthreshrange_.max);
}

int VirtualXMCDynamics::property_get_mbhlhighcompthresh(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double mbhlhighcompthresh;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-highcompthresh", m)) {
        if (vm->ReadMsg(m, "v", "d", mbhlhighcompthresh)) {
            vm->SaveToDB(kvm_mbhlhighcompthresh, static_cast<double>(mbhlhighcompthresh));
            success = true;
        }
    }
    if (!success) {
        vm->LoadFromDB(kvm_mbhlhighcompthresh, mbhlhighcompthresh);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", mbhlhighcompthresh);
}

int VirtualXMCDynamics::property_set_mbhlhighcompthresh(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double mbhlhighcompthresh;
    if (vm->ReadMsg(reply, "d", mbhlhighcompthresh)) {
        if (vm->InRange(vm->mbhlhighcompthreshrange_, mbhlhighcompthresh)) {
            if (vm->SetProperty("mcd-mbhl-highcompthresh", "d", static_cast<double>(mbhlhighcompthresh))) {
                vm->EmitChange("MbhlHighCompThresh");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_mbhlcompmakeupgainrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->mbhlcompmakeupgainrange_.min,
        "Max", "d", vm->mbhlcompmakeupgainrange_.max);
}

int VirtualXMCDynamics::property_get_mbhlcompmakeupgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double mbhlcompmakeupgain;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("mcd-mbhl-compmakeupgain", m)) {
        if (vm->ReadMsg(m, "v", "d", mbhlcompmakeupgain)) {
            vm->SaveToDB(kvm_mbhlcompmakeupgain, static_cast<double>(mbhlcompmakeupgain));
            success = true;
        }
    }
    if (!success) {
        vm->LoadFromDB(kvm_mbhlcompmakeupgain, mbhlcompmakeupgain);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", mbhlcompmakeupgain);
}

int VirtualXMCDynamics::property_set_mbhlcompmakeupgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double mbhlcompmakeupgain;
    if (vm->ReadMsg(reply, "d", mbhlcompmakeupgain)) {
        if (vm->InRange(vm->mbhlcompmakeupgainrange_, mbhlcompmakeupgain)) {
            if (vm->SetProperty("mcd-mbhl-compmakeupgain", "d", static_cast<double>(mbhlcompmakeupgain))) {
                vm->EmitChange("MbhlCompMakeUpGain");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_soundxappfrtmcdynlowcrossrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->soundxappfrtmcdynlowcrossrange_.min,
        "Max", "d", vm->soundxappfrtmcdynlowcrossrange_.max);
}

int VirtualXMCDynamics::property_get_soundxappfrtmcdynlowcross(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double soundxappfrtmcdynlowcross;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("soundx-app-frt-mcdyn-lowcross", m)) {
        if (vm->ReadMsg(m, "v", "d", soundxappfrtmcdynlowcross)) {
            vm->SaveToDB(kvm_soundxappfrtmcdynlowcross, static_cast<double>(soundxappfrtmcdynlowcross));
            success = true;
        }
    }
    if (!success) {
        vm->LoadFromDB(kvm_soundxappfrtmcdynlowcross, soundxappfrtmcdynlowcross);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", soundxappfrtmcdynlowcross);
}

int VirtualXMCDynamics::property_set_soundxappfrtmcdynlowcross(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double soundxappfrtmcdynlowcross;
    if (vm->ReadMsg(reply, "d", soundxappfrtmcdynlowcross)) {
        if (vm->InRange(vm->soundxappfrtmcdynlowcrossrange_, soundxappfrtmcdynlowcross)) {
            if (vm->SetProperty("soundx-app-frt-mcdyn-lowcross", "d", static_cast<double>(soundxappfrtmcdynlowcross))) {
                vm->EmitChange("SoundXAppFrtMcdynLowCross");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXMCDynamics::property_get_soundxappfrtmcdynmidcrossrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->soundxappfrtmcdynmidcrossrange_.min,
        "Max", "d", vm->soundxappfrtmcdynmidcrossrange_.max);
}

int VirtualXMCDynamics::property_get_soundxappfrtmcdynmidcross(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double soundxappfrtmcdynmidcross;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vm->GetProperty("soundx-app-frt-mcdyn-midcross", m)) {
        if (vm->ReadMsg(m, "v", "d", soundxappfrtmcdynmidcross)) {
            vm->SaveToDB(kvm_soundxappfrtmcdynmidcross, static_cast<double>(soundxappfrtmcdynmidcross));
            success = true;
        }
    }
    if (!success) {
        vm->LoadFromDB(kvm_soundxappfrtmcdynmidcross, soundxappfrtmcdynmidcross);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", soundxappfrtmcdynmidcross);
}

int VirtualXMCDynamics::property_set_soundxappfrtmcdynmidcross(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    double soundxappfrtmcdynmidcross;
    if (vm->ReadMsg(reply, "d", soundxappfrtmcdynmidcross)) {
        if (vm->InRange(vm->soundxappfrtmcdynmidcrossrange_, soundxappfrtmcdynmidcross)) {
            if (vm->SetProperty("soundx-app-frt-mcdyn-midcross", "d", static_cast<double>(soundxappfrtmcdynmidcross))) {
                vm->EmitChange("SoundXAppFrtMcdynMidCross");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
