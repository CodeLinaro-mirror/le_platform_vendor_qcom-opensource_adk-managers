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
 *  @file    audio-manager-gdbus.cc
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#include <gio/gio.h>
#include <glib-unix.h>
#include <glib.h>
#include <condition_variable>
#include <mutex>
#include <thread>
#include "adk/log.h"
#include "audio-manager.h"

namespace adk {
namespace audiomanager {

struct Private {
    explicit Private(adk::audiomanager::AudioManager *am) {
        audio_manager_ = am;
    }

    GDBusConnection *gdbus_connection_ = nullptr;
    guint dbus_id_ = 0;
    std::thread thread;
    std::mutex mutex;
    std::condition_variable cond;

    GMainLoop *main_loop_;
    GMainContext *thread_main_context_;
    GSource *source = NULL;
    adk::audiomanager::AudioManager *audio_manager_;
};

static void OnNameAcquired(GDBusConnection *connection, const gchar *name G_GNUC_UNUSED, gpointer user_data) {
    auto am_dbus = (AudioManagerDBus *)user_data;

    // TO notify that bus has been created and also name has been aquired.
    am_dbus->priv_->cond.notify_one();
}

static void OnNameLost(GDBusConnection *connection G_GNUC_UNUSED, const gchar *name, gpointer user_data G_GNUC_UNUSED) {
    auto am_dbus = (AudioManagerDBus *)user_data;

    am_dbus->priv_->gdbus_connection_ = NULL;
    ADK_LOG_INFO("Lost the name %s on the session bus", name);
}

static gboolean GDBusInit(gpointer user_data) {
    auto am_dbus = (AudioManagerDBus *)user_data;
    GError *error = NULL;

    do {
        const gchar *address = g_dbus_address_get_for_bus_sync(G_BUS_TYPE_SESSION, NULL, &error);

        if (error != NULL)
            break;

        const GDBusConnectionFlags flags = (GDBusConnectionFlags)(G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT | G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION);

        am_dbus->priv_->gdbus_connection_ = g_dbus_connection_new_for_address_sync(address,
            flags,
            NULL,
            NULL,
            &error);

        if (error != NULL)
            break;

        am_dbus->priv_->dbus_id_ = g_bus_own_name_on_connection(am_dbus->priv_->gdbus_connection_,  //the type of bus to own a name on
            "com.qualcomm.qti.adk.audiomanager",                                                    //the well-known name to own
            G_BUS_NAME_OWNER_FLAGS_NONE,                                                            //a set of flags from the GBusNameOwnerFlags enumeration
            OnNameAcquired,                                                                         //handler to invoke when name is acquired
            OnNameLost,                                                                             //handler to invoke when name is lost
            user_data,                                                                              //user data to pass to handlers
            NULL);                                                                                  //function for freeing user_data

        if (am_dbus->priv_->dbus_id_ == 0) {
            ADK_LOG_ERROR("Unable to get name on DBus");
            return TRUE;
        }
    } while (false);

    if (error) {
        g_error_free(error);
        return TRUE;
    }

    return FALSE;
}

static gboolean MainloopIsRunning(AudioManagerDBus *am_dbus) {
    // Wake up Create() now that the mainloop is running
    am_dbus->priv_->cond.notify_one();

    return FALSE;
}

static void MainloopThread(AudioManagerDBus *am_dbus) {
    g_main_context_push_thread_default(am_dbus->priv_->thread_main_context_);

    auto *idle_source = g_idle_source_new();
    g_source_set_callback(idle_source, (GSourceFunc)MainloopIsRunning, am_dbus, NULL);
    g_source_attach(idle_source, am_dbus->priv_->thread_main_context_);

    g_main_loop_run(am_dbus->priv_->main_loop_);

    g_source_destroy(idle_source);
    g_main_context_pop_thread_default(am_dbus->priv_->thread_main_context_);
    g_source_unref(idle_source);
}

AudioManagerDBus::AudioManagerDBus(adk::audiomanager::AudioManager *am) {
    priv_ = std::make_shared<Private>(am);
}

void *AudioManagerDBus::GetDBusConnection(DBusConnectionType type) {
    if (DBusConnectionType::SESSION_BUS == type) {
        return priv_->gdbus_connection_;
    } else {
        return NULL;
    }
}

void *AudioManagerDBus::GetDBusThreadContext() {
    return priv_->thread_main_context_;
}

void *AudioManagerDBus::GetDBusProcessThreadMutex(DBusConnectionType type) {
    return NULL;
}

void AudioManagerDBus::ProcessDBusRequest() {
}

void AudioManagerDBus::AudioManagerDBusInit() {
    priv_->thread_main_context_ = g_main_context_new();
    priv_->main_loop_ = g_main_loop_new(priv_->thread_main_context_, FALSE);

    std::unique_lock<std::mutex> lock(priv_->mutex);

    // Start up a thread for receiving callbacks
    priv_->thread = std::thread(MainloopThread, this);

    // Wait until the thread is actually created
    priv_->cond.wait(lock);

    priv_->source = g_idle_source_new();
    g_source_set_callback(priv_->source, (GSourceFunc)GDBusInit, this, NULL);
    g_source_attach(priv_->source, priv_->thread_main_context_);

    // Wait until the dbus session is actually created
    priv_->cond.wait(lock);
}

void AudioManagerDBus::AudioManagerDBusDeInit() {
    if (priv_->main_loop_)
        g_main_loop_quit(priv_->main_loop_);

    // Wait until the thread has actually shut down
    if (priv_->thread.joinable())
        priv_->thread.join();

    if (priv_->main_loop_)
        g_main_loop_unref(priv_->main_loop_);

    if (priv_->thread_main_context_)
        g_main_context_unref(priv_->thread_main_context_);

    if (priv_->source) {
        g_source_destroy(priv_->source);
        g_source_unref(priv_->source);
    }

    if (priv_->gdbus_connection_) {
        g_dbus_connection_close_sync(priv_->gdbus_connection_, NULL, NULL);
        g_dbus_connection_flush_sync(priv_->gdbus_connection_, NULL, NULL);
        g_object_unref(priv_->gdbus_connection_);
        priv_->gdbus_connection_ = NULL;
    }

    if (priv_->dbus_id_)
        g_bus_unown_name(priv_->dbus_id_);
}

}  // namespace audiomanager
}  // namespace adk
