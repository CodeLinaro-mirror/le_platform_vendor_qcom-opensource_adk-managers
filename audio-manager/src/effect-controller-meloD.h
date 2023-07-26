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
/*
 * Changes from Qualcomm Innovation Center are provided under the following license:
 *
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

/*************************************************************
 *  @file    Effect-Controller-meloD.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#ifndef AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_MELOD_H_
#define AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_MELOD_H_

#include "effect-controller-meloD-xover.h"
#include "effect-controller-meloD-multibandlimiter.h"
#include "effect-controller-meloD-voiceplus.h"
#include "effect-controller-meloD-bassplus.h"
#include <systemd/sd-bus.h>

#include <cstdint>

const char kMeloDUuid[] = "3bb071bf73994f2ebc5e4037ee75a5ff";
const char kMeloDDbusObjPath[] = "/com/qualcomm/qti/adk/audiomanager/effects/3bb071bf73994f2ebc5e4037ee75a5ff";
const char kMeloDDbusIfName[] = "com.qualcomm.qti.adk.audiomanager.melod";

// Database keys
const char kMdGEQBands[] =
    "audio.manager.md_geqbands";
const char kMdGEQCenterFreq[] =
    "audio.manager.md_geqcenterfreq";
const char kMdBassManagementEnable[] =
    "audio.manager.md_bassmanagementenable";
const char kMdBassManagementSubWooferOut[] =
    "audio.manager.md_bassmanagementsubwooferout";
const char kMdBassManagementSurroundSpeakerLeft[] =
    "audio.manager.md_bassmanagementsurroundspeakerleft";
const char kMdBassManagementSurroundSpeakerRight[] =
    "audio.manager.md_bassmanagementsurroundspeakerright";
const char kMdBassManagementSpkSurrHeightLeft[] =
    "audio.manager.md_bassmanagementspksurrheightleft";
const char kMdBassManagementSpkSurrHeightRight[] =
    "audio.manager.md_bassmanagementspksurrheightright";
const char kMdBassManagementCornerFreqBassStage1RangeMin[] =
    "audio.manager.md_bassmanagementcornerfreqbassstage1range_min";
const char kMdBassManagementCornerFreqBassStage1RangeMax[] =
    "audio.manager.md_bassmanagementcornerfreqbassstage1range_max";
const char kMdBassManagementCornerFreqBassStage1[] =
    "audio.manager.md_bassmanagementcornerfreqbassstage1";
const char kMdBassManagementCornerFreqBassStage2RangeMin[] =
    "audio.manager.md_bassmanagementcornerfreqbassstage2range_min";
const char kMdBassManagementCornerFreqBassStage2RangeMax[] =
    "audio.manager.md_bassmanagementcornerfreqbassstage2range_max";
const char kMdBassManagementCornerFreqBassStage2[] =
    "audio.manager.md_bassmanagementcornerfreqbassstage2";
const char kMdBassManagementLFEGainRangeMin[] =
    "audio.manager.md_bassmanagementlfegainrange_min";
const char kMdBassManagementLFEGainRangeMax[] =
    "audio.manager.md_bassmanagementlfegainrange_max";
const char kMdBassManagementLFEGain[] =
    "audio.manager.md_bassmanagementlfegain";
const char kMdBassManagementSUBGainRangeMin[] =
    "audio.manager.md_bassmanagementsubgainrange_min";
const char kMdBassManagementSUBGainRangeMax[] =
    "audio.manager.md_bassmanagementsubgainrange_max";
const char kMdBassManagementSUBGain[] =
    "audio.manager.md_bassmanagementsubgain";
const char kMdBassManagementInputGainRangeMin[] =
    "audio.manager.md_bassmanagementinputgainrange_min";
const char kMdBassManagementInputGainRangeMax[] =
    "audio.manager.md_bassmanagementinputgainrange_max";
const char kMdBassManagementInputGain[] =
    "audio.manager.md_bassmanagementinputgain";
const char kMdBassManagementOutputGainRangeMin[] =
    "audio.manager.md_bassmanagementoutputgainrange_min";
const char kMdBassManagementOutputGainRangeMax[] =
    "audio.manager.md_bassmanagementoutputgainrange_max";
const char kMdBassManagementOutputGain[] =
    "audio.manager.md_bassmanagementoutputgain";
const char kMdDRCEnable[] =
    "audio.manager.md_drcenable";
const char kMdDRCMode[] =
    "audio.manager.md_drcmode";
const char kMdDRCRefLevel[] =
    "audio.manager.md_drcreflevel";
const char kMdMatrixEnable[] =
    "audio.manager.md_matrixenable";
const char kMdMatrixMode[] =
    "audio.manager.md_matrixmode";
const char kMdAroundProEnable[] =
    "audio.manager.md_aroundproenable";
const char kMdAroundProEffect[] =
    "audio.manager.md_aroundproeffect";
const char kMdAroundProMode[] =
    "audio.manager.md_aroundpromode";
const char kMdBtlToneCtrlEnable[] =
    "audio.manager.md_btltonectrlenable";
const char kMdBtlToneCtrlLoudness[] =
    "audio.manager.md_btltonectrlloudness";
const char kMdBtlToneCtrlBass[] =
    "audio.manager.md_btltonectrlbass";
const char kMdBtlToneCtrlTreble[] =
    "audio.manager.md_btltonectrltreble";
const char kMdGEQEnable[] =
    "audio.manager.md_geqenable";
const char kMdGEQCurrentPreset[] =
    "audio.manager.md_geqcurrentpreset";
const char kMdGEQPresets[] =
    "audio.manager.md_geqpresets";
const char kMdGEQBandLevels[] =
    "audio.manager.md_geqbandlevels";
const char kMdXOverFilterEnable[] =
    "audio.manager.md_xoverfilterenable";
const char kMdMultiBandLimiterEnable[] =
    "audio.manager.md_multibandlimiterenable";
const char kMdVoicePlusEnable[] =
    "audio.manager.md_voiceplusenable";
const char kMdVoicePlusEffectStrength[] =
    "audio.manager.md_voicepluseffectstrength";
const char kMdVoicePlusEffectStrengthRangeMin[] =
    "audio.manager.md_voicepluseffectstrengthrange_min";
const char kMdVoicePlusEffectStrengthRangeMax[] =
    "audio.manager.md_voicepluseffectstrengthrange_max";
const char kMdVoicePlusEffect[] =
    "audio.manager.md_voicepluseffect";
const char kMdBassPlusEnable[] =
    "audio.manager.md_bassplusenable";
const char kMdBassPlusBassContent[] =
    "audio.manager.md_bassplusbasscontent";
const char kMdBassPlusBassContentRangeMin[] =
    "audio.manager.md_bassplusbasscontentrange_min";
const char kMdBassPlusBassContentRangeMax[] =
    "audio.manager.md_bassplusbasscontentrange_max";
const char kMdBassPlusHarmonicsContent[] =
    "audio.manager.md_bassplusharmonicscontent";
const char kMdBassPlusHarmonicsContentRangeMin[] =
    "audio.manager.md_bassplusharmonicscontentrange_min";
const char kMdBassPlusHarmonicsContentRangeMax[] =
    "audio.manager.md_bassplusharmonicscontentrange_max";
const char kMdBassPlusStrength[] =
    "audio.manager.md_bassplusstrength";
const char kMdBassPlusHarmonics[] =
    "audio.manager.md_bassplusharmonics";
const char kMdPEQEnable[] =
    "audio.manager.md_peqenable";

class EffectsController;

class MeloD {
 private:
    EffectsController *effect_controller_;
    static const sd_bus_vtable melod_dbus_vtable_[];

    int num_bands_;
    int num_presets_;
    std::vector<std::string> geq_presets_;

    std::vector<std::vector<int16_t>> geq_presets_freq_;
    std::vector<std::vector<int16_t>> geq_presets_level_;
    std::string sufix_level_{".level"};
    std::string prefix_level_{"audio.manager.md_band_level."};
    std::string sufix_freq_{".freq"};
    std::string prefix_freq_{"audio.manager.md_band_freq."};
    std::string sufix_presets_{".presets"};
    std::string prefix_presets_{"audio.manager.md_num_presets."};
    std::string sufix_presets_freq_{".presetfreq"};
    std::string prefix_presets_freq_{"audio.manager.md_num_presets."};
    std::string sufix_presets_level_{".presets"};
    std::string prefix_presets_level_{"audio.manager.md_num_presets."};
    struct range_int16 {
        int16_t min;
        int16_t max;
    };
    struct range_uint16 {
        uint16_t min;
        uint16_t max;
    };
    struct range_int32 {
        int32_t min;
        int32_t max;
    };

    uint32_t bass_management_enable_;
    uint32_t bass_management_sub_woofer_out_;
    std::string bass_management_surround_speaker_left_;
    std::string bass_management_surround_speaker_right_;
    uint32_t bass_management_spk_surr_height_left_;
    uint32_t bass_management_spk_surr_height_right_;
    int16_t bass_management_corner_freq_bass_stage1_;
    range_int16 bass_management_corner_freq_bass_stage1_range_;
    int16_t bass_management_corner_freq_bass_stage2_;
    range_int16 bass_management_corner_freq_bass_stage2_range_;
    range_int32 bass_management_lfe_gain_range_;
    int32_t bass_management_lfe_gain_;
    range_int32 bass_management_sub_gain_range_;
    int32_t bass_management_sub_gain_;
    range_int32 bass_management_input_gain_range_;
    int32_t bass_management_input_gain_;
    range_int32 bass_management_output_gain_range_;
    int32_t bass_management_output_gain_;
    uint32_t drcenable_;
    std::string drcmode_;
    int16_t drcref_level_;
    range_int16 drcref_level_range_;
    uint32_t matrix_enable_;
    std::string matrix_mode_;
    uint32_t around_pro_enable_;
    uint16_t around_pro_effect_;
    range_uint16 around_pro_effect_range_;
    std::string around_pro_mode_;
    uint32_t btl_tone_ctrl_enable_;
    int16_t btl_tone_ctrl_loudness_;
    range_int16 btl_tone_ctrl_loudness_range_;
    int16_t btl_tone_ctrl_bass_;
    range_int16 btl_tone_ctrl_bass_range_;
    int16_t btl_tone_ctrl_treble_;
    range_int16 btl_tone_ctrl_treble_range_;
    bool xover_filter_enable_;
    bool multi_band_limiter_enable_;
    bool voice_plus_enable_;
    uint16_t voice_plus_effect_strength_;
    range_uint16 voice_plus_effect_strength_range_;
    std::string voice_plus_effect_;
    bool bass_plus_enable_;
    uint16_t bass_plus_bass_content_;
    range_uint16 bass_plus_bass_content_range_;
    uint16_t bass_plus_harmonics_content_;
    range_uint16 bass_plus_harmonics_content_range_;
    int16_t bass_plus_strength_;
    range_int16 bass_plus_strength_range_;
    int16_t bass_plus_harmonics_;
    range_int16 bass_plus_harmonics_range_;
    uint32_t peqenable_;
    range_int16 geq_band_levels_range_;
    std::vector<int16_t> geq_band_levels_;
    std::vector<int16_t> geq_center_freq_;
    uint32_t geq_enable_;
    std::string geq_current_preset_;

    std::shared_ptr<meloDxover> meloD_xover_;
    std::shared_ptr<meloDmultibandlimiter> meloD_multibandlimiter_;
    std::shared_ptr<meloDvoiceplus> meloD_voiceplus_;
    std::shared_ptr<meloDbassplus> meloD_bassplus_;

 public:
    explicit MeloD(EffectsController *effect_controller);
    int Init(std::unordered_map<std::string, std::string> effect_list);
    void Deinit();

 private:
    void InitPropertiesFromDB();
    void EmitChange(const char property_name[], int &r);
    void GetGEQCenterFreq();
    bool SetGEQCenterFreq(std::vector<int16_t> geq_center_freq);
    void GetGEQBandLevels();
    bool SetGEQBandLevels(std::vector<int16_t> geq_band_levels);
    std::vector<std::string> GetGEQPresets();

    static int PropertyGetGEQBands(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetGEQCenterFreq(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetGEQCenterFreq(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassManagementEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassManagementEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassManagementSubWooferOut(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassManagementSubWooferOut(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassManagementSurroundSpeakerLeft(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassManagementSurroundSpeakerLeft(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassManagementSurroundSpeakerRight(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassManagementSurroundSpeakerRight(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassManagementSpkSurrHeightLeft(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassManagementSpkSurrHeightLeft(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassManagementSpkSurrHeightRight(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassManagementSpkSurrHeightRight(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassManagementCornerFreqBassStage1(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassManagementCornerFreqBassStage1(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassManagementCornerFreqBassStage1Range(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassManagementCornerFreqBassStage2(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassManagementCornerFreqBassStage2(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassManagementCornerFreqBassStage2Range(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassManagementLFEGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassManagementLFEGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassManagementLFEGainRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassManagementSUBGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassManagementSUBGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassManagementSUBGainRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassManagementInputGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassManagementInputGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassManagementInputGainRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassManagementOutputGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassManagementOutputGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassManagementOutputGainRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetDRCEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetDRCEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetDRCMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetDRCMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetDRCRefLevel(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetDRCRefLevel(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetDRCRefLevelRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMatrixEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMatrixEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMatrixMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMatrixMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAroundProEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAroundProEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAroundProEffect(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAroundProEffect(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAroundProMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAroundProMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBtlToneCtrlEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBtlToneCtrlEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBtlToneCtrlLoudness(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBtlToneCtrlLoudness(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBtlToneCtrlLoudnessRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBtlToneCtrlBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBtlToneCtrlBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBtlToneCtrlBassRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBtlToneCtrlTreble(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBtlToneCtrlTreble(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBtlToneCtrlTrebleRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetGEQEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetGEQEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetGEQCurrentPreset(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetGEQCurrentPreset(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetGEQPresets(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetGEQBandLevels(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetGEQBandLevels(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetGEQBandLevelsRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetXOverFilterEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetXOverFilterEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMultiBandLimiterEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMultiBandLimiterEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVoicePlusEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetVoicePlusEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVoicePlusEffectStrength(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetVoicePlusEffectStrength(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVoicePlusEffectStrengthRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVoicePlusEffect(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetVoicePlusEffect(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassPlusEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassPlusEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassPlusBassContent(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassPlusBassContent(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassPlusBassContentRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassPlusHarmonicsContent(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassPlusHarmonicsContent(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassPlusHarmonicsContentRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassPlusStrength(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassPlusStrength(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassPlusStrengthRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassPlusHarmonics(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassPlusHarmonics(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassPlusHarmonicsRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetPEQEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetPEQEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
};

#endif  // AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_MELOD_H_
