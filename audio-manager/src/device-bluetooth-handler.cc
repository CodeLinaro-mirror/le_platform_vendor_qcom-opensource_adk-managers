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

#include <poll.h>

#include <sys/eventfd.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <functional>
#include <sstream>

#include "adk/log.h"
#include "device-bluetooth-handler.h"
#include "device-controller.h"

#define LOGTAG "DEVICE_BLUETOOTHHANDLER "

const char *const BT_ADAPTER_PROP_CHANGED_MATCH =
    "type='signal',sender='org.bluez',"
    "interface='org.freedesktop.DBus.Properties',"
    "member='PropertiesChanged',"
    "path='/org/bluez/hci0',"
    "arg0='org.bluez.Adapter1'";

BluetoothHandler::BluetoothHandler(adk::audiomanager::IAudioManager &audio_manager)
    : audio_manager_(audio_manager)
    , bt_audio_(audio_manager)
    , bt_control_(audio_manager) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
}

BluetoothHandler::~BluetoothHandler() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
}

void BluetoothHandler::AddListeners() {
}

void BluetoothHandler::AddSender() {
}

void BluetoothHandler::Init() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    if (sd_bus_open_system(&sys_bus_) < 0) {
        ADK_LOG_ERROR(LOGTAG "System Bus is not Initialised: %s",
            strerror(errno));
    } else {
        if (sd_bus_request_name(sys_bus_,
                "org.mpris.MediaPlayer2.btplayerproxy", 0)
            < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to acquire "
                "org.mpris.MediaPlayer2.btplayerproxy name on system bus");
        }
    }

    // Perform all the sync call before creating the process thread
    bt_audio_.Init(sys_bus_);
    bt_control_.Init(sys_bus_);

    InitAdapterState();
    AddBluezAdapterPropChangeHandler();

    sys_dbus_thread_ = std::move(
        std::thread(&BluetoothHandler::ProcessSysBusRequests, this));
}

void BluetoothHandler::Deinit() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    bt_control_.Deinit();
    bt_audio_.Deinit();
    eventfd_write(thread_stop_fd_, 1ULL);
    thread_stop_fd_ = -1;

    if (sys_dbus_thread_.joinable())
        sys_dbus_thread_.join();

    sd_bus_flush_close_unref(sys_bus_);
}

void BluetoothHandler::AddBluezAdapterPropChangeHandler() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    int r = sd_bus_add_match(sys_bus_, NULL, BT_ADAPTER_PROP_CHANGED_MATCH,
        bluez_adapter_properties_changed_cb, this);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG
            "Failed to add bt_properties changed match "
            "err: %s",
            strerror(-r));
    }
}

void BluetoothHandler::ProcessSysBusRequests() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    struct pollfd fds_[2];

    thread_stop_fd_ = eventfd(0, 0);

    if (thread_stop_fd_ == -1) {
        ADK_LOG_ERROR(LOGTAG "Stop eventfd creation failed: %s",
            strerror(errno));
    }

    ADK_LOG_DEBUG(LOGTAG "Stopfd created: %d", thread_stop_fd_);

    fds_[0].fd = thread_stop_fd_;
    fds_[0].events = POLLIN;

    fds_[1].fd = sd_bus_get_fd(sys_bus_);
    fds_[1].events = POLLIN;

    for (;;) {
        /* Process requests */
        int r = sd_bus_process(sys_bus_, NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to process system bus: %s",
                strerror(-r));
        }

        /* we processed a request, try to process another one, right-away */
        if (r > 0) {
            continue;
        }

        /// Wait for the next request to process
        poll(fds_, 2, -1);
        if (fds_[0].revents & POLLIN) {
            ADK_LOG_DEBUG(LOGTAG "Stop triggered, exiting process system bus");
            break;
        }
    }
}

void BluetoothHandler::InitAdapterState() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    int r;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;
    // Adpater state
    int powered_status = 0;

    do {
        r = sd_bus_call_method(sys_bus_, BLUEZ_SERVICE, BLUEZ_SERVICE_HCI_PATH,
            "org.freedesktop.DBus.Properties", "Get", &error, &m, "ss",
            BLUEZ_ADAPTER1_INTF, "Powered");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to issue Adapter1.Get(Powered) call "
                "err msg:%s",
                error.message);
            break;
        }

        r = sd_bus_message_enter_container(m, 'v', "b");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Container parsing failed, message:%s",
                strerror(-r));
            break;
        }

        r = sd_bus_message_read_basic(m, 'b', &powered_status);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to parse response message:%s",
                strerror(-r));
            break;
        }

        ADK_LOG_INFO(LOGTAG "powered_status %d\n", powered_status);

        r = sd_bus_message_exit_container(m);
    } while (false);

    AdapterPowerStateChanged(powered_status);
}

void BluetoothHandler::AdapterPowerStateChanged(int newState) {
    ADK_LOG_DEBUG(LOGTAG "%s powered: %d", __func__, newState);

    if (adapter_pwr_status_ != newState) {
        if (newState) {
            bt_audio_.HandlePowerOn();
            bt_control_.HandlePowerOn();
        } else {
            bt_audio_.HandlePowerOff();
            bt_control_.HandlePowerOff();
        }
        adapter_pwr_status_ = newState;
    }
}

int BluetoothHandler::bluez_adapter_properties_changed_cb(sd_bus_message *m,
    void *userdata, sd_bus_error *err) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BluetoothHandler *btHandler = static_cast<BluetoothHandler *>(userdata);

    do {
        int r;
        const char *contents = NULL;
        char type;

        r = sd_bus_message_read_basic(m, 's', &contents);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "container parsing err: %s\n", strerror(-r));
            break;
        }

        r = sd_bus_message_peek_type(m, &type, &contents);
        if (type != SD_BUS_TYPE_ARRAY) {
            ADK_LOG_ERROR(LOGTAG "container parsing err: Invalid Type %c",
                type);
            break;
        }
        r = sd_bus_message_enter_container(m, type, contents);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "container parsing err: %s\n", strerror(-r));
            break;
        }

        for (;;) {
            r = sd_bus_message_peek_type(m, &type, &contents);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "parsing err: %s\n", strerror(-r));
                break;
            }

            if (r == 0)
                break;

            r = sd_bus_message_enter_container(m, type, contents);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "parsing err: %s\n", strerror(-r));
                break;
            }

            r = sd_bus_message_read_basic(m, 's', &contents);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "error parsing property name err: %s",
                    strerror(-r));
                break;
            }

            std::string prop_name(contents);

            if (prop_name.compare("Powered") == 0) {
                int powered = 0;

                r = sd_bus_message_enter_container(m, 'v', "b");

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "container parsing err: %s\n",
                        strerror(-r));
                    break;
                }

                r = sd_bus_message_read_basic(m, 'b', &powered);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG
                        "error parsing Adapter1 property Powered "
                        "err: %s",
                        strerror(-r));
                    break;
                }

                ADK_LOG_INFO(LOGTAG "org.bluez.Adapter1 Powered state : %d",
                    powered);

                btHandler->AdapterPowerStateChanged(powered);

                r = sd_bus_message_exit_container(m);
                break;
            } else {
                /// Skip Processing of the rest of the containers data of variant type
                r = sd_bus_message_skip(m, "v");
            }

            r = sd_bus_message_exit_container(m);
        }

        r = sd_bus_message_exit_container(m);
    } while (0);

    return 0;
}
