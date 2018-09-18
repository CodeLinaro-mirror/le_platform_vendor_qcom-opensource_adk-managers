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

#include "bt-control.h"

#include <unistd.h>
#include <iostream>
#include <string>
#include <tuple>
#include <map>
#include <vector>
#include <string>

#include "config-keys.h"
#include <core/dbus/resolver.h>
#include <adk/config/config.h>

using adk::config::Config;
using std::cout;
using std::cin;
using std::endl;
using std::cerr;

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

// Structure for device parameters
typedef struct DeviceParameters {
  core::dbus::types::ObjectPath object_path;
  bool connected;
  bool paired;
  std::string name;
  adk::connectivity::bluetooth::BluezDeviceClient::Ptr device_interface;
}DeviceParameters;

// Device data map - address and parameters
typedef  std::map<std::string, DeviceParameters*> DeviceDataMap;

// Device data
typedef  std::vector<DeviceDataMap*>  DeviceData;

// Private data structure for BT Control
class BTControl::Private {
  public:
    Private(ConnectivityManager *connectivity,
        std::shared_ptr<ConnectivityQueue<ConnectivityCommand>> queue)
        : connectivity_manager(connectivity) ,
          connectivity_queue(queue),
          auto_connect(false)
          {}
    std::unique_ptr<Config> connectivity_bt_config;

    //  Connectivity queue over which the BT control receives Messages
    //  from Connectivity Manager
    std::shared_ptr<ConnectivityQueue<ConnectivityCommand>> connectivity_queue;

    //  Connectivity Manager object for sending status signals
    adk::ConnectivityManager *connectivity_manager;

    //  System bus pointer
    dbus::Bus::Ptr bus_ptr;

    //  Bluez adapter interface
    adk::connectivity::bluetooth::BluezAdapterClient::Ptr adapter_interface;

    //  Current list of BT devices objects
    DeviceData  device_data;

    //  Auto-connect devices
    bool auto_connect;

    //  BT Control receiver thread
    void BTControlRXThread();

    //  BT enable status in config file
    bool BTEnabledInConfig();

    //  Update BT enable state in config file
    bool ConfigUpdateBTEnableState(const bool &state);

    //  Send BT enable status in ADK-IPC
    void SendBTEnableStatus(const bool &status);

    //  Send BT disable status in ADK-IPC
    void SendBTDisableStatus(const bool &status);

    //  Send BT pair status in ADK-IPC
    void SendBTPairStatus(const std::string &btaddress,
                          const std::string &name,
                          const bool &status);

    //  Send BT clear pair status in ADK-IPC
    void SendBTClearPairedStatus(const bool &status);

    //  Send BT connect status in ADK-IPC
    void SendBTConnectStatus(const std::string &btaddress);

    //  Send BT disconnect status in ADK-IPC
    void SendBTDisconnectStatus(const std::string &btaddress);

    //  Send BT scan status in ADK-IPC
    void SendBTScanStatus(const std::string &btaddress, const std::string &name);

    //  Send BT scan stopped status in ADK-IPC
    void SendBTScanStoppedStatus();

    //  Send BT error response in ADK-IPC
    void SendBTErrorResponse(const std::string &message,
                             const std::string &btaddress);

    //  Update BT connected state in device_data
    void UpdateBTConnectedState(const std::string &btaddress, const bool &status);

    //  Update BT paired state in device_data
    void UpdateBTPairedState(const std::string &btaddress, const bool &status);

    //  Register for device interface callbacks
    void RegisterDeviceInterfaceCallbacks(const std::string &bt_address,
        const adk::connectivity::bluetooth::BluezDeviceClient::Ptr &device_interface);  // NO LINT

    //  Register for Adapter callbacks
    void RegisterAdapterCallbacks();

    //  Insert device data
    void InsertDeviceData(DeviceDataMap *device_map);

    //  Create and register device interface callbacks
    void CreateDeviceInterfaceAndRegisterCb(const std::string &address,
                                            DeviceParameters  *device_params);

    //  Update the managed interface objects
    void UpdateGetManagedObjects();

    //  Set the BT as discoverable
    void SetBTDiscoverable();

    //  Initialise BT when enabled
    void InitialiseBTWhenEnabled();

    //  Get the device data
    DeviceParameters* GetDeviceData(const std::string &address);
};

// BTControl service
BTControl::BTControl(ConnectivityManager *connectivity_manager,
    std::shared_ptr<ConnectivityQueue<ConnectivityCommand>> queue) :
    data_(new Private(connectivity_manager, queue)) {
  cout << "BTControl::BTControl Started()" << endl;
}

BTControl::~BTControl() {
  cout << "BTControl::BTControl~" << endl;

  //  Delete the device_data entries which were created dynamically
  //  when device interfaces were added
  DeviceData::iterator it =  data_->device_data.begin();
  DeviceParameters *device_params;
  DeviceDataMap *map_it;

  for (it =  data_->device_data.begin();
       it != data_->device_data.end();
       ++it) {
      DeviceDataMap *map_it = *it;

      for ( DeviceDataMap::iterator tor = map_it->begin();
            tor != map_it->end();
            ++tor) {
        device_params = tor->second;
        if (device_params)  {
          delete device_params;
        }
      }
  }

  //  Now delete the device_data entry itself
  data_->device_data.clear();

  cout << "BTControl::BTControl~ device_data deleted" << endl;
}

// Initialise BT control
bool BTControl::Init() {
  cout << "BTControl::Init()" << endl;

  ConnectivityCommand connectivity_command;
  data_->connectivity_bt_config = adk::config::Config::Create(CONFIG_PATH_CONNECTIVITY_BT);
  if (data_->connectivity_bt_config == nullptr) {
      cerr << "BT-Control::Failed to open db file " << CONFIG_PATH_CONNECTIVITY_BT << endl;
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

  data_->connectivity_bt_config->Read(&data_->auto_connect,
                                    adk::Connectivity::keys::bt::kBTAutoConnect);

  // Register for the callbacks from BT-daemon over D-bus
  data_->RegisterAdapterCallbacks();

  // Start BT Control thread
  auto btControlThread_ = std::thread([this]() {data_->BTControlRXThread();});
  btControlThread_.detach();

  // Enable BT after a reset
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

void BTControl::Private::BTControlRXThread() {
  cout << "BTControl::BTControlRXThread()" << endl;

  ConnectivityCommand received_command;

  // Wait for the BT control messages in the connectivityQueue
  while (1) {
    // Get the input BT control commands from the connectivity queue
    received_command = connectivity_queue->remove();

    cout << "BTControl::BTControlRXThread()::connectivity command received:"
         << received_command.command << endl;

    switch (received_command.command) {
      case CONNECTIVITY_INIT_MESSAGE_QUEUE_CMD: {
        // This is generated as the message queue is initialised.
        // No need to process this.
        break;
      }
      // Enable BT
      case CONNECTIVITY_BT_ENABLE_CMD: {
        cout << "BTControl::BTControlRXThread():BT enable command" << endl;

        // TBD: get the current list of GetManagedObjects from BT-daemon using
        // UpdateGetManagedObjects();

        if (adapter_interface->GetPowered()) {
          cout << "BTControl::BT already enabled in BT-daemon" << endl;

          InitialiseBTWhenEnabled();
          break;
        }

        cout << "BTControl::enable BT" << endl;

        //  First update th BT state as disabled to avoid processing
        //  of any further commands whilst the BT-daemon is getting powered ON
        ConfigUpdateBTEnableState(false);

        // Power-ON BT
        adapter_interface->SetPowered(true);

        // The response is sent when the BT-daemon changes the "Powered" state.
        break;
      }
      // Disable BT
      case CONNECTIVITY_BT_DISABLE_CMD: {
        cout << "BTControl::BTControlRXThread():BT disable command" << endl;

        if (!adapter_interface->GetPowered()) {
          cout << "BTControl::BT already disabled in BT-daemon" << endl;

          // Set BT as disabled
          ConfigUpdateBTEnableState(false);

          SendBTDisableStatus(true);
          break;
        }

        cout << "BTControl::disable BT" << endl;

        //  First update th BT state as disabled to avoid processing
        //  of any further commands whilst the BT-daemon is getting powered OFF
        ConfigUpdateBTEnableState(false);

        // Power-OFF BT
        adapter_interface->SetPowered(false);

        // The response is sent when the BT-daemon changes the "Powered" state.
        break;
      }

      // Enable BT
      case CONNECTIVITY_BT_GET_STATE_CMD: {
        cout << "BTControl::BTControlRXThread():BT get state command" << endl;

        std::map<std::string, ipc::Service::AdkVariant> map;

        if (BTEnabledInConfig()) {
          cout << "BTControl::BT is enabled" << endl;
          map["status"] =
              ipc::Service::AdkVariant::encode<std::string>("enabled");
        } else {
          cout << "BTControl::BT is disabled" << endl;
          map["status"] =
              ipc::Service::AdkVariant::encode<std::string>("disabled");
        }
        auto arg_bp = std::make_tuple("connectivity", "bt.state", map);
        connectivity_manager->EmitMessageSignal(arg_bp);
        break;
      }

      // Set discoverable
      case CONNECTIVITY_BT_SET_DISCOVERABLE_CMD: {
        cout << "BTControl::BTControlRXThread():BT set discoverable command"
             << endl;

        int timeout;

        if (!BTEnabledInConfig()) {
          cerr << "BTControl::BTControlRXThread():BT not enabled" << endl;
          SendBTErrorResponse("set_discoverable_bt_not_enabled", "");
          break;
        }

        // Check if timeout is in the payload
        if (received_command.payload_adk_ipc.find("timeout") ==
            received_command.payload_adk_ipc.end()) {
          cerr << "BTControl::BTControlRXThread(): no timeout" << endl;
          SendBTErrorResponse("make_discoverable_invalid parameter", "");
          break;
        }
        timeout =
            std::stoi(received_command.payload_adk_ipc.find("timeout")->second.as<std::string>());

        adapter_interface->SetDiscoverableTimeout(timeout);
        adapter_interface->SetDiscoverable(true);
        break;
      }

      // Exit discoverable mode
      case CONNECTIVITY_BT_EXIT_DISCOVERABLE_CMD: {
        cout << "BTControl::BTControlRXThread():BT exit discoverable  mode command"
             << endl;

        if (!BTEnabledInConfig()) {
          cerr << "BTControl::BTControlRXThread():BT not enabled" << endl;
          SendBTErrorResponse("exit_discoverable_bt_not_enabled", "");
          break;
        }

        // Invoke adapter interface to exit discoverable mode
        // Response to ADK-IPC is sent when property changed notification
        // (CONNECTIVITY_BT_ADAPTER_DISCOVERABLE_CHANGE_IND) is received.
        adapter_interface->SetDiscoverable(false);
        break;
      }

      // Start scan
      case CONNECTIVITY_BT_START_SCAN_CMD: {
        cout << "BTControl::BTControlRXThread():BT scan start command"
             << endl;

        if (!BTEnabledInConfig()) {
          cerr << "BTControl::BTControlRXThread():BT not enabled" << endl;
          SendBTErrorResponse("bt_not_enabled", "");
          break;
        }

        // Start scan(discovery)
        adapter_interface->StartDiscovery();

        // The response is sent when the BT-daemon sends the scan results
        break;
      }

      // Stop scan
      case CONNECTIVITY_BT_STOP_SCAN_CMD: {
        cout << "BTControl::BTControlRXThread():BT scan stop command"
             << endl;

        if (!BTEnabledInConfig()) {
          cerr << "BTControl::BTControlRXThread():BT not enabled" << endl;
          SendBTErrorResponse("bt_not_enabled", "");
          break;
        }

        // Stop scan (discovery)
        adapter_interface->StopDiscovery();
        break;
      }

      // Pair BT
      case CONNECTIVITY_BT_PAIR_CMD: {
        cout << "BTControl::BTControlRXThread():BT pair command" << endl;

        if (!BTEnabledInConfig()) {
          cerr << "BTControl::BTControlRXThread():BT not enabled" << endl;
          SendBTErrorResponse("bt_not_enabled", "");
          break;
        }

        // Check if BT address is in the payload
        if (received_command.payload_adk_ipc.find("address") ==
            received_command.payload_adk_ipc.end()) {
          cerr << "BTControl::BTControlRXThread(): no BT address" << endl;
          SendBTErrorResponse("invalid btaddr", "");
          break;
        }
        std::string address =
            received_command.payload_adk_ipc.find("address")->second.as<std::string>();

        // Check if the BT is in the interface list or not
        DeviceParameters *device_params = GetDeviceData(address);
        if (device_params == nullptr) {
          cout << "BTControl::BTControlRXThread(): address:"
               << address << " device not available" << endl;
          SendBTErrorResponse("device_not_in_interface_list", address);
          break;
        }

        // Check if the device is already paired or not
        if (device_params->paired) {
          cerr << "BTControl::BTControlRXThread(): device already paired"
               << endl;
          SendBTErrorResponse("device_already_paired", address);
          break;
        }

        // Pair the BT device
        device_params->device_interface->Pair();

        cout << "BTControl::BTControlRXThread():Pair invoked" << endl;

        // The response is sent when the BT-daemon changes the "Paired" state.
        break;
      }

      // Connect BT
      case CONNECTIVITY_BT_CONNECT_CMD: {
        cout << "BTControl::BTControlRXThread():BT connect command" << endl;

        // Check if BT is enabled or not
        if (!BTEnabledInConfig()) {
          cerr << "BTControl::BTControlRXThread():BT not enabled" << endl;
          SendBTErrorResponse("bt_not_enabled", "");
          break;
        }

        // Check if BT address is in the payload
        if (received_command.payload_adk_ipc.find("address") ==
            received_command.payload_adk_ipc.end()) {
          cerr << "BTControl::BTControlRXThread(): no BT address" << endl;
          SendBTErrorResponse("invalid_address", "");
          break;
        }
        std::string address =
            received_command.payload_adk_ipc.find("address")->second.as<std::string>();

        // Check if the BT is in the interface list or not
        DeviceParameters *device_params = GetDeviceData(address);
        if (device_params == nullptr) {
          cout << "BTControl::BTControlRXThread(): address:"
               << address << " device not available" << endl;
          SendBTErrorResponse("device_not_in_interface_list", address);
          break;
        }

        // Check if the device is connected or not
        if (device_params->connected) {
          cerr << "BTControl::BTControlRXThread(): device already connected"
               << endl;
          SendBTErrorResponse("device_already_connected", address);
          break;
        }

        // Connect the BT device
        device_params->device_interface->Connect();

        cout << "BTControl::BTControlRXThread():Connect invoked" << endl;

        // The response is sent when BT-daemon changes the "Connected" state.
        break;
      }

      // Disconnect BT
      case CONNECTIVITY_BT_DISCONNECT_CMD: {
        cout << "BTControl::BTControlRXThread():BT disconnect command" << endl;

        if (!BTEnabledInConfig()) {
          cerr << "BTControl::BTControlRXThread():BT not enabled" << endl;
          SendBTErrorResponse("bt_not_enabled", "");
          break;
        }

        // Check if BT address is in the payload
        if (received_command.payload_adk_ipc.find("address") ==
            received_command.payload_adk_ipc.end()) {
          cerr << "BTControl::BTControlRXThread():BT Disconnect no BT address"
               << endl;
          SendBTErrorResponse("invalid_address", "");
          break;
        }
        std::string address =
            received_command.payload_adk_ipc.find("address")->second.as<std::string>();

        DeviceParameters *device_params = GetDeviceData(address);
        if (device_params == nullptr) {
          cerr << "BTControl::BTControlRXThread(): btaddr"
               << address << " device not available" << endl;
          SendBTErrorResponse("device_not_in_interface_list", address);
          break;
        }

        if (device_params->device_interface == nullptr) {
          cout << "BTControl::BTControlRXThread():"
               << address << " device object interface not created" << endl;
          SendBTErrorResponse("device_object_not_created", address);
          break;
        }

        if (!device_params->connected) {
          cerr << "BTControl::BTControlRXThread(): device not yet connected"
               << endl;
          SendBTErrorResponse("device_not_connected", address);
          break;
        }

        // Disconnect the BT device
        device_params->device_interface->Disconnect();

        cout << "BTControl::BTControlRXThread():Disconnect invoked" << endl;

        break;
      }

      // Clear paired list
      case CONNECTIVITY_BT_CLEAR_PAIRED_LIST_CMD: {
        cout << "BTControl::BTControlRXThread():"
                "BT clear paired list " << endl;

        if (!BTEnabledInConfig()) {
          cerr << "BTControl::BTControlRXThread():BT not enabled" << endl;
          SendBTErrorResponse("bt_not_enabled", "");
          break;
        }

        DeviceData::iterator it =  device_data.begin();
        DeviceParameters *device_params;

        for (it =  device_data.begin();
             it != device_data.end();
             ++it) {
            DeviceDataMap *map_it = *it;
            for ( DeviceDataMap::iterator tor = map_it->begin();
                  tor != map_it->end();
                  ++tor) {
              device_params = tor->second;
              if (device_params)  {
                if (device_params->paired) {
                  cout << "BTControl::removing paired device:"
                        << tor->first  << endl;
                  adapter_interface->RemoveDevice(device_params->object_path);  // NO LINT
                  device_params->paired = false;
                }
              }
            }
        }
        SendBTClearPairedStatus(true);

        break;
      }

      // Unpair the input address
      case CONNECTIVITY_BT_UNPAIR_CMD: {
        cout << "BTControl::BTControlRXThread():"
                "BT unpair device " << endl;

        if (!BTEnabledInConfig()) {
          cerr << "BTControl::BTControlRXThread():BT not enabled" << endl;
          SendBTErrorResponse("bt_not_enabled", "");
          break;
        }

        // Check if BT address is in the payload
        if (received_command.payload_adk_ipc.find("address") ==
            received_command.payload_adk_ipc.end()) {
          cerr << "BTControl::BTControlRXThread(): no BT address" << endl;
          SendBTErrorResponse("invalid_address", "");
          break;
        }
        std::string address =
            received_command.payload_adk_ipc.find("address")->second.as<std::string>();

        // Check if the BT is in the interface list or not
        DeviceParameters *device_params = GetDeviceData(address);
        if (device_params == nullptr) {
          cout << "BTControl::BTControlRXThread(): address:"
               << address << " device not available" << endl;
          SendBTErrorResponse("device_not_in_interface_list", address);
          break;
        }

        // Check if the device is paired or not
        if (!device_params->paired) {
          cerr << "BTControl::BTControlRXThread(): device not paired"
               << endl;
          SendBTErrorResponse("device_not_paired", address);
          break;
        }

        cout << "BTControl::removing paired device:" << address  << endl;
        adapter_interface->RemoveDevice(device_params->object_path);  //  NO LINT

        break;
      }

      // Get paired list
      case CONNECTIVITY_BT_GET_PAIRED_LIST_CMD: {
        cout << "BTControl::BTControlRXThread():"
                "BT get paired list " << endl;

        if (!BTEnabledInConfig()) {
          cerr << "BTControl::BTControlRXThread():BT not enabled" << endl;
          SendBTErrorResponse("bt_not_enabled", "");
          break;
        }

        DeviceData::iterator it =  device_data.begin();
        DeviceParameters *device_params;

        cout << "BTControl::GetBTPariedList(): " << endl;
        std::map<std::string, ipc::Service::AdkVariant> paired_list;
        std::string address;

        for (it =  device_data.begin();
             it != device_data.end();
             ++it) {
            DeviceDataMap *map_it = *it;
            for ( DeviceDataMap::iterator tor = map_it->begin();
                  tor != map_it->end();
                  ++tor) {
              device_params = tor->second;
              if (device_params)  {
                if (device_params->paired) {
                  cout << "BTControl::BT paired device:"
                        << " address:" << tor->first
                        << " name:" << device_params->name << endl;

                  //  Read the remote device name if it's empty
                  if (device_params->name.empty()) {
                    cout << "BTControl::Read device name" << endl;
                    device_params->name = device_params->device_interface->GetRemoteName();
                  }

                  //  Add the address and name in the paired list
                  address =  tor->first;
                  paired_list[address] = ipc::Service::AdkVariant::encode(device_params->name);
                }
              }
            }
        }

        auto arg_bp = std::make_tuple("connectivity", "bt.paired_list", paired_list);
        cout << "BTControl::Sending BT paired list response "  << endl;
        connectivity_manager->EmitMessageSignal(arg_bp);

        break;
      }

      // Property change notifications from BT-daemon

      // Powered change indication from BT-daemon
      case CONNECTIVITY_BT_ADAPTER_POWER_CHANGE_IND: {
        cout << "BTControl::BTControlRXThread():BT adapter powered in" << endl;
        std::string powered;

        // Check if BT address is in the payload
        if (received_command.payload_btdaemon.find("powered") ==
            received_command.payload_btdaemon.end()) {
          cerr << "BTControl::BTControlRXThread(): powered missing BT-daemon"
               << endl;
          break;
        }

        powered = received_command.payload_btdaemon.find("powered")->second;

        cout << "BTControl::BTControlRXThread():BT-daemon powered: "
             << powered << endl;

        if (powered == "true") {
          cout << "BTControl::BTControlRXThread(): Powered = true" << endl;

          // TO-DO: wait for few seconds for the BT-daemon to actually power-ON
          // TBD: is it really required?
          sleep(2);

          InitialiseBTWhenEnabled();

        } else {
          cout << "BTControl::BTControlRXThread():Powered = false" << endl;

          // TO-DO: wait for few seconds for the BT-daemon to actually power-OFF
          // TBD: is it really required?
          sleep(2);
          ConfigUpdateBTEnableState(false);
          SendBTDisableStatus(true);
        }
        break;
      }

      // Discoverable change indication from BT-daemon
      case CONNECTIVITY_BT_ADAPTER_DISCOVERABLE_CHANGE_IND: {
        cout << "BTControl::BTControlRXThread():BT adapter discoverable ind"
             << endl;

        std::string discoverable_ind;

        // Check if BT address is in the payload
        if (received_command.payload_btdaemon.find("discoverable") ==
            received_command.payload_btdaemon.end()) {
          cerr << "BTControl::BTControlRXThread(): discoverable flag missing from BT-daemon"  //  NO LINT
               << endl;
          break;
        }

        discoverable_ind = received_command.payload_btdaemon.find("discoverable")->second;

        //  Send ADK-IPC message with discoverable notification
        std::map<std::string, ipc::Service::AdkVariant> map;

        map["status"] = ipc::Service::AdkVariant::encode<std::string>(discoverable_ind);
        auto arg_bp = std::make_tuple("connectivity", "bt.discoverable", map);
        cout << "BTControl::Sending BT set discoverable:" << discoverable_ind
             << " response" <<  endl;
        connectivity_manager->EmitMessageSignal(arg_bp);
        break;
      }

      // Dicoverable change indication from BT-daemon
      case CONNECTIVITY_BT_ADAPTER_DISCOVERING_CHANGE_IND: {
        cout << "BTControl::BTControlRXThread():BT adapter discov in" << endl;

        std::string discovering_ind;

        // Check if BT address is in the payload
        if (received_command.payload_btdaemon.find("discovering") ==
            received_command.payload_btdaemon.end()) {
          cerr << "BTControl::BTControlRXThread(): discover missing BT-daemon"
               << endl;
          break;
        }

        discovering_ind =
            received_command.payload_btdaemon.find("discovering")->second;

        cout << "BTControl::BTControlRXThread():BT-daemon discovering: "
             << discovering_ind << endl;

        if (discovering_ind == "true") {
          cout << "BTControl::BTControlRXThread():Discovering  = true" << endl;
        } else {
          cout << "BTControl::BTControlRXThread():Discovering  = false" << endl;
          // Send a notification that the scan has stopped
          SendBTScanStoppedStatus();
        }
        break;
      }

      // Object manager InterfaceAdded indication from BT-daemon
      case CONNECTIVITY_BT_INTERFACE_ADDED_IND: {
        std::string address =
            received_command.payload_btdaemon.find("address")->second;

        std::string connected =
            received_command.payload_btdaemon.find("connected")->second;

        std::string paired =
            received_command.payload_btdaemon.find("paired")->second;

        std::string name =
            received_command.payload_btdaemon.find("name")->second;

        core::dbus::types::ObjectPath  object_path =
            core::dbus::types::ObjectPath(received_command.payload_btdaemon.find("object_path")->second);  // NO LINT

        cout << "BTControl::BTControlRXThread():InterfaceAdded ind address:"
             << address << " Path:" << object_path << endl;

        DeviceParameters *device_params = GetDeviceData(address);
        if (device_params == nullptr) {
          cout << "BTControl::BTControlRXThread():++ entry at the end" << endl;

          DeviceDataMap *device_map = new DeviceDataMap;
          DeviceParameters *device_params_new = new DeviceParameters;

          device_map->insert(std::pair<std::string,
                             DeviceParameters*>(address, device_params_new));

          // Insert the new device data
          InsertDeviceData(device_map);

          device_params = device_params_new;
        }
        cout << "BTControl::BTControlRXThread():update device params" << endl;

        device_params->connected = (connected == "true") ? true : false;
        device_params->paired = (paired == "true") ? true : false;
        device_params->object_path = object_path;

        // Create the device interface as the peer side also
        // can initiate a connection. The BT-control can then get
        // the "Property" changed notifications for these devices as well.
        // This is only required if the BT-control should
        // output connect/pair/disconnect initiated from a peer BT device
        // on the ADK-IPC bus.
        CreateDeviceInterfaceAndRegisterCb(address, device_params);

        if (name.empty()) {
          cout << "BTControl::Read device name" << endl;
          name = device_params->device_interface->GetRemoteName();
        }
        device_params->name = name;

        //  Auto connect with a already paired device
        if (auto_connect && device_params->paired) {
          cout << "BTControl::auto connect with paired device:"
                << address  << endl;
          // Connect the BT device
          device_params->device_interface->Connect();
        }

        // Send the interface added as scan result if asked to discover the peer devices.
        if (adapter_interface->GetDiscovering()) {
          SendBTScanStatus(address, name);
        }
        break;
      }

      // InterfaceRemoved indication from BT-daemon
      case CONNECTIVITY_BT_INTERFACE_REMOVED_IND: {
        core::dbus::types::ObjectPath  object_path =
            core::dbus::types::ObjectPath(received_command.payload_btdaemon.find("object_path")->second);  // NO LINT

        cout << "BTControl::BTControlRXThread():BT interface removed ind"
             << " Path:" << object_path << endl;

        DeviceData::iterator it =  device_data.begin();
        DeviceParameters *device_params;
        DeviceDataMap *map_it;
        bool remove_device = false;
        int index = 0;

        for (it =  device_data.begin();
             it != device_data.end();
             ++it, ++index) {
            DeviceDataMap *map_it = *it;

            for ( DeviceDataMap::iterator tor = map_it->begin();
                  tor != map_it->end();
                  ++tor) {
              device_params = tor->second;
              if (device_params)  {
                if (device_params->object_path == object_path) {
                  cout << "BTControl::removing device:"
                        << tor->first << " at index:" << index << endl;

                  //  Send unpaired notification if it was already paired
                  if (device_params->paired) {
                    SendBTPairStatus(tor->first, device_params->name, false);
                  }

                  //  Send disconnected notification if it was already connected
                  if (device_params->connected) {
                    SendBTDisconnectStatus(tor->first);
                  }

                  remove_device = true;
                  break;
                }
              }
            }
            // Break from the DeviceData iterator for-loop
            if (remove_device) {
              break;
            }
        }
        // Remove the entry
        if (remove_device) {
          // Delete the device_params, including the device_interface created
          delete device_params;
          device_data.erase(device_data.begin()+index);
        }

        break;
      }

      // Paired indication from BT-daemon
      case CONNECTIVITY_BT_DEVICE_PAIRED_IND: {
        cout << "BTControl::BTControlRXThread():BT device paired ind" << endl;

        std::string address;
        std::string paired;
        std::string name;

        // Check if BT address is in the payload
        if (received_command.payload_btdaemon.find("address") ==
            received_command.payload_btdaemon.end()) {
          cerr << "BTControl::BTControlRXThread(): address err from BT-daemon"
               << endl;
          break;
        }
        address =
            received_command.payload_btdaemon.find("address")->second;

        // Check if "paired" indication is in the payload
        if (received_command.payload_btdaemon.find("paired") ==
            received_command.payload_btdaemon.end()) {
          cerr << "BTControl::BTControlRXThread(): paired missing BT-daemon"
               << endl;
          break;
        }
        paired = received_command.payload_btdaemon.find("paired")->second;

        cout << "BTControl::BTControlRXThread():BT-daemon address:"
             << address << " paired:" << paired << endl;

        DeviceParameters *device_params = GetDeviceData(address);
        if (device_params == nullptr) {
          //  Shouldn't have reached here - there should be a device entry!
          cerr << "BTControl::BT device paired ind: btaddr"
               << address << " device not available" << endl;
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
        break;
      }

      // Connect indication from BT-daemon
      case CONNECTIVITY_BT_DEVICE_CONNECTED_IND: {
        cout << "BTControl::BTControlRXThread():BT device connect ind" << endl;

        std::string address;
        std::string connected;

        // Check if BT address is in the payload
        if (received_command.payload_btdaemon.find("address") ==
            received_command.payload_btdaemon.end()) {
          cerr << "BTControl::BTControlRXThread(): address err from BT-daemon"
               << endl;
          break;
        }
        address =
            received_command.payload_btdaemon.find("address")->second;

        // Check if "connected" flag is in the payload
        if (received_command.payload_btdaemon.find("connected") ==
            received_command.payload_btdaemon.end()) {
          cerr << "BTControl::BTControlRXThread(): connected missing BT-daemon"
               << endl;
          break;
        }
        connected = received_command.payload_btdaemon.find("connected")->second;

        cout << "BTControl::BTControlRXThread():BT-daemon address:"
             << address << " connected:" << connected << endl;

        if (connected == "true") {
          UpdateBTConnectedState(address, true);
          SendBTConnectStatus(address);
        } else {
          UpdateBTConnectedState(address, false);
          SendBTDisconnectStatus(address);
        }
        break;
      }

      default:
        cerr << "BTControl::BTControlRXThread():Command not yet supported: "
             << received_command.command << endl;
        SendBTErrorResponse("command_not_supported", "");
        break;
    }
  }
}
//   Private methods


// Get the BT enabled state in the config file
bool BTControl::Private::BTEnabledInConfig() {
  bool state;
  if (connectivity_bt_config->Read(&state,
      adk::Connectivity::keys::bt::kBTEnable)) {
    cout << "BTControl::BTEnabledInConfig():BT enable get state:" << state << endl;
    return state;
  } else {
    cerr << "BTControl::BTEnabledInConfig():BT enable state read failed" << endl;
    // TO-DO: Panic here
    return false;
  }
}

// Update the BT enabled state in the config file
bool BTControl::Private::ConfigUpdateBTEnableState(const bool &state) {
  if (connectivity_bt_config->Write(state,
      adk::Connectivity::keys::bt::kBTEnable)) {
    cout << "BTControl::ConfigUpdateBTEnableState():BT enabled state:"
         << state << endl;
    return true;
  } else {
    cerr << "BTControl::ConfigUpdateBTEnableState():BT enable write failed"
         << endl;
    return false;
  }
}

// Set BT as discoverable/pairable
void BTControl::Private::SetBTDiscoverable() {
  int discoverable_timeout = 60;

  cout << "BTControl::SetBTDiscoverable()" << endl;
  // Update the values from the config database
  connectivity_bt_config->Read(&discoverable_timeout,
      adk::Connectivity::keys::bt::kBTDiscoverableTimeOut);

  //  NOTE: BT-daemon also configures the device in pairable mode when
  //  it's discoverable
  adapter_interface->SetDiscoverableTimeout(discoverable_timeout);
  adapter_interface->SetDiscoverable(true);
}

// Get the device object path for the input address
DeviceParameters* BTControl::Private::GetDeviceData(const std::string &address) {
  cout << "BTControl::GetDeviceData() for :" << address << endl;

  DeviceData::iterator it =  device_data.begin();

  for (it =  device_data.begin();
       it != device_data.end();
       ++it) {
      DeviceDataMap *map_it = *it;

      for ( DeviceDataMap::iterator tor = map_it->begin();
            tor != map_it->end();
            ++tor) {
        if (tor->first == address) {
          cout << "BTControl::GetDeviceData():"
               << address << " found in the device_data" << endl;
          return tor->second;
        }
      }
  }
  cerr << "BTControl::GetDeviceData(): Device:"
       << address << " not found in the device_data" << endl;
  return nullptr;
}

// Insert the device data
void BTControl::Private::InsertDeviceData(DeviceDataMap *device_map) {
  cout << "BTControl::InsertDeviceData()" << endl;

  device_data.push_back(device_map);
}


void BTControl::Private::UpdateGetManagedObjects() {  // NO LINT
  cout << "BTControl::UpdateGetManagedObjects()" << endl;

  core::dbus::Result<adk::connectivity::bluetooth::Interfaces::ObjectManager::InterfacesAndProperties> ret =   //  NO LINT
      adapter_interface->GetManagedObjects();
}

// Callbacks for the Device objects clients
void BTControl::Private::RegisterAdapterCallbacks() {
  cout << "BTControl::RegisterAdapterCallbacks()" << endl;

  // Address change
  adapter_interface->Address()->changed().connect([this](std::string address) {  // NO LINT
    cout << "BTControl::BTControlRXThread(): Address changed to:" <<
        address << endl;
  });

  // Name change
  adapter_interface->Name()->changed().connect([this](std::string name) {
    cout << "BTControl::BTControlRXThread(): Name changed to:" << name << endl;
  });

  // Powered change
  adapter_interface->Powered()->changed().connect([this](bool status) {
    cout << "BTControl::RegisterAdapterCallbacks():"
         << " powered: "<< status << endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_ADAPTER_POWER_CHANGE_IND;

    // TO-DO: don't pass the boolean as string!
    connectivity_command.payload_btdaemon["powered"] = (status ? "true":"false");

    connectivity_queue->add(connectivity_command);
  });

  // Discoverable change
  adapter_interface->Discoverable()->changed().connect([this](bool status) {
    cout << "BTControl::RegisterAdapterCallbacks():"
         << " discoverable: "<< status << endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_ADAPTER_DISCOVERABLE_CHANGE_IND;

    // TO-DO: don't pass the boolean as string!
    connectivity_command.payload_btdaemon["discoverable"] =
                                            (status ? "true":"false");
    connectivity_queue->add(connectivity_command);
  });

  // Discovering change
  adapter_interface->Discovering()->changed().connect([this](bool status) {  // NO LINT
    cout << "BTControl::RegisterAdapterCallbacks():"
         << " discovering: "<< status << endl;
    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_ADAPTER_DISCOVERING_CHANGE_IND;

    // TO-DO: don't pass the boolean as string!
    connectivity_command.payload_btdaemon["discovering"] =
                                            (status ? "true":"false");

    connectivity_queue->add(connectivity_command);
  });

  // InterfaceAdded change
  adapter_interface->InterfacesAdded()->connect([this](
      adk::connectivity::bluetooth::Interfaces::ObjectManager::InterfaceAdded payload) {  // NO LINT
    core::dbus::types::ObjectPath object_path = std::get<0>(payload);
    auto payload_map = std::get<1>(payload);

    cout << "BTControl::BTControlRXThread():InterfaceAdded():object path:"
         << object_path << endl;

    auto device_map = payload_map.find("org.bluez.Device1");

    if ( device_map == payload_map.end() ) {
      cerr << "BTControl::BTControlRXThread():InterfaceAdded():not device1"
           << endl;
    } else {
        bool device_found = false;
        auto item_map = payload_map.find("org.bluez.Device1")->second;

        std::string address   =
            item_map.find("Address")->second.as<std::string>();
        std::string name      =
            item_map.find("Name")->second.as<std::string>();
        std::string adapter   =
            item_map.find("Adapter")->second.as<std::string>();
        bool paired           = item_map.find("Paired")->second.as<bool>();
        bool connected        = item_map.find("Connected")->second.as<bool>();

        cout << "BTControl::BTControlRXThread(): Discovered Device:" << address
                  << "  Name:"      << name
                  << "  Paired:"    << paired
                  << "  Adapter:"   << adapter
                  << "  Connected:" << connected
                  << endl;

        ConnectivityCommand connectivity_command;
        connectivity_command.command = CONNECTIVITY_BT_INTERFACE_ADDED_IND;

        connectivity_command.payload_btdaemon["address"] = address;
        connectivity_command.payload_btdaemon["name"] = name;

        // TO-DO: don't pass the boolean as string!
        connectivity_command.payload_btdaemon["paired"] =
            (paired ? "true" : "false");
        connectivity_command.payload_btdaemon["connected"] =
            (connected ? "true" : "false");
        connectivity_command.payload_btdaemon["object_path"] = object_path.as_string();

        connectivity_queue->add(connectivity_command);
    }
  });

  // InterfacesRemoved
  adapter_interface->InterfacesRemoved()->connect([this](
      adk::connectivity::bluetooth::Interfaces::ObjectManager::InterfaceRemoved payload) {  // NO LINT
    core::dbus::types::ObjectPath object_path = std::get<0>(payload);

    cout << "BTControl::BTControlRXThread():InterfacesRemoved():object path:"
         << object_path << endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_INTERFACE_REMOVED_IND;
    connectivity_command.payload_btdaemon["object_path"] = object_path.as_string();
    connectivity_queue->add(connectivity_command);
  });
}

// Callbacks for the Device objects clients
void BTControl::Private::RegisterDeviceInterfaceCallbacks(const std::string &address,
    const adk::connectivity::bluetooth::BluezDeviceClient::Ptr &device_interface) {  // NO LINT
  cout << "BTControl::RegisterDeviceInterfaceCallbacks() for address:"
       << address << endl;

  // Paired change property change
  device_interface->Paired()->changed().connect([this, address](bool status) {
    cout << "BTControl::DeviceInterfaceCallback():address:"
         << address << " paired: "<< status << endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_DEVICE_PAIRED_IND;

    connectivity_command.payload_btdaemon["address"] = address;
    connectivity_command.payload_btdaemon["paired"] = (status ? "true":"false");

    connectivity_queue->add(connectivity_command);
  });

  // Connected change property change
  device_interface->Connected()->changed().connect([this, address](bool status) {  // NO LINT
    cout << "BTControl::DeviceInterfaceCallback():address:"
         << address << " connected: "<< status << endl;

    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_BT_DEVICE_CONNECTED_IND;

    connectivity_command.payload_btdaemon["address"] = address;
    connectivity_command.payload_btdaemon["connected"] = (status ? "true":"false");

    connectivity_queue->add(connectivity_command);
  });

  // Name change property change
  device_interface->Name()->changed().connect([this, address](std::string name) {
    cout << "BTControl::DeviceInterfaceCallback():Device Name:"
         << name << endl;
  });

  // Address change property change
  device_interface->Address()->changed().connect([this, address](std::string address) {  // NO LINT
    cout << "BTControl::DeviceInterfaceCallback():Device Address:"
         << address << endl;
  });

  // Class change property change
  device_interface->Class()->changed().connect([this, address](std::uint32_t value) {  // NO LINT
    cout << "BTControl::DeviceInterfaceCallback():Device Address:"
         << value << endl;
  });
}

void BTControl::Private::CreateDeviceInterfaceAndRegisterCb(
                                const std::string &address,
                                DeviceParameters *device_params) {
  // Create the device client if not present
  if (device_params->device_interface == nullptr) {
    device_params->device_interface =
        std::make_shared<adk::connectivity::bluetooth::BluezDeviceClient>(adapter_interface->GetObjectPtr(),  // NO LINT
                                                                          device_params->object_path);
    RegisterDeviceInterfaceCallbacks(address,
                                     device_params->device_interface);
  }
}

// Update the BT connect state
void BTControl::Private::UpdateBTConnectedState(const std::string &address,
                                            const bool &status) {
  cout << "BTControl::UpdateBTConnectState():address:"
       << address << " status:" << status << endl;

  DeviceParameters *device_params = GetDeviceData(address);
  if (device_params == nullptr) {
    cerr << "BTControl::UpdateBTConnectState(): btaddr"
         << address << " device not available" << endl;
    return;
  }

  // Update the connected status
  device_params->connected = status;
}

// Update the BT paired state
void BTControl::Private::UpdateBTPairedState(const std::string &address,
                                         const bool &status) {
  cout << "BTControl::UpdateBTPairedState():address:"
       << address << " status:" << status << endl;

  DeviceParameters *device_params = GetDeviceData(address);
  if (device_params == nullptr) {
    cerr << "BTControl::UpdateBTConnectState(): btaddr"
         << address << " device not available" << endl;
    return;
  }

  // Update the paired status
  device_params->paired = status;
}

// Send BT error response
void BTControl::Private::SendBTErrorResponse(const std::string &message,
                                         const std::string &address) {
  std::map<std::string, ipc::Service::AdkVariant> map;

  cout << "BTControl::SendBTErrorResponse():message:"
       << message << " address:" << address << endl;

  map["status"] = ipc::Service::AdkVariant::encode<std::string>(message);
  map["address"] = ipc::Service::AdkVariant::encode<std::string>(address);

  auto arg_bp = std::make_tuple("connectivity", "bt.error_response", map);
  cout << "BTControl::Sending BT error response " <<  endl;
  connectivity_manager->EmitMessageSignal(arg_bp);
}

// Send BT enable status
void BTControl::Private::SendBTEnableStatus(const bool &status) {
  std::map<std::string, ipc::Service::AdkVariant> map;

  cout << "BTControl::SendBTEnableStatus():status:" << status << endl;

  if (status) {
    map["status"] =
        ipc::Service::AdkVariant::encode<std::string>("success");
  } else {
    map["status"] =
        ipc::Service::AdkVariant::encode<std::string>("fail");
  }
  auto arg_bp = std::make_tuple("connectivity", "bt.enabled", map);
  cout << "BTControl::Sending BT enable status: " << status << endl;
  connectivity_manager->EmitMessageSignal(arg_bp);
}

// Send BT disable status
void BTControl::Private::SendBTDisableStatus(const bool &status) {
  std::map<std::string, ipc::Service::AdkVariant> map;
  cout << "BTControl::SendBTDisableStatus():status:" << status << endl;

  if (status) {
    map["status"] =
        ipc::Service::AdkVariant::encode<std::string>("success");
  } else {
    map["status"] =
        ipc::Service::AdkVariant::encode<std::string>("fail");
  }
  auto arg_bp = std::make_tuple("connectivity", "bt.disabled", map);
  cout << "BTControl::Sending BT disable status: " << status << endl;
  connectivity_manager->EmitMessageSignal(arg_bp);
}

// Send BT pair status
void BTControl::Private::SendBTPairStatus(const std::string &address,
                                      const std::string &name,
                                      const bool &status) {
  std::map<std::string, ipc::Service::AdkVariant> map;

  cout << "BTControl::SendBTPairStatus():address: "
       << address << " name:" << name << " status:" << status << endl;

  map["address"] = ipc::Service::AdkVariant::encode<std::string>(address);
  map["name"] = ipc::Service::AdkVariant::encode<std::string>(name);
  cout << "BTControl::Sending BT pair status: " << status << endl;

  if (status) {
    auto arg_bp = std::make_tuple("connectivity", "bt.paired", map);
    connectivity_manager->EmitMessageSignal(arg_bp);
  } else {
    auto arg_bp = std::make_tuple("connectivity", "bt.unpaired", map);
    connectivity_manager->EmitMessageSignal(arg_bp);
  }
}

// Send BT connect status
void BTControl::Private::SendBTConnectStatus(const std::string &address) {
  std::map<std::string, ipc::Service::AdkVariant> map;

  cout << "BTControl::SendBTConnectStatus():address: "
      << address << endl;

  map["address"] = ipc::Service::AdkVariant::encode<std::string>(address);

  auto arg_bp = std::make_tuple("connectivity", "bt.connected", map);
  cout << "BTControl::Sending BT connect response " << endl;
  connectivity_manager->EmitMessageSignal(arg_bp);
}

// Send BT disconnect status
void BTControl::Private::SendBTDisconnectStatus(const std::string &address) {
  std::map<std::string, ipc::Service::AdkVariant> map;

  cout << "BTControl::SendBTDisconnectStatus():address: "
       << address << endl;

  map["address"] = ipc::Service::AdkVariant::encode<std::string>(address);

  auto arg_bp = std::make_tuple("connectivity", "bt.disconnected", map);
  cout << "BTControl::Sending BT disconnected response "  << endl;
  connectivity_manager->EmitMessageSignal(arg_bp);
}

// Send BT clear paired status
void BTControl::Private::SendBTClearPairedStatus(const bool &status) {
  std::map<std::string, ipc::Service::AdkVariant> map;

  cout << "BTControl::SendBTClearPairedStatus():status: "
       << status << endl;

  if (status) {
    map["status"] =
        ipc::Service::AdkVariant::encode<std::string>("success");
  } else {
    map["status"] =
        ipc::Service::AdkVariant::encode<std::string>("fail");
  }

  auto arg_bp = std::make_tuple("connectivity", "bt.cleared_paired_list", map);
  cout << "BTControl::Sending BT clear paired list response "  << endl;
  connectivity_manager->EmitMessageSignal(arg_bp);
}

// Send BT scan results
void BTControl::Private::SendBTScanStatus(const std::string &address,
                                      const std::string &name) {
  std::map<std::string, ipc::Service::AdkVariant> map;

  cout << "BTControl::SendBTScanStatus():address:"
       << address << " name:" << name << endl;

  map["address"] =
      ipc::Service::AdkVariant::encode<std::string>(address);

  map["name"] =
      ipc::Service::AdkVariant::encode<std::string>(name);

  auto arg_bp = std::make_tuple("connectivity", "bt.scan_result", map);
  cout << "BTControl::SendBTScanStatus():Sending BT scan status" << endl;
  connectivity_manager->EmitMessageSignal(arg_bp);
}

// Send BT scan stop response
void BTControl::Private::SendBTScanStoppedStatus() {
  std::map<std::string, ipc::Service::AdkVariant> map;

  cout << "BTControl::SendBTScanStoppedStatus():" << endl;

  map["status"] =
      ipc::Service::AdkVariant::encode<std::string>("success");

  auto arg_bp = std::make_tuple("connectivity", "bt.scan_stopped", map);
  cout << "BTControl::SendBTScanStatus():Sending BT scan stopped " << endl;
  connectivity_manager->EmitMessageSignal(arg_bp);
}

//  Initialise BT when enabled
void BTControl::Private::InitialiseBTWhenEnabled() {
  cout << "BTControl::InitialiseBTWhenEnabled():" << endl;

  std::string name;

  // Set the BT device name
  if (connectivity_bt_config->Read(&name,
      adk::Connectivity::keys::bt::kBTDeviceName)) {
    adapter_interface->SetAlias(name);
  }

  //  Update the BT enable flag in config file
  ConfigUpdateBTEnableState(true);

  // Set BT as discoverable (and pairable)
  SetBTDiscoverable();

  SendBTEnableStatus(true);

  // Start scan(discovery) automatically to update the peer devices
  adapter_interface->StartDiscovery();
}

}   //  namespace bluetooth
}   //  namespace connectivity
}   //  namespace adk
