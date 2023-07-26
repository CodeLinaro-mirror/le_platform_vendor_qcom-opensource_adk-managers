/*
 * Copyright (c) 2019-2020, The Linux Foundation. All rights reserved.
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
 *  @file    Effect-Controller-dtsx-imax.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    This code provide sdbus interface for audio-manager.
 *    Audio-manager can call dts-imax dbus method/properties using
 *    these wrappers.
 ***************************************************************/

#ifndef AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_DTSX_IMAX_H_
#define AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_DTSX_IMAX_H_

#include <systemd/sd-bus.h>

#include <cstdint>

const char kDtsXImaxUuid[] = "acc990e207fc4982818c038d69a2f32c";
const char kDtsXImaxDbusObjPath[] = "/com/qualcomm/qti/adk/audiomanager/effects/acc990e207fc4982818c038d69a2f32c";
const char kDtsXImaxDbusIfName[] = "com.qualcomm.qti.adk.audiomanager.dtsximax";

// Database keys
const char kDiT1CCMode[] =
    "audio.manager.di_t1ccmode";
const char kDiGetInputLayout[] =
    "audio.manager.di_getinputlayout";
const char kDiGetT1CCState[] =
    "audio.manager.di_gett1ccstate";
const char kDiExtppChannelEnable[] =
    "audio.manager.di_extppchannelenable";
const char kDiExtppBasslevel[] =
    "audio.manager.di_extppbasslevel";
const char kDiExtppDynamics[] =
    "audio.manager.di_extppdynamics";
const char kDiExtppSpeakersize[] =
    "audio.manager.di_extppspeakersize";
const char kDiSmallSpeakerMask[] =
    "audio.manager.di_smallspeakermask";

class EffectsController;

class DtsXimax {
 private:
    EffectsController *effect_controller_;
    static const sd_bus_vtable dtsximax_dbus_vtable_[];

    struct range_double {
        double min;
        double max;
    };

    struct range_int32 {
        int32_t min;
        int32_t max;
    };

    int32_t t1_ccmode_;
    range_int32 t1_ccmode_range_;
    int32_t get_input_layout_;
    int32_t get_t1_ccstate_;
    int32_t extpp_channel_enable_;
    range_int32 extpp_channel_enable_range_;
    double extpp_basslevel_;
    range_double extpp_basslevel_range_;
    double extpp_dynamics_;
    range_double extpp_dynamics_range_;
    int32_t extpp_speakersize_;
    range_int32 extpp_speakersize_range_;
    int32_t small_speaker_mask_;
    range_int32 small_speaker_mask_range_;

 public:
    explicit DtsXimax(EffectsController *effect_controller);
    int Init();

 private:
    void InitPropertiesFromDB();
    void EmitChange(const char property_name[], int &r);

    static int PropertyGetT1CCMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetT1CCMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetT1CCModeRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetGetInputLayout(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetGetT1CCState(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetExtppChannelEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetExtppChannelEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetExtppChannelEnableRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetExtppBasslevel(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetExtppBasslevel(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetExtppBasslevelRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetExtppDynamics(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetExtppDynamics(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetExtppDynamicsRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetExtppSpeakersize(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetExtppSpeakersize(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetExtppSpeakersizeRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetSmallSpeakerMask(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetSmallSpeakerMask(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetSmallSpeakerMaskRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
};

#endif  // AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_DTSX_IMAX_H_
