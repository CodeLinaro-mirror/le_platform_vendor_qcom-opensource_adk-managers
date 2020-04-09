/*
Copyright (c) 2013 Vic Hargrave

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

   http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
*/

#ifndef CONNECTIVITY_MANAGER_SRC_CONNECTIVITY_QUEUE_H_
#define CONNECTIVITY_MANAGER_SRC_CONNECTIVITY_QUEUE_H_

#include <condition_variable>
#include <mutex>
#include <queue>
#include <string>
#include <vector>

#include <core/dbus/types/struct.h>
#include "adk/message-service/adk-message-service.h"

using adk::msg::AdkMessage;

// Message queue to send connectivity commands received over ADK IPC
// to control entities of Wi-Fi, Etherent, BT, BLE, etc.
typedef enum CONNECTIVITY_COMMAND {
  CONNECTIVITY_INIT_MESSAGE_QUEUE_CMD = 0,

  // Wi-Fi commands from ADK applications
  CONNECTIVITY_WIFI_ONBOARD_CMD = 1,
  CONNECTIVITY_WIFI_ENABLE_CMD = 2,
  CONNECTIVITY_WIFI_DISABLE_CMD = 3,
  CONNECTIVITY_WIFI_SCAN_CMD = 4,
  CONNECTIVITY_WIFI_CONNECT_CMD = 5,
  CONNECTIVITY_WIFI_COMPLETE_ONBOARDING = 6,
  CONNECTIVITY_WIFI_MLAN_ONBOARDING_START = 7,
  CONNECTIVITY_WIFI_MLAN_START_LEAD = 8,
  CONNECTIVITY_WIFI_MLAN_ONBOARDING_STOP = 9,
  CONNECTIVITY_WIFI_MLAN_GET_CREDENTIALS = 10,
  CONNECTIVITY_WIFI_MLAN_START_SLAVE = 11,
  CONNECTIVITY_WIFI_MLAN_STOP = 12,
  CONNECTIVITY_WIFI_EVENT_STA_CONNECTED = 13,
  CONNECTIVITY_WIFI_EVENT_STA_DISCONNECTED = 14,
  CONNECTIVITY_WIFI_DISABLED = 15,
  CONNECTIVITY_GET_NETWORK_INFO_CMD = 16,

  // Ethernet commands from ADK applications
  CONNECTIVITY_ETHERNET_CONNECTED = 80,
  CONNECTIVITY_ETHERNET_DISCONNECTED = 81,

  // BT commands from ADK applications
  CONNECTIVITY_BT_ENABLE_CMD = 100,
  CONNECTIVITY_BT_DISABLE_CMD = 101,
  CONNECTIVITY_BT_START_SCAN_CMD = 102,
  CONNECTIVITY_BT_STOP_SCAN_CMD = 103,
  CONNECTIVITY_BT_PAIR_CMD = 104,
  CONNECTIVITY_BT_CONNECT_CMD = 105,
  CONNECTIVITY_BT_DISCONNECT_CMD = 106,
  CONNECTIVITY_BT_CLEAR_PAIRED_LIST_CMD = 107,
  CONNECTIVITY_BT_UNPAIR_CMD = 108,
  CONNECTIVITY_BT_SET_DISCOVERABLE_CMD = 109,
  CONNECTIVITY_BT_GET_PAIRED_LIST_CMD = 110,
  CONNECTIVITY_BT_GET_STATE_CMD = 111,
  CONNECTIVITY_BT_EXIT_DISCOVERABLE_CMD = 112,
  CONNECTIVITY_BT_ENABLED_CMD = 113,
  CONNECTIVITY_BT_GET_NAME_CMD = 114,
  CONNECTIVITY_BT_SET_NAME_CMD = 115,
  CONNECTIVITY_BT_GET_DEVICE_PROP_CMD = 116,

  // BT property notifications/signals from BT-daemon

  // BT daemon - Adapter interface
  CONNECTIVITY_BT_ADAPTER_POWER_CHANGE_IND = 200,
  CONNECTIVITY_BT_ADAPTER_DISCOVERABLE_CHANGE_IND = 201,
  CONNECTIVITY_BT_ADAPTER_DISCOVERING_CHANGE_IND = 202,
  CONNECTIVITY_BT_ADAPTER_REGISTERED_ENDPOINTS_CHANGE_IND = 203,

  // BT daemon - Object manager interface
  CONNECTIVITY_BT_INTERFACE_ADDED_IND = 230,
  CONNECTIVITY_BT_INTERFACE_REMOVED_IND = 231,

  // BT daemon - device interface
  CONNECTIVITY_BT_DEVICE_PAIRED_IND = 260,
  CONNECTIVITY_BT_DEVICE_CONNECTED_IND = 261,
  CONNECTIVITY_BT_DEVICE_UUIDS_CHANGED_IND = 262,
  CONNECTIVITY_BT_DEVICE_CONNECTED_A2DP_UUID_CHANGED_IND = 263,
  CONNECTIVITY_BT_DEVICE_CONNECTED_EXT_IND = 264,

  // BlueZ service registered notification
  CONNECTIVITY_BLUEZ_SERVICE_REGISTERED_IND = 270,
  // BlueZ service unregistered notification
  CONNECTIVITY_BLUEZ_SERVICE_UNREGISTERED_IND = 271,

  // ZigBee commands from ADK applications
  CONNECTIVITY_ZIGBEE_NETWORK_FORMED_IND = 280,
  CONNECTIVITY_ZIGBEE_DISABLED_IND = 281,


  // Control commands internal to Connectivity-manager
  CONNECTIVITY_MANAGER_EXIT_CMD = 300,
} CONNECTIVITY_COMMAND;

// Message structure of connectivity-manager commands
typedef struct ConnectivityCommand {
  CONNECTIVITY_COMMAND command;

  // TO-DO: use a union and/or message structure (for BT-daemon payload) here
  adk::msg::AdkMessage payload_adk_ipc;
  std::map<std::string, std::string> payload_btdaemon;
  std::vector<std::string> btdaemon_uuids;
} ConnectivityCommand;

template <typename T>
class ConnectivityQueue {
  std::queue<T> m_queue;
  std::mutex m_mutex;
  std::condition_variable m_condv;

 public:
  void add(T item) {
    std::unique_lock<std::mutex> lock(m_mutex);
    m_queue.push(item);
    m_condv.notify_one();
  }
  T remove() {
    std::unique_lock<std::mutex> lock(m_mutex);
    while (m_queue.empty()) {
      m_condv.wait(lock);
    }
    T item = m_queue.front();
    m_queue.pop();
    return item;
  }
  int size() {
    std::unique_lock<std::mutex> lock(m_mutex);
    int size = m_queue.size();
    return size;
  }
};

#endif  // CONNECTIVITY_MANAGER_SRC_CONNECTIVITY_QUEUE_H_
