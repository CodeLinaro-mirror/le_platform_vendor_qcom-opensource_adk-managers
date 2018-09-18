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

#include <iostream>
#include <string>

#include <unistd.h>
#include <core/posix/signal.h>

#include <adk/config/config.h>
#include "adk/ipc/servicefactory.h"

using adk::config::Config;
using std::cout;
using std::endl;
using std::cin;
using std::cerr;

// Private data structure
struct adk::ConnectivityManager::Private {
  // Connectivity command queue to Wi-Fi listening thread.
  std::shared_ptr<ConnectivityQueue<ConnectivityCommand>> wifi_control_queue;

  // Wi-Fi control object
  std::unique_ptr<adk::connectivity::wifi::WiFiControl> wifi_control;

  // Connectivity command queue to BT listening thread.
  std::shared_ptr<ConnectivityQueue<ConnectivityCommand>> bt_control_queue;

  // BT control object
  std::unique_ptr<adk::connectivity::bluetooth::BTControl> bt_control;
};

adk::ConnectivityManager::ConnectivityManager()
        : Emitter("com.qualcomm.qti.adk1.connectivitymanager.listen"),
          Listener("com.qualcomm.qti.adk1.connectivitymanager.send"),
    data_(new Private()) {
  cout << "Connectivity-Manager::Connectivity Manager started" << endl;
}

adk::ConnectivityManager::~ConnectivityManager() {
  cout << "Connectivity-Manager::Connectivity Manager ended" << endl;
}

// Handle connectivity commands received over ADK IPC
bool adk::ConnectivityManager::StartServerService() {
  cout << "Connectivity-Manager::StartServerService()" << endl;

  // Message queue between connectivity-manager and Wi-Fi control thread
  data_->wifi_control_queue =
                   std::make_shared<ConnectivityQueue<ConnectivityCommand>>();
  data_->wifi_control_queue->set_size(CONNECTIVITY_WIFI_MESSAGE_QUEUE_LENGTH);

  // Message queue between connectivity-manager and BT control thread
  data_->bt_control_queue =
             std::make_shared<ConnectivityQueue<ConnectivityCommand>>();
  data_->bt_control_queue->set_size(CONNECTIVITY_BT_MESSAGE_QUEUE_LENGTH);

  // Start Wi-Fi control
  data_->wifi_control =
      std::unique_ptr<adk::connectivity::wifi::WiFiControl>(
          new adk::connectivity::wifi::WiFiControl(this, data_->wifi_control_queue));

  // Start BT control
  data_->bt_control =
      std::unique_ptr<adk::connectivity::bluetooth::BTControl>(new adk::connectivity::bluetooth::BTControl(this, data_->bt_control_queue));  //  NO LINT

  // Initialise Wi-Fi control
  if (!data_->wifi_control->Init()) {
    cerr << "Wi-Fi-Control::init failed" << endl;
    return false;
  }

  // Initialise BT control
  if (!data_->bt_control->Init()) {
    cerr << "BT-Control::init failed" << endl;
    return false;
  }

  return true;
}

// Handle connectivity commands received over ADK IPC
bool adk::ConnectivityManager::StartSignalListeners() {
  cout << "ConnectivityManager::StartSignalListeners()" << endl;

  // Match the signal to connectivity (i.e arg0="connectivity")

  // Wi-Fi commands
  DBusMatchRuleArgs match1_arg { {0, "connectivity" }, {1, "wifi.onboard"}};
  DBusMatchRuleArgs match2_arg { {0, "connectivity" }, {1, "wifi.enable" } };
  DBusMatchRuleArgs match3_arg { {0, "connectivity" }, {1, "wifi.disable" } };
  DBusMatchRuleArgs match4_arg { {0, "connectivity" }, {1, "wifi.scan" } };
  DBusMatchRuleArgs match5_arg { {0, "connectivity" }, {1, "wifi.connect" } };
  DBusMatchRuleArgs match6_arg { {0, "connectivity" }, {1, "wifi.complete_onboarding" } };
  DBusMatchRuleArgs match7_arg { {0, "connectivity" }, {1, "wifi.mlan_onboarding_start" } };
  DBusMatchRuleArgs match8_arg { {0, "connectivity" }, {1, "wifi.mlan_start_lead" } };
  DBusMatchRuleArgs match9_arg { {0, "connectivity" }, {1, "wifi.mlan_onboarding_stop" } };
  DBusMatchRuleArgs match10_arg { {0, "connectivity" }, {1, "wifi.mlan_get_credentials" } };
  DBusMatchRuleArgs match11_arg { {0, "connectivity" }, {1, "wifi.mlan_start_slave" } };
  DBusMatchRuleArgs match12_arg { {0, "connectivity" }, {1, "wifi.mlan_stop" } };

  // BT commands
  DBusMatchRuleArgs match100_arg { {0, "connectivity" }, {1, "bt.enable" } };
  DBusMatchRuleArgs match101_arg { {0, "connectivity" }, {1, "bt.disable" } };
  DBusMatchRuleArgs match102_arg { {0, "connectivity" }, {1, "bt.scan_start" } };
  DBusMatchRuleArgs match103_arg { {0, "connectivity" }, {1, "bt.scan_stop" } };
  DBusMatchRuleArgs match104_arg { {0, "connectivity" }, {1, "bt.pair" } };
  DBusMatchRuleArgs match105_arg { {0, "connectivity" }, {1, "bt.connect" } };
  DBusMatchRuleArgs match106_arg { {0, "connectivity" }, {1, "bt.disconnect" } };
  DBusMatchRuleArgs match107_arg { {0, "connectivity" }, {1, "bt.clear_paired_list" } };
  DBusMatchRuleArgs match108_arg { {0, "connectivity" }, {1, "bt.unpair" } };
  DBusMatchRuleArgs match109_arg { {0, "connectivity" }, {1, "bt.set_discoverable" } };
  DBusMatchRuleArgs match110_arg { {0, "connectivity" }, {1, "bt.get_paired_list" } };
  DBusMatchRuleArgs match111_arg { {0, "connectivity" }, {1, "bt.get_state" } };
  DBusMatchRuleArgs match112_arg { {0, "connectivity" }, {1, "bt.exit_discoverable" } };


  cout << "ConnectivityManagerRX::SubscribeSignalListeners() waiting " << endl;

  // Wi-Fi commands - forwarded to Wi-Fi message queue

  // Register handler for this particular signal - match1_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_WIFI_ONBOARD_CMD;
    data_->wifi_control_queue->add(connectivity_command);
  }, match1_arg);

  // Register handler for this particular signal - match2_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_WIFI_ENABLE_CMD;
    data_->wifi_control_queue->add(connectivity_command);
  }, match2_arg);

  // Register handler for this particular signal - match3_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;
    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_WIFI_DISABLE_CMD;
    data_->wifi_control_queue->add(connectivity_command);
  }, match3_arg);

  // Register handler for this particular signal - match4_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_WIFI_SCAN_CMD;
    data_->wifi_control_queue->add(connectivity_command);
  }, match4_arg);

  // Register handler for this particular signal - match4_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    // Extract variant payload map argument from the command signal
    auto payload_map = std::get<2>(command);

    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_WIFI_CONNECT_CMD;

    // The payload_map contains the SSID and password
    connectivity_command.payload_adk_ipc = payload_map;

    data_->wifi_control_queue->add(connectivity_command);
  }, match5_arg);

  // Register handler for this particular signal - match6_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_WIFI_COMPLETE_ONBOARDING;
    data_->wifi_control_queue->add(connectivity_command);
  }, match6_arg);

  // Register handler for this particular signal - match7_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    // Extract variant payload map argument from the command signal
    auto payload_map = std::get<2>(command);

    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_WIFI_MLAN_ONBOARDING_START;

    // The payload_map contains the SSID
    connectivity_command.payload_adk_ipc = payload_map;

    data_->wifi_control_queue->add(connectivity_command);
  }, match7_arg);

  // Register handler for this particular signal - match8_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_WIFI_MLAN_START_LEAD;
    data_->wifi_control_queue->add(connectivity_command);
  }, match8_arg);

  // Register handler for this particular signal - match9_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_WIFI_MLAN_ONBOARDING_STOP;
    data_->wifi_control_queue->add(connectivity_command);
  }, match9_arg);

  // Register handler for this particular signal - match10_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_WIFI_MLAN_GET_CREDENTIALS;
    data_->wifi_control_queue->add(connectivity_command);
  }, match10_arg);

  // Register handler for this particular signal - match11_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    // Extract variant payload map argument from the command signal
    auto payload_map = std::get<2>(command);

    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_WIFI_MLAN_START_SLAVE;

    // The payload_map contains the SSID and passwrod
    connectivity_command.payload_adk_ipc = payload_map;

    data_->wifi_control_queue->add(connectivity_command);
  }, match11_arg);


  // Register handler for this particular signal - match12_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_WIFI_MLAN_STOP;
    data_->wifi_control_queue->add(connectivity_command);
  }, match12_arg);




  // BT commands - forwarded to BT message queue

  // Register handler for this particular signal - match100_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_ENABLE_CMD;
    data_->bt_control_queue->add(connectivity_command);
  }, match100_arg);

  // Register handler for this particular signal - match101_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;
    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_DISABLE_CMD;
    data_->bt_control_queue->add(connectivity_command);
  }, match101_arg);

  // Register handler for this particular signal - match102_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_START_SCAN_CMD;
    data_->bt_control_queue->add(connectivity_command);
  }, match102_arg);

  // Register handler for this particular signal - match103_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_STOP_SCAN_CMD;
    data_->bt_control_queue->add(connectivity_command);
  }, match103_arg);

  // Register handler for this particular signal - match104_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    // Extract variant payload map argument from the command signal
    auto payload_map = std::get<2>(command);

    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;
    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_PAIR_CMD;
    // The payload_map contains the BT address
    connectivity_command.payload_adk_ipc = payload_map;

    data_->bt_control_queue->add(connectivity_command);
  }, match104_arg);

  // Register handler for this particular signal - match105_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    // Extract variant payload map argument from the command signal
    auto payload_map = std::get<2>(command);

    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_CONNECT_CMD;
    // The payload_map contains the BT address
    connectivity_command.payload_adk_ipc = payload_map;

    data_->bt_control_queue->add(connectivity_command);
  }, match105_arg);

  // Register handler for this particular signal - match106_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    // Extract variant payload map argument from the command signal
    auto payload_map = std::get<2>(command);

    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;
    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_DISCONNECT_CMD;
    // The payload_map contains the BT address
    connectivity_command.payload_adk_ipc = payload_map;

    data_->bt_control_queue->add(connectivity_command);
  }, match106_arg);

  // Register handler for this particular signal - match107_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;
    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_CLEAR_PAIRED_LIST_CMD;
    data_->bt_control_queue->add(connectivity_command);
  }, match107_arg);

  // Register handler for this particular signal - match108_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    // Extract variant payload map argument from the command signal
    auto payload_map = std::get<2>(command);

    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;
    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_UNPAIR_CMD;
    // The payload_map contains the BT address
    connectivity_command.payload_adk_ipc = payload_map;
    data_->bt_control_queue->add(connectivity_command);
  }, match108_arg);

  // Register handler for this particular signal - match109_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    // Extract variant payload map argument from the command signal
    auto payload_map = std::get<2>(command);

    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;
    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_SET_DISCOVERABLE_CMD;
    // The payload_map contains the timeout values
    connectivity_command.payload_adk_ipc = payload_map;
    data_->bt_control_queue->add(connectivity_command);
  }, match109_arg);

  // Register handler for this particular signal - match110_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;
    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_GET_PAIRED_LIST_CMD;

    data_->bt_control_queue->add(connectivity_command);
  }, match110_arg);

  // Register handler for this particular signal - match111_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;
    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_GET_STATE_CMD;

    data_->bt_control_queue->add(connectivity_command);
  }, match111_arg);

  // Register handler for this particular signal - match112_arg
  ListenMessageSignalWithArgs([this](AdkMessageSignalPayload command) {
    // Extract variant payload map argument from the command signal
    auto payload_map = std::get<2>(command);

    std::cout << "Connectivity-Manager::AdkMessage received: "
              << std::get<0>(command) << " " << std::get<1>(command) << " "
              << std::endl;
    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_EXIT_DISCOVERABLE_CMD;
    // The payload_map contains the timeout values
    connectivity_command.payload_adk_ipc = payload_map;
    data_->bt_control_queue->add(connectivity_command);
  }, match112_arg);

  return true;
}
