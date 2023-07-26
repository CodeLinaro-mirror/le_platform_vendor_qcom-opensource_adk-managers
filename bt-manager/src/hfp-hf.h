/*
 * Copyright (c) 2020-2021, The Linux Foundation. All rights reserved.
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

/*******************************************************************************************
 *  @file    hfp-hf.h
 *  @brief   Hands Free Profile HandsFree role
 *
 *  DESCRIPTION
 *    The HFP Bluetooth profile defines the way in which a hands-free device
 *    (i.e. a wearable headset or in-car device) may be used to place and receive
 *    calls to and from a remote gateway device (i.e. mobile phone).
 *    Hands-Free role (HF) – This is the role for the device acting as the Audio Gateway’s
 *    remote audio input and output mechanism. It also provides some remote control means.
 *******************************************************************************************/
#ifndef HFP_HF_
#define HFP_HF_

#include <systemd/sd-bus.h>
#include <mutex>
#include "device-bluetooth-handler.h"

class HfpHf {
  public:
    HfpHf(adk::btmanager::BluetoothHandler &bt_handler, std::pair<sd_bus *, std::mutex *> sys_bus);
    ~HfpHf();

    void RegisterProfile();
    void UnregisterProfile();
    void SetAsyncSystemd(bool status);

  private:
    int CreatePABtHfpDevice(const char *encoding,
                            uint32_t rate,
                            const char *format,
                            const char *map,
                            const char *path);
    int SetParamPABtHfpDevice(const char *param,
                              const char *path);
    int RemovePABtHfpDevice(const char *path);

    void HandleCallVolumeMicMuteEvent(std::shared_ptr<adk::btmanager::EventMsg> msg);
    void HandleCallVolumeSpeakerVolumeEvent(std::shared_ptr<adk::btmanager::EventMsg> msg);

    static int sd_release(sd_bus_message *m,
                          void *userdata,
                          sd_bus_error *ret_error);
    static int sd_newConnection(sd_bus_message *m,
                                void *userdata,
                                sd_bus_error *ret_error);
    static int sd_requestDisconnection(sd_bus_message *m,
                                       void *userdata,
                                       sd_bus_error *ret_error);
    static int sd_profilemgrHandlerCb(sd_bus_message *m,
                                      void *userdata,
                                      sd_bus_error *ret_error);

    sd_bus *sys_bus_;
    std::mutex *sys_bus_mtx_ = NULL;
    sd_bus_slot *sdbusSlot_;
    bool sd_async_;

    adk::btmanager::BluetoothHandler &bt_handler_;
    const char* device_path_;

    int mic_mute_event_key_;
    int speaker_vol_event_key_;
};
#endif /* HFP_HF_ */
