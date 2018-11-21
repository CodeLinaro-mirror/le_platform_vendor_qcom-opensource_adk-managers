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

#include <pthread.h>
#include <list>
#include <string>

#include <core/dbus/types/struct.h>
#include "adk/message-service/adk-message-service.h"

#define CONNECTIVITY_WIFI_MESSAGE_QUEUE_LENGTH 5

// BT-daemon can asynchronously add many messages when the interfaces are added
// and
// removed in the BT-control queue.
#define CONNECTIVITY_BT_MESSAGE_QUEUE_LENGTH 30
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

  // BT property notifications/signals from BT-daemon

  // BT daemon - Adapter interface
  CONNECTIVITY_BT_ADAPTER_POWER_CHANGE_IND = 200,
  CONNECTIVITY_BT_ADAPTER_DISCOVERABLE_CHANGE_IND = 201,
  CONNECTIVITY_BT_ADAPTER_DISCOVERING_CHANGE_IND = 202,

  // BT daemon - Object manager interface
  CONNECTIVITY_BT_INTERFACE_ADDED_IND = 230,
  CONNECTIVITY_BT_INTERFACE_REMOVED_IND = 231,

  // BT daemon - device interface
  CONNECTIVITY_BT_DEVICE_PAIRED_IND = 260,
  CONNECTIVITY_BT_DEVICE_CONNECTED_IND = 261,
} CONNECTIVITY_COMMAND;

// Message structure of connectivity-manager commands
typedef struct ConnectivityCommand {
  CONNECTIVITY_COMMAND command;

  // TO-DO: use a union and/or message structure (for BT-daemon payload) here
  adk::msg::AdkMessage payload_adk_ipc;
  std::map<std::string, std::string> payload_btdaemon;
} ConnectivityCommand;

template <typename T>
class ConnectivityQueue {
  std::list<T> m_queue;
  pthread_mutex_t m_mutex;
  pthread_cond_t m_condv;

 public:
  ConnectivityQueue() {
    pthread_mutex_init(&m_mutex, NULL);
    pthread_cond_init(&m_condv, NULL);
  }
  ~ConnectivityQueue() {
    pthread_mutex_destroy(&m_mutex);
    pthread_cond_destroy(&m_condv);
  }
  void add(T item) {
    pthread_mutex_lock(&m_mutex);
    m_queue.push_back(item);
    pthread_cond_signal(&m_condv);
    pthread_mutex_unlock(&m_mutex);
  }
  T remove() {
    pthread_mutex_lock(&m_mutex);
    while (m_queue.size() == 0) {
      pthread_cond_wait(&m_condv, &m_mutex);
    }
    T item = m_queue.front();
    m_queue.pop_front();
    pthread_mutex_unlock(&m_mutex);
    return item;
  }
  int size() {
    pthread_mutex_lock(&m_mutex);
    int size = m_queue.size();
    pthread_mutex_unlock(&m_mutex);
    return size;
  }
  void set_size(int new_size) {
    pthread_mutex_lock(&m_mutex);
    m_queue.resize(new_size);
    pthread_mutex_unlock(&m_mutex);
  }
};

#endif  // CONNECTIVITY_MANAGER_SRC_CONNECTIVITY_QUEUE_H_
