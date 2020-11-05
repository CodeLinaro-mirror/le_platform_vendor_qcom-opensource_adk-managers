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

#ifndef CONNECTIVITY_MANAGER_SRC_CONNECTIVITY_QUEUE_H_
#define CONNECTIVITY_MANAGER_SRC_CONNECTIVITY_QUEUE_H_

#include <condition_variable>
#include <mutex>
#include <queue>
#include <string>
#include <vector>

#include <core/dbus/types/struct.h>
#include <core/dbus/object.h>
#include "adk/message-service/adk-message-service.h"
#include "utils/message-queue.h"

using adk::msg::AdkMessage;


/**
 * Messages processed by connectivity-manager
 */
struct ConnectivityMessage {
  // The below contains the list of messages handled by connectivity-manager
  // from other applications (e.g over ADK-IPC bus, btdaemon, qcmap, etc.)
  enum ConnectivityMessageID {
    ADK_IPC_MESSAGE,

    // BlueZ Adapter notifications
    BLUEZ_ADAPTER_POWER_CHANGE_IND,
    BLUEZ_ADAPTER_DISCOVERABLE_CHANGE_IND,
    BLUEZ_ADAPTER_DISCOVERING_CHANGE_IND,
    BLUEZ_ADAPTER_REGISTERED_ENDPOINTS_CHANGE_IND,

    // BlueZ Interface notifications
    BLUEZ_INTERFACE_ADDED_IND,
    BLUEZ_INTERFACE_REMOVED_IND,

    // Voicecall Interface notifications
    VOICECALL_INTERFACE_ADDED_IND,
    VOICECALL_INTERFACE_REMOVED_IND,

    CONNECTIVITY_BT_DEVICE_CONNECTED_EXT_IND,

    // Bluez Device notifications
    BLUEZ_DEVICE_PAIRED_IND,
    BLUEZ_DEVICE_CONNECTED_IND,
    BLUEZ_DEVICE_UUIDS_CHANGED_IND,
    BLUEZ_DEVICE_A2DP_CONNECTED_UUID_CHANGED_IND,

    // BlueZ service registered notification
    BLUEZ_SERVICE_REGISTERED_IND,

    // QCMAP notifications
    QCMAP_WIFI_STA_CONNECTED,
    QCMAP_WIFI_STA_DISCONNECTED,
    QCMAP_ETHERNET_CONNECTED,
    QCMAP_ETHERNET_DISCONNECTED,


    // Stop Connectivity manager services
    WIFI_EXIT,
    BT_EXIT,
    COEX_EXIT,
  };

  ConnectivityMessage() = default;
  ConnectivityMessage(ConnectivityMessageID id) : message_id(id) {}

  virtual ~ConnectivityMessage() = default;

  // message ID
  ConnectivityMessageID message_id;
};

/**
 * ADK Messages processed by connectivity-manager
 */
struct ConnectivityAdkMessage : public ConnectivityMessage {

  ConnectivityAdkMessage(adk::msg::AdkMessage message_in) :
                                    ConnectivityMessage(ADK_IPC_MESSAGE),
                                    adk_message(message_in) {}

  virtual ~ConnectivityAdkMessage() override = default;

  // ADK IPC message payload
  adk::msg::AdkMessage adk_message;
};

// BlueZ adapter power change indication
struct BlueZAdapterPowerChangeInd : public ConnectivityMessage {
  BlueZAdapterPowerChangeInd(bool power_in) :
                           ConnectivityMessage(BLUEZ_ADAPTER_POWER_CHANGE_IND),
                           powered(power_in) {}
  ~BlueZAdapterPowerChangeInd() override = default;
  bool powered;
};

// BlueZ adapter discoverable change indication
struct BlueZAdapterDiscoverableChangeInd : public ConnectivityMessage {
  BlueZAdapterDiscoverableChangeInd(bool discover_in) :
                    ConnectivityMessage(BLUEZ_ADAPTER_DISCOVERABLE_CHANGE_IND),
                    discoverable(discover_in) {}
  ~BlueZAdapterDiscoverableChangeInd() override = default;
  bool discoverable;
};

// BlueZ adapter discovering change indication
struct BlueZAdapterDiscoveringChangeInd : public ConnectivityMessage {
  BlueZAdapterDiscoveringChangeInd(bool discover_in) :
                     ConnectivityMessage(BLUEZ_ADAPTER_DISCOVERING_CHANGE_IND),
                     discovering(discover_in) {}
  ~BlueZAdapterDiscoveringChangeInd() override = default;
  bool discovering;
};

// BlueZ adapter end points registered change indication
struct BlueZAdapterEndpointsRegisteredChangeInd : public ConnectivityMessage {
  BlueZAdapterEndpointsRegisteredChangeInd(std::vector<std::string> end_points_in) :
             ConnectivityMessage(BLUEZ_ADAPTER_REGISTERED_ENDPOINTS_CHANGE_IND),
             end_points(end_points_in) {}
  ~BlueZAdapterEndpointsRegisteredChangeInd() override = default;
  std::vector<std::string> end_points;
};

// BlueZ interface added change indication
struct BlueZInterfaceAddedInd : public ConnectivityMessage {
  BlueZInterfaceAddedInd(std::string address_in,
                         std::string name_in,
                         bool connected_in,
                         bool paired_in,
                         core::dbus::types::ObjectPath object_path_in,
                         std::vector<std::string> uuids_in,
                         std::string a2dp_uuid_in
                         )
                         : ConnectivityMessage(BLUEZ_INTERFACE_ADDED_IND),
                           address(address_in),
                           name(name_in),
                           connected(connected_in),
                           paired(paired_in),
                           object_path(object_path_in),
                           uuids(uuids_in),
                           connected_a2dp_uuid(a2dp_uuid_in){}
  ~BlueZInterfaceAddedInd() override = default;
   std::string address;
   std::string name;
   bool connected;
   bool paired;
   core::dbus::types::ObjectPath object_path;
   std::vector<std::string> uuids;
   std::string connected_a2dp_uuid;
};


// BlueZ interface removed change indication
struct BlueZInterfaceRemovedInd : public ConnectivityMessage {
  BlueZInterfaceRemovedInd(core::dbus::types::ObjectPath object_path_in)
                         : ConnectivityMessage(BLUEZ_INTERFACE_REMOVED_IND),
                           object_path(object_path_in) {}
   ~BlueZInterfaceRemovedInd() override = default;
   core::dbus::types::ObjectPath object_path;
};


// Voicecall change indications
struct VoicecallRegisteredChangeInd : public ConnectivityMessage {
	VoicecallRegisteredChangeInd(core::dbus::types::ObjectPath object_path_in, std::string state_in)
	       : ConnectivityMessage(VOICECALL_INTERFACE_ADDED_IND),
             object_path(object_path_in),
			 State(state_in) {}
  ~VoicecallRegisteredChangeInd() override = default;
   core::dbus::types::ObjectPath object_path;
   std::string State;
};
struct VoicecallUnregisteredChangeInd : public ConnectivityMessage {
  VoicecallUnregisteredChangeInd(core::dbus::types::ObjectPath object_path_in)
         : ConnectivityMessage(VOICECALL_INTERFACE_REMOVED_IND),
             object_path(object_path_in) {}
  ~VoicecallUnregisteredChangeInd() override = default;
   core::dbus::types::ObjectPath object_path;
};

// BlueZ device paired indication
struct BlueZDevicePairedInd : public ConnectivityMessage {
  BlueZDevicePairedInd(bool paired_in, std::string address_in) :
                                 ConnectivityMessage(BLUEZ_DEVICE_PAIRED_IND),
                                 paired(paired_in),
                                 address(address_in) {}
  ~BlueZDevicePairedInd() override = default;
  bool paired;
  std::string address;
};

// BlueZ device connected indication
struct BlueZDeviceConnectedInd : public ConnectivityMessage {
  BlueZDeviceConnectedInd(bool connected_in, std::string address_in) :
                               ConnectivityMessage(BLUEZ_DEVICE_CONNECTED_IND),
                               connected(connected_in),
                               address(address_in) {}
  ~BlueZDeviceConnectedInd() override = default;
  bool connected;
  std::string address;
};

// BlueZ device UUID change indication
struct BlueZDeviceUUIDChangedInd : public ConnectivityMessage {
  BlueZDeviceUUIDChangedInd(std::vector<std::string> uuids_in, std::string address_in) :
                          ConnectivityMessage(BLUEZ_DEVICE_UUIDS_CHANGED_IND),
                          uuids(uuids_in), address(address_in) {}
  ~BlueZDeviceUUIDChangedInd() override = default;
  std::vector<std::string> uuids;
  std::string address;
};

// BlueZ device connected A2DP UUID change indication
struct BlueZDeviceConnectedA2dpUUIDChangedInd : public ConnectivityMessage {
  BlueZDeviceConnectedA2dpUUIDChangedInd(std::string uuid_in, std::string address_in) :
                          ConnectivityMessage(BLUEZ_DEVICE_A2DP_CONNECTED_UUID_CHANGED_IND),
                          connected_a2dp_uuid(uuid_in), address(address_in) {}
  ~BlueZDeviceConnectedA2dpUUIDChangedInd() override = default;
  std::string connected_a2dp_uuid;
  std::string address;
};

// ConnectedUUID change property change
struct BlueZDeviceConnectedUUIDExtInd : public ConnectivityMessage {
  BlueZDeviceConnectedUUIDExtInd(std::vector<std::string> uuid_in, std::string address_in) :
                          ConnectivityMessage(CONNECTIVITY_BT_DEVICE_CONNECTED_EXT_IND),
                          ConnectedUUIDs(uuid_in), address(address_in) {}
  ~BlueZDeviceConnectedUUIDExtInd() override = default;
  std::vector<std::string> ConnectedUUIDs;
  std::string address;
};

// BlueZ service registered indication
struct BlueZServiceRegisteredInd : public ConnectivityMessage {
  BlueZServiceRegisteredInd() : ConnectivityMessage(BLUEZ_SERVICE_REGISTERED_IND) {}
  ~BlueZServiceRegisteredInd() override = default;
};

#endif  // CONNECTIVITY_MANAGER_SRC_CONNECTIVITY_QUEUE_H_
