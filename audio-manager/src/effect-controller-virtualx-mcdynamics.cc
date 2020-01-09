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
/*************************************************************
 *  @file    effect-controller-virtualx-mcdynamics.cc
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    This code provide sdbus interface for audio-manager.
 *    Audio-manager can call VirtualX MCDynamics dbus method/properties using
 *    these wrappers.
 ***************************************************************/
#include <iostream>
#include <mutex>
#include <tuple>

#include "adk/log.h"
#include "effect-controller.h"

std::mutex pa6;
const sd_bus_vtable VirtualXMCDynamics::virtualx_mcdynamics_dbus_vtable_[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_PROPERTY("MbhlIoModeRange", "a{sv}",
        VirtualXMCDynamics::PropertyGetMbhlIoModeRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("MbhlIoMode", "u",
        VirtualXMCDynamics::PropertyGetMbhlIoMode,
        VirtualXMCDynamics::PropertySetMbhlIoMode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlMVolEnable", "b",
        VirtualXMCDynamics::PropertyGetMbhlMVolEnable,
        VirtualXMCDynamics::PropertySetMbhlMVolEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlMVolRange", "a{sv}",
        VirtualXMCDynamics::PropertyGetMbhlMVolRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("MbhlMVol", "u",
        VirtualXMCDynamics::PropertyGetMbhlMVol,
        VirtualXMCDynamics::PropertySetMbhlMVol, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlMVolMute", "b",
        VirtualXMCDynamics::PropertyGetMbhlMVolMute,
        VirtualXMCDynamics::PropertySetMbhlMVolMute, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MbhlEnable", "b",
        VirtualXMCDynamics::PropertyGetMbhlEnable,
        VirtualXMCDynamics::PropertySetMbhlEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlOutputGainRange", "a{sv}",
        VirtualXMCDynamics::PropertyGetMbhlOutputGainRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("MbhlOutputGain", "d",
        VirtualXMCDynamics::PropertyGetMbhlOutputGain,
        VirtualXMCDynamics::PropertySetMbhlOutputGain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlAntiClipRange", "a{sv}",
        VirtualXMCDynamics::PropertyGetMbhlAntiClipRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("MbhlAntiClip", "d",
        VirtualXMCDynamics::PropertyGetMbhlAntiClip,
        VirtualXMCDynamics::PropertySetMbhlAntiClip, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlCompAttacksRange", "a{sv}",
        VirtualXMCDynamics::PropertyGetMbhlCompAttacksRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("MbhlCompAttacks", "u",
        VirtualXMCDynamics::PropertyGetMbhlCompAttacks,
        VirtualXMCDynamics::PropertySetMbhlCompAttacks, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlLowCompDecayRange", "a{sv}",
        VirtualXMCDynamics::PropertyGetMbhlLowCompDecayRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("MbhlLowCompDecay", "u",
        VirtualXMCDynamics::PropertyGetMbhlLowCompDecay,
        VirtualXMCDynamics::PropertySetMbhlLowCompDecay, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlMidCompDecayRange", "a{sv}",
        VirtualXMCDynamics::PropertyGetMbhlMidCompDecayRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("MbhlMidCompDecay", "u",
        VirtualXMCDynamics::PropertyGetMbhlMidCompDecay,
        VirtualXMCDynamics::PropertySetMbhlMidCompDecay, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlHighCompDecayRange", "a{sv}",
        VirtualXMCDynamics::PropertyGetMbhlHighCompDecayRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("MbhlHighCompDecay", "u",
        VirtualXMCDynamics::PropertyGetMbhlHighCompDecay,
        VirtualXMCDynamics::PropertySetMbhlHighCompDecay, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlCompRatioRange", "a{sv}",
        VirtualXMCDynamics::PropertyGetMbhlCompRatioRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("MbhlCompRatio", "d",
        VirtualXMCDynamics::PropertyGetMbhlCompRatio,
        VirtualXMCDynamics::PropertySetMbhlCompRatio, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlModeRange", "a{sv}",
        VirtualXMCDynamics::PropertyGetMbhlModeRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("MbhlMode", "u",
        VirtualXMCDynamics::PropertyGetMbhlMode,
        VirtualXMCDynamics::PropertySetMbhlMode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlBoostRange", "a{sv}",
        VirtualXMCDynamics::PropertyGetMbhlBoostRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("MbhlBoost", "d",
        VirtualXMCDynamics::PropertyGetMbhlBoost,
        VirtualXMCDynamics::PropertySetMbhlBoost, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlLowCrossRange", "a{sv}",
        VirtualXMCDynamics::PropertyGetMbhlLowCrossRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("MbhlLowCross", "u",
        VirtualXMCDynamics::PropertyGetMbhlLowCross,
        VirtualXMCDynamics::PropertySetMbhlLowCross, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlMidCrossRange", "a{sv}",
        VirtualXMCDynamics::PropertyGetMbhlMidCrossRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("MbhlMidCross", "u",
        VirtualXMCDynamics::PropertyGetMbhlMidCross,
        VirtualXMCDynamics::PropertySetMbhlMidCross, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlLowCompThreshRange", "a{sv}",
        VirtualXMCDynamics::PropertyGetMbhlLowCompThreshRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("MbhlLowCompThresh", "d",
        VirtualXMCDynamics::PropertyGetMbhlLowCompThresh,
        VirtualXMCDynamics::PropertySetMbhlLowCompThresh, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlMidCompThreshRange", "a{sv}",
        VirtualXMCDynamics::PropertyGetMbhlMidCompThreshRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("MbhlMidCompThresh", "d",
        VirtualXMCDynamics::PropertyGetMbhlMidCompThresh,
        VirtualXMCDynamics::PropertySetMbhlMidCompThresh, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlHighCompThreshRange", "a{sv}",
        VirtualXMCDynamics::PropertyGetMbhlHighCompThreshRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("MbhlHighCompThresh", "d",
        VirtualXMCDynamics::PropertyGetMbhlHighCompThresh,
        VirtualXMCDynamics::PropertySetMbhlHighCompThresh, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("MbhlCompMakeUpGainRange", "a{sv}",
        VirtualXMCDynamics::PropertyGetMbhlCompMakeUpGainRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("MbhlCompMakeUpGain", "d",
        VirtualXMCDynamics::PropertyGetMbhlCompMakeUpGain,
        VirtualXMCDynamics::PropertySetMbhlCompMakeUpGain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("SoundXAppFrtMcdynLowCrossRange", "a{sv}",
        VirtualXMCDynamics::PropertyGetSoundXAppFrtMcdynLowCrossRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("SoundXAppFrtMcdynLowCross", "d",
        VirtualXMCDynamics::PropertyGetSoundXAppFrtMcdynLowCross,
        VirtualXMCDynamics::PropertySetSoundXAppFrtMcdynLowCross, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("SoundXAppFrtMcdynMidCrossRange", "a{sv}",
        VirtualXMCDynamics::PropertyGetSoundXAppFrtMcdynMidCrossRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("SoundXAppFrtMcdynMidCross", "d",
        VirtualXMCDynamics::PropertyGetSoundXAppFrtMcdynMidCross,
        VirtualXMCDynamics::PropertySetSoundXAppFrtMcdynMidCross, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_VTABLE_END};

VirtualXMCDynamics::VirtualXMCDynamics(EffectsController *effect_controller)
    : effect_controller_{effect_controller} {
    ADK_LOG_DEBUG("Line %d %s", __LINE__, __func__);

    // Set default values for all dbus properties
    mbhl_io_mode_range_.min = 0;
    mbhl_io_mode_range_.max = 5;
    mbhl_io_mode_ = 0;
    mbhl_mvol_enable_ = 1;
    mbhl_mvol_range_.min = 0;
    mbhl_mvol_range_.max = 100;
    mbhl_mvol_ = 20;
    mbhl_mvol_mute_ = 0;
    mbhl_enable_ = 1;
    mbhl_output_gain_range_.min = 0;
    mbhl_output_gain_range_.max = 1;
    mbhl_output_gain_ = 1;
    mbhl_anti_clip_range_.min = 0;
    mbhl_anti_clip_range_.max = 1;
    mbhl_anti_clip_ = 0.1999878;
    mbhl_comp_attacks_range_.min = 0;
    mbhl_comp_attacks_range_.max = 100;
    mbhl_comp_attacks_ = 5;
    mbhl_low_comp_decay_range_.min = 100;
    mbhl_low_comp_decay_range_.max = 2000;
    mbhl_low_comp_decay_ = 1000;
    mbhl_mid_comp_decay_range_.min = 100;
    mbhl_mid_comp_decay_range_.max = 2000;
    mbhl_mid_comp_decay_ = 500;
    mbhl_high_comp_decay_range_.min = 100;
    mbhl_high_comp_decay_range_.max = 2000;
    mbhl_high_comp_decay_ = 200;
    mbhl_comp_ratio_range_.min = 1;
    mbhl_comp_ratio_range_.max = 20;
    mbhl_comp_ratio_ = 4;
    mbhl_mode_range_.min = 0;
    mbhl_mode_range_.max = 3;
    mbhl_mode_ = 0;
    mbhl_boost_range_.min = 0.00025;
    mbhl_boost_range_.max = 4000;
    mbhl_boost_ = 31.62;
    mbhl_low_cross_range_.min = 0;
    mbhl_low_cross_range_.max = 16;
    mbhl_low_cross_ = 7;
    mbhl_mid_cross_range_.min = 0;
    mbhl_mid_cross_range_.max = 9;
    mbhl_mid_cross_ = 6;
    mbhl_low_comp_thresh_range_.min = 0.000065;
    mbhl_low_comp_thresh_range_.max = 1;
    mbhl_low_comp_thresh_ = 0.125;
    mbhl_mid_comp_thresh_range_.min = 0.000065;
    mbhl_mid_comp_thresh_range_.max = 1;
    mbhl_mid_comp_thresh_ = 0.125;
    mbhl_high_comp_thresh_range_.min = 0.000065;
    mbhl_high_comp_thresh_range_.max = 1;
    mbhl_high_comp_thresh_ = 0.125;
    mbhl_comp_make_up_gain_range_.min = 1;
    mbhl_comp_make_up_gain_range_.max = 8;
    mbhl_comp_make_up_gain_ = 1;
    sound_xapp_frt_mcdyn_low_cross_range_.min = 40;
    sound_xapp_frt_mcdyn_low_cross_range_.max = 600;
    sound_xapp_frt_mcdyn_low_cross_ = 300;
    sound_xapp_frt_mcdyn_mid_cross_range_.min = 800;
    sound_xapp_frt_mcdyn_mid_cross_range_.max = 10000;
    sound_xapp_frt_mcdyn_mid_cross_ = 5000;
}
void VirtualXMCDynamics::EmitChange(const char property_name[], int &r) {
    if (effect_controller_->GetDbusConn()) {
        r = sd_bus_emit_properties_changed(effect_controller_->GetDbusConn(),
            kVirtualXMCDynamicsDbusObjPath,
            kVirtualXMCDynamicsDbusIfName, property_name,
            NULL);
        if (r < 0) {
            ADK_LOG_ERROR("VirtualXMCDynamics::%s, Failed to emit for property %s, error %d - %s",
                __func__, property_name, r, strerror(-r));
        }
    }
}

int VirtualXMCDynamics::Init() {
    ADK_LOG_DEBUG("Line %d %s", __LINE__, __func__);
    // registering vtable with bus
    int r = 0;

    if (effect_controller_->GetDbusConn()) {
        int r = sd_bus_add_object_vtable(
            effect_controller_->GetDbusConn(), NULL,
            kVirtualXMCDynamicsDbusObjPath,  // object path
            kVirtualXMCDynamicsDbusIfName,   // interface name
            virtualx_mcdynamics_dbus_vtable_, this);

        if (r < 0) {
            ADK_LOG_ERROR("Line %d VirtualXMCDynamics::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("VTable creation failed\n ");
            return r;
        }
        ADK_LOG_DEBUG("VirtualXMCDynamics::%s VTable creation success \n",
            __func__);
        InitPropertiesFromDB();
        r = sd_bus_emit_object_added(effect_controller_->GetDbusConn(), kVirtualXMCDynamicsDbusObjPath);
        if (r < 0) {
            ADK_LOG_ERROR("Line %d VirtualXMCDynamics::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("Object added emission failed\n ");
        }
    }
    return r;
}

void VirtualXMCDynamics::InitPropertiesFromDB() {
    int value_int;
    double value_double;
    bool value_bool;
    int r;

    if (effect_controller_->LoadFromDB(kVmMbhlIoMode, value_int)) {
        if (effect_controller_->InRange(mbhl_io_mode_range_, value_int) == 0) {
            mbhl_io_mode_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVmMbhlMVolEnable, value_bool)) {
        mbhl_mvol_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVmMbhlMVol, value_int)) {
        if (effect_controller_->InRange(mbhl_mvol_range_, value_int) == 0) {
            mbhl_mvol_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVmMbhlMVolMute, value_bool)) {
        mbhl_mvol_mute_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVmMbhlEnable, value_bool)) {
        mbhl_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVmMbhlOutputGain, value_double)) {
        if (effect_controller_->InRange(mbhl_output_gain_range_, value_double) == 0) {
            mbhl_output_gain_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVmMbhlAntiClip, value_double)) {
        if (effect_controller_->InRange(mbhl_anti_clip_range_, value_double) == 0) {
            mbhl_anti_clip_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVmMbhlCompAttacks, value_int)) {
        if (effect_controller_->InRange(mbhl_comp_attacks_range_, value_int) == 0) {
            mbhl_comp_attacks_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVmMbhlLowCompDecay, value_int)) {
        if (effect_controller_->InRange(mbhl_low_comp_decay_range_, value_int) == 0) {
            mbhl_low_comp_decay_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVmMbhlMidCompDecay, value_int)) {
        if (effect_controller_->InRange(mbhl_mid_comp_decay_range_, value_int) == 0) {
            mbhl_mid_comp_decay_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVmMbhlHighCompDecay, value_int)) {
        if (effect_controller_->InRange(mbhl_high_comp_decay_range_, value_int) == 0) {
            mbhl_high_comp_decay_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVmMbhlCompRatio, value_double)) {
        if (effect_controller_->InRange(mbhl_comp_ratio_range_, value_double) == 0) {
            mbhl_comp_ratio_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVmMbhlMode, value_int)) {
        if (effect_controller_->InRange(mbhl_mode_range_, value_int) == 0) {
            mbhl_mode_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVmMbhlBoost, value_double)) {
        if (effect_controller_->InRange(mbhl_boost_range_, value_double) == 0) {
            mbhl_boost_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVmMbhlLowCross, value_int)) {
        if (effect_controller_->InRange(mbhl_low_cross_range_, value_int) == 0) {
            mbhl_low_cross_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVmMbhlMidCross, value_int)) {
        if (effect_controller_->InRange(mbhl_mid_cross_range_, value_int) == 0) {
            mbhl_mid_cross_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVmMbhlLowCompThresh, value_double)) {
        if (effect_controller_->InRange(mbhl_low_comp_thresh_range_, value_double) == 0) {
            mbhl_low_comp_thresh_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVmMbhlMidCompThresh, value_double)) {
        if (effect_controller_->InRange(mbhl_mid_comp_thresh_range_, value_double) == 0) {
            mbhl_mid_comp_thresh_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVmMbhlHighCompThresh, value_double)) {
        if (effect_controller_->InRange(mbhl_high_comp_thresh_range_, value_double) == 0) {
            mbhl_high_comp_thresh_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVmMbhlCompMakeUpGain, value_double)) {
        if (effect_controller_->InRange(mbhl_comp_make_up_gain_range_, value_double) == 0) {
            mbhl_comp_make_up_gain_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVmSoundXAppFrtMcdynLowCross, value_double)) {
        if (effect_controller_->InRange(sound_xapp_frt_mcdyn_low_cross_range_, value_double) == 0) {
            sound_xapp_frt_mcdyn_low_cross_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVmSoundXAppFrtMcdynMidCross, value_double)) {
        if (effect_controller_->InRange(sound_xapp_frt_mcdyn_mid_cross_range_, value_double) == 0) {
            sound_xapp_frt_mcdyn_mid_cross_ = value_double;
        }
    }
}

int VirtualXMCDynamics::PropertyGetMbhlIoModeRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vm->mbhl_io_mode_range_.min,
        "Max", "u", vm->mbhl_io_mode_range_.max);
}

int VirtualXMCDynamics::PropertyGetMbhlIoMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "u", vm->mbhl_io_mode_);
}

int VirtualXMCDynamics::PropertySetMbhlIoMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    uint32_t mbhl_io_mode;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &mbhl_io_mode);
    if (r < 0) {
        return r;
    }
    if (vm->effect_controller_->InRange(vm->mbhl_io_mode_range_, mbhl_io_mode) == 0) {
        vm->effect_controller_->SaveToDB(kVmMbhlIoMode, static_cast<int>(mbhl_io_mode));
        vm->mbhl_io_mode_ = mbhl_io_mode;
        vm->EmitChange("MbhlIoMode", r);
    }
    return r;
}
int VirtualXMCDynamics::PropertyGetMbhlMVolEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "b", vm->mbhl_mvol_enable_);
}

int VirtualXMCDynamics::PropertySetMbhlMVolEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    uint32_t mbhl_mvol_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &mbhl_mvol_enable);
    if (r < 0) {
        return r;
    }
    vm->effect_controller_->SaveToDB(kVmMbhlMVolEnable, static_cast<bool>(mbhl_mvol_enable));
    vm->mbhl_mvol_enable_ = mbhl_mvol_enable;
    vm->EmitChange("MbhlMVolEnable", r);
    return r;
}
int VirtualXMCDynamics::PropertyGetMbhlMVolRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vm->mbhl_mvol_range_.min,
        "Max", "u", vm->mbhl_mvol_range_.max);
}

int VirtualXMCDynamics::PropertyGetMbhlMVol(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "u", vm->mbhl_mvol_);
}

int VirtualXMCDynamics::PropertySetMbhlMVol(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    uint32_t mbhl_mvol;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &mbhl_mvol);
    if (r < 0) {
        return r;
    }
    if (vm->effect_controller_->InRange(vm->mbhl_mvol_range_, mbhl_mvol) == 0) {
        vm->effect_controller_->SaveToDB(kVmMbhlMVol, static_cast<int>(mbhl_mvol));
        vm->mbhl_mvol_ = mbhl_mvol;
        vm->EmitChange("MbhlMVol", r);
    }
    return r;
}
int VirtualXMCDynamics::PropertyGetMbhlMVolMute(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "b", vm->mbhl_mvol_mute_);
}

int VirtualXMCDynamics::PropertySetMbhlMVolMute(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    uint32_t mbhl_mvol_mute;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &mbhl_mvol_mute);
    if (r < 0) {
        return r;
    }
    vm->effect_controller_->SaveToDB(kVmMbhlMVolMute, static_cast<bool>(mbhl_mvol_mute));
    vm->mbhl_mvol_mute_ = mbhl_mvol_mute;
    vm->EmitChange("MbhlMVolMute", r);
    return r;
}
int VirtualXMCDynamics::PropertyGetMbhlEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "b", vm->mbhl_enable_);
}

int VirtualXMCDynamics::PropertySetMbhlEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    uint32_t mbhl_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &mbhl_enable);
    if (r < 0) {
        return r;
    }
    vm->effect_controller_->SaveToDB(kVmMbhlEnable, static_cast<bool>(mbhl_enable));
    vm->mbhl_enable_ = mbhl_enable;
    vm->EmitChange("MbhlEnable", r);
    return r;
}
int VirtualXMCDynamics::PropertyGetMbhlOutputGainRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->mbhl_output_gain_range_.min,
        "Max", "d", vm->mbhl_output_gain_range_.max);
}

int VirtualXMCDynamics::PropertyGetMbhlOutputGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "d", vm->mbhl_output_gain_);
}

int VirtualXMCDynamics::PropertySetMbhlOutputGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    double mbhl_output_gain;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &mbhl_output_gain);
    if (r < 0) {
        return r;
    }
    if (vm->effect_controller_->InRange(vm->mbhl_output_gain_range_, mbhl_output_gain) == 0) {
        vm->effect_controller_->SaveToDB(kVmMbhlOutputGain, static_cast<double>(mbhl_output_gain));
        vm->mbhl_output_gain_ = mbhl_output_gain;
        vm->EmitChange("MbhlOutputGain", r);
    }
    return r;
}
int VirtualXMCDynamics::PropertyGetMbhlAntiClipRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->mbhl_anti_clip_range_.min,
        "Max", "d", vm->mbhl_anti_clip_range_.max);
}

int VirtualXMCDynamics::PropertyGetMbhlAntiClip(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "d", vm->mbhl_anti_clip_);
}

int VirtualXMCDynamics::PropertySetMbhlAntiClip(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    double mbhl_anti_clip;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &mbhl_anti_clip);
    if (r < 0) {
        return r;
    }
    if (vm->effect_controller_->InRange(vm->mbhl_anti_clip_range_, mbhl_anti_clip) == 0) {
        vm->effect_controller_->SaveToDB(kVmMbhlAntiClip, static_cast<double>(mbhl_anti_clip));
        vm->mbhl_anti_clip_ = mbhl_anti_clip;
        vm->EmitChange("MbhlAntiClip", r);
    }
    return r;
}
int VirtualXMCDynamics::PropertyGetMbhlCompAttacksRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vm->mbhl_comp_attacks_range_.min,
        "Max", "u", vm->mbhl_comp_attacks_range_.max);
}

int VirtualXMCDynamics::PropertyGetMbhlCompAttacks(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "u", vm->mbhl_comp_attacks_);
}

int VirtualXMCDynamics::PropertySetMbhlCompAttacks(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    uint32_t mbhl_comp_attacks;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &mbhl_comp_attacks);
    if (r < 0) {
        return r;
    }
    if (vm->effect_controller_->InRange(vm->mbhl_comp_attacks_range_, mbhl_comp_attacks) == 0) {
        vm->effect_controller_->SaveToDB(kVmMbhlCompAttacks, static_cast<int>(mbhl_comp_attacks));
        vm->mbhl_comp_attacks_ = mbhl_comp_attacks;
        vm->EmitChange("MbhlCompAttacks", r);
    }
    return r;
}
int VirtualXMCDynamics::PropertyGetMbhlLowCompDecayRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vm->mbhl_low_comp_decay_range_.min,
        "Max", "u", vm->mbhl_low_comp_decay_range_.max);
}

int VirtualXMCDynamics::PropertyGetMbhlLowCompDecay(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "u", vm->mbhl_low_comp_decay_);
}

int VirtualXMCDynamics::PropertySetMbhlLowCompDecay(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    uint32_t mbhl_low_comp_decay;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &mbhl_low_comp_decay);
    if (r < 0) {
        return r;
    }
    if (vm->effect_controller_->InRange(vm->mbhl_low_comp_decay_range_, mbhl_low_comp_decay) == 0) {
        vm->effect_controller_->SaveToDB(kVmMbhlLowCompDecay, static_cast<int>(mbhl_low_comp_decay));
        vm->mbhl_low_comp_decay_ = mbhl_low_comp_decay;
        vm->EmitChange("MbhlLowCompDecay", r);
    }
    return r;
}
int VirtualXMCDynamics::PropertyGetMbhlMidCompDecayRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vm->mbhl_mid_comp_decay_range_.min,
        "Max", "u", vm->mbhl_mid_comp_decay_range_.max);
}

int VirtualXMCDynamics::PropertyGetMbhlMidCompDecay(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "u", vm->mbhl_mid_comp_decay_);
}

int VirtualXMCDynamics::PropertySetMbhlMidCompDecay(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    uint32_t mbhl_mid_comp_decay;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &mbhl_mid_comp_decay);
    if (r < 0) {
        return r;
    }
    if (vm->effect_controller_->InRange(vm->mbhl_mid_comp_decay_range_, mbhl_mid_comp_decay) == 0) {
        vm->effect_controller_->SaveToDB(kVmMbhlMidCompDecay, static_cast<int>(mbhl_mid_comp_decay));
        vm->mbhl_mid_comp_decay_ = mbhl_mid_comp_decay;
        vm->EmitChange("MbhlMidCompDecay", r);
    }
    return r;
}
int VirtualXMCDynamics::PropertyGetMbhlHighCompDecayRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vm->mbhl_high_comp_decay_range_.min,
        "Max", "u", vm->mbhl_high_comp_decay_range_.max);
}

int VirtualXMCDynamics::PropertyGetMbhlHighCompDecay(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "u", vm->mbhl_high_comp_decay_);
}

int VirtualXMCDynamics::PropertySetMbhlHighCompDecay(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    uint32_t mbhl_high_comp_decay;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &mbhl_high_comp_decay);
    if (r < 0) {
        return r;
    }
    if (vm->effect_controller_->InRange(vm->mbhl_high_comp_decay_range_, mbhl_high_comp_decay) == 0) {
        vm->effect_controller_->SaveToDB(kVmMbhlHighCompDecay, static_cast<int>(mbhl_high_comp_decay));
        vm->mbhl_high_comp_decay_ = mbhl_high_comp_decay;
        vm->EmitChange("MbhlHighCompDecay", r);
    }
    return r;
}
int VirtualXMCDynamics::PropertyGetMbhlCompRatioRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->mbhl_comp_ratio_range_.min,
        "Max", "d", vm->mbhl_comp_ratio_range_.max);
}

int VirtualXMCDynamics::PropertyGetMbhlCompRatio(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "d", vm->mbhl_comp_ratio_);
}

int VirtualXMCDynamics::PropertySetMbhlCompRatio(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    double mbhl_comp_ratio;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &mbhl_comp_ratio);
    if (r < 0) {
        return r;
    }
    if (vm->effect_controller_->InRange(vm->mbhl_comp_ratio_range_, mbhl_comp_ratio) == 0) {
        vm->effect_controller_->SaveToDB(kVmMbhlCompRatio, static_cast<double>(mbhl_comp_ratio));
        vm->mbhl_comp_ratio_ = mbhl_comp_ratio;
        vm->EmitChange("MbhlCompRatio", r);
    }
    return r;
}
int VirtualXMCDynamics::PropertyGetMbhlModeRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vm->mbhl_mode_range_.min,
        "Max", "u", vm->mbhl_mode_range_.max);
}

int VirtualXMCDynamics::PropertyGetMbhlMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "u", vm->mbhl_mode_);
}

int VirtualXMCDynamics::PropertySetMbhlMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    uint32_t mbhl_mode;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &mbhl_mode);
    if (r < 0) {
        return r;
    }
    if (vm->effect_controller_->InRange(vm->mbhl_mode_range_, mbhl_mode) == 0) {
        vm->effect_controller_->SaveToDB(kVmMbhlMode, static_cast<int>(mbhl_mode));
        vm->mbhl_mode_ = mbhl_mode;
        vm->EmitChange("MbhlMode", r);
    }
    return r;
}
int VirtualXMCDynamics::PropertyGetMbhlBoostRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->mbhl_boost_range_.min,
        "Max", "d", vm->mbhl_boost_range_.max);
}

int VirtualXMCDynamics::PropertyGetMbhlBoost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "d", vm->mbhl_boost_);
}

int VirtualXMCDynamics::PropertySetMbhlBoost(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    double mbhl_boost;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &mbhl_boost);
    if (r < 0) {
        return r;
    }
    if (vm->effect_controller_->InRange(vm->mbhl_boost_range_, mbhl_boost) == 0) {
        vm->effect_controller_->SaveToDB(kVmMbhlBoost, static_cast<double>(mbhl_boost));
        vm->mbhl_boost_ = mbhl_boost;
        vm->EmitChange("MbhlBoost", r);
    }
    return r;
}
int VirtualXMCDynamics::PropertyGetMbhlLowCrossRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vm->mbhl_low_cross_range_.min,
        "Max", "u", vm->mbhl_low_cross_range_.max);
}

int VirtualXMCDynamics::PropertyGetMbhlLowCross(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "u", vm->mbhl_low_cross_);
}

int VirtualXMCDynamics::PropertySetMbhlLowCross(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    uint32_t mbhl_low_cross;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &mbhl_low_cross);
    if (r < 0) {
        return r;
    }
    if (vm->effect_controller_->InRange(vm->mbhl_low_cross_range_, mbhl_low_cross) == 0) {
        vm->effect_controller_->SaveToDB(kVmMbhlLowCross, static_cast<int>(mbhl_low_cross));
        vm->mbhl_low_cross_ = mbhl_low_cross;
        vm->EmitChange("MbhlLowCross", r);
    }
    return r;
}
int VirtualXMCDynamics::PropertyGetMbhlMidCrossRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vm->mbhl_mid_cross_range_.min,
        "Max", "u", vm->mbhl_mid_cross_range_.max);
}

int VirtualXMCDynamics::PropertyGetMbhlMidCross(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "u", vm->mbhl_mid_cross_);
}

int VirtualXMCDynamics::PropertySetMbhlMidCross(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    uint32_t mbhl_mid_cross;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &mbhl_mid_cross);
    if (r < 0) {
        return r;
    }
    if (vm->effect_controller_->InRange(vm->mbhl_mid_cross_range_, mbhl_mid_cross) == 0) {
        vm->effect_controller_->SaveToDB(kVmMbhlMidCross, static_cast<int>(mbhl_mid_cross));
        vm->mbhl_mid_cross_ = mbhl_mid_cross;
        vm->EmitChange("MbhlMidCross", r);
    }
    return r;
}
int VirtualXMCDynamics::PropertyGetMbhlLowCompThreshRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->mbhl_low_comp_thresh_range_.min,
        "Max", "d", vm->mbhl_low_comp_thresh_range_.max);
}

int VirtualXMCDynamics::PropertyGetMbhlLowCompThresh(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "d", vm->mbhl_low_comp_thresh_);
}

int VirtualXMCDynamics::PropertySetMbhlLowCompThresh(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    double mbhl_low_comp_thresh;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &mbhl_low_comp_thresh);
    if (r < 0) {
        return r;
    }
    if (vm->effect_controller_->InRange(vm->mbhl_low_comp_thresh_range_, mbhl_low_comp_thresh) == 0) {
        vm->effect_controller_->SaveToDB(kVmMbhlLowCompThresh, static_cast<double>(mbhl_low_comp_thresh));
        vm->mbhl_low_comp_thresh_ = mbhl_low_comp_thresh;
        vm->EmitChange("MbhlLowCompThresh", r);
    }
    return r;
}
int VirtualXMCDynamics::PropertyGetMbhlMidCompThreshRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->mbhl_mid_comp_thresh_range_.min,
        "Max", "d", vm->mbhl_mid_comp_thresh_range_.max);
}

int VirtualXMCDynamics::PropertyGetMbhlMidCompThresh(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "d", vm->mbhl_mid_comp_thresh_);
}

int VirtualXMCDynamics::PropertySetMbhlMidCompThresh(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    double mbhl_mid_comp_thresh;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &mbhl_mid_comp_thresh);
    if (r < 0) {
        return r;
    }
    if (vm->effect_controller_->InRange(vm->mbhl_mid_comp_thresh_range_, mbhl_mid_comp_thresh) == 0) {
        vm->effect_controller_->SaveToDB(kVmMbhlMidCompThresh, static_cast<double>(mbhl_mid_comp_thresh));
        vm->mbhl_mid_comp_thresh_ = mbhl_mid_comp_thresh;
        vm->EmitChange("MbhlMidCompThresh", r);
    }
    return r;
}
int VirtualXMCDynamics::PropertyGetMbhlHighCompThreshRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->mbhl_high_comp_thresh_range_.min,
        "Max", "d", vm->mbhl_high_comp_thresh_range_.max);
}

int VirtualXMCDynamics::PropertyGetMbhlHighCompThresh(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "d", vm->mbhl_high_comp_thresh_);
}

int VirtualXMCDynamics::PropertySetMbhlHighCompThresh(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    double mbhl_high_comp_thresh;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &mbhl_high_comp_thresh);
    if (r < 0) {
        return r;
    }
    if (vm->effect_controller_->InRange(vm->mbhl_high_comp_thresh_range_, mbhl_high_comp_thresh) == 0) {
        vm->effect_controller_->SaveToDB(kVmMbhlHighCompThresh, static_cast<double>(mbhl_high_comp_thresh));
        vm->mbhl_high_comp_thresh_ = mbhl_high_comp_thresh;
        vm->EmitChange("MbhlHighCompThresh", r);
    }
    return r;
}
int VirtualXMCDynamics::PropertyGetMbhlCompMakeUpGainRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->mbhl_comp_make_up_gain_range_.min,
        "Max", "d", vm->mbhl_comp_make_up_gain_range_.max);
}

int VirtualXMCDynamics::PropertyGetMbhlCompMakeUpGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "d", vm->mbhl_comp_make_up_gain_);
}

int VirtualXMCDynamics::PropertySetMbhlCompMakeUpGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    double mbhl_comp_make_up_gain;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &mbhl_comp_make_up_gain);
    if (r < 0) {
        return r;
    }
    if (vm->effect_controller_->InRange(vm->mbhl_comp_make_up_gain_range_, mbhl_comp_make_up_gain) == 0) {
        vm->effect_controller_->SaveToDB(kVmMbhlCompMakeUpGain, static_cast<double>(mbhl_comp_make_up_gain));
        vm->mbhl_comp_make_up_gain_ = mbhl_comp_make_up_gain;
        vm->EmitChange("MbhlCompMakeUpGain", r);
    }
    return r;
}
int VirtualXMCDynamics::PropertyGetSoundXAppFrtMcdynLowCrossRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->sound_xapp_frt_mcdyn_low_cross_range_.min,
        "Max", "d", vm->sound_xapp_frt_mcdyn_low_cross_range_.max);
}

int VirtualXMCDynamics::PropertyGetSoundXAppFrtMcdynLowCross(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "d", vm->sound_xapp_frt_mcdyn_low_cross_);
}

int VirtualXMCDynamics::PropertySetSoundXAppFrtMcdynLowCross(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    double sound_xapp_frt_mcdyn_low_cross;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &sound_xapp_frt_mcdyn_low_cross);
    if (r < 0) {
        return r;
    }
    if (vm->effect_controller_->InRange(vm->sound_xapp_frt_mcdyn_low_cross_range_, sound_xapp_frt_mcdyn_low_cross) == 0) {
        vm->effect_controller_->SaveToDB(kVmSoundXAppFrtMcdynLowCross, static_cast<double>(sound_xapp_frt_mcdyn_low_cross));
        vm->sound_xapp_frt_mcdyn_low_cross_ = sound_xapp_frt_mcdyn_low_cross;
        vm->EmitChange("SoundXAppFrtMcdynLowCross", r);
    }
    return r;
}
int VirtualXMCDynamics::PropertyGetSoundXAppFrtMcdynMidCrossRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vm->sound_xapp_frt_mcdyn_mid_cross_range_.min,
        "Max", "d", vm->sound_xapp_frt_mcdyn_mid_cross_range_.max);
}

int VirtualXMCDynamics::PropertyGetSoundXAppFrtMcdynMidCross(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    return sd_bus_message_append(reply, "d", vm->sound_xapp_frt_mcdyn_mid_cross_);
}

int VirtualXMCDynamics::PropertySetSoundXAppFrtMcdynMidCross(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXMCDynamics::%s\n", __func__);
    VirtualXMCDynamics *vm = static_cast<VirtualXMCDynamics *>(userdata);

    double sound_xapp_frt_mcdyn_mid_cross;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &sound_xapp_frt_mcdyn_mid_cross);
    if (r < 0) {
        return r;
    }
    if (vm->effect_controller_->InRange(vm->sound_xapp_frt_mcdyn_mid_cross_range_, sound_xapp_frt_mcdyn_mid_cross) == 0) {
        vm->effect_controller_->SaveToDB(kVmSoundXAppFrtMcdynMidCross, static_cast<double>(sound_xapp_frt_mcdyn_mid_cross));
        vm->sound_xapp_frt_mcdyn_mid_cross_ = sound_xapp_frt_mcdyn_mid_cross;
        vm->EmitChange("SoundXAppFrtMcdynMidCross", r);
    }
    return r;
}
