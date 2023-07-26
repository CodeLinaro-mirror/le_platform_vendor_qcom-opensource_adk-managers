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
 * Copyright (c) 2022-2023 Qualcomm Innovation Center, Inc. All rights reserved.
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
 *  @file    Effect-Controller-dap.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    This code provide sdbus interface for audio-manager.
 *    Audio-manager can call dap dbus method/properties using
 *    these wrappers.
 ***************************************************************/

#ifndef AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_DAP_H_
#define AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_DAP_H_

#include <systemd/sd-bus.h>

#include <cstdint>

const char kDapUuid[] = "109ddea4d91c4969a2346fbe2ad0ef3a";
const char kDapDbusIfName[] = "com.qualcomm.qti.adk.audiomanager.dap";
const char kDapDbusObjPath[] = "/com/qualcomm/qti/adk/audiomanager/effects/109ddea4d91c4969a2346fbe2ad0ef3a";

// Data Base Keys
const char kDpMode[] =
    "audio.manager.dp_mode";
const char kDpSpeakerPresenceMask[] =
    "audio.manager.dp_speakerpresencemask";
const char kDpVirtualizationMode[] =
    "audio.manager.dp_virtualizationmode";
const char kDpFrontSpeakerAngle[] =
    "audio.manager.dp_frontspeakerangle";
const char kDpSurroundSpeakerAngle[] =
    "audio.manager.dp_surroundspeakerangle";
const char kDpRearSurroundSpeaker[] =
    "audio.manager.dp_rearsurroundspeaker";
const char kDpHeightSpeakerAngle[] =
    "audio.manager.dp_heightspeakerangle";
const char kDpRearHeightSpeakerAngle[] =
    "audio.manager.dp_rearheightspeakerangle";
const char kDpHeightFilterEn[] =
    "audio.manager.dp_heightfilteren";
const char kDpVolLevelerEnable[] =
    "audio.manager.dp_vollevelerenable";
const char kDpUpmixEnable[] =
    "audio.manager.dp_upmixenable";
const char kDpVmcal[] =
    "audio.manager.dp_vmcal";
const char kDpXmlFile[] =
    "audio.manager.dp_xmlfile";
const char kDpIntelligentEqEnable[] =
    "audio.manager.dp_intelligenteqenable";
const char kDpIntelligentEqNumber[] =
    "audio.manager.dp_intelligenteqnumber";
const char kDpIntelligentEqAmount[] =
    "audio.manager.dp_intelligenteqamount";
const char kDpVolLevelerAmount[] =
    "audio.manager.dp_volleveleramount";
const char kDpVolLevelerInTarget[] =
    "audio.manager.dp_vollevelerintarget";
const char kDpVolLevelerOutTarget[] =
    "audio.manager.dp_vollevelerouttarget";
const char kDpGraphicEqEnable[] =
    "audio.manager.dp_graphiceqenable";
const char kDpDialogueEnhancerEnable[] =
    "audio.manager.dp_dialogueenhancerenable";
const char kDpDialogueEnhancerAmount[] =
    "audio.manager.dp_dialogueenhanceramount";
const char kDpDialogueEnhancerDucking[] =
    "audio.manager.dp_dialogueenhancerducking";
const char kDpSurroundBoost[] =
    "audio.manager.dp_surroundboost";
const char kDpCenterSpread[] =
    "audio.manager.dp_centerspread";
const char kDpDialogEnhancerEnable[] =
    "audio.manager.dp_dialogenhancerenable";
const char kDpMiVolLevelerEnable[] =
    "audio.manager.dp_mivollevelerenable";
const char kDpIntEqEnable[] =
    "audio.manager.dp_inteqenable";
const char kDpSurroundCompressorEnable[] =
    "audio.manager.dp_surroundcompressorenable";
const char kDpVolumeModelerEnable[] =
    "audio.manager.dp_volumemodelerenable";
const char kDpVolumeMaxBoost[] =
    "audio.manager.dp_volumemaxboost";
const char kDpBassExtractionEnable[] =
    "audio.manager.dp_bassextractionenable";
const char kDpBassLfeGain[] =
    "audio.manager.dp_basslfegain";
const char kDpBassCutoffFreq[] =
    "audio.manager.dp_basscutofffreq";
const char kDpBassEnhancementEnable[] =
    "audio.manager.dp_bassenhancementenable";
const char kDpBassEnhancementBoost[] =
    "audio.manager.dp_bassenhancementboost";
const char kDpBassEnhancementCutoffFreq[] =
    "audio.manager.dp_bassenhancementcutofffreq";
const char kDpBassEnhancementWidth[] =
    "audio.manager.dp_bassenhancementwidth";
const char kDpPreGain[] =
    "audio.manager.dp_pregain";
const char kDpPostGain[] =
    "audio.manager.dp_postgain";
const char kDpSystemGain[] =
    "audio.manager.dp_systemgain";
const char kDpCalibrationBoost[] =
    "audio.manager.dp_calibrationboost";
const char kDpAudioRegulatorEnable[] =
    "audio.manager.dp_audioregulatorenable";
const char kDpRegulatorSpeakerDistortionEnable[] =
    "audio.manager.dp_regulatorspeakerdistortionenable";
const char kDpRegulatorRelaxationAmount[] =
    "audio.manager.dp_regulatorrelaxationamount";
const char kDpRegulatorTimbrePreservation[] =
    "audio.manager.dp_regulatortimbrepreservation";
const char kDpVlampEn[] =
    "audio.manager.dp_vlampen";
const char kDpEndpointName[] =
    "audio.manager.dp_endpointname";
const char kDpMediaIntelligenceEnable[] =
    "audio.manager.dp_mediaintelligenceenable";
const char kDpVirtDedCenterEnable[] =
    "audio.manager.dp_virtdedicatedcenterenable";
const char kDpProcessChannelGains[] =
    "audio.manager.dp_processchannelgains";
const char kDpActiveMixEnable[] =
    "audio.manager.dp_activemixenable";
const char kDpDlbMusicAppEn[] =
    "audio.manager.dp_dlbmusicappEn";

class EffectsController;

class Dap {
 private:
    EffectsController *effect_controller_;
    static const sd_bus_vtable dap_dbus_vtable_[];

    struct range_double {
        double min;
        double max;
    };
    struct range_uint8 {
        uint8_t min;
        uint8_t max;
    };
    struct range_uint64 {
        uint64_t min;
        uint64_t max;
    };
    struct range_int32 {
        int32_t min;
        int32_t max;
    };

    // Local variables to store DAP properties
    uint8_t mode_;
    range_uint8 mode_range_;
    uint64_t speaker_presence_mask_;
    range_uint64 speaker_presence_mask_range_;
    uint8_t virtualization_mode_;
    range_uint8 virtualization_mode_range_;
    uint8_t front_speaker_angle_;
    range_uint8 front_speaker_angle_range_;
    uint8_t surround_speaker_angle_;
    range_uint8 surround_speaker_angle_range_;
    uint8_t rear_surround_speaker_;
    range_uint8 rear_surround_speaker_range_;
    uint8_t height_speaker_angle_;
    range_uint8 height_speaker_angle_range_;
    uint8_t rear_height_speaker_angle_;
    range_uint8 rear_height_speaker_angle_range_;
    uint32_t height_filter_en_;
    uint32_t vol_leveler_enable_;
    uint32_t upmix_enable_;
    double vmcal_;
    range_double vmcal_range_;
    std::string xml_file_;
    uint32_t intelligent_eq_enable_;
    uint8_t intelligent_eq_number_;
    range_uint8 intelligent_eq_number_range_;
    uint8_t intelligent_eq_amount_;
    range_uint8 intelligent_eq_amount_range_;
    uint8_t vol_leveler_amount_;
    range_uint8 vol_leveler_amount_range_;
    int32_t vol_leveler_in_target_;
    range_int32 vol_leveler_in_target_range_;
    int32_t vol_leveler_out_target_;
    range_int32 vol_leveler_out_target_range_;
    uint32_t graphic_eq_enable_;
    uint32_t dialogue_enhancer_enable_;
    uint8_t dialogue_enhancer_amount_;
    range_uint8 dialogue_enhancer_amount_range_;
    uint8_t dialogue_enhancer_ducking_;
    range_uint8 dialogue_enhancer_ducking_range_;
    uint8_t surround_boost_;
    range_uint8 surround_boost_range_;
    uint32_t center_spread_;
    uint32_t dialog_enhancer_enable_;
    uint32_t mi_vol_leveler_enable_;
    uint32_t int_eq_enable_;
    uint32_t surround_compressor_enable_;
    uint32_t volume_modeler_enable_;
    int32_t volume_max_boost_;
    range_int32 volume_max_boost_range_;
    uint32_t bass_extraction_enable_;
    int32_t bass_lfe_gain_;
    range_int32 bass_lfe_gain_range_;
    int32_t bass_cutoff_freq_;
    range_int32 bass_cutoff_freq_range_;
    uint32_t bass_enhancement_enable_;
    int32_t bass_enhancement_boost_;
    range_int32 bass_enhancement_boost_range_;
    int32_t bass_enhancement_cutoff_freq_;
    range_int32 bass_enhancement_cutoff_freq_range_;
    int32_t bass_enhancement_width_;
    range_int32 bass_enhancement_width_range_;
    int32_t pre_gain_;
    range_int32 pre_gain_range_;
    int32_t post_gain_;
    range_int32 post_gain_range_;
    int32_t system_gain_;
    range_int32 system_gain_range_;
    uint8_t calibration_boost_;
    range_uint8 calibration_boost_range_;
    uint32_t audio_regulator_enable_;
    uint32_t regulator_speaker_distortion_enable_;
    uint8_t regulator_relaxation_amount_;
    range_uint8 regulator_relaxation_amount_range_;
    uint8_t regulator_timbre_preservation_;
    range_uint8 regulator_timbre_preservation_range_;
    uint32_t vlamp_en_;
    std::string endpoint_name_;
    uint32_t media_intelligence_enable_;
    uint32_t virt_dedicated_center_enable_;
    std::string process_channel_gains_;
    uint32_t active_mix_enable_;
    uint32_t dlb_dap_music_profile_;

 public:
    explicit Dap(EffectsController *effect_controller);
    int Init();

 private:
    void InitPropertiesFromDB();
    void EmitChange(const char property_name[], int &r);

    static int PropertyGetMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetModeRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetSpeakerPresenceMask(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetSpeakerPresenceMask(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetSpeakerPresenceMaskRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVirtualizationMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetVirtualizationMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVirtualizationModeRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetFrontSpeakerAngle(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetFrontSpeakerAngle(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetFrontSpeakerAngleRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetSurroundSpeakerAngle(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetSurroundSpeakerAngle(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetSurroundSpeakerAngleRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetRearSurroundSpeaker(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetRearSurroundSpeaker(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetRearSurroundSpeakerRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetHeightSpeakerAngle(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetHeightSpeakerAngle(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetHeightSpeakerAngleRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetRearHeightSpeakerAngle(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetRearHeightSpeakerAngle(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetRearHeightSpeakerAngleRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetHeightFilterEn(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetHeightFilterEn(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVolLevelerEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetVolLevelerEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetUpmixEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetUpmixEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVmcal(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetVmcal(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVmcalRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetXmlFile(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetXmlFile(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetIntelligentEqEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetIntelligentEqEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetIntelligentEqNumber(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetIntelligentEqNumber(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetIntelligentEqNumberRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetIntelligentEqAmount(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetIntelligentEqAmount(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetIntelligentEqAmountRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVolLevelerAmount(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetVolLevelerAmount(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVolLevelerAmountRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVolLevelerInTarget(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetVolLevelerInTarget(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVolLevelerInTargetRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVolLevelerOutTarget(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetVolLevelerOutTarget(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVolLevelerOutTargetRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetGraphicEqEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetGraphicEqEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetDialogueEnhancerEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetDialogueEnhancerEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetDialogueEnhancerAmount(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetDialogueEnhancerAmount(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetDialogueEnhancerAmountRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetDialogueEnhancerDucking(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetDialogueEnhancerDucking(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetDialogueEnhancerDuckingRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetSurroundBoost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetSurroundBoost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetSurroundBoostRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetCenterSpread(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetCenterSpread(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetDialogEnhancerEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetDialogEnhancerEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMiVolLevelerEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMiVolLevelerEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetIntEqEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetIntEqEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetSurroundCompressorEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetSurroundCompressorEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVolumeModelerEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetVolumeModelerEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVolumeMaxBoost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetVolumeMaxBoost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVolumeMaxBoostRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassExtractionEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassExtractionEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassLfeGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassLfeGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassLfeGainRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassCutoffFreq(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassCutoffFreq(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassCutoffFreqRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassEnhancementEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassEnhancementEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassEnhancementBoost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassEnhancementBoost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassEnhancementBoostRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassEnhancementCutoffFreq(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassEnhancementCutoffFreq(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassEnhancementCutoffFreqRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassEnhancementWidth(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetBassEnhancementWidth(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetBassEnhancementWidthRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetPreGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetPreGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetPreGainRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetPostGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetPostGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetPostGainRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetSystemGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetSystemGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetSystemGainRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetCalibrationBoost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetCalibrationBoost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetCalibrationBoostRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAudioRegulatorEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAudioRegulatorEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetRegulatorSpeakerDistortionEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetRegulatorSpeakerDistortionEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetRegulatorRelaxationAmount(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetRegulatorRelaxationAmount(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetRegulatorRelaxationAmountRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetRegulatorTimbrePreservation(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetRegulatorTimbrePreservation(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetRegulatorTimbrePreservationRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVlampEn(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetVlampEn(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetEndpointName(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetEndpointName(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMediaIntelligenceEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMediaIntelligenceEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVirtDedCenterEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetVirtDedCenterEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetProcessChannelGains(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetProcessChannelGains(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetActiveMixEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetActiveMixEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetDlbMusicAppEn(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetDlbMusicAppEn(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
};
#endif  // AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_DAP_H_
