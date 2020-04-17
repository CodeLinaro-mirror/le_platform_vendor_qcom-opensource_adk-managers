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

#include "bt-control.h"
#include "utils/utils.h"

#include <unistd.h>
#include <assert.h>
#include <iostream>
#include <map>
#include <string>
#include <string>
#include <tuple>
#include <vector>

#include <adk/config/config.h>
#include <core/dbus/resolver.h>
#include <core/dbus/service_watcher.h>
#include "config-keys.h"

#include <adk/wakelock.h>
#include "adk/message-service/adk-message-service.h"
#include "adk/messages/messages.h"

using adk::config::Config;

#include "adk/log.h"

using adk::msg::AdkMessage;
using adk::msg::AdkMessageService;

namespace dbus = core::dbus;

namespace adk {
namespace connectivity {
namespace bluetooth {

dbus::Bus::Ptr the_system_bus() {
  static dbus::Bus::Ptr system_bus =
      std::make_shared<dbus::Bus>(dbus::WellKnownBus::system);
  system_bus->install_executor(dbus::asio::make_executor(system_bus));
  return system_bus;
}

typedef struct LastConnectedDevice {
    std::string connected_addr;
    std::string connected_a2dp_uuid;
} LastConnectedDevice;

// Structure for device parameters
typedef struct DeviceParameters {
  core::dbus::types::ObjectPath object_path;
  bool connecting;
  bool connected;
  bool paired;
  std::string connected_uuid;   // UUID of last successfully connected profile
  std::string connecting_uuid;  // Profile we are trying to connect to
  std::string name;
  std::vector<std::string> uuids;
  adk::connectivity::bluetooth::BluezDeviceClient::Ptr device_interface;
} DeviceParameters;

// Device data map - address and parameters
typedef std::map<std::string, DeviceParameters *> DeviceDataMap;

// Device data
typedef std::vector<DeviceDataMap *> DeviceData;

// Invalid device address used for comparing with config db entry
const char* kBTInvalidDeviceAddr = "00:00:00:00:00:00";

// UUIDs for A2DP profiles
const char* kA2dpSrcUUID  = "0000110a-0000-1000-8000-00805f9b34fb";
const char* kA2dpSinkUUID = "0000110b-0000-1000-8000-00805f9b34fb";

// org.bluez service (btdaemon)
const char *kBlueZService = "org.bluez";

// Private data structure for BT Control
class BTControl::Private {
 public:
  Private(AdkMessageService *connectivity,
          std::shared_ptr<ConnectivityQueue<ConnectivityCommand>> queue)
      : message_service_(connectivity),
        connectivity_queue(queue),
        auto_connect(false),
        endpoints_registered(false),
        prefer_a2dp_sink_(false) {}
  std::unique_ptr<Config> connectivity_bt_config;

  std::unique_ptr<Config> connectivity_states_config;

  //  Connectivity queue over which the BT control receives Messages
  //  from Connectivity Manager
  std::shared_ptr<ConnectivityQueue<ConnectivityCommand>> connectivity_queue;

  // Message listener thread for processing commands from the connectivity queue
  std::thread rx_thread_;

  //  Connectivity Manager object for sending status signals
  AdkMessageService *message_service_;

  //  System bus pointer
  dbus::Bus::Ptr bus_ptr;

  //  Bluez adapter interface
  adk::connectivity::bluetooth::BluezAdapterClient::Ptr adapter_interface;

  //  Current list of BT devices objects
  DeviceData device_data;

  // Prefer A2DP Sink
  bool prefer_a2dp_sink_;

  //  Auto-connect devices
  bool auto_connect;

  //  Flag indicating readiness of btdaemon to accept/initiate connections
  bool endpoints_registered;

  // Keep track of the last device and its A2DP UUID
  LastConnectedDevice last_connected_device_;

  // Track the device we're trying to pair with
  std::string requested_pairing_address_;

  //  BT Control receiver thread
  void BTControlRXThread();

  //  BT enable status in config file
  bool BTEnabledInConfig();

  //  BT auto re-enable status in config file
  bool AutoReEnableBT();

  //  Update BT enable state in config file
  bool ConfigUpdateBTEnableState(const bool state);

  //  Send BT enable status in ADK-IPC
  void SendBTEnableStatus(const bool status);

  //  Send BT disable status in ADK-IPC
  void SendBTDisableStatus(const bool status);

  //  Send BT pair status in ADK-IPC
  void SendBTPairStatus(const std::string &btaddress, const std::string &name,
                        const bool status);

  //  Send BT clear pair status in ADK-IPC
  void SendBTClearPairedStatus(const bool status);

  //  Send BT connect status in ADK-IPC
  void SendBTConnectStatus(const std::string &btaddress);

  //  Send BT connect status in ADK-IPC
  void SendBTConnectExtStatus(const std::string &btaddress);

  //  Send BT remote property in ADK-IPC
  void SendBTRemoteProp(const std::string &btaddress);

  //  Send BT disconnect status in ADK-IPC
  void SendBTDisconnectStatus(const std::string &btaddress);

  //  Send BT scan status in ADK-IPC
  void SendBTScanStatus(const std::string &btaddress, const std::string &name);

  //  Send BT scan status in ADK-IPC
  void SendBTScanStatusExt(const std::string &address, const std::string &name, const std::string &cod);

  //  Send BT scan stopped status in ADK-IPC
  void SendBTScanStoppedStatus();

  //  Send BT error response in ADK-IPC
  void SendBTErrorResponse(const std::string &message,
                           const std::string &btaddress);

  //  Send BT error response in ADK-IPC
  void SendBTErrorResponse(const std::string &message,
                           const std::string &btaddress,
                           const std::string &command);

  //  Update BT connected state in device_data
  void UpdateBTConnectedState(const std::string &btaddress, const bool status);

  //  Update BT connecting state in device_data
  void UpdateBTConnectingState(const std::string &btaddress, const bool status);

  //  Update BT paired state in device_data
  void UpdateBTPairedState(const std::string &btaddress, const bool status);

  // Read the last connected peer device address from config file
  bool BTReadLastConnectedPeerDeviceAndUUID(LastConnectedDevice * lcd);

  // Update the last connected peer device address and UUID in config file
  bool BTUpdateLastConnectedPeerDeviceAndUUID(const std::string &peer_address, const std::string &uuid);

  //Update the BT name
  bool UpdateBTName(const std::string &name,
                    std::string &error_message);

  //  Register for device interface callbacks
  void RegisterDeviceInterfaceCallbacks(
      const std::string &bt_address,
      const adk::connectivity::bluetooth::BluezDeviceClient::Ptr
          &device_interface);  // NO LINT

  //  Register for Adapter callbacks
  void RegisterAdapterCallbacks();

  //  Insert device data
  void InsertDeviceData(DeviceDataMap *device_map);

  //  Create and register device interface callbacks
  void CreateDeviceInterfaceAndRegisterCb(const std::string &address,
                                          DeviceParameters *device_params);

  //  Set the BT as discoverable
  void SetBTDiscoverable();

  //  Enable BT
  void EnableBT();

  //  Initialise BT when enabled
  bool InitialiseBTWhenEnabled();

  //  Send paired device list message
  bool SendBTPairedDeviceList(void);

  //  Get the device data
  DeviceParameters *GetDeviceData(const std::string &address);

  // Count how many connected devices there are
  int GetConnectedDeviceCount();

  // Count how many devices we are connecting to
  int GetConnectingDeviceCount();

  // Connect to the preferred A2DP profile
  void  AttemptProfileConnect(const std::string &address, bool auto_connect_flag = false);

  // Check if we already have an A2DP profile connected
  bool CheckForExistingA2dpConnection(std::string &uuid);

  // Delete device_data entries
  void DeleteDeviceData();

  // Helper function to look up connected UUID
  std::string GetConnectedUUIDFromAddress(std::string &address);
};

// BTControl service
BTControl::BTControl(
    AdkMessageService *connectivity_manager,
    std::shared_ptr<ConnectivityQueue<ConnectivityCommand>> queue)
    : data_(new Private(connectivity_manager, queue)) {
  ADK_LOG_DEBUG("BTControl::BTControl Started()");
}

BTControl::~BTControl() {
  ADK_LOG_DEBUG("BTControl::BTControl~");

  if (data_->rx_thread_.joinable()) {
    ADK_LOG_ERROR("BTControl::Destructor called before stopping RX thread");
    Stop();
  }

  // Delete the device params entries in the device_data_
  data_->DeleteDeviceData();

  ADK_LOG_DEBUG("BTControl::BTControl~ device_data deleted");
}

//  Initialise BT control
bool BTControl::Init() {
  ADK_LOG_DEBUG("BTControl::Init()");

  ConnectivityCommand connectivity_command;
  data_->connectivity_bt_config =
      adk::config::Config::Create(CONFIG_PATH_CONNECTIVITY_BT);
  if (data_->connectivity_bt_config == nullptr) {
    ADK_LOG_ERROR("BT-Control::Failed to open db file: %s",CONFIG_PATH_CONNECTIVITY_BT);

    return false;
  }

  data_->connectivity_states_config =
    adk::config::Config::Create(CONFIG_PATH_CONNECTIVITY_STATES);

  if (data_->connectivity_bt_config == nullptr) {
    ADK_LOG_ERROR("BT-Control::Failed to open db file: %s",
                CONFIG_PATH_CONNECTIVITY_STATES);
    return false;
  }

  // Get the system bus
  data_->bus_ptr = the_system_bus();

  // Create adapter interface
  data_->adapter_interface = dbus::resolve_service_on_bus<
      adk::connectivity::bluetooth::Interfaces,
      adk::connectivity::bluetooth::BluezAdapterClient>(data_->bus_ptr);

  //  Start the D-bus listener thread
  data_->adapter_interface->Init();

  data_->connectivity_bt_config->Read(
      &data_->auto_connect, adk::Connectivity::keys::bt::kBTAutoConnect);

  if (data_->connectivity_bt_config->Read(
     &data_->prefer_a2dp_sink_, adk::Connectivity::keys::bt::kBTPreferA2DPSink)) {
     ADK_LOG_DEBUG("BTControl::Set prefer_a2dp_sink_: %d", data_->prefer_a2dp_sink_);
  } else {
    ADK_LOG_DEBUG("BTControl a2dp pref Key %s not found", adk::Connectivity::keys::bt::kBTPreferA2DPSink);
  }

  // Read in the last connected device keys here
  data_->BTReadLastConnectedPeerDeviceAndUUID(&data_->last_connected_device_);
  ADK_LOG_DEBUG("BTControl init, last device %s and last uuid %s",
                data_->last_connected_device_.connected_addr.c_str(),
                data_->last_connected_device_.connected_a2dp_uuid.c_str());

  // Register for the callbacks from BT-daemon over D-bus
  data_->RegisterAdapterCallbacks();

  // Start BT Control listener thread
  data_->rx_thread_ = std::thread([this]() { data_->BTControlRXThread(); });

  // During normal boot up of the device, connectivity-manager application is started only
  // after org.bluez service (btdaemon) is started.
  // But, if btdaemon (providing org.bluez service) restarts (recovery after a crash) during run time,
  // then bt-control needs to handle (for example enable BT again) the service restart

  // Start monitoring the "org.bluez" service owner change (unregistration/registration) in the dbus
  dbus::DBus dbus_daemon(data_->bus_ptr);
  dbus::ServiceWatcher::Ptr service_watcher(
                dbus_daemon.make_service_watcher(adk::connectivity::bluetooth::kBlueZService,
                                            dbus::DBus::WatchMode::owner_change));

  service_watcher->service_registered().connect(
    [this] ()
    {
      ConnectivityCommand connectivity_command;
      ADK_LOG_ERROR("BTControl::org.bluez service registered (restarted)");
      connectivity_command.command = CONNECTIVITY_BLUEZ_SERVICE_REGISTERED_IND;
      data_->connectivity_queue->add(connectivity_command);
    });

  service_watcher->service_unregistered().connect(
    [this] ()
    {
      ConnectivityCommand connectivity_command;
      ADK_LOG_ERROR("BTControl::org.bluez service unregistered");
      connectivity_command.command = CONNECTIVITY_BLUEZ_SERVICE_UNREGISTERED_IND;
      data_->connectivity_queue->add(connectivity_command);
    });

  // Enable/disable BT after a reset based on the config database
  AdkMessage send_message;
  if (data_->BTEnabledInConfig()) {
    // BT was enabled before, so enable it again after a reset
    connectivity_command.command = CONNECTIVITY_BT_ENABLE_CMD;
  } else {
    // BT was disabled before, so disable it again after a reset
    connectivity_command.command = CONNECTIVITY_BT_DISABLE_CMD;
  }
  data_->connectivity_queue->add(connectivity_command);

  return true;
}

void BTControl::SetBTAFHMap(std::string afhMap) {
  ADK_LOG_DEBUG("BTControl::SetBTAFHMap: %d", afhMap);
  data_->adapter_interface->SetAFHMap(afhMap);
}

void BTControl::Stop() {
  // Send exit command to RX thread
  ConnectivityCommand connectivity_command;
  connectivity_command.command = CONNECTIVITY_MANAGER_EXIT_CMD;
  data_->connectivity_queue->add(connectivity_command);
  // Wait for thread to exit
  if (data_->rx_thread_.joinable()) {
    data_->rx_thread_.join();
  }
}

void BTControl::Private::AttemptProfileConnect(const std::string &address, bool auto_connect_flag) {
  if (auto_connect_flag) {
    // If we are trying to autoconnect but there is no last connected address
    // we can return.
    if (last_connected_device_.connected_addr.empty()) {
      ADK_LOG_ERROR("BTControl::AttemptProfileConnect(): Cannot Auto-Connect:"
                    " No Last connected address.");
      return;
    }
    // If we are trying to autoconnect but the address is not equal to the last
    // connected device address we can return.
    if (address != last_connected_device_.connected_addr) {
      ADK_LOG_ERROR("BTControl::AttemptProfileConnect(): Cannot Auto-Connect:"
                    " Address does not match last connected address");
      return;
    }
  }

  // There's a chance that BlueZ Device interfaces gets added (triggering the A2DP connection)
  // whilst the BT Adapter interface is getting Powered ON
  // So, confirm the BT Adapter Powered status before invoking Device Connect Method()
  bool powered;
  if (!adapter_interface->GetPowered(&powered)) {
    ADK_LOG_ERROR("BTControl::Getpowered call failed");
    SendBTErrorResponse("bt_bluez_GetPowered_call_failed", "connect");
    return;
  }
  if (!powered) {
    SendBTErrorResponse("bt_bluez_not_enabled", "connect");
    return;
  }



  DeviceParameters *device_params = GetDeviceData(address);
  //  Connect the BT device, currently we only connect A2DP profile
  //  If remote UUIDs contain both source & sink then select just one

  //  The auto_connect flag supresses adk error messages. It also stops
  //  the connecting process if the address argument is not equal to the last
  //  connected device

  if (device_params == nullptr) {
    ADK_LOG_ERROR("BTControl::AttemptProfileConnect():No valid remote device");
    if (!auto_connect_flag) {
      SendBTErrorResponse("bt_no_valid_device", "", "Connect");
    }
    return;
  }

  if (!device_params->paired) {
    ADK_LOG_ERROR("BTControl::AttemptProfileConnect():Device not paired");
    if (!auto_connect_flag) {
      SendBTErrorResponse("device_not_paired", "", "Connect");
    }
    return;
  }

  if (!device_params->connected_uuid.empty()) {
    ADK_LOG_ERROR("BTControl::AttemptProfileConnect():Device already connected");
    if (!auto_connect_flag) {
      SendBTErrorResponse("device_already_connected", "", "Connect");
    }
    return;
  }

  if (!device_params->connecting_uuid.empty()) {
    ADK_LOG_ERROR("BTControl::AttemptProfileConnect():Device already connecting");
    if (!auto_connect_flag) {
      SendBTErrorResponse("device_already_connecting", "", "Connect");
    }
    return;
  }

  if (device_params->uuids.empty()) {
    ADK_LOG_ERROR("BTControl::AttemptProfileConnect():Remote has no profiles");
    if (!auto_connect_flag) {
      SendBTErrorResponse("bt_no_remote_profiles", "", "Connect");
    }
    return;
  }

  bool sink_found = false, src_found = false;
  //  Check if endpoints are registered
  if (!endpoints_registered) {
      ADK_LOG_ERROR("BTControl::AttemptProfileConnect():No media enpoints registered");
      if (!auto_connect_flag) {
        SendBTErrorResponse("bt_no_media_endpoints_registered", "", "Connect");
      }
      return;
  }
  // If the desired address == last_connected_address then we use the last_connected_uuid
  if (address == last_connected_device_.connected_addr) {
    if (last_connected_device_.connected_a2dp_uuid.empty()) {
      if (!auto_connect_flag) {
        SendBTErrorResponse("bt_no_previous_a2dp_connection", "", "Connect");
      }
      ADK_LOG_ERROR("No previous A2DP connection");
      return;
    }
    // Check if the last connected UUID is present in the device interface UUID list 
    bool last_connected_a2dp_uuid_found = false;
    for (auto& uuid : device_params->uuids) {
      if (uuid.compare(last_connected_device_.connected_a2dp_uuid) == 0) {
        ADK_LOG_DEBUG("BTControl::ConnectPreferredA2dp():Found the last connected A2DP UUID in the device UUID list");
        last_connected_a2dp_uuid_found = true;
        break;
      }
    }
    if (last_connected_a2dp_uuid_found) {
      device_params->connecting_uuid = last_connected_device_.connected_a2dp_uuid;
    } else {
      ADK_LOG_ERROR("BTControl::ConnectPreferredA2dp():Last connected A2DP UUID not yet ready");
      SendBTErrorResponse("bt_bluez_last_connected_a2dp_uuid_not_", "", "connect" );
      return;
    }
  } else {
    // Check if the remote device has both source and sink profiles
    for (std::vector<std::string>::iterator it = device_params->uuids.begin();
                      it != device_params->uuids.end(); ++it) {
      if (*it == kA2dpSrcUUID) {
        src_found = true;
      } else if (*it == kA2dpSinkUUID) {
        sink_found = true;
      }
    }

    ADK_LOG_DEBUG("Remote device support, SINK? %d SOURCE? %d\n", sink_found, src_found);

    if ((sink_found == false) && (src_found == false)) {
      SendBTErrorResponse("bt_no_remote_a2dp_roles", "", "Connect");
      ADK_LOG_DEBUG("Remote has no A2DP role profiles");
      return;
    }

    // If the remote supports both profiles we need to choose one
    if (sink_found && src_found) {
      std::string tmp;
      // If we are already connected to a source or sink, then we can
      // now connect to the other profile to create a relay scenario.
      // Note that there is no logic here to check for 2 existing
      // profile connections; this situation is handled elsewhere
      // in bt-daemon which will reject attempts to create a 2nd
      // source or sink.
      if (CheckForExistingA2dpConnection(tmp)) {
        if (tmp == kA2dpSrcUUID) {
          device_params->connecting_uuid = kA2dpSinkUUID;
        } else {
          device_params->connecting_uuid = kA2dpSrcUUID;
        }
      } else {
        // Otherwise, if we prefer to be sink, then connect to the source
        device_params->connecting_uuid = prefer_a2dp_sink_ ? kA2dpSrcUUID : kA2dpSinkUUID;
      }
    } else {
      device_params->connecting_uuid = src_found ? kA2dpSrcUUID : kA2dpSinkUUID;
    }
  }
  ADK_LOG_DEBUG("BTControl::ConnectPreferredA2dp():Device ConnectProfile(%s)", device_params->connecting_uuid.c_str());
  // Note that we have initiated a connection
  UpdateBTConnectingState(address, true);
  device_params->device_interface->ConnectProfile(device_params->connecting_uuid,
                                                  [this, address](const core::dbus::Result<void>& ConnectResult) {
    if (ConnectResult.is_error()) {
      ADK_LOG_ERROR("BtControl::AttemptProfileConnect()::ConnectProfile failed");
      std::string err = "Connect failed: " + ConnectResult.error().message();

      SendBTErrorResponse(err, address);
      UpdateBTConnectingState(address, false);
    }
  });
}
 // Check if we already have an A2DP profile connected
bool BTControl::Private::CheckForExistingA2dpConnection(std::string &uuid)
{
  DeviceData::iterator it = device_data.begin();
  DeviceParameters *dp;
  ADK_LOG_DEBUG("Check for existing A2DP connection");
  for (it = device_data.begin(); it != device_data.end(); ++it) {
    DeviceDataMap *map_it = *it;
    for (DeviceDataMap::iterator tor = map_it->begin(); tor != map_it->end(); ++tor) {
      dp = tor->second;
      if (dp->connected) {
        ADK_LOG_DEBUG("Device connected to %s\n", dp->connected_uuid.c_str());
        if ((dp->connected_uuid == kA2dpSrcUUID) || (dp->connected_uuid == kA2dpSinkUUID)) {
          uuid = dp->connected_uuid;
          return true;
        }
      }
    }
  }
  ADK_LOG_DEBUG("No existing A2DP connection");
  return false;
}

void BTControl::Private::BTControlRXThread() {
  ADK_LOG_DEBUG("BTControl::BTControlRXThread()");

  ConnectivityCommand received_command;
  bool running = true;

  //  Wait for the BT control messages in the connectivityQueue
  while (running) {
    //  Get the input BT control commands from the connectivity queue
    system_wake_lock_toggle(false, kWakelockBt, 0);
    received_command = connectivity_queue->remove();
    system_wake_lock_toggle(true, kWakelockBt, 0);

    ADK_LOG_DEBUG("BTControl::BTControlRXThread()::command received: %d",
                   received_command.command);

    switch (received_command.command) {
      // Exit command from connectivity manager (internal)
      case CONNECTIVITY_MANAGER_EXIT_CMD: {
        ADK_LOG_DEBUG("BTControl::Exit command");
        running = false;
      }
      break;

      //  Enable BT
      case CONNECTIVITY_BT_ENABLE_CMD: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT enable command");

        //  TBD: get the current list of GetManagedObjects from BT-daemon once BT is enabled

        bool powered;
        std::string err;
        if (!adapter_interface->GetPowered(&powered, &err)) {
          ADK_LOG_ERROR("BTControl::Getpowered call failed, %s", err.c_str());
          SendBTErrorResponse("btdaemon_GetPowered_call_failed:" + err, "");
          break;
        }

        if (powered) {
          ADK_LOG_DEBUG("BTControl::BT already enabled in BT-daemon");

          if (!InitialiseBTWhenEnabled()) {
            ADK_LOG_ERROR("BTControl::InitialiseBTWhenEnabled() failed");
            SendBTEnableStatus(false);
          }
          break;
        }

        //  First update th BT state as disabled to avoid processing
        //  of any further commands whilst the BT-daemon is getting powered ON
        ConfigUpdateBTEnableState(false);

        EnableBT();

        //  The response is sent when the BT-daemon changes the "Powered" state.
        break;
      }
      //  Disable BT
      case CONNECTIVITY_BT_DISABLE_CMD: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT disable command");

        bool powered;
        std::string err;
        if (!adapter_interface->GetPowered(&powered, &err)) {
          ADK_LOG_ERROR("BTControl::Getpowered call failed %s", err.c_str());
          SendBTErrorResponse("btdaemon_GetPowered_call_failed:" + err, "");
          break;
        }

        if (!powered) {
          ADK_LOG_DEBUG("BTControl::BT already disabled in BT-daemon");

          //  Set BT as disabled
          ConfigUpdateBTEnableState(false);

          SendBTDisableStatus(true);
          break;
        }

        ADK_LOG_DEBUG("BTControl::disable BT");

        //  First update th BT state as disabled to avoid processing
        //  of any further commands whilst the BT-daemon is getting powered OFF
        ConfigUpdateBTEnableState(false);

        //  Power-OFF BT
        if (!adapter_interface->SetPowered(false, &err)) {
          ADK_LOG_ERROR("BTControl::Setpowered call failed %s", err.c_str());
          SendBTErrorResponse("btdaemon_SetPowered_call_failed:" + err, "");
        }

        //  The response is sent when the BT-daemon changes the "Powered" state.
        break;
      }

      case CONNECTIVITY_BT_GET_STATE_CMD: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT get state command");

        AdkMessage send_message;
        auto connected_msg = send_message.mutable_connectivity_bt_state();

        bool powered;
        std::string err;
        if (!adapter_interface->GetPowered(&powered, &err)) {
          ADK_LOG_ERROR("BTControl::Getpowered call failed, %s", err.c_str());
          SendBTErrorResponse("btdaemon_GetPowered_call_failed:" + err, "");
          break;
        }

        if (powered) {
          ADK_LOG_DEBUG("BTControl::BT is enabled");
          connected_msg->set_status("enabled");
        } else {
          ADK_LOG_DEBUG("BTControl::BT is disabled");
          connected_msg->set_status("disabled");
        }

        bool discoverable;
        if (!adapter_interface->GetDiscoverable(&discoverable, &err)) {
          ADK_LOG_ERROR("BTControl::GetDiscoverable call failed, %s", err.c_str());
          SendBTErrorResponse("btdaemon_GetDiscoverable_call_failed:" + err, "");
          break;
        }
        connected_msg->set_discoverable(discoverable);

        // Currently, if the adapter is enabled it is also connectable
        connected_msg->set_connectable(powered);

        bool discovering;
        if (!adapter_interface->GetDiscovering(&discovering, &err)) {
          ADK_LOG_ERROR("BTControl::GetDiscovering call failed, %s", err.c_str());
          SendBTErrorResponse("btdaemon_GetDiscovering_call_failed:" + err, "");
          break;
        }
        connected_msg->set_discovering(discovering);

        // If there are any pending connections the we are connecting
        connected_msg->set_connecting(GetConnectingDeviceCount());
        connected_msg->set_connected_count(GetConnectedDeviceCount());

        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
          ADK_LOG_DEBUG("BTControl:: SENDING MESSAGE: connectivity_bt_state()");

          if (!message_service_->Send(send_message)) {
            ADK_LOG_ERROR("BT-Control:: ERROR: FAILED TO SEND MESSAGE");
          }
        } else {
          ADK_LOG_ERROR("BTControl::connectivity_bt_state() message not Initialised");
        }
        break;
      }

      //  Set discoverable
      case CONNECTIVITY_BT_SET_DISCOVERABLE_CMD: {
        ADK_LOG_DEBUG("BTControl::set discoverable command");

        int timeout;

        if (!BTEnabledInConfig()) {
          ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
          SendBTErrorResponse("set_discoverable_bt_not_enabled", "");
          break;
        }

        //  Check if timeout is in the payload
        if(!received_command.payload_adk_ipc.connectivity_bt_setdiscoverable().has_timeout()){
            ADK_LOG_ERROR("BTControl::BTControlRXThread(): no timeout");
            SendBTErrorResponse("make_discoverable_invalid parameter", "");
            break;
        }
        timeout = received_command.payload_adk_ipc.connectivity_bt_setdiscoverable().timeout();
        ADK_LOG_ERROR("BTControl::BT timeout: %d", timeout);


        adapter_interface->SetDiscoverableTimeout(timeout);
        adapter_interface->SetDiscoverable(true);
        break;
      }

      //  Exit discoverable mode
      case CONNECTIVITY_BT_EXIT_DISCOVERABLE_CMD: {
        ADK_LOG_DEBUG("BTControl::exit discoverable  mode command");

        if (!BTEnabledInConfig()) {
          ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
          SendBTErrorResponse("exit_discoverable_bt_not_enabled", "");
          break;
        }

        //  Invoke adapter interface to exit discoverable mode
        //  Response to ADK-IPC is sent when property changed notification
        //  (CONNECTIVITY_BT_ADAPTER_DISCOVERABLE_CHANGE_IND) is received.
        adapter_interface->SetDiscoverable(false);
        break;
      }

      //  Start scan
      case CONNECTIVITY_BT_START_SCAN_CMD: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT scan start command");

        if (!BTEnabledInConfig()) {
          ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
          SendBTErrorResponse("bt_not_enabled", "", "start_scan");
          break;
        }

        //  Start scan(discovery)
        adapter_interface->StartDiscovery();

        //  The response is sent when the BT-daemon sends the scan results
        break;
      }

      //  Stop scan
      case CONNECTIVITY_BT_STOP_SCAN_CMD: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT scan stop command");

        if (!BTEnabledInConfig()) {
          ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
          SendBTErrorResponse("bt_not_enabled", "", "stop_scan");
          break;
        }

        // If already stopped, send the status but call StopDiscovery anyway
        // because there might already be a StartDiscovery in flight which has
        // not yet been actioned.
        bool disc;
        if (adapter_interface->GetDiscovering(&disc)) {
          if (!disc) {
            SendBTScanStoppedStatus();
          }
        }

        //  Stop scan (discovery)
        adapter_interface->StopDiscovery();
        break;
      }

      //  Pair BT
      case CONNECTIVITY_BT_PAIR_CMD: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT pair command");

        if (!BTEnabledInConfig()) {
          ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
          SendBTErrorResponse("bt_not_enabled", "", "pair");
          break;
        }

        if(!received_command.payload_adk_ipc.connectivity_bt_pair().has_address()){
            ADK_LOG_ERROR("BTControl::BTControlRXThread(): no BT address");
            SendBTErrorResponse("invalid_address", "", "pair");
            break;
        }
        std::string address = received_command.payload_adk_ipc.connectivity_bt_pair().address();
        ADK_LOG_DEBUG("BTControl::address: %s", address.c_str());

        //  Check if the BT is in the interface list or not
        DeviceParameters *device_params = GetDeviceData(address);
        if (device_params == nullptr) {
          ADK_LOG_DEBUG("BTControl::address: %s device not available",
                        address.c_str());

          SendBTErrorResponse("device_not_in_interface_list", address, "pair");
          break;
        }

        //  Check if the device is already paired or not
        if (device_params->paired) {
          ADK_LOG_ERROR(
              "BTControl::BTControlRXThread(): device already paired");
          SendBTErrorResponse("device_already_paired", address, "pair");
          break;
        }

        //  Record the fact that we requested pairing - this is used later
        //  to decide if we should connect a profile when pairing is complete.
        requested_pairing_address_ = address;
        ADK_LOG_DEBUG("Device Pair");
        device_params->device_interface->Pair(
                  [this, address](const core::dbus::Result<void>& PairResult) {
          if (PairResult.is_error()) {
            std::string err = "Pair failed: " + PairResult.error().message();
            SendBTErrorResponse(err, address);
            requested_pairing_address_ = "";
          }
        });

        ADK_LOG_DEBUG("BTControl::BTControlRXThread():Pair invoked");

        //  The response is sent when the BT-daemon changes the "Paired" state.
        break;
      }

      //  Connect BT
      case CONNECTIVITY_BT_CONNECT_CMD: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT connect command");

        //  Check if BT is enabled or not
        if (!BTEnabledInConfig()) {
          ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
          SendBTErrorResponse("bt_not_enabled", "", "connect");
          break;
        }
        //  Check if endpoints are registered
        if (!endpoints_registered) {
            ADK_LOG_ERROR("BTControl::BTControlRXThread():No media enpoints registered");
            SendBTErrorResponse("bt_no_media_endpoints_registered", "", "connect");
            break;
        }

        std::string address;

        // Check if the input message contains peer bt address or not,
        // if not try to get the address from config db file
        if (!received_command.payload_adk_ipc.connectivity_bt_connect().has_address()){
            ADK_LOG_ERROR("BTControl::BTControlRXThread(): no BT address");
            if (last_connected_device_.connected_addr.empty()) {
              ADK_LOG_ERROR("BTControl::BTControlRXThread():peer device entry not present");
              SendBTErrorResponse("bt_last_connected_peer_device_entry_missing", "","connect");
              break;
            }
            address = last_connected_device_.connected_addr;
            if (address.compare(kBTInvalidDeviceAddr) == 0) {
              ADK_LOG_ERROR("BTControl::BTControlRXThread():peer device entry empty");
              SendBTErrorResponse("bt_last_connected_peer_device_empty", "", "connect");
              break;
            }
        } else {
          address = received_command.payload_adk_ipc.connectivity_bt_connect().address();
        }

        //  Check if the BT is in the interface list or not
        DeviceParameters *device_params = GetDeviceData(address);
        if (device_params == nullptr) {
          ADK_LOG_DEBUG("BTControl::address: %s device not available",
                        address.c_str());
          SendBTErrorResponse("device_not_in_interface_list", address, "connect");
          break;
        }
        //  Check if the device is connected or not
        if (device_params->connected) {
          ADK_LOG_ERROR(
              "BTControl::BTControlRXThread(): device already connected");
          SendBTErrorResponse("device_already_connected", address, "connect");
          // Also send a BT Connected Status message.
          SendBTConnectStatus(address);
          break;
        }
        AttemptProfileConnect(address);
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():Connect initiated");
        //  The response is sent when BT-daemon changes the "Connected" state.
        break;
      }

      //  Disconnect BT
      case CONNECTIVITY_BT_DISCONNECT_CMD: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT disconnect command");

        if (!BTEnabledInConfig()) {
          ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
          SendBTErrorResponse("bt_not_enabled", "", "disconnect");
          break;
        }

        std::string address;

        // Check if the input message contains peer bt address or not,
        // if not try to get the address from config db file
        if (!received_command.payload_adk_ipc.connectivity_bt_disconnect().has_address()){
            ADK_LOG_ERROR("BTControl::BTControlRXThread(): no BT address");

            //  Use the last connected device if possible
            if (last_connected_device_.connected_addr.empty()) {
              ADK_LOG_ERROR("BTControl::BTControlRXThread():peer device entry not present");
              SendBTErrorResponse("bt_last_connected_peer_device_entry_missing", "", "disconnect");
              break;
            }
            address = last_connected_device_.connected_addr;
            if (address.compare(kBTInvalidDeviceAddr) == 0) {
              ADK_LOG_ERROR("BTControl::BTControlRXThread():peer device entry empty");
              SendBTErrorResponse("bt_last_connected_peer_device_empty", "", "disconnect");
              break;
            }
        } else {
          address = received_command.payload_adk_ipc.connectivity_bt_disconnect().address();
          ADK_LOG_DEBUG("BTControl::address: %s", address.c_str());
        }

        DeviceParameters *device_params = GetDeviceData(address);
        if (device_params == nullptr) {
          ADK_LOG_DEBUG("BTControl::address: %s device not available",
                        address.c_str());

          SendBTErrorResponse("device_not_in_interface_list", address, "disconnect");
          break;
        }

        if (device_params->device_interface == nullptr) {
          ADK_LOG_DEBUG("BTControl::%s device object not created",
                        address.c_str());

          SendBTErrorResponse("device_object_not_created", address, "disconnect");
          break;
        }

        if (!device_params->connected) {
          ADK_LOG_ERROR("BTControl::device :%s not yet connected",
                        address.c_str());

          SendBTErrorResponse("device_not_connected", address, "disconnect");
          break;
        }

        // Disconnect the BT device
        device_params->device_interface->Disconnect();
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():Disconnect invoked");

        break;
      }

      //  Clear paired list
      case CONNECTIVITY_BT_CLEAR_PAIRED_LIST_CMD: {
        ADK_LOG_DEBUG(
            "BTControl::BTControlRXThread():"
            "BT clear paired list ");

        if (!BTEnabledInConfig()) {
          ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
          SendBTErrorResponse("bt_not_enabled", "", "clear_paired_list");
          break;
        }

        DeviceData::iterator it = device_data.begin();
        DeviceParameters *device_params;

        for (it = device_data.begin(); it != device_data.end(); ++it) {
          DeviceDataMap *map_it = *it;
          for (DeviceDataMap::iterator tor = map_it->begin();
               tor != map_it->end(); ++tor) {
            device_params = tor->second;
            if (device_params) {
              if (device_params->paired) {
                ADK_LOG_DEBUG("BTControl::removing paired device: %s",
                              tor->first.c_str());

                adapter_interface->RemoveDevice(device_params->object_path);
                device_params->paired = false;
              }
            }
          }
        }
        // Delete our last connected device info
        BTUpdateLastConnectedPeerDeviceAndUUID("","");
        SendBTClearPairedStatus(true);

        break;
      }

      //  Unpair the input address
      case CONNECTIVITY_BT_UNPAIR_CMD: {
        ADK_LOG_DEBUG(
            "BTControl::BTControlRXThread():"
            "BT unpair device ");

        if (!BTEnabledInConfig()) {
          ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
          SendBTErrorResponse("bt_not_enabled", "", "unpair");
          break;
        }

        if(!received_command.payload_adk_ipc.connectivity_bt_unpair().has_address()){
             ADK_LOG_ERROR("BTControl::BTControlRXThread(): no BT address");
             SendBTErrorResponse("invalid_address", "", "unpair");
             break;
         }
         std::string address = received_command.payload_adk_ipc.connectivity_bt_unpair().address();
         ADK_LOG_DEBUG("BTControl::address: %s", address.c_str());

        //  Check if the BT is in the interface list or not
        DeviceParameters *device_params = GetDeviceData(address);
        if (device_params == nullptr) {
          ADK_LOG_DEBUG("BTControl::address: %s device not available",
                        address.c_str());
          SendBTErrorResponse("device_not_in_interface_list", address, "unpair");
          break;
        }

        //  Check if the device is paired or not
        if (!device_params->paired) {
          ADK_LOG_ERROR("BTControl::BTControlRXThread(): device not paired");
          SendBTErrorResponse("device_not_paired", address, "unpair");
          break;
        }

        ADK_LOG_DEBUG("BTControl::removing paired device: %s", address.c_str());
        adapter_interface->RemoveDevice(device_params->object_path);
        break;
      }

      //  Get paired list
      case CONNECTIVITY_BT_GET_PAIRED_LIST_CMD: {
        ADK_LOG_DEBUG(
            "BTControl::BTControlRXThread():"
            "BT get paired list ");

        SendBTPairedDeviceList();
        break;
      }

      //  Property change notifications from BT-daemon

      //  Powered change indication from BT-daemon
      case CONNECTIVITY_BT_ADAPTER_POWER_CHANGE_IND: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT adapter powered in");
        std::string powered;

        //  Check if BT address is in the payload
        if (received_command.payload_btdaemon.find("powered") ==
            received_command.payload_btdaemon.end()) {
          ADK_LOG_ERROR("BTControl::powered missing from BT-daemon");
          break;
        }

        powered = received_command.payload_btdaemon.find("powered")->second;

        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT-daemon powered: %s",
                      powered.c_str());

        if (powered == "true") {
          ADK_LOG_DEBUG("BTControl::BTControlRXThread(): Powered = true");

          if (!InitialiseBTWhenEnabled()) {
            ADK_LOG_ERROR("BTControl::InitialiseBTWhenEnabled() failed");
            SendBTEnableStatus(false);
          }

        } else {
          ADK_LOG_DEBUG("BTControl::BTControlRXThread():Powered = false");
          ConfigUpdateBTEnableState(false);
          SendBTDisableStatus(true);
        }
        break;
      }

      //  Discoverable change indication from BT-daemon
      case CONNECTIVITY_BT_ADAPTER_DISCOVERABLE_CHANGE_IND: {
        ADK_LOG_DEBUG("BTControl::BT adapter discoverable ind");

        std::string discoverable_ind;
        AdkMessage send_message;
        auto connected_msg =
            send_message.mutable_connectivity_bt_discoverable();

        //  Check if BT address is in the payload
        if (received_command.payload_btdaemon.find("discoverable") ==
            received_command.payload_btdaemon.end()) {
          ADK_LOG_ERROR("BTControl::discoverable flag missing from BT-daemon");
          break;
        }

        discoverable_ind =
            received_command.payload_btdaemon.find("discoverable")->second;

        connected_msg->set_status(discoverable_ind);
        ADK_LOG_DEBUG("BTControl::Sending BT set discoverable: %s response ",
                      discoverable_ind.c_str());

        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
          ADK_LOG_DEBUG("BTControl::SENDING MESSAGE:connectivity_bt_discoverable()");

          if (!message_service_->Send(send_message)) {
            ADK_LOG_ERROR("BTControl::ERROR: FAILED TO SEND MESSAGE");
          }
        } else {
          ADK_LOG_ERROR("BTControl::connectivity_bt_discoverable() message not Initialised");
        }

        break;
      }

      //  Dicoverable change indication from BT-daemon
      case CONNECTIVITY_BT_ADAPTER_DISCOVERING_CHANGE_IND: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT adapter discov in");
        std::string discovering_ind;
        // Check if BT address is in the payload
        if (received_command.payload_btdaemon.find("discovering") ==
            received_command.payload_btdaemon.end()) {
          ADK_LOG_ERROR("BTControl::discovering missing BT-daemon");
          break;
        }

        discovering_ind =
            received_command.payload_btdaemon.find("discovering")->second;

        ADK_LOG_DEBUG("BTControl::from BT-daemon discovering: %s ",
                      discovering_ind.c_str());

        if (discovering_ind == "true") {
          ADK_LOG_DEBUG("BTControl::BTControlRXThread():Discovering  = true");
        } else {
          ADK_LOG_DEBUG("BTControl::BTControlRXThread():Discovering  = false");
          // Send a notification that the scan has stopped
          SendBTScanStoppedStatus();
        }

        break;
      }

      //  Registered Endpoints change indication from BT-daemon
      case CONNECTIVITY_BT_ADAPTER_REGISTERED_ENDPOINTS_CHANGE_IND: {
        ADK_LOG_DEBUG("BTControl::Registered endpoints change ind");
        std::string endpoints =
            received_command.payload_btdaemon.find("endpoints")->second;
        ADK_LOG_DEBUG("BTControl::Endpoints: %s", endpoints.c_str());

        if (!endpoints_registered && !endpoints.empty()) {
          ADK_LOG_DEBUG("BTControl::At least one endpoint now registered");
          endpoints_registered = true;

          //  Read the peer device BT address from the config database
          if (last_connected_device_.connected_addr.empty() ||
              last_connected_device_.connected_addr.compare(kBTInvalidDeviceAddr) == 0) {
            ADK_LOG_DEBUG("BTControl::No device awaiting auto-connection");
            break;
          }

          //  Attempt auto-connection if appropriate
          if (auto_connect) {
            ADK_LOG_DEBUG(
                "BTControl::Initiate previously suppressed auto-connect with "
                "paired device: %s", last_connected_device_.connected_addr.c_str());
            AttemptProfileConnect(last_connected_device_.connected_addr, true);
          }
          else {
            ADK_LOG_DEBUG(
                "BTControl::No device awaiting auto-connection, or "
                "auto-connect disabled");
          }
        } else if (endpoints_registered && endpoints.empty()) {
          ADK_LOG_DEBUG("BTControl::All endpoints de-registered");
          endpoints_registered = false;
        }
        break;
      }

      //  Object manager InterfaceAdded indication from BT-daemon
      case CONNECTIVITY_BT_INTERFACE_ADDED_IND: {
        std::string address =
            received_command.payload_btdaemon.find("address")->second;

        if (address.empty()) {
          ADK_LOG_ERROR("BTControl::BLUEZ_INTERFACE_ADDED_IND(): Empty Address");
          break;
        }

        std::string connected =
            received_command.payload_btdaemon.find("connected")->second;

        std::string paired =
            received_command.payload_btdaemon.find("paired")->second;

        std::string name =
            received_command.payload_btdaemon.find("name")->second;

        std::string connected_a2dp_uuid =
            received_command.payload_btdaemon.find("connected_a2dp_uuid")->second;
        std::string cod =
            received_command.payload_btdaemon.find("class")->second;

        core::dbus::types::ObjectPath object_path =
            core::dbus::types::ObjectPath(
            received_command.payload_btdaemon.find("object_path")->second);

        ADK_LOG_DEBUG("BTControl::InterfaceAdded ind address: %s path: %s ",
                      address.c_str(), object_path.as_string().c_str());

        DeviceParameters *device_params = GetDeviceData(address);
        if (device_params != nullptr) {
          // Since this is a new interface we should delete the old parameters
          // Since the device_interface is a shared pointer we must delete the
          // device_params to remove the old interface

          delete device_params;
          // Delete the entry in the device_data vector of map pointers
          for (auto vector_map_entry = device_data.begin() ;
               vector_map_entry != device_data.end() ; ) {
            // since it is vector of map pointers we need to dereference the
            // iterator
            bool erased = false;
            auto map_ptr = *vector_map_entry;
            if (map_ptr != nullptr) {
              // If the address exists in the map. erase the map from the vector
              if (map_ptr->find(address) != map_ptr->end()) {
                 vector_map_entry = device_data.erase(vector_map_entry);
                 erased = true;
              }
            }
            if (!erased) {
              ++vector_map_entry;
            }
          }
        }
        // Create a new device_params for the new device interface
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():++ entry at the end");

        device_params = new DeviceParameters;
        DeviceDataMap *device_map = new DeviceDataMap;

        // Insert the new device data
        device_map->insert(std::pair<std::string, DeviceParameters *>(
           address, device_params));
        InsertDeviceData(device_map);

        ADK_LOG_DEBUG("BTControl::BTControlRXThread():update device params");

        device_params->connected = (connected == "true") ? true : false;
        device_params->connecting = false;
        device_params->paired = (paired == "true") ? true : false;
        device_params->object_path = object_path;
        device_params->name = name;
        device_params->uuids = received_command.btdaemon_uuids;

        //  Create the device interface as the peer side also
        //  can initiate a connection. The BT-control can then get
        //  the "Property" changed notifications for these devices as well.
        //  This is only required if the BT-control should
        //  output connect/pair/disconnect initiated from a peer BT device
        //  on the ADK-IPC bus.
        CreateDeviceInterfaceAndRegisterCb(address, device_params);

        //  Attempt to Auto connect with a paired device
        if (auto_connect) {
          AttemptProfileConnect(address, true);
        }

        //  Send the interface added as scan result if asked to discover the peer
        //  devices.
        bool discovering_state;
        if (adapter_interface->GetDiscovering(&discovering_state)) {
          if (discovering_state) {
            SendBTScanStatus(address, name);
            // send bt scan status ext
            SendBTScanStatusExt(address, name, cod);
         }
        } else {
          ADK_LOG_ERROR("BTControl::GetDiscovering call failed - btdaemon may not be up");
          SendBTErrorResponse("btdaemon_GetDiscovering_call_failed", "");
        }
        break;
      }

      case CONNECTIVITY_BT_DEVICE_UUIDS_CHANGED_IND:
      {
        std::string address =
            received_command.payload_btdaemon.find("address")->second;
        DeviceParameters *device_params = GetDeviceData(address);
        device_params->uuids = received_command.btdaemon_uuids;
        ADK_LOG_DEBUG(
            "BTControl::UUIDs updated for %s (paired:%d, connected:%d)",
            address.c_str(), device_params->paired, device_params->connected);
        // If paired and connected (ACL up), but there are no profile UUIDs
        // currently connected, and none pending connection, then initiate
        // connection of preferred profiles as there may now be some of interest
        // (and otherwise the ACL will timeout and the link will be dropped).

        // If we initiated the pair request to this device then connect an A2DP profile now.
        // If this pairing is as a result of an incoming pair request/indication then
        // we do not want to initiate an A2DP connection.
        if (address == requested_pairing_address_ && device_params->connected) {
          ADK_LOG_DEBUG(
              "BTControl::No currently connected or connecting UUIDs, "
              "initiate connection of preferred profiles with new UUIDs");
          AttemptProfileConnect(address);
          // Reset the requested pair address
          requested_pairing_address_ = "";
        } else {
          ADK_LOG_DEBUG("Not connecting A2DP profile right now. Pair requested ?%s "\
                        "Paired? %d "\
                        "Connected? %d "\
                        "connected_UUIDs empty? %d "\
                        "connecting_UUIDs empty? %d",
                        requested_pairing_address_, device_params->paired,
                        device_params->connected, device_params->connected_uuid.empty(),
                        device_params->connecting_uuid.empty());
        }

        //  Auto connect with a paired device if
        //  it was the last connected device and is currently not connected
        if (auto_connect) {
          AttemptProfileConnect(address, true);
        }
        SendBTRemoteProp(address); // additional
        break;
      }

    case CONNECTIVITY_BT_DEVICE_CONNECTED_A2DP_UUID_CHANGED_IND:
    {
      ADK_LOG_DEBUG("HANDLE CONNECTED A2DP UUID CHANGE");
      std::string address =
          received_command.payload_btdaemon.find("address")->second;

      DeviceParameters *device_params = GetDeviceData(address);
      std::string connected_a2dp_uuid =
        received_command.payload_btdaemon.find("connected_a2dp_uuid")->second;

      // If we have connected to either of the A2DP profiles then store it in
      // the connected_uuid member. Note that the connected_uuids are from the local
      // point of view, so we need to store the peer's A2DP UUID so that we can
      // reconnect to it later if need be.
      if ((connected_a2dp_uuid == kA2dpSrcUUID) || (connected_a2dp_uuid == kA2dpSinkUUID)) {
        device_params->connected_uuid = (connected_a2dp_uuid == kA2dpSrcUUID ? kA2dpSinkUUID : kA2dpSrcUUID);
        device_params->connecting_uuid.clear();
        ADK_LOG_DEBUG("Handle Connected UUID: (peer A2DP %s)", connected_a2dp_uuid);
        BTUpdateLastConnectedPeerDeviceAndUUID(address, device_params->connected_uuid);
      }
      break;
    }

      //  InterfaceRemoved indication from BT-daemon
      case CONNECTIVITY_BT_INTERFACE_REMOVED_IND: {
        core::dbus::types::ObjectPath object_path =
            core::dbus::types::ObjectPath(
                received_command.payload_btdaemon.find("object_path")
                    ->second);

        ADK_LOG_DEBUG("BTControl::BT interface removed ind path: %s",
                      object_path.as_string().c_str());

        DeviceData::iterator it = device_data.begin();
        DeviceParameters *device_params;
        DeviceDataMap *map_it;
        bool remove_device = false;
        int index = 0;

        for (it = device_data.begin(); it != device_data.end(); ++it, ++index) {
          DeviceDataMap *map_it = *it;

          for (DeviceDataMap::iterator tor = map_it->begin();
               tor != map_it->end(); ++tor) {
            device_params = tor->second;
            if (device_params) {
              if (device_params->object_path == object_path) {
                ADK_LOG_DEBUG("BTControl::removing device: %s at :%d ",
                              tor->first.c_str(), index);
                remove_device = true;
                break;
              }
            }
          }
          //  Break from the DeviceData iterator for-loop
          if (remove_device) {
            break;
          }
        }
        //  Remove the entry
        if (remove_device) {
          //  Delete the device_params, including the device_interface created
          delete device_params;
          device_data.erase(device_data.begin() + index);
        }

        break;
      }

      //  Paired indication from BT-daemon
      case CONNECTIVITY_BT_DEVICE_PAIRED_IND: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT device paired ind");

        std::string address;
        std::string paired;
        std::string name;

        //  Check if BT address is in the payload

        if (received_command.payload_btdaemon.find("address") ==
            received_command.payload_btdaemon.end()) {
          ADK_LOG_ERROR("BTControl::paired ind address err from BT-daemon");
          break;
        }
        address = received_command.payload_btdaemon.find("address")->second;

        //  Check if "paired" indication is in the payload
        if (received_command.payload_btdaemon.find("paired") ==
            received_command.payload_btdaemon.end()) {
          ADK_LOG_ERROR("BTControl::paired missing from BT-daemon");
          break;
        }
        paired = received_command.payload_btdaemon.find("paired")->second;

        ADK_LOG_DEBUG("BTControl::BT-daemon address: %s paired: %s",
                      address.c_str(), paired.c_str());

        DeviceParameters *device_params = GetDeviceData(address);
        if (device_params == nullptr) {
          //  Shouldn't have reached here - there should be a device entry!
          ADK_LOG_ERROR("BTControl::paired ind addr: %s device not available",
                        address.c_str());
        } else {
          name = device_params->name;
        }

        if (paired == "true") {
          UpdateBTPairedState(address, true);
          SendBTPairStatus(address, name, true);
        } else {
          UpdateBTPairedState(address, false);
          SendBTPairStatus(address, name, false);
        }

        // Now send paired device list as well
        SendBTPairedDeviceList();
        break;
      }

      //  Connect indication from BT-daemon
      case CONNECTIVITY_BT_DEVICE_CONNECTED_IND: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT device connect ind");

        std::string address;
        std::string connected;

        //  Check if BT address is in the payload
        if (received_command.payload_btdaemon.find("address") ==
            received_command.payload_btdaemon.end()) {
          ADK_LOG_ERROR("BTControl::connected ind address err from BT-daemon");
          break;
        }
        address = received_command.payload_btdaemon.find("address")->second;

        //  Check if "connected" flag is in the payload
        if (received_command.payload_btdaemon.find("connected") ==
            received_command.payload_btdaemon.end()) {
          ADK_LOG_ERROR("BTControl::connected ind connected missing BT-daemon");
          break;
        }
        connected = received_command.payload_btdaemon.find("connected")->second;

        ADK_LOG_DEBUG("BTControl::address: %s connected: %s", address.c_str(),
                      connected.c_str());
        UpdateBTConnectingState(address, false);

        if (connected == "true") {
          UpdateBTConnectedState(address, true);
          SendBTConnectStatus(address);
          SendBTConnectExtStatus(address); // additional
        } else {
          UpdateBTConnectedState(address, false);
          SendBTDisconnectStatus(address);
        }
        break;
      }

      case CONNECTIVITY_BT_GET_NAME_CMD: {
        ADK_LOG_DEBUG("BTControl::GetName");

        std::string name, err;
        if(!adapter_interface->GetAlias(name, &err)) {
          ADK_LOG_ERROR("BTControl::Getalias call failed, %s", err);
          SendBTErrorResponse("btdaemon_GetAlias_call_failed:" + err, "");
          break;
        }

        AdkMessage send_message;
        auto name_msg = send_message.mutable_connectivity_bt_name();
        name_msg->set_name(name);

        if (!message_service_->Send(send_message)) {
          ADK_LOG_ERROR("BTControl:: Error: Failed to send btname message");
        }
        break;
      }

      //  BlueZ service unregistered indication
      case CONNECTIVITY_BLUEZ_SERVICE_UNREGISTERED_IND: {
        ADK_LOG_ERROR("BTControl::BTControlRXThread():BlueZ service unregistered ind");

        // It's not expected that the BlueZ service will get unregistered during run time,
        // so send this info in the ADK-IPC bus
        SendBTErrorResponse("bt_bluez_service_unregistered", "");

        // Clear the btdaemon (org.bluez) related internal data in CM

        // Delete the device data entries (passed by btdaemon via BLUEZ_INTERFACE_ADDED_IND message)
        DeleteDeviceData();

        // There shouldn't be any media endpoints registered when "org.bluez" is unregistered
        endpoints_registered = false;

        break;
      }

      //  BlueZ service registered indication
      case CONNECTIVITY_BLUEZ_SERVICE_REGISTERED_IND: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BlueZ service registered ind");

        // It's not expected that the BlueZ service will get registered (restarted) during run time,
        // so send this info in the ADK-IPC bus
        SendBTErrorResponse("bt_bluez_service_registered", "");

        // Re-enable BT if BT is not disabled by the user (BT enable config key in the database)
        // and if auto re-enable is allowed in configuration
        if (BTEnabledInConfig() && AutoReEnableBT()) {
          // BT is still enabled in config database, so re-enable BT
          ADK_LOG_DEBUG("BTControl::Re-enable BT");

          EnableBT();
        } else {
          ADK_LOG_DEBUG("BTControl::not re-enabling BT as it's disabled in config file");
        }
        break;
      }

      case CONNECTIVITY_BT_SET_NAME_CMD: {
        ADK_LOG_DEBUG("BTControl::SetName");

        if(!received_command.payload_adk_ipc.connectivity_bt_setname().has_name()) {
          ADK_LOG_ERROR("BTControl::BTControlRXThread(): no BT name included in message");
          SendBTErrorResponse("no_bt_name_in_message", "");
          break;
        }

        std::string name = received_command.payload_adk_ipc.connectivity_bt_setname().name();
        std::string error_message;
        if(!UpdateBTName(name, error_message)) {
          //ADK_LOG output in UpdateBTName(...)
          SendBTErrorResponse(error_message, "", "set_name");
          break;
        }

        AdkMessage reply_message;
        auto name_msg = reply_message.mutable_connectivity_bt_name();
        name_msg->set_name(name);

        if (!message_service_->Send(reply_message)) {
          ADK_LOG_ERROR("BTControl:: Error: Failed to send message");
        }

        break;
      }
      // prop update indication
      case CONNECTIVITY_BT_GET_DEVICE_PROP_CMD: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT get remote prop cmd");
        //  Check if BT is enabled or not
        if (!BTEnabledInConfig()) {
          ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
          SendBTErrorResponse("bt_not_enabled", "", "get_device_prop");
          break;
        }
        std::string address;
        // Check if the input message contains peer bt address or not,
        // if not try to get the address from config db file
        address = received_command.payload_adk_ipc.connectivity_bt_get_remote_prop().address();
        SendBTRemoteProp(address); // additional
        break;
      }

      case CONNECTIVITY_BT_DEVICE_CONNECTED_EXT_IND: {
        std::string address;
        if (received_command.payload_btdaemon.find("address") ==
          received_command.payload_btdaemon.end()) {
          ADK_LOG_ERROR("BTControl::connected_ext ind address err from BT-daemon");
          break;
        }
        address = received_command.payload_btdaemon.find("address")->second;
        SendBTConnectExtStatus(address);
        break;
      }
      default:
        ADK_LOG_ERROR("BTControl::Command not yet supported: %d",
                      received_command.command);
        SendBTErrorResponse("command_not_supported", "");
        break;
    }
  }
  ADK_LOG_DEBUG("BTControl::RxThread exiting");
}
//   Private methods

//  Get the BT enabled state in the config file
bool BTControl::Private::BTEnabledInConfig() {
  bool state;
  if (connectivity_bt_config->Read(&state,
                                   adk::Connectivity::keys::bt::kBTEnable)) {
    ADK_LOG_DEBUG("BTControl::BTEnabledInConfig():BT enable get state: %d",
                  state);
    return state;
  } else {
    ADK_LOG_ERROR("BTControl::BTEnabledInConfig():BT enable state read failed");
    //  TO-DO: Panic here
    return false;
  }
}

//  Get the BT auto re-enable configuration
bool BTControl::Private::AutoReEnableBT() {
  bool state;
  if (connectivity_bt_config->Read(&state, adk::Connectivity::keys::bt::kBTAutoReEnable)) {
    ADK_LOG_DEBUG("BTControl::AutoReEnableBT():BT auto re-enable get state: %d",
                  state);
    return state;
  } else {
    ADK_LOG_ERROR("BTControl::AutoReEnableBT():BT auto re-enable key read failed");

    // Set auto re-enable of BT if the config key doesn't exist or failed to read
    return true;
  }
}

bool BTControl::Private::SendBTPairedDeviceList(void) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_bt_pairlist();

  if (!BTEnabledInConfig()) {
    ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
    SendBTErrorResponse("bt_not_enabled", "", "send_paired_device_list");
    return false;
  }

  DeviceData::iterator it = device_data.begin();
  DeviceParameters *device_params;

  ADK_LOG_DEBUG("BTControl::GetBTPariedList()");
  std::string address;
  for (it = device_data.begin(); it != device_data.end(); ++it) {
    DeviceDataMap *map_it = *it;
    for (DeviceDataMap::iterator tor = map_it->begin();
                    tor != map_it->end(); ++tor) {
      auto paired_list = connected_msg->add_bt_pair_list();
      device_params = tor->second;
      if (device_params) {
        if (device_params->paired) {
          ADK_LOG_DEBUG("BTControl::BT paired device: %s name: %s",
                          tor->first.c_str(), device_params->name.c_str());

          //  Read the remote device name if it's empty
          if (device_params->name.empty()) {
            ADK_LOG_DEBUG("BTControl::Read device name");
            std::string name;
            if (device_params->device_interface->GetRemoteName(&name)) {
              device_params->name = name;
            }
          }

          //  Add the address and name in the paired list
          paired_list->set_address(tor->first);
          paired_list->set_name(device_params->name);
          paired_list->set_connected(device_params->connected);
        }
      }
    }
  }

  ADK_LOG_DEBUG("BTControl::Sending BT paired list response");

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("BTControl::SENDING MESSAGE:connectivity_bt_pairlist()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("BTControl::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("BTControl:: connectivity_bt_pairlist() message not Initialised");
  }

  return true;
}

//  Update the BT enabled state in the config file
bool BTControl::Private::ConfigUpdateBTEnableState(const bool state) {
  if (connectivity_bt_config->Write(state,
                                    adk::Connectivity::keys::bt::kBTEnable)) {
    ADK_LOG_DEBUG("BTControl::ConfigUpdateBTEnableState():BT enable state: %d",
                  state);
    return true;
  } else {
    ADK_LOG_ERROR(
        "BTControl::ConfigUpdateBTEnableState():BT enable write failed");
    return false;
  }
}

// Return connected UUID or empty string if Address is not valid
std::string BTControl::Private::GetConnectedUUIDFromAddress(std::string &address) {
  DeviceParameters *device_params = GetDeviceData(address);
  if (device_params == nullptr) {
    ADK_LOG_ERROR("BTControl::GetUUIDFromAddress: %s device not available",
                  address.c_str());
    return "";
  }

  return device_params->connected_uuid;
 }

// Get the last connected peer device address and UUID from config file
bool BTControl::Private::BTReadLastConnectedPeerDeviceAndUUID(LastConnectedDevice * lcd) {
bool ret = false;

  if (connectivity_states_config->Read(&lcd->connected_addr,
    adk::Connectivity::keys::bt::kBTLastConnectedPeerDevice)) {
    ADK_LOG_DEBUG("BTControl::BTReadLastConnectedPeerDeviceAndUUID()::Peer device addr: %s",
    lcd->connected_addr.c_str());
    ret = true;
  } else {
    ADK_LOG_ERROR("BTControl::BTReadLastConnectedPeerDeviceAndUUID():peer device addr read failed");
    return false;
  }

  if (connectivity_states_config->Read(&lcd->connected_a2dp_uuid,
    adk::Connectivity::keys::bt::kBTLastConnectedProfileUUID)) {
    ADK_LOG_DEBUG("BTControl::BTReadLastConnectedPeerDeviceAndUUID()::UUID: %s",
      lcd->connected_a2dp_uuid.c_str());
    ret = true;
  } else {
    ADK_LOG_ERROR("BTControl::BTReadLastConnectedPeerDeviceAndUUID():UUID read failed");
    ret = false;
  }

  return ret;
}

// Update the last connected peer device address in config file
// For now we do not have atomic paired writes however it is highly unlikely
// that the BDADDR write will succeed but the UUID write fails.
bool BTControl::Private::BTUpdateLastConnectedPeerDeviceAndUUID(const std::string &peer_address,
    const std::string &uuid) {
  last_connected_device_.connected_addr = peer_address;
  last_connected_device_.connected_a2dp_uuid = uuid;
  ADK_LOG_DEBUG("Update last device %s and last UUID %s", peer_address.c_str(), uuid.c_str());
  if (connectivity_states_config->Write(last_connected_device_.connected_addr,
    adk::Connectivity::keys::bt::kBTLastConnectedPeerDevice, true)) {
  } else {
    ADK_LOG_ERROR("BTControl::BTUpdateLastConnectedPeerDevice():BT addr write failed");
    return false;
  }

  if (connectivity_states_config->Write(last_connected_device_.connected_a2dp_uuid,
    adk::Connectivity::keys::bt::kBTLastConnectedProfileUUID, true)) {
     ADK_LOG_DEBUG("Update last device UUID %s key %s apparently created",  uuid.c_str(),
         adk::Connectivity::keys::bt::kBTLastConnectedProfileUUID);
  } else {
    ADK_LOG_ERROR("BTControl::BTUpdateLastConnectedPeerDevice():UUID write failed");
    return false;
  }

  return true;
}


// Update the name of the BT adapter.
bool BTControl::Private::UpdateBTName(const std::string &name,
                                      std::string &error_message) {
  std::string current_name;
  std::string err;
  // Retrieve current name in case of failure to write to DB
  // to avoid adapter and DB having different values
  if(!adapter_interface->GetAlias(current_name, &err)) {
    ADK_LOG_ERROR("BTControl::UpdateBTName()::Failed to read name from adapter");
    error_message = "failed_to_set_adapter_name:" + err;
    return false;
  }

  if(current_name == name) {
    return true;
  }

  if(!adapter_interface->SetAlias(name, &err)) {
    ADK_LOG_ERROR("BTControl::UpdateBTName()::Failed to write name to adapter");
    error_message = "failed_to_set_adapter_name:" + err;
    return false;
  }

  if (!connectivity_bt_config->Write(
    name, adk::Connectivity::keys::bt::kBTDeviceName)) {
    ADK_LOG_ERROR("BTControl::UpdateBTName()::Failed to write name to DB");
    error_message = "failed_to_set_adapter_name";

    if(!adapter_interface->SetAlias(current_name, &err)) {
      ADK_LOG_ERROR("BTControl::UpdateBTName()::DB and adapter name out of sync");
      error_message += ":" + err;
    }

    return false;
  }

  return true;
}


//  Set BT as discoverable/pairable
void BTControl::Private::SetBTDiscoverable() {
  int discoverable_timeout = 60;
  ADK_LOG_DEBUG("BTControl::SetBTDiscoverable()");

  // Update the values from the config database
  connectivity_bt_config->Read(
      &discoverable_timeout,
      adk::Connectivity::keys::bt::kBTDiscoverableTimeOut);

  //  NOTE: BT-daemon also configures the device in pairable mode when
  //  it's discoverable
  adapter_interface->SetDiscoverableTimeout(discoverable_timeout);
  adapter_interface->SetDiscoverable(true);
}

int BTControl::Private::GetConnectingDeviceCount() {
  int count = 0;

  ADK_LOG_DEBUG("BTControl::GetConnectingDeviceCount");

  DeviceData::iterator it = device_data.begin();
  for (it = device_data.begin(); it != device_data.end(); ++it) {
    DeviceDataMap *map_it = *it;

    for (DeviceDataMap::iterator tor = map_it->begin(); tor != map_it->end();
         ++tor) {
      if (tor->second->connecting) {
        ++count;
      }
    }
  }
  ADK_LOG_DEBUG("BTControl counted %d connecting devices", count);
  return count;
}

int BTControl::Private::GetConnectedDeviceCount() {
  int count = 0;

  ADK_LOG_DEBUG("BTControl::GetConnectedDeviceCount");

  DeviceData::iterator it = device_data.begin();
  for (it = device_data.begin(); it != device_data.end(); ++it) {
    DeviceDataMap *map_it = *it;

    for (DeviceDataMap::iterator tor = map_it->begin(); tor != map_it->end();
         ++tor) {
      if (tor->second->connected) {
        ++count;
      }
    }
  }
  ADK_LOG_DEBUG("BTControl counted %d connected devices", count);
  return count;
}

//  Get the device object path for the input address
DeviceParameters *BTControl::Private::GetDeviceData(
    const std::string &address) {
  ADK_LOG_DEBUG("BTControl::GetDeviceData() for : %s", address.c_str());

  if (address.empty()) {
    ADK_LOG_DEBUG(
        "BTControl::Device not found in device_data - empty address string");
    return nullptr;
  }

  DeviceData::iterator it = device_data.begin();

  for (it = device_data.begin(); it != device_data.end(); ++it) {
    DeviceDataMap *map_it = *it;

    for (DeviceDataMap::iterator tor = map_it->begin(); tor != map_it->end();
         ++tor) {
      if (tor->first == address) {
        ADK_LOG_DEBUG("BTControl::GetDeviceData(): %s found in device_data",
                      address.c_str());
        return tor->second;
      }
    }
  }
  ADK_LOG_DEBUG("BTControl::Device: %s not found in device_data",
                address.c_str());
  return nullptr;
}

//  Insert the device data
void BTControl::Private::InsertDeviceData(DeviceDataMap *device_map) {
  ADK_LOG_DEBUG("BTControl::InsertDeviceData()");
  device_data.push_back(device_map);
}

//  Callbacks for the Device objects clients
void BTControl::Private::RegisterAdapterCallbacks() {
  ADK_LOG_DEBUG("BTControl::RegisterAdapterCallbacks()");

  //  Address change
  adapter_interface->Address()->changed().connect(
      [this](std::string address) {  // NO LINT
        ADK_LOG_DEBUG("BTControl::BTControlRXThread(): Address changed to: %s",
                      address.c_str());
      });

  //  Name change
  adapter_interface->Name()->changed().connect([this](std::string name) {
    ADK_LOG_DEBUG("BTControl::BTControlRXThread(): Name changed to: %s",
                  name.c_str());
  });

  //  Powered change
  adapter_interface->Powered()->changed().connect([this](bool status) {
    ADK_LOG_DEBUG("BTControl::RegisterAdapterCallbacks(): powered status: %d",
                  status);

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_ADAPTER_POWER_CHANGE_IND;

    // TO-DO: don't pass the boolean as string!
    connectivity_command.payload_btdaemon["powered"] =
        (status ? "true" : "false");

    connectivity_queue->add(connectivity_command);
  });

  //  Discoverable change
  adapter_interface->Discoverable()->changed().connect([this](bool status) {
    ADK_LOG_DEBUG("BTControl::RegisterAdapterCallbacks(): discoverable: %d",
                  status);

    ConnectivityCommand connectivity_command;
    connectivity_command.command =
        CONNECTIVITY_BT_ADAPTER_DISCOVERABLE_CHANGE_IND;

    //  TO-DO: don't pass the boolean as string!
    connectivity_command.payload_btdaemon["discoverable"] =
        (status ? "true" : "false");
    connectivity_queue->add(connectivity_command);
  });

  //  Discovering change
  adapter_interface->Discovering()->changed().connect([this](
      bool status) {  // NO LINT
    ADK_LOG_DEBUG("BTControl::RegisterAdapterCallbacks():discovering state: %d",
                  status);
    ConnectivityCommand connectivity_command;
    connectivity_command.command =
        CONNECTIVITY_BT_ADAPTER_DISCOVERING_CHANGE_IND;

    //  TO-DO: don't pass the boolean as string!
    connectivity_command.payload_btdaemon["discovering"] =
        (status ? "true" : "false");

    connectivity_queue->add(connectivity_command);
  });

  // RegisteredEndpoints change
  adapter_interface->RegisteredEndpoints()->changed().connect(
      [this](std::vector<std::string> endpoints) {  // NO LINT
    ADK_LOG_DEBUG(
        "BTControl::RegisterAdapterCallbacks():registered endpoints changed");
    ConnectivityCommand connectivity_command;
    connectivity_command.command =
        CONNECTIVITY_BT_ADAPTER_REGISTERED_ENDPOINTS_CHANGE_IND;

    connectivity_command.payload_btdaemon["endpoints"] = "";
    for (auto &endpoint : endpoints) {
      if (!connectivity_command.payload_btdaemon["endpoints"].empty()) {
        connectivity_command.payload_btdaemon["endpoints"] += ", ";
      }
      connectivity_command.payload_btdaemon["endpoints"] += endpoint;
    }

    connectivity_queue->add(connectivity_command);
  });

  //  InterfaceAdded change
  adapter_interface->InterfacesAdded()->connect([this](
      adk::connectivity::bluetooth::Interfaces::ObjectManager::InterfaceAdded
          payload) {
    core::dbus::types::ObjectPath object_path = std::get<0>(payload);
    auto payload_map = std::get<1>(payload);

    ADK_LOG_DEBUG("BTControl::InterfaceAdded():object path: %s ",
                  object_path.as_string().c_str());

    auto device_map = payload_map.find("org.bluez.Device1");

    if (device_map == payload_map.end()) {
      ADK_LOG_ERROR("BTControl::InterfaceAdded():no device");
    } else {
      bool device_found = false;
      auto item_map = payload_map.find("org.bluez.Device1")->second;

      std::string address   =
           item_map.find("Address")->second.as<std::string>();

      std::string name      =
           item_map.find("Name")->second.as<std::string>();
      bool paired           = item_map.find("Paired")->second.as<bool>();
      bool connected        = item_map.find("Connected")->second.as<bool>();
      std::string connectedA2dpUuid   =
           item_map.find("ConnectedA2DPUUID")->second.as<std::string>();
      std::uint32_t remote_device_class = item_map.find("Class")->second.as<std::uint32_t>();

      ADK_LOG_DEBUG("BTControl::BTControlRXThread(): Device: %s",
                       address.c_str());
      ADK_LOG_DEBUG("BTControl::BTControlRXThread(): Name: %s",
                      name.c_str());
      ADK_LOG_DEBUG("BTControl::BTControlRXThread(): Paired: %d", paired);
      ADK_LOG_DEBUG("BTControl::BTControlRXThread(): Connected: %d",
                       connected);

      ConnectivityCommand connectivity_command;
      connectivity_command.command = CONNECTIVITY_BT_INTERFACE_ADDED_IND;

      connectivity_command.payload_btdaemon["address"] = address;
      connectivity_command.payload_btdaemon["name"] = name;
      char str_cod [16];
      snprintf(str_cod, 16, "%X", remote_device_class);

      connectivity_command.payload_btdaemon["class"] = std::string(str_cod);
      ADK_LOG_DEBUG("BTControl::BTControlRXThread(): COD:%s", connectivity_command.payload_btdaemon["class"].c_str());
      //  TO-DO: don't pass the boolean as string!
      connectivity_command.payload_btdaemon["paired"] =
          (paired ? "true" : "false");
      connectivity_command.payload_btdaemon["connected"] =
          (connected ? "true" : "false");
      connectivity_command.payload_btdaemon["object_path"] =
          object_path.as_string();

      if ( item_map.find("UUIDs") != item_map.end()) {
        std::vector<std::string> uuids      =
            item_map.find("UUIDs")->second.as<std::vector<std::string>>();
        connectivity_command.btdaemon_uuids = uuids;
      }

      connectivity_command.payload_btdaemon["connected_a2dp_uuid"] = connectedA2dpUuid;
      connectivity_queue->add(connectivity_command);
    }
  });
  //  InterfacesRemoved
  adapter_interface->InterfacesRemoved()->connect([this](
      adk::connectivity::bluetooth::Interfaces::ObjectManager::InterfaceRemoved
          payload) {  // NO LINT
    core::dbus::types::ObjectPath object_path = std::get<0>(payload);

    ADK_LOG_DEBUG("BTControl::InterfacesRemoved():object path: %s",
                  object_path.as_string().c_str());

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_INTERFACE_REMOVED_IND;
    connectivity_command.payload_btdaemon["object_path"] =
        object_path.as_string();
    connectivity_queue->add(connectivity_command);
  });
}

//  Callbacks for the Device objects clients
void BTControl::Private::RegisterDeviceInterfaceCallbacks(
    const std::string &address,
    const adk::connectivity::bluetooth::BluezDeviceClient::Ptr
        &device_interface) {  // NO LINT
  ADK_LOG_DEBUG("BTControl::RegisterDeviceInterfaceCallbacks() address: %s",
                address.c_str());

  //  Paired change property change
  device_interface->Paired()->changed().connect([this, address](bool status) {
    ADK_LOG_DEBUG("BTControl::BT-daemon paired:address: %s paired: %d ",
                  address.c_str(), status);

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_DEVICE_PAIRED_IND;

    connectivity_command.payload_btdaemon["address"] = address;
    connectivity_command.payload_btdaemon["paired"] =
        (status ? "true" : "false");

    connectivity_queue->add(connectivity_command);
  });

  //  Connected change property change
  device_interface->Connected()->changed().connect(
      [this, address](bool status) {  // NO LINT
        ADK_LOG_DEBUG("BTControl::BT-daemon connect():address: %s paired: %d ",
                      address.c_str(), status);

        ConnectivityCommand connectivity_command;
        connectivity_command.command = CONNECTIVITY_BT_DEVICE_CONNECTED_IND;

        connectivity_command.payload_btdaemon["address"] = address;
        connectivity_command.payload_btdaemon["connected"] =
            (status ? "true" : "false");

        connectivity_queue->add(connectivity_command);
      });

  //  Name change property change
  device_interface->Name()->changed().connect(
      [this, address](std::string name) {
        ADK_LOG_DEBUG("BTControl::BT-daemon name():name: %s ", name.c_str());
      });

  //  Address change property change
  device_interface->Address()->changed().connect([this, address](
      std::string address) {  // NO LINT
    ADK_LOG_DEBUG("BTControl::BT-daemon Address():addr: %s ", address.c_str());
  });

  //  Class change property change
  device_interface->Class()->changed().connect(
      [this, address](std::uint32_t Class) {  // NO LINT
        ADK_LOG_DEBUG("BTControl::BT-daemon Class():Class: 0x%x ", Class);
      });

  //  Uuid change property change
  device_interface->UUIDs()->changed().connect(
     [this, address](std::vector<std::string> uuids) {
    ADK_LOG_DEBUG("BTControl::BT-daemon UUID change ");
    ConnectivityCommand connectivity_command;

    connectivity_command.command = CONNECTIVITY_BT_DEVICE_UUIDS_CHANGED_IND;
    connectivity_command.payload_btdaemon["address"] = address;
      // we take the vector of UUIDs and concetenate them into a single comma separated
      // string which can be passed to the main BT connectivity handler
    if (uuids.empty()) {
      ADK_LOG_DEBUG("No UUID props from bt-daemon");
    } else {
      connectivity_command.btdaemon_uuids = uuids;
      connectivity_queue->add(connectivity_command);
    }
  });

  //  A2DP connected UUID change property change
  device_interface->ConnectedA2DPUUID()->changed().connect(
     [this, address](std::string connected_a2dp_uuid) {
    ADK_LOG_DEBUG("BTControl::BT-daemon connected A2DP UUID change %s", connected_a2dp_uuid.c_str());
    ConnectivityCommand connectivity_command;

    connectivity_command.command = CONNECTIVITY_BT_DEVICE_CONNECTED_A2DP_UUID_CHANGED_IND;
    connectivity_command.payload_btdaemon["address"] = address;
    connectivity_command.payload_btdaemon["connected_a2dp_uuid"] = connected_a2dp_uuid;
    connectivity_queue->add(connectivity_command);
    });

  // ConnectedUUID change property change
  device_interface->ConnectedUUIDs()->changed().connect(
    [this, address](std::vector<std::string> ConnectedUUIDs) {  // NO LINT
    // generate an internal event - CONNECTIVITY_BT_DEVICE_CONNECTED_EXT_IND
    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_DEVICE_CONNECTED_EXT_IND;
    connectivity_command.payload_btdaemon["address"] = address;
    connectivity_queue->add(connectivity_command);
  });
}

void BTControl::Private::CreateDeviceInterfaceAndRegisterCb(
    const std::string &address, DeviceParameters *device_params) {

  ADK_LOG_DEBUG("BTControl::CreateDeviceInterfaceAndRegisterCb() for address: %s", address.c_str());

  //  Create the device client if not present
  if (device_params->device_interface == nullptr) {
    device_params->device_interface =
        std::make_shared<adk::connectivity::bluetooth::BluezDeviceClient>(
            adapter_interface->GetObjectPtr(),  // NO LINT
            device_params->object_path);

    RegisterDeviceInterfaceCallbacks(address, device_params->device_interface);

    //  Callback registration takes time, we may have missed a PropertiesChanged
    //  signal in the mean time while registration was taking place. Manually
    //  check and update the value of each property as required.
    bool paired;
    bool connected;
    std::string name;

    if (device_params->device_interface->GetPaired(&paired)) {
      if (device_params->paired != paired) {
        device_params->paired = paired;
        ADK_LOG_DEBUG(
            "BTControl::Missed PropertyChanged signal during Device callback "
            "registration for %s: paired -> %s, sending PAIRED_IND",
            address.c_str(), paired ? "true" : "false");

        ConnectivityCommand connectivity_command;
        connectivity_command.command = CONNECTIVITY_BT_DEVICE_PAIRED_IND;

        connectivity_command.payload_btdaemon["address"] = address;
        connectivity_command.payload_btdaemon["paired"] =
            (paired ? "true" : "false");

        connectivity_queue->add(connectivity_command);
      }
    }

    if (device_params->device_interface->GetConnected(&connected)) {
      if (device_params->connected != connected) {
        device_params->connected = connected;
        ADK_LOG_DEBUG(
            "BTControl::Missed PropertyChanged signal during Device callback "
            "registration for %s: connected -> %s, sending CONNECTED_IND",
            address.c_str(), connected ? "true" : "false");

        ConnectivityCommand connectivity_command;
        connectivity_command.command = CONNECTIVITY_BT_DEVICE_CONNECTED_IND;

        connectivity_command.payload_btdaemon["address"] = address;
        connectivity_command.payload_btdaemon["connected"] =
            (connected ? "true" : "false");

        connectivity_queue->add(connectivity_command);
      }
    }

    if (device_params->device_interface->GetRemoteName(&name)) {
      if (device_params->name != name) {
        device_params->name = name;
        ADK_LOG_DEBUG(
            "BTControl::Device name for %s changed while registering "
            "callbacks, updated to: '%s'",
            address.c_str(), name.c_str());
      }
    } else {
      ADK_LOG_ERROR(
          "BTControl::GetRemoteName call failed - btdaemon may not be up");
      SendBTErrorResponse("btdaemon_GetRemoteName_call_failed", "");
    }

    std::vector<std::string> uuids;
    if (device_params->device_interface->GetUUIDs(&uuids)) {
      if (!uuids.empty()) {
        device_params->uuids = uuids;
        ADK_LOG_DEBUG("BTControl::Missed PropertyChanged signal during Device callback "
                      "registration for %s: uuids, sending CONNECTIVITY_BT_DEVICE_UUIDS_CHANGED_IND",
                      address.c_str());

        ConnectivityCommand connectivity_command;
        connectivity_command.command = CONNECTIVITY_BT_DEVICE_UUIDS_CHANGED_IND;
        connectivity_command.payload_btdaemon["address"] = address;
        connectivity_command.btdaemon_uuids = uuids;
        connectivity_queue->add(connectivity_command);
      }
    }
  }
}

//  Update the BT connecting state
void BTControl::Private::UpdateBTConnectingState(const std::string &address,
                                                 const bool status) {
  ADK_LOG_DEBUG("BTControl::UpdateBTConnectingState():address:%s status:%d",
                address.c_str(), status);

  DeviceParameters *device_params = GetDeviceData(address);
  if (device_params == nullptr) {
    ADK_LOG_ERROR("BTControl::btaddr: %s device not available",
                  address.c_str());
    return;
  }

  //  Update the connected status
  device_params->connecting = status;
  if (!status){
    device_params->connecting_uuid.clear();
  }
}

//  Update the BT connect state
void BTControl::Private::UpdateBTConnectedState(const std::string &address,
                                                const bool status) {
  ADK_LOG_DEBUG("BTControl::UpdateBTConnectState():address:%s status:%d",
                address.c_str(), status);

  DeviceParameters *device_params = GetDeviceData(address);
  if (device_params == nullptr) {
    ADK_LOG_ERROR("BTControl::btaddr: %s device not available",
                  address.c_str());
    return;
  }

  //  Update the connected status
  device_params->connected = status;
  if (!status){
    device_params->connected_uuid.clear();
  }
}

//  Update the BT paired state
void BTControl::Private::UpdateBTPairedState(const std::string &address,
                                             const bool status) {
  ADK_LOG_DEBUG("BTControl::UpdateBTPairedState():address:%s status:%d",
                address.c_str(), status);

  DeviceParameters *device_params = GetDeviceData(address);
  if (device_params == nullptr) {
    ADK_LOG_ERROR("BTControl::UpdateBTConnectState(): %s not available",
                  address.c_str());
    return;
  }

  //  Update the paired status
  device_params->paired = status;
}

//  Send BT error response
void BTControl::Private::SendBTErrorResponse(const std::string &message,
                                             const std::string &address) {
  SendBTErrorResponse(message, address, "");
}
//  Send BT error response
void BTControl::Private::SendBTErrorResponse(const std::string &message,
                                             const std::string &address,
                                             const std::string &command) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_bt_errorresponse();
  ADK_LOG_DEBUG("BTControl::SendBTErrorResponse():message: %s address:%s",
                message.c_str(), address.c_str());
  connected_msg->set_status(message);
  connected_msg->set_address(address);
  if (!command.empty()) {
    connected_msg->set_command(command);
  }

  ADK_LOG_DEBUG("BTControl::Sending BT error response");

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("BTControl::SENDING MESSAGE: bt_errorresponse()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("BTControl:: ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("BTControl::bt_errorresponse() message not Initialised");
  }
}

//  Send BT enable status
void BTControl::Private::SendBTEnableStatus(const bool status) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_bt_enabled();
  ADK_LOG_DEBUG("BTControl::SendBTEnableStatus():status: %d", status);

  if (status) {
    connected_msg->set_status("success");
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG("BTControl::Sending BT enable status: %d", status);

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("BTControl::SENDING MESSAGE: connectivity_bt_enabled()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("BTControl::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("BTControl::connectivity_bt_enabled() message not Initialised");
  }
}

//  Send BT disable status
void BTControl::Private::SendBTDisableStatus(const bool status) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_bt_disabled();
  ADK_LOG_DEBUG("BTControl::SendBTDisableStatus():status: %d", status);

  if (status) {
    connected_msg->set_status("success");
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG("BTControl::Sending BT disable status: %d", status);

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("BTControl::SENDING MESSAGE:connectivity_bt_disabled()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("BTControl::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("BTControl::connectivity_bt_disabled() message not Initialised");
  }
}

//  Send BT pair status
void BTControl::Private::SendBTPairStatus(const std::string &address,
                                          const std::string &name,
                                          const bool status) {
  AdkMessage send_message;
  ADK_LOG_DEBUG("BTControl::SendBTPairStatus():address: %s, name: %s",
                address.c_str(), name.c_str());

  if (status) {
    auto connected_msg = send_message.mutable_connectivity_bt_paired();

    connected_msg->set_address(address);
    connected_msg->set_name(name);
  } else {
    auto connected_msg = send_message.mutable_connectivity_bt_unpaired();
    connected_msg->set_address(address);
    connected_msg->set_name(name);
  }

  ADK_LOG_DEBUG("BTControl::Sending BT pair status:%d", status);

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("BTControl::SENDING MESSAGE:connectivity_bt_unpaired()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("BTControl::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("BTControl::connectivity_bt_unpaired() message not Initialised");
  }
}

//  Send BT connect status
void BTControl::Private::SendBTConnectStatus(const std::string &address) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_bt_connected();
  ADK_LOG_DEBUG("BTControl::SendBTConnectStatus():address: %s",
                address.c_str());

  connected_msg->set_address(address);
  ADK_LOG_DEBUG("BTControl::Sending BT connect response");

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("BTControl:: SENDING MESSAGE:connectivity_bt_connected()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("BTControl:: ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("BTControl:: connectivity_bt_connected() message not Initialised");
  }
}

//  Send BT connect ext status
void BTControl::Private::SendBTConnectExtStatus(const std::string &address) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_bt_connected_ext();
  ADK_LOG_DEBUG("BTControl::SendBTConnectExtStatus():address: %s",
                address.c_str());

  // get device info.
  DeviceParameters *device_params = GetDeviceData(address);
  if (device_params == nullptr) {
    ADK_LOG_ERROR("BTControl::SendBTConnectExtStatus(): %s not available",
                  address.c_str());
    SendBTErrorResponse("no remote device was found", "", "bt_connect_ext");
    return;
  }

  // update UUIDs 
  std::vector<std::string> uuids_vector;
  std::string uuids_str = "";
  if (device_params->device_interface->GetConnectedUUIDs(&uuids_vector)) {
    for (std::string str:uuids_vector)
    {
      ADK_LOG_DEBUG("BTControl::uuid:%s", str.c_str());
      uuids_str += str.substr(4,4) + ';';
    }
  }else{
    uuids_str = "";
    ADK_LOG_ERROR("GetConnectedUUIDs() failed");
  }
  // update COD
  char cod_str [16];
  std::uint32_t cod_uint32 = 0;
  if (!device_params->device_interface->GetClass(&cod_uint32)) {
    cod_uint32 = 0;
    ADK_LOG_ERROR("GetClass() failed");
  }
  snprintf (cod_str, 16, "%X", cod_uint32);

  connected_msg->set_address(address);
  connected_msg->set_cod(std::string(cod_str));
  connected_msg->set_uuids(uuids_str);
  if(!uuids_vector.empty()){
    //  Creation of mutable object initializes the AdkMessage obejct
    if (send_message.IsInitialized()) {
      ADK_LOG_DEBUG("BTControl:: SENDING MESSAGE:connectivity_bt_connected_ext()");
      if (!message_service_->Send(send_message)) {
        ADK_LOG_ERROR("BTControl:: ERROR: FAILED TO SEND MESSAGE");
      }
    } else {
      ADK_LOG_ERROR("BTControl:: connectivity_bt_connected_ext() message not Initialised");
    }
  }
}

//  Send BT prop
void BTControl::Private::SendBTRemoteProp (const std::string &address){
  AdkMessage send_message;
  auto remote_prop_msg = send_message.mutable_connectivity_bt_remote_prop();
  ADK_LOG_DEBUG("BTControl::SendBTRemoteProp():address: %s",
      address.c_str());
  // get device info.
  DeviceParameters *device_params = GetDeviceData(address);
  if (device_params == nullptr) {
    ADK_LOG_ERROR("BTControl::SendBTRemoteProp(): %s not available",
       address.c_str());
    SendBTErrorResponse("no remote device was found", "", "remote_prop");
    return;
  }
  // update UUIDs
  std::vector<std::string> uuids_vector = device_params->uuids;
  ADK_LOG_ERROR("BTControl::uuid - size:%d", uuids_vector.size());
  std::string uuids_str = "";
  for (std::string str:uuids_vector)
  {
    ADK_LOG_DEBUG("BTControl::uuid:%s", str.c_str());
    uuids_str += str.substr(4,4) + ';';
  }
  // update COD
  char cod_str [16];
  std::uint32_t cod_uint32;
  if (!device_params->device_interface->GetClass(&cod_uint32)){
    ADK_LOG_ERROR("GetClass() failed");
    cod_uint32 = 0;
  }
  snprintf (cod_str, 16, "%X", cod_uint32);
  remote_prop_msg->set_address(address);
  remote_prop_msg->set_cod(std::string(cod_str));
  remote_prop_msg->set_uuids(uuids_str);
  // Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("BTControl:: SENDING MESSAGE:connectivity_bt_remote_prop()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("BTControl:: ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("BTControl:: connectivity_bt_remote_prop() message not Initialised");
  }
}

//  Send BT disconnect status
void BTControl::Private::SendBTDisconnectStatus(const std::string &address) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_bt_disconnected();
  ADK_LOG_DEBUG("BTControl::SendBTDisconnectStatus():address: %s",
                address.c_str());

  connected_msg->set_address(address);
  ADK_LOG_DEBUG("BTControl::Sending BT disconnected response");

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("BTControl::SENDING MESSAGE:connectivity_bt_disconnected()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("BTControl::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("BTControl::connectivity_bt_disconnected() message not Initialised");
  }
}

//  Send BT clear paired status
void BTControl::Private::SendBTClearPairedStatus(const bool status) {
  AdkMessage send_message;
  auto connected_msg =
      send_message.mutable_connectivity_bt_clearpairedliststatus();
  ADK_LOG_DEBUG("BTControl::SendBTClearPairedStatus():status: %d", status);

  if (status) {
    connected_msg->set_status("success");
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG("BTControl::Sending BT clear paired list response ");

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("BTControl::SENDING MESSAGE:connectivity_bt_clearpairedliststatus()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("BTControl::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("BTControl::connectivity_bt_clearpairedliststatus() message not Initialised");
  }
}

//  Send BT scan results
void BTControl::Private::SendBTScanStatus(const std::string &address,
                                          const std::string &name) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_bt_scanresult();
  ADK_LOG_DEBUG("BTControl::SendBTScanStatus():address: %s, name: %s",
                address.c_str(), name.c_str());

  connected_msg->set_address(address);
  connected_msg->set_name(name);
  ADK_LOG_DEBUG("BTControl::SendBTScanStatus():Sending BT scan status");

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("BTControl::SENDING MESSAGE:connectivity_bt_scanresult()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("BTControl::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("BTControl::connectivity_bt_scanresult() message not Initialised");
  }
}

//  Send BT scan results
void BTControl::Private::SendBTScanStatusExt(const std::string &address,
                                          const std::string &name,
                                          const std::string &cod) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_bt_scanresult_ext();
  ADK_LOG_DEBUG("BTControl::SendBTScanStatusExt():address: %s, name: %s, cod: %s",
                address.c_str(), name.c_str(), cod.c_str());

  connected_msg->set_address(address);
  connected_msg->set_name(name);
  connected_msg->set_cod(cod);
  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("BTControl::SENDING MESSAGE:connectivity_bt_scanresult_ext()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("BTControl::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("BTControl::connectivity_bt_scanresult_ext() message not Initialised");
  }
}

//  Send BT scan stop response
void BTControl::Private::SendBTScanStoppedStatus() {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_bt_scanstopped();
  ADK_LOG_DEBUG("BTControl::SendBTScanStoppedStatus()");

  connected_msg->set_status("success");
  ADK_LOG_DEBUG("BTControl::SendBTScanStatus():Sending BT scan stopped ");

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("BTControl::SENDING MESSAGE:connectivity_bt_scanstopped()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("BTControl::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("BTControl::connectivity_bt_scanstopped() message not Initialised");
  }
}

//  Enable BT in the platform
void BTControl::Private::EnableBT() {
  ADK_LOG_DEBUG("BTControl::EnableBT()");

  bool powered;
  if (!adapter_interface->GetPowered(&powered)) {
    ADK_LOG_ERROR("BTControl::Getpowered call failed");
    SendBTErrorResponse("bt_bluez_GetPowered_call_failed", "");
    return;
  }

  if (powered) {
    ADK_LOG_DEBUG("BTControl::BT already enabled in BT-daemon");

    if (!InitialiseBTWhenEnabled()) {
	  ADK_LOG_ERROR("BTControl::InitialiseBTWhenEnabled() failed");
	  SendBTEnableStatus(false);
    }
    return;
  }

  ADK_LOG_DEBUG("BTControl::enabling BT");

  // Set A2DP split-mode before enabling BT
  bool split_mode = false;

  if (connectivity_bt_config->Read(&split_mode, adk::Connectivity::keys::bt::kBTA2DPSplitMode)) {
    ADK_LOG_DEBUG("BTControl::Set A2DP splitmode: %d", split_mode);

    if (!adapter_interface->SetSplitMode(split_mode)) {
      ADK_LOG_ERROR("BTControl::SetSplitMode call failed");
      SendBTErrorResponse("bt_bluez_SetSplitMode_call_failed", "");
    }
  } else {
    ADK_LOG_ERROR("BTControl::split mode configuration read failed");
  }

  //  Power-ON BT
  if (!adapter_interface->SetPowered(true)) {
    ADK_LOG_ERROR("BTControl::SetPowered call failed");
    SendBTErrorResponse("bt_bluez_SetPowered_call_failed", "");
  }

  // Rest of the BT initialisation and auto-connection will be done when
  // BT is actually enabled (Adapter Property Powered = True) by btdaemon
}

//  Initialise BT when enabled
bool BTControl::Private::InitialiseBTWhenEnabled() {
  ADK_LOG_DEBUG("BTControl::InitialiseBTWhenEnabled()");

  std::string name, err;

  //  Set the BT device name
  if (connectivity_bt_config->Read(
          &name, adk::Connectivity::keys::bt::kBTDeviceName)) {
    if (!adapter_interface->SetAlias(name, &err)) {
      ADK_LOG_ERROR("BTControl::SetAlias call failed, %s", err.c_str());
      SendBTErrorResponse("btdaemon_SetAlias_call_failed:" + err, "");
      return false;
    }
  }

  //  Update the BT enable flag in config file
  if (!ConfigUpdateBTEnableState(true)) {
    ADK_LOG_ERROR("BTControl::BT enable config update failed");
    return false;
  }

  //  Set BT as discoverable (and pairable)
  SetBTDiscoverable();

  SendBTEnableStatus(true);


 // Initiate re-connection with the last connected device if it's not already done  2391
 if (auto_connect) {
   AttemptProfileConnect(last_connected_device_.connected_addr);
 }

  //  Start scan(discovery) automatically to update the peer devices
  adapter_interface->StartDiscovery();

  return true;
}

void BTControl::Private::DeleteDeviceData() {
  ADK_LOG_DEBUG("BTControl::DeleteDeviceData()");

  //  Delete the device_data entries which were created dynamically
  //  when device interfaces were added
  DeviceData::iterator it = device_data.begin();
  DeviceParameters *device_params;
  DeviceDataMap *map_it;

  for (it = device_data.begin();
       it != device_data.end();
       ++it) {
    DeviceDataMap *map_it = *it;

    for (DeviceDataMap::iterator tor = map_it->begin(); tor != map_it->end();
         ++tor) {
      device_params = tor->second;
      if (device_params) {
        delete device_params;
      }
    }
  }

  //  Now delete the device_data entry itself
  device_data.clear();
}

}  //  namespace bluetooth
}  //  namespace connectivity
}  //  namespace adk
