/*
 * Copyright (c) 2019-2021, The Linux Foundation. All rights reserved.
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

#include "adk/log.h"
#include "effect-controller.h"

const sd_bus_vtable MeloD::melod_dbus_vtable_[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_PROPERTY("GEQBands", "n",
        MeloD::PropertyGetGEQBands, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("GEQCenterFreq", "an",
        MeloD::PropertyGetGEQCenterFreq,
        MeloD::PropertySetGEQCenterFreq, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassManagementEnable", "b",
        MeloD::PropertyGetBassManagementEnable,
        MeloD::PropertySetBassManagementEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassManagementSubWooferOut", "b",
        MeloD::PropertyGetBassManagementSubWooferOut,
        MeloD::PropertySetBassManagementSubWooferOut, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassManagementSurroundSpeakerLeft", "s",
        MeloD::PropertyGetBassManagementSurroundSpeakerLeft,
        MeloD::PropertySetBassManagementSurroundSpeakerLeft, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassManagementSurroundSpeakerRight", "s",
        MeloD::PropertyGetBassManagementSurroundSpeakerRight,
        MeloD::PropertySetBassManagementSurroundSpeakerRight, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassManagementSpkSurrHeightLeft", "b",
        MeloD::PropertyGetBassManagementSpkSurrHeightLeft,
        MeloD::PropertySetBassManagementSpkSurrHeightLeft, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassManagementSpkSurrHeightRight", "b",
        MeloD::PropertyGetBassManagementSpkSurrHeightRight,
        MeloD::PropertySetBassManagementSpkSurrHeightRight, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassManagementCornerFreqBassStage1", "n",
        MeloD::PropertyGetBassManagementCornerFreqBassStage1,
        MeloD::PropertySetBassManagementCornerFreqBassStage1, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassManagementCornerFreqBassStage1Range", "a{sv}",
        MeloD::PropertyGetBassManagementCornerFreqBassStage1Range, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BassManagementCornerFreqBassStage2", "n",
        MeloD::PropertyGetBassManagementCornerFreqBassStage2,
        MeloD::PropertySetBassManagementCornerFreqBassStage2, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassManagementCornerFreqBassStage2Range", "a{sv}",
        MeloD::PropertyGetBassManagementCornerFreqBassStage2Range, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BassManagementLFEGain", "i",
        MeloD::PropertyGetBassManagementLFEGain,
        MeloD::PropertySetBassManagementLFEGain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassManagementLFEGainRange", "a{sv}",
        MeloD::PropertyGetBassManagementLFEGainRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BassManagementSUBGain", "i",
        MeloD::PropertyGetBassManagementSUBGain,
        MeloD::PropertySetBassManagementSUBGain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassManagementSUBGainRange", "a{sv}",
        MeloD::PropertyGetBassManagementSUBGainRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BassManagementInputGain", "i",
        MeloD::PropertyGetBassManagementInputGain,
        MeloD::PropertySetBassManagementInputGain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassManagementInputGainRange", "a{sv}",
        MeloD::PropertyGetBassManagementInputGainRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BassManagementOutputGain", "i",
        MeloD::PropertyGetBassManagementOutputGain,
        MeloD::PropertySetBassManagementOutputGain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassManagementOutputGainRange", "a{sv}",
        MeloD::PropertyGetBassManagementOutputGainRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("DRCEnable", "b",
        MeloD::PropertyGetDRCEnable,
        MeloD::PropertySetDRCEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DRCMode", "s",
        MeloD::PropertyGetDRCMode,
        MeloD::PropertySetDRCMode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DRCRefLevel", "n",
        MeloD::PropertyGetDRCRefLevel,
        MeloD::PropertySetDRCRefLevel, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("DRCRefLevelRange", "a{sv}",
        MeloD::PropertyGetDRCRefLevelRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("MatrixEnable", "b",
        MeloD::PropertyGetMatrixEnable,
        MeloD::PropertySetMatrixEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MatrixMode", "s",
        MeloD::PropertyGetMatrixMode,
        MeloD::PropertySetMatrixMode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AroundProEnable", "b",
        MeloD::PropertyGetAroundProEnable,
        MeloD::PropertySetAroundProEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AroundProEffect", "q",
        MeloD::PropertyGetAroundProEffect,
        MeloD::PropertySetAroundProEffect, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AroundProMode", "s",
        MeloD::PropertyGetAroundProMode,
        MeloD::PropertySetAroundProMode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BtlToneCtrlEnable", "b",
        MeloD::PropertyGetBtlToneCtrlEnable,
        MeloD::PropertySetBtlToneCtrlEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BtlToneCtrlLoudness", "n",
        MeloD::PropertyGetBtlToneCtrlLoudness,
        MeloD::PropertySetBtlToneCtrlLoudness, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BtlToneCtrlLoudnessRange", "a{sv}",
        MeloD::PropertyGetBtlToneCtrlLoudnessRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BtlToneCtrlBass", "n",
        MeloD::PropertyGetBtlToneCtrlBass,
        MeloD::PropertySetBtlToneCtrlBass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BtlToneCtrlBassRange", "a{sv}",
        MeloD::PropertyGetBtlToneCtrlBassRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BtlToneCtrlTreble", "n",
        MeloD::PropertyGetBtlToneCtrlTreble,
        MeloD::PropertySetBtlToneCtrlTreble, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BtlToneCtrlTrebleRange", "a{sv}",
        MeloD::PropertyGetBtlToneCtrlTrebleRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("GEQEnable", "b",
        MeloD::PropertyGetGEQEnable,
        MeloD::PropertySetGEQEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("GEQCurrentPreset", "s",
        MeloD::PropertyGetGEQCurrentPreset,
        MeloD::PropertySetGEQCurrentPreset, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("GEQPresets", "as",
        MeloD::PropertyGetGEQPresets, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("GEQBandLevels", "an",
        MeloD::PropertyGetGEQBandLevels,
        MeloD::PropertySetGEQBandLevels, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("GEQBandLevelsRange", "a{sv}",
        MeloD::PropertyGetGEQBandLevelsRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("XOverFilterEnable", "b",
        MeloD::PropertyGetXOverFilterEnable,
        MeloD::PropertySetXOverFilterEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MultiBandLimiterEnable", "b",
        MeloD::PropertyGetMultiBandLimiterEnable,
        MeloD::PropertySetMultiBandLimiterEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VoicePlusEnable", "b",
        MeloD::PropertyGetVoicePlusEnable,
        MeloD::PropertySetVoicePlusEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VoicePlusEffectStrength", "q",
        MeloD::PropertyGetVoicePlusEffectStrength,
        MeloD::PropertySetVoicePlusEffectStrength, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("VoicePlusEffectStrengthRange", "a{sv}",
        MeloD::PropertyGetVoicePlusEffectStrengthRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("VoicePlusEffect", "s",
        MeloD::PropertyGetVoicePlusEffect,
        MeloD::PropertySetVoicePlusEffect, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassPlusEnable", "b",
        MeloD::PropertyGetBassPlusEnable,
        MeloD::PropertySetBassPlusEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassPlusBassContent", "q",
        MeloD::PropertyGetBassPlusBassContent,
        MeloD::PropertySetBassPlusBassContent, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassPlusBassContentRange", "a{sv}",
        MeloD::PropertyGetBassPlusBassContentRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BassPlusHarmonicsContent", "q",
        MeloD::PropertyGetBassPlusHarmonicsContent,
        MeloD::PropertySetBassPlusHarmonicsContent, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassPlusHarmonicsContentRange", "a{sv}",
        MeloD::PropertyGetBassPlusHarmonicsContentRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BassPlusStrength", "n",
        MeloD::PropertyGetBassPlusStrength,
        MeloD::PropertySetBassPlusStrength, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassPlusStrengthRange", "a{sv}",
        MeloD::PropertyGetBassPlusStrengthRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BassPlusHarmonics", "n",
        MeloD::PropertyGetBassPlusHarmonics,
        MeloD::PropertySetBassPlusHarmonics, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassPlusHarmonicsRange", "a{sv}",
        MeloD::PropertyGetBassPlusHarmonicsRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("PEQEnable", "b",
        MeloD::PropertyGetPEQEnable,
        MeloD::PropertySetPEQEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_VTABLE_END};

MeloD::MeloD(EffectsController *effect_controller)
    : effect_controller_{effect_controller} {
    ADK_LOG_DEBUG("Line %d %s", __LINE__, __func__);
    num_presets_ = 6;
    geq_presets_ = {"Flat", "Concert", "Speech", "Jazz", "Rock", "Custom"};

    // Set default values for all dbus properties
    bass_management_enable_ = 0;
    bass_management_sub_woofer_out_ = 0;
    bass_management_surround_speaker_left_ = "";
    bass_management_surround_speaker_right_ = "";
    bass_management_spk_surr_height_left_ = 0;
    bass_management_spk_surr_height_right_ = 0;
    bass_management_corner_freq_bass_stage1_ = 100;
    bass_management_corner_freq_bass_stage1_range_.min = 50;
    bass_management_corner_freq_bass_stage1_range_.max = 300;
    bass_management_corner_freq_bass_stage2_ = 250;
    bass_management_corner_freq_bass_stage2_range_.min = 100;
    bass_management_corner_freq_bass_stage2_range_.max = 500;
    bass_management_lfe_gain_ = 424433723; //0x194c583b
    bass_management_lfe_gain_range_.min = 0; //0x0
    bass_management_lfe_gain_range_.max = 2147483647; //0x7fffffff
    bass_management_sub_gain_ = 134217728; //0x8000000
    bass_management_sub_gain_range_.min = 0; //0x0
    bass_management_sub_gain_range_.max = 2147483647; //0x7fffffff
    bass_management_input_gain_ = 8388608; //0x800000
    bass_management_input_gain_range_.min = 0; //0x0
    bass_management_input_gain_range_.max = 2147483647; //0x7fffffff
    bass_management_output_gain_ = 8388608; //0x800000
    bass_management_output_gain_range_.min = 0; //0x0
    bass_management_output_gain_range_.max = 2147483647; //0x7fffffff
    drcenable_ = 1;
    drcmode_ = "";
    drcref_level_ = -18;
    drcref_level_range_.min = -64;
    drcref_level_range_.max = 0;
    matrix_enable_ = 1;
    matrix_mode_ = "";
    around_pro_enable_ = 1;
    around_pro_effect_ = 0;
    around_pro_effect_range_.min = 0;
    around_pro_effect_range_.max = 100;
    around_pro_mode_ = "";
    btl_tone_ctrl_enable_ = 0;
    btl_tone_ctrl_loudness_ = 0;
    btl_tone_ctrl_loudness_range_.min = 0;
    btl_tone_ctrl_loudness_range_.max = 10;
    btl_tone_ctrl_bass_ = 0;
    btl_tone_ctrl_bass_range_.min = 0;
    btl_tone_ctrl_bass_range_.max = 10;
    btl_tone_ctrl_treble_ = 0;
    btl_tone_ctrl_treble_range_.min = 0;
    btl_tone_ctrl_treble_range_.max = 10;
    //melod copp modules
    xover_filter_enable_ = false;
    multi_band_limiter_enable_ = false;
    voice_plus_enable_ = false;
    voice_plus_effect_strength_ = 48;
    voice_plus_effect_strength_range_.min = 0;
    voice_plus_effect_strength_range_.max = 48;
    voice_plus_effect_ = "";
    bass_plus_enable_ = false;
    bass_plus_bass_content_ = 0;
    bass_plus_bass_content_range_.min = 0;
    bass_plus_bass_content_range_.max = 65535;
    bass_plus_harmonics_content_ = 0;
    bass_plus_harmonics_content_range_.min = 0;
    bass_plus_harmonics_content_range_.max = 65535;
    bass_plus_strength_ = 0;
    bass_plus_strength_range_.min = 0;
    bass_plus_strength_range_.max = 10;
    bass_plus_harmonics_ = 0;
    bass_plus_harmonics_range_.min = 0;
    bass_plus_harmonics_range_.max = 10;
    peqenable_ = 0;
}

void MeloD::EmitChange(const char property_name[], int &r) {
    if (effect_controller_->GetDbusConn()) {
        r = sd_bus_emit_properties_changed(effect_controller_->GetDbusConn(),
            kMeloDDbusObjPath,
            kMeloDDbusIfName, property_name,
            NULL);
        if (r < 0) {
            ADK_LOG_ERROR("MeloD::%s, Failed to emit for property %s, error %d - %s",
                __func__, property_name, r, strerror(-r));
        }
    }
}

void MeloD::Deinit() {
    if (meloD_xover_) {
        meloD_xover_->Deinit();
        meloD_xover_ = nullptr;
    }

    if (meloD_multibandlimiter_) {
        meloD_multibandlimiter_->Deinit();
        meloD_multibandlimiter_ = nullptr;
    }

    if (meloD_voiceplus_) {
        meloD_voiceplus_->Deinit();
        meloD_voiceplus_ = nullptr;
    }

    if (meloD_bassplus_) {
        meloD_bassplus_->Deinit();
        meloD_bassplus_ = nullptr;
    }
}

int MeloD::Init(std::unordered_map<std::string, std::string> effect_list) {
    ADK_LOG_DEBUG("Line %d %s", __LINE__, __func__);
    // Check for supported meloD effects
    for (auto itr = effect_list.begin(); itr != effect_list.end(); ++itr) {
        if (itr->first == MELOD_XOVER_UUID) {
            ADK_LOG_DEBUG("meloD XOver Effect Supported \n");
            meloD_xover_ = std::make_shared<meloDxover>();
            meloD_xover_->Init();
        }

        if (itr->first == MELOD_MULTIBANDLIMITER_UUID) {
            ADK_LOG_DEBUG("meloD Multi band limiter Effect Supported \n");
            meloD_multibandlimiter_ = std::make_shared<meloDmultibandlimiter>();
            meloD_multibandlimiter_->Init();
        }

        if (itr->first == MELOD_VOICEPLUS_UUID) {
            ADK_LOG_DEBUG("meloD voice plus Effect Supported \n");
            meloD_voiceplus_ = std::make_shared<meloDvoiceplus>();
            meloD_voiceplus_->Init();
        }

        if (itr->first == MELOD_BASSPLUS_UUID) {
            ADK_LOG_DEBUG("meloD bass plus Effect Supported \n");
            meloD_bassplus_ = std::make_shared<meloDbassplus>();
            meloD_bassplus_->Init();
        }
    }
    InitPropertiesFromDB();
    // registering vtable with bus
    int r = 0;
    if (effect_controller_->GetDbusConn()) {
        r = sd_bus_add_object_vtable(effect_controller_->GetDbusConn(), NULL,
            kMeloDDbusObjPath,  // object path
            kMeloDDbusIfName,   // interface name
            melod_dbus_vtable_, this);

        if (r < 0) {
            ADK_LOG_ERROR("Line %d MeloD::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("VTable creation failed\n ");
            return r;
        }
        ADK_LOG_DEBUG("MeloD::%s VTable creation success \n", __func__);

        r = sd_bus_emit_object_added(effect_controller_->GetDbusConn(),
            kMeloDDbusObjPath);
        if (r < 0) {
            ADK_LOG_ERROR("Line %d MeloD::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("Object added emission failed \n");
        }
    }
    return r;
}

void MeloD::InitPropertiesFromDB() {
    int value_int;
    double value_double;
    std::string value_str;
    bool value_bool;
    if (effect_controller_->LoadFromDB(kMdBassManagementEnable, value_bool)) {
        bass_management_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementSubWooferOut, value_bool)) {
        bass_management_sub_woofer_out_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementSurroundSpeakerLeft, value_str)) {
        bass_management_surround_speaker_left_ = value_str;
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementSurroundSpeakerRight, value_str)) {
        bass_management_surround_speaker_right_ = value_str;
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementSpkSurrHeightLeft, value_bool)) {
        bass_management_spk_surr_height_left_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementSpkSurrHeightRight, value_bool)) {
        bass_management_spk_surr_height_right_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementCornerFreqBassStage1RangeMin, value_int)) {
        bass_management_corner_freq_bass_stage1_range_.min = static_cast<int16_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementCornerFreqBassStage1RangeMax, value_int)) {
        bass_management_corner_freq_bass_stage1_range_.max = static_cast<int16_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementCornerFreqBassStage1, value_int)) {
        if (effect_controller_->InRange(bass_management_corner_freq_bass_stage1_range_, value_int) == 0) {
            bass_management_corner_freq_bass_stage1_ = static_cast<int16_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementCornerFreqBassStage2RangeMin, value_int)) {
        bass_management_corner_freq_bass_stage2_range_.min = static_cast<int16_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementCornerFreqBassStage2RangeMax, value_int)) {
        bass_management_corner_freq_bass_stage2_range_.max = static_cast<int16_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementCornerFreqBassStage2, value_int)) {
        if (effect_controller_->InRange(bass_management_corner_freq_bass_stage2_range_, value_int) == 0) {
            bass_management_corner_freq_bass_stage2_ = static_cast<int16_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementLFEGainRangeMin, value_int)) {
        bass_management_lfe_gain_range_.min = static_cast<int32_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementLFEGainRangeMax, value_int)) {
        bass_management_lfe_gain_range_.max = static_cast<int32_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementLFEGain, value_int)) {
        if (effect_controller_->InRange(bass_management_lfe_gain_range_, value_int) == 0) {
            bass_management_lfe_gain_ = static_cast<int32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementSUBGainRangeMin, value_int)) {
        bass_management_sub_gain_range_.min = static_cast<int32_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementSUBGainRangeMax, value_int)) {
        bass_management_sub_gain_range_.max = static_cast<int32_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementSUBGain, value_int)) {
        if (effect_controller_->InRange(bass_management_sub_gain_range_, value_int) == 0) {
            bass_management_sub_gain_ = static_cast<int32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementInputGainRangeMin, value_int)) {
        bass_management_input_gain_range_.min = static_cast<int32_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementInputGainRangeMax, value_int)) {
        bass_management_input_gain_range_.max = static_cast<int32_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementInputGain, value_int)) {
        if (effect_controller_->InRange(bass_management_input_gain_range_, value_int) == 0) {
            bass_management_input_gain_ = static_cast<int32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementOutputGainRangeMin, value_int)) {
        bass_management_output_gain_range_.min = static_cast<int32_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementOutputGainRangeMax, value_int)) {
        bass_management_output_gain_range_.max = static_cast<int32_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kMdBassManagementOutputGain, value_int)) {
        if (effect_controller_->InRange(bass_management_output_gain_range_, value_int) == 0) {
            bass_management_output_gain_ = static_cast<int32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kMdDRCEnable, value_bool)) {
        drcenable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kMdDRCMode, value_str)) {
        drcmode_ = value_str;
    }
    if (effect_controller_->LoadFromDB(kMdDRCRefLevel, value_int)) {
        if (effect_controller_->InRange(drcref_level_range_, value_int) == 0) {
            drcref_level_ = static_cast<int16_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kMdMatrixEnable, value_bool)) {
        matrix_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kMdMatrixMode, value_str)) {
        matrix_mode_ = value_str;
    }
    if (effect_controller_->LoadFromDB(kMdAroundProEnable, value_bool)) {
        around_pro_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kMdAroundProEffect, value_int)) {
        around_pro_effect_ = value_int;
    }
    if (effect_controller_->LoadFromDB(kMdAroundProMode, value_str)) {
        around_pro_mode_ = value_str;
    }
    if (effect_controller_->LoadFromDB(kMdBtlToneCtrlEnable, value_bool)) {
        btl_tone_ctrl_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kMdBtlToneCtrlLoudness, value_int)) {
        if (effect_controller_->InRange(btl_tone_ctrl_loudness_range_, value_int) == 0) {
            btl_tone_ctrl_loudness_ = static_cast<int16_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kMdBtlToneCtrlBass, value_int)) {
        if (effect_controller_->InRange(btl_tone_ctrl_bass_range_, value_int) == 0) {
            btl_tone_ctrl_bass_ = static_cast<int16_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kMdBtlToneCtrlTreble, value_int)) {
        if (effect_controller_->InRange(btl_tone_ctrl_treble_range_, value_int) == 0) {
            btl_tone_ctrl_treble_ = static_cast<int16_t>(value_int);
        }
    }

    //meloD Xover
    if (effect_controller_->LoadFromDB(kMdXOverFilterEnable, value_bool)) {
        xover_filter_enable_ = value_bool;
        if (meloD_xover_) {
            meloD_xover_->SetEnable(xover_filter_enable_);
        }
    }

    //meloD Multi Band Limiter
    if (effect_controller_->LoadFromDB(kMdMultiBandLimiterEnable, value_bool)) {
        multi_band_limiter_enable_ = value_bool;
        if (meloD_multibandlimiter_) {
            meloD_multibandlimiter_->SetEnable(multi_band_limiter_enable_);
        }
    }

    //meloD Voice Plus
    if (effect_controller_->LoadFromDB(kMdVoicePlusEnable, value_bool)) {
        voice_plus_enable_ = value_bool;
        if (meloD_voiceplus_) {
            meloD_voiceplus_->SetEnable(voice_plus_enable_);
        }
    }

    if (effect_controller_->LoadFromDB(kMdVoicePlusEffectStrengthRangeMin, value_int)) {
        voice_plus_effect_strength_range_.min = static_cast<uint16_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kMdVoicePlusEffectStrengthRangeMax, value_int)) {
        voice_plus_effect_strength_range_.max = static_cast<uint16_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kMdVoicePlusEffectStrength, value_int)) {
        if (effect_controller_->InRange(voice_plus_effect_strength_range_,
                static_cast<uint16_t>(value_int)) == 0) {
            voice_plus_effect_strength_ = static_cast<uint16_t>(value_int);
        }
    }

    if (effect_controller_->LoadFromDB(kMdVoicePlusEffect, value_str)) {
        voice_plus_effect_ = value_str;
    }

    //meloD Bass Plus
    if (effect_controller_->LoadFromDB(kMdBassPlusEnable, value_bool)) {
        bass_plus_enable_ = value_bool;
        if (meloD_bassplus_) {
            meloD_bassplus_->SetEnable(bass_plus_enable_);
        }
    }

    if (effect_controller_->LoadFromDB(kMdBassPlusBassContentRangeMin, value_int)) {
        bass_plus_bass_content_range_.min = static_cast<uint16_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kMdBassPlusBassContentRangeMax, value_int)) {
        bass_plus_bass_content_range_.max = static_cast<uint16_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kMdBassPlusBassContent, value_int)) {
        if (effect_controller_->InRange(bass_plus_bass_content_range_,
                static_cast<uint16_t>(value_int)) == 0) {
            bass_plus_bass_content_ = static_cast<int16_t>(value_int);
        }
    }

    if (effect_controller_->LoadFromDB(kMdBassPlusHarmonicsContentRangeMin, value_int)) {
        bass_plus_harmonics_content_range_.min = static_cast<uint16_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kMdBassPlusHarmonicsContentRangeMax, value_int)) {
        bass_plus_harmonics_content_range_.max = static_cast<uint16_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kMdBassPlusHarmonicsContent, value_int)) {
        if (effect_controller_->InRange(bass_plus_harmonics_content_range_,
                static_cast<uint16_t>(value_int)) == 0) {
            bass_plus_harmonics_content_ = static_cast<int16_t>(value_int);
        }
    }

    if (effect_controller_->LoadFromDB(kMdBassPlusStrength, value_int)) {
        if (effect_controller_->InRange(bass_plus_strength_range_, value_int) == 0) {
            bass_plus_strength_ = static_cast<int16_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kMdBassPlusHarmonics, value_int)) {
        if (effect_controller_->InRange(bass_plus_harmonics_range_, value_int) == 0) {
            bass_plus_harmonics_ = static_cast<int16_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kMdPEQEnable, value_bool)) {
        peqenable_ = static_cast<uint32_t>(value_bool);
    }

    if (effect_controller_->LoadFromDB(kMdGEQBands, value_int)) {
        num_bands_ = value_int;
    }
    GetGEQCenterFreq();
    GetGEQBandLevels();
}

void MeloD::GetGEQCenterFreq() {
    ADK_LOG_DEBUG("MeloD::%s \n", __func__);
    int value_int;
    std::vector<int> geq_center_freq;
    for (int i = 0; i < num_bands_; i++) {
        std::string key = prefix_freq_ + std::to_string(i) + sufix_freq_;
        if (effect_controller_->LoadFromDB(key.c_str(), value_int)) {
            geq_center_freq.emplace_back(value_int);
        }
    }
    if (geq_center_freq.size() == num_bands_) {
        geq_center_freq_.clear();
        for (auto &i : geq_center_freq) {
            geq_center_freq_.emplace_back(static_cast<int16_t>(i));
        }
    }
}

bool MeloD::SetGEQCenterFreq(std::vector<int16_t> geq_center_freq) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);

    if (geq_center_freq.size() != num_bands_) {
        return false;
    }
    for (int i = 0; i < num_bands_; i++) {
        std::string temp = prefix_freq_ + std::to_string(i) + sufix_freq_;
        if (!effect_controller_->SaveToDB(temp.c_str(),
                static_cast<int>(geq_center_freq[i]))) {
            return false;
        }
    }
    return true;
}

void MeloD::GetGEQBandLevels() {
    ADK_LOG_DEBUG("MeloD::%s \n", __func__);
    int value_int;
    std::vector<int> geq_band_levels;
    for (int i = 0; i < num_bands_; i++) {
        std::string key = prefix_freq_ + std::to_string(i) + sufix_freq_;
        if (effect_controller_->LoadFromDB(key.c_str(), value_int)) {
            geq_band_levels.emplace_back(value_int);
        }
    }
    if (geq_band_levels.size() == num_bands_) {
        geq_band_levels_.clear();
        for (auto &i : geq_band_levels) {
            geq_band_levels_.emplace_back(static_cast<int16_t>(i));
        }
    }
}

bool MeloD::SetGEQBandLevels(std::vector<int16_t> geq_band_levels) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);

    if (geq_band_levels.size() != num_bands_) {
        return false;
    }
    for (int i = 0; i < num_bands_; i++) {
        std::string temp = prefix_freq_ + std::to_string(i) + sufix_freq_;
        if (!effect_controller_->SaveToDB(temp.c_str(),
                static_cast<int>(geq_band_levels[i]))) {
            return false;
        }
    }
    return true;
}

int MeloD::PropertyGetBassManagementEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "b", md->bass_management_enable_);
}

int MeloD::PropertySetBassManagementEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    uint32_t bass_management_enable;
    int r;
    r = sd_bus_message_read(reply, "b", &bass_management_enable);
    if (r < 0) {
        return r;
    }
    md->effect_controller_->SaveToDB(kMdBassManagementEnable,
     static_cast<bool>(bass_management_enable));
    md->bass_management_enable_ = bass_management_enable;
    md->EmitChange("BassManagementEnable", r);
    return r;
}

int MeloD::PropertyGetBassManagementSubWooferOut(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "b", md->bass_management_sub_woofer_out_);
}

int MeloD::PropertySetBassManagementSubWooferOut(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    uint32_t bass_management_sub_woofer_out;
    int r;
    r = sd_bus_message_read(reply, "b", &bass_management_sub_woofer_out);
    if (r < 0) {
        return r;
    }
    md->effect_controller_->SaveToDB(kMdBassManagementSubWooferOut,
     static_cast<bool>(bass_management_sub_woofer_out));
    md->bass_management_sub_woofer_out_ = bass_management_sub_woofer_out;
    md->EmitChange("BassManagementSubWooferOut", r);
    return r;
}

int MeloD::PropertyGetBassManagementSurroundSpeakerLeft(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "s", md->bass_management_surround_speaker_left_.c_str());
}

int MeloD::PropertySetBassManagementSurroundSpeakerLeft(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    char *bass_management_surround_speaker_left;
    int r;
    r = sd_bus_message_read(reply, "s", &bass_management_surround_speaker_left);
    if (r < 0) {
        return r;
    }
    md->effect_controller_->SaveToDB(kMdBassManagementSurroundSpeakerLeft,
     static_cast<std::string>(bass_management_surround_speaker_left));
    md->bass_management_surround_speaker_left_ = static_cast<std::string>(bass_management_surround_speaker_left);
    md->EmitChange("BassManagementSurroundSpeakerLeft", r);
    return r;
}

int MeloD::PropertyGetBassManagementSurroundSpeakerRight(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "s", md->bass_management_surround_speaker_right_.c_str());
}

int MeloD::PropertySetBassManagementSurroundSpeakerRight(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    char *bass_management_surround_speaker_right;
    int r;
    r = sd_bus_message_read(reply, "s", &bass_management_surround_speaker_right);
    if (r < 0) {
        return r;
    }
    md->effect_controller_->SaveToDB(kMdBassManagementSurroundSpeakerRight,
     static_cast<std::string>(bass_management_surround_speaker_right));
    md->bass_management_surround_speaker_right_ = static_cast<std::string>(bass_management_surround_speaker_right);
    md->EmitChange("BassManagementSurroundSpeakerRight", r);
    return r;
}

int MeloD::PropertyGetBassManagementSpkSurrHeightLeft(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "b", md->bass_management_spk_surr_height_left_);
}

int MeloD::PropertySetBassManagementSpkSurrHeightLeft(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    uint32_t bass_management_spk_surr_height_left;
    int r;
    r = sd_bus_message_read(reply, "b", &bass_management_spk_surr_height_left);
    if (r < 0) {
        return r;
    }
    md->effect_controller_->SaveToDB(kMdBassManagementSpkSurrHeightLeft,
     static_cast<bool>(bass_management_spk_surr_height_left));
    md->bass_management_spk_surr_height_left_ = bass_management_spk_surr_height_left;
    md->EmitChange("BassManagementSpkSurrHeightLeft", r);
    return r;
}

int MeloD::PropertyGetBassManagementSpkSurrHeightRight(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "b", md->bass_management_spk_surr_height_right_);
}

int MeloD::PropertySetBassManagementSpkSurrHeightRight(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    uint32_t bass_management_spk_surr_height_right;
    int r;
    r = sd_bus_message_read(reply, "b", &bass_management_spk_surr_height_right);
    if (r < 0) {
        return r;
    }
    md->effect_controller_->SaveToDB(kMdBassManagementSpkSurrHeightRight,
     static_cast<bool>(bass_management_spk_surr_height_right));
    md->bass_management_spk_surr_height_right_ = bass_management_spk_surr_height_right;
    md->EmitChange("BassManagementSpkSurrHeightRight", r);
    return r;
}

int MeloD::PropertyGetBassManagementCornerFreqBassStage1(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "n", md->bass_management_corner_freq_bass_stage1_);
}

int MeloD::PropertySetBassManagementCornerFreqBassStage1(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    int16_t bass_management_corner_freq_bass_stage1;
    int r;
    r = sd_bus_message_read(reply, "n", &bass_management_corner_freq_bass_stage1);
    if (r < 0) {
        return r;
    }
    if (md->effect_controller_->InRange(md->bass_management_corner_freq_bass_stage1_range_, bass_management_corner_freq_bass_stage1) == 0) {
        md->effect_controller_->SaveToDB(kMdBassManagementCornerFreqBassStage1,
            static_cast<int>(bass_management_corner_freq_bass_stage1));
        md->bass_management_corner_freq_bass_stage1_ = bass_management_corner_freq_bass_stage1;
        md->EmitChange("BassManagementCornerFreqBassStage1", r);
    }
    return r;
}

int MeloD::PropertyGetBassManagementCornerFreqBassStage1Range(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "n", md->bass_management_corner_freq_bass_stage1_range_.min,
        "Max", "n", md->bass_management_corner_freq_bass_stage1_range_.max);
}

int MeloD::PropertyGetBassManagementCornerFreqBassStage2(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "n", md->bass_management_corner_freq_bass_stage2_);
}

int MeloD::PropertySetBassManagementCornerFreqBassStage2(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    int16_t bass_management_corner_freq_bass_stage2;
    int r;
    r = sd_bus_message_read(reply, "n", &bass_management_corner_freq_bass_stage2);
    if (r < 0) {
        return r;
    }
    if (md->effect_controller_->InRange(md->bass_management_corner_freq_bass_stage2_range_, bass_management_corner_freq_bass_stage2) == 0) {
        md->effect_controller_->SaveToDB(kMdBassManagementCornerFreqBassStage2,
            static_cast<int>(bass_management_corner_freq_bass_stage2));
        md->bass_management_corner_freq_bass_stage2_ = bass_management_corner_freq_bass_stage2;
        md->EmitChange("BassManagementCornerFreqBassStage2", r);
    }
    return r;
}

int MeloD::PropertyGetBassManagementCornerFreqBassStage2Range(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "n", md->bass_management_corner_freq_bass_stage2_range_.min,
        "Max", "n", md->bass_management_corner_freq_bass_stage2_range_.max);
}

int MeloD::PropertyGetBassManagementLFEGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "i", md->bass_management_lfe_gain_);
}

int MeloD::PropertySetBassManagementLFEGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    int32_t bass_management_lfe_gain;
    int r;
    r = sd_bus_message_read(reply, "i", &bass_management_lfe_gain);
    if (r < 0) {
        return r;
    }
    if (md->effect_controller_->InRange(md->bass_management_lfe_gain_range_, bass_management_lfe_gain) == 0) {
        md->effect_controller_->SaveToDB(kMdBassManagementLFEGain,
         static_cast<int32_t>(bass_management_lfe_gain));
        md->bass_management_lfe_gain_ = bass_management_lfe_gain;
        md->EmitChange("BassManagementLFEGain", r);
    }
    return r;
}

int MeloD::PropertyGetBassManagementLFEGainRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", md->bass_management_lfe_gain_range_.min,
        "Max", "i", md->bass_management_lfe_gain_range_.max);
}

int MeloD::PropertyGetBassManagementSUBGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "i", md->bass_management_sub_gain_);
}

int MeloD::PropertySetBassManagementSUBGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    int32_t bass_management_sub_gain;
    int r;
    r = sd_bus_message_read(reply, "i", &bass_management_sub_gain);
    if (r < 0) {
        return r;
    }
    if (md->effect_controller_->InRange(md->bass_management_sub_gain_range_, bass_management_sub_gain) == 0) {
        md->effect_controller_->SaveToDB(kMdBassManagementSUBGain,
         static_cast<int32_t>(bass_management_sub_gain));
        md->bass_management_sub_gain_ = bass_management_sub_gain;
        md->EmitChange("BassManagementSUBGain", r);
    }
    return r;
}

int MeloD::PropertyGetBassManagementSUBGainRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", md->bass_management_sub_gain_range_.min,
        "Max", "i", md->bass_management_sub_gain_range_.max);
}

int MeloD::PropertyGetBassManagementInputGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "i", md->bass_management_input_gain_);
}

int MeloD::PropertySetBassManagementInputGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    int32_t bass_management_input_gain;
    int r;
    r = sd_bus_message_read(reply, "i", &bass_management_input_gain);
    if (r < 0) {
        return r;
    }
    if (md->effect_controller_->InRange(md->bass_management_input_gain_range_, bass_management_input_gain) == 0) {
        md->effect_controller_->SaveToDB(kMdBassManagementInputGain,
         static_cast<int32_t>(bass_management_input_gain));
        md->bass_management_input_gain_ = bass_management_input_gain;
        md->EmitChange("BassManagementInputGain", r);
    }
    return r;
}

int MeloD::PropertyGetBassManagementInputGainRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", md->bass_management_input_gain_range_.min,
        "Max", "i", md->bass_management_input_gain_range_.max);
}

int MeloD::PropertyGetBassManagementOutputGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "i", md->bass_management_output_gain_);
}

int MeloD::PropertySetBassManagementOutputGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    int32_t bass_management_output_gain;
    int r;
    r = sd_bus_message_read(reply, "i", &bass_management_output_gain);
    if (r < 0) {
        return r;
    }
    if (md->effect_controller_->InRange(md->bass_management_output_gain_range_, bass_management_output_gain) == 0) {
        md->effect_controller_->SaveToDB(kMdBassManagementOutputGain,
         static_cast<int32_t>(bass_management_output_gain));
        md->bass_management_output_gain_ = bass_management_output_gain;
        md->EmitChange("BassManagementOutputGain", r);
    }
    return r;
}

int MeloD::PropertyGetBassManagementOutputGainRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", md->bass_management_output_gain_range_.min,
        "Max", "i", md->bass_management_output_gain_range_.max);
}

int MeloD::PropertyGetDRCEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "b", md->drcenable_);
}

int MeloD::PropertySetDRCEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    uint32_t drcenable;
    int r;
    r = sd_bus_message_read(reply, "b", &drcenable);
    if (r < 0) {
        return r;
    }
    md->effect_controller_->SaveToDB(kMdDRCEnable,
     static_cast<bool>(drcenable));
    md->drcenable_ = drcenable;
    md->EmitChange("DRCEnable", r);
    return r;
}

int MeloD::PropertyGetDRCMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "s", md->drcmode_.c_str());
}

int MeloD::PropertySetDRCMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    char *drcmode;
    int r;
    r = sd_bus_message_read(reply, "s", &drcmode);
    if (r < 0) {
        return r;
    }
    md->effect_controller_->SaveToDB(kMdDRCMode,
     static_cast<std::string>(drcmode));
    md->drcmode_ = static_cast<std::string>(drcmode);
    md->EmitChange("DRCMode", r);
    return r;
}

int MeloD::PropertyGetDRCRefLevel(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "n", md->drcref_level_);
}

int MeloD::PropertySetDRCRefLevel(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    int16_t drcref_level;
    int r;
    r = sd_bus_message_read(reply, "n", &drcref_level);
    if (r < 0) {
        return r;
    }
    if (md->effect_controller_->InRange(md->drcref_level_range_, drcref_level) == 0) {
        md->effect_controller_->SaveToDB(kMdDRCRefLevel,
            static_cast<int>(drcref_level));
        md->drcref_level_ = drcref_level;
        md->EmitChange("DRCRefLevel", r);
    }
    return r;
}

int MeloD::PropertyGetDRCRefLevelRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "n", md->drcref_level_range_.min,
        "Max", "n", md->drcref_level_range_.max);
}

int MeloD::PropertyGetMatrixEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "b", md->matrix_enable_);
}

int MeloD::PropertySetMatrixEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    uint32_t matrix_enable;
    int r;
    r = sd_bus_message_read(reply, "b", &matrix_enable);
    if (r < 0) {
        return r;
    }
    md->effect_controller_->SaveToDB(kMdMatrixEnable,
     static_cast<bool>(matrix_enable));
    md->matrix_enable_ = matrix_enable;
    md->EmitChange("MatrixEnable", r);
    return r;
}

int MeloD::PropertyGetMatrixMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "s", md->matrix_mode_.c_str());
}

int MeloD::PropertySetMatrixMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    char *matrix_mode;
    int r;
    r = sd_bus_message_read(reply, "s", &matrix_mode);
    if (r < 0) {
        return r;
    }
    md->effect_controller_->SaveToDB(kMdMatrixMode,
     static_cast<std::string>(matrix_mode));
    md->matrix_mode_ = static_cast<std::string>(matrix_mode);
    md->EmitChange("MatrixMode", r);
    return r;
}

int MeloD::PropertyGetAroundProEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "b", md->around_pro_enable_);
}

int MeloD::PropertySetAroundProEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    uint32_t around_pro_enable;
    int r;
    r = sd_bus_message_read(reply, "b", &around_pro_enable);
    if (r < 0) {
        return r;
    }
    md->effect_controller_->SaveToDB(kMdAroundProEnable,
     static_cast<bool>(around_pro_enable));
    md->around_pro_enable_ = around_pro_enable;
    md->EmitChange("AroundProEnable", r);
    return r;
}

int MeloD::PropertyGetAroundProEffect(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);
    ADK_LOG_DEBUG("MeloD::%s Line %d\n", __func__, __LINE__);
    return sd_bus_message_append(reply, "q", md->around_pro_effect_);
}

int MeloD::PropertySetAroundProEffect(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    uint16_t around_pro_effect;
    int r;
    r = sd_bus_message_read(reply, "q", &around_pro_effect);
    if (r < 0) {
        return r;
    }
    if (md->effect_controller_->InRange(md->around_pro_effect_range_, around_pro_effect) == 0) {
        md->effect_controller_->SaveToDB(kMdAroundProEffect, around_pro_effect);
        md->around_pro_effect_ = around_pro_effect;
        md->EmitChange("AroundProEffect", r);
    }
    return r;
}

int MeloD::PropertyGetAroundProMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "s", md->around_pro_mode_.c_str());
}

int MeloD::PropertySetAroundProMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    char *around_pro_mode;
    int r;
    r = sd_bus_message_read(reply, "s", &around_pro_mode);
    if (r < 0) {
        return r;
    }
    md->effect_controller_->SaveToDB(kMdAroundProMode,
     static_cast<std::string>(around_pro_mode));
    md->around_pro_mode_ = static_cast<std::string>(around_pro_mode);
    md->EmitChange("AroundProMode", r);
    return r;
}

int MeloD::PropertyGetBtlToneCtrlEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "b", md->btl_tone_ctrl_enable_);
}

int MeloD::PropertySetBtlToneCtrlEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    uint32_t btl_tone_ctrl_enable;
    int r;
    r = sd_bus_message_read(reply, "b", &btl_tone_ctrl_enable);
    if (r < 0) {
        return r;
    }
    md->effect_controller_->SaveToDB(kMdBtlToneCtrlEnable,
     static_cast<bool>(btl_tone_ctrl_enable));
    md->btl_tone_ctrl_enable_ = btl_tone_ctrl_enable;
    md->EmitChange("BtlToneCtrlEnable", r);
    return r;
}

int MeloD::PropertyGetBtlToneCtrlLoudness(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "n", md->btl_tone_ctrl_loudness_);
}

int MeloD::PropertySetBtlToneCtrlLoudness(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    int16_t btl_tone_ctrl_loudness;
    int r;
    r = sd_bus_message_read(reply, "n", &btl_tone_ctrl_loudness);
    if (r < 0) {
        return r;
    }
    if (md->effect_controller_->InRange(md->btl_tone_ctrl_loudness_range_, btl_tone_ctrl_loudness) == 0) {
        md->effect_controller_->SaveToDB(kMdBtlToneCtrlLoudness,
            static_cast<int>(btl_tone_ctrl_loudness));
        md->btl_tone_ctrl_loudness_ = btl_tone_ctrl_loudness;
        md->EmitChange("BtlToneCtrlLoudness", r);
    }
    return r;
}

int MeloD::PropertyGetBtlToneCtrlLoudnessRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "n", md->btl_tone_ctrl_loudness_range_.min,
        "Max", "n", md->btl_tone_ctrl_loudness_range_.max);
}

int MeloD::PropertyGetBtlToneCtrlBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "n", md->btl_tone_ctrl_bass_);
}

int MeloD::PropertySetBtlToneCtrlBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    int16_t btl_tone_ctrl_bass;
    int r;
    r = sd_bus_message_read(reply, "n", &btl_tone_ctrl_bass);
    if (r < 0) {
        return r;
    }
    if (md->effect_controller_->InRange(md->btl_tone_ctrl_bass_range_, btl_tone_ctrl_bass) == 0) {
        md->effect_controller_->SaveToDB(kMdBtlToneCtrlBass,
            static_cast<int>(btl_tone_ctrl_bass));
        md->btl_tone_ctrl_bass_ = btl_tone_ctrl_bass;
        md->EmitChange("BtlToneCtrlBass", r);
    }
    return r;
}

int MeloD::PropertyGetBtlToneCtrlBassRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "n", md->btl_tone_ctrl_bass_range_.min,
        "Max", "n", md->btl_tone_ctrl_bass_range_.max);
}

int MeloD::PropertyGetBtlToneCtrlTreble(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "n", md->btl_tone_ctrl_treble_);
}

int MeloD::PropertySetBtlToneCtrlTreble(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    int16_t btl_tone_ctrl_treble;
    int r;
    r = sd_bus_message_read(reply, "n", &btl_tone_ctrl_treble);
    if (r < 0) {
        return r;
    }
    if (md->effect_controller_->InRange(md->btl_tone_ctrl_treble_range_, btl_tone_ctrl_treble) == 0) {
        md->effect_controller_->SaveToDB(kMdBtlToneCtrlTreble,
            static_cast<int>(btl_tone_ctrl_treble));
        md->btl_tone_ctrl_treble_ = btl_tone_ctrl_treble;
        md->EmitChange("BtlToneCtrlTreble", r);
    }
    return r;
}

int MeloD::PropertyGetBtlToneCtrlTrebleRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "n", md->btl_tone_ctrl_treble_range_.min,
        "Max", "n", md->btl_tone_ctrl_treble_range_.max);
}

int MeloD::PropertyGetXOverFilterEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);
    if (!(md->meloD_xover_)) {
        ADK_LOG_ERROR("meloD xover support is not available\n");
        md->xover_filter_enable_ = false;
    }
    return sd_bus_message_append(reply, "b", md->xover_filter_enable_);
}

int MeloD::PropertySetXOverFilterEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);
    if (!(md->meloD_xover_)) {
        ADK_LOG_ERROR("meloD xover support is not available\n");
        return -1;
    }

    bool xover_filter_enable;
    int r;
    r = sd_bus_message_read(reply, "b", &xover_filter_enable);
    if (r < 0) {
        ADK_LOG_ERROR("Dbus message read failed %d\n", r);
        return r;
    }

    r = md->meloD_xover_->SetEnable(xover_filter_enable);
    if (r < 0) {
        ADK_LOG_ERROR("meloD xover SetEnable failed: %d - %s\n ", r, strerror(-r));
        return r;
    }

    md->effect_controller_->SaveToDB(kMdXOverFilterEnable, xover_filter_enable);
    md->xover_filter_enable_ = xover_filter_enable;
    md->EmitChange("XOverFilterEnable", r);
    return r;
}

int MeloD::PropertyGetMultiBandLimiterEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);
    if (!(md->meloD_multibandlimiter_)) {
        ADK_LOG_ERROR("meloD MultiBandLimiter support is not available\n");
        md->multi_band_limiter_enable_ = false;
    }
    return sd_bus_message_append(reply, "b", md->multi_band_limiter_enable_);
}

int MeloD::PropertySetMultiBandLimiterEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);
    if (!(md->meloD_multibandlimiter_)) {
        ADK_LOG_ERROR("meloD MultiBandLimiter support is not available\n");
        return -1;
    }

    bool multi_band_limiter_enable;
    int r;
    r = sd_bus_message_read(reply, "b", &multi_band_limiter_enable);
    if (r < 0) {
        ADK_LOG_ERROR("Dbus message read failed %d\n", r);
        return r;
    }

    r = md->meloD_multibandlimiter_->SetEnable(multi_band_limiter_enable);
    if (r < 0) {
        ADK_LOG_ERROR("meloD MultiBandLimiter SetEnable failed: %d - %s\n ", r, strerror(-r));
        return r;
    }

    md->effect_controller_->SaveToDB(kMdMultiBandLimiterEnable, multi_band_limiter_enable);
    md->multi_band_limiter_enable_ = multi_band_limiter_enable;
    md->EmitChange("MultiBandLimiterEnable", r);
    return r;
}

int MeloD::PropertyGetVoicePlusEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);
    if (!(md->meloD_voiceplus_)) {
        ADK_LOG_ERROR("meloD VoicePlus support is not available\n");
        md->voice_plus_enable_ = false;
    }
    return sd_bus_message_append(reply, "b", md->voice_plus_enable_);
}

int MeloD::PropertySetVoicePlusEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);
    if (!(md->meloD_voiceplus_)) {
        ADK_LOG_ERROR("meloD VoicePlus support is not available\n");
        return -1;
    }

    bool voice_plus_enable;
    int r;
    r = sd_bus_message_read(reply, "b", &voice_plus_enable);
    if (r < 0) {
        ADK_LOG_ERROR("Dbus message read failed %d\n", r);
        return r;
    }

    r = md->meloD_voiceplus_->SetEnable(voice_plus_enable);
    if (r < 0) {
        ADK_LOG_ERROR("meloD VoicePlus SetEnable failed: %d - %s\n ", r, strerror(-r));
        return r;
    }

    md->effect_controller_->SaveToDB(kMdVoicePlusEnable, voice_plus_enable);
    md->voice_plus_enable_ = voice_plus_enable;
    md->EmitChange("VoicePlusEnable", r);
    return r;
}

int MeloD::PropertyGetVoicePlusEffectStrength(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    if (!(md->meloD_voiceplus_)) {
        ADK_LOG_ERROR("meloD VoicePlus support is not available\n");
        md->voice_plus_effect_strength_ = 0;
    }
    return sd_bus_message_append(reply, "q", md->voice_plus_effect_strength_);
}

int MeloD::PropertySetVoicePlusEffectStrength(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);
    if (!(md->meloD_voiceplus_)) {
        ADK_LOG_ERROR("meloD VoicePlus support is not available\n");
        return -1;
    }

    uint16_t voice_plus_effect_strength;
    int r = sd_bus_message_read(reply, "q", &voice_plus_effect_strength);
    if (r < 0) {
        ADK_LOG_ERROR("Dbus message read failed %d\n", r);
        return r;
    }

    if (md->effect_controller_->InRange(md->voice_plus_effect_strength_range_, voice_plus_effect_strength) != 0) {
        ADK_LOG_ERROR("MeloD::%s given input %d is not within range [%d - %d]\n",
                __func__, voice_plus_effect_strength,
                md->voice_plus_effect_strength_range_.min,
                md->voice_plus_effect_strength_range_.max);
        return -1;
    }

    r = md->meloD_voiceplus_->SetEffectStrength(voice_plus_effect_strength);
    if (r < 0) {
        ADK_LOG_ERROR("meloD VoicePlus SetEffectStrength failed: %d - %s\n ", r, strerror(-r));
        return r;
    }

    md->effect_controller_->SaveToDB(kMdVoicePlusEffectStrength, voice_plus_effect_strength);
    md->voice_plus_effect_strength_ = voice_plus_effect_strength;
    md->EmitChange("VoicePlusEffectStrength", r);
    return r;
}

int MeloD::PropertyGetVoicePlusEffectStrengthRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "q", md->voice_plus_effect_strength_range_.min,
        "Max", "q", md->voice_plus_effect_strength_range_.max);
}

int MeloD::PropertyGetVoicePlusEffect(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "s", md->voice_plus_effect_.c_str());
}

int MeloD::PropertySetVoicePlusEffect(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    char *voice_plus_effect;
    int r;
    r = sd_bus_message_read(reply, "s", &voice_plus_effect);
    if (r < 0) {
        return r;
    }
    md->effect_controller_->SaveToDB(kMdVoicePlusEffect,
     static_cast<std::string>(voice_plus_effect));
    md->voice_plus_effect_ = static_cast<std::string>(voice_plus_effect);
    md->EmitChange("VoicePlusEffect", r);
    return r;
}

int MeloD::PropertyGetBassPlusEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);
    if (!(md->meloD_bassplus_)) {
        ADK_LOG_ERROR("meloD BassPlus support is not available\n");
        md->bass_plus_enable_ = false;
    }
    return sd_bus_message_append(reply, "b", md->bass_plus_enable_);
}

int MeloD::PropertySetBassPlusEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);
    if (!(md->meloD_bassplus_)) {
        ADK_LOG_ERROR("meloD BassPlus support is not available\n");
        return -1;
    }

    bool bass_plus_enable;
    int r;
    r = sd_bus_message_read(reply, "b", &bass_plus_enable);
    if (r < 0) {
        ADK_LOG_ERROR("Dbus message read failed %d\n", r);
        return r;
    }

    r = md->meloD_bassplus_->SetEnable(bass_plus_enable);
    if (r < 0) {
        ADK_LOG_ERROR("meloD BassPlus SetEnable failed: %d - %s\n ", r, strerror(-r));
        return r;
    }

    md->effect_controller_->SaveToDB(kMdBassPlusEnable, bass_plus_enable);
    md->bass_plus_enable_ = bass_plus_enable;
    md->EmitChange("BassPlusEnable", r);
    return r;
}

int MeloD::PropertyGetBassPlusBassContent(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    if (!(md->meloD_bassplus_)) {
        ADK_LOG_ERROR("meloD BassPlus support is not available\n");
        md->bass_plus_bass_content_ = 0;
    }
    return sd_bus_message_append(reply, "q", md->bass_plus_bass_content_);
}

int MeloD::PropertySetBassPlusBassContent(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);
    if (!(md->meloD_bassplus_)) {
        ADK_LOG_ERROR("meloD BassPlus support is not available\n");
        return -1;
    }

    uint16_t bass_plus_bass_content;
    int r = sd_bus_message_read(reply, "q", &bass_plus_bass_content);
    if (r < 0) {
        ADK_LOG_ERROR("Dbus message read failed %d\n", r);
        return r;
    }

    if (md->effect_controller_->InRange(md->bass_plus_bass_content_range_, bass_plus_bass_content) != 0) {
        ADK_LOG_ERROR("MeloD::%s given input %d is not within range [%d - %d]\n",
                __func__, bass_plus_bass_content,
                md->bass_plus_bass_content_range_.min,
                md->bass_plus_bass_content_range_.max);
        return -1;
    }

    r = md->meloD_bassplus_->SetBassContent(bass_plus_bass_content);
    if (r < 0) {
        ADK_LOG_ERROR("meloD BassPlus SetBassContent failed: %d - %s\n ", r, strerror(-r));
        return r;
    }

    md->effect_controller_->SaveToDB(kMdBassPlusBassContent, bass_plus_bass_content);
    md->bass_plus_bass_content_ = bass_plus_bass_content;
    md->EmitChange("BassPlusBassContent", r);
    return r;
}

int MeloD::PropertyGetBassPlusBassContentRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "q", md->bass_plus_bass_content_range_.min,
        "Max", "q", md->bass_plus_bass_content_range_.max);
}

int MeloD::PropertyGetBassPlusHarmonicsContent(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    if (!(md->meloD_bassplus_)) {
        ADK_LOG_ERROR("meloD BassPlus support is not available\n");
        md->bass_plus_harmonics_content_ = 0;
    }
    return sd_bus_message_append(reply, "q", md->bass_plus_harmonics_content_);
}

int MeloD::PropertySetBassPlusHarmonicsContent(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);
    if (!(md->meloD_bassplus_)) {
        ADK_LOG_ERROR("meloD BassPlus support is not available\n");
        return -1;
    }

    uint16_t bass_plus_harmonics_content;
    int r = sd_bus_message_read(reply, "q", &bass_plus_harmonics_content);
    if (r < 0) {
        ADK_LOG_ERROR("Dbus message read failed %d\n", r);
        return r;
    }

    if (md->effect_controller_->InRange(md->bass_plus_harmonics_content_range_, bass_plus_harmonics_content) != 0) {
        ADK_LOG_ERROR("MeloD::%s given input %d is not within range [%d - %d]\n",
                __func__, bass_plus_harmonics_content,
                md->bass_plus_harmonics_content_range_.min,
                md->bass_plus_harmonics_content_range_.max);
        return -1;
    }

    r = md->meloD_bassplus_->SetHarmonicContent(bass_plus_harmonics_content);
    if (r < 0) {
        ADK_LOG_ERROR("meloD BassPlus SetHarmonicContent failed: %d - %s\n ", r, strerror(-r));
        return r;
    }

    md->effect_controller_->SaveToDB(kMdBassPlusHarmonicsContent, bass_plus_harmonics_content);
    md->bass_plus_harmonics_content_ = bass_plus_harmonics_content;
    md->EmitChange("BassPlusHarmonicsContent", r);
    return r;
}

int MeloD::PropertyGetBassPlusHarmonicsContentRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "q", md->bass_plus_harmonics_content_range_.min,
        "Max", "q", md->bass_plus_harmonics_content_range_.max);
}

int MeloD::PropertyGetBassPlusStrength(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "n", md->bass_plus_strength_);
}

int MeloD::PropertySetBassPlusStrength(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    int16_t bass_plus_strength;
    int r;
    r = sd_bus_message_read(reply, "n", &bass_plus_strength);
    if (r < 0) {
        return r;
    }
    if (md->effect_controller_->InRange(md->bass_plus_strength_range_, bass_plus_strength) == 0) {
        md->effect_controller_->SaveToDB(kMdBassPlusStrength,
            static_cast<int>(bass_plus_strength));
        md->bass_plus_strength_ = bass_plus_strength;
        md->EmitChange("BassPlusStrength", r);
    }
    return r;
}

int MeloD::PropertyGetBassPlusStrengthRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "n", md->bass_plus_strength_range_.min,
        "Max", "n", md->bass_plus_strength_range_.max);
}

int MeloD::PropertyGetBassPlusHarmonics(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "n", md->bass_plus_harmonics_);
}

int MeloD::PropertySetBassPlusHarmonics(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    int16_t bass_plus_harmonics;
    int r;
    r = sd_bus_message_read(reply, "n", &bass_plus_harmonics);
    if (r < 0) {
        return r;
    }
    if (md->effect_controller_->InRange(md->bass_plus_harmonics_range_, bass_plus_harmonics) == 0) {
        md->effect_controller_->SaveToDB(kMdBassPlusHarmonics,
            static_cast<int>(bass_plus_harmonics));
        md->bass_plus_harmonics_ = bass_plus_harmonics;
        md->EmitChange("BassPlusHarmonics", r);
    }
    return r;
}

int MeloD::PropertyGetBassPlusHarmonicsRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "n", md->bass_plus_harmonics_range_.min,
        "Max", "n", md->bass_plus_harmonics_range_.max);
}

int MeloD::PropertyGetPEQEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    return sd_bus_message_append(reply, "b", md->peqenable_);
}

int MeloD::PropertySetPEQEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    MeloD *md = static_cast<MeloD *>(userdata);

    uint32_t peqenable;
    int r;
    r = sd_bus_message_read(reply, "b", &peqenable);
    if (r < 0) {
        return r;
    }
    md->effect_controller_->SaveToDB(kMdPEQEnable,
     static_cast<bool>(peqenable));
    md->peqenable_ = peqenable;
    md->EmitChange("PEQEnable", r);
    return r;
}

int MeloD::PropertyGetGEQEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    MeloD *md = static_cast<MeloD *>(userdata);
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);

    return sd_bus_message_append(reply, "b", md->geq_enable_);
}

int MeloD::PropertySetGEQEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    MeloD *md = static_cast<MeloD *>(userdata);
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);

    uint8_t geq_enable;
    int r;
    r = sd_bus_message_read(reply, "b", &geq_enable);
    if (r < 0) {
        return r;
    }
    md->effect_controller_->SaveToDB(kMdGEQEnable,
     static_cast<bool>(geq_enable));
    md->geq_enable_ = geq_enable;
    md->EmitChange("GEQEnable", r);

    return r;
}

int MeloD::PropertyGetGEQCurrentPreset(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    MeloD *md = static_cast<MeloD *>(userdata);
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);

    return sd_bus_message_append(reply, "s", md->geq_current_preset_.c_str());
}

int MeloD::PropertySetGEQCurrentPreset(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    MeloD *md = static_cast<MeloD *>(userdata);
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);

    char *geq_current_preset;
    int r;
    r = sd_bus_message_read(reply, "s", &geq_current_preset);
    if (r < 0) {
        return r;
    }

    if (std::find(md->geq_presets_.begin(), md->geq_presets_.end(), std::string(geq_current_preset)) != md->geq_presets_.end()) {
        md->effect_controller_->SaveToDB(kMdGEQCurrentPreset,
            static_cast<std::string>(geq_current_preset));
        md->geq_current_preset_ = std::string(geq_current_preset);
        md->EmitChange("GEQCurrentPreset", r);
    }
    return r;
}

int MeloD::PropertyGetGEQPresets(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    MeloD *md = static_cast<MeloD *>(userdata);
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);

    int r = sd_bus_message_open_container(reply, 'a', "s");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d MeloD::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Open Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    for (auto &it : md->geq_presets_) {
        r = sd_bus_message_append(reply, "s", (it).c_str());
        if (r < 0) {
            sd_bus_message_close_container(reply);
            ADK_LOG_ERROR("Line %d MeloD::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
                strerror(-r));
            return r;
        }
    }
    r = sd_bus_message_close_container(reply);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d MeloD::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    return r;
}

int MeloD::PropertyGetGEQCenterFreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    MeloD *md = static_cast<MeloD *>(userdata);
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);

    int r = -1;
    if (md->geq_center_freq_.size() == static_cast<size_t>(md->num_bands_)) {
        r = sd_bus_message_open_container(reply, 'a', "n");
        if (r < 0) {
            ADK_LOG_ERROR("Line %d MeloD::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("Failed to Open Container, error %d - %s\n ", r,
                strerror(-r));
            return r;
        }
        for (auto &it : md->geq_center_freq_) {
            r = sd_bus_message_append(reply, "n", it);
            if (r < 0) {
                sd_bus_message_close_container(reply);
                ADK_LOG_ERROR("Line %d MeloD::%s ", __LINE__, __func__);
                ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
                    strerror(-r));
                return r;
            }
        }
        r = sd_bus_message_close_container(reply);
        if (r < 0) {
            ADK_LOG_ERROR("Line %d MeloD::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
                strerror(-r));
            return r;
        }
    }
    return r;
}

int MeloD::PropertySetGEQCenterFreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    MeloD *md = static_cast<MeloD *>(userdata);
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    int r = 0;
    int16_t temp;
    std::vector<int16_t> geq_center_freq;

    r = sd_bus_message_enter_container(reply, 'a', "n");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d MeloD::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Open Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }

    for (;;) {
        r = sd_bus_message_read(reply, "n", &temp);
        geq_center_freq.emplace_back(temp);
        if (r <= 0) {
            break;
        }
    }

    md->SetGEQCenterFreq(geq_center_freq);
    md->geq_center_freq_ = geq_center_freq;
    md->EmitChange("GEQCenterFreq", r);

    return r;
}

int MeloD::PropertyGetGEQBandLevels(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    MeloD *md = static_cast<MeloD *>(userdata);
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);

    int r = -1;
    if (md->geq_band_levels_.size() == static_cast<size_t>(md->num_bands_)) {
        r = sd_bus_message_open_container(reply, 'a', "n");
        if (r < 0) {
            ADK_LOG_ERROR("Line %d MeloD::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("Failed to Open Container, error %d - %s\n ", r,
                strerror(-r));
            return r;
        }
        for (auto &it : md->geq_band_levels_) {
            r = sd_bus_message_append(reply, "n", static_cast<int16_t>(it));
            if (r < 0) {
                sd_bus_message_close_container(reply);
                ADK_LOG_ERROR("Line %d MeloD::%s ", __LINE__, __func__);
                ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
                    strerror(-r));
                return r;
            }
        }
        r = sd_bus_message_close_container(reply);
        if (r < 0) {
            ADK_LOG_ERROR("Line %d MeloD::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
                strerror(-r));
            return r;
        }
    }
    return r;
}

int MeloD::PropertySetGEQBandLevels(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    MeloD *md = static_cast<MeloD *>(userdata);
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);
    int r = 0;
    std::vector<int16_t> geq_band_levels;
    int16_t temp;

    r = sd_bus_message_enter_container(reply, 'a', "n");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d MeloD::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Open Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    for (;;) {
        r = sd_bus_message_read(reply, "n", &temp);
        geq_band_levels.emplace_back(temp);
        if (r <= 0) {
            break;
        }
    }
    md->SetGEQBandLevels(geq_band_levels);
    md->geq_band_levels_ = geq_band_levels;
    md->EmitChange("GEQBandLevels", r);

    return r;
}

int MeloD::PropertyGetGEQBandLevelsRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    MeloD *md = static_cast<MeloD *>(userdata);
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "min", "n", md->geq_band_levels_range_.min,
        "max", "n", md->geq_band_levels_range_.max);
}

int MeloD::PropertyGetGEQBands(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    MeloD *md = static_cast<MeloD *>(userdata);
    ADK_LOG_DEBUG("MeloD::%s\n", __func__);

    return sd_bus_message_append(reply, "n", static_cast<int16_t>(md->num_bands_));
}
