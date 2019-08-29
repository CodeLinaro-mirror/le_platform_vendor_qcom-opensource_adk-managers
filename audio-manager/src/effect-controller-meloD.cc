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

const sd_bus_vtable meloD::melod_dbus_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_PROPERTY("GEQBands", "n",
        meloD::property_get_geqbands, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("GEQCenterFreq", "an",
        meloD::property_get_geqcenterfreq,
        meloD::property_set_geqcenterfreq, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassManagementEnable", "b",
        meloD::property_get_bassmanagementenable,
        meloD::property_set_bassmanagementenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassManagementSubWooferOut", "b",
        meloD::property_get_bassmanagementsubwooferout,
        meloD::property_set_bassmanagementsubwooferout, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassManagementSurroundSpeakerLeft", "s",
        meloD::property_get_bassmanagementsurroundspeakerleft,
        meloD::property_set_bassmanagementsurroundspeakerleft, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassManagementSurroundSpeakerRight", "s",
        meloD::property_get_bassmanagementsurroundspeakerright,
        meloD::property_set_bassmanagementsurroundspeakerright, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassManagementSpkSurrHeightLeft", "b",
        meloD::property_get_bassmanagementspksurrheightleft,
        meloD::property_set_bassmanagementspksurrheightleft, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassManagementSpkSurrHeightRight", "b",
        meloD::property_get_bassmanagementspksurrheightright,
        meloD::property_set_bassmanagementspksurrheightright, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassManagementCornerFreqBass", "n",
        meloD::property_get_bassmanagementcornerfreqbass,
        meloD::property_set_bassmanagementcornerfreqbass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassManagementCornerFreqBassRange", "a{sv}",
        meloD::property_get_bassmanagementcornerfreqbassrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DRCEnable", "b",
        meloD::property_get_drcenable,
        meloD::property_set_drcenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DRCMode", "s",
        meloD::property_get_drcmode,
        meloD::property_set_drcmode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DRCRefLevel", "n",
        meloD::property_get_drcreflevel,
        meloD::property_set_drcreflevel, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("DRCRefLevelRange", "a{sv}",
        meloD::property_get_drcreflevelrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MatrixEnable", "b",
        meloD::property_get_matrixenable,
        meloD::property_set_matrixenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MatrixMode", "s",
        meloD::property_get_matrixmode,
        meloD::property_set_matrixmode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AroundProEnable", "b",
        meloD::property_get_aroundproenable,
        meloD::property_set_aroundproenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AroundProEffect", "s",
        meloD::property_get_aroundproeffect,
        meloD::property_set_aroundproeffect, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AroundProMode", "s",
        meloD::property_get_aroundpromode,
        meloD::property_set_aroundpromode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BtlToneCtrlEnable", "b",
        meloD::property_get_btltonectrlenable,
        meloD::property_set_btltonectrlenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BtlToneCtrlLoudness", "n",
        meloD::property_get_btltonectrlloudness,
        meloD::property_set_btltonectrlloudness, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BtlToneCtrlLoudnessRange", "a{sv}",
        meloD::property_get_btltonectrlloudnessrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BtlToneCtrlBass", "n",
        meloD::property_get_btltonectrlbass,
        meloD::property_set_btltonectrlbass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BtlToneCtrlBassRange", "a{sv}",
        meloD::property_get_btltonectrlbassrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BtlToneCtrlTreble", "n",
        meloD::property_get_btltonectrltreble,
        meloD::property_set_btltonectrltreble, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BtlToneCtrlTrebleRange", "a{sv}",
        meloD::property_get_btltonectrltreblerange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("GEQEnable", "b",
        meloD::property_get_geqenable,
        meloD::property_set_geqenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("GEQCurrentPreset", "s",
        meloD::property_get_geqcurrentpreset,
        meloD::property_set_geqcurrentpreset, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("GEQPresets", "as",
        meloD::property_get_geqpresets, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("GEQBandLevels", "an",
        meloD::property_get_geqbandlevels,
        meloD::property_set_geqbandlevels, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("GEQBandLevelsRange", "a{sv}",
        meloD::property_get_geqbandlevelsrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("XOverFilterEnable", "b",
        meloD::property_get_xoverfilterenable,
        meloD::property_set_xoverfilterenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MultiBandLimiterEnable", "b",
        meloD::property_get_multibandlimiterenable,
        meloD::property_set_multibandlimiterenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VoicePlusEnable", "b",
        meloD::property_get_voiceplusenable,
        meloD::property_set_voiceplusenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VoicePlusEffect", "s",
        meloD::property_get_voicepluseffect,
        meloD::property_set_voicepluseffect, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassPlusEnable", "b",
        meloD::property_get_bassplusenable,
        meloD::property_set_bassplusenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassPlusStrength", "n",
        meloD::property_get_bassplusstrength,
        meloD::property_set_bassplusstrength, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassPlusStrengthRange", "a{sv}",
        meloD::property_get_bassplusstrengthrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassPlusHarmonics", "n",
        meloD::property_get_bassplusharmonics,
        meloD::property_set_bassplusharmonics, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassPlusHarmonicsRange", "a{sv}",
        meloD::property_get_bassplusharmonicsrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("PEQEnable", "b",
        meloD::property_get_peqenable,
        meloD::property_set_peqenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_VTABLE_END};

meloD::meloD(EffectsController *effect_controller)
    : effect_controller_{effect_controller} {
    ADK_LOG_DEBUG("Line %d %s", __LINE__, __func__);
    num_bands_ = 7;
    num_presets_ = 6;
    geqpresetsfreq_ = {{120, 200, 500, 1200, 3000, 7500, 12000},  // "Flat"
        {120, 200, 500, 1200, 3000, 7500, 12000},                 // "Concert"
        {120, 200, 500, 1200, 3000, 7500, 12000},                 // "Speech"
        {120, 200, 500, 1200, 3000, 7500, 12000},                 // "Jazz"
        {120, 200, 500, 1200, 3000, 7500, 12000},                 // "Rock"
        {120, 200, 500, 1200, 3000, 7500, 12000}};                // "Custom"

    geqpresetslevel_ = {{0, 0, 0, 0, 0, 0, 0},  // "Flat"
        {0, 0, 0, 0, 0, 0, 0},                  // "Concert"
        {0, 0, 0, 0, 0, 0, 0},                  // "Speech"
        {0, 0, 0, 0, 0, 0, 0},                  // "Jazz"
        {0, 0, 0, 0, 0, 0, 0},                  // "Rock"
        {0, 0, 0, 0, 0, 0, 0}};                 // "Custom"

    bassmanagementcornerfreqbassrange_.min = 5;
    bassmanagementcornerfreqbassrange_.max = 200;
    drcreflevelrange_.min = -40;
    drcreflevelrange_.max = 0;
    btltonectrlloudnessrange_.min = 0;
    btltonectrlloudnessrange_.max = 18;
    btltonectrlbassrange_.min = -12;
    btltonectrlbassrange_.max = 12;
    btltonectrltreblerange_.min = -12;
    btltonectrltreblerange_.max = 12;
    geqpresets_ = {"Flat", "Concert", "Speech", "Jazz", "Rock", "Custom"};
    geqcenterfreq_ = {120, 200, 500, 1200, 3000, 7500, 12000};  // current center freq
    geqbandlevels_ = {0, 0, 0, 0, 0, 0, 0};                     // current band levels
    geqbandlevelsrange_.min = -12;
    geqbandlevelsrange_.max = 12;
    bassplusstrengthrange_.min = 0;
    bassplusstrengthrange_.max = 100;
    bassplusharmonicsrange_.min = 0;
    bassplusharmonicsrange_.max = 100;
}

template <typename T>
void meloD::SaveToDB(const char key[], T value) {
    if (effect_controller_->GetAudioManger().Save(key, value)) {
        ADK_LOG_INFO("key %s saved to database ", key);
    } else {
        ADK_LOG_ERROR("key %s failed to save to database ", key);
    }
    std::cout << "value " << value << std::endl;
}

template <typename T>
bool meloD::LoadFromDB(const char key[], T &value) {
    if (effect_controller_->GetAudioManger().Load(key, &value)) {
        ADK_LOG_INFO("key %s read from database ", key);
        return true;
    }
    ADK_LOG_ERROR("key %s failed to read from database", key);
    return false;
}

template <typename T>
bool meloD::ReadMsg(sd_bus_message *m, const char sig[], T &value) {
    int r = sd_bus_message_read(m, sig, &value);
    if (r < 0) {
        ADK_LOG_ERROR(
            "meloD :: %s sd_bus_message_read failed error %d - %s\n",
            __func__, r, strerror(-r));
        return false;
    }
    return true;
}

template <typename T>
bool meloD::ReadMsg(sd_bus_message *m, const char UNUSED(sigv[]), const char sig[], T &value) {
    int r = sd_bus_message_read(m, "v", sig, &value);
    if (r < 0) {
        ADK_LOG_ERROR(
            "meloD :: %s sd_bus_message_read failed error %d - %s\n",
            __func__, r, strerror(-r));
        return false;
    }
    return true;
}

bool meloD::InRange(range_int16 range, int16_t value) {
    if (value < range.min || range.max < value) {
        ADK_LOG_ERROR("meloD :: %lu out of range", value);
        ADK_LOG_ERROR("accepted values are in range [%lu, %lu] ", range.min, range.max);
        return false;
    }
    return true;
}

template <typename T>
bool meloD::SetProperty(const char property_name[], const char sig[], T value) {
    ADK_LOG_INFO("meloD :: %s called for %s ", __func__, property_name);
    int r = -1;
    r = sd_bus_call_method(bus_md_, nullptr, BE_MELOD_DBUS_OBJ_PATH,
        BE_MELOD_IF_NAME, "Set", nullptr, nullptr, "ssv",
        BE_MELOD_DBUS_IF_NAME,
        property_name, sig, value);
    if (r < 0) {
        ADK_LOG_ERROR(
            "meloD :: %s sd_bus_set_property failed error %d - %s\n",
            __func__, r, strerror(-r));
        return false;
    }
    return true;
}

bool meloD::GetProperty(const char property_name[], sd_bus_message *m) {
    ADK_LOG_INFO("meloD :: %s called for %s ", __func__, property_name);
    int r = sd_bus_call_method(bus_md_, nullptr, BE_MELOD_DBUS_OBJ_PATH,
        BE_MELOD_IF_NAME, "Get", NULL, &m, "ss",
        BE_MELOD_DBUS_IF_NAME, property_name);
    if (r < 0) {
        ADK_LOG_ERROR(
            "meloD :: %s sd_bus_set_property failed error %d - %s\n",
            __func__, r, strerror(-r));
        return false;
    }
    return true;
}

void meloD::EmitChange(const char property_name[]) {
    if (effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(effect_controller_->GetDbusConn(),
            MELOD_DBUS_OBJ_PATH,
            MELOD_DBUS_IF_NAME, property_name,
            NULL);
    }
}

int meloD::Init() {
    ADK_LOG_DEBUG("Line %d %s", __LINE__, __func__);
    // registering vtable with bus
    int r = 0;
    if (effect_controller_->GetDbusConn()) {
        r = sd_bus_add_object_vtable(effect_controller_->GetDbusConn(), NULL,
            MELOD_DBUS_OBJ_PATH,  // object path
            MELOD_DBUS_IF_NAME,   // interface name
            melod_dbus_vtable, this);

        if (r < 0) {
            ADK_LOG_ERROR("Line %d meloD::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("VTable creation failed\n ");
            return r;
        }
        ADK_LOG_DEBUG("meloD::%s VTable creation success \n", __func__);
        if (effect_controller_->GetDbusConn()) {
            sd_bus_emit_object_added(effect_controller_->GetDbusConn(),
                MELOD_DBUS_OBJ_PATH);
        }
    }
    r = sd_bus_open_user(&bus_md_);
    if (r < 0) {
        fprintf(stderr, "Failed to connect to system bus: %s\n", strerror(-r));
        return r;
    }
    SetPropertiesFromDB();
    return r;
}

int meloD::SetPropertiesFromDB() {
    int value_int;
    int16_t value_int16;
    double value_double;
    std::string value_str;

    if (LoadFromDB(kmd_geqbands, value_int)) {
        num_bands_ = value_int;
        ADK_LOG_INFO("number of bands : %d\n", value_int);
    }

    std::vector<int16_t> value_vec(geqbandlevels_);
    for (int i = 0; i < num_bands_; i++) {
        std::string key = prefix_level + std::to_string(i) + sufix_level;
        if (LoadFromDB(key.c_str(), value_int)) {
            value_vec[i] = static_cast<int16_t>(value_int);
        }
    }
    SetGEQBandLevels(value_vec);

    std::vector<int16_t> value_vec1(geqcenterfreq_);
    for (int i = 0; i < num_bands_; i++) {
        std::string key = prefix_freq + std::to_string(i) + sufix_freq;
        if (LoadFromDB(key.c_str(), value_int)) {
            value_vec1[i] = static_cast<int16_t>(value_int);
        }
    }
    SetGEQCenterFreq(value_vec1);

    if (LoadFromDB(kmd_num_presets, value_int)) {
        num_presets_ = value_int;
        ADK_LOG_INFO("number of presets : %d\n", value_int);
    }

    for (int i = 0; i < num_presets_; i++) {
        std::string key = prefix_presets + std::to_string(i) + sufix_presets;
        if (LoadFromDB(key.c_str(), value_str)) {
            geqpresets_[i] = value_str;
            ADK_LOG_INFO("id = %d, value = %s\n", i, value_str);
        }
    }
    ADK_LOG_INFO("GEQ Center Freq by Presets ");
    for (int i = 0; i < num_presets_; i++) {
        ADK_LOG_INFO("Presets id %d", i);
        for (int j = 0; j < num_bands_; j++) {
            std::string key = prefix_presetsfreq + std::to_string(i) + std::to_string(j) + sufix_presetsfreq;
            if (LoadFromDB(key.c_str(), value_int)) {
                geqpresetsfreq_[i][j] = value_int;
                ADK_LOG_INFO("Center Freq id = %d, vakue = %d\n", j, value_int);
            }
        }
    }
    ADK_LOG_INFO("GEQ Band levels by Presets ");
    for (int i = 0; i < num_presets_; i++) {
        ADK_LOG_INFO("Presets id %d", i);
        for (int j = 0; j < num_bands_; j++) {
            std::string key = prefix_presetslevel + std::to_string(i) + std::to_string(j) + sufix_presetslevel;
            if (LoadFromDB(key.c_str(), value_int)) {
                geqpresets_[i] = value_str;
                ADK_LOG_INFO("Band level id = %d, vakue = %d\n", j, value_int);
            }
            ADK_LOG_INFO("local channel : %s\n", value_str);
        }
    }

    if (LoadFromDB(kmd_bassmanagementenable, value_int)) {
        SetProperty("bassmanagementenable", "b", static_cast<int>(value_int));
    }

    if (LoadFromDB(kmd_bassmanagementsubwooferout, value_int)) {
        SetProperty("bassmanagementsubwooferout", "b", static_cast<int>(value_int));
    }

    if (LoadFromDB(kmd_bassmanagementspksurrheightleft, value_int)) {
        SetProperty("bassmanagementspksurrheightleft", "b", static_cast<int>(value_int));
    }

    if (LoadFromDB(kmd_bassmanagementspksurrheightright, value_int)) {
        SetProperty("bassmanagementspksurrheightright", "b", static_cast<int>(value_int));
    }

    if (LoadFromDB(kmd_bassmanagementcornerfreqbass, value_int)) {
        value_int16 = static_cast<uint32_t>(value_int);
        if (InRange(bassmanagementcornerfreqbassrange_, value_int16)) {
            SetProperty("bassmanagementcornerfreqbass", "n", value_int16);
        }
    }

    if (LoadFromDB(kmd_drcenable, value_int)) {
        SetProperty("drcenable", "b", static_cast<int>(value_int));
    }

    if (LoadFromDB(kmd_drcreflevel, value_int)) {
        value_int16 = static_cast<uint32_t>(value_int);
        if (InRange(drcreflevelrange_, value_int16)) {
            SetProperty("drcreflevel", "n", value_int16);
        }
    }

    if (LoadFromDB(kmd_matrixenable, value_int)) {
        SetProperty("matrixenable", "b", static_cast<int>(value_int));
    }

    if (LoadFromDB(kmd_aroundproenable, value_int)) {
        SetProperty("aroundproenable", "b", static_cast<int>(value_int));
    }

    if (LoadFromDB(kmd_btltonectrlenable, value_int)) {
        SetProperty("btltonectrlenable", "b", static_cast<int>(value_int));
    }

    if (LoadFromDB(kmd_btltonectrlloudness, value_int)) {
        value_int16 = static_cast<uint32_t>(value_int);
        if (InRange(btltonectrlloudnessrange_, value_int16)) {
            SetProperty("btltonectrlloudness", "n", value_int16);
        }
    }

    if (LoadFromDB(kmd_btltonectrlbass, value_int)) {
        value_int16 = static_cast<uint32_t>(value_int);
        if (InRange(btltonectrlbassrange_, value_int16)) {
            SetProperty("btltonectrlbass", "n", value_int16);
        }
    }

    if (LoadFromDB(kmd_btltonectrltreble, value_int)) {
        value_int16 = static_cast<uint32_t>(value_int);
        if (InRange(btltonectrltreblerange_, value_int16)) {
            SetProperty("btltonectrltreble", "n", value_int16);
        }
    }

    if (LoadFromDB(kmd_geqenable, value_int)) {
        SetProperty("geqenable", "b", static_cast<int>(value_int));
    }

    if (LoadFromDB(kmd_xoverfilterenable, value_int)) {
        SetProperty("xoverfilterenable", "b", static_cast<int>(value_int));
    }

    if (LoadFromDB(kmd_multibandlimiterenable, value_int)) {
        SetProperty("multibandlimiterenable", "b", static_cast<int>(value_int));
    }

    if (LoadFromDB(kmd_voiceplusenable, value_int)) {
        SetProperty("voiceplusenable", "b", static_cast<int>(value_int));
    }

    if (LoadFromDB(kmd_bassplusenable, value_int)) {
        SetProperty("bassplusenable", "b", static_cast<int>(value_int));
    }

    if (LoadFromDB(kmd_bassplusstrength, value_int)) {
        value_int16 = static_cast<uint32_t>(value_int);
        if (InRange(bassplusstrengthrange_, value_int16)) {
            SetProperty("bassplusstrength", "n", value_int16);
        }
    }

    if (LoadFromDB(kmd_bassplusharmonics, value_int)) {
        value_int16 = static_cast<uint32_t>(value_int);
        if (InRange(bassplusharmonicsrange_, value_int16)) {
            SetProperty("bassplusharmonics", "n", value_int16);
        }
    }

    if (LoadFromDB(kmd_peqenable, value_int)) {
        SetProperty("peqenable", "b", static_cast<int>(value_int));
    }

    if (effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed_strv(effect_controller_->GetDbusConn(),
            MELOD_DBUS_OBJ_PATH,
            MELOD_DBUS_IF_NAME, NULL);
    }

    return 0;
}

int meloD::GetGEQBands() {
    ADK_LOG_DEBUG("meloD::%s \n", __func__);
    int temp_geqbands;
    if (LoadFromDB(kmd_geqbands, temp_geqbands)) {
        num_bands_ = static_cast<int>(temp_geqbands);
    }
    return 0;
}

int meloD::GetGEQCenterFreq() {
    ADK_LOG_DEBUG("meloD::%s \n", __func__);
    int value_int;
    for (int i = 0; i < num_bands_; i++) {
        std::string key = prefix_freq + std::to_string(i) + sufix_freq;
        if (LoadFromDB(key.c_str(), value_int)) {
            geqbandlevels_[i] = static_cast<int16_t>(value_int);
        }
    }
    return 0;
}

int meloD::SetGEQCenterFreq(std::vector<int16_t> geqcenterfreq) {
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    bool success = true;
    for (int i = 0; i < num_bands_; i++) {
        if (!SetProperty("geqbandlevels", "n", geqcenterfreq[i])) {
            success = false;
        }
    }
    if (success) {
        geqcenterfreq_ = geqcenterfreq;
        for (int i = 0; i < num_bands_; i++) {
            std::string temp = prefix_freq + std::to_string(i) + sufix_freq;
            SaveToDB(temp.c_str(),
                static_cast<int>(geqcenterfreq_[i]));
        }
    }
    return success;
}

int meloD::GetGEQBandLevels() {
    ADK_LOG_DEBUG("meloD::%s \n", __func__);
    int value_int;
    for (int i = 0; i < num_bands_; i++) {
        std::string key = prefix_level + std::to_string(i) + sufix_level;
        if (LoadFromDB(key.c_str(), value_int)) {
            geqbandlevels_[i] = static_cast<int16_t>(value_int);
        }
    }
    return 0;
}

int meloD::SetGEQBandLevels(std::vector<int16_t> geqbandlevels) {
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    bool success = true;
    for (int i = 0; i < num_bands_; i++) {
        if (!SetProperty("geqbandlevels", "n", geqbandlevels[i])) {
            success = false;
        }
    }
    if (success) {
        geqbandlevels_ = geqbandlevels;
        for (int i = 0; i < num_bands_; i++) {
            std::string temp = prefix_level + std::to_string(i) + sufix_level;
            SaveToDB(temp.c_str(),
                static_cast<int>(geqbandlevels_[i]));
        }
    }
    return success;
}

int meloD::property_get_geqbands(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    md->GetGEQBands();
    return sd_bus_message_append(reply, "n", md->num_bands_);
}

int meloD::property_get_bassmanagementenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int bassmanagementenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("bassmanagementenable", m)) {
        if (md->ReadMsg(m, "v", "b", bassmanagementenable)) {
            md->SaveToDB(kmd_bassmanagementenable, bassmanagementenable);
            success = true;
        }
    }
    if (!success) {
        md->LoadFromDB(kmd_bassmanagementenable, bassmanagementenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", bassmanagementenable);
}

int meloD::property_set_bassmanagementenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int bassmanagementenable;
    if (md->ReadMsg(reply, "b", bassmanagementenable)) {
        if (md->SetProperty("bassmanagementenable", "b", bassmanagementenable)) {
            md->EmitChange("BassManagementEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_bassmanagementsubwooferout(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int bassmanagementsubwooferout;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("bassmanagementsubwooferout", m)) {
        if (md->ReadMsg(m, "v", "b", bassmanagementsubwooferout)) {
            md->SaveToDB(kmd_bassmanagementsubwooferout, bassmanagementsubwooferout);
            success = true;
        }
    }
    if (!success) {
        md->LoadFromDB(kmd_bassmanagementsubwooferout, bassmanagementsubwooferout);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", bassmanagementsubwooferout);
}

int meloD::property_set_bassmanagementsubwooferout(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int bassmanagementsubwooferout;
    if (md->ReadMsg(reply, "b", bassmanagementsubwooferout)) {
        if (md->SetProperty("bassmanagementsubwooferout", "b", bassmanagementsubwooferout)) {
            md->EmitChange("BassManagementSubWooferOut");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_bassmanagementsurroundspeakerleft(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    char *bassmanagementsurroundspeakerleft;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("bassmanagementsurroundspeakerleft", m)) {
        if (md->ReadMsg(m, "v", "s", bassmanagementsurroundspeakerleft)) {
            md->SaveToDB(kmd_bassmanagementsurroundspeakerleft, bassmanagementsurroundspeakerleft);
            success = true;
        }
    }
    if (!success) {
        std::string str;
        md->LoadFromDB(kmd_bassmanagementsurroundspeakerleft, str);
        bassmanagementsurroundspeakerleft = const_cast<char *>(str.c_str());
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "s", bassmanagementsurroundspeakerleft);
}

int meloD::property_set_bassmanagementsurroundspeakerleft(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    char *bassmanagementsurroundspeakerleft;
    if (md->ReadMsg(reply, "s", bassmanagementsurroundspeakerleft)) {
        if (md->SetProperty("bassmanagementsurroundspeakerleft", "s", bassmanagementsurroundspeakerleft)) {
            md->EmitChange("BassManagementSurroundSpeakerLeft");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_bassmanagementsurroundspeakerright(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    char *bassmanagementsurroundspeakerright;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("bassmanagementsurroundspeakerright", m)) {
        if (md->ReadMsg(m, "v", "s", bassmanagementsurroundspeakerright)) {
            md->SaveToDB(kmd_bassmanagementsurroundspeakerright, bassmanagementsurroundspeakerright);
            success = true;
        }
    }
    if (!success) {
        std::string str;
        md->LoadFromDB(kmd_bassmanagementsurroundspeakerright, str);
        bassmanagementsurroundspeakerright = const_cast<char *>(str.c_str());
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "s", bassmanagementsurroundspeakerright);
}

int meloD::property_set_bassmanagementsurroundspeakerright(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    char *bassmanagementsurroundspeakerright;
    if (md->ReadMsg(reply, "s", bassmanagementsurroundspeakerright)) {
        if (md->SetProperty("bassmanagementsurroundspeakerright", "s", bassmanagementsurroundspeakerright)) {
            md->EmitChange("BassManagementSurroundSpeakerRight");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_bassmanagementspksurrheightleft(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int bassmanagementspksurrheightleft;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("bassmanagementspksurrheightleft", m)) {
        if (md->ReadMsg(m, "v", "b", bassmanagementspksurrheightleft)) {
            md->SaveToDB(kmd_bassmanagementspksurrheightleft, bassmanagementspksurrheightleft);
            success = true;
        }
    }
    if (!success) {
        md->LoadFromDB(kmd_bassmanagementspksurrheightleft, bassmanagementspksurrheightleft);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", bassmanagementspksurrheightleft);
}

int meloD::property_set_bassmanagementspksurrheightleft(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int bassmanagementspksurrheightleft;
    if (md->ReadMsg(reply, "b", bassmanagementspksurrheightleft)) {
        if (md->SetProperty("bassmanagementspksurrheightleft", "b", bassmanagementspksurrheightleft)) {
            md->EmitChange("BassManagementSpkSurrHeightLeft");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_bassmanagementspksurrheightright(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int bassmanagementspksurrheightright;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("bassmanagementspksurrheightright", m)) {
        if (md->ReadMsg(m, "v", "b", bassmanagementspksurrheightright)) {
            md->SaveToDB(kmd_bassmanagementspksurrheightright, bassmanagementspksurrheightright);
            success = true;
        }
    }
    if (!success) {
        md->LoadFromDB(kmd_bassmanagementspksurrheightright, bassmanagementspksurrheightright);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", bassmanagementspksurrheightright);
}

int meloD::property_set_bassmanagementspksurrheightright(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int bassmanagementspksurrheightright;
    if (md->ReadMsg(reply, "b", bassmanagementspksurrheightright)) {
        if (md->SetProperty("bassmanagementspksurrheightright", "b", bassmanagementspksurrheightright)) {
            md->EmitChange("BassManagementSpkSurrHeightRight");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_bassmanagementcornerfreqbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int16_t bassmanagementcornerfreqbass_int16;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("bassmanagementcornerfreqbass", m)) {
        if (md->ReadMsg(m, "v", "n", bassmanagementcornerfreqbass_int16)) {
            md->SaveToDB(kmd_bassmanagementcornerfreqbass, static_cast<int>(bassmanagementcornerfreqbass_int16));
            success = true;
        }
    }
    if (!success) {
        int bassmanagementcornerfreqbass_int;
        md->LoadFromDB(kmd_bassmanagementcornerfreqbass, bassmanagementcornerfreqbass_int);
        bassmanagementcornerfreqbass_int16 = static_cast<int16_t>(bassmanagementcornerfreqbass_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "n", bassmanagementcornerfreqbass_int16);
}

int meloD::property_set_bassmanagementcornerfreqbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int16_t bassmanagementcornerfreqbass;
    if (md->ReadMsg(reply, "n", bassmanagementcornerfreqbass)) {
        if (md->InRange(md->bassmanagementcornerfreqbassrange_, bassmanagementcornerfreqbass)) {
            if (md->SetProperty("bassmanagementcornerfreqbass", "n", bassmanagementcornerfreqbass)) {
                md->EmitChange("BassManagementCornerFreqBass");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int meloD::property_get_bassmanagementcornerfreqbassrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "min", "n", md->bassmanagementcornerfreqbassrange_.min,
        "max", "n", md->bassmanagementcornerfreqbassrange_.max);
}
int meloD::property_get_drcenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int drcenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("drcenable", m)) {
        if (md->ReadMsg(m, "v", "b", drcenable)) {
            md->SaveToDB(kmd_drcenable, drcenable);
            success = true;
        }
    }
    if (!success) {
        md->LoadFromDB(kmd_drcenable, drcenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", drcenable);
}

int meloD::property_set_drcenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int drcenable;
    if (md->ReadMsg(reply, "b", drcenable)) {
        if (md->SetProperty("drcenable", "b", drcenable)) {
            md->EmitChange("DRCEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_drcmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    char *drcmode;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("drcmode", m)) {
        if (md->ReadMsg(m, "v", "s", drcmode)) {
            md->SaveToDB(kmd_drcmode, drcmode);
            success = true;
        }
    }
    if (!success) {
        std::string str;
        md->LoadFromDB(kmd_drcmode, str);
        drcmode = const_cast<char *>(str.c_str());
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "s", drcmode);
}

int meloD::property_set_drcmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    char *drcmode;
    if (md->ReadMsg(reply, "s", drcmode)) {
        if (md->SetProperty("drcmode", "s", drcmode)) {
            md->EmitChange("DRCMode");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_drcreflevel(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int16_t drcreflevel_int16;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("drcreflevel", m)) {
        if (md->ReadMsg(m, "v", "n", drcreflevel_int16)) {
            md->SaveToDB(kmd_drcreflevel, static_cast<int>(drcreflevel_int16));
            success = true;
        }
    }
    if (!success) {
        int drcreflevel_int;
        md->LoadFromDB(kmd_drcreflevel, drcreflevel_int);
        drcreflevel_int16 = static_cast<int16_t>(drcreflevel_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "n", drcreflevel_int16);
}

int meloD::property_set_drcreflevel(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int16_t drcreflevel;
    if (md->ReadMsg(reply, "n", drcreflevel)) {
        if (md->InRange(md->drcreflevelrange_, drcreflevel)) {
            if (md->SetProperty("drcreflevel", "n", drcreflevel)) {
                md->EmitChange("DRCRefLevel");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int meloD::property_get_drcreflevelrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "min", "n", md->drcreflevelrange_.min,
        "max", "n", md->drcreflevelrange_.max);
}
int meloD::property_get_matrixenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int matrixenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("matrixenable", m)) {
        if (md->ReadMsg(m, "v", "b", matrixenable)) {
            md->SaveToDB(kmd_matrixenable, matrixenable);
            success = true;
        }
    }
    if (!success) {
        md->LoadFromDB(kmd_matrixenable, matrixenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", matrixenable);
}

int meloD::property_set_matrixenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int matrixenable;
    if (md->ReadMsg(reply, "b", matrixenable)) {
        if (md->SetProperty("matrixenable", "b", matrixenable)) {
            md->EmitChange("MatrixEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_matrixmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    char *matrixmode;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("matrixmode", m)) {
        if (md->ReadMsg(m, "v", "s", matrixmode)) {
            md->SaveToDB(kmd_matrixmode, matrixmode);
            success = true;
        }
    }
    if (!success) {
        std::string str;
        md->LoadFromDB(kmd_matrixmode, str);
        matrixmode = const_cast<char *>(str.c_str());
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "s", matrixmode);
}

int meloD::property_set_matrixmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    char *matrixmode;
    if (md->ReadMsg(reply, "s", matrixmode)) {
        if (md->SetProperty("matrixmode", "s", matrixmode)) {
            md->EmitChange("MatrixMode");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_aroundproenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int aroundproenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("aroundproenable", m)) {
        if (md->ReadMsg(m, "v", "b", aroundproenable)) {
            md->SaveToDB(kmd_aroundproenable, aroundproenable);
            success = true;
        }
    }
    if (!success) {
        md->LoadFromDB(kmd_aroundproenable, aroundproenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", aroundproenable);
}

int meloD::property_set_aroundproenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int aroundproenable;
    if (md->ReadMsg(reply, "b", aroundproenable)) {
        if (md->SetProperty("aroundproenable", "b", aroundproenable)) {
            md->EmitChange("AroundProEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_aroundproeffect(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    char *aroundproeffect;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("aroundproeffect", m)) {
        if (md->ReadMsg(m, "v", "s", aroundproeffect)) {
            md->SaveToDB(kmd_aroundproeffect, aroundproeffect);
            success = true;
        }
    }
    if (!success) {
        std::string str;
        md->LoadFromDB(kmd_aroundproeffect, str);
        aroundproeffect = const_cast<char *>(str.c_str());
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "s", aroundproeffect);
}

int meloD::property_set_aroundproeffect(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    char *aroundproeffect;
    if (md->ReadMsg(reply, "s", aroundproeffect)) {
        if (md->SetProperty("aroundproeffect", "s", aroundproeffect)) {
            md->EmitChange("AroundProEffect");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_aroundpromode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    char *aroundpromode;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("aroundpromode", m)) {
        if (md->ReadMsg(m, "v", "s", aroundpromode)) {
            md->SaveToDB(kmd_aroundpromode, aroundpromode);
            success = true;
        }
    }
    if (!success) {
        std::string str;
        md->LoadFromDB(kmd_aroundpromode, str);
        aroundpromode = const_cast<char *>(str.c_str());
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "s", aroundpromode);
}

int meloD::property_set_aroundpromode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    char *aroundpromode;
    if (md->ReadMsg(reply, "s", aroundpromode)) {
        if (md->SetProperty("aroundpromode", "s", aroundpromode)) {
            md->EmitChange("AroundProMode");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_btltonectrlenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int btltonectrlenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("btltonectrlenable", m)) {
        if (md->ReadMsg(m, "v", "b", btltonectrlenable)) {
            md->SaveToDB(kmd_btltonectrlenable, btltonectrlenable);
            success = true;
        }
    }
    if (!success) {
        md->LoadFromDB(kmd_btltonectrlenable, btltonectrlenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", btltonectrlenable);
}

int meloD::property_set_btltonectrlenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int btltonectrlenable;
    if (md->ReadMsg(reply, "b", btltonectrlenable)) {
        if (md->SetProperty("btltonectrlenable", "b", btltonectrlenable)) {
            md->EmitChange("BtlToneCtrlEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_btltonectrlloudness(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int16_t btltonectrlloudness_int16;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("btltonectrlloudness", m)) {
        if (md->ReadMsg(m, "v", "n", btltonectrlloudness_int16)) {
            md->SaveToDB(kmd_btltonectrlloudness, static_cast<int>(btltonectrlloudness_int16));
            success = true;
        }
    }
    if (!success) {
        int btltonectrlloudness_int;
        md->LoadFromDB(kmd_btltonectrlloudness, btltonectrlloudness_int);
        btltonectrlloudness_int16 = static_cast<int16_t>(btltonectrlloudness_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "n", btltonectrlloudness_int16);
}

int meloD::property_set_btltonectrlloudness(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int16_t btltonectrlloudness;
    if (md->ReadMsg(reply, "n", btltonectrlloudness)) {
        if (md->InRange(md->btltonectrlloudnessrange_, btltonectrlloudness)) {
            if (md->SetProperty("btltonectrlloudness", "n", btltonectrlloudness)) {
                md->EmitChange("BtlToneCtrlLoudness");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int meloD::property_get_btltonectrlloudnessrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "min", "n", md->btltonectrlloudnessrange_.min,
        "max", "n", md->btltonectrlloudnessrange_.max);
}
int meloD::property_get_btltonectrlbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int16_t btltonectrlbass_int16;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("btltonectrlbass", m)) {
        if (md->ReadMsg(m, "v", "n", btltonectrlbass_int16)) {
            md->SaveToDB(kmd_btltonectrlbass, static_cast<int>(btltonectrlbass_int16));
            success = true;
        }
    }
    if (!success) {
        int btltonectrlbass_int;
        md->LoadFromDB(kmd_btltonectrlbass, btltonectrlbass_int);
        btltonectrlbass_int16 = static_cast<int16_t>(btltonectrlbass_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "n", btltonectrlbass_int16);
}

int meloD::property_set_btltonectrlbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int16_t btltonectrlbass;
    if (md->ReadMsg(reply, "n", btltonectrlbass)) {
        if (md->InRange(md->btltonectrlbassrange_, btltonectrlbass)) {
            if (md->SetProperty("btltonectrlbass", "n", btltonectrlbass)) {
                md->EmitChange("BtlToneCtrlBass");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int meloD::property_get_btltonectrlbassrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "min", "n", md->btltonectrlbassrange_.min,
        "max", "n", md->btltonectrlbassrange_.max);
}
int meloD::property_get_btltonectrltreble(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int16_t btltonectrltreble_int16;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("btltonectrltreble", m)) {
        if (md->ReadMsg(m, "v", "n", btltonectrltreble_int16)) {
            md->SaveToDB(kmd_btltonectrltreble, static_cast<int>(btltonectrltreble_int16));
            success = true;
        }
    }
    if (!success) {
        int btltonectrltreble_int;
        md->LoadFromDB(kmd_btltonectrltreble, btltonectrltreble_int);
        btltonectrltreble_int16 = static_cast<int16_t>(btltonectrltreble_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "n", btltonectrltreble_int16);
}

int meloD::property_set_btltonectrltreble(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int16_t btltonectrltreble;
    if (md->ReadMsg(reply, "n", btltonectrltreble)) {
        if (md->InRange(md->btltonectrltreblerange_, btltonectrltreble)) {
            if (md->SetProperty("btltonectrltreble", "n", btltonectrltreble)) {
                md->EmitChange("BtlToneCtrlTreble");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int meloD::property_get_btltonectrltreblerange(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "min", "n", md->btltonectrltreblerange_.min,
        "max", "n", md->btltonectrltreblerange_.max);
}
int meloD::property_get_geqenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int geqenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("geqenable", m)) {
        if (md->ReadMsg(m, "v", "b", geqenable)) {
            md->SaveToDB(kmd_geqenable, geqenable);
            success = true;
        }
    }
    if (!success) {
        md->LoadFromDB(kmd_geqenable, geqenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", geqenable);
}

int meloD::property_set_geqenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int geqenable;
    if (md->ReadMsg(reply, "b", geqenable)) {
        if (md->SetProperty("geqenable", "b", geqenable)) {
            md->EmitChange("GEQEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_geqcurrentpreset(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);

    std::string str;
    md->LoadFromDB(kmd_geqcurrentpreset, str);
    return sd_bus_message_append(reply, "s", str.c_str());
}

int meloD::property_set_geqcurrentpreset(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    char *geqcurrentpreset;
    int index = 0;
    if (md->ReadMsg(reply, "s", geqcurrentpreset)) {
        for (int i = 0; i < md->geqpresets_.size(); i++) {
            if (strcmp(geqcurrentpreset, (md->geqpresets_[i]).c_str())) {
                index = i;
                break;
            }
        }
        if (md->SetGEQCenterFreq(md->geqpresetsfreq_[index])) {
            if (md->SetGEQBandLevels(md->geqpresetslevel_[index])) {
                std::string str(geqcurrentpreset);
                md->SaveToDB(kmd_geqcurrentpreset, str);
                md->EmitChange("GEQCurrentPreset");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_geqpresets(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);

    int r = sd_bus_message_open_container(reply, 'a', "s");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d meloD::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Open Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    for (auto it = md->geqpresets_.begin(); it != md->geqpresets_.end(); ++it) {
        r = sd_bus_message_append(reply, "s", (*it).c_str());
        if (r < 0) {
            sd_bus_message_close_container(reply);
            ADK_LOG_ERROR("Line %d meloD::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
                strerror(-r));
            return r;
        }
    }
    r = sd_bus_message_close_container(reply);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d meloD::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    return r;
}
int meloD::property_get_geqcenterfreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    md->GetGEQCenterFreq();

    int r = sd_bus_message_open_container(reply, 'a', "n");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d meloD::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Open Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    for (auto it = md->geqcenterfreq_.begin(); it != md->geqcenterfreq_.end(); ++it) {
        r = sd_bus_message_append(reply, "n", *it);
        if (r < 0) {
            sd_bus_message_close_container(reply);
            ADK_LOG_ERROR("Line %d meloD::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
                strerror(-r));
            return r;
        }
    }
    r = sd_bus_message_close_container(reply);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d meloD::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    return r;
}
int meloD::property_set_geqcenterfreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int r = 0;
    std::vector<int16_t> geqcenterfreq;
    int16_t temp;
    r = sd_bus_message_enter_container(reply, 'a', "n");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d meloD::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Open Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    while (md->ReadMsg(reply, "n", temp)) {
        geqcenterfreq.push_back(temp);
    }
    md->SetGEQCenterFreq(geqcenterfreq);
    md->EmitChange("GEQCenterFreq");
    return sd_bus_reply_method_return(reply, NULL);
}

int meloD::property_get_geqbandlevels(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    md->GetGEQBandLevels();

    int r = sd_bus_message_open_container(reply, 'a', "n");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d meloD::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Open Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    for (auto it = md->geqbandlevels_.begin(); it != md->geqbandlevels_.end(); ++it) {
        r = sd_bus_message_append(reply, "n", *it);
        if (r < 0) {
            sd_bus_message_close_container(reply);
            ADK_LOG_ERROR("Line %d meloD::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
                strerror(-r));
            return r;
        }
    }
    r = sd_bus_message_close_container(reply);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d meloD::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    return r;
}

int meloD::property_set_geqbandlevels(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int r = 0;
    std::vector<int16_t> geqbandlevels;
    int16_t temp;
    r = sd_bus_message_enter_container(reply, 'a', "n");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d meloD::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Open Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    while (md->ReadMsg(reply, "n", temp)) {
        geqbandlevels.push_back(temp);
    }
    md->SetGEQBandLevels(geqbandlevels);
    md->EmitChange("GEQBandLevels");
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_geqbandlevelsrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "min", "n", md->geqbandlevelsrange_.min,
        "max", "n", md->geqbandlevelsrange_.max);
}
int meloD::property_get_xoverfilterenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int xoverfilterenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("xoverfilterenable", m)) {
        if (md->ReadMsg(m, "v", "b", xoverfilterenable)) {
            md->SaveToDB(kmd_xoverfilterenable, xoverfilterenable);
            success = true;
        }
    }
    if (!success) {
        md->LoadFromDB(kmd_xoverfilterenable, xoverfilterenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", xoverfilterenable);
}

int meloD::property_set_xoverfilterenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int xoverfilterenable;
    if (md->ReadMsg(reply, "b", xoverfilterenable)) {
        if (md->SetProperty("xoverfilterenable", "b", xoverfilterenable)) {
            md->EmitChange("XOverFilterEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_multibandlimiterenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int multibandlimiterenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("multibandlimiterenable", m)) {
        if (md->ReadMsg(m, "v", "b", multibandlimiterenable)) {
            md->SaveToDB(kmd_multibandlimiterenable, multibandlimiterenable);
            success = true;
        }
    }
    if (!success) {
        md->LoadFromDB(kmd_multibandlimiterenable, multibandlimiterenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", multibandlimiterenable);
}

int meloD::property_set_multibandlimiterenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int multibandlimiterenable;
    if (md->ReadMsg(reply, "b", multibandlimiterenable)) {
        if (md->SetProperty("multibandlimiterenable", "b", multibandlimiterenable)) {
            md->EmitChange("MultiBandLimiterEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_voiceplusenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int voiceplusenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("voiceplusenable", m)) {
        if (md->ReadMsg(m, "v", "b", voiceplusenable)) {
            md->SaveToDB(kmd_voiceplusenable, voiceplusenable);
            success = true;
        }
    }
    if (!success) {
        md->LoadFromDB(kmd_voiceplusenable, voiceplusenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", voiceplusenable);
}

int meloD::property_set_voiceplusenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int voiceplusenable;
    if (md->ReadMsg(reply, "b", voiceplusenable)) {
        if (md->SetProperty("voiceplusenable", "b", voiceplusenable)) {
            md->EmitChange("VoicePlusEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_voicepluseffect(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    char *voicepluseffect;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("voicepluseffect", m)) {
        if (md->ReadMsg(m, "v", "s", voicepluseffect)) {
            md->SaveToDB(kmd_voicepluseffect, voicepluseffect);
            success = true;
        }
    }
    if (!success) {
        std::string str;
        md->LoadFromDB(kmd_voicepluseffect, str);
        voicepluseffect = const_cast<char *>(str.c_str());
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "s", voicepluseffect);
}

int meloD::property_set_voicepluseffect(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    char *voicepluseffect;
    if (md->ReadMsg(reply, "s", voicepluseffect)) {
        if (md->SetProperty("voicepluseffect", "s", voicepluseffect)) {
            md->EmitChange("VoicePlusEffect");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_bassplusenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int bassplusenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("bassplusenable", m)) {
        if (md->ReadMsg(m, "v", "b", bassplusenable)) {
            md->SaveToDB(kmd_bassplusenable, bassplusenable);
            success = true;
        }
    }
    if (!success) {
        md->LoadFromDB(kmd_bassplusenable, bassplusenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", bassplusenable);
}

int meloD::property_set_bassplusenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int bassplusenable;
    if (md->ReadMsg(reply, "b", bassplusenable)) {
        if (md->SetProperty("bassplusenable", "b", bassplusenable)) {
            md->EmitChange("BassPlusEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int meloD::property_get_bassplusstrength(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int16_t bassplusstrength_int16;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("bassplusstrength", m)) {
        if (md->ReadMsg(m, "v", "n", bassplusstrength_int16)) {
            md->SaveToDB(kmd_bassplusstrength, static_cast<int>(bassplusstrength_int16));
            success = true;
        }
    }
    if (!success) {
        int bassplusstrength_int;
        md->LoadFromDB(kmd_bassplusstrength, bassplusstrength_int);
        bassplusstrength_int16 = static_cast<int16_t>(bassplusstrength_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "n", bassplusstrength_int16);
}

int meloD::property_set_bassplusstrength(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int16_t bassplusstrength;
    if (md->ReadMsg(reply, "n", bassplusstrength)) {
        if (md->InRange(md->bassplusstrengthrange_, bassplusstrength)) {
            if (md->SetProperty("bassplusstrength", "n", bassplusstrength)) {
                md->EmitChange("BassPlusStrength");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int meloD::property_get_bassplusstrengthrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "min", "n", md->bassplusstrengthrange_.min,
        "max", "n", md->bassplusstrengthrange_.max);
}
int meloD::property_get_bassplusharmonics(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int16_t bassplusharmonics_int16;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("bassplusharmonics", m)) {
        if (md->ReadMsg(m, "v", "n", bassplusharmonics_int16)) {
            md->SaveToDB(kmd_bassplusharmonics, static_cast<int>(bassplusharmonics_int16));
            success = true;
        }
    }
    if (!success) {
        int bassplusharmonics_int;
        md->LoadFromDB(kmd_bassplusharmonics, bassplusharmonics_int);
        bassplusharmonics_int16 = static_cast<int16_t>(bassplusharmonics_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "n", bassplusharmonics_int16);
}

int meloD::property_set_bassplusharmonics(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int16_t bassplusharmonics;
    if (md->ReadMsg(reply, "n", bassplusharmonics)) {
        if (md->InRange(md->bassplusharmonicsrange_, bassplusharmonics)) {
            if (md->SetProperty("bassplusharmonics", "n", bassplusharmonics)) {
                md->EmitChange("BassPlusHarmonics");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int meloD::property_get_bassplusharmonicsrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "min", "n", md->bassplusharmonicsrange_.min,
        "max", "n", md->bassplusharmonicsrange_.max);
}
int meloD::property_get_peqenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int peqenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (md->GetProperty("peqenable", m)) {
        if (md->ReadMsg(m, "v", "b", peqenable)) {
            md->SaveToDB(kmd_peqenable, peqenable);
            success = true;
        }
    }
    if (!success) {
        md->LoadFromDB(kmd_peqenable, peqenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", peqenable);
}

int meloD::property_set_peqenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    meloD *md = static_cast<meloD *>(userdata);
    ADK_LOG_DEBUG("meloD::%s\n", __func__);
    int peqenable;
    if (md->ReadMsg(reply, "b", peqenable)) {
        if (md->SetProperty("peqenable", "b", peqenable)) {
            md->EmitChange("PEQEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
