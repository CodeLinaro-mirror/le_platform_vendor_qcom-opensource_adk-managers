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
#ifndef AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_VIRTUALX_MCDYNAMICS_H_
#define AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_VIRTUALX_MCDYNAMICS_H_

#include <cstdint>
#include "audio-manager.h"

#include <systemdq/sd-bus.h>

#ifdef __GNUC__
#define UNUSED(x) UNUSED_##x __attribute__((__unused__))
#else
#define UNUSED(x) UNUSED_##x
#endif

#define VIRTUALX_MCDYNAMICS_UUID \
    "a380398a4f4e448d8a412b8f204a5605"  // UPDATE VIRTUALX SOUNDX UUID
#define VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH \
    EFFECTS_DBUS_OBJ_PATH "/" VIRTUALX_MCDYNAMICS_UUID
#define VIRTUALX_MCDYNAMICS_DBUS_IF_NAME \
    AUDIOMANAGER_DBUS_IF_NAME ".virtualx.mcdynamics"

// #define BE_VIRTUALX_SERVICE "/com/qti/dts/virtualx/properties/virtualx_"
#define BE_VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH \
    "/com/qti/dts/virtualx/properties/virtualx_"
#define BE_VIRTUALX_MCDYNAMICS_DBUS_IF_NAME \
    "com.qti.dts.virtualx.properties.mcdyn"

const char kvm_enabled[] = "audio.manager.vm_enabled";
const char kvm_mbhliomode[] = "audio.manager.vm_mbhliomode";
const char kvm_mbhlmvolenable[] = "audio.manager.vm_mbhlmvolenable";
const char kvm_mbhlmvol[] = "audio.manager.vm_mbhlmvol";
const char kvm_mbhlmvolmute[] = "audio.manager.vm_mbhlmvolmute";
const char kvm_mbhlenable[] = "audio.manager.vm_mbhlenable";
const char kvm_mbhloutputgain[] = "audio.manager.vm_mbhloutputgain";
const char kvm_mbhlanticlip[] = "audio.manager.vm_mbhlanticlip";
const char kvm_mbhlcompattacks[] = "audio.manager.vm_mbhlcompattacks";
const char kvm_mbhllowcompdecay[] = "audio.manager.vm_mbhllowcompdecay";
const char kvm_mbhlmidcompdecay[] = "audio.manager.vm_mbhlmidcompdecay";
const char kvm_mbhlhighcompdecay[] = "audio.manager.vm_mbhlhighcompdecay";
const char kvm_mbhlcompratio[] = "audio.manager.vm_mbhlcompratio";
const char kvm_mbhlmode[] = "audio.manager.vm_mbhlmode";
const char kvm_mbhlboost[] = "audio.manager.vm_mbhlboost";
const char kvm_mbhllowcross[] = "audio.manager.vm_mbhllowcross";
const char kvm_mbhlmidcross[] = "audio.manager.vm_mbhlmidcross";
const char kvm_mbhllowcompthresh[] = "audio.manager.vm_mbhllowcompthresh";
const char kvm_mbhlmidcompthresh[] = "audio.manager.vm_mbhlmidcompthresh";
const char kvm_mbhlhighcompthresh[] = "audio.manager.vm_mbhlhighcompthresh";
const char kvm_mbhlcompmakeupgain[] = "audio.manager.vm_mbhlcompmakeupgain";
const char kvm_soundxappfrtmcdynlowcross[] =
    "audio.manager.vm_soundxappfrtmcdynlowcross";
const char kvm_soundxappfrtmcdynmidcross[] =
    "audio.manager.vm_soundxappfrtmcdynmidcross";

class EffectsController;

class VirtualXMCDynamics {
 private:
    struct range_double {
        double min;
        double max;
    };
    struct range_uint32 {
        uint32_t min;
        uint32_t max;
    };
    int enabled_;
    sd_bus *bus_vx_ = NULL;
    range_uint32 mbhliomoderange_;
    range_uint32 mbhlmvolrange_;
    range_double mbhloutputgainrange_;
    range_double mbhlanticliprange_;
    range_uint32 mbhlcompattacksrange_;
    range_uint32 mbhllowcompdecayrange_;
    range_uint32 mbhlmidcompdecayrange_;
    range_uint32 mbhlhighcompdecayrange_;
    range_double mbhlcompratiorange_;
    range_uint32 mbhlmoderange_;
    range_double mbhlboostrange_;
    range_uint32 mbhllowcrossrange_;
    range_uint32 mbhlmidcrossrange_;
    range_double mbhllowcompthreshrange_;
    range_double mbhlmidcompthreshrange_;
    range_double mbhlhighcompthreshrange_;
    range_double mbhlcompmakeupgainrange_;
    range_double soundxappfrtmcdynlowcrossrange_;
    range_double soundxappfrtmcdynmidcrossrange_;
    pa_qti_effect_handle_t sink_effect_handle_;
    std::shared_ptr<EffectsController> effect_controller_;

 public:
    static const sd_bus_vtable virtualx_mcdynamics_dbus_vtable[];

    VirtualXMCDynamics(EffectsController *effect_controller);
    /** Create is called from Init and creates Bassboost effect
   *   and stores effect handle in sink_effect_handle_ before
   */
    int Init();
    int SetPropertiesFromDB();
    template <typename T>
    bool LoadFromDB(const char key[], T &value);
    template <typename T>
    bool SetProperty(const char property_name[], const char sig[], T value);
    template <typename T>
    void SaveToDB(const char key[], T value);
    void EmitChange(const char property_name[]);
    bool GetProperty(const char property_name[], sd_bus_message *m);
    bool InRange(range_uint32 range, uint32_t value);
    bool InRange(range_double range, double value);
    template <typename T>
    bool ReadMsg(sd_bus_message *m, const char sigv[], const char sig[], T &value);
    template <typename T>
    bool ReadMsg(sd_bus_message *m, const char sig[], T &value);
/** Release is called from Deinit and it release effect handle
 */
#ifdef HAVE_SYSTEMD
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

    static int property_get_mbhliomoderange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_mbhliomode(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_mbhliomode(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlmvolenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_mbhlmvolenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlmvolrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlmvol(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_mbhlmvol(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlmvolmute(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_mbhlmvolmute(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_mbhlenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_mbhloutputgainrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_mbhloutputgain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_mbhloutputgain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlanticliprange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlanticlip(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_mbhlanticlip(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlcompattacksrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlcompattacks(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_mbhlcompattacks(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_mbhllowcompdecayrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_mbhllowcompdecay(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_set_mbhllowcompdecay(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);

    static int property_get_mbhlmidcompdecayrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlmidcompdecay(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_set_mbhlmidcompdecay(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);

    static int property_get_mbhlhighcompdecayrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlhighcompdecay(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_mbhlhighcompdecay(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlcompratiorange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlcompratio(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_mbhlcompratio(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlmoderange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlmode(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_mbhlmode(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlboostrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlboost(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_mbhlboost(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_mbhllowcrossrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_mbhllowcross(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_mbhllowcross(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlmidcrossrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlmidcross(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_mbhlmidcross(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_mbhllowcompthreshrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_mbhllowcompthresh(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_mbhllowcompthresh(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlmidcompthreshrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlmidcompthresh(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_mbhlmidcompthresh(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlhighcompthreshrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlhighcompthresh(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_mbhlhighcompthresh(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlcompmakeupgainrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_mbhlcompmakeupgain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_mbhlcompmakeupgain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_soundxappfrtmcdynlowcrossrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_soundxappfrtmcdynlowcross(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_soundxappfrtmcdynlowcross(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_soundxappfrtmcdynmidcrossrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_soundxappfrtmcdynmidcross(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_soundxappfrtmcdynmidcross(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
#endif
};

#endif  // AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_VIRTUALX_MCDYNAMICS_H_