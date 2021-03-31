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

/*************************************************************
 *  @file    Effect-Controller-audiosphere.cc
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    This code provide sdbus interface for audio-manager.
 *    Audio-manager can call audiosphere dbus method/properties using
 *    these wrappers.
 ***************************************************************/


#include <iostream>
#include <mutex>
#include <tuple>

#include "adk/log.h"
#include "effect-controller.h"

const sd_bus_vtable AudioSphere::audiosphere_dbus_vtable_[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_WRITABLE_PROPERTY("Strength", "i",
        AudioSphere::PropertyGetStrength,
        AudioSphere::PropertySetStrength, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("StrengthRange", "a{sv}",
        AudioSphere::PropertyGetStrengthRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_VTABLE_END
};

AudioSphere::AudioSphere(EffectsController *effect_controller)
: effect_controller_{effect_controller} {

    // Set the default values for the properties
    strength_ = 4;
    strength_range_.min = 0;
    strength_range_.max = 1000;
}

void AudioSphere::EmitChange(const char property_name[], int &r) {
    if (effect_controller_->GetDbusConn()) {
        r = sd_bus_emit_properties_changed(effect_controller_->GetDbusConn(),
            kAudioSphereDbusObjPath,
            kAudioSphereDbusIfName, property_name,
            NULL);
        if (r < 0) {
            ADK_LOG_ERROR("AudioSphere::%s, Failed to emit for property %s, error %d - %s",
                __func__, property_name, r, strerror(-r));
        }
    }
}

int AudioSphere::Init() {
    ADK_LOG_DEBUG("Line %d %s", __LINE__, __func__);
    // registering vtable with bus
    int r = 0;

    if (effect_controller_->GetDbusConn()) {
        r = sd_bus_add_object_vtable(effect_controller_->GetDbusConn(), NULL,
            kAudioSphereDbusObjPath,  // object path
            kAudioSphereDbusIfName,   // interface name
            audiosphere_dbus_vtable_, this);

        if (r < 0) {
            ADK_LOG_ERROR("Line %d AudioSphere::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("VTable creation failed\n ");
            return r;
        }
        ADK_LOG_DEBUG("AudioSphere::%s VTable creation success \n", __func__);
        InitPropertiesFromDB();
        r = sd_bus_emit_object_added(effect_controller_->GetDbusConn(), kAudioSphereDbusObjPath);
        if (r < 0) {
            ADK_LOG_ERROR("Line %d AudioSphere::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("Object added emission failed\n ");
        }
    }
    return r;
}

void AudioSphere::InitPropertiesFromDB() {
    int value_int;
    if (effect_controller_->LoadFromDB(kAudioSphereStrength, value_int)) {
        if (effect_controller_->InRange(strength_range_, value_int) == 0) {
            strength_ = static_cast<uint8_t>(value_int);
        }
    }
}

int AudioSphere::PropertyGetStrength(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("AudioSphere::%s\n", __func__);
    AudioSphere *asp = static_cast<AudioSphere *>(userdata);

    return sd_bus_message_append(reply, "i", asp->strength_);
}

int AudioSphere::PropertySetStrength(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("AudioSphere::%s\n", __func__);
    AudioSphere *asp = static_cast<AudioSphere *>(userdata);

    int8_t strength;
    int r = 0;
    r = sd_bus_message_read(reply, "i", &strength);
    if (r < 0) {
        return r;
    }
    if (asp->effect_controller_->InRange(asp->strength_range_, strength) == 0) {
        asp->effect_controller_->SaveToDB(kAudioSphereStrength, static_cast<int>(strength));
        asp->strength_ = strength;
        asp->EmitChange("Strength", r);
    }
    return r;
}

int AudioSphere::PropertyGetStrengthRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("AudioSphere::%s\n", __func__);
    AudioSphere *asp = static_cast<AudioSphere *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", asp->strength_range_.min,
        "Max", "i", asp->strength_range_.max);
}
