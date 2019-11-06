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

/*************************************************************
 *  @file    global-controller-gdbus.cc
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#include <gio/gio.h>
#include <glib-unix.h>
#include <glib.h>
#include "adk/log.h"
#include "global-controller.h"

#define LOGTAG "GLOBAL_CONTROLLER_GDBUS "

static const gchar introspection_xml[] =
    "<node>"
    "    <interface name='com.qualcomm.qti.adk.audiomanager.global_controller'>"
    "        <property name='Volume' type='d' access='readwrite' />"
    "        <property name='Mute' type='b' access='readwrite' />"
    "    </interface>"
    "</node>";

struct Private {
    explicit Private(GlobalController *gc) {
        global_controller_ = gc;
    }

    GDBusConnection *gdbus_connection_ = nullptr;
    GMainContext *thread_main_context_ = nullptr;
    GSource *source_gc = NULL;
    guint registration_id = 0;
    GlobalController *global_controller_;
};

static GVariant *get_volume(gpointer user_data) {
    auto gc_dbus = (GlobalControllerDBus *)user_data;
    GVariant *ret = NULL;

    ret = g_variant_new_double(gc_dbus->AudioVolumeGet());

    return ret;
}

static GVariant *get_mute(gpointer user_data) {
    auto gc_dbus = (GlobalControllerDBus *)user_data;
    GVariant *ret = NULL;

    ret = g_variant_new_boolean(gc_dbus->AudioMuteGet());

    return ret;
}

static gboolean set_volume(GVariant *value, gpointer user_data) {
    auto gc_dbus = (GlobalControllerDBus *)user_data;

    gdouble volume_level = g_variant_get_double(value);

    volume_level = (volume_level < 0.0) ? 0.0 : (volume_level > 1.0) ? 1.0 : volume_level;
    gc_dbus->AudioVolumeSet(volume_level);
    ;

    return TRUE;
}

static gboolean set_mute(GVariant *value, gpointer user_data) {
    auto gc_dbus = (GlobalControllerDBus *)user_data;

    gboolean mute = g_variant_get_boolean(value);

    gc_dbus->AudioMuteSet(mute);

    return TRUE;
}

static GVariant *GetPropertyValue(std::string property_name, gpointer user_data) {
    if (property_name.compare("Volume") == 0) {
        return get_volume(user_data);
    } else if (property_name.compare("Mute") == 0) {
        return get_mute(user_data);
    }

    return NULL;
}

static GVariant *handle_get_property(GDBusConnection *connection G_GNUC_UNUSED,
    const gchar *sender G_GNUC_UNUSED,
    const gchar *object_path G_GNUC_UNUSED,
    const gchar *interface_name G_GNUC_UNUSED,
    const gchar *property_name,
    GError **error G_GNUC_UNUSED,
    gpointer user_data) {
    return GetPropertyValue(property_name, user_data);
}

static gboolean handle_set_property(GDBusConnection *connection G_GNUC_UNUSED,
    const gchar *sender G_GNUC_UNUSED,
    const gchar *object_path G_GNUC_UNUSED,
    const gchar *interface_name G_GNUC_UNUSED,
    const gchar *property_name,
    GVariant *value,
    GError **error G_GNUC_UNUSED,
    gpointer user_data) {
    if (g_strcmp0(property_name, "Volume") == 0) {
        return set_volume(value, user_data);
    } else if (g_strcmp0(property_name, "Mute") == 0) {
        return set_mute(value, user_data);
    }

    return FALSE;
}

static gboolean GCAddInterface(gpointer user_data) {
    auto gc_dbus = (GlobalControllerDBus *)user_data;

    GError *error = NULL;

    do {
        static const GDBusInterfaceVTable interface_vtable[] =
            {
                NULL,
                handle_get_property,
                handle_set_property};

        GDBusNodeInfo *introspection_data = g_dbus_node_info_new_for_xml(introspection_xml, &error);

        if (error != NULL) {
            ADK_LOG_ERROR("GlobalController Dbus I/F Introspection Failed, Error : %s", error->message);
            break;
        }

        gc_dbus->priv_->registration_id = g_dbus_connection_register_object(gc_dbus->priv_->gdbus_connection_,
            GC_DBUS_OBJ_PATH,
            introspection_data->interfaces[0],
            interface_vtable,
            user_data, /* user_data */
            NULL,      /* user_data_free_func */
            &error);   /* GError** */

        if (error != NULL) {
            ADK_LOG_ERROR("GlobalController Dbus I/F Init Failed, Error : %s", error->message);
            break;
        }
    } while (false);

    if (error)
        return TRUE;

    return FALSE;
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
    priv_->gdbus_connection_ = (GDBusConnection *)priv_->global_controller_->audio_manager_.GetDBusConnection(adk::audiomanager::DBusConnectionType::SESSION_BUS);
    priv_->thread_main_context_ = (GMainContext *)priv_->global_controller_->audio_manager_.GetDBusThreadContext();

    priv_->source_gc = g_idle_source_new();
    g_source_set_callback(priv_->source_gc, (GSourceFunc)GCAddInterface, this, NULL);
    g_source_attach(priv_->source_gc, priv_->thread_main_context_);
}

void GlobalControllerDBus::GlocalControllerDBusDeInit() {
    if (priv_->source_gc) {
        g_source_destroy(priv_->source_gc);
        g_source_unref(priv_->source_gc);
    }

    if (priv_->registration_id) {
        g_dbus_connection_unregister_object(priv_->gdbus_connection_, priv_->registration_id);
        priv_->registration_id = 0;
    }
}

void GlobalControllerDBus::EmitDbusPropertyChangeSignal(std::string property) {
    if (priv_->gdbus_connection_ && priv_->registration_id) {
        GError *error = NULL;

        GVariantBuilder builder;
        g_variant_builder_init(&builder, G_VARIANT_TYPE_ARRAY);

        g_variant_builder_add(&builder, "{sv}", property.c_str(), GetPropertyValue(property, this));

        g_dbus_connection_emit_signal(priv_->gdbus_connection_,
            NULL,
            GC_DBUS_OBJ_PATH,
            "org.freedesktop.DBus.Properties",
            "PropertiesChanged",
            g_variant_new("(sa{sv}as)",
                GC_DBUS_IF_NAME,
                &builder,
                NULL),
            &error);

        if (error) {
            ADK_LOG_ERROR("Unable to emit property changed signal, Error : %s", error->message);
        }
    }
}
