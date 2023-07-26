/*
 * Copyright (c) 2018-2020, The Linux Foundation. All rights reserved.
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
 *  @file    Effect-Controller-PresetReverb.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_PRESETREVERB_H_
#define AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_PRESETREVERB_H_

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>

#include "audio-manager.h"
#ifdef __cplusplus
extern "C" {
#endif

#include <mm-audio/pa_qti_effect/pa_qti_effect.h>
#include <mm-audio/pa_qti_effect/pa_qti_effect_presetreverb.h>

#ifdef __cplusplus
}
#endif

#define CONTEXT "EffectsControllerPresetReverb"
#include <systemd/sd-bus.h>

const char kPresetReverbUuid[] = "28550051741838317939398820216521319727";
const char kPresetReverbDbusObjPath[] =
    "/com/qualcomm/qti/adk/audiomanager/effects/28550051741838317939398820216521319727";
const char kPresetReverbDbusIfName[] = "com.qualcomm.qti.adk.audiomanager.presetreverb";

#define COMMAND_NEXT_REVERB_PRESET_SET "reverb_next_preset"
#define COMMAND_PREV_REVERB_PRESET_SET "reverb_prev_preset"
#define COMMAND_REVERB_PRESET_SET "reverb_set_preset"

#define STATUS_REVERB_PRESET_UPDATED "reverb_preset_updated"

const char kpr_cur_preset[] = "audio.manager.pr_cur_preset";
class EffectsController;

class PresetReverb {
 private:
    std::unordered_map<std::string, uint32_t> effect_id_;
    int enabled_;
    uint32_t cur_preset_;
    pa_qti_effect_handle_t sink_effect_handle_;
    std::shared_ptr<EffectsController> effect_controller_;
    static const sd_bus_vtable presetreverb_dbus_vtable[];

 public:
    explicit PresetReverb(EffectsController *effect_controller);
    int Init();
    void SetPropertiesFromDB();
    int Create();
    int Release();
    int Enable();
    int Disable();
    int SetCurPreset(uint32_t preset);
    int GetCurPreset();
    int GetPresetList();
    void AddListeners();
    void HandleNextPreset(const AdkMessage &command);
    void HandlePrevPreset(const AdkMessage &command);
    void HandleSetPreset(const AdkMessage &command);
    void UpdatePresetChange();

    /** D-Bus Controller property handlers */

    static int property_get_currentpreset(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_set_currentpreset(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);

    static int property_get_presets(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);  // readonly
};
#endif  // AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_PRESETREVERB_H_
