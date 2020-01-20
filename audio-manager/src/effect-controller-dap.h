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

#include <cstdint>
#include "audio-manager.h"

#define CONTEXT "EffectsControllerDap"
#include <systemdq/sd-bus.h>

#define DAP_UUID "109ddea4d91c4969a2346fbe2ad0ef3a"
#define DAP_DBUS_OBJ_PATH EFFECTS_DBUS_OBJ_PATH "/" DAP_UUID
#define DAP_DBUS_IF_NAME AUDIOMANAGER_DBUS_IF_NAME ".dap"

#define BE_DAP_IF_NAME "com.qcom.dolby.harmonious.properties.DAP"
#define BE_DAP_SERVICE_NAME "com.qcom.dolby.harmonious.properties.DAP"
#define BE_DAP_DBUS_OBJ_PATH "/com/qcom/dolby/harmonious/properties/DAP"
#define BE_DAP_DBUS_IF_NAME "com.qcom.dolby.harmonious.properties"

#define UINT64_MAX std::numeric_limits<uint64_t>::max()

// Data Base Keys
const char kdp_mode[] =
    "audio.manager.dp_mode";
const char kdp_moderange_min[] =
    "audio.manager.dp_moderange_min";
const char kdp_moderange_max[] =
    "audio.manager.dp_moderange_max";
const char kdp_speakerpresencemask[] =
    "audio.manager.dp_speakerpresencemask";
const char kdp_speakerpresencemaskrange_min[] =
    "audio.manager.dp_speakerpresencemaskrange_min";
const char kdp_speakerpresencemaskrange_max[] =
    "audio.manager.dp_speakerpresencemaskrange_max";
const char kdp_virtualizationmode[] =
    "audio.manager.dp_virtualizationmode";
const char kdp_virtualizationmoderange_min[] =
    "audio.manager.dp_virtualizationmoderange_min";
const char kdp_virtualizationmoderange_max[] =
    "audio.manager.dp_virtualizationmoderange_max";
const char kdp_frontspeakerangle[] =
    "audio.manager.dp_frontspeakerangle";
const char kdp_frontspeakeranglerange_min[] =
    "audio.manager.dp_frontspeakeranglerange_min";
const char kdp_frontspeakeranglerange_max[] =
    "audio.manager.dp_frontspeakeranglerange_max";
const char kdp_surroundspeakerangle[] =
    "audio.manager.dp_surroundspeakerangle";
const char kdp_surroundspeakeranglerange_min[] =
    "audio.manager.dp_surroundspeakeranglerange_min";
const char kdp_surroundspeakeranglerange_max[] =
    "audio.manager.dp_surroundspeakeranglerange_max";
const char kdp_rearsurroundspeaker[] =
    "audio.manager.dp_rearsurroundspeaker";
const char kdp_rearsurroundspeakerrange_min[] =
    "audio.manager.dp_rearsurroundspeakerrange_min";
const char kdp_rearsurroundspeakerrange_max[] =
    "audio.manager.dp_rearsurroundspeakerrange_max";
const char kdp_heightspeakerangle[] =
    "audio.manager.dp_heightspeakerangle";
const char kdp_heightspeakeranglerange_min[] =
    "audio.manager.dp_heightspeakeranglerange_min";
const char kdp_heightspeakeranglerange_max[] =
    "audio.manager.dp_heightspeakeranglerange_max";
const char kdp_rearheightspeakerangle[] =
    "audio.manager.dp_rearheightspeakerangle";
const char kdp_rearheightspeakeranglerange_min[] =
    "audio.manager.dp_rearheightspeakeranglerange_min";
const char kdp_rearheightspeakeranglerange_max[] =
    "audio.manager.dp_rearheightspeakeranglerange_max";
const char kdp_heightfilteren[] =
    "audio.manager.dp_heightfilteren";
const char kdp_vlampen[] =
    "audio.manager.dp_vlampen";
const char kdp_upmixenable[] =
    "audio.manager.dp_upmixenable";
const char kdp_vmcal[] =
    "audio.manager.dp_vmcal";
const char kdp_vmcalrange_min[] =
    "audio.manager.dp_vmcalrange_min";
const char kdp_vmcalrange_max[] =
    "audio.manager.dp_vmcalrange_max";
const char kdp_xmlfile[] =
    "audio.manager.dp_xmlfile";
const char kdp_intelligenteqenable[] =
    "audio.manager.dp_intelligenteqenable";
const char kdp_intelligenteqnumber[] =
    "audio.manager.dp_intelligenteqnumber";
const char kdp_intelligenteqnumberrange_min[] =
    "audio.manager.dp_intelligenteqnumberrange_min";
const char kdp_intelligenteqnumberrange_max[] =
    "audio.manager.dp_intelligenteqnumberrange_max";
const char kdp_intelligenteqamount[] =
    "audio.manager.dp_intelligenteqamount";
const char kdp_intelligenteqamountrange_min[] =
    "audio.manager.dp_intelligenteqamountrange_min";
const char kdp_intelligenteqamountrange_max[] =
    "audio.manager.dp_intelligenteqamountrange_max";
const char kdp_volleveleramount[] =
    "audio.manager.dp_volleveleramount";
const char kdp_volleveleramountrange_min[] =
    "audio.manager.dp_volleveleramountrange_min";
const char kdp_volleveleramountrange_max[] =
    "audio.manager.dp_volleveleramountrange_max";
const char kdp_vollevelerintarget[] =
    "audio.manager.dp_vollevelerintarget";
const char kdp_vollevelerintargetrange_min[] =
    "audio.manager.dp_vollevelerintargetrange_min";
const char kdp_vollevelerintargetrange_max[] =
    "audio.manager.dp_vollevelerintargetrange_max";
const char kdp_vollevelerouttarget[] =
    "audio.manager.dp_vollevelerouttarget";
const char kdp_vollevelerouttargetrange_min[] =
    "audio.manager.dp_vollevelerouttargetrange_min";
const char kdp_vollevelerouttargetrange_max[] =
    "audio.manager.dp_vollevelerouttargetrange_max";
const char kdp_graphiceqenable[] =
    "audio.manager.dp_graphiceqenable";
const char kdp_dialogueenhancerenable[] =
    "audio.manager.dp_dialogueenhancerenable";
const char kdp_dialogueenhanceramount[] =
    "audio.manager.dp_dialogueenhanceramount";
const char kdp_dialogueenhanceramountrange_min[] =
    "audio.manager.dp_dialogueenhanceramountrange_min";
const char kdp_dialogueenhanceramountrange_max[] =
    "audio.manager.dp_dialogueenhanceramountrange_max";
const char kdp_dialogueenhancerducking[] =
    "audio.manager.dp_dialogueenhancerducking";
const char kdp_dialogueenhancerduckingrange_min[] =
    "audio.manager.dp_dialogueenhancerduckingrange_min";
const char kdp_dialogueenhancerduckingrange_max[] =
    "audio.manager.dp_dialogueenhancerduckingrange_max";
const char kdp_surroundboost[] =
    "audio.manager.dp_surroundboost";
const char kdp_surroundboostrange_min[] =
    "audio.manager.dp_surroundboostrange_min";
const char kdp_surroundboostrange_max[] =
    "audio.manager.dp_surroundboostrange_max";
const char kdp_centerspread[] =
    "audio.manager.dp_centerspread";
const char kdp_dialogenhancerenable[] =
    "audio.manager.dp_dialogenhancerenable";
const char kdp_vollevelerenable[] =
    "audio.manager.dp_vollevelerenable";
const char kdp_inteqenable[] =
    "audio.manager.dp_inteqenable";
const char kdp_surroundcompressorenable[] =
    "audio.manager.dp_surroundcompressorenable";
const char kdp_volumemodelerenable[] =
    "audio.manager.dp_volumemodelerenable";
const char kdp_volumemaxboost[] =
    "audio.manager.dp_volumemaxboost";
const char kdp_volumemaxboostrange_min[] =
    "audio.manager.dp_volumemaxboostrange_min";
const char kdp_volumemaxboostrange_max[] =
    "audio.manager.dp_volumemaxboostrange_max";
const char kdp_bassextractionenable[] =
    "audio.manager.dp_bassextractionenable";
const char kdp_basslfegain[] =
    "audio.manager.dp_basslfegain";
const char kdp_basslfegainrange_min[] =
    "audio.manager.dp_basslfegainrange_min";
const char kdp_basslfegainrange_max[] =
    "audio.manager.dp_basslfegainrange_max";
const char kdp_basscutofffreq[] =
    "audio.manager.dp_basscutofffreq";
const char kdp_basscutofffreqrange_min[] =
    "audio.manager.dp_basscutofffreqrange_min";
const char kdp_basscutofffreqrange_max[] =
    "audio.manager.dp_basscutofffreqrange_max";
const char kdp_bassenhancementenable[] =
    "audio.manager.dp_bassenhancementenable";
const char kdp_bassenhancementboost[] =
    "audio.manager.dp_bassenhancementboost";
const char kdp_bassenhancementboostrange_min[] =
    "audio.manager.dp_bassenhancementboostrange_min";
const char kdp_bassenhancementboostrange_max[] =
    "audio.manager.dp_bassenhancementboostrange_max";
const char kdp_bassenhancementcutofffreq[] =
    "audio.manager.dp_bassenhancementcutofffreq";
const char kdp_bassenhancementcutofffreqrange_min[] =
    "audio.manager.dp_bassenhancementcutofffreqrange_min";
const char kdp_bassenhancementcutofffreqrange_max[] =
    "audio.manager.dp_bassenhancementcutofffreqrange_max";
const char kdp_bassenhancementwidth[] =
    "audio.manager.dp_bassenhancementwidth";
const char kdp_bassenhancementwidthrange_min[] =
    "audio.manager.dp_bassenhancementwidthrange_min";
const char kdp_bassenhancementwidthrange_max[] =
    "audio.manager.dp_bassenhancementwidthrange_max";
const char kdp_pregain[] =
    "audio.manager.dp_pregain";
const char kdp_pregainrange_min[] =
    "audio.manager.dp_pregainrange_min";
const char kdp_pregainrange_max[] =
    "audio.manager.dp_pregainrange_max";
const char kdp_postgain[] =
    "audio.manager.dp_postgain";
const char kdp_postgainrange_min[] =
    "audio.manager.dp_postgainrange_min";
const char kdp_postgainrange_max[] =
    "audio.manager.dp_postgainrange_max";
const char kdp_systemgain[] =
    "audio.manager.dp_systemgain";
const char kdp_systemgainrange_min[] =
    "audio.manager.dp_systemgainrange_min";
const char kdp_systemgainrange_max[] =
    "audio.manager.dp_systemgainrange_max";
const char kdp_calibrationboost[] =
    "audio.manager.dp_calibrationboost";
const char kdp_calibrationboostrange_min[] =
    "audio.manager.dp_calibrationboostrange_min";
const char kdp_calibrationboostrange_max[] =
    "audio.manager.dp_calibrationboostrange_max";
const char kdp_audioregulatorenable[] =
    "audio.manager.dp_audioregulatorenable";
const char kdp_regulatorspeakerdistortionenable[] =
    "audio.manager.dp_regulatorspeakerdistortionenable";
const char kdp_regulatorrelaxationamount[] =
    "audio.manager.dp_regulatorrelaxationamount";
const char kdp_regulatorrelaxationamountrange_min[] =
    "audio.manager.dp_regulatorrelaxationamountrange_min";
const char kdp_regulatorrelaxationamountrange_max[] =
    "audio.manager.dp_regulatorrelaxationamountrange_max";
const char kdp_regulatortimbrepreservation[] =
    "audio.manager.dp_regulatortimbrepreservation";
const char kdp_regulatortimbrepreservationrange_min[] =
    "audio.manager.dp_regulatortimbrepreservationrange_min";
const char kdp_regulatortimbrepreservationrange_max[] =
    "audio.manager.dp_regulatortimbrepreservationrange_max";
const char kdp_loudnessmanagement[] =
    "audio.manager.dp_loudnessmanagement";
const char kdp_drcenable[] =
    "audio.manager.dp_drcenable";
const char kdp_drcenablerange_min[] =
    "audio.manager.dp_drcenablerange_min";
const char kdp_drcenablerange_max[] =
    "audio.manager.dp_drcenablerange_max";
const char kdp_drccut[] =
    "audio.manager.dp_drccut";
const char kdp_drccutrange_min[] =
    "audio.manager.dp_drccutrange_min";
const char kdp_drccutrange_max[] =
    "audio.manager.dp_drccutrange_max";
const char kdp_drcboost[] =
    "audio.manager.dp_drcboost";
const char kdp_drcboostrange_min[] =
    "audio.manager.dp_drcboostrange_min";
const char kdp_drcboostrange_max[] =
    "audio.manager.dp_drcboostrange_max";

// Dbus Properties Names
const char kbus_Mode[] =
    "mode";
const char kbus_SpeakerPresenceMask[] =
    "updated_speaker_mask";
const char kbus_VirtualizationMode[] =
    "virt_mode";
const char kbus_FrontSpeakerAngle[] =
    "Virtualizer_front_speaker_angle";
const char kbus_SurroundSpeakerAngle[] =
    "Virtualizer_surround_speaker_angle";
const char kbus_RearSurroundSpeaker[] =
    "Virtualizer_rear_surround_speaker_angle";
const char kbus_HeightSpeakerAngle[] =
    "Virtualizer_height_speaker_angle";
const char kbus_RearHeightSpeakerAngle[] =
    "Virtualizer_rear_height_speaker_angle";
const char kbus_HeightFilterEn[] =
    "height_filter_en";
const char kbus_VlampEn[] =
    "volume_leveler_enable";
const char kbus_UpmixEnable[] =
    "DlbSurroundMode";
const char kbus_Vmcal[] =
    "vmcal";
const char kbus_XmlFile[] =
    "xml_file_name";
const char kbus_IntelligentEqEnable[] =
    "intelligent_eq_enable";
const char kbus_IntelligentEqNumber[] =
    "intelligent_eq_num";
const char kbus_IntelligentEqAmount[] =
    "intelligent_eq_amount";
const char kbus_VolLevelerAmount[] =
    "volume_leveler_amount";
const char kbus_VolLevelerInTarget[] =
    "volume_leveler_in_target";
const char kbus_VolLevelerOutTarget[] =
    "volume_leveler_out_target";
const char kbus_GraphicEqEnable[] =
    "graphic_eq_enable";
const char kbus_DialogueEnhancerEnable[] =
    "dialog_enhancer_enable";
const char kbus_DialogueEnhancerAmount[] =
    "dialog_enhancer_amount";
const char kbus_DialogueEnhancerDucking[] =
    "dialog_enhancer_ducking";
const char kbus_SurroundBoost[] =
    "surround_decoder_boost";
const char kbus_CenterSpread[] =
    "DlbSurroundCenterSpread";
const char kbus_DialogEnhancerEnable[] =
    "mi_dialog_enhancer_enable";
const char kbus_VolLevelerEnable[] =
    "mi_vol_leveler_enable";
const char kbus_IntEqEnable[] =
    "mi_ieq_enable";
const char kbus_SurroundCompressorEnable[] =
    "mi_surround_boost_enable";
const char kbus_VolumeModelerEnable[] =
    "volume_modeler_enable";
const char kbus_VolumeMaxBoost[] =
    "volume_maximizer_boost";
const char kbus_BassExtractionEnable[] =
    "bass_extraction_enable";
const char kbus_BassLfeGain[] =
    "bass_lfe_gain";
const char kbus_BassCutoffFreq[] =
    "bass_cutoff_freq";
const char kbus_BassEnhancementEnable[] =
    "bass_enhancement_enable";
const char kbus_BassEnhancementBoost[] =
    "bass_enhancement_boost";
const char kbus_BassEnhancementCutoffFreq[] =
    "bass_enhancement_cutoff_freq";
const char kbus_BassEnhancementWidth[] =
    "bass_enhancement_width";
const char kbus_PreGain[] =
    "pre_gain";
const char kbus_PostGain[] =
    "post_gain";
const char kbus_SystemGain[] =
    "system_gain";
const char kbus_CalibrationBoost[] =
    "volume_calibration_boost";
const char kbus_AudioRegulatorEnable[] =
    "audio_regulator_enable";
const char kbus_RegulatorSpeakerDistortionEnable[] =
    "audio_regulator_speaker_dist_enable";
const char kbus_RegulatorRelaxationAmount[] =
    "audio_regulator_relaxation_amount";
const char kbus_RegulatorTimbrePreservation[] =
    "audio_regulator_timbre_preservation";
const char kbus_LoudnessManagement[] =
    "nolm";
const char kbus_DrcEnable[] =
    "drc";
const char kbus_DrcCut[] =
    "drc_cut";
const char kbus_DrcBoost[] =
    "drc_boost";

class EffectsController;
class Dap {
 private:
    EffectsController *effect_controller_;
    sd_bus *bus_dp_;
    bool is_playing_ = false;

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
    range_uint8 moderange_;
    range_uint64 speakerpresencemaskrange_;
    range_uint8 virtualizationmoderange_;
    range_uint8 frontspeakeranglerange_;
    range_uint8 surroundspeakeranglerange_;
    range_uint8 rearsurroundspeakerrange_;
    range_uint8 heightspeakeranglerange_;
    range_uint8 rearheightspeakeranglerange_;
    range_double vmcalrange_;
    range_uint8 intelligenteqnumberrange_;
    range_uint8 intelligenteqamountrange_;
    range_uint8 volleveleramountrange_;
    range_int32 vollevelerintargetrange_;
    range_int32 vollevelerouttargetrange_;
    range_uint8 dialogueenhanceramountrange_;
    range_uint8 dialogueenhancerduckingrange_;
    range_uint8 surroundboostrange_;
    range_int32 volumemaxboostrange_;
    range_int32 basslfegainrange_;
    range_int32 basscutofffreqrange_;
    range_int32 bassenhancementboostrange_;
    range_int32 bassenhancementcutofffreqrange_;
    range_int32 bassenhancementwidthrange_;
    range_int32 pregainrange_;
    range_int32 postgainrange_;
    range_int32 systemgainrange_;
    range_uint8 calibrationboostrange_;
    range_uint8 regulatorrelaxationamountrange_;
    range_uint8 regulatortimbrepreservationrange_;
    range_uint8 drcenablerange_;
    range_double drccutrange_;
    range_double drcboostrange_;

 public:
    static const sd_bus_vtable dap_dbus_vtable[];
    Dap(EffectsController *effect_controller);
    int Init();
    int SetPropertiesFromDB();
    void AddListeners();
    void HandleAudioPlayerStatusUpdate(const AdkMessage &command);

    template <typename T>
    void SaveToDB(const char key[], T value);
    template <typename T>
    bool LoadFromDB(const char key[], T &value);

    template <typename T>
    bool SetProperty(const char property_name[], const char sig[], T value, sd_bus_error *error, int &r);
    bool GetProperty(const char property_name[], sd_bus_message **m, sd_bus_error *error, int &r);

    template <typename T>
    bool ReadMsg(sd_bus_message *m, const char sigv[], const char sig[], T &value, int &r);
    template <typename T>
    bool ReadMsg(sd_bus_message *m, const char sig[], T &value, int &r);

    template <typename T1, typename T2>
    bool InRange(T1 range, T2 value, int &r);
    void EmitChange(const char property_name[], int &r);

#ifdef HAVE_SYSTEMD

    static int property_get_mode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_mode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_moderange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_speakerpresencemask(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_speakerpresencemask(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_speakerpresencemaskrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_virtualizationmode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_virtualizationmode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_virtualizationmoderange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_frontspeakerangle(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_frontspeakerangle(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_frontspeakeranglerange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_surroundspeakerangle(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_surroundspeakerangle(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_surroundspeakeranglerange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_rearsurroundspeaker(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_rearsurroundspeaker(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_rearsurroundspeakerrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_heightspeakerangle(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_heightspeakerangle(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_heightspeakeranglerange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_rearheightspeakerangle(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_rearheightspeakerangle(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_rearheightspeakeranglerange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_heightfilteren(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_heightfilteren(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_vlampen(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_vlampen(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_upmixenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_upmixenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_vmcal(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_vmcal(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_vmcalrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_xmlfile(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_xmlfile(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_intelligenteqenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_intelligenteqenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_intelligenteqnumber(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_intelligenteqnumber(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_intelligenteqnumberrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_intelligenteqamount(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_intelligenteqamount(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_intelligenteqamountrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_volleveleramount(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_volleveleramount(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_volleveleramountrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_vollevelerintarget(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_vollevelerintarget(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_vollevelerintargetrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_vollevelerouttarget(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_vollevelerouttarget(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_vollevelerouttargetrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_graphiceqenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_graphiceqenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_dialogueenhancerenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_dialogueenhancerenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_dialogueenhanceramount(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_dialogueenhanceramount(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_dialogueenhanceramountrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_dialogueenhancerducking(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_dialogueenhancerducking(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_dialogueenhancerduckingrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_surroundboost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_surroundboost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_surroundboostrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_centerspread(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_centerspread(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_dialogenhancerenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_dialogenhancerenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_vollevelerenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_vollevelerenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_inteqenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_inteqenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_surroundcompressorenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_surroundcompressorenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_volumemodelerenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_volumemodelerenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_volumemaxboost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_volumemaxboost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_volumemaxboostrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_bassextractionenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_bassextractionenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_basslfegain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_basslfegain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_basslfegainrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_basscutofffreq(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_basscutofffreq(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_basscutofffreqrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_bassenhancementenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_bassenhancementenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_bassenhancementboost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_bassenhancementboost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_bassenhancementboostrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_bassenhancementcutofffreq(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_bassenhancementcutofffreq(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_bassenhancementcutofffreqrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_bassenhancementwidth(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_bassenhancementwidth(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_bassenhancementwidthrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_pregain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_pregain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_pregainrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_postgain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_postgain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_postgainrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_systemgain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_systemgain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_systemgainrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_calibrationboost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_calibrationboost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_calibrationboostrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_audioregulatorenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_audioregulatorenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_regulatorspeakerdistortionenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_regulatorspeakerdistortionenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_regulatorrelaxationamount(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_regulatorrelaxationamount(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_regulatorrelaxationamountrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_regulatortimbrepreservation(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_regulatortimbrepreservation(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_regulatortimbrepreservationrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_loudnessmanagement(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_loudnessmanagement(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_drcenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_drcenable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_drcenablerange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_drccut(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_drccut(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_drccutrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_drcboost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_drcboost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_drcboostrange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
#endif
};
#endif  // AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_DAP_H_
