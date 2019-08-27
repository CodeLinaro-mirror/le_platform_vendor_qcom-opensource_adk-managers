/*
 * Copyright (c) 2018, The Linux Foundation. All rights reserved.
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
 *  @file    Effect-Controller-Equalizer.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_EQUALIZER_H_
#define AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_EQUALIZER_H_

#include <unordered_map>
#include <memory>
#include <vector>
#include <string>
#include <cstdint>
#include "audio-manager.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <mm-audio/pa_qti_effect/pa_qti_effect.h>
#include <mm-audio/pa_qti_effect/pa_qti_effect_equalizer.h>

#ifdef __cplusplus
}
#endif

#define CONTEXT "EffectsControllerEqualizer"
#include <systemdq/sd-bus.h>

#define EQUALIZER_UUID "2698691200164124579377530216521319727"
#define EQUALIZER_DBUS_OBJ_PATH EFFECTS_DBUS_OBJ_PATH"/"EQUALIZER_UUID
#define EQUALIZER_DBUS_IF_NAME AUDIOMANAGER_DBUS_IF_NAME".equalizer"

#define COMMAND_NEXT_EQUILIZER_PRESET_SET "equilizer_next_preset"
#define COMMAND_PREV_EQUILIZER_PRESET_SET "equilizer_prev_preset"
#define COMMAND_EQUILIZER_PRESET_SET "equilizer_set_preset"

#define STATUS_EQUILIZER_PRESET_UPDATED "equilizer_preset_updated"

#define EQ_PRESET_CUSTOM -1
const char keq_enabled[] = "audio.manager.eq_enabled";
const char keq_cur_preset[] = "audio.manager.eq_cur_preset";
const char keq_bands[] = "audio.manager.eq_bands";
const char keq_custom[] = "audio.manager.eq_custom";
class EffectsController;
class Equalizer {
 private:
    int enabled_;
    bool is_offload_;
    bool is_custom_;
    uint32_t cur_preset_;
    uint16_t num_bands_;
    typedef struct _equalizer_band_level {
        int16_t min;
        int16_t max;
    }EqualizerBandLevel;
    EqualizerBandLevel supported_band_level_;  // min_band_,max_band_
    std::vector<int16_t> cur_band_level_;
    std::vector<int32_t> center_frequency_;
    std::vector<int32_t> preset_band_level_;
    /** effect_id maps preset string to its enum value, its initialized in constructor
    */
    std::shared_ptr<EffectsController> effect_controller_;
    std::unordered_map<std::string, uint32_t> effect_id_;
    std::string str_band_level_;
    pa_qti_effect_handle_t sink_effect_handle_;
    static const sd_bus_vtable equalizer_dbus_vtable[];

 public:
    Equalizer(EffectsController* effect_controller);
    int Init();
    void SetPropertiesFromDB();
    int Enable();
    int Disable();
    int SetCurPreset(uint32_t preset);
    int GetCurPreset();
    int GetPresetDetails(uint32_t preset);
    int SetCustomProperty(std::vector<int16_t> custom_band_level);
    int GetProperty();
    int Create();
    int Release();
    int Offload(pa_qti_effect_handle_t effect_handle);
    void AddListeners();
    void HandleNextPreset(const AdkMessage &command);
    void HandlePrevPreset(const AdkMessage &command);
    void HandleSetPreset(const AdkMessage &command);
    void UpdatePresetChange();
#ifdef HAVE_SYSTEMD
    /** D-Bus Controller method handlers */
    static int method_enable(sd_bus_message *bus, void *userdata, sd_bus_error *error);
    static int method_getpresetdetails(sd_bus_message *bus, void *userdata, sd_bus_error *error);
    static int method_setcustomproperty(sd_bus_message *bus, void *userdata, sd_bus_error *error);

    /** D-Bus Controller property handlers */
    static int property_get_enabled(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_set_enabled(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    /** output current preset set
    */
    static int property_get_currentpreset(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    /** it will set current preset
    */
    static int property_set_currentpreset(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    /** property_get_presets it will list all supported presets
    */
    static int property_get_presets(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);  // readonly
    /** property_get_property list all properties like band, frequency, range etc
    */
    static int property_get_property(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);  // readonly

#endif
};
#endif  // AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_EQUALIZER_H_
