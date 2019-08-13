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
#ifndef AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_VIRTUALX_SOUNDX_H_
#define AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_VIRTUALX_SOUNDX_H_

#include <cstdint>
#include "audio-manager.h"

#define CONTEXT "EffectsControllerVirtualXSoundX"
#include <systemdq/sd-bus.h>

#define VIRTUALX_SOUNDX_UUID \
    "ba53503374c641d0b2b02545f17a3a3c"  // UPDATE VIRTUALX SOUNDX UUID
#define VIRTUALX_SOUNDX_DBUS_OBJ_PATH \
    EFFECTS_DBUS_OBJ_PATH "/" VIRTUALX_SOUNDX_UUID
#define VIRTUALX_SOUNDX_DBUS_IF_NAME \
    AUDIOMANAGER_DBUS_IF_NAME ".virtualx.soundx"

#define BE_VIRTUALX_SERVICE "org.freedesktop.DBus.Properties"
#define BE_VIRTUALX_IF_NAME \
    "org.freedesktop.DBus.Properties"  //  "com.qti.dts.virtualx.properties.virtualx_"
#define BE_VIRTUALX_SOUNDX_DBUS_OBJ_PATH \
    "/com/qti/dts/virtualx/properties/virtualx_"
#define BE_VIRTUALX_SOUNDX_DBUS_IF_NAME "com.qti.dts.virtualx.properties.soundx"

const char virtualx_sink_name[] = "offload0.virtualxsink";
const char kvs_enabled[] = "audio.manager.vs_enabled";
const char kvs_discard[] = "audio.manager.vs_discard";
const char kvs_heightdiscard[] = "audio.manager.vs_heightdiscard";
const char kvs_inmode[] = "audio.manager.vs_inmode";
const char kvs_outmode[] = "audio.manager.vs_outmode";
const char kvs_ingain[] = "audio.manager.vs_ingain";
const char kvs_outgain[] = "audio.manager.vs_outgain";
const char kvs_downmixcoeff[] = "audio.manager.vs_downmixcoeff";
const char kvs_virtualheightenable[] = "audio.manager.vs_virtualheightenable";
const char kvs_virtualheightdecorrenable[] =
    "audio.manager.vs_virtualheightdecorrenable";
const char kvs_virtualheightelevfltenable[] =
    "audio.manager.vs_virtualheightelevfltenable";
const char kvs_virtualheightsurroundenable[] =
    "audio.manager.vs_virtualheightsurroundenable";
const char kvs_virtualheighttoneadjust[] =
    "audio.manager.vs_virtualheighttoneadjust";
const char kvs_virtualheightupmixenable[] =
    "audio.manager.vs_virtualheightupmixenable";
const char kvs_heightupmixdelay[] = "audio.manager.vs_heightupmixdelay";
const char kvs_heightupmixhpbenable[] = "audio.manager.vs_heightupmixhpbenable";
const char kvs_heightupmixhpbpan[] = "audio.manager.vs_heightupmixhpbpan";
const char kvs_heightupmixqclscutgain[] =
    "audio.manager.vs_heightupmixqclscutgain";
const char kvs_heightupmixqclsboostgain[] =
    "audio.manager.vs_heightupmixqclsboostgain";
const char kvs_tshd2horizenable[] = "audio.manager.vs_tshd2horizenable";
const char kvs_tshd2horizcentfrntmix[] =
    "audio.manager.vs_tshd2horizcentfrntmix";
const char kvs_tshd2horizsurenable[] = "audio.manager.vs_tshd2horizsurenable";
const char kvs_tshd2horizsurlevel[] = "audio.manager.vs_tshd2horizsurlevel";
const char kvs_tshd2horizpercurselenable[] =
    "audio.manager.vs_tshd2horizpercurselenable";
const char kvs_tshd2horizftrtbhdxenable[] =
    "audio.manager.vs_tshd2horizftrtbhdxenable";
const char kvs_tshd2horizftrtbhdxprocmode[] =
    "audio.manager.vs_tshd2horizftrtbhdxprocmode";
const char kvs_tshd2horizfrttbhdxspksz[] =
    "audio.manager.vs_tshd2horizfrttbhdxspksz";
const char kvs_tshd2horizfrttbhdxdynms[] =
    "audio.manager.vs_tshd2horizfrttbhdxdynms";
const char kvs_tshd2horizfrttbhdxhpenable[] =
    "audio.manager.vs_tshd2horizfrttbhdxhpenable";
const char kvs_tshd2horizfrttbhdxhporder[] =
    "audio.manager.vs_tshd2horizfrttbhdxhporder";
const char kvs_tshd2horizfrttbhdxbass[] =
    "audio.manager.vs_tshd2horizfrttbhdxbass";
const char kvs_tshd2horizfrttbhdxextrabass[] =
    "audio.manager.vs_tshd2horizfrttbhdxextrabass";
const char kvs_tshd2horizctrtbhdxenable[] =
    "audio.manager.vs_tshd2horizctrtbhdxenable";
const char kvs_tshd2horizctrtbhdxspksz[] =
    "audio.manager.vs_tshd2horizctrtbhdxspksz";
const char kvs_tshd2horizctrtbhdxdynms[] =
    "audio.manager.vs_tshd2horizctrtbhdxdynms";
const char kvs_tshd2horizctrtbhdxhpenable[] =
    "audio.manager.vs_tshd2horizctrtbhdxhpenable";
const char kvs_tshd2horizctrtbhdxhporder[] =
    "audio.manager.vs_tshd2horizctrtbhdxhporder";
const char kvs_tshd2horizctrtbhdxbass[] =
    "audio.manager.vs_tshd2horizctrtbhdxbass";
const char kvs_tshd2horizctrtbhdxextrabass[] =
    "audio.manager.vs_tshd2horizctrtbhdxextrabass";
const char kvs_tshd2horizsurtbhdxenable[] =
    "audio.manager.vs_tshd2horizsurtbhdxenable";
const char kvs_tshd2horizsurtbhdxprocmode[] =
    "audio.manager.vs_tshd2horizsurtbhdxprocmode";
const char kvs_tshd2horizsurtbhdxspksz[] =
    "audio.manager.vs_tshd2horizsurtbhdxspksz";
const char kvs_tshd2horizsurtbhdxdynms[] =
    "audio.manager.vs_tshd2horizsurtbhdxdynms";
const char kvs_tshd2horizsurtbhdxhpenable[] =
    "audio.manager.vs_tshd2horizsurtbhdxhpenable";
const char kvs_tshd2horizsurtbhdxhporder[] =
    "audio.manager.vs_tshd2horizsurtbhdxhporder";
const char kvs_tshd2horizsurtbhdxbass[] =
    "audio.manager.vs_tshd2horizsurtbhdxbass";
const char kvs_tshd2horizsurtbhdxextrabass[] =
    "audio.manager.vs_tshd2horizsurtbhdxextrabass";
const char kvs_tshd2horizlfetbhdxprocmode[] =
    "audio.manager.vs_tshd2horizlfetbhdxprocmode";
const char kvs_tshd2horizlfetbhdxspksz[] =
    "audio.manager.vs_tshd2horizlfetbhdxspksz";
const char kvs_tshd2horizlfetbhdxbass[] =
    "audio.manager.vs_tshd2horizlfetbhdxbass";
const char kvs_tshd2horizlfetbhdxgain[] =
    "audio.manager.vs_tshd2horizlfetbhdxgain";
const char kvs_tshd2horizfrtdefenable[] =
    "audio.manager.vs_tshd2horizfrtdefenable";
const char kvs_tshd2horizfrtdef[] = "audio.manager.vs_tshd2horizfrtdef";
const char kvs_tshd2horizsurdefenable[] =
    "audio.manager.vs_tshd2horizsurdefenable";
const char kvs_tshd2horizsurdef[] = "audio.manager.vs_tshd2horizsurdef";
const char kvs_tshd2horizctrdefenable[] =
    "audio.manager.vs_tshd2horizctrdefenable";
const char kvs_tshd2horizctrdef[] = "audio.manager.vs_tshd2horizctrdef";
const char kvs_tshd2horizdialogcenable[] =
    "audio.manager.vs_tshd2horizdialogcenable";
const char kvs_tshd2horizdialogc[] = "audio.manager.vs_tshd2horizdialogc";
const char kvs_tshd2horizfrtshpfenable[] =
    "audio.manager.vs_tshd2horizfrtshpfenable";
const char kvs_tshd2horizfrtshpffreq[] =
    "audio.manager.vs_tshd2horizfrtshpffreq";
const char kvs_tshd2horizsurshpfenable[] =
    "audio.manager.vs_tshd2horizsurshpfenable";
const char kvs_tshd2horizsurshpffreq[] =
    "audio.manager.vs_tshd2horizsurshpffreq";
const char kvs_appfrtspacehpffreq[] = "audio.manager.vs_appfrtspacehpffreq";
const char kvs_appsurspacehpffreq[] = "audio.manager.vs_appsurspacehpffreq";
const char kvs_appfrttbhdxspksize[] = "audio.manager.vs_appfrttbhdxspksize";
const char kvs_appfrttbhdxgain[] = "audio.manager.vs_appfrttbhdxgain";
const char kvs_appfrttbhdxhpr[] = "audio.manager.vs_appfrttbhdxhpr";
const char kvs_appfrttbhdxextbass[] = "audio.manager.vs_appfrttbhdxextbass";
const char kvs_appctrtbhdxspksize[] = "audio.manager.vs_appctrtbhdxspksize";
const char kvs_appctrtbhdxgain[] = "audio.manager.vs_appctrtbhdxgain";
const char kvs_appctrtbhdxhpr[] = "audio.manager.vs_appctrtbhdxhpr";
const char kvs_appctrtbhdxextbass[] = "audio.manager.vs_appctrtbhdxextbass";
const char kvs_appsurtbhdxspksize[] = "audio.manager.vs_appsurtbhdxspksize";
const char kvs_appsurtbhdxgain[] = "audio.manager.vs_appsurtbhdxgain";
const char kvs_appsurtbhdxhpr[] = "audio.manager.vs_appsurtbhdxhpr";
const char kvs_appsurtbhdxextbass[] = "audio.manager.vs_appsurtbhdxextbass";
const char kvs_appsubtbhdxspksize[] = "audio.manager.vs_appsubtbhdxspksize";
const char kvs_appsubtbhdxgain[] = "audio.manager.vs_appsubtbhdxgain";
const char kvs_appsubtbhdxhpr[] = "audio.manager.vs_appsubtbhdxhpr";
const char kvs_appsubtbhdxextbass[] = "audio.manager.vs_appsubtbhdxextbass";

class EffectsController;

class VirtualXSoundX {
 private:
    struct range_uint32 {
        uint32_t min;
        uint32_t max;
    };
    struct range_double {
        double min;
        double max;
    };
    sd_bus *bus_vx_ = NULL;
    range_uint32 inmoderange_;
    range_uint32 outmoderange_;
    range_double ingainrange_;
    range_double outgainrange_;
    range_double downmixcoeffrange_;
    range_uint32 heightupmixdelayrange_;
    range_double heightupmixhpbpanrange_;
    range_double heightupmixqclscutgainrange_;
    range_double heightupmixqclsboostgainrange_;
    range_double tshd2horizcentfrntmixrange_;
    range_double tshd2horizsurlevelrange_;
    range_uint32 tshd2horizfrttbhdxspkszrange_;
    range_double tshd2horizfrttbhdxdynmsrange_;
    range_uint32 tshd2horizfrttbhdxhporderrange_;
    range_double tshd2horizfrttbhdxbassrange_;
    range_double tshd2horizfrttbhdxextrabassrange_;
    range_uint32 tshd2horizctrtbhdxspkszrange_;
    range_double tshd2horizctrtbhdxdynmsrange_;
    range_uint32 tshd2horizctrtbhdxhporderrange_;
    range_double tshd2horizctrtbhdxbassrange_;
    range_double tshd2horizctrtbhdxextrabassrange_;
    range_uint32 tshd2horizsurtbhdxspkszrange_;
    range_double tshd2horizsurtbhdxdynmsrange_;
    range_uint32 tshd2horizsurtbhdxhporderrange_;
    range_double tshd2horizsurtbhdxbassrange_;
    range_double tshd2horizsurtbhdxextrabassrange_;
    range_uint32 tshd2horizlfetbhdxspkszrange_;
    range_double tshd2horizlfetbhdxbassrange_;
    range_double tshd2horizlfetbhdxgainrange_;
    range_double tshd2horizfrtdefrange_;
    range_double tshd2horizsurdefrange_;
    range_double tshd2horizctrdefrange_;
    range_double tshd2horizdialogcrange_;
    range_uint32 tshd2horizfrtshpffreqrange_;
    range_uint32 tshd2horizsurshpffreqrange_;
    range_double appfrtspacehpffreqrange_;
    range_double appsurspacehpffreqrange_;;
    range_uint32 appfrttbhdxspksizerange_;
    range_double appfrttbhdxgainrange_;
    range_double appfrttbhdxhprrange_;
    range_double appfrttbhdxextbassrange_;
    range_uint32 appctrtbhdxspksizerange_;
    range_double appctrtbhdxgainrange_;
    range_double appctrtbhdxhprrange_;
    range_double appctrtbhdxextbassrange_;
    range_uint32 appsurtbhdxspksizerange_;
    range_double appsurtbhdxgainrange_;
    range_double appsurtbhdxhprrange_;
    range_double appsurtbhdxextbassrange_;
    range_uint32 appsubtbhdxspksizerange_;
    range_double appsubtbhdxgainrange_;
    range_double appsubtbhdxhprrange_;
    range_double appsubtbhdxextbassrange_;
    pa_qti_effect_handle_t sink_effect_handle_;
    std::shared_ptr<EffectsController> effect_controller_;

 public:
    static const sd_bus_vtable virtualx_soundx_dbus_vtable[];
    VirtualXSoundX(EffectsController *effect_controller);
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

    static int property_get_discard(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_discard(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_heightdiscard(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_heightdiscard(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_inmoderange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_inmode(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_inmode(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_outmoderange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_outmode(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_outmode(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_ingainrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_ingain(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_ingain(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_outgainrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_outgain(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_outgain(sd_bus *bus, const char *path,
        const char *interface, const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_downmixcoeffrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_downmixcoeff(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_downmixcoeff(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_virtualheightenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_virtualheightenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_virtualheightdecorrenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_virtualheightdecorrenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_virtualheightelevfltenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_virtualheightelevfltenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_virtualheightsurroundenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_virtualheightsurroundenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_virtualheighttoneadjust(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_virtualheighttoneadjust(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_virtualheightupmixenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_virtualheightupmixenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_heightupmixdelayrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_heightupmixdelay(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_set_heightupmixdelay(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);

    static int property_get_heightupmixhpbenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_heightupmixhpbenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_heightupmixhpbpanrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_heightupmixhpbpan(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_heightupmixhpbpan(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_heightupmixqclscutgainrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_heightupmixqclscutgain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_heightupmixqclscutgain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_heightupmixqclsboostgainrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_heightupmixqclsboostgain(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_heightupmixqclsboostgain(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_set_tshd2horizenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);

    static int property_get_tshd2horizcentfrntmixrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizcentfrntmix(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizcentfrntmix(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizsurenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurlevelrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurlevel(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizsurlevel(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizpercurselenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizpercurselenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizftrtbhdxenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizftrtbhdxenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizftrtbhdxprocmode(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizftrtbhdxprocmode(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizfrttbhdxspkszrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizfrttbhdxspksz(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizfrttbhdxspksz(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizfrttbhdxdynmsrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizfrttbhdxdynms(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizfrttbhdxdynms(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizfrttbhdxhpenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizfrttbhdxhpenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizfrttbhdxhporderrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizfrttbhdxhporder(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizfrttbhdxhporder(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizfrttbhdxbassrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizfrttbhdxbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizfrttbhdxbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizfrttbhdxextrabassrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizfrttbhdxextrabass(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizfrttbhdxextrabass(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizctrtbhdxenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizctrtbhdxenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizctrtbhdxspkszrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizctrtbhdxspksz(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizctrtbhdxspksz(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizctrtbhdxdynmsrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizctrtbhdxdynms(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizctrtbhdxdynms(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizctrtbhdxhpenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizctrtbhdxhpenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizctrtbhdxhporderrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizctrtbhdxhporder(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizctrtbhdxhporder(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizctrtbhdxbassrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizctrtbhdxbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizctrtbhdxbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizctrtbhdxextrabassrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizctrtbhdxextrabass(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizctrtbhdxextrabass(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurtbhdxenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizsurtbhdxenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurtbhdxprocmode(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizsurtbhdxprocmode(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurtbhdxspkszrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurtbhdxspksz(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizsurtbhdxspksz(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurtbhdxdynmsrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurtbhdxdynms(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizsurtbhdxdynms(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurtbhdxhpenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizsurtbhdxhpenable(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurtbhdxhporderrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurtbhdxhporder(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizsurtbhdxhporder(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurtbhdxbassrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurtbhdxbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizsurtbhdxbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurtbhdxextrabassrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurtbhdxextrabass(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizsurtbhdxextrabass(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizlfetbhdxprocmode(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizlfetbhdxprocmode(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizlfetbhdxspkszrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizlfetbhdxspksz(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizlfetbhdxspksz(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizlfetbhdxbassrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizlfetbhdxbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizlfetbhdxbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizlfetbhdxgainrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizlfetbhdxgain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizlfetbhdxgain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizfrtdefenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizfrtdefenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizfrtdefrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizfrtdef(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_set_tshd2horizfrtdef(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);

    static int property_get_tshd2horizsurdefenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizsurdefenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurdefrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurdef(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_set_tshd2horizsurdef(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);

    static int property_get_tshd2horizctrdefenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizctrdefenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizctrdefrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizctrdef(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);
    static int property_set_tshd2horizctrdef(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata, sd_bus_error *error);

    static int property_get_tshd2horizdialogcenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizdialogcenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizdialogcrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizdialogc(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizdialogc(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizfrtshpfenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizfrtshpfenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizfrtshpffreqrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizfrtshpffreq(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizfrtshpffreq(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurshpfenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizsurshpfenable(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurshpffreqrange(
        sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_tshd2horizsurshpffreq(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_tshd2horizsurshpffreq(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appfrtspacehpffreqrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appfrtspacehpffreq(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_appfrtspacehpffreq(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appsurspacehpffreqrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appsurspacehpffreq(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_appsurspacehpffreq(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appfrttbhdxspksizerange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appfrttbhdxspksize(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_appfrttbhdxspksize(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appfrttbhdxgainrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appfrttbhdxgain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_appfrttbhdxgain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_appfrttbhdxhprrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appfrttbhdxhpr(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_appfrttbhdxhpr(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_appfrttbhdxextbassrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appfrttbhdxextbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_appfrttbhdxextbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appctrtbhdxspksizerange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appctrtbhdxspksize(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_appctrtbhdxspksize(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appctrtbhdxgainrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appctrtbhdxgain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_appctrtbhdxgain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_appctrtbhdxhprrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appctrtbhdxhpr(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_appctrtbhdxhpr(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_appctrtbhdxextbassrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appctrtbhdxextbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_appctrtbhdxextbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appsurtbhdxspksizerange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appsurtbhdxspksize(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_appsurtbhdxspksize(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appsurtbhdxgainrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appsurtbhdxgain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_appsurtbhdxgain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_appsurtbhdxhprrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appsurtbhdxhpr(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_appsurtbhdxhpr(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_appsurtbhdxextbassrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appsurtbhdxextbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_appsurtbhdxextbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appsubtbhdxspksizerange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appsubtbhdxspksize(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_appsubtbhdxspksize(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appsubtbhdxgainrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appsubtbhdxgain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_appsubtbhdxgain(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_appsubtbhdxhprrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appsubtbhdxhpr(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);
    static int property_set_appsubtbhdxhpr(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply, void *userdata,
        sd_bus_error *error);

    static int property_get_appsubtbhdxextbassrange(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

    static int property_get_appsubtbhdxextbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int property_set_appsubtbhdxextbass(sd_bus *bus, const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);

#endif
};

#endif  // AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_VIRTUALX_SOUNDX_H_
