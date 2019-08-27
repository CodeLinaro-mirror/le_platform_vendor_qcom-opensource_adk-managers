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
 *  @file    Effect-Controller.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_BASSBOOST_H_
#define AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_BASSBOOST_H_

#include <cstdint>
#include "audio-manager.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <mm-audio/pa_qti_effect/pa_qti_effect.h>
#include <mm-audio/pa_qti_effect/pa_qti_effect_bassboost.h>

#ifdef __cplusplus
}
#endif

#define CONTEXT "EffectsControllerBassboost"
#include <systemdq/sd-bus.h>

#define BASSBOOST_UUID "743083044550518559381340216521319727"
#define BASSBOOST_DBUS_OBJ_PATH EFFECTS_DBUS_OBJ_PATH"/"BASSBOOST_UUID
#define BASSBOOST_DBUS_IF_NAME AUDIOMANAGER_DBUS_IF_NAME".bassboost"

const char kbb_enabled[] = "audio.manager.bb_enabled";
const char kbb_strength[] = "audio.manager.bb_strength";
class EffectsController;

class Bassboost{
 private:
    int enabled_;
    bool is_offload_;
    uint16_t strength_;
    uint16_t min_strength_, max_strength_;
    pa_qti_effect_handle_t sink_effect_handle_;
    std::shared_ptr<EffectsController> effect_controller_;

 public:
    static const sd_bus_vtable bassboost_dbus_vtable[];
    Bassboost(EffectsController*  effect_controller);
    /** Create is called from Init and creates Bassboost effect
    *   and stores effect handle in sink_effect_handle_ before
    */
    int Init();
    void SetPropertiesFromDB();
    int Enable();
    int Disable();
    int SetStrength(uint16_t strength);
    int GetStrength();
    int GetRange();
    int Create();
    int Release();
    /** Release is called from Deinit and it release effect handle
    */
    int Offload(pa_qti_effect_handle_t effect_handle);
#ifdef HAVE_SYSTEMD
    /** D-Bus Controller method handlers
    *   method_enable , enables bassboost effect with given strength
    */
    static int method_enable(sd_bus_message *bus, void *userdata,
                             sd_bus_error *error);

    /** D-Bus Controller property handlers */
    /** property_get_enabled returns bool , true if enabled and false if not
     * enabled. property_set_enabled , enables bassboost effect.
     */
    static int property_get_enabled(sd_bus *bus, const char *path,
                                    const char *interface, const char *property,
                                    sd_bus_message *reply, void *userdata,
                                    sd_bus_error *error);
    static int property_set_enabled(sd_bus *bus, const char *path,
                                    const char *interface, const char *property,
                                    sd_bus_message *reply, void *userdata,
                                    sd_bus_error *error);
    /** property_get_range, get min and max value of supported strength
     */
    static int property_get_range(sd_bus *bus, const char *path,
                                  const char *interface, const char *property,
                                  sd_bus_message *reply, void *userdata,
                                  sd_bus_error *error);  // readonly
    /** property_get_rstrength , current value of strength
     */
    static int property_get_strength(sd_bus *bus, const char *path,
                                     const char *interface,
                                     const char *property,
                                     sd_bus_message *reply, void *userdata,
                                     sd_bus_error *error);
    static int property_set_strength(sd_bus *bus, const char *path,
                                     const char *interface,
                                     const char *property,
                                     sd_bus_message *reply, void *userdata,
                                     sd_bus_error *error);

#endif
};

#endif  // AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_BASSBOOST_H_
