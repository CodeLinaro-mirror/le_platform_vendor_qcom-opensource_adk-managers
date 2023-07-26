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
 *  @file    Effect-Controller-virtualx-mcdynamics.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    This code provide sdbus interface for audio-manager.
 *    Audio-manager can call VirtualX MCDynamics dbus method/properties using
 *    these wrappers.
 ***************************************************************/
#ifndef AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_VIRTUALX_MCDYNAMICS_H_
#define AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_VIRTUALX_MCDYNAMICS_H_

#include <systemd/sd-bus.h>

#include <cstdint>

#ifdef __GNUC__
#    define UNUSED(x) UNUSED_##x __attribute__((__unused__))
#else
#    define UNUSED(x) UNUSED_##x
#endif

const char kVirtualXMCDynamicsUuid[] = "a380398a4f4e448d8a412b8f204a5605";
const char kVirtualXMCDynamicsDbusObjPath[] =
    "/com/qualcomm/qti/adk/audiomanager/effects/a380398a4f4e448d8a412b8f204a5605";
const char kVirtualXMCDynamicsDbusIfName[] = "com.qualcomm.qti.adk.audiomanager.virtualx.mcdynamics";

// Data Base Keys
const char kVmMbhlIoMode[] =
    "audio.manager.vm_mbhliomode";
const char kVmMbhlMVolEnable[] =
    "audio.manager.vm_mbhlmvolenable";
const char kVmMbhlMVol[] =
    "audio.manager.vm_mbhlmvol";
const char kVmMbhlMVolMute[] =
    "audio.manager.vm_mbhlmvolmute";
const char kVmMbhlEnable[] =
    "audio.manager.vm_mbhlenable";
const char kVmMbhlOutputGain[] =
    "audio.manager.vm_mbhloutputgain";
const char kVmMbhlAntiClip[] =
    "audio.manager.vm_mbhlanticlip";
const char kVmMbhlCompAttacks[] =
    "audio.manager.vm_mbhlcompattacks";
const char kVmMbhlLowCompDecay[] =
    "audio.manager.vm_mbhllowcompdecay";
const char kVmMbhlMidCompDecay[] =
    "audio.manager.vm_mbhlmidcompdecay";
const char kVmMbhlHighCompDecay[] =
    "audio.manager.vm_mbhlhighcompdecay";
const char kVmMbhlCompRatio[] =
    "audio.manager.vm_mbhlcompratio";
const char kVmMbhlMode[] =
    "audio.manager.vm_mbhlmode";
const char kVmMbhlBoost[] =
    "audio.manager.vm_mbhlboost";
const char kVmMbhlLowCross[] =
    "audio.manager.vm_mbhllowcross";
const char kVmMbhlMidCross[] =
    "audio.manager.vm_mbhlmidcross";
const char kVmMbhlLowCompThresh[] =
    "audio.manager.vm_mbhllowcompthresh";
const char kVmMbhlMidCompThresh[] =
    "audio.manager.vm_mbhlmidcompthresh";
const char kVmMbhlHighCompThresh[] =
    "audio.manager.vm_mbhlhighcompthresh";
const char kVmMbhlCompMakeUpGain[] =
    "audio.manager.vm_mbhlcompmakeupgain";
const char kVmSoundXAppFrtMcdynLowCross[] =
    "audio.manager.vm_soundxappfrtmcdynlowcross";
const char kVmSoundXAppFrtMcdynMidCross[] =
    "audio.manager.vm_soundxappfrtmcdynmidcross";

class EffectsController;

class VirtualXMCDynamics {
 private:
    EffectsController *effect_controller_;
    static const sd_bus_vtable virtualx_mcdynamics_dbus_vtable_[];

    struct range_double {
        double min;
        double max;
    };
    struct range_uint32 {
        uint32_t min;
        uint32_t max;
    };

    range_uint32 mbhl_io_mode_range_;
    uint32_t mbhl_io_mode_;
    uint32_t mbhl_mvol_enable_;
    range_uint32 mbhl_mvol_range_;
    uint32_t mbhl_mvol_;
    uint32_t mbhl_mvol_mute_;
    uint32_t mbhl_enable_;
    range_double mbhl_output_gain_range_;
    double mbhl_output_gain_;
    range_double mbhl_anti_clip_range_;
    double mbhl_anti_clip_;
    range_uint32 mbhl_comp_attacks_range_;
    uint32_t mbhl_comp_attacks_;
    range_uint32 mbhl_low_comp_decay_range_;
    uint32_t mbhl_low_comp_decay_;
    range_uint32 mbhl_mid_comp_decay_range_;
    uint32_t mbhl_mid_comp_decay_;
    range_uint32 mbhl_high_comp_decay_range_;
    uint32_t mbhl_high_comp_decay_;
    range_double mbhl_comp_ratio_range_;
    double mbhl_comp_ratio_;
    range_uint32 mbhl_mode_range_;
    uint32_t mbhl_mode_;
    range_double mbhl_boost_range_;
    double mbhl_boost_;
    range_uint32 mbhl_low_cross_range_;
    uint32_t mbhl_low_cross_;
    range_uint32 mbhl_mid_cross_range_;
    uint32_t mbhl_mid_cross_;
    range_double mbhl_low_comp_thresh_range_;
    double mbhl_low_comp_thresh_;
    range_double mbhl_mid_comp_thresh_range_;
    double mbhl_mid_comp_thresh_;
    range_double mbhl_high_comp_thresh_range_;
    double mbhl_high_comp_thresh_;
    range_double mbhl_comp_make_up_gain_range_;
    double mbhl_comp_make_up_gain_;
    range_double sound_xapp_frt_mcdyn_low_cross_range_;
    double sound_xapp_frt_mcdyn_low_cross_;
    range_double sound_xapp_frt_mcdyn_mid_cross_range_;
    double sound_xapp_frt_mcdyn_mid_cross_;

 public:
    explicit VirtualXMCDynamics(EffectsController *effect_controller);
    int Init();

 private:
    void InitPropertiesFromDB();
    void EmitChange(const char property_name[], int &r);

    /** D-Bus Controller property handlers */
    static int PropertyGetMbhlIoModeRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlIoMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlIoMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlMVolEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlMVolEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlMVolRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlMVol(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlMVol(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlMVolMute(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlMVolMute(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlOutputGainRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlOutputGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlOutputGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlAntiClipRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlAntiClip(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlAntiClip(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlCompAttacksRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlCompAttacks(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlCompAttacks(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlLowCompDecayRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlLowCompDecay(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlLowCompDecay(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlMidCompDecayRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlMidCompDecay(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlMidCompDecay(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlHighCompDecayRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlHighCompDecay(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlHighCompDecay(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlCompRatioRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlCompRatio(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlCompRatio(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlModeRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlBoostRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlBoost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlBoost(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlLowCrossRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlLowCross(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlLowCross(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlMidCrossRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlMidCross(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlMidCross(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlLowCompThreshRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlLowCompThresh(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlLowCompThresh(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlMidCompThreshRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlMidCompThresh(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlMidCompThresh(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlHighCompThreshRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlHighCompThresh(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlHighCompThresh(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlCompMakeUpGainRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetMbhlCompMakeUpGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetMbhlCompMakeUpGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetSoundXAppFrtMcdynLowCrossRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetSoundXAppFrtMcdynLowCross(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetSoundXAppFrtMcdynLowCross(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetSoundXAppFrtMcdynMidCrossRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetSoundXAppFrtMcdynMidCross(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetSoundXAppFrtMcdynMidCross(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
};

#endif  // AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_VIRTUALX_MCDYNAMICS_H_
