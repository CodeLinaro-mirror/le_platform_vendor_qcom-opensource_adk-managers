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
 */
/*
 * Changes from Qualcomm Innovation Center are provided under the following license:
 *
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

/*************************************************************
 *  @file    Effect-Controller-Trumpet.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_TRUMPET_H_
#define AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_TRUMPET_H_

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "audio-manager.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <mm-audio/pa_qti_effect/daws_util.h>
#include <mm-audio/pa_qti_effect/pa_qti_effect.h>
#include <mm-audio/pa_qti_effect/pa_qti_effect_trumpet.h>
#include <mm-audio/pa_qti_effect/trumpet_parameters.h>

#ifdef __cplusplus
}
#endif

#define CONTEXT "EffectsControllerTrumpet"
#include <systemd/sd-bus.h>

#define DAP_CPDP_PROCESS_5_1_2 (6)
#define DAP_CPDP_PROCESS_5_1_2_SPEAKER (11)
#define MAX_INPUT_LEN (100)
#define QFACTOR (16)

const char kTrumpetUuid[] = "277100957957940204094389812424513168227243";
const char kTrumpetDbusObjPath[] =
    "/com/qualcomm/qti/adk/audiomanager/effects/277100957957940204094389812424513168227243";
const char kTrumpetDbusIfName[] = "com.qualcomm.qti.adk.audiomanager.trumpet";

#define DEFAULT_PRESET PRESET_DYNAMIC_MODE;
const char ktp_enable[] = "audio.manager.tp_enable";
const char ktp_pregain[] = "audio.manager.tp_pregain";
const char ktp_postgain[] = "audio.manager.tp_postgain";
const char ktp_systemgain[] = "audio.manager.tp_systemgain";
const char ktp_mi_dv_leveler_steering[] =
    "audio.manager.tp_mi_dv_leveler_steering";
const char ktp_mi_dialog_enhancer[] = "audio.manager.tp_mi_dialog_enhancer";
const char ktp_mi_surround_compressor[] =
    "audio.manager.tp_mi_surround_compressor";
const char ktp_mi_ieq_steering[] = "audio.manager.tp_mi_ieq_steering";
const char ktp_dialog_amount[] = "audio.manager.tp_dialog_amount";
const char ktp_dialog_ducking[] = "audio.manager.tp_dialog_ducking";
const char ktp_dialog_enable[] = "audio.manager.tp_dialog_enable";
const char ktp_volume_leveler_amount[] =
    "audio.manager.tp_volume_leveler_amount";
const char ktp_volume_leveler_in_target[] =
    "audio.manager.tp_volume_leveler_in_target";
const char ktp_volume_leveler_out_target[] =
    "audio.manager.tp_volume_leveler_out_target";
const char ktp_volume_leveler_enable[] =
    "audio.manager.tp_volume_leveler_enable";
const char ktp_volume_modeler_calibration[] =
    "audio.manager.tp_volume_modeler_calibration";
const char ktp_volume_modeler_enable[] =
    "audio.manager.tp_volume_modeler_enable";
const char ktp_volmax_boost[] = "audio.manager.tp_volmax_boost";
const char ktp_bass_boost[] = "audio.manager.tp_bass_boost";
const char ktp_bass_cutoff_freq[] = "audio.manager.tp_bass_cutoff_freq";
const char ktp_bass_width[] = "audio.manager.tp_bass_width";
const char ktp_bass_enable[] = "audio.manager.tp_bass_enable";
const char ktp_bass_extract_cutoff_freq[] =
    "audio.manager.tp_bass_extract_cutoff_freq";
const char ktp_bass_extract_enable[] = "audio.manager.tp_bass_extract_enable";
const char ktp_regulator_set[] = "audio.manager.tp_regulator_set";
const char ktp_regulator_overdrive[] = "audio.manager.tp_regulator_overdrive";
const char ktp_regulator_timbre_preserve[] =
    "audio.manager.tp_regulator_timbre_preserve";
const char ktp_regulator_relaxation_amt[] =
    "audio.manager.tp_regulator_relaxation_amt";
const char ktp_regulator_spkr_dist_enable[] =
    "audio.manager.tp_regulator_spkr_dist_enable";
const char ktp_regulator_enable[] = "audio.manager.tp_regulator_enable";
const char ktp_virtual_bass_mode[] = "audio.manager.tp_virtual_bass_mode";
const char ktp_virtual_bass_src_freq[] =
    "audio.manager.tp_virtual_bass_src_freq";
const char ktp_virtual_bass_mix_freq[] =
    "audio.manager.tp_virtual_bass_mix_freq";
const char ktp_virtual_bass_overall_gain[] =
    "audio.manager.tp_virtual_bass_overall_gain";
const char ktp_virtual_bass_subgains[] =
    "audio.manager.tp_virtual_bass_subgains";
const char ktp_virtual_bass_slope_gain[] =
    "audio.manager.tp_virtual_bass_slope_gain";
const char ktp_front_spk_ang[] = "audio.manager.tp_front_spk_ang";
const char ktp_surround_spk_ang[] = "audio.manager.tp_surround_spk_ang";
const char ktp_height_spk_ang[] = "audio.manager.tp_height_spk_ang";
const char ktp_height_filter_mode[] = "audio.manager.tp_height_filter_mode";
const char ktp_surround_boost[] = "audio.manager.tp_surround_boost";
const char ktp_surround_decoder_enable[] =
    "audio.manager.tp_surround_decoder_enable";
const char ktp_calibration[] = "audio.manager.tp_calibration";
const char ktp_graphics_enable[] = "audio.manager.tp_graphics_enable";
const char ktp_graphics_set[] = "audio.manager.tp_graphics_set";
const char ktp_audio_optimizer_enable[] =
    "audio.manager.tp_audio_optimizer_enable";
const char ktp_audio_optimizer_set[] = "audio.manager.tp_audio_optimizer_set";
const char ktp_process_optimizer_enable[] =
    "audio.manager.tp_process_optimizer_enable";
const char ktp_process_optimizer_set[] =
    "audio.manager.tp_process_optimizer_set";
const char ktp_ieq_enable[] = "audio.manager.tp_ieq_enable";
const char ktp_ieq_amount[] = "audio.manager.tp_ieq_amount";
const char ktp_ieq_set[] = "audio.manager.tp_ieq_set";
const char ktp_op_mode[] = "audio.manager.tp_op_mode";  // virtualization
const char ktp_graphics_eq_num_bands[] = "audio.manager.tp_graphics_eq_num_bands";
const char ktp_graphics_eq_frequencies[] = "audio.manager.tp_graphics_eq_frequencies";
const char ktp_graphics_eq_gains[] = "audio.manager.tp_graphics_eq_gains";
const char ktp_preset[] = "audio.manager.tp_preset";
const char ktp_type_int[] = "tp_type_int";

const char ktp_graphics_eq_frequencies_str[] = "audio.manager.tp_graphics_eq_frequencies";
const char ktp_graphics_eq_gains_str[] = "audio.manager.tp_graphics_eq_gains";
const char ktp_type_int_str[] = "tp_type_int";

class EffectsController;
class Trumpet {
 private:
    int32_t enable_;
    std::string preset_;
    int32_t pregain_;
    int32_t postgain_;
    int32_t systemgain_;
    int32_t mi_dv_leveler_steering_;
    int32_t mi_dialog_enhancer_;
    int32_t mi_surround_compressor_;
    int32_t mi_ieq_steering_;
    int32_t dialog_amount_;
    int32_t dialog_ducking_;
    int32_t dialog_enable_;
    int32_t volume_leveler_amount_;
    int32_t volume_leveler_in_target_;
    int32_t volume_leveler_out_target_;
    int32_t volume_leveler_enable_;
    int32_t volume_modeler_calibration_;
    int32_t volume_modeler_enable_;
    int32_t volmax_boost_;
    int32_t bass_boost_;
    int32_t bass_cutoff_freq_;
    int32_t bass_width_;
    int32_t bass_enable_;
    int32_t bass_extract_cutoff_freq_;
    int32_t bass_extract_enable_;
    int32_t regulator_set_;
    int32_t regulator_overdrive_;
    int32_t regulator_timbre_preserve_;
    int32_t regulator_relaxation_amt_;
    int32_t regulator_spkr_dist_enable_;
    int32_t regulator_enable_;
    int32_t virtual_bass_mode_;
    int32_t virtual_bass_src_freq_;
    int32_t virtual_bass_mix_freq_;
    int32_t virtual_bass_overall_gain_;
    int32_t virtual_bass_subgains_;
    int32_t virtual_bass_slope_gain_;
    int32_t front_spk_ang_;
    int32_t surround_spk_ang_;
    int32_t height_spk_ang_;
    int32_t height_filter_mode_;
    int32_t surround_boost_;
    int32_t surround_decoder_enable_;
    int32_t calibration_;
    int32_t graphics_enable_;
    int32_t graphics_set_;
    int32_t audio_optimizer_enable_;
    int32_t audio_optimizer_set_;
    int32_t process_optimizer_enable_;
    int32_t process_optimizer_set_;
    int32_t ieq_enable_;
    int32_t ieq_amount_;
    int32_t ieq_set_;
    int op_mode_;
    int32_t number_of_band_;
    std::vector<uint32_t> frequencies_;
    std::vector<int32_t> gains_;

    daws_dap_config xml_config_;
    int32_t xml_config_status_;
    std::shared_ptr<EffectsController> effect_controller_;
    pa_qti_effect_handle_t port_effect_handle_;
    static const sd_bus_vtable trumpet_dbus_vtable[];
    std::string str_band_level_;

 public:
    explicit Trumpet(EffectsController *effect_controller);

    int Init();
    int Disable();
    int SetEnable(int32_t enable);
    int SetPregain(int32_t pregain);
    int SetPostgain(int32_t postgain);
    int SetSystemgain(int32_t systemgain);
    int SetMiDvLevelerSteering(int32_t mi_dv_leveler_steering);
    int SetMiDialogEnhancer(int32_t mi_dialog_enhancer);
    int SetMiSurroundCompressor(int32_t mi_surround_compressor);
    int SetMiIeqSteering(int32_t mi_ieq_steering);
    int SetDialogAmount(int32_t dialog_amount);
    int SetDialogDucking(int32_t dialog_ducking);
    int SetDialogEnable(int32_t dialog_enable);
    int SetVolumeLevelerAmount(int32_t volume_leveler_amount);
    int SetVolumeLevelerInTarget(int32_t volume_leveler_in_target);
    int SetVolumeLevelerOutTarget(int32_t volume_leveler_out_target);
    int SetVolumeLevelerEnable(int32_t volume_leveler_enable);
    int SetVolumeModelerCalibration(int32_t volume_modeler_calibration);
    int SetVolumeModelerEnable(int32_t volume_modeler_enable);
    int SetVolmaxBoost(int32_t volmax_boost);
    int SetBassBoost(int32_t bass_boost);
    int SetBassCutoffFreq(int32_t bass_cutoff_freq);
    int SetBassWidth(int32_t bass_width);
    int SetBassEnable(int32_t bass_enable);
    int SetBassExtractCutoffFreq(int32_t bass_extract_cutoff_freq);
    int SetBassExtractEnable(int32_t bass_extract_enable);
    int SetRegulatorSet(int32_t regulator_set);
    int SetRegulatorOverdrive(int32_t regulator_overdrive);
    int SetRegulatorTimbrePreserve(int32_t regulator_timbre_preserve);
    int SetRegulatorRelaxationAmt(int32_t regulator_relaxation_amt);
    int SetRegulatorSpkrDistEnable(int32_t regulator_spkr_dist_enable);
    int SetRegulatorEnable(int32_t regulator_enable);
    int SetVirtualBassMode(int32_t virtual_bass_mode);
    int SetVirtualBassSrcFreq(uint32_t virtual_bass_src_freq);
    int SetVirtualBassMixFreq(uint32_t virtual_bass_mix_freq);
    int SetVirtualBassOverallGain(int32_t virtual_bass_overall_gain);
    int SetVirtualBassSubgains(int32_t virtual_bass_subgains);
    int SetVirtualBassSlopeGain(int32_t virtual_bass_slope_gain);
    int SetFrontSpkAng(uint32_t front_spk_ang);
    int SetSurroundSpkAng(uint32_t surround_spk_ang);
    int SetHeightSpkAng(uint32_t height_spk_ang);
    int SetHeightFilterMode(int32_t height_filter_mode);
    int SetSurroundBoost(int32_t surround_boost);
    int SetSurroundDecoderEnable(int32_t surround_decoder_enable);
    int SetCalibration(int32_t calibration);
    int SetGraphicsEnable(int32_t graphics_enable);
    int SetGraphicsSet(uint32_t number_of_band, std::vector<uint32_t> frequencies, std::vector<int32_t> gains);
    int SetAudioOptimizerEnable(int32_t audio_optimizer_enable);
    int SetAudioOptimizerSet(int32_t audio_optimizer_set);
    int SetProcessOptimizerEnable(int32_t process_optimizer_enable);
    int SetProcessOptimizerSet(int32_t process_optimizer_set);
    int SetIeqEnable(int32_t ieq_enable);
    int SetIeqAmount(int32_t ieq_amount);
    int SetIeqSet(int32_t ieq_set);
    int SetOpMode(int op_mode);
    int SetPreset(std::string preset);
    void pa_qti_enable_geq_trumpet(int32_t gr_enable);

    int GetEnable();
    int GetPreset();
    int GetPregain();
    int GetPostgain();
    int GetSystemgain();
    int GetMiDvLevelerSteering();
    int GetMiDialogEnhancer();
    int GetMiSurroundCompressor();
    int GetMiIeqSteering();
    int GetDialogAmount();
    int GetDialogDucking();
    int GetDialogEnable();
    int GetVolumeLevelerAmount();
    int GetVolumeLevelerInTarget();
    int GetVolumeLevelerOutTarget();
    int GetVolumeLevelerEnable();
    int GetVolumeModelerCalibration();
    int GetVolumeModelerEnable();
    int GetVolmaxBoost();
    int GetBassBoost();
    int GetBassCutoffFreq();
    int GetBassWidth();
    int GetBassEnable();
    int GetBassExtractCutoffFreq();
    int GetBassExtractEnable();
    int GetRegulatorSet();
    int GetRegulatorOverdrive();
    int GetRegulatorTimbrePreserve();
    int GetRegulatorRelaxationAmt();
    int GetRegulatorSpkrDistEnable();
    int GetRegulatorEnable();
    int GetVirtualBassMode();
    int GetVirtualBassSrcFreq();
    int GetVirtualBassMixFreq();
    int GetVirtualBassOverallGain();
    int GetVirtualBassSubgains();
    int GetVirtualBassSlopeGain();
    int GetFrontSpkAng();
    int GetSurroundSpkAng();
    int GetHeightSpkAng();
    int GetHeightFilterMode();
    int GetSurroundBoost();
    int GetSurroundDecoderEnable();
    int GetCalibration();
    int GetGraphicsEnable();
    int GetGraphicsSet();
    int GetAudioOptimizerEnable();
    int GetAudioOptimizerSet();
    int GetProcessOptimizerEnable();
    int GetProcessOptimizerSet();
    int GetIeqEnable();
    int GetIeqAmount();
    int GetIeqSet();
    int GetOpMode();

    int Create();
    int Release();
    int set_effect_command_parameter(pa_qti_effect_param_t *values);
    void pa_qti_set_all_param_from_xml(daws_dap_config *xml_config,
        int32_t preset);
    int32_t pa_qti_parse_dlb_xml(daws_dap_config *xml_config);
    void AddListeners();
    void SetPropertiesFromDB();

    typedef struct audproc_dap_preset_param_t {
        char preset_cmd[100];
    } audproc_dap_preset_param_t;

#ifdef HAVE_SYSTEMD

    /** D-Bus Controller property handlers */
    static int property_get_enable(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_enable(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_preset(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_preset(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_pregain(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_pregain(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_postgain(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_postgain(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_systemgain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_systemgain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_mi_dv_leveler_steering(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_mi_dv_leveler_steering(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_mi_dialog_enhancer(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_mi_dialog_enhancer(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_mi_surround_compressor(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_mi_surround_compressor(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_mi_ieq_steering(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_mi_ieq_steering(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_dialog_amount(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_dialog_amount(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_dialog_ducking(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_dialog_ducking(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_dialog_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_dialog_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_volume_leveler_amount(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_volume_leveler_amount(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_volume_leveler_in_target(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_volume_leveler_in_target(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_volume_leveler_out_target(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_volume_leveler_out_target(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_volume_leveler_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_volume_leveler_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_volume_modeler_calibration(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_volume_modeler_calibration(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_volume_modeler_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_volume_modeler_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_volmax_boost(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_volmax_boost(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_bass_boost(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_bass_boost(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_bass_cutoff_freq(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_set_bass_cutoff_freq(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_get_bass_width(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_bass_width(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_bass_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_bass_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_bass_extract_cutoff_freq(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_bass_extract_cutoff_freq(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_bass_extract_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_bass_extract_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_regulator_set(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_regulator_set(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_regulator_overdrive(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_regulator_overdrive(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_regulator_timbre_preserve(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_regulator_timbre_preserve(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_regulator_relaxation_amt(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_regulator_relaxation_amt(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_regulator_spkr_dist_enable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_regulator_spkr_dist_enable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_regulator_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_set_regulator_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_get_virtual_bass_mode(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_virtual_bass_mode(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_virtual_bass_src_freq(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_virtual_bass_src_freq(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_virtual_bass_mix_freq(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_virtual_bass_mix_freq(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_virtual_bass_overall_gain(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_virtual_bass_overall_gain(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_virtual_bass_subgains(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_virtual_bass_subgains(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_virtual_bass_slope_gain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_virtual_bass_slope_gain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_front_spk_ang(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_front_spk_ang(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_surround_spk_ang(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_set_surround_spk_ang(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_get_height_spk_ang(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_height_spk_ang(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_height_filter_mode(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_height_filter_mode(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_surround_boost(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_surround_boost(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_surround_decoder_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_surround_decoder_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_calibration(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_calibration(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_graphics_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_graphics_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_graphics_set(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_graphics_set(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_audio_optimizer_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_audio_optimizer_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_audio_optimizer_set(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_audio_optimizer_set(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_process_optimizer_enable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_process_optimizer_enable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_process_optimizer_set(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_process_optimizer_set(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_get_ieq_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_ieq_enable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_ieq_amount(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_ieq_amount(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_ieq_set(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_ieq_set(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_op_mode(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_op_mode(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

#endif
};
#endif  // AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_TRUMPET_H_
