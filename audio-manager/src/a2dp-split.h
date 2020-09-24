/*
 * Copyright (c) 2019-2020, The Linux Foundation. All rights reserved.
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
#ifndef AUDIOMANAGER_SRC_A2DP_SPLIT_H_
#define AUDIOMANAGER_SRC_A2DP_SPLIT_H_

#include <systemdq/sd-bus.h>
#include <mutex>
#include <utility>

#include "adk/log.h"
#include "audio-manager.h"
#include "ia2dpdata.h"

enum A2dpCodec {
    SBC,
    MP3,
    AAC,
    APTX_AD,
    APTX,
    APTX_HD,
    CODEC_COUNT
};

enum A2dpType {
    SOURCE,
    SINK,
    TYPE_COUNT
};

typedef struct {
    uint8_t ch_mode : 4;
    uint8_t freq : 4;
    uint8_t alloc_method : 2;
    uint8_t subbands : 2;
    uint8_t blk_len : 4;
    uint8_t min_bitpool;
    uint8_t max_bitpool;
} __attribute__((packed)) a2dp_sbc_t;

typedef struct {
    uint8_t ch_mode : 4;
    uint8_t crc : 1;
    uint8_t layer : 3;
    uint8_t freq : 6;
    uint8_t mpf : 1;
    uint8_t rfa : 1;
    uint16_t bitrate;
} __attribute__((packed)) a2dp_mp3_t;

typedef struct {
    uint8_t object_type;
    uint8_t samp_freq1;
    uint8_t rfa : 2;
    uint8_t channels : 2;
    uint8_t samp_freq2 : 4;
    uint32_t bit_rate : 24;
} __attribute__((packed)) a2dp_aac_t;

typedef struct {
    uint32_t vendor_id;
    uint16_t codec_id;
    uint8_t samp_freq;
    uint8_t channel_mode;
    uint8_t params[32];
} __attribute__((packed)) a2dp_aptx_ad_t;

typedef struct {
    uint32_t vendor_id;
    uint16_t codec_id;
    uint8_t channel_mode : 4;
    uint8_t samp_freq : 4;
    uint8_t params[10];
} __attribute__((packed)) a2dp_aptx_t;

typedef struct {
    uint32_t vendor_id;
    uint16_t codec_id;
    uint8_t channel_mode : 4;
    uint8_t samp_freq : 4;
    uint8_t params[4];
} __attribute__((packed)) a2dp_aptx_hd_t;

typedef union {
    a2dp_sbc_t sbc;
    a2dp_mp3_t mp3;
    a2dp_aac_t aac;
    a2dp_aptx_ad_t aptx_ad;
    a2dp_aptx_t aptx;
    a2dp_aptx_hd_t aptx_hd;
} a2dp_config_t;

typedef enum bt_transport_state {
    TRANSPORT_STATE_DISCONNECTED,
    TRANSPORT_STATE_IDLE,
    TRANSPORT_STATE_PENDING,
    TRANSPORT_STATE_ACTIVE
} bt_transport_state_t;

typedef struct {
    std::string device;
    std::string path;            // path of the transport object
    A2dpType profile;            // Profile of the transport A2dp Source / A2dp Sink
    A2dpCodec codec_id;          // Codec_id used of the transport
    a2dp_config_t config;        // Codec config parameters
    bt_transport_state_t state;  // Current State of the Transport

    // Special config params that is of interest, just to speed up things!
    uint32_t sampling_rate;
} a2dp_transport_t;

class A2dpSplit : public IA2dpData {
 public:
    A2dpSplit(adk::audiomanager::IAudioManager &audio_manager, std::pair<sd_bus *, std::mutex *> sys_bus);
    ~A2dpSplit();
    virtual void HandlePowerOn();
    virtual void HandlePowerOff();
    virtual void SetAsyncSystemd(bool status);
    virtual int OnBluezTransportPropChange(sd_bus_message *m, sd_bus_error *ret_error);
    virtual int OnBluezInterfaceRemoved(sd_bus_message *m, sd_bus_error *ret_error);

    int CreatePABtSplitDevice(bool isSource, const char *encoding, uint32_t rate, const char *format,
        const char *map);  //0/1, pcm, 44100 or 48000, s16le, "front-left,front-right"
    int RemovePABtSplitDevice(bool isSource);

 private:
    sd_bus *sys_bus_, *pa_add_bus_;
    std::mutex *sys_bus_mtx_ = NULL;
    sd_bus_slot *codec_slots[A2dpCodec::CODEC_COUNT][A2dpType::TYPE_COUNT];

    std::map<std::string, a2dp_transport_t> transports_;

    bool sd_async_;
    int aptx_haven_licence_ = -1;
    adk::audiomanager::IAudioManager &audio_manager_;

    void RegisterEndpoint(A2dpCodec codec, A2dpType type);
    void UnregisterEndpoint(A2dpCodec codec, A2dpType type);
    void TransportStateChanged(std::string state, a2dp_transport_t *transport);
    void AcquireTransport(a2dp_transport_t *transport);
    void ReleaseTransport(a2dp_transport_t *transport);

    // async cb handlers
    static int transport_acquire_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int generic_method_handler_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);

    bool check_sbc_configuration(a2dp_sbc_t *config);
    bool check_mp3_configuration(a2dp_mp3_t *config);
    bool check_aac_configuration(a2dp_aac_t *config);
    bool check_aptx_ad_configuration(a2dp_aptx_ad_t *config);
    bool check_aptx_configuration(a2dp_aptx_t *config);
    bool check_aptx_hd_configuration(a2dp_aptx_hd_t *config);

    // check aptx  Haven licence
    int check_haven_license();


 public:
    // Static members for enpoint vtable
    static int set_configuration(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int select_configuration(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int clear_configuration(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);

    static int sbc_release(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int mp3_release(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int aac_release(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int aptx_ad_release(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int aptx_release(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int aptx_hd_release(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
};

#endif /* AUDIOMANAGER_SRC_A2DP_SPLIT_H_ */
