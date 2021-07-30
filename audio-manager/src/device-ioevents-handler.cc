/*
 * Copyright (c) 2018-2021, The Linux Foundation. All rights reserved.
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

#include "adk/log.h"
#include "device-controller.h"
#include "sd-bus-utility.h"

#include <errno.h>

#include <condition_variable>
#include <regex>
#include <tuple>

#define LOGTAG "DEVICE_IO_EVENT_HANDLER "

using namespace std::placeholders;

#define ZONES_DBUS_IF_NAME AUDIOMANAGER_DBUS_IF_NAME ".zones"
#define ZONE_CONFIG_DBUS_IF_NAME AUDIOMANAGER_DBUS_IF_NAME ".zone_configuration"
#define PROFILE_CONFIG_DBUS_IF_NAME AUDIOMANAGER_DBUS_IF_NAME ".profile_configuration"
#define ZONES_DBUS_OBJ_PATH AUDIOMANAGER_DBUS_OBJ_PATH "/zones"
#define DBUS_OBJ_PATH AUDIOMANAGER_DBUS_OBJ_PATH "/device_controller"
#define DBUS_IF_NAME AUDIOMANAGER_DBUS_IF_NAME ".device_controller"
#define DBUS_PROP_CURRENT_SOURCE "CurrentSource"
#define DBUS_PROP_CURRENT_SINK "CurrentSinks"
#define DBUS_PROP_AVAILABLE_SOURCE "AvailableSources"
#define DBUS_PROP_AVAILABLE_SINK "AvailableSinks"
#define DBUS_PROP_LATENCY_LEVEL "LatencyLevel"
#define DBUS_SIG_PA_SOURCE_DEVICE_ADDED "PASourceDeviceAdded"
#define DBUS_SIG_PA_SOURCE_DEVICE_UPDATED "PASourceDeviceUpdated"
#define DBUS_SIG_PA_SOURCE_DEVICE_REMOVED "PASourceDeviceRemoved"
#define DBUS_SIG_PA_SINK_DEVICE_ADDED "PASinkDeviceAdded"
#define DBUS_SIG_SET_SOURCE_EVENT "SetSourceEvent"
#define DBUS_METHOD_PA_SOURCES_LIST "GetPASourcesList"
#define DBUS_METHOD_PA_SOURCE_DEVICE_INFO "GetPASourceDeviceInfo"
#define DBUS_METHOD_SET_SINK_DELAY "SetSinkDelay"
#define DBUS_METHOD_SET_SOURCE "SetSource"
#define DBUS_PROP_PA_DELAY "PADelay"
#define DBUS_PROP_USER_LATENCY "UserLatency"
#define DBUS_METHOD_SET_SINK_MUTE "SetSinkMute"
#define DBUS_METHOD_SET_SINK_PORT "SetSinkPort"
#define DBUS_METHOD_SINK_INFO "GetSinkInfo"
#define DBUS_SIGNAL_SINK_INFO "SinkInfoUpdated"
#define DBUS_METHOD_SET_PA_SOURCE_CSI_MASK "SetChBitMask"
#define DBUS_METHOD_SET_PA_SINK_CSI "SetChStatusInfo"
#define DBUS_SIG_PA_SOURCE_CSI "ChannelStatusUpdate"
#define DBUS_PROP_E2E_LATENCY "CurrentE2ELatency"
#define DBUS_METHOD_SET_PARTICIPATION "SetRoleParticipation"
#define DBUS_METHOD_GET_PARTICIPATION "GetRoleParticipation"
#define DBUS_METHOD_SET_SINK_NETWORK_LATENCY "SetSinkNetworkLatency"
#define DBUS_METHOD_GET_SINK_NETWORK_LATENCY "GetSinkNetworkLatency"
#define DBUS_METHOD_GET_ROLE_MIN_LATENCY "GetRoleMinimumLatency"
#define DBUS_PROP_SINKS_ROLE_MAPPING "SinksRoleMapping"
#define DBUS_PROP_DRIFT_VALUE "CurrentDriftValue"

#define LIVESOURCE_SERVICE_DBUS_SERVICE_NAME "com.qualcomm.qti.adk.livesourceservice"
#define LIVESOURCE_SERVICE_DBUS_OBJ_PATH "/com/qualcomm/qti/adk/livesourceservice"
#define LIVESOURCE_SERVICE_DBUS_IF_NAME "com.qualcomm.qti.adk.livesourceservice"
#define LIVESOURCE_PROP_AVAILABLE_SOURCES "AvailableSources"
#define LIVESOURCE_PROP_GET_CURRENT_SOURCE "GetCurrentSource"

#define DBUS_METHOD_SET_SINK_VOLUME "SetSinkVolume"
#define DBUS_METHOD_SET_SINK_INPUT_MUTE "SetSinkInputMute"
#define DBUS_METHOD_UPDATE_SPLIT_MODE "UpdateSplitMode"
#define DBUS_METHOD_UPDATE_AUTO_BT_SWITCH "UpdateAutoBtSwitch"
#define DBUS_METHOD_SET_CARD_PROFILE_BY_INDEX "SetCardProfileByIndex"
#define DBUS_METHOD_BT_SRC_SINK_INPUT_MUTE "BTSourceSinkInputMute"

static int32_t get_pa_source_state(pa_source_state_t state) {
    int32_t ret;
    switch (state) {
        case PA_SOURCE_RUNNING:
            ret = 0;
            break;
        case PA_SOURCE_IDLE:
            ret = 1;
            break;
        case PA_SOURCE_SUSPENDED:
            ret = 2;
            break;
        case PA_SOURCE_INVALID_STATE:
        default:
            ret = -1;
            break;
    }
    return ret;
}

const char *const LIVESOURCE_INTERFACE_ADDED_MATCH =
     "type='signal',"
     "sender='com.qualcomm.qti.adk.livesourceservice',"
     "interface='org.freedesktop.DBus.ObjectManager',"
     "member='InterfacesAdded'";

template <char... Args>
struct dbus_type_to_str {
    static constexpr const char value[] = {Args..., '\0'};
};

template <char... Args>
constexpr const char dbus_type_to_str<Args...>::value[];

std::string sdbusGetObjPath(sd_bus_message *msg) {
    const char *s;
    if (sd_bus_message_read(msg, dbus_type_to_str<SD_BUS_TYPE_OBJECT_PATH>::value, &s) < 0) {
        return {};
    }
    return std::string{s};
}

std::string sdbusGetString(sd_bus_message *msg) {
    char *s;
    if (sd_bus_message_read_basic(msg, SD_BUS_TYPE_STRING, &s) < 0) {
        return {};
    }
    return std::string{s};
}

std::vector<std::string> sdbusGetVectorOfStringsFromArray(sd_bus_message *msg) {
    int r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_ARRAY,
        dbus_type_to_str<SD_BUS_TYPE_STRING>::value);
    if (r < 0) {
        return {};
    }

    std::vector<std::string> list;
    for (;;) {
        const char *s;
        r = sd_bus_message_read(msg, dbus_type_to_str<SD_BUS_TYPE_STRING>::value, &s);
        if (r < 0) {
            break;
        }
        if (r == 0) {
            break;
        }
        list.emplace_back(std::move(std::string(s)));
    }
    sd_bus_message_exit_container(msg);  // Array
    return list;
}

std::vector<std::string> sdbusGetVectorOfStringsFromVariant(sd_bus_message *msg) {
    int r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_VARIANT,
        dbus_type_to_str<SD_BUS_TYPE_ARRAY, SD_BUS_TYPE_STRING>::value);
    if (r < 0) {
        return {};
    }

    r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_ARRAY,
        dbus_type_to_str<SD_BUS_TYPE_STRING>::value);
    if (r < 0) {
        sd_bus_message_exit_container(msg);  // Variant
        return {};
    }

    std::vector<std::string> list;
    for (;;) {
        const char *s;
        r = sd_bus_message_read(msg, dbus_type_to_str<SD_BUS_TYPE_STRING>::value, &s);
        if (r < 0) {
            break;
        }
        if (r == 0) {
            break;
        }
        list.emplace_back(std::move(std::string(s)));
    }
    sd_bus_message_exit_container(msg);  // Array
    sd_bus_message_exit_container(msg);  // Variant
    return list;
}

static int append_pa_src_dev_info(std::shared_ptr<PASourceDeviceInfo> pa_si, sd_bus_message *m) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    int r;
    r = sd_bus_message_append(m, "s", pa_si->name_.c_str());
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to append msg: %s", __func__, strerror(-r));
        return r;
    }
    r = sd_bus_message_open_container(m, SD_BUS_TYPE_ARRAY, "{sv}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to open container: %s", __func__, strerror(-r));
        return r;
    }
    r = append_property<uint32_t>(m, "Id", "u", pa_si->id_);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to append Id to msg: %s", __func__, strerror(-r));
        return r;
    }
    r = sd_bus_message_open_container(m, SD_BUS_TYPE_DICT_ENTRY, "sv");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to open container: %s", __func__, strerror(-r));
        return r;
    }
    r = sd_bus_message_append(m, "s", "SampleSpec");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to append msg: %s", __func__, strerror(-r));
        return r;
    }
    r = sd_bus_message_open_container(m, SD_BUS_TYPE_VARIANT, "a{sv}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to open container: %s", __func__, strerror(-r));
        return r;
    }
    r = sd_bus_message_open_container(m, SD_BUS_TYPE_ARRAY, "{sv}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to open container: %s", __func__, strerror(-r));
        return r;
    }

    r = append_property<const char *>(m, "Format", "s", pa_si->sample_spec_.format_.c_str());
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to append Format to msg: %s", __func__, strerror(-r));
        return r;
    }
    r = append_property<uint32_t>(m, "Rate", "u", pa_si->sample_spec_.rate_);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to append Rate to msg: %s", __func__, strerror(-r));
        return r;
    }
    r = append_property<uint8_t>(m, "Channels", "y", pa_si->sample_spec_.channels_);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to append Channels to msg: %s", __func__, strerror(-r));
        return r;
    }
    r = sd_bus_message_close_container(m);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to close container: %s", __func__, strerror(-r));
        return r;
    }
    r = sd_bus_message_close_container(m);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to close container: %s", __func__, strerror(-r));
        return r;
    }
    r = sd_bus_message_close_container(m);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to close container: %s", __func__, strerror(-r));
        return r;
    }

    r = sd_bus_message_open_container(m, SD_BUS_TYPE_DICT_ENTRY, "sv");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to open container: %s", __func__, strerror(-r));
        return r;
    }

    r = sd_bus_message_append(m, "s", "SupportedEncoding");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to append msg: %s", __func__, strerror(-r));
        return r;
    }
    r = sd_bus_message_open_container(m, SD_BUS_TYPE_VARIANT, "a{sv}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to open container: %s", __func__, strerror(-r));
        return r;
    }
    r = sd_bus_message_open_container(m, SD_BUS_TYPE_ARRAY, "{sv}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to open container: %s", __func__, strerror(-r));
        return r;
    }

    for(auto info : pa_si->format_info_) {
        r = append_property<const char *>(m, info.encoding_format_.c_str(), "s",
                info.format_proplist_.c_str());
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to append Encoding Formats and Format "
                "Proplist to msg: %s",__func__, strerror(-r));
            return r;
        }
    }

    r = sd_bus_message_close_container(m);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to close container: %s", __func__, strerror(-r));
        return r;
    }
    r = sd_bus_message_close_container(m);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to close container: %s", __func__, strerror(-r));
        return r;
    }
    r = sd_bus_message_close_container(m);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to close container: %s", __func__, strerror(-r));
        return r;
    }

    r = append_property<uint8_t>(m, "Channels", "y", pa_si->channels_);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to append Channels to msg: %s", __func__, strerror(-r));
        return r;
    }
    r = append_array_property<std::string>(m, "ChannelMap", "as", pa_si->channel_map_);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to append ChannelMap to msg: %s", __func__, strerror(-r));
        return r;
    }
    r = append_property<uint64_t>(m, "BufferSize", "t", pa_si->buffer_size_);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to append BufferSize to msg: %s", __func__, strerror(-r));
        return r;
    }
    int32_t state = get_pa_source_state(pa_si->state_);
    r = append_property<int16_t>(m, "State", "n", state);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to append State to msg: %s", __func__, strerror(-r));
        return r;
    }
    r = append_property<uint32_t>(m, "Card", "u", pa_si->card_);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to append Card to msg: %s", __func__, strerror(-r));
        return r;
    }
    r = append_property<uint32_t>(m, "OwnerModule", "u", pa_si->owner_module_);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to append owner module to msg: %s", __func__, strerror(-r));
        return r;
    }
    r = sd_bus_message_close_container(m);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to close container: %s", __func__, strerror(-r));
        return r;
    }
    return r;
}

static int property_get_enable_zone_config(sd_bus *bus, const char *path, const char *interface,
    const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    Zones *zInfo = static_cast<Zones *>(userdata);
    return sd_bus_message_append(reply, "b", zInfo->isZoneCfgEnabled);
}

static int property_get_zone_count(sd_bus *bus, const char *path, const char *interface,
    const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    Zones *zInfo = static_cast<Zones *>(userdata);
    return sd_bus_message_append(reply, "q", zInfo->zoneCount);
}

static int property_get_available_zones(sd_bus *bus, const char *path, const char *interface,
    const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    Zones *zInfo = static_cast<Zones *>(userdata);
    uint16_t zone_count = zInfo->zoneCount;
    ADK_LOG_INFO(LOGTAG "ZoneCount: %" PRIu16 " ", zone_count);

    int r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "(a{sv})");
    if (r < 0)
        return r;
    for (uint16_t i = 1; i <= zone_count; i++) {
        ZoneConfig *zConfig = zInfo->zoneList[i];

        if (zConfig) {
            r = sd_bus_message_open_container(reply, SD_BUS_TYPE_STRUCT, "a{sv}");
            if (r < 0)
                return r;
            r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "{sv}");
            if (r < 0)
                return r;
            append_property<uint16_t>(reply, "Id", "q", zConfig->zoneId);
            append_property<const char *>(reply, "ZoneName", "s", zConfig->userName.c_str());

            r = sd_bus_message_close_container(reply);
            if (r < 0)
                return r;
            r = sd_bus_message_close_container(reply);
            if (r < 0)
                return r;
        } else {
            ADK_LOG_ERROR("Invalid ZoneConfig pointer\n");
        }
    }

    return sd_bus_message_close_container(reply);
}

static int set_selected_profile(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    ZoneConfig *zConfig = static_cast<ZoneConfig *>(userdata);
    uint16_t profile_id;
    int r = sd_bus_message_read(m, "q", &profile_id);
    if (r < 0)
        return r;

    uint16_t zone_id = zConfig->zoneId;
    ADK_LOG_INFO(LOGTAG "ZoneId %d ProfileId %d", zone_id, profile_id);

    if ((profile_id > 0) && (profile_id <= zConfig->profileCount) && (profile_id != zConfig->activeProfileId)) {
        zConfig->activeProfileId = profile_id;
        zConfig->parent->io_evnt->UpdateProfileConfig(zone_id);
    } else {
        ADK_LOG_INFO(LOGTAG "No profile available for given id or same profile selected\n");
    }
    return sd_bus_reply_method_return(m, NULL);
}

static int enable_intra_i2s(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    ZoneConfig *zConfig = static_cast<ZoneConfig *>(userdata);
    int val;
    int r = sd_bus_message_read(m, "b", &val);
    if (r < 0)
        return r;

    bool status = static_cast<bool>(val);
    uint16_t zone_id = zConfig->zoneId;
    ADK_LOG_INFO(LOGTAG "ZoneId %d Status %d", zone_id, status);

    if ((zConfig->isIntraI2S != status) && (zConfig->intraI2SChannelCount)) {
        zConfig->isIntraI2S = status;
        zConfig->parent->io_evnt->EnableIntraI2S(zone_id);
    } else {
        ADK_LOG_INFO(LOGTAG "Already in that state or IntraI2S not configured\n");
    }

    return sd_bus_reply_method_return(m, NULL);
}

static int property_get_profile_count(sd_bus *bus, const char *path, const char *interface,
    const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    ZoneConfig *zConfig = static_cast<ZoneConfig *>(userdata);
    return sd_bus_message_append(reply, "q", zConfig->profileCount);
}

static int property_get_active_profile_id(sd_bus *bus, const char *path, const char *interface,
    const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    ZoneConfig *zConfig = static_cast<ZoneConfig *>(userdata);
    return sd_bus_message_append(reply, "q", zConfig->activeProfileId);
}

static int property_get_available_profiles(sd_bus *bus, const char *path, const char *interface,
    const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    ZoneConfig *zConfig = static_cast<ZoneConfig *>(userdata);
    uint16_t profile_count = zConfig->profileCount;
    ADK_LOG_INFO(LOGTAG "ProfileCount: %" PRIu16 " ", profile_count);

    int r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "(a{sv})");
    if (r < 0)
        return r;
    for (uint16_t i = 1; i <= profile_count; i++) {
        ProfileConfig *pConfig = zConfig->profiles[i];

        if (pConfig) {
            r = sd_bus_message_open_container(reply, SD_BUS_TYPE_STRUCT, "a{sv}");
            if (r < 0)
                return r;
            r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "{sv}");
            if (r < 0)
                return r;
            append_property<uint16_t>(reply, "Id", "q", i);
            append_property<const char *>(reply, "ProfileName", "s", pConfig->userName.c_str());
            append_property<uint16_t>(reply, "ChannelCount", "q", pConfig->userConfigs[0]->count);
            append_array_property<std::string>(reply, "ChannelList", "as", pConfig->userConfigs[0]->channelList);

            r = sd_bus_message_close_container(reply);
            if (r < 0)
                return r;
            r = sd_bus_message_close_container(reply);
            if (r < 0)
                return r;
        } else {
            ADK_LOG_ERROR("Invalid ProfileConfig pointer\n");
        }
    }

    return sd_bus_message_close_container(reply);
}

static int property_get_intra_i2s_status(sd_bus *bus, const char *path, const char *interface,
    const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    ZoneConfig *zConfig = static_cast<ZoneConfig *>(userdata);
    return sd_bus_message_append(reply, "b", zConfig->isIntraI2S);
}

static int set_selected_user_config(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    ProfileConfig *pConfig = static_cast<ProfileConfig *>(userdata);
    uint16_t user_config_id;
    int r = sd_bus_message_read(m, "q", &user_config_id);
    if (r < 0)
        return r;

    uint16_t zone_id = pConfig->parent->zoneId;
    ADK_LOG_INFO(LOGTAG "ZoneId %d UserConfigId %d", zone_id, user_config_id);

    if ((user_config_id <= pConfig->userConfigCount) && (user_config_id != pConfig->activeUserConfigId)) {
        pConfig->activeUserConfigId = user_config_id;
        pConfig->parent->parent->io_evnt->UpdateUserConfig(zone_id);

    } else {
        ADK_LOG_INFO(LOGTAG "No user config available for given id or same user configuration selected\n");
    }
    return sd_bus_reply_method_return(m, NULL);
}

static int property_get_config_count(sd_bus *bus, const char *path, const char *interface,
    const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    ProfileConfig *pConfig = static_cast<ProfileConfig *>(userdata);
    return sd_bus_message_append(reply, "q", pConfig->userConfigCount);
}

static int property_get_active_config_id(sd_bus *bus, const char *path, const char *interface,
    const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    ProfileConfig *pConfig = static_cast<ProfileConfig *>(userdata);
    return sd_bus_message_append(reply, "q", pConfig->activeUserConfigId);
}

static int property_get_available_configs(sd_bus *bus, const char *path, const char *interface,
    const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    ProfileConfig *pConfig = static_cast<ProfileConfig *>(userdata);
    uint16_t user_config_count = pConfig->userConfigCount;
    ADK_LOG_INFO(LOGTAG "UserConfigCount: %" PRIu16 " ", user_config_count);

    int r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "(a{sv})");
    if (r < 0)
        return r;
    for (uint16_t i = 0; i <= user_config_count; i++) {
        r = sd_bus_message_open_container(reply, SD_BUS_TYPE_STRUCT, "a{sv}");
        if (r < 0)
            return r;
        r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "{sv}");
        if (r < 0)
            return r;
        append_property<uint16_t>(reply, "Id", "q", i);
        append_property<const char *>(reply, "ConfigName", "s", pConfig->userConfigs[i]->name.c_str());
        append_property<uint16_t>(reply, "ChannelCount", "q", pConfig->userConfigs[i]->count);
        append_array_property<std::string>(reply, "ChannelList", "as", pConfig->userConfigs[i]->channelList);

        r = sd_bus_message_close_container(reply);
        if (r < 0)
            return r;
        r = sd_bus_message_close_container(reply);
        if (r < 0)
            return r;
    }

    return sd_bus_message_close_container(reply);
}

// The vtable implements Zones interface
static const sd_bus_vtable zones_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_PROPERTY("Enabled", "b", property_get_enable_zone_config, 0, SD_BUS_VTABLE_PROPERTY_EMITS_INVALIDATION),
    SD_BUS_PROPERTY("ZoneCount", "q", property_get_zone_count, 0, SD_BUS_VTABLE_PROPERTY_EMITS_INVALIDATION),
    SD_BUS_PROPERTY("Zones", "a(a{sv})", property_get_available_zones, 0, SD_BUS_VTABLE_PROPERTY_EMITS_INVALIDATION),
    SD_BUS_VTABLE_END};

// The vtable implements Zone Configuration interface
static const sd_bus_vtable zone_config_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("SetProfile", "q", NULL, set_selected_profile, 0),
    SD_BUS_METHOD("EnableIntraI2S", "b", NULL, enable_intra_i2s, 0),
    SD_BUS_PROPERTY("ProfileCount", "q", property_get_profile_count, 0, SD_BUS_VTABLE_PROPERTY_EMITS_INVALIDATION),
    SD_BUS_PROPERTY("ActiveProfileId", "q", property_get_active_profile_id, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Profiles", "a(a{sv})", property_get_available_profiles, 0, SD_BUS_VTABLE_PROPERTY_EMITS_INVALIDATION),
    SD_BUS_PROPERTY("IntraI2SEnabled", "b", property_get_intra_i2s_status, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_VTABLE_END};

// The vtable implements Hardware/Profile Configuration interface
static const sd_bus_vtable profile_config_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("SetConfig", "q", NULL, set_selected_user_config, 0),
    SD_BUS_PROPERTY("UserConfigCount", "q", property_get_config_count, 0, SD_BUS_VTABLE_PROPERTY_EMITS_INVALIDATION),
    SD_BUS_PROPERTY("ActiveConfigId", "q", property_get_active_config_id, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("UserConfigs", "a(a{sv})", property_get_available_configs, 0, SD_BUS_VTABLE_PROPERTY_EMITS_INVALIDATION),
    SD_BUS_VTABLE_END};

IOEventsHandler::IOEventsHandler(
    adk::audiomanager::IAudioManager &audio_manager, DeviceController &device_controller)
    : audio_manager_(audio_manager)
    , device_controller_(device_controller) {
}

int IOEventsHandler::method_set_sink_delay(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    int r;
    const char *snk_name = NULL;
    uint32_t id;
    uint64_t delay;
    r = sd_bus_message_read(m, "sut", &snk_name, &id, &delay);
    if (r < 0)
        return r;
    ADK_LOG_INFO(LOGTAG "%s %s id:%" PRIu32 " delay:%" PRIu64, __func__, snk_name, id, delay);
    io_evt->device_controller_.UpdateSinkDelay(snk_name, delay);
    return sd_bus_reply_method_return(m, NULL);
}

int IOEventsHandler::method_set_source(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    int r;
    const char *src_name = NULL;
    const char *clock_type = NULL;
    uint64_t clock_frequency;
    r = sd_bus_message_read(m, "sst", &src_name, &clock_type, &clock_frequency);
    if (r < 0){
        ADK_LOG_ERROR(LOGTAG "%s Failed to parse response message:%s\n", __func__, strerror(-r));
        return r;
    }
    io_evt->device_controller_.UpdateSource(src_name, clock_type, clock_frequency,true);
    return sd_bus_reply_method_return(m, NULL);
}

int IOEventsHandler::property_get_available_sources(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    int r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "s");
    if (r < 0)
        return r;
    std::list<std::string> &sources = io_evt->device_controller_.GetSupportedSources();
    for (auto it = sources.begin(); it != sources.end(); it++) {
        r = sd_bus_message_append_basic(reply, 's', ((*it).c_str()));
        if (r < 0)
            return r;
    }
    r = sd_bus_message_close_container(reply);
    return r;
}

int IOEventsHandler::property_get_available_sinks(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);

    int r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "s");
    if (r < 0)
        return r;
    std::list<std::string> &sinks = io_evt->device_controller_.GetSupportedSinks();

    for (auto it = sinks.begin(); it != sinks.end(); it++) {
        r = sd_bus_message_append_basic(reply, 's', ((*it).c_str()));
        if (r < 0)
            return r;
    }

    r = sd_bus_message_close_container(reply);
    return r;
}

int IOEventsHandler::property_get_selected_sinks(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);

    int r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "s");
    if (r < 0)
        return r;
    std::list<std::string> &sinks = io_evt->device_controller_.GetSelectedSinks();

    for (auto it = sinks.begin(); it != sinks.end(); it++) {
        r = sd_bus_message_append_basic(reply, 's', ((*it).c_str()));
        if (r < 0)
            return r;
    }

    r = sd_bus_message_close_container(reply);
    return r;
}

int IOEventsHandler::GetSinkInfo(
    sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    char *sink_name;
    int r = sd_bus_message_read(m, "s", &sink_name);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s sd_bus_message_read read failed", __func__);
        return r;
    }
    if (!io_evt->device_controller_.IsSinkSupported(sink_name) || (kBluetooth.compare(sink_name) == 0)) {
        ADK_LOG_ERROR(LOGTAG "%s sink %s not supported", __func__, sink_name);
        return sd_bus_error_set(ret_error, SD_BUS_ERROR_NOT_SUPPORTED, "sink is not supported");
    }

    auto sink_info = io_evt->device_controller_.GetSinkInfoByName(sink_name);

    if (sink_info.name == "NA") {
        ADK_LOG_ERROR(LOGTAG "%s failed to get sink_info error", __func__);
        return sd_bus_error_set(ret_error, SD_BUS_ERROR_NOT_SUPPORTED, "Failed to get sink_info");
    }
    // TO-DO: form this dynamically so that scalable for any new ones
    if (sink_info.port != "NA") {
        return sd_bus_reply_method_return(m, "sa{sv}", sink_name,
        3, kEnable.c_str(), "b", sink_info.enabled,
        kMute1.c_str(), "b", sink_info.muted,
        kPort.c_str(), "s", (sink_info.port).c_str());
    }
    return sd_bus_reply_method_return(m, "sa{sv}", sink_name,
        2, kEnable.c_str(), "b", sink_info.enabled,
        kMute1.c_str(), "b", sink_info.muted);
}

int IOEventsHandler::SetSinkVolume(
    sd_bus_message *reply, void *userdata, sd_bus_error *ret_error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    ADK_LOG_INFO(LOGTAG "%s", __func__);

    int r = sd_bus_message_enter_container(reply, SD_BUS_TYPE_ARRAY, "{sd}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s sd_bus_message_read read failed", __func__);
        return r;
    }

    std::vector<std::pair<std::string, double>> vsink;
    for (;;) {
        const char *sink_name;
        double sink_volume;
        r = sd_bus_message_enter_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sd");
        if (r <= 0)
            break;
        r = sd_bus_message_read(reply, "s", &sink_name);
        if (r < 0)
            break;
        r = sd_bus_message_read(reply, "d", &sink_volume);
        if (r < 0)
            break;
        vsink.push_back(std::make_pair(std::string(sink_name), sink_volume));
        r = sd_bus_message_exit_container(reply);
    }
    if (r < 0) {
        ADK_LOG_DEBUG(LOGTAG "%s error %d", __func__, r);
    }

    std::string  error_msg = "";
    for (int j = 0; j < vsink.size(); j++) {
        // bluetooth is only supported through "SetSinkVolume" as of now
        if (vsink[j].first == kBluetooth) {
            //volume value received should be between 0 and 1.
            //if it is less than 0, send 0. if it is greater than 1, send 1.
            //this is due to PulseAudio threshold limit for volume values.
            vsink[j].second = std::min(std::max(vsink[j].second, 0.0), 1.0);
            ADK_LOG_INFO("volume received %lf", vsink[j].second);
            io_evt->device_controller_.SetBtSinkVolume(vsink[j].second);
        } else {
            ADK_LOG_ERROR(LOGTAG "%s, sink %s is not supported", __func__, (vsink[j].first).c_str());
            error_msg = error_msg + " " + vsink[j].first;
        }
    }
    if (!error_msg.empty()) {
        error_msg = "These given sink are not supported : " + error_msg;
        sd_bus_error_set(ret_error, SD_BUS_ERROR_NOT_SUPPORTED, error_msg.c_str());
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int IOEventsHandler::SetSinkInputMute(
    sd_bus_message *reply, void *userdata, sd_bus_error *ret_error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    ADK_LOG_INFO(LOGTAG "%s", __func__);

    int r = sd_bus_message_enter_container(reply, SD_BUS_TYPE_ARRAY, "{sb}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s sd_bus_message_read read failed", __func__);
        return r;
    }

    std::vector<std::pair<std::string, bool>> vsink;
    for (;;) {
        const char *sink_name;
        int sink_input_muted;
        r = sd_bus_message_enter_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sb");
        if (r <= 0)
            break;
        r = sd_bus_message_read(reply, "s", &sink_name);
        if (r < 0)
            break;
        r = sd_bus_message_read(reply, "b", &sink_input_muted);
        if (r < 0)
            break;
        vsink.push_back(std::make_pair(std::string(sink_name), static_cast<bool>(sink_input_muted)));
        r = sd_bus_message_exit_container(reply);
    }
    if (r < 0)
        ADK_LOG_DEBUG(LOGTAG "%s error %d", __func__, r);
    std::string  error_msg = "";
    for (int j = 0; j < vsink.size(); j++) {
        // bluetooth is only supported through "SetSinkInputMute" as of now
        if (vsink[j].first == kBluetooth) {
            io_evt->device_controller_.HandleBtOutputControlEvent(vsink[j].second);
        } else {
            ADK_LOG_ERROR(LOGTAG "%s sink %s not supported", __func__, (vsink[j].first).c_str());
            error_msg = error_msg + " " + vsink[j].first;
        }
    }
    if (!error_msg.empty()) {
        error_msg = "These given sink are not supported" + error_msg;
        sd_bus_error_set(ret_error, SD_BUS_ERROR_NOT_SUPPORTED, error_msg.c_str());
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int IOEventsHandler::SetSinkMute(
    sd_bus_message *reply, void *userdata, sd_bus_error *ret_error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    ADK_LOG_INFO(LOGTAG "%s", __func__);

    int r = sd_bus_message_enter_container(reply, SD_BUS_TYPE_ARRAY, "{sb}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s sd_bus_message_read read failed", __func__);
        return r;
    }

    std::vector<std::pair<std::string, bool>> vsink;
    for (;;) {
        const char *sink_name;
        int sink_muted;
        r = sd_bus_message_enter_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sb");
        if (r <= 0)
            break;
        r = sd_bus_message_read(reply, "s", &sink_name);
        if (r < 0)
            break;
        r = sd_bus_message_read(reply, "b", &sink_muted);
        if (r < 0)
            break;
        vsink.push_back(std::make_pair(std::string(sink_name), static_cast<bool>(sink_muted)));
        r = sd_bus_message_exit_container(reply);
    }
    if (r < 0)
        ADK_LOG_DEBUG(LOGTAG "%s error %d", __func__, r);
    std::string  error_msg = "";
    for (int j = 0; j < vsink.size(); j++) {
        if (io_evt->device_controller_.IsSinkSupported(vsink[j].first)) {
            if (vsink[j].first == kBluetooth) {
                io_evt->device_controller_.SetBtSinkMuteStatus(vsink[j].second);
            } else {
                io_evt->device_controller_.SetSinkMute(vsink[j].first, vsink[j].second);
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "%s sink %s not supported", __func__, (vsink[j].first).c_str());
            error_msg = error_msg + " " + vsink[j].first;
        }
    }
    if (!error_msg.empty()) {
        error_msg = "These given sink are not supported" + error_msg;
        sd_bus_error_set(ret_error, SD_BUS_ERROR_NOT_SUPPORTED, error_msg.c_str());
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int IOEventsHandler::SetSinkPort(
    sd_bus_message *reply, void *userdata, sd_bus_error *ret_error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    int r = sd_bus_message_enter_container(reply, SD_BUS_TYPE_ARRAY, "{ss}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s sd_bus_message_read read failed", __func__);
        return r;
    }

    std::vector<std::pair<std::string, std::string>> vsink;
    for (;;) {
        const char *sink_name;
        const char *sink_port;
        r = sd_bus_message_enter_container(reply, SD_BUS_TYPE_DICT_ENTRY, "ss");
        if (r <= 0)
            break;
        r = sd_bus_message_read(reply, "s", &sink_name);
        if (r < 0)
            break;
        r = sd_bus_message_read(reply, "s", &sink_port);
        if (r < 0)
            break;
        vsink.push_back(std::make_pair(std::string(sink_name), std::string(sink_port)));
        r = sd_bus_message_exit_container(reply);
    }
    if (r < 0)
        ADK_LOG_DEBUG(LOGTAG "%s error %d", __func__, r);
    std::string  error_msg = "";
    for (int j = 0; j < vsink.size(); j++) {
        if (io_evt->device_controller_.IsSinkSupported(vsink[j].first) && (vsink[j].first != kBluetooth)) {
            io_evt->device_controller_.SetSinkPort(vsink[j].first, vsink[j].second);
        } else {
            ADK_LOG_ERROR(LOGTAG "%s sink %s not supported", __func__, vsink[j].first);
            error_msg = error_msg + " " + vsink[j].first;
        }
    }
    if (!error_msg.empty()) {
        error_msg = "These given sink are not supported" + error_msg;
        sd_bus_error_set(ret_error, SD_BUS_ERROR_NOT_SUPPORTED, error_msg.c_str());
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int IOEventsHandler::property_get_selected_source(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    return sd_bus_message_append(reply, "s", io_evt->device_controller_.GetSelectedSource().c_str());
}

int IOEventsHandler::property_set_selected_source(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);

    const char *value;
    int r = sd_bus_message_read(reply, "s", &value);
    if (r < 0) {
        ADK_LOG_ERROR("SD_BUS message reading failed\n");
        return r;
    }

    io_evt->device_controller_.UpdateSource(value);

    return 1;
}

int IOEventsHandler::property_set_sinks(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    ADK_LOG_INFO(LOGTAG "IOEventsHandler::%s", __func__);
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    //std::list<std::string> snk_names;
    auto sinks = io_evt->device_controller_.GetSinksInfo();
    std::vector<bool> snk(sinks.size(), false);

    int r = sd_bus_message_enter_container(reply, SD_BUS_TYPE_ARRAY, "s");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s sd_bus_message_read read failed", __func__);
        return r;
    }

    unsigned int cnt = 0;
    for (;;) {
        const char *contents = NULL;
        r = sd_bus_message_skip(reply, contents);
        if (r < 0)
            return r;
        if (r == 0)
            break;
        cnt++;
    }
    r = sd_bus_message_rewind(reply, 0);
    std::string  error_msg = "";
    for (int j = 0; j < cnt; j++) {
        const char *sink_set;
        r = sd_bus_message_read(reply, "s", &sink_set);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "message reading failed\n");
            break;
        }
        if (io_evt->device_controller_.IsSinkSupported(sink_set) && (kBluetooth.compare(sink_set) != 0)) {
            snk[io_evt->device_controller_.GetSinkID(sink_set)] = true;
        } else {
            ADK_LOG_ERROR(LOGTAG "%s sink %s not supported", __func__, sink_set);
            error_msg = error_msg + " " + std::string(sink_set);
        }
    }
    for (int i = 0; i < sinks.size(); i++) {
        ADK_LOG_INFO(LOGTAG "%s sinks[%d].name = %s , old value = %s new value = %s",
         __func__, i, (sinks[i].name).c_str(), sinks[i].enabled?"True":"False", snk[i]?"True":"False");
        if (sinks[i].enabled != snk[i]) {
            io_evt->device_controller_.SetSinkEnable(sinks[i].name, snk[i]);
        }
    }
    if (!error_msg.empty()) {
        error_msg = "These given sink are not supported" + error_msg;
        sd_bus_error_set(error, SD_BUS_ERROR_NOT_SUPPORTED, error_msg.c_str());
    }
    io_evt->device_controller_.UpdateLoopbackMode();
    io_evt->SinksUpdated();
    return 1;
}

int IOEventsHandler::property_get_latency_level(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);

    return sd_bus_message_append(reply, "q", static_cast<int>(io_evt->device_controller_.GetLatencyLevel()));
}

int IOEventsHandler::property_set_latency_level(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);

    // Prevent setting of latency level when time-stamping is enabled to prevent change in PA sink topology.
    if (io_evt->audio_manager_.IsTimestampModeEnabled()) {
        ADK_LOG_ERROR("%s Timestamp mode enabled", __func__);
        return -1;
    }

    int level;
    int r = sd_bus_message_read(reply, "q", &level);
    if (r < 0) {
        ADK_LOG_ERROR("%s SD_BUS message reading failed\n", __func__);
        return r;
    }
    io_evt->device_controller_.SetLatencyLevel(static_cast<adk::audiomanager::LatencyLevel>(level));

    return 1;
}

int IOEventsHandler::property_get_pa_delay(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    return sd_bus_message_append(reply, "t", io_evt->device_controller_.GetSinkGraphDelay());
}

int IOEventsHandler::property_get_user_latency(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    return sd_bus_message_append(reply, "t", io_evt->device_controller_.GetUserLatency());
}

int IOEventsHandler::property_set_user_latency(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *m, void *userdata, sd_bus_error *error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    uint64_t user_latency;
    int r = sd_bus_message_read(m, "t", &user_latency);
    if (r < 0)
        return r;
    ADK_LOG_INFO(LOGTAG "%s  user latency:%" PRIu64, __func__, user_latency);
    bool res = io_evt->device_controller_.SetUserLatency(user_latency);
    ADK_LOG_DEBUG(LOGTAG "%s %s",__func__, (res ? "Success" : "Failed"));
    return res ? 1 : -1;
}

int IOEventsHandler::property_get_current_e2e_latency(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *msg, void *userdata, sd_bus_error *error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    return sd_bus_message_append(msg, "t", io_evt->device_controller_.GetCurrentE2ELatency());
}

int IOEventsHandler::property_get_sinks_role_mapping(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    int r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "{s(bas)}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to open container SD_BUS_TYPE_ARRAY 1 : %s", __func__, strerror(-r));
        return r;
    }
    std::list<std::string> r_list = io_evt->device_controller_.GetRoles();
    for (auto role: r_list) {
        r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "s(bas)");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to open container SD_BUS_TYPE_DICT_ENTRY: %s", __func__, strerror(-r));
            return r;
        }
        r = sd_bus_message_append(reply, "s", role.c_str());
            if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to append role name for %s : %s", __func__, role.c_str(),strerror(-r));
            return r;
        }
        r = sd_bus_message_open_container(reply, SD_BUS_TYPE_STRUCT, "bas");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to open container SD_BUS_TYPE_STRUCT : %s", __func__, strerror(-r));
            return r;
        }
        r = sd_bus_message_append(reply, "b", io_evt->device_controller_.GetRoleParticipation(role));
            if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to append role paticipation for %s : %s", __func__, role.c_str(),strerror(-r));
            return r;
        }
        r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "s");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to open container SD_BUS_TYPE_ARRAY: %s", __func__, strerror(-r));
            return r;
        }
        std::set<std::string> s_list = io_evt->device_controller_.GetRoleSinks(role);
        for (auto s: s_list) {
            r = sd_bus_message_append(reply, "s", s.c_str());
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "%s Failed to append sink %s : %s", __func__, s.c_str(),strerror(-r));
                return r;
            }
        }
        r = sd_bus_message_close_container(reply);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to close container : %s", __func__, strerror(-r));
            return r;
        }
        r = sd_bus_message_close_container(reply);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to close container : %s", __func__, strerror(-r));
            return r;
        }
        r = sd_bus_message_close_container(reply);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to close container : %s", __func__, strerror(-r));
            return r;
        }
    }
    r = sd_bus_message_close_container(reply);
    return r;
}

int IOEventsHandler::property_get_current_drift_value(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *msg, void *userdata, sd_bus_error *error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    int ret;
    double drift_value;
    sd_bus_message *m = NULL;
    std::string unique_name = io_evt->device_controller_.GetCurrentActivePlayerUniqueName();
    ADK_LOG_INFO("GetDriftProperty\n");
    if (io_evt->dbus_conn_) {
        ret = sd_bus_call_method(
                io_evt->dbus_conn_, unique_name.c_str(), "/org/mpris/MediaPlayer2",
                "org.freedesktop.DBus.Properties", "Get", error, &m, "ss",
                "org.mpris.MediaPlayer2.Player", "drift");
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to issue method call \n");
            return -1;
        }

        // Parse the response message to get the status
        ret = sd_bus_message_enter_container(m, SD_BUS_TYPE_VARIANT , "d");
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to enter container call \n");
            return -1;
        }
        ret = sd_bus_message_read(m, "d", &drift_value);
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
            return -1;
        }
        ret = sd_bus_message_exit_container(m);
    } else {
        ADK_LOG_ERROR("dbus connection is not available");
        ret = sd_bus_message_append(msg, "d", -1.0);
        return ret;
    }
    ADK_LOG_INFO("drift value = %lf\n",drift_value);
    ret = sd_bus_message_append(msg, "d", drift_value);
    return ret;
}

int IOEventsHandler::method_get_participation_flag(
    sd_bus_message *msg, void *userdata, sd_bus_error *ret_error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    const char *role_name;
    int r = sd_bus_message_read(msg, "s", &role_name);
    if (r <= 0) {
        ADK_LOG_ERROR(LOGTAG "%s sd_bus_message_read read role_name failed", __func__);
        return r;
    }
    return sd_bus_reply_method_return(msg, "b", io_evt->device_controller_.GetRoleParticipation(role_name));
}

int IOEventsHandler::method_set_participation_flag(
    sd_bus_message *msg, void *userdata, sd_bus_error *ret_error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    const char *role_name;
    int participation_flag;
    int r = sd_bus_message_read(msg, "sb", &role_name, &participation_flag);
    if (r <= 0) {
        ADK_LOG_ERROR(LOGTAG "%s sd_bus_message_read read role_name failed", __func__);
        return r;
    }
    bool paticipating = static_cast<bool>(participation_flag);
    bool res = io_evt->device_controller_.SetRoleParticipation(role_name,paticipating);
    ADK_LOG_DEBUG(LOGTAG "%s %s",__func__, (res ? "Success" : "Failed"));
    return res ? sd_bus_reply_method_return(msg, "s", "Success"): sd_bus_reply_method_errorf(msg, SD_BUS_ERROR_FAILED, "Failed to change participation");
}

void IOEventsHandler::EmitSinksRoleMapping() {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    if (dbus_conn_) {
        int r;
        r = sd_bus_emit_properties_changed(dbus_conn_, DBUS_OBJ_PATH, DBUS_IF_NAME, DBUS_PROP_SINKS_ROLE_MAPPING, NULL);
        if (r < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to emit Property Changed signal for SinkRoleMapping on session bus: %s", strerror(-r));
    }
}

void IOEventsHandler::EmitDriftValue() {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    if (dbus_conn_) {
        int r;
        r = sd_bus_emit_properties_changed(dbus_conn_, DBUS_OBJ_PATH, DBUS_IF_NAME, DBUS_PROP_DRIFT_VALUE, NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to emit Property Changed signal for drift value on session bus: %s", strerror(-r));
        }
    }
}

int IOEventsHandler::method_get_network_latency(
    sd_bus_message *msg, void *userdata, sd_bus_error *ret_error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    const char *sink_name;
    int r = sd_bus_message_read(msg, "s", &sink_name);
    if (r <= 0) {
        ADK_LOG_ERROR(LOGTAG "%s sd_bus_message_read read sink_name failed", __func__);
        return r;
    }
    uint64_t latency;
    bool res = io_evt->device_controller_.GetNetworkLatency(sink_name, &latency);
    return res? sd_bus_reply_method_return(msg, "t", latency):sd_bus_reply_method_errorf(msg, SD_BUS_ERROR_INVALID_ARGS, "Not a network sink") ;
}

int IOEventsHandler::method_set_network_latency(
    sd_bus_message *msg, void *userdata, sd_bus_error *ret_error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    const char *sink_name;
    uint64_t latency;
    int r = sd_bus_message_read(msg, "st", &sink_name, &latency);
    if (r <= 0) {
        ADK_LOG_ERROR(LOGTAG "%s sd_bus_message_read read sink_name failed", __func__);
        return r;
    }
    bool res = io_evt->device_controller_.SetNetworkLatency(sink_name, latency);
    ADK_LOG_DEBUG(LOGTAG "%s %s",__func__, (res ? "Success" : "Failed"));
    return res ? sd_bus_reply_method_return(msg, "s", "Success"): sd_bus_reply_method_errorf(msg, SD_BUS_ERROR_FAILED, "Failed to set latency");
}

int IOEventsHandler::method_get_role_min_latency(
    sd_bus_message *msg, void *userdata, sd_bus_error *ret_error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    const char *role_name;
    int r = sd_bus_message_read(msg, "s", &role_name);
    if (r <= 0) {
        ADK_LOG_ERROR(LOGTAG "%s sd_bus_message_read read role_name failed", __func__);
        return r;
    }
    return sd_bus_reply_method_return(msg, "t", io_evt->device_controller_.GetRoleMinLatency(std::string(role_name)));
}

int IOEventsHandler::property_get_active_clock(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    return sd_bus_message_append(reply, "s", io_evt->device_controller_.GetActiveClockType().c_str());
}

int IOEventsHandler::method_pa_src_list(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);

    sd_bus_message *reply = NULL;
    int r;
    r = sd_bus_message_new_method_return(m, &reply);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to create new method return: %s", __func__, strerror(-r));
        return r;
    }

    std::map<std::string, uint32_t> slist = io_evt->device_controller_.GetPASourcesList();

    r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "{su}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to open container: %s", __func__, strerror(-r));
        goto error_label;
    }
    for (auto it = slist.begin(); it != slist.end(); it++) {
        r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "su");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to open container: %s", __func__, strerror(-r));
            goto error_label;
        }

        r = sd_bus_message_append(reply, "s", (it->first).c_str());
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to append msg: %s", __func__, strerror(-r));
            goto error_label;
        }
        r = sd_bus_message_append(reply, "u", it->second);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to append msg: %s", __func__, strerror(-r));
            goto error_label;
        }
        r = sd_bus_message_close_container(reply);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to close container: %s", __func__, strerror(-r));
            goto error_label;
        }
    }
    r = sd_bus_message_close_container(reply);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to close container: %s", __func__, strerror(-r));
        goto error_label;
    }
    r = sd_bus_send(io_evt->dbus_conn_, reply, NULL);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to send msg: %s", __func__, strerror(-r));
    }

error_label:

    if (NULL != reply)
        sd_bus_message_unref(reply);

    return r;
}

int IOEventsHandler::method_pa_src_device_info(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);
    sd_bus_message *reply = NULL;
    const char *dev_name = NULL;
    int r;
    std::shared_ptr<PASourceDeviceInfo> pa_si(new PASourceDeviceInfo());
    pa_si->id_ = PA_INVALID_INDEX;
    pa_si->mainloop_ = io_evt->device_controller_.GetPAMainloop();

    if (!pa_si->mainloop_) {
        ADK_LOG_ERROR(LOGTAG "%s PA Mainloop is NULL", __func__);
        return -1;
    }

    r = sd_bus_message_read(m, "s", &dev_name);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to read msg: %s", __func__, strerror(-r));
        return r;
    }
    ADK_LOG_INFO(LOGTAG "%s Device name: %s", __func__, dev_name);

    io_evt->device_controller_.GetPASourceDeviceInfo(dev_name, pa_si);

    if (PA_INVALID_INDEX == pa_si->id_) {
        ADK_LOG_ERROR(LOGTAG "%s Device not found", __func__);
        return -ENODEV;
    }

    r = sd_bus_message_new_method_return(m, &reply);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to create new method return: %s", __func__, strerror(-r));
        return r;
    }

    r = append_pa_src_dev_info(pa_si, reply);

    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to append src info: %s", __func__, strerror(-r));
        goto error_label;
    }
    r = sd_bus_send(io_evt->dbus_conn_, reply, NULL);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to send msg: %s", __func__, strerror(-r));
    }

error_label:

    if (NULL != reply)
        sd_bus_message_unref(reply);

    return r;
}


void IOEventsHandler::LatencyLevelUpdated(adk::audiomanager::LatencyLevel level) {
    if (dbus_conn_) {
        sd_bus_emit_properties_changed(dbus_conn_, DBUS_OBJ_PATH, DBUS_IF_NAME, DBUS_PROP_LATENCY_LEVEL, NULL);
    }

    //Post latency level updated event with level value
    std::shared_ptr<adk::audiomanager::EventMsg> msg(new adk::audiomanager::EventMsg());
    msg->data.latency_level.level = level;
    audio_manager_.PostEvent(adk::audiomanager::IAudioManager::Event::LatencyLevelChanged, msg);
}

void IOEventsHandler::SourceUpdated() {
    if (dbus_conn_) {
        sd_bus_emit_properties_changed(dbus_conn_, DBUS_OBJ_PATH, DBUS_IF_NAME, DBUS_PROP_CURRENT_SOURCE, NULL);
    }

    if (audio_manager_.Save(kSelectedSource, device_controller_.GetSelectedSource()))
        ADK_LOG_INFO("Updated Current Selected Source Name in database: %s\n",
            device_controller_.GetSelectedSource().c_str());
    else
        ADK_LOG_INFO("Unable to save Current Selected Source Name to database\n");
}

void IOEventsHandler::SupportedSourcesUpdated() {
    if (dbus_conn_) {
        sd_bus_emit_properties_changed(dbus_conn_, DBUS_OBJ_PATH, DBUS_IF_NAME,
                DBUS_PROP_AVAILABLE_SOURCE, NULL);
    }
}

void IOEventsHandler::SinkInfoUpdated(std::string sink_name, std::string value) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    auto sink_info = device_controller_.GetSinkInfoByName(sink_name);
    if (sink_info.name == "NA") {
        ADK_LOG_ERROR(LOGTAG "%s failed to get sink_info error", __func__);
        return;
    }
    if (dbus_conn_) {
        if (value == kEnable) {
            sd_bus_emit_signal(dbus_conn_, DBUS_OBJ_PATH, DBUS_IF_NAME, DBUS_SIGNAL_SINK_INFO,
             "sa{sv}", sink_name.c_str(), 1, value.c_str(), "b", sink_info.enabled);
        } else if (value == kMute1) {
            sd_bus_emit_signal(dbus_conn_, DBUS_OBJ_PATH, DBUS_IF_NAME, DBUS_SIGNAL_SINK_INFO,
             "sa{sv}", sink_name.c_str(), 1, value.c_str(), "b", sink_info.muted);
        } else if (value == kPort) {
            sd_bus_emit_signal(dbus_conn_, DBUS_OBJ_PATH, DBUS_IF_NAME, DBUS_SIGNAL_SINK_INFO,
             "sa{sv}", sink_name.c_str(), 1, value.c_str(), "s", (sink_info.port).c_str());
        }
    }

    return;
}

void IOEventsHandler::SinksUpdated() {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    if (dbus_conn_) {
      int r = sd_bus_emit_properties_changed(dbus_conn_, DBUS_OBJ_PATH,
                                             DBUS_IF_NAME,
                                             DBUS_PROP_CURRENT_SINK, NULL);
      if (r < 0)
        ADK_LOG_ERROR(LOGTAG
                      "Failed to emit Property Changed signal for "
                      "CurrentSinks on session bus: %s",
                      strerror(-r));
    }
}

void IOEventsHandler::HandleSourceSet(const adk::msg::AdkMessage &command) {
    if (command.audio_source_set().has_name()) {
        auto src_name = command.audio_source_set().name();
        std::list<std::string> &src_list = device_controller_.GetSupportedSources();

        for (auto it = src_list.begin(); it != src_list.end(); it++) {
            if (*it == src_name) {
                device_controller_.UpdateSource(src_name);
                return;
            }
        }
    } else {
        ADK_LOG_ERROR("Audio Set Source does not contain name fields");
    }
}

void IOEventsHandler::HandleSourcePrev(const adk::msg::AdkMessage &command) {
    std::string src_name = device_controller_.GetSelectedSource();
    std::list<std::string> &src_list = device_controller_.GetSupportedSources();

    for (auto it = src_list.begin(); it != src_list.end(); it++) {
        if (*it == src_name) {
            if (it == src_list.begin()) {
                it = src_list.end();
            }
            device_controller_.UpdateSource(*(--it));
            ADK_LOG_DEBUG("%s updated source type from %s to %s", __func__,
                    src_name.c_str(), (*it).c_str());
            break;
        }
    }
}

void IOEventsHandler::HandleSourceNext(const adk::msg::AdkMessage &command) {
    std::string src_name = device_controller_.GetSelectedSource();
    std::list<std::string> &src_list = device_controller_.GetSupportedSources();

    for (auto it = src_list.begin(); it != src_list.end(); it++) {
        if (*it == src_name) {
            it++;
            if (it == src_list.end()) {
                it = src_list.begin();
            }
            device_controller_.UpdateSource(*it);
            ADK_LOG_DEBUG("%s updated source type from %s to %s", __func__,
                    src_name.c_str(), (*it).c_str());
            break;
        }
    }
}

void IOEventsHandler::UpdateSupportedSourcesInfo(sd_bus_message *msg) {
    ADK_LOG_DEBUG(LOGTAG "Enter %s", __func__);

    int r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_ARRAY,
                    dbus_type_to_str<SD_BUS_TYPE_DICT_ENTRY_BEGIN,
                    SD_BUS_TYPE_STRING, SD_BUS_TYPE_VARIANT,
                    SD_BUS_TYPE_DICT_ENTRY_END>::value);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%d GetAll parse error : %d - %s\n", __LINE__, -r, strerror(-r));
        return;
    }

    for (;;) {
        r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_DICT_ENTRY,
                    dbus_type_to_str<SD_BUS_TYPE_STRING, SD_BUS_TYPE_VARIANT>::value);

        // Parse error
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%d GetAll parse error : %d - %s\n", __LINE__, -r, strerror(-r));
            break;
        }

        // end of array
        if (r == 0) {
            break;
        }

        std::string key = sdbusGetString(msg);
        if (key == LIVESOURCE_PROP_GET_CURRENT_SOURCE) {
            std::string cur_sel_src_name = device_controller_.GetSelectedSource();
            if ((cur_sel_src_name == "linein") || (cur_sel_src_name == "hdmi-in") ||
                    (cur_sel_src_name == "spdif-in")) {
                /* Stop playing, if any, of current live source */
                device_controller_.UpdateSource("none");
                /* Start playing, if any, of current live source */
                device_controller_.UpdateSource(cur_sel_src_name);
            }
            sd_bus_message_skip(msg, dbus_type_to_str<SD_BUS_TYPE_VARIANT>::value);
        } else {
            sd_bus_message_skip(msg, dbus_type_to_str<SD_BUS_TYPE_VARIANT>::value);
        }
        sd_bus_message_exit_container(msg);  // exit dict entry
    }
    sd_bus_message_exit_container(msg);  // exit array container
    ADK_LOG_DEBUG(LOGTAG "Exit %s", __func__);
}

int IOEventsHandler::livesource_interface_added_cb(sd_bus_message *msg,
    void *userdata, sd_bus_error *err) {
    ADK_LOG_DEBUG(LOGTAG "Received live source added indication\n");
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);

    if (io_evt == nullptr) {
        ADK_LOG_ERROR(LOGTAG "Userdata is null\n");
        return 0;
    }

    /* check if added signal is for required object path */
    std::string object_path = sdbusGetObjPath(msg);
    if (object_path != LIVESOURCE_SERVICE_DBUS_OBJ_PATH) {
        sd_bus_message_skip(msg,
                dbus_type_to_str<SD_BUS_TYPE_ARRAY, SD_BUS_TYPE_DICT_ENTRY_BEGIN,
                SD_BUS_TYPE_STRING,
                SD_BUS_TYPE_ARRAY, SD_BUS_TYPE_DICT_ENTRY_BEGIN,
                SD_BUS_TYPE_STRING, SD_BUS_TYPE_VARIANT,
                SD_BUS_TYPE_DICT_ENTRY_END,
                SD_BUS_TYPE_DICT_ENTRY_END>::value);
        return 0;
    }

    /* parsing for interface path */
    int r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_ARRAY,
                    dbus_type_to_str<SD_BUS_TYPE_DICT_ENTRY_BEGIN,
                    SD_BUS_TYPE_STRING,
                    SD_BUS_TYPE_ARRAY, SD_BUS_TYPE_DICT_ENTRY_BEGIN,
                    SD_BUS_TYPE_STRING, SD_BUS_TYPE_VARIANT,
                    SD_BUS_TYPE_DICT_ENTRY_END,
                    SD_BUS_TYPE_DICT_ENTRY_END>::value);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "sdbusGetInterface Unable to enter array: %d - %s Line %d",
            r, strerror(-r), __LINE__);
        return r;
    }

    for (;;) {
        r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_DICT_ENTRY,
                dbus_type_to_str<SD_BUS_TYPE_STRING, SD_BUS_TYPE_ARRAY,
                SD_BUS_TYPE_DICT_ENTRY_BEGIN, SD_BUS_TYPE_STRING,
                SD_BUS_TYPE_VARIANT, SD_BUS_TYPE_DICT_ENTRY_END>::value);

        // Parse error
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "sdbusGetInterface Unable to enter dict: %d - %s Line %d",
                r, strerror(-r), __LINE__);
            break;
        }

        // End of array
        if (r == 0) {
            break;
        }

        std::string iface_name = sdbusGetString(msg);
        if (iface_name == LIVESOURCE_SERVICE_DBUS_IF_NAME) {
            io_evt->UpdateSupportedSourcesInfo(msg);
        } else {
            sd_bus_message_skip(msg, dbus_type_to_str<SD_BUS_TYPE_ARRAY,
                    SD_BUS_TYPE_DICT_ENTRY_BEGIN,
                    SD_BUS_TYPE_STRING, SD_BUS_TYPE_VARIANT,
                    SD_BUS_TYPE_DICT_ENTRY_END>::value);
        }
        sd_bus_message_exit_container(msg);  // exit dict entry
    }
    sd_bus_message_exit_container(msg);  // exit array container
    return r;
}

bool IOEventsHandler::IsLiveSourceServiceRunning() {
    char **names = NULL;
    bool ret = false;

    /* read current list of available services */
    int r = sd_bus_list_names(dbus_conn_, &names, NULL);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "sd_bus_list_names failed : %d - %s\n", -r, strerror(-r));
    } else {
        char **temp = names;
        while (*temp) {
            if (strcmp(*temp, LIVESOURCE_SERVICE_DBUS_SERVICE_NAME) == 0) {
                ret = true;
            }
            free(*temp);
            temp++;
        }
        free(names);
    }
    ADK_LOG_DEBUG(LOGTAG "Live Source Service %s is %s\n", LIVESOURCE_SERVICE_DBUS_SERVICE_NAME,
            (ret) ? "available" : "not available");

    return ret;
}

void IOEventsHandler::Init() {
    device_controller_.GetSupportedSources();

    dbus_conn_ = static_cast<sd_bus *>(audio_manager_.GetDBusConnection(adk::audiomanager::DBusConnectionType::SESSION_BUS));
    session_bus_mtx_ = static_cast<std::mutex *>(audio_manager_.GetDBusProcessThreadMutex(adk::audiomanager::DBusConnectionType::SESSION_BUS));

    sys_bus_ = static_cast<sd_bus *>(audio_manager_.GetDBusConnection(adk::audiomanager::DBusConnectionType::SYSTEM_BUS));
    sys_bus_mtx_ = static_cast<std::mutex *>(audio_manager_.GetDBusProcessThreadMutex(adk::audiomanager::DBusConnectionType::SYSTEM_BUS));

    if (device_controller_.IsLiveSourceServiceConfigured()) {
        /* Register for interface added indication */
        int r = sd_bus_add_match(dbus_conn_, NULL, LIVESOURCE_INTERFACE_ADDED_MATCH,
                        IOEventsHandler::livesource_interface_added_cb, this);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Listener for live source interface added failed: %d - %s\n",
                    -r, strerror(-r));
        }
    }

    // The vtable implements the com.qualcomm.qti.adk.audiomanager.loopback-controller interface
    static const sd_bus_vtable dbus_vtable[] = {
        SD_BUS_VTABLE_START(0),
        // Source Related
        SD_BUS_METHOD(DBUS_METHOD_PA_SOURCES_LIST, NULL, "a{su}", IOEventsHandler::method_pa_src_list, 0),
        SD_BUS_METHOD(DBUS_METHOD_PA_SOURCE_DEVICE_INFO, "s", "sa{sv}", IOEventsHandler::method_pa_src_device_info, 0),
        SD_BUS_METHOD(DBUS_METHOD_SET_SOURCE, "sst", NULL, IOEventsHandler::method_set_source, 0),
        SD_BUS_METHOD(DBUS_METHOD_SET_PA_SOURCE_CSI_MASK, "say", NULL, IOEventsHandler::method_set_pa_src_csi_mask, 0),
        SD_BUS_METHOD(DBUS_METHOD_UPDATE_SPLIT_MODE, "i", NULL, IOEventsHandler::method_update_split_mode, 0),
        SD_BUS_METHOD(DBUS_METHOD_UPDATE_AUTO_BT_SWITCH, "b", NULL, IOEventsHandler::method_update_bt_switch, 0),
        SD_BUS_METHOD(DBUS_METHOD_SET_CARD_PROFILE_BY_INDEX, "us", NULL, IOEventsHandler::method_set_card_profile_by_index, 0),
        SD_BUS_METHOD(DBUS_METHOD_BT_SRC_SINK_INPUT_MUTE, "b", NULL, IOEventsHandler::method_set_bt_src_sink_input_mute, 0),
        SD_BUS_WRITABLE_PROPERTY(DBUS_PROP_CURRENT_SOURCE, "s", IOEventsHandler::property_get_selected_source, IOEventsHandler::property_set_selected_source, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
        SD_BUS_PROPERTY(DBUS_PROP_AVAILABLE_SOURCE, "as", IOEventsHandler::property_get_available_sources, 0, SD_BUS_VTABLE_PROPERTY_EMITS_INVALIDATION),
        SD_BUS_SIGNAL(DBUS_SIG_PA_SOURCE_DEVICE_ADDED, "sa{sv}", 0),
        SD_BUS_SIGNAL(DBUS_SIG_PA_SOURCE_DEVICE_UPDATED, "sa{sv}", 0),
        SD_BUS_SIGNAL(DBUS_SIG_PA_SOURCE_DEVICE_REMOVED, "u", 0),
        SD_BUS_SIGNAL(DBUS_SIG_PA_SINK_DEVICE_ADDED, "s", 0),
        SD_BUS_SIGNAL(DBUS_SIG_SET_SOURCE_EVENT, "s", 0),
        SD_BUS_SIGNAL(DBUS_SIG_PA_SOURCE_CSI, "say", 0),

        // Sink Related
        SD_BUS_METHOD(DBUS_METHOD_SET_SINK_DELAY, "sut", NULL, IOEventsHandler::method_set_sink_delay, 0),
        SD_BUS_METHOD(DBUS_METHOD_SINK_INFO, "s", "sa{sv}", IOEventsHandler::GetSinkInfo, 0),
        SD_BUS_METHOD(DBUS_METHOD_SET_SINK_VOLUME, "a{sd}", NULL, IOEventsHandler::SetSinkVolume, SD_BUS_VTABLE_METHOD_NO_REPLY),
        SD_BUS_METHOD(DBUS_METHOD_SET_SINK_INPUT_MUTE, "a{sb}", NULL, IOEventsHandler::SetSinkInputMute, SD_BUS_VTABLE_METHOD_NO_REPLY),
        SD_BUS_METHOD(DBUS_METHOD_SET_SINK_MUTE, "a{sb}", NULL, IOEventsHandler::SetSinkMute, SD_BUS_VTABLE_METHOD_NO_REPLY),
        SD_BUS_METHOD(DBUS_METHOD_SET_SINK_PORT, "a{ss}", NULL, IOEventsHandler::SetSinkPort, SD_BUS_VTABLE_METHOD_NO_REPLY),
        SD_BUS_METHOD(DBUS_METHOD_SET_PA_SINK_CSI, "say", NULL, IOEventsHandler::method_set_pa_sink_csi, 0),
        SD_BUS_WRITABLE_PROPERTY(DBUS_PROP_CURRENT_SINK, "as", IOEventsHandler::property_get_selected_sinks, IOEventsHandler::property_set_sinks, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
        SD_BUS_PROPERTY(DBUS_PROP_AVAILABLE_SINK, "as", IOEventsHandler::property_get_available_sinks, 0, SD_BUS_VTABLE_PROPERTY_EMITS_INVALIDATION),
        SD_BUS_SIGNAL(DBUS_SIGNAL_SINK_INFO, "sa{sv}", 0),

        // Others
        SD_BUS_WRITABLE_PROPERTY(DBUS_PROP_LATENCY_LEVEL, "q", IOEventsHandler::property_get_latency_level, IOEventsHandler::property_set_latency_level, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
        SD_BUS_PROPERTY(DBUS_PROP_PA_DELAY, "t", IOEventsHandler::property_get_pa_delay, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
        SD_BUS_PROPERTY(DBUS_PROP_CLOCK, "s", IOEventsHandler::property_get_active_clock, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),

        //Delay framework
        SD_BUS_WRITABLE_PROPERTY(DBUS_PROP_USER_LATENCY, "t", IOEventsHandler::property_get_user_latency, IOEventsHandler::property_set_user_latency, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
        SD_BUS_PROPERTY(DBUS_PROP_E2E_LATENCY, "t", IOEventsHandler::property_get_current_e2e_latency, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
        SD_BUS_METHOD(DBUS_METHOD_GET_ROLE_MIN_LATENCY, "s", "t", IOEventsHandler::method_get_role_min_latency, 0),
        SD_BUS_METHOD(DBUS_METHOD_SET_PARTICIPATION, "sb", "s", IOEventsHandler::method_set_participation_flag, 0),
        SD_BUS_METHOD(DBUS_METHOD_GET_PARTICIPATION, "s", "b", IOEventsHandler::method_get_participation_flag, 0),
        SD_BUS_METHOD(DBUS_METHOD_SET_SINK_NETWORK_LATENCY, "st", "s", IOEventsHandler::method_set_network_latency, 0),
        SD_BUS_METHOD(DBUS_METHOD_GET_SINK_NETWORK_LATENCY, "s", "t", IOEventsHandler::method_get_network_latency, 0),
        SD_BUS_PROPERTY(DBUS_PROP_SINKS_ROLE_MAPPING, "a{s(bas)}", IOEventsHandler::property_get_sinks_role_mapping, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
        SD_BUS_PROPERTY(DBUS_PROP_DRIFT_VALUE, "d", IOEventsHandler::property_get_current_drift_value, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
        SD_BUS_VTABLE_END};

    if (dbus_conn_) {
        int r = sd_bus_add_object_vtable(dbus_conn_,
            NULL,
            DBUS_OBJ_PATH,  // object path
            DBUS_IF_NAME,   // interface name
            dbus_vtable,
            this);
        if (r < 0) {
            ADK_LOG_ERROR("VTable creation failed on session bus and %d and %s\n", r, strerror(-r));
        } else {
            ADK_LOG_DEBUG("IOEventsHandler::%sVTable creation success \n", __func__);
            r = sd_bus_emit_object_added(dbus_conn_, DBUS_OBJ_PATH);
            if (r < 0) {
                ADK_LOG_ERROR("object manager failed to signal new path %s: %d - %s\n",
                    DBUS_OBJ_PATH, -r, strerror(-r));
            }
        }
    }

    if (sys_bus_) {
        int r = sd_bus_add_object_vtable(sys_bus_,
            NULL,
            DBUS_OBJ_PATH,  // object path
            DBUS_IF_NAME,   // interface name
            dbus_vtable,
            this);
        if (r < 0) {
            ADK_LOG_ERROR("VTable creation failed on system bus and %d and %s\n", r, strerror(-r));
        } else {
            ADK_LOG_DEBUG("IOEventsHandler::%sVTable creation success \n", __func__);
            r = sd_bus_emit_object_added(sys_bus_, DBUS_OBJ_PATH);
            if (r < 0) {
                ADK_LOG_ERROR("object manager failed to signal new path %s: %d - %s\n",
                    DBUS_OBJ_PATH, -r, strerror(-r));
            }
        }
    }
    LoadZoneConfig();
    if (RegisterZonesObject()) {
        for (int i = 1; i <= zone_controller->zoneCount; i++) {
            if (RegisterZoneConfigObject(i)) {
                RegisterProfileConfigObject(i);
            }
        }
    }
}

void IOEventsHandler::Deinit() {
    if (zone_controller) {
        delete zone_controller;
        zone_controller = nullptr;
    }

    if (session_bus_mtx_)
        session_bus_mtx_ = NULL;

    if (sys_bus_mtx_)
        sys_bus_mtx_ = NULL;
}

void IOEventsHandler::AddIPCListeners() {
    audio_manager_.AddMessageListener(AdkMessage::kAudioSourceSet, std::bind(&IOEventsHandler::HandleSourceSet, this, std::placeholders::_1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioSourceNext, std::bind(&IOEventsHandler::HandleSourceNext, this, std::placeholders::_1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioSourcePrev, std::bind(&IOEventsHandler::HandleSourcePrev, this, std::placeholders::_1));
}

bool IOEventsHandler::RegisterZonesObject() {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    if (dbus_conn_ && zone_controller) {
        ADK_LOG_INFO(LOGTAG "%s", ZONES_DBUS_OBJ_PATH);

        int r = sd_bus_add_object_vtable(dbus_conn_,
            NULL,
            ZONES_DBUS_OBJ_PATH,  // object path
            ZONES_DBUS_IF_NAME,   // interface name
            zones_vtable,
            zone_controller);
        if (r < 0) {
            ADK_LOG_ERROR("VTable creation failed and %d and %s\n", r, strerror(-r));
            return false;
        }
    } else {
        ADK_LOG_ERROR("Invalid DBus or Zones pointer\n");
        return false;
    }

    return true;
}

bool IOEventsHandler::RegisterZoneConfigObject(uint16_t zone_id) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    ZoneConfig *zConfig = zone_controller->zoneList[zone_id];
    if (dbus_conn_ && zConfig) {
        zone_obj_path = std::string(ZONES_DBUS_OBJ_PATH) + "/" + std::to_string(zone_id);
        ADK_LOG_INFO(LOGTAG "%s", zone_obj_path.c_str());

        int r = sd_bus_add_object_vtable(dbus_conn_,
            NULL,
            zone_obj_path.c_str(),     // object path
            ZONE_CONFIG_DBUS_IF_NAME,  // interface name
            zone_config_vtable,
            zConfig);
        if (r < 0) {
            ADK_LOG_ERROR("VTable creation failed and %d and %s\n", r, strerror(-r));
            return false;
        }
    } else {
        ADK_LOG_ERROR("Invalid DBus or ZoneConfig pointer\n");
        return false;
    }
    return true;
}

void IOEventsHandler::RegisterProfileConfigObject(uint16_t zone_id) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    ZoneConfig *zConfig = zone_controller->zoneList[zone_id];
    if (zConfig) {
        uint16_t profile_count = zConfig->profileCount;
        for (int i = 1; i <= profile_count; i++) {
            ProfileConfig *pConfig = zConfig->profiles[i];

            if (dbus_conn_ && pConfig) {
                profile_obj_path = zone_obj_path + "/" + std::to_string(i);
                ADK_LOG_INFO(LOGTAG "%s", profile_obj_path.c_str());

                int r = sd_bus_add_object_vtable(dbus_conn_,
                    NULL,
                    profile_obj_path.c_str(),     // object path
                    PROFILE_CONFIG_DBUS_IF_NAME,  // interface name
                    profile_config_vtable,
                    pConfig);
                if (r < 0) {
                    ADK_LOG_ERROR("VTable creation failed and %d and %s\n", r, strerror(-r));
                }
            } else {
                ADK_LOG_ERROR("Invalid DBus or ProfileConfig pointer\n");
            }
        }
    } else {
        ADK_LOG_ERROR("Invalid ZoneConfig pointer\n");
    }
}

void IOEventsHandler::LoadZoneConfig() {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    zone_controller = new Zones(this);

    if (!audio_manager_.Load(kEnableZonesConfig, (int *)&zone_controller->isZoneCfgEnabled)) {
        ADK_LOG_DEBUG(LOGTAG "Unable to load enable zone config");
    }

    if (zone_controller->isZoneCfgEnabled) {
        if (!audio_manager_.Load(kZonesCount, (int *)&zone_controller->zoneCount)) {
            ADK_LOG_DEBUG(LOGTAG "Unable to load zone count");
        }
    }
    ADK_LOG_INFO(LOGTAG "%s isZoneCfgEnabled %d, zoneCount %d", __func__,
        zone_controller->isZoneCfgEnabled, zone_controller->zoneCount);

    for (uint16_t i = 1; i <= zone_controller->zoneCount; i++) {
        ZoneConfig *zConfig = new ZoneConfig(zone_controller);
        std::string key;

        zConfig->zoneId = i;

        key = kZone + std::to_string(i) + kZoneName;
        if (!audio_manager_.Load(key, &zConfig->userName)) {
            ADK_LOG_DEBUG(LOGTAG "Unable to load user name for zone%d", i);
        }

        key = kZone + std::to_string(i) + kZoneIntraI2S;
        if (!audio_manager_.Load(key, &zConfig->isIntraI2S)) {
            ADK_LOG_DEBUG(LOGTAG "Unable to load Intra-I2S-Zone status for zone %d", i);
        }

        key = kZone + std::to_string(i) + kZoneIntraI2SChCnt;
        if (!audio_manager_.Load(key, (int *)&zConfig->intraI2SChannelCount)) {
            ADK_LOG_DEBUG(LOGTAG "Unable to load Intra-I2S-Zone channel count for zone%d", i);
        }

        if ((zConfig->isIntraI2S) || (zConfig->intraI2SChannelCount)) {
            key = kZone + std::to_string(i) + kZoneIntraI2SChList;
            std::string label0;
            for (int w = 0; w < zConfig->intraI2SChannelCount; w++) {
                if (audio_manager_.Load(key, w, "intra_i2s_ch_label", &label0)) {
                    zConfig->intraI2SChannelList.push_back(label0);
                } else {
                    ADK_LOG_DEBUG(LOGTAG "Unable to load Intra-I2S-Zone channel list for zone%d", i);
                }
            }

            if (!zConfig->intraI2SChannelCount) {
                zConfig->intraI2SChannelCount = 2;
                zConfig->intraI2SChannelList.push_back("front-left");
                zConfig->intraI2SChannelList.push_back("front-right");
            }
        }

        key = kZone + std::to_string(i) + kProfilesCnt;
        if (!audio_manager_.Load(key, (int *)&zConfig->profileCount)) {
            ADK_LOG_DEBUG(LOGTAG "Unable to load profile count for zone%d", i);
        }
        key = kZone + std::to_string(i) + kActiveProfileId;
        if (!audio_manager_.Load(key, (int *)&zConfig->activeProfileId)) {
            ADK_LOG_DEBUG(LOGTAG "Unable to load active profile id for zone%d", i);
        }
        for (uint16_t j = 1; j <= zConfig->profileCount; j++) {
            ProfileConfig *pConfig = new ProfileConfig(zConfig);
            ChannelConfigInfo *dConfig = new ChannelConfigInfo;

            key = kZone + std::to_string(i) + kProfile + std::string("_") + std::to_string(j) + kProfileName;
            if (!audio_manager_.Load(key, &pConfig->userName)) {
                ADK_LOG_DEBUG(LOGTAG "Unable to load channel count for zone%d profile%d", i, j);
            }

            key = kZone + std::to_string(i) + kProfile + std::string("_") + std::to_string(j) + kChCnt;
            if (!audio_manager_.Load(key, (int *)&dConfig->count)) {
                ADK_LOG_DEBUG(LOGTAG "Unable to load channel count for zone%d profile%d", i, j);
            }

            dConfig->name = "default";
            key = kZone + std::to_string(i) + kProfile + std::string("_") + std::to_string(j) + kChList;

            std::string label1;
            for (int x = 0; x < dConfig->count; x++) {
                if (audio_manager_.Load(key, x, "ch_label", &label1)) {
                    dConfig->channelList.push_back(label1);
                } else {
                    ADK_LOG_DEBUG(LOGTAG "Unable to load channel list for zone%d profile%d", i, j);
                    dConfig->count = 0;
                    break;
                }
            }

            if (!dConfig->count) {
                dConfig->count = 2;
                dConfig->channelList.push_back("front-left");
                dConfig->channelList.push_back("front-right");
            }

            key = kZone + std::to_string(i) + kProfile + std::to_string(j) + kUserConfigCnt;
            if (!audio_manager_.Load(key, (int *)&pConfig->userConfigCount)) {
                ADK_LOG_DEBUG(LOGTAG "Unable to load user config count for zone%d profile%d", i, j);
            }

            key = kZone + std::to_string(i) + kProfile + std::to_string(j) + kActiveUserConfigId;
            if (!audio_manager_.Load(key, (int *)&pConfig->activeUserConfigId)) {
                ADK_LOG_DEBUG(LOGTAG "Unable to load active user config id for zone%d profile%d", i, j);
            }

            pConfig->userConfigs.emplace(0, dConfig);

            for (uint16_t k = 1; k <= pConfig->userConfigCount; k++) {
                ChannelConfigInfo *cConfig = new ChannelConfigInfo;
                key = kZone + std::to_string(i) + kProfile + std::to_string(j) + kUserConfig + std::to_string(k) + kChCnt;
                if (!audio_manager_.Load(key, (int *)&cConfig->count)) {
                    ADK_LOG_DEBUG(LOGTAG "Unable to load channel count for zone%d profile%d userConfig%d", i, j, k);
                }

                key = kZone + std::to_string(i) + kProfile + std::to_string(j) + kUserConfig + std::to_string(k) + kUserConfigName;
                if (!audio_manager_.Load(key, &cConfig->name)) {
                    ADK_LOG_DEBUG(LOGTAG "Unable to load config name for zone%d profile%d userConfig%d", i, j, k);
                }

                key = kZone + std::to_string(i) + kProfile + std::to_string(j) + kUserConfig + std::to_string(k) + kChList;
                std::string label2;
                for (int y = 0; y < cConfig->count; y++) {
                    if (audio_manager_.Load(key, y, "ch_label", &label2)) {
                        cConfig->channelList.push_back(label2);
                    } else {
                        ADK_LOG_DEBUG(LOGTAG "Unable to load channel list for zone%d profile%d userConfig%d", i, j, k);
                         cConfig->count = 0;
                        break;
                    }
                }

                if (!cConfig->count) {
                    cConfig->count = 2;
                    cConfig->channelList.push_back("front-left");
                    cConfig->channelList.push_back("front-right");
                }
                pConfig->userConfigs.emplace(k, cConfig);
            }
            zConfig->profiles.emplace(j, pConfig);
        }
        zone_controller->zoneList.emplace(i, zConfig);
    }
}

void IOEventsHandler::UpdateProfileConfig(uint16_t zone_id) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    uint16_t profile_id = zone_controller->zoneList[zone_id]->activeProfileId;
    ChannelConfigInfo *config = zone_controller->zoneList[zone_id]->profiles[profile_id]->userConfigs[0];

    std::string zone_path = std::string(ZONES_DBUS_OBJ_PATH) + "/" + std::to_string(zone_id);
    std::string zone_key = kZone + std::to_string(zone_id) + kActiveProfileId;

    device_controller_.UpdateHWChannelConfig(config, zone_id);

    if (!audio_manager_.Save(zone_key, profile_id)) {
        ADK_LOG_DEBUG(LOGTAG "Failed to save active profile id\n");
    }

    if (dbus_conn_)
        sd_bus_emit_properties_changed(dbus_conn_, zone_path.c_str(), ZONE_CONFIG_DBUS_IF_NAME, "ActiveProfileId", NULL);
}

void IOEventsHandler::UpdateUserConfig(uint16_t zone_id) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    uint16_t profile_id = zone_controller->zoneList[zone_id]->activeProfileId;
    uint16_t user_id = zone_controller->zoneList[zone_id]->profiles[profile_id]->activeUserConfigId;
    ChannelConfigInfo *config = zone_controller->zoneList[zone_id]->profiles[profile_id]->userConfigs[user_id];

    std::string profile_path = std::string(ZONES_DBUS_OBJ_PATH) + "/" + std::to_string(zone_id) + "/" + std::to_string(profile_id);
    std::string profile_key = kZone + std::to_string(zone_id) + kProfile + std::to_string(profile_id) + kActiveUserConfigId;

    device_controller_.UpdateUserChannelConfig(config, zone_id);

    if (!audio_manager_.Save(profile_key, user_id)) {
        ADK_LOG_DEBUG(LOGTAG "Failed to save active user id\n");
    }

    if (dbus_conn_)
        sd_bus_emit_properties_changed(dbus_conn_, profile_path.c_str(), PROFILE_CONFIG_DBUS_IF_NAME, "ActiveConfigId", NULL);
}

void IOEventsHandler::EnableIntraI2S(uint16_t zone_id) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    bool i2s_status = zone_controller->zoneList[zone_id]->isIntraI2S;
    device_controller_.UpdateIntraI2SChannelConfig(zone_id);

    std::string zone_path = std::string(ZONES_DBUS_OBJ_PATH) + "/" + std::to_string(zone_id);
    std::string i2s_key = kZone + std::to_string(zone_id) + kZoneIntraI2S;

    if (!audio_manager_.Save(i2s_key, i2s_status)) {
        ADK_LOG_DEBUG(LOGTAG "Failed to save i2s status\n");
    }

    if (dbus_conn_)
        sd_bus_emit_properties_changed(dbus_conn_, zone_path.c_str(), ZONE_CONFIG_DBUS_IF_NAME, "IntraI2SEnabled", NULL);
}

ChannelConfigInfo *IOEventsHandler::GetActiveProfileConfiguration(uint16_t zone_id) {
    uint16_t profile_id = zone_controller->zoneList[zone_id]->activeProfileId;
    ChannelConfigInfo *config = zone_controller->zoneList[zone_id]->profiles[profile_id]->userConfigs[0];
    return config;
}

bool IOEventsHandler::IsZoneCfgEnabled() {
    return zone_controller->isZoneCfgEnabled;
}

uint16_t IOEventsHandler::GetZoneCount() {
    return zone_controller->zoneCount;
}

bool IOEventsHandler::IsIntraI2SEnabled(uint16_t zone_id) {
    return zone_controller->zoneList[zone_id]->isIntraI2S;
}

uint16_t IOEventsHandler::GetIntraI2SChannelCount(uint16_t zone_id) {
    return zone_controller->zoneList[zone_id]->intraI2SChannelCount;
}

std::vector<std::string> IOEventsHandler::GetIntraI2SChannelList(uint16_t zone_id) {
    return zone_controller->zoneList[zone_id]->intraI2SChannelList;
}

ChannelConfigInfo *IOEventsHandler::GetActiveUserConfiguration(uint16_t zone_id) {
    uint16_t profile_id = zone_controller->zoneList[zone_id]->activeProfileId;
    uint16_t user_id = zone_controller->zoneList[zone_id]->profiles[profile_id]->activeUserConfigId;
    ChannelConfigInfo *config = zone_controller->zoneList[zone_id]->profiles[profile_id]->userConfigs[user_id];
    return config;
}

void IOEventsHandler::PASourceDeviceAdded(std::shared_ptr<PASourceDeviceInfo> pa_si) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    if (dbus_conn_) {
        sd_bus_message *msg = NULL;
        int r;
        r = sd_bus_message_new_signal(dbus_conn_, &msg, DBUS_OBJ_PATH, DBUS_IF_NAME, DBUS_SIG_PA_SOURCE_DEVICE_ADDED);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to create new signal: %s", __func__, strerror(-r));
            return;
        }

        r = append_pa_src_dev_info(pa_si, msg);

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to append src info: %s", __func__, strerror(-r));
            goto error_label;
        }

        r = sd_bus_send(dbus_conn_, msg, NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to send msg: %s", __func__, strerror(-r));
        }

    error_label:

        if (NULL != msg)
            sd_bus_message_unref(msg);
    }
}
void IOEventsHandler::PASourceDeviceUpdated(std::shared_ptr<PASourceDeviceInfo> pa_si) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    if (dbus_conn_) {
        sd_bus_message *msg = NULL;
        int r;
        r = sd_bus_message_new_signal(dbus_conn_, &msg, DBUS_OBJ_PATH, DBUS_IF_NAME, DBUS_SIG_PA_SOURCE_DEVICE_UPDATED);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to create new signal: %s", __func__, strerror(-r));
            return;
        }

        r = append_pa_src_dev_info(pa_si, msg);

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to append src info: %s", __func__, strerror(-r));
            goto error_label;
        }

        r = sd_bus_send(dbus_conn_, msg, NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to send msg: %s", __func__, strerror(-r));
        }

    error_label:

        if (NULL != msg)
            sd_bus_message_unref(msg);
    }
}

void IOEventsHandler::PASourceDeviceRemoved(uint32_t id) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    if (dbus_conn_) {
        int r = sd_bus_emit_signal(dbus_conn_, DBUS_OBJ_PATH,
            DBUS_IF_NAME, DBUS_SIG_PA_SOURCE_DEVICE_REMOVED, "u", id);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to emit signal: %s", __func__, strerror(-r));
        }
    }
}

void IOEventsHandler::PASinkDeviceAdded(std::shared_ptr<PASinkDeviceInfo> pa_sink)
{
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    if (dbus_conn_) {
        int r = sd_bus_emit_signal(dbus_conn_, DBUS_OBJ_PATH,
            DBUS_IF_NAME, DBUS_SIG_PA_SINK_DEVICE_ADDED, "s", pa_sink->name_.c_str());
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to emit signal: %s", __func__, strerror(-r));
        }
    }
}

void IOEventsHandler::SetSourceEvent(std::string source_event) {
    ADK_LOG_INFO(LOGTAG "%s: %s", __func__, source_event.c_str());
    if (dbus_conn_) {
        int r = sd_bus_emit_signal(dbus_conn_, DBUS_OBJ_PATH,
            DBUS_IF_NAME, DBUS_SIG_SET_SOURCE_EVENT, "s", source_event.c_str());
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to emit signal: %s", __func__, strerror(-r));
        }
    }
}

void IOEventsHandler::PADelayUpdated() {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    int r;
    if (dbus_conn_) {
        r = sd_bus_emit_properties_changed(dbus_conn_, DBUS_OBJ_PATH, DBUS_IF_NAME, DBUS_PROP_PA_DELAY, DBUS_PROP_USER_LATENCY, NULL);
        if (r < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to emit Property Changed signal for PADelay and UserLatency on session bus: %s", strerror(-r));
    }

    if (sys_bus_) {
        std::lock_guard<std::mutex> sys_bus_lock(*sys_bus_mtx_);
        r = sd_bus_emit_properties_changed(sys_bus_, DBUS_OBJ_PATH, DBUS_IF_NAME, DBUS_PROP_PA_DELAY, DBUS_PROP_USER_LATENCY, NULL);
        if (r < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to emit Property Changed signal for PADelay and UserLatency on system bus: %s", strerror(-r));
    }
    ADK_LOG_INFO(LOGTAG "%s EXIT", __func__);
}


void IOEventsHandler::StopPlaybackOfActivePlayer(std::string unique_name, std::string player_name) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    //TODO: revisit for blueooth after changing handling of sources in device controller
    if (((device_controller_.IsSourceSupported(player_name)) && (player_name.compare("bluetooth") != 0))
        || (player_name.compare("") == 0)) {
        ADK_LOG_INFO("Player is for Live Source\n");
        return;
    }
    if(dbus_conn_){
        int r = sd_bus_call_method_async(
            dbus_conn_, NULL, unique_name.c_str(), "/org/mpris/MediaPlayer2",
            "org.mpris.MediaPlayer2.Player", "Stop", NULL, NULL, NULL);
        if (r < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to emit Property Changed signal for PADelay on session bus: %s", strerror(-r));
    }
}

void IOEventsHandler::EmitPropertyChangedSignalOnSessionBus(std::string property) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    int r;
    if (dbus_conn_) {
        r = sd_bus_emit_properties_changed(dbus_conn_, DBUS_OBJ_PATH, DBUS_IF_NAME, property.c_str(), NULL);
        if (r < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to emit Property Changed signal for %s on session bus: %s", property.c_str(), strerror(-r));
    }
}

int IOEventsHandler::method_set_pa_src_csi_mask(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_INFO(LOGTAG "%s :: Enter", __func__);
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);

    do {
        const char *src_name = NULL;
        const uint8_t *value_array = NULL;
        size_t array_size;

        //Check for signature
        int r = sd_bus_message_has_signature(m, "say");
        if (r < 0){
            ADK_LOG_ERROR(LOGTAG "%s Signature mismatch err: %d - %s", __func__, r, strerror(-r));
            break;
        }

        //Get source details
        r = sd_bus_message_read(m, "s"/*SD_BUS_TYPE_STRING*/, &src_name);
        if (r < 0){
            ADK_LOG_ERROR(LOGTAG "%s Failed to read source name : %d - %s",
                    __func__, r, strerror(-r));
            break;
        }

        //Check if received source details are proper
        if (!io_evt->device_controller_.IsSourceSupported(src_name)) {
            ADK_LOG_ERROR(LOGTAG "%s source %s not supported", __func__, src_name);
            return sd_bus_error_set(ret_error, SD_BUS_ERROR_NOT_SUPPORTED,
                    "source is not supported");
        }

        //Get channel bit mask
        r = sd_bus_message_read_array(m, 'y'/*SD_BUS_TYPE_BYTE*/,
                reinterpret_cast<const void **>(&value_array), &array_size);
        if (r < 0){
            ADK_LOG_ERROR(LOGTAG "%s Failed to channel bit mask : %d - %s",
                    __func__, r, strerror(-r));
            break;
        }

        //Set channel status bit mask
        if (std::string(src_name) == "spdif-in") {
            io_evt->device_controller_.SetPAMethodCallForBytesArray(kSPDIFRXObjectPath,
                    kPulseAudioQAHWModuleInterfaceName, kSPDIFRXSetChBitMaskMethod,
                    value_array, array_size);
        } else {
            ADK_LOG_ERROR(LOGTAG "%s is not enabled/supported for the source %s",
                    __func__, src_name);
            return sd_bus_error_set(ret_error, SD_BUS_ERROR_NOT_SUPPORTED,
                    "method is not enabled/supported for this source");
        }
    } while(0);

    ADK_LOG_INFO(LOGTAG "%s :: Exit", __func__);
    return sd_bus_reply_method_return(m, NULL);
}

void IOEventsHandler::PauseBTSource() {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    sd_bus_message *m = NULL;

    if (dbus_conn_) {
        std::lock_guard<std::mutex> bus_lock(*session_bus_mtx_);
        int r = sd_bus_call_method(
                   dbus_conn_, "com.qualcomm.qti.adk.btmanager",
                   "/com/qualcomm/qti/adk/btmanager", "com.qualcomm.qti.adk.btmanager",
                   "PauseBTSource", NULL, &m, NULL);

        if (r < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to issue PauseBTSource method call : %s ",
                strerror(-r));
    }
}

int IOEventsHandler::method_set_bt_src_sink_input_mute(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error) {
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);

    int mute_status;
    int r = sd_bus_message_read(m, "b", &mute_status);
    if (r < 0) {
       ADK_LOG_ERROR("SD_BUS message reading failed\n");
    }

    bool mute = mute_status ? 1 : 0;
    if(mute == false)
    {
      io_evt->device_controller_.HandleBtSourcePlayResumedEvent();
    }
    return sd_bus_reply_method_return(m, NULL);
}

int IOEventsHandler::method_update_split_mode(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_INFO(LOGTAG "%s :: Enter", __func__);
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);

    do {
        int32_t split_mode;

        //Get split mode
        int r = sd_bus_message_read(m, "i"/*SD_BUS_TYPE_INT32*/, &split_mode);
        if (r < 0){
            ADK_LOG_ERROR(LOGTAG "%s Failed to read split mode : %d - %s",
                    __func__, r, strerror(-r));
            break;
        }

        io_evt->device_controller_.HandleSplitModeStatusEvent(split_mode);
    } while(0);

    ADK_LOG_INFO(LOGTAG "%s :: Exit", __func__);
    return sd_bus_reply_method_return(m, NULL);

}

int IOEventsHandler::method_update_bt_switch(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_INFO(LOGTAG "%s :: Enter", __func__);
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);

    do {
        int auto_bt_switch;

        //Get auto_bt_switch value
        int r = sd_bus_message_read(m, "b", &auto_bt_switch);
        if (r < 0){
            ADK_LOG_ERROR(LOGTAG "%s Failed to read auto bt switch : %d - %s",
                    __func__, r, strerror(-r));
            break;
        }
        bool bt_switch = auto_bt_switch ? 1 : 0;
        io_evt->device_controller_.SetAutoBtSwitch(bt_switch);
    } while(0);

    ADK_LOG_INFO(LOGTAG "%s :: Exit", __func__);
    return sd_bus_reply_method_return(m, NULL);
}

int IOEventsHandler::method_set_card_profile_by_index(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_INFO(LOGTAG "%s :: Enter", __func__);
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);

    do {
        uint32_t card;
        const char *profile;

        int r = sd_bus_message_read(m, "u"/*SD_BUS_TYPE_UINT32*/, &card);
        if (r < 0){
            ADK_LOG_ERROR(LOGTAG "%s Failed to card index : %d - %s",
                    __func__, r, strerror(-r));
            break;
        }

        r = sd_bus_message_read(m, "s"/*SD_BUS_TYPE_UINT32*/, &profile);
        if (r < 0){
            ADK_LOG_ERROR(LOGTAG "%s Failed to card profile : %d - %s",
                    __func__, r, strerror(-r));
            break;
        }
        io_evt->device_controller_.SetCardProfileByIndex(card, profile);
    } while(0);

    ADK_LOG_INFO(LOGTAG "%s :: Exit", __func__);
    return sd_bus_reply_method_return(m, NULL);

}

int IOEventsHandler::method_set_pa_sink_csi(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_INFO(LOGTAG "%s :: Enter", __func__);
    IOEventsHandler *io_evt = static_cast<IOEventsHandler *>(userdata);

    do {
        const char *sink_name = NULL;
        const uint8_t *value_array = NULL;
        size_t array_size;

        //Check for signature
        int r = sd_bus_message_has_signature(m, "say");
        if (r < 0){
            ADK_LOG_ERROR(LOGTAG "%s Signature mismatch err: %d - %s", __func__, r, strerror(-r));
            break;
        }

        //Get sink details
        r = sd_bus_message_read(m, "s" /*SD_BUS_TYPE_STRING*/, &sink_name);
        if (r < 0){
            ADK_LOG_ERROR(LOGTAG "%s Failed to read sink name : %d - %s",
                    __func__, r, strerror(-r));
            break;
        }

        //Check if received sink details are proper
        if (!io_evt->device_controller_.IsSinkSupported(sink_name)) {
            ADK_LOG_ERROR(LOGTAG "%s sink %s not supported", __func__, sink_name);
            return sd_bus_error_set(ret_error, SD_BUS_ERROR_NOT_SUPPORTED,
                    "sink is not supported");
        }

        //Get channel status update
        r = sd_bus_message_read_array(m, 'y' /*SD_BUS_TYPE_BYTE*/,
                reinterpret_cast<const void **>(&value_array), &array_size);
        if (r < 0){
            ADK_LOG_ERROR(LOGTAG "%s Failed to channel bit mask : %d - %s",
                    __func__, r, strerror(-r));
            break;
        }

        //Set channel status informaiton
        uint32_t sink_index;
        if (std::string(sink_name) == kSpdifOptical) {
            sink_index = io_evt->device_controller_.GetSinkIndex(kOffloadSpdifOptical);
        } else if (std::string(sink_name) == kSpdifCoaxial) {
            sink_index = io_evt->device_controller_.GetSinkIndex(kOffloadSpdifCoaxial);
        } else {
            ADK_LOG_ERROR(LOGTAG "%s is not enabled/supported for the sink %s",
                    __func__, sink_name);
            return sd_bus_error_set(ret_error, SD_BUS_ERROR_NOT_SUPPORTED,
                    "method is not enabled/supported for this sink");
        }

        //check if the sink is present
        if (sink_index == PA_INVALID_INDEX) {
            ADK_LOG_ERROR(LOGTAG "%s sink %s is not available", __func__, sink_name);
            return sd_bus_error_set(ret_error, SD_BUS_ERROR_NOT_SUPPORTED,
                    "sink is not available");
        }

        std::string obj_path = kPulseAudioQAHWSinkObjectPathPrefix + std::to_string(sink_index);
        ADK_LOG_INFO(LOGTAG "%s sink %s - index : %d - object path : %s", __func__,
                sink_name, sink_index, obj_path.c_str());
        io_evt->device_controller_.SetPAMethodCallForBytesArray(obj_path.c_str(),
                kPulseAudioQAHWSinkInterfaceName, kSPDIFTXSetChStatusInfoMethod,
                value_array, array_size);

    } while(0);

    ADK_LOG_INFO(LOGTAG "%s :: Exit", __func__);
    return sd_bus_reply_method_return(m, NULL);
}

void IOEventsHandler::PASourceChannelStatusUpdate(const char *src_name,
    const uint8_t *value_array, size_t array_size) {
    ADK_LOG_INFO(LOGTAG "%s :: Enter", __func__);
    if (!dbus_conn_) {
        ADK_LOG_ERROR(LOGTAG "%s Invalid / empty dbus connection", __func__);
        return;
    }

    sd_bus_message *msg = nullptr;
    int r = sd_bus_message_new_signal(dbus_conn_, &msg, DBUS_OBJ_PATH,
                DBUS_IF_NAME, DBUS_SIG_PA_SOURCE_CSI);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to create new signal : %d - %s", __func__,
                r, strerror(-r));
        return;
    }

    do {
        //add source details
        r = sd_bus_message_append_basic(msg, 's' /*SD_BUS_TYPE_STRING*/, src_name);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to append source info: %d - %s", __func__,
                    r, strerror(-r));
            break;
        }

        //add CSI details
        r = sd_bus_message_append_array(msg, 'y' /*SD_BUS_TYPE_BYTE*/, value_array,
                array_size);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to append csi details : %d - %s", __func__,
                    r, strerror(-r));
            break;
        }

        r = sd_bus_send(dbus_conn_, msg, NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to send msg: %d - %s", __func__, r, strerror(-r));
            break;
        }

        ADK_LOG_INFO(LOGTAG "%s :: Successfully sent ChannelStatusUpdate signal", __func__);
    } while(0);

    sd_bus_message_unref(msg);

    ADK_LOG_INFO(LOGTAG "%s :: Exit", __func__);
    return;
}

IOEventsHandler::~IOEventsHandler() = default;
