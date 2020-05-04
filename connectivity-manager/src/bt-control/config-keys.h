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

#ifndef CONNECTIVITY_MANAGER_SRC_BT_CONTROL_CONFIG_KEYS_H_
#define CONNECTIVITY_MANAGER_SRC_BT_CONTROL_CONFIG_KEYS_H_
/** @file
  * @brief Config definition file
  * @details This file contains the configuration keys for the connectivity manager application*/

/** @brief adk namespace*/
namespace adk {

/** @brief Namespace for the Connectivity Manager*/
namespace Connectivity {

/** @addtogroup adk_config_def
  * @{ */

/** @brief Configuration keys for the Connectivity Manager*/
namespace keys {

/** @brief Configuration keys for the bt*/
namespace bt {

/** @brief Enable Bluetooth*/
const char* kBTEnable = "connectivity.bt.enable";
/** @brief Attempt to connect with the previously paired devices automatically
 *  when BT is enabled*/
const char* kBTAutoConnect = "connectivity.bt.auto_connect";
/** @brief Name of the BT device*/
const char* kBTDeviceName = "connectivity.bt.device_name";
/** @brief The device is in discoverable mode for the time specified (in seconds)
 * after BT enable*/
const char* kBTDiscoverableTimeOut = "connectivity.bt.discoverable_timeout";
/** @brief Last connected profile UUID */
const char* kBTLastConnectedProfileUUID= "connectivity.states.bt_last_connected_profile_uuid";
/** @brief Last connected peer device BT address*/
const char* kBTLastConnectedPeerDevice = "connectivity.states.bt_last_connected_peer_device";
/** @brief A2DP split mode*/
const char* kBTA2DPSplitMode = "connectivity.bt.split_mode";
/** @brief Enable automatic reconnect on link loss*/
const char* kBTLinkLossReconnect = "connectivity.bt_reconnect_on_link_loss";
/** @brief Retry count for link loss automatic reconnect*/
const char* kBTLinkLossReconnectRetryAttempts = "connectivity.bt_num_of_reconnect_attempts";
/** @brief Time, in milliseconds, between link loss reconnect attempts */
const char* kBTLinkLossReconnectAttemptPeriod = "connectivity.bt_reconnect_attempt_period";
/** @brief If the remote peer supports both source and sink, should we connect to Sink or Source*/
const char* kBTPreferA2DPSink = "connectivity.bt.prefer_a2dp_sink";
/** @brief Re-enable BT if the org.bluez service gets restarted*/
const char* kBTAutoReEnable = "connectivity.bt.auto_re_enable";

}  // namespace bt
}  // namespace keys
/**  @} adk_config_def*/
}  // namespace Connectivity
}  // namespace adk

#endif  // CONNECTIVITY_MANAGER_SRC_BT_CONTROL_CONFIG_KEYS_H_
