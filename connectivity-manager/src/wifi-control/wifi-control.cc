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

#include "wifi-control.h"
#include "wifi-control-private.h"
#include "config-keys.h"
#include "qcmap-control.h"
#include "utils/utils.h"
#include "wifi-scan.h"

#include <adk/wakelock.h>
#include <adk/config/config.h>
#include <adk/ipc/serviceemitter.h>

#include <data/QCMAP_Client.h>

#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <iostream>
#include <fstream>
#include <regex>
#include <string>
#include <tuple>
#include <random>
#include <vector>
#include <algorithm>
#include <regex>

#include <boost/assign/list_of.hpp>
#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>
#include <boost/algorithm/string.hpp>

#include "adk/log.h"

using adk::config::Config;

using adk::msg::AdkMessage;
using adk::msg::AdkMessageService;

//  Update Wi-Fi advanced parameters
#define UPDATE_WIFI_ADVANCED_PARAMS 1

#define WPS_EVENT_TMP_FILE "/tmp/wpa_wps_status.tmp"

namespace adk {
namespace connectivity {
namespace wifi {

// Wi-Fi interfaces for various modes
// TBD: this might change when we support dual radio

// Radio 1 STA mode is over wlan0 interface
constexpr const char *kRadio1StaInterface  = "wlan0";

// Scan is always over radio 1 wlan0 interface
constexpr const char *kRadio1ScanInterface  = "wlan0";

// Onboard Soft-AP is always over wlan1 interface in radio 1
constexpr const char *kRadio1OnboardAPInterface  = "wlan1";

// MLAN Soft-AP is over wlan1 interface if STA mode is also active in radio 1
constexpr const char *kRadio1MlanAPWithHomeStaInterface  = "wlan1";

// MLAN Soft-AP is over wlan0 interface if STA mode is not active in radio 1
constexpr const char *kRadio1MlanAPWithoutHomeStaInterface = "wlan0";

// MLAN Soft-AP interface on Second Radio (sr)
constexpr const char *kRadio2MlanAPInterface = "wlansr0";

// MLAN STA (slave) interface on Second Radio (sr)
constexpr const char *kRadio2MlanSlaveInterface = "wlansr0";

// Ethernet interface
constexpr const char *kEthernetInterface = "eth0";

// Location of wpa_supplicant conf files for radio 1 and 2
constexpr const char *kRadio1WpaSupplicant = "/etc/misc/wifi/wpa_supplicant.conf";
constexpr const char *kRadio2WpaSupplicant = "/etc/misc/wifi/wpa_supplicant_sr.conf";

// Beacon frame vendor IE identifier
constexpr const char *kVendorIEIdentifier = "dd";

namespace WpsStatus {
  static constexpr const char *kDisabled = "DISABLED";
  static constexpr const char *kActive = "ACTIVE";
  static constexpr const char *kTimedOut = "TIMEOUT";
  static constexpr const char *kOverlap = "OVERLAP";
  static constexpr const char *kUnknown = "UNKNOWN";
};

namespace WpsStaStatus {
  static constexpr const char *kOverlapDetected = "OVERLAP";
  static constexpr const char *kFail = "FAIL";
  static constexpr const char *kSuccess = "SUCCESS";
  static constexpr const char *kTimeOut = "TIMEOUT";
  static constexpr const char *kActive = "ACTIVE";
  static constexpr const char *kCancel = "CANCEL";
  static constexpr const char *kUnknown = "UNKNOWN";
};

//  Wi-Fi Control service
WiFiControl::WiFiControl(
    AdkMessageService *message_service)
    : data_(new Private(message_service)) {
  ADK_LOG_DEBUG("WiFiControl::WiFiControl Started()");
}

WiFiControl::~WiFiControl() {
  if (data_->rx_thread_.joinable()) {
    ADK_LOG_ERROR("Wi-Fi-Control::Destructor called before stopping RX thread");
    Stop();
  }

  // delete all the pending events in the wifi message queue
  while (data_->wifi_queue_.size()){
    auto event =  data_->wifi_queue_.remove();
    delete event;
  }

  ADK_LOG_DEBUG("Wi-Fi-Control::WiFiControl Ended()");
}

bool WiFiControl::Init(const std::shared_ptr<adk::connectivity::nsm::NetworkStateMachine> &state_machine) {

  ADK_LOG_DEBUG("Wi-Fi-Control::Init()");

  // Store the NSM object pointer
  data_->state_machine_ = state_machine;

 // Subscribe to the Wi-Fi ADK IPC messages
  if (data_->message_service_ != nullptr) {
    AdkMessage::AdkMsgCase WifiMessageSubscriptionTable[] =
      {
        AdkMessage::kConnectivityWifiEnable,
        AdkMessage::kConnectivityWifiDisable,

        AdkMessage::kConnectivityWifiOnboard,
        AdkMessage::kConnectivityWifiOnboardAbort,
        AdkMessage::kConnectivityWifiScan,
        AdkMessage::kConnectivityWifiConnect,
        AdkMessage::kConnectivityWifiCompleteonboarding,

        AdkMessage::kConnectivityWifiMlanonboardingstart,
        AdkMessage::kConnectivityWifiMlanstartlead,
        AdkMessage::kConnectivityWifiMlanonboardingstop,
        AdkMessage::kConnectivityWifiMlangetcredentials,
        AdkMessage::kConnectivityWifiMlanstartslave,
        AdkMessage::kConnectivityWifiMlanstop,

        AdkMessage::kConnectivityGetNetworkInfo,

        AdkMessage::kSystemLowLatencyModeEnable,
        AdkMessage::kSystemLowLatencyModeDisable,

        AdkMessage::kConnectivityWifiAddBeaconVendorIe,
        AdkMessage::kConnectivityWifiRemoveBeaconVendorIe,
        AdkMessage::kConnectivityWifiGetStaVendorIes,
      };

    for (auto const& wifi_message_handler : WifiMessageSubscriptionTable) {
      data_->message_service_->Subscribe(wifi_message_handler,
                                    [this, wifi_message_handler](adk::msg::AdkMessage& adk_message) {
                                     data_->wifi_queue_.add(new ConnectivityAdkMessage(adk_message));
                                    });
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::null adk_message_service");
    return false;
  }


  // Create QCMAP control object
  if ((data_->qcmap_control_ =  std::make_unique<QCMAPControl>(this)) == nullptr) {
    ADK_LOG_ERROR("Wi-Fi Control:: QCMAP control object not initialised");
    return false;
  }

  // Initialise database objects
  data_->wifi_config_ = adk::config::Config::Create(CONFIG_PATH_CONNECTIVITY_WIFI);
  if (data_->wifi_config_ == nullptr) {
    ADK_LOG_ERROR("Wi-Fi-Control::Failed to open db file: %s ",
                  CONFIG_PATH_CONNECTIVITY_WIFI);

    return false;
  }

  data_->device_config_ = adk::config::Config::Create(CONFIG_PATH_DEVICE);
  if (data_->device_config_ == nullptr) {
    ADK_LOG_ERROR("Wi-Fi-Control::Failed to open db file: %s",
                  CONFIG_PATH_DEVICE);

    return false;
  }
  data_->states_config_ = adk::config::Config::Create(CONFIG_PATH_CONNECTIVITY_STATES);
  if (data_->states_config_ == nullptr) {
    ADK_LOG_ERROR("Wi-Fi-Control::Failed to open db file: %s",
                  CONFIG_PATH_CONNECTIVITY_STATES);

    return false;
  }

  data_->ethernet_config_ = adk::config::Config::Create(CONFIG_PATH_CONNECTIVITY_ETHERNET);
  if (data_->ethernet_config_ == nullptr) {
    ADK_LOG_ERROR("Wi-Fi-Control::Failed to open db file: %s",
                  CONFIG_PATH_CONNECTIVITY_ETHERNET);

    return false;
  }

  // Create a backup of the /etc/misc/wifi/hostapd.conf and /etc/misc/wifi/sta_mode_hostapd.conf
  // configuration files during the very first boot
  std::string  cmd;

  cmd = "adk_wifi_config_update";
  cmd += " backup_orig_hostapd_conf";
  if (!ExecuteSystem(cmd.c_str())) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
    return false;
  }

  cmd = "adk_wifi_config_update";
  cmd += " backup_orig_sta_mode_hostapd_conf";
  if (!ExecuteSystem(cmd.c_str())) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
    return false;
  }

  // Create MLAN AP password during the very first init (config key value is empty)
  std::string mlan_ap_password;
  if (!data_->wifi_config_->Read(
    &mlan_ap_password, adk::Connectivity::keys::wifi::kWiFiMlanAPPassword) || mlan_ap_password.empty() ) {
    data_->GenerateRandomPassword(mlan_ap_password);
    if (!data_->UpdateMLANPassword(mlan_ap_password)) {
      return false;
    }
  }

  // CM modifies the LAN configuration during mlan_start_lead, but it's required to restore
  // the default values (managed by QCMAP) when the mlan lead is stopped, so that the same device
  // can be converted to a mlan slave when required.
  std::string bridge_gateway_addr;

  // The default bridge gateway addr is empty means that other default keys are also not backed-up
  if (!data_->states_config_->Read(
    &bridge_gateway_addr, adk::Connectivity::keys::wifi::kWiFiBridgeDefaultGatewayAddr) || bridge_gateway_addr.empty() ) {
    if (!data_->BackupDefaultLANConfiguration()) {
      return false;
    }
  }

  // Reset the Ethernet connected state and wait for Ethernet grace period so that
  // the state will be updated with the Ethernet cable plugged-in status during init
  data_->ethernet_connected_ = false;

  // Reset the Wi-Fi STA mode connected flag during init
  data_->sta_connected_ = false;

  //  Start Wi-Fi Control listener thread
  data_->rx_thread_ = std::thread([this]() { data_->ControlRXThread(); });

  if (!data_->qcmap_control_->QCMAPControlStatus()) {
    ADK_LOG_ERROR("Wi-Fi-Control::Failed to setup QCMAP Control");
    return false;
  }

  //  Enable QCMAP/MobileAP client first.
  if (!data_->qcmap_control_->enableMobileap()) {
    ADK_LOG_ERROR("Wi-Fi-Control::** QCMAP ENABLE FAILED - EXITING");
    return false;
  }

  //  Set NAT type to restrict the port numbers configured by QCMAP
  if (!data_->qcmap_control_->setNATTypeToPortRestricted()) {
    ADK_LOG_ERROR("Wi-Fi-Control::** QCMAP Set NAT Type failed - EXITING");
    return false;
  }

  // Update dual radio enabled status
  int radio_count;
#ifdef DUAL_RADIO_SUPPORT
  if (!data_->qcmap_control_->getRadioCount(radio_count)) {
    ADK_LOG_ERROR("Wi-Fi-Control::** QCMAP radio count failed -- EXITING");
    return false;
  }
#else
  radio_count = 1;
#endif
  // Dual radio enabled if there are more than two radios in the platform
  data_->dual_radio_enabled_ = (radio_count >= kWlanRadio2);

  // Set radio 1 as the default WLAN radio on a dual radio platform
  if (data_->dual_radio_enabled_) {
    if (!data_->qcmap_control_->setWLANRadioPref(kWlanRadio1)) {
      ADK_LOG_ERROR("Wi-Fi-Control::** QCMAP set WLAN radio preference failed - EXITING");
      return false;
    }

    // Second radio is only used for AP mode, so backup the hostpad file for the second radio
    cmd = "adk_wifi_config_update";
    cmd += " backup_orig_hostapd_sr_conf";
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }

    // We should be using the second radio for MLAN AP/STA on dual radio plaforms,
    // but in case of some issue with the second radio, it should be possible to change
    // the default radio via the ADK configuration for each mode.
    int wlan_radio_key;

    // Read the configuration for MLAN STA radio
    if (data_->wifi_config_->Read(
            &wlan_radio_key,
            adk::Connectivity::keys::wifi::kWiFiMlanStaRadio)) {
      data_->mlan_sta_radio_ = static_cast<WlanRadio>(wlan_radio_key);
     } else {
       // No key present, so set it to use second radio
       data_->mlan_sta_radio_ = kWlanRadio2;
     }

    // Read the configuration for MLAN AP radio
    if (data_->wifi_config_->Read(
            &wlan_radio_key,
            adk::Connectivity::keys::wifi::kWiFiMlanApRadio)) {
      data_->mlan_ap_radio_ = static_cast<WlanRadio>(wlan_radio_key);
     } else {
       // No key present, so set it to use second radio
       data_->mlan_ap_radio_ = kWlanRadio2;
     }
  } else {
    // MLAN AP/STA radio on single radio platforms
    data_->mlan_ap_radio_ = kWlanRadio1;
    data_->mlan_sta_radio_ = kWlanRadio1;
  }

  // Avoid re-loading of Wi-Fi driver when Wi-Fi is re-enabled by invoking QCMAP SetAlwaysOnWLAN API
  bool always_on_wlan;
  if (!data_->wifi_config_->Read(
    &always_on_wlan, adk::Connectivity::keys::wifi::kWiFiDriverAlwaysON)) {
    ADK_LOG_ERROR("Wi-Fi-Control::kWiFiDriverAlwaysON config key read failed");
  } else if (!always_on_wlan) {
    ADK_LOG_DEBUG("Wi-Fi-Control::WiFi driver always ON feature is disabled");
  } else {
    // Enable always ON feature
    ADK_LOG_DEBUG("Wi-Fi-Control::Enable WiFi driver always ON feature");
    if (data_->dual_radio_enabled_) {
      // Dual radio enabled, so set always ON for the radio 2 first
      if (!data_->qcmap_control_->setWLANRadioPref(kWlanRadio2)) {
        ADK_LOG_ERROR("Wi-Fi-Control::setWLANRadioPref on radio 2 failed");
      } else if (!data_->qcmap_control_->setAlwaysOnWLAN(true)) {
        ADK_LOG_ERROR("Wi-Fi-Control::setAlwaysOnWLAN on radio 2 failed");
      }
    }

#ifdef DUAL_RADIO_SUPPORT
    // Now configure always ON for the radio 1
    if (!data_->qcmap_control_->setWLANRadioPref(kWlanRadio1)) {
      ADK_LOG_ERROR("Wi-Fi-Control::setWLANRadioPref on radio 1 failed");
    } else if (!data_->qcmap_control_->setAlwaysOnWLAN(true)) {
      ADK_LOG_ERROR("Wi-Fi-Control::setAlwaysOnWLAN on radio 1 failed");
    }
#else
    if (!data_->qcmap_control_->setAlwaysOnWLAN(true)) {
      ADK_LOG_ERROR("Wi-Fi-Control::setAlwaysOnWLAN on radio 1 failed");
    }
#endif
  }

  // Wait for few seconds to check if Ethernet cable is plugged-in or not
  int ethernet_check_timeout_sec = 0;

  data_->ethernet_config_->Read(
      &ethernet_check_timeout_sec,
      adk::Connectivity::keys::wifi::kEthernetUpTimeout);

  if (ethernet_check_timeout_sec) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wait %d sec for Ethernet detection", ethernet_check_timeout_sec);

    // Initiliase the network state machine once we have detected whether the Ethernet cable is plugged in or not
    data_->timer_task_ = Timer::create()->createTask([this]() { data_->InitStates(); },
                                                     std::chrono::seconds{ethernet_check_timeout_sec});
  } else {
    // Initalise the states immediately if no timeout is configured
    data_->InitStates();
  }

  return true;
}

// Perform Initialisation of network state machine
void WiFiControl::Private::InitStates() {
  bool wifi_enabled;

  ADK_LOG_DEBUG("Wi-Fi-Control::InitStates()");

  // Read the Wi-Fi enable status from the configuration
  if (!GetEnableState(&wifi_enabled)) {
    ADK_LOG_ERROR("Wi-Fi-Control::InitWiFi():Wi-Fi state read failed");
    return;
  }

  // Try to enable Wi-Fi if it was enabled before
  if (wifi_enabled) {
    ADK_LOG_DEBUG("Wi-Fi-Control::InitStates():Wi-Fi enabled");

    //  Wi-Fi is enabled in configuration, so enable during init
    state_machine_->ProcessEvent(adk::connectivity::nsm::kNSMWiFiEnableEventID);

  } else {
    //  Wi-Fi was disabled before, so keep it disabled during init
    ADK_LOG_DEBUG("Wi-Fi-Control::InitStates():WiFi disabled");
    state_machine_->ProcessEvent(adk::connectivity::nsm::kNSMWiFiDisableEventID);
  }
}

void WiFiControl::Exit() {
  // Send exit command to RX thread
  ConnectivityMessage *event = new ConnectivityMessage(ConnectivityMessage::ConnectivityMessage::WIFI_EXIT);
  data_->wifi_queue_.add(event);

  // Wait for thread to exit
  if (data_->rx_thread_.joinable()) {
    data_->rx_thread_.join();
  }
}

void WiFiControl::Private::ControlRXThread() {
  ADK_LOG_INFO("Wi-Fi-Control::ControlRXThread()");

  bool running = true;

  //  Wait for the Wi-Fi control messages in the connectivityQueue
  while (running) {
    //  Get the input Wi-Fi control commands from the connectivity queue
    system_wake_lock_toggle(false, kWakelockWifi, 0);
    ConnectivityMessage* received_message = wifi_queue_.remove();
    system_wake_lock_toggle(true, kWakelockWifi, 0);

    ADK_LOG_INFO("Wi-Fi-Control::message received: %d", received_message->message_id);

    switch (received_message->message_id) {
      // Wi-Fi exit command
      case ConnectivityMessage::ConnectivityMessage::WIFI_EXIT: {
        ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():Exit command");
        running = false;
        break;
      }

      case ConnectivityMessage::ConnectivityMessageID::ADK_IPC_MESSAGE: {
        // ADK-IPC commands
        adk_message_ = (dynamic_cast<ConnectivityAdkMessage*>(received_message))->adk_message;

        switch (adk_message_.adk_msg_case()) {
          //  Enable Wi-Fi
          case AdkMessage::kConnectivityWifiEnable: {
          //case WifiAdkMessage::WifiAdkMessageID::ADK_WIFI_ENABLE: {
            ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():Wi-Fi enable command");
            state_machine_->ProcessEvent(adk::connectivity::nsm::kNSMWiFiEnableEventID);

            // Send the current network info
            SendNetworkInfo();
            break;
          }

          //  Disable Wi-Fi
          case AdkMessage::kConnectivityWifiDisable: {
            ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():Wi-Fi disable command");
            state_machine_->ProcessEvent(adk::connectivity::nsm::kNSMWiFiDisableEventID);

            // Send the current network info
            SendNetworkInfo();
            break;
          }

          //  Wi-Fi onboard
          case AdkMessage::kConnectivityWifiOnboard: {
            ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():Wi-Fi onboard command");
            state_machine_->ProcessEvent(adk::connectivity::nsm::kNSMWiFiOnboardEventID);

            // Send the current network info
            SendNetworkInfo();
            break;
          }

          //  Wi-Fi onboard
          case AdkMessage::kConnectivityWifiOnboardAbort: {
            ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():Wi-Fi onboard abort command");
            state_machine_->ProcessEvent(adk::connectivity::nsm::kNSMWiFiOnboardAbortEventID);

            break;
          }

          //  Wi-Fi scan
          case AdkMessage::kConnectivityWifiScan: {
            ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():Wi-Fi scan command");
            state_machine_->ProcessEvent(adk::connectivity::nsm::kNSMWiFiScanEventID);
            break;
          }

          //  Wi-Fi STA connect
          case AdkMessage::kConnectivityWifiConnect: {
            ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():Wi-Fi connect command");
            state_machine_->ProcessEvent(adk::connectivity::nsm::kNSMWiFiConnectEventID);
            break;
          }

          //  Wi-Fi complete onboarding
          case AdkMessage::kConnectivityWifiCompleteonboarding: {
            ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():Wi-Fi complete onboarding command");
            state_machine_->ProcessEvent(adk::connectivity::nsm::kNSMWiFiCompleteOnboardingEventID);
            break;
          }

          //  Wi-Fi MLAN Onboarding start
          case AdkMessage::kConnectivityWifiMlanonboardingstart: {
            ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():Wi-Fi onboarding start command");
             state_machine_->ProcessEvent(adk::connectivity::nsm::kNSMWiFiMlanOnboardingStartEventID);

            // Send the current network info
            SendNetworkInfo();
            break;
          }

          //  Wi-Fi MLAN start lead (MLAN AP enable)
          case AdkMessage::kConnectivityWifiMlanstartlead: {
            ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():Wi-Fi MLAN start lead command");
            state_machine_->ProcessEvent(adk::connectivity::nsm::kNSMWiFiMlanStartLeadEventID);

            // Send the current network info
            SendNetworkInfo();
            break;
          }

          //  Wi-Fi get MLAN AP credentials
          case AdkMessage::kConnectivityWifiMlangetcredentials: {
            ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():Wi-Fi MLAN get credentials command");

            std::string ssid;
            std::string password;

            //  Get MLAN AP credentials
            if (GetMlanAPCredentials(&ssid, &password)) {
              ADK_LOG_DEBUG("Wi-Fi-Control::Get MLAN AP credentials successful");
              SendMlanAPGetCredentialsStatus(true, ssid, password);
            } else {
              ADK_LOG_ERROR("Wi-Fi-Control::Set MLAN AP credentials failed");
              SendMlanAPGetCredentialsStatus(false, "", "");
            }
            break;
          }

          //  Wi-Fi MLAN start slave
          case AdkMessage::kConnectivityWifiMlanstartslave: {
            ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():Wi-Fi MLAN start slave command");
            state_machine_->ProcessEvent(adk::connectivity::nsm::kNSMWiFiMlanStartSlaveEventID);
            break;
          }

          //  Wi-Fi MLAN stop
          case AdkMessage::kConnectivityWifiMlanstop: {
            ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():Wi-Fi MLAN stop command");
            state_machine_->ProcessEvent(adk::connectivity::nsm::kNSMWiFiMlanStopEventID);

            // Send the current network info
            SendNetworkInfo();
            break;
          }

          //  Wi-Fi MLAN Onboarding stop
          case AdkMessage::kConnectivityWifiMlanonboardingstop: {
            ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():Wi-Fi MLAN onboarding stop command");
            state_machine_->ProcessEvent(adk::connectivity::nsm::kNSMWiFiMlanOnboardingStopEventID);

            // Send the current network info
            SendNetworkInfo();
            break;
          }

          //  Wi-Fi vendor IE to be added in Beacon frames
          case AdkMessage::kConnectivityWifiAddBeaconVendorIe: {
            ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():Wi-Fi add Beacon vendor IE command");
            auto ap_mode = adk_message_.connectivity_wifi_add_beacon_vendor_ie().ap_mode();

            if (!adk::msg::connectivity::ApMode_IsValid(ap_mode)) {
              ADK_LOG_ERROR("Wi-Fi-Control::ControlRXThread(): invalid WifiAddBeaconVendorIE_ApMode :%d", ap_mode);
              SendAddedBeaconVendorIEMessage(false, "");
              break;
            }

            for (int i=0; i < adk_message_.connectivity_wifi_add_beacon_vendor_ie().payload_size(); i++) {
              std::string payload = adk_message_.connectivity_wifi_add_beacon_vendor_ie().payload(i);

              ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():adding Onboard-AP vendor_ie:%s", payload.c_str());
              // Check if the input payload is a valid hexstring
              if (payload.size() % 2 == 0) {
                if (ap_mode == adk::msg::connectivity::ApMode::ONBOARD_AP ||
                    ap_mode == adk::msg::connectivity::ApMode::ALL_MODES) {
                  onboard_ap_vendor_ie_.insert(payload);
                }
                if (ap_mode == adk::msg::connectivity::ApMode::MLAN_AP ||
                    ap_mode == adk::msg::connectivity::ApMode::ALL_MODES) {
                  mlan_ap_vendor_ie_.insert(payload);
                }
              } else {
                ADK_LOG_ERROR("Wi-Fi-Control::ControlRXThread(): input AP vendor_ie:%s not in hexstring format", payload.c_str());
                SendAddedBeaconVendorIEMessage(false, payload);
              }
            }

            SendAddedBeaconVendorIEMessage(true, "");
            break;
          }

          //  Wi-Fi vendor IE to be removed from AP beacon frames
          case AdkMessage::kConnectivityWifiRemoveBeaconVendorIe: {
            ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():Wi-Fi remove Beacon vendor IE command");

            auto ap_mode = adk_message_.connectivity_wifi_remove_beacon_vendor_ie().ap_mode();

            if (!adk::msg::connectivity::ApMode_IsValid(ap_mode)) {
              ADK_LOG_ERROR("Wi-Fi-Control::ControlRXThread(): invalid WifiRemoveBeaconVendorIE_ApMode :%d", ap_mode);
              SendRemovedBeaconVendorIEMessage(false);
              break;
            }

            for (int i=0; i < adk_message_.connectivity_wifi_remove_beacon_vendor_ie().payload_size(); i++) {
              std::string payload = adk_message_.connectivity_wifi_remove_beacon_vendor_ie().payload(i);

              ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():removing Onboard-AP vendor_ie:%s", payload.c_str());
              if (ap_mode == adk::msg::connectivity::ApMode::ONBOARD_AP ||
                  ap_mode == adk::msg::connectivity::ApMode::ALL_MODES) {
                onboard_ap_vendor_ie_.erase(payload);
              }
              if (ap_mode == adk::msg::connectivity::ApMode::MLAN_AP ||
                  ap_mode == adk::msg::connectivity::ApMode::ALL_MODES) {
                mlan_ap_vendor_ie_.erase(payload);
              }
            }

            SendRemovedBeaconVendorIEMessage(true);
            break;
          }

          //  Get Wi-Fi vendor IE to be added in Beacon frames
          case AdkMessage::kConnectivityWifiGetStaVendorIes: {
            ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():Wi-Fi get Beacon vendor IEs command");
            SendBeaconVendorIEPayload();
            break;
          }

          // Get connectivity network info
          case AdkMessage::kConnectivityGetNetworkInfo: {
            ADK_LOG_DEBUG("Wi-Fi-Control::Get network info command");

            // Send the current network info
            SendNetworkInfo();
            break;
          }

          // Enable low latency mode
          case AdkMessage::kSystemLowLatencyModeEnable: {
            ADK_LOG_DEBUG("Wi-Fi-Control::Enable low latency mode command");

            std::string source;
            if (adk_message_.system_low_latency_mode_enable().has_source()) {
              source = adk_message_.system_low_latency_mode_enable().source();
            } else {
              ADK_LOG_ERROR("Wi-Fi-Control::Enable low latency mode command with no source");
              break;
            }

             // Limit the number of sources
            if (low_latency_sources_.size() > 100) {
              ADK_LOG_ERROR("Wi-Fi-Control::source failed (size overrun) to add to the low_latency_source");
              break;
            }

            // Reject the current command if the input source is empty
            if (source.empty()) {
              ADK_LOG_ERROR("Wi-Fi-Control::Enable low latency mode command rxed with empty source");
              break;
            }

            // Enable low latency mode if it's the very first source that's getting added
            if (low_latency_sources_.empty()) {
              ChangeLowLatencyMode(true);
            }

            // Add the source to the low_latency_sources
            low_latency_sources_.insert(source);
            ADK_LOG_DEBUG("Wi-Fi-Control::%s added to low latency list, size:%zu", source.c_str(), low_latency_sources_.size());
            break;
          }

          // Disable low latency mode
          case AdkMessage::kSystemLowLatencyModeDisable: {
            ADK_LOG_DEBUG("Wi-Fi-Control::Disable low latency mode command");

            std::string source;
            if (adk_message_.system_low_latency_mode_disable().has_source()) {
              source = adk_message_.system_low_latency_mode_disable().source();
            } else {
              ADK_LOG_ERROR("Wi-Fi-Control::Disable low latency mode command with no source");
              break;
            }

            // Ignore the current command if the input source is empty
            if (source.empty()) {
              ADK_LOG_ERROR("Wi-Fi-Control::Disable low latency mode command rxed with empty source");
              break;
            }

            // Remove the "source" from the vector
            low_latency_sources_.erase(source);

            ADK_LOG_DEBUG("Wi-Fi-Control::%s removed from low latency list size:%zu", source.c_str(),low_latency_sources_.size());

            // Disable low latency mode if the source vector is empty
            if (low_latency_sources_.empty()) {
              ChangeLowLatencyMode(false);
            }
            break;
          }

          default: {
            ADK_LOG_ERROR("Wi-Fi-Control::ADK-IPC not yet supported: %d", adk_message_.adk_msg_case());
            break;
          }
        }
        break;
      }

      // Wi-Fi STA connected event from QCMAP
      case  ConnectivityMessage::ConnectivityMessageID::QCMAP_WIFI_STA_CONNECTED: {
        ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():Wi-Fi connected QCMAP indication");

        std::string fileName("/tmp/notify-wifi-connected");
        int notifyFileFd = open(fileName.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_SYNC, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
        if (notifyFileFd > 0) {
          close(notifyFileFd);
          ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():CONNECTIVITY_WIFI_EVENT_STA_CONNECTED successfully created file: %s", fileName.c_str());
        } else {
          ADK_LOG_ERROR("Wi-Fi-Control::ControlRXThread():CONNECTIVITY_WIFI_EVENT_STA_CONNECTED could not create file: %s, error: %s",fileName.c_str(), strerror(errno));
        }

        //  Set webserver WWAN access as enabled when STA is connected
        if (!qcmap_control_->setWebserverWWANAccess(true)) {
          ADK_LOG_ERROR("Wi-Fi-Control::** QCMAP Set webserver WWAN access failed");
        }

        // Send the connected indication to ADK-IPC bus for other ADK managers
        std::string ssid;
        GetStaConnectionSSID(&ssid);
        SendConnectStatus(true, ssid, false);

        sta_connected_ = true;

        // Set TSF file access
        SetTSFModeFileAccess();

        //  Reset timer waiting for connection response
        ResetControlTimer();

        state_machine_->ProcessEvent(adk::connectivity::nsm::kNSMWiFiConnectedEventID);

        // Enable low latency mode if the low latency mode source vector is not empty
        std::string sta_interface;
        if (GetCurrentStaInterface(sta_interface)) {
          StaChangeLowLatencyMode(IsLowLatencyRequested(), sta_interface);
        }

        // Send the current network info
        SendNetworkInfo();
        break;
      }

      // Wi-Fi STA Disconnected event from QCMAP
      case  ConnectivityMessage::ConnectivityMessageID::QCMAP_WIFI_STA_DISCONNECTED: {
        ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():Wi-Fi disconnected QCMAP indication");

        // Send the disconnected indication to ADK-IPC bus for other ADK managers/upper layers (IoTivity/AllPlay)
        std::string ssid;
        GetStaConnectionSSID(&ssid);
        SendConnectStatus(false, ssid, false);

        sta_connected_ = false;

        // NSM is not currently processing Wi-Fi disconnected event
        // state_machine_->ProcessEvent(adk::connectivity::nsm::kNSMWiFiDisconnectedEventID);

        // Send the current network info
        SendNetworkInfo();
        break;
      }

      // Ethernet Connected event from QCMAP
      case ConnectivityMessage::ConnectivityMessageID::QCMAP_ETHERNET_CONNECTED: {
        ADK_LOG_DEBUG("Wi-Fi-Control::Ethernet connected event");
        std::string fileName("/tmp/notify-wifi-connected");
        int notifyFileFd = open(fileName.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_SYNC, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
        if (notifyFileFd > 0) {
          close(notifyFileFd);
          ADK_LOG_DEBUG("Wi-Fi-Control::ControlRXThread():CONNECTIVITY_ETHERNET_CONNECTED successfully created file: %s", fileName.c_str());
        } else {
          ADK_LOG_ERROR("Wi-Fi-Control::ControlRXThread():CONNECTIVITY_ETHERNET_CONNECTED could not create file: %s, error: %s",fileName.c_str(), strerror(errno));
        }
        SendEthernetConnected();

        // Set the Ethernet connected state
        ethernet_connected_= true;

        state_machine_->ProcessEvent(adk::connectivity::nsm::kNSMEthernetConnectedEventID);

        // Send the current network info
        SendNetworkInfo();
        break;
      }

      // Ethernet Disconnected event from QCMAP
      case ConnectivityMessage::ConnectivityMessageID::QCMAP_ETHERNET_DISCONNECTED: {
        ADK_LOG_DEBUG("Wi-Fi-Control::Ethernet disconnected event");
        SendEthernetDisconnected();

        // Reset the Ethernet state state
        ethernet_connected_= false;

        state_machine_->ProcessEvent(adk::connectivity::nsm::kNSMEthernetDisconnectedEventID);

        // Send the current network info
        SendNetworkInfo();
        break;
      }

      default: {
        ADK_LOG_ERROR("Wi-Fi-Control::message not yet supported: %d",
                      received_message->message_id);
        break;
      }
    } // end of switch statement

    delete(received_message);

  } // end of while loop
  ADK_LOG_DEBUG("Wi-Fi-Control::RxThread exiting");
}

// Insert a connectivity message to the wifi-control queue
void WiFiControl::InsertMessage(ConnectivityMessage* message) {
  data_->wifi_queue_.add(message);
}

// Wi-Fi disable
void WiFiControl::Disable() {
  ADK_LOG_DEBUG("Wi-Fi-Control::Disable()");

  bool ret_value_1 = true;
  bool ret_value_2 = true;

  if (data_->dual_radio_enabled_) {
    ret_value_2 = data_->PerformDisable(kWlanRadio2);
    if (!ret_value_2) {
      ADK_LOG_ERROR("Wi-Fi-Control::disabling Wi-Fi radio2 failed");
    }
  }

  ret_value_1 = data_->PerformDisable(kWlanRadio1);
  if (!ret_value_1) {
    ADK_LOG_ERROR("Wi-Fi-Control::disabling Wi-Fi radio1 failed");
  }

  if (!ret_value_1 || !ret_value_2) {
    ADK_LOG_ERROR("Wi-Fi-Control::disabling Wi-Fi failed");
    data_->SendDisableStatus(false);
  } else {
    // Update the state and send the status message
    data_->SendDisableStatus(true);
    data_->SetEnableState(false);
  }
}

// Scan for neighbouring APs
void WiFiControl::Scan() {
  ADK_LOG_DEBUG("Wi-Fi-Control::Scan()");
  const char *scan_interface = kRadio1ScanInterface;
  std::vector<ScanInfo> in_scan_list;

  // Wi-Fi scan is over radio 1
#ifdef DUAL_RADIO_SUPPORT
  if (!data_->qcmap_control_->setWLANRadioPref(kWlanRadio1)) {
    ADK_LOG_ERROR("Wi-Fi-Control:: QCMAP set WLAN radio preference: %d failed", kWlanRadio1);
    data_->SendScanResults(false, in_scan_list);
    return;
  }
#endif

  //  Perform Wi-Fi scan
  if (!performWiFiScan(scan_interface, &in_scan_list)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi scan failed");
    data_->SendScanResults(false, in_scan_list);
    return;
  }

  ADK_LOG_DEBUG("Wi-Fi control::Wi-Fi scan successful");
  printWiFiScanlist(in_scan_list);

  data_->SendScanResults(true, in_scan_list);
}

// Enable Wi-Fi in onboarding mode
void WiFiControl::EnableInOnboardMode() {
  ADK_LOG_DEBUG("Wi-Fi-Control::%s ", __func__);

  // Extract the Onboard AP ssid prefix (if present) from the input ADK IPC message
  if (data_->adk_message_.connectivity_wifi_onboard().has_ssid_prefix()) {
    std::string ssid = data_->adk_message_.connectivity_wifi_onboard().ssid_prefix();

    // Update the onboard AP SSID prefix in ADK config file
    data_->SetOnboardAPSSIDPrefix(ssid);
  }

  // Check if onboard-AP should be enabled in WPS mode
  bool enable_wps = false;
  if (data_->adk_message_.connectivity_wifi_onboard().has_enable_wps()) {
    enable_wps = data_->adk_message_.connectivity_wifi_onboard().enable_wps();
  }

  // Disable low latency mode when during Onboarding as it's required to allow scan during onboarding
  data_->ChangeLowLatencyMode(false);

  // It's expected that the application will first stop MLAN before starting onboarding again

  // Disable radio 2 if it's currently used for MLAN
  // Strictly speaking it's only required to stop simultaneous  STA (Onboarding over radio 1)+ STA (MLAN slave over radio 2)
  if ((IsMlanLeadEnabled()  && (data_->mlan_ap_radio_  == kWlanRadio2)) ||
      (IsMlanSlaveEnabled() && (data_->mlan_sta_radio_ == kWlanRadio2))) {
    data_->PerformDisable(kWlanRadio2);
  }

  // Wi-Fi onboarding is always over radio 1
  if (!data_->PerformOnboarding(kWlanRadio1, enable_wps)){
    // Send failure response, WPS mode is not set if Onboard AP wasn't enabled successfully
    data_->SendOnboardingStatus(false);
    return;
  }

  // Start WPS mode
  // It's expected that the peer device shall connect with the Onboard Soft-AP
  // before the WPS gets disabled after 2mins (default timeout value)
  if (enable_wps) {
    std::string wps_timeout, wps_status;

    if (data_->adk_message_.connectivity_wifi_onboard().has_wps_timeout_sec()) {
      wps_timeout = std::to_string(
          data_->adk_message_.connectivity_wifi_onboard().wps_timeout_sec());
    } else {
      // Set 2mins as the default timeout
      wps_timeout = "120";
    }
    data_->wps_timeout_ = stoi(wps_timeout);
    if (data_->wps_timeout_ > 120) {
      data_->wps_timeout_ = 120;
    }

    std::string cmd = "hostapd_cli wps_pbc";

    if (!ExecuteWiFiDriverCmd(cmd)) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str());
      data_->SendOnboardingStatus(true, data_->GetWpsStatus());
      return;
    }

    wps_status = data_->GetWpsStatus();
    // cmd_return.erase(std::remove(cmd_return.begin(),cmd_return.end(),'\n'),
    // cmd_return.end());
    ADK_LOG_DEBUG("Wi-Fi-Control::hostapd wps status:%s", wps_status.c_str());

    if (wps_status != WpsStatus::kActive) {
      ADK_LOG_ERROR("Wi-Fi-Control::EnableInOnboardMode() WPS failed wps_status = %s", wps_status.c_str());
      data_->SendOnboardingStatus(true, wps_status);
      return;
    }

    data_->timer_task_ = Timer::create()->createTask([this]() { data_->WpsOnboardStatusUpdate(); },
        std::chrono::seconds{1}, std::chrono::seconds{1});
  }
  //  Send success response - Onboard AP should be enable in WPS mode if "enable_wps" is true
  data_->SendOnboardingStatus(true, data_->GetWpsStatus());

  // Reset Onboard status
  if (data_->adk_message_.connectivity_wifi_onboard().has_reset_onboard()) {
    if (data_->adk_message_.connectivity_wifi_onboard().reset_onboard()) {
      //  Reset onboarding command received - update the "onboarded" state
      data_->SetOnboardState(false);
    }
  }
}

// WPS Onboard Status update
void WiFiControl::Private::WpsOnboardStatusUpdate() {
  std::string cmd, cmd_return, wps_status;
  wps_status = GetWpsStatus();

  if (this->wps_timeout_ > 0) {
    if (wps_status == WpsStatus::kActive) {
      this->wps_timeout_--;
    } else {
      ResetControlTimer();
      SendOnboardingStatus(true, wps_status);
    }
  } else {
    ResetControlTimer();
    if (wps_status == WpsStatus::kActive) {
      cmd = "hostapd_cli wps_cancel";
      if (!ExecuteWiFiDriverCmd(cmd, cmd_return)) {
        ADK_LOG_ERROR("Wi-Fi-Control::%s executing command: %s  failed", __func__, cmd.c_str());
      }
    }
    SendOnboardingStatus(true, GetWpsStatus());
  }
}

// Get WPS status
std::string WiFiControl::Private::GetWpsStatus() {
  std::string cmd, cmd_return, wps_status;

  cmd = "hostapd_cli wps_get_status";
  if (!ExecuteWiFiDriverCmd(cmd, cmd_return)) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str());
    SendOnboardingStatus(false);
    return WpsStatus::kUnknown;
  }

  std::regex re{"(?:^|\n)PBC Status: (.*)(?:$|\n)"};
  std::smatch re_match;
  if (std::regex_search(cmd_return, re_match, re)) {
    std::string temp_status;
    temp_status = re_match[1];

    if (temp_status == "Disabled") {
      wps_status = WpsStatus::kDisabled;
    } else if (temp_status == "Active") {
      wps_status = WpsStatus::kActive;
    } else if (temp_status == "Timed-out") {
      wps_status = WpsStatus::kTimedOut;
    } else if (temp_status == "Overlap") {
      wps_status = WpsStatus::kOverlap;
    } else {
      wps_status = WpsStatus::kUnknown;
    }
  }

  return wps_status;
}

// Wi-Fi connect
void WiFiControl::Connect() {
  std::string ssid="";
  std::string passphrase="";
  std::string key_mgmt;
  bool wps = false;

  ADK_LOG_DEBUG("Wi-Fi-Control::Connect()");

  //  New connect request, reset the Wi-Fi timer
  data_->ResetControlTimer();

  //  Check if wps flag key exists
  if (data_->adk_message_.connectivity_wifi_connect().has_wps()) {
    wps = data_->adk_message_.connectivity_wifi_connect().wps();
  }

  // Check if there's input SSID or password
  if (data_->StaConnectGetCommonParams(data_->adk_message_, &ssid, &passphrase, &key_mgmt)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Using SSID and password in ADK-IPC Wi-Fi connect command");
  } else if (wps) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Using WPS connect");
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::No SSID/password or WPS in ADK-IPC Wi-Fi connect command");
    data_->SendConnectStatus(false, ssid, false);
    return;
  }

  // Wi-Fi connect is always over radio 1 for the home-AP connection
  WlanRadio wlan_radio = kWlanRadio1;

  if (!data_->StaConnect(ssid, passphrase, wps, wlan_radio, key_mgmt)) {
    //  New connection failed, initiate a connection to homeAP
    //  if it was connected before
    ADK_LOG_ERROR("Wi-Fi-Control::STA connect attempt failed");
    data_->StartStaReconnectToHomeAP(wlan_radio);
  }
}

//  Wi-Fi start timer waiting for onboarding completion
void WiFiControl::StartWaitingForOnboardCompleteMessage() {
  ADK_LOG_ERROR("Wi-Fi-Control::StartWaitingForOnboardCompleteMessage()");
  data_->PerformWaitingForOnboardCompleteMessage();
}

//  Wi-Fi re-connect with home-AP
void WiFiControl::StaReconnectToHomeAP() {
  ADK_LOG_DEBUG("Wi-Fi-Control::StaReconnectToHomeAP()");

  // Connection to home-AP is always over radio 1

  // On dual radio platforms, radio 1 needs to be re-enabled
  // in STA mode for the home-AP connection as there's a possibility that
  // the radio 1 was disabled before (e.g. while starting MLAN slave over radio 2)
  if (data_->dual_radio_enabled_) {
    data_->PerformSetHomeStaMode(kWlanRadio1);
  } else {
    data_->StartStaReconnectToHomeAP(kWlanRadio1);
  }
}

//  Enable Wi-Fi in MLAN AP mode
void WiFiControl::EnableInMlanApMode() {
  ADK_LOG_DEBUG("Wi-Fi-Control::EnableInMlanApMode()");

  // Disable Wi-Fi in radio 1 when Wi-Fi (in MLAN AP mode) needs to be enabled only over radio 2
  if (data_->mlan_ap_radio_ == kWlanRadio2) {
    data_->PerformDisable(kWlanRadio1);
  }

  if (!data_->PerformSetMlanApMode(data_->mlan_ap_radio_)) {
    ADK_LOG_ERROR("Wi-Fi-Control::EnableInMlanApMode() failed");

    // Send failed indications in ADK-IPC bus
    data_->SendMlanStartLeadStatus(false, "" , "");
  }
}

//  Connect STA (home-AP connection) when enabled along with MLAN AP mode
void WiFiControl::ConnectHomeStaMlanApMode() {
  ADK_LOG_DEBUG("Wi-Fi-Control::ConnectHomeStaMlanApMode()");

  // STA mode (for home-AP connection) is always over radio 1.
  // If MLAN AP is over radio 2, then we can do this without disturbing radio 2.
  // It's required to reconfigure radio 1 in both STA + AP modes otherwise.
  if (data_->mlan_ap_radio_ == kWlanRadio2) {
    data_->PerformSetHomeStaMode(kWlanRadio1);
  } else if (!data_->PerformSetHomeStaMlanApMode(kWlanRadio1)) {
    ADK_LOG_ERROR("Wi-Fi-Control::PerformSetHomeStaMlanApMode() failed");

     // Send failed indications in ADK-IPC bus
    data_->SendMlanStartLeadStatus(false, "" , "");
  }
}

//  Disconnect STA (home-AP connection) when enabled along with MLAN AP mode
void WiFiControl::DisconnectHomeStaMlanApMode() {
  ADK_LOG_DEBUG("Wi-Fi-Control::DisconnectHomeStaMlanApMode()");

  // We can disable radio 1 (used for STA mode) if MLAN AP is over radio 2.
  // Else, radio 1 needs to be reconfigured only in MLAN AP mode,
  // removing the STA mode (home-AP connection).
  if (data_->mlan_ap_radio_ == kWlanRadio2) {
    data_->PerformDisable(kWlanRadio1);
  } else if (!data_->PerformSetMlanApMode(kWlanRadio1)) {
    ADK_LOG_ERROR("Wi-Fi-Control::PerformSetMlanApMode() failed");

    // Send failed indications in ADK-IPC bus
    data_->SendMlanStartLeadStatus(false, "" , "");
  }
}

//  Enable Wi-Fi in STA (home-AP)+MLAN AP mode
void WiFiControl::EnableInHomeStaMlanApMode() {
  ADK_LOG_DEBUG("Wi-Fi-Control::EnableInHomeStaMlanApMode()");

  bool ret_val = true;

  if (data_->mlan_ap_radio_ == kWlanRadio2) {
    // STA mode for home-AP connection is always over radio 1,
    // so set HomeSTA over radio 1 and MLAN AP over radio 2 one by one
    ret_val =  data_->PerformSetMlanApMode(kWlanRadio2) && data_->PerformSetHomeStaMode(kWlanRadio1);
  } else {
    // Both Home-STA + MLAN AP are over radio 1
    ret_val = data_->PerformSetHomeStaMlanApMode(kWlanRadio1);
  }

  if (!ret_val) {
    ADK_LOG_ERROR("Wi-Fi-Control::EnableInHomeStaMlanApMode() failed");

    // Send failed indications in ADK-IPC bus
    data_->SendMlanStartLeadStatus(false, "", "");
  }
}

void WiFiControl::EnableMlanApModeOnHomeStaOnboardingCompletion() {
  ADK_LOG_DEBUG("Wi-Fi-Control::EnableMlanApModeOnHomeStaOnboardingCompletion()");

  std::string ssid, password;
  bool ret_val = true;

  if (data_->mlan_ap_radio_ == kWlanRadio2) {
    // Dual radio platform
    // Enable MLAN AP over radio 2
    ret_val =  data_->PerformSetMlanApMode(kWlanRadio2);
    // We don't have to set HomeSTA over radio 1 as it's already done during Wi-Fi onboarding
  } else {
    // Single radio platform
    // Both Home-STA + MLAN AP are over radio 1
    ret_val = data_->PerformSetHomeStaMlanApMode(kWlanRadio1);
  }

  if (ret_val && data_->GetMlanAPCredentials(&ssid, &password) ) {
    data_->SendMlanStartLeadStatus(true, ssid, password);
  } else {
    data_->SendMlanStartLeadStatus(false, "", "");
  }
}

//  Enable Wi-Fi STA mode (for connection to home-AP)
void WiFiControl::EnableInHomeStaMode() {
  ADK_LOG_DEBUG("Wi-Fi-Control::EnableInHomeStaMode()");

  // Home-AP connection is always over radio 1
  if (!data_->PerformSetHomeStaMode(kWlanRadio1)) {
    ADK_LOG_ERROR("Wi-Fi-Control::PerformSetHomeStaMode() failed");
  }
}

//  Stop Wi-Fi activities
void WiFiControl::Stop() {
  ADK_LOG_DEBUG("Wi-Fi-Control::Stop()");

  // We don't have a Wi-Fi driver interface for just stopping Wi-Fi activities with
  // the Wi-Fi still kept enabled, so disable the Wi-Fi for now

  bool ret_value_1 = true;
  bool ret_value_2 = true;

  if (data_->dual_radio_enabled_) {
    ret_value_2 = data_->PerformDisable(kWlanRadio2);

    if (!ret_value_2) {
      ADK_LOG_ERROR("Wi-Fi-Control::stopping/disabling Wi-Fi radio2 failed");
    }
  }

  ret_value_1 = data_->PerformDisable(kWlanRadio1);

  if (!ret_value_1) {
    ADK_LOG_ERROR("Wi-Fi-Control::stopping/disabling Wi-Fi radio1 failed");
  }

  if (!ret_value_1 || !ret_value_2) {
    ADK_LOG_ERROR("Wi-Fi-Control::stopping/disabling Wi-Fi failed");
    data_->SendDisableStatus(false);
  }
}

// Set the enable bit in configuration
void WiFiControl::SetEnableInConfig() {
  ADK_LOG_DEBUG("Wi-Fi-Control::SetEnableInConfig()");

  if (!data_->SetEnableState(true)) {
    ADK_LOG_ERROR("Wi-Fi-Control::setting Wi-Fi enable config failed");
    return;
  }

  data_->SendEnableStatus(true);
}

//  Enable Wi-Fi in MLAN Slave mode for connecting to MLAN AP
void WiFiControl::EnableInMlanStaMode() {
  ADK_LOG_DEBUG("Wi-Fi-Control::EnableInMlanStaMode()");

  if (data_->mlan_sta_radio_ == kWlanRadio2) {
    // Disable radio 1 as we don't support STA + STA for now if MLAN STA is over radio 2
    data_->PerformDisable(kWlanRadio1);
  }

  if (!data_->PerformSetMlanSlaveMode(data_->mlan_sta_radio_)) {
    ADK_LOG_ERROR("Wi-Fi-Control::starting re-connect to MLAN AP failed");
    data_->SendMlanStartSlaveStatus(false, "");
  }
}

//  Enable Wi-Fi in STA mode
void WiFiControl::EnableInStaMode() {
  ADK_LOG_DEBUG("Wi-Fi-Control::EnableInStaMode()");

  // STA mode is always over radio 1 (other than MLAN slave mode)
  if (data_->PerformEnableStaMode(kWlanRadio1)) {
    ADK_LOG_ERROR("Wi-Fi-Control::enabling STA mode failed");
  }
}

//  Wi-Fi MLAN Onboarding start
void WiFiControl::StartMlanOnboarding() {
  ADK_LOG_DEBUG("Wi-Fi-Control::StartMlanOnboarding()");

  std::string ssid;
  std::string passphrase;
  bool wps = false;

  ADK_LOG_DEBUG("Wi-Fi-Control::StartMlanOnboarding()");

  // Check if the MLAN onboarding connection using WPS
  if (data_->adk_message_.connectivity_wifi_mlanonboardingstart().has_wps()) {
    wps = data_->adk_message_.connectivity_wifi_mlanonboardingstart().wps();
  }

  // Check for input SSID/password if the connection is not over WPS
  if (!wps) {
    //  Get the SSID and password from the input ADK-IPC message
    if (data_->adk_message_.connectivity_wifi_mlanonboardingstart().has_ssid()) {
      ssid = data_->adk_message_.connectivity_wifi_mlanonboardingstart().ssid();
    } else {
      ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi connect invalid para: no SSID");
      data_->SendMlanStartOnboardingStatus(false, ssid);
      return;
    }

    if (data_->adk_message_.connectivity_wifi_mlanonboardingstart().has_password()) {
      passphrase = data_->adk_message_.connectivity_wifi_mlanonboardingstart().password();
    }
  }

  //  MLAN Onboarding is always over radio 1
  if (data_->StaConnect(ssid, passphrase, wps, kWlanRadio1, "")) {
    data_->SendMlanStartOnboardingStatus(true, ssid);
  } else {
    data_->SendMlanStartOnboardingStatus(false, ssid);
  }
}

// Send Wi-Fi MLAN Onboarding status
void WiFiControl::SendMlanOnboardingStatus() {
  ADK_LOG_DEBUG("Wi-Fi-Control::SendMlanOnboardingStatus()");

  std::string ssid;
  data_->GetStaConnectionSSID(&ssid);

  data_->SendMlanStartOnboardingStatus(true, ssid);
}

// Send the current Wi-Fi Enabled status
void WiFiControl::SendEnabledStatus(bool enabled) {
  data_->SendEnableStatus(enabled);
}

// Send the current Wi-Fi Disabled status
void WiFiControl::SendDisabledStatus(bool disabled) {
  data_->SendDisableStatus(disabled);
}


//  Wi-Fi Stop MLAN Onboarding
void WiFiControl::StopMlanOnboarding() {
  ADK_LOG_DEBUG("Wi-Fi-Control::StopMlanOnboarding()");

  // Send stop onboarding response
  data_->SendMlanStopOnboardingStatus(true);
}

// Wi-Fi MLAN start slave
void WiFiControl::StartMlanSlave() {
  ADK_LOG_DEBUG("Wi-Fi-Control::StartMlanSlave()");

  std::string ssid;
  std::string passphrase;

  // Restore default LAN configuration before starting MLAN slave
  data_->RestoreDefaultLANConfiguration();

  // Extract the MLAN ssid and password from the input ADK IPC message
  if (data_->adk_message_.connectivity_wifi_mlanstartslave().has_ssid()) {
    ssid = data_->adk_message_.connectivity_wifi_mlanstartslave().ssid();
  } else {
    // We cannot proceed with the MLAN connection if there's no input SSID!
    data_->SendMlanStartSlaveStatus(false, ssid);
    return;
  }

  if (data_->adk_message_.connectivity_wifi_mlanstartslave().has_password()) {
    passphrase = data_->adk_message_.connectivity_wifi_mlanstartslave().password();
  }

  //  Update the MLAN state
  data_->SetMlanState(MLAN_SLAVE);

  if (data_->mlan_sta_radio_ == kWlanRadio2) {
    // Disable Home-STA connection over radio 1 as we don't support STA + STA for now
    data_->PerformDisable(kWlanRadio1);
  }

  // Update the WPA supplicant conf file with the MLAN AP SSID/password
  data_->UpdateWPASupplicantConfFile(ssid, passphrase, data_->mlan_sta_radio_, "");

  // Take a back-up of the wpa_supplicant conf file for the MLAN connection
  data_->BackupMlanWPASupplicantConf(data_->mlan_sta_radio_);

  if (!data_->PerformSetMlanSlaveMode(data_->mlan_sta_radio_)) {
    ADK_LOG_ERROR("Wi-Fi-Control::starting connect to MLAN AP failed over radio: %d", data_->mlan_sta_radio_);
    data_->SendMlanStartSlaveStatus(false, ssid);
  }
}

//  Send MLAN lead status
void WiFiControl::SendMlanLeadStaus() {
  ADK_LOG_DEBUG("Wi-Fi-Control::SendMlanLeadStaus()");

  if (IsMlanLeadEnabled() ) {
    std::string ssid, password;
    data_->GetMlanAPCredentials(&ssid, &password);
    data_->SendMlanStartLeadStatus(true, ssid, password);
  } else {
    data_->SendMlanStartLeadStatus(false, "", "");
  }
}

//  Start MLAN lead in STA (home-STA) mode
void WiFiControl::StartHomeStaMlanLead() {
  ADK_LOG_DEBUG("Wi-Fi-Control::StartHomeStaMlanLead()");

  std::string ssid, password;
  bool ret_value = true;

  WlanRadio wlan_radio = data_->mlan_ap_radio_;

  // Dynamic configuration of MLAN AP parameters that can be updated by the upper applications
  data_->UpdateMlanAPDynamicParams();

  if (wlan_radio == kWlanRadio2) {
    // radio 1 (STA mode) is not re-enabled when MLAN AP is over radio 2
    ret_value = data_->PerformSetMlanApMode(wlan_radio);

  } else {
    // MLAN AP is on radio 1, re-enable radio1 in STA + AP mode
    ret_value = data_->PerformSetHomeStaMlanApMode(wlan_radio);
  }

  if (ret_value && data_->GetMlanAPCredentials(&ssid, &password) ) {
    data_->SendMlanStartLeadStatus(true, ssid, password);

    // Set the MLAN lead state
    data_->SetMlanState(MLAN_LEAD);
  } else {
    data_->SendMlanStartLeadStatus(false, "", "");
  }
}

//  Wi-Fi MLAN lead start with Wi-Fi radio reconfiguration
void WiFiControl::StartMlanLeadWithRadioReconfig() {
  ADK_LOG_DEBUG("Wi-Fi-Control::StartMlanLeadWithRadioReconfig()");

  std::string ssid, password;
  bool ret_value = true;

  WlanRadio wlan_radio = data_->mlan_ap_radio_;

  // Dynamic configuration of MLAN AP parameters that can be updated by the upper applications
  data_->UpdateMlanAPDynamicParams();

  if (wlan_radio == kWlanRadio2) {
    // Start MLAN AP over radio 2
    ret_value = data_->PerformSetMlanApMode(wlan_radio);

    // Re-connect with home-AP over radio 1 if the device is onboarded and if ethernet is not up
    if (IsOnboarded() && !IsEthernetUp()) {
       data_->PerformSetHomeStaMode(kWlanRadio1);
    } else {
      // Disable radio 1 if not onboarded (as it's not used otherwise) or if etherent is up
      data_->PerformDisable(kWlanRadio1);
    }
  } else {
    // MLAN AP is on radio 1
    if (IsOnboarded() && !IsEthernetUp()) {
      // Re-enable radio1 in STA + MLAN AP mode if the device is already onboarded
      ret_value = data_->PerformSetHomeStaMlanApMode(wlan_radio);
    } else {
      // Start only MLAN AP over radio 1 if not yet onboarded or if etherent is up
      ret_value = data_->PerformSetMlanApMode(wlan_radio);
    }
  }

  if (ret_value && data_->GetMlanAPCredentials(&ssid, &password) ) {
    data_->SendMlanStartLeadStatus(true, ssid, password);

    // Set the MLAN lead state
    data_->SetMlanState(MLAN_LEAD);
  } else {
    data_->SendMlanStartLeadStatus(false, "", "");
  }
}

//  Wi-Fi MLAN lead start
void WiFiControl::StartMlanLead() {
  ADK_LOG_DEBUG("Wi-Fi-Control::StartMlanLead()");

  std::string ssid, password;

  // Dynamic configuration of MLAN AP parameters that can be updated by the upper applications
  data_->UpdateMlanAPDynamicParams();

  // Enable MLAN AP (lead)
  bool ret_val = data_->PerformSetMlanApMode(data_->mlan_ap_radio_);

  if (ret_val && data_->GetMlanAPCredentials(&ssid, &password) ) {
    data_->SendMlanStartLeadStatus(true, ssid, password);

    // Set the MLAN lead state
    data_->SetMlanState(MLAN_LEAD);
  } else {
    data_->SendMlanStartLeadStatus(false, "", "");
  }
}

//  Action Wi-Fi MLAN  stop
void WiFiControl::StopMlan() {
  ADK_LOG_DEBUG("Wi-Fi-Control::StopMlan()");

  bool ret_value = true;

  // Disable Wi-Fi in second radio when MLAN AP/STA is stopped as the second radio
  // is only used for MLAN (AP/STA) for now
  if ((IsMlanLeadEnabled() && (data_->mlan_ap_radio_ == kWlanRadio2)) ||
      (IsMlanSlaveEnabled() && (data_->mlan_sta_radio_ == kWlanRadio2))) {
    ret_value = data_->PerformDisable(kWlanRadio2);
  }

  // Reset the connected flag when MLAN slave is stopped
  if (IsMlanSlaveEnabled()) {
    data_->sta_connected_ = false;
  }

  //  Reset MLAN lead to default value
  data_->SetMlanState(MLAN_NOT_ACTIVE);

  //  Return the stop status
  data_->SendMlanStopStatus(ret_value);

  // Restore the default bridge interface LAN configuration
  data_->RestoreDefaultLANConfiguration();
}

//  Stop MLAN lead in Home-STA mode
void WiFiControl::StopMlanLeadInHomeStaMode() {
  ADK_LOG_DEBUG("Wi-Fi-Control::StopMlanLeadInHomeStaMode()");

  bool ret_value = true;

  if (data_->mlan_ap_radio_ == kWlanRadio2) {
    // Disable Wi-Fi in second radio when MLAN AP is stopped as the second radio
    // is only used for MLAN AP mode for now, nothing needs to be done in radio 1
    ret_value = data_->PerformDisable(data_->mlan_ap_radio_);
  } else {
    // Reconfigure radio 1 only in STA mode (removing MLAN AP)
    ret_value = data_->PerformSetHomeStaMode(data_->mlan_ap_radio_);
  }

  //  Reset MLAN lead to default value
  data_->SetMlanState(MLAN_NOT_ACTIVE);

  //  Return the stop status
  data_->SendMlanStopStatus(ret_value);

  // Restore the default bridge interface LAN configuration
  data_->RestoreDefaultLANConfiguration();
}

//  Complete Onboarding
void WiFiControl::CompleteOnboarding() {
  ADK_LOG_DEBUG("Wi-Fi-Control::CompleteOnboarding()");

  // Set the onboarded state
  data_->SetOnboardState(true);
  std::string ssid;
  data_->GetStaConnectionSSID(&ssid);
  data_->SendOnboardStatus(true, ssid);

  //  STA mode connected to a AP.
  //  Take a backup of the current wpa_supplicant.conf file as it's required
  //  to revert to home-AP if a new connection fails later on
  if (!data_->BackupHomeWPASupplicantConf()) {
    ADK_LOG_ERROR( "Wi-Fi-Control::CompleteOnboarding(): backup wpa_supplicant conf failed");
  }

  // Disable Onboarding-AP if it's enabled and set only STA mode in QCMAP WLANConfig
  if (data_->IsOnboardAPEnabled()) {
    // Onboard Soft AP is always over radio1
    if (!data_->PerformDisableAP(kWlanRadio1)) {
      ADK_LOG_ERROR( "Wi-Fi-Control::CompleteOnboarding(): Disabling Onboard-AP failed");
    }

    //  Set only STA mode (for home-AP connection) in QCMAP WLAN Config to avoid
    //  AP mode getting enabled again (accidentally) when some other state transitions happen before a reboot

#ifdef DUAL_RADIO_SUPPORT
    // First set the WLAN radio preference - home-STA is always over radio 1
    if (!data_->qcmap_control_->setWLANRadioPref(kWlanRadio1)) {
      ADK_LOG_ERROR("Wi-Fi-Control::CompleteOnboarding() QCMAP set WLAN radio preference: %d failed", kWlanRadio1);
      return;
    }
#endif

    if (data_->qcmap_control_->setWlanModeSta()) {
      ADK_LOG_DEBUG("Wi-Fi-Control::CompleteOnboarding():Set STA mode successful");
    } else {
      ADK_LOG_ERROR("Wi-Fi-Control::CompleteOnboarding():Set STA mode failed");
    }
  }
}

//  Wi-Fi MLAN slave connected
void WiFiControl::SetMlanSlaveConnected() {
  ADK_LOG_DEBUG("Wi-Fi-Control::SetMlanSlaveConnected()");

  std::string ssid;
  data_->GetStaConnectionSSID(&ssid);
  data_->SendMlanStartSlaveStatus(true, ssid);
}

//  Wi-Fi MLAN reset state
void WiFiControl::ResetMlanState() {
  ADK_LOG_DEBUG("Wi-Fi-Control::ResetMlanState()");

   //  Reset MLAN state
  data_->SetMlanState(MLAN_NOT_ACTIVE);
}

//  Send network info
void WiFiControl::SendNetworkInfo() {
  ADK_LOG_DEBUG("Wi-Fi-Control::SendNetworkInfo()");

  data_->SendNetworkInfo();
}

//  Send vendor IE read from beacon frames
void WiFiControl::SendBeaconVendorIEPayload() {
  ADK_LOG_DEBUG("Wi-Fi-Control::SendBeaconVendorIEPayload()");

  data_->SendBeaconVendorIEPayload();
}

// Send unhandled ADK-IPC message
void WiFiControl::SendErrorMessage(int unhandled_event) {
  ADK_LOG_DEBUG("Wi-Fi-Control::SendErrorMessage() for unhandled event:%d", unhandled_event);

  // Send ADK-IPC message responses (with status = fail) for the following unhandled events
  switch(unhandled_event) {
    case adk::connectivity::nsm::kNSMWiFiEnableEventID: {
      data_->SendError("enable_unhandled");
      break;
    }

    case adk::connectivity::nsm::kNSMWiFiDisableEventID: {
      data_->SendError("disable_unhandled");
      break;
    }

    case adk::connectivity::nsm::kNSMWiFiScanEventID: {
      data_->SendError("scan_unhandled");
      break;
    }

    case adk::connectivity::nsm::kNSMWiFiConnectEventID: {
      data_->SendError("connect_unhandled");
      break;
    }

    case adk::connectivity::nsm::kNSMWiFiOnboardEventID: {
      data_->SendError("onboard_unhandled");
      break;
    }

    case adk::connectivity::nsm::kNSMWiFiMlanOnboardingStartEventID: {
      data_->SendError("mlan_onboarding_unhandled");
      break;
    }

    case adk::connectivity::nsm::kNSMWiFiMlanOnboardingStopEventID: {
      data_->SendError("mlan_onboarding_stop_unhandled");
      break;
    }

    case adk::connectivity::nsm::kNSMWiFiMlanStartLeadEventID: {
      data_->SendError("mlan_start_lead_unhandled");
      break;
    }

    case adk::connectivity::nsm::kNSMWiFiMlanStopEventID: {
      data_->SendError("mlan_stop_unhandled");
      break;
    }

    case adk::connectivity::nsm::kNSMWiFiMlanStartSlaveEventID: {
      data_->SendError("mlan_start_slave_unhandled");
      break;
    }

    default: {
      ADK_LOG_INFO("Wi-Fi-Control::no ADK-IPC message sent for the unhandled event:%d", unhandled_event);
      break;
    }
  }
}

// Return Wi-Fi enabled state
bool WiFiControl::IsEnabled() {
  return data_->Enabled();
}

// Return Wi-Fi onboarded state
bool WiFiControl::IsOnboarded() {
  return data_->Onboarded();
}

// Get MLAN Lead state
bool WiFiControl::IsMlanLeadEnabled() {
  return data_->MlanLeadEnabled();
}

// Get MLAN slave state
bool WiFiControl::IsMlanSlaveEnabled() {
  return data_->MlanSlaveEnabled();
}

// Get Ethernet connection status
bool WiFiControl::IsEthernetUp() {
  return (data_->ethernet_connected_);
}

// Get Wi-Fi STA mode connection status
bool WiFiControl::IsWiFiStaConnected() {
  return (data_->sta_connected_);
}

// Perform Wi-Fi disable
bool WiFiControl::Private::PerformDisable(const WlanRadio wlan_radio) {
  ADK_LOG_DEBUG("Wi-Fi-Control::PerformDisable() radio: %d", wlan_radio);

  if (wlan_radio > kWlanRadio2) {
    ADK_LOG_ERROR("Wi-Fi-Control::PerformDisable() unexpected wlan_radio: %d ", wlan_radio);
    return false;
  }

#ifdef DUAL_RADIO_SUPPORT
  if (!qcmap_control_->setWLANRadioPref(wlan_radio)) {
    ADK_LOG_ERROR("Wi-Fi-Control:: QCMAP set WLAN radio preference: %d failed", wlan_radio);
    return false;
  }
#endif
  //  Reset NSM timers
  ResetControlTimer();

  if (!qcmap_control_->enableWlan(false)) {
    ADK_LOG_ERROR("Wi-Fi-Control::disable failed");

    // Try again once more
    if (!qcmap_control_->enableWlan(false)) {
      ADK_LOG_ERROR("Wi-Fi-Control::disable retry failed");
      return false;
    }
  }

  ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi disabled");
  return true;
}

//  Start Wi-Fi onboarding
bool WiFiControl::Private::PerformOnboarding(const WlanRadio wlan_radio, bool enable_wps) {
  ADK_LOG_DEBUG("Wi-Fi-Control::PerformOnboarding() over radio: %d enable_wps:%d", wlan_radio, enable_wps);

  //  Reset NSM timers
  ResetControlTimer();

  if (wlan_radio > kWlanRadio2) {
    ADK_LOG_ERROR("Wi-Fi-Control::PerformDisable() unexpected wlan_radio: %d ", wlan_radio);
    return false;
  }

#ifdef DUAL_RADIO_SUPPORT
  // Onboarding is done over wlan radio 1
  if (!qcmap_control_->setWLANRadioPref(wlan_radio)) {
    ADK_LOG_ERROR("Wi-Fi-Control:: QCMAP set WLAN radio preference: %d failed during onboarding", wlan_radio);
    return false;
  }
#endif

  if (enable_wps) {
    // WPS is enabled during onboarding of unconfigured-surrounds
    // Avoid IP address clash between soundbar and unconfigured-surround devices
    // by setting a different IP address on the surround side (Onboard-AP enabled in WPS mode)
    if (!UpdateOnboardAPLANConfiguration()) {
      ADK_LOG_ERROR("Wi-Fi-Control::Onboard AP LAN configuration failed");
      return false;
    }
  } else {
    // Set the default bridge interface LAN configuration
    RestoreDefaultLANConfiguration();
  }

  // Customers might configure not to enable Onboard Soft-AP during onboarding
  // if they're planning use some other out of band (BT/BLE) link to send wifi scan/connect req
  bool onboard_ap_enable = IsOnboardAPEnabled();

  if (onboard_ap_enable) {
    //  Set Onboard AP + STA configuration
    if (UpdateOnboardAPConfig(enable_wps)) {
      ADK_LOG_DEBUG("Wi-Fi-Control::Set Onboard AP config successful");
    } else {
      ADK_LOG_ERROR("Wi-Fi-Control::Set Onboard AP config fail");
      return false;
    }

    //  Set AP(Soft-AP)+STA mode
    if (qcmap_control_->setWlanModeApSTA()) {
      ADK_LOG_DEBUG("Wi-Fi-Control::Set Onboard-AP+STA mode successful");
    } else {
      ADK_LOG_ERROR("Wi-Fi-Control::Set Onboard-AP+STA mode failed");
      return false;
    }
  } else {
    //  Set only STA mode
    if (qcmap_control_->setWlanModeSta()) {
      ADK_LOG_DEBUG("Wi-Fi-Control::Set STA mode successful");
    } else {
      ADK_LOG_ERROR("Wi-Fi-Control::Set STA mode failed");
      return false;
    }
  }

  //  Remove wpa_supplicant entries so that STA mode will not get
  //  connected when the device is going to be onboarded with another AP
  if (!UpdateWPASupplicantConfFile("", "", wlan_radio, "")) {
    ADK_LOG_ERROR("Wi-Fi-Control::Update wpa_supplicant conf failed for radio: %d", wlan_radio);
    return false;
  }
  // Reset the connected flag
  sta_connected_ = false;

  //  Wi-Fi modes changed, Activate Wi-Fi to get it effective
  if (!Activate()) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi Activate failed");
    return false;
  }

  // Update the country code for the Onboarding Soft-AP if it's enabled
  if (onboard_ap_enable) {
    std::string key_value;
    if (wifi_config_->Read(&key_value, adk::Connectivity::keys::wifi::kWiFiOnboardAPCountryCode)) {
      std::string cmd;
      // Use wpa_cli command as STA mode is also up
      cmd = "wpa_cli";
      cmd += " DRIVER COUNTRY";
      cmd += " " + key_value;

      if (!ExecuteWiFiDriverCmd(cmd)) {
        ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str() );
      }

    } else {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to read Onboard AP country code");
    }
  }

  return true;
}

//  Wi-Fi complete onboarding timeout
void WiFiControl::Private::OnboardingCompleteTimeout() {
  ADK_LOG_ERROR("Wi-Fi-Control::OnboardingCompleteTimeout()");
  ResetControlTimer();

  // Didn't receive a complete onboarding message from peer device,
  // so send a complete onboarding complete message to self on timeout
  // to compete the onboarding process if the STA mode is still connected.

  // Send onboarding complete message
  if (sta_connected_) {
    AdkMessage send_message;
    send_message.mutable_connectivity_wifi_completeonboarding();

    //  Creation of mutable object initializes the AdkMessage object
    if (send_message.IsInitialized()) {
      ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_completeonboarding()");

      if (!message_service_->Send(send_message)) {
        ADK_LOG_ERROR("Wi-Fi-Control::Failed to send wifi_completeonboarding message");
      }
    } else {
      ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_completeonboarding() message not Initialised");
    }
  }
}

//  Wi-Fi start timer waiting for onboarding completion
void WiFiControl::Private::PerformWaitingForOnboardCompleteMessage() {
  ADK_LOG_DEBUG("Wi-Fi-Control::PerformWaitingForOnboardCompleteMessage()");

  int timeout_sec = 0;

  //  Onboarding complete timeout - how long to wait for mobile-app/peer device
  //  to complete the onboarding process
  wifi_config_->Read(&timeout_sec,
      adk::Connectivity::keys::wifi::kWiFiOnboardingCompleteTimeout);

  if (timeout_sec) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wait %d sec for onboard complete message",timeout_sec);
    timer_task_ = Timer::create()->createTask(
                      [this]() { OnboardingCompleteTimeout(); },
                       std::chrono::seconds{timeout_sec});

  } else {
    // No need to wait for onboard complete message, so invoke the timeout function now itself
    OnboardingCompleteTimeout();
  }
}

//  Wi-Fi reset Wi-Fi control timer
void WiFiControl::Private::ResetControlTimer() {
  ADK_LOG_ERROR("Wi-Fi-Control::%s", __func__);
  if (timer_task_) {
    timer_task_->cancel(true);
    timer_task_.reset();
    wps_timeout_ = 0;
    std::remove(WPS_EVENT_TMP_FILE);
  }
}

//  Set Wi-Fi STA (for connecting to home-AP) + MLAN AP mode
bool WiFiControl::Private::PerformSetHomeStaMlanApMode(const WlanRadio wlan_radio) {
  ADK_LOG_DEBUG("Wi-Fi-Control::PerformSetHomeStaMlanApMode() over radio: %d", wlan_radio);

  if (wlan_radio > kWlanRadio2) {
    ADK_LOG_ERROR("Wi-Fi-Control::PerformDisable() unexpected wlan_radio: %d ", wlan_radio);
    return false;
  }

#ifdef DUAL_RADIO_SUPPORT
  if (!qcmap_control_->setWLANRadioPref(kWlanRadio1)) {
    ADK_LOG_ERROR("Wi-Fi-Control:: QCMAP set WLAN radio preference: %d failed during STA+MLAN AP mode", kWlanRadio1);
    return false;
  }
#endif

  //  Reset NSM timers
  ResetControlTimer();

  // Restore the home-AP wpa_supplicant conf file if onboarded
  bool onboarded;

  if (!GetOnboardState(&onboarded)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Get onboarded config failed");
    return false;
  }
  if (onboarded) {
    RestoreHomeWPASupplicantConf();
  }

  //  Set MLAN AP + STA configuration
  if (UpdateMlanAPConfig(true)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Set MLAN AP config successful");
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Set MLAN AP config failed");
    return false;
  }

  //  Set STA+AP mode
  if (qcmap_control_->setWlanModeApSTA()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Set STA+AP mode successful");
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Set STA+AP failed");
    return false;
  }

  //  Set LAN configuration for the MLAN AP
  if (!UpdateMlanAPLANConfiguration()) {
    ADK_LOG_ERROR("Wi-Fi-Control::AP LAN configuration failed");
    return false;
  }

  //  Wi-Fi modes changed, Activate Wi-Fi to get it effective
  if (!Activate()) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi Activate failed");
    return false;
  }

  // Set the MLAN AP Tx power
  if (!UpdateMlanAPTxPower(kRadio1MlanAPWithHomeStaInterface)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Set MLAN AP Tx power fail");
    return false;
  }

  // Configure TSF drift adjustment only on radio 1 (simultaneous AP/STA modes are supported)
  if (wlan_radio == kWlanRadio1) {
    if (!UpdateMlanAPTSFDriftAdjustment(kRadio1MlanAPWithHomeStaInterface)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Configure TSF drift adjustment failed");
      return false;
    }
  }

  // Update country code for the MLAN AP
  std::string key_value;
  if (wifi_config_->Read(&key_value, adk::Connectivity::keys::wifi::kWiFiMlanAPCountryCode)) {
    // Use wpa_cli command when STA mode is also up
    std::string cmd = "wpa_cli";
    cmd += " DRIVER COUNTRY";
    cmd += " " + key_value;

    if (!ExecuteWiFiDriverCmd(cmd)) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str() );
    }
  } else {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to read MLAN AP country code");
  }

  // Enable low latency mode if the low latency mode source vector is not empty
  if (IsLowLatencyRequested()) {
    ApChangeLowLatencyMode(true, kRadio1MlanAPWithHomeStaInterface);
  }

  // Re-connect with home-AP with STA mode is enabled
  // STA will be configured in low latency mode after it's connected
  StaConnecting(false);

  // Set TSF file access
  SetTSFModeFileAccess();

  return true;
}

//  Set Wi-Fi MLAN AP mode
bool WiFiControl::Private::PerformSetMlanApMode(const WlanRadio wlan_radio) {
  ADK_LOG_DEBUG("Wi-Fi-Control::PerformSetMlanApMode() over radio :%d", wlan_radio);

  //  Reset NSM timers
  ResetControlTimer();

  std::string wlan_interface;

  if (wlan_radio > kWlanRadio2) {
    ADK_LOG_ERROR("Wi-Fi-Control::PerformDisable() unexpected wlan_radio: %d ", wlan_radio);
    return false;
  }

#ifdef DUAL_RADIO_SUPPORT
  if (!qcmap_control_->setWLANRadioPref(wlan_radio)) {
    ADK_LOG_ERROR("Wi-Fi-Control:: QCMAP set WLAN radio preference: %d failed during MLAN AP", wlan_radio);
    return false;
  }
#endif

  // Set the wlan interface to be used
  if (wlan_radio == kWlanRadio2) {
    wlan_interface = kRadio2MlanAPInterface;
  } else {
    wlan_interface = kRadio1MlanAPWithoutHomeStaInterface;
  }

  //  Set MLAN AP configuration
  if (UpdateMlanAPConfig(false)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Set MLAN AP config successful");
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Set MLAN AP config failed");
    return false;
  }

  //  Set AP mode
  if (qcmap_control_->setWlanModeAp()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Set AP mode successful");
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Set AP failed");
    return false;
  }

  //  Set LAN configuration for the MLAN AP
  if (!UpdateMlanAPLANConfiguration()) {
    ADK_LOG_ERROR("Wi-Fi-Control::AP LAN configuration failed");
    return false;
  }

  //  Wi-Fi modes changed, Activate Wi-Fi to get it effective
  if (!Activate()) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi Activate failed");
    return false;
  }

  // Set the MLAN AP Tx power
  if (!UpdateMlanAPTxPower(wlan_interface)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Set MLAN AP Tx power fail");
    return false;
  }

  // Configure TSF drift adjustment only on radio 1 (simultaneous AP/STA modes are supported)
  if (wlan_radio == kWlanRadio1) {
    if (!UpdateMlanAPTSFDriftAdjustment(wlan_interface)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Configure TSF drift adjustment failed");
      return false;
    }
  }

  // Update country code for the MLAN AP
  std::string key_value;
  if (wifi_config_->Read(&key_value, adk::Connectivity::keys::wifi::kWiFiMlanAPCountryCode)) {
    std::string cmd;

    // Use hostapd_cli command if AP is over radio 1 and when STA mode is not up
    if (wlan_radio == kWlanRadio1) {
      cmd = "hostapd_cli";
      cmd += " DRIVER COUNTRY";
    } else {
      // Use iw command in radio 2
      cmd = "iw reg set";
    }
    cmd += " " + key_value;

    if (!ExecuteWiFiDriverCmd(cmd)) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str());
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Failed to read MLAN AP country code");
  }

  // Enable low latency mode if the low latency mode source vector is not empty
  if (IsLowLatencyRequested()) {
    ApChangeLowLatencyMode(true, wlan_interface);
  }

  // Set TSF file access
  SetTSFModeFileAccess();

  return true;
}

//  Set Wi-Fi STA mode for Home-AP connection
bool WiFiControl::Private::PerformSetHomeStaMode(const WlanRadio wlan_radio) {
  ADK_LOG_DEBUG("Wi-Fi-Control::PerformSetHomeStaMode() for radio: %d", wlan_radio);

  bool onboarded;

  //  Reset NSM timers
  ResetControlTimer();

  if (wlan_radio > kWlanRadio2) {
    ADK_LOG_ERROR("Wi-Fi-Control::PerformDisable() unexpected wlan_radio: %d ", wlan_radio);
    return false;
  }

#ifdef DUAL_RADIO_SUPPORT
  if (!qcmap_control_->setWLANRadioPref(wlan_radio)) {
    ADK_LOG_ERROR("Wi-Fi-Control:: QCMAP set WLAN radio preference: %d failed during HomeSta mode", wlan_radio);
    return false;
  }
#endif

  if (!GetOnboardState(&onboarded)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Get onboarded config failed");
    return false;
  }

  // Restore the home-AP wpa_supplicant conf file if onboarded before
  if (onboarded) {
    RestoreHomeWPASupplicantConf();
  }

  //  Set STA mode for connecting to home AP
  if (qcmap_control_->setWlanModeSta()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Set STA mode successful");
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Set STA mode failed");
    return false;
  }

  //  Wi-Fi modes changed, Activate Wi-Fi to get it effective
  if (!Activate()) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi Activate failed");
    return false;
  }

  // Re-connect with home-AP
  StaConnecting(false);

  // STA will be configured in low latency mode after it's connected

  return true;
}

//  Re-enable STA connection with new credentials
bool WiFiControl::Private::PerformEnableStaMode(const WlanRadio wlan_radio) {
  ADK_LOG_DEBUG("Wi-Fi-Control::PerformEnableStaMode() for radio: %d", wlan_radio);

  //  Reset NSM timers
  ResetControlTimer();

  if (wlan_radio > kWlanRadio2) {
    ADK_LOG_ERROR("Wi-Fi-Control::PerformDisable() unexpected wlan_radio: %d ", wlan_radio);
    return false;
  }

#ifdef DUAL_RADIO_SUPPORT
  if (!qcmap_control_->setWLANRadioPref(wlan_radio)) {
    ADK_LOG_ERROR("Wi-Fi-Control:: QCMAP set WLAN radio preference: %d failed during HomeSta mode", wlan_radio);
    return false;
  }
#endif

  //  Set STA mode
  if (qcmap_control_->setWlanModeSta()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Set STA mode successful");
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Set STA mode failed");
    return false;
  }

  //  Wi-Fi modes changed, Activate Wi-Fi to get it effective
  if (!Activate()) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi Activate failed");
    return false;
  }

  return true;
}

//  Set MLAN Slave mode
bool WiFiControl::Private::PerformSetMlanSlaveMode(const WlanRadio wlan_radio) {
  ADK_LOG_DEBUG("Wi-Fi-Control::PerformSetMlanSlaveMode() over radio: %d", wlan_radio);

  //  Reset NSM timers
  ResetControlTimer();

  if (wlan_radio > kWlanRadio2) {
    ADK_LOG_ERROR("Wi-Fi-Control::PerformDisable() unexpected wlan_radio: %d ", wlan_radio);
    return false;
  }

#ifdef DUAL_RADIO_SUPPORT
  if (!qcmap_control_->setWLANRadioPref(wlan_radio)) {
    ADK_LOG_ERROR("Wi-Fi-Control:: QCMAP set WLAN radio preference: %d failed during MLAN STA mode", wlan_radio);
    return false;
  }
#endif

  // Restore the MLAN WPA supplicant conf file
  if (!RestoreMlanWPASupplicantConf(wlan_radio)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Restore MLAN-AP wpa_suppplicant failed");
    return false;
  }

  //  Set STA mode for connecting to home AP
  if (qcmap_control_->setWlanModeSta()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Set STA mode successful");
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Set STA mode failed");
    return false;
  }

  //  Wi-Fi modes changed, Activate Wi-Fi to get it effective
  if (!Activate()) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi Activate failed");
    return false;
  }

  // Re-connect with home-AP
  StaConnecting(false);

  // STA will be configured in low latency mode after it's connected

  return true;
}

//  Disable Soft-AP
bool WiFiControl::Private::PerformDisableAP(const WlanRadio wlan_radio) {
  ADK_LOG_DEBUG("Wi-Fi-Control::PerformDisableAP() over radio: %d", wlan_radio);

  //  Reset NSM timers
  ResetControlTimer();

  if (wlan_radio > kWlanRadio2) {
    ADK_LOG_ERROR("Wi-Fi-Control::PerformDisable() unexpected wlan_radio: %d ", wlan_radio);
    return false;
  }

#ifdef DUAL_RADIO_SUPPORT
  if (!qcmap_control_->setWLANRadioPref(wlan_radio)) {
    ADK_LOG_ERROR("Wi-Fi-Control:: QCMAP set WLAN radio preference: %d failed during Disable AP mode", wlan_radio);
    return false;
  }
#endif

  // Invoke QCMAP API to disable AP mode (hostapd)
  if (!qcmap_control_->activateHostapdConfig(false)) {
    ADK_LOG_ERROR("Wi-Fi-Control:: activateHostapdConfig stop failed during Disable AP mode", wlan_radio);
    return false;
  }

  return true;
}

//  Get Wi-Fi enabled state
bool WiFiControl::Private::GetEnableState(bool *state) {
  assert(state != nullptr);

  if (!wifi_config_->Read(
          state, adk::Connectivity::keys::wifi::kWiFiEnable)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi enable state read failed");
    return false;
  }
  return true;
}

//  Set Wi-Fi enabled state
bool WiFiControl::Private::SetEnableState(const bool state) {
  if (!wifi_config_->Write(state, adk::Connectivity::keys::wifi::kWiFiEnable)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi enabled state write failed");
    return false;
  }
  return true;
}

//  Get Wi-Fi onboarded state from connectivity.states db file
bool WiFiControl::Private::GetOnboardState(bool *state) {
  assert(state != nullptr);

  if (!states_config_->Read(state, adk::Connectivity::keys::wifi::kWiFiOnboarded)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi onboarded read failed");
    return false;
  }
  return true;
}

//  Get Wi-Fi MLAN lead state from connectivity.states db file
bool WiFiControl::Private::GetMlanState(MlanState *state) {
  assert(state != nullptr);
  if (!states_config_->Read(state, adk::Connectivity::keys::wifi::kWiFiMlanState)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi get MLAN state read failed");
    return false;
  }
  return true;
}

//  Set Wi-Fi onboarded state in connectivity.states db file
bool WiFiControl::Private::SetOnboardState(const bool state) {
  if (!states_config_->Write(state, adk::Connectivity::keys::wifi::kWiFiOnboarded)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi onboarded state write failed");
    return false;
  }
  return true;
}

//  Set Wi-Fi MLAN state in connectivity.states db file
bool WiFiControl::Private::SetMlanState(const MlanState state) {
  if (!states_config_->Write(state, adk::Connectivity::keys::wifi::kWiFiMlanState)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi set MLAN state write failed");
    return false;
  }
  return true;
}

//  Set Wi-Fi Onboard AP SSID prefix
bool WiFiControl::Private::SetOnboardAPSSIDPrefix(const std::string &ssid) {
  if (!wifi_config_->Write(ssid, adk::Connectivity::keys::wifi::kWiFiOnboardAPSSIDPrefix)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi set Onboard AP SSID prefix write failed");
    return false;
  }
  return true;
}

//  Set Wi-Fi MLAN AP SSID prefix
bool WiFiControl::Private::SetMlanAPSSIDPrefix(const std::string &ssid) {
  if (!wifi_config_->Write(ssid, adk::Connectivity::keys::wifi::kWiFiMlanAPSSIDPrefix)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi set MLAN SSID prefix write failed");
    return false;
  }
  return true;
}

//  Set Wi-Fi MLAN AP ACS
bool WiFiControl::Private::SetMlanAPACSEnable(const bool enable_acs) {
  if (!wifi_config_->Write(enable_acs, adk::Connectivity::keys::wifi::kWiFiMlanAPEnableACS)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi set MLAN AP enable_acs write failed");
    return false;
  }
  return true;
}

//  Set Wi-Fi MLAN AP exclude DFS channels
bool WiFiControl::Private::SetMlanAPExcludeDFS(const bool exclude_dfs_channels) {
  if (!wifi_config_->Write(exclude_dfs_channels, adk::Connectivity::keys::wifi::kWiFiMlanAPExcludeDFSInACS)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi set MLAN AP exclude DFS channels write failed");
    return false;
  }
  return true;
}

//  Set Wi-Fi MLAN AP VHT channel bandwidth
bool WiFiControl::Private::SetMlanAPChannelBandwidth(const int channel_bandwidth) {
  if (!wifi_config_->Write(channel_bandwidth, adk::Connectivity::keys::wifi::kWiFiMlanAPVhtChwidth)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi set MLAN AP VHT channel width write failed");
    return false;
  }
  return true;
}

//  Get Wi-Fi MLAN AP gateway IP address from connectivity.wifi db file
bool WiFiControl::Private::GetMlanAPGatewayIPAddr(std::string *ap_gateway_addr) {
  assert(ap_gateway_addr != nullptr);

  if (!wifi_config_->Read(ap_gateway_addr, adk::Connectivity::keys::wifi::kWiFiMlanAPGatewayAddr)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi get MLAN AP gateway address read failed");
    return false;
  }
  return true;
}

//  Get Wi-Fi MLAN AP netmask from connectivity.wifi db file
bool WiFiControl::Private::GetMlanAPNetmask(std::string *ap_netmask) {
  assert(ap_netmask != nullptr);

  if (!wifi_config_->Read(ap_netmask, adk::Connectivity::keys::wifi::kWiFiMlanAPNetmask)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get MLAN AP gateway netmask read failed");
    return false;
  }
  return true;
}

//  Get Wi-Fi MLAN AP DHCP start address from connectivity.wifi db file
bool WiFiControl::Private::GetMlanDHCPStartAddr(std::string *ap_dhcp_start_addr) {
  assert(ap_dhcp_start_addr != nullptr);

  if (!wifi_config_->Read(ap_dhcp_start_addr, adk::Connectivity::keys::wifi::kWiFiMlanAPDHCPStartAddress)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi get MLAN AP DHCP start address read failed");
    return false;
  }
  return true;
}

//  Get Wi-Fi MLAN AP DHCP end address from connectivity.wifi db file
bool WiFiControl::Private::GetMlanDHCPEndAddr(std::string *ap_dhcp_end_addr) {
  assert(ap_dhcp_end_addr != nullptr);

  if (!wifi_config_->Read(ap_dhcp_end_addr, adk::Connectivity::keys::wifi::kWiFiMlanAPDHCPEndAddress)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi get MLAN AP DHCP end address read failed");
    return false;
  }
  return true;
}

//  Get Wi-Fi MLAN AP DHCP lease time from connectivity.wifi db file
bool WiFiControl::Private::GetMlanDHCPLeaseTime(int *ap_dhcp_lease_time) {
  assert(ap_dhcp_lease_time != nullptr);

  if (!wifi_config_->Read(ap_dhcp_lease_time, adk::Connectivity::keys::wifi::kWiFiMlanAPDHCPLeaseTime)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi get MLAN AP DHCP lease time read failed");
    return false;
  }
  return true;
}

//  Get Wi-Fi Onboard AP gateway IP address from connectivity.wifi db file
bool WiFiControl::Private::GetOnboardAPGatewayIPAddr(std::string *ap_gateway_addr) {
  assert(ap_gateway_addr != nullptr);

  if (!wifi_config_->Read(ap_gateway_addr, adk::Connectivity::keys::wifi::kWiFiOnboardAPGatewayAddr)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi get Onboard AP gateway address read failed");
    return false;
  }
  return true;
}

//  Get Wi-Fi Onboard AP netmask from connectivity.wifi db file
bool WiFiControl::Private::GetOnboardAPNetmask(std::string *ap_netmask) {
  assert(ap_netmask != nullptr);

  if (!wifi_config_->Read(ap_netmask, adk::Connectivity::keys::wifi::kWiFiOnboardAPNetmask)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get Onboard AP gateway netmask read failed");
    return false;
  }
  return true;
}

//  Get Wi-Fi Onboard AP DHCP start address from connectivity.wifi db file
bool WiFiControl::Private::GetOnboardDHCPStartAddr(std::string *ap_dhcp_start_addr) {
  assert(ap_dhcp_start_addr != nullptr);

  if (!wifi_config_->Read(ap_dhcp_start_addr, adk::Connectivity::keys::wifi::kWiFiOnboardAPDHCPStartAddress)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi get Onboard AP DHCP start address read failed");
    return false;
  }
  return true;
}

//  Get Wi-Fi Onboard AP DHCP end address from connectivity.wifi db file
bool WiFiControl::Private::GetOnboardDHCPEndAddr(std::string *ap_dhcp_end_addr) {
  assert(ap_dhcp_end_addr != nullptr);

  if (!wifi_config_->Read(ap_dhcp_end_addr, adk::Connectivity::keys::wifi::kWiFiOnboardAPDHCPEndAddress)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi get Onboard AP DHCP end address read failed");
    return false;
  }
  return true;
}

//  Get Wi-Fi Onboard AP DHCP lease time from connectivity.wifi db file
bool WiFiControl::Private::GetOnboardDHCPLeaseTime(int *ap_dhcp_lease_time) {
  assert(ap_dhcp_lease_time != nullptr);

  if (!wifi_config_->Read(ap_dhcp_lease_time, adk::Connectivity::keys::wifi::kWiFiOnboardAPDHCPLeaseTime)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi get Onboard AP DHCP lease time read failed");
    return false;
  }
  return true;
}


//  Get Wi-Fi Onboard AP enable key value
bool WiFiControl::Private::IsOnboardAPEnabled() {
  bool ap_enable;

  if (!wifi_config_->Read(&ap_enable, adk::Connectivity::keys::wifi::kWiFiOnboardAPEnable)) {
    ADK_LOG_DEBUG("Wi-Fi-Control::Wi-Fi get Onboard AP enable read failed");

    // Return "true" if config key failed to read to match with the legacy functionality - Onboard AP always enabled
    return true;
  }
  return ap_enable;
}


void WiFiControl::Private::UpdateMlanAPDynamicParams() {

  // Dynamic configuration of the MLAN AP parameters that can be updated by the upper applications
  ADK_LOG_DEBUG("Wi-Fi-Control::UpdateMlanAPDynamicParams()");

  std::string ssid;

  // Extract the MLAN AP ssid prefix (if present) from the input ADK IPC message
  if (adk_message_.connectivity_wifi_mlanstartlead().has_ssid_prefix()) {
    ssid = adk_message_.connectivity_wifi_mlanstartlead().ssid_prefix();

    // Update the MLAN AP SSID prefix in ADK config file
    SetMlanAPSSIDPrefix(ssid);
  }

  // Extract the MLAN ACS enable flag (if present) from the input ADK IPC message
  if (adk_message_.connectivity_wifi_mlanstartlead().has_enable_acs()) {
    bool enable_acs = adk_message_.connectivity_wifi_mlanstartlead().enable_acs();

    // Update the MLAN AP ACS enable flag in ADK config file
    SetMlanAPACSEnable(enable_acs);
  }

  // Extract the MLAN enable DFS channel flag (if present) from the input ADK IPC message
  if (adk_message_.connectivity_wifi_mlanstartlead().has_acs_exclude_dfs()) {
    bool acs_exclude_dfs = adk_message_.connectivity_wifi_mlanstartlead().acs_exclude_dfs();

    // Update the MLAN AP ACS exclude DFS flag in ADK config file
    SetMlanAPExcludeDFS(acs_exclude_dfs);
  }

  // Extract the MLAN VHT channel bandwidth (if present) from the input ADK IPC message
  if (adk_message_.connectivity_wifi_mlanstartlead().has_vht_oper_chwidth()) {
    bool channel_bandwidth = adk_message_.connectivity_wifi_mlanstartlead().vht_oper_chwidth();

    // Update the MLAN AP channel bandwidth in ADK config file
    SetMlanAPChannelBandwidth(channel_bandwidth);
  }
}

bool WiFiControl::Private::UpdateOnboardAPConfig(const bool enable_wps) {
  std::string onboard_key_value;
  std::string onboard_key_value_1;
  std::string onboard_key_value_mod;

  std::string cmd;

  ADK_LOG_DEBUG("Wi-Fi-Control::UpdateOnboardAPConfig() enable_wps:%d", enable_wps);

  // During onboarding STA will be always enabled along with the AP mode,
  // so it's required to update the AP mode parameters in sta_mode_hostapd.conf file

  // Create a temp file for updating the sta_mode_hostapd file
  cmd = "adk_wifi_config_update";
  cmd += " create_temp_sta_mode_hostapd_conf";
  if (!ExecuteSystem(cmd.c_str())) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
    return false;
  }

  //  Set the Onboard soft-AP SSID by reading the config data_base
  //  onboard_ap_ssid_prefix + serial number
  if (wifi_config_->Read(&onboard_key_value, adk::Connectivity::keys::wifi::kWiFiOnboardAPSSIDPrefix) &&
      device_config_->Read(&onboard_key_value_1, adk::Connectivity::keys::wifi::kDeviceSerialNum)) {
    onboard_key_value_mod = onboard_key_value + "-" + onboard_key_value_1;
    EscapeForShell(onboard_key_value_mod);

    if (!enable_wps) {
      // Onboard will be configured without any password (security not enabled) if WPS is not enabled
      cmd = "adk_wifi_config_update";
      cmd += " ssid_sta_mode_hostapd_conf";
      cmd += " " + onboard_key_value_mod;
      if (!ExecuteSystem(cmd.c_str())) {
        ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
        return false;
      }
    } else {
      // The Onboard AP will be configured with security enabled in WPS mode

      // Generate a new random password for the Onboard-AP
      // It's expected that the peer device shall connect to Onboard-AP using WPS (button press)
      // so it's not required to send the new password to upper layers
      std::string onboard_ap_password;
      GenerateRandomPassword(onboard_ap_password);

      EscapeForShell(onboard_ap_password);

      cmd = "adk_wifi_config_update";
      cmd += " ssid_and_password_sta_mode_hostapd_conf";

      // SSID of onboard-AP
      cmd += " " + onboard_key_value_mod;
      // Password of onboard-AP
      cmd += " " + onboard_ap_password;
      if (!ExecuteSystem(cmd.c_str())) {
        ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
        return false;
      }

      // Now enable WPS for Onboard AP
      cmd = "adk_wifi_config_update";
      cmd += " param_sta_mode_hostapd_conf";
      cmd += " wps_state";

      // Set WPS enabled, configured
      cmd += " 2";

      if (!ExecuteSystem(cmd.c_str())) {
        ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
        return false;
      }
      // Set WPS configuration as push button
      cmd = "adk_wifi_config_update";
      cmd += " param_sta_mode_hostapd_conf";
      cmd += " config_methods";

      // WPS using push button
      cmd += " push_button";

      if (!ExecuteSystem(cmd.c_str())) {
        ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
        return false;
      }

      // Enable internal EAP server when WPS is enabled
      cmd = "adk_wifi_config_update";
      cmd += " param_sta_mode_hostapd_conf";
      cmd += " eap_server";

      cmd += " 1";

      if (!ExecuteSystem(cmd.c_str())) {
        ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
        return false;
      }
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Onboard AP SSID read config failed ");
  }

  // Add vendor specific IE in onboard AP beacon frames
  if (!onboard_ap_vendor_ie_.empty()) {
    cmd = "adk_wifi_config_update";
    cmd += " param_sta_mode_hostapd_conf";
    cmd += " vendor_elements ";

    // Add vendor IE identifier + payload length info as well with the input vendor_ie payload
    for (auto it = onboard_ap_vendor_ie_.begin(); it != onboard_ap_vendor_ie_.end(); ++it) {
      std::stringstream len;
      std::string vendor_ie = *it;
      len << std::hex << std::setfill('0') << std::setw(2) << (vendor_ie.size()/2);
      cmd += kVendorIEIdentifier + len.str() + vendor_ie;
    }

    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  }

#if UPDATE_WIFI_ADVANCED_PARAMS == 1

  //  Set Onboard soft-AP hw_mode
  if (wifi_config_->Read(&onboard_key_value, adk::Connectivity::keys::wifi::kWiFiOnboardAPHWMode)) {

    cmd = "adk_wifi_config_update";
    cmd += " param_sta_mode_hostapd_conf";
    cmd += " hw_mode";
    cmd += " " + std::string(onboard_key_value);

    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Onboard AP hw_mode config failed");
  }

  //  Set Onboard soft-AP channel
  if (wifi_config_->Read(&onboard_key_value,adk::Connectivity::keys::wifi::kWiFiOnboardAPChannel)) {
    cmd = "adk_wifi_config_update";
    cmd += " param_sta_mode_hostapd_conf";
    cmd += " channel";
    cmd += " " + std::string(onboard_key_value);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Onboard AP channel config failed ");
  }

  //  Set Onboard soft-AP ht_capab
  if (wifi_config_->Read(&onboard_key_value, adk::Connectivity::keys::wifi::kWiFiOnboardAPHTCapability)) {
    cmd = "adk_wifi_config_update";
    cmd += " param_sta_mode_hostapd_conf";
    cmd += " ht_capab";
    cmd += " " + std::string(onboard_key_value);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }

  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Onboard AP ht_capab config failed ");
  }

  //  Set Onboard soft-AP country code
  if (wifi_config_->Read(&onboard_key_value, adk::Connectivity::keys::wifi::kWiFiOnboardAPCountryCode)) {
    cmd = "adk_wifi_config_update";
    cmd += " param_sta_mode_hostapd_conf";
    cmd += " country_code";
    cmd += " " + std::string(onboard_key_value);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::Onboard AP country code config failed");
  }

  //  Set Onboard AP broadcast SSID
  if (wifi_config_->Read(&onboard_key_value, adk::Connectivity::keys::wifi::kWiFiOnboardAPIgnoreBroadcastSSID)) {
    cmd = "adk_wifi_config_update";
    cmd += " param_sta_mode_hostapd_conf";
    cmd += " ignore_broadcast_ssid";
    cmd += " " + std::string(onboard_key_value);
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::ignore_broadcast_ssid config failed");
  }

#endif /* UPDATE_WIFI_ADVANCED_PARAMS */

  cmd = "adk_wifi_config_update";
  cmd += " commit_sta_mode_hostapd_conf";

  if (!ExecuteSystem(cmd.c_str())) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
    return false;
  }

  return true;
}

//  Get MLAN AP credentials
bool WiFiControl::Private::GetMlanAPCredentials(std::string *ret_ssid,
                                                std::string *ret_password) {
  std::string serial_num;
  std::string mlan_ap_ssid_prefix;

  assert(ret_ssid != nullptr);
  assert(ret_password != nullptr);

  ADK_LOG_DEBUG("Wi-Fi-Control::GetMlanAPCredentials()");

  //  Currently the MLAN AP SSID and password are read from wifi configuration
  //  database
  //  The SSID contains the serial number of the device
  if (wifi_config_->Read(&mlan_ap_ssid_prefix, adk::Connectivity::keys::wifi::kWiFiMlanAPSSIDPrefix) &&
      device_config_->Read(&serial_num, adk::Connectivity::keys::wifi::kDeviceSerialNum) &&
      wifi_config_->Read(ret_password, adk::Connectivity::keys::wifi::kWiFiMlanAPPassword)) {
    *ret_ssid = mlan_ap_ssid_prefix + "-" + serial_num;
    return true;
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP SSID config read fail");

    return false;
  }
}

//  Update MLAN AP Config parameters
bool WiFiControl::Private::UpdateMlanAPConfig(bool sta_enabled) {
  std::string  cmd;
  std::string  mlan_key_value;
  std::string  mlan_key_value_1;

  ADK_LOG_DEBUG("Wi-Fi-Control::Backup UpdateMlanAPConfig()");

  cmd = "adk_wifi_config_update";

  // Use second radio conf file if dual radio is enabled
  if (mlan_ap_radio_ == kWlanRadio2) {
    cmd += " create_temp_hostapd_sr_conf";
  } else if (sta_enabled) {
    cmd += " create_temp_sta_mode_hostapd_conf";
  } else {
    cmd += " create_temp_hostapd_conf";
  }

  if (!ExecuteSystem(cmd.c_str())) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
    return false;
  }

  //  Set MLAN AP SSID and password
  if (GetMlanAPCredentials(&mlan_key_value, &mlan_key_value_1)) {
    EscapeForShell(mlan_key_value);
    EscapeForShell(mlan_key_value_1);
    cmd = "adk_wifi_config_update";

    // Use second radio conf file if dual radio is enabled
    if (mlan_ap_radio_ == kWlanRadio2) {
      cmd += " ssid_and_password_hostapd_sr_conf";
    } else if (sta_enabled) {
      cmd += " ssid_and_password_sta_mode_hostapd_conf";
    } else {
      cmd += " ssid_and_password_hostapd_conf";
    }
    cmd += " " + mlan_key_value;
    cmd += " " + mlan_key_value_1;
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP get credentials failed");
  }

  std::string wifi_conf_file;

  // Use second radio conf file if dual radio is enabled
  if (mlan_ap_radio_ == kWlanRadio2) {
    wifi_conf_file = " param_hostapd_sr_conf";
  } else if (sta_enabled) {
    wifi_conf_file = " param_sta_mode_hostapd_conf";
  } else {
    wifi_conf_file = " param_hostapd_conf";
  }

  // Add vendor specific IE in MLAN AP beacon frames
  if (!mlan_ap_vendor_ie_.empty()) {
    cmd = "adk_wifi_config_update";

    cmd += " " + wifi_conf_file;
    cmd += " vendor_elements ";

    // Add vendor IE identifier + payload length info as well with the input vendor_ie payload
    for (auto it = mlan_ap_vendor_ie_.begin(); it != mlan_ap_vendor_ie_.end(); ++it) {
      std::stringstream len;
      std::string vendor_ie = *it;
      len << std::hex << std::setfill('0') << std::setw(2) << (vendor_ie.size()/2);
      cmd += kVendorIEIdentifier + len.str() + vendor_ie;
    }

    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    } else {
     ADK_LOG_DEBUG("Wi-Fi-Control::MLAN AP vendor_ie empty");
    }
  }

#if UPDATE_WIFI_ADVANCED_PARAMS == 1

  //  Set MLAN AP channel number
  if (wifi_config_->Read(&mlan_key_value, adk::Connectivity::keys::wifi::kWiFiMlanAPChannel)) {
    cmd = "adk_wifi_config_update";

    cmd += " " + wifi_conf_file;
    cmd += " channel";
    cmd += " " + mlan_key_value;
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP channel read failed ");
  }

  //  Set MLAN beacon interval
  if (wifi_config_->Read(&mlan_key_value, adk::Connectivity::keys::wifi::kWiFiMlanAPBeaconInterval)) {
    cmd = "adk_wifi_config_update";

    cmd += " " + wifi_conf_file;
    cmd += " beacon_int";
    cmd += " " + mlan_key_value;
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP beacon config read failed");
  }

  //  Set MLAN WMM_enabled flag
  if (wifi_config_->Read(&mlan_key_value, adk::Connectivity::keys::wifi::kWiFiMlanAPWMMEnable)) {
    cmd = "adk_wifi_config_update";

    cmd += " " + wifi_conf_file;
    cmd += " wmm_enabled";
    cmd += " " + mlan_key_value;
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP WMM config read failed ");
  }

  //  Set MLAN DTIM period
  if (wifi_config_->Read(&mlan_key_value, adk::Connectivity::keys::wifi::kWiFiMlanAPDTIMPeriod)) {
    cmd = "adk_wifi_config_update";

    cmd += " " + wifi_conf_file;
    cmd += " dtim_period";
    cmd += " " + mlan_key_value;
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP DTIM config read failed");
  }

  //  Set MLAN AP hw_mode
  if (wifi_config_->Read(&mlan_key_value, adk::Connectivity::keys::wifi::kWiFiMlanAPHWMode)) {
    cmd = "adk_wifi_config_update";

    cmd += " " + wifi_conf_file;
    cmd += " hw_mode";
    cmd += " " + mlan_key_value;
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP hw_mode config read failed ");
  }

  //  Set MLAN AP channel
  if (wifi_config_->Read(&mlan_key_value, adk::Connectivity::keys::wifi::kWiFiMlanAPChannel)) {
    cmd = "adk_wifi_config_update";

    cmd += " " + wifi_conf_file;
    cmd += " channel";
    cmd += " " + mlan_key_value;
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP channel config read failed ");
  }

  //  Set MLAN AP ht_capab
  if (wifi_config_->Read(&mlan_key_value, adk::Connectivity::keys::wifi::kWiFiMlanAPHTCapability)) {
    cmd = "adk_wifi_config_update";

    cmd += " " + wifi_conf_file;
    cmd += " ht_capab";
    cmd += " " + mlan_key_value;
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP ht_capab config read failed ");
  }

  //  Set MLAN country code
  if (wifi_config_->Read(&mlan_key_value, adk::Connectivity::keys::wifi::kWiFiMlanAPCountryCode)) {
    cmd = "adk_wifi_config_update";

    cmd += " " + wifi_conf_file;
    cmd += " country_code";
    cmd += " " + mlan_key_value;
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP country config read fail");
  }

  //  Set MLAN AP ieee80211d
  if (wifi_config_->Read(&mlan_key_value, adk::Connectivity::keys::wifi::kWiFiMlanAP80211dEnable)) {
    cmd = "adk_wifi_config_update";

    cmd += " " + wifi_conf_file;
    cmd += " ieee80211d";
    cmd += " " + mlan_key_value;
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP ieee80211d config read failed");
  }

  //  Set MLAN AP ieee80211h
  if (wifi_config_->Read(&mlan_key_value, adk::Connectivity::keys::wifi::kWiFiMlanAP80211hEnable)) {
    cmd = "adk_wifi_config_update";

    cmd += " " + wifi_conf_file;
    cmd += " ieee80211h";
    cmd += " " + mlan_key_value;
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP ieee80211h config read failed ");
    return false;
  }

  //  Set MLAN AP ieee80211ac
  if (wifi_config_->Read(&mlan_key_value, adk::Connectivity::keys::wifi::kWiFiMlanAP80211acEnable)) {
    cmd = "adk_wifi_config_update";

    cmd += " " + wifi_conf_file;
    cmd += " ieee80211ac";
    cmd += " " + mlan_key_value;
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP ieee80211ac config read failed");
  }

  //  Set MLAN AP ieee80211n
  if (wifi_config_->Read(&mlan_key_value, adk::Connectivity::keys::wifi::kWiFiMlanAP80211nEnable)) {
    cmd = "adk_wifi_config_update";

    cmd += " " + wifi_conf_file;
    cmd += " ieee80211n";
    cmd += " " + mlan_key_value;
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP ieee80211n config read failed ");
  }

  //  Set MLAN AP max_num_sta
  if (wifi_config_->Read(&mlan_key_value, adk::Connectivity::keys::wifi::kWiFiMlanAPMaxNumStations)) {
    cmd = "adk_wifi_config_update";

    cmd += " " + wifi_conf_file;
    cmd += " max_num_sta";
    cmd += " " + mlan_key_value;
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP max_num_sta config read failed ");
  }

  //  Set MLAN AP broadcast SSID
  if (wifi_config_->Read(&mlan_key_value, adk::Connectivity::keys::wifi::kWiFiMlanAPIgnoreBroadcastSSID)) {
    cmd = "adk_wifi_config_update";

    cmd += " " + wifi_conf_file;
    cmd += " ignore_broadcast_ssid";
    cmd += " " + mlan_key_value;
    if (!ExecuteSystem(cmd.c_str())) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP ignore_broadcast_ssid config read failed");
  }

  // The below parameters are only supported in 2nd radio
  if (mlan_ap_radio_ == kWlanRadio2) {

    bool key_val;

    //  Set MLAN AP ACS
    if (wifi_config_->Read(&key_val, adk::Connectivity::keys::wifi::kWiFiMlanAPEnableACS)) {

      // ACS enabled
      if (key_val) {
        cmd = "adk_wifi_config_update";

        // Set the channel to 0 when ACS is enabled
        cmd += " " + wifi_conf_file;
        cmd += " channel";
        cmd += " 0";
        if (!ExecuteSystem(cmd.c_str())) {
          ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
          return false;
        }
      }
    } else {
      ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP enable ACS config read failed");
    }

    //  Set MLAN AP exclude DFS channels in ACS
    if (wifi_config_->Read(&mlan_key_value, adk::Connectivity::keys::wifi::kWiFiMlanAPExcludeDFSInACS)) {

      // Enable/disable DFS channels in ACS
      cmd = "adk_wifi_config_update";
      cmd += " " + wifi_conf_file;
      cmd += " acs_exclude_dfs";
      cmd += " " + mlan_key_value;
      if (!ExecuteSystem(cmd.c_str())) {
        ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
        return false;
      }
    } else {
      ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP enable ACS config read failed");
    }

    //  Set VHT bandwidth
    if (wifi_config_->Read(&mlan_key_value, adk::Connectivity::keys::wifi::kWiFiMlanAPVhtChwidth)) {

      // Set the VHT bandwidth
      cmd = "adk_wifi_config_update";
      cmd += " " + wifi_conf_file;
      cmd += " vht_oper_chwidth";
      cmd += " " + mlan_key_value;
      if (!ExecuteSystem(cmd.c_str())) {
        ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s failed", cmd.c_str());
        return false;
      }
    } else {
      ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP enable ACS config read failed");
    }
  }

#endif /* UPDATE_WIFI_ADVANCED_PARAMS */

  cmd = "adk_wifi_config_update";

  if (mlan_ap_radio_ == kWlanRadio2) {
    cmd += " commit_hostapd_sr_conf";
  } else if (sta_enabled) {
    cmd += " commit_sta_mode_hostapd_conf";
  } else {
    cmd += " commit_hostapd_conf";
  }

  if (!ExecuteSystem(cmd.c_str())) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str());
    return false;
  }

  return true;
}

//  Set Wi-Fi MLAN AP Tx power
bool WiFiControl::Private::UpdateMlanAPTxPower(const std::string &wlan_interface) {
  std::string cmd;
  std::string mlan_ap_tx_power;

  ADK_LOG_DEBUG("Wi-Fi-Control::UpdateMlanAPTxPower() interface: %s", wlan_interface.c_str());

  //  Set MLAN AP Tx power once the Wi-Fi activated
  //  TBD: can this be done before enabling the Wi-Fi?
  if (wifi_config_->Read(&mlan_ap_tx_power, adk::Connectivity::keys::wifi::kWiFiMlanAPMaxTxPower)) {
    std::string cmd = "iwpriv";
    cmd += " " + wlan_interface;
    cmd += " setTxPower";
    cmd += " " + std::string(mlan_ap_tx_power);

    std::string cmd_return = ExecuteSystemReturn(cmd.c_str());

    if (cmd_return.compare("FAIL") == 0) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP tx power config read failed ");
  }
  return true;
}

//  Set Wi-Fi MLAN AP TSF drfit adjustment
bool WiFiControl::Private::UpdateMlanAPTSFDriftAdjustment(const std::string &wlan_interface) {
  std::string cmd;
  bool  tsf_drift_key_value;

  ADK_LOG_DEBUG("Wi-Fi-Control::UpdateMlanAPTSFDriftAdjustment() interface: %s", wlan_interface.c_str());

  //  Set MLAN AP drift adjustment configuration only if the config key is present
  if (wifi_config_->Read(&tsf_drift_key_value, adk::Connectivity::keys::wifi::kWiFiMlanAPDisableTSFDriftAdjustment)) {
    std::string cmd = "iwpriv";

    cmd += " " + wlan_interface;
    cmd += " setUnitTestCmd 8 2 4";
    if (tsf_drift_key_value) {
      cmd += " 1";
    } else {
      cmd += " 0";
    }
    std::string cmd_return = ExecuteSystemReturn(cmd.c_str());

    if (cmd_return.compare("FAIL") == 0) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str());
      return false;
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::MLAN AP TSF drift adjustment enable flag read failed ");
  }
  return true;
}

//  Send Wi-Fi connect status
void WiFiControl::Private::SendConnectStatus(const bool status,
                                             const std::string &ssid,
                                             bool wps_enabled) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_wifi_connected();
  if (status) {
    connected_msg->set_ssid(ssid);
    connected_msg->set_freq(GetStaConnectedFrequency());
    connected_msg->set_status("success");
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Wi-Fi connect status: %d", status);

  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_connected()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send wifi_connected message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_connected() message not Initialised");
  }
}

//  Send Wi-Fi connecting status
void WiFiControl::Private::SendConnectingStatus(const std::string &ssid) {
  AdkMessage send_message;
  auto connecting_msg = send_message.mutable_connectivity_wifi_connecting();

  ADK_LOG_DEBUG("Wi-Fi-Control::SendConnectingStatus() ssid: %s", ssid.c_str());

  if (!ssid.empty()) {
    connecting_msg->set_ssid(ssid);
  }
  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_connecting()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send wifi_connecting message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_connecting() message not Initialised");
  }
}

//  Send Wi-Fi MLAN Start onboarding status
void WiFiControl::Private::SendMlanStartOnboardingStatus(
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

  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_mlanonboardingstarted()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send wifi_mlanonboardingstarted message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_mlanonboardingstarted() message not Initialised");
  }
}

//  Send vendor IE payloads read from beacon frames
void WiFiControl::Private::SendBeaconVendorIEPayload() {
  ADK_LOG_DEBUG("Wi-Fi-Control::SendBeaconVendorIEPayload()");

  AdkMessage send_message;
  auto ie_msg = send_message.mutable_connectivity_wifi_sta_vendor_ies();
  bool status = true;

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending vendor IEs with status:%d", status);

  std::vector<std::string> vendor_ie_payload;
  if (sta_connected_) {
    if (!GetVendorIEPayload(&vendor_ie_payload)) {
      ADK_LOG_ERROR("Wi-Fi-Control::GetVendorIEPayload() failed");
      status = false;
    }
  } else {
    status = false;
    ADK_LOG_ERROR("Wi-Fi-Control::SendBeaconVendorIEPayload() STA not connected");
  }

  if (status) {
    for (const auto &oui_data : vendor_ie_payload) {
      ie_msg->add_payload(oui_data);
    }
    ie_msg->set_status("success");
  } else {
    ie_msg->set_status("fail");
  }

  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:wifi_received_vendor_ies()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send wifi_received_vendor_ies message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::wifi_received_vendor_ies() message not Initialised");
  }
}

//  Send added vendor IE message
void WiFiControl::Private::SendAddedBeaconVendorIEMessage(const bool status, const std::string &payload) {
  ADK_LOG_DEBUG("Wi-Fi-Control::SendAddedBeaconVendorIEMessage()");

  AdkMessage send_message;
  auto ie_msg = send_message.mutable_connectivity_wifi_added_beacon_vendor_ie();

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending added beacon vendor ie message status :%d", status);

  if (status) {
    ie_msg->set_status("success");
  } else {
    ie_msg->set_status("fail");
  }

  ie_msg->set_payload(payload);

  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:wifi_added_vendor_ies()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send wifi_added_vendor_ies message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::wifi_added_vendor_ies() message not Initialised");
  }
}

//  Send removed vendor IE message
void WiFiControl::Private::SendRemovedBeaconVendorIEMessage(const bool status) {
  ADK_LOG_DEBUG("Wi-Fi-Control::SendRemovedBeaconVendorIEMessage() status: %d", status);

  AdkMessage send_message;
  auto ie_msg = send_message.mutable_connectivity_wifi_removed_beacon_vendor_ie();

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending removed beacon vendor ie message status :%d", status);

  if (status) {
    ie_msg->set_status("success");
  } else {
    ie_msg->set_status("fail");
  }

  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:wifi_removed_vendor_ies()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send wifi_removed_vendor_ies message ");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::wifi_removed_vendor_ies() message not Initialised");
  }
}

//  Send Wi-Fi MLAN Stop onboarding status
void WiFiControl::Private::SendMlanStopOnboardingStatus(const bool status) {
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

  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_mlanonboardingstopped()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send wifi_mlanonboardingstopped message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_mlanonboardingstopped() message not Initialised");
  }
}

//  Send Wi-Fi MLAN start lead response
void WiFiControl::Private::SendMlanStartLeadStatus(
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

  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_mlanleadstarted()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send wifi_mlanleadstarted message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_mlanleadstarted() message not Initialised");
  }
}

//  Send Wi-Fi MLAN stop lead response
void WiFiControl::Private::SendMlanStopStatus(const bool status) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_wifi_mlanstopped();

  if (status) {
    connected_msg->set_status("success");
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Wi-Fi MLAN stop status:  %d", status);

  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_mlanstopped()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send wifi_mlanstopped message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_mlanstopped() message not Initialised");
  }
}

//  Send Wi-Fi MLAN get credentials response
void WiFiControl::Private::SendMlanAPGetCredentialsStatus(
    const bool status, const std::string &mlan_ap_ssid,
    const std::string &mlan_ap_password) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_wifi_mlanapgetcredentialsstatus();

  if (status) {
    connected_msg->set_status("success");
    connected_msg->set_ssid(mlan_ap_ssid);
    connected_msg->set_password(mlan_ap_password);
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Wi-Fi MLAN get credentials status:  %d",
                status);

  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_mlanapgetcredentialsstatus()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send wifi_mlanapgetcredentialsstatus message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_mlanapgetcredentialsstatus() message not Initialised");
  }
}

//  Send Wi-Fi MLAN start slave response
void WiFiControl::Private::SendMlanStartSlaveStatus(
    const bool status, const std::string &ssid) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_wifi_mlanslavestarted();

  if (status) {
    connected_msg->set_status("success");
    connected_msg->set_ssid(ssid);
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Wi-Fi MLAN slave start status: %d",
                status);

  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_mlanslavestarted()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send wifi_mlanslavestarted message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_mlanslavestarted() message not Initialised");
  }
}

//  Send Wi-Fi onboarding status
void WiFiControl::Private::SendMlanOnboardingStatus(const std::string &wps_sta_status) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_wifi_mlanonboardingstatus();
  connected_msg->set_status(wps_sta_status);

  ADK_LOG_DEBUG("Wi-Fi-Control::%s: %s",__func__, wps_sta_status.c_str());

  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_mlanonboardingstatus()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send wifi_mlanonboardingstatus message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_mlanonboardingstatus() message not Initialised");
  }
}

//  Send Wi-Fi onboarding status
void WiFiControl::Private::SendOnboardingStatus(const bool status, const std::string &wps_status) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_wifi_onboarding();

  if (status) {
    connected_msg->set_status("success");
  } else {
    connected_msg->set_status("fail");
  }
  connected_msg->set_wps_enabled(wps_status == WpsStatus::kActive);
  connected_msg->set_wps_status(wps_status);

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Wi-Fi onboarding status: %d", status);

  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_onboarding()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send wifi_onboarding message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_onboarding() message not Initialised");
  }
}


//  Send Wi-Fi onboard status
void WiFiControl::Private::SendOnboardStatus(const bool status, const std::string &ssid) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_wifi_onboarded();

  if (status) {
    connected_msg->set_status("success");
    connected_msg->set_ssid(ssid);
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Wi-Fi onboard status:  %d", status);

  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_onboarded()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send wifi_onboarded message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_onboarded() message not Initialised");
  }
}
//  Send Wi-Fi Error message
void WiFiControl::Private::SendError(const std::string &message) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_wifi_error();

  connected_msg->set_message(message);

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Wi-Fi error message:  %s", message.c_str());

  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_error()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to wifi_error message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_error() message not Initialised");
  }
}

//  Send Wi-Fi enable status
void WiFiControl::Private::SendEnableStatus(const bool status) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_wifi_enabled();

  if (status) {
    connected_msg->set_status("success");
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Wi-Fi enable status:  %d", status);

  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_enabled()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send wifi_enabled message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_enabled() message not Initialised");
  }
}

//  Send Wi-Fi disable status  //std::map<std::string, ipc::Service::AdkVariant>
//  map;
void WiFiControl::Private::SendDisableStatus(const bool status) {
  AdkMessage send_message;
  auto connected_msg = send_message.mutable_connectivity_wifi_disabled();

  if (status) {
    connected_msg->set_status("success");
  } else {
    connected_msg->set_status("fail");
  }

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Wi-Fi disable status:  %d", status);

  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_disabled()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send wifi_disabled message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_disabled() message not Initialised");
  }
}

//  Send Wi-Fi scan results
void WiFiControl::Private::SendScanResults(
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

  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
     ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_wifi_scanresults()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send wifi_scanresults message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_wifi_scanresults() message not Initialised");
  }
}

//  Send Ethernet connected message
void WiFiControl::Private::SendEthernetConnected() {
  AdkMessage send_message;
  send_message.mutable_connectivity_ethernet_connected();

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Ethernet connected message");

  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_ethernet_connected()");
    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send ethernet_connected message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_ethernet_connected() message not Initialised");
  }
}

//  Send Ethernet disconnected message
void WiFiControl::Private::SendEthernetDisconnected() {
  AdkMessage send_message;
  send_message.mutable_connectivity_ethernet_disconnected();

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending Ethernet disconnected message");

  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:connectivity_ethernet_disconnected()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send ethernet_disconnected message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_ethernet_disconnected() message not Initialised");
  }
}

//  Send low latency mode enabled
void WiFiControl::Private::SendLowLatencyModeEnabled(bool status, const std::string &component) {
  AdkMessage send_message;
  auto latency_msg = send_message.mutable_system_low_latency_mode_enabled();

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending low latency mode enabled message for component:%s with status:%d",
                component.c_str(), status);

  latency_msg->set_component(component);

  if (status) {
    latency_msg->set_status("success");
  } else {
    latency_msg->set_status("fail");
  }

  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:system_low_latency_mode_enabled()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send system_low_latency_mode_disabled message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::system_low_latency_mode_enabled() message not Initialised");
  }
}

//  Send low latency mode disabled
void WiFiControl::Private::SendLowLatencyModeDisabled(bool status, const std::string &component) {
  AdkMessage send_message;
  auto latency_msg = send_message.mutable_system_low_latency_mode_disabled();

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending low latency mode disabled message for component:%s with status:%d",
                 component.c_str(), status);

  latency_msg->set_component(component);

  if (status) {
    latency_msg->set_status("success");
  } else {
    latency_msg->set_status("fail");
  }

  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::SENDING MESSAGE:system_low_latency_mode_disabled()");

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Failed to send system_low_latency_mode_disabled message");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::system_low_latency_mode_disabled() message not Initialised");
  }
}

//  Send network info
void WiFiControl::Private::SendNetworkInfo() {
  AdkMessage send_message;
  std::string conn_interface;

  // Get the current NSM state
  adk::connectivity::nsm::NetworkState nsm_state = state_machine_->GetCurrentState();

  auto msg = send_message.mutable_connectivity_network_info();
  auto home_connection = msg->mutable_home_connection();
  auto mlan_connection = msg->mutable_mlan_connection();
  auto onboarding = msg->mutable_onboarding();
  auto bridge = msg->mutable_bridge();

  ADK_LOG_DEBUG("Wi-Fi-Control::Sending network info for NSM state:%d", nsm_state);

  //  Creation of mutable object initializes the AdkMessage object
  if (send_message.IsInitialized()) {
    //  Set the home connection parameters
    if(home_connection->IsInitialized()) {
      // Get Ethernet parameters if connected

      // Etherent connectivity is only allowed with the home-router
      if (ethernet_connected_ ||
          nsm_state == adk::connectivity::nsm::kNSMEthernetHome ||
          nsm_state == adk::connectivity::nsm::kNSMEthernetHome_WiFiMlanAp ) {
        home_connection->set_connectivity("ethernet");

        // Ethernet is always on "eth0" interface
        conn_interface = kEthernetInterface;
        home_connection->set_interface(conn_interface);

        // Set IP address
        home_connection->set_ip_address(GetIPAddress(conn_interface));

        //  Set MAC address
        home_connection->set_mac_address(GetMacAddress(conn_interface));
      } else if (nsm_state == adk::connectivity::nsm::kNSMWiFiOnboarding ||
                 nsm_state == adk::connectivity::nsm::kNSMWiFiHomeSta ||
                 nsm_state == adk::connectivity::nsm::kNSMWiFiHomeSta_WiFiMlanAp) {

        if (sta_connected_) {
          home_connection->set_connectivity("wifi");

          // Home-AP connection (STA mode) is always on "wlan0" interface
          conn_interface = kRadio1StaInterface;
          home_connection->set_interface(conn_interface);

          // Set IP address
          home_connection->set_ip_address(GetIPAddress(conn_interface));

          //  Set MAC address
          home_connection->set_mac_address(GetMacAddress(conn_interface));

          // Set SSID
          home_connection->set_ssid(GetStaConnectedSSID());

          // Set BSSID
          home_connection->set_bssid(GetStaConnectedBSSID());

          // Set frequency
          home_connection->set_frequency(GetStaConnectedFrequency());

          // Set RSSI
          home_connection->set_rssi(GetStaConnectedRSSI(conn_interface));

          // Set Encryption
          home_connection->set_encryption(GetStaConnectedEncryption());
        } else {
          // STA disconnected with home-AP
          home_connection->set_connectivity("disconnected");
        }
      } else {
        home_connection->set_connectivity("disabled");
      }
    }

    //  Set the MLAN connection parameters
    if(mlan_connection->IsInitialized()) {
      if (nsm_state == adk::connectivity::nsm::kNSMWiFiHomeSta_WiFiMlanAp ||
          nsm_state == adk::connectivity::nsm::kNSMEthernetHome_WiFiMlanAp ||
          nsm_state == adk::connectivity::nsm::kNSMWiFiMlanAp ) {

        // MLAN AP is always over wifi
        mlan_connection->set_connectivity("wifi");
        mlan_connection->set_mode("AP");

        if (mlan_ap_radio_ == kWlanRadio2) {
          conn_interface = kRadio2MlanAPInterface;
        } else if (nsm_state == adk::connectivity::nsm::kNSMWiFiHomeSta_WiFiMlanAp) {
          conn_interface = kRadio1MlanAPWithHomeStaInterface;
        } else {
          conn_interface = kRadio1MlanAPWithoutHomeStaInterface;
        }

        mlan_connection->set_interface(conn_interface);

        // Set MLAN AP IP address - bridge0 interface
        mlan_connection->set_ip_address(GetIPAddress("bridge0"));

        // Set MAC address
        mlan_connection->set_mac_address(GetMacAddress(conn_interface));

        // Set AP mode SSID
        mlan_connection->set_ssid(GetAPModeSSID(conn_interface));

        // Set AP mode BSSID
        mlan_connection->set_bssid(GetAPModeBSSID(conn_interface));

        // Set AP mode frequency
        mlan_connection->set_frequency(GetAPModeFrequency(conn_interface));

      } else if (nsm_state == adk::connectivity::nsm::kNSMWiFiMlanSta ) {
        // MLAN STA is always over wifi!
        mlan_connection->set_mode("STA");

        if (mlan_sta_radio_ == kWlanRadio2) {
          // Mlan STA mode connection is on "wlansr0" interface on radio 2
          conn_interface = kRadio2MlanSlaveInterface;
        } else {
          // Mlan STA mode connection is always on "wlan0" interface on radio 1
          conn_interface = kRadio1StaInterface;
        }

        if (sta_connected_) {
          mlan_connection->set_connectivity("wifi");

          mlan_connection->set_interface(conn_interface);

          // Set IP address
          mlan_connection->set_ip_address(GetIPAddress(conn_interface));

          // Set MAC address
          mlan_connection->set_mac_address(GetMacAddress(conn_interface));

          // Set SSID
          mlan_connection->set_ssid(GetStaConnectedSSID());

          // Set BSSID
          mlan_connection->set_bssid(GetStaConnectedBSSID());

          // Set frequency
          mlan_connection->set_frequency(GetStaConnectedFrequency());

          // Set RSSI
          mlan_connection->set_rssi(GetStaConnectedRSSI(conn_interface));

          // Set Encryption
          mlan_connection->set_encryption(GetStaConnectedEncryption());
        } else {
          // MLAN STA in disconnected state
          mlan_connection->set_connectivity("disconnected");
        }
      } else {
        mlan_connection->set_connectivity("disabled");
      }
    }

    //  Set the bridge parameters
    if(bridge->IsInitialized()) {
      // Bridge is always over bridge0 interface
      conn_interface = "bridge0";
      bridge->set_interface(conn_interface);

      // Set IP address
      bridge->set_ip_address(GetIPAddress(conn_interface));
    }

    if(onboarding->IsInitialized()) {
      if (nsm_state == adk::connectivity::nsm::kNSMWiFiOnboarding) {

        // Customers might configure Onboard Soft-AP to be disabled during Onboarding
        // if Wi-Fi scan/connect requests are send over some other out of band (BT/BLE) link
        if (IsOnboardAPEnabled()) {
          // Onboarding is only over Wi-Fi for now
          onboarding->set_connectivity("wifi");

          // The Onboarding AP is always over "wlan1" interface
          conn_interface = kRadio1OnboardAPInterface;
          onboarding->set_interface(conn_interface);

          // Set IP address
          onboarding->set_ip_address(GetIPAddress(conn_interface));

          // Set MAC address
          onboarding->set_mac_address(GetMacAddress(conn_interface));

          // Set AP mode SSID
          onboarding->set_ssid(GetAPModeSSID(conn_interface));

          // Set AP mode BSSID
          onboarding->set_bssid(GetAPModeBSSID(conn_interface));

          // There's no encryption for Onboard AP
          onboarding->set_encryption("OPEN");

          // Set AP mode frequency
          onboarding->set_frequency(GetAPModeFrequency(conn_interface));
        } else {
          onboarding->set_connectivity("wifi_with_onboard_AP_disabled");
        }
      }else {
        onboarding->set_connectivity("disabled");
      }
    }

    if (!message_service_->Send(send_message)) {
      ADK_LOG_ERROR("Wi-Fi-Control::ERROR: FAILED TO SEND NETWORK INFO MESSAGE");
    }
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::connectivity_network_info message not Initialised");
  }
}

//  Take a backup of the home AP wpa_supplicant conf file
bool WiFiControl::Private::BackupHomeWPASupplicantConf() {
  std::string cmd;

  ADK_LOG_DEBUG("Wi-Fi-Control::Backup homeAP wpa_supplicant");
  cmd.append("adk_wifi_config_update");
  cmd.append(" ").append("backup_home_wpa_supplicant_conf");
  if (!ExecuteSystem(cmd.c_str())) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str());
    return false;
  }
  return true;
}

//  Restore the backup home AP wpa_supplicant_conf file
bool WiFiControl::Private::RestoreHomeWPASupplicantConf() {
  std::string cmd;

  ADK_LOG_DEBUG("Wi-Fi-Control::Restore homeAP wpa_supplicant");
  cmd.append("adk_wifi_config_update");
  cmd.append(" ").append("restore_home_wpa_supplicant_conf");
  if (!ExecuteSystem(cmd.c_str())) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str());
    return false;
  }
  return true;
}

//  Take a backup of the MLAN wpa_supplicant conf file
bool WiFiControl::Private::BackupMlanWPASupplicantConf(const WlanRadio wlan_radio) {
  std::string cmd;

  ADK_LOG_DEBUG("Wi-Fi-Control::Backup MLAN wpa_supplicant for radio: %d", wlan_radio);
  cmd.append("adk_wifi_config_update");

  if (wlan_radio == kWlanRadio2) {
    // Use the second radio conf file
    cmd.append(" ").append("backup_mlan_wpa_supplicant_sr_conf");
  } else if (wlan_radio == kWlanRadio1) {
    cmd.append(" ").append("backup_mlan_wpa_supplicant_conf");
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::BackupMlanWPASupplicantConf() unexpected wlan_radio: %d", wlan_radio);
    return false;
  }

  if (!ExecuteSystem(cmd.c_str())) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str());
    return false;
  }
  return true;
}

//  Restore the backup MLAN wpa_supplicant_conf file
bool WiFiControl::Private::RestoreMlanWPASupplicantConf(const WlanRadio wlan_radio) {
  std::string cmd;

  ADK_LOG_DEBUG("Wi-Fi-Control::Restore MLAN wpa_supplicant for radio: %d", wlan_radio);
  cmd.append("adk_wifi_config_update");

  // Use the second radio for MLAN slave connection on dual radio platforms
  if (wlan_radio == kWlanRadio2) {
    // Use the second radio conf file
    cmd.append(" ").append("restore_mlan_wpa_supplicant_sr_conf");
  } else if (wlan_radio == kWlanRadio1) {
    cmd.append(" ").append("restore_mlan_wpa_supplicant_conf");
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::RestoreMlanWPASupplicantConf() unexpected wlan_radio: %d", wlan_radio);
    return false;
  }

  if (!ExecuteSystem(cmd.c_str())) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str());
    return false;
  }
  return true;
}

//  STA connect with the input AP
bool WiFiControl::Private::StaConnect(const std::string &ssid,
                                      const std::string &password,
                                      bool  connect_with_wps_router,
                                      const WlanRadio wlan_radio,
                                      const std::string &key_mgmt) {
  ADK_LOG_DEBUG("Wi-Fi-Control::STA connect AP: %s, wps: %d, key_mgmt: %s",
                 ssid.c_str(), connect_with_wps_router, key_mgmt.c_str());

  bool all_fine = true;
  std::string mutable_key_mgmt = key_mgmt;

  if (wlan_radio > kWlanRadio2) {
    ADK_LOG_ERROR("Wi-Fi-Control::StaConnect():unexpected wlan_radio: %d ", wlan_radio);
    return false;
  }

#ifdef DUAL_RADIO_SUPPORT
  // Set the wlan radio in WLAN radio preference
  if (!qcmap_control_->setWLANRadioPref(wlan_radio)) {
    ADK_LOG_ERROR("Wi-Fi-Control::StaConnect():QCMAP set WLAN radio preference: %d failed during STA connect", wlan_radio);
    return false;
  }
#endif

  if (password.empty()) {
    if (mutable_key_mgmt.empty()) {
      mutable_key_mgmt = kKeyMgmtNone;
    } else if (mutable_key_mgmt != kKeyMgmtNone) {
      ADK_LOG_ERROR("Wi-Fi-Control::StaConnect() Failed empty password given for key_mgmt %s ",
        mutable_key_mgmt.c_str());
      return false;
    }
  }

  // Update the wpa_supplicant conf file with the input ssid and password
  if (!UpdateWPASupplicantConfFile(ssid, password, wlan_radio, mutable_key_mgmt)) {
    ADK_LOG_ERROR("Wi-Fi-Control::StaConnect():Update wpa_supplicant conf failed");
    all_fine = false;
  }

  //  Now activate WPA supplicant
  if (all_fine && qcmap_control_->activateSupplicantConfig()) {
    ADK_LOG_DEBUG("Wi-Fi-Control::StaConnect():Wi-Fi activate supplicant success");
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::StaConnect():Wi-Fi activate supplicant failed");
    all_fine = false;
  }

  // Invoke wpa_cli command to connect to a WPS enabled router
  if (all_fine && connect_with_wps_router) {
    std::string cmd, cmd_retun;

  // Deleting the existing WPS event file
    std::remove(WPS_EVENT_TMP_FILE);

    cmd.append("wpa_cli");
    cmd.append(" ").append("wps_pbc");

    if (!ExecuteWiFiDriverCmd(cmd)) {
      ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str() );
      all_fine = false;
    }
  }

  //  Wait for the STA connection to AP
  if (all_fine) {
    StaConnecting(connect_with_wps_router);
  }
  return all_fine;
}

// STA Connection timedout event
void WiFiControl::Private::StaConnectedIndWaitTimeout() {
  ADK_LOG_DEBUG("Wi-Fi-Control::StaConnectedIndWaitTimeout()");
  ResetControlTimer();

  // Send connection failed status
  std::string ssid;
  GetStaConnectionSSID(&ssid);
  SendConnectStatus(false, ssid, false);

  // Send the connection timedout event to the state machine
  state_machine_->ProcessEvent(adk::connectivity::nsm::kNSMWiFiConnectionTimedoutEventID);
}

// WPS STA Connection timedout event
void WiFiControl::Private::WpsStaStatusUpdate() {
  std::string wps_sta_status, cmd, cmd_return;
  wps_sta_status = GetWpsStaStatus();
  ADK_LOG_DEBUG("Wi-Fi-Control::%s wps_sta_status: %s", __func__, wps_sta_status.c_str());

  if (this->wps_timeout_ > 0) {
    if (wps_sta_status == WpsStaStatus::kActive) {
      this->wps_timeout_--;
    } else {
      wps_sta_status = GetWpsStaStatus();
      SendMlanOnboardingStatus(wps_sta_status);
      ResetControlTimer();
    }
  } else {
    if (wps_sta_status == WpsStaStatus::kActive) {
      cmd = "wpa_cli wps_cancel";
      if (!ExecuteWiFiDriverCmd(cmd, cmd_return)) {
        ADK_LOG_DEBUG("Wi-Fi-Control::%s executing command: %s failed", __func__, cmd.c_str());
      }
    }
    wps_sta_status = GetWpsStaStatus();
    if ((wps_sta_status == WpsStaStatus::kActive) ||
        (wps_sta_status == WpsStaStatus::kCancel)) {
      wps_sta_status = WpsStaStatus::kTimeOut;
    }
    SendMlanOnboardingStatus(wps_sta_status);
    ResetControlTimer();
  }
}

// Get WPS STA status
std::string WiFiControl::Private::GetWpsStaStatus() {
  std::string wps_event, stauts;

  std::ifstream myfile (WPS_EVENT_TMP_FILE);

  if (myfile.is_open()) {
    getline(myfile, wps_event);
    myfile.close();
  } else {
    ADK_LOG_WARNING("Wi-Fi-Control::%s Unable to open file %s", __func__, WPS_EVENT_TMP_FILE);
  }

  wps_event.erase(std::remove(wps_event.begin(), wps_event.end(), '\n'), wps_event.end());

  if (wps_event == "WPS-OVERLAP-DETECTED") {
    stauts = WpsStaStatus::kOverlapDetected;
  } else if (wps_event == "WPS-FAIL") {
    stauts = WpsStaStatus::kFail;
  } else if (wps_event == "WPS-SUCCESS") {
    stauts = WpsStaStatus::kSuccess;
  } else if (wps_event == "WPS-TIMEOUT") {
    stauts = WpsStaStatus::kTimeOut;
  } else if (wps_event == "WPS-PBC-ACTIVE") {
    stauts = WpsStaStatus::kActive;
  } else if (wps_event == "WPS-CANCEL") {
    stauts = WpsStaStatus::kCancel;
  } else {
    stauts = WpsStaStatus::kUnknown;
  }

  return stauts;
}

//  Reconnect with homeAP if it was onboarded before
bool WiFiControl::Private::StartStaReconnectToHomeAP(const WlanRadio wlan_radio) {
  bool onboarded = false;

  ADK_LOG_DEBUG("Wi-Fi-Control::StartStaReconnectToHomeAP() over radio: %d", wlan_radio);

  if (wlan_radio > kWlanRadio2) {
    ADK_LOG_ERROR("Wi-Fi-Control::StartStaReconnectToHomeAP() unexpected wlan_radio: %d ", wlan_radio);
    return false;
  }

#ifdef DUAL_RADIO_SUPPORT
  if (!qcmap_control_->setWLANRadioPref(wlan_radio)) {
    ADK_LOG_ERROR("Wi-Fi-Control:: QCMAP set WLAN radio preference: %d failed during HomeSta mode", wlan_radio);
    return false;
  }
#endif

  // Try re-connecting with home-AP only if it was onboarded before.
  GetOnboardState(&onboarded);
  if(!onboarded) {
    ADK_LOG_ERROR("Wi-Fi-Control::not onboarded before");
    return false;
  }

  // Restore the home-AP WPA supplicant conf file
  if (!RestoreHomeWPASupplicantConf()) {
    ADK_LOG_ERROR("Wi-Fi-Control::Restore home-AP wpa_suppplicant failed");
    return false;
  }

  if (!qcmap_control_->activateSupplicantConfig()) {
    ADK_LOG_ERROR("Wi-Fi-Control::activate wpa supplicant failed");
    return false;
  }

  // Send Wi-Fi connecting notification
  StaConnecting(false);
  return true;
}

//  Wait for STA connection establishment
void WiFiControl::Private::StaConnecting(bool wps_enabled) {
  ADK_LOG_DEBUG("Wi-Fi-Control::StaConnecting()");

  int timeout_sec = 0;
  std::string ssid;
  GetStaConnectionSSID(&ssid);

  // Reset the connected flag while trying to establish a new connection
  sta_connected_ = false;

  //  Send connecting ADK-IPC message
  SendConnectingStatus(ssid);

  //  Read from config file
  wifi_config_->Read(&timeout_sec, adk::Connectivity::keys::wifi::kWiFiSTAConnectTimeout);
  std::string wps_timeout_msg;

  if (wps_enabled) {

    if (adk_message_.connectivity_wifi_mlanonboardingstart().has_wps_timeout_sec()) {
      wps_timeout_ = adk_message_.connectivity_wifi_mlanonboardingstart().wps_timeout_sec();
    } else {
      // Set 2mins as the default timeout
      wps_timeout_ = 120;
    }

    ADK_LOG_DEBUG("Wi-Fi-Control::wps_timeout_ sec %d  for connection indication", wps_timeout_);
    timer_task_ = Timer::create()->createTask([this]() { WpsStaStatusUpdate(); }, std::chrono::seconds{1},
          std::chrono::seconds{1});

     } else if (timeout_sec) {
    // Start timer to waiting for connection indication
    ADK_LOG_DEBUG("Wi-Fi-Control::wait:%d sec for connection indication", timeout_sec);
    timer_task_ = Timer::create()->createTask([this]() { StaConnectedIndWaitTimeout(); },
                                    std::chrono::seconds{timeout_sec});
  } else {
    // This shouldn't really reach here as it would take few seconds to
    // establish a Wi-Fi connection! Invoke the timeout handler anyways
    StaConnectedIndWaitTimeout();
  }
}

//  Extract STA connect common parameters from input string
bool WiFiControl::Private::StaConnectGetCommonParams(AdkMessage input_data,
                                                     std::string *ssid,
                                                     std::string *passphrase,
                                                     std::string *key_mgmt) {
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

  *key_mgmt = input_data.connectivity_wifi_connect().key_mgmt();

  return true;
}

//  Get the current SSID in STA connection by reading wpa_supplicant.conf file
bool WiFiControl::Private::GetStaConnectionSSID(std::string *ssid_ptr) {
  std::regex   reg_exp("^\\s*ssid=\"(.*)\"");
  std::smatch  reg_exp_match;
  std::string  ssid_read = "";

  std::string wpa_supplicant = kRadio1WpaSupplicant;

  // Set the wpa_supplicant conf file for second radio when used for the MLAN STA connection
  if (MlanSlaveEnabled() && (mlan_sta_radio_ == kWlanRadio2)) {
    wpa_supplicant = kRadio2WpaSupplicant;
  }

  assert(ssid_ptr != nullptr);

  ADK_LOG_DEBUG("Wi-Fi Control::GetStaConnectionSSID()");

  std::ifstream wpa_file(wpa_supplicant);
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
    ADK_LOG_ERROR("Wi-Fi-Control::Failed to open file: %s", wpa_supplicant);
    return false;
  }
  return false;
}

//  Activate Wi-Fi after changing modes
bool WiFiControl::Private::Activate() {
  ADK_LOG_DEBUG("Wi-Fi-Control::Activate() - disable/enable Wi-Fi");

  // TO-DO: QCMAP->activateWlan() is not always working when
  // the modes are changed (AP ---> AP+STA ---> STA, etc.),
  // also it re-enables the Wi-Fi driver each time when a mode is added/removed,
  // affecting the other active mode.
  // So do the re-enabling of the Wi-Fi driver in CM itself for the time being.

  // We should get the QCMAP not to re-enable Wi-Fi each time when the
  // mode is changed, i.e. it should only start/stop only the mode that's
  // getting changed in QCMAP->SetWLANConfig().

  // The alternate solution is to use QCMAP->ActivateHostapdConfig() and
  // QCMAP->SetSupplicantConfig(), but they also don't work all the time!

  // First disable Wi-Fi
  if (!qcmap_control_->enableWlan(false)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi disable during Activate failed");

    // Try disabling it once again
    if (!qcmap_control_->enableWlan(false)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi re-disable during Activate failed");
      return false;
    }
  }

  // Now enable Wi-Fi
  if (!qcmap_control_->enableWlan(true)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi enable during Activate failed");

    // Wi-Fi activate failed, try enabling it once again
    if (!qcmap_control_->enableWlan(true)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi re-enable during Activate failed");

      // Wi-Fi enable failed
      SendEnableStatus(false);
      return false;
    }
  }

  // Set Wi-Fi as enabled and send the message in ADK-IPC if Wi-Fi was disabled
  // by the user before
  bool wifi_enabled;
  if (!GetEnableState(&wifi_enabled)) {
    ADK_LOG_ERROR("Wi-Fi-Control::wifi_enabled read failed");
    return false;
  }

  if (!wifi_enabled) {
    SetEnableState(true);
    SendEnableStatus(true);
  }
  return true;
}

//  Update wpa_supplicant.conf file
bool WiFiControl::Private::UpdateWPASupplicantConfFile(const std::string &ssid,
                                                       const std::string &password,
                                                       const WlanRadio wlan_radio,
                                                       const std::string &key_mgmt) {

  ADK_LOG_DEBUG("Wi-Fi-Control::STA connect AP: %s, over radio: %d key mgmt %s",
                   ssid.c_str(), wlan_radio, key_mgmt.c_str());

  std::string cmd;
  std::string wpa_file;

  // Select the appropriate WPA supplicant file for different Wi-Fi radios
  if (wlan_radio == kWlanRadio1) {
    wpa_file = kRadio1WpaSupplicant;
  } else {
    wpa_file = kRadio2WpaSupplicant;
  }

  std::string escaped_ssid = ssid;
  std::string escaped_password = password;
  std::string mutable_key_mgmt = key_mgmt;

  if (mutable_key_mgmt.empty()) {
    if (!wifi_config_->Read(&mutable_key_mgmt, adk::Connectivity::keys::wifi::kWiFiStaKeyMgmt)){
      mutable_key_mgmt = kKeyMgmtWpaPsk;
      ADK_LOG_DEBUG("Wi-Fi-Control::STA connect AP: failed to read key_mgmt from DB."
        "setting key_mgmt to %s", mutable_key_mgmt.c_str());
    }
  }

  if ((supported_key_mgmts_.find(mutable_key_mgmt) == supported_key_mgmts_.end()) && !ssid.empty()) {
    ADK_LOG_ERROR("Wi-Fi-Control::STA connect AP: invalid key_mgmt %s", mutable_key_mgmt.c_str());
    return false;
  }

  if(!escaped_ssid.empty()) {
      // Escape special characters (')
      EscapeForShell(escaped_ssid);
  }
  if(!escaped_password.empty()) {
      // Escape special characters (')
      EscapeForShell(escaped_password);
  }

  cmd.append("adk_wifi_wpa_supplicant_update");

  if (!ssid.empty()) {
    cmd.append(" ").append("-s");
    cmd.append(" ").append(escaped_ssid);
  }
  if (!password.empty()) {
    cmd.append(" ").append("-p");
    cmd.append(" ").append(escaped_password);
  }

  cmd.append(" ").append("-f");
  cmd.append(" ").append(wpa_file);

  cmd.append(" ").append("-k");
  cmd.append(" ").append(mutable_key_mgmt);

  if (!ExecuteSystem(cmd.c_str())) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str() );
    return false;
  }
  return true;
}

//  Take backup of default bridge interface LAN configuration
bool WiFiControl::Private::BackupDefaultLANConfiguration() {
  qcmap_msgr_lan_config_v01 lan_config;
  in_addr addr;
  std::string input_string;

  ADK_LOG_DEBUG("Wi-Fi-Control::BackupDefaultLANConfiguration()");

  memset(&lan_config,0,sizeof(qcmap_msgr_lan_config_v01));

  if (!qcmap_control_->getLANConfig(lan_config)) {
    ADK_LOG_ERROR("Wi-Fi-Control::getLANConfig() failed");
    return false;
  }

  // Save the configuration to the ADK database

  // Gateway address
  addr.s_addr = htonl(lan_config.gw_ip);
  if (!states_config_->Write(inet_ntoa(addr),
      adk::Connectivity::keys::wifi::kWiFiBridgeDefaultGatewayAddr)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi bridge default addr write failed");
    return false;
  }

  // Netmask address
  addr.s_addr = htonl(lan_config.netmask);
  if (!states_config_->Write(inet_ntoa(addr),
      adk::Connectivity::keys::wifi::kWiFiBridgeDefaultNetmask)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi bridge default netmask write failed");
    return false;
  }

  // DHCP enable status
  if (!states_config_->Write(lan_config.enable_dhcp,
      adk::Connectivity::keys::wifi::kWiFiBridgeDefaultDHCPEnabled)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi bridge default DHCP enable status write failed");
    return false;
  }

  if (lan_config.enable_dhcp) {
    // DHCP start address
    addr.s_addr = htonl(lan_config.dhcp_config.dhcp_start_ip);
    if (!states_config_->Write(inet_ntoa(addr),
        adk::Connectivity::keys::wifi::kWiFiBridgeDefaultDHCPStartAddr)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi set bridge default DHCP start write failed");
      return false;
    }

    // DHCP end address
    addr.s_addr = htonl(lan_config.dhcp_config.dhcp_end_ip);
    if (!states_config_->Write(inet_ntoa(addr),
        adk::Connectivity::keys::wifi::kWiFiBridgeDefaultDHCPEndAddr)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi bridge default DHCP end write failed");
      return false;
    }

    // DHCP lease time
    if (!states_config_->Write(static_cast<int32_t>(lan_config.dhcp_config.lease_time),
        adk::Connectivity::keys::wifi::kWiFiBridgeDefaultDHCPLeaseTime)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi bridge default DHCP lease time write failed");
      return false;
    }
  }
  return true;
}

//  Restore the default LAN configuration
bool WiFiControl::Private::RestoreDefaultLANConfiguration() {
  qcmap_msgr_lan_config_v01 lan_config;
  in_addr addr;
  std::string input_string;

  ADK_LOG_DEBUG("Wi-Fi-Control::RestoreDefaultLANConfiguration()");

  memset(&lan_config,0,sizeof(qcmap_msgr_lan_config_v01));

  // Gateway IP address
  memset(&addr,0,sizeof(in_addr));

  if (!states_config_->Read(
          &input_string,
          adk::Connectivity::keys::wifi::kWiFiBridgeDefaultGatewayAddr)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi default bridge gateway address read failed");
    return false;
  }

  if (inet_aton(input_string.c_str(), &addr)) {
    lan_config.gw_ip = ntohl(addr.s_addr);
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::default Gateway IP address set failed");
    return false;
  }

  //  Netmask
  memset(&addr,0,sizeof(in_addr));
  if (!states_config_->Read(
          &input_string,
          adk::Connectivity::keys::wifi::kWiFiBridgeDefaultNetmask)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi default bridge netmask read failed");
    return false;
  }

  if (inet_aton(input_string.c_str(), &addr)) {
    lan_config.netmask = ntohl(addr.s_addr);
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::default net mask set failed");
    return false;
  }

  int enable_dhcp;
  // Restore DHCP enabled status
  if (!states_config_->Read(
          &enable_dhcp,
          adk::Connectivity::keys::wifi::kWiFiBridgeDefaultDHCPEnabled)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi default bridge DHCP enabled status read failed");
    return false;
  }

  lan_config.enable_dhcp = enable_dhcp;
  if (lan_config.enable_dhcp) {
    //  DHCP start address
    memset(&addr,0,sizeof(in_addr));
    if (!states_config_->Read(
            &input_string,
            adk::Connectivity::keys::wifi::kWiFiBridgeDefaultDHCPStartAddr)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi default bridge DHCP start addr read failed");
      return false;
    }

    if (inet_aton(input_string.c_str(), &addr)) {
      lan_config.dhcp_config.dhcp_start_ip = ntohl(addr.s_addr);
    } else {
      ADK_LOG_ERROR("Wi-Fi-Control::DHCP start address set failed");
      return false;
    }

    //  DHCP end address
    memset(&addr,0,sizeof(in_addr));
    if (!states_config_->Read(
            &input_string,
            adk::Connectivity::keys::wifi::kWiFiBridgeDefaultDHCPEndAddr)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi default bridge DHCP end addr read failed");
      return false;
    }

    if (inet_aton(input_string.c_str(), &addr)) {
      lan_config.dhcp_config.dhcp_end_ip = ntohl(addr.s_addr);
    } else {
      ADK_LOG_ERROR("Wi-Fi-Control::DHCP end address set failed");
      return false;
    }

    int lease_time;
    if (!states_config_->Read(
            &lease_time,
            adk::Connectivity::keys::wifi::kWiFiBridgeDefaultDHCPLeaseTime)) {
      ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi default bridge DHCP lease time read failed");
      return false;
    }

    //  DHCP lease time
    lan_config.dhcp_config.lease_time = lease_time;

    // Set the default lan configuration
    if (!qcmap_control_->setLANConfig(lan_config)) {
      ADK_LOG_ERROR("Wi-Fi-Control::setLANConfig() failed");
      return false;
    }

    //  activate LAN with the default configuration
    if (!qcmap_control_->activateLAN()) {
      ADK_LOG_ERROR("Wi-Fi-Control::activateLAN() failed");
      return false;
    }
  }

  return true;
}

//  Update LAN by reading the MLAN AP configuration
bool WiFiControl::Private::UpdateMlanAPLANConfiguration() {
  qcmap_msgr_lan_config_v01 lan_config;
  in_addr addr;
  std::string input_string;

  ADK_LOG_DEBUG("Wi-Fi-Control::UpdateMlanAPLANConfiguration()");

  memset(&lan_config,0,sizeof(qcmap_msgr_lan_config_v01));

  // Gateway IP address
  memset(&addr,0,sizeof(in_addr));
  if (!GetMlanAPGatewayIPAddr(&input_string)) {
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
  if (!GetMlanAPNetmask(&input_string)) {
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
  if (!GetMlanDHCPStartAddr(&input_string)) {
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
  if (!GetMlanDHCPEndAddr(&input_string)) {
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
  if (!GetMlanDHCPLeaseTime(&lease_time)) {
    ADK_LOG_ERROR("Wi-Fi-Control::DHCP lease time read failed");
    return false;
  }

  //  DHCP lease time
  lan_config.dhcp_config.lease_time = lease_time;

  if (!qcmap_control_->setLANConfig(lan_config)) {
    ADK_LOG_ERROR("Wi-Fi-Control::setLANConfig() failed");
    return false;
  }

  //  activate LAN with the new DHCP configuration
  if (!qcmap_control_->activateLAN()) {
    ADK_LOG_ERROR("Wi-Fi-Control::activateLAN() failed");
    return false;
  }

  return true;
}

//  Update LAN by reading the Onboard AP configuration
bool WiFiControl::Private::UpdateOnboardAPLANConfiguration() {
  qcmap_msgr_lan_config_v01 lan_config;
  in_addr addr;
  std::string input_string;

  ADK_LOG_DEBUG("Wi-Fi-Control::UpdateOnboardAPLANConfiguration()");

  memset(&lan_config,0,sizeof(qcmap_msgr_lan_config_v01));

  // Gateway IP address
  memset(&addr,0,sizeof(in_addr));
  if (!GetOnboardAPGatewayIPAddr(&input_string)) {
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
  if (!GetOnboardAPNetmask(&input_string)) {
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
  if (!GetOnboardDHCPStartAddr(&input_string)) {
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
  if (!GetOnboardDHCPEndAddr(&input_string)) {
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
  if (!GetOnboardDHCPLeaseTime(&lease_time)) {
    ADK_LOG_ERROR("Wi-Fi-Control::DHCP lease time read failed");
    return false;
  }

  //  DHCP lease time
  lan_config.dhcp_config.lease_time = lease_time;

  if (!qcmap_control_->setLANConfig(lan_config)) {
    ADK_LOG_ERROR("Wi-Fi-Control::setLANConfig() failed");
    return false;
  }

  //  activate LAN with the new DHCP configuration
  if (!qcmap_control_->activateLAN()) {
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

// Return Wi-Fi enabled state
bool WiFiControl::Private::Enabled() {
  bool wifi_enabled;

  if (!GetEnableState(&wifi_enabled)) {
    ADK_LOG_ERROR("Wi-Fi-Control::wifi_enabled read failed");
    return false;
  }
  return wifi_enabled;
}

// Return Wi-Fi onboarded state
bool WiFiControl::Private::Onboarded() {
  bool wifi_onboarded;

  if (!GetOnboardState(&wifi_onboarded)) {
    ADK_LOG_ERROR("Wi-Fi-Control::wifi_onboarded read failed");
    return false;
  }
  return wifi_onboarded;
}

// Get MLAN Lead enabled state
bool WiFiControl::Private::MlanLeadEnabled() {

  // Get the MLAN lead enabled event
  MlanState mlan_state = MLAN_NOT_ACTIVE;
  if (!GetMlanState(&mlan_state)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Get MLAN AP config failed");
    return false;
  }

  // Return true if MLAN lead is enabled
  return (mlan_state == MLAN_LEAD);
}

// Get MLAN slave enabled state
bool WiFiControl::Private::MlanSlaveEnabled() {

  // Get the MLAN lead enabled event
  MlanState mlan_state = MLAN_NOT_ACTIVE;
  if (!GetMlanState(&mlan_state)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Get MLAN AP config failed");
    return false;
  }

  // Return true if MLAN slave is enabled
  return (mlan_state == MLAN_SLAVE);
}

//  Get IP address of the input interface
std::string WiFiControl::Private::GetIPAddress(const std::string &conn_interface) {

  // We're currently using "ifconfig" for getting the IP address
  std::string cmd = "ifconfig";
  cmd += " " + conn_interface;

  cmd += " | grep \"inet addr\" | cut -d ':' -f 2 | cut -d ' ' -f 1";
  std::string cmd_return = ExecuteSystemReturn(cmd.c_str());
  cmd_return.erase(std::remove(cmd_return.begin(),cmd_return.end(),'\n'), cmd_return.end());

  return cmd_return;
}

//  Get mac address of the input interface
std::string WiFiControl::Private::GetMacAddress(const std::string &conn_interface) {
  // We're currently using "ifconfig" for getting the mac address
  std::string cmd = "ifconfig";
  cmd += " " + conn_interface;

  cmd += " | grep HWaddr | tr -s ' ' | cut -d ' ' -f 5";

  std::string cmd_return = ExecuteSystemReturn(cmd.c_str());
  cmd_return.erase(std::remove(cmd_return.begin(),cmd_return.end(),'\n'), cmd_return.end());

  return cmd_return;
}

//  Get connected SSID for the STA mode
std::string WiFiControl::Private::GetStaConnectedSSID() {
  // We're currently using "wpa_cli" for getting the connected SSID
  std::string cmd = "wpa_cli status | sed -n 's/^ssid=:*//p'";

  std::string cmd_return;
  if (ExecuteWiFiDriverCmd(cmd, cmd_return)) {
    cmd_return.erase(std::remove(cmd_return.begin(),cmd_return.end(),'\n'), cmd_return.end());
    return cmd_return;
  } else {
    return "";
  }
}

//  Get connected BSSID for the STA mode
std::string WiFiControl::Private::GetStaConnectedBSSID() {
  // We're currently using "wpa_cli" for getting the connected BSSID
  std::string cmd = "wpa_cli status | sed -n 's/^bssid=:*//p'";

  std::string cmd_return;
  if (ExecuteWiFiDriverCmd(cmd, cmd_return)) {
    cmd_return.erase(std::remove(cmd_return.begin(),cmd_return.end(),'\n'), cmd_return.end());
    return (boost::to_upper_copy<std::string>(cmd_return));
  } else {
    return "";
  }
}

//  Get vendor IE from the beacon_ie
bool WiFiControl::Private::GetVendorIEPayload(std::vector<std::string> *vendor_ie) {
  ADK_LOG_DEBUG("Wi-Fi-Control::GetVendorIEPayload()");

  // We're currently using "wpa_cli" for getting the connected BSSID
  // STA mode is always over wlan0 interface

  // Use the BSSID to get beacon_ie
  std::string cmd = "wpa_cli -i wlan0 bss ";
  cmd += GetStaConnectedBSSID();
  cmd += " | sed -n 's/^beacon_ie=:*//p'";

  std::string beacon_ie;
  if (ExecuteWiFiDriverCmd(cmd, beacon_ie)) {
    beacon_ie.erase(std::remove(beacon_ie.begin(),beacon_ie.end(),'\n'), beacon_ie.end());
  } else {
    ADK_LOG_ERROR("Wi-Fi-Control::GetVendorIEPayload() wpa_cli beacon_ie command failed ");
    return false;
  }

  ADK_LOG_DEBUG("Wi-Fi-Control::GetVendorIEPayload() beacon_ie: %s", beacon_ie.c_str());

  // Sometimes "beacon_ie" is not forwarded in wpa_cli, so try reading "ie" entry
  if (beacon_ie.empty()) {
    ADK_LOG_ERROR("Wi-Fi-Control::GetVendorIEPayload() beacon_ie empty");

    // "beacon_ie" is empty, so read "ie" using wpa_cli
    std::string cmd = "wpa_cli -i wlan0 bss ";
    cmd += GetStaConnectedBSSID();
    cmd += " | sed -n 's/^ie=:*//p'";

    if (ExecuteWiFiDriverCmd(cmd, beacon_ie)) {
      beacon_ie.erase(std::remove(beacon_ie.begin(),beacon_ie.end(),'\n'), beacon_ie.end());
    } else {
      ADK_LOG_ERROR("Wi-Fi-Control::GetVendorIEPayload() wpa_cli ie command failed ");
      return false;
    }
  }

  if (beacon_ie.empty()) {
    ADK_LOG_ERROR("Wi-Fi-Control::GetVendorIEPayload() no beacon_ie and ie elements in wpa_cli");
    return false;
  }

  // Now extract vendor_IEs from the "beacon_ie" hexstring
  int payload_length_octets;
  std::string oui_data;

  // Beacon IEs contains lots of vendor IEs with vendor_IE_identifier+length+payload format:
  //            [ id       | payload len | payload - oui+data   ]
  // binary:    [ byte 0   | byte 1      | ...                  ]
  // hexstring: [ byte 0-1 | byte 2-3    | byte 4-6 OUI + data ]
  static constexpr const int kIDPos     = 0;
  static constexpr const int kIDOctets  = 2;
  static constexpr const int kLengthPos = kIDPos + kIDOctets;
  static constexpr const int kLengthOctets = 2;
  static constexpr const int kOuiPos = kLengthPos + kLengthOctets;

  int pos = 0;
  while (pos < beacon_ie.length()) {
    try {
      payload_length_octets = std::stoi(beacon_ie.substr(pos+kLengthPos, kLengthOctets), nullptr, 16) * 2;
    } catch(...) {
      ADK_LOG_ERROR("Wi-Fi-Control::GetVendorIEPayload() extracting vendor_ie failed");
      return false;
    }

    // Check for vendor specfic IE
    if (beacon_ie.substr(pos+kIDPos, kIDOctets).compare(kVendorIEIdentifier) == 0) {
      oui_data = beacon_ie.substr(pos+kOuiPos, payload_length_octets);
      vendor_ie->push_back(oui_data);
    }
    pos += kIDOctets + kLengthOctets + payload_length_octets;
  }
  return true;
}

//  Get STA connected frequency for STA mode
int WiFiControl::Private::GetStaConnectedFrequency() {
  // We're currently using "wpa_cli" for getting the connected frequency
  std::string cmd = "wpa_cli status | sed -n 's/^freq=:*//p'";

  std::string cmd_return;
  if (ExecuteWiFiDriverCmd(cmd, cmd_return)) {
    try {
      return std::stoi(cmd_return,nullptr,0);
    } catch (...){
      ADK_LOG_ERROR("Wi-Fi-Control::GetStaConnectedFrequency() stoi failed");
      return 0;
    }
  } else {
    return 0;
  }
}

//  Get STA connected RSSI for STA mode
int WiFiControl::Private::GetStaConnectedRSSI(const std::string &conn_interface) {
  // We're currently using "iw" command for getting RSSI
  std::string cmd = "iw";
  cmd += " " + conn_interface;
  cmd += " link | sed -n 's/^.*signal:*//p' | cut -d ' ' -f 2";

  std::string cmd_return;
  if (ExecuteWiFiDriverCmd(cmd, cmd_return)) {
    cmd_return.erase(std::remove(cmd_return.begin(),cmd_return.end(),'\n'), cmd_return.end());
    try {
      return std::stoi(cmd_return,nullptr,0);
    } catch (...){
      ADK_LOG_ERROR("Wi-Fi-Control::GetStaConnectedRSSI() stoi failed");
      return 0;
    }
  } else {
    return 0;
  }
}

//  Get Encryption for the STA mode
std::string WiFiControl::Private::GetStaConnectedEncryption() {
  // We're currently using "wpa_cli" for getting the Key mgmt
  std::string cmd = "wpa_cli status | sed -n 's/^key_mgmt=:*//p'";

  std::string cmd_return;
  if (ExecuteWiFiDriverCmd(cmd, cmd_return)) {
    cmd_return.erase(std::remove(cmd_return.begin(),cmd_return.end(),'\n'), cmd_return.end());
  } else {
    return "";
  }

  // We're currently using "wpa_cli" for getting the group cipher
  cmd = "wpa_cli status | sed -n 's/^group_cipher=:*//p'";

  std::string cmd_return_1;
  if (ExecuteWiFiDriverCmd(cmd, cmd_return_1)) {
    cmd_return_1.erase(std::remove(cmd_return_1.begin(),cmd_return_1.end(),'\n'), cmd_return_1.end());
  } else {
    return "";
  }

  // Return encryption as "key_mgmt(group cipher)"
  cmd_return += "(" + cmd_return_1 + ")" ;

  return cmd_return;
}

//  Get AP mode frequency
int WiFiControl::Private::GetAPModeFrequency(const std::string &conn_interface) {
  // We're currently using "hostapd_cli" for getting the AP mode frequency
  std::string cmd = "hostapd_cli -i";
  cmd += " " + conn_interface + " status | sed -n 's/^freq=*//p'";

  std::string cmd_return;
  if (ExecuteWiFiDriverCmd(cmd, cmd_return)) {
    try {
      return std::stoi(cmd_return,nullptr,0);
    } catch (...){
      ADK_LOG_ERROR("Wi-Fi-Control::GetAPModeFrequency() stoi failed");
      return 0;
    }
  } else {
    return 0;
  }
}

//  Get AP mode SSID
std::string WiFiControl::Private::GetAPModeSSID(const std::string &conn_interface) {
  // We're currently using "hostapd_cli" for getting the AP mode SSID
  std::string cmd = "hostapd_cli -i";
  cmd += " " + conn_interface + " status | sed -n 's/^ssid=*//p' | cut -d \"=\" -f 2";

  std::string cmd_return;
  if (ExecuteWiFiDriverCmd(cmd, cmd_return)) {
    cmd_return.erase(std::remove(cmd_return.begin(),cmd_return.end(),'\n'), cmd_return.end());
    return cmd_return;
  } else {
    return "";
  }
}

//  Get AP mode BSSID
std::string WiFiControl::Private::GetAPModeBSSID(const std::string &conn_interface) {
  // We're currently using "hostapd_cli" for getting the AP mode BSSID
  std::string cmd = "hostapd_cli -i";
  cmd += " " + conn_interface + " status | sed -n 's/^bssid=*//p' | cut -d \"=\" -f 2";

  std::string cmd_return;
  if (ExecuteWiFiDriverCmd(cmd, cmd_return)) {
    cmd_return.erase(std::remove(cmd_return.begin(),cmd_return.end(),'\n'), cmd_return.end());
    return (boost::to_upper_copy<std::string>(cmd_return));
  } else {
    return "";
  }
}

//  Generate random password
void WiFiControl::Private::GenerateRandomPassword(std::string &password) {

  ADK_LOG_DEBUG("Wi-Fi-Control::GenerateRandomPassword()");

  // Generate a new random password of 15 characters from numbers, alphabets and few special characters
  static constexpr const int kPasswordSize=15;
  static constexpr const char kPasswordCharset[] = "0123456789"
                                                   "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                                   "abcdefghijklmnopqrstuvwxyz"
                                                   "#%$&+-?@_=*!<>";

  password.reserve(kPasswordSize);
  std::mt19937 generator(std::random_device{}());

  // Unlike most C/C++ functions, uniform distribution is
  // inclusive of the right range boundary, so we set the range from 0 to strlen()-1 to
  // get values from the 0th to the last entry of kPasswordCharset
  std::uniform_int_distribution<> dist(0, strlen(kPasswordCharset)-1);

  for (int count = 0; count < kPasswordSize; ++count) {
    password += kPasswordCharset[dist(generator)];
  }
}

bool WiFiControl::Private::UpdateMLANPassword(std::string &mlan_ap_password) {

  ADK_LOG_DEBUG("Wi-Fi-Control::UpdateMLANPassword()");

  // Write the new password into the config key
  if (!wifi_config_->Write(mlan_ap_password, adk::Connectivity::keys::wifi::kWiFiMlanAPPassword)) {
    ADK_LOG_ERROR("Wi-Fi-Control::Wi-Fi MLAN password write failed");
    return false;
  }

  return true;
}

//  Change Wi-Fi low latency mode
void WiFiControl::Private::ChangeLowLatencyMode(bool enable) {
  ADK_LOG_DEBUG("Wi-Fi-Control::ChangeLowLatencyMode(): %d", enable);

  std::string sta_interface;
  std::string ap_interface;

  if (GetCurrentStaInterface(sta_interface) && sta_connected_) {
    StaChangeLowLatencyMode(enable, sta_interface);
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::ChangeLowLatencyMode() not applied in STA mode");
  }

  if (GetCurrentApInterface(ap_interface)) {
    ApChangeLowLatencyMode(enable, ap_interface);
  } else {
    ADK_LOG_DEBUG("Wi-Fi-Control::ChangeLowLatencyMode() not applied in AP mode");
  }
}

//  Invoke Wi-Fi driver command for changing the low latency mode in STA interface
void WiFiControl::Private::StaChangeLowLatencyMode(bool enable, const std::string &wlan_interface) {
  ADK_LOG_DEBUG("Wi-Fi-Control::StaChangeLowLatencyMode(): %d", enable);

  bool driver_success = true;
  std::string cmd;

  if (wlan_interface == kRadio2MlanSlaveInterface) {
    // Use "wpa_cli" Wi-Fi driver commands for radio2
    cmd += "wpa_cli -i ";
    cmd += wlan_interface;

    // Invoke Wi-Fi driver vendor specific commands to enter/exit low latency mode
    if (enable) {
      cmd += " vendor 1374 74 0800370004000000";
    } else {
      cmd += " vendor 1374 74 0800370001000000";
    }
  } else {
    // Use "iwpriv" Wi-Fi driver commands for radio1
    cmd += "iwpriv ";
    cmd += wlan_interface;

    // Invoke Wi-Fi driver vendor specific commands to enter/exit low latency mode
    if (enable) {
      cmd += " setUnitTestCmd 0x2f 5 0 3 20 20 0x3e58";
    } else {
      cmd += " setUnitTestCmd 0x2f 5 0 0 0 0 0";
    }
  }

  if (!ExecuteWiFiDriverCmd(cmd)) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str());
    driver_success = false;
  }

  // Send a response to ADK-IPC bus that the low latency mode has been applied in Wi-Fi STA interface
  std::string component = wlan_interface;
  component += "_sta";

  if (enable) {
    SendLowLatencyModeEnabled(driver_success, component);
  } else {
    SendLowLatencyModeDisabled(driver_success, component);
  }
}

//  Invoke Wi-Fi driver command for changing the low latency mode in AP interface
void WiFiControl::Private::ApChangeLowLatencyMode(bool enable, const std::string &wlan_interface) {
  ADK_LOG_DEBUG("Wi-Fi-Control::ApChangeLowLatencyMode(): %d interface: %s", enable, wlan_interface.c_str());

  bool driver_success = true;
  std::string cmd = "hostapd_cli -i ";
  cmd += wlan_interface;

  // Invoke Wi-Fi driver vendor specific commands to enter/exit low latency mode
  if (enable) {
    cmd += " vendor 1374 74 0800370004000000";
  } else {
    cmd += " vendor 1374 74 0800370001000000";
  }

  if (!ExecuteWiFiDriverCmd(cmd)) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str());
    driver_success = false;
  }

  // Send a response to ADK-IPC bus that the low latency mode has been applied in Wi-Fi AP interface
  std::string component = wlan_interface;
  component += "_ap";

  if (enable) {
    SendLowLatencyModeEnabled(driver_success, component);
  } else {
    SendLowLatencyModeDisabled(driver_success, component);
  }
}

//  Get the current STA mode wlan interface
bool WiFiControl::Private::GetCurrentStaInterface(std::string &wlan_interface) {

  // Get the STA mode interface by checking the current NSM state
  adk::connectivity::nsm::NetworkState nsm_state = state_machine_->GetCurrentState();

  switch (nsm_state) {
    case adk::connectivity::nsm::kNSMWiFiOnboarding:
    case adk::connectivity::nsm::kNSMWiFiMlanOnboarding:
    case adk::connectivity::nsm::kNSMWiFiHomeSta:
    case adk::connectivity::nsm::kNSMWiFiHomeSta_WiFiMlanAp : {
      // There's only STA interface (over radio 1) for the these NSM states
      wlan_interface = kRadio1StaInterface;
      break;
    }

    case adk::connectivity::nsm::kNSMWiFiMlanSta: {
      if (mlan_sta_radio_ == kWlanRadio1) {
        wlan_interface = kRadio1StaInterface;
      } else {
        wlan_interface = kRadio2MlanSlaveInterface;
      }
      break;
    }

    default : {
      ADK_LOG_DEBUG("Wi-Fi-Control::GetCurrentStaInterface() unhandled state: %d", nsm_state);
      return false;
    }
  }
  return true;
}

//  Get the current AP mode wlan interface
bool WiFiControl::Private::GetCurrentApInterface(std::string &wlan_interface) {

  // Get the AP mode interface by checking the current NSM state
  adk::connectivity::nsm::NetworkState nsm_state = state_machine_->GetCurrentState();

  switch (nsm_state) {
    case adk::connectivity::nsm::kNSMWiFiOnboarding: {
      // There's only a valid AP interface if Onboard-AP is enabled!
      if (IsOnboardAPEnabled()) {
        wlan_interface = kRadio1OnboardAPInterface;
      } else {
        return false;
      }
      break;
    }

    case adk::connectivity::nsm::kNSMWiFiHomeSta_WiFiMlanAp: {
      if (mlan_ap_radio_ == kWlanRadio2) {
        wlan_interface = kRadio2MlanAPInterface;
      } else {
        wlan_interface =  kRadio1MlanAPWithHomeStaInterface;
      }
      break;
    }

    case adk::connectivity::nsm::kNSMWiFiMlanAp:
    case adk::connectivity::nsm::kNSMEthernetHome_WiFiMlanAp: {
      if (mlan_ap_radio_ == kWlanRadio2) {
        wlan_interface = kRadio2MlanAPInterface;
      } else {
        wlan_interface = kRadio1MlanAPWithoutHomeStaInterface;
      }
      break;
    }

    default : {
      ADK_LOG_DEBUG("Wi-Fi-Control::GetCurrentApInterface() unhandled state: %d", nsm_state);
      return false;
    }
  }
  return true;
}

//  Set TSF mode file acess
void WiFiControl::Private::SetTSFModeFileAccess() {
  std::string cmd;

  // Provide read access to the WLAN TSF file
  cmd = "chmod a+r /sys/class/net/wlan*/tsf";
  if (!ExecuteSystem(cmd.c_str())) {
    ADK_LOG_ERROR("Wi-Fi-Control::executing command: %s  failed", cmd.c_str() );
  }
}

}  //  namespace wifi
}  //  namespace connectivity
}  //  namespace adk
