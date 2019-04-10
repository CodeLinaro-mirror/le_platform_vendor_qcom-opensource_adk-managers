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

#include "bt-audio.h"
#include "a2dp-nonsplit.h"
#include "a2dp-split.h"
#include "adk/log.h"
#include "device-bluetooth-handler.h"

#define LOGTAG "BT_AUDIO "

BtAudio::BtAudio(adk::audiomanager::IAudioManager &audio_manager)
    : audio_manager_(audio_manager) {
}

void BtAudio::Init(sd_bus *sys_bus) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    sys_bus_ = sys_bus;
    InitSplitMode();

    a2dp_data_->Init();
}

void BtAudio::Deinit() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    a2dp_data_->Deinit();
    delete a2dp_data_;
}

void BtAudio::InitSplitMode() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;

    int splitmode_status = 0;

    do {
        int r = sd_bus_call_method(sys_bus_, BLUEZ_SERVICE,
            BLUEZ_SERVICE_HCI_PATH, "org.freedesktop.DBus.Properties",
            "Get", &error, &m, "ss", BLUEZ_ADAPTER1_INTF, "SplitMode");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to issue SplitMode.Get(SplitMode) sync call:%s\n",
                error.message);
            break;
        }

        r = sd_bus_message_enter_container(m, 'v', "b");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Container parsing failed, message:%s\n",
                strerror(-r));
            break;
        }

        r = sd_bus_message_read_basic(m, 'b', &splitmode_status);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to parse response message:%s\n",
                strerror(-r));
            break;
        }

        ADK_LOG_INFO(LOGTAG "splitmode_status %d\n", splitmode_status);

        r = sd_bus_message_exit_container(m);
    } while (false);

    if (splitmode_status) {
        a2dp_data_ = new A2dpSplit(audio_manager_, sys_bus_);
    } else {
        a2dp_data_ = new A2dpNonsplit(audio_manager_, sys_bus_);
    }
    if (NULL != m)
        sd_bus_message_unref(m);
    sd_bus_error_free(&error);

    std::shared_ptr<adk::audiomanager::EventMsg> msg(
        new adk::audiomanager::EventMsg());
    msg->data.split_mode = splitmode_status;
    audio_manager_.PostEvent(
        adk::audiomanager::IAudioManager::Event::SplitModeStatus, msg);
}

void BtAudio::HandlePowerOn() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    a2dp_data_->HandlePowerOn();
}
void BtAudio::HandlePowerOff() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    a2dp_data_->HandlePowerOff();
}
