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
 *  @file    Effect-Controller-meloD.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#ifndef AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_MELOD_H_
#define AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_MELOD_H_

#include <cstdint>
#include "audio-manager.h"

#define CONTEXT "EffectsControllermeloD"
#include <systemdq/sd-bus.h>

#define MELOD_UUID "3bb071bf73994f2ebc5e4037ee75a5ff"
#define MELOD_DBUS_OBJ_PATH EFFECTS_DBUS_OBJ_PATH "/" MELOD_UUID
#define MELOD_DBUS_IF_NAME AUDIOMANAGER_DBUS_IF_NAME ".melod"

#define BE_MELOD_IF_NAME "melod.properties.MELOD"
#define BE_MELOD_SERVICE_NAME "melod.properties.MELOD"
#define BE_MELOD_DBUS_OBJ_PATH "melod/properties/MELOD"
#define BE_MELOD_DBUS_IF_NAME "melod.properties"

const char kmd_level[] = "level";
const char kmd_freq[] = "freq";
const char kmd_geqbands[] =
    "audio.manager.md_geqbands";
const char kmd_num_presets[] = "num_presets";
const char kmd_bassmanagementenable[] =
    "audio.manager.md_bassmanagementenable";
const char kmd_bassmanagementsubwooferout[] =
    "audio.manager.md_bassmanagementsubwooferout";
const char kmd_bassmanagementsurroundspeakerleft[] =
    "audio.manager.md_bassmanagementsurroundspeakerleft";
const char kmd_bassmanagementsurroundspeakerright[] =
    "audio.manager.md_bassmanagementsurroundspeakerright";
const char kmd_bassmanagementspksurrheightleft[] =
    "audio.manager.md_bassmanagementspksurrheightleft";
const char kmd_bassmanagementspksurrheightright[] =
    "audio.manager.md_bassmanagementspksurrheightright";
const char kmd_bassmanagementcornerfreqbass[] =
    "audio.manager.md_bassmanagementcornerfreqbass";
const char kmd_bassmanagementcornerfreqbassrange_min[] =
    "audio.manager.md_bassmanagementcornerfreqbassrange_min";
const char kmd_bassmanagementcornerfreqbassrange_max[] =
    "audio.manager.md_bassmanagementcornerfreqbassrange_max";
const char kmd_drcenable[] =
    "audio.manager.md_drcenable";
const char kmd_drcmode[] =
    "audio.manager.md_drcmode";
const char kmd_drcreflevel[] =
    "audio.manager.md_drcreflevel";
const char kmd_drcreflevelrange_min[] =
    "audio.manager.md_drcreflevelrange_min";
const char kmd_drcreflevelrange_max[] =
    "audio.manager.md_drcreflevelrange_max";
const char kmd_matrixenable[] =
    "audio.manager.md_matrixenable";
const char kmd_matrixmode[] =
    "audio.manager.md_matrixmode";
const char kmd_aroundproenable[] =
    "audio.manager.md_aroundproenable";
const char kmd_aroundproeffect[] =
    "audio.manager.md_aroundproeffect";
const char kmd_aroundpromode[] =
    "audio.manager.md_aroundpromode";
const char kmd_btltonectrlenable[] =
    "audio.manager.md_btltonectrlenable";
const char kmd_btltonectrlloudness[] =
    "audio.manager.md_btltonectrlloudness";
const char kmd_btltonectrlloudnessrange_min[] =
    "audio.manager.md_btltonectrlloudnessrange_min";
const char kmd_btltonectrlloudnessrange_max[] =
    "audio.manager.md_btltonectrlloudnessrange_max";
const char kmd_btltonectrlbass[] =
    "audio.manager.md_btltonectrlbass";
const char kmd_btltonectrlbassrange_min[] =
    "audio.manager.md_btltonectrlbassrange_min";
const char kmd_btltonectrlbassrange_max[] =
    "audio.manager.md_btltonectrlbassrange_max";
const char kmd_btltonectrltreble[] =
    "audio.manager.md_btltonectrltreble";
const char kmd_btltonectrltreblerange_min[] =
    "audio.manager.md_btltonectrltreblerange_min";
const char kmd_btltonectrltreblerange_max[] =
    "audio.manager.md_btltonectrltreblerange_max";
const char kmd_geqenable[] =
    "audio.manager.md_geqenable";
const char kmd_geqcurrentpreset[] =
    "audio.manager.md_geqcurrentpreset";
const char kmd_geqpresets[] =
    "audio.manager.md_geqpresets";
const char kmd_geqcenterfreq[] =
    "audio.manager.md_geqcenterfreq";
const char kmd_geqbandlevels[] =
    "audio.manager.md_geqbandlevels";
const char kmd_geqbandlevelsrange_min[] =
    "audio.manager.md_geqbandlevelsrange_min";
const char kmd_geqbandlevelsrange_max[] =
    "audio.manager.md_geqbandlevelsrange_max";
const char kmd_xoverfilterenable[] =
    "audio.manager.md_xoverfilterenable";
const char kmd_multibandlimiterenable[] =
    "audio.manager.md_multibandlimiterenable";
const char kmd_voiceplusenable[] =
    "audio.manager.md_voiceplusenable";
const char kmd_voicepluseffect[] =
    "audio.manager.md_voicepluseffect";
const char kmd_bassplusenable[] =
    "audio.manager.md_bassplusenable";
const char kmd_bassplusstrength[] =
    "audio.manager.md_bassplusstrength";
const char kmd_bassplusstrengthrange_min[] =
    "audio.manager.md_bassplusstrengthrange_min";
const char kmd_bassplusstrengthrange_max[] =
    "audio.manager.md_bassplusstrengthrange_max";
const char kmd_bassplusharmonics[] =
    "audio.manager.md_bassplusharmonics";
const char kmd_bassplusharmonicsrange_min[] =
    "audio.manager.md_bassplusharmonicsrange_min";
const char kmd_bassplusharmonicsrange_max[] =
    "audio.manager.md_bassplusharmonicsrange_max";
const char kmd_peqenable[] =
    "audio.manager.md_peqenable";

class EffectsController;

class meloD {
 private:
    EffectsController *effect_controller_;
    sd_bus *bus_md_;
    int num_bands_;
    int num_presets_;
    std::vector<std::vector<int16_t>> geqpresetsfreq_;
    std::vector<std::vector<int16_t>> geqpresetslevel_;
    std::string sufix_level{".level"};
    std::string prefix_level{"audio.manager.md_band_level."};
    std::string sufix_freq{".freq"};
    std::string prefix_freq{"audio.manager.md_band_freq."};
    std::string sufix_presets{".presets"};
    std::string prefix_presets{"audio.manager.md_num_presets."};
    std::string sufix_presetsfreq{".presetfreq"};
    std::string prefix_presetsfreq{"audio.manager.md_num_presets."};
    std::string sufix_presetslevel{".presets"};
    std::string prefix_presetslevel{"audio.manager.md_num_presets."};
    struct range_int16 {
        int16_t min;
        int16_t max;
    };
    range_int16 bassmanagementcornerfreqbassrange_;
    range_int16 drcreflevelrange_;
    range_int16 btltonectrlloudnessrange_;
    range_int16 btltonectrlbassrange_;
    range_int16 btltonectrltreblerange_;
    std::vector<std::string> geqpresets_;
    std::vector<int16_t> geqcenterfreq_;
    std::vector<int16_t> geqbandlevels_;
    range_int16 geqbandlevelsrange_;
    range_int16 bassplusstrengthrange_;
    range_int16 bassplusharmonicsrange_;

 public:
    static const sd_bus_vtable melod_dbus_vtable[];
    meloD(EffectsController *effect_controller);
    int Init();
    void SetPropertiesFromDB();
    int GetGEQBands();
    template <typename T>
    void SaveToDB(const char key[], T value);
    template <typename T>
    bool LoadFromDB(const char key[], T &value);
    template <typename T>
    bool SetProperty(const char property_name[], const char sig[], T value);
    void EmitChange(const char property_name[]);
    bool GetProperty(const char property_name[], sd_bus_message *m);
    bool InRange(range_int16 range, int16_t value);
    template <typename T>
    bool ReadMsg(sd_bus_message *m, const char sigv[], const char sig[], T &value);
    template <typename T>
    bool ReadMsg(sd_bus_message *m, const char sig[], T &value);

    int GetGEQCenterFreq();
    int SetGEQCenterFreq(std::vector<int16_t> geqcenterfreq);
    int GetGEQBandLevels();
    int SetGEQBandLevels(std::vector<int16_t> geqbandlevels);

#ifdef HAVE_SYSTEMD
    static int property_get_geqbands(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_bassmanagementenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_bassmanagementenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_bassmanagementsubwooferout(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_bassmanagementsubwooferout(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_bassmanagementsurroundspeakerleft(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_bassmanagementsurroundspeakerleft(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_bassmanagementsurroundspeakerright(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_bassmanagementsurroundspeakerright(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_bassmanagementspksurrheightleft(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_bassmanagementspksurrheightleft(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_bassmanagementspksurrheightright(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_bassmanagementspksurrheightright(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_bassmanagementcornerfreqbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_bassmanagementcornerfreqbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_bassmanagementcornerfreqbassrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_drcenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_drcenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_drcmode(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_drcmode(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_drcreflevel(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_drcreflevel(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_drcreflevelrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_matrixenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_matrixenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_matrixmode(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_matrixmode(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_aroundproenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_aroundproenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_aroundproeffect(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_aroundproeffect(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_aroundpromode(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_aroundpromode(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_btltonectrlenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_btltonectrlenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_btltonectrlloudness(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_btltonectrlloudness(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_btltonectrlloudnessrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_btltonectrlbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_btltonectrlbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_btltonectrlbassrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_btltonectrltreble(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_btltonectrltreble(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_btltonectrltreblerange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_geqenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_geqenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_geqcurrentpreset(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_geqcurrentpreset(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_geqpresets(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_geqcenterfreq(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_set_geqcenterfreq(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_geqbandlevels(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_set_geqbandlevels(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_geqbandlevelsrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_xoverfilterenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_xoverfilterenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_multibandlimiterenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_multibandlimiterenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_voiceplusenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_voiceplusenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_voicepluseffect(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_voicepluseffect(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_bassplusenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_bassplusenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_bassplusstrength(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_bassplusstrength(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_bassplusstrengthrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_bassplusharmonics(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_bassplusharmonics(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_bassplusharmonicsrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_peqenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_peqenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
#endif
};

#endif  // AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_MELOD_H_
