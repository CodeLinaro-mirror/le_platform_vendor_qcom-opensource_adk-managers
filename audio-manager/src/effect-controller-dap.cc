/*
 * Copyright (c) 2019-2020, The Linux Foundation. All rights reserved.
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
 *
 * Changes from Qualcomm Innovation Center are provided under the following license:
 * Copyright (c) 2022 Qualcomm Innovation Center, Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted (subject to the limitations in the
 * disclaimer below) provided that the following conditions are met:
 *
 *  * Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 *  * Redistributions in binary form must reproduce the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials provided
 *    with the distribution.
 *
 *  * Neither the name of Qualcomm Innovation Center, Inc. nor the names of its
 *    contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * NO EXPRESS OR IMPLIED LICENSES TO ANY PARTY'S PATENT RIGHTS ARE
 * GRANTED BY THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT
 * HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR
 * ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE
 * GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER
 * IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 * IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 */
/*************************************************************
 *  @file    effect-controller-dap.cc
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    This code provide sdbus interface for audio-manager.
 *    Audio-manager can call dap dbus method/properties using
 *    these wrappers.
 ***************************************************************/

#include <iostream>
#include <mutex>
#include <tuple>

#include "adk/log.h"
#include "effect-controller.h"

const sd_bus_vtable Dap::dap_dbus_vtable_[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_WRITABLE_PROPERTY("Mode", "y",
        Dap::PropertyGetMode,
        Dap::PropertySetMode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("ModeRange", "a{sv}",
        Dap::PropertyGetModeRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("SpeakerPresenceMask", "t",
        Dap::PropertyGetSpeakerPresenceMask,
        Dap::PropertySetSpeakerPresenceMask, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("SpeakerPresenceMaskRange", "a{sv}",
        Dap::PropertyGetSpeakerPresenceMaskRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("VirtualizationMode", "y",
        Dap::PropertyGetVirtualizationMode,
        Dap::PropertySetVirtualizationMode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("VirtualizationModeRange", "a{sv}",
        Dap::PropertyGetVirtualizationModeRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("FrontSpeakerAngle", "y",
        Dap::PropertyGetFrontSpeakerAngle,
        Dap::PropertySetFrontSpeakerAngle, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("FrontSpeakerAngleRange", "a{sv}",
        Dap::PropertyGetFrontSpeakerAngleRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("SurroundSpeakerAngle", "y",
        Dap::PropertyGetSurroundSpeakerAngle,
        Dap::PropertySetSurroundSpeakerAngle, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("SurroundSpeakerAngleRange", "a{sv}",
        Dap::PropertyGetSurroundSpeakerAngleRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("RearSurroundSpeaker", "y",
        Dap::PropertyGetRearSurroundSpeaker,
        Dap::PropertySetRearSurroundSpeaker, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("RearSurroundSpeakerRange", "a{sv}",
        Dap::PropertyGetRearSurroundSpeakerRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("HeightSpeakerAngle", "y",
        Dap::PropertyGetHeightSpeakerAngle,
        Dap::PropertySetHeightSpeakerAngle, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("HeightSpeakerAngleRange", "a{sv}",
        Dap::PropertyGetHeightSpeakerAngleRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("RearHeightSpeakerAngle", "y",
        Dap::PropertyGetRearHeightSpeakerAngle,
        Dap::PropertySetRearHeightSpeakerAngle, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("RearHeightSpeakerAngleRange", "a{sv}",
        Dap::PropertyGetRearHeightSpeakerAngleRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("HeightFilterEn", "b",
        Dap::PropertyGetHeightFilterEn,
        Dap::PropertySetHeightFilterEn, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VolLevelerEnable", "b",
        Dap::PropertyGetVolLevelerEnable,
        Dap::PropertySetVolLevelerEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("UpmixEnable", "b",
        Dap::PropertyGetUpmixEnable,
        Dap::PropertySetUpmixEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Vmcal", "d",
        Dap::PropertyGetVmcal,
        Dap::PropertySetVmcal, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("VmcalRange", "a{sv}",
        Dap::PropertyGetVmcalRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("XmlFile", "s",
        Dap::PropertyGetXmlFile,
        Dap::PropertySetXmlFile, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("IntelligentEqEnable", "b",
        Dap::PropertyGetIntelligentEqEnable,
        Dap::PropertySetIntelligentEqEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("IntelligentEqNumber", "y",
        Dap::PropertyGetIntelligentEqNumber,
        Dap::PropertySetIntelligentEqNumber, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("IntelligentEqNumberRange", "a{sv}",
        Dap::PropertyGetIntelligentEqNumberRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("IntelligentEqAmount", "y",
        Dap::PropertyGetIntelligentEqAmount,
        Dap::PropertySetIntelligentEqAmount, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("IntelligentEqAmountRange", "a{sv}",
        Dap::PropertyGetIntelligentEqAmountRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("VolLevelerAmount", "y",
        Dap::PropertyGetVolLevelerAmount,
        Dap::PropertySetVolLevelerAmount, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("VolLevelerAmountRange", "a{sv}",
        Dap::PropertyGetVolLevelerAmountRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("VolLevelerInTarget", "i",
        Dap::PropertyGetVolLevelerInTarget,
        Dap::PropertySetVolLevelerInTarget, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("VolLevelerInTargetRange", "a{sv}",
        Dap::PropertyGetVolLevelerInTargetRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("VolLevelerOutTarget", "i",
        Dap::PropertyGetVolLevelerOutTarget,
        Dap::PropertySetVolLevelerOutTarget, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("VolLevelerOutTargetRange", "a{sv}",
        Dap::PropertyGetVolLevelerOutTargetRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("GraphicEqEnable", "b",
        Dap::PropertyGetGraphicEqEnable,
        Dap::PropertySetGraphicEqEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DialogueEnhancerEnable", "b",
        Dap::PropertyGetDialogueEnhancerEnable,
        Dap::PropertySetDialogueEnhancerEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DialogueEnhancerAmount", "y",
        Dap::PropertyGetDialogueEnhancerAmount,
        Dap::PropertySetDialogueEnhancerAmount, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("DialogueEnhancerAmountRange", "a{sv}",
        Dap::PropertyGetDialogueEnhancerAmountRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("DialogueEnhancerDucking", "y",
        Dap::PropertyGetDialogueEnhancerDucking,
        Dap::PropertySetDialogueEnhancerDucking, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("DialogueEnhancerDuckingRange", "a{sv}",
        Dap::PropertyGetDialogueEnhancerDuckingRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("SurroundBoost", "y",
        Dap::PropertyGetSurroundBoost,
        Dap::PropertySetSurroundBoost, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("SurroundBoostRange", "a{sv}",
        Dap::PropertyGetSurroundBoostRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("CenterSpread", "b",
        Dap::PropertyGetCenterSpread,
        Dap::PropertySetCenterSpread, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DialogEnhancerEnable", "b",
        Dap::PropertyGetDialogEnhancerEnable,
        Dap::PropertySetDialogEnhancerEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MiVolLevelerEnable", "b",
        Dap::PropertyGetMiVolLevelerEnable,
        Dap::PropertySetMiVolLevelerEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("IntEqEnable", "b",
        Dap::PropertyGetIntEqEnable,
        Dap::PropertySetIntEqEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("SurroundCompressorEnable", "b",
        Dap::PropertyGetSurroundCompressorEnable,
        Dap::PropertySetSurroundCompressorEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VolumeModelerEnable", "b",
        Dap::PropertyGetVolumeModelerEnable,
        Dap::PropertySetVolumeModelerEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VolumeMaxBoost", "i",
        Dap::PropertyGetVolumeMaxBoost,
        Dap::PropertySetVolumeMaxBoost, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("VolumeMaxBoostRange", "a{sv}",
        Dap::PropertyGetVolumeMaxBoostRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BassExtractionEnable", "b",
        Dap::PropertyGetBassExtractionEnable,
        Dap::PropertySetBassExtractionEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassLfeGain", "i",
        Dap::PropertyGetBassLfeGain,
        Dap::PropertySetBassLfeGain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassLfeGainRange", "a{sv}",
        Dap::PropertyGetBassLfeGainRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BassCutoffFreq", "i",
        Dap::PropertyGetBassCutoffFreq,
        Dap::PropertySetBassCutoffFreq, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassCutoffFreqRange", "a{sv}",
        Dap::PropertyGetBassCutoffFreqRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BassEnhancementEnable", "b",
        Dap::PropertyGetBassEnhancementEnable,
        Dap::PropertySetBassEnhancementEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassEnhancementBoost", "i",
        Dap::PropertyGetBassEnhancementBoost,
        Dap::PropertySetBassEnhancementBoost, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassEnhancementBoostRange", "a{sv}",
        Dap::PropertyGetBassEnhancementBoostRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BassEnhancementCutoffFreq", "i",
        Dap::PropertyGetBassEnhancementCutoffFreq,
        Dap::PropertySetBassEnhancementCutoffFreq, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassEnhancementCutoffFreqRange", "a{sv}",
        Dap::PropertyGetBassEnhancementCutoffFreqRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BassEnhancementWidth", "i",
        Dap::PropertyGetBassEnhancementWidth,
        Dap::PropertySetBassEnhancementWidth, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassEnhancementWidthRange", "a{sv}",
        Dap::PropertyGetBassEnhancementWidthRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("PreGain", "i",
        Dap::PropertyGetPreGain,
        Dap::PropertySetPreGain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("PreGainRange", "a{sv}",
        Dap::PropertyGetPreGainRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("PostGain", "i",
        Dap::PropertyGetPostGain,
        Dap::PropertySetPostGain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("PostGainRange", "a{sv}",
        Dap::PropertyGetPostGainRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("SystemGain", "i",
        Dap::PropertyGetSystemGain,
        Dap::PropertySetSystemGain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("SystemGainRange", "a{sv}",
        Dap::PropertyGetSystemGainRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("CalibrationBoost", "y",
        Dap::PropertyGetCalibrationBoost,
        Dap::PropertySetCalibrationBoost, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("CalibrationBoostRange", "a{sv}",
        Dap::PropertyGetCalibrationBoostRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AudioRegulatorEnable", "b",
        Dap::PropertyGetAudioRegulatorEnable,
        Dap::PropertySetAudioRegulatorEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("RegulatorSpeakerDistortionEnable", "b",
        Dap::PropertyGetRegulatorSpeakerDistortionEnable,
        Dap::PropertySetRegulatorSpeakerDistortionEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("RegulatorRelaxationAmount", "y",
        Dap::PropertyGetRegulatorRelaxationAmount,
        Dap::PropertySetRegulatorRelaxationAmount, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("RegulatorRelaxationAmountRange", "a{sv}",
        Dap::PropertyGetRegulatorRelaxationAmountRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("RegulatorTimbrePreservation", "y",
        Dap::PropertyGetRegulatorTimbrePreservation,
        Dap::PropertySetRegulatorTimbrePreservation, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("RegulatorTimbrePreservationRange", "a{sv}",
        Dap::PropertyGetRegulatorTimbrePreservationRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("VlampEn", "b",
        Dap::PropertyGetVlampEn,
        Dap::PropertySetVlampEn, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("EndpointName", "s",
        Dap::PropertyGetEndpointName,
        Dap::PropertySetEndpointName, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MediaIntelligenceEnable", "b",
        Dap::PropertyGetMediaIntelligenceEnable,
        Dap::PropertySetMediaIntelligenceEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VirtDedCenterEnable", "b",
        Dap::PropertyGetVirtDedCenterEnable,
        Dap::PropertySetVirtDedCenterEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("ProcessChannelGains", "s",
        Dap::PropertyGetProcessChannelGains,
        Dap::PropertySetProcessChannelGains, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("ActiveMixEnable", "b",
        Dap::PropertyGetActiveMixEnable,
        Dap::PropertySetActiveMixEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DlbMusicAppEn", "b",
        Dap::PropertyGetDlbMusicAppEn,
        Dap::PropertySetDlbMusicAppEn, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_VTABLE_END};

Dap::Dap(EffectsController *effect_controller)
    : effect_controller_{effect_controller} {
    ADK_LOG_DEBUG("Line %d %s", __LINE__, __func__);

    // Set default values for all dbus properties
    mode_ = 3;
    mode_range_.min = 0;
    mode_range_.max = 11;
    speaker_presence_mask_ = 1039;
    speaker_presence_mask_range_.min = 1;
    speaker_presence_mask_range_.max = 524304;
    virtualization_mode_ = 1;
    virtualization_mode_range_.min = 0;
    virtualization_mode_range_.max = 2;
    front_speaker_angle_ = 15;
    front_speaker_angle_range_.min = 0;
    front_speaker_angle_range_.max = 30;
    surround_speaker_angle_ = 30;
    surround_speaker_angle_range_.min = 0;
    surround_speaker_angle_range_.max = 30;
    rear_surround_speaker_ = 0;
    rear_surround_speaker_range_.min = 0;
    rear_surround_speaker_range_.max = 30;
    height_speaker_angle_ = 15;
    height_speaker_angle_range_.min = 0;
    height_speaker_angle_range_.max = 30;
    rear_height_speaker_angle_ = 0;
    rear_height_speaker_angle_range_.min = 0;
    rear_height_speaker_angle_range_.max = 30;
    height_filter_en_ = 1;
    vol_leveler_enable_ = 0;
    upmix_enable_ = 1;
    vmcal_ = 0;
    vmcal_range_.min = -320.00;
    vmcal_range_.max = 320.00;
    xml_file_ = "";
    intelligent_eq_enable_ = 0;
    intelligent_eq_number_ = 10;
    intelligent_eq_number_range_.min = 0;
    intelligent_eq_number_range_.max = 255;
    intelligent_eq_amount_ = 0;
    intelligent_eq_amount_range_.min = 0;
    intelligent_eq_amount_range_.max = 255;
    vol_leveler_amount_ = 0;
    vol_leveler_amount_range_.min = 0;
    vol_leveler_amount_range_.max = 255;
    vol_leveler_in_target_ = -496;
    vol_leveler_in_target_range_.min = -2147483648;
    vol_leveler_in_target_range_.max = 2147483647;
    vol_leveler_out_target_ = -496;
    vol_leveler_out_target_range_.min = -2147483648;
    vol_leveler_out_target_range_.max = 2147483647;
    graphic_eq_enable_ = 0;
    dialogue_enhancer_enable_ = 0;
    dialogue_enhancer_amount_ = 0;
    dialogue_enhancer_amount_range_.min = 0;
    dialogue_enhancer_amount_range_.max = 255;
    dialogue_enhancer_ducking_ = 0;
    dialogue_enhancer_ducking_range_.min = 0;
    dialogue_enhancer_ducking_range_.max = 255;
    surround_boost_ = 0;
    surround_boost_range_.min = 0;
    surround_boost_range_.max = 96;
    center_spread_ = 0;
    dialog_enhancer_enable_ = 0;
    mi_vol_leveler_enable_ = 0;
    int_eq_enable_ = 0;
    surround_compressor_enable_ = 1;
    volume_modeler_enable_ = 0;
    volume_max_boost_ = 0;
    volume_max_boost_range_.min = 0;
    volume_max_boost_range_.max = 192;
    bass_extraction_enable_ = 1;
    bass_lfe_gain_ = 0;
    bass_lfe_gain_range_.min = -36;
    bass_lfe_gain_range_.max = 0;
    bass_cutoff_freq_ = 200;
    bass_cutoff_freq_range_.min = 0;
    bass_cutoff_freq_range_.max = 500;
    bass_enhancement_enable_ = 0;
    bass_enhancement_boost_ = 0;
    bass_enhancement_boost_range_.min = -2147483648;
    bass_enhancement_boost_range_.max = 2147483647;
    bass_enhancement_cutoff_freq_ = 0;
    bass_enhancement_cutoff_freq_range_.min = 0;
    bass_enhancement_cutoff_freq_range_.max = 500;
    bass_enhancement_width_ = 0;
    bass_enhancement_width_range_.min = -2147483648;
    bass_enhancement_width_range_.max = 2147483647;
    pre_gain_ = 0;
    pre_gain_range_.min = -2080;
    pre_gain_range_.max = 480;
    post_gain_ = 0;
    post_gain_range_.min = -2080;
    post_gain_range_.max = 480;
    system_gain_ = 0;
    system_gain_range_.min = -2080;
    system_gain_range_.max = 480;
    calibration_boost_ = 0;
    calibration_boost_range_.min = 0;
    calibration_boost_range_.max = 192;
    audio_regulator_enable_ = 0;
    regulator_speaker_distortion_enable_ = 0;
    regulator_relaxation_amount_ = 96;
    regulator_relaxation_amount_range_.min = 0;
    regulator_relaxation_amount_range_.max = 255;
    regulator_timbre_preservation_ = 16;
    regulator_timbre_preservation_range_.min = 0;
    regulator_timbre_preservation_range_.max = 255;
    vlamp_en_ = 0;
    endpoint_name_ = "";
    media_intelligence_enable_ = 0;
    virt_dedicated_center_enable_ = 0;
    process_channel_gains_ = "";
    active_mix_enable_ = 0;
    dlb_dap_music_profile_ = 0;
}

void Dap::EmitChange(const char property_name[], int &r) {
    if (effect_controller_->GetDbusConn()) {
        r = sd_bus_emit_properties_changed(effect_controller_->GetDbusConn(),
            kDapDbusObjPath,
            kDapDbusIfName, property_name,
            NULL);
        if (r < 0) {
            ADK_LOG_ERROR("Dap::%s, Failed to emit for property %s, error %d - %s",
                __func__, property_name, r, strerror(-r));
        }
    }
}

int Dap::Init() {
    ADK_LOG_DEBUG("Line %d %s", __LINE__, __func__);
    // registering vtable with bus
    int r = 0;

    if (effect_controller_->GetDbusConn()) {
        r = sd_bus_add_object_vtable(effect_controller_->GetDbusConn(), NULL,
            kDapDbusObjPath,  // object path
            kDapDbusIfName,   // interface name
            dap_dbus_vtable_, this);

        if (r < 0) {
            ADK_LOG_ERROR("Line %d Dap::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("VTable creation failed\n ");
            return r;
        }
        ADK_LOG_DEBUG("Dap::%s VTable creation success \n", __func__);
        InitPropertiesFromDB();
        r = sd_bus_emit_object_added(effect_controller_->GetDbusConn(), kDapDbusObjPath);
        if (r < 0) {
            ADK_LOG_ERROR("Line %d Dap::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("Object added emission failed\n ");
        }
    }
    return r;
}

void Dap::InitPropertiesFromDB() {
    int value_int;
    double value_double;
    std::string value_str;
    bool value_bool;
    int r;

    if (effect_controller_->LoadFromDB(kDpMode, value_int)) {
        if (effect_controller_->InRange(mode_range_, value_int) == 0) {
            mode_ = static_cast<uint8_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpSpeakerPresenceMask, value_int)) {
        if (effect_controller_->InRange(speaker_presence_mask_range_, value_int) == 0) {
            speaker_presence_mask_ = static_cast<uint64_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpVirtualizationMode, value_int)) {
        if (effect_controller_->InRange(virtualization_mode_range_, value_int) == 0) {
            virtualization_mode_ = static_cast<uint8_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpFrontSpeakerAngle, value_int)) {
        if (effect_controller_->InRange(front_speaker_angle_range_, value_int) == 0) {
            front_speaker_angle_ = static_cast<uint8_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpSurroundSpeakerAngle, value_int)) {
        if (effect_controller_->InRange(surround_speaker_angle_range_, value_int) == 0) {
            surround_speaker_angle_ = static_cast<uint8_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpRearSurroundSpeaker, value_int)) {
        if (effect_controller_->InRange(rear_surround_speaker_range_, value_int) == 0) {
            rear_surround_speaker_ = static_cast<uint8_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpHeightSpeakerAngle, value_int)) {
        if (effect_controller_->InRange(height_speaker_angle_range_, value_int) == 0) {
            height_speaker_angle_ = static_cast<uint8_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpRearHeightSpeakerAngle, value_int)) {
        if (effect_controller_->InRange(rear_height_speaker_angle_range_, value_int) == 0) {
            rear_height_speaker_angle_ = static_cast<uint8_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpHeightFilterEn, value_bool)) {
        height_filter_en_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpVolLevelerEnable, value_bool)) {
        vol_leveler_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpUpmixEnable, value_bool)) {
        upmix_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpVmcal, value_double)) {
        if (effect_controller_->InRange(vmcal_range_, value_double) == 0) {
            vmcal_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kDpXmlFile, value_str)) {
        xml_file_ = value_str;
    }
    if (effect_controller_->LoadFromDB(kDpIntelligentEqEnable, value_bool)) {
        intelligent_eq_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpIntelligentEqNumber, value_int)) {
        if (effect_controller_->InRange(intelligent_eq_number_range_, value_int) == 0) {
            intelligent_eq_number_ = static_cast<uint8_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpIntelligentEqAmount, value_int)) {
        if (effect_controller_->InRange(intelligent_eq_amount_range_, value_int) == 0) {
            intelligent_eq_amount_ = static_cast<uint8_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpVolLevelerAmount, value_int)) {
        if (effect_controller_->InRange(vol_leveler_amount_range_, value_int) == 0) {
            vol_leveler_amount_ = static_cast<uint8_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpVolLevelerInTarget, value_int)) {
        if (effect_controller_->InRange(vol_leveler_in_target_range_, value_int) == 0) {
            vol_leveler_in_target_ = static_cast<int32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpVolLevelerOutTarget, value_int)) {
        if (effect_controller_->InRange(vol_leveler_out_target_range_, value_int) == 0) {
            vol_leveler_out_target_ = static_cast<int32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpGraphicEqEnable, value_bool)) {
        graphic_eq_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpDialogueEnhancerEnable, value_bool)) {
        dialogue_enhancer_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpDialogueEnhancerAmount, value_int)) {
        if (effect_controller_->InRange(dialogue_enhancer_amount_range_, value_int) == 0) {
            dialogue_enhancer_amount_ = static_cast<uint8_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpDialogueEnhancerDucking, value_int)) {
        if (effect_controller_->InRange(dialogue_enhancer_ducking_range_, value_int) == 0) {
            dialogue_enhancer_ducking_ = static_cast<uint8_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpSurroundBoost, value_int)) {
        if (effect_controller_->InRange(surround_boost_range_, value_int) == 0) {
            surround_boost_ = static_cast<uint8_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpCenterSpread, value_bool)) {
        center_spread_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpDialogEnhancerEnable, value_bool)) {
        dialog_enhancer_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpMiVolLevelerEnable, value_bool)) {
        mi_vol_leveler_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpIntEqEnable, value_bool)) {
        int_eq_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpSurroundCompressorEnable, value_bool)) {
        surround_compressor_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpVolumeModelerEnable, value_bool)) {
        volume_modeler_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpVolumeMaxBoost, value_int)) {
        if (effect_controller_->InRange(volume_max_boost_range_, value_int) == 0) {
            volume_max_boost_ = static_cast<int32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpBassExtractionEnable, value_bool)) {
        bass_extraction_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpBassLfeGain, value_int)) {
        if (effect_controller_->InRange(bass_lfe_gain_range_, value_int) == 0) {
            bass_lfe_gain_ = static_cast<int32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpBassCutoffFreq, value_int)) {
        if (effect_controller_->InRange(bass_cutoff_freq_range_, value_int) == 0) {
            bass_cutoff_freq_ = static_cast<int32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpBassEnhancementEnable, value_bool)) {
        bass_enhancement_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpBassEnhancementBoost, value_int)) {
        if (effect_controller_->InRange(bass_enhancement_boost_range_, value_int) == 0) {
            bass_enhancement_boost_ = static_cast<int32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpBassEnhancementCutoffFreq, value_int)) {
        if (effect_controller_->InRange(bass_enhancement_cutoff_freq_range_, value_int) == 0) {
            bass_enhancement_cutoff_freq_ = static_cast<int32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpBassEnhancementWidth, value_int)) {
        if (effect_controller_->InRange(bass_enhancement_width_range_, value_int) == 0) {
            bass_enhancement_width_ = static_cast<int32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpPreGain, value_int)) {
        if (effect_controller_->InRange(pre_gain_range_, value_int) == 0) {
            pre_gain_ = static_cast<int32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpPostGain, value_int)) {
        if (effect_controller_->InRange(post_gain_range_, value_int) == 0) {
            post_gain_ = static_cast<int32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpSystemGain, value_int)) {
        if (effect_controller_->InRange(system_gain_range_, value_int) == 0) {
            system_gain_ = static_cast<int32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpCalibrationBoost, value_int)) {
        if (effect_controller_->InRange(calibration_boost_range_, value_int) == 0) {
            calibration_boost_ = static_cast<uint8_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpAudioRegulatorEnable, value_bool)) {
        audio_regulator_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpRegulatorSpeakerDistortionEnable, value_bool)) {
        regulator_speaker_distortion_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpRegulatorRelaxationAmount, value_int)) {
        if (effect_controller_->InRange(regulator_relaxation_amount_range_, value_int) == 0) {
            regulator_relaxation_amount_ = static_cast<uint8_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpRegulatorTimbrePreservation, value_int)) {
        if (effect_controller_->InRange(regulator_timbre_preservation_range_, value_int) == 0) {
            regulator_timbre_preservation_ = static_cast<uint8_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDpVlampEn, value_bool)) {
        vlamp_en_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpEndpointName, value_str)) {
        endpoint_name_ = value_str;
    }
    if (effect_controller_->LoadFromDB(kDpMediaIntelligenceEnable, value_bool)) {
        media_intelligence_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpVirtDedCenterEnable, value_bool)) {
        virt_dedicated_center_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpProcessChannelGains, value_str)) {
        process_channel_gains_ = value_str;
    }
    if (effect_controller_->LoadFromDB(kDpActiveMixEnable, value_bool)) {
        active_mix_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kDpDlbMusicAppEn, value_bool)) {
        dlb_dap_music_profile_ = static_cast<uint32_t>(value_bool);
    }
}

int Dap::PropertyGetMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "y", dp->mode_);
}

int Dap::PropertySetMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t mode;
    int r = 0;
    r = sd_bus_message_read(reply, "y", &mode);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->mode_range_, mode) == 0) {
        dp->effect_controller_->SaveToDB(kDpMode, static_cast<int>(mode));
        dp->mode_ = mode;
        dp->EmitChange("Mode", r);
    }
    return r;
}
int Dap::PropertyGetModeRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->mode_range_.min,
        "Max", "y", dp->mode_range_.max);
}

int Dap::PropertyGetSpeakerPresenceMask(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "t", dp->speaker_presence_mask_);
}

int Dap::PropertySetSpeakerPresenceMask(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint64_t speaker_presence_mask;
    int r = 0;
    r = sd_bus_message_read(reply, "t", &speaker_presence_mask);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->speaker_presence_mask_range_, speaker_presence_mask) == 0) {
        dp->effect_controller_->SaveToDB(kDpSpeakerPresenceMask, static_cast<int>(speaker_presence_mask));
        dp->speaker_presence_mask_ = speaker_presence_mask;
        dp->EmitChange("SpeakerPresenceMask", r);
    }
    return r;
}
int Dap::PropertyGetSpeakerPresenceMaskRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "t", dp->speaker_presence_mask_range_.min,
        "Max", "t", dp->speaker_presence_mask_range_.max);
}

int Dap::PropertyGetVirtualizationMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "y", dp->virtualization_mode_);
}

int Dap::PropertySetVirtualizationMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t virtualization_mode;
    int r = 0;
    r = sd_bus_message_read(reply, "y", &virtualization_mode);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->virtualization_mode_range_, virtualization_mode) == 0) {
        dp->effect_controller_->SaveToDB(kDpVirtualizationMode, static_cast<int>(virtualization_mode));
        dp->virtualization_mode_ = virtualization_mode;
        dp->EmitChange("VirtualizationMode", r);
    }
    return r;
}
int Dap::PropertyGetVirtualizationModeRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->virtualization_mode_range_.min,
        "Max", "y", dp->virtualization_mode_range_.max);
}

int Dap::PropertyGetFrontSpeakerAngle(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "y", dp->front_speaker_angle_);
}

int Dap::PropertySetFrontSpeakerAngle(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t front_speaker_angle;
    int r = 0;
    r = sd_bus_message_read(reply, "y", &front_speaker_angle);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->front_speaker_angle_range_, front_speaker_angle) == 0) {
        dp->effect_controller_->SaveToDB(kDpFrontSpeakerAngle, static_cast<int>(front_speaker_angle));
        dp->front_speaker_angle_ = front_speaker_angle;
        dp->EmitChange("FrontSpeakerAngle", r);
    }
    return r;
}
int Dap::PropertyGetFrontSpeakerAngleRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->front_speaker_angle_range_.min,
        "Max", "y", dp->front_speaker_angle_range_.max);
}

int Dap::PropertyGetSurroundSpeakerAngle(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "y", dp->surround_speaker_angle_);
}

int Dap::PropertySetSurroundSpeakerAngle(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t surround_speaker_angle;
    int r = 0;
    r = sd_bus_message_read(reply, "y", &surround_speaker_angle);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->surround_speaker_angle_range_, surround_speaker_angle) == 0) {
        dp->effect_controller_->SaveToDB(kDpSurroundSpeakerAngle, static_cast<int>(surround_speaker_angle));
        dp->surround_speaker_angle_ = surround_speaker_angle;
        dp->EmitChange("SurroundSpeakerAngle", r);
    }
    return r;
}
int Dap::PropertyGetSurroundSpeakerAngleRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->surround_speaker_angle_range_.min,
        "Max", "y", dp->surround_speaker_angle_range_.max);
}

int Dap::PropertyGetRearSurroundSpeaker(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "y", dp->rear_surround_speaker_);
}

int Dap::PropertySetRearSurroundSpeaker(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t rear_surround_speaker;
    int r = 0;
    r = sd_bus_message_read(reply, "y", &rear_surround_speaker);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->rear_surround_speaker_range_, rear_surround_speaker) == 0) {
        dp->effect_controller_->SaveToDB(kDpRearSurroundSpeaker, static_cast<int>(rear_surround_speaker));
        dp->rear_surround_speaker_ = rear_surround_speaker;
        dp->EmitChange("RearSurroundSpeaker", r);
    }
    return r;
}
int Dap::PropertyGetRearSurroundSpeakerRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->rear_surround_speaker_range_.min,
        "Max", "y", dp->rear_surround_speaker_range_.max);
}

int Dap::PropertyGetHeightSpeakerAngle(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "y", dp->height_speaker_angle_);
}

int Dap::PropertySetHeightSpeakerAngle(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t height_speaker_angle;
    int r = 0;
    r = sd_bus_message_read(reply, "y", &height_speaker_angle);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->height_speaker_angle_range_, height_speaker_angle) == 0) {
        dp->effect_controller_->SaveToDB(kDpHeightSpeakerAngle, static_cast<int>(height_speaker_angle));
        dp->height_speaker_angle_ = height_speaker_angle;
        dp->EmitChange("HeightSpeakerAngle", r);
    }
    return r;
}
int Dap::PropertyGetHeightSpeakerAngleRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->height_speaker_angle_range_.min,
        "Max", "y", dp->height_speaker_angle_range_.max);
}

int Dap::PropertyGetRearHeightSpeakerAngle(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "y", dp->rear_height_speaker_angle_);
}

int Dap::PropertySetRearHeightSpeakerAngle(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t rear_height_speaker_angle;
    int r = 0;
    r = sd_bus_message_read(reply, "y", &rear_height_speaker_angle);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->rear_height_speaker_angle_range_, rear_height_speaker_angle) == 0) {
        dp->effect_controller_->SaveToDB(kDpRearHeightSpeakerAngle, static_cast<int>(rear_height_speaker_angle));
        dp->rear_height_speaker_angle_ = rear_height_speaker_angle;
        dp->EmitChange("RearHeightSpeakerAngle", r);
    }
    return r;
}
int Dap::PropertyGetRearHeightSpeakerAngleRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->rear_height_speaker_angle_range_.min,
        "Max", "y", dp->rear_height_speaker_angle_range_.max);
}

int Dap::PropertyGetHeightFilterEn(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->height_filter_en_);
}

int Dap::PropertySetHeightFilterEn(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t height_filter_en;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &height_filter_en);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpHeightFilterEn, static_cast<bool>(height_filter_en));
    dp->height_filter_en_ = height_filter_en;
    dp->EmitChange("HeightFilterEn", r);
    return r;
}
int Dap::PropertyGetVolLevelerEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->vol_leveler_enable_);
}

int Dap::PropertySetVolLevelerEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t vol_leveler_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &vol_leveler_enable);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpVolLevelerEnable, static_cast<bool>(vol_leveler_enable));
    dp->vol_leveler_enable_ = vol_leveler_enable;
    dp->EmitChange("VolLevelerEnable", r);
    return r;
}
int Dap::PropertyGetUpmixEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->upmix_enable_);
}

int Dap::PropertySetUpmixEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t upmix_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &upmix_enable);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpUpmixEnable, static_cast<bool>(upmix_enable));
    dp->upmix_enable_ = upmix_enable;
    dp->EmitChange("UpmixEnable", r);
    return r;
}
int Dap::PropertyGetVmcal(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "d", dp->vmcal_);
}

int Dap::PropertySetVmcal(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    double vmcal;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &vmcal);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->vmcal_range_, vmcal) == 0) {
        dp->effect_controller_->SaveToDB(kDpVmcal, static_cast<double>(vmcal));
        dp->vmcal_ = vmcal;
        dp->EmitChange("Vmcal", r);
    }
    return r;
}
int Dap::PropertyGetVmcalRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", dp->vmcal_range_.min,
        "Max", "d", dp->vmcal_range_.max);
}

int Dap::PropertyGetXmlFile(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "s", dp->xml_file_.c_str());
}

int Dap::PropertySetXmlFile(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    char *xml_file;
    int r = 0;
    r = sd_bus_message_read(reply, "s", &xml_file);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpXmlFile, static_cast<std::string>(xml_file));
    dp->xml_file_ = static_cast<std::string>(xml_file);
    dp->EmitChange("XmlFile", r);
    return r;
}
int Dap::PropertyGetIntelligentEqEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->intelligent_eq_enable_);
}

int Dap::PropertySetIntelligentEqEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t intelligent_eq_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &intelligent_eq_enable);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpIntelligentEqEnable, static_cast<bool>(intelligent_eq_enable));
    dp->intelligent_eq_enable_ = intelligent_eq_enable;
    dp->EmitChange("IntelligentEqEnable", r);
    return r;
}
int Dap::PropertyGetIntelligentEqNumber(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "y", dp->intelligent_eq_number_);
}

int Dap::PropertySetIntelligentEqNumber(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t intelligent_eq_number;
    int r = 0;
    r = sd_bus_message_read(reply, "y", &intelligent_eq_number);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->intelligent_eq_number_range_, intelligent_eq_number) == 0) {
        dp->effect_controller_->SaveToDB(kDpIntelligentEqNumber, static_cast<int>(intelligent_eq_number));
        dp->intelligent_eq_number_ = intelligent_eq_number;
        dp->EmitChange("IntelligentEqNumber", r);
    }
    return r;
}
int Dap::PropertyGetIntelligentEqNumberRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->intelligent_eq_number_range_.min,
        "Max", "y", dp->intelligent_eq_number_range_.max);
}

int Dap::PropertyGetIntelligentEqAmount(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "y", dp->intelligent_eq_amount_);
}

int Dap::PropertySetIntelligentEqAmount(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t intelligent_eq_amount;
    int r = 0;
    r = sd_bus_message_read(reply, "y", &intelligent_eq_amount);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->intelligent_eq_amount_range_, intelligent_eq_amount) == 0) {
        dp->effect_controller_->SaveToDB(kDpIntelligentEqAmount, static_cast<int>(intelligent_eq_amount));
        dp->intelligent_eq_amount_ = intelligent_eq_amount;
        dp->EmitChange("IntelligentEqAmount", r);
    }
    return r;
}
int Dap::PropertyGetIntelligentEqAmountRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->intelligent_eq_amount_range_.min,
        "Max", "y", dp->intelligent_eq_amount_range_.max);
}

int Dap::PropertyGetVolLevelerAmount(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "y", dp->vol_leveler_amount_);
}

int Dap::PropertySetVolLevelerAmount(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t vol_leveler_amount;
    int r = 0;
    r = sd_bus_message_read(reply, "y", &vol_leveler_amount);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->vol_leveler_amount_range_, vol_leveler_amount) == 0) {
        dp->effect_controller_->SaveToDB(kDpVolLevelerAmount, static_cast<int>(vol_leveler_amount));
        dp->vol_leveler_amount_ = vol_leveler_amount;
        dp->EmitChange("VolLevelerAmount", r);
    }
    return r;
}
int Dap::PropertyGetVolLevelerAmountRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->vol_leveler_amount_range_.min,
        "Max", "y", dp->vol_leveler_amount_range_.max);
}

int Dap::PropertyGetVolLevelerInTarget(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "i", dp->vol_leveler_in_target_);
}

int Dap::PropertySetVolLevelerInTarget(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t vol_leveler_in_target;
    int r = 0;
    r = sd_bus_message_read(reply, "i", &vol_leveler_in_target);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->vol_leveler_in_target_range_, vol_leveler_in_target) == 0) {
        dp->effect_controller_->SaveToDB(kDpVolLevelerInTarget, static_cast<int>(vol_leveler_in_target));
        dp->vol_leveler_in_target_ = vol_leveler_in_target;
        dp->EmitChange("VolLevelerInTarget", r);
    }
    return r;
}
int Dap::PropertyGetVolLevelerInTargetRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->vol_leveler_in_target_range_.min,
        "Max", "i", dp->vol_leveler_in_target_range_.max);
}

int Dap::PropertyGetVolLevelerOutTarget(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "i", dp->vol_leveler_out_target_);
}

int Dap::PropertySetVolLevelerOutTarget(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t vol_leveler_out_target;
    int r = 0;
    r = sd_bus_message_read(reply, "i", &vol_leveler_out_target);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->vol_leveler_out_target_range_, vol_leveler_out_target) == 0) {
        dp->effect_controller_->SaveToDB(kDpVolLevelerOutTarget, static_cast<int>(vol_leveler_out_target));
        dp->vol_leveler_out_target_ = vol_leveler_out_target;
        dp->EmitChange("VolLevelerOutTarget", r);
    }
    return r;
}
int Dap::PropertyGetVolLevelerOutTargetRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->vol_leveler_out_target_range_.min,
        "Max", "i", dp->vol_leveler_out_target_range_.max);
}

int Dap::PropertyGetGraphicEqEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->graphic_eq_enable_);
}

int Dap::PropertySetGraphicEqEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t graphic_eq_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &graphic_eq_enable);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpGraphicEqEnable, static_cast<bool>(graphic_eq_enable));
    dp->graphic_eq_enable_ = graphic_eq_enable;
    dp->EmitChange("GraphicEqEnable", r);
    return r;
}
int Dap::PropertyGetDialogueEnhancerEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->dialogue_enhancer_enable_);
}

int Dap::PropertySetDialogueEnhancerEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t dialogue_enhancer_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &dialogue_enhancer_enable);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpDialogueEnhancerEnable, static_cast<bool>(dialogue_enhancer_enable));
    dp->dialogue_enhancer_enable_ = dialogue_enhancer_enable;
    dp->EmitChange("DialogueEnhancerEnable", r);
    return r;
}
int Dap::PropertyGetDialogueEnhancerAmount(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "y", dp->dialogue_enhancer_amount_);
}

int Dap::PropertySetDialogueEnhancerAmount(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t dialogue_enhancer_amount;
    int r = 0;
    r = sd_bus_message_read(reply, "y", &dialogue_enhancer_amount);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->dialogue_enhancer_amount_range_, dialogue_enhancer_amount) == 0) {
        dp->effect_controller_->SaveToDB(kDpDialogueEnhancerAmount, static_cast<int>(dialogue_enhancer_amount));
        dp->dialogue_enhancer_amount_ = dialogue_enhancer_amount;
        dp->EmitChange("DialogueEnhancerAmount", r);
    }
    return r;
}
int Dap::PropertyGetDialogueEnhancerAmountRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->dialogue_enhancer_amount_range_.min,
        "Max", "y", dp->dialogue_enhancer_amount_range_.max);
}

int Dap::PropertyGetDialogueEnhancerDucking(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "y", dp->dialogue_enhancer_ducking_);
}

int Dap::PropertySetDialogueEnhancerDucking(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t dialogue_enhancer_ducking;
    int r = 0;
    r = sd_bus_message_read(reply, "y", &dialogue_enhancer_ducking);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->dialogue_enhancer_ducking_range_, dialogue_enhancer_ducking) == 0) {
        dp->effect_controller_->SaveToDB(kDpDialogueEnhancerDucking, static_cast<int>(dialogue_enhancer_ducking));
        dp->dialogue_enhancer_ducking_ = dialogue_enhancer_ducking;
        dp->EmitChange("DialogueEnhancerDucking", r);
    }
    return r;
}
int Dap::PropertyGetDialogueEnhancerDuckingRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->dialogue_enhancer_ducking_range_.min,
        "Max", "y", dp->dialogue_enhancer_ducking_range_.max);
}

int Dap::PropertyGetSurroundBoost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "y", dp->surround_boost_);
}

int Dap::PropertySetSurroundBoost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t surround_boost;
    int r = 0;
    r = sd_bus_message_read(reply, "y", &surround_boost);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->surround_boost_range_, surround_boost) == 0) {
        dp->effect_controller_->SaveToDB(kDpSurroundBoost, static_cast<int>(surround_boost));
        dp->surround_boost_ = surround_boost;
        dp->EmitChange("SurroundBoost", r);
    }
    return r;
}
int Dap::PropertyGetSurroundBoostRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->surround_boost_range_.min,
        "Max", "y", dp->surround_boost_range_.max);
}

int Dap::PropertyGetCenterSpread(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->center_spread_);
}

int Dap::PropertySetCenterSpread(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t center_spread;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &center_spread);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpCenterSpread, static_cast<bool>(center_spread));
    dp->center_spread_ = center_spread;
    dp->EmitChange("CenterSpread", r);
    return r;
}
int Dap::PropertyGetDialogEnhancerEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->dialog_enhancer_enable_);
}

int Dap::PropertySetDialogEnhancerEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t dialog_enhancer_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &dialog_enhancer_enable);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpDialogEnhancerEnable, static_cast<bool>(dialog_enhancer_enable));
    dp->dialog_enhancer_enable_ = dialog_enhancer_enable;
    dp->EmitChange("DialogEnhancerEnable", r);
    return r;
}
int Dap::PropertyGetMiVolLevelerEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->mi_vol_leveler_enable_);
}

int Dap::PropertySetMiVolLevelerEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t mi_vol_leveler_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &mi_vol_leveler_enable);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpMiVolLevelerEnable, static_cast<bool>(mi_vol_leveler_enable));
    dp->mi_vol_leveler_enable_ = mi_vol_leveler_enable;
    dp->EmitChange("MiVolLevelerEnable", r);
    return r;
}
int Dap::PropertyGetIntEqEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->int_eq_enable_);
}

int Dap::PropertySetIntEqEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t int_eq_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &int_eq_enable);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpIntEqEnable, static_cast<bool>(int_eq_enable));
    dp->int_eq_enable_ = int_eq_enable;
    dp->EmitChange("IntEqEnable", r);
    return r;
}
int Dap::PropertyGetSurroundCompressorEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->surround_compressor_enable_);
}

int Dap::PropertySetSurroundCompressorEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t surround_compressor_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &surround_compressor_enable);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpSurroundCompressorEnable, static_cast<bool>(surround_compressor_enable));
    dp->surround_compressor_enable_ = surround_compressor_enable;
    dp->EmitChange("SurroundCompressorEnable", r);
    return r;
}
int Dap::PropertyGetVolumeModelerEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->volume_modeler_enable_);
}

int Dap::PropertySetVolumeModelerEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t volume_modeler_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &volume_modeler_enable);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpVolumeModelerEnable, static_cast<bool>(volume_modeler_enable));
    dp->volume_modeler_enable_ = volume_modeler_enable;
    dp->EmitChange("VolumeModelerEnable", r);
    return r;
}
int Dap::PropertyGetVolumeMaxBoost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "i", dp->volume_max_boost_);
}

int Dap::PropertySetVolumeMaxBoost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t volume_max_boost;
    int r = 0;
    r = sd_bus_message_read(reply, "i", &volume_max_boost);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->volume_max_boost_range_, volume_max_boost) == 0) {
        dp->effect_controller_->SaveToDB(kDpVolumeMaxBoost, static_cast<int>(volume_max_boost));
        dp->volume_max_boost_ = volume_max_boost;
        dp->EmitChange("VolumeMaxBoost", r);
    }
    return r;
}
int Dap::PropertyGetVolumeMaxBoostRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->volume_max_boost_range_.min,
        "Max", "i", dp->volume_max_boost_range_.max);
}

int Dap::PropertyGetBassExtractionEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->bass_extraction_enable_);
}

int Dap::PropertySetBassExtractionEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t bass_extraction_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &bass_extraction_enable);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpBassExtractionEnable, static_cast<bool>(bass_extraction_enable));
    dp->bass_extraction_enable_ = bass_extraction_enable;
    dp->EmitChange("BassExtractionEnable", r);
    return r;
}
int Dap::PropertyGetBassLfeGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "i", dp->bass_lfe_gain_);
}

int Dap::PropertySetBassLfeGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t bass_lfe_gain;
    int r = 0;
    r = sd_bus_message_read(reply, "i", &bass_lfe_gain);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->bass_lfe_gain_range_, bass_lfe_gain) == 0) {
        dp->effect_controller_->SaveToDB(kDpBassLfeGain, static_cast<int>(bass_lfe_gain));
        dp->bass_lfe_gain_ = bass_lfe_gain;
        dp->EmitChange("BassLfeGain", r);
    }
    return r;
}
int Dap::PropertyGetBassLfeGainRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->bass_lfe_gain_range_.min,
        "Max", "i", dp->bass_lfe_gain_range_.max);
}

int Dap::PropertyGetBassCutoffFreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "i", dp->bass_cutoff_freq_);
}

int Dap::PropertySetBassCutoffFreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t bass_cutoff_freq;
    int r = 0;
    r = sd_bus_message_read(reply, "i", &bass_cutoff_freq);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->bass_cutoff_freq_range_, bass_cutoff_freq) == 0) {
        dp->effect_controller_->SaveToDB(kDpBassCutoffFreq, static_cast<int>(bass_cutoff_freq));
        dp->bass_cutoff_freq_ = bass_cutoff_freq;
        dp->EmitChange("BassCutoffFreq", r);
    }
    return r;
}
int Dap::PropertyGetBassCutoffFreqRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->bass_cutoff_freq_range_.min,
        "Max", "i", dp->bass_cutoff_freq_range_.max);
}

int Dap::PropertyGetBassEnhancementEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->bass_enhancement_enable_);
}

int Dap::PropertySetBassEnhancementEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t bass_enhancement_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &bass_enhancement_enable);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpBassEnhancementEnable, static_cast<bool>(bass_enhancement_enable));
    dp->bass_enhancement_enable_ = bass_enhancement_enable;
    dp->EmitChange("BassEnhancementEnable", r);
    return r;
}
int Dap::PropertyGetBassEnhancementBoost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "i", dp->bass_enhancement_boost_);
}

int Dap::PropertySetBassEnhancementBoost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t bass_enhancement_boost;
    int r = 0;
    r = sd_bus_message_read(reply, "i", &bass_enhancement_boost);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->bass_enhancement_boost_range_, bass_enhancement_boost) == 0) {
        dp->effect_controller_->SaveToDB(kDpBassEnhancementBoost, static_cast<int>(bass_enhancement_boost));
        dp->bass_enhancement_boost_ = bass_enhancement_boost;
        dp->EmitChange("BassEnhancementBoost", r);
    }
    return r;
}
int Dap::PropertyGetBassEnhancementBoostRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->bass_enhancement_boost_range_.min,
        "Max", "i", dp->bass_enhancement_boost_range_.max);
}

int Dap::PropertyGetBassEnhancementCutoffFreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "i", dp->bass_enhancement_cutoff_freq_);
}

int Dap::PropertySetBassEnhancementCutoffFreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t bass_enhancement_cutoff_freq;
    int r = 0;
    r = sd_bus_message_read(reply, "i", &bass_enhancement_cutoff_freq);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->bass_enhancement_cutoff_freq_range_, bass_enhancement_cutoff_freq) == 0) {
        dp->effect_controller_->SaveToDB(kDpBassEnhancementCutoffFreq, static_cast<int>(bass_enhancement_cutoff_freq));
        dp->bass_enhancement_cutoff_freq_ = bass_enhancement_cutoff_freq;
        dp->EmitChange("BassEnhancementCutoffFreq", r);
    }
    return r;
}
int Dap::PropertyGetBassEnhancementCutoffFreqRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->bass_enhancement_cutoff_freq_range_.min,
        "Max", "i", dp->bass_enhancement_cutoff_freq_range_.max);
}

int Dap::PropertyGetBassEnhancementWidth(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "i", dp->bass_enhancement_width_);
}

int Dap::PropertySetBassEnhancementWidth(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t bass_enhancement_width;
    int r = 0;
    r = sd_bus_message_read(reply, "i", &bass_enhancement_width);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->bass_enhancement_width_range_, bass_enhancement_width) == 0) {
        dp->effect_controller_->SaveToDB(kDpBassEnhancementWidth, static_cast<int>(bass_enhancement_width));
        dp->bass_enhancement_width_ = bass_enhancement_width;
        dp->EmitChange("BassEnhancementWidth", r);
    }
    return r;
}
int Dap::PropertyGetBassEnhancementWidthRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->bass_enhancement_width_range_.min,
        "Max", "i", dp->bass_enhancement_width_range_.max);
}

int Dap::PropertyGetPreGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "i", dp->pre_gain_);
}

int Dap::PropertySetPreGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t pre_gain;
    int r = 0;
    r = sd_bus_message_read(reply, "i", &pre_gain);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->pre_gain_range_, pre_gain) == 0) {
        dp->effect_controller_->SaveToDB(kDpPreGain, static_cast<int>(pre_gain));
        dp->pre_gain_ = pre_gain;
        dp->EmitChange("PreGain", r);
    }
    return r;
}
int Dap::PropertyGetPreGainRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->pre_gain_range_.min,
        "Max", "i", dp->pre_gain_range_.max);
}

int Dap::PropertyGetPostGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "i", dp->post_gain_);
}

int Dap::PropertySetPostGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t post_gain;
    int r = 0;
    r = sd_bus_message_read(reply, "i", &post_gain);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->post_gain_range_, post_gain) == 0) {
        dp->effect_controller_->SaveToDB(kDpPostGain, static_cast<int>(post_gain));
        dp->post_gain_ = post_gain;
        dp->EmitChange("PostGain", r);
    }
    return r;
}
int Dap::PropertyGetPostGainRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->post_gain_range_.min,
        "Max", "i", dp->post_gain_range_.max);
}

int Dap::PropertyGetSystemGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "i", dp->system_gain_);
}

int Dap::PropertySetSystemGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t system_gain;
    int r = 0;
    r = sd_bus_message_read(reply, "i", &system_gain);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->system_gain_range_, system_gain) == 0) {
        dp->effect_controller_->SaveToDB(kDpSystemGain, static_cast<int>(system_gain));
        dp->system_gain_ = system_gain;
        dp->EmitChange("SystemGain", r);
    }
    return r;
}
int Dap::PropertyGetSystemGainRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->system_gain_range_.min,
        "Max", "i", dp->system_gain_range_.max);
}

int Dap::PropertyGetCalibrationBoost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "y", dp->calibration_boost_);
}

int Dap::PropertySetCalibrationBoost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t calibration_boost;
    int r = 0;
    r = sd_bus_message_read(reply, "y", &calibration_boost);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->calibration_boost_range_, calibration_boost) == 0) {
        dp->effect_controller_->SaveToDB(kDpCalibrationBoost, static_cast<int>(calibration_boost));
        dp->calibration_boost_ = calibration_boost;
        dp->EmitChange("CalibrationBoost", r);
    }
    return r;
}
int Dap::PropertyGetCalibrationBoostRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->calibration_boost_range_.min,
        "Max", "y", dp->calibration_boost_range_.max);
}

int Dap::PropertyGetAudioRegulatorEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->audio_regulator_enable_);
}

int Dap::PropertySetAudioRegulatorEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t audio_regulator_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &audio_regulator_enable);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpAudioRegulatorEnable, static_cast<bool>(audio_regulator_enable));
    dp->audio_regulator_enable_ = audio_regulator_enable;
    dp->EmitChange("AudioRegulatorEnable", r);
    return r;
}
int Dap::PropertyGetRegulatorSpeakerDistortionEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->regulator_speaker_distortion_enable_);
}

int Dap::PropertySetRegulatorSpeakerDistortionEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t regulator_speaker_distortion_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &regulator_speaker_distortion_enable);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpRegulatorSpeakerDistortionEnable, static_cast<bool>(regulator_speaker_distortion_enable));
    dp->regulator_speaker_distortion_enable_ = regulator_speaker_distortion_enable;
    dp->EmitChange("RegulatorSpeakerDistortionEnable", r);
    return r;
}
int Dap::PropertyGetRegulatorRelaxationAmount(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "y", dp->regulator_relaxation_amount_);
}

int Dap::PropertySetRegulatorRelaxationAmount(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t regulator_relaxation_amount;
    int r = 0;
    r = sd_bus_message_read(reply, "y", &regulator_relaxation_amount);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->regulator_relaxation_amount_range_, regulator_relaxation_amount) == 0) {
        dp->effect_controller_->SaveToDB(kDpRegulatorRelaxationAmount, static_cast<int>(regulator_relaxation_amount));
        dp->regulator_relaxation_amount_ = regulator_relaxation_amount;
        dp->EmitChange("RegulatorRelaxationAmount", r);
    }
    return r;
}
int Dap::PropertyGetRegulatorRelaxationAmountRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->regulator_relaxation_amount_range_.min,
        "Max", "y", dp->regulator_relaxation_amount_range_.max);
}

int Dap::PropertyGetRegulatorTimbrePreservation(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "y", dp->regulator_timbre_preservation_);
}

int Dap::PropertySetRegulatorTimbrePreservation(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t regulator_timbre_preservation;
    int r = 0;
    r = sd_bus_message_read(reply, "y", &regulator_timbre_preservation);
    if (r < 0) {
        return r;
    }
    if (dp->effect_controller_->InRange(dp->regulator_timbre_preservation_range_, regulator_timbre_preservation) == 0) {
        dp->effect_controller_->SaveToDB(kDpRegulatorTimbrePreservation, static_cast<int>(regulator_timbre_preservation));
        dp->regulator_timbre_preservation_ = regulator_timbre_preservation;
        dp->EmitChange("RegulatorTimbrePreservation", r);
    }
    return r;
}
int Dap::PropertyGetRegulatorTimbrePreservationRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->regulator_timbre_preservation_range_.min,
        "Max", "y", dp->regulator_timbre_preservation_range_.max);
}

int Dap::PropertyGetVlampEn(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->vlamp_en_);
}

int Dap::PropertySetVlampEn(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t vlamp_en;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &vlamp_en);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpVlampEn, static_cast<bool>(vlamp_en));
    dp->vlamp_en_ = vlamp_en;
    dp->EmitChange("VlampEn", r);
    return r;
}

int Dap::PropertyGetEndpointName(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "s", dp->endpoint_name_.c_str());
}

int Dap::PropertySetEndpointName(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    char *endpoint_name;
    int r = 0;
    r = sd_bus_message_read(reply, "s", &endpoint_name);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpEndpointName, static_cast<std::string>(endpoint_name));
    dp->endpoint_name_ = static_cast<std::string>(endpoint_name);
    dp->EmitChange("EndpointName", r);
    return r;
}

int Dap::PropertyGetMediaIntelligenceEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->media_intelligence_enable_);
}

int Dap::PropertySetMediaIntelligenceEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t media_intelligence_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &media_intelligence_enable);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpMediaIntelligenceEnable, static_cast<bool>(media_intelligence_enable));
    dp->media_intelligence_enable_ = media_intelligence_enable;
    dp->EmitChange("MediaIntelligenceEnable", r);
    return r;
}

int Dap::PropertyGetVirtDedCenterEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->virt_dedicated_center_enable_);
}

int Dap::PropertySetVirtDedCenterEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t virt_dedicated_center_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &virt_dedicated_center_enable);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpVirtDedCenterEnable, static_cast<bool>(virt_dedicated_center_enable));
    dp->virt_dedicated_center_enable_ = virt_dedicated_center_enable;
    dp->EmitChange("VirtDedCenterEnable", r);
    return r;
}

int Dap::PropertyGetProcessChannelGains(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "s", dp->process_channel_gains_.c_str());
}

int Dap::PropertySetProcessChannelGains(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    char *process_channel_gains;
    int r = 0;
    r = sd_bus_message_read(reply, "s", &process_channel_gains);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpProcessChannelGains, static_cast<std::string>(process_channel_gains));
    dp->process_channel_gains_ = static_cast<std::string>(process_channel_gains);
    dp->EmitChange("ProcessChannelGains", r);
    return r;
}

int Dap::PropertyGetActiveMixEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->active_mix_enable_);
}

int Dap::PropertySetActiveMixEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t active_mix_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &active_mix_enable);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpActiveMixEnable, static_cast<bool>(active_mix_enable));
    dp->active_mix_enable_ = active_mix_enable;
    dp->EmitChange("ActiveMixEnable", r);
    return r;
}

int Dap::PropertyGetDlbMusicAppEn(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    return sd_bus_message_append(reply, "b", dp->dlb_dap_music_profile_);
}

int Dap::PropertySetDlbMusicAppEn(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint32_t dlb_dap_music_profile;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &dlb_dap_music_profile);
    if (r < 0) {
        return r;
    }
    dp->effect_controller_->SaveToDB(kDpDlbMusicAppEn, static_cast<bool>(dlb_dap_music_profile));
    dp->dlb_dap_music_profile_ = dlb_dap_music_profile;
    dp->EmitChange("DlbMusicAppEn", r);
    return r;
}
