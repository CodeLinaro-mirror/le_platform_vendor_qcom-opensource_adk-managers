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
 *  @file    player-controller-gdbus.cc
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#include <gio/gio.h>
#include <glib-unix.h>
#include <glib.h>
#include "adk/log.h"
#include "player-controller.h"

#define LOGTAG "PLAYER_CONTROLLER_GDBUS "

struct Private {
    Private(PlayerController *pc) {
        player_controller_ = pc;
    }

    GDBusConnection *gdbus_connection_ = nullptr;
    GMainContext *thread_main_context_ = nullptr;
    GDBusProxy *active_player_proxy_ = NULL;
    GSource *source_pc = NULL;
    PlayerController *player_controller_;
};

static void gdbus_nameowner_changed_cb(GDBusConnection *connection G_GNUC_UNUSED,
    const gchar *sender_name G_GNUC_UNUSED,
    const gchar *object_path G_GNUC_UNUSED,
    const gchar *interface_name G_GNUC_UNUSED,
    const gchar *signal_name G_GNUC_UNUSED,
    GVariant *parameters,
    gpointer user_data) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    const gchar *name = "", *new_owner = "", *old_owner = "";
    auto pc_dbus = (PlayerControllerDBus *)user_data;

    g_variant_get(parameters, "(sss)", &name, &new_owner, &old_owner);
    ADK_LOG_DEBUG(LOGTAG "\nname: %s \nnew_owner: %s \nold_owner: %s\n", name, new_owner, old_owner);

    std::string mpris_name(name), refname(MPRIS_NAME);
    if (mpris_name.compare(0, 22, refname) == 0) {
        if (strlen(old_owner)) {
            ADK_LOG_INFO(LOGTAG "MPRIS player service %s Added\n", name);
            std::string player_name = name;
            // Add the service to the player list
            pc_dbus->UpdatePlayerList(old_owner,
                player_name.substr(MPRIS_PLAYER_NAME_POS_START, player_name.length() - MPRIS_PLAYER_NAME_POS_START));
            pc_dbus->AddPlayerToList(mpris_name, true);
        } else {
            ADK_LOG_INFO(LOGTAG "MPRIS player service %s Removed\n", name);
            pc_dbus->RemovePlayerFromList(std::string(new_owner));
        }
    }
}

static void gdbus_properties_changed_cb(GDBusConnection *connection G_GNUC_UNUSED,
    const gchar *sender_name G_GNUC_UNUSED,
    const gchar *object_path G_GNUC_UNUSED,
    const gchar *interface_name G_GNUC_UNUSED,
    const gchar *signal_name G_GNUC_UNUSED,
    GVariant *parameters,
    gpointer user_data) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    auto pc_dbus = (PlayerControllerDBus *)user_data;

    GVariantIter iter, array_iter;
    GVariant *value = NULL, *array_value = NULL;
    gsize length;
    const gchar *interface, *type, *key;
    std::string unique_name(sender_name);

    g_variant_iter_init(&iter, parameters);

    value = g_variant_iter_next_value(&iter);
    interface = g_variant_get_string(value, &length);

    if (g_strcmp0(interface, "org.mpris.MediaPlayer2.Player") == 0) {
        value = g_variant_iter_next_value(&iter);
        type = g_variant_get_type_string(value);

        if (g_str_has_prefix(type, "a")) {
            if (g_variant_n_children(value) > 0) {
                g_variant_iter_init(&array_iter, value);
                while (g_variant_iter_loop(&array_iter, "{sv}", &key, &array_value)) {
                    if (g_strcmp0(key, "PlaybackStatus") == 0) {
                        ADK_LOG_DEBUG(LOGTAG "Got PlaybackStatus Property Changed signal\n");

                        const gchar *status = g_variant_get_string(array_value, &length);

                        ADK_LOG_DEBUG(LOGTAG "State: %s\n", status);

                        if ((g_strcmp0(status, "Playing") == 0) && (pc_dbus->GetActivePlayer() != unique_name)) {
                            pc_dbus->UpdatePlayerChange(unique_name);
                        }
                        if (pc_dbus->GetActivePlayer().compare(unique_name) == 0) {
                            pc_dbus->UpdateTrackPlayStatus(status);
                        }
                    }

                    if (g_strcmp0(key, "Metadata") == 0) {
                        ADK_LOG_DEBUG(LOGTAG "Got Metadata Property Changed signal\n");

                        if (pc_dbus->GetActivePlayer().compare(unique_name) == 0)
                            pc_dbus->UpdateTrackMetadataChange();
                    }
                }
            }
        }
    }

    if (value)
        g_variant_unref(value);
    if (array_value)
        g_variant_unref(array_value);
}

static gboolean PCSubscriptions(gpointer user_data) {
    auto pc_dbus = (PlayerControllerDBus *)user_data;

    do {
        guint res = g_dbus_connection_signal_subscribe(pc_dbus->priv_->gdbus_connection_,
            "org.freedesktop.DBus",  //listen to all senders
            "org.freedesktop.DBus",  //match on all interfaces
            "NameOwnerChanged",
            "/org/freedesktop/DBus",  //match on all object paths
            NULL,                     //match on all arguments
            G_DBUS_SIGNAL_FLAGS_NONE,
            gdbus_nameowner_changed_cb,
            user_data,  //user_data argument passed to the callback function
            NULL);

        if (res == 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to add match for NameOwnerChanged\n");
            return TRUE;
        }

        res = g_dbus_connection_signal_subscribe(pc_dbus->priv_->gdbus_connection_,
            NULL,                               //listen to all senders
            "org.freedesktop.DBus.Properties",  //match on all interfaces
            "PropertiesChanged",
            "/org/mpris/MediaPlayer2",  //match on all object paths
            NULL,                       //match on all arguments
            G_DBUS_SIGNAL_FLAGS_NONE,
            gdbus_properties_changed_cb,
            user_data,  //user_data argument passed to the callback function
            NULL);

        if (res == 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to add match for PropertiesChanged\n");
            return TRUE;
        }
    } while (false);

    return FALSE;
}

PlayerControllerDBus::PlayerControllerDBus(PlayerController *pc) {
    priv_ = std::make_shared<Private>(pc);
}

int PlayerControllerDBus::RemovePlayerFromList(std::string unique_name) {
    return priv_->player_controller_->RemovePlayerFromList(unique_name);
}

void PlayerControllerDBus::UpdatePlayerList(std::string old_owner, std::string name) {
    priv_->player_controller_->player_list_[old_owner] = name;
}

void PlayerControllerDBus::UpdatePlayerChange(std::string player_name) {
    priv_->player_controller_->UpdatePlayerChange(player_name);
}

void PlayerControllerDBus::UpdateTrackPlayStatus(const char *status) {
    priv_->player_controller_->UpdateTrackPlayStatus(status);
}

void PlayerControllerDBus::UpdateTrackMetadataChange() {
    priv_->player_controller_->UpdateTrackMetadataChange();
}

std::string PlayerControllerDBus::GetActivePlayer() {
    return priv_->player_controller_->active_player_;
}

void PlayerControllerDBus::SetPlaybackRate(double rate) {
}

void PlayerControllerDBus::UpdateGSTPipelineDelay(std::string unique_name, uint64_t delay) {
}

void PlayerControllerDBus::PlayerControllerDBusInit() {
    priv_->gdbus_connection_ = (GDBusConnection *)priv_->player_controller_->audio_manager_.GetDBusConnection(adk::audiomanager::DBusConnectionType::SESSION_BUS);
    priv_->thread_main_context_ = (GMainContext *)priv_->player_controller_->audio_manager_.GetDBusThreadContext();

    do {
        if (priv_->gdbus_connection_ == NULL) {
            ADK_LOG_ERROR(LOGTAG "Failed to get user bus\n");
            break;
        }

        GError *error = NULL;
        GVariant *var = NULL;
        GVariantIter iter;
        const gchar *content;

        GDBusProxy *proxy = g_dbus_proxy_new_sync(priv_->gdbus_connection_,  //A GBusConnection
            G_DBUS_PROXY_FLAGS_NONE,                                         //Flags used when constructing the proxy
            NULL,                                                            //GDBusInterfaceInfo
            "org.freedesktop.DBus",                                          //A bus name
            "/org/freedesktop/DBus",                                         //An object path
            "org.freedesktop.DBus",                                          //A D-Bus interface name
            NULL,                                                            //GCancellable
            &error);

        if (error != NULL) {
            g_error_free(error);

            if (proxy)
                g_object_unref(proxy);

            break;
        }

        if (proxy) {
            var = g_dbus_proxy_call_sync(proxy,  //A GDBusProxy
                "ListNames",                     //Name of method to invoke
                NULL,
                G_DBUS_CALL_FLAGS_NONE,
                -1,    //The timeout in milliseconds
                NULL,  //A GCancellable
                &error);
        }

        if (error) {
            g_error_free(error);

            if (proxy)
                g_object_unref(proxy);

            if (var)
                g_variant_unref(var);

            ADK_LOG_ERROR(LOGTAG "Failed to issue method call for getting ListNames\n");
            break;
        }

        g_variant_iter_init(&iter, var);
        g_variant_iter_init(&iter, g_variant_iter_next_value(&iter));
        while (g_variant_iter_loop(&iter, "s", &content)) {
            // Check if the service name matches the mpris format and add to the
            // player list
            std::string name(content), refname(MPRIS_NAME);
            if (name.compare(0, 22, refname) == 0) {
                ADK_LOG_INFO(LOGTAG "Got a MPRIS player service %s\n", content);
                // Add the service to the player list
                priv_->player_controller_->AddPlayerToList(name, false);
            }
        }

        priv_->source_pc = g_idle_source_new();
        g_source_set_callback(priv_->source_pc, (GSourceFunc)PCSubscriptions, this, NULL);
        g_source_attach(priv_->source_pc, priv_->thread_main_context_);

        if (var)
            g_variant_unref(var);
        if (proxy)
            g_object_unref(proxy);
    } while (false);
}

void PlayerControllerDBus::PlayerControllerDBusDeInit() {
    if (priv_->active_player_proxy_)
        g_object_unref(priv_->active_player_proxy_);

    if (priv_->source_pc) {
        g_source_destroy(priv_->source_pc);
        g_source_unref(priv_->source_pc);
    }
}

void PlayerControllerDBus::CallMPRISMethod(std::string method_name) {
    GError *error = NULL;
    GVariant *var = NULL;

    //Create GDBus Proxy for current active player.
    if (priv_->gdbus_connection_ != NULL) {
        priv_->active_player_proxy_ = g_dbus_proxy_new_sync(priv_->gdbus_connection_,  //A GBusConnection
            G_DBUS_PROXY_FLAGS_NONE,                                                   //Flags used when constructing the proxy
            NULL,                                                                      //GDBusInterfaceInfo
            priv_->player_controller_->active_player_.c_str(),                         //A bus name
            "/org/mpris/MediaPlayer2",                                                 //An object path
            "org.mpris.MediaPlayer2.Player",                                           //A D-Bus interface name
            NULL,                                                                      //GCancellable
            &error);

        if (error != NULL) {
            ADK_LOG_ERROR(LOGTAG "Failed to create proxy for method call on avtive player %s\n", error->message);
            g_error_free(error);
        }
    }

    if (priv_->active_player_proxy_) {
        var = g_dbus_proxy_call_sync(priv_->active_player_proxy_,  //A GDBusProxy
            method_name.c_str(),                                   //Name of method to invoke
            NULL,
            G_DBUS_CALL_FLAGS_NONE,
            -1,    //The timeout in milliseconds
            NULL,  //A GCancellable
            &error);
    }

    if (error) {
        g_error_free(error);

        if (var)
            g_variant_unref(var);

        ADK_LOG_ERROR(LOGTAG "Failed to issue method call for %s\n", method_name.c_str());
    }

    if (var)
        g_variant_unref(var);
}

void PlayerControllerDBus::SetRateMPRIS(double rate) {
    GError *error = NULL;
    GVariant *var = NULL;

    //Create GDBus Proxy for current active player.
    if (priv_->gdbus_connection_ != NULL) {
        priv_->active_player_proxy_ = g_dbus_proxy_new_sync(priv_->gdbus_connection_,  //A GBusConnection
            G_DBUS_PROXY_FLAGS_NONE,                                                   //Flags used when constructing the proxy
            NULL,                                                                      //GDBusInterfaceInfo
            priv_->player_controller_->active_player_.c_str(),                         //A bus name
            "/org/mpris/MediaPlayer2",                                                 //An object path
            "org.freedesktop.DBus.Properties",                                         //A D-Bus interface name
            NULL,                                                                      //GCancellable
            &error);

        if (error != NULL) {
            ADK_LOG_ERROR(LOGTAG "Failed to create proxy for method call on avtive player %s\n", error->message);
            g_error_free(error);
        }
    }

    if (priv_->active_player_proxy_) {
        var = g_dbus_proxy_call_sync(priv_->active_player_proxy_,  //A GDBusProxy
            "Set",                                                 //Name of method to invoke
            g_variant_new("(ssv)", "org.mpris.MediaPlayer2.Player", "Rate", g_variant_new("d", rate)),
            G_DBUS_CALL_FLAGS_NONE,
            -1,    //The timeout in milliseconds
            NULL,  //A GCancellable
            &error);
    }

    if (error) {
        g_error_free(error);

        if (var)
            g_variant_unref(var);

        ADK_LOG_ERROR(LOGTAG "Failed to issue method call for Rate\n");
    }

    if (var)
        g_variant_unref(var);
}

int PlayerControllerDBus::AddPlayerToList(std::string player_name, bool async) {
    do {
        // Get already available player services on the session bus
        GVariant *var = NULL;
        GDBusProxy *proxy = NULL;
        GError *error = NULL;
        std::string unique_name;

        if (priv_->gdbus_connection_) {
            proxy = g_dbus_proxy_new_sync(priv_->gdbus_connection_,  //A GBusConnection
                G_DBUS_PROXY_FLAGS_NONE,                             //Flags used when constructing the proxy
                NULL,                                                //GDBusInterfaceInfo
                player_name.c_str(),                                 //A bus name
                "/org/mpris/MediaPlayer2",                           //An object path
                "org.freedesktop.DBus.Properties",                   //A D-Bus interface name
                NULL,                                                //GCancellable
                &error);

            if (error != NULL) {
                g_error_free(error);

                if (proxy)
                    g_object_unref(proxy);

                break;
            }

            if (proxy) {
                var = g_dbus_proxy_call_sync(proxy,  //A GDBusProxy
                    "Get",                           //Name of method to invoke
                    g_variant_new("(ss)", "org.mpris.MediaPlayer2.Player", "PlaybackStatus"),
                    G_DBUS_CALL_FLAGS_NONE,
                    -1,    //The timeout in milliseconds
                    NULL,  //A GCancellable
                    &error);
            }

            if (error) {
                ADK_LOG_ERROR(LOGTAG "Failed to issue method call for getting PlaybackStatus %s\n", error->message);
                g_error_free(error);

                if (proxy)
                    g_object_unref(proxy);

                if (var)
                    g_variant_unref(var);
                break;
            }

            std::string unique_name = g_dbus_proxy_get_name_owner(proxy);
            const gchar *playback_status;
            g_variant_get(var, "(s)", &playback_status);

            ADK_LOG_INFO(LOGTAG "playback_status : %s\n", playback_status);

            // If the player status is playing, set the player as the current player
            if (g_strcmp0(playback_status, "Playing") == 0) {
                priv_->player_controller_->UpdatePlayerChange(unique_name);
            }

            priv_->player_controller_->player_list_[unique_name] =
                player_name.substr(MPRIS_PLAYER_NAME_POS_START, player_name.length() - MPRIS_PLAYER_NAME_POS_START);

            if (var)
                g_variant_unref(var);
            if (proxy)
                g_object_unref(proxy);
        }
    } while (false);

    return 1;
}
