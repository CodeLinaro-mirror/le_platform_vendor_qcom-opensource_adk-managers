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
#include "adk/ipc/servicefactory.h"
#include "adk/log.h"
#include "effect-controller.h"
using namespace std::placeholders;

const sd_bus_vtable Dap::dap_dbus_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_WRITABLE_PROPERTY("Mode", "y",
        Dap::property_get_mode,
        Dap::property_set_mode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("ModeRange", "a{sv}",
        Dap::property_get_moderange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("SpeakerPresenceMask", "t",
        Dap::property_get_speakerpresencemask,
        Dap::property_set_speakerpresencemask, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("SpeakerPresenceMaskRange", "a{sv}",
        Dap::property_get_speakerpresencemaskrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("VirtualizationMode", "y",
        Dap::property_get_virtualizationmode,
        Dap::property_set_virtualizationmode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("VirtualizationModeRange", "a{sv}",
        Dap::property_get_virtualizationmoderange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("FrontSpeakerAngle", "y",
        Dap::property_get_frontspeakerangle,
        Dap::property_set_frontspeakerangle, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("FrontSpeakerAngleRange", "a{sv}",
        Dap::property_get_frontspeakeranglerange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("SurroundSpeakerAngle", "y",
        Dap::property_get_surroundspeakerangle,
        Dap::property_set_surroundspeakerangle, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("SurroundSpeakerAngleRange", "a{sv}",
        Dap::property_get_surroundspeakeranglerange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("RearSurroundSpeaker", "y",
        Dap::property_get_rearsurroundspeaker,
        Dap::property_set_rearsurroundspeaker, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("RearSurroundSpeakerRange", "a{sv}",
        Dap::property_get_rearsurroundspeakerrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("HeightSpeakerAngle", "y",
        Dap::property_get_heightspeakerangle,
        Dap::property_set_heightspeakerangle, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("HeightSpeakerAngleRange", "a{sv}",
        Dap::property_get_heightspeakeranglerange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("RearHeightSpeakerAngle", "y",
        Dap::property_get_rearheightspeakerangle,
        Dap::property_set_rearheightspeakerangle, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("RearHeightSpeakerAngleRange", "a{sv}",
        Dap::property_get_rearheightspeakeranglerange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("HeightFilterEn", "b",
        Dap::property_get_heightfilteren,
        Dap::property_set_heightfilteren, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VlampEn", "b",
        Dap::property_get_vlampen,
        Dap::property_set_vlampen, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("UpmixEnable", "b",
        Dap::property_get_upmixenable,
        Dap::property_set_upmixenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Vmcal", "d",
        Dap::property_get_vmcal,
        Dap::property_set_vmcal, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("VmcalRange", "a{sv}",
        Dap::property_get_vmcalrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("XmlFile", "s",
        Dap::property_get_xmlfile,
        Dap::property_set_xmlfile, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("IntelligentEqEnable", "b",
        Dap::property_get_intelligenteqenable,
        Dap::property_set_intelligenteqenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("IntelligentEqNumber", "y",
        Dap::property_get_intelligenteqnumber,
        Dap::property_set_intelligenteqnumber, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("IntelligentEqNumberRange", "a{sv}",
        Dap::property_get_intelligenteqnumberrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("IntelligentEqAmount", "y",
        Dap::property_get_intelligenteqamount,
        Dap::property_set_intelligenteqamount, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("IntelligentEqAmountRange", "a{sv}",
        Dap::property_get_intelligenteqamountrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("VolLevelerAmount", "y",
        Dap::property_get_volleveleramount,
        Dap::property_set_volleveleramount, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("VolLevelerAmountRange", "a{sv}",
        Dap::property_get_volleveleramountrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("VolLevelerInTarget", "i",
        Dap::property_get_vollevelerintarget,
        Dap::property_set_vollevelerintarget, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("VolLevelerInTargetRange", "a{sv}",
        Dap::property_get_vollevelerintargetrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("VolLevelerOutTarget", "i",
        Dap::property_get_vollevelerouttarget,
        Dap::property_set_vollevelerouttarget, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("VolLevelerOutTargetRange", "a{sv}",
        Dap::property_get_vollevelerouttargetrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("GraphicEqEnable", "b",
        Dap::property_get_graphiceqenable,
        Dap::property_set_graphiceqenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DialogueEnhancerEnable", "b",
        Dap::property_get_dialogueenhancerenable,
        Dap::property_set_dialogueenhancerenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DialogueEnhancerAmount", "y",
        Dap::property_get_dialogueenhanceramount,
        Dap::property_set_dialogueenhanceramount, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("DialogueEnhancerAmountRange", "a{sv}",
        Dap::property_get_dialogueenhanceramountrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("DialogueEnhancerDucking", "y",
        Dap::property_get_dialogueenhancerducking,
        Dap::property_set_dialogueenhancerducking, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("DialogueEnhancerDuckingRange", "a{sv}",
        Dap::property_get_dialogueenhancerduckingrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("SurroundBoost", "y",
        Dap::property_get_surroundboost,
        Dap::property_set_surroundboost, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("SurroundBoostRange", "a{sv}",
        Dap::property_get_surroundboostrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("CenterSpread", "b",
        Dap::property_get_centerspread,
        Dap::property_set_centerspread, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DialogEnhancerEnable", "b",
        Dap::property_get_dialogenhancerenable,
        Dap::property_set_dialogenhancerenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VolLevelerEnable", "b",
        Dap::property_get_vollevelerenable,
        Dap::property_set_vollevelerenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("IntEqEnable", "b",
        Dap::property_get_inteqenable,
        Dap::property_set_inteqenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("SurroundCompressorEnable", "b",
        Dap::property_get_surroundcompressorenable,
        Dap::property_set_surroundcompressorenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VolumeModelerEnable", "b",
        Dap::property_get_volumemodelerenable,
        Dap::property_set_volumemodelerenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VolumeMaxBoost", "i",
        Dap::property_get_volumemaxboost,
        Dap::property_set_volumemaxboost, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("VolumeMaxBoostRange", "a{sv}",
        Dap::property_get_volumemaxboostrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BassExtractionEnable", "b",
        Dap::property_get_bassextractionenable,
        Dap::property_set_bassextractionenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassLfeGain", "i",
        Dap::property_get_basslfegain,
        Dap::property_set_basslfegain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassLfeGainRange", "a{sv}",
        Dap::property_get_basslfegainrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BassCutoffFreq", "i",
        Dap::property_get_basscutofffreq,
        Dap::property_set_basscutofffreq, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassCutoffFreqRange", "a{sv}",
        Dap::property_get_basscutofffreqrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BassEnhancementEnable", "b",
        Dap::property_get_bassenhancementenable,
        Dap::property_set_bassenhancementenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BassEnhancementBoost", "i",
        Dap::property_get_bassenhancementboost,
        Dap::property_set_bassenhancementboost, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassEnhancementBoostRange", "a{sv}",
        Dap::property_get_bassenhancementboostrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BassEnhancementCutoffFreq", "i",
        Dap::property_get_bassenhancementcutofffreq,
        Dap::property_set_bassenhancementcutofffreq, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassEnhancementCutoffFreqRange", "a{sv}",
        Dap::property_get_bassenhancementcutofffreqrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("BassEnhancementWidth", "i",
        Dap::property_get_bassenhancementwidth,
        Dap::property_set_bassenhancementwidth, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("BassEnhancementWidthRange", "a{sv}",
        Dap::property_get_bassenhancementwidthrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("PreGain", "i",
        Dap::property_get_pregain,
        Dap::property_set_pregain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("PreGainRange", "a{sv}",
        Dap::property_get_pregainrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("PostGain", "i",
        Dap::property_get_postgain,
        Dap::property_set_postgain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("PostGainRange", "a{sv}",
        Dap::property_get_postgainrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("SystemGain", "i",
        Dap::property_get_systemgain,
        Dap::property_set_systemgain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("SystemGainRange", "a{sv}",
        Dap::property_get_systemgainrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("CalibrationBoost", "y",
        Dap::property_get_calibrationboost,
        Dap::property_set_calibrationboost, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("CalibrationBoostRange", "a{sv}",
        Dap::property_get_calibrationboostrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AudioRegulatorEnable", "b",
        Dap::property_get_audioregulatorenable,
        Dap::property_set_audioregulatorenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("RegulatorSpeakerDistortionEnable", "b",
        Dap::property_get_regulatorspeakerdistortionenable,
        Dap::property_set_regulatorspeakerdistortionenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("RegulatorRelaxationAmount", "y",
        Dap::property_get_regulatorrelaxationamount,
        Dap::property_set_regulatorrelaxationamount, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("RegulatorRelaxationAmountRange", "a{sv}",
        Dap::property_get_regulatorrelaxationamountrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("RegulatorTimbrePreservation", "y",
        Dap::property_get_regulatortimbrepreservation,
        Dap::property_set_regulatortimbrepreservation, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("RegulatorTimbrePreservationRange", "a{sv}",
        Dap::property_get_regulatortimbrepreservationrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("LoudnessManagement", "b",
        Dap::property_get_loudnessmanagement,
        Dap::property_set_loudnessmanagement, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DrcEnable", "y",
        Dap::property_get_drcenable,
        Dap::property_set_drcenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("DRCEnableRange", "a{sv}",
        Dap::property_get_drcenablerange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("DrcCut", "d",
        Dap::property_get_drccut,
        Dap::property_set_drccut, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("DrcCutRange", "a{sv}",
        Dap::property_get_drccutrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("DrcBoost", "d",
        Dap::property_get_drcboost,
        Dap::property_set_drcboost, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("DrcBoostRange", "a{sv}",
        Dap::property_get_drcboostrange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_VTABLE_END};

Dap::Dap(EffectsController *effect_controller)
    : effect_controller_{effect_controller} {
    ADK_LOG_DEBUG("Line %d %s", __LINE__, __func__);
}

void Dap::AddListeners() {
    effect_controller_->GetAudioManger().AddMessageListener(
        AdkMessage::kAudioPlayerStatusUpdate,
        std::bind(&Dap::HandleAudioPlayerStatusUpdate, this, _1));
}

void Dap::HandleAudioPlayerStatusUpdate(const AdkMessage &command) {
    std::string status = command.audio_player_status_update().status();
    if (strcmp(status.c_str(), "Playing") == 0) {
        is_playing_ = true;
    } else {
        is_playing_ = false;
    }
}

template <typename T>
void Dap::SaveToDB(const char key[], T value) {
    if (effect_controller_->GetAudioManger().Save(key, value)) {
        ADK_LOG_INFO("key %s saved to database ", key);
    } else {
        ADK_LOG_ERROR("key %s failed to save to database ", key);
    }
}

template <typename T>
bool Dap::LoadFromDB(const char key[], T &value) {
    if (effect_controller_->GetAudioManger().Load(key, &value)) {
        ADK_LOG_INFO("key %s read from database ", key);
        return true;
    }
    ADK_LOG_ERROR("key %s failed to read from database", key);
    return false;
}

template <typename T>
bool Dap::ReadMsg(sd_bus_message *m, const char sig[], T &value, int &r) {
    r = sd_bus_message_read(m, sig, &value);
    if (r < 0) {
        ADK_LOG_ERROR(
            "Dap :: %s sd_bus_message_read failed error %d - %s\n",
            __func__, r, strerror(-r));
        return false;
    }
    return true;
}

template <typename T>
bool Dap::ReadMsg(sd_bus_message *m, const char sigv[], const char sig[], T &value, int &r) {
    r = sd_bus_message_read(m, sigv, sig, &value);
    if (r < 0) {
        ADK_LOG_ERROR(
            "Dap :: %s sd_bus_message_read failed error %d - %s\n",
            __func__, r, strerror(-r));
        return false;
    }
    return true;
}

template <typename T1, typename T2>
bool Dap::InRange(T1 range, T2 value, int &r) {
    if (value < range.min || range.max < value) {
        ADK_LOG_ERROR("Dap :: %lu out of range", value);
        ADK_LOG_ERROR("accepted values are in range [%lu, %lu] ", range.min, range.max);
        r = -1;
        return false;
    }
    r = 0;
    return true;
}

template <typename T>
bool Dap::SetProperty(const char property_name[], const char sig[], T value, sd_bus_error *error, int &r) {
    ADK_LOG_INFO("Dap :: %s called for %s ", __func__, property_name);
    r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, BE_DAP_DBUS_OBJ_PATH,
        BE_DAP_IF_NAME, "Set", error, nullptr, "ssv",
        BE_DAP_DBUS_IF_NAME, property_name, sig, value);
    if (r < 0) {
        ADK_LOG_ERROR(
            "Dap :: %s sd_bus_call_method failed error %d - %s \n ",
            __func__, r, strerror(-r));
        if (error != NULL) {
            ADK_LOG_ERROR("error.message = %s", error->message);
        }
        return false;
    }
    return true;
}

bool Dap::GetProperty(const char property_name[], sd_bus_message **m, sd_bus_error *error, int &r) {
    ADK_LOG_INFO("Dap :: %s called for %s ", __func__, property_name);
    r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, BE_DAP_DBUS_OBJ_PATH,
        BE_DAP_IF_NAME, "Get", error, m, "ss",
        BE_DAP_DBUS_IF_NAME, property_name);
    if (r < 0) {
        ADK_LOG_ERROR(
            "Dap :: %s sd_bus_call_method failed error %d - %s\n",
            __func__, r, strerror(-r));
        return false;
    }
    return true;
}

void Dap::EmitChange(const char property_name[], int &r) {
    if (effect_controller_->GetDbusConn()) {
        r = sd_bus_emit_properties_changed(effect_controller_->GetDbusConn(),
            DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, property_name,
            NULL);
        if (r < 0)
            ADK_LOG_ERROR("Dap::%s, erorr %d", __func__, r);
    }
}

int Dap::Init() {
    ADK_LOG_DEBUG("Line %d %s", __LINE__, __func__);
    // registering vtable with bus
    int r = 0;
    r = sd_bus_open_user(&bus_dp_);
    if (r < 0) {
        ADK_LOG_ERROR("DAP:: Init Failed to connect to system bus: %s\n", strerror(-r));
        return r;
    }
    if (effect_controller_->GetDbusConn()) {
        r = sd_bus_add_object_vtable(effect_controller_->GetDbusConn(), NULL,
            DAP_DBUS_OBJ_PATH,  // object path
            DAP_DBUS_IF_NAME,   // interface name
            dap_dbus_vtable, this);

        if (r < 0) {
            ADK_LOG_ERROR("Line %d Dap::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("VTable creation failed\n ");
            return r;
        }
        ADK_LOG_DEBUG("Dap::%s VTable creation success \n", __func__);
        SetPropertiesFromDB();
        sd_bus_emit_object_added(effect_controller_->GetDbusConn(), DAP_DBUS_OBJ_PATH);
    }
    return r;
}

int Dap::SetPropertiesFromDB() {
    int value_int;
    double value_double;
    std::string value_str;
    int r;
    uint64_t value_uint64;

    if (LoadFromDB(kdp_moderange_min, value_int)) {
        moderange_.min = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_moderange_max, value_int)) {
        moderange_.max = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_speakerpresencemaskrange_min, value_int)) {
        speakerpresencemaskrange_.min = static_cast<uint64_t>(value_int);
    }

    if (LoadFromDB(kdp_speakerpresencemaskrange_max, value_int)) {
        speakerpresencemaskrange_.max = static_cast<uint64_t>(value_int);
    }

    if (LoadFromDB(kdp_virtualizationmoderange_min, value_int)) {
        virtualizationmoderange_.min = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_virtualizationmoderange_max, value_int)) {
        virtualizationmoderange_.max = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_frontspeakeranglerange_min, value_int)) {
        frontspeakeranglerange_.min = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_frontspeakeranglerange_max, value_int)) {
        frontspeakeranglerange_.max = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_surroundspeakeranglerange_min, value_int)) {
        surroundspeakeranglerange_.min = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_surroundspeakeranglerange_max, value_int)) {
        surroundspeakeranglerange_.max = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_rearsurroundspeakerrange_min, value_int)) {
        rearsurroundspeakerrange_.min = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_rearsurroundspeakerrange_max, value_int)) {
        rearsurroundspeakerrange_.max = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_heightspeakeranglerange_min, value_int)) {
        heightspeakeranglerange_.min = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_heightspeakeranglerange_max, value_int)) {
        heightspeakeranglerange_.max = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_rearheightspeakeranglerange_min, value_int)) {
        rearheightspeakeranglerange_.min = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_rearheightspeakeranglerange_max, value_int)) {
        rearheightspeakeranglerange_.max = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_vmcalrange_min, value_double)) {
        vmcalrange_.min = value_double;
    }

    if (LoadFromDB(kdp_vmcalrange_max, value_double)) {
        vmcalrange_.max = value_double;
    }

    if (LoadFromDB(kdp_intelligenteqnumberrange_min, value_int)) {
        intelligenteqnumberrange_.min = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_intelligenteqnumberrange_max, value_int)) {
        intelligenteqnumberrange_.max = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_intelligenteqamountrange_min, value_int)) {
        intelligenteqamountrange_.min = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_intelligenteqamountrange_max, value_int)) {
        intelligenteqamountrange_.max = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_volleveleramountrange_min, value_int)) {
        volleveleramountrange_.min = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_volleveleramountrange_max, value_int)) {
        volleveleramountrange_.max = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_vollevelerintargetrange_min, value_int)) {
        vollevelerintargetrange_.min = value_int;
    }

    if (LoadFromDB(kdp_vollevelerintargetrange_max, value_int)) {
        vollevelerintargetrange_.max = value_int;
    }

    if (LoadFromDB(kdp_vollevelerouttargetrange_min, value_int)) {
        vollevelerouttargetrange_.min = value_int;
    }

    if (LoadFromDB(kdp_vollevelerouttargetrange_max, value_int)) {
        vollevelerouttargetrange_.max = value_int;
    }

    if (LoadFromDB(kdp_dialogueenhanceramountrange_min, value_int)) {
        dialogueenhanceramountrange_.min = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_dialogueenhanceramountrange_max, value_int)) {
        dialogueenhanceramountrange_.max = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_dialogueenhancerduckingrange_min, value_int)) {
        dialogueenhancerduckingrange_.min = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_dialogueenhancerduckingrange_max, value_int)) {
        dialogueenhancerduckingrange_.max = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_surroundboostrange_min, value_int)) {
        surroundboostrange_.min = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_surroundboostrange_max, value_int)) {
        surroundboostrange_.max = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_volumemaxboostrange_min, value_int)) {
        volumemaxboostrange_.min = value_int;
    }

    if (LoadFromDB(kdp_volumemaxboostrange_max, value_int)) {
        volumemaxboostrange_.max = value_int;
    }

    if (LoadFromDB(kdp_basslfegainrange_min, value_int)) {
        basslfegainrange_.min = value_int;
    }

    if (LoadFromDB(kdp_basslfegainrange_max, value_int)) {
        basslfegainrange_.max = value_int;
    }

    if (LoadFromDB(kdp_basscutofffreqrange_min, value_int)) {
        basscutofffreqrange_.min = value_int;
    }

    if (LoadFromDB(kdp_basscutofffreqrange_max, value_int)) {
        basscutofffreqrange_.max = value_int;
    }

    if (LoadFromDB(kdp_bassenhancementboostrange_min, value_int)) {
        bassenhancementboostrange_.min = value_int;
    }

    if (LoadFromDB(kdp_bassenhancementboostrange_max, value_int)) {
        bassenhancementboostrange_.max = value_int;
    }

    if (LoadFromDB(kdp_bassenhancementcutofffreqrange_min, value_int)) {
        bassenhancementcutofffreqrange_.min = value_int;
    }

    if (LoadFromDB(kdp_bassenhancementcutofffreqrange_max, value_int)) {
        bassenhancementcutofffreqrange_.max = value_int;
    }

    if (LoadFromDB(kdp_bassenhancementwidthrange_min, value_int)) {
        bassenhancementwidthrange_.min = value_int;
    }

    if (LoadFromDB(kdp_bassenhancementwidthrange_max, value_int)) {
        bassenhancementwidthrange_.max = value_int;
    }

    if (LoadFromDB(kdp_pregainrange_min, value_int)) {
        pregainrange_.min = value_int;
    }

    if (LoadFromDB(kdp_pregainrange_max, value_int)) {
        pregainrange_.max = value_int;
    }

    if (LoadFromDB(kdp_postgainrange_min, value_int)) {
        postgainrange_.min = value_int;
    }

    if (LoadFromDB(kdp_postgainrange_max, value_int)) {
        postgainrange_.max = value_int;
    }

    if (LoadFromDB(kdp_systemgainrange_min, value_int)) {
        systemgainrange_.min = value_int;
    }

    if (LoadFromDB(kdp_systemgainrange_max, value_int)) {
        systemgainrange_.max = value_int;
    }

    if (LoadFromDB(kdp_calibrationboostrange_min, value_int)) {
        calibrationboostrange_.min = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_calibrationboostrange_max, value_int)) {
        calibrationboostrange_.max = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_regulatorrelaxationamountrange_min, value_int)) {
        regulatorrelaxationamountrange_.min = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_regulatorrelaxationamountrange_max, value_int)) {
        regulatorrelaxationamountrange_.max = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_regulatortimbrepreservationrange_min, value_int)) {
        regulatortimbrepreservationrange_.min = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_regulatortimbrepreservationrange_max, value_int)) {
        regulatortimbrepreservationrange_.max = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_drcenablerange_min, value_int)) {
        drcenablerange_.min = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_drcenablerange_max, value_int)) {
        drcenablerange_.max = static_cast<uint8_t>(value_int);
    }

    if (LoadFromDB(kdp_drccutrange_min, value_double)) {
        drccutrange_.min = value_double;
    }

    if (LoadFromDB(kdp_drccutrange_max, value_double)) {
        drccutrange_.max = value_double;
    }

    if (LoadFromDB(kdp_drcboostrange_min, value_double)) {
        drcboostrange_.min = value_double;
    }

    if (LoadFromDB(kdp_drcboostrange_max, value_double)) {
        drcboostrange_.max = value_double;
    }

    if (LoadFromDB(kdp_mode, value_int)) {
        if (InRange(moderange_, static_cast<uint8_t>(value_int), r)) {
            SetProperty("mode", "y",
                static_cast<uint8_t>(value_int), nullptr, r);
        }
    }

    if (LoadFromDB(kdp_speakerpresencemask, value_int)) {
        value_uint64 = static_cast<uint64_t>(value_int);
        if (InRange(speakerpresencemaskrange_, value_uint64, r)) {
            SetProperty("speakerpresencemask", "t",
                value_uint64, nullptr, r);
        }
    }

    if (LoadFromDB(kdp_virtualizationmode, value_int)) {
        if (InRange(virtualizationmoderange_, static_cast<uint8_t>(value_int), r)) {
            SetProperty("virtualizationmode", "y",
                static_cast<uint8_t>(value_int), nullptr, r);
        }
    }

    if (LoadFromDB(kdp_frontspeakerangle, value_int)) {
        if (InRange(frontspeakeranglerange_, static_cast<uint8_t>(value_int), r)) {
            SetProperty("frontspeakerangle", "y",
                static_cast<uint8_t>(value_int), nullptr, r);
        }
    }

    if (LoadFromDB(kdp_surroundspeakerangle, value_int)) {
        if (InRange(surroundspeakeranglerange_, static_cast<uint8_t>(value_int), r)) {
            SetProperty("surroundspeakerangle", "y",
                static_cast<uint8_t>(value_int), nullptr, r);
        }
    }

    if (LoadFromDB(kdp_rearsurroundspeaker, value_int)) {
        if (InRange(rearsurroundspeakerrange_, static_cast<uint8_t>(value_int), r)) {
            SetProperty("rearsurroundspeaker", "y",
                static_cast<uint8_t>(value_int), nullptr, r);
        }
    }

    if (LoadFromDB(kdp_heightspeakerangle, value_int)) {
        if (InRange(heightspeakeranglerange_, static_cast<uint8_t>(value_int), r)) {
            SetProperty("heightspeakerangle", "y",
                static_cast<uint8_t>(value_int), nullptr, r);
        }
    }

    if (LoadFromDB(kdp_rearheightspeakerangle, value_int)) {
        if (InRange(rearheightspeakeranglerange_, static_cast<uint8_t>(value_int), r)) {
            SetProperty("rearheightspeakerangle", "y",
                static_cast<uint8_t>(value_int), nullptr, r);
        }
    }

    if (LoadFromDB(kdp_heightfilteren, value_int)) {
        SetProperty("heightfilteren", "b",
            value_int, nullptr, r);
    }

    if (LoadFromDB(kdp_vlampen, value_int)) {
        SetProperty("vlampen", "b",
            value_int, nullptr, r);
    }

    if (LoadFromDB(kdp_upmixenable, value_int)) {
        SetProperty("upmixenable", "b",
            value_int, nullptr, r);
    }

    if (LoadFromDB(kdp_vmcal, value_double)) {
        if (InRange(vmcalrange_, value_double, r)) {
            SetProperty("vmcal", "d",
                value_double, nullptr, r);
        }
    }

    if (LoadFromDB(kdp_xmlfile, value_str)) {
        SetProperty("xmlfile", "s",
            value_str.c_str(), nullptr, r);
    }

    if (LoadFromDB(kdp_intelligenteqenable, value_int)) {
        SetProperty("intelligenteqenable", "b",
            value_int, nullptr, r);
    }

    if (LoadFromDB(kdp_intelligenteqnumber, value_int)) {
        if (InRange(intelligenteqnumberrange_, static_cast<uint8_t>(value_int), r)) {
            SetProperty("intelligenteqnumber", "y",
                static_cast<uint8_t>(value_int), nullptr, r);
        }
    }

    if (LoadFromDB(kdp_intelligenteqamount, value_int)) {
        if (InRange(intelligenteqamountrange_, static_cast<uint8_t>(value_int), r)) {
            SetProperty("intelligenteqamount", "y",
                static_cast<uint8_t>(value_int), nullptr, r);
        }
    }

    if (LoadFromDB(kdp_volleveleramount, value_int)) {
        if (InRange(volleveleramountrange_, static_cast<uint8_t>(value_int), r)) {
            SetProperty("volleveleramount", "y",
                static_cast<uint8_t>(value_int), nullptr, r);
        }
    }

    if (LoadFromDB(kdp_vollevelerintarget, value_int)) {
        if (InRange(vollevelerintargetrange_, value_int, r)) {
            SetProperty("vollevelerintarget", "i",
                value_int, nullptr, r);
        }
    }

    if (LoadFromDB(kdp_vollevelerouttarget, value_int)) {
        if (InRange(vollevelerouttargetrange_, value_int, r)) {
            SetProperty("vollevelerouttarget", "i",
                value_int, nullptr, r);
        }
    }

    if (LoadFromDB(kdp_graphiceqenable, value_int)) {
        SetProperty("graphiceqenable", "b",
            value_int, nullptr, r);
    }

    if (LoadFromDB(kdp_dialogueenhancerenable, value_int)) {
        SetProperty("dialogueenhancerenable", "b",
            value_int, nullptr, r);
    }

    if (LoadFromDB(kdp_dialogueenhanceramount, value_int)) {
        if (InRange(dialogueenhanceramountrange_, static_cast<uint8_t>(value_int), r)) {
            SetProperty("dialogueenhanceramount", "y",
                static_cast<uint8_t>(value_int), nullptr, r);
        }
    }

    if (LoadFromDB(kdp_dialogueenhancerducking, value_int)) {
        if (InRange(dialogueenhancerduckingrange_, static_cast<uint8_t>(value_int), r)) {
            SetProperty("dialogueenhancerducking", "y",
                static_cast<uint8_t>(value_int), nullptr, r);
        }
    }

    if (LoadFromDB(kdp_surroundboost, value_int)) {
        if (InRange(surroundboostrange_, static_cast<uint8_t>(value_int), r)) {
            SetProperty("surroundboost", "y",
                static_cast<uint8_t>(value_int), nullptr, r);
        }
    }

    if (LoadFromDB(kdp_centerspread, value_int)) {
        SetProperty("centerspread", "b",
            value_int, nullptr, r);
    }

    if (LoadFromDB(kdp_dialogenhancerenable, value_int)) {
        SetProperty("dialogenhancerenable", "b",
            value_int, nullptr, r);
    }

    if (LoadFromDB(kdp_vollevelerenable, value_int)) {
        SetProperty("vollevelerenable", "b",
            value_int, nullptr, r);
    }

    if (LoadFromDB(kdp_inteqenable, value_int)) {
        SetProperty("inteqenable", "b",
            value_int, nullptr, r);
    }

    if (LoadFromDB(kdp_surroundcompressorenable, value_int)) {
        SetProperty("surroundcompressorenable", "b",
            value_int, nullptr, r);
    }

    if (LoadFromDB(kdp_volumemodelerenable, value_int)) {
        SetProperty("volumemodelerenable", "b",
            value_int, nullptr, r);
    }

    if (LoadFromDB(kdp_volumemaxboost, value_int)) {
        if (InRange(volumemaxboostrange_, value_int, r)) {
            SetProperty("volumemaxboost", "i",
                value_int, nullptr, r);
        }
    }

    if (LoadFromDB(kdp_bassextractionenable, value_int)) {
        SetProperty("bassextractionenable", "b",
            value_int, nullptr, r);
    }

    if (LoadFromDB(kdp_basslfegain, value_int)) {
        if (InRange(basslfegainrange_, value_int, r)) {
            SetProperty("basslfegain", "i",
                value_int, nullptr, r);
        }
    }

    if (LoadFromDB(kdp_basscutofffreq, value_int)) {
        if (InRange(basscutofffreqrange_, value_int, r)) {
            SetProperty("basscutofffreq", "i",
                value_int, nullptr, r);
        }
    }

    if (LoadFromDB(kdp_bassenhancementenable, value_int)) {
        SetProperty("bassenhancementenable", "b",
            value_int, nullptr, r);
    }

    if (LoadFromDB(kdp_bassenhancementboost, value_int)) {
        if (InRange(bassenhancementboostrange_, value_int, r)) {
            SetProperty("bassenhancementboost", "i",
                value_int, nullptr, r);
        }
    }

    if (LoadFromDB(kdp_bassenhancementcutofffreq, value_int)) {
        if (InRange(bassenhancementcutofffreqrange_, value_int, r)) {
            SetProperty("bassenhancementcutofffreq", "i",
                value_int, nullptr, r);
        }
    }

    if (LoadFromDB(kdp_bassenhancementwidth, value_int)) {
        if (InRange(bassenhancementwidthrange_, value_int, r)) {
            SetProperty("bassenhancementwidth", "i",
                value_int, nullptr, r);
        }
    }

    if (LoadFromDB(kdp_pregain, value_int)) {
        if (InRange(pregainrange_, value_int, r)) {
            SetProperty("pregain", "i",
                value_int, nullptr, r);
        }
    }

    if (LoadFromDB(kdp_postgain, value_int)) {
        if (InRange(postgainrange_, value_int, r)) {
            SetProperty("postgain", "i",
                value_int, nullptr, r);
        }
    }

    if (LoadFromDB(kdp_systemgain, value_int)) {
        if (InRange(systemgainrange_, value_int, r)) {
            SetProperty("systemgain", "i",
                value_int, nullptr, r);
        }
    }

    if (LoadFromDB(kdp_calibrationboost, value_int)) {
        if (InRange(calibrationboostrange_, static_cast<uint8_t>(value_int), r)) {
            SetProperty("calibrationboost", "y",
                static_cast<uint8_t>(value_int), nullptr, r);
        }
    }

    if (LoadFromDB(kdp_audioregulatorenable, value_int)) {
        SetProperty("audioregulatorenable", "b",
            value_int, nullptr, r);
    }

    if (LoadFromDB(kdp_regulatorspeakerdistortionenable, value_int)) {
        SetProperty("regulatorspeakerdistortionenable", "b",
            value_int, nullptr, r);
    }

    if (LoadFromDB(kdp_regulatorrelaxationamount, value_int)) {
        if (InRange(regulatorrelaxationamountrange_, static_cast<uint8_t>(value_int), r)) {
            SetProperty("regulatorrelaxationamount", "y",
                static_cast<uint8_t>(value_int), nullptr, r);
        }
    }

    if (LoadFromDB(kdp_regulatortimbrepreservation, value_int)) {
        if (InRange(regulatortimbrepreservationrange_, static_cast<uint8_t>(value_int), r)) {
            SetProperty("regulatortimbrepreservation", "y",
                static_cast<uint8_t>(value_int), nullptr, r);
        }
    }

    if (LoadFromDB(kdp_loudnessmanagement, value_int)) {
        SetProperty("loudnessmanagement", "b",
            value_int, nullptr, r);
    }

    if (LoadFromDB(kdp_drcenable, value_int)) {
        if (InRange(drcenablerange_, static_cast<uint8_t>(value_int), r)) {
            SetProperty("drcenable", "y",
                static_cast<uint8_t>(value_int), nullptr, r);
        }
    }

    if (LoadFromDB(kdp_drccut, value_double)) {
        if (InRange(drccutrange_, value_double, r)) {
            SetProperty("drccut", "d",
                value_double, nullptr, r);
        }
    }

    if (LoadFromDB(kdp_drcboost, value_double)) {
        if (InRange(drcboostrange_, value_double, r)) {
            SetProperty("drcboost", "d",
                value_double, nullptr, r);
        }
    }

    //if (effect_controller_->GetDbusConn()) {
    //    sd_bus_emit_properties_changed_strv(effect_controller_->GetDbusConn(),
    //        DAP_DBUS_OBJ_PATH,
    //        DAP_DBUS_IF_NAME, NULL);
    //}

    return 0;
}

int Dap::property_set_mode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t mode;
    int r;
    if (dp->ReadMsg(reply, "y", mode, r)) {
        if (dp->InRange(dp->moderange_, mode, r)) {
            if (dp->SetProperty(kbus_Mode, "y", mode, error, r)) {
                dp->EmitChange("Mode", r);
            }
        }
    }
    return r;
}

int Dap::property_get_mode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t mode;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_Mode, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "y", mode, r)) {
            dp->SaveToDB(kdp_mode, static_cast<int>(mode));
            r = sd_bus_message_append(reply, "y", mode);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_moderange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->moderange_.min,
        "Max", "y", dp->moderange_.max);
}

int Dap::property_set_speakerpresencemask(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint64_t speakerpresencemask;
    int r;
    if (dp->ReadMsg(reply, "t", speakerpresencemask, r)) {
        if (dp->InRange(dp->speakerpresencemaskrange_, speakerpresencemask, r)) {
            if (dp->SetProperty(kbus_SpeakerPresenceMask, "t", speakerpresencemask, error, r)) {
                dp->EmitChange("SpeakerPresenceMask", r);
            }
        }
    }
    return r;
}

int Dap::property_get_speakerpresencemask(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint64_t speakerpresencemask;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_SpeakerPresenceMask, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "t", speakerpresencemask, r)) {
            dp->SaveToDB(kdp_speakerpresencemask, static_cast<int>(speakerpresencemask));
            r = sd_bus_message_append(reply, "t", speakerpresencemask);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_speakerpresencemaskrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "t", dp->speakerpresencemaskrange_.min,
        "Max", "t", dp->speakerpresencemaskrange_.max);
}

int Dap::property_set_virtualizationmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t virtualizationmode;
    int r;
    if (dp->ReadMsg(reply, "y", virtualizationmode, r)) {
        if (dp->InRange(dp->virtualizationmoderange_, virtualizationmode, r)) {
            if (dp->SetProperty(kbus_VirtualizationMode, "y", virtualizationmode, error, r)) {
                dp->EmitChange("VirtualizationMode", r);
            }
        }
    }
    return r;
}

int Dap::property_get_virtualizationmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t virtualizationmode;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_VirtualizationMode, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "y", virtualizationmode, r)) {
            dp->SaveToDB(kdp_virtualizationmode, static_cast<int>(virtualizationmode));
            r = sd_bus_message_append(reply, "y", virtualizationmode);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_virtualizationmoderange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->virtualizationmoderange_.min,
        "Max", "y", dp->virtualizationmoderange_.max);
}

int Dap::property_set_frontspeakerangle(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t frontspeakerangle;
    int r;
    if (dp->ReadMsg(reply, "y", frontspeakerangle, r)) {
        if (dp->InRange(dp->frontspeakeranglerange_, frontspeakerangle, r)) {
            if (dp->SetProperty(kbus_FrontSpeakerAngle, "y", frontspeakerangle, error, r)) {
                dp->EmitChange("FrontSpeakerAngle", r);
            }
        }
    }
    return r;
}

int Dap::property_get_frontspeakerangle(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t frontspeakerangle;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_FrontSpeakerAngle, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "y", frontspeakerangle, r)) {
            dp->SaveToDB(kdp_frontspeakerangle, static_cast<int>(frontspeakerangle));
            r = sd_bus_message_append(reply, "y", frontspeakerangle);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_frontspeakeranglerange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->frontspeakeranglerange_.min,
        "Max", "y", dp->frontspeakeranglerange_.max);
}

int Dap::property_set_surroundspeakerangle(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t surroundspeakerangle;
    int r;
    if (dp->ReadMsg(reply, "y", surroundspeakerangle, r)) {
        if (dp->InRange(dp->surroundspeakeranglerange_, surroundspeakerangle, r)) {
            if (dp->SetProperty(kbus_SurroundSpeakerAngle, "y", surroundspeakerangle, error, r)) {
                dp->EmitChange("SurroundSpeakerAngle", r);
            }
        }
    }
    return r;
}

int Dap::property_get_surroundspeakerangle(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t surroundspeakerangle;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_SurroundSpeakerAngle, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "y", surroundspeakerangle, r)) {
            dp->SaveToDB(kdp_surroundspeakerangle, static_cast<int>(surroundspeakerangle));
            r = sd_bus_message_append(reply, "y", surroundspeakerangle);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_surroundspeakeranglerange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->surroundspeakeranglerange_.min,
        "Max", "y", dp->surroundspeakeranglerange_.max);
}

int Dap::property_set_rearsurroundspeaker(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t rearsurroundspeaker;
    int r;
    if (dp->ReadMsg(reply, "y", rearsurroundspeaker, r)) {
        if (dp->InRange(dp->rearsurroundspeakerrange_, rearsurroundspeaker, r)) {
            if (dp->SetProperty(kbus_RearSurroundSpeaker, "y", rearsurroundspeaker, error, r)) {
                dp->EmitChange("RearSurroundSpeaker", r);
            }
        }
    }
    return r;
}

int Dap::property_get_rearsurroundspeaker(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t rearsurroundspeaker;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_RearSurroundSpeaker, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "y", rearsurroundspeaker, r)) {
            dp->SaveToDB(kdp_rearsurroundspeaker, static_cast<int>(rearsurroundspeaker));
            r = sd_bus_message_append(reply, "y", rearsurroundspeaker);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_rearsurroundspeakerrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->rearsurroundspeakerrange_.min,
        "Max", "y", dp->rearsurroundspeakerrange_.max);
}

int Dap::property_set_heightspeakerangle(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t heightspeakerangle;
    int r;
    if (dp->ReadMsg(reply, "y", heightspeakerangle, r)) {
        if (dp->InRange(dp->heightspeakeranglerange_, heightspeakerangle, r)) {
            if (dp->SetProperty(kbus_HeightSpeakerAngle, "y", heightspeakerangle, error, r)) {
                dp->EmitChange("HeightSpeakerAngle", r);
            }
        }
    }
    return r;
}

int Dap::property_get_heightspeakerangle(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t heightspeakerangle;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_HeightSpeakerAngle, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "y", heightspeakerangle, r)) {
            dp->SaveToDB(kdp_heightspeakerangle, static_cast<int>(heightspeakerangle));
            r = sd_bus_message_append(reply, "y", heightspeakerangle);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_heightspeakeranglerange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->heightspeakeranglerange_.min,
        "Max", "y", dp->heightspeakeranglerange_.max);
}

int Dap::property_set_rearheightspeakerangle(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t rearheightspeakerangle;
    int r;
    if (dp->ReadMsg(reply, "y", rearheightspeakerangle, r)) {
        if (dp->InRange(dp->rearheightspeakeranglerange_, rearheightspeakerangle, r)) {
            if (dp->SetProperty(kbus_RearHeightSpeakerAngle, "y", rearheightspeakerangle, error, r)) {
                dp->EmitChange("RearHeightSpeakerAngle", r);
            }
        }
    }
    return r;
}

int Dap::property_get_rearheightspeakerangle(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t rearheightspeakerangle;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_RearHeightSpeakerAngle, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "y", rearheightspeakerangle, r)) {
            dp->SaveToDB(kdp_rearheightspeakerangle, static_cast<int>(rearheightspeakerangle));
            r = sd_bus_message_append(reply, "y", rearheightspeakerangle);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_rearheightspeakeranglerange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->rearheightspeakeranglerange_.min,
        "Max", "y", dp->rearheightspeakeranglerange_.max);
}

int Dap::property_set_heightfilteren(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    int heightfilteren;
    if (dp->ReadMsg(reply, "b", heightfilteren, r)) {
        if (dp->SetProperty(kbus_HeightFilterEn, "b", heightfilteren, error, r)) {
            dp->EmitChange("HeightFilterEn", r);
        }
    }
    return r;
}

int Dap::property_get_heightfilteren(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int heightfilteren;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_HeightFilterEn, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "b", heightfilteren, r)) {
            dp->SaveToDB(kdp_heightfilteren, heightfilteren);
            r = sd_bus_message_append(reply, "b", heightfilteren);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_set_vlampen(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    int vlampen;
    if (dp->ReadMsg(reply, "b", vlampen, r)) {
        if (dp->SetProperty(kbus_VlampEn, "b", vlampen, error, r)) {
            dp->EmitChange("VlampEn", r);
        }
    }
    return r;
}

int Dap::property_get_vlampen(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int vlampen;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_VlampEn, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "b", vlampen, r)) {
            dp->SaveToDB(kdp_vlampen, vlampen);
            r = sd_bus_message_append(reply, "b", vlampen);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_set_upmixenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    int upmixenable;
    if (dp->ReadMsg(reply, "b", upmixenable, r)) {
        if (dp->SetProperty(kbus_UpmixEnable, "b", upmixenable, error, r)) {
            dp->EmitChange("UpmixEnable", r);
        }
    }
    return r;
}

int Dap::property_get_upmixenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int upmixenable;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_UpmixEnable, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "b", upmixenable, r)) {
            dp->SaveToDB(kdp_upmixenable, upmixenable);
            r = sd_bus_message_append(reply, "b", upmixenable);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_set_vmcal(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    double vmcal;
    if (dp->ReadMsg(reply, "d", vmcal, r)) {
        if (dp->InRange(dp->vmcalrange_, vmcal, r)) {
            if (dp->SetProperty(kbus_Vmcal, "d", vmcal, error, r)) {
                dp->EmitChange("Vmcal", r);
            }
        }
    }
    return r;
}

int Dap::property_get_vmcal(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    double vmcal;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_Vmcal, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "d", vmcal, r)) {
            dp->SaveToDB(kdp_vmcal, vmcal);
            r = sd_bus_message_append(reply, "d", vmcal);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_vmcalrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", dp->vmcalrange_.min,
        "Max", "d", dp->vmcalrange_.max);
}

int Dap::property_set_xmlfile(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    char *xmlfile;
    if (dp->ReadMsg(reply, "s", xmlfile, r)) {
        if (dp->SetProperty(kbus_XmlFile, "s", xmlfile, error, r)) {
            dp->EmitChange("XmlFile", r);
        }
    }
    return r;
}

int Dap::property_get_xmlfile(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    char *xmlfile;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_XmlFile, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "s", xmlfile, r)) {
            dp->SaveToDB(kdp_xmlfile, xmlfile);
            r = sd_bus_message_append(reply, "s", xmlfile);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_set_intelligenteqenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    int intelligenteqenable;
    if (dp->ReadMsg(reply, "b", intelligenteqenable, r)) {
        if (dp->SetProperty(kbus_IntelligentEqEnable, "b", intelligenteqenable, error, r)) {
            dp->EmitChange("IntelligentEqEnable", r);
        }
    }
    return r;
}

int Dap::property_get_intelligenteqenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int intelligenteqenable;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_IntelligentEqEnable, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "b", intelligenteqenable, r)) {
            dp->SaveToDB(kdp_intelligenteqenable, intelligenteqenable);
            r = sd_bus_message_append(reply, "b", intelligenteqenable);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_set_intelligenteqnumber(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t intelligenteqnumber;
    int r;
    if (dp->ReadMsg(reply, "y", intelligenteqnumber, r)) {
        if (dp->InRange(dp->intelligenteqnumberrange_, intelligenteqnumber, r)) {
            if (dp->SetProperty(kbus_IntelligentEqNumber, "y", intelligenteqnumber, error, r)) {
                dp->EmitChange("IntelligentEqNumber", r);
            }
        }
    }
    return r;
}

int Dap::property_get_intelligenteqnumber(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t intelligenteqnumber;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_IntelligentEqNumber, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "y", intelligenteqnumber, r)) {
            dp->SaveToDB(kdp_intelligenteqnumber, static_cast<int>(intelligenteqnumber));
            r = sd_bus_message_append(reply, "y", intelligenteqnumber);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_intelligenteqnumberrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->intelligenteqnumberrange_.min,
        "Max", "y", dp->intelligenteqnumberrange_.max);
}

int Dap::property_set_intelligenteqamount(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t intelligenteqamount;
    int r;
    if (dp->ReadMsg(reply, "y", intelligenteqamount, r)) {
        if (dp->InRange(dp->intelligenteqamountrange_, intelligenteqamount, r)) {
            if (dp->SetProperty(kbus_IntelligentEqAmount, "y", intelligenteqamount, error, r)) {
                dp->EmitChange("IntelligentEqAmount", r);
            }
        }
    }
    return r;
}

int Dap::property_get_intelligenteqamount(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t intelligenteqamount;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_IntelligentEqAmount, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "y", intelligenteqamount, r)) {
            dp->SaveToDB(kdp_intelligenteqamount, static_cast<int>(intelligenteqamount));
            r = sd_bus_message_append(reply, "y", intelligenteqamount);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_intelligenteqamountrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->intelligenteqamountrange_.min,
        "Max", "y", dp->intelligenteqamountrange_.max);
}

int Dap::property_set_volleveleramount(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t volleveleramount;
    int r;
    if (dp->ReadMsg(reply, "y", volleveleramount, r)) {
        if (dp->InRange(dp->volleveleramountrange_, volleveleramount, r)) {
            if (dp->SetProperty(kbus_VolLevelerAmount, "y", volleveleramount, error, r)) {
                dp->EmitChange("VolLevelerAmount", r);
            }
        }
    }
    return r;
}

int Dap::property_get_volleveleramount(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t volleveleramount;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_VolLevelerAmount, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "y", volleveleramount, r)) {
            dp->SaveToDB(kdp_volleveleramount, static_cast<int>(volleveleramount));
            r = sd_bus_message_append(reply, "y", volleveleramount);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_volleveleramountrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->volleveleramountrange_.min,
        "Max", "y", dp->volleveleramountrange_.max);
}

int Dap::property_set_vollevelerintarget(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t vollevelerintarget;
    int r;
    if (dp->ReadMsg(reply, "i", vollevelerintarget, r)) {
        if (dp->InRange(dp->vollevelerintargetrange_, vollevelerintarget, r)) {
            if (dp->SetProperty(kbus_VolLevelerInTarget, "i", vollevelerintarget, error, r)) {
                dp->EmitChange("VolLevelerInTarget", r);
            }
        }
    }
    return r;
}

int Dap::property_get_vollevelerintarget(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t vollevelerintarget;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_VolLevelerInTarget, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "i", vollevelerintarget, r)) {
            dp->SaveToDB(kdp_vollevelerintarget, static_cast<int>(vollevelerintarget));
            r = sd_bus_message_append(reply, "i", vollevelerintarget);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_vollevelerintargetrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->vollevelerintargetrange_.min,
        "Max", "i", dp->vollevelerintargetrange_.max);
}

int Dap::property_set_vollevelerouttarget(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t vollevelerouttarget;
    int r;
    if (dp->ReadMsg(reply, "i", vollevelerouttarget, r)) {
        if (dp->InRange(dp->vollevelerouttargetrange_, vollevelerouttarget, r)) {
            if (dp->SetProperty(kbus_VolLevelerOutTarget, "i", vollevelerouttarget, error, r)) {
                dp->EmitChange("VolLevelerOutTarget", r);
            }
        }
    }
    return r;
}

int Dap::property_get_vollevelerouttarget(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t vollevelerouttarget;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_VolLevelerOutTarget, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "i", vollevelerouttarget, r)) {
            dp->SaveToDB(kdp_vollevelerouttarget, static_cast<int>(vollevelerouttarget));
            r = sd_bus_message_append(reply, "i", vollevelerouttarget);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_vollevelerouttargetrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->vollevelerouttargetrange_.min,
        "Max", "i", dp->vollevelerouttargetrange_.max);
}

int Dap::property_set_graphiceqenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    int graphiceqenable;
    if (dp->ReadMsg(reply, "b", graphiceqenable, r)) {
        if (dp->SetProperty(kbus_GraphicEqEnable, "b", graphiceqenable, error, r)) {
            dp->EmitChange("GraphicEqEnable", r);
        }
    }
    return r;
}

int Dap::property_get_graphiceqenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int graphiceqenable;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_GraphicEqEnable, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "b", graphiceqenable, r)) {
            dp->SaveToDB(kdp_graphiceqenable, graphiceqenable);
            r = sd_bus_message_append(reply, "b", graphiceqenable);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_set_dialogueenhancerenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    int dialogueenhancerenable;
    if (dp->ReadMsg(reply, "b", dialogueenhancerenable, r)) {
        if (dp->SetProperty(kbus_DialogueEnhancerEnable, "b", dialogueenhancerenable, error, r)) {
            dp->EmitChange("DialogueEnhancerEnable", r);
        }
    }
    return r;
}

int Dap::property_get_dialogueenhancerenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int dialogueenhancerenable;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_DialogueEnhancerEnable, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "b", dialogueenhancerenable, r)) {
            dp->SaveToDB(kdp_dialogueenhancerenable, dialogueenhancerenable);
            r = sd_bus_message_append(reply, "b", dialogueenhancerenable);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_set_dialogueenhanceramount(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t dialogueenhanceramount;
    int r;
    if (dp->ReadMsg(reply, "y", dialogueenhanceramount, r)) {
        if (dp->InRange(dp->dialogueenhanceramountrange_, dialogueenhanceramount, r)) {
            if (dp->SetProperty(kbus_DialogueEnhancerAmount, "y", dialogueenhanceramount, error, r)) {
                dp->EmitChange("DialogueEnhancerAmount", r);
            }
        }
    }
    return r;
}

int Dap::property_get_dialogueenhanceramount(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t dialogueenhanceramount;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_DialogueEnhancerAmount, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "y", dialogueenhanceramount, r)) {
            dp->SaveToDB(kdp_dialogueenhanceramount, static_cast<int>(dialogueenhanceramount));
            r = sd_bus_message_append(reply, "y", dialogueenhanceramount);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_dialogueenhanceramountrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->dialogueenhanceramountrange_.min,
        "Max", "y", dp->dialogueenhanceramountrange_.max);
}

int Dap::property_set_dialogueenhancerducking(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t dialogueenhancerducking;
    int r;
    if (dp->ReadMsg(reply, "y", dialogueenhancerducking, r)) {
        if (dp->InRange(dp->dialogueenhancerduckingrange_, dialogueenhancerducking, r)) {
            if (dp->SetProperty(kbus_DialogueEnhancerDucking, "y", dialogueenhancerducking, error, r)) {
                dp->EmitChange("DialogueEnhancerDucking", r);
            }
        }
    }
    return r;
}

int Dap::property_get_dialogueenhancerducking(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t dialogueenhancerducking;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_DialogueEnhancerDucking, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "y", dialogueenhancerducking, r)) {
            dp->SaveToDB(kdp_dialogueenhancerducking, static_cast<int>(dialogueenhancerducking));
            r = sd_bus_message_append(reply, "y", dialogueenhancerducking);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_dialogueenhancerduckingrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->dialogueenhancerduckingrange_.min,
        "Max", "y", dp->dialogueenhancerduckingrange_.max);
}

int Dap::property_set_surroundboost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t surroundboost;
    int r;
    if (dp->ReadMsg(reply, "y", surroundboost, r)) {
        if (dp->InRange(dp->surroundboostrange_, surroundboost, r)) {
            if (dp->SetProperty(kbus_SurroundBoost, "y", surroundboost, error, r)) {
                dp->EmitChange("SurroundBoost", r);
            }
        }
    }
    return r;
}

int Dap::property_get_surroundboost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t surroundboost;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_SurroundBoost, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "y", surroundboost, r)) {
            dp->SaveToDB(kdp_surroundboost, static_cast<int>(surroundboost));
            r = sd_bus_message_append(reply, "y", surroundboost);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_surroundboostrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->surroundboostrange_.min,
        "Max", "y", dp->surroundboostrange_.max);
}

int Dap::property_set_centerspread(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    int centerspread;
    if (dp->ReadMsg(reply, "b", centerspread, r)) {
        if (dp->SetProperty(kbus_CenterSpread, "b", centerspread, error, r)) {
            dp->EmitChange("CenterSpread", r);
        }
    }
    return r;
}

int Dap::property_get_centerspread(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int centerspread;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_CenterSpread, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "b", centerspread, r)) {
            dp->SaveToDB(kdp_centerspread, centerspread);
            r = sd_bus_message_append(reply, "b", centerspread);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_set_dialogenhancerenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    int dialogenhancerenable;
    if (dp->ReadMsg(reply, "b", dialogenhancerenable, r)) {
        if (dp->SetProperty(kbus_DialogEnhancerEnable, "b", dialogenhancerenable, error, r)) {
            dp->EmitChange("DialogEnhancerEnable", r);
        }
    }
    return r;
}

int Dap::property_get_dialogenhancerenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int dialogenhancerenable;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_DialogEnhancerEnable, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "b", dialogenhancerenable, r)) {
            dp->SaveToDB(kdp_dialogenhancerenable, dialogenhancerenable);
            r = sd_bus_message_append(reply, "b", dialogenhancerenable);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_set_vollevelerenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    int vollevelerenable;
    if (dp->ReadMsg(reply, "b", vollevelerenable, r)) {
        if (dp->SetProperty(kbus_VolLevelerEnable, "b", vollevelerenable, error, r)) {
            dp->EmitChange("VolLevelerEnable", r);
        }
    }
    return r;
}

int Dap::property_get_vollevelerenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int vollevelerenable;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_VolLevelerEnable, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "b", vollevelerenable, r)) {
            dp->SaveToDB(kdp_vollevelerenable, vollevelerenable);
            r = sd_bus_message_append(reply, "b", vollevelerenable);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_set_inteqenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    int inteqenable;
    if (dp->ReadMsg(reply, "b", inteqenable, r)) {
        if (dp->SetProperty(kbus_IntEqEnable, "b", inteqenable, error, r)) {
            dp->EmitChange("IntEqEnable", r);
        }
    }
    return r;
}

int Dap::property_get_inteqenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int inteqenable;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_IntEqEnable, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "b", inteqenable, r)) {
            dp->SaveToDB(kdp_inteqenable, inteqenable);
            r = sd_bus_message_append(reply, "b", inteqenable);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_set_surroundcompressorenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    int surroundcompressorenable;
    if (dp->ReadMsg(reply, "b", surroundcompressorenable, r)) {
        if (dp->SetProperty(kbus_SurroundCompressorEnable, "b", surroundcompressorenable, error, r)) {
            dp->EmitChange("SurroundCompressorEnable", r);
        }
    }
    return r;
}

int Dap::property_get_surroundcompressorenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int surroundcompressorenable;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_SurroundCompressorEnable, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "b", surroundcompressorenable, r)) {
            dp->SaveToDB(kdp_surroundcompressorenable, surroundcompressorenable);
            r = sd_bus_message_append(reply, "b", surroundcompressorenable);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_set_volumemodelerenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    int volumemodelerenable;
    if (dp->ReadMsg(reply, "b", volumemodelerenable, r)) {
        if (dp->SetProperty(kbus_VolumeModelerEnable, "b", volumemodelerenable, error, r)) {
            dp->EmitChange("VolumeModelerEnable", r);
        }
    }
    return r;
}

int Dap::property_get_volumemodelerenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int volumemodelerenable;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_VolumeModelerEnable, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "b", volumemodelerenable, r)) {
            dp->SaveToDB(kdp_volumemodelerenable, volumemodelerenable);
            r = sd_bus_message_append(reply, "b", volumemodelerenable);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_set_volumemaxboost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t volumemaxboost;
    int r;
    if (dp->ReadMsg(reply, "i", volumemaxboost, r)) {
        if (dp->InRange(dp->volumemaxboostrange_, volumemaxboost, r)) {
            if (dp->SetProperty(kbus_VolumeMaxBoost, "i", volumemaxboost, error, r)) {
                dp->EmitChange("VolumeMaxBoost", r);
            }
        }
    }
    return r;
}

int Dap::property_get_volumemaxboost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t volumemaxboost;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_VolumeMaxBoost, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "i", volumemaxboost, r)) {
            dp->SaveToDB(kdp_volumemaxboost, static_cast<int>(volumemaxboost));
            r = sd_bus_message_append(reply, "i", volumemaxboost);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_volumemaxboostrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->volumemaxboostrange_.min,
        "Max", "i", dp->volumemaxboostrange_.max);
}

int Dap::property_set_bassextractionenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    int bassextractionenable;
    if (dp->ReadMsg(reply, "b", bassextractionenable, r)) {
        if (dp->SetProperty(kbus_BassExtractionEnable, "b", bassextractionenable, error, r)) {
            dp->EmitChange("BassExtractionEnable", r);
        }
    }
    return r;
}

int Dap::property_get_bassextractionenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int bassextractionenable;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_BassExtractionEnable, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "b", bassextractionenable, r)) {
            dp->SaveToDB(kdp_bassextractionenable, bassextractionenable);
            r = sd_bus_message_append(reply, "b", bassextractionenable);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_set_basslfegain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t basslfegain;
    int r;
    if (dp->ReadMsg(reply, "i", basslfegain, r)) {
        if (dp->InRange(dp->basslfegainrange_, basslfegain, r)) {
            if (dp->SetProperty(kbus_BassLfeGain, "i", basslfegain, error, r)) {
                dp->EmitChange("BassLfeGain", r);
            }
        }
    }
    return r;
}

int Dap::property_get_basslfegain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t basslfegain;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_BassLfeGain, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "i", basslfegain, r)) {
            dp->SaveToDB(kdp_basslfegain, static_cast<int>(basslfegain));
            r = sd_bus_message_append(reply, "i", basslfegain);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_basslfegainrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->basslfegainrange_.min,
        "Max", "i", dp->basslfegainrange_.max);
}

int Dap::property_set_basscutofffreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t basscutofffreq;
    int r;
    if (dp->ReadMsg(reply, "i", basscutofffreq, r)) {
        if (dp->InRange(dp->basscutofffreqrange_, basscutofffreq, r)) {
            if (dp->SetProperty(kbus_BassCutoffFreq, "i", basscutofffreq, error, r)) {
                dp->EmitChange("BassCutoffFreq", r);
            }
        }
    }
    return r;
}

int Dap::property_get_basscutofffreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t basscutofffreq;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_BassCutoffFreq, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "i", basscutofffreq, r)) {
            dp->SaveToDB(kdp_basscutofffreq, static_cast<int>(basscutofffreq));
            r = sd_bus_message_append(reply, "i", basscutofffreq);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_basscutofffreqrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->basscutofffreqrange_.min,
        "Max", "i", dp->basscutofffreqrange_.max);
}

int Dap::property_set_bassenhancementenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    int bassenhancementenable;
    if (dp->ReadMsg(reply, "b", bassenhancementenable, r)) {
        if (dp->SetProperty(kbus_BassEnhancementEnable, "b", bassenhancementenable, error, r)) {
            dp->EmitChange("BassEnhancementEnable", r);
        }
    }
    return r;
}

int Dap::property_get_bassenhancementenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int bassenhancementenable;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_BassEnhancementEnable, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "b", bassenhancementenable, r)) {
            dp->SaveToDB(kdp_bassenhancementenable, bassenhancementenable);
            r = sd_bus_message_append(reply, "b", bassenhancementenable);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_set_bassenhancementboost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t bassenhancementboost;
    int r;
    if (dp->ReadMsg(reply, "i", bassenhancementboost, r)) {
        if (dp->InRange(dp->bassenhancementboostrange_, bassenhancementboost, r)) {
            if (dp->SetProperty(kbus_BassEnhancementBoost, "i", bassenhancementboost, error, r)) {
                dp->EmitChange("BassEnhancementBoost", r);
            }
        }
    }
    return r;
}

int Dap::property_get_bassenhancementboost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t bassenhancementboost;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_BassEnhancementBoost, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "i", bassenhancementboost, r)) {
            dp->SaveToDB(kdp_bassenhancementboost, static_cast<int>(bassenhancementboost));
            r = sd_bus_message_append(reply, "i", bassenhancementboost);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_bassenhancementboostrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->bassenhancementboostrange_.min,
        "Max", "i", dp->bassenhancementboostrange_.max);
}

int Dap::property_set_bassenhancementcutofffreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t bassenhancementcutofffreq;
    int r;
    if (dp->ReadMsg(reply, "i", bassenhancementcutofffreq, r)) {
        if (dp->InRange(dp->bassenhancementcutofffreqrange_, bassenhancementcutofffreq, r)) {
            if (dp->SetProperty(kbus_BassEnhancementCutoffFreq, "i", bassenhancementcutofffreq, error, r)) {
                dp->EmitChange("BassEnhancementCutoffFreq", r);
            }
        }
    }
    return r;
}

int Dap::property_get_bassenhancementcutofffreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t bassenhancementcutofffreq;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_BassEnhancementCutoffFreq, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "i", bassenhancementcutofffreq, r)) {
            dp->SaveToDB(kdp_bassenhancementcutofffreq, static_cast<int>(bassenhancementcutofffreq));
            r = sd_bus_message_append(reply, "i", bassenhancementcutofffreq);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_bassenhancementcutofffreqrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->bassenhancementcutofffreqrange_.min,
        "Max", "i", dp->bassenhancementcutofffreqrange_.max);
}

int Dap::property_set_bassenhancementwidth(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t bassenhancementwidth;
    int r;
    if (dp->ReadMsg(reply, "i", bassenhancementwidth, r)) {
        if (dp->InRange(dp->bassenhancementwidthrange_, bassenhancementwidth, r)) {
            if (dp->SetProperty(kbus_BassEnhancementWidth, "i", bassenhancementwidth, error, r)) {
                dp->EmitChange("BassEnhancementWidth", r);
            }
        }
    }
    return r;
}

int Dap::property_get_bassenhancementwidth(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t bassenhancementwidth;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_BassEnhancementWidth, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "i", bassenhancementwidth, r)) {
            dp->SaveToDB(kdp_bassenhancementwidth, static_cast<int>(bassenhancementwidth));
            r = sd_bus_message_append(reply, "i", bassenhancementwidth);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_bassenhancementwidthrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->bassenhancementwidthrange_.min,
        "Max", "i", dp->bassenhancementwidthrange_.max);
}

int Dap::property_set_pregain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t pregain;
    int r;
    if (dp->ReadMsg(reply, "i", pregain, r)) {
        if (dp->InRange(dp->pregainrange_, pregain, r)) {
            if (dp->SetProperty(kbus_PreGain, "i", pregain, error, r)) {
                dp->EmitChange("PreGain", r);
            }
        }
    }
    return r;
}

int Dap::property_get_pregain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t pregain;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_PreGain, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "i", pregain, r)) {
            dp->SaveToDB(kdp_pregain, static_cast<int>(pregain));
            r = sd_bus_message_append(reply, "i", pregain);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_pregainrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->pregainrange_.min,
        "Max", "i", dp->pregainrange_.max);
}

int Dap::property_set_postgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t postgain;
    int r;
    if (dp->ReadMsg(reply, "i", postgain, r)) {
        if (dp->InRange(dp->postgainrange_, postgain, r)) {
            if (dp->SetProperty(kbus_PostGain, "i", postgain, error, r)) {
                dp->EmitChange("PostGain", r);
            }
        }
    }
    return r;
}

int Dap::property_get_postgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t postgain;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_PostGain, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "i", postgain, r)) {
            dp->SaveToDB(kdp_postgain, static_cast<int>(postgain));
            r = sd_bus_message_append(reply, "i", postgain);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_postgainrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->postgainrange_.min,
        "Max", "i", dp->postgainrange_.max);
}

int Dap::property_set_systemgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t systemgain;
    int r;
    if (dp->ReadMsg(reply, "i", systemgain, r)) {
        if (dp->InRange(dp->systemgainrange_, systemgain, r)) {
            if (dp->SetProperty(kbus_SystemGain, "i", systemgain, error, r)) {
                dp->EmitChange("SystemGain", r);
            }
        }
    }
    return r;
}

int Dap::property_get_systemgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int32_t systemgain;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_SystemGain, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "i", systemgain, r)) {
            dp->SaveToDB(kdp_systemgain, static_cast<int>(systemgain));
            r = sd_bus_message_append(reply, "i", systemgain);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_systemgainrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", dp->systemgainrange_.min,
        "Max", "i", dp->systemgainrange_.max);
}

int Dap::property_set_calibrationboost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t calibrationboost;
    int r;
    if (dp->ReadMsg(reply, "y", calibrationboost, r)) {
        if (dp->InRange(dp->calibrationboostrange_, calibrationboost, r)) {
            if (dp->SetProperty(kbus_CalibrationBoost, "y", calibrationboost, error, r)) {
                dp->EmitChange("CalibrationBoost", r);
            }
        }
    }
    return r;
}

int Dap::property_get_calibrationboost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t calibrationboost;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_CalibrationBoost, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "y", calibrationboost, r)) {
            dp->SaveToDB(kdp_calibrationboost, static_cast<int>(calibrationboost));
            r = sd_bus_message_append(reply, "y", calibrationboost);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_calibrationboostrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->calibrationboostrange_.min,
        "Max", "y", dp->calibrationboostrange_.max);
}

int Dap::property_set_audioregulatorenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    int audioregulatorenable;
    if (dp->ReadMsg(reply, "b", audioregulatorenable, r)) {
        if (dp->SetProperty(kbus_AudioRegulatorEnable, "b", audioregulatorenable, error, r)) {
            dp->EmitChange("AudioRegulatorEnable", r);
        }
    }
    return r;
}

int Dap::property_get_audioregulatorenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int audioregulatorenable;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_AudioRegulatorEnable, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "b", audioregulatorenable, r)) {
            dp->SaveToDB(kdp_audioregulatorenable, audioregulatorenable);
            r = sd_bus_message_append(reply, "b", audioregulatorenable);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_set_regulatorspeakerdistortionenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    int regulatorspeakerdistortionenable;
    if (dp->ReadMsg(reply, "b", regulatorspeakerdistortionenable, r)) {
        if (dp->SetProperty(kbus_RegulatorSpeakerDistortionEnable, "b", regulatorspeakerdistortionenable, error, r)) {
            dp->EmitChange("RegulatorSpeakerDistortionEnable", r);
        }
    }
    return r;
}

int Dap::property_get_regulatorspeakerdistortionenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int regulatorspeakerdistortionenable;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_RegulatorSpeakerDistortionEnable, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "b", regulatorspeakerdistortionenable, r)) {
            dp->SaveToDB(kdp_regulatorspeakerdistortionenable, regulatorspeakerdistortionenable);
            r = sd_bus_message_append(reply, "b", regulatorspeakerdistortionenable);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_set_regulatorrelaxationamount(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t regulatorrelaxationamount;
    int r;
    if (dp->ReadMsg(reply, "y", regulatorrelaxationamount, r)) {
        if (dp->InRange(dp->regulatorrelaxationamountrange_, regulatorrelaxationamount, r)) {
            if (dp->SetProperty(kbus_RegulatorRelaxationAmount, "y", regulatorrelaxationamount, error, r)) {
                dp->EmitChange("RegulatorRelaxationAmount", r);
            }
        }
    }
    return r;
}

int Dap::property_get_regulatorrelaxationamount(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t regulatorrelaxationamount;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_RegulatorRelaxationAmount, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "y", regulatorrelaxationamount, r)) {
            dp->SaveToDB(kdp_regulatorrelaxationamount, static_cast<int>(regulatorrelaxationamount));
            r = sd_bus_message_append(reply, "y", regulatorrelaxationamount);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_regulatorrelaxationamountrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->regulatorrelaxationamountrange_.min,
        "Max", "y", dp->regulatorrelaxationamountrange_.max);
}

int Dap::property_set_regulatortimbrepreservation(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t regulatortimbrepreservation;
    int r;
    if (dp->ReadMsg(reply, "y", regulatortimbrepreservation, r)) {
        if (dp->InRange(dp->regulatortimbrepreservationrange_, regulatortimbrepreservation, r)) {
            if (dp->SetProperty(kbus_RegulatorTimbrePreservation, "y", regulatortimbrepreservation, error, r)) {
                dp->EmitChange("RegulatorTimbrePreservation", r);
            }
        }
    }
    return r;
}

int Dap::property_get_regulatortimbrepreservation(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t regulatortimbrepreservation;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_RegulatorTimbrePreservation, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "y", regulatortimbrepreservation, r)) {
            dp->SaveToDB(kdp_regulatortimbrepreservation, static_cast<int>(regulatortimbrepreservation));
            r = sd_bus_message_append(reply, "y", regulatortimbrepreservation);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_regulatortimbrepreservationrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->regulatortimbrepreservationrange_.min,
        "Max", "y", dp->regulatortimbrepreservationrange_.max);
}

int Dap::property_set_loudnessmanagement(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    int loudnessmanagement;
    if (dp->ReadMsg(reply, "b", loudnessmanagement, r)) {
        if (dp->SetProperty(kbus_LoudnessManagement, "b", loudnessmanagement, error, r)) {
            dp->EmitChange("LoudnessManagement", r);
        }
    }
    return r;
}

int Dap::property_get_loudnessmanagement(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    int loudnessmanagement;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_LoudnessManagement, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "b", loudnessmanagement, r)) {
            dp->SaveToDB(kdp_loudnessmanagement, loudnessmanagement);
            r = sd_bus_message_append(reply, "b", loudnessmanagement);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_set_drcenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t drcenable;
    int r;
    if (dp->ReadMsg(reply, "y", drcenable, r)) {
        if (dp->InRange(dp->drcenablerange_, drcenable, r)) {
            if (dp->SetProperty(kbus_DrcEnable, "y", drcenable, error, r)) {
                dp->EmitChange("DrcEnable", r);
            }
        }
    }
    return r;
}

int Dap::property_get_drcenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    uint8_t drcenable;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_DrcEnable, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "y", drcenable, r)) {
            dp->SaveToDB(kdp_drcenable, static_cast<int>(drcenable));
            r = sd_bus_message_append(reply, "y", drcenable);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_drcenablerange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "y", dp->drcenablerange_.min,
        "Max", "y", dp->drcenablerange_.max);
}

int Dap::property_set_drccut(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    double drccut;
    if (dp->ReadMsg(reply, "d", drccut, r)) {
        if (dp->InRange(dp->drccutrange_, drccut, r)) {
            if (dp->SetProperty(kbus_DrcCut, "d", drccut, error, r)) {
                dp->EmitChange("DrcCut", r);
            }
        }
    }
    return r;
}

int Dap::property_get_drccut(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    double drccut;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_DrcCut, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "d", drccut, r)) {
            dp->SaveToDB(kdp_drccut, drccut);
            r = sd_bus_message_append(reply, "d", drccut);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_drccutrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", dp->drccutrange_.min,
        "Max", "d", dp->drccutrange_.max);
}

int Dap::property_set_drcboost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);
    int r;
    double drcboost;
    if (dp->ReadMsg(reply, "d", drcboost, r)) {
        if (dp->InRange(dp->drcboostrange_, drcboost, r)) {
            if (dp->SetProperty(kbus_DrcBoost, "d", drcboost, error, r)) {
                dp->EmitChange("DrcBoost", r);
            }
        }
    }
    return r;
}

int Dap::property_get_drcboost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    Dap *dp = static_cast<Dap *>(userdata);

    double drcboost;
    bool success = false;
    int r;
    sd_bus_message *m = nullptr;
    if (dp->GetProperty(kbus_DrcBoost, &m, error, r)) {
        if (dp->ReadMsg(m, "v", "d", drcboost, r)) {
            dp->SaveToDB(kdp_drcboost, drcboost);
            r = sd_bus_message_append(reply, "d", drcboost);
        }
    }
    sd_bus_message_unref(m);
    return r;
}

int Dap::property_get_drcboostrange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    Dap *dp = static_cast<Dap *>(userdata);
    ADK_LOG_DEBUG("Dap::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", dp->drcboostrange_.min,
        "Max", "d", dp->drcboostrange_.max);
}
