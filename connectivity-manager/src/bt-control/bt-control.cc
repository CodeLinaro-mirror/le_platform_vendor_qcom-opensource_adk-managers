/*
Copyright (c) 2018-2021, The Linux Foundation. All rights reserved.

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
#include "bt-error.h"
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
#include "config-keys.h"

#include <adk/wakelock.h>
#include "adk/message-service/adk-message-service.h"
#include "adk/messages/messages.h"
#include "utils/timer.h"

#include "voicecallclient.h"
#include <sdbus-c++/IConnection.h>
#include <sdbus-c++/IProxy.h>
#include <sdbus-c++/Message.h>
#include <sdbus-c++/Types.h>
#include <sdbus-c++/Error.h>

using adk::config::Config;

#include "adk/log.h"

using adk::msg::AdkMessage;
using adk::msg::AdkMessageService;

namespace adk {
namespace connectivity {
namespace bluetooth {

typedef struct LastConnectedDevice {
    std::string connected_addr;
    std::string connected_a2dp_uuid;
} LastConnectedDevice;

// Structure for device parameters
typedef struct DeviceParameters {
  sdbus::ObjectPath object_path;
  bool connecting;
  bool connected;
  bool paired;
  uint32_t reconnect_attempt_count;
  std::string connected_uuid;   // UUID of last successfully connected profile
  std::string connecting_uuid;  // Profile we are trying to connect to
  std::string name;
  std::vector<std::string> uuids;
  adk::connectivity::bluetooth::BluezDeviceClient::Ptr device_interface;
} DeviceParameters;

struct VoiceCall{
  std::string state;
  std::string phone_number;
  adk::connectivity::bluetooth::VoiceCallClient::Ptr voicecall_interface;
  sdbus::ObjectPath object_path;
  struct State{
    const std::string dialling = "Dialling";
    const std::string alerting = "Alerting";
    const std::string active = "Active";
    // const std::string held = "Held"; // Not yet supported
    const std::string incoming = "Incoming";
    // const std::string waiting = "Waiting"; // Not yet supported
    const std::string disconnected = "Disconnected";
  } call_state;
};

// Device data map - key: address, value: parameters
typedef std::map<std::string, DeviceParameters *> DeviceData;

// Invalid device address used for comparing with config db entry
const char* kBTInvalidDeviceAddr = "00:00:00:00:00:00";

// UUIDs for A2DP profiles
const char* kA2dpSrcUUID  = "0000110a-0000-1000-8000-00805f9b34fb";
const char* kA2dpSinkUUID = "0000110b-0000-1000-8000-00805f9b34fb";

// UUID for HFP profile
const char* kHfpRemoteUUID = "0000111f-0000-1000-8000-00805f9b34fb";  // AG
const char* kHfpLocalUUID = "0000111e-0000-1000-8000-00805f9b34fb";   // HF

// org.bluez service (btdaemon)
const char *kBlueZService = "org.bluez";

// Private data structure for BT Control
class BTControl::Private {
 public:
  Private(AdkMessageService *message_service)
      : message_service_(message_service),
        auto_connect_(false),
        endpoints_registered_(false),
        auto_reconnect_(false),
        reconnect_attempts_(1),
        reconnect_attempt_period_(0),
        prefer_a2dp_sink_(false) {}
  std::unique_ptr<Config> bt_config_;

  std::unique_ptr<Config> states_config_;

    //  Connectivity Manager object for sending status signals
  AdkMessageService *message_service_;

  //  bt_control message queue
  MessageQueue<ConnectivityMessage*> bt_queue_;

  // Message listener thread for processing commands from the connectivity queue
  std::thread rx_thread_;

  // Task that is calls function periodically
  std::shared_ptr<Timer::Task> timer_task_;

  // Proxy to register signal to monitor change in btdaemon service
  std::unique_ptr<sdbus::IProxy> iconn_;
  // Last recorded State of Btdaemon Service
  // State are active, inactive, deactivating
  std::string prev_state_ = "inactive";

  //  Bluez adapter interface
  adk::connectivity::bluetooth::BluezAdapterClient::Ptr adapter_interface_;

  //  Current list of BT devices objects
  DeviceData device_data_;

  // TODO: This could be a ptr owned by DeviceData for the specific device addr
  VoiceCall voice_call_;

  //  Auto-connect devices
  bool auto_connect_;

  //  Flag indicating readiness of btdaemon to accept/initiate connections
  bool endpoints_registered_;

  //  Auto-reconnect on link loss
  bool auto_reconnect_;
  int32_t reconnect_attempts_;
  std::chrono::milliseconds reconnect_attempt_period_;

  // Prefer A2DP Sink
  bool prefer_a2dp_sink_;

  // Keep track of the last a2dp connected device and its A2DP UUID
  LastConnectedDevice last_connected_device_;

  // BT error message
  BtErrorMessasge bt_error_messasge_;

  // Track the device we're trying to pair with
  std::string requested_pairing_address_;

  // Keep HFP connected device address
  std::string hfp_connected_device_address_;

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
  void SendBTPairStatus(const std::string &btaddress, const std::string &name, const bool status);

  //  Send BT clear pair status in ADK-IPC
  void SendBTClearPairedStatus(const bool status);

  //  Send BT connect status in ADK-IPC
  void SendBTConnectStatus(const std::string &btaddress);

  //  Send BT disconnect status in ADK-IPC
  void SendBTDisconnectStatus(const std::string &btaddress);

  //  Send BT HFP connected status in ADK-IPC
  void SendBTHfpConnectedStatus(const std::string &btaddress);

  // Sen BT HFP disconnected status
  void SendBTHfpDisconnectedStatus(const std::string &address);

  // Send Voicecall state
  void SendBTHfpVoicecallState(const std::string &state);

  // Send Voicecall EndedNotification status
  void SendBTHfpCallEndedNotification(const std::string &phone_number);

  // Send Voicecall RingTone request
  void SendBTHfpRingToneRequest(const std::string &ringtone_mode);

  // Send Voicecall RingTone request
  void SendBTHfpCLI(const std::string &cli_number);

  //  Send BT scan status in ADK-IPC
  void SendBTScanStatus(const std::string &btaddress, const std::string &name);

  //  Send BT scan stopped status in ADK-IPC
  void SendBTScanStoppedStatus();

  //  Send BT error response in ADK-IPC
  void SendBTErrorResponse(const std::string &message, const std::string &btaddress);

  //  Send BT error response in ADK-IPC
  void SendBTErrorResponse(const std::string &message,
                           const std::string &btaddress,
                           const std::string &command);

  //  Update BT connected state in device_data_
  void UpdateBTConnectedState(const std::string &btaddress, const bool status);

  //  Update BT connecting state in device_data_
  void UpdateBTConnectingState(const std::string &btaddress, const bool status);

  //  Update BT paired state in device_data_
  void UpdateBTPairedState(const std::string &btaddress, const bool status);

  // Read the last connected peer device address from config file
  bool BTReadLastConnectedPeerDeviceAndUUID(LastConnectedDevice * lcd);

  // Update the last connected peer device address and UUID in config file
  bool BTUpdateLastConnectedPeerDeviceAndUUID(const std::string &peer_address, const std::string &uuid);

  // Update the BT name
  bool UpdateBTName(const std::string &name, std::string &error_message);

  //  Register for device interface callbacks
  void RegisterDeviceInterfaceCallbacks(
      const std::string &bt_address,
      const adk::connectivity::bluetooth::BluezDeviceClient::Ptr
          &device_interface);  // NO LINT

  //  Register for Adapter callbacks
  void RegisterAdapterCallbacks();

  //  Create and register device interface callbacks
  void CreateDeviceInterfaceAndRegisterCb(const std::string &address, DeviceParameters *device_params);

  //  Set the BT as discoverable
  void SetBTDiscoverable();

  //  Enable BT
  void EnableBT();

  //  Initialise BT when enabled
  bool InitialiseBTWhenEnabled();

  //  Check for any existing paired or connected devices in BT-daemon, and
  //  update the internal device_data list accordingly.
  void CheckForExistingDeviceObjects();

  // Check for a user prompted disconnect
  bool ValidDisconnect(DeviceParameters *device_params);

  // Reconnect to device
  void Reconnect(const std::string &address);

  //  Send paired device list message
  bool SendBTPairedDeviceList(void);

  //  Get the device data
  DeviceParameters *GetDeviceData(const std::string &address);

  // Count how many connected devices there are
  int GetConnectedDeviceCount();

  // Count how many devices we are connecting to
  int GetConnectingDeviceCount();

  // Connect to the preferred A2DP profile
  void  AttemptProfileConnect(const std::string &address, bool auto_connect = false);

  // Connect to the preferred HFP profile
  void  AttemptHfpProfileConnect(const std::string &address);

  // Check if we already have an A2DP profile connected
  bool CheckForExistingA2dpConnection(std::string &uuid);

  // Reset/delete BT control data
  void ClearData();

  // Helper function to look up connected UUID
  std::string GetConnectedUUIDFromAddress(std::string &address);

  // Dial number
  void DialNumber(const std::string &number);
};

// BTControl service
BTControl::BTControl(
    AdkMessageService *message_service)
    : data_(new Private(message_service)) {
  ADK_LOG_DEBUG("BTControl::BTControl Started()");
}

BTControl::~BTControl() {
  ADK_LOG_DEBUG("BTControl::~BTControl");

  if (data_->rx_thread_.joinable()) {
    ADK_LOG_ERROR("BTControl::Destructor called before stopping RX thread");
    Stop();
  }

  // Delete/reset BT control data
  data_->ClearData();

  ADK_LOG_DEBUG("BTControl::~BTControl data deleted");
}

//  Initialise BT control
bool BTControl::Init() {
  ADK_LOG_DEBUG("BTControl::Init()");

  data_->bt_config_ = adk::config::Config::Create(CONFIG_PATH_CONNECTIVITY_BT);
  if (data_->bt_config_ == nullptr) {
    ADK_LOG_ERROR("BT-Control::Failed to open db file: %s",CONFIG_PATH_CONNECTIVITY_BT);
    return false;
  }

  data_->states_config_ = adk::config::Config::Create(CONFIG_PATH_CONNECTIVITY_STATES);
  if (data_->states_config_ == nullptr) {
    ADK_LOG_ERROR("BT-Control::Failed to open db file: %s", CONFIG_PATH_CONNECTIVITY_STATES);
    return false;
  }

 // Subscribe to the BT ADK IPC messages

  if (data_->message_service_ != nullptr) {
    AdkMessage::AdkMsgCase BTMessageSubscriptionTable[] =
      {
        AdkMessage::kConnectivityBtEnable,
        AdkMessage::kConnectivityBtDisable,
        AdkMessage::kConnectivityBtScanstart,
        AdkMessage::kConnectivityBtScanstop,
        AdkMessage::kConnectivityBtPair,
        AdkMessage::kConnectivityBtConnect,
        AdkMessage::kConnectivityBtDisconnect,
        AdkMessage::kConnectivityBtClearpairedlist,
        AdkMessage::kConnectivityBtUnpair,
        AdkMessage::kConnectivityBtGetpairedlist,
        AdkMessage::kConnectivityBtSetdiscoverable,
        AdkMessage::kConnectivityBtExitdiscoverable,
        AdkMessage::kConnectivityBtGetstate,
        AdkMessage::kConnectivityBtGetname,
        AdkMessage::kConnectivityBtSetname,
        AdkMessage::kConnectivityBtHfpConnect,
        AdkMessage::kConnectivityBtHfpDisconnect,
        AdkMessage::kConnectivityBtHfpDialNumber,
        AdkMessage::kConnectivityBtHfpAnswerVoiceCall,
        AdkMessage::kConnectivityBtHfpEndVoiceCall
      };

    for (auto const& bt_message_handler : BTMessageSubscriptionTable) {
      data_->message_service_->Subscribe(bt_message_handler,
                                    [this, bt_message_handler](adk::msg::AdkMessage& adk_message) {
                                     data_->bt_queue_.add(new ConnectivityAdkMessage(adk_message));
                                    });
    }
  } else {
    ADK_LOG_ERROR("BT-Control::null adk_message_service");
    return false;
  }

  // Create adapter interface
  data_->adapter_interface_ = std::make_shared<adk::connectivity::bluetooth::BluezAdapterClient>();

  //  Start the D-bus listener thread
  data_->adapter_interface_->Init();

  // Read the default configurations
  if (data_->bt_config_->Read(&data_->auto_connect_, adk::Connectivity::keys::bt::kBTAutoConnect)) {
     ADK_LOG_DEBUG("BTControl::Set auto_connect_: %d", data_->auto_connect_);
  } else {
     ADK_LOG_DEBUG("BTControl auto_connect Key %s not found", adk::Connectivity::keys::bt::kBTAutoConnect);
  }

  if (data_->bt_config_->Read(&data_->prefer_a2dp_sink_, adk::Connectivity::keys::bt::kBTPreferA2DPSink)) {
     ADK_LOG_DEBUG("BTControl::Set prefer_a2dp_sink_: %d", data_->prefer_a2dp_sink_);
  } else {
    ADK_LOG_DEBUG("BTControl a2dp pref Key %s not found", adk::Connectivity::keys::bt::kBTPreferA2DPSink);
  }

  if (!data_->bt_config_->Read(&data_->auto_reconnect_, adk::Connectivity::keys::bt::kBTLinkLossReconnect)) {
    ADK_LOG_DEBUG("BTControl::Init: auto_reconnect not present in db");
  }

  if (data_->auto_reconnect_) {
    if (!data_->bt_config_->Read(&data_->reconnect_attempts_, adk::Connectivity::keys::bt::kBTLinkLossReconnectRetryAttempts)) {
      ADK_LOG_ERROR("BTControl::Init: reconnect_attempts not present in db");
    }

    int32_t reconnect_attempt_period_db = 0;
    if (!data_->bt_config_->Read(&reconnect_attempt_period_db, adk::Connectivity::keys::bt::kBTLinkLossReconnectAttemptPeriod)) {
      ADK_LOG_ERROR("BTControl::Init: reconnect_attempt_period not present in db");
    } else {
      data_->reconnect_attempt_period_ = std::chrono::milliseconds(reconnect_attempt_period_db);
    }
  }

  // Set A2DP split-mode from DB
  bool split_mode = false;

  if (data_->bt_config_->Read(&split_mode, adk::Connectivity::keys::bt::kBTA2DPSplitMode)) {
    ADK_LOG_DEBUG("BTControl::Set A2DP splitmode: %d", split_mode);

    if (!data_->adapter_interface_->SetSplitMode(split_mode)) {
      ADK_LOG_ERROR("BTControl::SetSplitMode call failed");
      data_->SendBTErrorResponse(data_->bt_error_messasge_.kErrorBtBluezSetSplitModeCallFailed, "");
    }
  } else {
    ADK_LOG_ERROR("BTControl::split mode configuration read failed");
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

  data_->iconn_ = sdbus::createProxy("org.freedesktop.systemd1", "/org/freedesktop/systemd1/unit/btdaemon_2eservice");
  data_->iconn_->uponSignal("PropertiesChanged")
  .onInterface("org.freedesktop.DBus.Properties")
  .call([this](const std::string &interfaceName,
   const std::map<std::string, sdbus::Variant> &changedProperties, const std::vector<std::string> &invalidatedProperties) {
    auto itr = changedProperties.find("ActiveState");
    if (itr == changedProperties.end())
      return;
    std::string state = itr->second.get<std::string>();

    if (state.compare("deactivating") == 0) {
      ADK_LOG_ERROR("BTControl::org.bluez service unregistered");

      // Inform the upper layers immediately that the org.bluez service has gone down
      data_->SendBTErrorResponse(data_->bt_error_messasge_.kErrorBtBluezUnregistered, "", "");

      // Reset all BT control data including the pending messages in the queue as they will fail anyways
      // when org.bluez service (btdaemon) is down
      data_->ClearData();

      // It's expected that the new ADK-IPC commands will fail
      // until the org.bluez service is up again
    } else if ((state.compare("active") == 0) && ((data_->prev_state_ == "inactive") || (data_->prev_state_ == "activating")) ) {
      ADK_LOG_ERROR("BTControl::org.bluez service registered (restarted)");
      BlueZServiceRegisteredInd *event = new BlueZServiceRegisteredInd();
      data_->bt_queue_.add(event);
    }
    data_->prev_state_ = state;
  });

  data_->iconn_->finishRegistration();

  // Enable/disable BT after a reset based on the config database
  AdkMessage send_message;
  if (data_->BTEnabledInConfig()) {
    // BT was enabled before, so enable it again after a reset
    send_message.mutable_connectivity_bt_enable();
    ADK_LOG_DEBUG("BTControl::Sending ADK BT enable message");
  } else {
    // BT was disabled before, so disable it again after a reset
    send_message.mutable_connectivity_bt_disable();
    ADK_LOG_DEBUG("BTControl::Sending ADK BT disable message");
  }

  //  Initialise and send the ADK message
  if (send_message.IsInitialized()) {
    if (!data_->message_service_->Send(send_message)) {
      ADK_LOG_ERROR("BTControl::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("BTControl::connectivity_bt_enable/disable()() message not Initialised");
  }

  // Get Registered Endpoints
  std::string* err = nullptr;
  std::vector<std::string> endpoints;
  data_->adapter_interface_->GetRegisteredEndpoints(&endpoints, err);
  ADK_LOG_DEBUG("BTControl::Init(): Get registered endpoints");
  BlueZAdapterEndpointsRegisteredChangeInd *event = new BlueZAdapterEndpointsRegisteredChangeInd(endpoints);
  data_->bt_queue_.add(event);

  return true;
}

void BTControl::SetBTAFHMap(std::string afhMap) {
  ADK_LOG_DEBUG("BTControl::SetBTAFHMap: %s", afhMap.c_str());
  data_->adapter_interface_->SetAFHMap(afhMap);
}

void BTControl::Stop() {

  // Send exit command to RX thread;
  ConnectivityMessage *event = new ConnectivityMessage(ConnectivityMessage::ConnectivityMessage::BT_EXIT);
  data_->bt_queue_.add(event);

  // Wait for thread to exit
  if (data_->rx_thread_.joinable()) {
    data_->rx_thread_.join();
  }

    if (data_->timer_task_) {
    data_->timer_task_->cancel(true);
    data_->timer_task_.reset();
  }
}

void BTControl::Private::AttemptProfileConnect(const std::string &address, bool auto_connect) {

  ADK_LOG_DEBUG("BTControl::AttemptProfileConnect() with: %s auto_connect:%d", address.c_str(), auto_connect);

  // There's a chance that BlueZ Device interfaces gets added (triggering the A2DP connection)
  // whilst the BT Adapter interface is getting Powered ON
  // So, confirm the BT Adapter Powered status before invoking Device Connect Method()
  bool powered;
  std::string err;
  if (!adapter_interface_->GetPowered(&powered, &err)) {
    ADK_LOG_ERROR("BTControl::Getpowered call failed, %s", err.c_str());
    SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezGetPoweredCallFailed + std::string(":") + err, "connect");
    return;
  }
  if (!powered) {
    SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNotEnabled, "connect");
    return;
  }

  if (auto_connect) {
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

  DeviceParameters *device_params = GetDeviceData(address);
  //  Connect the BT device, currently we only connect A2DP profile
  //  If remote UUIDs contain both source & sink then select just one

  //  The auto_connect flag supresses adk error messages. It also stops
  //  the connecting process if the address argument is not equal to the last
  //  connected device

  if (device_params == nullptr) {
    ADK_LOG_ERROR("BTControl::AttemptProfileConnect():No valid remote device");
    if (!auto_connect) {
      SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNoValidDevice, "", "connect");
    }
    return;
  }

  if (!device_params->connected_uuid.empty()) {
    ADK_LOG_ERROR("BTControl::AttemptProfileConnect():Device already connected");
    if (!auto_connect) {
      SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezDeviceAlreadyConnected, address, "connect");
      // Also send a BT Connected Status message.
      SendBTConnectStatus(address);
    }
    return;
  }

  if (!device_params->connecting_uuid.empty()) {
    ADK_LOG_ERROR("BTControl::AttemptProfileConnect():Device already connecting");
    if (!auto_connect) {
      SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezDeviceAlreadyConnecting, address, "connect");
    }
    return;
  }

  if (!device_params->paired) {
    ADK_LOG_ERROR("BTControl::ConnectPreferredA2dp():Device not yet paired");
    SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezDeviceNotPaired, "", "connect" );
    return;
  }

  if (device_params->uuids.empty()) {
    ADK_LOG_ERROR("BTControl::AttemptProfileConnect():Remote has no profiles");
    if (!auto_connect) {
      SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNoRemoteProfile, "", "connect" );
    }
    return;
  }

  if (device_params->connecting) {
    ADK_LOG_ERROR("BTControl::ConnectPreferredA2dp():Already attempting to connect to device %s", address.c_str());
    SendBTErrorResponse(bt_error_messasge_.kErrorBtConnectionInProgress, address);
    return;
  }

  bool sink_found = false, src_found = false;
  //  Check if endpoints are registered
  if (!endpoints_registered_) {
    ADK_LOG_ERROR("BTControl::AttemptProfileConnect():No media enpoints registered");
    if (!auto_connect) {
      SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNoMediaEndpointsRegistered, "", "connect");
    }
    return;
  }

  // Check if the remote device has both source and sink profiles
  for (std::vector<std::string>::iterator it = device_params->uuids.begin();
                     it != device_params->uuids.end(); ++it) {
     if (*it == kA2dpSrcUUID) {
       src_found = true;
     } else if (*it == kA2dpSinkUUID) {
       sink_found = true;
     }
   }
  ADK_LOG_DEBUG("BTControl::ConnectPreferredA2dp():Remote device support, SINK? %d SOURCE? %d\n", sink_found, src_found);

   if ((sink_found == false) && (src_found == false)) {
     SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNoRemoteA2dpRoles, "", "connect");
     ADK_LOG_DEBUG("BTControl::ConnectPreferredA2dp():Remote has no A2DP role profiles");
     return;
   }
  // If the desired address == last_connected_address then we use the last_connected_uuid
  if (auto_connect && address == last_connected_device_.connected_addr) {
    if (last_connected_device_.connected_a2dp_uuid.empty()) {
      SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNoPreviousA2dpConnection, "", "connect");
      ADK_LOG_DEBUG("BTControl::ConnectPreferredA2dp():No previous A2DP connection");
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
      SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezLastA2DPConnectedUUIDNotReady, "", "connect" );
      return;
    }
  } else {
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
                                                  [this, address](const sdbus::Error* ConnectResult) {
    if ((ConnectResult != nullptr) && ConnectResult->isValid()) {
      std::string err = bt_error_messasge_.kErrorBtBluezConnectionFailed + std::string(":") + ConnectResult->getMessage();
      SendBTErrorResponse(err, address, "connect");
      UpdateBTConnectingState(address, false);
    }
  });
}

void BTControl::Private::AttemptHfpProfileConnect(const std::string &address) {
  ADK_LOG_DEBUG("BTControl::AttemptHfpProfileConnect() with: %s", address.c_str());
  // Confirm the BT Adapter Powered status before invoking Device HFP Connect Method()
  bool powered;
  std::string err;
  if (!adapter_interface_->GetPowered(&powered, &err)) {
    ADK_LOG_ERROR("BTControl::Getpowered call failed, %s", err.c_str());
    SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezGetPoweredCallFailed + std::string(":") + err, "hfp_connect");
    return;
  }
  if (!powered) {
    SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNotEnabled, "hfp_connect");
    return;
  }

  DeviceParameters *device_params = GetDeviceData(address);
  if (device_params == nullptr) {
    ADK_LOG_ERROR("BTControl::AttemptProfileConnect():No valid remote device");
    return;
  }

  if (!device_params->paired) {
    ADK_LOG_ERROR("BTControl::ConnectPreferredHfp():Device not yet paired");
    SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezDeviceNotPaired, "", "hfp_connect" );
    return;
  }

  if (device_params->uuids.empty()) {
    ADK_LOG_ERROR("BTControl::AttemptHfpProfileConnect():Remote has no profiles");
    SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNoRemoteProfile, "", "hfp_connect" );
    return;
  }

  bool ag_found = false;
  for (std::vector<std::string>::iterator it = device_params->uuids.begin();
                       it != device_params->uuids.end(); ++it) {
    if (*it == kHfpRemoteUUID) {
      ag_found = true;
    }
  }

  if (!ag_found) {
    ADK_LOG_ERROR("BTControl::AttempthfpProfileConnect():Remote has missing AG profiles");
    SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNoRemoteProfile, "", "hfp_connect" );
    return;
  }

  device_params->device_interface->ConnectProfile(kHfpRemoteUUID,
                                                  [this, address](const sdbus::Error* ConnectResult) {
    if ((ConnectResult != nullptr) && ConnectResult->isValid()) {
      std::string err = bt_error_messasge_.kErrorBtBluezConnectionFailed + std::string(":") + ConnectResult->getMessage();
      SendBTErrorResponse(err, address, "hfp_connect");
    }
  });
}

 // Check if we already have an A2DP profile connected
bool BTControl::Private::CheckForExistingA2dpConnection(std::string &uuid)
{
  DeviceParameters *device_params;
  ADK_LOG_DEBUG("Check for existing A2DP connection");
  for (DeviceData::iterator it = device_data_.begin(); it != device_data_.end(); ++it) {
    if ((device_params = it->second) != nullptr) {
      if (device_params->connected) {
        ADK_LOG_DEBUG("Device connected to %s\n", device_params->connected_uuid.c_str());
        if ((device_params->connected_uuid == kA2dpSrcUUID) || (device_params->connected_uuid == kA2dpSinkUUID)) {
          uuid = device_params->connected_uuid;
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

  bool running = true;

  //  Wait for the BT control messages in the MessageQueue
  while (running) {
    //  Get the input BT control commands from the connectivity queue
    system_wake_lock_toggle(false, kWakelockBt, 0);
    ConnectivityMessage* received_message = bt_queue_.remove();
    system_wake_lock_toggle(true, kWakelockBt, 0);

    ADK_LOG_DEBUG("BTControl::BTControlRXThread()::message received: %d", received_message->message_id);

    switch (received_message->message_id) {
      // Exit command from connectivity manager
      case ConnectivityMessage::ConnectivityMessageID::BT_EXIT: {
        ADK_LOG_DEBUG("BTControl::Exit command");
        running = false;
        break;
      }

      // ADK-IPC commands
      case ConnectivityMessage::ConnectivityMessageID::ADK_IPC_MESSAGE: {
        adk::msg::AdkMessage adk_message = (dynamic_cast<ConnectivityAdkMessage*>(received_message))->adk_message;

        switch (adk_message.adk_msg_case()) {
          //  Enable BT
          case AdkMessage::kConnectivityBtEnable: {
            ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT enable command");

            //  Update the BT enable flag in the config file
            ConfigUpdateBTEnableState(true);
            EnableBT();

            //  The response is sent when the BT-daemon changes the "Powered" state.
            break;
          }

          //  Disable BT
          case AdkMessage::kConnectivityBtDisable: {
            ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT disable command");

            //  Update the BT enable flag in the config file
            ConfigUpdateBTEnableState(false);

            bool powered;
            if (!adapter_interface_->GetPowered(&powered)) {
              ADK_LOG_ERROR("BTControl::Getpowered call failed");
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezGetPoweredCallFailed, "");
              break;
            }

            if (!powered) {
              ADK_LOG_DEBUG("BTControl::BT already disabled in BT-daemon");

              SendBTDisableStatus(true);
              break;
            }

            ADK_LOG_DEBUG("BTControl::disable BT");

            std::string err;
            //  Power-OFF BT
            if (!adapter_interface_->SetPowered(false, &err)) {
              ADK_LOG_ERROR("BTControl::SetPowered call failed, %s", err.c_str());
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezSetPoweredCallFailed + std::string(":") + err, "");
            }
            //  The response is sent when the BT-daemon changes the "Powered" state.
            break;
          }

          //  Get the BT enable status
          case AdkMessage::kConnectivityBtGetstate: {
            ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT get state command");

            AdkMessage send_message;
            auto connected_msg = send_message.mutable_connectivity_bt_state();

            bool powered;
            std::string err;
            if (!adapter_interface_->GetPowered(&powered, &err)) {
              ADK_LOG_ERROR("BTControl::Getpowered call failed, %s", err.c_str());
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezGetPoweredCallFailed + std::string(":") + err, "");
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
            if (!adapter_interface_->GetDiscoverable(&discoverable, &err)) {
              ADK_LOG_ERROR("BTControl::GetDiscoverable call failed, %s", err.c_str());
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezGetDiscoverableCallFailed + std::string(":") + err, "");
              break;
            }
            connected_msg->set_discoverable(discoverable);
            // Currently, if the adapter is enabled it is also connectable
            connected_msg->set_connectable(powered);

            bool discovering;
            if (!adapter_interface_->GetDiscovering(&discovering, &err)) {
              ADK_LOG_ERROR("BTControl::GetDiscovering call failed, %s", err.c_str());
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezGetDiscoveringCallFailed + std::string(":") + err, "");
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
          case AdkMessage::kConnectivityBtSetdiscoverable: {
            ADK_LOG_DEBUG("BTControl::BTControlRXThread():Set discoverable command");
            int timeout;

            if (!BTEnabledInConfig()) {
              ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNotEnabled, "", "set_discoverable");
              break;
            }
            //  Check if timeout is in the payload
            if(!adk_message.connectivity_bt_setdiscoverable().has_timeout()){
                ADK_LOG_ERROR("BTControl::BTControlRXThread(): no timeout");
                SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezInvalidParameter, "", "set_discoverable");
                break;
            }
            timeout = adk_message.connectivity_bt_setdiscoverable().timeout();
            ADK_LOG_DEBUG("BTControl::BT timeout: %d", timeout);

            adapter_interface_->SetDiscoverableTimeout(timeout);
            adapter_interface_->SetDiscoverable(true);
            break;
          }

          //  Exit discoverable mode
          case AdkMessage::kConnectivityBtExitdiscoverable: {
            ADK_LOG_DEBUG("BTControl::BTControlRXThread()::Exit discoverable  mode command");

            if (!BTEnabledInConfig()) {
              ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNotEnabled, "" , "exit_discoverable");
              break;
            }

            //  Invoke adapter interface to exit discoverable mode
            //  Response to ADK-IPC is sent when property changed notification is received.
            adapter_interface_->SetDiscoverable(false);
            break;
          }

          //  Start scan
          case AdkMessage::kConnectivityBtScanstart: {
            ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT scan start command");

            if (!BTEnabledInConfig()) {
              ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNotEnabled, "", "scan_start");
              break;
            }

            //  Start scan(discovery)
            adapter_interface_->StartDiscovery();
            //  The response is sent when the BT-daemon sends the scan results
            break;
          }

          //  Stop scan
          case AdkMessage::kConnectivityBtScanstop: {
            ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT scan stop command");

            if (!BTEnabledInConfig()) {
              ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNotEnabled, "", "scan_stop");
              break;
            }

            // If already stopped, send the status but call StopDiscovery anyway
            // because there might already be a StartDiscovery in flight which has
            // not yet been actioned.
            bool disc;
            if (adapter_interface_->GetDiscovering(&disc)) {
              if (!disc) {
                SendBTScanStoppedStatus();
              }
            }

            //  Stop scan (discovery)
            adapter_interface_->StopDiscovery();
            break;
          }

          //  Pair BT
          case AdkMessage::kConnectivityBtPair: {
            ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT pair command");

            if (!BTEnabledInConfig()) {
              ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNotEnabled, "", "pair");
              break;
            }

            if(!adk_message.connectivity_bt_pair().has_address()){
                ADK_LOG_ERROR("BTControl::BTControlRXThread(): no BT address");
                SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezInvalidAddress, "", "pair");
                break;
            }
            std::string address = adk_message.connectivity_bt_pair().address();
            ADK_LOG_DEBUG("BTControl::address: %s", address.c_str());

            //  Check if the BT is in the interface list or not
            DeviceParameters *device_params = GetDeviceData(address);
            if (device_params == nullptr) {
              ADK_LOG_DEBUG("BTControl::address: %s device not available",
                            address.c_str());

              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezDeviceNotInInterfaceList, address, "pair");
              break;
            }

            //  Check if the device is already paired or not
            if (device_params->paired) {
              ADK_LOG_ERROR(
                  "BTControl::BTControlRXThread(): device already paired");
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezDeviceAlreadyPaired, address, "pair");
              break;
            }

            //  Check if the optional 'no_auto_connect' flag was provided,
            //  otherwise default to automatically connecting preferred profiles
            //  after pairing completes.
            bool auto_profile_connect = true;
            if (adk_message.connectivity_bt_pair().has_no_auto_connect() &&
                adk_message.connectivity_bt_pair().no_auto_connect()) {
              auto_profile_connect = false;
            }

            //  Record the fact that we requested pairing - this is used later
            //  to decide if we should connect a profile when pairing is complete.
            requested_pairing_address_ = address;
            ADK_LOG_DEBUG("Device Pair");
            device_params->device_interface->Pair(
                      [this, address](const sdbus::Error* PairResult) {
              if ((PairResult != nullptr) && PairResult->isValid()) {
                std::string err = "Pair failed: " + PairResult->getMessage();
                SendBTErrorResponse(err, address);
                requested_pairing_address_ = "";
              }
            });

            ADK_LOG_DEBUG("BTControl::BTControlRXThread():Pair invoked");

            //  The response is sent when the BT-daemon changes the "Paired" state.
            break;
          }

          //  Connect BT
          case AdkMessage::kConnectivityBtConnect: {
            ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT connect command");

            //  Check if BT is enabled or not
            if (!BTEnabledInConfig()) {
              ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNotEnabled, "", "connect");
              break;
            }

            std::string address;

            // Check if the input message contains peer bt address or not,
            // if not try to get the address from config db file
            if (!adk_message.connectivity_bt_connect().has_address()){
                ADK_LOG_ERROR("BTControl::BTControlRXThread(): no BT address");

                if (last_connected_device_.connected_addr.empty()) {
                  ADK_LOG_ERROR("BTControl::BTControlRXThread():peer device entry not present");
                  SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezLastConnectedPeerDeviceEntryMissing, "", "connect");
                  break;
                }
                address = last_connected_device_.connected_addr;
                if (address.compare(kBTInvalidDeviceAddr) == 0) {
                  ADK_LOG_ERROR("BTControl::BTControlRXThread():peer device entry empty");
                  SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezLastConnectedPeerDeviceEmpty, "", "connect");
                  break;
                }
            } else {
              address = adk_message.connectivity_bt_connect().address();
              ADK_LOG_DEBUG("BTControl::address: %s", address.c_str());
            }
            // Note that we have initiated a connection
            AttemptProfileConnect(address);
            ADK_LOG_DEBUG("BTControl::BTControlRXThread():Connect initiated");

            //  The response is sent when BT-daemon changes the "Connected" state.
            break;
          }

          //  Disconnect BT
          case AdkMessage::kConnectivityBtDisconnect: {
            ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT disconnect command");

            if (!BTEnabledInConfig()) {
              ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNotEnabled, "", "disconnect");
              break;
            }

            std::string address;

            // Check if the input message contains peer bt address or not,
            // if not try to get the address from config db file
            if (!adk_message.connectivity_bt_disconnect().has_address()){
                ADK_LOG_ERROR("BTControl::BTControlRXThread(): no BT address");

                //  Use the last connected device if possible
                if (last_connected_device_.connected_addr.empty()) {
                  ADK_LOG_ERROR("BTControl::BTControlRXThread():peer device entry not present");
                  SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezLastConnectedPeerDeviceEntryMissing, "", "disconnect");
                  break;
                }
                address = last_connected_device_.connected_addr;
                if (address.compare(kBTInvalidDeviceAddr) == 0) {
                  ADK_LOG_ERROR("BTControl::BTControlRXThread():peer device entry empty");
                  SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezLastConnectedPeerDeviceEmpty, "", "disconnect");
                  break;
                }
            } else {
              address = adk_message.connectivity_bt_disconnect().address();
              ADK_LOG_DEBUG("BTControl::address: %s", address.c_str());
            }

            DeviceParameters *device_params = GetDeviceData(address);
            if (device_params == nullptr) {
              ADK_LOG_DEBUG("BTControl::address: %s device not available", address.c_str());
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezDeviceNotInInterfaceList, address, "disconnect");
              break;
            }

            if (device_params->device_interface == nullptr) {
              ADK_LOG_DEBUG("BTControl::%s device object not created", address.c_str());
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezDeviceObjectNotCreated, address, "disconnect");
              break;
            }

            if (!device_params->connected) {
              ADK_LOG_ERROR("BTControl::device :%s not yet connected", address.c_str());

              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezDeviceNotConnected, address, "disconnect");
              break;
            }

            // Disconnect the BT device
            device_params->device_interface->Disconnect();

            ADK_LOG_DEBUG("BTControl::BTControlRXThread():Disconnect invoked");

            break;
          }

          //  Clear paired list
          case AdkMessage::kConnectivityBtClearpairedlist: {
            ADK_LOG_DEBUG("BTControl::BTControlRXThread():Clear paired list ");

            if (!BTEnabledInConfig()) {
              ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNotEnabled, "", "clear_paired_list");
              break;
            }

            DeviceParameters *device_params;

            for (DeviceData::iterator it = device_data_.begin(); it != device_data_.end(); ++it) {
              if ((device_params = it->second) != nullptr) {
                if (device_params->paired) {
                  ADK_LOG_DEBUG("BTControl::removing paired device: %s", it->first.c_str());
                  adapter_interface_->RemoveDevice(device_params->object_path);
                  device_params->paired = false;
                }
              }
            }
            // Delete our last connected device info
            BTUpdateLastConnectedPeerDeviceAndUUID("","");
            SendBTClearPairedStatus(true);
            break;
          }

          //  Unpair the input address
          case AdkMessage::kConnectivityBtUnpair: {
            ADK_LOG_DEBUG("BTControl::BTControlRXThread():Unpair device ");

            if (!BTEnabledInConfig()) {
              ADK_LOG_ERROR("BTControl::BTControlRXThread():BT not enabled");
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNotEnabled, "", "unpair");
              break;
            }

            if(!adk_message.connectivity_bt_unpair().has_address()){
              ADK_LOG_ERROR("BTControl::BTControlRXThread(): no BT address");
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezInvalidAddress, "", "unpair");
              break;
            }
            std::string address = adk_message.connectivity_bt_unpair().address();
            ADK_LOG_DEBUG("BTControl::address: %s", address.c_str());

            //  Check if the BT is in the interface list or not
            DeviceParameters *device_params = GetDeviceData(address);
            if (device_params == nullptr) {
              ADK_LOG_DEBUG("BTControl::address: %s device not available",address.c_str());
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezDeviceNotInInterfaceList, address, "unpair");
              break;
            }

            //  Check if the device is paired or not
            if (!device_params->paired) {
              ADK_LOG_ERROR("BTControl::BTControlRXThread(): device not paired");
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezDeviceNotPaired, address, "unpair");
              break;
            }

            ADK_LOG_DEBUG("BTControl::removing paired device: %s", address.c_str());
            adapter_interface_->RemoveDevice(device_params->object_path);
            break;
          }

          //  Get paired list
          case AdkMessage::kConnectivityBtGetpairedlist: {
            ADK_LOG_DEBUG("BTControl::BTControlRXThread():Get paired list ");

            SendBTPairedDeviceList();
            break;
          }

          case AdkMessage::kConnectivityBtSetname: {
            ADK_LOG_DEBUG("BTControl::BTControlRXThread()::SetName");

            if(!adk_message.connectivity_bt_setname().has_name()) {
              ADK_LOG_ERROR("BTControl::BTControlRXThread(): no BT name included in message");
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNoBtNameInMessage, "", "set_name");
              break;
            }

            std::string name = adk_message.connectivity_bt_setname().name();
            std::string error_message;
            if(!UpdateBTName(name, error_message)) {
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

          case AdkMessage::kConnectivityBtHfpConnect: {
            ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT HFP connect command");
            // Check if the input message contains peer bt address or not.
            std::string address;
            if (adk_message.connectivity_bt_hfp_connect().has_address()){
              address = adk_message.connectivity_bt_hfp_connect().address();
              ADK_LOG_DEBUG("BTControl::address: %s", address.c_str());
            } else {
              ADK_LOG_ERROR("BTControl::BTControlRXThread(): no BT address");
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezLastConnectedPeerDeviceEntryMissing, "", "hfp_connect");
            }
            AttemptHfpProfileConnect(address);
            ADK_LOG_DEBUG("BTControl::BTControlRXThread():HFP Connect initiated");
            // The ADK response is sent when BT-daemon changes the "HFP Connected" state.
            break;
          }


          //  Disconnect BT HFP
          case AdkMessage::kConnectivityBtHfpDisconnect: {
            ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT HFP disconnect command");

            //  Check if BT is enabled or not
            if (!BTEnabledInConfig()) {
              ADK_LOG_ERROR("BTControl::BTControlRXThread():BTHfpDisconnect:BT not enabled");
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNotEnabled, "", "connect");
              break;
            }
            // Check if the input message contains peer bt address or not.
            std::string address;
            if (!adk_message.connectivity_bt_hfp_disconnect().has_address()){
                ADK_LOG_ERROR("BTControl::BTControlRXThread(): no BT address");
            } else {
              address = adk_message.connectivity_bt_hfp_disconnect().address();
              ADK_LOG_DEBUG("BTControl::address: %s", address.c_str());
            }

            DeviceParameters *device_params = GetDeviceData(address);
            if (device_params == nullptr) {
              ADK_LOG_DEBUG("BTControl::address: %s device not available", address.c_str());
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezDeviceNotInInterfaceList, address, "disconnect");
              break;
            }

            if (device_params->device_interface == nullptr) {
              ADK_LOG_DEBUG("BTControl::%s device object not created", address.c_str());
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezDeviceObjectNotCreated, address, "disconnect");
              break;
            }

            // Disconnect the BT device (TODO:: just to disconnnect HFP profile)
			// device_params->device_interface->DisconnectProfile(kHfpRemoteUUID,
                                                  // [this, address](const sdbus::Error& DisconnectResult) {
              // if (DisconnectResult.isValid()) {
                // std::string err = bt_error_messasge_.kErrorBtBluezDisconnectionFailed + std::string(":") + DisconnectResult.getMessage();
                // SendBTErrorResponse(err, address, "hfp_disconnect");
              // }
            // });

            // Disconnect the BT device
            device_params->device_interface->Disconnect();

            ADK_LOG_DEBUG("BTControl::BTControlRXThread():HFP Disconnect invoked");

            break;
          }

          case AdkMessage::kConnectivityBtHfpDialNumber: {
            ADK_LOG_DEBUG("BTControl::BTControlRXThread()::BtHfpDialNumber");
            if(!adk_message.connectivity_bt_hfp_dial_number().has_phone_number()) {
              ADK_LOG_ERROR("BTControl::BTControlRXThread(): no number included in BtHfpDialNumber message");
              SendBTErrorResponse(bt_error_messasge_.kErrorBtOfonoNoNumberInMessage, "", "dial_number");
              break;
            }
            voice_call_.phone_number = adk_message.connectivity_bt_hfp_dial_number().phone_number();
            DialNumber(adk_message.connectivity_bt_hfp_dial_number().phone_number());
            break;
          }

          case AdkMessage::kConnectivityBtHfpAnswerVoiceCall: {
            ADK_LOG_DEBUG("BTControl::BTControlRXThread()::Accept");
            if (voice_call_.voicecall_interface != nullptr){
              voice_call_.voicecall_interface->Answer([this](const sdbus::Error* result) {
                if ((result != nullptr) && result->isValid()) {
                  std::string err = bt_error_messasge_.kErrorBtOfonoVoiceCallHandlingFailed + std::string(":") + result->getMessage();
                  SendBTErrorResponse(err, "Answer voice call");
                }
              });
            }
            break;
          }
          case AdkMessage::kConnectivityBtHfpEndVoiceCall: {
            ADK_LOG_DEBUG("BTControl::BTControlRXThread()::kConnectivityBtHfpEndVoiceCall::Hangup");
            if (voice_call_.voicecall_interface != nullptr){
              voice_call_.voicecall_interface->Hangup([this](const sdbus::Error* result) {
                if ((result != nullptr) && result->isValid()) {
                  std::string err = bt_error_messasge_.kErrorBtOfonoVoiceCallHandlingFailed + std::string(":") + result->getMessage();
                  SendBTErrorResponse(err, "Hangup voice call");
                }
              });
            } else {
              SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezDeviceObjectNotCreated, "", "end_voice_call");
            }
            break;
          }
          default: {
            ADK_LOG_ERROR("BT-Control::ADK-IPC not yet supported: %d", adk_message.adk_msg_case());
            break;
          }
        }
        break;
      } // end of handling ADK-IPC messages

      //  Notifications from BT-daemon

      //  Powered change indication from BT-daemon
      case ConnectivityMessage::ConnectivityMessageID::BLUEZ_ADAPTER_POWER_CHANGE_IND: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT adapter powered ind");
        bool powered = (dynamic_cast<BlueZAdapterPowerChangeInd*>(received_message))->powered;

        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT-daemon powered: %d", powered);

        if (powered) {
          ADK_LOG_DEBUG("BTControl::BTControlRXThread(): Powered = true");

          if (!InitialiseBTWhenEnabled()) {
            ADK_LOG_ERROR("BTControl::InitialiseBTWhenEnabled() failed");
            SendBTEnableStatus(false);
          }

        } else {
          ADK_LOG_DEBUG("BTControl::BTControlRXThread():Powered = false");
          SendBTDisableStatus(true);
        }
        break;
      }

      //  Discoverable change indication from BT-daemon
      case ConnectivityMessage::ConnectivityMessageID::BLUEZ_ADAPTER_DISCOVERABLE_CHANGE_IND: {
        ADK_LOG_DEBUG("BTControl::BT adapter discoverable ind");

        bool discoverable_ind = (dynamic_cast<BlueZAdapterDiscoverableChangeInd*>(received_message))->discoverable;
        AdkMessage send_message;
        auto connected_msg = send_message.mutable_connectivity_bt_discoverable();
        discoverable_ind ? connected_msg->set_status("true") : connected_msg->set_status("false");
        ADK_LOG_DEBUG("BTControl::Sending BT set discoverable: %d response ", discoverable_ind);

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

      //  Discoverable change indication from BT-daemon
      case ConnectivityMessage::ConnectivityMessageID::BLUEZ_ADAPTER_DISCOVERING_CHANGE_IND: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT adapter discovering in");
        bool discovering_ind =(dynamic_cast<BlueZAdapterDiscoveringChangeInd*>(received_message))->discovering;

        if (discovering_ind) {
          ADK_LOG_DEBUG("BTControl::BTControlRXThread():Discovering  = true");
        } else {
          ADK_LOG_DEBUG("BTControl::BTControlRXThread():Discovering  = false");
          // Send a notification that the scan/discovering has stopped
          SendBTScanStoppedStatus();
        }
        break;
      }

      //  Registered Endpoints change indication from BT-daemon
      case ConnectivityMessage::ConnectivityMessageID::BLUEZ_ADAPTER_REGISTERED_ENDPOINTS_CHANGE_IND: {
        ADK_LOG_DEBUG("BTControl::Registered endpoints change ind");
        std::vector<std::string> endpoints = (dynamic_cast<BlueZAdapterEndpointsRegisteredChangeInd*>(received_message))->end_points;

        if (!endpoints_registered_ && !endpoints.empty()) {
          ADK_LOG_DEBUG("BTControl::At least one endpoint now registered");
          endpoints_registered_ = true;

          //  Read the peer device BT address from the config database
          if (last_connected_device_.connected_addr.empty() ||
              last_connected_device_.connected_addr.compare(kBTInvalidDeviceAddr) == 0) {
            ADK_LOG_DEBUG("BTControl::No device awaiting auto-connection");
            break;
          }

          //  Attempt auto-connection if appropriate
          if (auto_connect_) {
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
        } else if (endpoints_registered_ && endpoints.empty()) {
          ADK_LOG_DEBUG("BTControl::All endpoints de-registered");
          endpoints_registered_ = false;
        }
        break;
      }

      //  Object manager InterfaceAdded indication from BT-daemon
      case ConnectivityMessage::ConnectivityMessageID::BLUEZ_INTERFACE_ADDED_IND: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BLUEZ_INTERFACE_ADDED_IND");
        BlueZInterfaceAddedInd *interface_added = dynamic_cast<BlueZInterfaceAddedInd*>(received_message);

        std::string address = interface_added->address;
        if (address.empty()) {
          ADK_LOG_ERROR("BTControl::BLUEZ_INTERFACE_ADDED_IND(): Empty Address");
          break;
        }

        std::string name = interface_added->name;
        bool connected = interface_added->connected;
        bool paired = interface_added->paired;
        sdbus::ObjectPath object_path = interface_added->object_path;
        std::string connected_a2dp_uuid = interface_added->connected_a2dp_uuid;

        ADK_LOG_DEBUG("BTControl::InterfaceAdded ind address: %s path: %s ", address.c_str(), object_path.c_str());
        DeviceParameters *device_params = GetDeviceData(address);
        // If the device_params already exists then don't recreate it
        if (device_params == nullptr) {
          // Create a new device_params for the new device interface
          ADK_LOG_DEBUG("BTControl::BTControlRXThread():++ entry at the end");
          device_params = new DeviceParameters;
          device_data_.insert(std::pair<std::string, DeviceParameters *>(address, device_params));
          //  Do not overwrite fields which are not provided by BT Daemon since we could
          //  already be connecting a device (but not yet connected), or actively reconnecting
          //  as part of the link loss recovery mechanism
          device_params->connecting = false;
          device_params->reconnect_attempt_count = 0;
        }
        device_params->connected = connected;
        device_params->paired = paired;
        device_params->object_path = std::string(object_path);
        device_params->name = name;
        device_params->uuids = interface_added->uuids;
        // Insert the new device data
        device_data_.insert(std::pair<std::string, DeviceParameters *>(address, device_params));
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():update device params");

        //  Create the device interface as the peer side also
        //  can initiate a connection. The BT-control can then get
        //  the "Property" changed notifications for these devices as well.
        //  This is only required if the BT-control should
        //  output connect/pair/disconnect initiated from a peer BT device
        //  on the ADK-IPC bus.
        CreateDeviceInterfaceAndRegisterCb(address, device_params);
        //  Send the interface added as scan result if asked to discover the
        //  peer devices and the device isn't paired or connected (i.e. it's a
        //  genuine scan result rather than an update of an existing device)
        bool discovering_state;
        std::string err;
        if (adapter_interface_->GetDiscovering(&discovering_state, &err)) {
          if (discovering_state && !device_params->paired &&
              !device_params->connected) {
            SendBTScanStatus(address, name);
          }
        } else {
          ADK_LOG_ERROR("BTControl::GetDiscovering call failed, %s", err.c_str());
          SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezGetDiscoveringCallFailed + std::string(":") + err, "");
        }
        //  Attempt to Auto connect with a paired device
        if (auto_connect_) {
          AttemptProfileConnect(address, true);
        }
        break;
      }

      case ConnectivityMessage::ConnectivityMessageID::BLUEZ_DEVICE_UUIDS_CHANGED_IND: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():UUID change indication");
        std::string address = (dynamic_cast<BlueZDeviceUUIDChangedInd*>(received_message))->address;
        DeviceParameters *device_params = GetDeviceData(address);
        device_params->uuids = (dynamic_cast<BlueZDeviceUUIDChangedInd*>(received_message))->uuids;
        ADK_LOG_DEBUG(
            "BTControl::UUIDs updated for %s (paired:%d, connected:%d)",
            address.c_str(), device_params->paired, device_params->connected);
        // If paired and connected (ACL up), but there are no profile UUIDs
        // currently connected, and none pending connection, then initiate
        // connection of preferred profiles as there may now be some of interest
        // (and otherwise the ACL will timeout and the link will be dropped).

        // If we initiated the pair request to this device then connect an A2DP
        // profile now. If this pairing is as a result of an incoming pair
        // request/indication, or the auto profile connect feature was
        // overridden, then we do not want to initiate an A2DP connection.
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
        if (auto_connect_) {
          AttemptProfileConnect(address, true);
        }
        break;
      }

      case ConnectivityMessage::ConnectivityMessageID::BLUEZ_DEVICE_A2DP_CONNECTED_UUID_CHANGED_IND: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():Connected A2DP UUID change indication");

        std::string address = (dynamic_cast<BlueZDeviceConnectedA2dpUUIDChangedInd*>(received_message))->address;

        DeviceParameters *device_params = GetDeviceData(address);
        std::string connected_a2dp_uuid = (dynamic_cast<BlueZDeviceConnectedA2dpUUIDChangedInd*>(received_message))->connected_a2dp_uuid;

        // If we have connected to either of the A2DP profiles then store it in
        // the connected_uuid member. Note that the connected_uuids are from the local
        // point of view, so we need to store the peer's A2DP UUID so that we can
        // reconnect to it later if need be.
        if ((connected_a2dp_uuid == kA2dpSrcUUID) || (connected_a2dp_uuid == kA2dpSinkUUID)) {
          device_params->connected_uuid = (connected_a2dp_uuid == kA2dpSrcUUID ? kA2dpSinkUUID : kA2dpSrcUUID);
          device_params->connecting_uuid.clear();
          ADK_LOG_DEBUG("BTControl::BTControlRXThread():Handle Connected UUID: (peer A2DP %s)", connected_a2dp_uuid.c_str());
          SendBTConnectStatus(address);  // This will send the updated UUID list
          BTUpdateLastConnectedPeerDeviceAndUUID(address, device_params->connected_uuid);
        }
        break;
      }

      //  InterfaceRemoved indication from BT-daemon
      case ConnectivityMessage::ConnectivityMessageID::BLUEZ_INTERFACE_REMOVED_IND: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BLUEZ_INTERFACE_REMOVED_IND");
        sdbus::ObjectPath object_path = (dynamic_cast<BlueZInterfaceRemovedInd*>(received_message))->object_path;

        ADK_LOG_DEBUG("BTControl::BTControlRXThread():interface removed ind path: %s", object_path.c_str());

        DeviceParameters *device_params;
        bool remove_device = false;
        DeviceData::iterator it;

        for ( it = device_data_.begin(); it != device_data_.end(); ++it) {
          if ((device_params = it->second) != nullptr) {
            if (device_params->object_path == object_path) {
              // if the address of the found device object is the same as the
              // requested pairing address. Reset the requested pairing address
              // variable as well
              if (it->first == requested_pairing_address_) {
                requested_pairing_address_ = "";
              }
              ADK_LOG_DEBUG("BTControl::removing device: %s",  it->first.c_str());
              remove_device = true;
              break;
            }
          }
        }

        //  Remove the entry
        if (remove_device) {
          //  Delete the device_params, including the entry in the device_data_
          delete device_params;
          device_data_.erase(it);
        }


        break;
      }

      case ConnectivityMessage::ConnectivityMessageID::BLUEZ_DEVICE_PAIRED_IND: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT device paired ind");

        std::string address = (dynamic_cast<BlueZDevicePairedInd*>(received_message))->address;
        bool paired = (dynamic_cast<BlueZDevicePairedInd*>(received_message))->paired;

        ADK_LOG_DEBUG("BTControl::BT-daemon address: %s paired: %d", address.c_str(), paired);

        DeviceParameters *device_params = GetDeviceData(address);
        std::string name;
        if (device_params == nullptr) {
          //  Shouldn't have reached here - there should be a device entry!
          ADK_LOG_ERROR("BTControl::paired ind addr: %s device not available",
                        address.c_str());
        } else {
          name = device_params->name;
        }

        if (paired) {
          UpdateBTPairedState(address, true);
          SendBTPairStatus(address, name, true);
          // This covers scenarios when a device is paired and the UUIDs are already present
          // in the device object. If no UUIDs are present yet the connection will be made
          // in the CONNECTIVITY_BT_DEVICE_UUIDS_CHANGED_IND case
          if (!device_params->uuids.empty()) {
            AttemptProfileConnect(address, false);
          }
        } else {
          UpdateBTPairedState(address, false);
          SendBTPairStatus(address, name, false);
        }

        // Now send paired device list as well
        SendBTPairedDeviceList();
        break;
      }

      //  Connect indication from BT-daemon
      case ConnectivityMessage::ConnectivityMessageID::BLUEZ_DEVICE_CONNECTED_IND: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BT device connect ind");

        std::string address = (dynamic_cast<BlueZDeviceConnectedInd*>(received_message))->address;
        bool connected = (dynamic_cast<BlueZDeviceConnectedInd*>(received_message))->connected;

        ADK_LOG_DEBUG("BTControl::address: %s connected: %d", address.c_str(), connected);
        UpdateBTConnectingState(address, false);

        if (connected) {
          UpdateBTConnectedState(address, true);
          SendBTConnectStatus(address);
        } else {
          UpdateBTConnectedState(address, false);
          SendBTDisconnectStatus(address);
          DeviceParameters *device_params = GetDeviceData(address);
          if (device_params) {
            device_params->reconnect_attempt_count = 0;
            if(auto_reconnect_ && !ValidDisconnect(device_params)) {
              Reconnect(address);
            }
          }
        }
        break;
      }

      //  BlueZ service registered indication
      case ConnectivityMessage::ConnectivityMessageID::BLUEZ_SERVICE_REGISTERED_IND: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():BlueZ service registered ind");

        // It's not expected that the BlueZ service will get registered (restarted) during run time,
        // so send this info in the ADK-IPC bus
        SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezRegistered, "", "");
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

      case ConnectivityMessage::ConnectivityMessageID::CONNECTIVITY_BT_DEVICE_CONNECTED_EXT_IND: {
        ADK_LOG_DEBUG("BTControl::BTControlRXThread():CONNECTIVITY_BT_DEVICE_CONNECTED_EXT_IND");
        // get device info.
        std::string address = (dynamic_cast<BlueZDeviceConnectedUUIDExtInd*>(received_message))->address;

        hfp_connected_device_address_ = address;
        // update UUIDs
        std::vector<std::string> uuids_vector;
        bool hfp_connect_status = false;
        DeviceParameters *device_params = GetDeviceData(address);
        std::string uuids_str = "";
        if (device_params->device_interface->GetConnectedUUIDs(&uuids_vector)) {
          for (std::string str:uuids_vector) {
            ADK_LOG_DEBUG("BTControl::uuid:%s", str.c_str());
            if (str.compare(kHfpLocalUUID) == 0) {
              hfp_connect_status = true;
            }
            uuids_str += str.substr(4,4) + ';';
          }
        }else{
          uuids_str = "";
          ADK_LOG_ERROR("GetConnectedUUIDs() failed");
        }
        ADK_LOG_DEBUG("BTControl::all uuid:%s", uuids_str.c_str());
        if (hfp_connect_status) {
          SendBTHfpConnectedStatus(address);
        } else {
          SendBTHfpDisconnectedStatus(address);
        }
        break;
      }

      case ConnectivityMessage::ConnectivityMessageID::VOICECALL_INTERFACE_ADDED_IND: {
        ADK_LOG_DEBUG("BTControl::Voicecall VOICECALL_INTERFACE_ADDED_IND");
        VoicecallRegisteredChangeInd *vc_interface_added = dynamic_cast<VoicecallRegisteredChangeInd*>(received_message);
        voice_call_.state = vc_interface_added->State;
        voice_call_.object_path = std::string(vc_interface_added->object_path);
        voice_call_.voicecall_interface = std::make_shared<adk::connectivity::bluetooth::VoiceCallClient>(
            vc_interface_added->object_path);

        voice_call_.voicecall_interface->voicecall_client_->uponSignal("PropertiesChanged")
        .onInterface("org.freedesktop.DBus.Properties")
        .call([this](const std::string &interfaceName,
         const std::map<std::string, sdbus::Variant> &changedProperties, const std::vector<std::string> &invalidatedProperties) {
         for (auto itr = changedProperties.begin(); itr != changedProperties.end(); itr++) {
                std::string property_name = itr->first;
                if (interfaceName.compare(VoiceCallInterfaces::InterfaceName) == 0) {
                    if (property_name.compare(VoiceCallInterfaces::Properties::State) == 0) {
                        std::string state = itr->second.get<std::string>();
                        ADK_LOG_DEBUG("VoiceCall State changed to: %s", state.c_str());
                        SendBTHfpVoicecallState(state);
                    } else if (property_name.compare(VoiceCallInterfaces::Properties::LineIdentification) == 0) {
                        std::string lineId = itr->second.get<std::string>();
                        ADK_LOG_DEBUG("VoiceCall Line Identification number: %s", lineId.c_str());
                        SendBTHfpCLI(lineId);
                    } else if (property_name.compare(VoiceCallInterfaces::Properties::RingTone) == 0) {
                        std::string ringTone = itr->second.get<std::string>();
                        ADK_LOG_DEBUG("VoiceCall RingTone");
                        SendBTHfpRingToneRequest(ringTone);
                    }
                }
            }
        });

        voice_call_.voicecall_interface->voicecall_client_->finishRegistration();

        std::string state;
        voice_call_.voicecall_interface->GetState(&state);
        ADK_LOG_DEBUG( " --->  VoiceCall state is: %s", state.c_str());
        SendBTHfpVoicecallState(state);

        std::string lineId;
        voice_call_.voicecall_interface->GetLineIdentification(&lineId);
        ADK_LOG_DEBUG( " --->  VoiceCall LineIdentification is: %s", lineId.c_str());

        std::string ringTone;
        voice_call_.voicecall_interface->GetRingTone(&ringTone);
        ADK_LOG_DEBUG( " --->  VoiceCall RingTone mode is: %s", ringTone.c_str());
        if (state.compare("Incoming") == 0) {
          SendBTHfpCLI(lineId);
          SendBTHfpRingToneRequest(ringTone);
        }

        break;
      }
      case ConnectivityMessage::ConnectivityMessageID::VOICECALL_INTERFACE_REMOVED_IND: {
        ADK_LOG_DEBUG("BTControl::Voicecall VOICECALL_INTERFACE_REMOVED_IND");
        voice_call_.voicecall_interface = {};
        SendBTHfpCallEndedNotification(voice_call_.phone_number);
        break;
      }
      default: {
        ADK_LOG_ERROR("BTControl::Unhandled notification from btdaemon: %d",received_message->message_id);
        break;
      }
      break;
    } // end of switch statement

    delete(received_message);

  } // end of while loop
  ADK_LOG_DEBUG("BTControl::RxThread exiting");
}


//   Private methods

//  Get the BT enabled state in the config file
bool BTControl::Private::BTEnabledInConfig() {
  bool state;
  if (bt_config_->Read(&state, adk::Connectivity::keys::bt::kBTEnable)) {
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
  if (bt_config_->Read(&state, adk::Connectivity::keys::bt::kBTAutoReEnable)) {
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
    SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezNotEnabled, "", "send_paired_device_list");
    return false;
  }

  DeviceParameters *device_params;

  ADK_LOG_DEBUG("BTControl::GetBTPariedList()");
  std::string address;
  for (DeviceData::iterator it = device_data_.begin(); it != device_data_.end(); ++it) {
    if ((device_params = it->second) != nullptr) {
      if (device_params->paired) {
        auto paired_list = connected_msg->add_bt_pair_list();
        ADK_LOG_DEBUG("BTControl::BT paired device: %s name: %s",it->first.c_str(), device_params->name.c_str());

        //  Read the remote device name if it's empty
        if (device_params->name.empty()) {
          ADK_LOG_DEBUG("BTControl::Read device name");
          std::string name;
          if (device_params->device_interface->GetRemoteName(&name)) {
            device_params->name = name;
          }
        }

        //  Add the address and name in the paired list
        paired_list->set_address(it->first);
        paired_list->set_name(device_params->name);
        paired_list->set_connected(device_params->connected);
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
  if (bt_config_->Write(state, adk::Connectivity::keys::bt::kBTEnable)) {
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

  if (states_config_->Read(&lcd->connected_addr,
    adk::Connectivity::keys::bt::kBTLastConnectedPeerDevice)) {
    ADK_LOG_DEBUG("BTControl::BTReadLastConnectedPeerDeviceAndUUID()::Peer device addr: %s",
    lcd->connected_addr.c_str());
    ret = true;
  } else {
    ADK_LOG_ERROR("BTControl::BTReadLastConnectedPeerDeviceAndUUID():peer device addr read failed");
    return false;
  }

  if (states_config_->Read(&lcd->connected_a2dp_uuid,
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
  if (states_config_->Write(last_connected_device_.connected_addr,
    adk::Connectivity::keys::bt::kBTLastConnectedPeerDevice, true)) {
  } else {
    ADK_LOG_ERROR("BTControl::BTUpdateLastConnectedPeerDevice():BT addr write failed");
    return false;
  }

  if (states_config_->Write(last_connected_device_.connected_a2dp_uuid,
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
  if(!adapter_interface_->GetAlias(current_name, &err)) {
    ADK_LOG_ERROR("BTControl::UpdateBTName()::Failed to read name from adapter");
    error_message = "failed_to_set_adapter_name:" + err;
    return false;
  }

  if(current_name.compare(name) == 0) {
    return true;
  }

  if(!adapter_interface_->SetAlias(name, &err)) {
    ADK_LOG_ERROR("BTControl::UpdateBTName()::Failed to write name to adapter");
    error_message = "failed_to_set_adapter_name:" + err;
    return false;
  }

  if (!bt_config_->Write(name, adk::Connectivity::keys::bt::kBTDeviceName)) {
    ADK_LOG_ERROR("BTControl::UpdateBTName()::Failed to write name to DB");
    error_message = "failed_to_set_adapter_name";

    if(!adapter_interface_->SetAlias(current_name, &err)) {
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
  bt_config_->Read(
      &discoverable_timeout,
      adk::Connectivity::keys::bt::kBTDiscoverableTimeOut);

  //  NOTE: BT-daemon also configures the device in pairable mode when
  //  it's discoverable
  adapter_interface_->SetDiscoverableTimeout(discoverable_timeout);
  adapter_interface_->SetDiscoverable(true);
}

int BTControl::Private::GetConnectingDeviceCount() {
  ADK_LOG_DEBUG("BTControl::GetConnectingDeviceCount");

  int count = 0;
  DeviceParameters *device_params;

  for (DeviceData::iterator it = device_data_.begin(); it != device_data_.end(); ++it) {
    if ((device_params = it->second) != nullptr) {
      if (device_params->connecting) {
        ++count;
      }
    }
  }
  ADK_LOG_DEBUG("BTControl counted %d connecting devices", count);
  return count;
}

int BTControl::Private::GetConnectedDeviceCount() {
  ADK_LOG_DEBUG("BTControl::GetConnectedDeviceCount");

  int count = 0;
  DeviceParameters *device_params;

  for (DeviceData::iterator it = device_data_.begin(); it != device_data_.end(); ++it) {
    if ((device_params = it->second) != nullptr) {
      if (device_params->connected) {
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
    ADK_LOG_DEBUG("BTControl::Device not found in device_data_ - empty address string");
    return nullptr;
  }

  auto device = device_data_.find(address);
  if (device == device_data_.end()) {
    ADK_LOG_DEBUG("BTControl::Device: %s not found in device_data_",address.c_str());
    return nullptr;
  }
  ADK_LOG_DEBUG("BTControl::GetDeviceData(): %s found in device_data_", address.c_str());
  return device->second;
}

void addressCb(sdbus::Signal& signal) {  // NO LINT
  std::string address;
  signal >> address;
  ADK_LOG_DEBUG("BTControl::BTControlRXThread(): Address changed to: %s",
                address.c_str());
}

//  Callbacks for the Device objects clients
void BTControl::Private::RegisterAdapterCallbacks() {
    ADK_LOG_DEBUG("BTControl::RegisterAdapterCallbacks()");

    adapter_interface_->adapter_->uponSignal("PropertiesChanged")
        .onInterface("org.freedesktop.DBus.Properties")
        .call([this](const std::string &interfaceName, const std::map<std::string, sdbus::Variant> &changedProperties, const std::vector<std::string> &invalidatedProperties) {
            for (auto itr = changedProperties.begin(); itr != changedProperties.end(); itr++) {
                std::string property_name = itr->first;
                if (interfaceName.compare(Adapter1::InterfaceName) == 0) {
                    if (property_name.compare(Adapter1::Properties::Address) == 0) {
                        std::string address = itr->second.get<std::string>();
                        ADK_LOG_DEBUG("BTControl::BTControlRXThread(): Address changed to: %s",
                            address.c_str());
                    } else if (property_name.compare(Adapter1::Properties::Name) == 0) {
                        std::string name = itr->second.get<std::string>();
                        ADK_LOG_DEBUG("BTControl::BTControlRXThread(): Name changed to: %s",
                            name.c_str());
                    } else if (property_name.compare(Adapter1::Properties::Powered) == 0) {
                        bool status = itr->second.get<bool>();
                        ADK_LOG_DEBUG("BTControl::RegisterAdapterCallbacks(): powered status: %d",
                            status);
                        BlueZAdapterPowerChangeInd *event = new BlueZAdapterPowerChangeInd(status);
                        bt_queue_.add(event);
                    } else if (property_name.compare(Adapter1::Properties::Discoverable) == 0) {
                        bool status = itr->second.get<bool>();
                        ADK_LOG_DEBUG("BTControl::RegisterAdapterCallbacks(): discoverable: %d",
                            status);
                        BlueZAdapterDiscoverableChangeInd *event = new BlueZAdapterDiscoverableChangeInd(status);
                        bt_queue_.add(event);
                    } else if (property_name.compare(Adapter1::Properties::Discovering) == 0) {
                        bool status = itr->second.get<bool>();
                        ADK_LOG_DEBUG("BTControl::RegisterAdapterCallbacks():discovering state: %d",
                            status);
                        BlueZAdapterDiscoveringChangeInd *event = new BlueZAdapterDiscoveringChangeInd(status);
                        bt_queue_.add(event);
                    }
                } else if (interfaceName.compare(Media1::InterfaceName) == 0) {
                    if (property_name.compare(Media1::Properties::RegisteredEndpoints) == 0) {
                        std::vector<std::string> endpoints = itr->second.get<std::vector<std::string>>();
                        ADK_LOG_DEBUG("BTControl::RegisterAdapterCallbacks():registered endpoints changed");
                        BlueZAdapterEndpointsRegisteredChangeInd *event = new BlueZAdapterEndpointsRegisteredChangeInd(endpoints);
                        bt_queue_.add(event);
                    }
                }
            }
        });

    adapter_interface_->adapter_->finishRegistration();

    adapter_interface_->object_->uponSignal("InterfacesAdded")
        .onInterface("org.freedesktop.DBus.ObjectManager")
        .call([this](const sdbus::ObjectPath &objectPath, const std::map<std::string, std::map<std::string, sdbus::Variant>> &interfacesAndProperties) {
            ADK_LOG_DEBUG("BTControl::InterfaceAdded():object path: %s ", objectPath.c_str());

            if (strstr(objectPath.c_str(), "VoiceCall")) {
                auto item_map = interfacesAndProperties.find(VoiceCallInterfaces::InterfaceName)->second;
                std::string State = item_map.find(VoiceCallInterfaces::Properties::State)->second.get<std::string>();
                ADK_LOG_DEBUG("BTControl::BTControlRXThread(): State: %s", State.c_str());
                VoicecallRegisteredChangeInd *event = new VoicecallRegisteredChangeInd(objectPath, State);
                bt_queue_.add(event);
            } else {
                auto device_map = interfacesAndProperties.find(DeviceInterfaces::InterfaceName);

                if (device_map == interfacesAndProperties.end()) {
                    ADK_LOG_ERROR("BTControl::InterfaceAdded():no device");
                } else {
                    auto item_map = interfacesAndProperties.find(DeviceInterfaces::InterfaceName)->second;

                    std::string address = item_map.find(DeviceInterfaces::Properties::Address)->second.get<std::string>();

                    std::string name = item_map.find(DeviceInterfaces::Properties::Name)->second.get<std::string>();
                    bool paired = item_map.find(DeviceInterfaces::Properties::Paired)->second.get<bool>();
                    bool connected = item_map.find(DeviceInterfaces::Properties::Connected)->second.get<bool>();

                    ADK_LOG_DEBUG("BTControl::BTControlRXThread(): Device: %s", address.c_str());
                    ADK_LOG_DEBUG("BTControl::BTControlRXThread(): Name: %s", name.c_str());
                    ADK_LOG_DEBUG("BTControl::BTControlRXThread(): Paired: %d", paired);
                    ADK_LOG_DEBUG("BTControl::BTControlRXThread(): Connected: %d", connected);

                    std::vector<std::string> uuids;
                    if (item_map.find(DeviceInterfaces::Properties::UUIDs) != item_map.end()) {
                        uuids = item_map.find(DeviceInterfaces::Properties::UUIDs)->second.get<std::vector<std::string>>();
                    }

                    std::string connectedA2dpUuid;
                    if (item_map.find(DeviceInterfaces::Properties::ConnectedA2DPUUID) != item_map.end()) {
                        connectedA2dpUuid = item_map.find(DeviceInterfaces::Properties::ConnectedA2DPUUID)->second.get<std::string>();
                    }

                    BlueZInterfaceAddedInd *event = new BlueZInterfaceAddedInd(address, name, connected, paired, objectPath, uuids, connectedA2dpUuid);
                    bt_queue_.add(event);
                }
            }
        });

    adapter_interface_->object_->uponSignal("InterfacesRemoved")
        .onInterface("org.freedesktop.DBus.ObjectManager")
        .call([this](const sdbus::ObjectPath &objectPath, const std::vector<std::string> &interfaces) {
            ADK_LOG_DEBUG("BTControl::InterfacesRemoved():object path: %s",
                objectPath.c_str());

            if (strstr(objectPath.c_str(), "VoiceCall")) {
                VoicecallUnregisteredChangeInd *event = new VoicecallUnregisteredChangeInd(objectPath);
                bt_queue_.add(event);
            } else {
                BlueZInterfaceRemovedInd *event = new BlueZInterfaceRemovedInd(objectPath);
                bt_queue_.add(event);
            }
        });
    adapter_interface_->object_->finishRegistration();
}

//  Callbacks for the Device objects clients
void BTControl::Private::RegisterDeviceInterfaceCallbacks(
    const std::string &address,
    const adk::connectivity::bluetooth::BluezDeviceClient::Ptr
        &device_interface) {  // NO LINT
    ADK_LOG_DEBUG("BTControl::RegisterDeviceInterfaceCallbacks() address: %s",
        address.c_str());

    device_interface->device_->uponSignal("PropertiesChanged")
        .onInterface("org.freedesktop.DBus.Properties")
        .call([this, address](const std::string &interfaceName, const std::map<std::string, sdbus::Variant> &changedProperties, const std::vector<std::string> &invalidatedProperties) {
            for (auto itr = changedProperties.begin(); itr != changedProperties.end(); itr++) {
                std::string property_name = itr->first;
                if (interfaceName.compare(DeviceInterfaces::InterfaceName) == 0) {
                    if (property_name.compare(DeviceInterfaces::Properties::Paired) == 0) {
                        bool status = itr->second.get<bool>();
                        ADK_LOG_DEBUG("BTControl::BT-daemon paired:address: %s paired: %d ",
                            address.c_str(), status);

                        BlueZDevicePairedInd *event = new BlueZDevicePairedInd(status, address);
                        bt_queue_.add(event);
                    } else if (property_name.compare(DeviceInterfaces::Properties::Connected) == 0) {
                        bool status = itr->second.get<bool>();
                        ADK_LOG_DEBUG("BTControl::BT-daemon connect():address: %s Connected: %d ",
                            address.c_str(), status);

                        BlueZDeviceConnectedInd *event = new BlueZDeviceConnectedInd(status, address);
                        bt_queue_.add(event);
                    } else if (property_name.compare(DeviceInterfaces::Properties::Name) == 0) {
                        std::string name = itr->second.get<std::string>();
                        ADK_LOG_DEBUG("BTControl::BT-daemon name():name: %s ", name.c_str());
                    } else if (property_name.compare(DeviceInterfaces::Properties::Address) == 0) {
                        std::string address = itr->second.get <std::string> ();
                        ADK_LOG_DEBUG("BTControl::BT-daemon Address():addr: %s ", address.c_str());
                    } else if (property_name.compare(DeviceInterfaces::Properties::Class) == 0) {
                        std::uint32_t Class = itr->second.get<std::uint32_t>();
                        ADK_LOG_DEBUG("BTControl::BT-daemon Class():Class: %d ", Class);
                    } else if (property_name.compare(DeviceInterfaces::Properties::UUIDs) == 0) {
                        std::vector<std::string> uuids = itr->second.get<std::vector<std::string>>();
                        ADK_LOG_DEBUG("BTControl::BT-daemon UUID change ");

                        if (!uuids.empty()) {
                            BlueZDeviceUUIDChangedInd *event = new BlueZDeviceUUIDChangedInd(uuids, address);
                            bt_queue_.add(event);
                        } else {
                            ADK_LOG_DEBUG("No UUID props from bt-daemon");
                        }
                    } else if (property_name.compare(DeviceInterfaces::Properties::ConnectedA2DPUUID) == 0) {
                        std::string connected_a2dp_uuid = itr->second.get<std::string>();
                        ADK_LOG_DEBUG("BTControl::BT-daemon connected A2DP UUID change %s", connected_a2dp_uuid.c_str());

                        BlueZDeviceConnectedA2dpUUIDChangedInd *event = new BlueZDeviceConnectedA2dpUUIDChangedInd(connected_a2dp_uuid, address);
                        bt_queue_.add(event);
                    }
                }
            }
        });
    device_interface->device_->finishRegistration();
}

void BTControl::Private::CreateDeviceInterfaceAndRegisterCb(
    const std::string &address, DeviceParameters *device_params) {

  ADK_LOG_DEBUG("BTControl::CreateDeviceInterfaceAndRegisterCb() for address: %s", address.c_str());

  //  Create the device client if not present
  if (device_params->device_interface == nullptr) {
    device_params->device_interface =
        std::make_shared<adk::connectivity::bluetooth::BluezDeviceClient>(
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
            "registration for %s: paired -> %d, sending BlueZ paired ind",
            address.c_str(), paired);

        BlueZDevicePairedInd *event = new BlueZDevicePairedInd(paired, address);
        bt_queue_.add(event);
      }
    }

    if (device_params->device_interface->GetConnected(&connected)) {
      if (device_params->connected != connected) {
        device_params->connected = connected;
        ADK_LOG_DEBUG(
            "BTControl::Missed PropertyChanged signal during Device callback "
            "registration for %s: connected -> %d, sending BlueZ connected ind",
            address.c_str(), connected );

        BlueZDeviceConnectedInd *event = new BlueZDeviceConnectedInd(connected, address);
        bt_queue_.add(event);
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
          "BTControl::GetRemoteName call failed");
      SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezGetRemoteNameCallFailed, "");
    }

    std::vector<std::string> uuids;
    if (device_params->device_interface->GetUUIDs(&uuids)) {
      if (!uuids.empty()) {
        device_params->uuids = uuids;
        ADK_LOG_DEBUG("BTControl::Missed PropertyChanged signal during Device callback "
                      "registration for %s: uuids, sending BlueZ UUID changed ind",
                      address.c_str());

        BlueZDeviceUUIDChangedInd *event = new BlueZDeviceUUIDChangedInd(uuids, address);
        bt_queue_.add(event);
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
    if (address == requested_pairing_address_) {
      requested_pairing_address_ = "";
    }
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

  // If available, add UUID list
  DeviceParameters *device_params = GetDeviceData(address);
  if (!device_params->connected_uuid.empty()) {
    auto uuid_list = connected_msg->add_remote_uuids();
    uuid_list->set_uuid(device_params->connected_uuid);
  }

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

//  Send BT HFP connect status
void BTControl::Private::SendBTHfpConnectedStatus(const std::string &address) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_bt_hfp_connected();
  ADK_LOG_DEBUG("BTControl::SendBTHfpConnectedStatus():address: %s",
                address.c_str());
  connected_msg->set_address(address);

  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("BTControl:: SENDING MESSAGE:connectivity_bt_hfp_connected()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("BTControl:: ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("BTControl:: connectivity_bt_hfp_connected message not Initialised");
  }
}

//  Send BT HFP connect status
void BTControl::Private::SendBTHfpDisconnectedStatus(const std::string &address) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_bt_hfp_disconnected();
  ADK_LOG_DEBUG("BTControl::SendBTHfpDisconnectStatus():address: %s",
                address.c_str());
  connected_msg->set_address(address);

  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("BTControl:: SENDING MESSAGE:connectivity_bt_hfp_disconnected()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("BTControl:: ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("BTControl:: connectivity_bt_hfp_disconnected() message not Initialised");
  }
}

//  Send BT HFP voicecall state
void BTControl::Private::SendBTHfpVoicecallState(const std::string &state) {
  AdkMessage send_message;

  ADK_LOG_DEBUG("BTControl:: SendBTHfpVoicecallState():State: %s", state.c_str());
  if (state.compare(voice_call_.call_state.alerting) == 0) {
    auto status_msg = send_message.mutable_connectivity_bt_hfp_voice_call_alerting();
    ADK_LOG_DEBUG("BTControl::Sending BT HFP Alerting Status");
    if(!voice_call_.phone_number.empty()){
      status_msg->set_phone_number(voice_call_.phone_number);
    }
  } else if (state.compare(voice_call_.call_state.dialling) == 0) {
    auto status_msg = send_message.mutable_connectivity_bt_hfp_voice_call_dialling();
    ADK_LOG_DEBUG("BTControl::Sending BT HFP Dialling Status");
    if(!voice_call_.phone_number.empty()){
      status_msg->set_phone_number(voice_call_.phone_number);
    }
  } else if (state.compare(voice_call_.call_state.active) == 0) {
    auto status_msg = send_message.mutable_connectivity_bt_hfp_voice_call_active();
    ADK_LOG_DEBUG("BTControl::Sending BT HFP Active Status");
    if(!voice_call_.phone_number.empty()){
      status_msg->set_phone_number(voice_call_.phone_number);
    }
  } else if (state.compare(voice_call_.call_state.incoming) == 0) {
    auto status_msg = send_message.mutable_connectivity_bt_hfp_voice_call_incoming();
    ADK_LOG_DEBUG("BTControl::Sending BT HFP Incoming Status");
    if(!voice_call_.phone_number.empty()){
      status_msg->set_phone_number(voice_call_.phone_number);
    }
  } else if (state.compare(voice_call_.call_state.disconnected) == 0) {
    auto status_msg = send_message.mutable_connectivity_bt_hfp_voice_call_disconnected();
    ADK_LOG_DEBUG("BTControl::Sending BT HFP Disconnected Status");
    if(!voice_call_.phone_number.empty()){
      status_msg->set_phone_number(voice_call_.phone_number);
    }
  }

  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("BTControl:: SENDING MESSAGE:BT HFP VoiceCall State");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("BTControl:: ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("BTControl:: BT HFP state message not Initialised");
  }
}

//  Send BT HFP connect status
void BTControl::Private::SendBTHfpCallEndedNotification(const std::string &phone_number) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_bt_hfp_voice_call_ended();
  ADK_LOG_DEBUG("BTControl::SendBTHfpCallEndedNotification():phone_number: %s",
                phone_number.c_str());

  connected_msg->set_phone_number(phone_number);
  ADK_LOG_DEBUG("BTControl::Sending BT connect response");

  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("BTControl:: SENDING MESSAGE:connectivity_bt_hfp_voice_call_ended(()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("BTControl:: ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("BTControl:: connectivity_bt_hfp_voice_call_ended(() message not Initialised");
  }
}

//  Send BT HFP Incoming VoiceCall RingTone request
void BTControl::Private::SendBTHfpRingToneRequest(const std::string &ringTone) {
  AdkMessage send_message;
  if (ringTone.compare("ON") == 0) {
    auto connected_msg = send_message.mutable_audio_ringtone_play();
    ADK_LOG_DEBUG("BTControl - send ringtone play");
  } else if (ringTone.compare("OFF") == 0) {
    auto connected_msg = send_message.mutable_audio_ringtone_stop();
    ADK_LOG_DEBUG("BTControl - send ringtone stop");
  }

  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("BTControl:: SENDING MESSAGE:BT VoiceCall RingTone Mode");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("BTControl::ERROR: FAILED TO SEND audio_ringtone MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("BTControl::Ringtone message not Initialised");
  }
}

//  Send BT HFP CLI number
void BTControl::Private::SendBTHfpCLI(const std::string &cliNumber) {
  AdkMessage send_message;
  auto cli_msg = send_message.mutable_connectivity_bt_hfp_cli_number();
  cli_msg->set_phone_number(cliNumber);
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("BTControl::SENDING MESSAGE:connectivity_bt_hfp_cli_number()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("BTControl::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("BTControl::BTHfpCli message not Initialised");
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
  std::string err;
  if (!adapter_interface_->GetPowered(&powered, &err)) {
    ADK_LOG_ERROR("BTControl::Getpowered call failed, %s", err.c_str());
    SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezGetPoweredCallFailed + std::string(":") + err, "");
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


  //  Power-ON BT
  if (!adapter_interface_->SetPowered(true, &err)) {
    ADK_LOG_ERROR("BTControl::SetPowered call failed, %s", err.c_str());
    SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezSetPoweredCallFailed + std::string(":") + err, "");
  }

  // Rest of the BT initialisation and auto-connection will be done when
  // BT is actually enabled (Adapter Property Powered = True) by btdaemon
}

//  Initialise BT when enabled
bool BTControl::Private::InitialiseBTWhenEnabled() {
  ADK_LOG_DEBUG("BTControl::InitialiseBTWhenEnabled()");

  std::string name, err;

  //  Set the BT device name
  if (bt_config_->Read(&name, adk::Connectivity::keys::bt::kBTDeviceName)) {
    if (!adapter_interface_->SetAlias(name, &err)) {
      ADK_LOG_ERROR("BTControl::SetAlias call failed, %s", err.c_str());
      SendBTErrorResponse(bt_error_messasge_.kErrorBtBluezSetAliasCallFailed + std::string(":") + err, "");
      return false;
    }
  }

  //  Check for any existing paired or connected devices in BT-daemon
  CheckForExistingDeviceObjects();

  //  Set BT as discoverable (and pairable)
  SetBTDiscoverable();

  SendBTEnableStatus(true);

  // Initiate re-connection with the last connected device if it's not already done
  if (auto_connect_) {
    ADK_LOG_DEBUG("auto_connect to %s", last_connected_device_.connected_addr.c_str());
    AttemptProfileConnect(last_connected_device_.connected_addr, true);
  }

  //  Start scan(discovery) automatically to update the peer devices
  adapter_interface_->StartDiscovery();
  return true;
}

void BTControl::Private::CheckForExistingDeviceObjects() {
  ADK_LOG_DEBUG("BTControl::%s()", __func__);

  // Get the current list of managed objects from BT-daemon
  //ObjectManager::InterfacesAndProperties objects;
  bool success = adapter_interface_->GetManagedObjects(
    [this](const sdbus::Error* e, const ObjectManager::InterfacesAndProperties &objects){
    if ((e != nullptr) && e->isValid()) {
        ADK_LOG_DEBUG("BTControl::GetManagedObjects: %s", e->getMessage().c_str());
    }
    // Parse the list for any pre-existing device objects
    for (auto& object: objects) {
      auto object_path = object.first;
      auto interfaces = object.second;

      // Device objects will support the DeviceInterfaces::InterfaceName interface
      auto device_interface = interfaces.find(DeviceInterfaces::InterfaceName);
      if (device_interface != interfaces.end()) {
        ADK_LOG_DEBUG("BTControl: GetManagedObjects: Found device object: %s",
                      object_path.c_str());

        // Check the properties to see if device is currently paired or connected
        auto properties = device_interface->second;

        auto paired_property = properties.find("Paired");
        auto connected_property = properties.find("Connected");

        bool paired = false;
        bool connected = false;

        if (paired_property != properties.end()) {
          paired = paired_property->second.get<bool>();
        }
        if (connected_property != properties.end()) {
          connected = connected_property->second.get<bool>();
        }

        // Only add the device to our internal data structure if it is currently
        // paired or connected. This function is only ever called just before a
        // scan is about to be initiated, so any other devices will be replaced by
        // the results of the scan anyway as soon as StartDiscovery() is called.
        // We are only interested in devices that persist across scans and are
        // unaffected by fresh scan results.
        if (paired || connected) {
          ADK_LOG_DEBUG(
              "BTControl: GetManagedObjects:   ^ paired:%d, connected:%d, adding "
              "to device_data list",
              paired, connected);

          // Extract the rest of the device parameters from its properties
          auto name_property = properties.find("Name");
          auto address_property = properties.find("Address");
          auto conn_a2dp_uuid_property = properties.find("ConnectedA2DPUUID");
          auto uuids_property = properties.find("UUIDs");


          std::string name;
          std::string address;
          std::string conn_a2dp_uuid;
          std::vector<std::string> uuids;

          if (name_property != properties.end()) {
            name = name_property->second.get<std::string>();
          }
          if (address_property != properties.end()) {
            address = address_property->second.get<std::string>();
          }
          if (conn_a2dp_uuid_property != properties.end()) {
            conn_a2dp_uuid = conn_a2dp_uuid_property->second.get<std::string>();
          }
          if (uuids_property != properties.end()) {
            uuids = uuids_property->second.get<std::vector<std::string>>();
          }

          // Queue up the device to be added to our internal device_data list
          BlueZInterfaceAddedInd *event =
              new BlueZInterfaceAddedInd(address, name, connected, paired,
                                         object_path, uuids, conn_a2dp_uuid);
          bt_queue_.add(event);
        }
      }
    }
  });
  if (!success) {
    ADK_LOG_DEBUG("BTControl: GetManagedObjects: Method call failed");
    return;
  }
}

// Get HCI code for disconnect and determine if it is a valid user prompted disconnect
// or an invalid disconnect
bool BTControl::Private::ValidDisconnect(DeviceParameters *device_params) {

  bool ValidDisconnect = true;
  uint32_t DisconnectCode;

  ADK_LOG_DEBUG("BTControl::ValidDisconnect()");

  if(device_params->device_interface->GetDisconnectReason(DisconnectCode)) {
    const uint32_t kHCITimeoutErrorCode = 0x08;
    ValidDisconnect = (kHCITimeoutErrorCode != DisconnectCode);
  } else {
    ADK_LOG_ERROR("BTControl::AttemptReconnect Failed to retrieve disconnect code");
  }

  return ValidDisconnect;
}

void BTControl::Private::Reconnect(const std::string &address) {
  ADK_LOG_DEBUG("BTControl::Reconnect()");

  DeviceParameters *device_params = GetDeviceData(address);

  if (device_params) {
    if (!device_params->connected &&  device_params->paired && !device_params->connecting ) {
      ADK_LOG_DEBUG("No connection - retry reconnect attempt count %d\n", device_params->reconnect_attempt_count);

      UpdateBTConnectingState(address, true);
      device_params->device_interface->ConnectProfile(device_params->connecting_uuid,
                                              [this, address](const  sdbus::Error* ConnectResult) {

        DeviceParameters *device_params = GetDeviceData(address);
        if ((ConnectResult != nullptr) && ConnectResult->isValid()) {
          UpdateBTConnectingState(address, false);
          device_params->reconnect_attempt_count++;

          if((static_cast<int32_t>(device_params->reconnect_attempt_count) < reconnect_attempts_)) {
            timer_task_ = Timer::create()->createTask([this, address]() { Reconnect(address); },
                                              reconnect_attempt_period_);
          }
        }
      });
    }
    else {
      ADK_LOG_DEBUG("BTControl::Reconnect() No retry connected:%d reconnect_attempt_count %d",
                                              device_params->connected, device_params->reconnect_attempt_count);
    }
  }
}

void BTControl::Private::ClearData() {
  ADK_LOG_DEBUG("BTControl::ClearData()");

  // Delete the device params entries in the device_data_
  DeviceParameters *device_params;
  for (auto& device : device_data_) {
    device_params = device.second;
    if (device_params != nullptr) {
      delete device_params;
    }
  }

  //  Now delete the device_data_ entry itself
  device_data_.clear();

  // delete all the pending events in the bt message queue
  while (bt_queue_.size()){
    auto event =  bt_queue_.remove();
    delete event;
  }

  // Reset the other BT control variables
  endpoints_registered_ = false;
  requested_pairing_address_ = "";
}

// Place an outgoing Voice Call.
void BTControl::Private::DialNumber(const std::string &number) {
  adapter_interface_->Dial(number, [this, number](const sdbus::Error* dialResult) {
    if ((dialResult != nullptr) && dialResult->isValid()) {
      std::string err = bt_error_messasge_.kErrorBtOfonoDialVoiceCallFailed + std::string(":") + dialResult->getMessage();
      SendBTErrorResponse(err, number);
    }
  });
}
}  //  namespace bluetooth
}  //  namespace connectivity
}  //  namespace adk
