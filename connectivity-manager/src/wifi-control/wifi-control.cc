/*
Copyright (c) 2018-2019, The Linux Foundation. All rights reserved.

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

#include "wifi-control.h"
#include "config-keys.h"
#include "qcmap-control.h"
#include "utils/utils.h"
#include "wifi-scan.h"

#include <adk/wakelock.h>
#include <adk/config/config.h>
#include <adk/ipc/service.h>
#include <adk/ipc/serviceemitter.h>

#include <data/QCMAP_Client.h>

#include <unistd.h>
#include <iostream>
#include <regex>
#include <string>
#include <tuple>

#include <boost/assign/list_of.hpp>
#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>

#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDOUT
#define ADK_LOG_LEVEL adk_log_level::DEBUG
#include "adk/log.h"

using adk::config::Config;

using adk::msg::AdkMessage;
using adk::msg::AdkMessageService;

//  Update Wi-Fi advanced parameters
#define UPDATE_WIFI_ADVANCED_PARAMS 1

namespace adk {
namespace connectivity {
namespace wifi {

//  Private data structure for Wi-Fi Control
class WiFiControl::Private {
 public:
  Private(AdkMessageService *connectivity,
          std::shared_ptr<ConnectivityQueue<ConnectivityCommand>> queue)
      : message_service_(connectivity), connectivity_queue(queue) {}
  // Connectivity queue over which the Wifi control receives Messages from
  // Connectivity Manager
  std::shared_ptr<ConnectivityQueue<ConnectivityCommand>> connectivity_queue;

  // Message listener thread for processing commands from the connectivity queue
  std::thread rx_thread_;

  //  Connectivity Manager object for sending status signals
  AdkMessageService *message_service_;

  //  QCMAP Control object
  std::unique_ptr<QCMAPControl> qcmap_control;

  std::unique_ptr<Config> connectivity_wifi_config;
  std::unique_ptr<Config> device_config;
  std::unique_ptr<Config> connectivity_states_config;

  //  Connect timeout - how long to wait for STA connect indication (default
  //  setting)
  int sta_connect_timeout_sec = 15;

  //  Wi-Fi control receiver thread
  void WiFiControlRXThread();

  //  Get Wi-Fi enable state from config file
  bool GetWiFiEnableState(bool *state);

  //  Set Wi-Fi enable state in config file
  bool SetWiFiEnableState(const bool state);

  //  Get Wi-Fi onboard state from config file
  bool GetWiFiOnboardState(bool *state);

  //  Set Wi-Fi onboard state in config file
  bool SetWiFiOnboardState(const bool state);

  //  Get Wi-Fi home AP connected state (configured) from config file
  bool GetWiFiSTAhomeAPConnected(bool *state);

  //  Set Wi-Fi home AP connected state (configured) in config file
  bool SetWiFiSTAhomeAPConnected(const bool connected);

  //  Get Wi-Fi home AP auto connect configuration from config file
  bool GetWiFiSTAhomeAPAutoConnect(bool *auto_connect);

  //  Update Wi-Fi onboard AP config by reading the config file
  bool UpdateWiFiOnboardAPConfig(const bool sta_mode_active);

  //  Update Wi-Fi  AP config by reading the config file
  bool UpdateWiFiMLANAPConfig();

  //  Update Wi-Fi Tx power by reading the config file
  bool UpdateWiFiMLANAPTxPower();

  //  Send Wi-Fi enable status in ADK-IPC bus
  void SendWiFiEnableStatus(const bool status);

  //  Send Wi-Fi disable status in ADK-IPC bus
  void SendWiFiDisableStatus(const bool status);

  //  Send Wi-Fi connect status in ADK-IPC bus
  void SendWiFiConnectStatus(const bool status, const std::string &ssid);

  //  Send Wi-Fi connecting status in ADK-IPC bus
  void SendWiFiConnectingStatus(const std::string &ssid);

  //  Send Wi-Fi onboarding status in ADK-IPC bus
  void SendWiFiOnboardingStatus(const bool status);

  //  Send Wi-Fi onboard status in ADK-IPC bus
  void SendWiFiOnboardStatus(const bool status, const std::string &ssid);

  //  Send Wi-Fi scan results in ADK-IPC bus
  void SendWiFiScanResults(const bool status,
                           const std::vector<ScanInfo> &scanList);

  //  Send Ethernet connected message in ADK-IPC bus
  void SendEthernetConnected();

  //  Send Ethernet disconnected message in ADK-IPC bus
  void SendEthernetDisconnected();

  //  Wait for connection to AP
  bool WaitForConnectionToAP();

  //  Take a backup of wpa_supplicant conf file
  bool BackupHomeAPWPASupplicantConf();

  //  Restore the backed-up wpa_supplicant conf file
  bool RestoreHomeAPWPASupplicantConf();

  //  Connect with home AP
  bool STAConnectWithHomeAP();

  //  Extract STA Wi-Fi connect common parameters
  bool STAConnectGetCommonParams(
      adk::msg::AdkMessage input_data, std::string *ssid,
      std::string *passphrase);

  //  STA mode connect with AP
  bool STAConnectWithAP(const std::string &ssid,
                        const std::string &password,
                        bool  connect_with_wps_router);

  //  Send MLAN Onboarding start status
  void SendWiFiMLANStartOnboardingStatus(const bool status,
                                         const std::string &ssid);

  //  Send MLAN onboarding stop status
  void SendWiFiMLANStopOnboardingStatus(const bool status);

  //  Send MLAN AP start lead status
  void SendWiFiMLANStartLeadStatus(const bool status,
                                   const std::string &mlan_ap_ssid,
                                   const std::string &mlan_ap_password);

  //  Set MLAN AP enable state
  bool SetWiFiMLANAPEnable(const bool state);

  //  Get MLAN AP credentials
  bool GetWiFiMLANAPCredentials(std::string *ret_ssid,
                                std::string *ret_password);

  //  Set MLAN AP get credentials
  void SendWiFiMLANAPGetCredentialsStatus(const bool status,
                                          const std::string &mlan_ap_ssid,
                                          const std::string &mlan_ap_password);

  //  Send MLAN stop lead status
  void SendWiFiMLANStopStatus(const bool status);

  //  Send MLAN slave start status
  void SendWiFiMLANStartSlaveStatus(const bool status, const std::string &ssid);

  //  Send MLAN slave stop status
  void SendWiFiMLANStopSlaveStatus(const bool status);

  //  Get the current SSID for the STA connection
  bool GetSTAConnectionSSID(std::string *ssid_ptr);

  //  Activate Wi-Fi after changing modes (AP/STA)
  bool ActivateWiFi(void);

  //  Set Wi-Fi MLAN lead/slave state in connectivity.states db file
  bool SetWiFiMLANLeadState(const bool lead);

  //  Get Wi-Fi MLAN lead/slave state from connectivity.states db file
  bool GetWiFiMLANLeadState(bool *lead);

  //  Update the AP LAN configuration by reading the database file
  bool UpdateAPLANConfiguration();

  // Wi-Fi MLAN AP gateway IP address from connectivity.wifi db file
  bool GetWiFiMLANAPGatewayIPAddr(std::string *ap_gateway_addr);

  // Wi-Fi MLAN AP netmask from connectivity.wifi db file
  bool GetWiFiMLANAPNetmask(std::string *ap_netmask);

  //  Get Wi-Fi MLAN DHCP start address from connectivity.wifi db file
  bool GetWiFiMLANDHCPStartAddr(std::string *ap_dhcp_start_addr);

  //  Get Wi-Fi MLAN DHCP end address from connectivity.wifi db file
  bool GetWiFiMLANDHCPEndAddr(std::string *ap_dhcp_end_addr);

  //  Get Wi-Fi MLAN DHCP lease time from connectivity.wifi db file
  bool GetWiFiMLANDHCPLeaseTime(int *ap_dhcp_lease_time);

  //  Update wpa_supplicant conf file
  bool UpdateWPASupplicantConfFile(const std::string &ssid,
                                   const std::string &password);

  //  Escape the special\escape characters for system cmd execution
  void EscapeForShell(std::string &user_input);


};

//  Wi-Fi Control service
WiFiControl::WiFiControl(
    AdkMessageService *connectivity_manager,
    std::shared_ptr<ConnectivityQueue<ConnectivityCommand>> queue)
    : data_(new Private(connectivity_manager, queue)) {
  data_->qcmap_control = std::unique_ptr<QCMAPControl>(new QCMAPControl(queue));

  ADK_LOG_DEBUG("WiFiControl::WiFiControl Started()");
}

WiFiControl::~WiFiControl() {
  if (data_->rx_thread_.joinable()) {
    ADK_LOG_ERROR("Wi-Fi-Control::Destructor called before stopping RX thread");
    Stop();
  }
  ADK_LOG_DEBUG("Wi-Fi-Control::WiFiControl Ended()");
}

bool WiFiControl::Init() {
  bool wifi_enabled;
  bool onboarded;

  ADK_LOG_DEBUG("Wi-Fi-Control::Init()");

  data_->connectivity_wifi_config =
      adk::config::Config::Create(CONFIG_PATH_CONNECTIVITY_WIFI);
  if (data_->connectivity_wifi_config == nullptr) {
    ADK_LOG_ERROR("Wi-Fi-Control::Failed to open db file: %s ",
                  CONFIG_PATH_CONNECTIVITY_WIFI);

    return false;
  }

  data_->device_config = adk::config::Config::Create(CONFIG_PATH_DEVICE);
  if (data_->device_config == nullptr) {
    ADK_LOG_ERROR("Wi-Fi-Control::Failed to open db file: %s",
                  CONFIG_PATH_DEVICE);

    return false;
  }
  data_->connectivity_states_config =
      adk::config::Config::Create(CONFIG_PATH_CONNECTIVITY_STATES);
  if (data_->connectivity_states_config == nullptr) {
    ADK_LOG_ERROR("Wi-Fi-Control::Failed to open db file: %s",
                  CONFIG_PATH_CONNECTIVITY_STATES);

    return false;
  }
  //  Read from config file
  data_->connectivity_wifi_config->Read(
      &data_->sta_connect_timeout_sec,
      adk::Connectivity::keys::wifi::kWiFiSTAConnectTimeout);

  //  Start Wi-Fi Control listener thread
  data_->rx_thread_ = std::thread([this]() { data_->WiFiControlRXThread(); });

  if (!data_->qcmap_control->QCMAPControlStatus()) {
    ADK_LOG_ERROR("Wi-Fi-Control::Failed to setup QCMAP Control");
    return false;
  }

  //  Enable QCMAP/MobileAP client first.
  if (!data_->qcmap_control->enableMobileap()) {
    ADK_LOG_ERROR("Wi-Fi-Control::** QCMAP ENABLE FAILED - EXITING");
    return false;
  }

  //  Set NAT type to restrict the port numbers configured by QCMAP
  if (!data_->qcmap_control->setNATTypeToPortRestricted()) {
    ADK_LOG_ERROR("Wi-Fi-Control::** QCMAP Set NAT Type failed - EXITING");
    return false;
  }

  //  Set NAT type to restrict the port numbers configured by QCMAP
  if (!data_->qcmap_control->setNATTypeToPortRestricted()) {
    ADK_LOG_ERROR("Wi-Fi-Control::** QCMAP Set NAT Type failed - EXITING");
    return false;
  }

  //  Set the state of Wi-Fi after a device/application reset
  //  TO-DO: this needs rework when moved to a network state machine

  if (!data_->GetWiFiEnableState(&wifi_enabled) ||
      !data_->GetWiFiOnboardState(&onboarded)) {
    ADK_LOG_ERROR("Wi-Fi-Control::InitWiFi():Wi-Fi state read failed");
    return false;
  }

  //  Start onboarding automatically if the Wi-Fi is not yet configured
  if (wifi_enabled && !onboarded) {
    ADK_LOG_DEBUG("Wi-Fi-Control::InitWiFi():enabled+not-onboarded");

    ConnectivityCommand connectivity_command;

    //  Wi-Fi is enabled in configuration,
    //  enable it in the driver also.
    connectivity_command.command = CONNECTIVITY_WIFI_ENABLE_CMD;
    data_->connectivity_queue->add(connectivity_command);

    //  Wi-Fi is enabled, but not yet onboarded,
    //  so start onboarding automatically after a reset
    connectivity_command.command = CONNECTIVITY_WIFI_ONBOARD_CMD;
    data_->connectivity_queue->add(connectivity_command);
  } else if (onboarded) {
    bool success = true;
    bool mlan_ap_enable;
    ADK_LOG_DEBUG("Wi-Fi-Control::InitWiFi():onboarded");

    //  TBD: should we disable Wi-Fi before configuring it again?

    //  Enable MLAN AP if configured
    if (data_->connectivity_wifi_config->Read(
            &mlan_ap_enable,
            adk::Connectivity::keys::wifi::kWiFiMLANAPEnable) &&
        (mlan_ap_enable)) {
      //  Set AP+STA mode if configured
      if (data_->qcmap_control->setWlanModeApSTA()) {
        ADK_LOG_DEBUG("Wi-Fi-Control::InitWiFi():AP+STA success");
      } else {
        ADK_LOG_ERROR("Wi-Fi-Control::InitWiFi():AP+STA failed");
        success = false;
      }
    } else {
      //  Set only STA mode
      if (data_->qcmap_control->setWlanModeSta()) {
        ADK_LOG_DEBUG("Wi-Fi-Control::InitWiFi():STA mode success");
      } else {
        ADK_LOG_ERROR("Wi-Fi-Control::InitWiFi():Set STA mode failed");
        success = false;
      }
    }

    //  Now enable Wi-Fi if it was enabled before
    if ((success) && (wifi_enabled)) {
      ConnectivityCommand connectivity_command;
      connectivity_command.command = CONNECTIVITY_WIFI_ENABLE_CMD;
      data_->connectivity_queue->add(connectivity_command);
    } else {
      ADK_LOG_DEBUG("Wi-Fi-Control::InitWiFi():disabled");
    }
  } else if (!wifi_enabled) {
    ADK_LOG_DEBUG("Wi-Fi-Control::InitWiFi():disabled");

    //  Wi-Fi was disabled before, so keep it disabled.
    ConnectivityCommand connectivity_command;
    connectivity_command.command = CONNECTIVITY_WIFI_DISABLE_CMD;
    data_->connectivity_queue->add(connectivity_command);
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::unhandled enable: %d, onboarded:%d",
                  wifi_enabled, onboarded);

    return false;
  }

  return true;
}

void WiFiControl::Stop() {
  // Send exit command to RX thread
  ConnectivityCommand connectivity_command;
  connectivity_command.command = CONNECTIVITY_MANAGER_EXIT_CMD;
  data_->connectivity_queue->add(connectivity_command);

  // Wait for thread to exit
  if (data_->rx_thread_.joinable()) {
    data_->rx_thread_.join();
  }
}

void WiFiControl::Private::WiFiControlRXThread() {
  ADK_LOG_INFO("Wi-Fi-Control::WiFiControlRXThread()");

  ConnectivityCommand received_command;
  bool onboarded;
  bool wifi_enabled;
  bool running = true;

  //  Wait for the Wi-Fi control messages in the connectivityQueue
  while (running) {
    //  Get the input Wi-Fi control commands from the connectivity queue
    system_wake_lock_toggle(false, kWakelockWifi, 0);
    received_command = connectivity_queue->remove();
    system_wake_lock_toggle(true, kWakelockWifi, 0);

    ADK_LOG_INFO("Wi-Fi-Control::command received: %d",
                 received_command.command);

    //  Read the current state
    if (!GetWiFiEnableState(&wifi_enabled) ||
        !GetWiFiOnboardState(&onboarded)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi state read failed");
      break;
    }

    switch (received_command.command) {

      // Exit command from connectivity manager (internal)
      case CONNECTIVITY_MANAGER_EXIT_CMD:
      {
        ADK_LOG_DEBUG("Wi-Fi-Control::Exit command");
        running = false;
      }
      break;

      //  Enable Wi-Fi
      case CONNECTIVITY_WIFI_ENABLE_CMD:
      {
        if (!qcmap_control->enableWlan(true)) {
          ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi enable failed first");

          //  Try again after disabling Wi-Fi first.
          if (!qcmap_control->enableWlan(false)) {
            ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi disable before enable failed");
          }

          //  Now try enabling again.
          if (!qcmap_control->enableWlan(true)) {
            ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi enable failed again");
            SendWiFiEnableStatus(false);
            break;
          }
        }
        ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi enabled");

        //  Update the state and send the status message
        SetWiFiEnableState(true);
        SendWiFiEnableStatus(true);

        //  Wait for the STA connection to AP when Wi-Fi is enabled
        if (onboarded && WaitForConnectionToAP()) {
          ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi STA mode connected after enable");
        } else {
          //  Initiate a connection to homeAP if it was connected before
          STAConnectWithHomeAP();
        }
      }
      break;

      //  Disable Wi-Fi
      case CONNECTIVITY_WIFI_DISABLE_CMD:
      {
        if (!qcmap_control->enableWlan(false)) {
          ADK_LOG_ERROR("Wi-Fi-Control::disable failed");
          SendWiFiDisableStatus(false);
        }
        ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi disabled");

        // Update the state and send the status message
        SendWiFiDisableStatus(true);
        SetWiFiEnableState(false);
      }
      break;

      //  Wi-Fi onboarding
      case CONNECTIVITY_WIFI_ONBOARD_CMD:
      {
        //  Should allow onboarding only if is Wi-Fi enabled
        if (!wifi_enabled) {
          SendWiFiOnboardingStatus(false);
          break;
        }

        //  Set Onboard AP + STA configuration
        if (UpdateWiFiOnboardAPConfig(true)) {
          ADK_LOG_DEBUG("Wi-Fi-Control::Set Onboard AP config successful");
        } else {
          ADK_LOG_ERROR("Wi-Fi-Control::Set Onboard AP config fail");
          SendWiFiOnboardingStatus(false);
          break;
        }

        //  Set AP(Soft-AP)+STA mode
        if (qcmap_control->setWlanModeApSTA()) {
          ADK_LOG_DEBUG("Wi-Fi-Control::Set Onboard-AP+STA mode successful");
        } else {
          ADK_LOG_ERROR("Wi-Fi-Control::Set Onboard-AP+STA mode failed");
          SendWiFiOnboardingStatus(false);
          break;
        }

        //  Remove wpa_supplicant entries so that STA mode will not get
        //  connected when the device is going to be onboarded with another AP
        if (!UpdateWPASupplicantConfFile("","")) {
          ADK_LOG_ERROR("Wi-Fi-Control::Update wpa_supplicant conf failed");
          SendWiFiOnboardingStatus(false);
          break;
        }

        //  Wi-Fi modes changed, activate Wi-Fi to get it effective
        if (!ActivateWiFi()) {
          ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi activate failed");
          SendWiFiOnboardingStatus(false);
          break;
        }

        //  New onboarding command received - update the state
        SetWiFiOnboardState(false);

        // Set the flag that home-AP as not connected as the user is going
        // to onboard with another home-AP
        SetWiFiSTAhomeAPConnected(false);

        //  Send the response
        SendWiFiOnboardingStatus(true);
      }
      break;

      //  Wi-Fi scan
      case CONNECTIVITY_WIFI_SCAN_CMD:
      {
        const char *scan_interface = "wlan0";
        std::vector<ScanInfo> in_scan_list;

        //  Should allow scan only if Wi-Fi is enabled
        if (!wifi_enabled) {
          SendWiFiScanResults(false, in_scan_list);
          break;
        }

        ADK_LOG_DEBUG("Wi-Fi-Control::Perform Wi-Fi scan");

        if (performWiFiScan(scan_interface, &in_scan_list) == 0) {
          ADK_LOG_DEBUG("Wi-Fi control::Wi-Fi scan successful");
          printWiFiScanlist(in_scan_list);

          // TO-DO send scan results
          SendWiFiScanResults(true, in_scan_list);

        } else {
          ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi scan failed");
          SendWiFiScanResults(false, in_scan_list);
          break;
        }
      }
      break;

      //  Wi-Fi STA connect
      case CONNECTIVITY_WIFI_CONNECT_CMD:
      {
        std::string ssid;
        std::string passphrase;
        bool homeAP = false;
        bool wps = false;

        //  Should allow connect only if Wi-Fi is enabled
        if (!wifi_enabled) {
          ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi disabled when connect command");
          SendWiFiConnectStatus(false, ssid);
          break;
        }

        //  Check if wps flag key exists
        if (!received_command.payload_adk_ipc.connectivity_wifi_connect()
                 .has_wps()) {
          ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi connect no wps");
        } else {
          wps = received_command.payload_adk_ipc.connectivity_wifi_connect().wps();
        }

        //  SSID and password must be there in the input ADK-IPC message
        //  if we're not trying to connect with a WPS enabled router
        if (!wps) {
          //  Get the SSID and password from the input ADK-IPC message
          if (!STAConnectGetCommonParams(received_command.payload_adk_ipc, &ssid,
                                         &passphrase)) {
            ADK_LOG_ERROR("Wi-Fi-Control::Unexpected params in ADK-IPC command");

            SendWiFiConnectStatus(false, ssid);
            break;
          }
        }

        //  Check if homeAP flag key exists
        if (!received_command.payload_adk_ipc.connectivity_wifi_connect()
                 .has_homeap()) {
          ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi connect no has_homeap");
        } else {
          homeAP = received_command.payload_adk_ipc.connectivity_wifi_connect().homeap();
        }

        if (STAConnectWithAP(ssid, passphrase, wps)) {
          //  The connection to AP successful, so take a backup of this
          //  wpa_supplicant.conf file if it's the homeAP as it's required
          //  to revert to home-AP if a new connection fails later
          if (homeAP) {
            ADK_LOG_DEBUG("Wi-Fi-Control::backup wpa_supplicant conf for homeAP");
            SetWiFiSTAhomeAPConnected(true);
            if (!BackupHomeAPWPASupplicantConf()) {
              ADK_LOG_ERROR( "Wi-Fi-Control::backup wpa_supplicant conf failed");
            }
          }
        } else {
          //  New connection failed, initiate a connection to homeAP
          //  if it was connected before
          STAConnectWithHomeAP();
        }
      }
      break;

      //  Wi-Fi complete onboarding
      case CONNECTIVITY_WIFI_COMPLETE_ONBOARDING:
      {
        ADK_LOG_DEBUG("Wi-Fi-Control::Complete onboarding");

        //  Should allow this command only if Wi-Fi is enabled
        if (!wifi_enabled) {
          SendWiFiOnboardStatus(false, "");
          break;
        }

        //  Complete the onboarding if it's not yet completed
        if (onboarded) {
          ADK_LOG_ERROR("Wi-Fi-Control::already onboarded");
          SendWiFiOnboardStatus(false, "");
          break;
        }

        std::string cmd;
        bool mlan_ap_enable = false;
        bool success = true;
        int count = 0;

        //  Check if MLAN AP should be enabled at this state.

        //  The onboard-AP (Soft-AP) gets disabled when the Wi-Fi mode
        //  is changed below.

        connectivity_wifi_config->Read(
            &mlan_ap_enable, adk::Connectivity::keys::wifi::kWiFiMLANAPEnable);

        //  Enable MLAN AP + STA mode if configured
        if (mlan_ap_enable) {
          //  Set MLAN AP configuration
          ADK_LOG_DEBUG("Wi-Fi-Control::MLAN AP enable mode");
          if (UpdateWiFiMLANAPConfig()) {
            ADK_LOG_DEBUG("Wi-Fi-Control::Set MLAN AP config successful");
          } else {
            ADK_LOG_ERROR("Wi-Fi-Control::Set MLAN AP config failed");
            SendWiFiOnboardStatus(false, "");
            break;
          }

          //  Set AP+STA mode
          if (qcmap_control->setWlanModeApSTA()) {
            ADK_LOG_DEBUG("Wi-Fi-Control::Set AP+STA mode successful");
          } else {
            ADK_LOG_ERROR(
                "Wi-Fi-Control::Set AP+STA failed onboard completion");
            SendWiFiOnboardStatus(false, "");
            break;
          }
        } else {
          //  Set STA mode for connecting to home AP
          if (qcmap_control->setWlanModeSta()) {
            ADK_LOG_DEBUG("Wi-Fi-Control::Set STA mode successful");
          } else {
            ADK_LOG_ERROR("Wi-Fi-Control::Set STA failed onboard completion");
            SendWiFiOnboardStatus(false, "");
            break;
          }
        }

        //  Wi-Fi modes changed, activate Wi-Fi to get it effective
        if (!ActivateWiFi()) {
          ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi activate failed");
          SendWiFiOnboardStatus(false, "");
          break;
        }

        //  TBD: should wait for STA mode re-connection with home AP?
        if (!WaitForConnectionToAP()) {
          ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi STA mode connect failed");
          SendWiFiOnboardStatus(false, "");
          break;
        } else {
          ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi STA mode connect success");
        }

        //  Onboarding successful - update the Wi-Fi state and send message
        SetWiFiOnboardState(true);
        std::string ssid;
        GetSTAConnectionSSID(&ssid);
        SendWiFiOnboardStatus(true, ssid);

        //  Set MLAN AP Tx power
        if (mlan_ap_enable) {
          if (UpdateWiFiMLANAPTxPower()) {
            ADK_LOG_DEBUG("Wi-Fi-Control::Set MLAN AP Tx power successful");
          } else {
            ADK_LOG_ERROR("Wi-Fi-Control::Set MLAN AP Tx power fail");
          }
        }
      }
      break;

      //  Wi-Fi MLAN Onboarding start
      case CONNECTIVITY_WIFI_MLAN_ONBOARDING_START:
      {
        std::string ssid;
        std::string passphrase;

        ADK_LOG_DEBUG("Wi-Fi-Control::MLAN onboarding start cmd");

        //  Should allow the command only if Wi-Fi is enabled
        if (!wifi_enabled) {
          ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi disabled start mlan command");
          SendWiFiMLANStartOnboardingStatus(false, ssid);
          break;
        }

        //  Get the SSID and password from the input ADK-IPC message
        if (received_command.payload_adk_ipc.connectivity_wifi_mlanonboardingstart().has_ssid()) {
            ssid = received_command.payload_adk_ipc.connectivity_wifi_mlanonboardingstart().ssid();
        } else {
          ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi connect invalid para: no SSID");
          SendWiFiMLANStartOnboardingStatus(false, ssid);
        }

        if (received_command.payload_adk_ipc.connectivity_wifi_mlanonboardingstart().has_password()) {
          passphrase = received_command.payload_adk_ipc.connectivity_wifi_mlanonboardingstart().password();
        }

        //  Connect with the input AP
        if (STAConnectWithAP(ssid, passphrase, false)) {
          SendWiFiMLANStartOnboardingStatus(true, ssid);
        } else {
          //  Connection failed
          SendWiFiMLANStartOnboardingStatus(false, ssid);

          //  Initiate a connection to homeAP if it was connected before
          STAConnectWithHomeAP();
        }
      }
      break;

      //  Wi-Fi MLAN start lead (MLAN AP enable)
      case CONNECTIVITY_WIFI_MLAN_START_LEAD:
      {
        ADK_LOG_DEBUG("Wi-Fi-Control::MLAN start lead command");

        std::string ssid;
        std::string password;

        //  Should allow the command only if Wi-Fi is enabled
        if (!wifi_enabled) {
          ADK_LOG_ERROR(
              "Wi-Fi-Control::Wi-Fi disabled when start lead command");
          SendWiFiMLANStartLeadStatus(false, "", "");
          break;
        }

        //  Set MLAN AP configuration
        if (UpdateWiFiMLANAPConfig()) {
          ADK_LOG_DEBUG("Wi-Fi-Control::Set MLAN AP config successful");
        } else {
          ADK_LOG_ERROR("Wi-Fi-Control::Set MLAN AP config failed");
          SendWiFiMLANStartLeadStatus(false, "", "");
          break;
        }

        //  Set AP+STA mode
        if (qcmap_control->setWlanModeApSTA()) {
          ADK_LOG_DEBUG("Wi-Fi-Control::MLAN AP+STA success");
        } else {
          ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP+STA failed");
          SendWiFiMLANStartLeadStatus(false, "", "");
          break;
        }

        //  Set LAN configuration for the MLAN AP
        if (UpdateAPLANConfiguration()) {
          ADK_LOG_DEBUG("Wi-Fi-Control::AP LAN configuration successful");
        } else {
          ADK_LOG_ERROR("Wi-Fi-Control::AP LAN configuration failed");
          SendWiFiMLANStartLeadStatus(false, "", "");
          break;
        }

        //  Wi-Fi modes changed, activate Wi-Fi to get it effective
        if (!ActivateWiFi()) {
          ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi activate failed");
          SendWiFiMLANStartLeadStatus(false, "", "");
          break;
        }

        //  Set the MLAN AP Tx power
        if (UpdateWiFiMLANAPTxPower()) {
          ADK_LOG_DEBUG("Wi-Fi-Control::Set MLAN AP Tx power successful");
        } else {
          ADK_LOG_EMERG("Wi-Fi-Control::Set MLAN AP Tx power fail!");
        }

        //  TBD: should wait for STA mode re-connection with AP?
        if (!WaitForConnectionToAP()) {
          ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi STA mode connect failed");
          SendWiFiMLANStartLeadStatus(false, "", "");
          break;
        } else {
          ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi STA mode connect success");
        }

        //  Now update the MLAN AP enable state
        if (!SetWiFiMLANAPEnable(true)) {
          // It should have never reached here!
          ADK_LOG_EMERG("Wi-Fi control::MLAN AP enable write failed");
          SendWiFiMLANStartLeadStatus(false, "", "");
          break;
        }

        //  Get the MLAN AP credentials to be returned
        if (GetWiFiMLANAPCredentials(&ssid, &password)) {
          ADK_LOG_DEBUG("Wi-Fi-Control::Get MLAN AP credentials successful");
        } else {
          ADK_LOG_ERROR("Wi-Fi-Control::Set MLAN AP credentials failed!");
          SendWiFiMLANStartLeadStatus(false, "", "");
        }

        //  Set the MLAN lead flag
        SetWiFiMLANLeadState(true);

        //  Return the start lead status
        SendWiFiMLANStartLeadStatus(true, ssid, password);
      }
      break;

      //  Wi-Fi get MLAN AP credentials
      case CONNECTIVITY_WIFI_MLAN_GET_CREDENTIALS:
      {
        ADK_LOG_DEBUG("Wi-Fi-Control::MLAN get credentials command");

        std::string ssid;
        std::string password;

        //  Should allow the command only if Wi-Fi is enabled
        if (!wifi_enabled) {
          ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi get credentials when disabled");
          SendWiFiMLANAPGetCredentialsStatus(false, "", "");
          break;
        }

        //  Get MLAN AP credentials
        if (GetWiFiMLANAPCredentials(&ssid, &password)) {
          ADK_LOG_DEBUG("Wi-Fi-Control::Get MLAN AP credentials successful");
          SendWiFiMLANAPGetCredentialsStatus(true, ssid, password);
        } else {
          ADK_LOG_ERROR("Wi-Fi-Control::Set MLAN AP credentials failed");
          SendWiFiMLANAPGetCredentialsStatus(false, "", "");
        }
      }
      break;

      //  Wi-Fi MLAN start slave
      case CONNECTIVITY_WIFI_MLAN_START_SLAVE:
      {
        std::string ssid;
        std::string passphrase;

        ADK_LOG_DEBUG("Wi-Fi-Control::MLAN start slave command");

        //  Should allow the command only if Wi-Fi is enabled
        if (!wifi_enabled) {
          ADK_LOG_ERROR(
              "Wi-Fi-Control::Wi-Fi disabled when mlan start command");
          SendWiFiMLANStartSlaveStatus(false, ssid);
          break;
        }

        if (received_command.payload_adk_ipc.connectivity_wifi_mlanstartslave().has_ssid()) {
          ssid = received_command.payload_adk_ipc.connectivity_wifi_mlanstartslave().ssid();
        } else {
          ADK_LOG_ERROR(
              "Wi-Fi-Control::Unexpected parameters in ADK-IPC command - no "
              "SSID");
          SendWiFiMLANStartSlaveStatus(false, ssid);
        }

        if (received_command.payload_adk_ipc.connectivity_wifi_mlanstartslave().has_password()) {
          passphrase = received_command.payload_adk_ipc.connectivity_wifi_mlanstartslave().password();
        }

        SetWiFiMLANLeadState(false);
        bool sta_connected = false;
        GetWiFiSTAhomeAPConnected(&sta_connected);

        //  If not connected with home-AP before (unconfigured)
        if (!sta_connected) {
          // Stop Onboard AP by setting only STA mode.

          //  Set STA mode
          if (qcmap_control->setWlanModeSta()) {
            ADK_LOG_DEBUG("Wi-Fi-Control::STA mode success");
          } else {
            ADK_LOG_ERROR("Wi-Fi-Control::STA mode failed");
            SendWiFiMLANStartSlaveStatus(false, ssid);
            break;
          }

          //  Wi-Fi modes changed, activate Wi-Fi to get it effective
          if (!ActivateWiFi()) {
            ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi activate failed");
            SendWiFiMLANStartSlaveStatus(false, ssid);
            break;
          }
        }

        //  Connect with the input AP
        if (STAConnectWithAP(ssid, passphrase, false)) {
          //  Onboarding of surround completed -
          // the surround is connected with MLAN AP
          SetWiFiOnboardState(true);
          SendWiFiMLANStartSlaveStatus(true, ssid);
        } else {
          // Connection failed
          SendWiFiMLANStartSlaveStatus(false, ssid);

          //  Initiate connection with homeAP if it was connected before
          STAConnectWithHomeAP();
        }
      }
      break;

      //  Wi-Fi MLAN stop
      case CONNECTIVITY_WIFI_MLAN_STOP:
      {
        ADK_LOG_DEBUG("Wi-Fi-Control::MLAN stop command");

        //  Should allow the command only if Wi-Fi is enabled
        if (!wifi_enabled) {
          ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi disabled when stop lead command");
          SendWiFiMLANStopStatus(false);
          break;
        }

        bool mlan_lead;
        if (!GetWiFiMLANLeadState(&mlan_lead)) {
          ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi MLAN lead state read failed");
          SendWiFiMLANStopStatus(false);
          break;
        }

        if (mlan_lead) {
          //  MLAN stop lead

          //  Stop MLAN AP by setting only setting the STA mode

          //  Set STA mode
          if (qcmap_control->setWlanModeSta()) {
            ADK_LOG_DEBUG("Wi-Fi-Control::STA mode success");
          } else {
            ADK_LOG_ERROR("Wi-Fi-Control::STA mode failed");
            SendWiFiMLANStopStatus(false);
            break;
          }

          //  Wi-Fi modes changed, activate Wi-Fi to get it effective
          if (!ActivateWiFi()) {
            ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi activate failed");
            SendWiFiMLANStopStatus(false);
            break;
          }

          //  Wait for STA mode re-connection with AP?
          if (!WaitForConnectionToAP()) {
            ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi STA mode connect failed");
            SendWiFiMLANStopStatus(false);
            break;
          } else {
            ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi STA mode connect success");
          }

          //  Now update the MLAN AP enable state
          if (!SetWiFiMLANAPEnable(false)) {
            //  It should have never reached here!
            ADK_LOG_ERROR("Wi-Fi control::MLAN AP enable state write failed");
            SendWiFiMLANStopStatus(false);
            break;
          }
        } else {
          //  MLAN stop slave

          bool sta_connected = false;
          GetWiFiSTAhomeAPConnected(&sta_connected);

          //  If not connected with home-AP before (unconfigured)
          if (!sta_connected) {
            //  Unconfigured - not connected with homeAP before

            //  Disconnect STA connection with MLAN AP by removing the wpa_supplicant entry
            if (!UpdateWPASupplicantConfFile("","")) {
              ADK_LOG_ERROR("Wi-Fi-Control::Update wpa_supplicant conf failed");
              SendWiFiOnboardingStatus(false);
              break;
            }

            // Start the onboarding AP again
            ConnectivityCommand connectivity_command;

            connectivity_command.command = CONNECTIVITY_WIFI_ONBOARD_CMD;
            connectivity_queue->add(connectivity_command);

          } else {
            //  configured - connected with homeAP before,
            //  so try to connect again.
            STAConnectWithHomeAP();
          }
        }

        //  Reset MLAN lead to default value
        SetWiFiMLANLeadState(false);

        //  Return the stop lead status
        SendWiFiMLANStopStatus(true);
      }
      break;

      //  Wi-Fi MLAN Onboarding stop
      case CONNECTIVITY_WIFI_MLAN_ONBOARDING_STOP:
      {
        ADK_LOG_DEBUG("Wi-Fi-Control::MLAN onboarding stop cmd");

        //  Should allow the command only if Wi-Fi is enabled
        if (!wifi_enabled) {
          ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi disabled when stop mlan command");
          SendWiFiMLANStopOnboardingStatus(false);
          break;
        }

        //  Initiate a connection to homeAP if it was connected before
        if (STAConnectWithHomeAP()) {
          SendWiFiMLANStopOnboardingStatus(true);
        } else {
          SendWiFiMLANStopOnboardingStatus(false);
        }
      }
      break;

      // Wi-Fi STA connected event from QCMAP
      case CONNECTIVITY_WIFI_EVENT_STA_CONNECTED:
      {
        ADK_LOG_DEBUG("Wi-Fi-Control::STA connected event");
        std::string ssid;
        GetSTAConnectionSSID(&ssid);
        SendWiFiConnectStatus(true, ssid);
      }
      break;

      // Wi-Fi STA Disconnected event from QCMAP
      case CONNECTIVITY_WIFI_EVENT_STA_DISCONNECTED:
      {
        ADK_LOG_DEBUG("Wi-Fi-Control::STA disconnected event");
        std::string ssid;
        GetSTAConnectionSSID(&ssid);
        SendWiFiConnectStatus(false, ssid);
      }
      break;

      // Ethernet Connected event from QCMAP
      case CONNECTIVITY_ETHERNET_CONNECTED:
      {
        ADK_LOG_DEBUG("Wi-Fi-Control::Ethernet connected event");
        SendEthernetConnected();
      }
      break;

      // Ethernet Disconnected event from QCMAP
      case CONNECTIVITY_ETHERNET_DISCONNECTED:
      {
        ADK_LOG_DEBUG("Wi-Fi-Control::Ethernet disconnected event");
        SendEthernetDisconnected();
      }
      break;

      default: {
        ADK_LOG_ERROR("Wi-Fi-Control::Command not yet supported: %d",
                      received_command.command);
      break;
      }
    }
  }
  ADK_LOG_DEBUG("Wi-Fi-Control::RxThread exiting");
}

//  Get Wi-Fi enabled state
bool WiFiControl::Private::GetWiFiEnableState(bool *state) {
  assert(state != nullptr);

  if (connectivity_wifi_config->Read(
          state, adk::Connectivity::keys::wifi::kWiFiEnable)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi enable get state: %d", *state);
    return true;
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi enable state read failed");
    return false;
  }
}

//  Set Wi-Fi enabled state
bool WiFiControl::Private::SetWiFiEnableState(const bool state) {
  if (connectivity_wifi_config->Write(
          state, adk::Connectivity::keys::wifi::kWiFiEnable)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi enabled state: %d", state);
    return true;
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi enabled state write failed");
    return false;
  }
}

//  Get Wi-Fi onboarded state from connectivity.states db file
bool WiFiControl::Private::GetWiFiOnboardState(bool *state) {
  assert(state != nullptr);

  if (connectivity_states_config->Read(state,
      adk::Connectivity::keys::wifi::kWiFiOnboarded)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get onboarded state: %d", *state);
    return true;
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi onboarded read failed");
    return false;
  }
}

//  Set Wi-Fi onboarded state in connectivity.states db file
bool WiFiControl::Private::SetWiFiOnboardState(const bool state) {
  if (connectivity_states_config->Write(state,
      adk::Connectivity::keys::wifi::kWiFiOnboarded)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi set onboarded state: %d", state);
    return true;
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi onboarded state write failed");
    return false;
  }
}

//  Get Wi-Fi STA homeAP connected state from connectivity.states db file
bool WiFiControl::Private::GetWiFiSTAhomeAPConnected(bool *state) {
  assert(state != nullptr);

  if (connectivity_states_config->Read(state,
      adk::Connectivity::keys::wifi::kWiFiSTAHomeAPConnected)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get homeAP connect state: %d", *state);
    return true;
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get homeAP connected read failed");
    return false;
  }
}

//  Set Wi-Fi STA homeAP connected state in connectivity.states db file
bool WiFiControl::Private::SetWiFiSTAhomeAPConnected(const bool state) {
  if (connectivity_states_config->Write(state,
      adk::Connectivity::keys::wifi::kWiFiSTAHomeAPConnected)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi set homeAP connected state: %d", state);
    return true;
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi home AP connected state write failed");
    return false;
  }
}

//  Set Wi-Fi MLAN AP enable state in connectivity.wifi db file
bool WiFiControl::Private::SetWiFiMLANAPEnable(const bool state) {
  if (connectivity_wifi_config->Write(
          state, adk::Connectivity::keys::wifi::kWiFiMLANAPEnable)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::MLAN AP enable state: %d", state);
    return true;
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::MLAN AP enable write state failed");
    return false;
  }
}

//  Get Wi-Fi MLAN lead state from connectivity.states db file
bool WiFiControl::Private::GetWiFiMLANLeadState(bool *lead) {
  assert(lead != nullptr);
  if (connectivity_states_config->Read(lead,
      adk::Connectivity::keys::wifi::kWiFiMLANLead)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get MLAN lead state: %d", *lead);
    return true;
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get MLAN lead read failed");
    return false;
  }
}

//  Set Wi-Fi MLAN lead state in connectivity.states db file
bool WiFiControl::Private::SetWiFiMLANLeadState(const bool lead) {
  if (connectivity_states_config->Write(lead,
      adk::Connectivity::keys::wifi::kWiFiMLANLead)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi set MLAN lead state: %d", lead);
    return true;
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi set MLAN lead write failed");
    return false;
  }
}

//  Get Wi-Fi STA homeAP auto_connect state from connectivity.states db file
bool WiFiControl::Private::GetWiFiSTAhomeAPAutoConnect(bool *auto_connect) {
  assert(auto_connect != nullptr);

  if (connectivity_wifi_config->Read(
          auto_connect,
          adk::Connectivity::keys::wifi::kWiFiSTAHomeAPAutoConnect)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get homeAP auto connect state: %d",
                  *auto_connect);
    return true;
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get homeAP auto connect read failed");
    return false;
  }
}

//  Get Wi-Fi MLAN AP gateway IP address from connectivity.wifi db file
bool WiFiControl::Private::GetWiFiMLANAPGatewayIPAddr(std::string *ap_gateway_addr) {
  assert(ap_gateway_addr != nullptr);

  if (connectivity_wifi_config->Read(
          ap_gateway_addr,
          adk::Connectivity::keys::wifi::kWiFiMLANAPGatewayAddr)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get MLAN AP gateway address: %s",
                  ap_gateway_addr->c_str());
    return true;
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get MLAN AP gateway address read failed");
    return false;
  }
}

//  Get Wi-Fi MLAN AP netmask from connectivity.wifi db file
bool WiFiControl::Private::GetWiFiMLANAPNetmask(std::string *ap_netmask) {
  assert(ap_netmask != nullptr);

  if (connectivity_wifi_config->Read(
      ap_netmask,
          adk::Connectivity::keys::wifi::kWiFiMLANAPNetmask)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get MLAN AP netmask: %s",
                  ap_netmask->c_str());
    return true;
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get MLAN AP gateway netmask read failed");
    return false;
  }
}

//  Get Wi-Fi MLAN AP DHCP start address from connectivity.wifi db file
bool WiFiControl::Private::GetWiFiMLANDHCPStartAddr(std::string *ap_dhcp_start_addr) {
  assert(ap_dhcp_start_addr != nullptr);

  if (connectivity_wifi_config->Read(
      ap_dhcp_start_addr,
          adk::Connectivity::keys::wifi::kWiFiMLANAPDHCPStartAddress)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get MLAN AP start addr: %s",
                  ap_dhcp_start_addr->c_str());
    return true;
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get MLAN AP DHCP start address read failed");
    return false;
  }
}

//  Get Wi-Fi MLAN AP DHCP end address from connectivity.wifi db file
bool WiFiControl::Private::GetWiFiMLANDHCPEndAddr(std::string *ap_dhcp_end_addr) {
  assert(ap_dhcp_end_addr != nullptr);

  if (connectivity_wifi_config->Read(
      ap_dhcp_end_addr,
          adk::Connectivity::keys::wifi::kWiFiMLANAPDHCPEndAddress)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get MLAN AP start addr: %s",
                  ap_dhcp_end_addr->c_str());
    return true;
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get MLAN AP DHCP end address read failed");
    return false;
  }
}

//  Get Wi-Fi MLAN AP DHCP lease time from connectivity.wifi db file
bool WiFiControl::Private::GetWiFiMLANDHCPLeaseTime(int *ap_dhcp_lease_time) {
  assert(ap_dhcp_lease_time != nullptr);

  if (connectivity_wifi_config->Read(
      ap_dhcp_lease_time,
          adk::Connectivity::keys::wifi::kWiFiMLANAPDHCPLeaseTime)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get MLAN AP lease time: %d",
                  *ap_dhcp_lease_time);
    return true;
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get MLAN AP DHCP lease time read failed");
    return false;
  }
}

bool WiFiControl::Private::UpdateWiFiOnboardAPConfig(const bool sta_enabled) {
  std::string onboard_ap_ssid;
  std::string onboard_ap_ssid_prefix;
  std::string serial_num;
  std::string cmd;

  ADK_LOG_DEBUG("Wi-Fi-Control::UpdateWiFiOnboardAPConfig()");

  if (sta_enabled) {
    ADK_LOG_DEBUG("Wi-Fi-Control::backup sta_mode_hostapd.conf");
    cmd.append("adk_wifi_config_update");
    cmd.append(" ").append("backup_sta_mode_hostapd_conf");
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::backup hostapd.conf");
    cmd.append("adk_wifi_config_update");
    cmd.append(" ").append("backup_hostapd_conf");
  }

  if (!ExecuteSystem(cmd.c_str())) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
    return false;
  }
  cmd.clear();

  //  Set the Onboard soft-AP SSID by reading the config data_base
  //  onboard_ap_ssid_prefix + serial number
  if (connectivity_wifi_config->Read(
          &onboard_ap_ssid_prefix,
          adk::Connectivity::keys::wifi::kWiFiOnboardAPSSIDPrefix) &&
      device_config->Read(&serial_num,
                          adk::Connectivity::keys::wifi::kDeviceSerialNum)) {
    onboard_ap_ssid = onboard_ap_ssid_prefix + "-" + serial_num;
    cmd.append("adk_wifi_config_update");
    if (sta_enabled) {
      cmd.append(" ").append("onboard_ap_sta_ssid");
    } else {
      cmd.append(" ").append("onboard_ap_ssid");
    }
    EscapeForShell(onboard_ap_ssid);
    cmd.append(" ").append(onboard_ap_ssid);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Onboard AP SSID read config failed ");
    return false;
  }


#if UPDATE_WIFI_ADVANCED_PARAMS == 1

  std::string onboard_ap_country_code;
  std::string onboard_ap_hw_mode;
  std::string onboard_ap_channel;
  std::string onboard_ap_ht_capab;
  std::string onboard_ap_ignore_broadcast_ssid;


  //  Set Onboard soft-AP hw_mode
  if (connectivity_wifi_config->Read(
          &onboard_ap_hw_mode,
          adk::Connectivity::keys::wifi::kWiFiOnboardAPHWMode)) {
    cmd.append("adk_wifi_config_update");
    if (sta_enabled) {
      cmd.append(" ").append("onboard_ap_sta_param");
    } else {
      cmd.append(" ").append("onboard_ap_param");
    }
    cmd.append(" ").append("hw_mode");
    cmd.append(" ").append(onboard_ap_hw_mode);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Onboard AP hw_mode config failed");

    return false;
  }

  //  Set Onboard soft-AP channel
  if (connectivity_wifi_config->Read(
          &onboard_ap_channel,
          adk::Connectivity::keys::wifi::kWiFiOnboardAPChannel)) {
    cmd.append("adk_wifi_config_update");
    if (sta_enabled) {
      cmd.append(" ").append("onboard_ap_sta_param");
    } else {
      cmd.append(" ").append("onboard_ap_param");
    }
    cmd.append(" ").append("channel");
    cmd.append(" ").append(onboard_ap_channel);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Onboard AP channel config failed ");
    return false;
  }

  //  Set Onboard soft-AP ht_capab
  if (connectivity_wifi_config->Read(
          &onboard_ap_ht_capab,
          adk::Connectivity::keys::wifi::kWiFiOnboardAPHTCapability)) {
    cmd.append("adk_wifi_config_update");
    if (sta_enabled) {
      cmd.append(" ").append("onboard_ap_sta_param");
    } else {
      cmd.append(" ").append("onboard_ap_param");
    }
    cmd.append(" ").append("ht_capab");
    cmd.append(" ").append(onboard_ap_ht_capab);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();

  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Onboard AP ht_capab config failed ");
    return false;
  }

  //  Set Onboard soft-AP country code
  if (connectivity_wifi_config->Read(
          &onboard_ap_country_code,
          adk::Connectivity::keys::wifi::kWiFiOnboardAPCountryCode)) {
    cmd.append("adk_wifi_config_update");
    if (sta_enabled) {
      cmd.append(" ").append("onboard_ap_sta_param");
    } else {
      cmd.append(" ").append("onboard_ap_param");
    }
    cmd.append(" ").append("country_code");
    cmd.append(" ").append(onboard_ap_country_code);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Onboard AP country code config failed");
    return false;
  }

  //  Set Onboard AP broadcast SSID
  if (connectivity_wifi_config->Read(
          &onboard_ap_ignore_broadcast_ssid,
          adk::Connectivity::keys::wifi::kWiFiOnboardAPIgnoreBroadcastSSID)) {
    cmd.append("adk_wifi_config_update");
    if (sta_enabled) {
      cmd.append(" ").append("onboard_ap_sta_param");
    } else {
      cmd.append(" ").append("onboard_ap_param");
    }
    cmd.append(" ").append("ignore_broadcast_ssid");
    cmd.append(" ").append(onboard_ap_ignore_broadcast_ssid);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::ignore_broadcast_ssid config failed");
    return false;
  }

#endif /* UPDATE_WIFI_ADVANCED_PARAMS */


  if (sta_enabled) {
    ADK_LOG_DEBUG("Wi-Fi-Control::restore sta_mode_hostapd.conf");
    cmd.append("adk_wifi_config_update");
    cmd.append(" ").append("restore_sta_mode_hostapd_conf");
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::restore hostapd.conf");
    cmd.append("adk_wifi_config_update");
    cmd.append(" ").append("restore_hostapd_conf");
  }

  if (!ExecuteSystem(cmd.c_str())) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
    return false;
  }
  cmd.clear();

  return true;
}

//  Get MLAN AP credentials
bool WiFiControl::Private::GetWiFiMLANAPCredentials(std::string *ret_ssid,
                                                    std::string *ret_password) {
  std::string serial_num;
  std::string mlan_ap_ssid_prefix;

  assert(ret_ssid != nullptr);
  assert(ret_password != nullptr);

  //  Currently the MLAN AP SSID and password are read from wifi configuration
  //  database
  //  The SSID contains the serial number of the device
  if (connectivity_wifi_config->Read(
          &mlan_ap_ssid_prefix,
          adk::Connectivity::keys::wifi::kWiFiMLANAPSSIDPrefix) &&
      device_config->Read(&serial_num,
                          adk::Connectivity::keys::wifi::kDeviceSerialNum) &&
      connectivity_wifi_config->Read(
          ret_password, adk::Connectivity::keys::wifi::kWiFiMLANAPPassword)) {
    *ret_ssid = mlan_ap_ssid_prefix + "-" + serial_num;
    return true;
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP SSID config read fail");

    return false;
  }
}

//  Update MLAN AP Config parameters
bool WiFiControl::Private::UpdateWiFiMLANAPConfig() {
  std::string  cmd;
  std::string  mlan_ap_ssid;
  std::string  mlan_ap_password;

  ADK_LOG_DEBUG("Wi-Fi-Control::Backup UpdateWiFiMLANAPConfig()");

  ADK_LOG_DEBUG("Wi-Fi-Control::Backup sta_mode_hostapd.conf");
  cmd.append("adk_wifi_config_update");
  cmd.append(" ").append("backup_sta_mode_hostapd_conf");

  if (!ExecuteSystem(cmd.c_str())) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
    return false;
  }
  cmd.clear();

  //  Set MLAN AP SSID and password
  if (GetWiFiMLANAPCredentials(&mlan_ap_ssid, &mlan_ap_password)) {
    EscapeForShell(mlan_ap_ssid);
    EscapeForShell(mlan_ap_password);
    cmd.append("adk_wifi_config_update");
    cmd.append(" ").append("mlan_ap_ssid_and_password");
    cmd.append(" ").append(mlan_ap_ssid);
    cmd.append(" ").append(mlan_ap_password);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP get credentials failed");
    return false;
  }

#if UPDATE_WIFI_ADVANCED_PARAMS == 1

  std::string  mlan_ap_channel;
  std::string  mlan_ap_beacon_int;
  std::string  mlan_ap_wmm_enable;
  std::string  mlan_ap_dtim_period;
  std::string  mlan_ap_country_code;
  std::string  mlan_ap_hw_mode;
  std::string  mlan_ap_ht_capab;
  std::string  mlan_ap_ieee80211d;
  std::string  mlan_ap_ieee80211h;
  std::string  mlan_ap_ieee80211n;
  std::string  mlan_ap_ieee80211ac;
  std::string  mlan_ap_max_num_sta;

  std::string  mlan_ap_ignore_broadcast_ssid;


  //  Set MLAN AP channel number
  if (connectivity_wifi_config->Read(
          &mlan_ap_channel,
          adk::Connectivity::keys::wifi::kWiFiMLANAPChannel)) {
    cmd.append("adk_wifi_config_update");
    cmd.append(" ").append("mlan_ap_param");
    cmd.append(" ").append("channel");
    cmd.append(" ").append(mlan_ap_channel);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP channel read failed ");
    return false;
  }

  //  Set MLAN beacon interval
  if (connectivity_wifi_config->Read(
          &mlan_ap_beacon_int,
          adk::Connectivity::keys::wifi::kWiFiMLANAPBeaconInterval)) {
    cmd.append("adk_wifi_config_update");
    cmd.append(" ").append("mlan_ap_param");
    cmd.append(" ").append("beacon_int");
    cmd.append(" ").append(mlan_ap_beacon_int);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP beacon config read failed");
    return false;
  }

  //  Set MLAN WMM_enabled flag
  if (connectivity_wifi_config->Read(
          &mlan_ap_wmm_enable,
          adk::Connectivity::keys::wifi::kWiFiMLANAPWMMEnable)) {
    cmd.append("adk_wifi_config_update");
    cmd.append(" ").append("mlan_ap_param");
    cmd.append(" ").append("wmm_enabled");
    cmd.append(" ").append(mlan_ap_wmm_enable);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP WMM config read failed ");
    return false;
  }

  //  Set MLAN DTIM period
  if (connectivity_wifi_config->Read(
          &mlan_ap_dtim_period,
          adk::Connectivity::keys::wifi::kWiFiMLANAPDTIMPeriod)) {
    cmd.append("adk_wifi_config_update");
    cmd.append(" ").append("mlan_ap_param");
    cmd.append(" ").append("dtim_period");
    cmd.append(" ").append(mlan_ap_dtim_period);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP DTIM config read failed");
    return false;
  }

  //  Set MLAN AP hw_mode
  if (connectivity_wifi_config->Read(
          &mlan_ap_hw_mode, adk::Connectivity::keys::wifi::kWiFiMLANAPHWMode)) {
    cmd.append("adk_wifi_config_update");
    cmd.append(" ").append("mlan_ap_param");
    cmd.append(" ").append("hw_mode");
    cmd.append(" ").append(mlan_ap_hw_mode);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP hw_mode config failed ");
    return false;
  }

  //  Set MLAN AP channel
  if (connectivity_wifi_config->Read(
          &mlan_ap_channel,
          adk::Connectivity::keys::wifi::kWiFiMLANAPChannel)) {
    cmd.append("adk_wifi_config_update");
    cmd.append(" ").append("mlan_ap_param");
    cmd.append(" ").append("channel");
    cmd.append(" ").append(mlan_ap_channel);

    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP channel config failed ");
    return false;
  }

  //  Set MLAN AP ht_capab
  if (connectivity_wifi_config->Read(
          &mlan_ap_ht_capab,
          adk::Connectivity::keys::wifi::kWiFiMLANAPHTCapability)) {
    cmd.append("adk_wifi_config_update");
    cmd.append(" ").append("mlan_ap_param");
    cmd.append(" ").append("ht_capab");
    cmd.append(" ").append(mlan_ap_ht_capab);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP ht_capab config failed ");
    return false;
  }

  //  Set MLAN country code
  if (connectivity_wifi_config->Read(
          &mlan_ap_country_code,
          adk::Connectivity::keys::wifi::kWiFiMLANAPCountryCode)) {
    cmd.append("adk_wifi_config_update");
    cmd.append(" ").append("mlan_ap_param");
    cmd.append(" ").append("country_code");
    cmd.append(" ").append(mlan_ap_country_code);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP country config read fail");
    return false;
  }

  //  Set MLAN AP ieee80211d
  if (connectivity_wifi_config->Read(
          &mlan_ap_ieee80211d,
          adk::Connectivity::keys::wifi::kWiFiMLANAP80211dEnable)) {
    cmd.append("adk_wifi_config_update");
    cmd.append(" ").append("mlan_ap_param");
    cmd.append(" ").append("ieee80211d");
    cmd.append(" ").append(mlan_ap_ieee80211d);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP ieee80211d config failed");
    return false;
  }

  //  Set MLAN AP ieee80211h
  if (connectivity_wifi_config->Read(
          &mlan_ap_ieee80211h,
          adk::Connectivity::keys::wifi::kWiFiMLANAP80211hEnable)) {
    cmd.append("adk_wifi_config_update");
    cmd.append(" ").append("mlan_ap_param");
    cmd.append(" ").append("ieee80211h");
    cmd.append(" ").append(mlan_ap_ieee80211h);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP ieee80211h config failed ");
    return false;
  }

  //  Set MLAN AP ieee80211ac
  if (connectivity_wifi_config->Read(
          &mlan_ap_ieee80211ac,
          adk::Connectivity::keys::wifi::kWiFiMLANAP80211acEnable)) {
    cmd.append("adk_wifi_config_update");
    cmd.append(" ").append("mlan_ap_param");
    cmd.append(" ").append("ieee80211ac");
    cmd.append(" ").append(mlan_ap_ieee80211ac);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP ieee80211ac config failed");
    return false;
  }

  //  Set MLAN AP ieee80211n
  if (connectivity_wifi_config->Read(
          &mlan_ap_ieee80211n,
          adk::Connectivity::keys::wifi::kWiFiMLANAP80211nEnable)) {
    cmd.append("adk_wifi_config_update");
    cmd.append(" ").append("mlan_ap_param");
    cmd.append(" ").append("ieee80211n");
    cmd.append(" ").append(mlan_ap_ieee80211n);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP ieee80211n config failed ");
    return false;
  }

  //  Set MLAN AP max_num_sta
  if (connectivity_wifi_config->Read(
          &mlan_ap_max_num_sta,
          adk::Connectivity::keys::wifi::kWiFiMLANAPMaxNumStations)) {
    cmd.append("adk_wifi_config_update");
    cmd.append(" ").append("mlan_ap_param");
    cmd.append(" ").append("max_num_sta");
    cmd.append(" ").append(mlan_ap_max_num_sta);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP max_num_sta config failed ");
    return false;
  }

  //  Set MLAN AP broadcast SSID
  if (connectivity_wifi_config->Read(
          &mlan_ap_ignore_broadcast_ssid,
          adk::Connectivity::keys::wifi::kWiFiMLANAPIgnoreBroadcastSSID)) {
    cmd.append("adk_wifi_config_update");
    cmd.append(" ").append("mlan_ap_param");
    cmd.append(" ").append("ignore_broadcast_ssid");
    cmd.append(" ").append(mlan_ap_ignore_broadcast_ssid);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP ignore_broadcast_ssid config failed");
    return false;
  }

#endif /* UPDATE_WIFI_ADVANCED_PARAMS */

  ADK_LOG_DEBUG("Wi-Fi-Control::restore sta_mode_hostapd.conf");
  cmd.append("adk_wifi_config_update");
  cmd.append(" ").append("restore_sta_mode_hostapd_conf");

  if (!ExecuteSystem(cmd.c_str())) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str());
    return false;
  }
  cmd.clear();

  return true;
}

//  Set Wi-Fi MLAN AP Tx power
bool WiFiControl::Private::UpdateWiFiMLANAPTxPower() {
  std::string cmd;
  std::string mlan_ap_tx_power;

  //  Set MLAN AP Tx power once the Wi-Fi activated
  //  TBD: can this be done before enabling the Wi-Fi?
  if (connectivity_wifi_config->Read(
          &mlan_ap_tx_power,
          adk::Connectivity::keys::wifi::kWiFiMLANAPMaxTxPower)) {
    cmd.append("iwpriv");
    cmd.append(" ").append("wlan1");
    cmd.append(" ").append("setTxPower");
    cmd.append(" ").append(mlan_ap_tx_power);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str());
      return false;
    }
    cmd.clear();
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::MLAN AP tx power failed ");
    return false;
  }
  return true;
}

//  Send Wi-Fi connect status
void WiFiControl::Private::SendWiFiConnectStatus(const bool status,
                                                 const std::string &ssid) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_wifi_connected();

  if (status) {
    std::string wpa_cmd = "wpa_cli status | sed -n 's/^freq=:*//p'";
    std::string cmd_outcome = ExecuteSystemReturn(wpa_cmd.c_str());
    int32 freq = std::stoi(cmd_outcome,nullptr,0);
    connected_msg->set_ssid(ssid);
    connected_msg->set_status("success");
    connected_msg->set_freq(freq);
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Wi-Fi connect status: %d", status);

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_connected()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_connected() message not Initialised");
  }
}

//  Send Wi-Fi connecting status
void WiFiControl::Private::SendWiFiConnectingStatus(const std::string &ssid) {
  AdkMessage send_message;
  auto connecting_msg = send_message.mutable_connectivity_wifi_connecting();

  ADK_LOG_DEBUG("Wi-Fi-Control::SendWiFiConnectingStatus() ssid: %s", ssid.c_str());

  if (!ssid.empty()) {
    connecting_msg->set_ssid(ssid);
  }
  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_connecting()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_connecting() message not Initialised");
  }
}

//  Send Wi-Fi MLAN Start onboarding status
void WiFiControl::Private::SendWiFiMLANStartOnboardingStatus(
    const bool status, const std::string &ssid) {
  AdkMessage send_message;
  auto connected_msg =
      send_message.mutable_connectivity_wifi_mlanonboardingstarted();

  if (status) {
    connected_msg->set_ssid(ssid);
    connected_msg->set_status("success");
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG(
      "Wi-Fi-Control::Sending Wi-Fi MLAN onboarding starting status: %d",
      status);

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_mlanonboardingstarted()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_mlanonboardingstarted() message not Initialised");
  }
}

//  Send Wi-Fi MLAN Stop onboarding status
void WiFiControl::Private::SendWiFiMLANStopOnboardingStatus(const bool status) {
  AdkMessage send_message;
  auto connected_msg =
      send_message.mutable_connectivity_wifi_mlanonboardingstopped();

  if (status) {
    connected_msg->set_status("success");
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG(
      "Wi-Fi-Control::Sending Wi-Fi MLAN onboarding stopped status: %d",
      status);

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_mlanonboardingstopped()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_mlanonboardingstopped() message not Initialised");
  }
}

//  Send Wi-Fi MLAN start lead response
void WiFiControl::Private::SendWiFiMLANStartLeadStatus(
    const bool status, const std::string &mlan_ap_ssid,
    const std::string &mlan_ap_password) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_wifi_mlanleadstarted();

  if (status) {
    connected_msg->set_status("success");
    connected_msg->set_ssid(mlan_ap_ssid);
    connected_msg->set_password(mlan_ap_password);
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Wi-Fi MLAN lead start status:  %d",
                status);

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_mlanleadstarted()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_mlanleadstarted() message not Initialised");
  }
}

//  Send Wi-Fi MLAN stop lead response
void WiFiControl::Private::SendWiFiMLANStopStatus(const bool status) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_wifi_mlanstopped();

  if (status) {
    connected_msg->set_status("success");
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Wi-Fi MLAN stop status:  %d", status);

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_mlanstopped()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_mlanstopped() message not Initialised");
  }
}

//  Send Wi-Fi MLAN get credentials response
void WiFiControl::Private::SendWiFiMLANAPGetCredentialsStatus(
    const bool status, const std::string &mlan_ap_ssid,
    const std::string &mlan_ap_password) {
  AdkMessage send_message;
  auto connected_msg =
      send_message.mutable_connectivity_wifi_mlanapgetcredentialsstatus();

  if (status) {
    connected_msg->set_status("success");
    connected_msg->set_ssid(mlan_ap_ssid);
    connected_msg->set_password(mlan_ap_password);
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Wi-Fi MLAN get credentials status:  %d",
                status);

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_mlanapgetcredentialsstatus()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_mlanapgetcredentialsstatus() message not Initialised");
  }
}

//  Send Wi-Fi MLAN start slave response
void WiFiControl::Private::SendWiFiMLANStartSlaveStatus(
    const bool status, const std::string &ssid) {
  AdkMessage send_message;
  auto connected_msg =
      send_message.mutable_connectivity_wifi_mlanslavestarted();

  if (status) {
    connected_msg->set_status("success");
    connected_msg->set_ssid(ssid);
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Wi-Fi MLAN slave start status: %d",
                status);

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_mlanslavestarted()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_mlanslavestarted() message not Initialised");
  }
}

//  Send Wi-Fi onboarding status
void WiFiControl::Private::SendWiFiOnboardingStatus(const bool status) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_wifi_onboarding();

  if (status) {
    connected_msg->set_status("success");
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Wi-Fi onboarding status: %d", status);

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_onboarding()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_onboarding() message not Initialised");
  }
}

//  Send Wi-Fi onboard status
void WiFiControl::Private::SendWiFiOnboardStatus(const bool status, const std::string &ssid) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_wifi_onboarded();

  if (status) {
    connected_msg->set_status("success");
    connected_msg->set_ssid(ssid);
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Wi-Fi onboard status:  %d", status);

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_onboarded()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_onboarded() message not Initialised");
  }
}

//  Send Wi-Fi enable status
void WiFiControl::Private::SendWiFiEnableStatus(const bool status) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_wifi_enabled();

  if (status) {
    connected_msg->set_status("success");
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Wi-Fi enable status:  %d", status);

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_enabled()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_enabled() message not Initialised");
  }
}

//  Send Wi-Fi disable status  //std::map<std::string, ipc::Service::AdkVariant>
//  map;
void WiFiControl::Private::SendWiFiDisableStatus(const bool status) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_wifi_disabled();

  if (status) {
    connected_msg->set_status("success");
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Wi-Fi disable status:  %d", status);

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_disabled()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_disabled() message not Initialised");
  }
}

//  Send Wi-Fi scan results
void WiFiControl::Private::SendWiFiScanResults(
    const bool status, const std::vector<ScanInfo> &in_scan_list) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_wifi_scanresults();

  if (status) {
    std::vector<ScanInfo>::const_iterator it = in_scan_list.begin();
    std::vector<ScanInfo>::const_iterator end = in_scan_list.end();

    connected_msg->set_status("success");
    for (int index = 1; it != end; ++index, ++it) {
      auto scan_list = connected_msg->add_scan_result_list();
      boost::property_tree::ptree item;
      item.put("ssid", it->ssid);

      std::stringstream bssid;
      for (size_t index = 0; index < 6; index++) {
        if (index > 0) {
          bssid << ":";
        }
        bssid << std::hex << std::uppercase << std::setfill('0') << std::setw(2)
              << (unsigned int)it->bssid[index];
      }
      scan_list->set_ssid(it->ssid);
      scan_list->set_bssid(bssid.str());
      scan_list->set_rssi(it->rssi);
      scan_list->set_caps(it->caps);
      scan_list->set_wpa(it->wpa);
    }

  } else {
    connected_msg->set_status("fail");
  }
  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Wi-Fi scan status  %d", status);

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
     ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_scanresults()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_scanresults() message not Initialised");
  }
}

//  Send Ethernet connected message
void WiFiControl::Private::SendEthernetConnected() {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_ethernet_connected();

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Ethernet connected message");

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_ethernet_connected()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_ethernet_connected() message not Initialised");
  }
}

//  Send Ethernet disconnected message
void WiFiControl::Private::SendEthernetDisconnected() {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_ethernet_disconnected();

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Ethernet disconnected message");

  //  Creation of mutable object initializes the AdkMessage obejct
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_ethernet_disconnected()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::ERROR: FAILED TO SEND MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_ethernet_disconnected() message not Initialised");
  }
}

//  Wait for connecting to AP
bool WiFiControl::Private::WaitForConnectionToAP() {
  int count;
  bool ret = false;

  ADK_LOG_DEBUG("Wi-Fi-Control::WaitForConnectionToAP()");

  // wifi-control is polling for the STA mode to be connected/disconnected, so
  // disable QCMAP connect events during this window
  qcmap_control->enableQCMAPConnectEvents(false);

  std::string ssid;
  GetSTAConnectionSSID(&ssid);

  //  Send connecting ADK-IPC message
  SendWiFiConnectingStatus(ssid);

  //  Wait for sta_connect_timeout_sec for
  //  the STA to connect with the new AP
  for (count = 0; count < sta_connect_timeout_sec; count++) {
    //  Verify if the STA is connected or not
    if (qcmap_control->getStationModeStatus()) {
      ADK_LOG_DEBUG("Wi-Fi-Control::WaitForConnectionToAP():connect success");

      //  Read the SSID again in case it gets updated after a WPS connection
      GetSTAConnectionSSID(&ssid);

      // Send connected success ADK-IPC message
      SendWiFiConnectStatus(true, ssid);

      ret = true;
      break;
    } else {
      ADK_LOG_DEBUG("Wi-Fi-Control::WaitForConnectionToAP():wait: %d", count);
    }
    sleep(1);
  }

  if (!ret) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi connect not success even after: %d sec",
                  sta_connect_timeout_sec);
    // Send connected failed ADK-IPC message
    SendWiFiConnectStatus(false, ssid);
  }

  //  Enable forwarding the QCMAP connect events now
  qcmap_control->enableQCMAPConnectEvents(true);

  return ret;
}

//  Take a backup of the home AP wpa_supplicant conf file
bool WiFiControl::Private::BackupHomeAPWPASupplicantConf() {
  std::string cmd;

  ADK_LOG_DEBUG("Wi-Fi-Control::Backup homeAP wpa_supplicant");
  cmd.append("adk_wifi_config_update");
  cmd.append(" ").append("backup_home_ap_wpa_supplicant_conf");
  if (!ExecuteSystem(cmd.c_str())) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str());
    return false;
  }
}

//  Restore the backup home AP wpa_supplicant_conf file
bool WiFiControl::Private::RestoreHomeAPWPASupplicantConf() {
  std::string cmd;

  ADK_LOG_DEBUG("Wi-Fi-Control::Restore homeAP wpa_supplicant");
  cmd.append("adk_wifi_config_update");
  cmd.append(" ").append("restore_home_ap_wpa_supplicant_conf");
  if (!ExecuteSystem(cmd.c_str())) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str());
    return false;
  }
}

//  Connect with homeAP if it was connected before
bool WiFiControl::Private::STAConnectWithHomeAP() {
  bool home_ap_auto_connect = false;
  bool sta_connected = false;
  std::string ap_ssid;

  ADK_LOG_DEBUG("Wi-Fi-Control::STAConnectWithHomeAP()");

  GetWiFiSTAhomeAPAutoConnect(&home_ap_auto_connect);
  GetWiFiSTAhomeAPConnected(&sta_connected);

  bool all_fine = true;

  //  If the STA mode was connected to homeAP before,
  //  then try to restore connection with the homeAP
  if (sta_connected && home_ap_auto_connect) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Try connection with homeAP connected before");

    if (!RestoreHomeAPWPASupplicantConf()) {
      ADK_LOG_ERROR("Wi-Fi-Control::Restore home-AP wpa_suppplicant failed");
      all_fine = false;
    }
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::Not connected to home-AP before");
    all_fine = false;
  }

  // wifi-control is polling for the STA mode to be connected/disconnected, so
  // disable QCMAP connect events during this window
  qcmap_control->enableQCMAPConnectEvents(false);

  if (all_fine && qcmap_control->activateSupplicantConfig()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::activate supplicant success");
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::activate supplicant failed");
    all_fine = false;
  }

  if (all_fine && WaitForConnectionToAP()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi connect success");
  } else {
    all_fine = false;
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi connect failed");
  }

  //  Enable forwarding the QCMAP connect events now
  qcmap_control->enableQCMAPConnectEvents(true);
  return all_fine;
}

//  STA connect with AP
bool WiFiControl::Private::STAConnectWithAP(const std::string &ssid,
                                            const std::string &password,
                                            bool  connect_with_wps_router) {
  ADK_LOG_DEBUG("Wi-Fi-Control::STA connect AP: %s, password: %s, wps: %d",
                 ssid.c_str(), password.c_str(), connect_with_wps_router);

  bool all_fine = true;

  // Update the wpa_supplicant conf file with the input ssid and password
  if (!UpdateWPASupplicantConfFile(ssid, password)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Update wpa_supplicant conf failed");
    all_fine = false;
  }
  // wifi-control is polling for the STA mode to be connected/disconnected, so
  // disable QCMAP connect events during this window
  qcmap_control->enableQCMAPConnectEvents(false);

  //  Now activate WPA supplicant
  if (all_fine && qcmap_control->activateSupplicantConfig()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi activate supplicant success");
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi activate supplicant failed");
    all_fine = false;
  }

  // Invoke wpa_cli command to connect to a WPS enabled router
  if (all_fine && connect_with_wps_router) {
    std::string cmd;
    cmd.append("wpa_cli");
    cmd.append(" ").append("wps_pbc");

    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str() );
      all_fine = false;
    }
    cmd.clear();
  }

  //  Wait for the STA connection to AP
  if (all_fine && WaitForConnectionToAP()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi connect success");
  } else {
    all_fine = false;
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi connect failed");
  }

  //  Enable forwarding the QCMAP connect events now
  qcmap_control->enableQCMAPConnectEvents(true);
  return all_fine;
}

//  Extract STA connect common parameters from input string
bool WiFiControl::Private::STAConnectGetCommonParams(AdkMessage input_data,
                                                     std::string *ssid,
                                                     std::string *passphrase) {
  if (!input_data.connectivity_wifi_connect().has_ssid()) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi connect invalid para: no SSID");
    return false;
  }

  *ssid = input_data.connectivity_wifi_connect().ssid();

  //  Must have SSID value
  if (ssid->empty()) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi connect invalid SSID");
    return false;
  }

  if (input_data.connectivity_wifi_connect().has_password()) {
    *passphrase = input_data.connectivity_wifi_connect().password();
  }
  return true;
}

//  Get the current SSID in STA connection by reading the wpa_supplicant.conf
//  file
//  Get the current SSID in STA connection by reading wpa_supplicant.conf file
bool WiFiControl::Private::GetSTAConnectionSSID(std::string *ssid_ptr) {
  std::regex   reg_exp("^\\s*ssid=\"(.*)\"");
  std::smatch  reg_exp_match;
  std::string  ssid_read = "";

  assert(ssid_ptr != nullptr);

  ADK_LOG_DEBUG("Wi-Fi Control::GetSTAConnectionSSID()");

  std::ifstream wpa_file(adk::Connectivity::keys::wifi::kWpaSupplicantConfFile);
  std::string input_line;

  if (wpa_file) {
    while(std::getline(wpa_file, input_line)) {
      //  Search for the "ssid="xxx" in the line read
      if (std::regex_match(input_line,
                        reg_exp_match,
                        reg_exp)) {
        ssid_read = reg_exp_match[1];

        if (!ssid_read.empty()) {
          ADK_LOG_DEBUG("Wi-Fi-Control::ssid read: %s", ssid_read.c_str());

          //  Return the SSID read
          *ssid_ptr = ssid_read.c_str();
          wpa_file.close();
          return true;
        }
      }
    }
    wpa_file.close();
    ADK_LOG_ERROR("Wi-Fi-Control::ssid not in wpa_supplicant_conf file!");
    return false;

  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Failed to open file: %s",
                  adk::Connectivity::keys::wifi::kWpaSupplicantConfFile);
    return false;
  }
  return false;
}

//  Activate Wi-Fi after changing modes
bool WiFiControl::Private::ActivateWiFi() {
  ADK_LOG_DEBUG("Wi-Fi-Control::ActivateWiFi() - disable/enable Wi-Fi()");

  //  TO-DO: qcmap_control->activateWlan() is not taking the
  //  mode changes (AP ---> AP+STA ---> STA, etc.),
  //  so disable and enable WLAN for now!

  if (!qcmap_control->enableWlan(false)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi disable during ActivateWiFi failed");
    return false;
  }
  if (!qcmap_control->enableWlan(true)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi enable during ActivateWiFi failed");
    return false;
  }

  return true;
}

//  Update wpa_supplicant.conf file
bool WiFiControl::Private::UpdateWPASupplicantConfFile(const std::string &ssid,
                                                       const std::string &password) {

  ADK_LOG_DEBUG("Wi-Fi-Control::STA connect AP: %s, password: %s",
                   ssid.c_str(), password.c_str());
  std::string cmd;

 std::string escaped_ssid = ssid;
 std::string escaped_password = password;

  if(!escaped_ssid.empty()) {
      // Escape special characters (')
      EscapeForShell(escaped_ssid);
  }
  if(!escaped_password.empty()) {
      // Escape special characters (')
      EscapeForShell(escaped_password);
  }

  cmd.append("adk_wifi_wpa_supplicant_update");
  cmd.append(" ").append("-s");
  cmd.append(" ").append(escaped_ssid);
  if (!password.empty()) {
    cmd.append(" ").append("-p");
    cmd.append(" ").append(escaped_password);
  }

  if (!ExecuteSystem(cmd.c_str())) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str() );
    return false;
  }
  return true;
}

//  Update LAN by reading the MLAN AP configuration
bool WiFiControl::Private::UpdateAPLANConfiguration() {
  qcmap_msgr_lan_config_v01 lan_config;
  in_addr addr;
  std::string input_string;

  memset(&lan_config,0,sizeof(qcmap_msgr_lan_config_v01));

  // Gateway IP address
  memset(&addr,0,sizeof(in_addr));
  if (!GetWiFiMLANAPGatewayIPAddr(&input_string)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Gateway IP address read failed");
    return false;
  }

  if (inet_aton(input_string.c_str(), &addr)) {
    lan_config.gw_ip = ntohl(addr.s_addr);
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Gateway IP address set failed");
    return false;
  }

  //  Netmask
  memset(&addr,0,sizeof(in_addr));
  if (!GetWiFiMLANAPNetmask(&input_string)) {
    ADK_LOG_ERROR("Wi-Fi-Control::netmask read failed");
    return false;
  }

  if (inet_aton(input_string.c_str(), &addr)) {
    lan_config.netmask = ntohl(addr.s_addr);
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::net mask set failed");
    return false;
  }

  // We only support DHCP LAN configuration
  lan_config.enable_dhcp = 1;

  //  DHCP start address
  memset(&addr,0,sizeof(in_addr));
  if (!GetWiFiMLANDHCPStartAddr(&input_string)) {
    ADK_LOG_ERROR("Wi-Fi-Control::DHCP start addr read failed");
    return false;
  }

  if (inet_aton(input_string.c_str(), &addr)) {
    lan_config.dhcp_config.dhcp_start_ip = ntohl(addr.s_addr);
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::DHCP start address read failed");
    return false;
  }

  //  DHCP end address
  memset(&addr,0,sizeof(in_addr));
  if (!GetWiFiMLANDHCPEndAddr(&input_string)) {
    ADK_LOG_ERROR("Wi-Fi-Control::DHCP end addr read failed");
    return false;
  }

  if (inet_aton(input_string.c_str(), &addr)) {
    lan_config.dhcp_config.dhcp_end_ip = ntohl(addr.s_addr);
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::DHCP end address read failed");
    return false;
  }

  int lease_time;
  if (!GetWiFiMLANDHCPLeaseTime(&lease_time)) {
    ADK_LOG_ERROR("Wi-Fi-Control::DHCP lease time read failed");
    return false;
  }

  //  DHCP lease time
  lan_config.dhcp_config.lease_time = lease_time;

  if (!qcmap_control->setLANConfig(lan_config)) {
    ADK_LOG_ERROR("Wi-Fi-Control::setLANConfig() failed");
    return false;
  }

  //  Activate LAN with the new DHCP configuration
  if (!qcmap_control->activateLAN()) {
    ADK_LOG_ERROR("Wi-Fi-Control::activateLAN() failed");
    return false;
  }

  return true;
}

//  Escape the special\escape\non printable characters for system cmd execution
void WiFiControl::Private::EscapeForShell(std::string &user_input) {
#define ADD_QUOTE "'"

  std::string::size_type pos = 0;
  while ((pos = user_input.find("'", pos)) != std::string::npos) {
    user_input.replace(pos, 1, "'\\''");
    pos += 4;
  }
  user_input = ADD_QUOTE + user_input + ADD_QUOTE;
}

}  //  namespace wifi
}  //  namespace connectivity
}  //  namespace adk
