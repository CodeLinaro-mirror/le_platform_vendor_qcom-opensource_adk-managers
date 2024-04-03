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

/*************************************************************
 *  @file    livesource-service-sdbus.cc
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#include <poll.h>
#include <sys/eventfd.h>
#include <unistd.h>
#include "livesource-service.h"
#include <algorithm>

static constexpr const char kAMServiceName[] = "com.qualcomm.qti.adk.audiomanager";
static constexpr const char kDeviceControllerObjectPath[] =
    "/com/qualcomm/qti/adk/audiomanager/device_controller";
static constexpr const char kDeviceControllerInterface[] =
    "com.qualcomm.qti.adk.audiomanager.device_controller";

static constexpr const char kSourceInterfaceAddedMatch[] =
     "type='signal',"
     "sender='com.qualcomm.qti.adk.audiomanager',"
     "interface='org.freedesktop.DBus.ObjectManager',"
     "member='InterfacesAdded'";

static constexpr const char kSourceDeviceAddedMatch[] =
     "type='signal',"
     "path='/com/qualcomm/qti/adk/audiomanager/device_controller',"
     "interface='com.qualcomm.qti.adk.audiomanager.device_controller',"
     "member='PASourceDeviceAdded'";

static constexpr const char kSourceDeviceUpdatedMatch[] =
     "type='signal',"
     "path='/com/qualcomm/qti/adk/audiomanager/device_controller',"
     "interface='com.qualcomm.qti.adk.audiomanager.device_controller',"
     "member='PASourceDeviceUpdated'";

static constexpr const char kSourceDeviceRemovedMatch[] =
     "type='signal',"
     "path='/com/qualcomm/qti/adk/audiomanager/device_controller',"
     "interface='com.qualcomm.qti.adk.audiomanager.device_controller',"
     "member='PASourceDeviceRemoved'";

namespace adk {
namespace livesourceservice {

std::string SdBusGetObjPath(sd_bus_message *msg) {
    const char *s;
    if (sd_bus_message_read(msg, dbus_type_to_str<SD_BUS_TYPE_OBJECT_PATH>::value, &s) < 0) {
        return {};
    }
    return std::string{s};
}

std::string SdBusGetString(sd_bus_message *msg) {
    char *s;
    if (sd_bus_message_read_basic(msg, SD_BUS_TYPE_STRING, &s) < 0) {
        return {};
    }
    return std::string{s};
}

uint8_t SdBusGetUint8(sd_bus_message *msg) {
    uint8_t i = 0;
    sd_bus_message_read_basic(msg, SD_BUS_TYPE_BYTE, &i);
    return i;
}

uint32_t SdBusGetUint32(sd_bus_message *msg) {
    uint32_t i = 0;
    sd_bus_message_read_basic(msg, SD_BUS_TYPE_UINT32, &i);
    return i;
}

uint64_t SdBusGetUint64(sd_bus_message *msg) {
    uint64_t i = 0;
    sd_bus_message_read_basic(msg, SD_BUS_TYPE_UINT64, &i);
    return i;
}

std::string SdBusGetStringFromVariant(sd_bus_message *msg) {
    int r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_VARIANT,
        dbus_type_to_str<SD_BUS_TYPE_STRING>::value);

    if (r < 0) {
        return {};
    }
    std::string s = SdBusGetString(msg);
    sd_bus_message_exit_container(msg);
    return s;
}

uint32_t SdBusGetUint32FromVariant(sd_bus_message *msg) {
    int r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_VARIANT,
        dbus_type_to_str<SD_BUS_TYPE_UINT32>::value);
    if (r < 0) {
        return 0;
    }
    uint32_t i = SdBusGetUint32(msg);
    sd_bus_message_exit_container(msg);
    return i;
}

uint64_t SdBusGetUint64FromVariant(sd_bus_message *msg) {
    int r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_VARIANT,
            dbus_type_to_str<SD_BUS_TYPE_UINT64>::value);
    if (r < 0) {
        return 0;
    }
    uint64_t i = SdBusGetUint64(msg);
    sd_bus_message_exit_container(msg);
    return i;
}

uint8_t SdBusGetByteFromVariant(sd_bus_message *msg) {
    int r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_VARIANT,
        dbus_type_to_str<SD_BUS_TYPE_BYTE>::value);

    uint8_t i = SdBusGetUint8(msg);
    sd_bus_message_exit_container(msg);
    return i;
}

std::vector<std::string> SdBusGetVectorOfStringsFromVariant(sd_bus_message *msg) {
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

struct LiveSourceServiceDBus::Private {
    explicit Private(adk::livesourceservice::LiveSourceService *lss)
    :livesource_service {lss}
    {}

    int thread_stop_fd = -1;
    std::thread dbus_thread;
    sd_bus *sdbus_connection = nullptr;
    sd_bus_slot *interface_added_slot = nullptr;
    sd_bus_slot *source_added_slot = nullptr;
    sd_bus_slot *source_removed_slot = nullptr;
    sd_bus_slot *source_updated_slot = nullptr;
    adk::livesourceservice::LiveSourceService *livesource_service;

};

std::vector<format_info_t> ProcessFormatInfo(sd_bus_message *msg) {
    std::vector<format_info_t> sup_formats;
    format_info_t format_info;

    int r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_VARIANT,
        dbus_type_to_str<SD_BUS_TYPE_ARRAY, SD_BUS_TYPE_DICT_ENTRY_BEGIN, SD_BUS_TYPE_STRING,
        SD_BUS_TYPE_VARIANT, SD_BUS_TYPE_DICT_ENTRY_END>::value);
    if (r < 0) {
        ADK_LOG_ERROR("parsing variant array err: %d - %s", -r, strerror(-r));
        return sup_formats;
    }

    r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_ARRAY,
        dbus_type_to_str<SD_BUS_TYPE_DICT_ENTRY_BEGIN, SD_BUS_TYPE_STRING,
        SD_BUS_TYPE_VARIANT, SD_BUS_TYPE_DICT_ENTRY_END>::value);
    if (r < 0) {
        ADK_LOG_ERROR("parsing array dict : %d - %s", -r, strerror(-r));
        sd_bus_message_exit_container(msg);  // exit variant container
        return sup_formats;
    }

    for (;;) {
        r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_DICT_ENTRY,
            dbus_type_to_str<SD_BUS_TYPE_STRING, SD_BUS_TYPE_VARIANT>::value);

        // Parse error
        if (r < 0) {
            ADK_LOG_ERROR("parsing dict entry err: %d - %s", -r, strerror(-r));
            break;
        }

        // end of array
        if (r == 0) {
            break;
        }

        std::string key = SdBusGetString(msg);
        format_info.encoding_format_ = key;
        format_info.format_proplist_ = SdBusGetStringFromVariant(msg);
        ADK_LOG_DEBUG("%s format:%s Proplist: %s", __func__, key.c_str(), format_info.format_proplist_.c_str());
        sup_formats.push_back(format_info);
        sd_bus_message_exit_container(msg);  // exit dict entry
    }
    sd_bus_message_exit_container(msg);  // exit array container
    sd_bus_message_exit_container(msg);  // exit variant container

    return sup_formats;
}

PADeviceSampleSpec_t ProcessPASourceSampleSpec(sd_bus_message *msg) {
    PADeviceSampleSpec_t pa_spec;

    int r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_VARIANT,
        dbus_type_to_str<SD_BUS_TYPE_ARRAY, SD_BUS_TYPE_DICT_ENTRY_BEGIN, SD_BUS_TYPE_STRING,
        SD_BUS_TYPE_VARIANT, SD_BUS_TYPE_DICT_ENTRY_END>::value);
    if (r < 0) {
        ADK_LOG_ERROR("parsing variant array err: %d - %s", -r, strerror(-r));
        return pa_spec;
    }

    r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_ARRAY,
        dbus_type_to_str<SD_BUS_TYPE_DICT_ENTRY_BEGIN, SD_BUS_TYPE_STRING,
        SD_BUS_TYPE_VARIANT, SD_BUS_TYPE_DICT_ENTRY_END>::value);
    if (r < 0) {
        ADK_LOG_ERROR("parsing array dict : %d - %s", -r, strerror(-r));
        sd_bus_message_exit_container(msg);  // exit variant container
        return pa_spec;
    }

    for (;;) {
        r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_DICT_ENTRY,
            dbus_type_to_str<SD_BUS_TYPE_STRING, SD_BUS_TYPE_VARIANT>::value);

        // Parse error
        if (r < 0) {
            ADK_LOG_ERROR("parsing dict entry err: %d - %s", -r, strerror(-r));
            break;
        }

        // end of array
        if (r == 0) {
            break;
        }

        std::string key = SdBusGetString(msg);
        if (key == "Format") {
            pa_spec.format_ = SdBusGetStringFromVariant(msg);
        } else if (key == "Rate") {
            pa_spec.rate_ = SdBusGetUint32FromVariant(msg);
        } else if (key == "Channels") {
            pa_spec.channels_ = SdBusGetByteFromVariant(msg);
        } else {
            sd_bus_message_skip(msg, dbus_type_to_str<SD_BUS_TYPE_VARIANT>::value);
        }
        sd_bus_message_exit_container(msg);  // exit dict entry
    }
    sd_bus_message_exit_container(msg);  // exit array container
    sd_bus_message_exit_container(msg);  // exit variant container

    return pa_spec;
}

PASourceDeviceInfo_t ProcessSourceDeviceInfo(sd_bus_message *msg) {
    PASourceDeviceInfo_t pa_si;

    int r = sd_bus_message_has_signature(msg, dbus_type_to_str<SD_BUS_TYPE_STRING,
            SD_BUS_TYPE_ARRAY, SD_BUS_TYPE_DICT_ENTRY_BEGIN, SD_BUS_TYPE_STRING,
            SD_BUS_TYPE_VARIANT, SD_BUS_TYPE_DICT_ENTRY_END>::value);
    if (r < 0) {
        ADK_LOG_ERROR("Signature mismatch err: %d - %s", -r, strerror(-r));
        return pa_si;
    }

    pa_si.name_ = SdBusGetString(msg);

    r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_ARRAY,
        dbus_type_to_str<SD_BUS_TYPE_DICT_ENTRY_BEGIN, SD_BUS_TYPE_STRING,
        SD_BUS_TYPE_VARIANT, SD_BUS_TYPE_DICT_ENTRY_END>::value);
    if (r < 0) {
        ADK_LOG_ERROR("parsing err: %d - %s", -r, strerror(-r));
        return pa_si;
    }

    for (;;) {
        r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_DICT_ENTRY,
            dbus_type_to_str<SD_BUS_TYPE_STRING, SD_BUS_TYPE_VARIANT>::value);

        // Parse error
        if (r < 0) {
            ADK_LOG_ERROR("parsing err: %d - %s", -r, strerror(-r));
            break;
        }

        // end of array
        if (r == 0) {
            break;
        }

        std::string key = SdBusGetString(msg);
        if (key == "Id") {
            pa_si.id_ = SdBusGetUint32FromVariant(msg);
        } else if (key == "SampleSpec") {
            pa_si.sample_spec_ = ProcessPASourceSampleSpec(msg);
        } else if (key == "SupportedEncoding") {
            pa_si.supported_formats_ = ProcessFormatInfo(msg);
        } else if (key == "Channels") {
            pa_si.channels_ = SdBusGetByteFromVariant(msg);
        } else if (key == "ChannelMap") {
            pa_si.channel_map_ = SdBusGetVectorOfStringsFromVariant(msg);
        } else if (key == "BufferSize") {
            pa_si.buffer_size_ = SdBusGetUint64FromVariant(msg);
        } else {
            sd_bus_message_skip(msg, dbus_type_to_str<SD_BUS_TYPE_VARIANT>::value);
        }
        sd_bus_message_exit_container(msg);  // exit dict entry
    }
    sd_bus_message_exit_container(msg);  // exit array container
    return pa_si;
}

int LiveSourceServiceDBus::SourceInterfaceAddedCb(
    sd_bus_message *msg, void *userdata, sd_bus_error *err) {
    LiveSourceServiceDBus *lssdbus = static_cast<LiveSourceServiceDBus *>(userdata);

    std::string object_path = SdBusGetObjPath(msg);
    if (object_path == kDeviceControllerObjectPath) {
        /* Possible restart of device monitor, just reset all device information */
        lssdbus->priv_->livesource_service->ResetDeviceInfo();
        lssdbus->priv_->livesource_service->InitDeviceInfo();
    }

    return 0;
}

int LiveSourceServiceDBus::SourceDeviceAddedCb(
    sd_bus_message *msg, void *userdata, sd_bus_error *err) {
    LiveSourceServiceDBus *lssdbus = static_cast<LiveSourceServiceDBus *>(userdata);

    PASourceDeviceInfo_t pa_si = ProcessSourceDeviceInfo(msg);
    lssdbus->priv_->livesource_service->AddSourceDevice(pa_si);

    return 0;
}

int LiveSourceServiceDBus::SourceDeviceUpdatedCb(
    sd_bus_message *msg, void *userdata, sd_bus_error *err) {
    LiveSourceServiceDBus *lssdbus = static_cast<LiveSourceServiceDBus *>(userdata);

    PASourceDeviceInfo_t pa_si = ProcessSourceDeviceInfo(msg);
    lssdbus->priv_->livesource_service->UpdateSourceDevice(pa_si);

    return 0;
}

int LiveSourceServiceDBus::SourceDeviceRemovedCb(
    sd_bus_message *msg, void *userdata, sd_bus_error *err) {
    LiveSourceServiceDBus *lssdbus = static_cast<LiveSourceServiceDBus *>(userdata);

    int r = sd_bus_message_has_signature(msg, dbus_type_to_str<SD_BUS_TYPE_UINT32>::value);
    if (r < 0) {
        ADK_LOG_ERROR("Signature mismatch err: %d - %s", -r, strerror(-r));
        return r;
    }

    uint32_t device_id = SdBusGetUint32(msg);
    lssdbus->priv_->livesource_service->RemoveSourceDevice(device_id);

    return 0;
}

static void ProcessRequest(LiveSourceServiceDBus *lss_dbus) {
    ADK_LOG_DEBUG("Enter %s", __func__);
    struct pollfd fds_[2];

    fds_[0].fd = lss_dbus->priv_->thread_stop_fd;
    fds_[0].events = POLLIN;

    fds_[1].fd = sd_bus_get_fd(lss_dbus->priv_->sdbus_connection);
    fds_[1].events = POLLIN;

    for (;;) {
        /* Process requests */
        int r = sd_bus_process(lss_dbus->priv_->sdbus_connection, NULL);
        if (r < 0) {
            ADK_LOG_ERROR("Failed to process bus: %s", strerror(-r));
        }

        /* we processed a request, try to process another one, right-away */
        if (r > 0) {
            continue;
        }

        /// Wait for the next request to process
        poll(fds_, 2, -1);
        if (fds_[0].revents & POLLIN) {
            ADK_LOG_DEBUG("Stop triggered, exiting process system bus");
            break;
        }
    }
    ADK_LOG_DEBUG("Exit %s", __func__);
}

LiveSourceServiceDBus::LiveSourceServiceDBus(adk::livesourceservice::LiveSourceService *lss) {
    priv_ = std::make_shared<Private>(lss);
}

void *LiveSourceServiceDBus::GetDBusConnection() {
    return priv_->sdbus_connection;
}

void *LiveSourceServiceDBus::GetDBusThreadContext() {
    return nullptr;
}

void LiveSourceServiceDBus::ProcessDBusRequest() {
    ADK_LOG_DEBUG("Enter %s", __func__);
    priv_->dbus_thread = std::thread(ProcessRequest, this);
    ADK_LOG_DEBUG("Exit %s", __func__);
}

int LiveSourceServiceDBus::PropertyGetAvailableSources(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    LiveSourceServiceDBus *lssdbus = static_cast<LiveSourceServiceDBus *>(userdata);

    if (lssdbus == nullptr) {
        ADK_LOG_ERROR("Userdata is null");
        return 0;
    }

    int r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY,
            dbus_type_to_str<SD_BUS_TYPE_STRING>::value);
    if (r < 0)
        return r;

    std::list<std::string> sources = lssdbus->priv_->livesource_service->GetSupportedSources();
    for (std::string &source: sources) {
        r = sd_bus_message_append_basic(reply, SD_BUS_TYPE_STRING, source.c_str());
        if (r < 0)
            return r;
    }

    r = sd_bus_message_close_container(reply);
   return r;
}

int LiveSourceServiceDBus::PropertyGetSelectedSource(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    LiveSourceServiceDBus *lssdbus = static_cast<LiveSourceServiceDBus *>(userdata);

    if (lssdbus == nullptr) {
        ADK_LOG_ERROR("Userdata is null");
        return 0;
    }

    return sd_bus_message_append(reply, dbus_type_to_str<SD_BUS_TYPE_STRING>::value,
                lssdbus->priv_->livesource_service->GetCurrentSourceType().c_str());
}

int LiveSourceServiceDBus::SetSelectedSource(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error) {
    LiveSourceServiceDBus *lssdbus = static_cast<LiveSourceServiceDBus *>(userdata);

    if (lssdbus == nullptr) {
        ADK_LOG_ERROR("Userdata is null");
        return 0;
    }

    const char *source_type = NULL;
    int r = sd_bus_message_read(m, dbus_type_to_str<SD_BUS_TYPE_STRING>::value, &source_type);
    if (r < 0) {
        ADK_LOG_ERROR("%s Failed to read msg: %s", __func__, strerror(-r));
        return r;
    }

    lssdbus->priv_->livesource_service->SetCurrentSourceType(source_type);

    sd_bus_emit_properties_changed(lssdbus->priv_->sdbus_connection,
            kLivesourceServiceDBusObjPath,
            kLivesourceServiceDBusIfName,
            kLivesourcePropGetCurrentSource, NULL);

    return sd_bus_reply_method_return(m, NULL);
}

void LiveSourceServiceDBus::StartDeviceMonitoring() {
    ADK_LOG_DEBUG("Enter %s", __func__);

    //vtable implements com.qualcomm.qti.adk.audiomanager.loopback-controller interface
    static const sd_bus_vtable dbus_vtable[] = {
        SD_BUS_VTABLE_START(0),
        SD_BUS_METHOD(kLivesourceMethodSetCurrentSource,
            (dbus_type_to_str<SD_BUS_TYPE_STRING>::value), nullptr,
            LiveSourceServiceDBus::SetSelectedSource, 0),
        SD_BUS_PROPERTY(kLivesourcePropAvailableSources,
            (dbus_type_to_str<SD_BUS_TYPE_ARRAY, SD_BUS_TYPE_STRING>::value),
            LiveSourceServiceDBus::PropertyGetAvailableSources, 0,
            SD_BUS_VTABLE_PROPERTY_CONST),
        SD_BUS_PROPERTY(kLivesourcePropGetCurrentSource,
            (dbus_type_to_str<SD_BUS_TYPE_STRING>::value),
            LiveSourceServiceDBus::PropertyGetSelectedSource, 0,
            SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
        SD_BUS_VTABLE_END};
    int r = sd_bus_add_object_vtable(priv_->sdbus_connection,
            NULL,
            kLivesourceServiceDBusObjPath,
            kLivesourceServiceDBusIfName,
            dbus_vtable,
            this);
    if (r < 0) {
        ADK_LOG_ERROR("VTable creation failed: %d and %s", r, strerror(-r));
    } else {
        r = sd_bus_emit_object_added(priv_->sdbus_connection, kLivesourceServiceDBusObjPath);
        if (r < 0) {
            ADK_LOG_ERROR("object added emit signal for %s failed: %d and %s",
                    kLivesourceServiceDBusObjPath, r, strerror(-r));
        }
    }

    r = sd_bus_add_match(priv_->sdbus_connection, &(priv_->interface_added_slot),
            kSourceInterfaceAddedMatch, LiveSourceServiceDBus::SourceInterfaceAddedCb, this);
    if (r < 0) {
        ADK_LOG_ERROR("Listener for interface added failed: %d - %s", -r, strerror(-r));
    }

    r = sd_bus_add_match(priv_->sdbus_connection, &(priv_->source_added_slot),
            kSourceDeviceAddedMatch, LiveSourceServiceDBus::SourceDeviceAddedCb, this);
    if (r < 0) {
        ADK_LOG_ERROR("Listener for SourceDeviceAdded failed: %d - %s", -r, strerror(-r));
    }

    r = sd_bus_add_match(priv_->sdbus_connection, &(priv_->source_updated_slot),
            kSourceDeviceUpdatedMatch, LiveSourceServiceDBus::SourceDeviceUpdatedCb, this);
    if (r < 0) {
        ADK_LOG_ERROR("Listener for SourceDeviceUpdated failed: %d - %s", -r, strerror(-r));
    }

    r = sd_bus_add_match(priv_->sdbus_connection, &(priv_->source_removed_slot),
            kSourceDeviceRemovedMatch, LiveSourceServiceDBus::SourceDeviceRemovedCb, this);
    if (r < 0) {
        ADK_LOG_ERROR("Listener for SourceDeviceRemoved failed: %d - %s", -r, strerror(-r));
    }
    ADK_LOG_DEBUG("Exit %s", __func__);
}

void LiveSourceServiceDBus::StopDeviceMonitoring() {
    ADK_LOG_DEBUG("Enter %s", __func__);

    if (priv_->interface_added_slot) {
        sd_bus_slot_unref(priv_->interface_added_slot);
        priv_->interface_added_slot = nullptr;
    }

    if (priv_->source_added_slot) {
        sd_bus_slot_unref(priv_->source_added_slot);
        priv_->source_added_slot = nullptr;
    }

    if (priv_->source_updated_slot) {
        sd_bus_slot_unref(priv_->source_updated_slot);
        priv_->source_updated_slot = nullptr;
    }

    if (priv_->source_removed_slot) {
        sd_bus_slot_unref(priv_->source_removed_slot);
        priv_->source_removed_slot = nullptr;
    }

    ADK_LOG_DEBUG("Exit %s", __func__);
}

std::map<std::string, uint32_t> LiveSourceServiceDBus::GetCurrentDevicesList() {
    ADK_LOG_DEBUG("Enter %s", __func__);

    std::map<std::string, uint32_t> devices_list;

    /* read current sources list */
    sd_bus_message *msg = NULL;
    int r = sd_bus_call_method(priv_->sdbus_connection,
                    kAMServiceName, kDeviceControllerObjectPath,
                    kDeviceControllerInterface,
                    "GetPASourcesList",
                    NULL,
                    &msg,
                    NULL);
    if (r < 0) {
        ADK_LOG_ERROR("GetPASourcesList failed : %d - %s", -r, strerror(-r));
        return devices_list;
    }

    r = sd_bus_message_has_signature(msg, dbus_type_to_str<SD_BUS_TYPE_STRING, SD_BUS_TYPE_ARRAY,
        SD_BUS_TYPE_DICT_ENTRY_BEGIN, SD_BUS_TYPE_STRING, SD_BUS_TYPE_UINT32,
        SD_BUS_TYPE_DICT_ENTRY_END>::value);
    if (r < 0) {
        ADK_LOG_ERROR("Signature mismatch err: %d - %s", -r, strerror(-r));
        return devices_list;
    }

    r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_ARRAY,
        dbus_type_to_str<SD_BUS_TYPE_DICT_ENTRY_BEGIN, SD_BUS_TYPE_STRING,
        SD_BUS_TYPE_UINT32, SD_BUS_TYPE_DICT_ENTRY_END>::value);
    if (r < 0) {
        ADK_LOG_ERROR("parsing err: %d - %s", -r, strerror(-r));
        return devices_list;
    }

    for (;;) {
        r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_DICT_ENTRY,
            dbus_type_to_str<SD_BUS_TYPE_STRING, SD_BUS_TYPE_UINT32>::value);

        // Parse error
        if (r < 0) {
            ADK_LOG_ERROR("parsing err: %d - %s", -r, strerror(-r));
            devices_list.clear();
            break;
        }

        // end of array
        if (r == 0) {
            break;
        }

        std::string device_name = SdBusGetString(msg);
        uint32_t device_id = SdBusGetUint32(msg);
        devices_list.insert(std::map<std::string, uint32_t>::value_type(device_name, device_id));
        sd_bus_message_exit_container(msg);  // exit dict entry
    }
    sd_bus_message_exit_container(msg);  // exit array container
    sd_bus_message_unref(msg);

    ADK_LOG_DEBUG("Exit %s", __func__);
    return devices_list;
}

PASourceDeviceInfo_t LiveSourceServiceDBus::GetCurrentDeviceInfo(std::string device_name,
                                                                 int *error) {
    PASourceDeviceInfo_t pa_si;

    /* read current sources list */
    sd_bus_message *m = NULL;
    int r = sd_bus_call_method(priv_->sdbus_connection,
                    kAMServiceName, kDeviceControllerObjectPath,
                    kDeviceControllerInterface,
                    "GetPASourceDeviceInfo",
                    NULL,
                    &m,
                    dbus_type_to_str<SD_BUS_TYPE_STRING>::value,
                    device_name.c_str());
    if (r < 0) {
        ADK_LOG_ERROR("GetPASourceDeviceInfo failed : %d - %s", -r, strerror(-r));
    } else {
        pa_si = ProcessSourceDeviceInfo(m);
    }
    sd_bus_message_unref(m);

    *error = r;
    return pa_si;
}

bool LiveSourceServiceDBus::IsAudioManagerAvailable() {
    char **names = NULL;
    bool ret = false;

    /* read current list of available services */
    int r = sd_bus_list_names(priv_->sdbus_connection,
                    &names, NULL);
    if (r < 0) {
        ADK_LOG_ERROR("sd_bus_list_names failed : %d - %s", -r, strerror(-r));
    } else {
        char **temp = names;
        while (*temp) {
            if (strcmp(*temp, kAMServiceName) == 0) {
                ret = true;
            }
            free(*temp);
            temp++;
        }
        free(names);
    }

    ADK_LOG_DEBUG("Audio manager is %s", (ret) ? "available" : "not available");
    return ret;
}

void LiveSourceServiceDBus::InitDecPropMatchTables() {
    DTable ddp_prop_match = {
        {"DualMono", "dual-mono"},
        {"Karaoke", "karaoke"},
        {"CenterDownmixLevel", "center-downmix-level"},
        {"SurroundDownmixLevel", "surround-downmix-level"},
        {"DialogueNormalization", "dialogue-normalization"},
        {"AudioCodingMode", "audio-coding-mode"},
        {"LfeOn", "lfe-on-bsi"},
        {"CustomChMap", "custom-channel-map"},
        {"BitRate", "bit-rate"},
        {"DecSamplFreq", "sample-rate"},
        {"DecChConfig", "channel-config"},
        {"SurroundEx", "surround-ex"},
        {"RemappingScaleFactor", "remapping-scale-factor"}
    };

    DTable mat_prop_match = {
        {"StreamType", "stream-type"},
        {"DecSamplFreq", "sample-rate"},
        {"DecChConfig", "channel-config"},
        {"SourceFormat", "source-format"}
    };

    DTable thd_prop_match = {
        {"GainRequired", "gain"},
        {"RemappingScaleFactor", "remapping-scale-factor"},
        {"FbbCh", "fbb-ch-summary"},
        {"FbaCh", "fba-ch"},
        {"FbaSurroundCh", "fba-surround-ex"},
        {"FbaDialogueNormalization", "fba-dialogue-normalization"},
        {"TrueHdSync", "sync-word"},
        {"DecSamplFreq", "sample-rate"},
        {"DecChConfig", "channel-config"}
    };

    DTable dtsx_prop_match = {
        {"ExtensionMask", "stream-type"},
        {"ProgChMask", "prog-ch-mask"},
        {"SampleRate", "sampling-rate"},
        {"StreamType", "stream-type"},
        {"DialogueControlAvailability", "dialogue-control-availability"},
        {"BitRate", "core-bit-rate"},
        {"EsMatrixFlag", "es-matrix-flag"},
        {"XchFlag", "xch-flag"},
        {"X96Flag", "x96-flag"},
        {"DialogueNormalization", "dialogue-normalization"},
        {"XllSampleRate", "xll-sample-rate"},
        {"RemappingScale", "remapping-scale"},
        {"SoftLimiterScaleFactor", "softlimiter-scale-factor"},
        {"EmbeddedDownMixSelect", "embedded-downmix-select"},
        {"DecodeInfo", "decode-info"},
        {"CoreBitRate", "core-bit-rate"},
        {"BedChannelNum", "bed-channel-num"},
        {"ObjectNum", "object-num"},
        {"AnalogCompensationGain", "getanalogcompgain"},
        {"DrcPercent", "drcpercent"},
        {"DecSamplFreq", "sampling-rate"},
        {"DecChConfig", "spkrout"},
        {"GetT1CCMode", "gett1ccmode"},
        {"GetInputLayout", "getinputlayout"},
        {"GetT1CCState", "gett1ccstate"},
        {"SetT1CCMode", "sett1ccmode"},
        {"extpp_channel_enable", "extpp-channel-enable"},
        {"extpp_basslevel", "extpp-basslevel"},
        {"extpp_dynamics", "extpp-dynamics"},
        {"extpp_speakersize", "extpp-speakersize"},
        {"small_speaker_mask", "small-speaker-mask"},
        {"extpp_basslevel", "extpp-basslevel"},
        {"BitWidth", "bitwidth"},
        {"spkrout", "spkrout"},
        {"set_dialogcontrol", "setdialogcontrol"},
        {"disable_directmode", "disabledirectmode"},
        {"disable_blindparma", "disableblindparma"},
        {"enable_directmode", "enabledirectmode"},
        {"enable_blindparma", "enableblindparma"},
        {"es_matrix", "es61matrix"},
        {"enable_analog_compensation", "analogcomp"},
        {"set_analogcompmax_usergain", "setanalogcompmaxusergain"},
        {"get_dialogcontrol", "get-dialogcontrol"},
        {"get_directmode", "enabledirectmode"},
        {"get_blindparma", "enableblindparma"}
    };

    DTable dtsx_pro_prop_match = {
        {"Nodialnorm", "nodialnorm"},
        {"Getdialnormdb", "getdialnormdb"},
        {"Spkrout", "spkrout"},
        {"Parmafrontsplit2bottom", "parmafrontsplit2bottom"},
        {"Getdrcdb", "getdrcdb"},
        {"Analogcomp", "analogcomp"},
        {"Sett1ccmode", "sett1ccmode"},
        {"Gett1ccstate", "gett1ccstate"},
        {"Gett1ccmode", "gett1ccmode"},
        {"Getparmastatus", "getparmastatus"},
        {"Getanalogcompgain", "getanalogcompgain"},
        {"Drcpercent", "drcpercent"}
    };

    DTable dsd_prop_match = {
    };

    DTable pcm_prop_match = {
        {"PCMZeroSampleLimit", "PCMZeroSampleLimit"},
        {"SamplingRate", "SamplingRate"},
        {"ChConfig", "ChConfig"},
        {"UnknownPCMSampleCount", "UnknownPCMSampleCount"},
        {"DropInitialSamples", "DropInitialSamples"},
    };

    DTable idec_prop_match = {
        {"DecSamplFreq", "DecSamplFreq"},
        {"OutputSamplingFrequency", "OutputSamplingFrequency"},
        {"DecChConfig", "DecChConfig"},
        {"DolbyDirectDecodingEn", "DolbyDirectDecodingEn"},
        {"DetectedFormat", "DetectedFormat"},
        {"PipelineGraphEnable", "PipelineGraphEnable"},
        {"SamplingRate", "SamplingRate"},
        {"ChConfig", "ChConfig"},
        {"DolbyGraph", "DolbyGraph"},
        {"DsdType", "DsdType"},
        {"DualMonoChannelMode", "DualMonoChannelMode"},
        {"PcmSamplingRate", "PcmSamplingRate"},
        {"PcmChConfig", "PcmChConfig"},
        {"EnforcePCM", "EnforcePCM"},
        {"UnknownPCMSampleCount", "UnknownPCMSampleCount"},
        {"DecRestart", "DecRestart"},
        {"DSDPath", "DSDPath"},
        {"MatTuningMode", "MatTuningMode"}
    };

    dec_prop_match[decoder_t::DDP] = ddp_prop_match;
    dec_prop_match[decoder_t::MAT] = mat_prop_match;
    dec_prop_match[decoder_t::THD] = thd_prop_match;
    dec_prop_match[decoder_t::DTSX] = dtsx_prop_match;
    dec_prop_match[decoder_t::DTSX_PRO] = dtsx_pro_prop_match;
    dec_prop_match[decoder_t::PCM] = pcm_prop_match;
    dec_prop_match[decoder_t::DSD] = dsd_prop_match;
    dec_prop_match[decoder_t::IDEC] = idec_prop_match;
}

LiveSourceServiceDBus::DTable LiveSourceServiceDBus::GetDecPropMatchTable(decoder_t decoder) {
    ADK_LOG_INFO("LiveSourceServiceDBus::GetDecPropMatchTable");
    if (dec_prop_match.find(decoder) != dec_prop_match.end()) {
        return dec_prop_match[decoder];
    }
    ADK_LOG_ERROR("LiveSourceServiceDBus::GetDecPropMatchTable, could not find"
        "the Table for the decoder : %d\n", decoder);
    return {};
}

template <typename T>
bool LiveSourceServiceDBus::ReadMsg(sd_bus_message *m, const char *sig, T &value, int &r) {
    r = sd_bus_message_read(m, sig, &value);
    if (r < 0) {
        ADK_LOG_ERROR(
            "LiveSourceServiceDBus :: %s sd_bus_message_read failed error %d - %s\n",
            __func__, r, strerror(-r));
        return false;
    }
    return true;
}

int LiveSourceServiceDBus::decoder_get_property(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){
    ADK_LOG_DEBUG("LiveSourceServiceDBus::decoder_get_property \nobject path is : %s, interface "
        "is : %s, property is : %s", path, interface, property);
    const char *type;
    type = sd_bus_message_get_signature(reply, 0);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                           std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    std::string mpl_property;
    DTable d_table = lssd->GetDecPropMatchTable(decoder);
    if (d_table.find(std::string(property)) != d_table.end()) {
        mpl_property = d_table[std::string(property)];
        ADK_LOG_DEBUG("The corresponding property name exposed by mediaplayer lib is : %s",
            mpl_property.c_str());
    }

    int r = -1;

    switch(*type) {
        case SD_BUS_TYPE_INT32: {
            int32_t value_int32;
            r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder,
                mpl_property, &value_int32, Types::kInt32);
            if (!(r<0))
                r = sd_bus_message_append(reply, type, value_int32);
        } break;
        case SD_BUS_TYPE_UINT32: {
            uint32_t value_uint32;
            r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder,
                mpl_property, &value_uint32, Types::kUint32);
            if (!(r<0))
                r = sd_bus_message_append(reply, type, value_uint32);
        } break;
        case SD_BUS_TYPE_DOUBLE: {
            double value_double;
            r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder,
                mpl_property, &value_double, Types::kDouble);
            if (!(r<0))
                r = sd_bus_message_append(reply, type, value_double);
        } break;
        case SD_BUS_TYPE_BOOLEAN: {
            bool value_boolean;
            r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder,
                mpl_property, &value_boolean, Types::kBool);
            int32_t value_int32 = static_cast<int32_t>(value_boolean);
            if (!(r<0))
                r = sd_bus_message_append(reply, type, value_int32);
        } break;
        case SD_BUS_TYPE_STRING: {
            std::string value_string;
            r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder,
                mpl_property, &value_string, Types::kStr);
            if (!(r<0))
                r = sd_bus_message_append(reply, type, value_string.c_str());
        } break;
        default:
            ADK_LOG_ERROR("signature of type : %s is not yet handled\n", type);
            break;
    }

    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::decoder_get_property - failed\n");
    else
        ADK_LOG_DEBUG("LiveSourceServiceDBus::decoder_get_property - success\n");
    return r;
}

int LiveSourceServiceDBus::decoder_get_iu_property(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){
    ADK_LOG_DEBUG("LiveSourceServiceDBus::%s \nobject path is : %s, interface "
        "is : %s, property is : %s", __func__, path, interface, property);
    const char *type;
    type = sd_bus_message_get_signature(reply, 0);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                           std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    std::string mpl_property;
    DTable d_table = lssd->GetDecPropMatchTable(decoder);
    if (d_table.find(std::string(property)) != d_table.end()) {
        mpl_property = d_table[std::string(property)];
        ADK_LOG_DEBUG("The corresponding property name exposed by mediaplayer lib is : %s",
            mpl_property.c_str());
    }

    int r = -1;
    uint32_t value_uint32;

    r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder,
        mpl_property, &value_uint32, Types::kUint32);
    if (!(r<0)) {
        int32_t value_int32 = static_cast<int32_t>(value_uint32);
        r = sd_bus_message_append(reply, type, value_int32);
    }

    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::%s - failed\n", __func__);
    else
        ADK_LOG_DEBUG("LiveSourceServiceDBus::%s - success\n", __func__);
    return r;
}

int LiveSourceServiceDBus::decoder_get_ib_property(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){
    ADK_LOG_DEBUG("LiveSourceServiceDBus::%s \nobject path is : %s, interface "
        "is : %s, property is : %s", __func__, path, interface, property);
    const char *type;
    type = sd_bus_message_get_signature(reply, 0);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                           std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    std::string mpl_property;
    DTable d_table = lssd->GetDecPropMatchTable(decoder);
    if (d_table.find(std::string(property)) != d_table.end()) {
        mpl_property = d_table[std::string(property)];
        ADK_LOG_DEBUG("The corresponding property name exposed by mediaplayer lib is : %s",
            mpl_property.c_str());
    }

    int r = -1;

    int32_t value_int32;
    bool value_bool;

    r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder,
        mpl_property, &value_bool, Types::kBool);
    if (!(r<0)) {
        value_int32 = static_cast<int32_t>(value_bool);
        r = sd_bus_message_append(reply, type, value_int32);
    }

    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::%s - failed\n", __func__);
    else
        ADK_LOG_DEBUG("LiveSourceServiceDBus::%s - success\n", __func__);
    return r;
}

int LiveSourceServiceDBus::decoder_get_ui_property(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){
    ADK_LOG_DEBUG("LiveSourceServiceDBus::%s \nobject path is : %s, interface "
        "is : %s, property is : %s", __func__, path, interface, property);
    const char *type;
    type = sd_bus_message_get_signature(reply, 0);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                           std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    std::string mpl_property;
    DTable d_table = lssd->GetDecPropMatchTable(decoder);
    if (d_table.find(std::string(property)) != d_table.end()) {
        mpl_property = d_table[std::string(property)];
        ADK_LOG_DEBUG("The corresponding property name exposed by mediaplayer lib is : %s",
            mpl_property.c_str());
    }

    int r = -1;

    int32_t value_int32;
    uint32_t value_uint32;

    r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder,
        mpl_property, &value_int32, Types::kInt32);
    if (!(r<0)) {
        value_uint32 = static_cast<uint32_t>(value_int32);
        r = sd_bus_message_append(reply, type, value_uint32);
    }

    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::%s - failed\n", __func__);
    else
        ADK_LOG_DEBUG("LiveSourceServiceDBus::%s - success\n", __func__);
    return r;
}

int LiveSourceServiceDBus::decoder_set_property(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){
    ADK_LOG_DEBUG("LiveSourceServiceDBus::decoder_set_property \nobject path is : %s, interface "
        "is : %s, property is : %s", path, interface, property);
    const char *type;
    type = sd_bus_message_get_signature(reply, 0);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                            std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    std::string mpl_property;
    DTable d_table = lssd->GetDecPropMatchTable(decoder);
    if (d_table.find(std::string(property)) != d_table.end()) {
        mpl_property = d_table[std::string(property)];
        ADK_LOG_DEBUG("The corresponding property name exposed by mediaplayer lib is : %s",
            mpl_property.c_str());
    }

    int r = -1;

    switch(*type) {
        case SD_BUS_TYPE_INT32: {
            int32_t value_int32;
            if (lssd->ReadMsg(reply, type, value_int32, r)) {
                ADK_LOG_DEBUG("LiveSourceServiceDBus::decoder_set_property, value is : %d",
                    value_int32);
                r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder,
                    mpl_property, &value_int32, Types::kInt32);
            }
        } break;
        case SD_BUS_TYPE_UINT32: {
            uint32_t value_uint32;
            if (lssd->ReadMsg(reply, type, value_uint32, r)) {
                ADK_LOG_DEBUG("LiveSourceServiceDBus::decoder_set_property, value is : %d",
                    value_uint32);
                r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder,
                    mpl_property, &value_uint32, Types::kUint32);
            }
        } break;
        case SD_BUS_TYPE_DOUBLE: {
            double value_double;
            if (lssd->ReadMsg(reply, type, value_double, r)) {
                ADK_LOG_DEBUG("LiveSourceServiceDBus::decoder_set_property, value is : %f",
                    value_double);
                r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder,
                    mpl_property, &value_double, Types::kDouble);
            }
        } break;
        case SD_BUS_TYPE_BOOLEAN: {
            int32_t value_int32;
            if (lssd->ReadMsg(reply, type, value_int32, r)) {
                ADK_LOG_DEBUG("LiveSourceServiceDBus::decoder_set_property, value is : %d",
                    value_int32);
                bool value_boolean = static_cast<bool>(value_int32);
                r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder,
                    mpl_property, &value_boolean, Types::kDouble);
            }
        } break;
        case SD_BUS_TYPE_STRING: {
            const char *st;
            if (lssd->ReadMsg(reply, type, st, r)) {
                ADK_LOG_DEBUG("LiveSourceServiceDBus::decoder_set_property, value is: %s", st);
                r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder,
                    mpl_property, &st, Types::kStr);
            }
        } break;
        default:
            ADK_LOG_ERROR("signature of type : %s is not yet handled\n", type);
            break;
    }

    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::decoder_set_property - failed\n");
    else {
        ADK_LOG_DEBUG("LiveSourceServiceDBus::decoder_set_property - success\n");
        //emit property changed signal
        int r0 = -1;
        r0 = sd_bus_emit_properties_changed(bus, path, interface, property, NULL);
        if (r0 < 0)
            ADK_LOG_ERROR("Emit Change failed for the property - %s", property);
    }

    return r;
}

int LiveSourceServiceDBus::decoder_set_ib_property(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){
    ADK_LOG_DEBUG("LiveSourceServiceDBus::%s \nobject path is : %s, interface "
        "is : %s, property is : %s", __func__, path, interface, property);
    const char *type;
    type = sd_bus_message_get_signature(reply, 0);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                            std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    std::string mpl_property;
    DTable d_table = lssd->GetDecPropMatchTable(decoder);
    if (d_table.find(std::string(property)) != d_table.end()) {
        mpl_property = d_table[std::string(property)];
        ADK_LOG_DEBUG("The corresponding property name exposed by mediaplayer lib is : %s",
            mpl_property.c_str());
    }

    int r = -1;

    int32_t value_int32;
    bool value_bool;
    if (lssd->ReadMsg(reply, type, value_int32, r)) {
        ADK_LOG_DEBUG("LiveSourceServiceDBus::%s, value is : %d",
            __func__, value_int32);
        value_bool = static_cast<bool>(value_int32);
        r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder,
            mpl_property, &value_bool, Types::kBool);
    }

    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::%s - failed\n", __func__);
    else {
        ADK_LOG_DEBUG("LiveSourceServiceDBus::%s - success\n", __func__);
        //emit property changed signal
        int r0 = -1;
        r0 = sd_bus_emit_properties_changed(bus, path, interface, property, NULL);
        if (r0 < 0)
            ADK_LOG_ERROR("Emit Change failed for the property - %s", property);
    }

    return r;
}

int LiveSourceServiceDBus::decoder_set_ui_property(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){
    ADK_LOG_DEBUG("LiveSourceServiceDBus::%s \nobject path is : %s, interface "
        "is : %s, property is : %s", __func__, path, interface, property);
    const char *type;
    type = sd_bus_message_get_signature(reply, 0);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                            std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    std::string mpl_property;
    DTable d_table = lssd->GetDecPropMatchTable(decoder);
    if (d_table.find(std::string(property)) != d_table.end()) {
        mpl_property = d_table[std::string(property)];
        ADK_LOG_DEBUG("The corresponding property name exposed by mediaplayer lib is : %s",
            mpl_property.c_str());
    }

    int r = -1;

    uint32_t value_uint32;
    if (lssd->ReadMsg(reply, type, value_uint32, r)) {
        ADK_LOG_DEBUG("LiveSourceServiceDBus::%s, value is : %d",
            __func__, value_uint32);
        int32_t value_int32 = static_cast<int32_t>(value_uint32);
        r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder,
            mpl_property, &value_int32, Types::kInt32);
    }

    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::%s - failed\n", __func__);
    else {
        ADK_LOG_DEBUG("LiveSourceServiceDBus::%s - success\n", __func__);
        //emit property changed signal
        int r0 = -1;
        r0 = sd_bus_emit_properties_changed(bus, path, interface, property, NULL);
        if (r0 < 0)
            ADK_LOG_ERROR("Emit Change failed for the property - %s", property);
    }

    return r;
}

int LiveSourceServiceDBus::ddp_get_streamtype(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){
    ADK_LOG_DEBUG("LiveSourceServiceDBus::ddp_get_streamtype \nobject path is : %s, interface "
        "is : %s, property is : %s", path, interface, property);
    const char *type;
    type = sd_bus_message_get_signature(reply, 0);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                           std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    int r = -1;
    std::string value_string;
    int32_t val1 = 0, val2 = 0;
    r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder,
        "object-audio", &val1, Types::kInt32);
    if (!(r < 0)) {
        r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder,
            "media-type", &val2, Types::kInt32);
        if (!(r < 0)) {
            if (val2 == 3) {
                if (val1 == 1) value_string = "DD ATMOS";
                else if (val1 == 0) value_string = "DD CH";
                else value_string = Unknown_string;
            } else if (val2 == 4) {
                if (val1 == 1) value_string = "DDP ATMOS";
                else if (val1 ==0) value_string = "DDP CH";
                else value_string = Unknown_string;
            } else {
                value_string = Unknown_string;
            }
        }
    }

    if (!(r < 0))
        r = sd_bus_message_append(reply, type, value_string.c_str());

    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::ddp_get_streamtype - failed\n");
    else
        ADK_LOG_DEBUG("LiveSourceServiceDBus::ddp_get_streamtype - success\n");
    return r;
}

int LiveSourceServiceDBus::mat_thd_get_decodeformat(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){
    ADK_LOG_DEBUG("LiveSourceServiceDBus::%s \nobject path is : %s, interface "
        "is : %s, property is : %s", __func__, path, interface, property);
    const char *type;
    type = sd_bus_message_get_signature(reply, 0);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                           std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    int r = -1;
    std::string value_string;
    int32_t val1 = 0, val2 = 0;
    r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder_t::THD,
        "stream-type", &val1, Types::kInt32);
    ADK_LOG_DEBUG("stream-type in THD : %d", val1);
    if (!(r < 0)) {
        r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder_t::MAT,
            "stream-type", &val2, Types::kInt32);
        ADK_LOG_DEBUG("stream-type in MAT : %d", val2);
        if (!(r < 0)) {
            if (val2 == 2) {
                value_string = "MAT ATMOS";
            } else if (val2 == 3) {
                value_string = "MAT CH";
            } else if ((val2 == 1) && (val1 == 0)) {
                value_string = "THD CH";
            } else if ((val2 == 1) && (val1 == 1)) {
                value_string = "THD ATMOS";
            } else {
                value_string = Unknown_string;
            }
        }
    }

    if (!(r < 0))
        r = sd_bus_message_append(reply, type, value_string.c_str());

    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::%s - failed\n", __func__);
    else
        ADK_LOG_DEBUG("LiveSourceServiceDBus::%s - success\n", __func__);
    return r;
}

void LiveSourceServiceDBus::emitAACDualMonoSignal() {
    /* Currently dual mono is expected only for AAC */
    int r = sd_bus_emit_signal(priv_->sdbus_connection,
                    "/com/qualcomm/qti/adk/livesourceservice/LSSGlobalPlayerName",
                    "com.qualcomm.qti.adk.livesourceservice.stream", "AacDualMono", NULL);
    if (r < 0) {
        ADK_LOG_ERROR("%s emit signal failed for AacDualMono", __func__);
    } else {
        ADK_LOG_INFO("%s emit signal success for AacDualMono", __func__);
    }
    return;
}

int LiveSourceServiceDBus::aac_get_dualmono_channel_mode(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){
    ADK_LOG_DEBUG("%s object path is : %s, interface "
        "is : %s, property is : %s", __func__, path, interface, property);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                           std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    int r = -1;
    int32_t dualmono_channel_mode;
    r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder_t::IDEC,
            "DualMonoChannelMode", &dualmono_channel_mode, Types::kInt32);
    if (r < 0)
        ADK_LOG_ERROR("%s : Failed to get 'DualMonoChannelMode'", __func__);

    r = sd_bus_message_append_basic(reply, SD_BUS_TYPE_INT32, &dualmono_channel_mode);
    if (r < 0)
        ADK_LOG_ERROR("%s failed to append response", __func__);
    else
        ADK_LOG_DEBUG("%s successful response %d", __func__, dualmono_channel_mode);
    return r;
}

int LiveSourceServiceDBus::aac_set_dualmono_channel_mode(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){

    ADK_LOG_DEBUG("%s object path is : %s, interface "
        "is : %s, property is : %s", __func__, path, interface, property);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                           std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    int r = -1;
    int32_t dualmono_channel_mode;
    r = sd_bus_message_read_basic(reply, SD_BUS_TYPE_INT32, &dualmono_channel_mode);
    if (r < 0) {
        ADK_LOG_ERROR("%s failed to read input type int32", __func__);
        return r;
    }

    r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder_t::IDEC,
            "DualMonoChannelMode", &dualmono_channel_mode, Types::kInt32);
    if (r < 0) {
        ADK_LOG_ERROR("%s Failed to set 'DualMonoChannelMode'", __func__);
    } else {
        //emit property changed signal
        int r0 = -1;
        r0 = sd_bus_emit_properties_changed(bus, path, interface, property, NULL);
        if (r0 < 0)
            ADK_LOG_ERROR("Emit Change failed for the property - %s", property);
    }
    return r;
}

int LiveSourceServiceDBus::decoder_get_drcmode(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){
    ADK_LOG_DEBUG("LiveSourceServiceDBus::decoder_get_drcmode \nobject path is : %s, interface "
        "is : %s, property is : %s", path, interface, property);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                           std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    int r = -1;
    int32_t drc_mode[3];
    r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder,
            "drc-mode", &drc_mode[0], Types::kInt32);
    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::decoder_get_drcmode : Failed to get 'drc-mode'");
    r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder,
            "drc-scale-cut", &drc_mode[1], Types::kInt32);
    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::decoder_get_drcmode : Failed to get 'drc-scale-cut'");
    r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder,
            "drc-scale-boost", &drc_mode[2], Types::kInt32);
    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::decoder_get_drcmode : Failed to get 'drc-scale-boost'");

    r = sd_bus_message_append_array(reply, SD_BUS_TYPE_INT32, &drc_mode, sizeof(int32_t)*3);

    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::decoder_get_drcmode - failed\n");
    else
        ADK_LOG_DEBUG("LiveSourceServiceDBus::decoder_get_drcmode - success\n");
    return r;
}

int LiveSourceServiceDBus::decoder_set_drcmode(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){

    ADK_LOG_DEBUG("LiveSourceServiceDBus::decoder_set_drcmode \nobject path is : %s, interface "
        "is : %s, property is : %s", path, interface, property);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                           std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    int r = -1;
    int32_t *p_int32 = nullptr;
    size_t n;
    r = sd_bus_message_read_array(reply, SD_BUS_TYPE_INT32, (const void**) &p_int32, &n);
    if (r < 0) {
        ADK_LOG_ERROR("LiveSourceServiceDBus::decoder_set_drcmode - failed"
            " to read array of type int32");
        return r;
    }
    if (n/sizeof(int32_t) > 3) {
        ADK_LOG_ERROR("LiveSourceServiceDBus::decoder_set_drcmode : number of values provided are"
            " - %zu(more than 3), considering only the first three values", n/sizeof(int32_t));
    }

    r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder,
            "drc-mode", p_int32, Types::kInt32);
    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::decoder_set_drcmode : Failed to set 'drc-mode'");

    r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder,
            "drc-scale-cut", p_int32+1, Types::kInt32);
    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::decoder_set_drcmode : Failed to set 'drc-scale-cut'");

    r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder,
            "drc-scale-boost", p_int32+2, Types::kInt32);
    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::decoder_set_drcmode : Failed to set 'drc-scale-boost'");

    //emit property changed signal
    int r0 = -1;
    r0 = sd_bus_emit_properties_changed(bus, path, interface, property, NULL);
    if (r0 < 0)
        ADK_LOG_ERROR("Emit Change failed for the property - %s", property);

    return r;
}

int LiveSourceServiceDBus::ddp_set_decchconfig(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){
    ADK_LOG_DEBUG("LiveSourceServiceDBus::ddp_set_decchconfig \nobject path is : %s, interface "
        "is : %s, property is : %s", path, interface, property);
    const char *type;
    type = sd_bus_message_get_signature(reply, 0);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                           std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    int r = -1;
    int32_t value_int32;
    bool value_bool = true;
    uint32_t value_uint32 = 1;
    r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder,
        "direct-decode-enable", &value_bool, Types::kBool);
    r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder,
        "usecase", &value_uint32, Types::kUint32);
    value_bool=false;
    r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder,
        "joc-enable", &value_bool, Types::kBool);
    value_uint32=0;
    r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder,
        "running-mode", &value_uint32, Types::kUint32);
    value_int32=8;
    r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder,
        "out-chans", &value_int32, Types::kInt32);

    if (lssd->ReadMsg(reply, type, value_int32, r)) {
        ADK_LOG_DEBUG("LiveSourceServiceDBus::ddp_set_decchconfig, value is : %d",
            value_int32);
        r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder,
            "channel-config", &value_int32, Types::kInt32);
    }

    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::ddp_set_decchconfig - failed\n");
    else {
        ADK_LOG_DEBUG("LiveSourceServiceDBus::ddp_set_decchconfig - success\n");
        //emit property changed signal
        int r0 = -1;
        r0 = sd_bus_emit_properties_changed(bus, path, interface, property, NULL);
        if (r0 < 0)
            ADK_LOG_ERROR("Emit Change failed for the property - %s", property);
    }
    return r;
}

int LiveSourceServiceDBus::dtsx_pro_get_blindparma(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){
    ADK_LOG_DEBUG("LiveSourceServiceDBus::%s \nobject path is : %s, interface "
        "is : %s, property is : %s", __func__, path, interface, property);
    const char *type;
    type = sd_bus_message_get_signature(reply, 0);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                           std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    int r = -1;
    bool value_boolean;
    r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder_t::IDEC,
            "DtsxProblindparma", &value_boolean, Types::kBool);

    if (!(r < 0)) {
        int32_t value_int32 = static_cast<int32_t>(value_boolean);
        r = sd_bus_message_append(reply, type, value_int32);
    }

    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::%s - failed\n", __func__);
    else
        ADK_LOG_DEBUG("LiveSourceServiceDBus::%s - success\n", __func__);
    return r;
}

int LiveSourceServiceDBus::dtsx_pro_set_blindparma(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){

    ADK_LOG_DEBUG("LiveSourceServiceDBus::%s \nobject path is : %s, interface "
        "is : %s, property is : %s", __func__, path, interface, property);
    const char *type;
    type = sd_bus_message_get_signature(reply, 0);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                           std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    int r = -1;

    int32_t value_int32;
    if (lssd->ReadMsg(reply, type, value_int32, r)) {
        ADK_LOG_DEBUG("LiveSourceServiceDBus::%s, value is : %d",
            __func__, value_int32);
        bool value_bool = static_cast<bool>(value_int32);
        r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder_t::IDEC,
            "DtsxProblindparma", &value_bool, Types::kBool);
    }

    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::%s - failed\n", __func__);
    else {
        ADK_LOG_DEBUG("LiveSourceServiceDBus::%s - success\n", __func__);
        //emit property changed signal
        int r0 = -1;
        r0 = sd_bus_emit_properties_changed(bus, path, interface, property, NULL);
        if (r0 < 0)
            ADK_LOG_ERROR("Emit Change failed for the property - %s", property);
    }

    return r;
}

int LiveSourceServiceDBus::dtsx_pro_get_directmode(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){
    ADK_LOG_DEBUG("LiveSourceServiceDBus::%s \nobject path is : %s, interface "
        "is : %s, property is : %s", __func__, path, interface, property);
    const char *type;
    type = sd_bus_message_get_signature(reply, 0);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                           std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    int r = -1;
    bool value_boolean;
    r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder_t::IDEC,
            "DtsxProdirectmode", &value_boolean, Types::kBool);

    if (!(r < 0)) {
        int32_t value_int32 = static_cast<int32_t>(value_boolean);
        r = sd_bus_message_append(reply, type, value_int32);
    }

    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::%s - failed\n", __func__);
    else
        ADK_LOG_DEBUG("LiveSourceServiceDBus::%s - success\n", __func__);
    return r;
}

int LiveSourceServiceDBus::dtsx_pro_set_directmode(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){

    ADK_LOG_DEBUG("LiveSourceServiceDBus::%s \nobject path is : %s, interface "
        "is : %s, property is : %s", __func__, path, interface, property);
    const char *type;
    type = sd_bus_message_get_signature(reply, 0);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                           std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    int r = -1;

    int32_t value_int32;
    if (lssd->ReadMsg(reply, type, value_int32, r)) {
        ADK_LOG_DEBUG("LiveSourceServiceDBus::%s, value is : %d",
            __func__, value_int32);
        bool value_bool = static_cast<bool>(value_int32);
        r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder_t::IDEC,
            "DtsxProdirectmode", &value_bool, Types::kBool);
    }

    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::%s - failed\n", __func__);
    else {
        ADK_LOG_DEBUG("LiveSourceServiceDBus::%s - success\n", __func__);
        //emit property changed signal
        int r0 = -1;
        r0 = sd_bus_emit_properties_changed(bus, path, interface, property, NULL);
        if (r0 < 0)
            ADK_LOG_ERROR("Emit Change failed for the property - %s", property);
    }

    return r;
}

int LiveSourceServiceDBus::pcm_get_samplingrate(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){
    ADK_LOG_DEBUG("LiveSourceServiceDBus::%s \nobject path is : %s, interface "
        "is : %s, property is : %s", __func__, path, interface, property);
    const char *type;
    type = sd_bus_message_get_signature(reply, 0);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                           std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    int r = -1;
    int32_t value_int32;
    r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder_t::IDEC,
            "PcmSamplingRate", &value_int32, Types::kInt32);

    if (!(r < 0)) {
        uint32_t value_uint32 = static_cast<uint32_t>(value_int32);
        r = sd_bus_message_append(reply, type, value_uint32);
    }

    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::%s - failed\n", __func__);
    else
        ADK_LOG_DEBUG("LiveSourceServiceDBus::%s - success\n", __func__);
    return r;
}

int LiveSourceServiceDBus::pcm_get_chconfig(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply, void *userdata,
    sd_bus_error *error){
    ADK_LOG_DEBUG("LiveSourceServiceDBus::%s \nobject path is : %s, interface "
        "is : %s, property is : %s", __func__, path, interface, property);
    const char *type;
    type = sd_bus_message_get_signature(reply, 0);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                           std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s, property is : %s",
        source.c_str(), dec.c_str(), property);

    int r = -1;
    std::string value_string;
    r = lssd->priv_->livesource_service->GetDecoderProperty(sourceType, decoder_t::IDEC,
            "PcmChConfig", &value_string, Types::kStr);

    if (!(r < 0)) {
        r = sd_bus_message_append(reply, type, value_string.c_str());
    }

    if (r < 0)
        ADK_LOG_ERROR("LiveSourceServiceDBus::%s - failed\n", __func__);
    else
        ADK_LOG_DEBUG("LiveSourceServiceDBus::%s - success\n", __func__);
    return r;
}

int LiveSourceServiceDBus::method_decoder_restart(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    const char *path = sd_bus_message_get_path(m);
    const char *interface = sd_bus_message_get_interface(m);
    ADK_LOG_DEBUG("LiveSourceServiceDBus::%s \nobject path is : %s, interface is : %s",
        __func__, path, interface);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                           std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s", source.c_str(), dec.c_str());

    char *decoder_name_provided;
    int r = sd_bus_message_read(m, "s", &decoder_name_provided);
    if (r < 0) {
        ADK_LOG_ERROR("LiveSourceServiceDBus::%s, sd_bus_message_read read failed", __func__);
        return r;
    }

    std::string decoder_to_restart(decoder_name_provided);
    ADK_LOG_DEBUG("LiveSourceServiceDBus::%s called for %s", __func__, decoder_to_restart.c_str());
    r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder,
            "DecRestart", &decoder_to_restart, Types::kStr);

    if (r < 0) {
        ADK_LOG_ERROR("LiveSourceServiceDBus::%s - failed\n", __func__);
        std::string error_msg = "DecRestart Failed for : " + decoder_to_restart;
        return sd_bus_error_set(ret_error, SD_BUS_ERROR_FAILED, error_msg.c_str());
    }
    else {
        ADK_LOG_DEBUG("LiveSourceServiceDBus::%s - success\n", __func__);
        return sd_bus_reply_method_return(m, NULL);
    }
}

int LiveSourceServiceDBus::method_dsd_path(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    const char *path = sd_bus_message_get_path(m);
    const char *interface = sd_bus_message_get_interface(m);
    ADK_LOG_DEBUG("LiveSourceServiceDBus::%s \nobject path is : %s, interface is : %s",
        __func__, path, interface);

    LiveSourceServiceDBus *lssd = static_cast<LiveSourceServiceDBus *>(userdata);
    std::string source = std::string(path).erase(0,
                           std::string(kLivesourceServiceDBusObjPath).length()+1);
    TrackedSourceType sourceType = (lssd->sources_info_for_dbus.find(source))->second;
    std::string dec = std::string(interface).erase(0,
                           std::string(kLivesourceServiceDBusIfName).length()+1);
    decoder_t decoder = std::get<1>((lssd->decoders_info_for_dbus.find(dec))->second);
    ADK_LOG_DEBUG("source is : %s, decoder is : %s", source.c_str(), dec.c_str());

    char *dsd_path;
    int r = sd_bus_message_read(m, "s", &dsd_path);
    if (r < 0) {
        ADK_LOG_ERROR("LiveSourceServiceDBus::%s, sd_bus_message_read read failed", __func__);
        return r;
    }

    std::string dsd_path_chosen(dsd_path);
    ADK_LOG_DEBUG("LiveSourceServiceDBus::%s called for %s", __func__, dsd_path_chosen.c_str());
    r = lssd->priv_->livesource_service->SetDecoderProperty(sourceType, decoder,
            "DSDPath", &dsd_path_chosen, Types::kStr);

    if (r < 0) {
        ADK_LOG_ERROR("LiveSourceServiceDBus::%s - failed\n", __func__);
        std::string error_msg = "DSDPath Failed to set to : " + dsd_path_chosen;
        return sd_bus_error_set(ret_error, SD_BUS_ERROR_FAILED, error_msg.c_str());
    }
    else {
        ADK_LOG_DEBUG("LiveSourceServiceDBus::%s - success\n", __func__);
        return sd_bus_reply_method_return(m, NULL);
    }
}

void LiveSourceServiceDBus::emitPauseBurstSignal() {
    ADK_LOG_DEBUG("LiveSourceServiceDBus::%s \n", __func__);
    int r = sd_bus_emit_signal(priv_->sdbus_connection,
                    "/com/qualcomm/qti/adk/livesourceservice/LSSGlobalPlayerName",
                    "com.qualcomm.qti.adk.livesourceservice.stream", "PauseBurst", NULL);
    if (r < 0) {
        ADK_LOG_ERROR("%s emit signal failed for PauseBurst", __func__);
    } else {
        ADK_LOG_INFO("%s emit signal success for PauseBurst", __func__);
    }
    return;
}

void LiveSourceServiceDBus::emitDetectedFormatSignal(std::string detected_format) {
    ADK_LOG_DEBUG("LiveSourceServiceDBus::%s : %s\n", __func__, detected_format.c_str());
    int r = sd_bus_emit_signal(priv_->sdbus_connection,
                    "/com/qualcomm/qti/adk/livesourceservice/LSSGlobalPlayerName",
                    "com.qualcomm.qti.adk.livesourceservice.stream", "DetectedFormat",
                    "s", detected_format.c_str());
    if (r < 0) {
        ADK_LOG_ERROR("%s emit signal failed for DetectedFormat", __func__);
    } else {
        ADK_LOG_INFO("%s emit signal success for DetectedFormat", __func__);
    }
    return;
}

const sd_bus_vtable LiveSourceServiceDBus::ddp_dbus_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_WRITABLE_PROPERTY("DualMono", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("StreamType", "s",
        LiveSourceServiceDBus::ddp_get_streamtype, 0, 0),
    SD_BUS_PROPERTY("SurroundEx", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_WRITABLE_PROPERTY("Karaoke", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("CenterDownmixLevel", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("SurroundDownmixLevel", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("DialogueNormalization", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("AudioCodingMode", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("LfeOn", "i",
        LiveSourceServiceDBus::decoder_get_iu_property, 0, 0),
    SD_BUS_PROPERTY("CustomChMap", "u",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("BitRate", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_WRITABLE_PROPERTY("DrcMode", "ai",
        LiveSourceServiceDBus::decoder_get_drcmode,
        LiveSourceServiceDBus::decoder_set_drcmode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("DecSamplFreq", "u",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_WRITABLE_PROPERTY("DecChConfig", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::ddp_set_decchconfig, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("DecodeFormat", "s",
        LiveSourceServiceDBus::ddp_get_streamtype, 0, 0),
    SD_BUS_PROPERTY("RemappingScaleFactor", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_VTABLE_END};

const sd_bus_vtable LiveSourceServiceDBus::mat_dbus_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_PROPERTY("StreamType", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("DecSamplFreq", "u",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("DecodeFormat", "s",
        LiveSourceServiceDBus::mat_thd_get_decodeformat, 0, 0),
    SD_BUS_PROPERTY("DecChConfig", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_WRITABLE_PROPERTY("DrcMode", "ai",
        LiveSourceServiceDBus::decoder_get_drcmode,
        LiveSourceServiceDBus::decoder_set_drcmode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("SourceFormat", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_VTABLE_END};

const sd_bus_vtable LiveSourceServiceDBus::thd_dbus_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_PROPERTY("StreamType", "s",
        LiveSourceServiceDBus::mat_thd_get_decodeformat, 0, 0),
    SD_BUS_PROPERTY("GainRequired", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("RemappingScaleFactor", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("FbbCh", "u",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("FbaCh", "u",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("FbaSurroundCh", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("FbaDialogueNormalization", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("TrueHdSync", "u",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("DecSamplFreq", "u",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_WRITABLE_PROPERTY("DecChConfig", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DrcMode", "ai",
        LiveSourceServiceDBus::decoder_get_drcmode,
        LiveSourceServiceDBus::decoder_set_drcmode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("DecodeFormat", "s",
        LiveSourceServiceDBus::mat_thd_get_decodeformat, 0, 0),
    SD_BUS_VTABLE_END};

const sd_bus_vtable LiveSourceServiceDBus::dtsx_dbus_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_PROPERTY("ExtensionMask", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("ProgChMask", "u",
        LiveSourceServiceDBus::decoder_get_ui_property, 0, 0),
    SD_BUS_PROPERTY("SampleRate", "u",
        LiveSourceServiceDBus::decoder_get_ui_property, 0, 0),
    SD_BUS_PROPERTY("StreamType", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("DialogueControlAvailability", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("BitRate", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("EsMatrixFlag", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("XchFlag", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("X96Flag", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("DialogueNormalization", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("XllSampleRate", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("RemappingScale", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("SoftLimiterScaleFactor", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("EmbeddedDownMixSelect", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("DecodeInfo", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("CoreBitRate", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("BedChannelNum", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("ObjectNum", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("AnalogCompensationGain", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("DecSamplFreq", "u",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_WRITABLE_PROPERTY("DecChConfig", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DrcPercent", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("GetT1CCMode", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("GetInputLayout", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("GetT1CCState", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_WRITABLE_PROPERTY("SetT1CCMode", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("extpp_channel_enable", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("extpp_basslevel", "d",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("extpp_dynamics", "d",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("extpp_speakersize", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("small_speaker_mask", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("BitWidth", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("spkrout", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("set_dialogcontrol", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("disable_directmode", "i",
        LiveSourceServiceDBus::decoder_get_ib_property,
        LiveSourceServiceDBus::decoder_set_ib_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("disable_blindparma", "i",
        LiveSourceServiceDBus::decoder_get_ib_property,
        LiveSourceServiceDBus::decoder_set_ib_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("enable_directmode", "i",
        LiveSourceServiceDBus::decoder_get_ib_property,
        LiveSourceServiceDBus::decoder_set_ib_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("enable_blindparma", "i",
        LiveSourceServiceDBus::decoder_get_ib_property,
        LiveSourceServiceDBus::decoder_set_ib_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("es_matrix", "i",
        LiveSourceServiceDBus::decoder_get_ib_property,
        LiveSourceServiceDBus::decoder_set_ib_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("enable_analog_compensation", "i",
        LiveSourceServiceDBus::decoder_get_ib_property,
        LiveSourceServiceDBus::decoder_set_ib_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("set_analogcompmax_usergain", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("get_dialogcontrol", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("get_directmode", "i",
        LiveSourceServiceDBus::decoder_get_ib_property, 0, 0),
    SD_BUS_PROPERTY("get_blindparma", "i",
        LiveSourceServiceDBus::decoder_get_ib_property, 0, 0),
    SD_BUS_VTABLE_END};

const sd_bus_vtable LiveSourceServiceDBus::dtsx_pro_dbus_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_WRITABLE_PROPERTY("blindparma", "b",
        LiveSourceServiceDBus::dtsx_pro_get_blindparma,
        LiveSourceServiceDBus::dtsx_pro_set_blindparma, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("directmode", "b",
        LiveSourceServiceDBus::dtsx_pro_get_directmode,
        LiveSourceServiceDBus::dtsx_pro_set_directmode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Nodialnorm", "b",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Getdialnormdb", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_WRITABLE_PROPERTY("Spkrout", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Parmafrontsplit2bottom", "b",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Getdrcdb", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_WRITABLE_PROPERTY("Analogcomp", "b",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Sett1ccmode", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Gett1ccstate", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("Gett1ccmode", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("Getparmastatus", "b",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("Getanalogcompgain", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_WRITABLE_PROPERTY("Drcpercent", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_VTABLE_END};

const sd_bus_vtable LiveSourceServiceDBus::pcm_dbus_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_WRITABLE_PROPERTY("PCMZeroSampleLimit", "u",
        LiveSourceServiceDBus::decoder_get_ui_property,
        LiveSourceServiceDBus::decoder_set_ui_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("SamplingRate", "u",
        LiveSourceServiceDBus::pcm_get_samplingrate, 0, 0),
    SD_BUS_PROPERTY("ChConfig", "s",
        LiveSourceServiceDBus::pcm_get_chconfig, 0, 0),
    SD_BUS_PROPERTY("UnknownPCMSampleCount", "u",
        LiveSourceServiceDBus::decoder_get_ui_property, 0, 0),
    SD_BUS_WRITABLE_PROPERTY("DropInitialSamples", "u",
        LiveSourceServiceDBus::decoder_get_ui_property,
        LiveSourceServiceDBus::decoder_set_ui_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_VTABLE_END};

const sd_bus_vtable LiveSourceServiceDBus::dsd_dbus_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_PROPERTY("SamplingRate", "u",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("DsdType", "u",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("ChConfig", "i",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_VTABLE_END};

const sd_bus_vtable LiveSourceServiceDBus::aac_dbus_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_WRITABLE_PROPERTY("AacDualMonoChannelMode", "i",
        LiveSourceServiceDBus::aac_get_dualmono_channel_mode,
        LiveSourceServiceDBus::aac_set_dualmono_channel_mode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_VTABLE_END};

const sd_bus_vtable LiveSourceServiceDBus::stream_dbus_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_PROPERTY("DecSamplFreq", "u",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_PROPERTY("OutputSamplingFrequency", "u",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_WRITABLE_PROPERTY("DecChConfig", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("MatTuningMode", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DolbyDirectDecodingEn", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("DetectedFormat", "s",
        LiveSourceServiceDBus::decoder_get_property, 0, 0),
    SD_BUS_WRITABLE_PROPERTY("PipelineGraphEnable", "b",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("EnforcePCM", "b",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("UnknownPCMSampleCount", "u",
        nullptr,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DolbyGraph", "i",
        LiveSourceServiceDBus::decoder_get_property,
        LiveSourceServiceDBus::decoder_set_property, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_METHOD("DecRestart", "s", nullptr,
        LiveSourceServiceDBus::method_decoder_restart, 0),
    SD_BUS_METHOD("DSDPath", "s", nullptr,
        LiveSourceServiceDBus::method_dsd_path, 0),
    SD_BUS_SIGNAL("AacDualMono", nullptr, 0),
    SD_BUS_SIGNAL("PauseBurst", nullptr, 0),
    SD_BUS_SIGNAL("DetectedFormat", "s", 0),
    SD_BUS_VTABLE_END};

void LiveSourceServiceDBus::InitAvailableLivesourcesOnDbus() {
    ADK_LOG_DEBUG("LiveSourceServiceDBus::UpdateAvailableLivesourcesForDbus");
    std::vector<TrackedSourceType> availableSourceTypes =
        priv_->livesource_service->GetAvailableSourceTypes();
    std::string common_object_path = std::string(kLivesourceServiceDBusObjPath);
    std::string common_interface_name = std::string(kLivesourceServiceDBusIfName);

    bool is_global_player_enabled = priv_->livesource_service->IsGlobalPlayerEnabled();

    if (is_global_player_enabled) {
        for (auto itr2=decoders_info_for_dbus.begin();
            itr2 != decoders_info_for_dbus.end(); itr2++) {
            if(sd_bus_add_object_vtable(priv_->sdbus_connection, NULL,
                (common_object_path + "/" + lssGlobalPlayerName).c_str(),  // object path
                //(common_object_path).c_str(),  // object path
                (common_interface_name + "." + itr2->first).c_str(),   // interface name
                std::get<0>(itr2->second), this) < 0) {
                ADK_LOG_ERROR("vtable creation failed for %s on %s\n",
                    itr2->first.c_str(), lssGlobalPlayerName.c_str());
                return;
            }
        }
        return;
    } else {
        for (auto itr1=sources_info_for_dbus.begin(); itr1!=sources_info_for_dbus.end(); itr1++) {
            if (std::find(availableSourceTypes.begin(), availableSourceTypes.end(), itr1->second)
                != availableSourceTypes.end()) {
                for (auto itr2=decoders_info_for_dbus.begin();
                    itr2 != decoders_info_for_dbus.end(); itr2++) {
                    if(sd_bus_add_object_vtable(priv_->sdbus_connection, NULL,
                        (common_object_path + "/" + itr1->first).c_str(),  // object path
                        (common_interface_name + "." + itr2->first).c_str(),   // interface name
                        std::get<0>(itr2->second), this) < 0) {
                        ADK_LOG_ERROR("vtable creation failed for %s on %s\n",
                            itr2->first.c_str(), itr1->first.c_str());
                        return;
                    }
                }
            }
        }
    }
}

void LiveSourceServiceDBus::DBusInit() {
    ADK_LOG_DEBUG("Enter %s", __func__);
    if (sd_bus_open_user(&priv_->sdbus_connection) < 0) {
        ADK_LOG_ERROR("D-Bus is not Initialised");
        return;
    }

    if (sd_bus_request_name(priv_->sdbus_connection,
                kLivesourceServiceDBusServiceName, 0) < 0) {
        ADK_LOG_ERROR("Failed to acquire name on user bus");
        return;
    }

    int r = sd_bus_add_object_manager(priv_->sdbus_connection, NULL, "/");
    if (r < 0) {
        ADK_LOG_ERROR("add root object path failed : %d - %s", -r, strerror(-r));
        return;
    }

    ADK_LOG_DEBUG("sdbus connection fd: %d", sd_bus_get_fd(priv_->sdbus_connection));

    priv_->thread_stop_fd = eventfd(0, 0);
    if (priv_->thread_stop_fd == -1) {
        ADK_LOG_ERROR("Stop eventfd creation failed: %s",
            strerror(errno));
        return;
    }

    InitDecPropMatchTables();
    InitAvailableLivesourcesOnDbus();

    ADK_LOG_DEBUG("Exit %s", __func__);
}

void LiveSourceServiceDBus::DBusDeinit() {
    ADK_LOG_DEBUG("Enter %s", __func__);

    eventfd_write(priv_->thread_stop_fd, 1ULL);
    if (priv_->dbus_thread.joinable()) {
        ADK_LOG_DEBUG("%s waiting at thread join...", __func__);
        priv_->dbus_thread.join();
    }
    close(priv_->thread_stop_fd);
    priv_->thread_stop_fd = -1;

    /* sd_bus_flush_close_unref of bus commection removes everything related to sdbus */
    /* However, to be a graceful closure, intentionally stopping device monitoring */
    StopDeviceMonitoring();

    /* close sdbus connection */
    sd_bus_flush_close_unref(priv_->sdbus_connection);
    ADK_LOG_DEBUG("Exit %s", __func__);
}

}  // namespace livesourceservice
}  // namespace adk
