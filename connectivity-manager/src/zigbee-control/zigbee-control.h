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
#include <adk/message-service/adk-message-service.h>
#include <map>
#include <memory>
#include <string>
#include "qapi-control.h"
#include "zigbee-control-config.h"
#ifndef CONNECTIVITY_MANAGER_SRC_ZIGBEE_CONTROL_ZIGBEE_CONTROL_H_
#define CONNECTIVITY_MANAGER_SRC_ZIGBEE_CONTROL_ZIGBEE_CONTROL_H_

namespace adk {
namespace connectivity {
using adk::msg::AdkMessageService;
class ZigbeeControl {
 private:
    struct Private;
    std::unique_ptr<Private> self_;

 public:
    ZigbeeControl(AdkMessageService *message_service);
    ~ZigbeeControl();
    bool Initialise();
    bool Stop();
    bool SetQapiControl(std::unique_ptr<QapiControl> qapi_ctrl);

 private:
    typedef void (adk::connectivity::ZigbeeControl::*handler)(const AdkMessage &command);

    std::map<AdkMessage::AdkMsgCase, handler> zigbee_message_handlers_;
    std::map<std::string, uint16_t> group_map_ = {{"all", 1}};
    bool is_coordinator_;
    bool is_zigbee_enabled_ = false;
    uint16_t device_count_ = 1;
    uint16_t group_id_count_ = 2;
    int16_t last_temperature_change = 0;
    bool heating_ = false;
    bool DiscoverDeviceEndpointClusters(std::list<ZigbeeDevice>::iterator zigbee_device);

    uint16_t GetNextDevNum(void);
    uint16_t GetNextGroupId(void);

    void SubscribeToAdkMessages();
    bool RediscoverDeviceAttributes(std::list<DeviceConfig> device_config_list);

    void SendZigbeeError(std::string error_status);
    bool SendDeviceList();
    // Adk Message Event Handlers
    void HandleAllowDeviceJoining(const adk::msg::AdkMessage &message);
    void HandleDisable(const adk::msg::AdkMessage &message);
    void HandleEnable(const adk::msg::AdkMessage &message);
    void HandleFormNetwork(const adk::msg::AdkMessage &message);
    void HandleJoinNetwork(const adk::msg::AdkMessage &message);
    void HandleSetDeviceName(const adk::msg::AdkMessage &message);
    void HandleGetCoordinatorStatus(const adk::msg::AdkMessage &message);
    void HandleRequestDeviceList(const adk::msg::AdkMessage &message);
    void HandleSetGroupOnOffState(const adk::msg::AdkMessage &message);

    void HandleSetDeviceOnOffState(const adk::msg::AdkMessage &message);
    void HandleSetDeviceTemperature(const adk::msg::AdkMessage &message);
    void HandleIncreaseTemperature(const adk::msg::AdkMessage &message);
    void HandleDecreaseTemperature(const adk::msg::AdkMessage &message);

    void HandleGetAdapterState(const adk::msg::AdkMessage &message);

    // Zigbee disabled in config handler
    void HandleZigbeeDisabledInConfig(const adk::msg::AdkMessage &message);
    // Qapi Message Event Handlers

    void QapiCallbackHandler(CallbackType callback_type, QapiCallbackData *callback_data);

    // QapiEventHandlers
    void HandleQapiFormed(QapiCallbackData *callback_data);
    void HandleQapiJoin(QapiCallbackData *callback_data);
    void HandleQapiDeviceAnnouncement(QapiCallbackData *callback_data);
    void HandleQapiActiveEndpointResponse(QapiCallbackData *callback_data);
    void HandleQapiSimpleDescriptorResponse(QapiCallbackData *callback_data);
    void HandleQapiOnOffResponse(QapiCallbackData *callback_data);
    void HandleQapiTemperatureSetResponse(QapiCallbackData *callback_data);
    void HandleQapiTemperatureChangeResponse(QapiCallbackData *callback_data);
    void HandleQapiPersistentDataNotify(QapiCallbackData *callback_data);
};

}  // namespace connectivity
}  // namespace adk
#endif  // CONNECTIVITY_MANAGER_SRC_ZIGBEE_CONTROL_ZIGBEE_CONTROL_H_
