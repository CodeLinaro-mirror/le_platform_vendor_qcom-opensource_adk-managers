/*
Copyright (c) 2018-2020, The Linux Foundation. All rights reserved.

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

#ifdef CONNECTIVITY_MANAGER_ENABLE_BLUETOOTH_CONTROL
#include "bt-control/bt-control.h"
#include "coex-control/coex-control.h"
#endif /* CONNECTIVITY_MANAGER_ENABLE_BLUETOOTH_CONTROL */

#include "network-state-machine/network-state-machine.h"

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

#include "adk/log.h"

using adk::msg::AdkMessage;
using adk::msg::AdkMessageService;

//  Private data structure
struct adk::ConnectivityManager::Private {
  explicit Private() :
  adk_message_service_(std::string("connectivity_manager")) {}

  AdkMessageService adk_message_service_;

  // Network state machine object
  std::shared_ptr<adk::connectivity::nsm::NetworkStateMachine> state_machine_;

  //  Wi-Fi control object
  std::shared_ptr<adk::connectivity::wifi::WiFiControl> wifi_control_;

#ifdef CONNECTIVITY_MANAGER_ENABLE_ZIGBEE_CONTROL
  std::unique_ptr<adk::connectivity::ZigbeeControl> zigbee_control_;
#endif /* CONNECTIVITY_MANAGER_ENABLE_ZIGBEE_CONTROL */

#ifdef CONNECTIVITY_MANAGER_ENABLE_BLUETOOTH_CONTROL
  // BT control object
  std::shared_ptr<adk::connectivity::bluetooth::BTControl> bt_control_;
#endif /* CONNECTIVITY_MANAGER_ENABLE_BLUETOOTH_CONTROL */

  // ADK IPC signal listener
  bool StartSignalListeners();

  // ADK IPC signal emitter.
  bool StartServerService();

#ifdef CONNECTIVITY_MANAGER_ENABLE_BLUETOOTH_CONTROL
  std::unique_ptr<adk::connectivity::coex::CoexControl> coex_control_;
#endif /* CONNECTIVITY_MANAGER_ENABLE_BLUETOOTH_CONTROL */
};


adk::ConnectivityManager::~ConnectivityManager() {
    ADK_LOG_DEBUG("Connectivity-Manager::Connectivity Manager ended");
}

bool adk::ConnectivityManager::Start()
{
    data_->adk_message_service_.Initialise();

    data_->StartServerService();
    data_->StartSignalListeners();

    return true;
}

//  TO-DO: stop signal listener and emitter
void adk::ConnectivityManager::Stop() {
  data_->wifi_control_->Exit();

#ifdef CONNECTIVITY_MANAGER_ENABLE_BLUETOOTH_CONTROL
  data_->bt_control_->Stop();
  data_->coex_control_->Stop();
#endif /* CONNECTIVITY_MANAGER_ENABLE_BLUETOOTH_CONTROL */

#ifdef CONNECTIVITY_MANAGER_ENABLE_ZIGBEE_CONTROL

  if (data_->zigbee_control_->Stop())
  {
    ADK_LOG_INFO("zigbee_control_.Stop() SUCCESS");
  }
#endif /* CONNECTIVITY_MANAGER_ENABLE_ZIGBEE_CONTROL */

}

adk::ConnectivityManager::ConnectivityManager() : data_(new Private()) {}

//  Handle connectivity commands received over ADK IPC
bool adk::ConnectivityManager::Private::StartServerService() {

  ADK_LOG_DEBUG("Connectivity-Manager::StartServerService()");

  //  Start Wi-Fi control
  wifi_control_ = std::make_shared<adk::connectivity::wifi::WiFiControl>(&adk_message_service_);

  //  Start network state machine passing the wifi_control object
  state_machine_ = std::make_shared<adk::connectivity::nsm::NetworkStateMachine>(wifi_control_);

  //  Initialise Wi-Fi control
  if (!wifi_control_->Init(state_machine_)) {
    ADK_LOG_ERROR("Wi-Fi-Control::init failed");
  }

#ifdef CONNECTIVITY_MANAGER_ENABLE_ZIGBEE_CONTROL
  zigbee_control_  = std::make_unique<adk::connectivity::ZigbeeControl>(&adk_message_service_);

  if (!zigbee_control_->Initialise()) {
    ADK_LOG_ERROR("ZigbeeControl::init failed");
  }
#endif /* CONNECTIVITY_MANAGER_ENABLE_ZIGBEE_CONTROL */

#ifdef CONNECTIVITY_MANAGER_ENABLE_BLUETOOTH_CONTROL
  // Start BT control
  bt_control_ = std::make_shared<adk::connectivity::bluetooth::BTControl>(&adk_message_service_);

  // Initialise BT control
  if (!bt_control_->Init()) {
    ADK_LOG_ERROR("BT-Control::init failed");
  }

  // Run Coex, if BT is enabled
  coex_control_ = std::make_unique<adk::connectivity::coex::CoexControl>(&adk_message_service_,  bt_control_);

  if (!coex_control_->Init()) {
    ADK_LOG_ERROR("Coex-Control::init failed");
  }

#endif /* CONNECTIVITY_MANAGER_ENABLE_BLUETOOTH_CONTROL */

  return true;
}

//  Handle connectivity commands received over ADK IPC
bool adk::ConnectivityManager::Private::StartSignalListeners() {

  ADK_LOG_DEBUG("ConnectivityManagerRX::SubscribeSignalListeners() waiting ");
  return true;
}
