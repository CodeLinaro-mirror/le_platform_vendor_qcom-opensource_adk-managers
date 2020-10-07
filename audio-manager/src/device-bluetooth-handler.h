/*
 * Copyright (c) 2018-2020, The Linux Foundation. All rights reserved.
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
 *  @file    device-bluetooth-handler.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef AUDIOMANAGER_SRC_DEVICE_BLUETOOTHHANDLER_H_
#define AUDIOMANAGER_SRC_DEVICE_BLUETOOTHHANDLER_H_

#include <mutex>
#include <thread>
#include <utility>

#include <systemdq/sd-bus.h>

#include "audio-manager.h"
#include "bt-audio.h"
#include "bt-control.h"

using adk::msg::AdkMessage;

const char *const BLUEZ_SERVICE = "org.bluez";
const char *const BLUEZ_SERVICE_PATH = "/org/bluez";
const char *const BLUEZ_SERVICE_HCI_PATH = "/org/bluez/hci0";
const char *const BLUEZ_MEDIA1_INTF = "org.bluez.Media1";
const char *const BLUEZ_MEDIAENDPOINT1_INTF = "org.bluez.MediaEndpoint1";
const char *const BLUEZ_MEDIATRANSPORT1_INTF = "org.bluez.MediaTransport1";
const char *const BLUEZ_ADAPTER1_INTF = "org.bluez.Adapter1";
const char *const BLUEZ_PROFILE1_INTF = "org.bluez.Profile1";
const char *const BLUEZ_PROFILEMANAGER1_INTF = "org.bluez.ProfileManager1";
const char *const OFONO_CALLVOLUME_INTF = "org.ofono.CallVolume";

class BluetoothHandler : public adk::audiomanager::IController {
 public:
    BluetoothHandler(adk::audiomanager::IAudioManager &audio_manager);
    ~BluetoothHandler();

    virtual void AddListeners();
    virtual void AddSender();
    virtual void Init();
    virtual void Deinit();

#ifdef UNIT_TESTS
    BtControl *GetBtControlObject() {
        return &bt_control_;
    }
#endif

 private:
    sd_bus *sys_bus_ = NULL;
    std::thread sys_dbus_thread_;
    int thread_stop_fd_;
    std::mutex sys_bus_mtx_;
    adk::audiomanager::IAudioManager &audio_manager_;

    BtControl bt_control_;
    BtAudio bt_audio_;
    int adapter_pwr_status_ = 0;

    void HandleAudioBtControl(const AdkMessage &command);

    void ProcessBtSystemBusRequest();
    void SetupMatchHandlers();
    void AdapterPowerStateChanged(int newState);
    void InitAdapterState();
    void BtDaemonAppeared();

    // DBus Async callback handlers
    static int adapter_get_power_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int bluez_adapter_properties_changed_cb(sd_bus_message *m,
        void *userdata, sd_bus_error *err);
    static int system_bus_name_owner_changed_cb(sd_bus_message *m,
        void *userdata, sd_bus_error *err);
};
#endif  //AUDIOMANAGER_SRC_DEVICE_BLUETOOTHHANDLER_H_
