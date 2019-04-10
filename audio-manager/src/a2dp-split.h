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
 *  @file    a2dp-split.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#include <systemd/sd-bus.h>

#include "adk/log.h"
#include "audio-manager.h"
#include "ia2dpdata.h"

#ifndef AUDIOMANAGER_SRC_A2DP_SPLIT_H_
#    define AUDIOMANAGER_SRC_A2DP_SPLIT_H_

enum A2dpCodec {
    SBC,
    MP3,
    AAC,
    APTX_AD,
    CODEC_COUNT
};

enum A2dpType {
    SOURCE,
    SINK
};

class A2dpSplit : public IA2dpData {
 public:
    A2dpSplit(adk::audiomanager::IAudioManager &audio_manager, sd_bus *sys_bus);
    ~A2dpSplit() {
        ADK_LOG_DEBUG("%s", __func__);
    }

    virtual void Init();
    virtual void Deinit();
    virtual void HandlePowerOn();
    virtual void HandlePowerOff();

    int CreatePABtSplitSourceDevice(char *encoding, uint32_t rate, char *format,
        char *map);  //pcm, 44100 or 48000, s16le, "front-left,front-right"
    int RemovePABtSplitSourceDevice();

 private:
    sd_bus *sys_bus_, *pa_add_bus_;
    sd_bus_slot *codec_slots[A2dpCodec::CODEC_COUNT];

    uint32_t pa_device_rate_;
    std::string transport_fd_path_;
    std::string transport_state_;
    bool transport_acquired_;
    bool sd_async_;
    adk::audiomanager::IAudioManager &audio_manager_;

    void RegisterEndpoint(A2dpCodec codec, A2dpType type);
    void UnregisterEndpoint(A2dpCodec codec, A2dpType type);
    void TransportStateChanged(std::string state, const char *path);
    void AcquireTransport(const char *path);
    void ReleaseTransport(const char *path);

    // async cb handlers
    static int bluez_transport_properties_changed_cb(sd_bus_message *m,
        void *userdata, sd_bus_error *err);
    static int on_bluez_interface_removed(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int transport_acquire_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int generic_method_handler_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);

 public:
    // Static members for enpoint vtable
    static int sbc_set_configuration(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int sbc_select_configuration(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int sbc_clear_configuration(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int sbc_release(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);

    static int mp3_set_configuration(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int mp3_select_configuration(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int mp3_clear_configuration(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int mp3_release(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);

    static int aac_set_configuration(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int aac_select_configuration(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int aac_clear_configuration(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int aac_release(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);

    static int aptx_ad_set_configuration(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int aptx_ad_select_configuration(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int aptx_ad_clear_configuration(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int aptx_ad_release(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
};

#endif /* AUDIOMANAGER_SRC_A2DP_SPLIT_H_ */
