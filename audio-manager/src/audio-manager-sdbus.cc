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
 *  @file    audio-manager-sdbus.cc
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#include <poll.h>
#include <sys/eventfd.h>
#include <systemd/sd-bus.h>
#include <thread>
#include "adk/log.h"
#include "audio-manager.h"

namespace adk {
namespace audiomanager {

typedef struct SystemdBus_ {
    std::thread thread_;
    sd_bus *connection_;
    int thread_stop_fd_;
    std::mutex bus_mtx_;
} SystemdBus;

struct Private {
    explicit Private(adk::audiomanager::AudioManager *am) {
        audio_manager_ = am;
    }

    SystemdBus bus_[DBusConnectionType::TYPE_COUNT];
    adk::audiomanager::AudioManager *audio_manager_;
};

static void InitBus(AudioManagerDBus *am_dbus, DBusConnectionType type) {
    if (DBusConnectionType::PA_ADDRESS_BUS == type) {
        int r = sd_bus_new(&(am_dbus->priv_->bus_[type].connection_));
        if (r < 0) {
            ADK_LOG_ERROR("PA Address bus Creation Failed with %d - %s", r, strerror(-r));
            return;
        }
        r = sd_bus_set_address(am_dbus->priv_->bus_[type].connection_, "unix:path=/var/run/pulse/dbus-socket");
        if (r < 0) {
            ADK_LOG_ERROR("Set PA bus address Failed %d - %s", r, strerror(-r));
            sd_bus_unref(am_dbus->priv_->bus_[type].connection_);
            return;
        }
        r = sd_bus_set_anonymous(am_dbus->priv_->bus_[type].connection_, 1);
        if (r < 0) {
            ADK_LOG_ERROR("PA bus set anonymous Failed: %d - %s", r, strerror(-r));
            sd_bus_unref(am_dbus->priv_->bus_[type].connection_);
            return;
        }
        r = sd_bus_start(am_dbus->priv_->bus_[type].connection_);
        if (r < 0) {
            ADK_LOG_ERROR("Couldn't Start the PA Address Bus\n");
            sd_bus_unref(am_dbus->priv_->bus_[type].connection_);
            return;
        }
    } else {
        if (DBusConnectionType::SESSION_BUS == type) {
            if (sd_bus_open_user(&(am_dbus->priv_->bus_[type].connection_)) < 0) {
                ADK_LOG_ERROR("Session Bus is not Initialised\n");
                return;
            }
        } else {
            if (sd_bus_open_system(&(am_dbus->priv_->bus_[type].connection_)) < 0) {
                ADK_LOG_ERROR("System Bus is not Initialised\n");
                return;
            }
        }
        if (sd_bus_request_name(am_dbus->priv_->bus_[type].connection_, "com.qualcomm.qti.adk.audiomanager", 0) < 0) {
            ADK_LOG_ERROR("Failed to acquire name on bus\n");
        }

        int r = sd_bus_add_object_manager(am_dbus->priv_->bus_[type].connection_, NULL, "/");
        if (r < 0) {
            ADK_LOG_ERROR("Failed to add object manager on root object path: %d - %s\n", -r, strerror(-r));
        }
    }
    ADK_LOG_INFO("%s type:%d bus: %p mutex:%p", __func__, type, am_dbus->priv_->bus_[type].connection_, &(am_dbus->priv_->bus_[type].bus_mtx_));
}

static void DeinitBus(AudioManagerDBus *am_dbus, DBusConnectionType type) {
    eventfd_write(am_dbus->priv_->bus_[type].thread_stop_fd_, 1ULL);
    am_dbus->priv_->bus_[type].thread_stop_fd_ = -1;
    if (am_dbus->priv_->bus_[type].thread_.joinable())
        am_dbus->priv_->bus_[type].thread_.join();
    sd_bus_flush_close_unref(am_dbus->priv_->bus_[type].connection_);
}

static void ProcessRequest(AudioManagerDBus *am_dbus, DBusConnectionType type) {
    struct pollfd fds_[2];
    int r;
    ADK_LOG_INFO(" ProcessRequest %d\n", type);
    am_dbus->priv_->bus_[type].thread_stop_fd_ = eventfd(0, 0);

    fds_[0].fd = am_dbus->priv_->bus_[type].thread_stop_fd_;
    fds_[0].events = POLLIN;

    fds_[1].fd = sd_bus_get_fd(am_dbus->priv_->bus_[type].connection_);
    fds_[1].events = POLLIN;

    for (;;) {
        /* Process requests */
        {
            std::lock_guard<std::mutex> bus_lock(am_dbus->priv_->bus_[type].bus_mtx_);
            r = sd_bus_process(am_dbus->priv_->bus_[type].connection_, NULL);
            if (r < 0) {
                ADK_LOG_ERROR("Failed to process bus request: %s\n", strerror(-r));
            }
        }
        /* we processed a request, try to process another one, right-away */
        if (r > 0) {
            continue;
        }

        /// Wait for the next request to process
        poll(fds_, 2, -1);
        if (fds_[0].revents & POLLIN) {
            break;
        }
    }
}

AudioManagerDBus::AudioManagerDBus(adk::audiomanager::AudioManager *am) {
    priv_ = std::make_shared<Private>(am);
}

void *AudioManagerDBus::GetDBusConnection(DBusConnectionType type) {
    return priv_->bus_[type].connection_;
}

void *AudioManagerDBus::GetDBusThreadContext() {
    return nullptr;
}

void *AudioManagerDBus::GetDBusProcessThreadMutex(DBusConnectionType type) {
    return &(priv_->bus_[type].bus_mtx_);
}

void AudioManagerDBus::ProcessDBusRequest() {
    priv_->bus_[DBusConnectionType::SESSION_BUS].thread_ = std::move(std::thread(ProcessRequest, this, DBusConnectionType::SESSION_BUS));
    priv_->bus_[DBusConnectionType::SYSTEM_BUS].thread_ = std::move(std::thread(ProcessRequest, this, DBusConnectionType::SYSTEM_BUS));
    priv_->bus_[DBusConnectionType::PA_ADDRESS_BUS].thread_ = std::move(std::thread(ProcessRequest, this, DBusConnectionType::PA_ADDRESS_BUS));
}

void AudioManagerDBus::AudioManagerDBusInit() {
    InitBus(this, DBusConnectionType::SESSION_BUS);
    InitBus(this, DBusConnectionType::SYSTEM_BUS);
    InitBus(this, DBusConnectionType::PA_ADDRESS_BUS);
}

void AudioManagerDBus::AudioManagerDBusDeInit() {
    DeinitBus(this, DBusConnectionType::SESSION_BUS);
    DeinitBus(this, DBusConnectionType::SYSTEM_BUS);
    DeinitBus(this, DBusConnectionType::PA_ADDRESS_BUS);
}

}  // namespace audiomanager
}  // namespace adk
