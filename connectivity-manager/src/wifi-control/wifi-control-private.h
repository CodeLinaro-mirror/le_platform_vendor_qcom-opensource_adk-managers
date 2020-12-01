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

#ifndef CONNECTIVITY_MANAGER_SRC_WIFI_CONTROL_WIFI_CONTROL_PRIVATE_H_
#define CONNECTIVITY_MANAGER_SRC_WIFI_CONTROL_WIFI_CONTROL_PRIVATE_H_

#include "adk/message-service/adk-message-service.h"
#include "wifi-control.h"
#include "connectivity-manager.h"
#include "connectivity-queue.h"
#include "qcmap-control.h"
#include "utils/utils.h"
#include "network-state-machine/network-state-machine.h"
#include "wifi-scan.h"
#include "utils/timer.h"

#include <adk/config/config.h>
#include <memory>
#include <unordered_set>

using adk::config::Config;
using adk::msg::AdkMessage;
using adk::msg::AdkMessageService;

/**
 * @class WiFiControl
 * @brief Class containing the Wi-Fi control functionality.
 * Handles the ADK commands received over the message queue
 * from the connectivity manager and emits the appropriate status signals
 * on the ADK IPC bus.
 */
namespace adk {
namespace connectivity {
namespace wifi {

/**
 * We support up to 2 Wi-Fi radios on the platform
 */
enum WlanRadio {
  kWlanRadio1 = 1,
  kWlanRadio2 = 2
};

// Key Managment NONE
constexpr const char *kKeyMgmtNone = "NONE";

// Key Managment WPA-PSK
constexpr const char *kKeyMgmtWpaPsk = "WPA-PSK";

//  Private data structure for Wi-Fi Control
class WiFiControl::Private {
 public:
  Private(AdkMessageService *message_service)
      : message_service_(message_service)
      {}

  //  Connectivity Manager object for sending status signals
  AdkMessageService *message_service_;

  //  wifi_control message queue
  MessageQueue<ConnectivityMessage*> wifi_queue_;

  // Message listener thread for processing commands from the connectivity queue
  std::thread rx_thread_;


  //  QCMAP Control object
  std::unique_ptr<QCMAPControl> qcmap_control_;

  // Database config file handlers
  std::unique_ptr<Config> wifi_config_;
  std::unique_ptr<Config> device_config_;
  std::unique_ptr<Config> states_config_;
  std::unique_ptr<Config> ethernet_config_;

  // Flag to maintain Ethernet connection status
  bool ethernet_connected_;

  // Flag to maintain Wi-Fi STA connection status
  bool sta_connected_;

  // Store the current ADK message for extracting the parameters while processing
  // the message.
  // NOTE: as a new ADK message will overwrite the contents of this variable,
  // it shouldn't be used while handling events/messages from the lower layers
  // (QCMAP/Wi-Fi driver)
  adk::msg::AdkMessage adk_message_;

  // Network state machine handler
  std::shared_ptr<adk::connectivity::nsm::NetworkStateMachine> state_machine_;

  // Timer task handler for Wi-Fi control
  std::shared_ptr<Timer::Task> timer_task_;

  // WPS timeout
  int wps_timeout_ = 0;

  // Sources (clients) requested for low latency mode
  std::unordered_set<std::string> low_latency_sources_;

  // Dual radio platform
  bool dual_radio_enabled_;

  // WLAN radio for MLAN AP mode
  WlanRadio mlan_ap_radio_;

  // WLAN radio for MLAN STA mode
  WlanRadio mlan_sta_radio_;

  // Onboard-AP vendor E
  std::unordered_set<std::string> onboard_ap_vendor_ie_;

  // MLAN AP vendor IE
  std::unordered_set<std::string> mlan_ap_vendor_ie_;

  // Supported Key Managments
  std::unordered_set<std::string> supported_key_mgmts_ {
    kKeyMgmtNone,
    "WEP",
    kKeyMgmtWpaPsk,
    "WPA2-PSK",
    "WPA3"
  };

   /**
   * @fn IsLowLatencyRequested
   * @brief Check if low latency mode is requested
   * @returns True if low latency is requested, else false
   */
  inline bool IsLowLatencyRequested() const {
    return (!low_latency_sources_.empty());
  }

   /**
   * @fn InitStates
   * @brief Initialise the network state machine states
   * @returns None
   */
  void InitStates();

  /**
   * @fn ControlRXThread
   * @brief Wi-Fi control receive thread (for ADK-IPC messages)
   * @returns none
   */
  void ControlRXThread();

  /**
   * @fn PerformDisable
   * @brief Disable Wi-Fi by invoking QCMAP API
   * @param wlan_radio WLAN radio
   * @returns true if Wi-Fi is disabled, else returns false
   */
  bool PerformDisable(const WlanRadio wlan_radio);

  /**
   * @fn PerformDisableAP
   * @brief Disable AP mode by invoking QCMAP API
   * @param wlan_radio WLAN radio
   * @returns true if AP mode is disabled, else returns false
   */
  bool PerformDisableAP(const WlanRadio wlan_radio);

  /**
   * @fn PerformOnboarding
   * @brief Start Wi-Fi onboarding
   * @param wlan_radio Wi-Fi radio for Onboarding
   * @param enable_wps Enable WPS mode in Onboard AP
   * @returns true if Wi-Fi onboarding is started, else returns false
   */
  bool PerformOnboarding(const WlanRadio wlan_radio, bool wps_enable);

  /**
   * @fn StaConnectedIndWaitTimeout
   * @brief Timeout handler for Wi-Fi (STA mode) connection indication
   * @returns none
   */
  void StaConnectedIndWaitTimeout();


  /**
   * @fn WpsStaStatusUpdate
   * @brief Wps STA connection status Update
   * @returns none
   */
  void WpsStaStatusUpdate();


  /**
   * @fn OnboardingCompleteTimeout
   * @brief Timeout handler for Wi-Fi complete onboarding message
   * @returns none
   */
  void OnboardingCompleteTimeout();

  /**
   * @fn PerformSetHomeStaMode
   * @brief Set Wi-Fi STA (for home-AP)
   * @param wlan_radio Wi-Fi radio for home-AP connection
   * @returns True if Wi-Fi set mode and activate Wi-Fi is successful, else false
   */
  bool PerformSetHomeStaMode(const WlanRadio wlan_radio);

  /**
   * @fn PerformSetMlanApMode
   * @brief Set Wi-Fi in MLAN AP mode
   * @param wlan_radio Wi-Fi radio for MLAN AP mode
   * @returns True if Wi-Fi set mode and activate Wi-Fi is successful, else false
   */
  bool PerformSetMlanApMode(const WlanRadio wlan_radio);

  /**
   * @fn PerformSetHomeStaMlanApMode
   * @brief Set Wi-Fi in STA + MLAN AP mode
   * @param wlan_radio Wi-Fi radio for home-AP connection + MLAN AP
   * @returns True if Wi-Fi set mode and activate Wi-Fi is successful, else false
   */
  bool PerformSetHomeStaMlanApMode(const WlanRadio wlan_radio);

  /**
   * @fn StartStaReconnectToHomeAP
   * @brief Reconnect to home-AP (STA mode re-connection)
   * @param wlan_radio Wi-Fi radio for home-AP connection
   * @returns True if Wi-Fi re-connection is started successfully, else false
   */
  bool StartStaReconnectToHomeAP(const WlanRadio wlan_radio);

  /**
   * @fn PerformSetMlanSlaveMode
   * @brief Set MLAN slave mode for reconnection to MLAN AP
   * @param wlan_radio Wi-Fi radio for MLAN slave (STA) mode
   * @returns True if Wi-Fi re-connection is started successfully, else false
   */
  bool PerformSetMlanSlaveMode(const WlanRadio wlan_radio);

  /**
   * @fn PerformWaitingForOnboardCompleteMessage
   * @brief Start timer for waiting for onboard complete message
   * @returns None
   */
  void PerformWaitingForOnboardCompleteMessage();

  /**
   * @fn ResetControlTimer
   * @brief Reset Wi-Fi control timer
   * @returns None
   */
  void ResetControlTimer();

  /**
   * @fn SetEnableState
   * @brief Set Wi-Fi enable state in config file
   * @param state input state
   * @returns True if updating config file is successful, else returns false
   */
  bool SetEnableState(const bool state);

  /**
   * @fn SetOnboardState
   * @brief Set Wi-Fi onboarded state in config file
   * @param state input state
   * @returns True if updating config file is successful, else returns false
   */
  bool SetOnboardState(const bool state);

  /**
   * @fn UpdateOnboardAPConfig
   * @brief Set Wi-Fi onboard AP configuration in /etc/misc/wifi/ files
   * @param wps_enabled Enable WPS
   * @returns True if updating config file is successful, else returns false
   */
  bool UpdateOnboardAPConfig(const bool wps_enabled);

  /**
   * @fn UpdateMlanAPConfig
   * @brief Set Wi-Fi MLAN AP configuration in /etc/misc/wifi/ files
   * @param sta_mode Flag to indicate which Wi-Fi conf file
                     (sta_mode_hostpad.conf/hostpad.conf) needs to be updated
   * @returns True if updating config file is successful, else returns false
   */
  bool UpdateMlanAPConfig(bool sta_mode);

  /**
   * @fn UpdateMlanAPTxPower
   * @brief Update Wi-Fi Tx power for MLAN AP
   * @param wlan_interface Wi-Fi interface for setting the Tx power
   * @returns True if configuring Tx power is successful, else returns false
   */
  bool UpdateMlanAPTxPower(const std::string &wlan_interface);

  /**
   * @fn UpdateMlanAPTSFDriftAdjustment
   * @brief Disable/Enable TSF drift adjustment by Wi-Fi driver
   * @param wlan_interface Wi-Fi interface for changing the TSF drift adjustment
   * @returns True if configuring drift adjustment is successful, else returns false
   */
  bool UpdateMlanAPTSFDriftAdjustment(const std::string &wlan_interface);

  /**
   * @fn UpdateMlanAPDynamicParams
   * @brief Update dynamic parameters of MLAN AP from the input ADK-IPC message
   * @returns None
   */
  void UpdateMlanAPDynamicParams();

  /**
   * @fn SendEnableStatus
   * @brief Send Wi-Fi enable status message in ADK-IPC bus
   * @param status enable status in the message
   * @returns None
   */
  void SendEnableStatus(const bool status);

  /**
   * @fn SendBeaconVendorIEPayload
   * @brief Send beacon frame vendor IE payload in ADK message
   * @returns None
   */
  void SendBeaconVendorIEPayload();

  /**
   * @fn SendAddedBeaconVendorIEMessage
   * @brief Send beacon vendor IE added ADK message
   * @param status vendor IE added status in the message
   * @param payload vendor IE added in beacon frames
   * @returns None
   */
  void SendAddedBeaconVendorIEMessage(const bool status, const std::string &payload);

  /**
   * @fn SendRemovedBeaconVendorIEMessage
   * @brief Send beacon vendor IE removed ADK message
   * @param status vendor IE removed status in the message
   * @returns None
   */
  void SendRemovedBeaconVendorIEMessage(const bool status);

  /**
   * @fn SendDisableStatus
   * @brief Send Wi-Fi disable status message in ADK-IPC bus
   * @param status disable status in the message
   * @returns None
   */
  void SendDisableStatus(const bool status);

  /**
   * @fn SendConnectStatus
   * @brief Send Wi-Fi connect status message in ADK-IPC bus
   * @param status connection status in the message
   * @param ssid SSID (of remote-AP) of the Wi-Fi connection
   * @returns None
   */
  void SendConnectStatus(const bool status, const std::string &ssid, bool wpa_wps);

  /**
   * @fn SendConnectingStatus
   * @brief Send Wi-Fi connecting status message in ADK-IPC bus
   * @param ssid SSID (of remote-AP) of the Wi-Fi connection
   * @returns None
   */
  void SendConnectingStatus(const std::string &ssid);

   /**
   * @fn SendMlanOnboardingStatus
   * @brief Send Wi-Fi mlna onboarding status message in ADK-IPC bus
   * @param wps_sta_status WPS status
   * @returns None
   */
  void SendMlanOnboardingStatus(const std::string &wps_sta_status);

  /**
   * @fn SendOnboardingStatus
   * @brief Send Wi-Fi onboarding status message in ADK-IPC bus
   * @param status status in the message
   * @param wps_status WPS status
   * @returns None
   */
  void SendOnboardingStatus(const bool status, const std::string &wps_status = "Unknown");

  /**
   * @fn SendOnboardStatus
   * @brief Send Wi-Fi onboard status message in ADK-IPC bus
   * @param status status in the message
   * @param ssid SSID (of remote-AP) of the Wi-Fi connection
   * @returns None
   */
  void SendOnboardStatus(const bool status, const std::string &ssid);

  /**
   * @fn SendError
   * @brief Send Wi-Fi error message in ADK-IPC bus
   * @param message Error message
   * @returns None
   */
  void SendError(const std::string &message);

  /**
   * @fn SendScanResults
   * @brief Send Wi-Fi onboard status message in ADK-IPC bus
   * @param status status in the message
   * @param scanList Wi-Fi scan list
   * @returns None
   */
  void SendScanResults(const bool status,
                       const std::vector<ScanInfo> &scanList);

  /**
   * @fn SendEthernetConnected
   * @brief Send Ethernet connected status message in ADK-IPC bus
   * @returns None
   */
  void SendEthernetConnected();

  /**
   * @fn SendEthernetDisconnected
   * @brief Send Ethernet disconnected status message in ADK-IPC bus
   * @returns None
   */
  void SendEthernetDisconnected();

  /**
   * @fn SendLowLatencyModeEnabled
   * @brief Send Wi-Fi low latency mode enabled status message in ADK-IPC bus
   * @param status success/fail
   * @param mode Wi-Fi mode
   * @returns None
   */
  void SendLowLatencyModeEnabled(bool status, const std::string &mode);

  /**
   * @fn SendLowLatencyModeDisabled
   * @brief Send Wi-Fi low latency mode disabled status message in ADK-IPC bus
   * @param status success/fail
   * @param mode Wi-Fi mode
   * @returns None
   */
  void SendLowLatencyModeDisabled(bool status, const std::string &mode);

  /**
   * @fn SendNetworkInfo
   * @brief Send current network (Wi-Fi/Ethernet) info message into ADK-IPC bus
   * @returns None
   */
  void SendNetworkInfo();

  /**
   * @fn BackupHomeWPASupplicantConf
   * @brief Take a back-up of the wpa_supplicant conf file for home-AP connection
   * @returns None
   */
  bool BackupHomeWPASupplicantConf();

  /**
   * @fn RestoreHomeWPASupplicantConf
   * @brief Restore the backed-up wpa_supplicant conf file for home-AP connection
   * @returns None
   */
  bool RestoreHomeWPASupplicantConf();

  /**
   * @fn BackupMlanWPASupplicantConf
   * @brief Take a back-up of the wpa_supplicant conf file for MLAN connection
   * @param wlan_radio Wi-Fi radio for MLAN slave connection
   * @returns None
   */
  bool BackupMlanWPASupplicantConf(const WlanRadio wlan_radio);

  /**
   * @fn RestoreMlanWPASupplicantConf
   * @brief Restore the backed-up wpa_supplicant conf file for MLAN connection
   * @param wlan_radio Wi-Fi radio for MLAN slave connection
   * @returns None
   */
  bool RestoreMlanWPASupplicantConf(const WlanRadio wlan_radio);

  /**
   * @fn StaConnecting
   * @brief STA mode Connecting
   * @param wpa_wps wps true/false
   * @returns None
   */
  void StaConnecting(bool wpa_wps);

  /**
   * @fn StaConnectGetCommonParams
   * @brief Get the common parameters from a Wi-Fi connect ADK-IPC message
   * @param input_data Input ADK-IPC message
   * @param ssid Pointer to return the SSID from the ADK-IPC message
   * @param passphrase Pointer to return the password in the ADK-IPC message
   * @param key_mgmt Pointer to return the key_mgmt in the ADK-IPC message
   * @returns true if mandatory parameters are found, else returns false
   */
  bool StaConnectGetCommonParams(
      adk::msg::AdkMessage input_data, std::string *ssid,
      std::string *passphrase, std::string *key_mgmt);


  /**
   * @fn PerformEnableStaMode
   * @brief Enable Wi-Fi in STA mode
   * @param wlan_radio WLAN radio for STA connection
   * @returns true if connection is initiated successfully, else false
   */
  bool PerformEnableStaMode(const WlanRadio wlan_radio);

  /**
   * @fn StaConnect
   * @brief STA Connect
   * @param ssid SSID of the remote-AP
   * @param password Password of the remote-AP
   * @param connect_with_wps_router Flag for establishing a WPS connection
   * @param wlan_radio WLAN radio for STA connection
   * @param key_mgmt Encryption for STA connection
   * @returns true if connection is initiated successfully, else false
   */
  bool StaConnect(const std::string &ssid,
                  const std::string &password,
                  bool  connect_with_wps_router,
                  const WlanRadio wlan_radio,
                  const std::string &key_mgmt);

  /**
   * @fn SendMlanStartOnboardingStatus
   * @brief Send MLAN onboarding start message in ADK-IPC bus
   * @param status status of the onboarding start message
   * @param ssid SSID of the remote-AP for MLAN onboarding
   * @returns None
   */
  void SendMlanStartOnboardingStatus(const bool status,
                                     const std::string &ssid);

  /**
   * @fn SendMlanStopOnboardingStatus
   * @brief Send MLAN onboarding stop message in ADK-IPC bus
   * @param status status of the onboarding stop message
   * @returns None
   */
  void SendMlanStopOnboardingStatus(const bool status);

  /**
   * @fn SendMlanStartLeadStatus
   * @brief Send MLAN lead status in ADK-IPC bus
   * @param status status of the MLAN lead status message
   * @param mlan_ap_ssid MLAN AP SSID
   * @param mlan_ap_password MLAN AP password
   * @returns None
   */
  void SendMlanStartLeadStatus(const bool status,
                               const std::string &mlan_ap_ssid,
                               const std::string &mlan_ap_password);

  /**
   * @fn GetEnableState
   * @brief Get Wi-Fi enable state from the ADK config file
   * @param state Pointer to return the Wi-Fi enable state
   * @returns True if config file is read successfully, else returns false
   */
  bool GetEnableState(bool *state);

  /**
   * @fn GetOnboardState
   * @brief Get Wi-Fi onboarded state from the ADK config file
   * @param state Pointer to return the Wi-Fi onboarded state
   * @returns True if config file is read successfully, else returns false
   */
  bool GetOnboardState(bool *state);

  /**
   * @fn GetMlanAPCredentials
   * @brief Get Wi-Fi MLAN AP credentials from the ADK config file
   * @param ret_ssid Pointer to return the SSID of the MLAN AP
   * @param ret_password Pointer to return the password of the MLAN AP
   * @returns True if config file is read successfully, else returns false
   */
  bool GetMlanAPCredentials(std::string *ret_ssid,
                            std::string *ret_password);

  /**
   * @fn SendMlanAPGetCredentialsStatus
   * @brief Send Wi-Fi MLAN AP credentials in ADK-IPC bus
   * @param status status variable in the ADK-IPC message
   * @param mlan_ap_ssid MLAN AP SSID
   * @param mlan_ap_password MLAN AP password
   * @returns True if sending message is successful, else returns false
   */
  void SendMlanAPGetCredentialsStatus(const bool status,
                                      const std::string &mlan_ap_ssid,
                                      const std::string &mlan_ap_password);

  /**
   * @fn SendMlanStopStatus
   * @brief Send Wi-Fi MLAN stop status message in ADK-PC
   * @param status status variable in the ADK-IPC message
   * @returns None
   */
  void SendMlanStopStatus(const bool status);

  /**
   * @fn SendMlanStartSlaveStatus
   * @brief Send Wi-Fi MLAN start status message in ADK-PC
   * @param status status variable in the ADK-IPC message
   * @param ssid SSID of MLAN slave
   * @returns None
   */
  void SendMlanStartSlaveStatus(const bool status, const std::string &ssid);

  /**
   * @fn SendMlanStopSlaveStatus
   * @brief Send Wi-Fi MLAN stop slave status message in ADK-PC
   * @param status status variable in the ADK-IPC message
   * @returns None
   */
  void SendMlanStopSlaveStatus(const bool status);

  /**
   * @fn GetStaConnectionSSID
   * @brief Get the STA mode connection SSID (of remote-AP) from wpa_supplicant file
   * @param ssid_ptr Pointer to return the SSID
   * @returns true if SSID is read successfully from wpa_supplicant conf file
   */
  bool GetStaConnectionSSID(std::string *ssid_ptr);

  /**
   * @fn Activate
   * @brief Activate Wi-Fi after changing modes
   * @returns true if activate is successful, else returns false
   */
  bool Activate(void);

  /**
   * @fn SetMlanState
   * @brief Set MLAN state in ADK configuration file
   * @param state MLAN state value to be written
   * @returns true if updating config file is successful, else returns false
   */
  bool SetMlanState(const MlanState state);

  /**
   * @fn SetOnboardAPSSIDPrefix
   * @brief Set Onboard AP SSID prefix in ADK configuration file
   * @param ssid Onboard AP SSID prefix
   * @returns true if updating config file is successful, else returns false
   */
  bool SetOnboardAPSSIDPrefix(const std::string &ssid);

  /**
   * @fn SetMlanAPSSIDPrefix
   * @brief Set MLAN AP SSID prefix in ADK configuration file
   * @param ssid MLAN AP SSID prefix
   * @returns true if updating config file is successful, else returns false
   */
  bool SetMlanAPSSIDPrefix(const std::string &ssid);

  /**
   * @fn SetMlanAPACSEnable
   * @brief Set MLAN AP ACS enable flag ADK configuration file
   * @param enable_acs MLAN AP ACS enable flag
   * @returns true if updating config file is successful, else returns false
   */
  bool SetMlanAPACSEnable(const bool enable_acs);

  /**
   * @fn SetMlanAPExcludeDFS
   * @brief Set MLAN AP exclude DFS channels flag ADK configuration file
   * @param exclude_dfs_channels MLAN AP exclude DFS channels flag
   * @returns true if updating config file is successful, else returns false
   */
  bool SetMlanAPExcludeDFS(const bool exclude_dfs_channels);

  /**
   * @fn SetMlanAPChannelBandwidth
   * @brief Set MLAN AP VHT channel bandwidth ADK configuration file
   * @param channel_bandwidth MLAN AP VHT channel bandwidth flag
   * @returns true if updating config file is successful, else returns false
   */
  bool SetMlanAPChannelBandwidth(const int channel_bandwidth);

  /**
   * @fn GetMlanState
   * @brief Get MLAN state from ADK configuration file
   * @param state Ponter to return the MLAN state
   * @returns true if reading config file is successful, else returns false
   */
  bool GetMlanState(MlanState *state);

  /**
   * @fn BackupDefaultLANConfiguration
   * @brief Backup the default bridge interface network configuration
   * @returns true if backup is successful, else returns false
   */
  bool BackupDefaultLANConfiguration();

  /**
   * @fn RestoreDefaultLANConfiguration
   * @brief Restore the default bridge interface network configuration
   * @returns true if restore is successful, else returns false
   */
  bool RestoreDefaultLANConfiguration();

  /**
   * @fn UpdateMlanAPLANConfiguration
   * @brief Update MLAN AP LAN configuration by invoking QCMAP API
   * @returns true if updating network config is successful, else returns false
   */
  bool UpdateMlanAPLANConfiguration();

  /**
   * @fn GetMlanAPGatewayIPAddr
   * @brief Get MLAN AP gateway IP address from ADK config file
   * @ap_gateway_addr Pointer to return the IP address
   * @returns true if reading config is successful, else returns false
   */
  bool GetMlanAPGatewayIPAddr(std::string *ap_gateway_addr);

  /**
   * @fn GetMlanAPNetmask
   * @brief Get MLAN AP netmask address from ADK config file
   * @ap_netmask Pointer to return the netmask
   * @returns true if reading config is successful, else returns false
   */
  bool GetMlanAPNetmask(std::string *ap_netmask);

  /**
   * @fn GetMlanDHCPStartAddr
   * @brief Get MLAN DHCP start address from ADK config file
   * @ap_dhcp_start_addr Pointer to return the DHCP start address
   * @returns true if reading config is successful, else returns false
   */
  bool GetMlanDHCPStartAddr(std::string *ap_dhcp_start_addr);

  /**
   * @fn GetMlanDHCPEndAddr
   * @brief Get MLAN DHCP start address from ADK config file
   * @ap_dhcp_end_addr Pointer to return the DHCP end address
   * @returns true if reading config is successful, else returns false
   */
  bool GetMlanDHCPEndAddr(std::string *ap_dhcp_end_addr);

  /**
   * @fn GetMlanDHCPLeaseTime
   * @brief Get MLAN DHCP lease time from ADK config file
   * @ap_dhcp_lease_time Pointer to return the DHCP lease time
   * @returns true if reading config is successful, else returns false
   */
  bool GetMlanDHCPLeaseTime(int *ap_dhcp_lease_time);

    /**
   * @fn UpdateOnboardAPLANConfiguration
   * @brief Update Onboard AP LAN configuration by invoking QCMAP API
   * @returns true if updating network config is successful, else returns false
   */
  bool UpdateOnboardAPLANConfiguration();

  /**
   * @fn GetOnboardAPGatewayIPAddr
   * @brief Get Onboard AP gateway IP address from ADK config file
   * @ap_gateway_addr Pointer to return the IP address
   * @returns true if reading config is successful, else returns false
   */
  bool GetOnboardAPGatewayIPAddr(std::string *ap_gateway_addr);

  /**
   * @fn GetOnboardAPNetmask
   * @brief Get Onboard AP netmask address from ADK config file
   * @ap_netmask Pointer to return the netmask
   * @returns true if reading config is successful, else returns false
   */
  bool GetOnboardAPNetmask(std::string *ap_netmask);

  /**
   * @fn GetOnboardDHCPStartAddr
   * @brief Get Onboard DHCP start address from ADK config file
   * @ap_dhcp_start_addr Pointer to return the DHCP start address
   * @returns true if reading config is successful, else returns false
   */
  bool GetOnboardDHCPStartAddr(std::string *ap_dhcp_start_addr);

  /**
   * @fn GetOnboardDHCPEndAddr
   * @brief Get Onboard DHCP start address from ADK config file
   * @ap_dhcp_end_addr Pointer to return the DHCP end address
   * @returns true if reading config is successful, else returns false
   */
  bool GetOnboardDHCPEndAddr(std::string *ap_dhcp_end_addr);

  /**
   * @fn GetOnboardDHCPLeaseTime
   * @brief Get Onboard DHCP lease time from ADK config file
   * @ap_dhcp_lease_time Pointer to return the DHCP lease time
   * @returns true if reading config is successful, else returns false
   */
  bool GetOnboardDHCPLeaseTime(int *ap_dhcp_lease_time);

  /**
   * @fn IsOnboardAPEnabled
   * @brief Get Onboard AP enable configuration from ADK database file
   * @returns value of the config key value read
   */
  bool IsOnboardAPEnabled();

  /**
   * @fn UpdateWPASupplicantConfFile
   * @brief Update wpa_supplicant conf file with the input parameters
   * @ssid SSID (of remote-AP) value to be written into wpa_supplicant_conf file
   * @password Password (of remote-AP) value to be written into wpa_supplicant_conf file
   * @wlan_radio WLAN radio for applying the wpa_supplicant conf file
   * @key_mgmt to be written into the wpa_supplicant conf file
   * @returns true if updating is successful, else returns false
   */
  bool UpdateWPASupplicantConfFile(const std::string &ssid,
                                   const std::string &password,
                                   const WlanRadio wlan_radio,
                                   const std::string &key_mgmt);

  /**
   * @fn EscapeForShell
   * @brief Remove special\escape characters for system cmd execution
   * @param user_input Input string for processing (removing the special characters)
   * @returns None
   */
  void EscapeForShell(std::string &user_input);

  /**
   * @fn Onboarded
   * @brief Get the onboarded (Wi-Fi STA connected to home-AP) state
   * @returns True if onboarded, else returns false
   */
  bool Onboarded();

  /**
   * @fn MlanLeadEnabled
   * @brief Get the MLAN AP enabled state
   * @returns True if MLAN AP is enabled, else returns false
   */
  bool MlanLeadEnabled();

  /**
   * @fn MlanSlaveEnabled
   * @brief Get the MLAN slave enabled state
   * @returns True if MLAN slave is enabled, else returns false
   */
  bool MlanSlaveEnabled();

  /**
   * @fn Enabled
   * @brief Get the Wi-Fi enabled state
   * @returns True if Wi-Fi is enabled, else returns false
   */
  bool Enabled();

  /**
   * @fn GetIPAddress
   * @brief Get IP address for the input interface
   * @conn_interface Interface
   * @returns IP address
   */
  std::string GetIPAddress(const std::string &conn_interface);

  /**
   * @fn GetMacAddress
   * @brief Get MAC address for the input interface
   * @conn_interface Interface
   * @returns MAC address
   */
  std::string GetMacAddress(const std::string &conn_interface);

  /**
   * @fn GetStaConnectedSSID
   * @brief Get the SSID of AP to which the device STA mode is connected
   * @returns SSID
   */
  std::string GetStaConnectedSSID();

  /**
   * @fn GetVendorIEPayload
   * @brief Get vendor IE payloads from beacon frames
   * @vendor_ie pointer to pass vendor IE
   * @returns true if getting vendor IEs are successful, else return fail
   */
  bool GetVendorIEPayload(std::vector<std::string> *vendor_ie_payload);

  /**
   * @fn GetStaConnectedBSSID
   * @brief Get the BSSID of AP to which the device STA mode is connected
   * @returns BSSID
   */
  std::string GetStaConnectedBSSID();

  /**
   * @fn GetStaConnectedFrequency
   * @brief Get the channel frequency of the STA mode connection
   * @returns frequency in MHz
   */
  int GetStaConnectedFrequency();

  /**
   * @fn GetStaConnectedRSSI
   * @brief Get the RSSI of the STA mode connection
   * @conn_interface Interface
   * @returns RSSI in dBm
   */
  int GetStaConnectedRSSI(const std::string &conn_interface);

  /**
   * @fn GetStaConnectedEncryption
   * @brief Get the Encryption in AP to which the device STA mode is connected
   * @returns Encryption in "key_mgmt(group cipher)" format
   */
  std::string GetStaConnectedEncryption();

  /**
   * @fn GetAPModeFrequency
   * @brief Get the device AP mode frequency for the input interface
   * @conn_interface Interface
   * @returns frequency in MHz
   */
  int GetAPModeFrequency(const std::string &conn_interface);

  /**
   * @fn GetAPModeSSID
   * @brief Get the device AP mode SSID for the input interface
   * @conn_interface Interface
   * @returns SSID
   */
  std::string GetAPModeSSID(const std::string &conn_interface);

  /**
   * @fn GetAPModeBSSID
   * @brief Get the device AP mode BSSID for the input interface
   * @conn_interface Interface
   * @returns BSSID
   */
  std::string GetAPModeBSSID(const std::string &conn_interface);

  /**
   * @fn GenerateRandomPassword
   * @brief Generate a new random Password.
   */
  void GenerateRandomPassword(std::string &password);

  /**
   * @fn UpdateMLANPassword
   * @brief Update the new MLAN password in the config database
   * @returns True if updating the new password succeeded, else false.
   */
  bool UpdateMLANPassword(std::string &password);

  /**
   * @fn ChangeLowLatencyMode
   * @brief Change (enable/disable) low latency mode
   * @param enable Enable/disable low latency mode
   * @returns None.
   */
  void ChangeLowLatencyMode(bool enable);

  /**
   * @fn StaChangeLowLatencyMode
   * @brief Change low latency mode in STA mode interface
   * @param enable Enable/disable low latency mode
   * @param wlan_interface WLAN STA mode interface
   * @returns None.
   */
  void StaChangeLowLatencyMode(bool enable, const std::string &wlan_interface);

  /**
   * @fn ApChangeLowLatencyMode
   * @brief Change low latency mode in AP mode interface
   * @param enable Enable/disable low latency mode
   * @param interface WLAN AP mode interface
   * @returns None.
   */
  void ApChangeLowLatencyMode(bool enable, const std::string &wlan_interface);

  /**
   * @fn GetCurrentStaInterface
   * @brief Get the current STA mode wlan interface
   * @param wlan_interface WLAN interface to be returned
   * @returns True if there's a valid STA mode interface, else returns false.
   */
  bool GetCurrentStaInterface(std::string &wlan_interface);

  /**
   * @fn GetCurrentApInterface
   * @brief Get the current AP mode wlan interface
   * @param wlan_interface WLAN interface to be returned
   * @returns True if there's a valid AP mode interface, else returns false.
   */
  bool GetCurrentApInterface(std::string &wlan_interface);

  /**
   * @fn SetTSFModeFileAccess
   * @brief Set TSF mode file access
   * @returns None
   */
  void SetTSFModeFileAccess();

  /**
   * @fn WpsOnboardStatusUpdate
   * @brief WPS Onboard Status check
   * @returns None
   */
  void WpsOnboardStatusUpdate();

  /**
   * @fn GetWpsStatus
   * @brief Get WPS Status
   * @returns status
   */
  std::string GetWpsStatus();

  /**
   * @fn GetWpsStaStatus
   * @brief Get WPA Status
   * @returns status
   */
  std::string GetWpsStaStatus();

};

}  // wifi
}  // namespace connectivity
}  // namespace adk
#endif  // CONNECTIVITY_MANAGER_SRC_WIFI_CONTROL_WIFI_CONTROL_PRIVATE_H_
