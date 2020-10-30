/*
 * Copyright (c) 2020, The Linux Foundation. All rights reserved.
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
#include <thread>
#include <sys/eventfd.h>
#include <unistd.h>
#include "livesource-service.h"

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

format_info_t ProcessFormatInfo(sd_bus_message *msg) {
    format_info_t format_info;

    int r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_VARIANT,
        dbus_type_to_str<SD_BUS_TYPE_ARRAY, SD_BUS_TYPE_DICT_ENTRY_BEGIN, SD_BUS_TYPE_STRING,
        SD_BUS_TYPE_VARIANT, SD_BUS_TYPE_DICT_ENTRY_END>::value);
    if (r < 0) {
        ADK_LOG_ERROR("parsing variant array err: %d - %s", -r, strerror(-r));
        return format_info;
    }

    r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_ARRAY,
        dbus_type_to_str<SD_BUS_TYPE_DICT_ENTRY_BEGIN, SD_BUS_TYPE_STRING,
        SD_BUS_TYPE_VARIANT, SD_BUS_TYPE_DICT_ENTRY_END>::value);
    if (r < 0) {
        ADK_LOG_ERROR("parsing array dict : %d - %s", -r, strerror(-r));
        sd_bus_message_exit_container(msg);  // exit variant container
        return format_info;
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
            format_info.encoding_formats_ = SdBusGetVectorOfStringsFromVariant(msg);
        } else if (key == "Proplist") {
            format_info.format_proplist_ = SdBusGetStringFromVariant(msg);
        } else {
            sd_bus_message_skip(msg, dbus_type_to_str<SD_BUS_TYPE_VARIANT>::value);
        }
        sd_bus_message_exit_container(msg);  // exit dict entry
    }
    sd_bus_message_exit_container(msg);  // exit array container
    sd_bus_message_exit_container(msg);  // exit variant container

    return format_info;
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
            pa_si.format_info_ = ProcessFormatInfo(msg);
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
