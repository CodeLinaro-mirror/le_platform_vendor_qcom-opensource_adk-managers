/*
 * Copyright (c) 2019-2021, The Linux Foundation. All rights reserved.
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

const char *const BT_TRANSPORT_PROP_CHANGED_MATCH =
    "type='signal',sender='org.bluez',"
    "interface='org.freedesktop.DBus.Properties',"
    "member='PropertiesChanged',"
    "arg0='org.bluez.MediaTransport1'";

const char *const BT_INTF_REM_MATCH =
    "type='signal',sender='org.bluez',path='/',"
    "interface='org.freedesktop.DBus.ObjectManager',member='InterfacesRemoved'";

BtAudio::BtAudio(adk::btmanager::BluetoothHandler &bt_handler)
    : bt_handler_(bt_handler) {
}

void BtAudio::Init(std::pair<sd_bus *, std::mutex *> sys_bus) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    sys_bus_ = sys_bus.first;
    sys_bus_mtx_ = sys_bus.second;

    int r = sd_bus_add_match(sys_bus_, NULL, BT_TRANSPORT_PROP_CHANGED_MATCH,
        bluez_transport_properties_changed_cb, this);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to add bt_properties changed match err: %s\n",
            strerror(-r));
    }

    r = sd_bus_add_match(sys_bus_, NULL, BT_INTF_REM_MATCH,
        on_bluez_interface_removed, this);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to add bt_intf-removed match err: %s\n",
            strerror(-r));
    }

    hfphf_ = new HfpHf(bt_handler_, std::make_pair(sys_bus_, sys_bus_mtx_));

    InitSplitMode(true);
}

void BtAudio::Deinit() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    if (a2dp_data_) {
        delete a2dp_data_;
        a2dp_data_ = NULL;
    }
    delete hfphf_;
    hfphf_ = NULL;
    if (sys_bus_mtx_)
        sys_bus_mtx_ = NULL;
}
void BtAudio::InitSplitMode(bool startup) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;

    do {
        if (startup) {
            int splitmode_status = 0;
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
            r = sd_bus_message_exit_container(m);

            ADK_LOG_INFO(LOGTAG "splitmode_status %d\n", splitmode_status);
            OnSplitModeUpdate(splitmode_status);
        } else {
            int ret = sd_bus_call_method_async(sys_bus_, NULL,
                BLUEZ_SERVICE, BLUEZ_SERVICE_HCI_PATH,
                "org.freedesktop.DBus.Properties", "Get", get_split_mode_cb, this, "ss",
                BLUEZ_ADAPTER1_INTF, "SplitMode");
            if (ret < 0)
                ADK_LOG_ERROR(LOGTAG "Failed to issue SplitMode.Get(SplitMode) async call:\n");
        }

    } while (false);

    if (NULL != m)
        sd_bus_message_unref(m);
    sd_bus_error_free(&error);
}

void BtAudio::SetAsyncSystemd(bool status) {
    ADK_LOG_DEBUG(LOGTAG "%s %d", __func__, status);
    // Post init all the dbus methods have to be async
    sd_async_ = status;
    if (a2dp_data_)
        a2dp_data_->SetAsyncSystemd(sd_async_);
    hfphf_->SetAsyncSystemd(sd_async_);
}

void BtAudio::HandlePowerOn() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    if (a2dp_data_)
        a2dp_data_->HandlePowerOn();
    hfphf_->RegisterProfile();
}
void BtAudio::HandlePowerOff() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    if (a2dp_data_)
        a2dp_data_->HandlePowerOff();
    hfphf_->UnregisterProfile();
}

void BtAudio::OnSplitModeUpdate(int mode) {
    if (a2dp_data_) {
        ADK_LOG_ERROR(LOGTAG "Something Wrong SplitMode Won't be Updated without config update Mode: %d\n", mode);
        delete a2dp_data_;
        a2dp_data_ = NULL;
    }
    bt_mode_ = mode;
    bt_handler_.UpdateSplitMode(mode);
    if (mode) {
        a2dp_data_ = new A2dpSplit(bt_handler_, std::make_pair(sys_bus_, sys_bus_mtx_));
    } else {
        a2dp_data_ = new A2dpNonsplit(bt_handler_, std::make_pair(sys_bus_, sys_bus_mtx_));
    }

    a2dp_data_->SetAsyncSystemd(sd_async_);
}

void BtAudio::onAptxAdModeUpdate(uint8_t mode_am) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    if (bt_mode_) {
        A2dpSplit *a2dp_split = static_cast<A2dpSplit *>(a2dp_data_);
        if(a2dp_split)
            a2dp_split->update_aptx_ad_mode_a2dp_src(mode_am);
    }
    return;
}

void BtAudio::onAptxAdRangeUpdate(uint32_t ttp_offset) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    if (bt_mode_) {
        A2dpSplit *a2dp_split = static_cast<A2dpSplit *>(a2dp_data_);
        if(a2dp_split)
            a2dp_split->update_latency_range_a2dp_sink(ttp_offset);
    }
    return;
}

int BtAudio::getSplitA2dpSinkCodec() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    if (bt_mode_) {
        A2dpSplit *a2dp_split = static_cast<A2dpSplit *>(a2dp_data_);
        if(a2dp_split) {
            int codec = static_cast<int>(a2dp_split->GetCurrentA2dpSinkCodec());
            ADK_LOG_DEBUG(LOGTAG "codec %d", codec);
            return codec;
        }
    }
    // default codec 0 (SBC)
    return 0;
}

int BtAudio::getSplitA2dpSourceCodec() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    if (bt_mode_) {
        A2dpSplit *a2dp_split = static_cast<A2dpSplit *>(a2dp_data_);
        if(a2dp_split) {
            int codec = static_cast<int>(a2dp_split->GetCurrentA2dpSourceCodec());
            ADK_LOG_DEBUG(LOGTAG "codec %d", codec);
            return codec;
        }
    }
    // default codec 0 (SBC)
    return 0;
}

int BtAudio::bluez_transport_properties_changed_cb(sd_bus_message *m,
    void *userdata, sd_bus_error *err) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    BtAudio *btaud = static_cast<BtAudio *>(userdata);
    if (btaud->a2dp_data_)
        btaud->a2dp_data_->OnBluezTransportPropChange(m, err);
    return 0;
}

int BtAudio::on_bluez_interface_removed(sd_bus_message *m, void *userdata,
    sd_bus_error *err) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    BtAudio *btaud = static_cast<BtAudio *>(userdata);
    if (btaud->a2dp_data_)
        btaud->a2dp_data_->OnBluezTransportPropChange(m, err);
    return 0;
}

int BtAudio::get_split_mode_cb(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    const sd_bus_error *e;
    BtAudio *ba = static_cast<BtAudio *>(userdata);
    int r = 0;

    if (ba == NULL)
        return -1;

    e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR(LOGTAG "SplitMode async get failed %d : %s\n", sd_bus_error_get_errno(e), e->message);
        return -1;
    }

    do {
        int splitmode_status = 0;
        r = sd_bus_message_enter_container(m, 'v', "b");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Container parsing failed, message:%s\n", strerror(-r));
            break;
        }
        r = sd_bus_message_read_basic(m, 'b', &splitmode_status);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to parse response message:%s\n", strerror(-r));
            break;
        }
        ADK_LOG_INFO(LOGTAG "splitmode_status %d\n", splitmode_status);
        r = sd_bus_message_exit_container(m);
        ba->OnSplitModeUpdate(splitmode_status);
    } while (false);
    return 0;
}
