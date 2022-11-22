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

#include "a2dp-split.h"

#include <dlfcn.h>

#include "adk/log.h"
#include "device-bluetooth-handler.h"

static constexpr unsigned int KAptxFeatureId = 910;
static constexpr const char kLibAlm[] = "libalm.so";
static constexpr auto kLicenseRetryDelay = std::chrono::seconds{1};
static constexpr int kMaxLicenseRetry = 10;

#define LOGTAG "A2DP_SPLIT "

const char *const UUID_A2DP[2] = {
    "0000110a-0000-1000-8000-00805f9b34fb",
    "0000110b-0000-1000-8000-00805f9b34fb"};  // SRC,SNK

#define A2DP_CODEC_SBC 0x00     // SBC
#define A2DP_CODEC_MP3 0x01     // MP3
#define A2DP_CODEC_AAC 0x02     // AAC
#define A2DP_UNKNOWN_CODEC 0xFE  // unknown codec
#define A2DP_CODEC_VENDOR 0xFF  // Vendor specific codec

const uint8_t a2dp_codec_id[A2dpCodec::CODEC_COUNT] = {
    A2DP_CODEC_SBC,
    A2DP_CODEC_MP3,
    A2DP_CODEC_AAC,
    A2DP_CODEC_VENDOR,
    A2DP_CODEC_VENDOR,
    A2DP_CODEC_VENDOR};

#define SBC_SAMPLING_RATE_16000 (1 << 3)
#define SBC_SAMPLING_RATE_32000 (1 << 2)
#define SBC_SAMPLING_RATE_44100 (1 << 1)
#define SBC_SAMPLING_RATE_48000 1

#define SBC_CHAN_MODE_MONO (1 << 3)
#define SBC_CHAN_MODE_DUAL_CHANNEL (1 << 2)
#define SBC_CHAN_MODE_STEREO (1 << 1)
#define SBC_CHAN_MODE_JOINT_STEREO 1

#define SBC_BLK_LENGTH_4 (1 << 3)
#define SBC_BLK_LENGTH_8 (1 << 2)
#define SBC_BLK_LENGTH_12 (1 << 1)
#define SBC_BLK_LENGTH_16 1

#define SBC_SUBBANDS_COUNT_4 (1 << 1)
#define SBC_SUBBANDS_COUNT_8 1

#define SBC_ALLOCATION_METHOD_SNR (1 << 1)
#define SBC_ALLOCATION_METHOD_LOUDNESS 1

#define SBC_MAXIMUM_BITPOOL 64
#define SBC_MINIMUM_BITPOOL 2

#define MPEG_CHAN_MODE_MONO (1 << 3)
#define MPEG_CHAN_MODE_DUAL_CHANNEL (1 << 2)
#define MPEG_CHAN_MODE_STEREO (1 << 1)
#define MPEG_CHAN_MODE_JOINT_STEREO 1

#define MPEG_LAYER1 (1 << 2)
#define MPEG_LAYER2 (1 << 1)
#define MPEG_LAYER3 1

#define MPEG_SAMPLING_RATE_16000 (1 << 5)
#define MPEG_SAMPLING_RATE_22050 (1 << 4)
#define MPEG_SAMPLING_RATE_24000 (1 << 3)
#define MPEG_SAMPLING_RATE_32000 (1 << 2)
#define MPEG_SAMPLING_RATE_44100 (1 << 1)
#define MPEG_SAMPLING_RATE_48000 1

#define AAC_OBJ_TYPE_MPEG_2_AAC_LC (1 << 7)
#define AAC_OBJ_TYPE_MPEG_4_AAC_LC (1 << 6)
#define AAC_OBJ_TYPE_MPEG_4_AAC_LTP (1 << 5)
#define AAC_OBJ_TYPE_MPEG_4_AAC_SCA (1 << 4)

#define AAC_SAMP_FREQ_8000 (1 << 7)
#define AAC_SAMP_FREQ_11025 (1 << 6)
#define AAC_SAMP_FREQ_12000 (1 << 5)
#define AAC_SAMP_FREQ_16000 (1 << 4)
#define AAC_SAMP_FREQ_22050 (1 << 3)
#define AAC_SAMP_FREQ_24000 (1 << 2)
#define AAC_SAMP_FREQ_32000 (1 << 1)
#define AAC_SAMP_FREQ_44100 1
#define AAC_SAMP_FREQ_48000 (1 << 3)
#define AAC_SAMP_FREQ_64000 (1 << 2)
#define AAC_SAMP_FREQ_88200 (1 << 1)
#define AAC_SAMP_FREQ_96000 1

#define AAC_CHANNELS_1 (1 << 1)
#define AAC_CHANNELS_2 1

#define AAC_VBR_SUPP 1
#define AAC_VBR_NOT_SUPP 0

#define AAC_BIT_RATE_MSK 0x007FFFFF

#define QTI_VENDOR_ID 0x000000D7       // Bluetooth SIG VendorID for "Qualcomm Technologies, Inc. Vendor"
#define APTX_CODEC_ID_ADAPTIVE 0x00AD  // Aptx Adaptive Vendor Codec ID
#define APT_VENDOR_ID 0x0000004F       // Bluetooth SIG Vendor ID for "APT Ltd Vendor"
#define APTX_CODEC_ID_CLASSIC 0x0001   // Aptx Classic Vendor Codec ID
#define APTX_CODEC_ID_HD 0x0024        // Aptx HD Vendor Codec ID

#define APTX_AD_SAMPLERATE_44100 (1 << 3)
#define APTX_AD_SAMPLERATE_48000 (1 << 4)
#define APTX_AD_SAMPLERATE_96000 (1 << 5)
#define APTX_AD_SAMPLERATE_192000 (1 << 6)

#define APTX_AD_CHANNELS_MONO 1
#define APTX_AD_CHANNELS_STEREO (1 << 1)
#define APTX_AD_CHANNELS_TWS_STEREO (1 << 2)
#define APTX_AD_CHANNELS_JOINT_STEREO (1 << 3)
#define APTX_AD_CHANNELS_TWS_MONO (1 << 4)

#define APTX_SAMPLERATE_48000 1
#define APTX_SAMPLERATE_44100 (1 << 1)

#define APTX_CHANNELS_MONO 1
#define APTX_CHANNELS_STEREO (1 << 1)

#define APTX_HD_SAMPLERATE_44100 (1 << 1)
#define APTX_HD_SAMPLERATE_48000 1

#define APTX_HD_CHANNELS_STEREO (1 << 1)

#define DEFAULT_SRC_TRANSMISSION_DELAY_IN_MS 200
#define MAX_E2E_DELAY_IN_MS 300

const char *const A2DP_ENDPOINTS_PATH[A2dpCodec::CODEC_COUNT][2] = {
    {"/MediaEndpoint/A2DPSource/SBC", "/MediaEndpoint/A2DPSink/SBC"},
    {"/MediaEndpoint/A2DPSource/MP3", "/MediaEndpoint/A2DPSink/MP3"},
    {"/MediaEndpoint/A2DPSource/AAC", "/MediaEndpoint/A2DPSink/AAC"},
    {"/MediaEndpoint/A2DPSource/APTX_AD", "/MediaEndpoint/A2DPSink/APTX_AD"},
    {"/MediaEndpoint/A2DPSource/APTX", "/MediaEndpoint/A2DPSink/APTX"},
    {"/MediaEndpoint/A2DPSource/APTX_HD", "/MediaEndpoint/A2DPSink/APTX_HD"}};

static const sd_bus_vtable sbc_endpoint_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("SetConfiguration", "oa{sv}", NULL, &A2dpSplit::set_configuration, 0),
    SD_BUS_METHOD("SelectConfiguration", "ay", "ay", &A2dpSplit::select_configuration, 0),
    SD_BUS_METHOD("ClearConfiguration", "o", NULL, &A2dpSplit::clear_configuration, 0),
    SD_BUS_METHOD("Release", NULL, NULL, &A2dpSplit::sbc_release, 0),
    SD_BUS_VTABLE_END};

static const sd_bus_vtable mp3_endpoint_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("SetConfiguration", "oa{sv}", NULL, &A2dpSplit::set_configuration, 0),
    SD_BUS_METHOD("SelectConfiguration", "ay", "ay", &A2dpSplit::select_configuration, 0),
    SD_BUS_METHOD("ClearConfiguration", "o", NULL, &A2dpSplit::clear_configuration, 0),
    SD_BUS_METHOD("Release", NULL, NULL, &A2dpSplit::sbc_release, 0),
    SD_BUS_VTABLE_END};

static const sd_bus_vtable aac_endpoint_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("SetConfiguration", "oa{sv}", NULL, &A2dpSplit::set_configuration, 0),
    SD_BUS_METHOD("SelectConfiguration", "ay", "ay", &A2dpSplit::select_configuration, 0),
    SD_BUS_METHOD("ClearConfiguration", "o", NULL, &A2dpSplit::clear_configuration, 0),
    SD_BUS_METHOD("Release", NULL, NULL, &A2dpSplit::aac_release, 0),
    SD_BUS_VTABLE_END};

static const sd_bus_vtable aptx_ad_endpoint_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("SetConfiguration", "oa{sv}", NULL, &A2dpSplit::set_configuration, 0),
    SD_BUS_METHOD("SelectConfiguration", "ay", "ay", &A2dpSplit::select_configuration, 0),
    SD_BUS_METHOD("ClearConfiguration", "o", NULL, &A2dpSplit::clear_configuration, 0),
    SD_BUS_METHOD("Release", NULL, NULL, &A2dpSplit::aptx_ad_release, 0),
    SD_BUS_WRITABLE_PROPERTY("LatencyRange", "a{sv}", &A2dpSplit::get_latency_range,
        &A2dpSplit::set_latency_range, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AptxADMode", "y", &A2dpSplit::get_aptx_ad_mode,
        &A2dpSplit::set_aptx_ad_mode, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_VTABLE_END};

static const sd_bus_vtable aptx_endpoint_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("SetConfiguration", "oa{sv}", NULL, &A2dpSplit::set_configuration, 0),
    SD_BUS_METHOD("SelectConfiguration", "ay", "ay", &A2dpSplit::select_configuration, 0),
    SD_BUS_METHOD("ClearConfiguration", "o", NULL, &A2dpSplit::clear_configuration, 0),
    SD_BUS_METHOD("Release", NULL, NULL, &A2dpSplit::aptx_release, 0),
    SD_BUS_VTABLE_END};

static const sd_bus_vtable aptx_hd_endpoint_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("SetConfiguration", "oa{sv}", NULL, &A2dpSplit::set_configuration, 0),
    SD_BUS_METHOD("SelectConfiguration", "ay", "ay", &A2dpSplit::select_configuration, 0),
    SD_BUS_METHOD("ClearConfiguration", "o", NULL, &A2dpSplit::clear_configuration, 0),
    SD_BUS_METHOD("Release", NULL, NULL, &A2dpSplit::aptx_hd_release, 0),
    SD_BUS_VTABLE_END};


static const sd_bus_vtable *codec_table[A2dpCodec::CODEC_COUNT] = {
    sbc_endpoint_vtable,
    mp3_endpoint_vtable,
    aac_endpoint_vtable,
    aptx_ad_endpoint_vtable,
    aptx_endpoint_vtable,
    aptx_hd_endpoint_vtable};

static bool get_transport_state_from_string(std::string str_state, bt_transport_state_t *state) {
    *state = TRANSPORT_STATE_DISCONNECTED;
    if (str_state.compare("idle") == 0)
        *state = TRANSPORT_STATE_IDLE;
    else if (str_state.compare("pending") == 0)
        *state = TRANSPORT_STATE_PENDING;
    else if (str_state.compare("active") == 0)
        *state = TRANSPORT_STATE_ACTIVE;
    else
        return false;
    return true;
}

static bool is_transport_acquired(bt_transport_state_t curr_state) {
    if (curr_state == TRANSPORT_STATE_ACTIVE)
        return true;
    return false;
}

// Utility method for sd message handling
template <typename T>
static int append_property(sd_bus_message *msg, const char *name, const char *type,
    T value) {
    int r = sd_bus_message_open_container(msg, SD_BUS_TYPE_DICT_ENTRY, "sv");
    if (r < 0)
        return r;

    r = sd_bus_message_append(msg, "s", name);
    if (r < 0)
        return r;

    r = sd_bus_message_open_container(msg, SD_BUS_TYPE_VARIANT, type);
    if (r < 0)
        return r;

    r = sd_bus_message_append(msg, type, value);
    if (r < 0)
        return r;

    r = sd_bus_message_close_container(msg);
    if (r < 0)
        return r;

    r = sd_bus_message_close_container(msg);
    return r;
}

template <typename T>
int append_range_property(sd_bus_message *msg,
    const char *name, const char *type, T min, T max) {
    int r = sd_bus_message_open_container(msg, SD_BUS_TYPE_DICT_ENTRY, "sv");
    if (r < 0)
        return r;

    r = sd_bus_message_append(msg, "s", name);
    if (r < 0)
        return r;

    r = sd_bus_message_open_container(msg, SD_BUS_TYPE_VARIANT, "a{sv}");
    if (r < 0)
        return r;

    r = sd_bus_message_append(msg, "a{sv}", 2,
        "Min", type, min,
        "Max", type, max);
    if (r < 0)
        return r;

    r = sd_bus_message_close_container(msg);
    if (r < 0)
        return r;

    r = sd_bus_message_close_container(msg);
    return r;
}

static int append_endpoint_properties(sd_bus_message *msg, A2dpCodec codec,
    A2dpType type, latency_range_t lr = {0,0}, AptxADMode mode = AptxADMode::MODE_COUNT) {
    ADK_LOG_DEBUG(LOGTAG "%s name: codec:%d type: %d", __func__,
        static_cast<int>(codec), static_cast<int>(type));

    int r = sd_bus_message_open_container(msg, SD_BUS_TYPE_ARRAY, "{sv}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to open array container");
        return r;
    }

    append_property<const char *>(msg, "UUID", "s", UUID_A2DP[type]);

    if (codec == APTX_AD) {
        if (type == A2dpType::SINK) {
            r = append_range_property<uint32_t>(msg, "LatencyRange", "u",
                lr.min, lr.max);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to append LatencyRange %s",
                    strerror(-r));
                return r;
            }
        } else if (type == A2dpType::SOURCE) {
            r = append_property<uint8_t>(msg, "AptxADMode", "y", mode);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to append AptxADMode %s",
                    strerror(-r));
                return r;
            }
        }
    }

    append_property<uint8_t>(msg, "Codec", "y", a2dp_codec_id[codec]);

    r = sd_bus_message_open_container(msg, SD_BUS_TYPE_DICT_ENTRY, "sv");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to open dict entry\n");
        return r;
    }

    r = sd_bus_message_append(msg, "s", "Capabilities");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to append Capabilities property name\n");
        return r;
    }

    r = sd_bus_message_open_container(msg, SD_BUS_TYPE_VARIANT, "ay");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to open variant\n");
        return r;
    }

    switch (codec) {
        case A2dpCodec::SBC: {
            a2dp_sbc_t caps;

            caps.ch_mode = SBC_CHAN_MODE_MONO | SBC_CHAN_MODE_DUAL_CHANNEL
                | SBC_CHAN_MODE_STEREO | SBC_CHAN_MODE_JOINT_STEREO;
            caps.freq = SBC_SAMPLING_RATE_16000 | SBC_SAMPLING_RATE_32000
                | SBC_SAMPLING_RATE_44100 | SBC_SAMPLING_RATE_48000;
            caps.alloc_method = SBC_ALLOCATION_METHOD_SNR | SBC_ALLOCATION_METHOD_LOUDNESS;
            caps.subbands = SBC_SUBBANDS_COUNT_4 | SBC_SUBBANDS_COUNT_8;
            caps.blk_len = SBC_BLK_LENGTH_4 | SBC_BLK_LENGTH_8
                | SBC_BLK_LENGTH_12 | SBC_BLK_LENGTH_16;
            caps.min_bitpool = SBC_MINIMUM_BITPOOL;
            caps.max_bitpool = SBC_MAXIMUM_BITPOOL;

            r = sd_bus_message_append_array(msg, 'y', &caps,
                sizeof(a2dp_sbc_t));
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to append SBC capabilities");
                return r;
            }
            break;
        }
        case A2dpCodec::MP3: {
            a2dp_mp3_t caps;

            caps.ch_mode = MPEG_CHAN_MODE_MONO | MPEG_CHAN_MODE_DUAL_CHANNEL
                | MPEG_CHAN_MODE_STEREO | MPEG_CHAN_MODE_JOINT_STEREO;
            caps.layer = MPEG_LAYER1 | MPEG_LAYER2 | MPEG_LAYER3;
            caps.freq = MPEG_SAMPLING_RATE_16000 | MPEG_SAMPLING_RATE_22050
                | MPEG_SAMPLING_RATE_24000 | MPEG_SAMPLING_RATE_32000
                | MPEG_SAMPLING_RATE_44100 | MPEG_SAMPLING_RATE_48000;

            r = sd_bus_message_append_array(msg, 'y', &caps, sizeof(a2dp_mp3_t));
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to append MP3 capabilities");
            }
            break;
        }
        case A2dpCodec::AAC: {
            a2dp_aac_t caps;

            caps.object_type = AAC_OBJ_TYPE_MPEG_2_AAC_LC
                | AAC_OBJ_TYPE_MPEG_4_AAC_LC | AAC_OBJ_TYPE_MPEG_4_AAC_LTP
                | AAC_OBJ_TYPE_MPEG_4_AAC_SCA;
            caps.samp_freq1 = AAC_SAMP_FREQ_8000 | AAC_SAMP_FREQ_11025
                | AAC_SAMP_FREQ_12000 | AAC_SAMP_FREQ_16000
                | AAC_SAMP_FREQ_22050 | AAC_SAMP_FREQ_24000
                | AAC_SAMP_FREQ_32000 | AAC_SAMP_FREQ_44100;
            caps.samp_freq2 = AAC_SAMP_FREQ_48000 | AAC_SAMP_FREQ_64000
                | AAC_SAMP_FREQ_88200 | AAC_SAMP_FREQ_96000;
            caps.channels = AAC_CHANNELS_1 | AAC_CHANNELS_2;
            caps.rfa = 0;
            caps.bit_rate = 0;

            r = sd_bus_message_append_array(msg, 'y', &caps, sizeof(a2dp_aac_t));
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to append AAC capabilities");
            }
            break;
        }
        case A2dpCodec::APTX_AD: {
            a2dp_aptx_ad_t capabilities;

            capabilities.vendor_id = QTI_VENDOR_ID;
            capabilities.codec_id = APTX_CODEC_ID_ADAPTIVE;
            capabilities.samp_freq = APTX_AD_SAMPLERATE_44100 | APTX_AD_SAMPLERATE_48000
                | APTX_AD_SAMPLERATE_96000 | APTX_AD_SAMPLERATE_192000;
            capabilities.channel_mode = APTX_AD_CHANNELS_STEREO | APTX_AD_CHANNELS_MONO
                | APTX_AD_CHANNELS_TWS_STEREO | APTX_AD_CHANNELS_JOINT_STEREO
                | APTX_AD_CHANNELS_TWS_MONO;
            // Initialize rest of the capabilities structure with 0
            memset(capabilities.params, 0, sizeof(capabilities.params));
            r = sd_bus_message_append_array(msg, 'y', &capabilities, sizeof(a2dp_aptx_ad_t));
            break;
        }
        case A2dpCodec::APTX: {
            a2dp_aptx_t capabilities;

            capabilities.vendor_id = APT_VENDOR_ID;
            capabilities.codec_id = APTX_CODEC_ID_CLASSIC;
            capabilities.samp_freq = APTX_SAMPLERATE_44100 | APTX_SAMPLERATE_48000;
            capabilities.channel_mode = APTX_CHANNELS_STEREO | APTX_CHANNELS_MONO;
            // Initialize rest of the capabilities structure with 0
            memset(capabilities.params, 0, sizeof(capabilities.params));
            r = sd_bus_message_append_array(msg, 'y', &capabilities, sizeof(a2dp_aptx_t));
            break;
        }
        case A2dpCodec::APTX_HD: {
            a2dp_aptx_hd_t capabilities;

            capabilities.vendor_id = QTI_VENDOR_ID;
            capabilities.codec_id = APTX_CODEC_ID_HD;
            capabilities.samp_freq = APTX_HD_SAMPLERATE_44100 | APTX_HD_SAMPLERATE_48000;
            capabilities.channel_mode = APTX_HD_CHANNELS_STEREO;
            // Initialize rest of the capabilities structure with 0
            memset(capabilities.params, 0, sizeof(capabilities.params));
            r = sd_bus_message_append_array(msg, 'y', &capabilities, sizeof(a2dp_aptx_hd_t));
            break;
        }
        default:
            ADK_LOG_ERROR(LOGTAG "%s Invalid Codec ID\n", __func__);
    }

    r = sd_bus_message_close_container(msg);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to close variant\n");
        return r;
    }

    r = sd_bus_message_close_container(msg);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to close dict entry\n");
        return r;
    }

    r = sd_bus_message_close_container(msg);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to close array\n");
        return r;
    }

    return r;
}

template <typename T>
static int parse_property_internal(sd_bus_message *m, const char *type, T *value) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    int r = 0;
    do {
        r = sd_bus_message_enter_container(m, 'v', type);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to enter container message:%s\n",
                strerror(-r));
            break;
        }

        r = sd_bus_message_read(m, type, value);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to parse response message:%s\n",
                strerror(-r));
            break;
        }

        r = sd_bus_message_exit_container(m);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to exit container message:%s\n",
                strerror(-r));
            break;
        }
    } while (false);
    return r;
}

template <typename T>
static int parse_array_property(sd_bus_message *m, T *value, std::size_t *size,
    const char *arr_type, char ele_type) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    int r = 0;
    do {
        r = sd_bus_message_enter_container(m, SD_BUS_TYPE_VARIANT, arr_type);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to enter variant container %s\n",
                strerror(-r));
            return r;
        }

        r = sd_bus_message_read_array(m, ele_type,
            reinterpret_cast<const void **>(value), size);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to read array %s\n", strerror(-r));
            return r;
        }

        r = sd_bus_message_exit_container(m);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to exit variant container %s\n",
                strerror(-r));
            return r;
        }
    } while (false);

    return r;
}

A2dpCodec A2dpSplit::GetCurrentA2dpSourceCodec() {
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);
  for (auto itr = transports_.begin(); itr != transports_.end(); itr++) {
    if (itr->second.profile == A2dpType::SOURCE) {
      ADK_LOG_DEBUG(LOGTAG "profile %d codec %d", itr->second.profile,
                    itr->second.codec_id);
      return itr->second.codec_id;
    }
  }
  // when no codec connected return CODEC_COUNT
  return A2dpCodec::CODEC_COUNT;
}

A2dpCodec A2dpSplit::GetCurrentA2dpSinkCodec() {
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);
  for (auto itr = transports_.begin(); itr != transports_.end(); itr++) {
    if (itr->second.profile == A2dpType::SINK) {
      ADK_LOG_DEBUG(LOGTAG "profile %d codec %d", itr->second.profile,
                    itr->second.codec_id);
      return itr->second.codec_id;
    }
  }
  // when no codec connected return CODEC_COUNT
  return A2dpCodec::CODEC_COUNT;
}

static int parse_set_configuration(sd_bus_message *m, a2dp_transport_t *transport) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    const char *contents = NULL;
    int r;
    char type;
    const uint8_t *config = NULL;
    std::size_t config_size = 0;
    uint8_t codec = A2DP_UNKNOWN_CODEC;

    r = sd_bus_message_read(m, "o", &contents);

    transport->path = contents;
    ADK_LOG_DEBUG(LOGTAG "%s object path: %s", __func__, contents);

    r = sd_bus_message_peek_type(m, &type, &contents);

    if (SD_BUS_TYPE_ARRAY == type) {
        r = sd_bus_message_enter_container(m, type, contents);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "container parsing err: %s\n", strerror(-r));
            return r;
        }

        for (;;) {
            r = sd_bus_message_peek_type(m, &type, &contents);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "parsing err: %s\n", strerror(-r));
                break;
            }

            r = sd_bus_message_enter_container(m, type, contents);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "parsing err: %s\n", strerror(-r));
                break;
            }

            r = sd_bus_message_read_basic(m, 's', &contents);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "error parsing property name err: %s\n",
                    strerror(-r));
                break;
            }

            if (r == 0)
                break;

            ADK_LOG_INFO(LOGTAG "Property name : %s", contents);

            std::string name(contents);

            if (name.compare("Device") == 0) {
                r = parse_property_internal<const char *>(m, "o", &contents);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing Device msg: %s\n",
                        strerror(-r));
                    break;
                }

                ADK_LOG_INFO(LOGTAG "Device object path : %s", contents);
                transport->device = contents;
            } else if (name.compare("UUID") == 0) {
                r = parse_property_internal<const char *>(m, "s", &contents);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing UUID msg: %s\n", strerror(-r));
                    break;
                }

                std::string name_value(contents);
                if (name_value.compare(UUID_A2DP[A2dpType::SOURCE]) == 0) {
                    transport->profile = A2dpType::SOURCE;
                } else if (name_value.compare(UUID_A2DP[A2dpType::SINK]) == 0) {
                    transport->profile = A2dpType::SINK;
                }
                ADK_LOG_INFO(LOGTAG "UUID : %s Profile:%d", contents, transport->profile);
            } else if (name.compare("Codec") == 0) {
                r = parse_property_internal<uint8_t>(m, "y", &codec);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing Codec msg: %s\n",
                        strerror(-r));
                    break;
                }
                ADK_LOG_INFO(LOGTAG "Codec : %d", codec);
            } else if (name.compare("Configuration") == 0) {
                r = parse_array_property<const uint8_t *>(m, &config, &config_size, "ay", 'y');
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing Configuration msg: %s\n", strerror(-r));
                    break;
                }
                for (int i = 0; i < config_size; i++)
                    ADK_LOG_DEBUG(LOGTAG "byte: %" PRIu8 "\n", config[i]);
            } else if (name.compare("State") == 0) {
                r = parse_property_internal<const char *>(m, "s", &contents);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing State msg: %s\n",
                        strerror(-r));
                    break;
                }
                ADK_LOG_INFO(LOGTAG "State : %s", contents);
                get_transport_state_from_string(contents, &transport->state);
            } else if (name.compare("Volume") == 0) {
                uint16_t volume;

                r = parse_property_internal<uint16_t>(m, "q", &volume);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing Volume msg: %s\n",
                        strerror(-r));
                    break;
                }

                ADK_LOG_INFO(LOGTAG "Volume : %d", volume);
            } else {
                /// Skip Processing of the rest of the properties
                r = sd_bus_message_skip(m, "v");
            }

            r = sd_bus_message_exit_container(m);
        }

        r = sd_bus_message_exit_container(m);

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "parsing err: %s\n", strerror(-r));
        }
    } else {
        ADK_LOG_ERROR(LOGTAG "%s Invalid structure of configuration", __func__);
        r = -1;
    }
    // Check for the codec type and copy the config params to transport's config
    if (config && config_size) {
        switch (codec) {
            case A2DP_CODEC_SBC:
                transport->codec_id = A2dpCodec::SBC;
                if (sizeof(a2dp_sbc_t) != config_size)
                    ADK_LOG_ERROR(LOGTAG " Config size mismatch for SBC");
                memcpy(&transport->config.sbc, config, sizeof(a2dp_sbc_t));
                break;
            case A2DP_CODEC_MP3:
                transport->codec_id = A2dpCodec::MP3;
                if (sizeof(a2dp_mp3_t) != config_size)
                    ADK_LOG_ERROR(LOGTAG " Config size mismatch for MP3");
                memcpy(&transport->config.mp3, config, sizeof(a2dp_mp3_t));
                break;
            case A2DP_CODEC_AAC:
                transport->codec_id = A2dpCodec::AAC;
                if (sizeof(a2dp_aac_t) != config_size)
                    ADK_LOG_ERROR(LOGTAG " Config size mismatch for AAC");
                memcpy(&transport->config.aac, config, sizeof(a2dp_aac_t));
                break;
            case A2DP_CODEC_VENDOR: {
                // Check if the Vendor ID is that of QTI
                uint32_t *vendor_id = (uint32_t *)config;
                if (QTI_VENDOR_ID == *vendor_id) {
                    uint16_t *codec_id = (uint16_t *)&(config[4]);
                    if (APTX_CODEC_ID_ADAPTIVE == *codec_id) {
                        transport->codec_id = A2dpCodec::APTX_AD;
                        memcpy(&transport->config.aptx_ad, config, sizeof(a2dp_aptx_ad_t));
                    } else if (APTX_CODEC_ID_HD == *codec_id) {
                        transport->codec_id = A2dpCodec::APTX_HD;
                        memcpy(&transport->config.aptx_hd, config, sizeof(a2dp_aptx_hd_t));
                    } else {
                        ADK_LOG_ERROR(LOGTAG " Unknown Codec Type: %d  for vendor: %d",
                            *codec_id, *vendor_id);
                    }
                } else if (APT_VENDOR_ID == *vendor_id) {
                    uint16_t *codec_id = (uint16_t *)&(config[4]);
                    if (APTX_CODEC_ID_CLASSIC == *codec_id) {
                        transport->codec_id = A2dpCodec::APTX;
                        memcpy(&transport->config.aptx, config, sizeof(a2dp_aptx_t));
                    } else {
                        ADK_LOG_ERROR(LOGTAG " Unknown Codec Type: %d  for vendor: %d",
                            *codec_id, *vendor_id);
                    }
                } else {
                    ADK_LOG_ERROR(LOGTAG " Unknown Vendor ID: %d", *vendor_id);
                }
            } break;
            default:
                ADK_LOG_ERROR(LOGTAG " Unknown Codec Type");
                break;
        }
    }
    return r;
}

static uint32_t sbc_get_rate(uint8_t freq) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    switch (freq) {
        case SBC_SAMPLING_RATE_16000:
            return 16000;
        case SBC_SAMPLING_RATE_32000:
            return 32000;
        case SBC_SAMPLING_RATE_44100:
            return 44100;
        case SBC_SAMPLING_RATE_48000:
            return 48000;
        default:
            ADK_LOG_ERROR(LOGTAG "Invalid frequency\n");
    }
    return 44100;
}

static uint32_t mp3_get_rate(uint8_t freq) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    switch (freq) {
        case MPEG_SAMPLING_RATE_48000:
            return 48000;
        case MPEG_SAMPLING_RATE_44100:
            return 44100;
        case MPEG_SAMPLING_RATE_32000:
            return 32000;
        case MPEG_SAMPLING_RATE_24000:
            return 24000;
        case MPEG_SAMPLING_RATE_22050:
            return 22050;
        case MPEG_SAMPLING_RATE_16000:
            return 16000;
        default:
            ADK_LOG_ERROR(LOGTAG "Invalid frequency\n");
    }
    return 48000;
}

static uint32_t aac_get_rate(uint8_t freq_byte1, uint8_t freq_byte2) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    switch (freq_byte1) {
        case AAC_SAMP_FREQ_8000:
            return 8000;
        case AAC_SAMP_FREQ_11025:
            return 11025;
        case AAC_SAMP_FREQ_12000:
            return 12000;
        case AAC_SAMP_FREQ_16000:
            return 16000;
        case AAC_SAMP_FREQ_22050:
            return 22050;
        case AAC_SAMP_FREQ_24000:
            return 24000;
        case AAC_SAMP_FREQ_32000:
            return 32000;
        case AAC_SAMP_FREQ_44100:
            return 44100;
    }
    switch (freq_byte2) {
        case AAC_SAMP_FREQ_48000:
            return 48000;
        case AAC_SAMP_FREQ_64000:
            return 64000;
        case AAC_SAMP_FREQ_88200:
            return 88200;
        case AAC_SAMP_FREQ_96000:
            return 96000;
        default:
            ADK_LOG_ERROR(LOGTAG "Invalid frequency\n");
    }
    return 48000;
}

static uint32_t aptx_ad_get_rate(uint8_t freq) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    switch (freq) {
        case APTX_AD_SAMPLERATE_44100:
            return 44100;
        case APTX_AD_SAMPLERATE_48000:
            return 48000;
        case APTX_AD_SAMPLERATE_96000:
            return 96000;
        case APTX_AD_SAMPLERATE_192000:
            return 192000;
        default:
            ADK_LOG_ERROR(LOGTAG "Invalid frequency\n");
    }
    return 48000;
}

static uint32_t aptx_hd_get_rate(uint8_t freq) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    switch (freq) {
        case APTX_HD_SAMPLERATE_44100:
            return 44100;
        case APTX_HD_SAMPLERATE_48000:
            return 48000;
        default:
            ADK_LOG_ERROR(LOGTAG "Invalid frequency\n");
    }
    return 48000;
}

static uint32_t aptx_get_rate(uint8_t freq) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    switch (freq) {
        case APTX_SAMPLERATE_44100:
            return 44100;
        case APTX_SAMPLERATE_48000:
            return 48000;
        default:
            ADK_LOG_ERROR(LOGTAG "Invalid frequency\n");
    }
    return 48000;
}

A2dpSplit::A2dpSplit(adk::btmanager::BluetoothHandler &bt_handler,
    std::pair<sd_bus *, std::mutex *> sys_bus)
    : bt_handler_(bt_handler), sys_bus_(sys_bus.first), sys_bus_mtx_(sys_bus.second) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
}

A2dpSplit::~A2dpSplit() {
    ADK_LOG_DEBUG("%s", __func__);
    if (sys_bus_mtx_)
        sys_bus_mtx_ = NULL;
}

void A2dpSplit::UpdateAptxAdModeFromCurrentSource() {
  ADK_LOG_DEBUG(LOGTAG "%s ENTER", __func__);
  std::string current_source = bt_handler_.GetCurrentSource();
  ADK_LOG_DEBUG(LOGTAG "Current Source %s", current_source.c_str());
  if (current_source == "hdmi-in")
    mode_a2dp_src_ = AptxADMode::Low_Latency;
  else
    mode_a2dp_src_ = AptxADMode::High_Quality;
  return;
}

void A2dpSplit::update_latency_range_a2dp_sink(uint32_t offset_ms) {
  ADK_LOG_DEBUG(LOGTAG "%s called", __func__);
  latency_range_t value;
  uint32_t current_latency_ms = DEFAULT_SRC_TRANSMISSION_DELAY_IN_MS + offset_ms;
  uint32_t max_latency_ms = current_latency_ms + MAX_E2E_DELAY_IN_MS;
  ADK_LOG_DEBUG(LOGTAG "A2dp_Sink Latency Range Min %dms Max %dms", current_latency_ms,
                max_latency_ms);
  latency_range_a2dp_sink_ = {current_latency_ms, max_latency_ms};
  return;
}

void A2dpSplit::UpdateAptxAdLatencyRangeFromDelayFramwork() {
  ADK_LOG_DEBUG(LOGTAG "%s ENTER", __func__);
  uint64_t snk_graph_delay = bt_handler_.GetPADelayfromAM();
  update_latency_range_a2dp_sink(snk_graph_delay / 1000);
  return;
}

int A2dpSplit::get_latency_range(sd_bus *bus, const char *path,
                                 const char *interface, const char *property,
                                 sd_bus_message *reply, void *userdata,
                                 sd_bus_error *ret_error) {
  ADK_LOG_DEBUG(LOGTAG "%s called with path %s", __func__, path);
  A2dpSplit *a2dp_split = static_cast<A2dpSplit *>(userdata);
  if (strcmp(path, A2DP_ENDPOINTS_PATH[A2dpCodec::APTX_AD][A2dpType::SOURCE]) == 0) {
    return sd_bus_message_append(
        reply, "a{sv}", 4, "LL_Min", "u", a2dp_split->latency_range_btd_.ll.min,
        "LL_Max", "u", a2dp_split->latency_range_btd_.ll.max, "HQ_Min", "u",
        a2dp_split->latency_range_btd_.hq.min, "HQ_Max", "u",
        a2dp_split->latency_range_btd_.hq.max);
  } else if (strcmp(path, A2DP_ENDPOINTS_PATH[A2dpCodec::APTX_AD][A2dpType::SINK]) == 0) {
    return sd_bus_message_append(reply, "a{sv}", 2, "Min", "u",
                                 a2dp_split->latency_range_a2dp_sink_.min, "Max", "u",
                                 a2dp_split->latency_range_a2dp_sink_.max);
  }
  return sd_bus_message_append(reply, NULL);
}

int A2dpSplit::set_latency_range(sd_bus *bus, const char *path,
                                 const char *interface, const char *property,
                                 sd_bus_message *reply, void *userdata,
                                 sd_bus_error *ret_error) {
  ADK_LOG_DEBUG(LOGTAG "%s called with path %s", __func__, path);

  int r = 0;
  A2dpSplit *a2dp_split = static_cast<A2dpSplit *>(userdata);
  if (strcmp(path, A2DP_ENDPOINTS_PATH[A2dpCodec::APTX_AD][A2dpType::SOURCE]) == 0) {
    uint32_t ll_min, ll_max, hq_min, hq_max;
    char *str1, *str2, *str3, *str4;
    r = sd_bus_message_read(reply, "a{sv}", 4, &str1, "u", &ll_min, &str2, "u",
                            &ll_max, &str3, "u", &hq_min, &str4, "u", &hq_max);
    if (r < 0) {
      ADK_LOG_ERROR(LOGTAG "%s SD_BUS message reading failed\n", __func__);
      sd_bus_error_set(ret_error, SD_BUS_ERROR_FAILED, "message read failed");
      return r;
    }

    ADK_LOG_DEBUG(LOGTAG "%s %dms %s %dms", str1, ll_min, str2, ll_max);
    ADK_LOG_DEBUG(LOGTAG "%s %dms %s %dms", str3, hq_min, str4, hq_max);

    a2dp_split->latency_range_btd_ = {{ll_min, ll_max}, {hq_min, hq_max}};

    // min bt sink latency in micro second to update in delay framework
    // in case of Aptx
    uint16_t min_ms;
    if (a2dp_split->mode_a2dp_src_ == AptxADMode::Low_Latency)
      min_ms = ll_min * 10;
    else
      min_ms = hq_min * 10;
    // pass latency to delay framework
    ADK_LOG_DEBUG(LOGTAG "%s, delay : %d 1/10ms", __func__, min_ms);
    // not checking current connected codec because set_latency_range is
    // called just before set_configuration (before a2dp-split knows about the connection)
    a2dp_split->bt_handler_.PropagateRemoteBtSinkDelay(min_ms);
  } else {
    char *str1;
    uint32_t ttp_offset = 0;
    r = sd_bus_message_read(reply, "a{sv}", 2, &str1, "u", &ttp_offset);
    if (r < 0) {
      ADK_LOG_ERROR(LOGTAG "%s SD_BUS message reading failed\n", __func__);
      sd_bus_error_set(ret_error, SD_BUS_ERROR_FAILED, "message read failed");
      return r;
    }
    a2dp_split->update_latency_range_a2dp_sink(ttp_offset);
  }

  r = sd_bus_emit_properties_changed(a2dp_split->sys_bus_, path,
                                     BLUEZ_MEDIAENDPOINT1_INTF, "LatencyRange",
                                     NULL);
  if (r < 0) {
    ADK_LOG_DEBUG(LOGTAG
                  "%s Failed to emit signal \"LatencyRange\" errror %s\n",
                  __func__, strerror(-r));
  }
  return r;
}

int A2dpSplit::get_aptx_ad_mode(sd_bus *bus, const char *path,
                                const char *interface, const char *property,
                                sd_bus_message *reply, void *userdata,
                                sd_bus_error *ret_error) {
  ADK_LOG_DEBUG(LOGTAG "%s with path %s", __func__, path);
  A2dpSplit *a2dp_split = static_cast<A2dpSplit *>(userdata);

  if (strcmp(path, A2DP_ENDPOINTS_PATH[A2dpCodec::APTX_AD][A2dpType::SOURCE]) == 0) {
    return sd_bus_message_append(reply, "y", (uint8_t)a2dp_split->mode_a2dp_src_);
  } else if (strcmp(path, A2DP_ENDPOINTS_PATH[A2dpCodec::APTX_AD][A2dpType::SINK]) == 0) {
    return sd_bus_message_append(reply, "y", (uint8_t)a2dp_split->mode_btd_);
  }
  return sd_bus_message_append(reply, NULL);
}

void A2dpSplit::update_aptx_ad_mode_a2dp_src(uint8_t mode, bool system_bus_mutex_acquired) {
    ADK_LOG_DEBUG(LOGTAG "%s with mode %d", __func__, mode);
    mode_a2dp_src_ = (AptxADMode)mode;

    uint16_t min_ms;
    if (mode_a2dp_src_ == AptxADMode::Low_Latency)
        min_ms = latency_range_btd_.ll.min * 10;
    else
        min_ms = latency_range_btd_.hq.min * 10;
    // Update Sink Delay in Audio Manager only if aptx-ad connected
    if (GetCurrentA2dpSourceCodec() == A2dpCodec::APTX_AD) {
        bt_handler_.PropagateRemoteBtSinkDelay(min_ms);
    }
    // Always keep btdaemon/btstack updated
    if(codec_slots[A2dpCodec::APTX_AD][A2dpType::SOURCE]) {
        if(!system_bus_mutex_acquired) {
            (*sys_bus_mtx_).lock();
        }

        int r = sd_bus_emit_properties_changed(sys_bus_,
                                        A2DP_ENDPOINTS_PATH[A2dpCodec::APTX_AD][A2dpType::SOURCE],
                                        BLUEZ_MEDIAENDPOINT1_INTF, "AptxADMode",
                                        NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to emit signal \"AptxADMode\" error %s\n",
                        __func__, strerror(-r));
        }

        if (!system_bus_mutex_acquired) {
            (*sys_bus_mtx_).unlock();
        }
    }

    return;
}

int A2dpSplit::set_aptx_ad_mode(sd_bus *bus, const char *path,
                                const char *interface, const char *property,
                                sd_bus_message *reply, void *userdata,
                                sd_bus_error *ret_error) {
  ADK_LOG_DEBUG(LOGTAG "%s with path %s", __func__, path);
  A2dpSplit *a2dp_split = static_cast<A2dpSplit *>(userdata);
  uint8_t mode;
  int r = sd_bus_message_read(reply, "y", &mode);
  if (r < 0) {
    ADK_LOG_ERROR(LOGTAG "%s SD_BUS message reading failed\n", __func__);
    sd_bus_error_set(ret_error, SD_BUS_ERROR_FAILED, "message read failed");
    return r;
  }

  if (mode >= AptxADMode::MODE_COUNT) {
    ADK_LOG_ERROR(LOGTAG "%s Invalid input mode \n", __func__, mode);
    return -1;
  }

  if (strcmp(path, A2DP_ENDPOINTS_PATH[A2dpCodec::APTX_AD][A2dpType::SOURCE]) == 0) {
    a2dp_split->update_aptx_ad_mode_a2dp_src(mode, true);
  } else if (strcmp(path, A2DP_ENDPOINTS_PATH[A2dpCodec::APTX_AD][A2dpType::SINK]) == 0) {
    a2dp_split->mode_btd_ = (AptxADMode)mode;
  }

  if (a2dp_split->GetCurrentA2dpSourceCodec() == A2dpCodec::APTX_AD) {
    r = sd_bus_emit_properties_changed(a2dp_split->sys_bus_, path,
                                        BLUEZ_MEDIAENDPOINT1_INTF, "AptxADMode",
                                        NULL);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to emit signal \"AptxADMode\" error %s\n",
                    __func__, strerror(-r));
    }
  }

  return r;
}

void A2dpSplit::HandlePowerOn() {
    ADK_LOG_DEBUG(LOGTAG "%s ", __func__);

    int tries = 0;

    while ((aptx_haven_licence_ != 0) && (aptx_haven_licence_ != 1) && (tries < kMaxLicenseRetry)) {
        aptx_haven_licence_ = check_haven_license();

        if((aptx_haven_licence_ != 0) && (aptx_haven_licence_ != 1)) {
            tries++;
            ADK_LOG_DEBUG(LOGTAG "Check haven_license returned error = %d retry no. %d", aptx_haven_licence_, tries);
            std::this_thread::sleep_for(kLicenseRetryDelay);
            aptx_haven_licence_ = check_haven_license();
        }
    }

    if(aptx_haven_licence_ == 0) {
        ADK_LOG_DEBUG(LOGTAG "%s HAVEN licence Passed Registering Aptx codec ", __func__);
        // to get updated sink latency value for aptx_ad
        UpdateAptxAdLatencyRangeFromDelayFramwork();
        // to get updated mode value for aptx_ad
        UpdateAptxAdModeFromCurrentSource();
        RegisterEndpoint(A2dpCodec::APTX_AD, A2dpType::SOURCE);
        RegisterEndpoint(A2dpCodec::APTX_AD, A2dpType::SINK);
        RegisterEndpoint(A2dpCodec::APTX_HD, A2dpType::SINK);
        //RegisterEndpoint(A2dpCodec::APTX_HD, A2dpType::SOURCE);
        RegisterEndpoint(A2dpCodec::APTX, A2dpType::SINK);
    }
    else {
        ADK_LOG_DEBUG(LOGTAG "%s HAVEN licence Failed Registering Aptx codec ", __func__);
    }

    RegisterEndpoint(A2dpCodec::AAC, A2dpType::SOURCE);
    RegisterEndpoint(A2dpCodec::AAC, A2dpType::SINK);
    RegisterEndpoint(A2dpCodec::SBC, A2dpType::SOURCE);
    RegisterEndpoint(A2dpCodec::SBC, A2dpType::SINK);
    // TODO: Currently MP3 source Endpoint registration fails
    /*RegisterEndpoint(A2dpCodec::MP3, A2dpType::SOURCE);
    RegisterEndpoint(A2dpCodec::MP3, A2dpType::SINK);*/
}

void A2dpSplit::HandlePowerOff() {
    ADK_LOG_DEBUG(LOGTAG "%s ", __func__);

    UnregisterEndpoint(A2dpCodec::AAC, A2dpType::SOURCE);
    UnregisterEndpoint(A2dpCodec::AAC, A2dpType::SINK);
    UnregisterEndpoint(A2dpCodec::SBC, A2dpType::SOURCE);
    UnregisterEndpoint(A2dpCodec::SBC, A2dpType::SINK);
    //TODO: Uncomment Endpoint unregistration for registered Endpoints
    /*UnregisterEndpoint(A2dpCodec::MP3, A2dpType::SOURCE);
    UnregisterEndpoint(A2dpCodec::MP3, A2dpType::SINK);*/

    if(aptx_haven_licence_ == 0) {
        UnregisterEndpoint(A2dpCodec::APTX_AD, A2dpType::SOURCE);
        UnregisterEndpoint(A2dpCodec::APTX_AD, A2dpType::SINK);
        UnregisterEndpoint(A2dpCodec::APTX_HD, A2dpType::SINK);
        //UnregisterEndpoint(A2dpCodec::APTX_HD, A2dpType::SOURCE);
        UnregisterEndpoint(A2dpCodec::APTX, A2dpType::SINK);
    }
}

void A2dpSplit::SetAsyncSystemd(bool status) {
    ADK_LOG_DEBUG(LOGTAG "%s %d", __func__, status);
    sd_async_ = status;
}

void A2dpSplit::TransportStateChanged(std::string state, a2dp_transport_t *transport) {
    ADK_LOG_DEBUG(LOGTAG "%s state: %s path:%s", __func__, state.c_str(), transport->path.c_str());
    bt_transport_state_t transport_state;
    bool r = get_transport_state_from_string(state, &transport_state);

    if (!r)
        return;

    switch (transport_state) {
        case TRANSPORT_STATE_IDLE:
            if (is_transport_acquired(transport->state)) {
                ReleaseTransport(transport);
            }
            break;
        case TRANSPORT_STATE_PENDING:
            if (!is_transport_acquired(transport->state)) {
                AcquireTransport(transport);
            }
            break;
        case TRANSPORT_STATE_ACTIVE:
            if (!is_transport_acquired(transport->state) && (transport->state != TRANSPORT_STATE_PENDING)) {
                ADK_LOG_ERROR(LOGTAG " Some thing wrong, transport is active and not in sync with local state %d", transport->state);
            }
            break;
        default:
            ADK_LOG_INFO(LOGTAG " Transport is Disconnected, Should free all resources associated");
            break;
    }

    // Post handling of the State update the local state
    transport->state = transport_state;
}

void A2dpSplit::AcquireTransport(a2dp_transport_t *transport) {
    ADK_LOG_DEBUG(LOGTAG " %s rate: %" PRIu32 " path:%s", __func__, transport->sampling_rate, transport->path.c_str());
    int r = 0;
    // Create the qahw device according to the profile
    if (transport->profile == A2dpType::SINK) {
        // Create a PA Source Device for Split Mode A2dp Sink connection
        r = CreatePABtSplitDevice(true, "pcm", transport->sampling_rate, transport->sample_format.c_str(), "front-left,front-right");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to create PA bt source device, message:%s\n", strerror(-r));
            return;
        }
    }

    r = sd_bus_call_method_async(sys_bus_, NULL, BLUEZ_SERVICE, transport->path.c_str(),
        BLUEZ_MEDIATRANSPORT1_INTF, "Acquire", transport_acquire_cb,
        this, NULL);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG " Failed to post Acquire call on MediaTransport1 interface");
    }
}

void A2dpSplit::ReleaseTransport(a2dp_transport_t *transport) {
    ADK_LOG_DEBUG(LOGTAG "%s ", __func__);

    int r = sd_bus_call_method_async(sys_bus_, NULL, BLUEZ_SERVICE, transport->path.c_str(),
        BLUEZ_MEDIATRANSPORT1_INTF, "Release", generic_method_handler_cb, NULL, NULL);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG
            "Failed to post Release call on MediaTransport1 interface");
    } else {
        if (transport->profile == A2dpType::SINK) {
            // Remove the PA Source Device of Split Mode A2dp Sink connection
            r = RemovePABtSplitDevice(true);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to remove PA bt source device, message:%s\n",
                    strerror(-r));
            }
        }
    }
}

int A2dpSplit::transport_acquire_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    A2dpSplit *a2dp_split = static_cast<A2dpSplit *>(userdata);
    int r = 0;

    if (a2dp_split == NULL)
        return -1;

    const sd_bus_error *e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR(LOGTAG "%s get failed %d : %s\n", __func__,
            sd_bus_error_get_errno(e), e->message);
        return -1;
    }

    uint32_t fd = 0;
    uint16_t mtu_read = 0;
    uint16_t mtu_write = 0;

    r = sd_bus_message_read(m, "hqq", &fd, &mtu_read, &mtu_write);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to parse response message:%s\n", strerror(-r));
    }

    ADK_LOG_INFO(LOGTAG
        "%s fd:%" PRIu32 "read_mtu:%" PRIu16 " write_mtu:%" PRIu16 "\n",
        __func__, fd, mtu_read, mtu_write);

    return r;
}

int A2dpSplit::OnBluezTransportPropChange(sd_bus_message *m, sd_bus_error *err) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    // Check if the transport is part of whats been managed by us

    do {
        std::string transport_path = sd_bus_message_get_path(m);

        std::map<std::string, a2dp_transport_t>::iterator iter = transports_.begin();
        for (; iter != transports_.end(); iter++) {
            if (transport_path.compare(iter->second.path) == 0) {
                break;
            }
        }

        if (iter == transports_.end()) {
            // Not a transport on our list, break and dont continue!
            ADK_LOG_INFO(LOGTAG " Transport %s is not on our list", transport_path.c_str());
            break;
        }
        // This is a transport of our interest, so handle the changes
        const char *contents = NULL;
        char type;

        int r = sd_bus_message_read_basic(m, 's', &contents);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "container parsing err: %s\n", strerror(-r));
            break;
        }

        r = sd_bus_message_peek_type(m, &type, &contents);
        if (type != SD_BUS_TYPE_ARRAY) {
            ADK_LOG_ERROR(LOGTAG "container parsing err: Invalid Type %c", type);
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
                ADK_LOG_ERROR(LOGTAG "error parsing property name err: %s\n",
                    strerror(-r));
                break;
            }

            std::string prop_name(contents);

            if (prop_name.compare("State") == 0) {
                const char *state = NULL;
                r = parse_property_internal<const char *>(m, "s", &state);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG
                        "error parsing Transport1 property State "
                        "err: %s",
                        strerror(-r));
                    break;
                }
                ADK_LOG_INFO(LOGTAG "org.bluez.Transport1 State : %s\n", state);

                TransportStateChanged(state, &iter->second);
            } else {
                // Skip Processing of the rest of the containers
                // data of variant type
                r = sd_bus_message_skip(m, "v");
            }
            r = sd_bus_message_exit_container(m);
        }
        r = sd_bus_message_exit_container(m);
    } while (0);

    return 0;
}

int A2dpSplit::OnBluezInterfaceRemoved(sd_bus_message *m, sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    do {
        const char *path = NULL;
        int r = 0;

        r = sd_bus_message_read(m, "o", &path);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "object parsing err: %s\n", strerror(-r));
            break;
        }

        r = sd_bus_message_enter_container(m, 'a', "s");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "container parsing err: %s\n", strerror(-r));
            break;
        }

        while (true) {
            const char *iface = NULL;

            r = sd_bus_message_read(m, "s", &iface);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "interface parsing err: %s\n", strerror(-r));
                break;
            } else if (r == 0)
                break;

            if (strcmp(iface, BLUEZ_MEDIATRANSPORT1_INTF) == 0) {
                ADK_LOG_INFO(LOGTAG "org.bluez.MediaTransport1 %s removed", path);
                std::string transport_path(path);

                auto iter = transports_.begin();
                for (; iter != transports_.end(); iter++) {
                    if (transport_path.compare(iter->second.path) == 0) {
                        // Clear the Device created for the transport and remove the transport
                        if (iter->second.profile == A2dpType::SINK) {
                            if (is_transport_acquired(iter->second.state)) {
                                RemovePABtSplitDevice(true);
                            }
                        } else {
                            RemovePABtSplitDevice(false);
                        }
                        transports_.erase(iter);
                        break;
                    }
                }
                break;
            }
        }
    } while (0);

    return 0;
}

int A2dpSplit::CreatePABtSplitDevice(bool isSource, const char *encoding, uint32_t rate,
    const char *format, const char *map) {
    // Call Start stream config on the qahw Dbus interface and path
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    int r;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;
    sd_bus *pa_add_bus;
    std::string dev_path("/org/pulseaudio/ext/qahw/port/");

    if (isSource) {
        dev_path += "bta2dp_in";
    } else {
        dev_path += "bta2dp_out";
    }

    pa_add_bus =  static_cast<sd_bus *>(bt_handler_.GetDBusConnection(adk::btmanager::DBusConnectionType::PA_ADDRESS_BUS));
    if (!pa_add_bus) {
         ADK_LOG_ERROR(LOGTAG " PA Address Bus connection is not available\n");
         return -1;
    }

    std::mutex* pa_addr_mutex = static_cast<std::mutex*>(bt_handler_.GetDBusProcessThreadMutex(adk::btmanager::DBusConnectionType::PA_ADDRESS_BUS));
    do {
        r = sd_bus_message_new_method_call(pa_add_bus, &m,
            "org.pulseaudio.Server",
            dev_path.c_str(),
            "org.PulseAudio.Ext.Qahw.Module", "StartStream");

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to create method call message object for StartStream "
                "error %d - %s\n",
                r, strerror(-r));
            break;
        }

        r = sd_bus_message_append(m, "(suss)", encoding, rate, format, map);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "%s failed to append args to StartStream call, error %d - %s\n",
                __func__, r, strerror(-r));
            break;
        }
        std::lock_guard<std::mutex> bus_lock(*pa_addr_mutex);
        r = sd_bus_call(pa_add_bus, m, 0, &error, NULL);

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "A2dpSplit::%s sd_bus_call_method failed error %d - %s:%s\n",
                __func__, r, strerror(-r), error.message);
            break;
        }
    } while (0);

    if (NULL != m)
        sd_bus_message_unref(m);
    sd_bus_error_free(&error);

    return r;
}

int A2dpSplit::RemovePABtSplitDevice(bool isSource) {
    // Call Stop stream config on the qahw Dbus interface and path
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    int r;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;
    sd_bus *pa_add_bus;
    std::string dev_path("/org/pulseaudio/ext/qahw/port/");

    if (isSource) {
        dev_path += "bta2dp_in";
    } else {
        dev_path += "bta2dp_out";
    }

    pa_add_bus =  static_cast<sd_bus *>(bt_handler_.GetDBusConnection(adk::btmanager::DBusConnectionType::PA_ADDRESS_BUS));
    if (!pa_add_bus) {
         ADK_LOG_ERROR(LOGTAG " PA Address Bus connection is not available\n");
         return -1;
    }

    std::mutex* pa_addr_mutex = static_cast<std::mutex*>(bt_handler_.GetDBusProcessThreadMutex(adk::btmanager::DBusConnectionType::PA_ADDRESS_BUS));
    do {
        std::lock_guard<std::mutex> bus_lock(*pa_addr_mutex);
        r = sd_bus_call_method(pa_add_bus, NULL,
            dev_path.c_str(),
            "org.PulseAudio.Ext.Qahw.Module", "StopStream", &error, &m,
            NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                " A2dpSplit::%s sd_bus_call_method failed error %d - %s:%s\n",
                __func__, r, strerror(-r), error.message);
        }
    } while (0);

    sd_bus_error_free(&error);
    if (NULL != m)
        sd_bus_message_unref(m);

    return r;
}

int A2dpSplit::generic_method_handler_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    const sd_bus_error *e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR(LOGTAG "method failed %d : %s\n", sd_bus_error_get_errno(e),
            e->message);
        //        sd_bus_error_free(e);
    }
    return 1;
}

void A2dpSplit::RegisterEndpoint(A2dpCodec codec, A2dpType type) {
    ADK_LOG_DEBUG(LOGTAG "%s ", __func__);
    int r = 0;
    sd_bus_message *msg = NULL;
    sd_bus_error error = SD_BUS_ERROR_NULL;

    if (!sys_bus_) {
        ADK_LOG_ERROR(LOGTAG "System bus not available");
        return;
    }
    // RegisterEndpoint objects then register the Endpoints
    do {
        // The MediaEndpoint vtable object, implements intf org.bluez.MediaEndpoint1
        r = sd_bus_add_object_vtable(sys_bus_, &codec_slots[codec][type],
            A2DP_ENDPOINTS_PATH[codec][type], BLUEZ_MEDIAENDPOINT1_INTF,
            codec_table[codec], this);

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to create vtable object for"
                " codec %d type %d", codec, type);
        } else {
            // RegisterEndpoint:objpath,properties
            r = sd_bus_message_new_method_call(sys_bus_, &msg, BLUEZ_SERVICE,
                BLUEZ_SERVICE_HCI_PATH, BLUEZ_MEDIA1_INTF,
                "RegisterEndpoint");
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG
                    "Failed to create method call message "
                    "object for RegisterEndpoint");
                break;
            }

            r = sd_bus_message_append_basic(msg, 'o', A2DP_ENDPOINTS_PATH[codec][type]);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to append MediaEndpoint path");
                break;
            }

            if (codec == APTX_AD) {
                r = append_endpoint_properties(msg, codec, type, latency_range_a2dp_sink_, mode_a2dp_src_);
            } else {
                r = append_endpoint_properties(msg, codec, type);
            }

            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to append endpoint properties\n");
                break;
            }

            if (sd_async_) {
                r = sd_bus_call_async(sys_bus_, NULL, msg,
                    generic_method_handler_cb, NULL, 0);
            } else {
                r = sd_bus_call(sys_bus_, msg, 0, &error, NULL);
            }

            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG
                    "Failed to issue RegisterEndpoint method call: %s %s\n",
                    error.message, strerror(-r));
                break;
            }
        }
    } while (0);

    if (r < 0) {
        if (codec_slots[codec][type]) {
            sd_bus_slot_unref(codec_slots[codec][type]);
            codec_slots[codec][type] = NULL;
        }
    }
    if (NULL != msg)
        sd_bus_message_unref(msg);
    sd_bus_error_free(&error);
}

void A2dpSplit::UnregisterEndpoint(A2dpCodec codec, A2dpType type) {
    ADK_LOG_DEBUG(LOGTAG "%s ", __func__);

    sd_bus_message *msg = NULL;
    sd_bus_error error = SD_BUS_ERROR_NULL;

    if (!sys_bus_) {
        ADK_LOG_ERROR(LOGTAG "System bus not available");
        return;
    }

    do {
        if (codec_slots[codec][type]) {
            sd_bus_slot_unref(codec_slots[codec][type]);
            codec_slots[codec][type] = NULL;
        }
        // Get mpris properties, create register player method call, append path,
        // copy the properties
        int r = sd_bus_message_new_method_call(sys_bus_, &msg, BLUEZ_SERVICE,
            BLUEZ_SERVICE_HCI_PATH, BLUEZ_MEDIA1_INTF, "UnregisterEndpoint");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to create method call message "
                "object for UnregisterEndpoint");
            break;
        }

        r = sd_bus_message_append_basic(msg, 'o', A2DP_ENDPOINTS_PATH[codec][type]);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to append MediaEndpoint path");
            break;
        }

        if (sd_async_) {
            r = sd_bus_call_async(sys_bus_, NULL, msg,
                generic_method_handler_cb, NULL, 0);
        } else {
            r = sd_bus_call(sys_bus_, msg, 0, &error, NULL);
        }

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to issue UnregisterEndpoint method call: %s\n",
                error.message);
            break;
        }
    } while (0);

    if (NULL != msg)
        sd_bus_message_unref(msg);
    sd_bus_error_free(&error);
}

int A2dpSplit::set_configuration(sd_bus_message *m,
                                                     void *userdata,
                                                     sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    A2dpSplit *a2dp_split = static_cast<A2dpSplit *>(userdata);
    bool accept_config = false;
    a2dp_transport_t transport;
    transport.codec_id = A2dpCodec::CODEC_COUNT;

    const char *path = NULL;

    int r = parse_set_configuration(m, &transport);

    if (r) {
        switch (transport.codec_id) {
            case A2dpCodec::SBC:
                accept_config = a2dp_split->check_sbc_configuration(&transport.config.sbc);
                transport.sampling_rate = sbc_get_rate(transport.config.sbc.freq);
                transport.sample_format = "s16le";
                break;
            case A2dpCodec::MP3:
                accept_config = a2dp_split->check_mp3_configuration(&transport.config.mp3);
                transport.sampling_rate = mp3_get_rate(transport.config.mp3.freq);
                transport.sample_format = "s16le";
                break;
            case A2dpCodec::AAC:
                accept_config = a2dp_split->check_aac_configuration(&transport.config.aac, transport.profile);
                transport.sampling_rate = aac_get_rate(transport.config.aac.samp_freq1, transport.config.aac.samp_freq2);
                transport.sample_format = "s16le";
                break;
            case A2dpCodec::APTX_AD:
                accept_config = a2dp_split->check_aptx_ad_configuration(&transport.config.aptx_ad);
                transport.sampling_rate = aptx_ad_get_rate(transport.config.aptx_ad.samp_freq);
                transport.sample_format = "s24le";
                break;
            case A2dpCodec::APTX_HD:
                accept_config = a2dp_split->check_aptx_hd_configuration(&transport.config.aptx_hd);
                transport.sampling_rate = aptx_hd_get_rate(transport.config.aptx_hd.samp_freq);
                transport.sample_format = "s24le";
                break;
            case A2dpCodec::APTX:
                accept_config = a2dp_split->check_aptx_configuration(&transport.config.aptx);
                transport.sampling_rate = aptx_get_rate(transport.config.aptx.samp_freq);
                transport.sample_format = "s16le";
                break;
            default:
                ADK_LOG_DEBUG(LOGTAG " Unsupported Codec Format");
                break;
        }
    }

    ADK_LOG_DEBUG(LOGTAG "Sampling Rate: %" PRIu32, transport.sampling_rate);

    if (r < 0 || !accept_config) {
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_INVALID_ARGS, "org.bluez.Error.InvalidArguments");
    }

    // The Transport should be added to the list if its not already there for the device, if it's
    // already present then there's some gap on the daemon and AM's state. For continuity its
    // better to reset that transport.

    const auto &iter = a2dp_split->transports_.find(transport.device);
    if (iter != a2dp_split->transports_.end()) {
        ADK_LOG_DEBUG(LOGTAG " WARNING Transport Already Exists for the device");
        // TODO:Check is it required to cleanup the transport
        a2dp_split->transports_.erase(iter);
    }

    ADK_LOG_DEBUG(LOGTAG "Adding Transport %s", transport.path.c_str());
    ADK_LOG_DEBUG(LOGTAG "Profile:%d state:%d", transport.profile, transport.state);
    a2dp_split->transports_[transport.device] = transport;

    /* For A2dp sink connection, Qahw source device would be created based on transport state.
     For A2dp source connection, Qahw sink device would be created on connection and would be available till the timeline of the connection.
     Qahw/HAL would handle the link resumption and notify Bt SoC/Fluoride */

    if ((transport.profile == A2dpType::SINK) && (transport.state == TRANSPORT_STATE_PENDING)) {
        a2dp_split->AcquireTransport(&transport);
    } else if ((transport.profile == A2dpType::SOURCE) && (transport.state == TRANSPORT_STATE_PENDING)) {
        r = a2dp_split->CreatePABtSplitDevice(false, "pcm", transport.sampling_rate, transport.sample_format.c_str(), "front-left,front-right");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to create PA bt sink device, message:%s\n", strerror(-r));
            return sd_bus_reply_method_return(m, NULL);
        }
        a2dp_split->AcquireTransport(&transport);
    } else if (transport.profile == A2dpType::SOURCE) {
        r = a2dp_split->CreatePABtSplitDevice(false, "pcm", transport.sampling_rate, transport.sample_format.c_str(), "front-left,front-right");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to create PA bt sink device, message:%s\n", strerror(-r));
            return sd_bus_reply_method_return(m, NULL);
        }
    }

    return sd_bus_reply_method_return(m, NULL);
}

int A2dpSplit::select_configuration(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    int r = 0;
    return sd_bus_error_setf(ret_error, SD_BUS_ERROR_INVALID_ARGS, "org.bluez.Error.InvalidArguments");
}

int A2dpSplit::clear_configuration(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    int r = 0;
    const char *objpath = NULL;

    A2dpSplit *a2dp_split = static_cast<A2dpSplit *>(userdata);

    r = sd_bus_message_read(m, "o", &objpath);
    // Check if there is a transport on the transports map and remove the same
    for (auto &transport : a2dp_split->transports_) {
        if (transport.second.path.compare(objpath) == 0) {
            ADK_LOG_DEBUG(LOGTAG "Transport exists on our list, state:%d", transport.second.state);
            if (transport.second.profile == A2dpType::SINK) {
                if (is_transport_acquired(transport.second.state)) {
                    a2dp_split->RemovePABtSplitDevice(true);
                }
            } else {
                a2dp_split->RemovePABtSplitDevice(false);
            }
            a2dp_split->transports_.erase(transport.first);
            break;
        }
    }
    return sd_bus_reply_method_return(m, NULL);
}

int A2dpSplit::sbc_release(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    int r = 0;
    return sd_bus_reply_method_return(m, NULL);
}

int A2dpSplit::mp3_release(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    return sd_bus_reply_method_return(m, NULL);
}

int A2dpSplit::aac_release(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    return sd_bus_reply_method_return(m, NULL);
}

int A2dpSplit::aptx_ad_release(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    return sd_bus_reply_method_return(m, NULL);
}

int A2dpSplit::aptx_release(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    return sd_bus_reply_method_return(m, NULL);
}

int A2dpSplit::aptx_hd_release(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    return sd_bus_reply_method_return(m, NULL);
}

bool A2dpSplit::check_sbc_configuration(a2dp_sbc_t *config) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    if (config->freq != SBC_SAMPLING_RATE_16000
        && config->freq != SBC_SAMPLING_RATE_32000
        && config->freq != SBC_SAMPLING_RATE_44100
        && config->freq != SBC_SAMPLING_RATE_48000) {
        ADK_LOG_ERROR(LOGTAG "Invalid sampling frequency in configuration");
        return false;
    }

    if (config->ch_mode != SBC_CHAN_MODE_MONO
        && config->ch_mode != SBC_CHAN_MODE_DUAL_CHANNEL
        && config->ch_mode != SBC_CHAN_MODE_STEREO
        && config->ch_mode != SBC_CHAN_MODE_JOINT_STEREO) {
        ADK_LOG_ERROR(LOGTAG "Invalid channel mode in configuration");
        return false;
    }

    if (config->alloc_method != SBC_ALLOCATION_METHOD_SNR
        && config->alloc_method != SBC_ALLOCATION_METHOD_LOUDNESS) {
        ADK_LOG_ERROR(LOGTAG "Invalid allocation method in configuration");
        return false;
    }

    if (config->subbands != SBC_SUBBANDS_COUNT_4
        && config->subbands != SBC_SUBBANDS_COUNT_8) {
        ADK_LOG_ERROR(LOGTAG "Invalid subbands in configuration");
        return false;
    }

    if (config->blk_len != SBC_BLK_LENGTH_4
        && config->blk_len != SBC_BLK_LENGTH_8
        && config->blk_len != SBC_BLK_LENGTH_12
        && config->blk_len != SBC_BLK_LENGTH_16) {
        ADK_LOG_ERROR(LOGTAG "Invalid block length in configuration");
        return false;
    }

    ADK_LOG_DEBUG(LOGTAG "ch mod: %" PRIu8 " freq: %" PRIu8
                         " alloc_meth: %" PRIu8 " subbands: %" PRIu8
                         " blk_len: %" PRIu8 " min_btpool: %" PRIu8
                         " max_btpool: %" PRIu8 "\n",
        config->ch_mode, config->freq, config->alloc_method,
        config->subbands, config->blk_len, config->min_bitpool,
        config->max_bitpool);

    return true;
}

bool A2dpSplit::check_mp3_configuration(a2dp_mp3_t *c) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    if (c->layer != MPEG_LAYER1 && c->layer != MPEG_LAYER2
        && c->layer != MPEG_LAYER3) {
        ADK_LOG_ERROR(LOGTAG "Invalid allocation method in configuration");
        return false;
    }

    if (c->freq != MPEG_SAMPLING_RATE_16000
        && c->freq != MPEG_SAMPLING_RATE_22050
        && c->freq != MPEG_SAMPLING_RATE_24000
        && c->freq != MPEG_SAMPLING_RATE_32000
        && c->freq != MPEG_SAMPLING_RATE_44100
        && c->freq != MPEG_SAMPLING_RATE_48000) {
        ADK_LOG_ERROR(LOGTAG "Invalid sampling frequency in configuration");
        return false;
    }

    if (c->ch_mode != MPEG_CHAN_MODE_MONO
        && c->ch_mode != MPEG_CHAN_MODE_DUAL_CHANNEL
        && c->ch_mode != MPEG_CHAN_MODE_STEREO
        && c->ch_mode != MPEG_CHAN_MODE_JOINT_STEREO) {
        ADK_LOG_ERROR(LOGTAG "Invalid channel mode in configuration");
        return false;
    }

    ADK_LOG_DEBUG(LOGTAG "mp3 config received cha_mode: %" PRIu8
                         " crc: %" PRIu8 " layer: %" PRIu8 " freq: %" PRIu8
                         " mpf: %" PRIu8 " rfa: %" PRIu8 " bitrate: %" PRIu16,
        c->ch_mode, c->crc, c->layer, c->freq, c->mpf, c->rfa, c->bitrate);
    return true;
}

bool A2dpSplit::check_aac_configuration(a2dp_aac_t *c, A2dpType profile) {
    //We are getting object type only for A2DP sink profile. It is not applicable for A2DP source.
    //So skip this validation for A2DP source profile.
    if(profile != A2dpType::SOURCE) {
        if (c->object_type != AAC_OBJ_TYPE_MPEG_2_AAC_LC
            && c->object_type != AAC_OBJ_TYPE_MPEG_4_AAC_LC
            && c->object_type != AAC_OBJ_TYPE_MPEG_4_AAC_LTP
            && c->object_type != AAC_OBJ_TYPE_MPEG_4_AAC_SCA) {
            ADK_LOG_ERROR(LOGTAG "Invalid allocation method in configuration");
            return false;
        }
    }

    if (c->samp_freq1 != AAC_SAMP_FREQ_8000
        && c->samp_freq1 != AAC_SAMP_FREQ_11025
        && c->samp_freq1 != AAC_SAMP_FREQ_12000
        && c->samp_freq1 != AAC_SAMP_FREQ_16000
        && c->samp_freq1 != AAC_SAMP_FREQ_22050
        && c->samp_freq1 != AAC_SAMP_FREQ_24000
        && c->samp_freq1 != AAC_SAMP_FREQ_32000
        && c->samp_freq1 != AAC_SAMP_FREQ_44100
        && c->samp_freq2 != AAC_SAMP_FREQ_48000
        && c->samp_freq2 != AAC_SAMP_FREQ_64000
        && c->samp_freq2 != AAC_SAMP_FREQ_88200
        && c->samp_freq2 != AAC_SAMP_FREQ_96000) {
        ADK_LOG_ERROR(LOGTAG "Invalid sampling frequency in configuration");
        return false;
    }

    if (c->channels != AAC_CHANNELS_1 && c->channels != AAC_CHANNELS_2) {
        ADK_LOG_ERROR(LOGTAG "Invalid channel mode in configuration");
        return false;
    }

    ADK_LOG_DEBUG(LOGTAG "aac config received: object_type: %" PRIu8
                         " rfa: %" PRIu16 " channels: %" PRIu16 " freq: %" PRIu16
                         " bit_rate: %" PRIu32 "\n",
        c->object_type, c->rfa, c->channels,
        (c->samp_freq1) ? c->samp_freq1 : c->samp_freq2, c->bit_rate);

    return true;
}

bool A2dpSplit::check_aptx_ad_configuration(a2dp_aptx_ad_t *c) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    if (c->vendor_id != QTI_VENDOR_ID || c->codec_id != APTX_CODEC_ID_ADAPTIVE) {
        ADK_LOG_ERROR(LOGTAG "Invalid Vendor ID or codec ID for the Endpoint");
        return false;
    }

    if (c->samp_freq != APTX_AD_SAMPLERATE_44100
        && c->samp_freq != APTX_AD_SAMPLERATE_48000
        && c->samp_freq != APTX_AD_SAMPLERATE_96000
        && c->samp_freq != APTX_AD_SAMPLERATE_192000) {
        ADK_LOG_ERROR(LOGTAG "Invalid sampling frequency in configuration");
        return false;
    }

    if (c->channel_mode != APTX_AD_CHANNELS_MONO
        && c->channel_mode != APTX_AD_CHANNELS_STEREO
        && c->channel_mode != APTX_AD_CHANNELS_TWS_STEREO
        && c->channel_mode != APTX_AD_CHANNELS_JOINT_STEREO
        && c->channel_mode != APTX_AD_CHANNELS_TWS_MONO) {
        ADK_LOG_ERROR(LOGTAG "Invalid channel mode in configuration");
        return false;
    }
    ADK_LOG_DEBUG(LOGTAG "APTX Adaptive : channels: %d" PRIu16 "freq: %" PRIu8 "\n", c->channel_mode, c->samp_freq);
    return true;
}

bool A2dpSplit::check_aptx_configuration(a2dp_aptx_t *c) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    if (c->vendor_id != APT_VENDOR_ID || c->codec_id != APTX_CODEC_ID_CLASSIC) {
        ADK_LOG_ERROR(LOGTAG "Invalid Vendor ID or codec ID for the Endpoint");
        return false;
    }

    if (c->samp_freq != APTX_SAMPLERATE_44100
        && c->samp_freq != APTX_SAMPLERATE_48000) {
        ADK_LOG_ERROR(LOGTAG "Invalid sampling frequency in configuration");
        return false;
    }

    if (c->channel_mode != APTX_CHANNELS_MONO
        && c->channel_mode != APTX_CHANNELS_STEREO) {
        ADK_LOG_ERROR(LOGTAG "Invalid channel mode in configuration");
        return false;
    }
    ADK_LOG_DEBUG(LOGTAG "APTX Classic: channels: %d" PRIu16 "freq: %" PRIu8 "\n", c->channel_mode, c->samp_freq);
    return true;
}

bool A2dpSplit::check_aptx_hd_configuration(a2dp_aptx_hd_t *c) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    if (c->vendor_id != QTI_VENDOR_ID || c->codec_id != APTX_CODEC_ID_HD) {
        ADK_LOG_ERROR(LOGTAG "Invalid Vendor ID or codec ID for the Endpoint");
        return false;
    }

    if (c->samp_freq != APTX_HD_SAMPLERATE_44100
        && c->samp_freq != APTX_HD_SAMPLERATE_48000) {
        ADK_LOG_ERROR(LOGTAG "Invalid sampling frequency in configuration");
        return false;
    }

    if (c->channel_mode != APTX_HD_CHANNELS_STEREO) {
        ADK_LOG_ERROR(LOGTAG "Invalid channel mode in configuration");
        return false;
    }
    ADK_LOG_DEBUG(LOGTAG "APTX HD : channels: %d" PRIu16 "freq: %" PRIu8 "\n", c->channel_mode, c->samp_freq);
    return true;
}

int A2dpSplit::check_haven_license() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    typedef int (*alm_check_license_t)( uint32_t feature_id);
    alm_check_license_t verify_haven_license = nullptr;
    void *alm_handle = dlopen(kLibAlm, RTLD_NOW);

    if (alm_handle == nullptr) {
        ADK_LOG_ERROR(LOGTAG "Could not find: %s\n", kLibAlm);
        return 1;
    }

    verify_haven_license = reinterpret_cast<alm_check_license_t>(dlsym(alm_handle, "alm_check_license"));
    if (verify_haven_license == nullptr) {
        ADK_LOG_ERROR(LOGTAG " %s Could not find the symbol alm_check_license from %s", __func__, kLibAlm);
        dlclose(alm_handle);
        return 1;
    }

    int ret = verify_haven_license(KAptxFeatureId);

    dlclose(alm_handle);
    return ret;
}
