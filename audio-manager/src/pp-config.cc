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

#include "pp-config.h"
#include "adk/log.h"
#include <sstream>
#include "sd-bus-utility.h"

#define LOGTAG "PP_CONFIG "

PPConfig::PPConfig(
    adk::audiomanager::IAudioManager &audio_manager)
    : audio_manager_(audio_manager) {
}

void PPConfig::Init() {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    /* Read from DB */
    SetPropertiesFromDB();
    DbusInit();
}

void PPConfig::Deinit() {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    pp_elements_.clear();
    pp_topologies_.clear();
}

static int append_pp_element_info(PPElement info, sd_bus_message *m) {
    int r = sd_bus_message_open_container(m, SD_BUS_TYPE_ARRAY, "{sv}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to open container: %s", __func__, strerror(-r));
        return r;
    }

    uint16_t type = (info.type == ProcessorType::ARM) ? 0 : 1;
    r = append_property<uint16_t>(m, kPPElementInfoType.c_str(), "q", type);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to append type to msg: %s", __func__, strerror(-r));
        return r;
    }

    if (info.type == ProcessorType::DSP) {
        r = append_property<const char *>(m, kPPElementInfoTopologyId.c_str(), "s", info.topology_id.c_str());
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to append topology id to msg: %s", __func__, strerror(-r));
            return r;
        }
    }

    r = sd_bus_message_close_container(m);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to close container: %s", __func__, strerror(-r));
        return r;
    }

    return r;
}

static int append_pp_element(PPElement info, sd_bus_message *m) {
    int r = sd_bus_message_open_container(m, SD_BUS_TYPE_DICT_ENTRY, "sa{sv}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to open container: %s", __func__, strerror(-r));
        goto error_label;
    }

    r = sd_bus_message_append(m, "s", (info.name).c_str());
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to append element name : %s", __func__, strerror(-r));
        goto error_label;
    }

    r = append_pp_element_info(info, m);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to fill element info: %s", __func__, strerror(-r));
        goto error_label;
    }

    r = sd_bus_message_close_container(m);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to close container: %s", __func__, strerror(-r));
        goto error_label;
    }

error_label:
    return r;
}

int PPConfig::method_pp_elements_list(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    PPConfig *pp_config = static_cast<PPConfig *>(userdata);

    sd_bus_message *reply = NULL;
    int r;
    r = sd_bus_message_new_method_return(m, &reply);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to create new method return: %s", __func__, strerror(-r));
        return r;
    }

    r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "{sa{sv}}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to open container: %s", __func__, strerror(-r));
        goto error_label;
    }

    for(auto it = pp_config->pp_elements_.begin(); it != pp_config->pp_elements_.end(); it++) {
        r = append_pp_element(it->second, reply);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to fill element info: %s", __func__, strerror(-r));
            goto error_label;
        }
    }

    r = sd_bus_message_close_container(reply);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to close container: %s", __func__, strerror(-r));
        goto error_label;
    }

    r = sd_bus_send(pp_config->dbus_conn_, reply, NULL);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to send msg: %s", __func__, strerror(-r));
    }
error_label:
    if (NULL != reply) {
        sd_bus_message_unref(reply);
    }

    return r;
}

int PPConfig::method_pp_element_info(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    PPConfig *pp_config = static_cast<PPConfig *>(userdata);
    const char *elem_name = NULL;

    int r = sd_bus_message_read(m, "s", &elem_name);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to read msg: %s", __func__, strerror(-r));
        return r;
    }
    ADK_LOG_INFO(LOGTAG "%s PP element name: %s", __func__, elem_name);
    std::string elem_string = std::string(elem_name);
    auto iter = pp_config->pp_elements_.find(elem_string);
    if (iter == pp_config->pp_elements_.end()) {
        ADK_LOG_ERROR(LOGTAG "%s PP element %s not supported", __func__, elem_name);
        return sd_bus_error_set(ret_error, SD_BUS_ERROR_NOT_SUPPORTED, "given pp element is not supported");
    }

    sd_bus_message *reply = NULL;
    r = sd_bus_message_new_method_return(m, &reply);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to create new method return: %s", __func__, strerror(-r));
        return r;
    }

    r = append_pp_element_info(iter->second, reply);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to fill element info: %s", __func__, strerror(-r));
        goto error_label;
    }

    r = sd_bus_send(pp_config->dbus_conn_, reply, NULL);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to send msg: %s", __func__, strerror(-r));
    }
error_label:
    if (NULL != reply) {
        sd_bus_message_unref(reply);
    }

    return r;
}

static int append_pp_topology_info(PPTopology info, sd_bus_message *m) {
    int r = sd_bus_message_open_container(m, SD_BUS_TYPE_ARRAY, "{sa{sv}}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to open container: %s", __func__, strerror(-r));
        goto error_label;
    }

    for (auto iter = info.elements.begin(); iter != info.elements.end(); ++iter) {
        r = append_pp_element(*iter, m);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to fill PP element info: %s", __func__, strerror(-r));
            goto error_label;
        }
    }

    r = sd_bus_message_close_container(m);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to close container: %s", __func__, strerror(-r));
        goto error_label;
    }

error_label:
    return r;
}

static int append_pp_topology(PPTopology info, sd_bus_message *m) {
    int r = sd_bus_message_open_container(m, SD_BUS_TYPE_DICT_ENTRY, "sa{sa{sv}}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to open container: %s", __func__, strerror(-r));
        goto error_label;
    }

    r = sd_bus_message_append(m, "s", (info.codec).c_str());
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to append codec : %s", __func__, strerror(-r));
        goto error_label;
    }

    r = append_pp_topology_info(info, m);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to fill element info: %s", __func__, strerror(-r));
        goto error_label;
    }

    r = sd_bus_message_close_container(m);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to close container: %s", __func__, strerror(-r));
        goto error_label;
    }

error_label:
    return r;
}

int PPConfig::method_pp_topology_list(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    PPConfig *pp_config = static_cast<PPConfig *>(userdata);

    sd_bus_message *reply = NULL;
    int r = sd_bus_message_new_method_return(m, &reply);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to create new method return: %s", __func__, strerror(-r));
        return r;
    }

    r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "{sa{sa{sv}}}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to open container: %s", __func__, strerror(-r));
        goto error_label;
    }

    for(auto it = pp_config->pp_topologies_.begin(); it != pp_config->pp_topologies_.end(); ++it) {
        r = append_pp_topology(it->second, reply);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "%s Failed to fill topology info: %s", __func__, strerror(-r));
            goto error_label;
        }
    }

    r = sd_bus_message_close_container(reply);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to close container: %s", __func__, strerror(-r));
        goto error_label;
    }

    r = sd_bus_send(pp_config->dbus_conn_, reply, NULL);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to send msg: %s", __func__, strerror(-r));
    }
error_label:
    if (NULL != reply) {
        sd_bus_message_unref(reply);
    }

    return r;
}

int PPConfig::method_pp_topology_info(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    PPConfig *pp_config = static_cast<PPConfig *>(userdata);
    const char *codec_name = NULL;

    /* Read input codec name */
    int r = sd_bus_message_read(m, "s", &codec_name);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to read msg: %s", __func__, strerror(-r));
        return r;
    }
    ADK_LOG_INFO(LOGTAG "%s codec name: %s", __func__, codec_name);

    /* Check if provided codec had any topology or not */
    std::string codec_string = std::string(codec_name);
    auto iter = pp_config->pp_topologies_.find(codec_string);
    if (iter == pp_config->pp_topologies_.end()) {
        ADK_LOG_ERROR(LOGTAG "%s No topology available for given codec %s", __func__, codec_name);
        return sd_bus_error_set(ret_error, SD_BUS_ERROR_NOT_SUPPORTED, "topology is not configured for given codec");
    }

    /* Given codec had a topology, return topology details */
    sd_bus_message *reply = NULL;
    r = sd_bus_message_new_method_return(m, &reply);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to create new method return: %s", __func__, strerror(-r));
        return r;
    }

    r = append_pp_topology_info(iter->second, reply);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to fill element info: %s", __func__, strerror(-r));
        goto error_label;
    }

    r = sd_bus_send(pp_config->dbus_conn_, reply, NULL);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to send msg: %s", __func__, strerror(-r));
    }
error_label:
    if (NULL != reply) {
        sd_bus_message_unref(reply);
    }

    return r;
}

void PPConfig::DbusInit() {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    /* Read from DB */
    dbus_conn_ = static_cast<sd_bus *>(audio_manager_.GetDBusConnection(adk::audiomanager::DBusConnectionType::SESSION_BUS));
    session_bus_mtx_ = static_cast<std::mutex *>(audio_manager_.GetDBusProcessThreadMutex(adk::audiomanager::DBusConnectionType::SESSION_BUS));
    /* TODO :: need to check for validity of dbus_conn_ & session_bus_mtx_ */

    // The vtable implements com.qualcomm.qti.adk.audiomanager.ppconfiguration interface
    static const sd_bus_vtable dbus_vtable[] = {
        SD_BUS_VTABLE_START(0),
        //PP element related
        SD_BUS_METHOD(DBUS_PROP_AVAILABLE_PP_ELEMENTS, NULL, "a{sa{sv}}", PPConfig::method_pp_elements_list, 0),
        SD_BUS_METHOD(DBUS_PROP_GET_PP_ELEMENT, "s", "a{sv}", PPConfig::method_pp_element_info, 0),
        //PP topology related
        SD_BUS_METHOD(DBUS_PROP_AVAILABLE_PP_TOPOLOGIES, NULL, "a{sa{sa{sv}}}", PPConfig::method_pp_topology_list, 0),
        SD_BUS_METHOD(DBUS_PROP_GET_PP_TOPOLOGY, "s", "a{sa{sv}}", PPConfig::method_pp_topology_info, 0),
        SD_BUS_VTABLE_END};

    int r = sd_bus_add_object_vtable(dbus_conn_,
                    NULL,
                    DBUS_OBJ_PATH,  // object path
                    DBUS_IF_NAME,   // interface name
                    dbus_vtable,
                    this);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "VTable creation failed on session bus and %d and %s", r, strerror(-r));
        return;
    }
    ADK_LOG_INFO(LOGTAG "VTable creation success");

    r = sd_bus_emit_object_added(dbus_conn_, DBUS_OBJ_PATH);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "object manager failed to signal new path %s: %d - %s",
                DBUS_OBJ_PATH, -r, strerror(-r));
    }
    ADK_LOG_INFO(LOGTAG "Signal new object path successful");
}

bool PPConfig::IsPPElementValid(PPElement info) {
    bool ret = true;

    /* element name is a must */
    if (info.name.empty()) {
        ret = false;
    }

    /* If element type is DSP, then topology id is a must */
    if ((info.type == ProcessorType::DSP) && (info.topology_id.empty())) {
        ret = false;
    }
    return ret;
}

bool PPConfig::IsPPElementSupported(std::string name) {
    bool ret = false;

    auto it = pp_elements_.find(name);
    if (it != pp_elements_.end()) {
            ret = true;
    }
    return ret;
}

std::list<PPElement> PPConfig::GetPPElementsFromString(std::string element_list) {
    std::list<PPElement> elem_list;
    std::string sub_str;
    std::istringstream string_stream(element_list);
    while (getline(string_stream, sub_str, ',')) {
        auto it = pp_elements_.find(sub_str);
        if (it != pp_elements_.end()) {
            elem_list.push_back(it->second);
        } else {
            ADK_LOG_ERROR(LOGTAG "PP element %s is not supported", sub_str.c_str());
            elem_list.clear();
            break;
        }
    }
    return elem_list;
}

bool PPConfig::IsPPTopologyValid(PPTopology info) {
    bool ret = true;

    /* codec is a must */
    if (info.codec.empty() || info.codec == "invalid") {
        ret = false;
    }

    return ret;
}

void PPConfig::SetPropertiesFromDB() {
    ADK_LOG_INFO(LOGTAG "SetPropertiesFromDB");

    // Get supported PP elements from DB
    int count = 0;
    if (!audio_manager_.Load(kPPElementListCount, &count)) {
        ADK_LOG_ERROR(LOGTAG "Failed to load no: of pp elements from db");
    }

    /* Read PP elements info */
    for (int i=0; i < count; i++) {
        PPElement info;
        info.name = {};
        info.type = ProcessorType::ARM;
        info.topology_id = {};
        /* Read name */
        std::string db_str = kPPElementInfoPrefix + std::to_string(i) + "." + kPPElementInfoName;
        if (!audio_manager_.Load(db_str.c_str(), &(info.name))) {
            ADK_LOG_ERROR(LOGTAG "For index %d, failed to load element name from db", i);
        }

        /* Read type */
        db_str = kPPElementInfoPrefix + std::to_string(i) + "." + kPPElementInfoType;
        std::string type_str;
        int ret = audio_manager_.Load(db_str.c_str(), &type_str);
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "For index %d, failed to load element type from db", i);
        } else {
            if (type_str == "DSP") {
                info.type = ProcessorType::DSP;
            } else if (type_str == "ARM") {
                info.type = ProcessorType::ARM;
            }
        }

        /* If required, read topology id */
        if (info.type == ProcessorType::DSP) {
            db_str = kPPElementInfoPrefix + std::to_string(i) + "." + kPPElementInfoTopologyId;
            if (!audio_manager_.Load(db_str.c_str(), &(info.topology_id))) {
                ADK_LOG_ERROR(LOGTAG "For index %d, failed to load element topology id from db", i);
            }
        }

        if (IsPPElementValid(info)) {
            pp_elements_.emplace(info.name, info);
            ADK_LOG_INFO(LOGTAG "pp element %s is succesfully loaded from db", info.name.c_str());
        } else {
            /* If PP element is invalid, then ignore it */
            ADK_LOG_ERROR(LOGTAG "For index %d, invalid pp element information from db", i);
        }
    }

    if (pp_elements_.size() != count) {
        ADK_LOG_ERROR(LOGTAG "db had %d pp elements, but loaded only %d pp elements", count, pp_elements_.size());
    } else {
        ADK_LOG_INFO(LOGTAG "Successfully loaded %d pp elements from db", count);
    }

    // Get supported PP topology information from DB
    count = 0;
    if (!audio_manager_.Load(kPPTopologyListCount, &count)) {
        ADK_LOG_ERROR(LOGTAG "Failed to load no: of pp topologies from db");
    }

    /* Read PP topology info */
    for (int i=0; i < count; i++) {
        PPTopology info;
        info.codec = {};

        /* Read codec */
        std::string db_str = kPPTopologyInfoPrefix + std::to_string(i) + "." + kPPTopologyInfoCodec;
        if (!audio_manager_.Load(db_str.c_str(), &(info.codec))) {
            ADK_LOG_ERROR(LOGTAG "For index %d, failed to load codec from db", i);
        }

        if (IsPPTopologyValid(info)) {
            /* Read element list */
            db_str = kPPTopologyInfoPrefix + std::to_string(i) + "." + kPPTopologyInfoElementList;
            std::string str_val = {};
            if (!audio_manager_.Load(db_str.c_str(), &str_val)) {
                ADK_LOG_ERROR(LOGTAG "For index %d, failed to load element list from db", i);
            }
            info.elements = GetPPElementsFromString(str_val);
            if (info.elements.size() == 0) {
                ADK_LOG_ERROR(LOGTAG "For codec %s, PP elements list is not available", info.codec.c_str());
            }
            pp_topologies_.emplace(info.codec, info);
        }
    }

    if (pp_topologies_.size() != count) {
        ADK_LOG_ERROR(LOGTAG "db had %d pp topologies, but loaded only %d topologies", count, pp_topologies_.size());
    } else {
        ADK_LOG_INFO(LOGTAG "Successfully loaded %d pp topologies from db", count);
    }
}

PPConfig::~PPConfig() = default;
