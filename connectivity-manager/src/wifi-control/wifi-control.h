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

#ifndef CONNECTIVITY_MANAGER_SRC_WIFI_CONTROL_WIFI_CONTROL_H_
#define CONNECTIVITY_MANAGER_SRC_WIFI_CONTROL_WIFI_CONTROL_H_

#include "adk/message-service/adk-message-service.h"
#include "connectivity-manager.h"
#include "connectivity-queue.h"
#include "wifi-scan.h"

#include <memory>

using adk::msg::AdkMessage;
using adk::msg::AdkMessageService;

// Forward declare the network-state-machine-class to avoid circular dependency
namespace adk {
namespace connectivity {
namespace nsm {
struct NetworkStateMachine;
} // adk
} // connectivity
} // nsm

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
class WiFiControl {
 public:
  WiFiControl();
  WiFiControl(AdkMessageService* message_service);

  ~WiFiControl();

  /**
   * @fn Init
   * @brief Initialise the Wi-Fi control, start message listener thread.
   * @param state_machine network state machine object pointer.
   * @returns true if init is successful, else returns false.
   */
  bool Init(const std::shared_ptr<adk::connectivity::nsm::NetworkStateMachine> &state_machine);

  /**
   * @fn Exit
   * @brief Exit Wi-Fi control
   */
  void Exit();

  /**
   * @fn InsertMessage
   * @brief Insert a message to be processed by the wifi-control module
   */
  void InsertMessage(ConnectivityMessage*message);

  enum {
    MLAN_NOT_ACTIVE = 0,
    MLAN_LEAD       = 1,
    MLAN_SLAVE      = 2
  };

  typedef int MlanState;

  /**
   * @fn Disable
   * @brief Disable Wi-Fi in the device
   * @returns None
   */
  void Disable();

  /**
   * @fn Stop
   * @brief Stop Wi-Fi activities
   * @returns None
   */
  void Stop();

  /**
   * @fn EnableInOnboardMode
   * @brief Enable Wi-Fi in onboarding mode
   * @returns None
   */
  void EnableInOnboardMode();

  /**
   * @fn Scan
   * @brief Scan for neighbouring APs
   * @returns None
   */
  void Scan();

  /**
   * @fn Connect
   * @brief Connect Wi-Fi in STA mode
   * @returns None
   */
  void Connect();

  /**
   * @fn CompleteOnboarding
   * @brief Complete Wi-Fi onboarding
   * @returns None
   */
  void CompleteOnboarding();

  /**
   * @fn SendMlanOnboardingStatus
   * @brief Send MLAN onboarding status
   * @returns None
   */
  void SendMlanOnboardingStatus();

  /**
   * @fn SendEnabledStatus
   * @brief Send Wi-Fi enabled status
   * @param enabled Enabled status
   * @returns None
   */
  void SendEnabledStatus(bool enabled);

  /**
   * @fn SendDisabledStatus
   * @brief Send Wi-Fi disabled status
   * @param disabled Disabled status
   * @returns None
   */
  void SendDisabledStatus(bool disabled);

  /**
   * @fn StartWaitingForOnboardCompleteMessage
   * @brief Start Onboarding complete message
   * @returns None
   */
  void StartWaitingForOnboardCompleteMessage();

  /**
   * @fn StaReconnectToHomeAP
   * @brief Reconnect with home-AP
   * @returns None
   */
  void StaReconnectToHomeAP();

  /**
   * @fn SetEnableInConfig
   * @brief Set the enable bit in configuration
   * @returns None
   */
  void SetEnableInConfig();

  /**
   * @fn EnableInMlanApMode
   * @brief Enable Wi-Fi in MLAN AP mode
   * @returns None
   */
  void EnableInMlanApMode();

  /**
   * @fn EnableInHomeStaMlanApMode
   * @brief Enable Wi-Fi in STA (home-AP) + MLAN AP mode
   * @returns None
   */
  void EnableInHomeStaMlanApMode();

  /**
   * @fn EnableMlanApModeOnHomeStaOnboardingCompletion
   * @brief Enable Wi-Fi MLAN AP mode on home-STA onboarding completion
   * @returns None
   */
  void EnableMlanApModeOnHomeStaOnboardingCompletion();

  /**
   * @fn EnableInHomeStaMode
   * @brief Enable Wi-Fi in STA mode for connecting to home-AP
   * @returns None
   */
  void EnableInHomeStaMode();

  /**
   * @fn EnableInMlanStaMode
   * @brief Enable Wi-Fi in MLAN STA mode for connecting to MLAN AP
   * @returns None
   */
  void EnableInMlanStaMode();

  /**
   * @fn EnableInStaMode
   * @brief Enable Wi-Fi in STA mode for establishing connection with a remote AP later on (typically used for MLAN onboarding)
   * @returns None
   */
  void EnableInStaMode();

  /**
   * @fn ConnectHomeStaMlanApMode
   * @brief Connect STA mode (for home-AP connection) when MLAN AP is also enabled
   * @returns None
   */
  void ConnectHomeStaMlanApMode();

  /**
   * @fn DisconnectHomeStaMlanApMode
   * @brief Disconnect STA mode (for home-AP connection) when MLAN AP is also enabled
   * @returns None
   */
  void DisconnectHomeStaMlanApMode();

  /**
   * @fn StopMlanLeadInHomeStaMode
   * @brief Stop MLAN lead in home-STA mode
   * @returns None
   */
  void StopMlanLeadInHomeStaMode();

  /**
   * @fn StopMlanOnboarding
   * @brief Stop MLAN onboardng
   * @returns None
   */
  void StopMlanOnboarding();

  /**
   * @fn SendBeaconVendorIEPayload
   * @brief Read and send vendor IE payloads from beacon frames
   * @returns None
   */
  void SendBeaconVendorIEPayload();

  /**
   * @fn StopMlan
   * @brief Stop MLAN mode
   * @returns None
   */
  void StopMlan();

  /**
   * @fn StartMlanSlave
   * @brief Start MLAN slave mode
   * @returns None
   */
  void StartMlanSlave();

  /**
   * @fn StartMlanLead
   * @brief Start MLAN lead mode in AP mode
   * @returns None
   */
  void StartMlanLead();

  /**
   * @fn StartHomeStaMlanLead
   * @brief Start STA (home-AP connection) + MLAN lead mode in AP mode
   * @returns None
   */
  void StartHomeStaMlanLead();

  /**
   * @fn SetMlanSlaveConnected
   * @brief Set MLAN slave connected
   * @returns None
   */
  void SetMlanSlaveConnected();

  /**
   * @fn SendMlanLeadStaus
   * @brief Send the current MLAN lead state
   * @returns None
   */
  void SendMlanLeadStaus();

  /**
   * @fn ResetMlanState
   * @brief Reset MLAN state
   * @returns None
   */
  void ResetMlanState();

  /**
   * @fn StartMlanOnboarding
   * @brief Start MLAN onboarding
   * @returns None
   */
  void StartMlanOnboarding();

  /**
   * @fn StartMlanLeadWithRadioReconfig
   * @brief Start MLAN lead with reconfiguring Wi-Fi radio
   * @returns None
   */
  void StartMlanLeadWithRadioReconfig();

  /**
   * @fn SendNetworkInfo
   * @brief Send network info
   * @returns None
   */
  void SendNetworkInfo();

  /**
   * @fn SendErrorMessage
   * @brief send error ADK IPC message
   * @returns None
   */
  void SendErrorMessage(int unhandled_event);

  /**
   * @fn IsEnabled
   * @brief Get Wi-Fi enabled status
   * @returns true if Wi-Fi is enabled, else returns false
   */
  bool IsEnabled();

  /**
   * @fn IsOnboarded
   * @brief Get Wi-Fi onboarded status
   * @returns true if Wi-Fi is onboarded, else returns false
   */
  bool IsOnboarded();

  /**
   * @fn IsMlanLeadEnabled
   * @brief Get Wi-Fi MLAN lead status
   * @returns true if Wi-Fi MLAN lead is enabled, else returns false
   */
  bool IsMlanLeadEnabled();

  /**
   * @fn IsWiFiStaConnected
   * @brief Get Wi-Fi STA mode connected status
   * @returns true if Wi-Fi STA mode is connected, else returns false
   */
  bool IsWiFiStaConnected();

  /**
   * @fn IsMlanSlaveEnabled
   * @brief Get Wi-Fi MLAN slave status
   * @returns true if Wi-Fi MLAN slave is enabled, else returns false
   */
  bool IsMlanSlaveEnabled();

  /**
   * @fn IsEthernetUp
   * @brief Get Ethernet connection status
   * @returns true if Ethernet is connected, else returns false
   */
  bool IsEthernetUp();

 private:
  /** Private data */
  class Private;
  std::unique_ptr<Private> data_;
};
}  // wifi
}  // namespace connectivity
}  // namespace adk
#endif  // CONNECTIVITY_MANAGER_SRC_WIFI_CONTROL_WIFI_CONTROL_H_
