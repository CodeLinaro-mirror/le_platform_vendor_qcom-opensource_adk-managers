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

struct Private {
    explicit Private(adk::audiomanager::AudioManager *am) {
        audio_manager_ = am;
    }

    std::thread dbus_thread_;
    sd_bus *sdbus_connection_;
    int stop_fd_;
    adk::audiomanager::AudioManager *audio_manager_;
};

static void ProcessRequest(AudioManagerDBus *am_dbus) {
    struct pollfd fds_[2];

    am_dbus->priv_->stop_fd_ = eventfd(0, 0);

    fds_[0].fd = am_dbus->priv_->stop_fd_;
    fds_[0].events = POLLIN;

    fds_[1].fd = sd_bus_get_fd(am_dbus->priv_->sdbus_connection_);
    fds_[1].events = POLLIN;

    for (;;) {
        /* Process requests */
        int r = sd_bus_process(am_dbus->priv_->sdbus_connection_, NULL);
        if (r < 0) {
            ADK_LOG_ERROR("Failed to process bus: %s\n", strerror(-r));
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

void *AudioManagerDBus::GetDBusConnection() {
    return priv_->sdbus_connection_;
}

void *AudioManagerDBus::GetDBusThreadContext() {
    return nullptr;
}

void AudioManagerDBus::ProcessDBusRequest() {
    priv_->dbus_thread_ = std::move(std::thread(ProcessRequest, this));
}

void AudioManagerDBus::AudioManagerDBusInit() {
    if (sd_bus_open_user(&priv_->sdbus_connection_) < 0) {
        ADK_LOG_ERROR("D-Bus is not Initialised\n");
    }

    if (sd_bus_request_name(priv_->sdbus_connection_, "com.qualcomm.qti.adk.audiomanager", 0) < 0) {
        ADK_LOG_ERROR("Failed to acquire name on user bus\n");
    }

    int r = sd_bus_add_object_manager(priv_->sdbus_connection_, NULL, "/");
    if (r < 0) {
        ADK_LOG_ERROR( "Failed to add object manager on root object path: %d - %s\n", -r, strerror(-r));
    }
}

void AudioManagerDBus::AudioManagerDBusDeInit() {
    eventfd_write(priv_->stop_fd_, 1ULL);
    priv_->stop_fd_ = -1;
    priv_->dbus_thread_.join();
    sd_bus_flush_close_unref(priv_->sdbus_connection_);
}

}  // namespace audiomanager
}  // namespace adk
