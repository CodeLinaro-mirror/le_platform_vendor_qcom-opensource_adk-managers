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
#include <dlfcn.h>
#include <fstream>
#include <iostream>
#include <mutex>
#include <string>
#include <tuple>
#include "adk/ipc/servicefactory.h"
#include "adk/log.h"
#include "effect-controller.h"

using namespace std::placeholders;
std::mutex pa5;

const sd_bus_vtable Trumpet::trumpet_dbus_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_WRITABLE_PROPERTY("Enable", "i", Trumpet::property_get_enable,
        Trumpet::property_set_enable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Pregain", "i", Trumpet::property_get_pregain,
        Trumpet::property_set_pregain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Postgain", "i", Trumpet::property_get_postgain,
        Trumpet::property_set_postgain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Systemgain", "i",
        Trumpet::property_get_systemgain,
        Trumpet::property_set_systemgain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Preset", "s", Trumpet::property_get_preset,
        Trumpet::property_set_preset, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MiDvLevelerSteering", "i",
        Trumpet::property_get_mi_dv_leveler_steering,
        Trumpet::property_set_mi_dv_leveler_steering, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MiDialogEnhancer", "i",
        Trumpet::property_get_mi_dialog_enhancer,
        Trumpet::property_set_mi_dialog_enhancer, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MiSurroundCompressor", "i",
        Trumpet::property_get_mi_surround_compressor,
        Trumpet::property_set_mi_surround_compressor, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MiIeqSteering", "i",
        Trumpet::property_get_mi_ieq_steering,
        Trumpet::property_set_mi_ieq_steering, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DialogAmount", "i",
        Trumpet::property_get_dialog_amount,
        Trumpet::property_set_dialog_amount, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DialogDucking", "i",
        Trumpet::property_get_dialog_ducking,
        Trumpet::property_set_dialog_ducking, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DialogEnable", "i",
        Trumpet::property_get_dialog_enable,
        Trumpet::property_set_dialog_enable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VolumeLevelerAmount", "i",
        Trumpet::property_get_volume_leveler_amount,
        Trumpet::property_set_volume_leveler_amount, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VolumeLevelerInTarget", "i",
        Trumpet::property_get_volume_leveler_in_target,
        Trumpet::property_set_volume_leveler_in_target, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VolumeLevelerOutTarget", "i",
        Trumpet::property_get_volume_leveler_out_target,
        Trumpet::property_set_volume_leveler_out_target, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VolumeLevelerEnable", "i",
        Trumpet::property_get_volume_leveler_enable,
        Trumpet::property_set_volume_leveler_enable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VolumeModelerCalibration", "i",
        Trumpet::property_get_volume_modeler_calibration,
        Trumpet::property_set_volume_modeler_calibration,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VolumeModelerEnable", "i",
        Trumpet::property_get_volume_modeler_enable,
        Trumpet::property_set_volume_modeler_enable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VolmaxBoost", "i",
        Trumpet::property_get_volmax_boost,
        Trumpet::property_set_volmax_boost, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassBoost", "i", Trumpet::property_get_bass_boost,
        Trumpet::property_set_bass_boost, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassCutoffFreq", "i",
        Trumpet::property_get_bass_cutoff_freq,
        Trumpet::property_set_bass_cutoff_freq, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassWidth", "i", Trumpet::property_get_bass_width,
        Trumpet::property_set_bass_width, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassEnable", "i",
        Trumpet::property_get_bass_enable,
        Trumpet::property_set_bass_enable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassExtractCutoffFreq", "i",
        Trumpet::property_get_bass_extract_cutoff_freq,
        Trumpet::property_set_bass_extract_cutoff_freq, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassExtractEnable", "i",
        Trumpet::property_get_bass_extract_enable,
        Trumpet::property_set_bass_extract_enable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("RegulatorSet", "i",
        Trumpet::property_get_regulator_set,
        Trumpet::property_set_regulator_set, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("RegulatorOverdrive", "i",
        Trumpet::property_get_regulator_overdrive,
        Trumpet::property_set_regulator_overdrive, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("RegulatorTimbrePreserve", "i",
        Trumpet::property_get_regulator_timbre_preserve,
        Trumpet::property_set_regulator_timbre_preserve, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("RegulatorRelaxationAmt", "i",
        Trumpet::property_get_regulator_relaxation_amt,
        Trumpet::property_set_regulator_relaxation_amt, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("RegulatorSpkrDistEnable", "i",
        Trumpet::property_get_regulator_spkr_dist_enable,
        Trumpet::property_set_regulator_spkr_dist_enable,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("RegulatorEnable", "i",
        Trumpet::property_get_regulator_enable,
        Trumpet::property_set_regulator_enable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VirtualBassMode", "i",
        Trumpet::property_get_virtual_bass_mode,
        Trumpet::property_set_virtual_bass_mode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VirtualBassSrcFreq", "u",
        Trumpet::property_get_virtual_bass_src_freq,
        Trumpet::property_set_virtual_bass_src_freq, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VirtualBassMixFreq", "u",
        Trumpet::property_get_virtual_bass_mix_freq,
        Trumpet::property_set_virtual_bass_mix_freq, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VirtualBassOverallGain", "i",
        Trumpet::property_get_virtual_bass_overall_gain,
        Trumpet::property_set_virtual_bass_overall_gain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VirtualBassSubgains", "i",
        Trumpet::property_get_virtual_bass_subgains,
        Trumpet::property_set_virtual_bass_subgains, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VirtualBassSlopeGain", "i",
        Trumpet::property_get_virtual_bass_slope_gain,
        Trumpet::property_set_virtual_bass_slope_gain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("FrontSpkAng", "u",
        Trumpet::property_get_front_spk_ang,
        Trumpet::property_set_front_spk_ang, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("SurroundSpkAng", "u",
        Trumpet::property_get_surround_spk_ang,
        Trumpet::property_set_surround_spk_ang, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("HeightSpkAng", "u",
        Trumpet::property_get_height_spk_ang,
        Trumpet::property_set_height_spk_ang, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("HeightFilterMode", "i",
        Trumpet::property_get_height_filter_mode,
        Trumpet::property_set_height_filter_mode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("SurroundBoost", "i",
        Trumpet::property_get_surround_boost,
        Trumpet::property_set_surround_boost, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("SurroundDecoderEnable", "i",
        Trumpet::property_get_surround_decoder_enable,
        Trumpet::property_set_surround_decoder_enable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Calibration", "i",
        Trumpet::property_get_calibration,
        Trumpet::property_set_calibration, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Graphics_eq", "a{sv}",
        Trumpet::property_get_graphics_set,
        Trumpet::property_set_graphics_set, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AudioOptimizerEnable", "i",
        Trumpet::property_get_audio_optimizer_enable,
        Trumpet::property_set_audio_optimizer_enable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AudioOptimizerSet", "i",
        Trumpet::property_get_audio_optimizer_set,
        Trumpet::property_set_audio_optimizer_set, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("ProcessOptimizerEnable", "i",
        Trumpet::property_get_process_optimizer_enable,
        Trumpet::property_set_process_optimizer_enable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("ProcessOptimizerSet", "i",
        Trumpet::property_get_process_optimizer_set,
        Trumpet::property_set_process_optimizer_set, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("IeqEnable", "i", Trumpet::property_get_ieq_enable,
        Trumpet::property_set_ieq_enable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("IeqAmount", "i", Trumpet::property_get_ieq_amount,
        Trumpet::property_set_ieq_amount, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("IeqSet", "i", Trumpet::property_get_ieq_set,
        Trumpet::property_set_ieq_set, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Virtualization", "b", Trumpet::property_get_op_mode,
        Trumpet::property_set_op_mode, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_VTABLE_END};

Trumpet::Trumpet(EffectsController *effect_controller)
    : effect_controller_{effect_controller} {
    ADK_LOG_DEBUG("%s", __func__);
    enable_ = 0;
    pregain_ = 0;
    postgain_ = 0;
    systemgain_ = 0;
    mi_dv_leveler_steering_ = 0;
    mi_dialog_enhancer_ = 0;
    mi_surround_compressor_ = 0;
    mi_ieq_steering_ = 0;
    dialog_amount_ = 0;
    dialog_ducking_ = 0;
    dialog_enable_ = 0;
    volume_leveler_amount_ = 0;
    volume_leveler_in_target_ = 0;
    volume_leveler_out_target_ = 0;
    volume_leveler_enable_ = 0;
    volume_modeler_calibration_ = 0;
    volume_modeler_enable_ = 0;
    volmax_boost_ = 0;
    bass_boost_ = 0;
    bass_cutoff_freq_ = 0;
    bass_width_ = 0;
    bass_enable_ = 0;
    bass_extract_cutoff_freq_ = 0;
    bass_extract_enable_ = 0;
    regulator_set_ = 0;
    regulator_overdrive_ = 0;
    regulator_timbre_preserve_ = 0;
    regulator_relaxation_amt_ = 0;
    regulator_spkr_dist_enable_ = 0;
    regulator_enable_ = 0;
    virtual_bass_mode_ = 0;
    virtual_bass_src_freq_ = 0;
    virtual_bass_mix_freq_ = 0;
    virtual_bass_overall_gain_ = 0;
    virtual_bass_subgains_ = 0;
    virtual_bass_slope_gain_ = 0;
    front_spk_ang_ = 0;
    surround_spk_ang_ = 0;
    height_spk_ang_ = 0;
    height_filter_mode_ = 0;
    surround_boost_ = 0;
    surround_decoder_enable_ = 0;
    calibration_ = 0;
    graphics_enable_ = 0;
    graphics_set_ = 0;
    audio_optimizer_enable_ = 0;
    audio_optimizer_set_ = 0;
    process_optimizer_enable_ = 0;
    process_optimizer_set_ = 0;
    ieq_enable_ = 0;
    ieq_amount_ = 0;
    ieq_set_ = 0;
    op_mode_ = 0;
    frequencies_.resize(20);
    gains_.resize(20);
}

int Trumpet::Init() {
    SetPropertiesFromDB();
    bool is_custom = false;
    int32_t rc = 0;
    xml_config_status_ = -1;
    if (effect_controller_->GetAudioManger().Load(keq_custom, &is_custom)) {
        ADK_LOG_INFO("Initial is_custom : %d\n", is_custom);
    } else {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Unable to load initial cur_preset from DB\n");
    }
    Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    if (effect_controller_->GetDbusConn()) {
        int r = sd_bus_add_object_vtable(effect_controller_->GetDbusConn(), NULL,
            TRUMPET_DBUS_OBJ_PATH,  // object path
            TRUMPET_DBUS_IF_NAME,   // interface name
            trumpet_dbus_vtable, this);

        if (r < 0) {
            ADK_LOG_ERROR("EffectsController::%s ", __func__);
            ADK_LOG_ERROR("Trumpet VTable creation failed\n");
            return r;
        } else {
            ADK_LOG_DEBUG("EffectsController::%s ", __func__);
            ADK_LOG_DEBUG("Trumpet VTable creation success \n");
            sd_bus_emit_object_added(effect_controller_->GetDbusConn(),
                TRUMPET_DBUS_OBJ_PATH);
        }
    }
    pa_qti_parse_dlb_xml(&xml_config_);
    ADK_LOG_INFO("Initial xml_config_status is : %d\n", xml_config_status_);

    return 0;
}

void Trumpet::SetPropertiesFromDB() {
    int32_t temp_enable;
    if (effect_controller_->GetAudioManger().Load(ktp_enable, &temp_enable)) {
        ADK_LOG_INFO("'enable' read from database %d\n", temp_enable);
        SetEnable(static_cast<int32_t>(temp_enable));
    }

    int32_t temp_pregain;
    if (effect_controller_->GetAudioManger().Load(ktp_pregain, &temp_pregain)) {
        ADK_LOG_INFO("'pregain' read from database %d\n", temp_pregain);
        SetPregain(static_cast<int32_t>(temp_pregain));
    }

    int32_t temp_postgain;
    if (effect_controller_->GetAudioManger().Load(ktp_postgain, &temp_postgain)) {
        ADK_LOG_INFO("'postgain' read from database %d\n", temp_postgain);
        SetPregain(static_cast<int32_t>(temp_postgain));
    }

    int32_t temp_systemgain;
    if (effect_controller_->GetAudioManger().Load(ktp_systemgain,
            &temp_systemgain)) {
        ADK_LOG_INFO("'systemgain' read from database %d\n", temp_systemgain);
        SetSystemgain(static_cast<int32_t>(temp_systemgain));
    }
    // virtualization
    int32_t temp_op_mode;
    if (effect_controller_->GetAudioManger().Load(ktp_op_mode, &temp_op_mode)) {
        ADK_LOG_INFO("'virtualization' read from database %d\n", temp_op_mode);
        SetOpMode(static_cast<int32_t>(temp_op_mode));
    }

    uint32_t number_of_band;
    int32_t temp1;

    if (effect_controller_->GetAudioManger().Load(ktp_graphics_eq_num_bands,
            &temp1)) {
        ADK_LOG_INFO("'number_of_band_' read from database %d\n", temp1);
        number_of_band = temp1;
    } else {
        ADK_LOG_INFO("'ktp_graphics_eq_num_bands' failed to read from database \n");
        number_of_band = 0;
    }
    std::vector<uint32_t> temp_frequencies(number_of_band);
    std::vector<int32_t> temp_gains(number_of_band);
    ADK_LOG_INFO("Line %d \n", __LINE__);

    int32_t temp2;
    for (int i = 0; i < number_of_band; i++) {
        std::string str = ktp_graphics_eq_frequencies_str + "." + std::to_string(i) + "." + ktp_type_int_str;
        std::cout << str << std::endl;
        if (effect_controller_->GetAudioManger().Load(str, &temp2)) {
            ADK_LOG_INFO("frequencies: %d\n", temp2);
            temp_frequencies[i] = temp2;
        } else {
            ADK_LOG_ERROR(
                "Line %d Reading %d th element of frequencies from database failed ",
                __LINE__, i);
            break;
        }
    }

    for (int i = 0; i < number_of_band; i++) {
        std::string str = ktp_graphics_eq_gains_str + "." + std::to_string(i) + "." + ktp_type_int_str;
        if (effect_controller_->GetAudioManger().Load(str.c_str(), &temp2)) {
            ADK_LOG_INFO("gains: %d\n", temp2);
            temp_gains[i] = temp2;
        } else {
            ADK_LOG_ERROR(
                "Line %d Reading %d th element of gains from database failed ",
                __LINE__, i);
            break;
        }
    }
    SetGraphicsSet(number_of_band, temp_frequencies, temp_gains);

    std::string temp_preset;
    if (effect_controller_->GetAudioManger().Load(ktp_preset, &temp_preset)) {
        ADK_LOG_INFO("'preset' read from database %s\n", temp_preset);
        SetPreset(static_cast<std::string>(temp_preset));
    }

}

int Trumpet::Create() {
    ADK_LOG_DEBUG("Trumpet1::%s ", __func__);
    pa5.lock();
    // port_effect_handle_ = pa_qti_port_effect_create( SL_IID_TRUMPET_UUID,
    // (const char *)effect_controller_->GetPortId());
    if (nullptr == port_effect_handle_) {
        port_effect_handle_ = pa_qti_port_effect_create(
            SL_IID_TRUMPET_UUID,
            "speaker");  // now we harded the string, once we get
    }                    // the portID we will use it
    pa5.unlock();
    if (nullptr == port_effect_handle_) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
        return -1;
    }
    ADK_LOG_DEBUG("Trumpet::%s ", __func__);
    ADK_LOG_DEBUG("success port_effect_handle_ %p \n", port_effect_handle_);
    return 0;
}

int Trumpet::set_effect_command_parameter(pa_qti_effect_param_t *values) {
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int32_t);
    /* This size can be used for all parameters with single integer value */
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];

    pa5.lock();
    rc = pa_qti_effect_command(port_effect_handle_, PA_QTI_EFFECT_CMD_SET_PARAM,
        array_size, (void *)values, reply_size,
        (void *)&reply_data);
    pa5.unlock();
    if (rc != 0)
        ADK_LOG_ERROR("PA QTI trumpet effect for return error\n", rc);
    return 0;
}

int Trumpet::Release() {
    int r;
    if (r < 0)
        return r;
    pa5.lock();
    r = pa_qti_port_effect_release(port_effect_handle_);
    pa5.unlock();
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_port_effect_release failed %d", r);
        return r;
    }
    port_effect_handle_ = nullptr;
    return r;
}

int32_t Trumpet::pa_qti_parse_dlb_xml(daws_dap_config *xml_config) {
    void *handle_trumpet = dlopen("/usr/lib64/libtrumpetxmlparser.so", RTLD_LAZY);
    const char *error_trumpet = NULL;
    int status = -1;

    if (handle_trumpet == NULL) {
        ADK_LOG_ERROR("Failed to open libtrumpetxmlparser.so with error %s\n",
            dlerror());
    } else {
        /* prototype of the certification function */
        typedef int32_t (*_daws_dap_xml_parser)(const char *, int, unsigned,
            void *);

        _daws_dap_xml_parser daws_dap_xml_parser =
            (_daws_dap_xml_parser)dlsym(handle_trumpet, "daws_dap_xml_parser");
        error_trumpet = dlerror();

        if (error_trumpet != NULL)
            ADK_LOG_ERROR("%s\n", error_trumpet);

        if (daws_dap_xml_parser == NULL) {
            ADK_LOG_ERROR(
                "Failed to find the function daws_dap_xml_parser \
                      in libtrumpetxmlparser.so\n");
        } else {
            status = daws_dap_xml_parser("/data/tune.xml", 0, 48000, xml_config);
            xml_config_status_ = 0;
            ADK_LOG_ERROR("XML parser is success \n");
        }
        dlclose(handle_trumpet);
    }

    return status;
}

void Trumpet::pa_qti_set_all_param_from_xml(daws_dap_config *xml_config,
    int32_t preset) {
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int32_t);
    /* This size can be used for all parameters with single integer value */
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);

    /* pregain */
    *(int32_t *)values->data = TRUMPET_PARAM_PREGAIN;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.pregain, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* postgain */
    *(int32_t *)values->data = TRUMPET_PARAM_POSTGAIN;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.postgain, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* systemgain */
    *(int32_t *)values->data = TRUMPET_PARAM_SYSTEMGAIN;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.systemgain, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* mi dv leveler steering enable */
    *(int32_t *)values->data = TRUMPET_PARAM_MI_DV_LEVELER_STEERING;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.mi_dv_leveler_steering_enable,
        values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* mi dialog enhancer */
    *(int32_t *)values->data = TRUMPET_PARAM_MI_DIALOG_ENHANCER;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.mi_dialog_enhancer_steering_enable,
        values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* mi surround compressor */
    *(int32_t *)values->data = TRUMPET_PARAM_MI_SURROUND_COMPRESSOR;
    memcpy(
        (values->data + values->psize),
        &xml_config->profiles[preset].cp.mi_surround_compressor_steering_enable,
        values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* mi ieq steering */
    *(int32_t *)values->data = TRUMPET_PARAM_MI_IEQ_STEERING;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.mi_ieq_steering_enable,
        values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* dialog enhancer amount */
    *(int32_t *)values->data = TRUMPET_PARAM_DIALOG_AMOUNT;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.dialog_enhancer_amount,
        values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* dialog ducking */
    *(int32_t *)values->data = TRUMPET_PARAM_DIALOG_DUCKING;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.dialog_enhancer_ducking,
        values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* dialog enable */
    *(int32_t *)values->data = TRUMPET_PARAM_DIALOG_ENABLE;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.dialog_enhancer_enable,
        values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* volume leveler amount */
    *(int32_t *)values->data = TRUMPET_PARAM_VOLUME_LEVELER_AMOUNT;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.volume_leveler_amount, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    /* volume leveler in target */
    *(int32_t *)values->data = TRUMPET_PARAM_VOLUME_LEVELER_IN_TARGET;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.volume_leveler_in_target,
        values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* volume leveler out target */
    *(int32_t *)values->data = TRUMPET_PARAM_VOLUME_LEVELER_OUT_TARGET;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.volume_leveler_out_target,
        values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* volume leveler enable */
    *(int32_t *)values->data = TRUMPET_PARAM_VOLUME_LEVELER_ENABLE;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.volume_leveler_enable, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* volume modeler calibration */
    *(int32_t *)values->data = TRUMPET_PARAM_VOLUME_MODELER_CALIBRATION;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.volume_modeler_calibration,
        values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* volume modeler enable */
    *(int32_t *)values->data = TRUMPET_PARAM_VOLUME_MODELER_ENABLE;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.volume_modeler_enable, values->vsize);

    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* volmax boost */
    *(int32_t *)values->data = TRUMPET_PARAM_VOLMAX_BOOST;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.volmax_boost, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* bass boost */
    *(int32_t *)values->data = TRUMPET_PARAM_BASS_BOOST;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.be_boost, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* cut off freq bass */
    *(int32_t *)values->data = TRUMPET_PARAM_BASS_CUTOFF_FREQ;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.be_cutoff_freq, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    /* bass width */
    *(int32_t *)values->data = TRUMPET_PARAM_BASS_WIDTH;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.be_width, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* bass enable */
    *(int32_t *)values->data = TRUMPET_PARAM_BASS_ENABLE;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.be_enable, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* cut off freq bass extraction */
    *(int32_t *)values->data = TRUMPET_PARAM_BASS_EXTRACT_CUTOFF_FREQ;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.bex_cutoff_freq, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* bass extraction enable */
    *(int32_t *)values->data = TRUMPET_PARAM_BASS_EXTRACT_ENABLE;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.bex_enable, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    /* front speaker angle */
    *(int32_t *)values->data = TRUMPET_PARAM_FRONT_SPK_ANG;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.virtualizer_front_speaker_angle,
        values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* surround speaker angle */
    *(int32_t *)values->data = TRUMPET_PARAM_SURROUND_SPK_ANG;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.virtualizer_surround_speaker_angle,
        values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* height speaker angle */
    *(int32_t *)values->data = TRUMPET_PARAM_HEIGHT_SPK_ANG;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.virtualizer_height_speaker_angle,
        values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* height filter mode */
    *(int32_t *)values->data = TRUMPET_PARAM_HEIGHT_FILTER_MODE;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.height_filter_mode, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* surround boost */
    *(int32_t *)values->data = TRUMPET_PARAM_SURROUND_BOOST;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.surround_boost, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    /* surround decoder enable */
    *(int32_t *)values->data = TRUMPET_PARAM_SURROUND_DECODER_ENABLE;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.surround_decoder_enable,
        values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* calibration boost */
    *(int32_t *)values->data = TRUMPET_PARAM_CALIBRATION;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.calibration_boost, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* regulator overdrive */
    *(int32_t *)values->data = TRUMPET_PARAM_REGULATOR_OVERDRIVE;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.regulator.overdrive, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* timbre preservation */
    *(int32_t *)values->data = TRUMPET_PARAM_REGULATOR_TIMBRE_PRESERVE;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.regulator.timbre_preservation,
        values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* relaxation_amount */
    *(int32_t *)values->data = TRUMPET_PARAM_REGULATOR_RELAXATION_AMT;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.regulator.relaxation_amount,
        values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* speaker distortion enable */
    *(int32_t *)values->data = TRUMPET_PARAM_REGULATOR_SPKR_DIST_ENABLE;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.regulator.speaker_dist_enable,
        values->vsize);

    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* regulator enable */
    *(int32_t *)values->data = TRUMPET_PARAM_REGULATOR_ENABLE;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.regulator_enable, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* graphics equalizer enable */
    *(int32_t *)values->data = TRUMPET_PARAM_GRAPHICS_ENABLE;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.graphic_equalizer_enable,
        values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* audio optimizer enable */
    *(int32_t *)values->data = TRUMPET_PARAM_AUDIO_OPTIMIZER_ENABLE;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.audio_optimizer_enable,
        values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    /* process optimizer enable */
    *(int32_t *)values->data = TRUMPET_PARAM_PROCESS_OPTIMIZER_ENABLE;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.proc_optimizer_enable, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* ieq enable */
    *(int32_t *)values->data = TRUMPET_PARAM_IEQ_ENABLE;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.ieq_enable, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    /* ieq amount */
    *(int32_t *)values->data = TRUMPET_PARAM_IEQ_AMOUNT;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.ieq_amount, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* vb mode */
    *(int32_t *)values->data = TRUMPET_PARAM_VIRTUAL_BASS_MODE;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.vb.mode, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* vb overall_gain */
    *(int32_t *)values->data = TRUMPET_PARAM_VIRTUAL_BASS_OVERALL_GAIN;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.vb.overall_gain, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* vb slope_gain */
    *(int32_t *)values->data = TRUMPET_PARAM_VIRTUAL_BASS_SLOPE_GAIN;
    memcpy((values->data + values->psize),
        &xml_config->profiles[preset].cp.vb.slope_gain, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    SetOpMode(xml_config->profiles[preset].cp.spkr_virt_mode);

    /*
   * From this point, all the parameters have different size.
   * Till this point, each parameter was 4 bytes long.
   */

    /* regulator tuning */
    audproc_dap_regulator_set_param_t regulator;

    /* This size can be used for all parameters with single integer value */
    array_size = sizeof(pa_qti_effect_param_t) + sizeof(int32_t) + sizeof(audproc_dap_regulator_set_param_t);
    uint32_t buf_regulator[array_size];

    values = (pa_qti_effect_param_t *)buf_regulator;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(audproc_dap_regulator_set_param_t);

    regulator.bands_num = xml_config->profiles[preset].cp.regulator.bands_num;
    memcpy(regulator.freqs, xml_config->profiles[preset].cp.regulator.freqs,
        sizeof(regulator.freqs));
    memcpy(regulator.thresh_low,
        xml_config->profiles[preset].cp.regulator.thresh_low,
        sizeof(regulator.thresh_low));
    memcpy(regulator.thresh_high,
        xml_config->profiles[preset].cp.regulator.thresh_high,
        sizeof(regulator.thresh_high));
    memcpy(regulator.isolated_bands,
        xml_config->profiles[preset].cp.regulator.isolated_bands,
        sizeof(regulator.isolated_bands));

    *(int32_t *)values->data = TRUMPET_PARAM_REGULATOR_SET;
    memcpy((values->data + values->psize), &regulator, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* graphics equalizer set */
    audproc_dap_graphic_set_param_t graph;

    array_size = sizeof(pa_qti_effect_param_t) + sizeof(int32_t) + sizeof(audproc_dap_graphic_set_param_t);
    uint32_t buf_graph[array_size];

    values = (pa_qti_effect_param_t *)buf_graph;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(audproc_dap_graphic_set_param_t);

    graph.graphic_equalizer_num =
        xml_config->profiles[preset].cp.graphic_equalizer_num;
    memcpy(graph.graphic_equalizer_freqs,
        xml_config->profiles[preset].cp.graphic_equalizer_freqs,
        sizeof(graph.graphic_equalizer_freqs));
    memcpy(graph.graphic_equalizer_gains,
        xml_config->profiles[preset].cp.graphic_equalizer_gains,
        sizeof(graph.graphic_equalizer_gains));

    *(int32_t *)values->data = TRUMPET_PARAM_GRAPHICS_SET;
    memcpy((values->data + values->psize), &graph, values->vsize);
    pa5.lock();
    rc = pa_qti_effect_command(port_effect_handle_, PA_QTI_EFFECT_CMD_SET_PARAM,
        array_size, (void *)values, reply_size,
        (void *)&reply_data);

    pa5.unlock();
    if (rc != 0)
        ADK_LOG_ERROR("PA QTI trumpet effect for GEQ set returns %d\n", rc);

    /* audio optimizer set */
    audproc_dap_audio_optimizer_set_param_t aud;

    array_size = sizeof(pa_qti_effect_param_t) + sizeof(int32_t) + sizeof(audproc_dap_audio_optimizer_set_param_t);
    uint32_t buf_aud[array_size];

    values = (pa_qti_effect_param_t *)buf_aud;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(audproc_dap_audio_optimizer_set_param_t);

    aud.audio_optimizer_bands_num =
        xml_config->profiles[preset].cp.audio_optimizer_bands_num;
    memcpy(aud.audio_optimizer_freq,
        xml_config->profiles[preset].cp.audio_optimizer_freq,
        sizeof(aud.audio_optimizer_freq));
    memcpy(aud.audio_optimizer_gains,
        xml_config->profiles[preset].cp.audio_optimizer_gains,
        sizeof(aud.audio_optimizer_gains));

    *(int32_t *)values->data = TRUMPET_PARAM_AUDIO_OPTIMIZER_SET;
    memcpy((values->data + values->psize), &aud, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* process optimizer set */
    audproc_dap_process_optimizer_set_param_t proc;

    array_size = sizeof(pa_qti_effect_param_t) + sizeof(int32_t) + sizeof(audproc_dap_process_optimizer_set_param_t);
    uint32_t buf_proc[array_size];

    values = (pa_qti_effect_param_t *)buf_proc;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(audproc_dap_process_optimizer_set_param_t);

    proc.proc_optimizer_bands_num =
        xml_config->profiles[preset].cp.proc_optimizer_bands_num;
    memcpy(proc.proc_optimizer_freq,
        xml_config->profiles[preset].cp.proc_optimizer_freq,
        sizeof(proc.proc_optimizer_freq));
    memcpy(proc.proc_optimizer_gain,
        xml_config->profiles[preset].cp.proc_optimizer_gain,
        sizeof(proc.proc_optimizer_gain));

    *(int32_t *)values->data = TRUMPET_PARAM_PROCESS_OPTIMIZER_SET;
    memcpy((values->data + values->psize), &proc, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* ieq set */
    audproc_dap_ieq_param_t ieq;

    array_size = sizeof(pa_qti_effect_param_t) + sizeof(int32_t) + sizeof(audproc_dap_ieq_param_t);
    uint32_t buf_ieq[array_size];

    values = (pa_qti_effect_param_t *)buf_ieq;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(audproc_dap_ieq_param_t);

    ieq.ieq_num = xml_config->profiles[preset].cp.ieq_num;
    memcpy(ieq.ieq_freqs, xml_config->profiles[preset].cp.ieq_freqs,
        sizeof(ieq.ieq_freqs));
    memcpy(ieq.ieq_gains, xml_config->profiles[preset].cp.ieq_gains,
        sizeof(ieq.ieq_gains));

    *(int32_t *)values->data = TRUMPET_PARAM_IEQ_SET;
    memcpy((values->data + values->psize), &ieq, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    /* vb_src_freq */
    audproc_dap_virtual_bass_src_freq_param_t vb_src_freq;

    array_size = sizeof(pa_qti_effect_param_t) + sizeof(int32_t) + sizeof(audproc_dap_virtual_bass_src_freq_param_t);
    uint32_t buf_vb_scr[array_size];

    values = (pa_qti_effect_param_t *)buf_vb_scr;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(audproc_dap_virtual_bass_src_freq_param_t);

    vb_src_freq.low_src_freq = xml_config->profiles[preset].cp.vb.low_src_freq;
    vb_src_freq.high_src_freq = xml_config->profiles[preset].cp.vb.high_src_freq;

    *(int32_t *)values->data = TRUMPET_PARAM_VIRTUAL_BASS_SRC_FREQ;
    memcpy((values->data + values->psize), &vb_src_freq, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* vb_mix_freq */
    audproc_dap_virtual_bass_mix_freq_param_t vb_mix_freq;

    array_size = sizeof(pa_qti_effect_param_t) + sizeof(int32_t) + sizeof(audproc_dap_virtual_bass_mix_freq_param_t);
    uint32_t buf_vb_mix[array_size];

    values = (pa_qti_effect_param_t *)buf_vb_mix;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(audproc_dap_virtual_bass_mix_freq_param_t);

    vb_mix_freq.low_mix_freq = xml_config->profiles[preset].cp.vb.low_mix_freq;
    vb_mix_freq.high_mix_freq = xml_config->profiles[preset].cp.vb.high_mix_freq;

    *(int32_t *)values->data = TRUMPET_PARAM_VIRTUAL_BASS_MIX_FREQ;
    memcpy((values->data + values->psize), &vb_mix_freq, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);

    /* vb_subgain */
    audproc_dap_virtual_bass_subgain_param_t vb_subgain;

    array_size = sizeof(pa_qti_effect_param_t) + sizeof(int32_t) + sizeof(audproc_dap_virtual_bass_subgain_param_t);
    uint32_t buf_subgain[array_size];

    values = (pa_qti_effect_param_t *)buf_subgain;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(audproc_dap_virtual_bass_subgain_param_t);

    vb_subgain.subgains[0] = xml_config->profiles[preset].cp.vb.subgains[0];
    vb_subgain.subgains[1] = xml_config->profiles[preset].cp.vb.subgains[1];
    vb_subgain.subgains[2] = xml_config->profiles[preset].cp.vb.subgains[2];

    *(int32_t *)values->data = TRUMPET_PARAM_VIRTUAL_BASS_SUBGAINS;
    memcpy((values->data + values->psize), &vb_subgain, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
}

int Trumpet::GetEnable() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    pa_qti_effect_param_t *cmd_data, *reply_data;
    audproc_dap_enable_param_t audproc_dap_enable_param;
    /* since size of each parameter is sizeof(int32_t) */
    uint32_t cmd_size = sizeof(pa_qti_effect_param_t) + sizeof(int32_t);
    uint32_t reply_size = cmd_size + sizeof(audproc_dap_enable_param);
    uint32_t arr2[reply_size];
    uint32_t arr3[cmd_size];
    int32_t rc = 0;
    cmd_data = (pa_qti_effect_param_t *)arr3;

    cmd_data->psize = sizeof(int32_t);
    cmd_data->vsize = sizeof(int32_t);
    *(int32_t *)cmd_data->data = TRUMPET_PARAM_ENABLE;
    reply_data = (pa_qti_effect_param_t *)arr2;

    pa5.lock();
    rc = pa_qti_effect_command(port_effect_handle_, PA_QTI_EFFECT_CMD_GET_PARAM,
        cmd_size, (void *)cmd_data, reply_size,
        (void *)reply_data);
    pa5.unlock();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s failed error %s \n ", __LINE__, __func__,
            strerror(-rc));
        return rc;
    }
    memcpy(&audproc_dap_enable_param, reply_data->data, sizeof(int32_t));
    ADK_LOG_INFO("<<trumpet_effect>> present state : %d\n",
        audproc_dap_enable_param.enable);
    return rc;
}

int Trumpet::SetEnable(int32_t enable) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_ENABLE;
    memcpy((values->data + values->psize), &enable, values->vsize);
    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    enable_ = enable;
    if (effect_controller_->GetAudioManger().Save(ktp_enable, enable_))
        ADK_LOG_INFO("Trumpet saved enable to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save enable to database\n");
    return rc;
}

int Trumpet::GetPreset() {
    ADK_LOG_INFO("Line %d func %s", __LINE__, __func__);
    return 0;
}

int Trumpet::SetPreset(std::string preset) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t int_preset;
    const int INF = 999999999;
    if ("dynamic" == preset) {
        int_preset = PRESET_DYNAMIC_MODE;
    } else if ("movie" == preset) {
        int_preset = PRESET_MOVIE_MODE;
    } else if ("music" == preset) {
        int_preset = PRESET_MUSIC_MODE;
    } else if ("game" == preset) {
        int_preset = PRESET_GAME_MODE;
    } else if ("voice" == preset) {
        int_preset = PRESET_VOICE_MODE;
    } else if ("off" == preset) {
        int_preset = PRESET_OFF_MODE;
    } else {
        int_preset = INF;
        ADK_LOG_ERROR("INVALID PROFILE\n");
        return 0;
    }

    if (xml_config_status_ == 0) {
        ADK_LOG_INFO("XML parsing successful %d\n", xml_config_status_);
        pa_qti_set_all_param_from_xml(&xml_config_, int_preset);
        preset_ = preset;
        if (effect_controller_->GetAudioManger().Save(ktp_preset, preset_))
            ADK_LOG_INFO("Trumpet saved %s preset to database\n", preset_);
        else
            ADK_LOG_ERROR("Trumpet Unable to save preset to database\n");
    } else {
        ADK_LOG_ERROR("XML parsing failed, cannot set preset %d\n",
            xml_config_status_);
    }
    return 0;
}

int Trumpet::GetPregain() {
    pa_qti_effect_param_t *cmd_data, *reply_data;
    audproc_dap_pregain_param_t audproc_dap_pregain_param;
    /* since size of each parameter is sizeof(int32_t) */
    uint32_t cmd_size = sizeof(pa_qti_effect_param_t) + sizeof(int32_t);
    uint32_t reply_size = cmd_size + sizeof(audproc_dap_pregain_param);
    uint32_t arr2[reply_size];
    uint32_t arr3[cmd_size];
    int32_t rc = 0;
    int32_t temp_pregain;
    cmd_data = (pa_qti_effect_param_t *)arr3;

    cmd_data->psize = sizeof(int32_t);
    cmd_data->vsize = sizeof(int32_t);
    *(int32_t *)cmd_data->data = TRUMPET_PARAM_PREGAIN;
    reply_data = (pa_qti_effect_param_t *)arr2;

    pa5.lock();
    rc = pa_qti_effect_command(port_effect_handle_, PA_QTI_EFFECT_CMD_GET_PARAM,
        cmd_size, (void *)cmd_data, reply_size,
        (void *)reply_data);
    pa5.unlock();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s failed error %s \n ", __LINE__, __func__,
            strerror(-rc));
        if (effect_controller_->GetAudioManger().Load(ktp_pregain, &temp_pregain)) {
            ADK_LOG_INFO("'pregain' read from database %d\n", temp_pregain);
            pregain_ = temp_pregain;
        } else {
            ADK_LOG_INFO("'pregain' failed to read from database \n");
        }
    }
    memcpy(&audproc_dap_pregain_param, reply_data->data, sizeof(int32_t));

    ADK_LOG_INFO("<<trumpet_effect>> pregain value : %d\n",
        audproc_dap_pregain_param.pregain / QFACTOR);
    return rc;
}

int Trumpet::SetPregain(int32_t pregain) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_PREGAIN;
    memcpy((values->data + values->psize), &pregain, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    pregain_ = pregain;
    if (effect_controller_->GetAudioManger().Save(ktp_pregain, pregain_))
        ADK_LOG_INFO("Trumpet saved %d pregain to database\n", pregain_);
    else
        ADK_LOG_ERROR("Trumpet Unable to save pregain to database\n");
    return rc;
}

int Trumpet::GetPostgain() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    pa_qti_effect_param_t *cmd_data, *reply_data;
    audproc_dap_postgain_param_t audproc_dap_postgain_param;
    /* since size of each parameter is sizeof(int32_t) */
    uint32_t cmd_size = sizeof(pa_qti_effect_param_t) + sizeof(int32_t);
    uint32_t reply_size = cmd_size + sizeof(audproc_dap_postgain_param);
    uint32_t arr2[reply_size];
    uint32_t arr3[cmd_size];
    int32_t rc = 0;
    int32_t temp_postgain;
    cmd_data = (pa_qti_effect_param_t *)arr3;

    cmd_data->psize = sizeof(int32_t);
    cmd_data->vsize = sizeof(int32_t);
    *(int32_t *)cmd_data->data = TRUMPET_PARAM_POSTGAIN;
    reply_data = (pa_qti_effect_param_t *)arr2;

    pa5.lock();
    rc = pa_qti_effect_command(port_effect_handle_, PA_QTI_EFFECT_CMD_GET_PARAM,
        cmd_size, (void *)cmd_data, reply_size,
        (void *)reply_data);
    pa5.unlock();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s failed error %s \n ", __LINE__, __func__,
            strerror(-rc));
        if (effect_controller_->GetAudioManger().Load(ktp_postgain,
                &temp_postgain)) {
            ADK_LOG_INFO("'postgain' read from database %d\n", temp_postgain);
            postgain_ = temp_postgain;
        } else {
            ADK_LOG_INFO("'postgain' failed to read from database \n");
        }
        return rc;
    }
    memcpy(&audproc_dap_postgain_param, reply_data->data, sizeof(int32_t));

    ADK_LOG_INFO("<<trumpet_effect>> postgain value : %d\n",
        audproc_dap_postgain_param.postgain / QFACTOR);
    return rc;
}

int Trumpet::SetPostgain(int32_t postgain) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_POSTGAIN;
    memcpy((values->data + values->psize), &postgain, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    postgain_ = postgain;
    if (effect_controller_->GetAudioManger().Save(ktp_postgain, postgain_))
        ADK_LOG_INFO("Trumpet saved postgain to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save postgain to database\n");
    return rc;
}
int Trumpet::GetSystemgain() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    pa_qti_effect_param_t *cmd_data, *reply_data;
    audproc_dap_systemgain_param_t audproc_dap_systemgain_param;
    int32_t temp_systemgain;
    /* since size of each parameter is sizeof(int32_t) */
    uint32_t cmd_size = sizeof(pa_qti_effect_param_t) + sizeof(int32_t);
    uint32_t reply_size = cmd_size + sizeof(audproc_dap_systemgain_param);
    uint32_t arr2[reply_size];
    uint32_t arr3[cmd_size];
    int32_t rc = 0;
    cmd_data = (pa_qti_effect_param_t *)arr3;

    cmd_data->psize = sizeof(int32_t);
    cmd_data->vsize = sizeof(int32_t);
    *(int32_t *)cmd_data->data = TRUMPET_PARAM_SYSTEMGAIN;
    reply_data = (pa_qti_effect_param_t *)arr2;

    pa5.lock();
    rc = pa_qti_effect_command(port_effect_handle_, PA_QTI_EFFECT_CMD_GET_PARAM,
        cmd_size, (void *)cmd_data, reply_size,
        (void *)reply_data);
    pa5.unlock();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s failed error %s \n ", __LINE__, __func__,
            strerror(-rc));
        if (effect_controller_->GetAudioManger().Load(ktp_systemgain,
                &temp_systemgain)) {
            ADK_LOG_INFO("'systemgain' read from database %d\n", temp_systemgain);
            systemgain_ = temp_systemgain;
        } else {
            ADK_LOG_INFO("'systemgain' failed to read from database \n");
        }
        return rc;
    }
    memcpy(&audproc_dap_systemgain_param, reply_data->data, sizeof(int32_t));

    ADK_LOG_INFO("<<trumpet_effect>> systemgain value : %d\n",
        audproc_dap_systemgain_param.systemgain / QFACTOR);
    return rc;
}

int Trumpet::SetSystemgain(int32_t systemgain) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_SYSTEMGAIN;
    memcpy((values->data + values->psize), &systemgain, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    systemgain_ = systemgain;
    if (effect_controller_->GetAudioManger().Save(ktp_systemgain, systemgain_))
        ADK_LOG_INFO("Trumpet saved systemgain to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save systemgain to database\n");
    return rc;
}
int Trumpet::GetMiDvLevelerSteering() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_mi_dv_leveler_steering;
        if (effect_controller_->GetAudioManger().Load(
                ktp_mi_dv_leveler_steering, &temp_mi_dv_leveler_steering)) {
            ADK_LOG_INFO("'mi_dv_leveler_steering' read from database %d\n",
                temp_mi_dv_leveler_steering);
            mi_dv_leveler_steering_ = temp_mi_dv_leveler_steering;
        } else {
            ADK_LOG_INFO("'mi_dv_leveler_steering' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetMiDvLevelerSteering(int32_t mi_dv_leveler_steering) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_MI_DV_LEVELER_STEERING;
    memcpy((values->data + values->psize), &mi_dv_leveler_steering,
        values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    mi_dv_leveler_steering_ = mi_dv_leveler_steering;
    if (effect_controller_->GetAudioManger().Save(ktp_mi_dv_leveler_steering,
            mi_dv_leveler_steering_))
        ADK_LOG_INFO("Trumpet saved mi_dv_leveler_steering to database\n");
    else
        ADK_LOG_ERROR(
            "Trumpet Unable to save mi_dv_leveler_steering to database\n");
    return rc;
}
int Trumpet::GetMiDialogEnhancer() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_mi_dialog_enhancer;
        if (effect_controller_->GetAudioManger().Load(ktp_mi_dialog_enhancer,
                &temp_mi_dialog_enhancer)) {
            ADK_LOG_INFO("'mi_dialog_enhancer' read from database %d\n",
                temp_mi_dialog_enhancer);
            mi_dialog_enhancer_ = temp_mi_dialog_enhancer;
        } else {
            ADK_LOG_INFO("'mi_dialog_enhancer' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetMiDialogEnhancer(int32_t mi_dialog_enhancer) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_MI_DIALOG_ENHANCER;
    memcpy((values->data + values->psize), &mi_dialog_enhancer, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    mi_dialog_enhancer_ = mi_dialog_enhancer;
    if (effect_controller_->GetAudioManger().Save(ktp_mi_dialog_enhancer,
            mi_dialog_enhancer_))
        ADK_LOG_INFO("Trumpet saved mi_dialog_enhancer to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save mi_dialog_enhancer to database\n");
    return rc;
}
int Trumpet::GetMiSurroundCompressor() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_mi_surround_compressor;
        if (effect_controller_->GetAudioManger().Load(
                ktp_mi_surround_compressor, &temp_mi_surround_compressor)) {
            ADK_LOG_INFO("'mi_surround_compressor' read from database %d\n",
                temp_mi_surround_compressor);
            mi_surround_compressor_ = temp_mi_surround_compressor;
        } else {
            ADK_LOG_INFO("'mi_surround_compressor' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetMiSurroundCompressor(int32_t mi_surround_compressor) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_MI_SURROUND_COMPRESSOR;
    memcpy((values->data + values->psize), &mi_surround_compressor,
        values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    mi_surround_compressor_ = mi_surround_compressor;
    if (effect_controller_->GetAudioManger().Save(ktp_mi_surround_compressor,
            mi_surround_compressor_))
        ADK_LOG_INFO("Trumpet saved mi_surround_compressor to database\n");
    else
        ADK_LOG_ERROR(
            "Trumpet Unable to save mi_surround_compressor to database\n");
    return rc;
}
int Trumpet::GetMiIeqSteering() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_mi_ieq_steering;
        if (effect_controller_->GetAudioManger().Load(ktp_mi_ieq_steering,
                &temp_mi_ieq_steering)) {
            ADK_LOG_INFO("'mi_ieq_steering' read from database %d\n",
                temp_mi_ieq_steering);
            mi_ieq_steering_ = temp_mi_ieq_steering;
        } else {
            ADK_LOG_INFO("'mi_ieq_steering' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetMiIeqSteering(int32_t mi_ieq_steering) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_MI_IEQ_STEERING;
    memcpy((values->data + values->psize), &mi_ieq_steering, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    mi_ieq_steering_ = mi_ieq_steering;
    if (effect_controller_->GetAudioManger().Save(ktp_mi_ieq_steering,
            mi_ieq_steering_))
        ADK_LOG_INFO("Trumpet saved mi_ieq_steering to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save mi_ieq_steering to database\n");
    return rc;
}
int Trumpet::GetDialogAmount() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_dialog_amount;
        if (effect_controller_->GetAudioManger().Load(ktp_dialog_amount,
                &temp_dialog_amount)) {
            ADK_LOG_INFO("'dialog_amount' read from database %d\n",
                temp_dialog_amount);
            dialog_amount_ = temp_dialog_amount;
        } else {
            ADK_LOG_INFO("'dialog_amount' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetDialogAmount(int32_t dialog_amount) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_DIALOG_AMOUNT;
    memcpy((values->data + values->psize), &dialog_amount, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    dialog_amount_ = dialog_amount;
    if (effect_controller_->GetAudioManger().Save(ktp_dialog_amount,
            dialog_amount_))
        ADK_LOG_INFO("Trumpet saved dialog_amount to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save dialog_amount to database\n");
    return rc;
}
int Trumpet::GetDialogDucking() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_dialog_ducking;
        if (effect_controller_->GetAudioManger().Load(ktp_dialog_ducking,
                &temp_dialog_ducking)) {
            ADK_LOG_INFO("'dialog_ducking' read from database %d\n",
                temp_dialog_ducking);
            dialog_ducking_ = temp_dialog_ducking;
        } else {
            ADK_LOG_INFO("'dialog_ducking' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetDialogDucking(int32_t dialog_ducking) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_DIALOG_DUCKING;
    memcpy((values->data + values->psize), &dialog_ducking, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    dialog_ducking_ = dialog_ducking;
    if (effect_controller_->GetAudioManger().Save(ktp_dialog_ducking,
            dialog_ducking_))
        ADK_LOG_INFO("Trumpet saved dialog_ducking to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save dialog_ducking to database\n");
    return rc;
}
int Trumpet::GetDialogEnable() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_dialog_enable;
        if (effect_controller_->GetAudioManger().Load(ktp_dialog_enable,
                &temp_dialog_enable)) {
            ADK_LOG_INFO("'dialog_enable' read from database %d\n",
                temp_dialog_enable);
            dialog_enable_ = temp_dialog_enable;
        } else {
            ADK_LOG_INFO("'dialog_enable' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetDialogEnable(int32_t dialog_enable) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_DIALOG_ENABLE;
    memcpy((values->data + values->psize), &dialog_enable, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    dialog_enable_ = dialog_enable;
    if (effect_controller_->GetAudioManger().Save(ktp_dialog_enable,
            dialog_enable_))
        ADK_LOG_INFO("Trumpet saved dialog_enable to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save dialog_enable to database\n");
    return rc;
}
int Trumpet::GetVolumeLevelerAmount() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_volume_leveler_amount;
        if (effect_controller_->GetAudioManger().Load(
                ktp_volume_leveler_amount, &temp_volume_leveler_amount)) {
            ADK_LOG_INFO("'volume_leveler_amount' read from database %d\n",
                temp_volume_leveler_amount);
            volume_leveler_amount_ = temp_volume_leveler_amount;
        } else {
            ADK_LOG_INFO("'volume_leveler_amount' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetVolumeLevelerAmount(int32_t volume_leveler_amount) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_VOLUME_LEVELER_AMOUNT;
    memcpy((values->data + values->psize), &volume_leveler_amount, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    volume_leveler_amount_ = volume_leveler_amount;
    if (effect_controller_->GetAudioManger().Save(ktp_volume_leveler_amount,
            volume_leveler_amount_))
        ADK_LOG_INFO("Trumpet saved volume_leveler_amount to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save volume_leveler_amount to database\n");
    return rc;
}
int Trumpet::GetVolumeLevelerInTarget() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_volume_leveler_in_target;
        if (effect_controller_->GetAudioManger().Load(
                ktp_volume_leveler_in_target, &temp_volume_leveler_in_target)) {
            ADK_LOG_INFO("'volume_leveler_in_target' read from database %d\n",
                temp_volume_leveler_in_target);
            volume_leveler_in_target_ = temp_volume_leveler_in_target;
        } else {
            ADK_LOG_INFO(
                "'volume_leveler_in_target' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetVolumeLevelerInTarget(int32_t volume_leveler_in_target) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_VOLUME_LEVELER_IN_TARGET;
    memcpy((values->data + values->psize), &volume_leveler_in_target,
        values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    volume_leveler_in_target_ = volume_leveler_in_target;
    if (effect_controller_->GetAudioManger().Save(ktp_volume_leveler_in_target,
            volume_leveler_in_target_))
        ADK_LOG_INFO("Trumpet saved volume_leveler_in_target to database\n");
    else
        ADK_LOG_ERROR(
            "Trumpet Unable to save volume_leveler_in_target to database\n");
    return rc;
}
int Trumpet::GetVolumeLevelerOutTarget() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_volume_leveler_out_target;
        if (effect_controller_->GetAudioManger().Load(
                ktp_volume_leveler_out_target, &temp_volume_leveler_out_target)) {
            ADK_LOG_INFO("'volume_leveler_out_target' read from database %d\n",
                temp_volume_leveler_out_target);
            volume_leveler_out_target_ = temp_volume_leveler_out_target;
        } else {
            ADK_LOG_INFO(
                "'volume_leveler_out_target' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetVolumeLevelerOutTarget(int32_t volume_leveler_out_target) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_VOLUME_LEVELER_OUT_TARGET;
    memcpy((values->data + values->psize), &volume_leveler_out_target,
        values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    volume_leveler_out_target_ = volume_leveler_out_target;
    if (effect_controller_->GetAudioManger().Save(ktp_volume_leveler_out_target,
            volume_leveler_out_target_))
        ADK_LOG_INFO("Trumpet saved volume_leveler_out_target to database\n");
    else
        ADK_LOG_ERROR(
            "Trumpet Unable to save volume_leveler_out_target to database\n");
    return rc;
}
int Trumpet::GetVolumeLevelerEnable() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_volume_leveler_enable;
        if (effect_controller_->GetAudioManger().Load(
                ktp_volume_leveler_enable, &temp_volume_leveler_enable)) {
            ADK_LOG_INFO("'volume_leveler_enable' read from database %d\n",
                temp_volume_leveler_enable);
            volume_leveler_enable_ = temp_volume_leveler_enable;
        } else {
            ADK_LOG_INFO("'volume_leveler_enable' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetVolumeLevelerEnable(int32_t volume_leveler_enable) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_VOLUME_LEVELER_ENABLE;
    memcpy((values->data + values->psize), &volume_leveler_enable, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    volume_leveler_enable_ = volume_leveler_enable;
    if (effect_controller_->GetAudioManger().Save(ktp_volume_leveler_enable,
            volume_leveler_enable_))
        ADK_LOG_INFO("Trumpet saved volume_leveler_enable to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save volume_leveler_enable to database\n");
    return rc;
}
int Trumpet::GetVolumeModelerCalibration() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_volume_modeler_calibration;
        if (effect_controller_->GetAudioManger().Load(
                ktp_volume_modeler_calibration, &temp_volume_modeler_calibration)) {
            ADK_LOG_INFO("'volume_modeler_calibration' read from database %d\n",
                temp_volume_modeler_calibration);
            volume_modeler_calibration_ = temp_volume_modeler_calibration;
        } else {
            ADK_LOG_INFO(
                "'volume_modeler_calibration' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetVolumeModelerCalibration(int32_t volume_modeler_calibration) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_VOLUME_MODELER_CALIBRATION;
    memcpy((values->data + values->psize), &volume_modeler_calibration,
        values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    volume_modeler_calibration_ = volume_modeler_calibration;
    if (effect_controller_->GetAudioManger().Save(ktp_volume_modeler_calibration,
            volume_modeler_calibration_))
        ADK_LOG_INFO("Trumpet saved volume_modeler_calibration to database\n");
    else
        ADK_LOG_ERROR(
            "Trumpet Unable to save volume_modeler_calibration to database\n");
    return rc;
}
int Trumpet::GetVolumeModelerEnable() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_volume_modeler_enable;
        if (effect_controller_->GetAudioManger().Load(
                ktp_volume_modeler_enable, &temp_volume_modeler_enable)) {
            ADK_LOG_INFO("'volume_modeler_enable' read from database %d\n",
                temp_volume_modeler_enable);
            volume_modeler_enable_ = temp_volume_modeler_enable;
        } else {
            ADK_LOG_INFO("'volume_modeler_enable' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetVolumeModelerEnable(int32_t volume_modeler_enable) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_VOLUME_MODELER_ENABLE;
    memcpy((values->data + values->psize), &volume_modeler_enable, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    volume_modeler_enable_ = volume_modeler_enable;
    if (effect_controller_->GetAudioManger().Save(ktp_volume_modeler_enable,
            volume_modeler_enable_))
        ADK_LOG_INFO("Trumpet saved volume_modeler_enable to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save volume_modeler_enable to database\n");
    return rc;
}
int Trumpet::GetVolmaxBoost() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_volmax_boost;
        if (effect_controller_->GetAudioManger().Load(ktp_volmax_boost,
                &temp_volmax_boost)) {
            ADK_LOG_INFO("'volmax_boost' read from database %d\n", temp_volmax_boost);
            volmax_boost_ = temp_volmax_boost;
        } else {
            ADK_LOG_INFO("'volmax_boost' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetVolmaxBoost(int32_t volmax_boost) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_VOLMAX_BOOST;
    memcpy((values->data + values->psize), &volmax_boost, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    volmax_boost_ = volmax_boost;
    if (effect_controller_->GetAudioManger().Save(ktp_volmax_boost,
            volmax_boost_))
        ADK_LOG_INFO("Trumpet saved volmax_boost to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save volmax_boost to database\n");
    return rc;
}
int Trumpet::GetBassBoost() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_bass_boost;
        if (effect_controller_->GetAudioManger().Load(ktp_bass_boost,
                &temp_bass_boost)) {
            ADK_LOG_INFO("'bass_boost' read from database %d\n", temp_bass_boost);
            bass_boost_ = temp_bass_boost;
        } else {
            ADK_LOG_INFO("'bass_boost' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetBassBoost(int32_t bass_boost) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_BASS_BOOST;
    memcpy((values->data + values->psize), &bass_boost, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    bass_boost_ = bass_boost;
    if (effect_controller_->GetAudioManger().Save(ktp_bass_boost, bass_boost_))
        ADK_LOG_INFO("Trumpet saved bass_boost to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save bass_boost to database\n");
    return rc;
}
int Trumpet::GetBassCutoffFreq() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_bass_cutoff_freq;
        if (effect_controller_->GetAudioManger().Load(ktp_bass_cutoff_freq,
                &temp_bass_cutoff_freq)) {
            ADK_LOG_INFO("'bass_cutoff_freq' read from database %d\n",
                temp_bass_cutoff_freq);
            bass_cutoff_freq_ = temp_bass_cutoff_freq;
        } else {
            ADK_LOG_INFO("'bass_cutoff_freq' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetBassCutoffFreq(int32_t bass_cutoff_freq) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_BASS_CUTOFF_FREQ;
    memcpy((values->data + values->psize), &bass_cutoff_freq, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    bass_cutoff_freq_ = bass_cutoff_freq;
    if (effect_controller_->GetAudioManger().Save(ktp_bass_cutoff_freq,
            bass_cutoff_freq_))
        ADK_LOG_INFO("Trumpet saved bass_cutoff_freq to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save bass_cutoff_freq to database\n");
    return rc;
}
int Trumpet::GetBassWidth() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_bass_width;
        if (effect_controller_->GetAudioManger().Load(ktp_bass_width,
                &temp_bass_width)) {
            ADK_LOG_INFO("'bass_width' read from database %d\n", temp_bass_width);
            bass_width_ = temp_bass_width;
        } else {
            ADK_LOG_INFO("'bass_width' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetBassWidth(int32_t bass_width) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_BASS_WIDTH;
    memcpy((values->data + values->psize), &bass_width, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    bass_width_ = bass_width;
    if (effect_controller_->GetAudioManger().Save(ktp_bass_width, bass_width_))
        ADK_LOG_INFO("Trumpet saved bass_width to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save bass_width to database\n");
    return rc;
}
int Trumpet::GetBassEnable() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_bass_enable;
        if (effect_controller_->GetAudioManger().Load(ktp_bass_enable,
                &temp_bass_enable)) {
            ADK_LOG_INFO("'bass_enable' read from database %d\n", temp_bass_enable);
            bass_enable_ = temp_bass_enable;
        } else {
            ADK_LOG_INFO("'bass_enable' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetBassEnable(int32_t bass_enable) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_BASS_ENABLE;
    memcpy((values->data + values->psize), &bass_enable, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    pa5.lock();
    rc = pa_qti_effect_command(port_effect_handle_, PA_QTI_EFFECT_CMD_SET_PARAM,
        array_size, (void *)values, reply_size,
        (void *)&reply_data);

    pa5.unlock();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s failed error %s \n ", __LINE__, __func__,
            strerror(-rc));
        return rc;
    }
    bass_enable_ = bass_enable;
    if (effect_controller_->GetAudioManger().Save(ktp_bass_enable, bass_enable_))
        ADK_LOG_INFO("Trumpet saved bass_enable to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save bass_enable to database\n");
    return rc;
}
int Trumpet::GetBassExtractCutoffFreq() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_bass_extract_cutoff_freq;
        if (effect_controller_->GetAudioManger().Load(
                ktp_bass_extract_cutoff_freq, &temp_bass_extract_cutoff_freq)) {
            ADK_LOG_INFO("'bass_extract_cutoff_freq' read from database %d\n",
                temp_bass_extract_cutoff_freq);
            bass_extract_cutoff_freq_ = temp_bass_extract_cutoff_freq;
        } else {
            ADK_LOG_INFO(
                "'bass_extract_cutoff_freq' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetBassExtractCutoffFreq(int32_t bass_extract_cutoff_freq) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_BASS_EXTRACT_CUTOFF_FREQ;
    memcpy((values->data + values->psize), &bass_extract_cutoff_freq,
        values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    bass_extract_cutoff_freq_ = bass_extract_cutoff_freq;
    if (effect_controller_->GetAudioManger().Save(ktp_bass_extract_cutoff_freq,
            bass_extract_cutoff_freq_))
        ADK_LOG_INFO("Trumpet saved bass_extract_cutoff_freq to database\n");
    else
        ADK_LOG_ERROR(
            "Trumpet Unable to save bass_extract_cutoff_freq to database\n");
    return rc;
}
int Trumpet::GetBassExtractEnable() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_bass_extract_enable;
        if (effect_controller_->GetAudioManger().Load(ktp_bass_extract_enable,
                &temp_bass_extract_enable)) {
            ADK_LOG_INFO("'bass_extract_enable' read from database %d\n",
                temp_bass_extract_enable);
            bass_extract_enable_ = temp_bass_extract_enable;
        } else {
            ADK_LOG_INFO("'bass_extract_enable' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetBassExtractEnable(int32_t bass_extract_enable) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_BASS_EXTRACT_ENABLE;
    memcpy((values->data + values->psize), &bass_extract_enable, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    bass_extract_enable_ = bass_extract_enable;
    if (effect_controller_->GetAudioManger().Save(ktp_bass_extract_enable,
            bass_extract_enable_))
        ADK_LOG_INFO("Trumpet saved bass_extract_enable to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save bass_extract_enable to database\n");
    return rc;
}
int Trumpet::GetRegulatorSet() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_regulator_set;
        if (effect_controller_->GetAudioManger().Load(ktp_regulator_set,
                &temp_regulator_set)) {
            ADK_LOG_INFO("'regulator_set' read from database %d\n",
                temp_regulator_set);
            regulator_set_ = temp_regulator_set;
        } else {
            ADK_LOG_INFO("'regulator_set' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetRegulatorSet(int32_t regulator_set) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_REGULATOR_SET;
    memcpy((values->data + values->psize), &regulator_set, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    regulator_set_ = regulator_set;
    if (effect_controller_->GetAudioManger().Save(ktp_regulator_set,
            regulator_set_))
        ADK_LOG_INFO("Trumpet saved regulator_set to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save regulator_set to database\n");
    return rc;
}
int Trumpet::GetRegulatorOverdrive() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_regulator_overdrive;
        if (effect_controller_->GetAudioManger().Load(ktp_regulator_overdrive,
                &temp_regulator_overdrive)) {
            ADK_LOG_INFO("'regulator_overdrive' read from database %d\n",
                temp_regulator_overdrive);
            regulator_overdrive_ = temp_regulator_overdrive;
        } else {
            ADK_LOG_INFO("'regulator_overdrive' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetRegulatorOverdrive(int32_t regulator_overdrive) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_REGULATOR_OVERDRIVE;
    memcpy((values->data + values->psize), &regulator_overdrive, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    regulator_overdrive_ = regulator_overdrive;
    if (effect_controller_->GetAudioManger().Save(ktp_regulator_overdrive,
            regulator_overdrive_))
        ADK_LOG_INFO("Trumpet saved regulator_overdrive to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save regulator_overdrive to database\n");
    return rc;
}
int Trumpet::GetRegulatorTimbrePreserve() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_regulator_timbre_preserve;
        if (effect_controller_->GetAudioManger().Load(
                ktp_regulator_timbre_preserve, &temp_regulator_timbre_preserve)) {
            ADK_LOG_INFO("'regulator_timbre_preserve' read from database %d\n",
                temp_regulator_timbre_preserve);
            regulator_timbre_preserve_ = temp_regulator_timbre_preserve;
        } else {
            ADK_LOG_INFO(
                "'regulator_timbre_preserve' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetRegulatorTimbrePreserve(int32_t regulator_timbre_preserve) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_REGULATOR_TIMBRE_PRESERVE;
    memcpy((values->data + values->psize), &regulator_timbre_preserve,
        values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    regulator_timbre_preserve_ = regulator_timbre_preserve;
    if (effect_controller_->GetAudioManger().Save(ktp_regulator_timbre_preserve,
            regulator_timbre_preserve_))
        ADK_LOG_INFO("Trumpet saved regulator_timbre_preserve to database\n");
    else
        ADK_LOG_ERROR(
            "Trumpet Unable to save regulator_timbre_preserve to database\n");
    return rc;
}
int Trumpet::GetRegulatorRelaxationAmt() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_regulator_relaxation_amt;
        if (effect_controller_->GetAudioManger().Load(
                ktp_regulator_relaxation_amt, &temp_regulator_relaxation_amt)) {
            ADK_LOG_INFO("'regulator_relaxation_amt' read from database %d\n",
                temp_regulator_relaxation_amt);
            regulator_relaxation_amt_ = temp_regulator_relaxation_amt;
        } else {
            ADK_LOG_INFO(
                "'regulator_relaxation_amt' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetRegulatorRelaxationAmt(int32_t regulator_relaxation_amt) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_REGULATOR_RELAXATION_AMT;
    memcpy((values->data + values->psize), &regulator_relaxation_amt,
        values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    regulator_relaxation_amt_ = regulator_relaxation_amt;
    if (effect_controller_->GetAudioManger().Save(ktp_regulator_relaxation_amt,
            regulator_relaxation_amt_))
        ADK_LOG_INFO("Trumpet saved regulator_relaxation_amt to database\n");
    else
        ADK_LOG_ERROR(
            "Trumpet Unable to save regulator_relaxation_amt to database\n");
    return rc;
}
int Trumpet::GetRegulatorSpkrDistEnable() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_regulator_spkr_dist_enable;
        if (effect_controller_->GetAudioManger().Load(
                ktp_regulator_spkr_dist_enable, &temp_regulator_spkr_dist_enable)) {
            ADK_LOG_INFO("'regulator_spkr_dist_enable' read from database %d\n",
                temp_regulator_spkr_dist_enable);
            regulator_spkr_dist_enable_ = temp_regulator_spkr_dist_enable;
        } else {
            ADK_LOG_INFO(
                "'regulator_spkr_dist_enable' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetRegulatorSpkrDistEnable(int32_t regulator_spkr_dist_enable) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_REGULATOR_SPKR_DIST_ENABLE;
    memcpy((values->data + values->psize), &regulator_spkr_dist_enable,
        values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    regulator_spkr_dist_enable_ = regulator_spkr_dist_enable;
    if (effect_controller_->GetAudioManger().Save(ktp_regulator_spkr_dist_enable,
            regulator_spkr_dist_enable_))
        ADK_LOG_INFO("Trumpet saved regulator_spkr_dist_enable to database\n");
    else
        ADK_LOG_ERROR(
            "Trumpet Unable to save regulator_spkr_dist_enable to database\n");
    return rc;
}
int Trumpet::GetRegulatorEnable() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_regulator_enable;
        if (effect_controller_->GetAudioManger().Load(ktp_regulator_enable,
                &temp_regulator_enable)) {
            ADK_LOG_INFO("'regulator_enable' read from database %d\n",
                temp_regulator_enable);
            regulator_enable_ = temp_regulator_enable;
        } else {
            ADK_LOG_INFO("'regulator_enable' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetRegulatorEnable(int32_t regulator_enable) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_REGULATOR_ENABLE;
    memcpy((values->data + values->psize), &regulator_enable, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    regulator_enable_ = regulator_enable;
    if (effect_controller_->GetAudioManger().Save(ktp_regulator_enable,
            regulator_enable_))
        ADK_LOG_INFO("Trumpet saved regulator_enable to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save regulator_enable to database\n");
    return rc;
}
int Trumpet::GetVirtualBassMode() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_virtual_bass_mode;
        if (effect_controller_->GetAudioManger().Load(ktp_virtual_bass_mode,
                &temp_virtual_bass_mode)) {
            ADK_LOG_INFO("'virtual_bass_mode' read from database %d\n",
                temp_virtual_bass_mode);
            virtual_bass_mode_ = temp_virtual_bass_mode;
        } else {
            ADK_LOG_INFO("'virtual_bass_mode' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetVirtualBassMode(int32_t virtual_bass_mode) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_VIRTUAL_BASS_MODE;
    memcpy((values->data + values->psize), &virtual_bass_mode, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    virtual_bass_mode_ = virtual_bass_mode;
    if (effect_controller_->GetAudioManger().Save(ktp_virtual_bass_mode,
            virtual_bass_mode_))
        ADK_LOG_INFO("Trumpet saved virtual_bass_mode to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save virtual_bass_mode to database\n");
    return rc;
}
int Trumpet::GetVirtualBassSrcFreq() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_virtual_bass_src_freq;
        if (effect_controller_->GetAudioManger().Load(
                ktp_virtual_bass_src_freq, &temp_virtual_bass_src_freq)) {
            ADK_LOG_INFO("'virtual_bass_src_freq' read from database %d\n",
                temp_virtual_bass_src_freq);
            virtual_bass_src_freq_ =
                static_cast<uint32_t>(temp_virtual_bass_src_freq);
        } else {
            ADK_LOG_INFO("'virtual_bass_src_freq' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetVirtualBassSrcFreq(uint32_t virtual_bass_src_freq) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_VIRTUAL_BASS_SRC_FREQ;
    memcpy((values->data + values->psize), &virtual_bass_src_freq, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    virtual_bass_src_freq_ = virtual_bass_src_freq;
    if (effect_controller_->GetAudioManger().Save(
            ktp_virtual_bass_src_freq, (int32_t *)virtual_bass_src_freq_))
        ADK_LOG_INFO("Trumpet saved virtual_bass_src_freq to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save virtual_bass_src_freq to database\n");
    return rc;
}
int Trumpet::GetVirtualBassMixFreq() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_virtual_bass_mix_freq;
        if (effect_controller_->GetAudioManger().Load(
                ktp_virtual_bass_mix_freq, &temp_virtual_bass_mix_freq)) {
            ADK_LOG_INFO("'virtual_bass_mix_freq' read from database %d\n",
                temp_virtual_bass_mix_freq);
            virtual_bass_mix_freq_ = temp_virtual_bass_mix_freq;
        } else {
            ADK_LOG_INFO("'virtual_bass_mix_freq' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetVirtualBassMixFreq(uint32_t virtual_bass_mix_freq) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_VIRTUAL_BASS_MIX_FREQ;
    memcpy((values->data + values->psize), &virtual_bass_mix_freq, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    virtual_bass_mix_freq_ = virtual_bass_mix_freq;
    if (effect_controller_->GetAudioManger().Save(ktp_virtual_bass_mix_freq,
            virtual_bass_mix_freq_))
        ADK_LOG_INFO("Trumpet saved virtual_bass_mix_freq to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save virtual_bass_mix_freq to database\n");
    return rc;
}
int Trumpet::GetVirtualBassOverallGain() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_virtual_bass_overall_gain;
        if (effect_controller_->GetAudioManger().Load(
                ktp_virtual_bass_overall_gain, &temp_virtual_bass_overall_gain)) {
            ADK_LOG_INFO("'virtual_bass_overall_gain' read from database %d\n",
                temp_virtual_bass_overall_gain);
            virtual_bass_overall_gain_ = temp_virtual_bass_overall_gain;
        } else {
            ADK_LOG_INFO(
                "'virtual_bass_overall_gain' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetVirtualBassOverallGain(int32_t virtual_bass_overall_gain) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_VIRTUAL_BASS_OVERALL_GAIN;
    memcpy((values->data + values->psize), &virtual_bass_overall_gain,
        values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    virtual_bass_overall_gain_ = virtual_bass_overall_gain;
    if (effect_controller_->GetAudioManger().Save(ktp_virtual_bass_overall_gain,
            virtual_bass_overall_gain_))
        ADK_LOG_INFO("Trumpet saved virtual_bass_overall_gain to database\n");
    else
        ADK_LOG_ERROR(
            "Trumpet Unable to save virtual_bass_overall_gain to database\n");
    return rc;
}
int Trumpet::GetVirtualBassSubgains() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_virtual_bass_subgains;
        if (effect_controller_->GetAudioManger().Load(
                ktp_virtual_bass_subgains, &temp_virtual_bass_subgains)) {
            ADK_LOG_INFO("'virtual_bass_subgains' read from database %d\n",
                temp_virtual_bass_subgains);
            virtual_bass_subgains_ = temp_virtual_bass_subgains;
        } else {
            ADK_LOG_INFO("'virtual_bass_subgains' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetVirtualBassSubgains(int32_t virtual_bass_subgains) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_VIRTUAL_BASS_SUBGAINS;
    memcpy((values->data + values->psize), &virtual_bass_subgains, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    virtual_bass_subgains_ = virtual_bass_subgains;
    if (effect_controller_->GetAudioManger().Save(ktp_virtual_bass_subgains,
            virtual_bass_subgains_))
        ADK_LOG_INFO("Trumpet saved virtual_bass_subgains to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save virtual_bass_subgains to database\n");
    return rc;
}
int Trumpet::GetVirtualBassSlopeGain() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_virtual_bass_slope_gain;
        if (effect_controller_->GetAudioManger().Load(
                ktp_virtual_bass_slope_gain, &temp_virtual_bass_slope_gain)) {
            ADK_LOG_INFO("'virtual_bass_slope_gain' read from database %d\n",
                temp_virtual_bass_slope_gain);
            virtual_bass_slope_gain_ = temp_virtual_bass_slope_gain;
        } else {
            ADK_LOG_INFO("'virtual_bass_slope_gain' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetVirtualBassSlopeGain(int32_t virtual_bass_slope_gain) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_VIRTUAL_BASS_SLOPE_GAIN;
    memcpy((values->data + values->psize), &virtual_bass_slope_gain,
        values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    virtual_bass_slope_gain_ = virtual_bass_slope_gain;
    if (effect_controller_->GetAudioManger().Save(ktp_virtual_bass_slope_gain,
            virtual_bass_slope_gain_))
        ADK_LOG_INFO("Trumpet saved virtual_bass_slope_gain to database\n");
    else
        ADK_LOG_ERROR(
            "Trumpet Unable to save virtual_bass_slope_gain to database\n");
    return rc;
}
int Trumpet::GetFrontSpkAng() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_front_spk_ang;
        if (effect_controller_->GetAudioManger().Load(ktp_front_spk_ang,
                &temp_front_spk_ang)) {
            ADK_LOG_INFO("'front_spk_ang' read from database %d\n",
                temp_front_spk_ang);
            front_spk_ang_ = temp_front_spk_ang;
        } else {
            ADK_LOG_INFO("'front_spk_ang' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetFrontSpkAng(uint32_t front_spk_ang) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_FRONT_SPK_ANG;
    memcpy((values->data + values->psize), &front_spk_ang, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    front_spk_ang_ = front_spk_ang;
    if (effect_controller_->GetAudioManger().Save(ktp_front_spk_ang,
            front_spk_ang_))
        ADK_LOG_INFO("Trumpet saved front_spk_ang to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save front_spk_ang to database\n");
    return rc;
}
int Trumpet::GetSurroundSpkAng() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_surround_spk_ang;
        if (effect_controller_->GetAudioManger().Load(ktp_surround_spk_ang,
                &temp_surround_spk_ang)) {
            ADK_LOG_INFO("'surround_spk_ang' read from database %d\n",
                temp_surround_spk_ang);
            surround_spk_ang_ = temp_surround_spk_ang;
        } else {
            ADK_LOG_INFO("'surround_spk_ang' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetSurroundSpkAng(uint32_t surround_spk_ang) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_SURROUND_SPK_ANG;
    memcpy((values->data + values->psize), &surround_spk_ang, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    surround_spk_ang_ = surround_spk_ang;
    if (effect_controller_->GetAudioManger().Save(ktp_surround_spk_ang,
            surround_spk_ang_))
        ADK_LOG_INFO("Trumpet saved surround_spk_ang to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save surround_spk_ang to database\n");
    return rc;
}
int Trumpet::GetHeightSpkAng() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_height_spk_ang;
        if (effect_controller_->GetAudioManger().Load(ktp_height_spk_ang,
                &temp_height_spk_ang)) {
            ADK_LOG_INFO("'height_spk_ang' read from database %d\n",
                temp_height_spk_ang);
            height_spk_ang_ = temp_height_spk_ang;
        } else {
            ADK_LOG_INFO("'height_spk_ang' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetHeightSpkAng(uint32_t height_spk_ang) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_HEIGHT_SPK_ANG;
    memcpy((values->data + values->psize), &height_spk_ang, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    height_spk_ang_ = height_spk_ang;
    if (effect_controller_->GetAudioManger().Save(ktp_height_spk_ang,
            height_spk_ang_))
        ADK_LOG_INFO("Trumpet saved height_spk_ang to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save height_spk_ang to database\n");
    return rc;
}
int Trumpet::GetHeightFilterMode() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_height_filter_mode;
        if (effect_controller_->GetAudioManger().Load(ktp_height_filter_mode,
                &temp_height_filter_mode)) {
            ADK_LOG_INFO("'height_filter_mode' read from database %d\n",
                temp_height_filter_mode);
            height_filter_mode_ = temp_height_filter_mode;
        } else {
            ADK_LOG_INFO("'height_filter_mode' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetHeightFilterMode(int32_t height_filter_mode) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_HEIGHT_FILTER_MODE;
    memcpy((values->data + values->psize), &height_filter_mode, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    height_filter_mode_ = height_filter_mode;
    if (effect_controller_->GetAudioManger().Save(ktp_height_filter_mode,
            height_filter_mode_))
        ADK_LOG_INFO("Trumpet saved height_filter_mode to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save height_filter_mode to database\n");
    return rc;
}
int Trumpet::GetSurroundBoost() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_surround_boost;
        if (effect_controller_->GetAudioManger().Load(ktp_surround_boost,
                &temp_surround_boost)) {
            ADK_LOG_INFO("'surround_boost' read from database %d\n",
                temp_surround_boost);
            surround_boost_ = temp_surround_boost;
        } else {
            ADK_LOG_INFO("'surround_boost' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetSurroundBoost(int32_t surround_boost) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_SURROUND_BOOST;
    memcpy((values->data + values->psize), &surround_boost, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    surround_boost_ = surround_boost;
    if (effect_controller_->GetAudioManger().Save(ktp_surround_boost,
            surround_boost_))
        ADK_LOG_INFO("Trumpet saved surround_boost to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save surround_boost to database\n");
    return rc;
}
int Trumpet::GetSurroundDecoderEnable() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_surround_decoder_enable;
        if (effect_controller_->GetAudioManger().Load(
                ktp_surround_decoder_enable, &temp_surround_decoder_enable)) {
            ADK_LOG_INFO("'surround_decoder_enable' read from database %d\n",
                temp_surround_decoder_enable);
            surround_decoder_enable_ = temp_surround_decoder_enable;
        } else {
            ADK_LOG_INFO("'surround_decoder_enable' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetSurroundDecoderEnable(int32_t surround_decoder_enable) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_SURROUND_DECODER_ENABLE;
    memcpy((values->data + values->psize), &surround_decoder_enable,
        values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    surround_decoder_enable_ = surround_decoder_enable;
    if (effect_controller_->GetAudioManger().Save(ktp_surround_decoder_enable,
            surround_decoder_enable_))
        ADK_LOG_INFO("Trumpet saved surround_decoder_enable to database\n");
    else
        ADK_LOG_ERROR(
            "Trumpet Unable to save surround_decoder_enable to database\n");
    return rc;
}
int Trumpet::GetCalibration() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_calibration;
        if (effect_controller_->GetAudioManger().Load(ktp_calibration,
                &temp_calibration)) {
            ADK_LOG_INFO("'calibration' read from database %d\n", temp_calibration);
            calibration_ = temp_calibration;
        } else {
            ADK_LOG_INFO("'calibration' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetCalibration(int32_t calibration) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_CALIBRATION;
    memcpy((values->data + values->psize), &calibration, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    calibration_ = calibration;
    if (effect_controller_->GetAudioManger().Save(ktp_calibration, calibration_))
        ADK_LOG_INFO("Trumpet saved calibration to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save calibration to database\n");
    return rc;
}

int Trumpet::GetGraphicsSet() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    pa_qti_effect_param_t *cmd_data, *reply_data;
    audproc_dap_graphic_set_param_t graphics;
    /* since size of each parameter is sizeof(int32_t) */
    uint32_t cmd_size = sizeof(pa_qti_effect_param_t) + sizeof(int32_t);
    uint32_t reply_size = cmd_size + sizeof(graphics);
    uint32_t arr2[reply_size];
    uint32_t arr3[cmd_size];
    int32_t rc = 0;
    cmd_data = (pa_qti_effect_param_t *)arr3;

    cmd_data->psize = sizeof(int32_t);
    cmd_data->vsize = sizeof(graphics);
    *(int32_t *)cmd_data->data = TRUMPET_PARAM_GRAPHICS_SET;
    reply_data = (pa_qti_effect_param_t *)arr2;
    reply_data->psize = sizeof(int32_t);
    reply_data->vsize = sizeof(graphics);

    pa5.lock();
    rc = pa_qti_effect_command(port_effect_handle_, PA_QTI_EFFECT_CMD_GET_PARAM,
        cmd_size, (void *)cmd_data, reply_size,
        (void *)reply_data);
    pa5.unlock();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s failed error %s \n ", __LINE__, __func__,
            strerror(-rc));
        // return rc;
    }
    if (reply_data->data == NULL) {
        ADK_LOG_ERROR("<<trumpet_effect>> No data received \n");
        // return rc;
    }
    if ((rc < 0) || (reply_data->data == NULL)) {
        ADK_LOG_DEBUG("Getting stored paramters from DB");
        if (effect_controller_->GetAudioManger().Load(ktp_graphics_eq_num_bands,
                &number_of_band_)) {
            ADK_LOG_INFO("'number_of_band_' read from database %d\n",
                number_of_band_);
        } else {
            ADK_LOG_INFO(
                "'ktp_graphics_eq_num_bands' failed to read from database \n");
            number_of_band_ = 0;
        }
        int32_t temp;
        for (int i = 0; i < number_of_band_; i++) {
            if (effect_controller_->GetAudioManger().Load(ktp_graphics_eq_frequencies,
                    i, ktp_type_int, &temp)) {
                ADK_LOG_INFO("frequencies: %d\n", temp);
                frequencies_[i] = temp;
            } else {
                ADK_LOG_ERROR(
                    "Line %d Reading %d th element of frequencies from database "
                    "failed ",
                    __LINE__, i);
                break;
            }
        }

        for (int i = 0; i < number_of_band_; i++) {
            if (effect_controller_->GetAudioManger().Load(ktp_graphics_eq_gains, i,
                    ktp_type_int, &temp)) {
                ADK_LOG_INFO("gains: %d\n", temp);
                gains_[i] = temp;
            } else {
                ADK_LOG_ERROR(
                    "Line %d Reading %d th element of gains from database failed ",
                    __LINE__, i);
                break;
            }
        }
        return rc;
    }

    memcpy(&graphics, reply_data->data, sizeof(graphics));

    if (graphics.graphic_equalizer_num > 20 || graphics.graphic_equalizer_num <= 0) {
        ADK_LOG_INFO(
            "<<trumpet_effect>> Invalid bands %d received from DSP. Please try "
            "again \n",
            graphics.graphic_equalizer_num);
        return rc;
    }

    ADK_LOG_INFO("<<trumpet_effect>> Number of geq bands : %d\n",
        graphics.graphic_equalizer_num);
    number_of_band_ = graphics.graphic_equalizer_num;
    ADK_LOG_INFO("freq : ");
    for (int32_t i = 0; i < graphics.graphic_equalizer_num; i++) {
        ADK_LOG_INFO("%d ", graphics.graphic_equalizer_freqs[i]);
        frequencies_[i] = graphics.graphic_equalizer_freqs[i];
    }

    ADK_LOG_INFO("gains : ");
    for (int32_t i = 0; i < graphics.graphic_equalizer_num; i++) {
        ADK_LOG_INFO("%d ", graphics.graphic_equalizer_gains[i]);
        gains_[i] = graphics.graphic_equalizer_gains[i];
    }
}

void Trumpet::pa_qti_enable_geq_trumpet(int32_t gr_enable) {
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int32_t);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_GRAPHICS_ENABLE;
    memcpy((values->data + values->psize), &gr_enable, values->vsize);
    rc = pa_qti_effect_command(port_effect_handle_, PA_QTI_EFFECT_CMD_SET_PARAM,
        array_size, (void *)values, reply_size,
        (void *)&reply_data);

    if (rc != 0)
        ADK_LOG_ERROR("%s effect enable/disable failed\n", __func__);
}

int Trumpet::SetGraphicsSet(uint32_t number_of_band,
    std::vector<uint32_t> frequencies,
    std::vector<int32_t> gains) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    ADK_LOG_INFO("frequencies %d", frequencies.size());
    ADK_LOG_INFO("gains %d", gains.size());
    int32_t rc = 0;
    int32_t reply_data = 0;
    audproc_dap_graphic_set_param_t graphics;

    graphics.graphic_equalizer_num = number_of_band;

    for (int32_t i = 0; i < graphics.graphic_equalizer_num; i++) {
        ADK_LOG_INFO("Line %d", frequencies[i]);
        ADK_LOG_INFO("Line %d", graphics.graphic_equalizer_freqs[i]);
        graphics.graphic_equalizer_freqs[i] = frequencies[i];
    }

    for (int32_t i = 0; i < graphics.graphic_equalizer_num; i++) {
        graphics.graphic_equalizer_gains[i] = gains[i];
    }

    uint32_t reply_size = sizeof(int32_t);
    uint32_t array_size =
        sizeof(pa_qti_effect_param_t) + sizeof(int32_t) + sizeof(graphics);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(graphics);
    *(int32_t *)values->data = TRUMPET_PARAM_GRAPHICS_SET;
    memcpy((values->data + values->psize), &graphics, values->vsize);
    rc = pa_qti_effect_command(port_effect_handle_, PA_QTI_EFFECT_CMD_SET_PARAM,
        array_size, (void *)values, reply_size,
        (void *)&reply_data);

    if (rc != 0) {
        ADK_LOG_ERROR("%s geq set failed\n", __func__);
    } else {
        ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
        number_of_band_ = graphics.graphic_equalizer_num;
        for (int32_t i = 0; i < graphics.graphic_equalizer_num; i++) {
            frequencies_[i] = graphics.graphic_equalizer_freqs[i];
        }
        for (int32_t i = 0; i < graphics.graphic_equalizer_num; i++) {
            gains_[i] = graphics.graphic_equalizer_gains[i];
        }

        if (effect_controller_->GetAudioManger().Save(ktp_graphics_eq_num_bands,
                number_of_band_))
            ADK_LOG_INFO("Trumpet saved number_of_band to database\n");
        else
            ADK_LOG_ERROR("Trumpet Unable to save number_of_band to database\n");

        for (int i = 0; i < number_of_band_; i++) {
            std::string tmp = ktp_graphics_eq_frequencies_str + "." + std::to_string(i) + "." + ktp_type_int_str;
            if (effect_controller_->GetAudioManger().Save(
                    tmp.c_str(), static_cast<int>(frequencies_[i]))) {
                ADK_LOG_INFO("frequencies : %d\n", frequencies_[i]);
            } else {
                ADK_LOG_ERROR(
                    "Line %d Saving %d th element of frequencies to database failed ",
                    __LINE__, i);
            }
        }
        ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
        for (int i = 0; i < number_of_band_; i++) {
            std::string tmp = ktp_graphics_eq_gains_str + "." + std::to_string(i) + "." + ktp_type_int_str;
            if (effect_controller_->GetAudioManger().Save(
                    tmp.c_str(), static_cast<int>(gains_[i]))) {
                ADK_LOG_INFO("gains : %d\n", gains_[i]);
            } else {
                ADK_LOG_ERROR(
                    "Line %d Saving %d th element of gains to database failed ",
                    __LINE__, i);
            }
        }
        pa_qti_enable_geq_trumpet(1);
        ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    }
    return rc;
}
int Trumpet::GetAudioOptimizerEnable() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_audio_optimizer_enable;
        if (effect_controller_->GetAudioManger().Load(
                ktp_audio_optimizer_enable, &temp_audio_optimizer_enable)) {
            ADK_LOG_INFO("'audio_optimizer_enable' read from database %d\n",
                temp_audio_optimizer_enable);
            audio_optimizer_enable_ = temp_audio_optimizer_enable;
        } else {
            ADK_LOG_INFO("'audio_optimizer_enable' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetAudioOptimizerEnable(int32_t audio_optimizer_enable) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_AUDIO_OPTIMIZER_ENABLE;
    memcpy((values->data + values->psize), &audio_optimizer_enable,
        values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    audio_optimizer_enable_ = audio_optimizer_enable;
    if (effect_controller_->GetAudioManger().Save(ktp_audio_optimizer_enable,
            audio_optimizer_enable_))
        ADK_LOG_INFO("Trumpet saved audio_optimizer_enable to database\n");
    else
        ADK_LOG_ERROR(
            "Trumpet Unable to save audio_optimizer_enable to database\n");
    return rc;
}
int Trumpet::GetAudioOptimizerSet() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_audio_optimizer_set;
        if (effect_controller_->GetAudioManger().Load(ktp_audio_optimizer_set,
                &temp_audio_optimizer_set)) {
            ADK_LOG_INFO("'audio_optimizer_set' read from database %d\n",
                temp_audio_optimizer_set);
            audio_optimizer_set_ = temp_audio_optimizer_set;
        } else {
            ADK_LOG_INFO("'audio_optimizer_set' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetAudioOptimizerSet(int32_t audio_optimizer_set) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_AUDIO_OPTIMIZER_SET;
    memcpy((values->data + values->psize), &audio_optimizer_set, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    audio_optimizer_set_ = audio_optimizer_set;
    if (effect_controller_->GetAudioManger().Save(ktp_audio_optimizer_set,
            audio_optimizer_set_))
        ADK_LOG_INFO("Trumpet saved audio_optimizer_set to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save audio_optimizer_set to database\n");
    return rc;
}
int Trumpet::GetProcessOptimizerEnable() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_process_optimizer_enable;
        if (effect_controller_->GetAudioManger().Load(
                ktp_process_optimizer_enable, &temp_process_optimizer_enable)) {
            ADK_LOG_INFO("'process_optimizer_enable' read from database %d\n",
                temp_process_optimizer_enable);
            process_optimizer_enable_ = temp_process_optimizer_enable;
        } else {
            ADK_LOG_INFO(
                "'process_optimizer_enable' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetProcessOptimizerEnable(int32_t process_optimizer_enable) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_PROCESS_OPTIMIZER_ENABLE;
    memcpy((values->data + values->psize), &process_optimizer_enable,
        values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    process_optimizer_enable_ = process_optimizer_enable;
    if (effect_controller_->GetAudioManger().Save(ktp_process_optimizer_enable,
            process_optimizer_enable_))
        ADK_LOG_INFO("Trumpet saved process_optimizer_enable to database\n");
    else
        ADK_LOG_ERROR(
            "Trumpet Unable to save process_optimizer_enable to database\n");
    return rc;
}
int Trumpet::GetProcessOptimizerSet() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_process_optimizer_set;
        if (effect_controller_->GetAudioManger().Load(
                ktp_process_optimizer_set, &temp_process_optimizer_set)) {
            ADK_LOG_INFO("'process_optimizer_set' read from database %d\n",
                temp_process_optimizer_set);
            process_optimizer_set_ = temp_process_optimizer_set;
        } else {
            ADK_LOG_INFO("'process_optimizer_set' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetProcessOptimizerSet(int32_t process_optimizer_set) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_PROCESS_OPTIMIZER_SET;
    memcpy((values->data + values->psize), &process_optimizer_set, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    process_optimizer_set_ = process_optimizer_set;
    if (effect_controller_->GetAudioManger().Save(ktp_process_optimizer_set,
            process_optimizer_set_))
        ADK_LOG_INFO("Trumpet saved process_optimizer_set to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save process_optimizer_set to database\n");
    return rc;
}
int Trumpet::GetIeqEnable() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_ieq_enable;
        if (effect_controller_->GetAudioManger().Load(ktp_ieq_enable,
                &temp_ieq_enable)) {
            ADK_LOG_INFO("'ieq_enable' read from database %d\n", temp_ieq_enable);
            ieq_enable_ = temp_ieq_enable;
        } else {
            ADK_LOG_INFO("'ieq_enable' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetIeqEnable(int32_t ieq_enable) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_IEQ_ENABLE;
    memcpy((values->data + values->psize), &ieq_enable, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    ieq_enable_ = ieq_enable;
    if (effect_controller_->GetAudioManger().Save(ktp_ieq_enable, ieq_enable_))
        ADK_LOG_INFO("Trumpet saved ieq_enable to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save ieq_enable to database\n");
    return rc;
}
int Trumpet::GetIeqAmount() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_ieq_amount;
        if (effect_controller_->GetAudioManger().Load(ktp_ieq_amount,
                &temp_ieq_amount)) {
            ADK_LOG_INFO("'ieq_amount' read from database %d\n", temp_ieq_amount);
            ieq_amount_ = temp_ieq_amount;
        } else {
            ADK_LOG_INFO("'ieq_amount' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetIeqAmount(int32_t ieq_amount) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_IEQ_AMOUNT;
    memcpy((values->data + values->psize), &ieq_amount, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    ieq_amount_ = ieq_amount;
    if (effect_controller_->GetAudioManger().Save(ktp_ieq_amount, ieq_amount_))
        ADK_LOG_INFO("Trumpet saved ieq_amount to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save ieq_amount to database\n");
    return rc;
}
int Trumpet::GetIeqSet() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int rc = -1;
    if (rc < 0) {
        int32_t temp_ieq_set;
        if (effect_controller_->GetAudioManger().Load(ktp_ieq_set, &temp_ieq_set)) {
            ADK_LOG_INFO("'ieq_set' read from database %d\n", temp_ieq_set);
            ieq_set_ = temp_ieq_set;
        } else {
            ADK_LOG_INFO("'ieq_set' failed to read from database \n");
        }
    }
    return rc;
}

int Trumpet::SetIeqSet(int32_t ieq_set) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_IEQ_SET;
    memcpy((values->data + values->psize), &ieq_set, values->vsize);

    rc = Create();
    if (rc < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    }
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    ieq_set_ = ieq_set;
    if (effect_controller_->GetAudioManger().Save(ktp_ieq_set, ieq_set_))
        ADK_LOG_INFO("Trumpet saved ieq_set to database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save ieq_set to database\n");
    return rc;
}
int Trumpet::GetOpMode() {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    pa_qti_effect_param_t *cmd_data, *reply_data;
    int32_t audproc_dap_op_mode_param;
    /* since size of each parameter is sizeof(int32_t) */
    uint32_t cmd_size = sizeof(pa_qti_effect_param_t) + sizeof(int32_t);
    uint32_t reply_size = cmd_size + sizeof(audproc_dap_op_mode_param);
    uint32_t arr2[reply_size];
    uint32_t arr3[cmd_size];
    int32_t rc = 0;
    cmd_data = (pa_qti_effect_param_t *)arr3;
    cmd_data->psize = sizeof(int32_t);
    cmd_data->vsize = sizeof(audproc_dap_op_mode_param);
    *(int32_t *)cmd_data->data = TRUMPET_PARAM_OP_MODE;
    reply_data = (pa_qti_effect_param_t *)arr2;
    reply_data->psize = sizeof(int32_t);
    reply_data->vsize = sizeof(audproc_dap_op_mode_param);
    ADK_LOG_INFO("Line %d Trumpet::%s ", __LINE__, __func__);
    pa5.lock();
    rc = pa_qti_effect_command(port_effect_handle_, PA_QTI_EFFECT_CMD_GET_PARAM,
        cmd_size, (void *)cmd_data, reply_size,
        (void *)reply_data);
    if (rc != 0)
        ADK_LOG_INFO("%s effect enable/disable failed\n", __func__);
    pa5.unlock();
    memcpy(&audproc_dap_op_mode_param, reply_data->data,
        sizeof(audproc_dap_op_mode_param));
    ADK_LOG_INFO(
        "<<trumpet_effect>> virtualization value : %s\n",
        (audproc_dap_op_mode_param == DAP_CPDP_PROCESS_5_1_2 ? "disable"
                                                             : "enable"));
    return rc;
}

int Trumpet::SetOpMode(int op_enable) {
    ADK_LOG_INFO("Line %d %s called!", __LINE__, __func__);
    int32_t rc = 0;
    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int32_t);
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + sizeof(int32_t) + sizeof(audproc_dap_op_mode_param_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;
    audproc_dap_op_mode_param_t op_mode;

    memset(&op_mode, 0, sizeof(op_mode));
    if (op_enable == 0)
        op_mode.spkr_virt_mode = DAP_CPDP_PROCESS_5_1_2;
    else
        op_mode.spkr_virt_mode = DAP_CPDP_PROCESS_5_1_2_SPEAKER;

    op_mode.spkr_out_mode = 2; /* default for stereo speaker */

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(int32_t);
    *(int32_t *)values->data = TRUMPET_PARAM_OP_MODE;
    memcpy((values->data + values->psize), &op_mode, values->vsize);
    rc = set_effect_command_parameter(values);
    if (rc < 0)
        ADK_LOG_ERROR("effect error in set command Line %d %s", __LINE__, __func__);
    op_mode_ = op_enable;
    if (effect_controller_->GetAudioManger().Save(ktp_ieq_set, op_mode_))
        ADK_LOG_INFO("Trumpet saved virtualisation in database\n");
    else
        ADK_LOG_ERROR("Trumpet Unable to save virtualisation to database\n");
    return rc;
}

int Trumpet::property_get_enable(sd_bus *bus, const char *path,
    const char *interface, const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetEnable();
    return sd_bus_message_append(reply, "i", tp->enable_);
}

int Trumpet::property_set_enable(sd_bus *bus, const char *path,
    const char *interface, const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t enable;
    r = sd_bus_message_read(reply, "i", &enable);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetEnable(enable);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Enable", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int Trumpet::property_get_preset(sd_bus *bus, const char *path,
    const char *interface, const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetPreset();
    return sd_bus_message_append(reply, "s", tp->preset_.c_str());
}

int Trumpet::property_set_preset(sd_bus *bus, const char *path,
    const char *interface, const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    const char *preset;
    r = sd_bus_message_read(reply, "s", &preset);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s %d", __LINE__, __func__, r);
        return r;
    }
    tp->SetPreset(preset);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Preset", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int Trumpet::property_get_pregain(sd_bus *bus, const char *path,
    const char *interface, const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetPregain();
    return sd_bus_message_append(reply, "i", tp->pregain_);
}

int Trumpet::property_set_pregain(sd_bus *bus, const char *path,
    const char *interface, const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t pregain;
    r = sd_bus_message_read(reply, "i", &pregain);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetPregain(pregain);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Pregain", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int Trumpet::property_get_postgain(sd_bus *bus, const char *path,
    const char *interface, const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetPostgain();
    return sd_bus_message_append(reply, "i", tp->postgain_);
}

int Trumpet::property_set_postgain(sd_bus *bus, const char *path,
    const char *interface, const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t postgain;
    r = sd_bus_message_read(reply, "i", &postgain);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetPostgain(postgain);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Postgain", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_systemgain(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetSystemgain();
    return sd_bus_message_append(reply, "i", tp->systemgain_);
}

int Trumpet::property_set_systemgain(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t systemgain;
    r = sd_bus_message_read(reply, "i", &systemgain);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetSystemgain(systemgain);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Systemgain", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_mi_dv_leveler_steering(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetMiDvLevelerSteering();
    return sd_bus_message_append(reply, "i", tp->mi_dv_leveler_steering_);
}

int Trumpet::property_set_mi_dv_leveler_steering(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t mi_dv_leveler_steering;
    r = sd_bus_message_read(reply, "i", &mi_dv_leveler_steering);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetMiDvLevelerSteering(mi_dv_leveler_steering);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "MiDvLevelerSteering", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_mi_dialog_enhancer(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetMiDialogEnhancer();
    return sd_bus_message_append(reply, "i", tp->mi_dialog_enhancer_);
}

int Trumpet::property_set_mi_dialog_enhancer(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t mi_dialog_enhancer;
    r = sd_bus_message_read(reply, "i", &mi_dialog_enhancer);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetMiDialogEnhancer(mi_dialog_enhancer);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "MiDialogEnhancer", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_mi_surround_compressor(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetMiSurroundCompressor();
    return sd_bus_message_append(reply, "i", tp->mi_surround_compressor_);
}

int Trumpet::property_set_mi_surround_compressor(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t mi_surround_compressor;
    r = sd_bus_message_read(reply, "i", &mi_surround_compressor);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetMiSurroundCompressor(mi_surround_compressor);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "MiSurroundCompressor", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_mi_ieq_steering(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetMiIeqSteering();
    return sd_bus_message_append(reply, "i", tp->mi_ieq_steering_);
}

int Trumpet::property_set_mi_ieq_steering(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t mi_ieq_steering;
    r = sd_bus_message_read(reply, "i", &mi_ieq_steering);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetMiIeqSteering(mi_ieq_steering);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "MiIeqSteering", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_dialog_amount(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetDialogAmount();
    return sd_bus_message_append(reply, "i", tp->dialog_amount_);
}

int Trumpet::property_set_dialog_amount(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t dialog_amount;
    r = sd_bus_message_read(reply, "i", &dialog_amount);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetDialogAmount(dialog_amount);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "DialogAmount", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_dialog_ducking(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetDialogDucking();
    return sd_bus_message_append(reply, "i", tp->dialog_ducking_);
}

int Trumpet::property_set_dialog_ducking(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t dialog_ducking;
    r = sd_bus_message_read(reply, "i", &dialog_ducking);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetDialogDucking(dialog_ducking);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "DialogDucking", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_dialog_enable(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetDialogEnable();
    return sd_bus_message_append(reply, "i", tp->dialog_enable_);
}

int Trumpet::property_set_dialog_enable(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t dialog_enable;
    r = sd_bus_message_read(reply, "i", &dialog_enable);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetDialogEnable(dialog_enable);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "DialogEnable", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_volume_leveler_amount(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetVolumeLevelerAmount();
    return sd_bus_message_append(reply, "i", tp->volume_leveler_amount_);
}

int Trumpet::property_set_volume_leveler_amount(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t volume_leveler_amount;
    r = sd_bus_message_read(reply, "i", &volume_leveler_amount);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetVolumeLevelerAmount(volume_leveler_amount);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolumeLevelerAmount", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_volume_leveler_in_target(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetVolumeLevelerInTarget();
    return sd_bus_message_append(reply, "i", tp->volume_leveler_in_target_);
}

int Trumpet::property_set_volume_leveler_in_target(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t volume_leveler_in_target;
    r = sd_bus_message_read(reply, "i", &volume_leveler_in_target);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetVolumeLevelerInTarget(volume_leveler_in_target);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolumeLevelerInTarget", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_volume_leveler_out_target(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetVolumeLevelerOutTarget();
    return sd_bus_message_append(reply, "i", tp->volume_leveler_out_target_);
}

int Trumpet::property_set_volume_leveler_out_target(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t volume_leveler_out_target;
    r = sd_bus_message_read(reply, "i", &volume_leveler_out_target);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetVolumeLevelerOutTarget(volume_leveler_out_target);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolumeLevelerOutTarget", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_volume_leveler_enable(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetVolumeLevelerEnable();
    return sd_bus_message_append(reply, "i", tp->volume_leveler_enable_);
}

int Trumpet::property_set_volume_leveler_enable(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t volume_leveler_enable;
    r = sd_bus_message_read(reply, "i", &volume_leveler_enable);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetVolumeLevelerEnable(volume_leveler_enable);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolumeLevelerEnable", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_volume_modeler_calibration(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetVolumeModelerCalibration();
    return sd_bus_message_append(reply, "i", tp->volume_modeler_calibration_);
}

int Trumpet::property_set_volume_modeler_calibration(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t volume_modeler_calibration;
    r = sd_bus_message_read(reply, "i", &volume_modeler_calibration);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetVolumeModelerCalibration(volume_modeler_calibration);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolumeModelerCalibration", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_volume_modeler_enable(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetVolumeModelerEnable();
    return sd_bus_message_append(reply, "i", tp->volume_modeler_enable_);
}

int Trumpet::property_set_volume_modeler_enable(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t volume_modeler_enable;
    r = sd_bus_message_read(reply, "i", &volume_modeler_enable);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetVolumeModelerEnable(volume_modeler_enable);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolumeModelerEnable", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_volmax_boost(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetVolmaxBoost();
    return sd_bus_message_append(reply, "i", tp->volmax_boost_);
}

int Trumpet::property_set_volmax_boost(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t volmax_boost;
    r = sd_bus_message_read(reply, "i", &volmax_boost);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetVolmaxBoost(volmax_boost);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolmaxBoost", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_bass_boost(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetBassBoost();
    return sd_bus_message_append(reply, "i", tp->bass_boost_);
}

int Trumpet::property_set_bass_boost(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t bass_boost;
    r = sd_bus_message_read(reply, "i", &bass_boost);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetBassBoost(bass_boost);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "BassBoost", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_bass_cutoff_freq(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetBassCutoffFreq();
    return sd_bus_message_append(reply, "i", tp->bass_cutoff_freq_);
}

int Trumpet::property_set_bass_cutoff_freq(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t bass_cutoff_freq;
    r = sd_bus_message_read(reply, "i", &bass_cutoff_freq);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetBassCutoffFreq(bass_cutoff_freq);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "BassCutoffFreq", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_bass_width(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetBassWidth();
    return sd_bus_message_append(reply, "i", tp->bass_width_);
}

int Trumpet::property_set_bass_width(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t bass_width;
    r = sd_bus_message_read(reply, "i", &bass_width);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetBassWidth(bass_width);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "BassWidth", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_bass_enable(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetBassEnable();
    return sd_bus_message_append(reply, "i", tp->bass_enable_);
}

int Trumpet::property_set_bass_enable(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t bass_enable;
    r = sd_bus_message_read(reply, "i", &bass_enable);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetBassEnable(bass_enable);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "BassEnable", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_bass_extract_cutoff_freq(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetBassExtractCutoffFreq();
    return sd_bus_message_append(reply, "i", tp->bass_extract_cutoff_freq_);
}

int Trumpet::property_set_bass_extract_cutoff_freq(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t bass_extract_cutoff_freq;
    r = sd_bus_message_read(reply, "i", &bass_extract_cutoff_freq);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetBassExtractCutoffFreq(bass_extract_cutoff_freq);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "BassExtractCutoffFreq", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_bass_extract_enable(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetBassExtractEnable();
    return sd_bus_message_append(reply, "i", tp->bass_extract_enable_);
}

int Trumpet::property_set_bass_extract_enable(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t bass_extract_enable;
    r = sd_bus_message_read(reply, "i", &bass_extract_enable);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetBassExtractEnable(bass_extract_enable);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "BassExtractEnable", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_regulator_set(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetRegulatorSet();
    return sd_bus_message_append(reply, "i", tp->regulator_set_);
}

int Trumpet::property_set_regulator_set(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t regulator_set;
    r = sd_bus_message_read(reply, "i", &regulator_set);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetRegulatorSet(regulator_set);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "RegulatorSet", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_regulator_overdrive(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetRegulatorOverdrive();
    return sd_bus_message_append(reply, "i", tp->regulator_overdrive_);
}

int Trumpet::property_set_regulator_overdrive(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t regulator_overdrive;
    r = sd_bus_message_read(reply, "i", &regulator_overdrive);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetRegulatorOverdrive(regulator_overdrive);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "RegulatorOverdrive", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_regulator_timbre_preserve(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetRegulatorTimbrePreserve();
    return sd_bus_message_append(reply, "i", tp->regulator_timbre_preserve_);
}

int Trumpet::property_set_regulator_timbre_preserve(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t regulator_timbre_preserve;
    r = sd_bus_message_read(reply, "i", &regulator_timbre_preserve);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetRegulatorTimbrePreserve(regulator_timbre_preserve);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "RegulatorTimbrePreserve", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_regulator_relaxation_amt(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetRegulatorRelaxationAmt();
    return sd_bus_message_append(reply, "i", tp->regulator_relaxation_amt_);
}

int Trumpet::property_set_regulator_relaxation_amt(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t regulator_relaxation_amt;
    r = sd_bus_message_read(reply, "i", &regulator_relaxation_amt);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetRegulatorRelaxationAmt(regulator_relaxation_amt);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "RegulatorRelaxationAmt", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_regulator_spkr_dist_enable(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetRegulatorSpkrDistEnable();
    return sd_bus_message_append(reply, "i", tp->regulator_spkr_dist_enable_);
}

int Trumpet::property_set_regulator_spkr_dist_enable(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t regulator_spkr_dist_enable;
    r = sd_bus_message_read(reply, "i", &regulator_spkr_dist_enable);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetRegulatorSpkrDistEnable(regulator_spkr_dist_enable);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "RegulatorSpkrDistEnable", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_regulator_enable(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetRegulatorEnable();
    return sd_bus_message_append(reply, "i", tp->regulator_enable_);
}

int Trumpet::property_set_regulator_enable(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t regulator_enable;
    r = sd_bus_message_read(reply, "i", &regulator_enable);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetRegulatorEnable(regulator_enable);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "RegulatorEnable", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_virtual_bass_mode(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetVirtualBassMode();
    return sd_bus_message_append(reply, "i", tp->virtual_bass_mode_);
}

int Trumpet::property_set_virtual_bass_mode(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t virtual_bass_mode;
    r = sd_bus_message_read(reply, "i", &virtual_bass_mode);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetVirtualBassMode(virtual_bass_mode);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VirtualBassMode", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_virtual_bass_src_freq(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetVirtualBassSrcFreq();
    return sd_bus_message_append(reply, "u", tp->virtual_bass_src_freq_);
}

int Trumpet::property_set_virtual_bass_src_freq(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    uint32_t virtual_bass_src_freq;
    r = sd_bus_message_read(reply, "u", &virtual_bass_src_freq);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetVirtualBassSrcFreq(virtual_bass_src_freq);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VirtualBassSrcFreq", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_virtual_bass_mix_freq(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetVirtualBassMixFreq();
    return sd_bus_message_append(reply, "u", tp->virtual_bass_mix_freq_);
}

int Trumpet::property_set_virtual_bass_mix_freq(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t virtual_bass_mix_freq;
    r = sd_bus_message_read(reply, "u", &virtual_bass_mix_freq);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetVirtualBassMixFreq(virtual_bass_mix_freq);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VirtualBassMixFreq", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_virtual_bass_overall_gain(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetVirtualBassOverallGain();
    return sd_bus_message_append(reply, "i", tp->virtual_bass_overall_gain_);
}

int Trumpet::property_set_virtual_bass_overall_gain(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t virtual_bass_overall_gain;
    r = sd_bus_message_read(reply, "i", &virtual_bass_overall_gain);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetVirtualBassOverallGain(virtual_bass_overall_gain);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VirtualBassOverallGain", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_virtual_bass_subgains(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetVirtualBassSubgains();
    return sd_bus_message_append(reply, "i", tp->virtual_bass_subgains_);
}

int Trumpet::property_set_virtual_bass_subgains(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t virtual_bass_subgains;
    r = sd_bus_message_read(reply, "i", &virtual_bass_subgains);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetVirtualBassSubgains(virtual_bass_subgains);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VirtualBassSubgains", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_virtual_bass_slope_gain(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetVirtualBassSlopeGain();
    return sd_bus_message_append(reply, "i", tp->virtual_bass_slope_gain_);
}

int Trumpet::property_set_virtual_bass_slope_gain(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t virtual_bass_slope_gain;
    r = sd_bus_message_read(reply, "i", &virtual_bass_slope_gain);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetVirtualBassSlopeGain(virtual_bass_slope_gain);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VirtualBassSlopeGain", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_front_spk_ang(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetFrontSpkAng();
    return sd_bus_message_append(reply, "u", tp->front_spk_ang_);
}

int Trumpet::property_set_front_spk_ang(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t front_spk_ang;
    r = sd_bus_message_read(reply, "u", &front_spk_ang);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetFrontSpkAng(front_spk_ang);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "FrontSpkAng", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_surround_spk_ang(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetSurroundSpkAng();
    return sd_bus_message_append(reply, "u", tp->surround_spk_ang_);
}

int Trumpet::property_set_surround_spk_ang(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t surround_spk_ang;
    r = sd_bus_message_read(reply, "u", &surround_spk_ang);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetSurroundSpkAng(surround_spk_ang);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "SurroundSpkAng", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_height_spk_ang(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetHeightSpkAng();
    return sd_bus_message_append(reply, "u", tp->height_spk_ang_);
}

int Trumpet::property_set_height_spk_ang(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t height_spk_ang;
    r = sd_bus_message_read(reply, "u", &height_spk_ang);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetHeightSpkAng(height_spk_ang);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "HeightSpkAng", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_height_filter_mode(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetHeightFilterMode();
    return sd_bus_message_append(reply, "i", tp->height_filter_mode_);
}

int Trumpet::property_set_height_filter_mode(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t height_filter_mode;
    r = sd_bus_message_read(reply, "i", &height_filter_mode);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetHeightFilterMode(height_filter_mode);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "HeightFilterMode", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_surround_boost(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetSurroundBoost();
    return sd_bus_message_append(reply, "i", tp->surround_boost_);
}

int Trumpet::property_set_surround_boost(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t surround_boost;
    r = sd_bus_message_read(reply, "i", &surround_boost);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetSurroundBoost(surround_boost);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "SurroundBoost", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_surround_decoder_enable(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetSurroundDecoderEnable();
    return sd_bus_message_append(reply, "i", tp->surround_decoder_enable_);
}

int Trumpet::property_set_surround_decoder_enable(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t surround_decoder_enable;
    r = sd_bus_message_read(reply, "i", &surround_decoder_enable);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetSurroundDecoderEnable(surround_decoder_enable);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "SurroundDecoderEnable", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_calibration(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetCalibration();
    return sd_bus_message_append(reply, "i", tp->calibration_);
}

int Trumpet::property_set_calibration(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t calibration;
    r = sd_bus_message_read(reply, "i", &calibration);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetCalibration(calibration);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Calibration", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int Trumpet::property_get_graphics_set(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetGraphicsSet();

    int r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "{sv}");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Open Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    // append number of bands
    r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Open Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_append(reply, "s", "number_of_bands");
    if (r < 0) {
        sd_bus_message_close_container(reply);
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "i");
    if (r < 0) {
        sd_bus_message_close_container(reply);
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_append_basic(reply, 'i', &(tp->number_of_band_));
    if (r < 0) {
        sd_bus_message_close_container(reply);
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_close_container(reply);
    if (r < 0) {
        sd_bus_message_close_container(reply);
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_close_container(reply);
    if (r < 0) {
        sd_bus_message_close_container(reply);
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    // appending frequencies
    r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
    if (r < 0) {
        sd_bus_message_close_container(reply);
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_append(reply, "s", "frequencies");
    if (r < 0) {
        sd_bus_message_close_container(reply);
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "au");
    if (r < 0) {
        sd_bus_message_close_container(reply);
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "u");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Open Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    for (int i = 0; i < tp->number_of_band_; i++) {
        r = sd_bus_message_append(reply, "u", tp->frequencies_[i]);
        if (r < 0) {
            sd_bus_message_close_container(reply);
            ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
                strerror(-r));
            return r;
        }
    }
    r = sd_bus_message_close_container(reply);
    if (r < 0) {
        sd_bus_message_close_container(reply);
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_close_container(reply);
    if (r < 0) {
        sd_bus_message_close_container(reply);
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_close_container(reply);
    if (r < 0) {
        sd_bus_message_close_container(reply);
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    // appending gains
    r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
    if (r < 0) {
        sd_bus_message_close_container(reply);
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_append(reply, "s", "gains");
    if (r < 0) {
        sd_bus_message_close_container(reply);
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "ai");
    if (r < 0) {
        sd_bus_message_close_container(reply);
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "i");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Open Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    for (int i = 0; i < tp->number_of_band_; i++) {
        r = sd_bus_message_append(reply, "i", tp->gains_[i]);
        if (r < 0) {
            sd_bus_message_close_container(reply);
            ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
                strerror(-r));
            return r;
        }
    }
    r = sd_bus_message_close_container(reply);
    if (r < 0) {
        sd_bus_message_close_container(reply);
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_close_container(reply);
    if (r < 0) {
        sd_bus_message_close_container(reply);
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_close_container(reply);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_close_container(reply);  // closing SD_BUS_TYPE_ARRAY {sv}
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    return r;
}

int Trumpet::property_set_graphics_set(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t graphics_set;
    char *s1, *s2, *s3;
    uint32_t number_of_band, temp_fr, temp_gain;

    r = sd_bus_message_enter_container(reply, 'a', "{sv}");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Open Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }

    // reading number of bands
    r = sd_bus_message_enter_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }

    r = sd_bus_message_read(reply, "s", &s1);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d: %s: message read basic failed %d\n ", __LINE__, __func__, r);
        return r;
    }
    r = sd_bus_message_enter_container(reply, SD_BUS_TYPE_VARIANT, "i");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_read(reply, "i", &number_of_band);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d: %s: message read basic failed %d\n ", __LINE__, __func__, r);
        return r;
    }
    r = sd_bus_message_exit_container(reply);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }

    r = sd_bus_message_exit_container(reply);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    if (number_of_band < 0 || number_of_band > 20) {
        ADK_LOG_ERROR("%s: Enter number of bands between [0,20] %d\n ", __func__,
            r);
        return 0;
    }
    ADK_LOG_DEBUG("Line %d number of bands entered %d", __LINE__, number_of_band);

    // reading frequencies
    r = sd_bus_message_enter_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_read(reply, "s", &s2);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d: %s: message read basic failed %d\n ", __LINE__, __func__, r);
        return r;
    }
    r = sd_bus_message_enter_container(reply, SD_BUS_TYPE_VARIANT, "au");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_enter_container(reply, 'a', "u");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Open Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }

    std::vector<uint32_t> frequencies(number_of_band);
    for (int i = 0; i < number_of_band; i++) {
        r = sd_bus_message_read(reply, "u", &temp_fr);
        if (r < 0) {
            ADK_LOG_ERROR("%s: message read basic failed %d\n ", __func__, r);
            return r;
        }
        frequencies[i] = static_cast<uint32_t>(temp_fr);
        ADK_LOG_INFO("Line %d freq %d", __LINE__, temp_fr);
    }

    r = sd_bus_message_exit_container(reply);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_exit_container(reply);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_exit_container(reply);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }

    // reading gains
    r = sd_bus_message_enter_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }

    r = sd_bus_message_read(reply, "s", &s3);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d: %s: message read basic failed %d\n ", __LINE__, __func__, r);
        return r;
    }
    r = sd_bus_message_enter_container(reply, SD_BUS_TYPE_VARIANT, "ai");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_enter_container(reply, 'a', "i");
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Open Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }

    std::vector<int32_t> gains(number_of_band);
    for (int i = 0; i < number_of_band; i++) {
        r = sd_bus_message_read(reply, "i", &temp_gain);
        if (r < 0) {
            ADK_LOG_ERROR("%s: message read basic failed %d\n ", __func__, r);
            return r;
        }
        gains[i] = temp_gain;
        ADK_LOG_INFO("Line %d gain %d", __LINE__, temp_gain);
    }
    r = sd_bus_message_exit_container(reply);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_exit_container(reply);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_exit_container(reply);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    r = sd_bus_message_exit_container(reply);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
            strerror(-r));
        return r;
    }
    tp->SetGraphicsSet(number_of_band, frequencies, gains);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Graphics_eq", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int Trumpet::property_get_audio_optimizer_enable(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetAudioOptimizerEnable();
    return sd_bus_message_append(reply, "i", tp->audio_optimizer_enable_);
}

int Trumpet::property_set_audio_optimizer_enable(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t audio_optimizer_enable;
    r = sd_bus_message_read(reply, "i", &audio_optimizer_enable);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetAudioOptimizerEnable(audio_optimizer_enable);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "AudioOptimizerEnable", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_audio_optimizer_set(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetAudioOptimizerSet();
    return sd_bus_message_append(reply, "i", tp->audio_optimizer_set_);
}

int Trumpet::property_set_audio_optimizer_set(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t audio_optimizer_set;
    r = sd_bus_message_read(reply, "i", &audio_optimizer_set);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetAudioOptimizerSet(audio_optimizer_set);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "AudioOptimizerSet", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_process_optimizer_enable(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetProcessOptimizerEnable();
    return sd_bus_message_append(reply, "i", tp->process_optimizer_enable_);
}

int Trumpet::property_set_process_optimizer_enable(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t process_optimizer_enable;
    r = sd_bus_message_read(reply, "i", &process_optimizer_enable);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetProcessOptimizerEnable(process_optimizer_enable);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "ProcessOptimizerEnable", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_process_optimizer_set(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetProcessOptimizerSet();
    return sd_bus_message_append(reply, "i", tp->process_optimizer_set_);
}

int Trumpet::property_set_process_optimizer_set(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t process_optimizer_set;
    r = sd_bus_message_read(reply, "i", &process_optimizer_set);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetProcessOptimizerSet(process_optimizer_set);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "ProcessOptimizerSet", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_ieq_enable(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetIeqEnable();
    return sd_bus_message_append(reply, "i", tp->ieq_enable_);
}

int Trumpet::property_set_ieq_enable(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t ieq_enable;
    r = sd_bus_message_read(reply, "i", &ieq_enable);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetIeqEnable(ieq_enable);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "IeqEnable", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_ieq_amount(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetIeqAmount();
    return sd_bus_message_append(reply, "i", tp->ieq_amount_);
}

int Trumpet::property_set_ieq_amount(sd_bus *bus, const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t ieq_amount;
    r = sd_bus_message_read(reply, "i", &ieq_amount);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetIeqAmount(ieq_amount);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "IeqAmount", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_ieq_set(sd_bus *bus, const char *path,
    const char *interface, const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetIeqSet();
    return sd_bus_message_append(reply, "i", tp->ieq_set_);
}

int Trumpet::property_set_ieq_set(sd_bus *bus, const char *path,
    const char *interface, const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int32_t ieq_set;
    r = sd_bus_message_read(reply, "i", &ieq_set);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetIeqSet(ieq_set);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "IeqSet", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
int Trumpet::property_get_op_mode(sd_bus *bus, const char *path,
    const char *interface, const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    tp->GetOpMode();
    ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
    return sd_bus_message_append(reply, "b", tp->op_mode_);
}

int Trumpet::property_set_op_mode(sd_bus *bus, const char *path,
    const char *interface, const char *property,
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    Trumpet *tp = static_cast<Trumpet *>(userdata);
    int r = 0;
    int op_mode;
    r = sd_bus_message_read(reply, "b", &op_mode);
    if (r < 0) {
        ADK_LOG_ERROR("Line %d Trumpet:: %s", __LINE__, __func__);
        return r;
    }
    tp->SetOpMode(op_mode);
    if (tp->effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(tp->effect_controller_->GetDbusConn(),
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Virtualization", NULL);
    }
    return sd_bus_reply_method_return(reply, NULL);
}
