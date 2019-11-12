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
 *  @file    Effect-Controller-dtsx-imax.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#ifndef AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_DTSX_IMAX_H_
#define AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_DTSX_IMAX_H_

#include <cstdint>
#include "audio-manager.h"
#include <systemdq/sd-bus.h>

#define CONTEXT "EffectsControllerDtsxImax"

#define DTSXIMAX_UUID "acc990e207fc4982818c038d69a2f32c"
#define DTSXIMAX_DBUS_OBJ_PATH EFFECTS_DBUS_OBJ_PATH "/" DTSXIMAX_UUID
#define DTSXIMAX_DBUS_IF_NAME AUDIOMANAGER_DBUS_IF_NAME ".dtsximax"

#define BE_DTSXIMAX_IF_NAME "org.freedesktop.DBus.Properties"
#define BE_DTSXIMAX_SERVICE_NAME "com.qti.loopback.stream.HDMI.config"
#define BE_DTSXIMAX_DBUS_OBJ_PATH "/com/qti/loopback/stream/config"
#define BE_DTSXIMAX_DBUS_IF_NAME "com.qti.loopback.stream.DTSX.config"

//Database keys
const char kdi_t1ccmode[] =
    "audio.manager.di_t1ccmode";
const char kdi_t1ccmoderange_min[] =
    "audio.manager.di_t1ccmoderange_min";
const char kdi_t1ccmoderange_max[] =
    "audio.manager.di_t1ccmoderange_max";
const char kdi_extppchannelenable[] =
    "audio.manager.di_extppchannelenable";
const char kdi_extppchannelenablerange_min[] =
    "audio.manager.di_extppchannelenablerange_min";
const char kdi_extppchannelenablerange_max[] =
    "audio.manager.di_extppchannelenablerange_max";
const char kdi_extppbasslevel[] =
    "audio.manager.di_extppbasslevel";
const char kdi_extppbasslevelrange_min[] =
    "audio.manager.di_extppbasslevelrange_min";
const char kdi_extppbasslevelrange_max[] =
    "audio.manager.di_extppbasslevelrange_max";
const char kdi_extppdynamics[] =
    "audio.manager.di_extppdynamics";
const char kdi_extppdynamicsrange_min[] =
    "audio.manager.di_extppdynamicsrange_min";
const char kdi_extppdynamicsrange_max[] =
    "audio.manager.di_extppdynamicsrange_max";
const char kdi_extppspeakersize[] =
    "audio.manager.di_extppspeakersize";
const char kdi_extppspeakersizerange_min[] =
    "audio.manager.di_extppspeakersizerange_min";
const char kdi_extppspeakersizerange_max[] =
    "audio.manager.di_extppspeakersizerange_max";
const char kdi_smallspeakermask[] =
    "audio.manager.di_smallspeakermask";
const char kdi_smallspeakermaskrange_min[] =
    "audio.manager.di_smallspeakermaskrange_min";
const char kdi_smallspeakermaskrange_max[] =
    "audio.manager.di_smallspeakermaskrange_max";

//Dbus properties Names provided by DTSX iMAX config interface.
const char DBUS_GetT1CCMode[] =
    "GetT1CCMode";
const char DBUS_SetT1CCMode[] =
    "SetT1CCMode";
const char DBUS_GetInputLayout[] =
    "GetInputLayout";
const char DBUS_GetT1CCState[] =
    "GetT1CCState";
const char DBUS_SetExtppChannelEnable[] =
    "extpp_channel_enable";
const char DBUS_SetExtppBasslevel[] =
    "extpp_basslevel";
const char DBUS_SetExtppDynamics[] =
    "extpp_dynamics";
const char DBUS_SetExtppSpeakersize[] =
    "extpp_speakersize";
const char DBUS_SetSmallSpeakerMask[] =
    "small_speaker_mask";

class EffectsController;

class DtsXimax {
 private:
    EffectsController *effect_controller_;
    sd_bus *bus_di_;

    struct range_double {
        double min;
        double max;
    };

    struct range_int32 {
        int32_t min;
        int32_t max;
    };

    range_int32 t1ccmoderange_;
    range_int32 extppchannelenablerange_;
    range_double extppbasslevelrange_;
    range_double extppdynamicsrange_;
    range_int32 extppspeakersizerange_;
    range_int32 smallspeakermaskrange_;

 public:
    static const sd_bus_vtable dtsximax_dbus_vtable[];
    DtsXimax(EffectsController *effect_controller);
    int Init();
    void SetPropertiesFromDB();

    template <typename T>
    bool SaveToDB(const char key[], T value, int &r);
    template <typename T>
    bool LoadFromDB(const char key[], T &value);
    template <typename T>

    bool SetProperty(const char property_name[], const char sig[], T value,
        sd_bus_error *error, int &r);
    void EmitChange(const char property_name[], int &r);
    bool GetProperty(const char property_name[], sd_bus_message **m,
        sd_bus_error *error, int &r);
    template <typename T1, typename T2>
    bool InRange(T1 range, T2 value, int &r);

    template <typename T>
    bool ReadMsg(sd_bus_message *m, const char sigv[], const char sig[],
        T &value, int &r);
    template <typename T>
    bool ReadMsg(sd_bus_message *m, const char sig[], T &value, int &r);

#ifdef HAVE_SYSTEMD
    static int property_get_t1ccmode(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_t1ccmode(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_t1ccmoderange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_inputlayout(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_t1ccstate(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_extppchannelenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_extppchannelenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_extppchannelenablerange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_extppbasslevel(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_extppbasslevel(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_extppbasslevelrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_extppdynamics(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_extppdynamics(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_extppdynamicsrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_extppspeakersize(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_extppspeakersize(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_extppspeakersizerange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_smallspeakermask(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_smallspeakermask(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_get_smallspeakermaskrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
#endif
};

#endif  // AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_DTSX_IMAX_H_
