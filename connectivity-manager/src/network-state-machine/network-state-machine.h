/*
Copyright (c) 2019, The Linux Foundation. All rights reserved.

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

#ifndef CONNECTIVITY_MANAGER_SRC_NETWORK_STATE_MACHINE_H_
#define CONNECTIVITY_MANAGER_SRC_NETWORK_STATE_MACHINE_H_

#include "wifi-control/wifi-control.h"

#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDOUT
#define ADK_LOG_LEVEL adk_log_level::DEBUG
#include "adk/log.h"

namespace adk {
namespace connectivity {
namespace nsm {

/**
 * Network state event identifiers
 */
enum NetworkStateEventID {
  kNSMWiFiEnableEventID,
  kNSMWiFiDisableEventID,
  kNSMWiFiConnectedEventID,
  kNSMWiFiScanEventID,
  kNSMWiFiConnectEventID,
  kNSMWiFiOnboardEventID,
  kNSMWiFiConnectionTimedoutEventID,
  kNSMWiFiCompleteOnboardingEventID,
  kNSMWiFiMlanLeadEnabledEventID,
  kNSMWiFiMlanStartSlaveEventID,
  kNSMWiFiMlanOnboardingStartEventID,
  kNSMWiFiMlanOnboardingStopEventID,
  kNSMWiFiMlanStopEventID,
  kNSMWiFiMlanStartLeadEventID,
  kNSMEthernetConnectedEventID,
  kNSMEthernetDisconnectedEventID
};

/**
 * Network states
 */
enum NetworkState {
  kNSMInit,
  kNSMWiFiDisabled,
  kNSMWiFiOnboarding,
  kNSMWiFiHomeSta,
  kNSMWiFiHomeSta_WiFiMlanAp,
  kNSMWiFiMlanOnboarding,
  kNSMWiFiMlanSta,
  kNSMEthernetHome,
  kNSMEthernetHome_WiFiMlanAp,
  kNSMWiFiMlanAp
};

// Forward declare NetworkStateMachineFront structure
struct NetworkStateMachineFront;

/**
 * @struct NetworkStateMachine
 * @brief Structure containing the NetworkStateMachine functionality.
 */
class NetworkStateMachine   {
  public:
    NetworkStateMachine(std::shared_ptr<adk::connectivity::wifi::WiFiControl> wifi_control);
   ~NetworkStateMachine();

  /* @fn ProcessEvent
   * @brief Process NSM event by inovking Boost MSM
   * @param nsm_event input event
   * @return none
   */
   void ProcessEvent(NetworkStateEventID nsm_event);

   /* @fn GetCurrentState
    * @brief Get current NSM state
    * @return state
    */
   NetworkState GetCurrentState();

  private:
    std::unique_ptr<adk::connectivity::nsm::NetworkStateMachineFront> nsm_front_;
};

}  //  namespace nsm
}  //  namespace connectivity
}  //  namespace adk

#endif  // CONNECTIVITY_MANAGER_SRC_NETWORK_STATE_MACHINE_H_
