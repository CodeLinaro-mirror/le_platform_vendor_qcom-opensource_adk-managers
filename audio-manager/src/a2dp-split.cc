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

#include "a2dp-split.h"
#include "adk/log.h"
#include "device-bluetooth-handler.h"

#define LOGTAG "A2DP_SPLIT "

const char *const BT_TRANSPORT_PROP_CHANGED_MATCH =
    "type='signal',sender='org.bluez',"
    "interface='org.freedesktop.DBus.Properties',"
    "member='PropertiesChanged',"
    "arg0='org.bluez.MediaTransport1'";

const char *const BT_INTF_REM_MATCH =
    "type='signal',sender='org.bluez',path='/',"
    "interface='org.freedesktop.DBus.ObjectManager',member='InterfacesRemoved'";

const char *const UUID_A2DP[2] = {
    "0000110a-0000-1000-8000-00805f9b34fb",
    "0000110b-0000-1000-8000-00805f9b34fb"};  // SRC,SNK

#define A2DP_CODEC_SBC 0x00     // SBC
#define A2DP_CODEC_MPEG12 0x01  // MP3
#define A2DP_CODEC_MPEG24 0x02  // AAC
#define A2DP_CODEC_APTX 0x05    // APTx Adaptive

const uint8_t a2dp_codec_id[A2dpCodec::CODEC_COUNT] = {
    A2DP_CODEC_SBC,
    A2DP_CODEC_MPEG12,
    A2DP_CODEC_MPEG24,
    A2DP_CODEC_APTX};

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
#define MPEG_CHAN_MODE_STEREO 1

#define MPEG_LAYER1 (1 << 2)
#define MPEG_LAYER2 (1 << 1)
#define MPEG_LAYER3 1

#define MPEG_SAMPLING_RATE_16000 (1 << 5)
#define MPEG_SAMPLING_RATE_22050 (1 << 4)
#define MPEG_SAMPLING_RATE_24000 (1 << 3)
#define MPEG_SAMPLING_RATE_32000 (1 << 2)
#define MPEG_SAMPLING_RATE_44100 (1 << 1)
#define MPEG_SAMPLING_RATE_48000 1

#define AAC_OBJ_TYPE_MPEG_2_AAC_LC (1 << 3)
#define AAC_OBJ_TYPE_MPEG_4_AAC_LC (1 << 2)
#define AAC_OBJ_TYPE_MPEG_4_AAC_LTP (1 << 1)
#define AAC_OBJ_TYPE_MPEG_4_AAC_SCA 1

#define AAC_SAMP_FREQ_8000 (1 << 11)
#define AAC_SAMP_FREQ_11025 (1 << 10)
#define AAC_SAMP_FREQ_12000 (1 << 9)
#define AAC_SAMP_FREQ_16000 (1 << 8)
#define AAC_SAMP_FREQ_22050 (1 << 7)
#define AAC_SAMP_FREQ_24000 (1 << 6)
#define AAC_SAMP_FREQ_32000 (1 << 5)
#define AAC_SAMP_FREQ_44100 (1 << 4)
#define AAC_SAMP_FREQ_48000 (1 << 3)
#define AAC_SAMP_FREQ_64000 (1 << 2)
#define AAC_SAMP_FREQ_88200 (1 << 1)
#define AAC_SAMP_FREQ_96000 1

#define AAC_CHANNELS_1 (1 << 1)
#define AAC_CHANNELS_2 1

#define AAC_VBR_SUPP 1
#define AAC_VBR_NOT_SUPP 0

#define AAC_BIT_RATE_MSK 0x007FFFFF

#define APTX_VENDOR_ID 0x0000004F
#define APTX_CODEC_ID_BLUETOOTH 1

#define APTX_SAMPLERATE_44100 (1 << 1)
#define APTX_SAMPLERATE_48000 1

#define APTX_CHANNELS_STEREO (1 << 1)
#define APTX_CHANNELS_MONO 1

#define APTX_FUTURE_1 1
#define APTX_FUTURE_2 1

const char *const A2DP_ENDPOINTS_PATH[A2dpCodec::CODEC_COUNT][2] = {
    {"/MediaEndpoint/A2DPSource/SBC", "/MediaEndpoint/A2DPSink/SBC"},
    {"/MediaEndpoint/A2DPSource/MP3", "/MediaEndpoint/A2DPSink/MP3"},
    {"/MediaEndpoint/A2DPSource/AAC", "/MediaEndpoint/A2DPSink/AAC"},
    {"/MediaEndpoint/A2DPSource/APTXADAP", "/MediaEndpoint/A2DPSink/APTXADAP"}};

static const sd_bus_vtable sbc_endpoint_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("SetConfiguration", "oa{sv}", NULL,
        &A2dpSplit::sbc_set_configuration, 0),
    SD_BUS_METHOD(
        "SelectConfiguration", "ay", "ay",
        &A2dpSplit::sbc_select_configuration, 0),
    SD_BUS_METHOD(
        "ClearConfiguration", "o", NULL,
        &A2dpSplit::sbc_clear_configuration, 0),
    SD_BUS_METHOD(
        "Release", NULL, NULL, &A2dpSplit::sbc_release, 0),
    SD_BUS_VTABLE_END};

static const sd_bus_vtable mp3_endpoint_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("SetConfiguration", "oa{sv}", NULL,
        &A2dpSplit::mp3_set_configuration, 0),
    SD_BUS_METHOD(
        "SelectConfiguration", "ay", "ay",
        &A2dpSplit::mp3_select_configuration, 0),
    SD_BUS_METHOD(
        "ClearConfiguration", "o", NULL,
        &A2dpSplit::mp3_clear_configuration, 0),
    SD_BUS_METHOD(
        "Release", NULL, NULL, &A2dpSplit::sbc_release, 0),
    SD_BUS_VTABLE_END};

static const sd_bus_vtable aac_endpoint_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("SetConfiguration", "oa{sv}", NULL,
        &A2dpSplit::aac_set_configuration, 0),
    SD_BUS_METHOD(
        "SelectConfiguration", "ay", "ay",
        &A2dpSplit::aac_select_configuration, 0),
    SD_BUS_METHOD(
        "ClearConfiguration", "o", NULL,
        &A2dpSplit::aac_clear_configuration, 0),
    SD_BUS_METHOD(
        "Release", NULL, NULL, &A2dpSplit::aac_release, 0),
    SD_BUS_VTABLE_END};

static const sd_bus_vtable aptx_ad_endpoint_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("SetConfiguration", "oa{sv}", NULL,
        &A2dpSplit::aptx_ad_set_configuration, 0),
    SD_BUS_METHOD(
        "SelectConfiguration", "ay", "ay",
        &A2dpSplit::aptx_ad_select_configuration, 0),
    SD_BUS_METHOD(
        "ClearConfiguration", "o", NULL,
        &A2dpSplit::aptx_ad_clear_configuration, 0),
    SD_BUS_METHOD(
        "Release", NULL, NULL, &A2dpSplit::aptx_ad_release, 0),
    SD_BUS_VTABLE_END};

static const sd_bus_vtable *codec_table[A2dpCodec::CODEC_COUNT] = {
    sbc_endpoint_vtable,
    mp3_endpoint_vtable,
    aac_endpoint_vtable,
    aptx_ad_endpoint_vtable};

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
} __attribute__((packed)) a2dp_mpeg_t;

typedef struct {
    uint8_t object_type;
    uint16_t rfa : 2;
    uint16_t channels : 2;
    uint16_t samp_freq : 12;
    uint32_t bit_rate;
} __attribute__((packed)) a2dp_aac_t;

typedef struct {
    uint32_t vendor_id;
    uint16_t codec_id;
    uint8_t channel_mode : 4;
    uint8_t samp_freq : 4;
    uint8_t future1;
    uint8_t future2;
} __attribute__((packed)) a2dp_aptx_t;

// Utility method for sd message handling
template <typename T>
int append_property(sd_bus_message *msg, const char *name, const char *type,
    T value) {
    ADK_LOG_DEBUG(LOGTAG "%s name: %s type: %s", __func__, name, type);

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

int append_endpoint_properties(sd_bus_message *msg, A2dpCodec codec,
    A2dpType type) {
    ADK_LOG_DEBUG(LOGTAG "%s name: codec:%d type: %d", __func__,
        static_cast<int>(codec), static_cast<int>(type));

    int r = sd_bus_message_open_container(msg, SD_BUS_TYPE_ARRAY, "{sv}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to open array container");
        return r;
    }

    append_property<const char *>(msg, "UUID", "s", UUID_A2DP[type]);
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
            a2dp_mpeg_t caps;

            caps.ch_mode = MPEG_CHAN_MODE_MONO | MPEG_CHAN_MODE_DUAL_CHANNEL
                | MPEG_CHAN_MODE_STEREO | MPEG_CHAN_MODE_STEREO;
            caps.layer = MPEG_LAYER1 | MPEG_LAYER2 | MPEG_LAYER3;
            caps.freq = MPEG_SAMPLING_RATE_16000 | MPEG_SAMPLING_RATE_22050
                | MPEG_SAMPLING_RATE_24000 | MPEG_SAMPLING_RATE_32000
                | MPEG_SAMPLING_RATE_44100 | MPEG_SAMPLING_RATE_48000;

            r = sd_bus_message_append_array(msg, 'y', &caps, sizeof(a2dp_mpeg_t));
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
            caps.samp_freq = AAC_SAMP_FREQ_8000 | AAC_SAMP_FREQ_11025
                | AAC_SAMP_FREQ_12000 | AAC_SAMP_FREQ_16000
                | AAC_SAMP_FREQ_22050 | AAC_SAMP_FREQ_24000
                | AAC_SAMP_FREQ_32000 | AAC_SAMP_FREQ_44100
                | AAC_SAMP_FREQ_48000 | AAC_SAMP_FREQ_64000
                | AAC_SAMP_FREQ_88200 | AAC_SAMP_FREQ_96000;
            caps.channels = AAC_CHANNELS_1 | AAC_CHANNELS_2;

            r = sd_bus_message_append_array(msg, 'y', &caps, sizeof(a2dp_aac_t));
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to append AAC capabilities");
            }
            break;
        }
        case A2dpCodec::APTX_AD: {
            a2dp_aptx_t capabilities;

            capabilities.vendor_id = APTX_VENDOR_ID;
            capabilities.codec_id = APTX_CODEC_ID_BLUETOOTH;
            capabilities.samp_freq = APTX_SAMPLERATE_44100
                | APTX_SAMPLERATE_48000;
            capabilities.channel_mode = APTX_CHANNELS_STEREO
                | APTX_CHANNELS_MONO;

            r = sd_bus_message_append_array(msg, 'y', &capabilities, 9);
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
int parse_property_internal(sd_bus_message *m, const char *type, T *value) {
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
int parse_array_property(sd_bus_message *m, T *value, std::size_t *size,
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

template <typename T>
int parse_set_configuration(sd_bus_message *m, sd_bus_error *ret_error,
    T *value, const char **path = NULL) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    const char *contents = NULL;
    int r;
    char type;

    r = sd_bus_message_read(m, "o", &contents);

    *path = contents;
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
            } else if (name.compare("UUID") == 0) {
                r = parse_property_internal<const char *>(m, "s", &contents);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing UUID msg: %s\n",
                        strerror(-r));
                    break;
                }

                ADK_LOG_INFO(LOGTAG "UUID : %s", contents);
            } else if (name.compare("Codec") == 0) {
                uint8_t codec;

                r = parse_property_internal<uint8_t>(m, "y", &codec);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing Codec msg: %s\n",
                        strerror(-r));
                    break;
                }

                ADK_LOG_INFO(LOGTAG "Codec : %d", codec);
            } else if (name.compare("Configuration") == 0) {
                const uint8_t *config = NULL;
                std::size_t size = 0;

                r = parse_array_property<const uint8_t *>(m, &config, &size,
                    "ay", 'y');
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing Configuration msg: %s\n",
                        strerror(-r));
                    break;
                }

                if (size != sizeof(T)) {
                    ADK_LOG_ERROR(LOGTAG "Configuration array of invalid size");
                    r = -1;
                    break;
                }

                for (int i = 0; i < size; i++)
                    ADK_LOG_DEBUG(LOGTAG "byte: %" PRIu8 "\n", config[i]);

                // Copy the raw config bytes on to the provided
                // config structure for the specific codec
                memcpy(value, config, size);

            } else if (name.compare("State") == 0) {
                r = parse_property_internal<const char *>(m, "s", &contents);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing State msg: %s\n",
                        strerror(-r));
                    break;
                }

                ADK_LOG_INFO(LOGTAG "State : %s", contents);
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

A2dpSplit::A2dpSplit(adk::audiomanager::IAudioManager &audio_manager,
    sd_bus *sys_bus)
    : audio_manager_(audio_manager), sys_bus_(sys_bus) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
}

void A2dpSplit::Init() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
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

    // Post init all the dbus methods have to be async
    sd_async_ = true;
}

void A2dpSplit::Deinit() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
}

void A2dpSplit::HandlePowerOn() {
    ADK_LOG_DEBUG(LOGTAG "%s ", __func__);

    RegisterEndpoint(A2dpCodec::SBC, A2dpType::SOURCE);
    RegisterEndpoint(A2dpCodec::SBC, A2dpType::SINK);
    // TODO: Currently MP3 source Endpoint registration fails
    /*    RegisterEndpoint(A2dpCodec::MP3, A2dpType::SOURCE);
	 RegisterEndpoint(A2dpCodec::MP3, A2dpType::SINK);
	 RegisterEndpoint(A2dpCodec::AAC, A2dpType::SOURCE);
	 RegisterEndpoint(A2dpCodec::AAC, A2dpType::SINK);
	 RegisterEndpoint(A2dpCodec::APTXADAP, A2dpType::SOURCE);
	 RegisterEndpoint(A2dpCodec::APTXADAP, A2dpType::SINK);*/
}

void A2dpSplit::HandlePowerOff() {
    ADK_LOG_DEBUG(LOGTAG "%s ", __func__);
    UnregisterEndpoint(A2dpCodec::SBC, A2dpType::SOURCE);
    UnregisterEndpoint(A2dpCodec::SBC, A2dpType::SINK);
    //TODO: Uncomment Endpoint unregistration for registered Endpoints
    /*UnregisterEndpoint(A2dpCodec::MP3, A2dpType::SOURCE);
	 UnregisterEndpoint(A2dpCodec::MP3, A2dpType::SINK);
	 UnregisterEndpoint(A2dpCodec::AAC, A2dpType::SOURCE);
	 UnregisterEndpoint(A2dpCodec::AAC, A2dpType::SINK);
	 UnregisterEndpoint(A2dpCodec::APTXADAP, A2dpType::SOURCE);
	 UnregisterEndpoint(A2dpCodec::APTXADAP, A2dpType::SINK);*/
}

void A2dpSplit::TransportStateChanged(std::string state, const char *path) {
    ADK_LOG_DEBUG(LOGTAG "%s state: %s path:%s", __func__, state.c_str(), path);

    transport_state_ = state;
    if (transport_state_.compare("idle") == 0) {
        if (transport_acquired_) {
            //TODO:: delete qahw bt device
            ReleaseTransport(path);
        }
    } else if (transport_state_.compare("pending") == 0) {
        //TODO:: Create qahw bt device
        AcquireTransport(path);
    } else if (transport_state_.compare("active") == 0) {
        // Nothing to be done
    } else {
        ADK_LOG_DEBUG(LOGTAG "%s invalid state received", __func__);
    }
}

void A2dpSplit::AcquireTransport(const char *path) {
    ADK_LOG_DEBUG(LOGTAG "%s rate: %" PRIu32 "", __func__, pa_device_rate_);

    //TODO: Create PA bt device with the conf params
    int r = CreatePABtSplitSourceDevice("pcm", pa_device_rate_, "s16le",
        "front-left,front-right");

    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to create PA bt device, message:%s\n",
            strerror(-r));
    } else {
        r = sd_bus_call_method_async(sys_bus_, NULL, BLUEZ_SERVICE, path,
            BLUEZ_MEDIATRANSPORT1_INTF, "Acquire", transport_acquire_cb,
            this, NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to post Acquire call on MediaTransport1 interface");
        } else {
            transport_acquired_ = true;
        }
    }
}

void A2dpSplit::ReleaseTransport(const char *path) {
    ADK_LOG_DEBUG(LOGTAG "%s ", __func__);

    int r = sd_bus_call_method_async(sys_bus_, NULL, BLUEZ_SERVICE, path,
        BLUEZ_MEDIATRANSPORT1_INTF, "Release", generic_method_handler_cb,
        NULL, NULL);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG
            "Failed to post Release call on MediaTransport1 interface");
    } else {
        transport_acquired_ = false;
        //TODO: Remove PA bt device
        r = RemovePABtSplitSourceDevice();
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to remove PA bt device, message:%s\n",
                strerror(-r));
        }
    }
}

int A2dpSplit::transport_acquire_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    sd_bus_slot *slot = NULL;
    A2dpSplit *a2dp_split = static_cast<A2dpSplit *>(userdata);
    int r = 0;

    if (a2dp_split == NULL)
        return -1;

    const sd_bus_error *e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR(LOGTAG "%s get failed %d : %s\n", __func__,
            sd_bus_error_get_errno(e), e->message);
        //        sd_bus_error_free(e);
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

int A2dpSplit::bluez_transport_properties_changed_cb(sd_bus_message *m,
    void *userdata, sd_bus_error *err) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    A2dpSplit *a2dp_split = static_cast<A2dpSplit *>(userdata);

    do {
        if (a2dp_split->transport_fd_path_.compare(sd_bus_message_get_path(m))
            != 0) {
            // Not of our interest
            break;
        }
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

                a2dp_split->TransportStateChanged(state, sd_bus_message_get_path(m));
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

int A2dpSplit::on_bluez_interface_removed(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    A2dpSplit *a2dp_split = static_cast<A2dpSplit *>(userdata);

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
                a2dp_split->transport_state_ = "";
                a2dp_split->transport_fd_path_ = "";
                a2dp_split->transport_acquired_ = false;
                a2dp_split->RemovePABtSplitSourceDevice();
                break;
            }
        }
    } while (0);

    return 0;
}

int A2dpSplit::CreatePABtSplitSourceDevice(char *encoding, uint32_t rate,
    char *format, char *map) {
    // Call Start stream config on the qahw Dbus interface and path
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    int r;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;
    sd_bus *pa_add_bus;

    // Create an Address bus to communitate with PA dbus interface directly

    do {
        r = sd_bus_new(&pa_add_bus);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "PA Address bus Creation Failed with %d - %s", r,
                strerror(-r));
            break;
        }
        r = sd_bus_set_address(pa_add_bus,
            "unix:path=/var/run/pulse/dbus-socket");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Set PA bus address Failed %d - %s", r, strerror(-r));
            break;
        }
        r = sd_bus_set_anonymous(pa_add_bus, 1);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "PA bus set anonymous Failed: %d - %s", r,
                strerror(-r));
            break;
        }
        if (sd_bus_start(pa_add_bus) < 0) {
            ADK_LOG_ERROR(LOGTAG "Couldn't Start the PA Address Bus\n");
            break;
        }

        r = sd_bus_message_new_method_call(pa_add_bus, &m,
            "org.pulseaudio.Server",
            "/org/pulseaudio/ext/qahw/port/bta2dp_in",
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
    sd_bus_flush_close_unref(pa_add_bus);
    return r;
}

int A2dpSplit::RemovePABtSplitSourceDevice() {
    // Call Stop stream config on the qahw Dbus interface and path
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    int r;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;

    sd_bus *pa_add_bus;

    // Create an Address bus to communitate with PA dbus interface directly

    do {
        r = sd_bus_new(&pa_add_bus);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "PA Address bus Creation Failed with %d - %s", r,
                strerror(-r));
            break;
        }
        r = sd_bus_set_address(pa_add_bus,
            "unix:path=/var/run/pulse/dbus-socket");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Set PA bus address Failed %d - %s", r,
                strerror(-r));
            break;
        }
        r = sd_bus_set_anonymous(pa_add_bus, 1);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "PA bus set anonymous Failed: %d - %s", r,
                strerror(-r));
            break;
        }
        if (sd_bus_start(pa_add_bus) < 0) {
            ADK_LOG_ERROR(LOGTAG "Couldn't Start the PA Address Bus\n");
            break;
        }

        r = sd_bus_call_method(pa_add_bus, NULL,
            "/org/pulseaudio/ext/qahw/port/bta2dp_in",
            "org.PulseAudio.Ext.Qahw.Module", "StopStream", &error, &m,
            NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "A2dpSplit::%s sd_bus_call_method failed error %d - %s:%s\n",
                __func__, r, strerror(-r), error.message);
        }
    } while (0);

    sd_bus_error_free(&error);
    if (NULL != m)
        sd_bus_message_unref(m);
    sd_bus_flush_close_unref(pa_add_bus);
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
        ADK_LOG_ERROR(LOGTAG "User bus not available");
        return;
    }
    // RegisterEndpoint objects then register the Endpoints
    do {
        // The MediaEndpoint vtable object, implements intf org.bluez.MediaEndpoint1
        r = sd_bus_add_object_vtable(sys_bus_, &codec_slots[codec],
            A2DP_ENDPOINTS_PATH[codec][type], BLUEZ_MEDIAENDPOINT1_INTF,
            codec_table[codec], this);

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to register SBC Endpoint vtable object");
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

            r = sd_bus_message_append_basic(msg, 'o',
                A2DP_ENDPOINTS_PATH[codec][type]);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to append MediaEndpoint path");
                break;
            }

            r = append_endpoint_properties(msg, codec, type);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to append endpoint properties\n");
                break;
            }

            if (sd_async_) {
                ADK_LOG_INFO(LOGTAG "RegisterEndpoint async");
                r = sd_bus_call_async(sys_bus_, NULL, msg,
                    generic_method_handler_cb, NULL, 0);
            } else {
                r = sd_bus_call(sys_bus_, msg, 0, &error, NULL);
            }
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG
                    "Failed to issue RegisterEndpoint method call: %s\n",
                    error.message);
                break;
            }
        }
    } while (0);

    if (r < 0) {
        if (codec_slots[codec]) {
            sd_bus_slot_unref(codec_slots[codec]);
            codec_slots[codec] = NULL;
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
        if (codec_slots[codec]) {
            sd_bus_slot_unref(codec_slots[codec]);
            codec_slots[codec] = NULL;
        }
        // Get mpris properties, create register player method call, append path,
        // copy the properties
        int r = sd_bus_message_new_method_call(sys_bus_, &msg, BLUEZ_SERVICE,
            BLUEZ_SERVICE_HCI_PATH, BLUEZ_MEDIA1_INTF,
            "UnregisterEndpoint");

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to create method call message "
                "object for UnregisterEndpoint");
            break;
        }

        r = sd_bus_message_append_basic(msg, 'o',
            A2DP_ENDPOINTS_PATH[codec][type]);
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

int A2dpSplit::sbc_set_configuration(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    A2dpSplit *bt_audio = static_cast<A2dpSplit *>(userdata);

    a2dp_sbc_t config;

    const char *path = NULL;

    int r = parse_set_configuration<a2dp_sbc_t>(m, ret_error, &config, &path);
    if (r) {
        bt_audio->transport_fd_path_ = path;
        ADK_LOG_DEBUG(LOGTAG "%s path: %s", __func__,
            bt_audio->transport_fd_path_.c_str());
        if (config.freq != SBC_SAMPLING_RATE_16000
            && config.freq != SBC_SAMPLING_RATE_32000
            && config.freq != SBC_SAMPLING_RATE_44100
            && config.freq != SBC_SAMPLING_RATE_48000) {
            ADK_LOG_ERROR(LOGTAG "Invalid sampling frequency in configuration");
            r = -1;
        }

        if (config.ch_mode != SBC_CHAN_MODE_MONO
            && config.ch_mode != SBC_CHAN_MODE_DUAL_CHANNEL
            && config.ch_mode != SBC_CHAN_MODE_STEREO
            && config.ch_mode != SBC_CHAN_MODE_JOINT_STEREO) {
            ADK_LOG_ERROR(LOGTAG "Invalid channel mode in configuration");
            r = -1;
        }

        if (config.alloc_method != SBC_ALLOCATION_METHOD_SNR
            && config.alloc_method != SBC_ALLOCATION_METHOD_LOUDNESS) {
            ADK_LOG_ERROR(LOGTAG "Invalid allocation method in configuration");
            r = -1;
        }

        if (config.subbands != SBC_SUBBANDS_COUNT_4
            && config.subbands != SBC_SUBBANDS_COUNT_8) {
            ADK_LOG_ERROR(LOGTAG "Invalid SBC subbands in configuration");
            r = -1;
        }

        if (config.blk_len != SBC_BLK_LENGTH_4
            && config.blk_len != SBC_BLK_LENGTH_8
            && config.blk_len != SBC_BLK_LENGTH_12
            && config.blk_len != SBC_BLK_LENGTH_16) {
            ADK_LOG_ERROR(LOGTAG "Invalid block length in configuration");
            r = -1;
        }

        ADK_LOG_DEBUG(LOGTAG "ch mod: %" PRIu8 " freq: %" PRIu8
                             " alloc_meth: %" PRIu8 " subbands: %" PRIu8
                             " blk_len: %" PRIu8 " min_btpool: %" PRIu8
                             " max_btpool: %" PRIu8 "\n",
            config.ch_mode, config.freq, config.alloc_method,
            config.subbands, config.blk_len, config.min_bitpool,
            config.max_bitpool);

        bt_audio->pa_device_rate_ = sbc_get_rate(config.freq);
    }
    if (r < 0) {
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_INVALID_ARGS,
            "org.bluez.Error.InvalidArguments");
    } else {
        return sd_bus_reply_method_return(m, NULL);
    }
}

int A2dpSplit::sbc_select_configuration(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    int r = 0;
    return sd_bus_error_setf(ret_error, SD_BUS_ERROR_INVALID_ARGS,
        "org.bluez.Error.InvalidArguments");
}

int A2dpSplit::sbc_clear_configuration(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    int r = 0;
    return sd_bus_reply_method_return(m, NULL);
}

int A2dpSplit::sbc_release(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    int r = 0;
    return sd_bus_reply_method_return(m, NULL);
}

int A2dpSplit::mp3_set_configuration(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    A2dpSplit *bt_audio = static_cast<A2dpSplit *>(userdata);

    a2dp_mpeg_t c;

    int r = parse_set_configuration<a2dp_mpeg_t>(m, ret_error, &c);
    if (r) {
        if (c.layer != MPEG_LAYER1 && c.layer != MPEG_LAYER2
            && c.layer != MPEG_LAYER3) {
            ADK_LOG_ERROR(LOGTAG "Invalid allocation method in configuration");
            r = -1;
        }

        if (c.freq != MPEG_SAMPLING_RATE_16000
            && c.freq != MPEG_SAMPLING_RATE_22050
            && c.freq != MPEG_SAMPLING_RATE_24000
            && c.freq != MPEG_SAMPLING_RATE_32000
            && c.freq != MPEG_SAMPLING_RATE_44100
            && c.freq != MPEG_SAMPLING_RATE_48000) {
            ADK_LOG_ERROR(LOGTAG "Invalid sampling frequency in configuration");
            r = -1;
        }

        if (c.ch_mode != MPEG_CHAN_MODE_MONO
            && c.ch_mode != MPEG_CHAN_MODE_DUAL_CHANNEL
            && c.ch_mode != MPEG_CHAN_MODE_STEREO
            && c.ch_mode != MPEG_CHAN_MODE_STEREO) {
            ADK_LOG_ERROR(LOGTAG "Invalid channel mode in configuration");
            r = -1;
        }

        ADK_LOG_DEBUG(LOGTAG "mp3 config received cha_mode: %" PRIu8
                             " crc: %" PRIu8 " layer: %" PRIu8 " freq: %" PRIu8
                             " mpf: %" PRIu8 " rfa: %" PRIu8 " bitrate: %" PRIu16,
            c.ch_mode, c.crc, c.layer, c.freq, c.mpf, c.rfa, c.bitrate);
    }
    if (-1 == r) {
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_INVALID_ARGS,
            "org.bluez.Error.InvalidArguments");
    }
    return sd_bus_reply_method_return(m, NULL);
}

int A2dpSplit::mp3_select_configuration(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    return sd_bus_error_setf(ret_error, SD_BUS_ERROR_INVALID_ARGS,
        "org.bluez.Error.InvalidArguments");
}

int A2dpSplit::mp3_clear_configuration(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    return sd_bus_reply_method_return(m, NULL);
}

int A2dpSplit::mp3_release(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    return sd_bus_reply_method_return(m, NULL);
}

int A2dpSplit::aac_set_configuration(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    A2dpSplit *bt_audio = static_cast<A2dpSplit *>(userdata);
    a2dp_aac_t c;

    int r = parse_set_configuration<a2dp_aac_t>(m, ret_error, &c);
    if (r) {
        if (c.object_type != AAC_OBJ_TYPE_MPEG_2_AAC_LC
            && c.object_type != AAC_OBJ_TYPE_MPEG_4_AAC_LC
            && c.object_type != AAC_OBJ_TYPE_MPEG_4_AAC_LTP
            && c.object_type != AAC_OBJ_TYPE_MPEG_4_AAC_SCA) {
            ADK_LOG_ERROR(LOGTAG "Invalid allocation method in configuration");
            r = -1;
        }

        if (c.samp_freq != AAC_SAMP_FREQ_8000
            && c.samp_freq != AAC_SAMP_FREQ_11025
            && c.samp_freq != AAC_SAMP_FREQ_12000
            && c.samp_freq != AAC_SAMP_FREQ_16000
            && c.samp_freq != AAC_SAMP_FREQ_22050
            && c.samp_freq != AAC_SAMP_FREQ_24000
            && c.samp_freq != AAC_SAMP_FREQ_32000
            && c.samp_freq != AAC_SAMP_FREQ_44100
            && c.samp_freq != AAC_SAMP_FREQ_48000
            && c.samp_freq != AAC_SAMP_FREQ_64000
            && c.samp_freq != AAC_SAMP_FREQ_88200
            && c.samp_freq != AAC_SAMP_FREQ_96000) {
            ADK_LOG_ERROR(LOGTAG "Invalid sampling frequency in configuration");
            r = -1;
        }

        if (c.channels != AAC_CHANNELS_1 && c.channels != AAC_CHANNELS_2) {
            ADK_LOG_ERROR(LOGTAG "Invalid channel mode in configuration");
            r = -1;
        }

        ADK_LOG_DEBUG(LOGTAG "aac config received: object_type: %" PRIu8
                             " rfa: %" PRIu16 " channels: %" PRIu16 " freq: %" PRIu16
                             " bit_rate: %" PRIu32,
            c.object_type, c.rfa, c.channels,
            c.samp_freq, c.bit_rate);
    }
    if (-1 == r) {
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_INVALID_ARGS,
            "org.bluez.Error.InvalidArguments");
    }
    return sd_bus_reply_method_return(m, NULL);
}

int A2dpSplit::aac_select_configuration(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    return sd_bus_error_setf(ret_error, SD_BUS_ERROR_INVALID_ARGS,
        "org.bluez.Error.InvalidArguments");
}

int A2dpSplit::aac_clear_configuration(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    return sd_bus_reply_method_return(m, NULL);
}

int A2dpSplit::aac_release(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    return sd_bus_reply_method_return(m, NULL);
}

int A2dpSplit::aptx_ad_set_configuration(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    A2dpSplit *bt_audio = static_cast<A2dpSplit *>(userdata);
    a2dp_aptx_t c;

    int r = parse_set_configuration<a2dp_aptx_t>(m, ret_error, &c);
    if (r) {
        if (c.vendor_id != APTX_VENDOR_ID
            || c.codec_id != APTX_CODEC_ID_BLUETOOTH) {
            ADK_LOG_ERROR(LOGTAG "Invalid Vendor ID or codec ID for the Endpoint");
            r = -1;
        }

        if (c.samp_freq != APTX_SAMPLERATE_44100
            && c.samp_freq != APTX_SAMPLERATE_48000) {
            ADK_LOG_ERROR(LOGTAG "Invalid sampling frequency in configuration");
            r = -1;
        }

        if (c.channel_mode != APTX_CHANNELS_MONO
            && c.channel_mode != APTX_CHANNELS_STEREO) {
            ADK_LOG_ERROR(LOGTAG "Invalid channel mode in configuration");
            r = -1;
        }
    }

    if (-1 == r) {
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_INVALID_ARGS,
            "org.bluez.Error.InvalidArguments");
    }
    return sd_bus_reply_method_return(m, NULL);
}

int A2dpSplit::aptx_ad_select_configuration(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    return sd_bus_error_setf(ret_error, SD_BUS_ERROR_INVALID_ARGS,
        "org.bluez.Error.InvalidArguments");
}

int A2dpSplit::aptx_ad_clear_configuration(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    return sd_bus_reply_method_return(m, NULL);
}

int A2dpSplit::aptx_ad_release(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    return sd_bus_reply_method_return(m, NULL);
}
