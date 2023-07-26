/*
 * Copyright (c) 2021, The Linux Foundation. All rights reserved.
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
 *  @file    Effect-Controller-audiosphere.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    This code provide sdbus interface for audio-manager.
 *    Audio-manager can call audiosphere dbus method/properties using
 *    these wrappers.
 ***************************************************************/

#ifndef AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_AUDIOSPHERE_H_
#define AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_AUDIOSPHERE_H_

#include <systemd/sd-bus.h>

#include <cstdint>

const char kAudioSphereUuid[] = "4847e2759eac48c7bf700a1e4f3975d4";
const char kAudioSphereDbusIfName[] = "com.qualcomm.qti.adk.audiomanager.audiosphere";
const char kAudioSphereDbusObjPath[] = "/com/qualcomm/qti/adk/audiomanager/effects/4847e2759eac48c7bf700a1e4f3975d4";

// Database keys
const char kAudioSphereStrength[] =
    "audio.manager.audiosphere_strength";

class EffectsController;

class AudioSphere
{
private:
    EffectsController *effect_controller_;
    static const sd_bus_vtable audiosphere_dbus_vtable_[];

    struct range_int32 {
        int32_t min;
        int32_t max;
    };

    // Member variables to store AudioSphere properties
    int32_t strength_;
    range_int32 strength_range_;

    // Member functions
    void InitPropertiesFromDB();
    void EmitChange(const char property_name[], int &r);

    static int PropertyGetStrength(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetStrength(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetStrengthRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
public:
    AudioSphere();

    explicit AudioSphere(EffectsController *effect_controller);
    int Init();



};

#endif  // AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_AUDIOSPHERE_H_