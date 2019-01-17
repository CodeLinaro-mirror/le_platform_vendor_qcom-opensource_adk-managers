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

#include "device-arm-loopback.h"
#include "adk/log.h"
#include "device-controller.h"

ARMLoopback::ARMLoopback(
    DeviceController &device_controller)
    : device_controller_(device_controller) {
    sd_bus_open_system(&bus);
    int r = sd_bus_request_name(bus, "com.qualcomm.qti.adk.audiomanager.devicecontroller.arm", 0);
    if (r < 0) {
        ADK_LOG_INFO("Failed to get name for bus error= %s\n", strerror(-r));
    }
}

ARMLoopback::~ARMLoopback() {
    TeardownLoopback();
    sd_bus_unref(bus);
}

void ARMLoopback::CreateLoopback(std::string src_name, std::list<std::string> &snk_names) {
    int r;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;
    TeardownLoopback();

    // Set the Source Device port to selected src incase of linein/hdmi/spdif
    // if the source is BT, it has to be setup upon availability of the bt source device

    if (src_name == "linein") {
        // Set the qahw source device active port to the selected port
        pa_context_set_source_port_by_name(device_controller_.GetPAContext(), "regular0", src_name.c_str(), simple_cb, NULL);
        // TODO: need to wait for set port cb
        // Create a Loopback module from Selected Source to the default sink
        pa_context_load_module(device_controller_.GetPAContext(), "module-loopback", "source=regular0 sink_input_properties=media.role=music", load_module_cb, this);
    } else if (src_name == "bluetooth") {
        // Get the Bluetooth Source Device and create a loopback
        std::string pa_bt_dev_name = device_controller_.GetBluetoothSourceDevice();
        if (!(pa_bt_dev_name == "")) {
            std::string arg_src = "source=" + pa_bt_dev_name;
            pa_context_load_module(device_controller_.GetPAContext(), "module-loopback", arg_src.c_str(), load_module_cb, this);
        }
    } else if (src_name == "hdmi-in") {
        r = sd_bus_call_method(bus,
            "org.freedesktop.systemd1",
            "/org/freedesktop/systemd1",
            "org.freedesktop.systemd1.Manager",
            "StartUnit",
            &error,
            &m,
            "ss",
            "hdmi-player.service",
            "replace");
        if (r < 0) {
            ADK_LOG_INFO("Failed to issue start unit method call for hdmi with error= %s r=%s\n", error.message, strerror(-r));
        }
    } else if (src_name == "spdif-in") {
        r = sd_bus_call_method(bus,
            "org.freedesktop.systemd1",
            "/org/freedesktop/systemd1",
            "org.freedesktop.systemd1.Manager",
            "StartUnit",
            &error,
            &m,
            "ss",
            "spdif-player.service",
            "replace");
        if (r < 0) {
            ADK_LOG_INFO("Failed to issue start unit method call for spdif with error= %s r=%s\n", error.message, strerror(-r));
        }
    }
    sd_bus_error_free(&error);
    if (m != NULL)
        sd_bus_message_unref(m);
}

void ARMLoopback::TeardownLoopback() {
    int r;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;

    if (loopback_id_ != PA_INVALID_INDEX) {
        // There is a existing ARM loopback which first needs to the removed
        pa_context_unload_module(device_controller_.GetPAContext(), loopback_id_, simple_cb, NULL);
        // TODO: Should we wait for successful unloading ???
    }
    std::string src = device_controller_.GetSelectedSource();
    if (src == "hdmi-in") {
        r = sd_bus_call_method(bus,
            "org.freedesktop.systemd1",
            "/org/freedesktop/systemd1",
            "org.freedesktop.systemd1.Manager",
            "StopUnit",
            &error,
            &m,
            "ss",
            "hdmi-player.service",
            "replace");
        if (r < 0) {
            ADK_LOG_INFO("Failed to issue stop unit method call with error= %s r=%s\n", error.message, strerror(-r));
        }
    } else if (src == "spdif-in") {
        r = sd_bus_call_method(bus,
            "org.freedesktop.systemd1",
            "/org/freedesktop/systemd1",
            "org.freedesktop.systemd1.Manager",
            "StopUnit",
            &error,
            &m,
            "ss",
            "spdif-player.service",
            "replace");
        if (r < 0) {
            ADK_LOG_INFO("Failed to issue stop unit method call with error= %s r=%s\n", error.message, strerror(-r));
        }
    }
    sd_bus_error_free(&error);
    if (m != NULL)
        sd_bus_message_unref(m);
}

void ARMLoopback::load_module_cb(pa_context *c, uint32_t idx, void *userdata) {
    ARMLoopback *alb = static_cast<ARMLoopback *>(userdata);
    if (idx == PA_INVALID_INDEX) {
        ADK_LOG_INFO("Loopback Module load Failure %s\n", pa_strerror(pa_context_errno(c)));
        return;
    }
    alb->loopback_id_ = idx;
    ADK_LOG_INFO("Loopback Module load Successfull with ID %u\n", idx);
}

void ARMLoopback::simple_cb(pa_context *c, int success, void *userdata) {
    if (success) {
        ADK_LOG_INFO("%s Success\n", __func__);
    } else {
        ADK_LOG_INFO("%s Failure\n", __func__);
    }
}
