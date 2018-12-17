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

#include "connectivity-manager.h"
#include "connectivity-queue.h"
#include "wifi-control/wifi-control.h"
#include "bt-control/bt-control.h"

#ifdef CONNECTIVITY_MANAGER_ENABLE_ZIGBEE_CONTROL
#include "zigbee-control/zigbee-control.h"
#endif /* CONNECTIVITY_MANAGER_ENABLE_ZIGBEE_CONTROL */

#include <iostream>
#include <string>

#include <unistd.h>
#include <core/posix/signal.h>

#include <adk/config/config.h>
#include "adk/ipc/servicefactory.h"
#include "adk/message-service/adk-message-service.h"

using adk::config::Config;

#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDOUT
#define ADK_LOG_LEVEL adk_log_level::DEBUG
#include "adk/log.h"

using adk::msg::AdkMessage;
using adk::msg::AdkMessageService;

//  Private data structure
struct adk::ConnectivityManager::Private {
  explicit Private() :
  proto_service_(std::string("connectivity_manager")) {}

  AdkMessageService proto_service_;
  //  Connectivity command queue to Wi-Fi listening thread.
  std::shared_ptr<ConnectivityQueue<ConnectivityCommand>> wifi_control_queue;

  //  Wi-Fi control object
  std::unique_ptr<adk::connectivity::wifi::WiFiControl> wifi_control;

#ifdef CONNECTIVITY_MANAGER_ENABLE_ZIGBEE_CONTROL
  std::unique_ptr<adk::connectivity::ZigbeeControl> zigbee_control;
#endif /* CONNECTIVITY_MANAGER_ENABLE_ZIGBEE_CONTROL */

#ifdef CONNECTIVITY_MANAGER_ENABLE_BLUETOOTH_CONTROL
  // Connectivity command queue to BT listening thread.
  std::shared_ptr<ConnectivityQueue<ConnectivityCommand>> bt_control_queue;
  // BT control object
  std::unique_ptr<adk::connectivity::bluetooth::BTControl> bt_control;
#endif /* CONNECTIVITY_MANAGER_ENABLE_BLUETOOTH_CONTROL */
};


adk::ConnectivityManager::~ConnectivityManager() {
    ADK_LOG_DEBUG("Connectivity-Manager::Connectivity Manager ended");
}

bool adk::ConnectivityManager::Start()
{
    data_->proto_service_.Initialise();

    StartServerService();
    StartSignalListeners();

    return true;
}

//  TO-DO: stop signal listener and emitter
void adk::ConnectivityManager::Stop() {
#ifdef CONNECTIVITY_MANAGER_ENABLE_ZIGBEE_CONTROL

  if (data_->zigbee_control->Stop())
  {
   ADK_LOG_INFO("zigbee_control.Stop() SUCCESS");
  }
#endif /* CONNECTIVITY_MANAGER_ENABLE_ZIGBEE_CONTROL */

}

adk::ConnectivityManager::ConnectivityManager() : data_(new Private()) {}

//  Handle connectivity commands received over ADK IPC
bool adk::ConnectivityManager::StartServerService() {

  ADK_LOG_DEBUG("Connectivity-Manager::StartServerService()");

  //  Message queue between connectivity-manager and Wi-Fi control thread
  data_->wifi_control_queue =
                   std::make_shared<ConnectivityQueue<ConnectivityCommand>>();
  data_->wifi_control_queue->set_size(CONNECTIVITY_WIFI_MESSAGE_QUEUE_LENGTH);

  //  Start Wi-Fi control
  data_->wifi_control =
      std::unique_ptr<adk::connectivity::wifi::WiFiControl>(
          new adk::connectivity::wifi::WiFiControl(&data_->proto_service_, data_->wifi_control_queue));

  //  Initialise Wi-Fi control
  if (!data_->wifi_control->Init()) {
    ADK_LOG_ERROR("Wi-Fi-Control::init failed");
  }

#ifdef CONNECTIVITY_MANAGER_ENABLE_ZIGBEE_CONTROL
  data_->zigbee_control = std::unique_ptr<adk::connectivity::ZigbeeControl>(
        new adk::connectivity::ZigbeeControl(&data_->proto_service_));

  if (!data_->zigbee_control->Initialise()) {
    ADK_LOG_ERROR("ZigbeeControl::init failed");
  }
#endif /* CONNECTIVITY_MANAGER_ENABLE_ZIGBEE_CONTROL */

#ifdef CONNECTIVITY_MANAGER_ENABLE_BLUETOOTH_CONTROL

  // Message queue between connectivity-manager and BT control thread
  data_->bt_control_queue =
             std::make_shared<ConnectivityQueue<ConnectivityCommand>>();
  data_->bt_control_queue->set_size(CONNECTIVITY_BT_MESSAGE_QUEUE_LENGTH);

  // Start BT control
  data_->bt_control =
      std::unique_ptr<adk::connectivity::bluetooth::BTControl>(new adk::connectivity::bluetooth::BTControl(&data_->proto_service_, data_->bt_control_queue));  //  NO LINT

  // Initialise BT control
  if (!data_->bt_control->Init()) {
    ADK_LOG_ERROR("BT-Control::init failed");
  }

#endif /* CONNECTIVITY_MANAGER_ENABLE_BLUETOOTH_CONTROL */
  return true;
}

//  Handle connectivity commands received over ADK IPC
bool adk::ConnectivityManager::StartSignalListeners() {
  ADK_LOG_DEBUG("ConnectivityManager::StartSignalListeners()");


  ADK_LOG_DEBUG("ConnectivityManagerRX::SubscribeSignalListeners() waiting ");

  if (data_->wifi_control != nullptr && data_->wifi_control_queue != nullptr) {
    data_->proto_service_.Subscribe(AdkMessage::kConnectivityWifiOnboard,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_WIFI_ONBOARD_CMD;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->wifi_control_queue->add(connectivity_command);
                                           });


    data_->proto_service_.Subscribe(AdkMessage::kConnectivityWifiEnable,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_WIFI_ENABLE_CMD;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->wifi_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityWifiDisable,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_WIFI_DISABLE_CMD;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->wifi_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityWifiScan,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_WIFI_SCAN_CMD;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->wifi_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityWifiConnect,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_WIFI_CONNECT_CMD;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->wifi_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityWifiCompleteonboarding,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_WIFI_COMPLETE_ONBOARDING;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->wifi_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityWifiMlanonboardingstart,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_WIFI_MLAN_ONBOARDING_START;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->wifi_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityWifiMlanstartlead,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_WIFI_MLAN_START_LEAD;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->wifi_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityWifiMlanonboardingstop,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_WIFI_MLAN_ONBOARDING_STOP;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->wifi_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityWifiMlangetcredentials,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_WIFI_MLAN_GET_CREDENTIALS;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->wifi_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityWifiMlanstartslave,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_WIFI_MLAN_START_SLAVE;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->wifi_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityWifiMlanstop,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_WIFI_MLAN_STOP;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->wifi_control_queue->add(connectivity_command);
                                           });

  } else {
    ADK_LOG_ERROR("WiFi control not initialised, not subscribing to WiFi adk messages");
  }
#ifdef CONNECTIVITY_MANAGER_ENABLE_BLUETOOTH_CONTROL
 // BT commands - forwarded to BT message queue
  if (data_->bt_control != nullptr && data_->bt_control_queue != nullptr) {
    data_->proto_service_.Subscribe(AdkMessage::kConnectivityBtEnable,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_BT_ENABLE_CMD;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->bt_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityBtDisable,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_BT_DISABLE_CMD;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->bt_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityBtScanstart,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_BT_START_SCAN_CMD;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->bt_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityBtScanstop,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_BT_STOP_SCAN_CMD;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->bt_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityBtPair,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_BT_PAIR_CMD;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->bt_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityBtConnect,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_BT_CONNECT_CMD;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->bt_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityBtDisconnect,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_BT_DISCONNECT_CMD;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->bt_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityBtClearpairedlist,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_BT_CLEAR_PAIRED_LIST_CMD;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->bt_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityBtUnpair,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_BT_UNPAIR_CMD;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->bt_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityBtSetdiscoverable,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_BT_SET_DISCOVERABLE_CMD;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->bt_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityBtGetpairedlist,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_BT_GET_PAIRED_LIST_CMD;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->bt_control_queue->add(connectivity_command);
                                           });

    data_->proto_service_.Subscribe(AdkMessage::kConnectivityBtGetstate,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_BT_GET_STATE_CMD;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->bt_control_queue->add(connectivity_command);
                                           });


    data_->proto_service_.Subscribe(AdkMessage::kConnectivityBtExitdiscoverable,
                                   [this](adk::msg::AdkMessage& command) {
                                             command.PrintDebugString();
                                             ConnectivityCommand connectivity_command;
                                             connectivity_command.command = CONNECTIVITY_BT_EXIT_DISCOVERABLE_CMD;
                                             connectivity_command.payload_adk_ipc = command;
                                             data_->bt_control_queue->add(connectivity_command);
                                       });
  } else {
    ADK_LOG_ERROR("BT control not initialised, not subscribing to BT adk messages");
  }
#endif /* CONNECTIVITY_MANAGER_ENABLE_BLUETOOTH_CONTROL */
  return true;
}
