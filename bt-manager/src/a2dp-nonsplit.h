/*
 * Copyright (c) 2019, 2021, The Linux Foundation. All rights reserved.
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
 *  @file    a2dp-nonsplit.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef BTMANAGER_SRC_A2DP_NONSPLIT_H_
#define BTMANAGER_SRC_A2DP_NONSPLIT_H_

#include <systemd/sd-bus.h>
#include <mutex>
#include <utility>

#include "adk/log.h"
#include "device-bluetooth-handler.h"
#include "ia2dpdata.h"

class A2dpNonsplit : public IA2dpData {
 public:
    A2dpNonsplit(adk::btmanager::BluetoothHandler &bt_handler, std::pair<sd_bus *, std::mutex *> sys_bus);
    ~A2dpNonsplit();

    virtual void HandlePowerOn();
    virtual void HandlePowerOff();
    virtual void SetAsyncSystemd(bool status);
    virtual int OnBluezTransportPropChange(sd_bus_message *m, sd_bus_error *ret_error);
    virtual int OnBluezInterfaceRemoved(sd_bus_message *m, sd_bus_error *ret_error);

 private:
    sd_bus *sys_bus_;
    std::mutex *sys_bus_mtx_ = NULL;
    adk::btmanager::BluetoothHandler &bt_handler_;
};

#endif /* BTMANAGER_SRC_A2DP_NONSPLIT_H_ */
