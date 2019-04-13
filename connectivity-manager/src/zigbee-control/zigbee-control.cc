/*
Copyright (c) 2018, The Linux Foundation. All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are
met:
    * Redistributions of source code must retain the above copyright
      notice, this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above
      copyright notice, this list of conditions and the following
      disclaimer in the documentation and/or other materials provided
      with the distribution.
    * Neither the name of The Linux Foundation nor the names of its
      contributors may be used to endorse or promote products derived
      from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#include "zigbee-control.h"
#include "utils/utils.h"
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <string>
#include "adk/log.h"
#include "qapi-control.h"
#include "zigbee-control-config.h"
#include <adk/wakelock.h>

using std::cerr;
using std::endl;
namespace adk {
namespace connectivity {

struct ZigbeeControl::Private {
    explicit Private(AdkMessageService *message_service)
        : message_service_(message_service) {}
    AdkMessageService *message_service_;
    std::shared_ptr<QapiControl> qapi_control_;
    std::list<ZigbeeDevice> device_list;
    ZigbeeConfig zigbee_config_;
};

ZigbeeControl::~ZigbeeControl() = default;

ZigbeeControl::ZigbeeControl(msg::AdkMessageService *message_service)
    : self_(new Private(message_service)) {
    zigbee_message_handlers_.emplace(adk::msg::AdkMessage::kConnectivityZigbeeAllowDeviceJoining, &ZigbeeControl::HandleAllowDeviceJoining);
    zigbee_message_handlers_.emplace(adk::msg::AdkMessage::kConnectivityZigbeeDisable, &ZigbeeControl::HandleDisable);
    zigbee_message_handlers_.emplace(adk::msg::AdkMessage::kConnectivityZigbeeEnable, &ZigbeeControl::HandleEnable);
    zigbee_message_handlers_.emplace(adk::msg::AdkMessage::kConnectivityZigbeeFormNetwork, &ZigbeeControl::HandleFormNetwork);
    zigbee_message_handlers_.emplace(adk::msg::AdkMessage::kConnectivityZigbeeJoinNetwork, &ZigbeeControl::HandleJoinNetwork);
    zigbee_message_handlers_.emplace(adk::msg::AdkMessage::kConnectivityZigbeeSetDeviceName, &ZigbeeControl::HandleSetDeviceName);
    zigbee_message_handlers_.emplace(adk::msg::AdkMessage::kConnectivityZigbeeGetCoordinatorStatus, &ZigbeeControl::HandleGetCoordinatorStatus);
    zigbee_message_handlers_.emplace(adk::msg::AdkMessage::kConnectivityZigbeeRequestDeviceList, &ZigbeeControl::HandleRequestDeviceList);
    zigbee_message_handlers_.emplace(adk::msg::AdkMessage::kConnectivityZigbeeSetGroupOnOffState, &ZigbeeControl::HandleSetGroupOnOffState);
    zigbee_message_handlers_.emplace(adk::msg::AdkMessage::kConnectivityZigbeeSetDeviceOnOffState, &ZigbeeControl::HandleSetDeviceOnOffState);
    zigbee_message_handlers_.emplace(adk::msg::AdkMessage::kConnectivityZigbeeIncreaseTemperature, &ZigbeeControl::HandleIncreaseTemperature);
    zigbee_message_handlers_.emplace(adk::msg::AdkMessage::kConnectivityZigbeeDecreaseTemperature, &ZigbeeControl::HandleDecreaseTemperature);
    zigbee_message_handlers_.emplace(adk::msg::AdkMessage::kConnectivityZigbeeGetAdapterState, &ZigbeeControl::HandleGetAdapterState);
    zigbee_message_handlers_.emplace(adk::msg::AdkMessage::kConnectivityZigbeeSetDeviceTemperature, &ZigbeeControl::HandleSetDeviceTemperature);
}

bool ZigbeeControl::Initialise() {
    // Subscribe to all messages in the handler map
    ADK_LOG_INFO("Initialise()");
    if (!self_->zigbee_config_.ReadDatabase()) {
        ADK_LOG_ERROR("Could not load zigbee database");
        return false;
    }
    if (self_->message_service_ == nullptr) {
        ADK_LOG_ERROR("Message service not initialised");
        return false;
    }
    ADK_LOG_INFO("Subscribing to adk message handlers");
    SubscribeToAdkMessages();

    // If the Zigbee is enabled in the configuration file attempt to create the
    // QapiControl to connect to iotd
    if (self_->zigbee_config_.zigbee_enabled()) {
        self_->qapi_control_ = QapiControl::Create(self_->zigbee_config_.persistent_data_available(), self_->zigbee_config_.persistent_data_file_path());
        if (self_->qapi_control_ == nullptr) {
            ADK_LOG_ERROR("Unable to create Qapi Control Object");
            return false;
        }
        if (self_->zigbee_config_.persistent_data_available()) {
            // If the persistent data is loaded then set the coordinator flag
            is_coordinator_ = true;
            if (!self_->zigbee_config_.GetGroups(&group_map_)) {
                ADK_LOG_ERROR("Could not get group map");
            }
        }
        if (!self_->qapi_control_->SetCallback(std::bind(&ZigbeeControl::QapiCallbackHandler, this, std::placeholders::_1, std::placeholders::_2))) {
            ADK_LOG_ERROR("Unable to Set Qapi Control Callback");
            return false;
        }

        AdkMessage message;
        auto enabled_msg = message.mutable_connectivity_zigbee_enabled();
        enabled_msg->set_status(true);
        if (!self_->message_service_->Send(message)) {
            ADK_LOG_ERROR("Adk Message Send Failed");
        }
        is_zigbee_enabled_ = true;

        if (self_->zigbee_config_.persistent_data_available()) {
            std::list<DeviceConfig> device_map;
            if (!self_->zigbee_config_.GetDevices(&device_map)) {
                ADK_LOG_ERROR("Could not get group map");
            } else {
                RediscoverDeviceAttributes(device_map);
            }
        }

    } else {
        if (self_->message_service_ != nullptr) {
            AdkMessage message;
            auto enabled_msg = message.mutable_connectivity_zigbee_disabled();
            enabled_msg->set_status(true);
            if (!self_->message_service_->Send(message)) {
                ADK_LOG_ERROR("Adk Message Send Failed");
                return false;
            }
        }
        is_zigbee_enabled_ = false;
    }
    return true;
}

bool ZigbeeControl::Stop() {
    if (self_->qapi_control_ == nullptr) {
        ADK_LOG_ERROR("QAPI control not initialised");
        return true;
    }
    return self_->qapi_control_->Stop();
}

void ZigbeeControl::QapiCallbackHandler(CallbackType callback_type, QapiCallbackData *callback_data) {
    system_wake_lock_toggle(true, kWakelockQapi, 0);

    ADK_LOG_DEBUG("Qapi Raised Callback");
    if (callback_data == nullptr) {
        ADK_LOG_ERROR("Callback data is null");
        return;
    }
    switch (callback_data->type) {
        case CallbackType::kQapiFormed: {
            HandleQapiFormed(callback_data);
            break;
        }
        case CallbackType::kQapiJoinResponse: {
            HandleQapiJoin(callback_data);
            break;
        }
        case CallbackType::kQapiDeviceAnnouncement: {
            HandleQapiDeviceAnnouncement(callback_data);
            break;
        }
        case CallbackType::kQapiActiveEndpointResponse: {
            HandleQapiActiveEndpointResponse(callback_data);
            break;
        }
        case CallbackType::kQapiSimpleDescriptorResponse: {
            ADK_LOG_INFO("kQapiSimpleDescriptorResponse");
            HandleQapiSimpleDescriptorResponse(callback_data);
            break;
        }
        case CallbackType::kQapiOnOffResponse: {
            HandleQapiOnOffResponse(callback_data);
            break;
        }
        case CallbackType::kQapiTemperatureSetResponse: {
            HandleQapiTemperatureSetResponse(callback_data);
            break;
        }
        case CallbackType::kQapiTemperatureChangeResponse: {
            HandleQapiTemperatureChangeResponse(callback_data);
            break;
        }
        case CallbackType::kQapiPersistentDataNotify: {
            HandleQapiPersistentDataNotify(callback_data);
            break;
        }
        default:
            break;
    }
    system_wake_lock_toggle(false, kWakelockQapi, 0);
}

void ZigbeeControl::HandleQapiFormed(QapiCallbackData *callback_data) {
    QapiFormedData *formed_data = dynamic_cast<QapiFormedData *>(callback_data);
    ADK_LOG_INFO("formed_data->channel_number_ = %d", formed_data->channel_number_);
    ADK_LOG_INFO("formed_data->status_ = %d", formed_data->status_);

    AdkMessage message;
    auto formed_net = message.mutable_connectivity_zigbee_network_formed();
    formed_net->set_status(formed_data->status_);
    formed_net->set_channel(formed_data->channel_number_);
    // If the status response is QAPI_OK then the device has formed a network and is now the coordinator.
    is_coordinator_ = (formed_data->status_ == QAPI_OK);
    self_->message_service_->Send(message);
}

void ZigbeeControl::HandleQapiJoin(QapiCallbackData *callback_data) {
    if (self_->zigbee_config_.persistent_data_available()) {
        if (!self_->zigbee_config_.GetGroups(&group_map_)) {
            ADK_LOG_ERROR("Could not get group map");
        }
    }
}

void ZigbeeControl::HandleQapiDeviceAnnouncement(QapiCallbackData *callback_data) {
    QapiDeviceAnnouncement *device_announcement_data = dynamic_cast<QapiDeviceAnnouncement *>(callback_data);
    ADK_LOG_INFO("ExtendedAddress :%08X%08X", (uint32_t)(device_announcement_data->extended_address_ >> 32), (uint32_t)(device_announcement_data->extended_address_));
    ADK_LOG_INFO("device_announcement_data->network_address_ = 0x%04X", device_announcement_data->network_address_);
    ADK_LOG_INFO(" device_announcement_data->capability_ = %d", device_announcement_data->capability_);
    // Check if device is already in device list
    bool device_exists = false;
    std::list<ZigbeeDevice>::iterator device_iterator;
    for (device_iterator = self_->device_list.begin(); device_iterator != self_->device_list.end(); device_iterator++) {
        if (device_iterator->address_.ShortAddress == device_announcement_data->network_address_) {
            ADK_LOG_INFO("Device Already exists as ID : %ld", device_iterator->device_identifier);
            device_exists = true;
            if (device_iterator->sdStatus != APP_ZB_ServiceDiscoveryStatus_Completed) {
                if (self_->qapi_control_ != nullptr) {
                    if (self_->qapi_control_->SendActiveEpReq(device_announcement_data->network_address_) == QAPI_OK) {
                        device_iterator->sdStatus = APP_ZB_ServiceDiscoveryStatus_WaitingForActiveEPRsp;
                    }
                } else {
                    ADK_LOG_ERROR("QAPI control not initialised");
                }
            }
            if (SendDeviceList()) {
                ADK_LOG_INFO("Device List Sent Success");
            }
            break;
        }
    }
    if (!device_exists) {
        // If device does not exist, Add a device to the device_list
        ZigbeeDevice device;
        device.address_.ExtendedAddress = device_announcement_data->extended_address_;
        device.address_.ShortAddress = device_announcement_data->network_address_;
        device.device_identifier = GetNextDevNum();
        if (self_->qapi_control_ != nullptr) {
            if (self_->qapi_control_->SendActiveEpReq(device_announcement_data->network_address_) == QAPI_OK) {
                device.sdStatus = APP_ZB_ServiceDiscoveryStatus_WaitingForActiveEPRsp;
            }
        } else {
            ADK_LOG_ERROR("QAPI control not initialised");
        }
        self_->device_list.push_back(device);
    }
    if (SendDeviceList()) {
        ADK_LOG_INFO("Device List Sent Success");
    } else {
        ADK_LOG_ERROR("Device List Sent FAILED");
    }
    self_->zigbee_config_.SaveDevices(self_->device_list);
    self_->zigbee_config_.SaveGroups(group_map_);
}

void ZigbeeControl::HandleQapiActiveEndpointResponse(QapiCallbackData *callback_data) {
    QapiActiveEndpointResponse *response_data = dynamic_cast<QapiActiveEndpointResponse *>(callback_data);
    ADK_LOG_INFO("response_data->network_address_ = 0x%04X", response_data->network_address_);
    ADK_LOG_INFO("response_data->ActiveEPCount = %d", response_data->ActiveEPCount);
    ADK_LOG_INFO("response_data->ActiveEPList: ");
    for (auto endpoint : response_data->ActiveEPList) {
        ADK_LOG_INFO("Endpoint: %d", endpoint);
    }
    std::list<ZigbeeDevice>::iterator device_iterator;
    for (device_iterator = self_->device_list.begin(); device_iterator != self_->device_list.end(); device_iterator++) {
        // Find the device with the network address of interest
        if (device_iterator->address_.ShortAddress == response_data->network_address_) {
            device_iterator->endpoint_count_ = response_data->ActiveEPCount;
            ADK_LOG_INFO("Device Endpoint Count %d", device_iterator->endpoint_count_);
            int idx = 0;
            // For each endpoint send out simple discovery request
            if (self_->qapi_control_ != nullptr) {
                for (auto endpoint : response_data->ActiveEPList) {
                    device_iterator->endpoint_info_[idx].epAddr = endpoint;
                    ++idx;
                    self_->qapi_control_->SendSimpleDescReq(response_data->network_address_, endpoint);
                }
            } else {
                ADK_LOG_ERROR("QAPI control not initialised");
            }
        }
    }
}

void ZigbeeControl::HandleQapiSimpleDescriptorResponse(QapiCallbackData *callback_data) {
    QapiSimpleDescriptorResponse *simple_response_data = dynamic_cast<QapiSimpleDescriptorResponse *>(callback_data);
    std::list<ZigbeeDevice>::iterator device_iterator;
    for (device_iterator = self_->device_list.begin(); device_iterator != self_->device_list.end(); device_iterator++) {
        // Find the device with the network address of interrest
        if (device_iterator->address_.ShortAddress == simple_response_data->network_address_) {
            auto endpoint = simple_response_data->Endpoint;
            for (int endpoint_idx = 0; endpoint_idx < device_iterator->endpoint_count_; endpoint_idx++) {
                if (endpoint == device_iterator->endpoint_info_[endpoint_idx].epAddr) {
                    device_iterator->endpoint_info_[endpoint_idx].deviceVer = simple_response_data->DeviceVersion;
                    device_iterator->endpoint_info_[endpoint_idx].inClusterCnt = simple_response_data->InputClusterCount;
                    device_iterator->endpoint_info_[endpoint_idx].outClusterCnt = simple_response_data->OutputClusterCount;
                    device_iterator->endpoint_info_[endpoint_idx].profileId = simple_response_data->ProfileIdentifier;
                    int cluster_idx = 0;
                    for (auto cluster_id : simple_response_data->InputClusterList) {
                        device_iterator->endpoint_info_[endpoint_idx].inClusterLst[cluster_idx] = cluster_id;
                        ++cluster_idx;
                    }
                    cluster_idx = 0;
                    for (auto cluster_id : simple_response_data->OutputClusterList) {
                        device_iterator->endpoint_info_[endpoint_idx].outClusterLst[cluster_idx] = cluster_id;
                        ++cluster_idx;
                    }
                }
            }
            ADK_LOG_INFO("Discovering Endpoint Clusters...");
            DiscoverDeviceEndpointClusters(device_iterator);
            device_iterator->sdStatus = APP_ZB_ServiceDiscoveryStatus_Completed;
            if (device_iterator->Supports_grouping()) {
                if (self_->qapi_control_ != nullptr) {
                    if (self_->qapi_control_->AddToGroup(*device_iterator, 1, "all", 0) != QAPI_OK) {
                        ADK_LOG_ERROR("AddToGroup failed");
                    }
                } else {
                    ADK_LOG_ERROR("QAPI control not initialised");
                }
            }
            if (SendDeviceList()) {
                ADK_LOG_INFO("Device List Sent Success");
            } else {
                ADK_LOG_ERROR("Device List Sent FAILED");
            }
        }
    }
}

void ZigbeeControl::HandleQapiOnOffResponse(QapiCallbackData *callback_data) {
    QapiOnOffResponse *on_off_response_data = dynamic_cast<QapiOnOffResponse *>(callback_data);
    AdkMessage message;
    auto on_off_message = message.mutable_connectivity_zigbee_device_on_off_state_changed();
    on_off_message->set_state(on_off_response_data->state_);
    on_off_message->set_status(on_off_response_data->status_);
    self_->message_service_->Send(message);
}

void ZigbeeControl::HandleQapiTemperatureSetResponse(QapiCallbackData *callback_data) {
    QapiTemperatureSetResponse *set_temperature_response_data = dynamic_cast<QapiTemperatureSetResponse *>(callback_data);

    AdkMessage message;

    auto changed_message = message.mutable_connectivity_zigbee_device_temperature_changed();
    changed_message->set_status(set_temperature_response_data->status_);
    changed_message->set_temperature(last_temperature_change);
    if (!self_->message_service_->Send(message)) {
        ADK_LOG_ERROR("Failed to send Adk Message");
    }
}

void ZigbeeControl::HandleQapiTemperatureChangeResponse(QapiCallbackData *callback_data) {
    QapiTemperatureChangeResponse *temperature_change_response_data = dynamic_cast<QapiTemperatureChangeResponse *>(callback_data);
    bool status = temperature_change_response_data->status_;
    AdkMessage message;
    if (heating_) {
        auto changed_message = message.mutable_connectivity_zigbee_device_temperature_increased();
        changed_message->set_status(status);
    } else {
        auto changed_message = message.mutable_connectivity_zigbee_device_temperature_decreased();
        changed_message->set_status(status);
    }
    if (!self_->message_service_->Send(message)) {
        ADK_LOG_ERROR("Failed to send Adk Message");
    }
}

void ZigbeeControl::HandleQapiPersistentDataNotify(QapiCallbackData *callback_data) {
    QapiPersistentDataNotify *persistent_data_notify_data = dynamic_cast<QapiPersistentDataNotify *>(callback_data);

    if (!self_->zigbee_config_.setPersistent_data_available(persistent_data_notify_data->persist_data_available_)) {
        ADK_LOG_ERROR("Coult not set persistent data config flag");
    }
    if (!self_->zigbee_config_.SaveGroups(group_map_)) {
        ADK_LOG_ERROR("Coult not save groups");
    }

    if (!self_->zigbee_config_.SaveDevices(self_->device_list)) {
        ADK_LOG_ERROR("Coult not save devices");
    }
}
bool ZigbeeControl::DiscoverDeviceEndpointClusters(std::list<ZigbeeDevice>::iterator zigbee_device) {
    for (uint8_t endpoint_idx = 0; endpoint_idx < zigbee_device->endpoint_count_; endpoint_idx++) {
        for (uint8_t cluster_idx = 0; cluster_idx < zigbee_device->endpoint_info_[endpoint_idx].inClusterCnt; cluster_idx++) {
            switch (zigbee_device->endpoint_info_[endpoint_idx].inClusterLst[cluster_idx]) {
                case QAPI_ZB_CL_CLUSTER_ID_ONOFF:
                    zigbee_device->on_off_endpoint_index = endpoint_idx;
                    zigbee_device->nodeAttMask |= APP_NODE_Attribute_SupportsOnOff;
                    ADK_LOG_INFO("OnOff Cluster found on 0x%04X", zigbee_device->address_.ShortAddress);
                    ADK_LOG_INFO("    at ep %d", zigbee_device->endpoint_info_[endpoint_idx].epAddr);
                    break;
                case QAPI_ZB_CL_CLUSTER_ID_LEVEL_CONTROL:
                    zigbee_device->level_control_endpoint_index = endpoint_idx;
                    zigbee_device->nodeAttMask |= APP_NODE_Attribute_SupportsLevel;
                    ADK_LOG_INFO("Level Control Cluster found on 0x%04X", zigbee_device->address_.ShortAddress);
                    ADK_LOG_INFO("    at ep %d", zigbee_device->endpoint_info_[endpoint_idx].epAddr);
                    break;
                case QAPI_ZB_CL_CLUSTER_ID_COLOR_CONTROL:
                    zigbee_device->color_control_endpoint_index = endpoint_idx;
                    zigbee_device->nodeAttMask |= APP_NODE_Attribute_SupportsColor;
                    ADK_LOG_INFO("Colour Control Cluster found on 0x%04X", zigbee_device->address_.ShortAddress);
                    ADK_LOG_INFO("    at ep %d", zigbee_device->endpoint_info_[endpoint_idx].epAddr);
                    break;
                case QAPI_ZB_CL_CLUSTER_ID_THERMOSTAT:
                    zigbee_device->thermostat_control_endpoint_index = endpoint_idx;
                    zigbee_device->nodeAttMask |= APP_NODE_Attribute_SupportsThermostat;
                    ADK_LOG_INFO("Thermostat Control Cluster found on 0x%04X", zigbee_device->address_.ShortAddress);
                    ADK_LOG_INFO("    at ep %d", zigbee_device->endpoint_info_[endpoint_idx].epAddr);
                    break;
                case QAPI_ZB_CL_CLUSTER_ID_GROUPS:
                    zigbee_device->group_endpoint_index = endpoint_idx;
                    zigbee_device->nodeAttMask |= APP_NODE_Attribute_SupportsGroups;
                    ADK_LOG_INFO("Groups Control Cluster found on 0x%04X", zigbee_device->address_.ShortAddress);
                    ADK_LOG_INFO("    at ep %d", zigbee_device->endpoint_info_[endpoint_idx].epAddr);
                    break;
                default:
                    break;
            }
        }
    }  // namespace connectivity
    return true;
}  // namespace adk
bool ZigbeeControl::SetQapiControl(std::unique_ptr<QapiControl> qapi_ctrl) {
    self_->qapi_control_ = std::move(qapi_ctrl);
    return true;
}

uint16_t ZigbeeControl::GetNextDevNum() {
    uint16_t retVal = device_count_;

    ++device_count_;
    return retVal;
}

uint16_t ZigbeeControl::GetNextGroupId() {
    uint16_t retVal = group_id_count_;

    ++group_id_count_;
    return retVal;
}

void ZigbeeControl::SubscribeToAdkMessages() {
    for (auto handler : zigbee_message_handlers_) {
        if (self_->zigbee_config_.zigbee_enabled() || handler.first == AdkMessage::AdkMsgCase::kConnectivityZigbeeGetAdapterState) {
           self_->message_service_->Subscribe(handler.first, std::bind(handler.second, this, std::placeholders::_1));
        } else {
            self_->message_service_->Subscribe(handler.first,
                std::bind(&ZigbeeControl::HandleZigbeeDisabledInConfig, this, std::placeholders::_1));
        }
    }
}

bool ZigbeeControl::RediscoverDeviceAttributes(std::list<DeviceConfig> device_config_list) {
    for (auto device : device_config_list) {
        std::string device_name = device.name;
        uint16_t device_short_address = device.short_address;
        uint64_t device_long_address = device.long_address;

        bool device_exists = false;
        std::list<ZigbeeDevice>::iterator device_iterator;
        for (device_iterator = self_->device_list.begin(); device_iterator != self_->device_list.end(); device_iterator++) {
            if (device_iterator->address_.ShortAddress == device_short_address) {
                ADK_LOG_INFO("Device Already exists as ID : %ld", device_iterator->device_identifier);
                device_exists = true;
                if (device_iterator->sdStatus != APP_ZB_ServiceDiscoveryStatus_Completed) {
                    if (self_->qapi_control_ != nullptr) {
                        if (self_->qapi_control_->SendActiveEpReq(device_short_address) == QAPI_OK) {
                            device_iterator->sdStatus = APP_ZB_ServiceDiscoveryStatus_WaitingForActiveEPRsp;
                        }
                    } else {
                        ADK_LOG_ERROR("QAPI control not initialised");
                    }
                }
                if (SendDeviceList()) {
                    ADK_LOG_INFO("Device List Sent Success");
                }
                break;
            }
        }

        if (!device_exists) {
            // If device does not exist, Add a device to the device_list
            ZigbeeDevice device;
            device.name_ = device_name;
            device.address_.ExtendedAddress = device_long_address;
            device.address_.ShortAddress = device_short_address;
            device.device_identifier = GetNextDevNum();
            if (self_->qapi_control_ != nullptr) {
                if (self_->qapi_control_->SendActiveEpReq(device_short_address) == QAPI_OK) {
                    device.sdStatus = APP_ZB_ServiceDiscoveryStatus_WaitingForActiveEPRsp;
                }
            } else {
                ADK_LOG_ERROR("QAPI control not initialised");
            }
            self_->device_list.push_back(device);
        }
    }
    return true;
}

void ZigbeeControl::SendZigbeeError(std::string error_status) {
    AdkMessage send_message;
    auto error_message = send_message.mutable_connectivity_zigbee_error();
    error_message->set_status(error_status);
    if (!self_->message_service_->Send(send_message)) {
        ADK_LOG_ERROR("Failed to send Adk Message");
    }
}

bool ZigbeeControl::SendDeviceList() {
    AdkMessage message;
    auto device_list_message = message.mutable_connectivity_zigbee_device_list();
    for (auto device : self_->device_list) {
        auto device_entry = device_list_message->add_device_list();
        device_entry->set_shortaddress(device.address_.ShortAddress);
        device_entry->set_extendedaddress(device.address_.ExtendedAddress);
        device_entry->set_name(device.name_);
        device_entry->set_device_identifier(device.device_identifier);
        std::string type_name;
        if (device.Supports_level()) {
            type_name = "light";
        } else if (device.Supports_thermostat()) {
            type_name = "thermostat";
        } else {
            type_name = "unknown";
        }
        device_entry->set_device_type(type_name);
    }
    if (!self_->message_service_->Send(message)) {
        return false;
    }
    return true;
}

void ZigbeeControl::HandleAllowDeviceJoining(const msg::AdkMessage &message) {
    system_wake_lock_toggle(true, kWakelockZigbee, 0);
    ADK_LOG_INFO("Received Allow Device Joining Command");
    uint32_t duration = message.connectivity_zigbee_allow_device_joining().duration();
    ADK_LOG_INFO("Duration: %d", duration);
    if (duration > UINT8_MAX) {
        duration = UINT8_MAX;
    }
    if (self_->qapi_control_ != nullptr) {
        self_->qapi_control_->AllowDeviceJoining((uint8_t)duration);
    } else {
        ADK_LOG_ERROR("QAPI control not initialised");
    }
    system_wake_lock_toggle(false, kWakelockZigbee, 0);
}

void ZigbeeControl::HandleDisable(const msg::AdkMessage &message) {
    system_wake_lock_toggle(true, kWakelockZigbee, 0);
    bool status = false;
    if (is_zigbee_enabled_) {
        if (self_->qapi_control_ != nullptr) {
            if (self_->qapi_control_->Stop()) {
                status = true;
                is_zigbee_enabled_ = false;
                // If zigbee is disabled then reset coordinator flag
                is_coordinator_ = false;
            } else {
                ADK_LOG_ERROR("Could not stop qapi zigbee");
            }
        } else {
            ADK_LOG_ERROR("QAPI control not initialised");
        }
    } else {
        ADK_LOG_INFO("Zigbee is already Disabled");
        status = true;
    }
    AdkMessage reply_message;
    auto disabled_reply = reply_message.mutable_connectivity_zigbee_disabled();
    disabled_reply->set_status(status);

    self_->message_service_->Send(reply_message);
    system_wake_lock_toggle(false, kWakelockZigbee, 0);
}

void ZigbeeControl::HandleEnable(const msg::AdkMessage &message) {
    system_wake_lock_toggle(true, kWakelockZigbee, 0);
    bool status = false;
    if (!is_zigbee_enabled_) {
        if (self_->qapi_control_ != nullptr) {
            if (self_->qapi_control_->Initialise()) {
                status = true;
                is_zigbee_enabled_ = true;
            } else {
                ADK_LOG_ERROR("Could not Initialise Zigbee");
            }
        } else {
            ADK_LOG_ERROR("QAPI control not initialised");
        }
    } else {
        ADK_LOG_INFO("Zigbee is already Enabled");
        status = true;
    }
    AdkMessage reply_message;
    auto enabled_reply = reply_message.mutable_connectivity_zigbee_enabled();
    enabled_reply->set_status(status);
    self_->message_service_->Send(reply_message);
    system_wake_lock_toggle(false, kWakelockZigbee, 0);
}

void ZigbeeControl::HandleFormNetwork(const msg::AdkMessage &message) {
    system_wake_lock_toggle(true, kWakelockZigbee, 0);
    ADK_LOG_INFO("Received Form Network Command");
    bool network_formed = false;
    if (self_->qapi_control_ != nullptr) {
        if (self_->qapi_control_->FormNetwork(self_->zigbee_config_.channel_mask())) {
            network_formed = true;
            ADK_LOG_INFO("Getting Groups");

            if (!self_->zigbee_config_.GetGroups(&group_map_)) {
                ADK_LOG_ERROR("Failed to get groups");
            }
        }
    } else {
        ADK_LOG_ERROR("QAPI control not initialised");
    }
    if (!network_formed) {
        ADK_LOG_ERROR("Could not form network");
        AdkMessage send_message;
        auto error_message = send_message.mutable_connectivity_zigbee_error();
        error_message->set_status("Unable to form network");
        if (!self_->message_service_->Send(send_message)) {
            ADK_LOG_ERROR("Failed to send Adk Message");
        }
    }
    system_wake_lock_toggle(false, kWakelockZigbee, 0);
}

void ZigbeeControl::HandleJoinNetwork(const msg::AdkMessage &message) {
    system_wake_lock_toggle(true, kWakelockZigbee, 0);
    ADK_LOG_INFO("Getting Groups");

    if (!self_->zigbee_config_.GetGroups(&group_map_)) {
        ADK_LOG_ERROR("Failed to get groups");
    }
    system_wake_lock_toggle(false, kWakelockZigbee, 0);
}

void ZigbeeControl::HandleSetDeviceName(const msg::AdkMessage &message) {
    system_wake_lock_toggle(true, kWakelockZigbee, 0);
    std::string name = message.connectivity_zigbee_set_device_name().name();
    uint64_t device_id = message.connectivity_zigbee_set_device_name().device_identifier();
    bool device_id_found = false;

    std::list<ZigbeeDevice>::iterator device_iterator;
    for (device_iterator = self_->device_list.begin(); device_iterator != self_->device_list.end(); device_iterator++) {
        if (device_id == device_iterator->device_identifier) {
            ADK_LOG_INFO("device with id: %ld FOUND", device_id);
            device_id_found = true;
            device_iterator->name_ = name;
            bool group_exists = false;

            // Check it the device name contains a group name. i.e.
            // device name "kitchen1" would belong to group "kitchen"
            ADK_LOG_DEBUG("device_iterator->nodeAttMask :%d", device_iterator->nodeAttMask);
            ADK_LOG_DEBUG("device_iterator->nodeAttMask :%d", device_iterator->nodeAttMask & APP_NODE_Attribute_SupportsGroups);
            if (device_iterator->Supports_grouping()) {
                ADK_LOG_DEBUG("Device supports grouping");
                // check if there is already a group associated with the name
                for (auto it = group_map_.begin(); it != group_map_.end(); it++) {
                    if (name.find(it->first) != std::string::npos) {
                        group_exists = true;
                        if (self_->qapi_control_ != nullptr) {
                            if (self_->qapi_control_->AddToGroup(*device_iterator, it->second, it->first.c_str(), 0) != QAPI_OK) {
                                ADK_LOG_ERROR("AddToGroup failed");
                            }
                        } else {
                            ADK_LOG_ERROR("QAPI control not initialised");
                        }
                    }
                }
                // If no group exists then add a new entry to the group list with
                // the group name being the device name with no numbers
                if (!group_exists) {
                    std::string group_name = name;
                    group_name.erase(remove_if(group_name.begin(), group_name.end(), [](char c) { return isdigit(c); }), group_name.end());
                    ADK_LOG_INFO("Creating new group with name: %s", group_name.c_str());
                    uint16_t group_id = GetNextGroupId();
                    if (self_->qapi_control_ != nullptr) {
                        if (self_->qapi_control_->AddToGroup(*device_iterator, group_id, group_name, 0) != QAPI_OK) {
                            ADK_LOG_ERROR("AddToGroup failed");
                        }
                    } else {
                        ADK_LOG_ERROR("QAPI control not initialised");
                    }
                    group_map_.insert(std::map<std::string, uint16_t>::value_type(group_name, group_id));
                }
            } else {
                ADK_LOG_INFO("Device does not support grouping... Not adding to group");
            }

            ADK_LOG_INFO("Sending Device List");
            if (!SendDeviceList()) {
                ADK_LOG_ERROR("Failed to send device list");
            }
            self_->zigbee_config_.SaveDevices(self_->device_list);
            self_->zigbee_config_.SaveGroups(group_map_);
        }
    }
    if (!device_id_found) {
        ADK_LOG_ERROR("no device with identifier :%ld", device_id);
    }
    system_wake_lock_toggle(false, kWakelockZigbee, 0);
}

void ZigbeeControl::HandleGetCoordinatorStatus(const msg::AdkMessage &message) {
    system_wake_lock_toggle(true, kWakelockZigbee, 0);
    AdkMessage reply_message;
    auto reply_status = reply_message.mutable_connectivity_zigbee_coordinator_status();
    std::string coordinator_status_string;
    if (is_coordinator_) {
        coordinator_status_string = "true";
    } else {
        coordinator_status_string = "false";
    }
    reply_status->set_status(coordinator_status_string);
    if (!self_->message_service_->Send(reply_message)) {
        ADK_LOG_ERROR("Failed to send Adk Message");
    }
    system_wake_lock_toggle(false, kWakelockZigbee, 0);
}

void ZigbeeControl::HandleRequestDeviceList(const msg::AdkMessage &message) {
    system_wake_lock_toggle(true, kWakelockZigbee, 0);
    if (!SendDeviceList()) {
        ADK_LOG_ERROR("Failed to send device list");
        AdkMessage send_message;
        auto error_message = send_message.mutable_connectivity_zigbee_error();
        error_message->set_status("Unable to get device list");
        if (!self_->message_service_->Send(send_message)) {
            ADK_LOG_ERROR("Failed to send Adk Message");
        }
    }
    system_wake_lock_toggle(false, kWakelockZigbee, 0);
}

void ZigbeeControl::HandleSetGroupOnOffState(const msg::AdkMessage &message) {
    system_wake_lock_toggle(true, kWakelockZigbee, 0);
    std::string group_name = message.connectivity_zigbee_set_group_on_off_state().group();
    bool state = message.connectivity_zigbee_set_group_on_off_state().state();
    auto it = group_map_.find(group_name);
    if (it != group_map_.end()) {
        if (self_->qapi_control_ != nullptr) {
            if (!self_->qapi_control_->SetGroupOnOffState(it->second, state)) {
                ADK_LOG_ERROR("Failed to send group on off command");
            } else {
                AdkMessage send_message;
                auto group_send_message = send_message.mutable_connectivity_zigbee_group_on_off_state_changed();
                group_send_message->set_group(group_name);
                group_send_message->set_state(state);
                if (!self_->message_service_->Send(send_message)) {
                    ADK_LOG_ERROR("Failed to send Adk Message");
                }
            }
        } else {
            ADK_LOG_ERROR("QAPI control not initialised");
        }

    } else {
        ADK_LOG_ERROR("Could not find group name: %s", group_name.c_str());
    }
    system_wake_lock_toggle(false, kWakelockZigbee, 0);
}

void ZigbeeControl::HandleSetDeviceOnOffState(const msg::AdkMessage &message) {
    system_wake_lock_toggle(true, kWakelockZigbee, 0);
    if (message.connectivity_zigbee_set_device_on_off_state().has_name() && message.connectivity_zigbee_set_device_on_off_state().has_state()) {
        std::string name = message.connectivity_zigbee_set_device_on_off_state().name();
        bool state = message.connectivity_zigbee_set_device_on_off_state().state();
        ADK_LOG_INFO("name %s ,state %d", name.c_str(), state);
        for (auto zigbee_device : self_->device_list) {
            if (zigbee_device.name_ == name) {
                if (zigbee_device.Supports_on_off()) {
                    if (self_->qapi_control_ != nullptr) {
                        if (!self_->qapi_control_->SetDeviceOnOffState(zigbee_device, state)) {
                            ADK_LOG_ERROR("SetDeviceOnOffState(): FAILED");
                        }
                    } else {
                        ADK_LOG_ERROR("QAPI control not initialised");
                    }
                } else {
                    ADK_LOG_ERROR("Device id: %ld does not support on off cluster", zigbee_device.device_identifier);
                }
            }
        }
    } else {
        ADK_LOG_ERROR("No name or No state");
    }
    system_wake_lock_toggle(false, kWakelockZigbee, 0);
}

void ZigbeeControl::HandleSetDeviceTemperature(const msg::AdkMessage &message) {
    system_wake_lock_toggle(true, kWakelockZigbee, 0);
    std::string name = message.connectivity_zigbee_set_device_temperature().name();
    int32_t received_change = message.connectivity_zigbee_set_device_temperature().temperature();
    int16_t casted_change;
    if (received_change > INT16_MAX) {
        casted_change = INT16_MAX;
    } else if (received_change < INT16_MIN) {
        casted_change = INT16_MIN;
    } else {
        casted_change = (int16_t)received_change;
    }

    for (auto zigbee_device : self_->device_list) {
        if (zigbee_device.name_ == name) {
            if (zigbee_device.Supports_thermostat()) {
                if (self_->qapi_control_ != nullptr) {
                    if (!self_->qapi_control_->SetDeviceTemperature(zigbee_device, casted_change)) {
                        ADK_LOG_ERROR("SetDeviceTemperatureChange(): FAILED");
                    } else {
                        last_temperature_change = casted_change;
                    }
                } else {
                    ADK_LOG_ERROR("QAPI control not initialised");
                }

            } else {
                ADK_LOG_ERROR("Device id: %ld does not support thermostat cluster", zigbee_device.device_identifier);
            }
        }
    }
    system_wake_lock_toggle(false, kWakelockZigbee, 0);
}

void ZigbeeControl::HandleIncreaseTemperature(const msg::AdkMessage &message) {
    system_wake_lock_toggle(true, kWakelockZigbee, 0);
    std::string name = message.connectivity_zigbee_increase_temperature().name();

    for (auto zigbee_device : self_->device_list) {
        if (zigbee_device.name_ == name) {
            if (zigbee_device.Supports_thermostat()) {
                heating_ = true;
                int8_t heat_temperature = self_->zigbee_config_.temperature_step();
                if (self_->qapi_control_ != nullptr) {
                    if (!self_->qapi_control_->ChangeDeviceTemperature(zigbee_device, heat_temperature)) {
                        ADK_LOG_ERROR("SetDeviceTemperatureChange(): FAILED");
                    }
                } else {
                    ADK_LOG_ERROR("QAPI control not initialised");
                }
            } else {
                ADK_LOG_ERROR("Device id: %ld does not support thermostat cluster", zigbee_device.device_identifier);
            }
        }
    }
    system_wake_lock_toggle(false, kWakelockZigbee, 0);
}

void ZigbeeControl::HandleDecreaseTemperature(const msg::AdkMessage &message) {
    system_wake_lock_toggle(true, kWakelockZigbee, 0);
    std::string name = message.connectivity_zigbee_decrease_temperature().name();

    for (auto zigbee_device : self_->device_list) {
        if (zigbee_device.name_ == name) {
            if (zigbee_device.Supports_thermostat()) {
                heating_ = false;
                int8_t cool_temperature = (0 - self_->zigbee_config_.temperature_step());
                if (self_->qapi_control_ != nullptr) {
                    if (!self_->qapi_control_->ChangeDeviceTemperature(zigbee_device, cool_temperature)) {
                        ADK_LOG_ERROR("SetDeviceTemperatureChange(): FAILED");
                    }
                } else {
                    ADK_LOG_ERROR("QAPI control not initialised");
                }
            } else {
                ADK_LOG_ERROR("Device id: %ld does not support thermostat cluster", zigbee_device.device_identifier);
            }
        }
    }
    system_wake_lock_toggle(false, kWakelockZigbee, 0);
}

void ZigbeeControl::HandleGetAdapterState(const msg::AdkMessage &message) {
    system_wake_lock_toggle(true, kWakelockZigbee, 0);
    AdkMessage send_message;
    if (is_zigbee_enabled_) {
        auto adapter_message = send_message.mutable_connectivity_zigbee_enabled();
        adapter_message->set_status(true);

    } else {
        auto adapter_message = send_message.mutable_connectivity_zigbee_disabled();
        adapter_message->set_status(true);
    }

    if (!self_->message_service_->Send(send_message)) {
        ADK_LOG_ERROR("Failed to send Adk Message");
    }
    system_wake_lock_toggle(false, kWakelockZigbee, 0);
}

void ZigbeeControl::HandleZigbeeDisabledInConfig(const adk::msg::AdkMessage &message) {
    system_wake_lock_toggle(true, kWakelockZigbee, 0);
    SendZigbeeError("Zigbee not enabled in configuration");
    system_wake_lock_toggle(false, kWakelockZigbee, 0);
}

}  // namespace connectivity
}  // namespace adk
