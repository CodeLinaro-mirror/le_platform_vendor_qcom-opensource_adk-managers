/*
 * Copyright (c) 2019, 2020, The Linux Foundation. All rights reserved.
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
 *  @file    global-controller-sdbus.cc
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#include <systemd/sd-bus.h>
#include "adk/log.h"
#include "global-controller.h"

#define LOGTAG "GLOBAL_CONTROLLER_SDBUS "

struct Private {
    explicit Private(GlobalController *gc) {
        global_controller_ = gc;
    }

    sd_bus *sdbus_connection_;
    std::mutex *session_bus_mtx_ = NULL;
    sd_bus_slot *slot_;
    GlobalController *global_controller_;
};

static int property_get_volume(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply,
    void *userdata,
    sd_bus_error *error) {
    auto gc_dbus = (GlobalControllerDBus *)userdata;

    return sd_bus_message_append(reply, "d", gc_dbus->AudioVolumeGet());
}

static int property_set_volume(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply,
    void *userdata,
    sd_bus_error *error) {
    auto gc_dbus = (GlobalControllerDBus *)userdata;

    double volume_level;

    int r = sd_bus_message_read(reply, "d", &volume_level);
    if (r < 0) {
        ADK_LOG_ERROR("SD_BUS message reading failed\n");
    }

    volume_level = (volume_level < 0.0) ? 0.0 : (volume_level > 1.0) ? 1.0 : volume_level;

    gc_dbus->AudioVolumeSet(volume_level);

    return 1;
}

static int property_get_mute(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply,
    void *userdata,
    sd_bus_error *error) {
    auto gc_dbus = (GlobalControllerDBus *)userdata;

    return sd_bus_message_append(reply, "b", gc_dbus->AudioMuteGet());
}

static int property_set_mute(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply,
    void *userdata,
    sd_bus_error *error) {
    auto gc_dbus = (GlobalControllerDBus *)userdata;

    int mute_status;

    int r = sd_bus_message_read(reply, "b", &mute_status);
    if (r < 0) {
        ADK_LOG_ERROR("SD_BUS message reading failed\n");
    }

    bool mute = mute_status ? true : false;
    gc_dbus->AudioMuteSet(mute);

    return 1;
}

GlobalControllerDBus::GlobalControllerDBus(GlobalController *gc) {
    priv_ = std::make_shared<Private>(gc);
}

double GlobalControllerDBus::AudioVolumeGet() {
    return priv_->global_controller_->volume_sink_.volume_;
}

bool GlobalControllerDBus::AudioMuteGet() {
    return priv_->global_controller_->volume_sink_.mute_;
}

void GlobalControllerDBus::AudioVolumeSet(double volume_level) {
    priv_->global_controller_->AudioVolumeSet(volume_level);
}

void GlobalControllerDBus::AudioMuteSet(bool mute) {
    priv_->global_controller_->AudioMuteSet(mute);
}

void GlobalControllerDBus::GlocalControllerDBusInit() {
    priv_->sdbus_connection_ = static_cast<sd_bus *>(priv_->global_controller_->audio_manager_.GetDBusConnection(adk::audiomanager::DBusConnectionType::SESSION_BUS));
    priv_->session_bus_mtx_ = static_cast<std::mutex *>(priv_->global_controller_->audio_manager_.GetDBusProcessThreadMutex(adk::audiomanager::DBusConnectionType::SESSION_BUS));

    // The vtable implements the com.qualcomm.qti.adk.audiomanager.global-controller interface
    static const sd_bus_vtable gc_dbus_vtable[] = {
        SD_BUS_VTABLE_START(0),
        SD_BUS_WRITABLE_PROPERTY(GC_DBUS_PROP_VOLUME, "d", property_get_volume, property_set_volume, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
        SD_BUS_WRITABLE_PROPERTY(GC_DBUS_PROP_MUTE, "b", property_get_mute, property_set_mute, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
        SD_BUS_VTABLE_END};

    if (priv_->sdbus_connection_) {
        int r = sd_bus_add_object_vtable(priv_->sdbus_connection_,
            &priv_->slot_,
            GC_DBUS_OBJ_PATH,  // object path
            GC_DBUS_IF_NAME,   // interface name
            gc_dbus_vtable,
            this);

        if (r < 0) {
            ADK_LOG_ERROR("VTable creation failed\n");
        }

        r = sd_bus_emit_object_added(priv_->sdbus_connection_, GC_DBUS_OBJ_PATH);
        if (r < 0) {
            ADK_LOG_ERROR("object manager failed to signal new path %s: %d - %s\n", GC_DBUS_OBJ_PATH, -r, strerror(-r));
        }
    }
}

void GlobalControllerDBus::GlocalControllerDBusDeInit() {
    if (priv_->slot_)
        sd_bus_slot_unref(priv_->slot_);

    if (priv_->session_bus_mtx_)
        priv_->session_bus_mtx_ = NULL;
}

void GlobalControllerDBus::EmitDbusPropertyChangeSignal(std::string property) {
    if (priv_->sdbus_connection_) {
        sd_bus_emit_properties_changed(priv_->sdbus_connection_, GC_DBUS_OBJ_PATH,
            GC_DBUS_IF_NAME, property.c_str(), NULL);
    }
}
