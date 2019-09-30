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

#include <pulse/pulseaudio.h>

#include "a2dp-nonsplit.h"
#include "audio-manager.h"

#include "adk/log.h"
#include "device-bluetooth-handler.h"

#define LOGTAG "A2DP_NONSPLIT "

A2dpNonsplit::A2dpNonsplit(adk::audiomanager::IAudioManager &audio_manager,
    std::pair<sd_bus *, std::mutex *> sys_bus)
    : audio_manager_(audio_manager), sys_bus_(sys_bus.first), sys_bus_mtx_(sys_bus.second) {
    ADK_LOG_DEBUG(LOGTAG "%s ", __func__);
}

A2dpNonsplit::~A2dpNonsplit() {
    ADK_LOG_DEBUG("%s", __func__);
    if (sys_bus_mtx_)
        sys_bus_mtx_ = NULL;
}

void A2dpNonsplit::HandlePowerOn() {
    ADK_LOG_DEBUG(LOGTAG "%s ", __func__);
}

void A2dpNonsplit::HandlePowerOff() {
    ADK_LOG_DEBUG(LOGTAG "%s ", __func__);
}

void A2dpNonsplit::SetAsyncSystemd(bool status) {
    ADK_LOG_DEBUG(LOGTAG "%s %d", __func__, status);
}

int A2dpNonsplit::OnBluezTransportPropChange(sd_bus_message *m, sd_bus_error *ret_error) {
    return 0;
}

int A2dpNonsplit::OnBluezInterfaceRemoved(sd_bus_message *m, sd_bus_error *ret_error) {
    return 0;
}
