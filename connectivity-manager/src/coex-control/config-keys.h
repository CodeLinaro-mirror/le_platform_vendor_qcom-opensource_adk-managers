/*
Copyright (c) 2019, The Linux Foundation. All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted (subject to the limitations in the
disclaimer below) provided that the following conditions are met:

   * Redistributions of source code must retain the above copyright
     notice, this list of conditions and the following disclaimer.

   * Redistributions in binary form must reproduce the above
     copyright notice, this list of conditions and the following
     disclaimer in the documentation and/or other materials provided
     with the distribution.

   * Neither the name of The Linux Foundation nor the names of its
     contributors may be used to endorse or promote products derived
     from this software without specific prior written permission.

NO EXPRESS OR IMPLIED LICENSES TO ANY PARTY'S PATENT RIGHTS ARE
GRANTED BY THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT
HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED
WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR
ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE
GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER
IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#ifndef CONNECTIVITY_MANAGER_SRC_COEX_CONTROL_CONFIG_KEYS_H_
#define CONNECTIVITY_MANAGER_SRC_COEX_CONTROL_CONFIG_KEYS_H_
/** @file
  * @brief Config definition file
  * @details This file contains the configuration keys for the coex connectivity
 * manager application*/

/** @brief adk namespace*/
namespace adk {

/** @brief Namespace for the Connectivity Manager*/
namespace Connectivity {

/** @addtogroup adk_config_def
  * @{ */

/** @brief Configuration keys for the Connectivity Manager*/
namespace keys {

/** @brief Configuration keys for Coex*/
namespace coex {

/** @brief Configuration keys for BT coex AFH Mapping: BT channel avoidance
*   bandwidth (in MHz) to reduce interference with ZigBee\Wi-Fi
*   connected channel
**/
const char* kBtCoexZigbeeChannelAvoidance =
    "connectivity.coex.bt_coex_zigbee_channel_avoidance_bandwidth";
const char* kBtCoexWifiChannelAvoidance =
    "connectivity.coex.bt_coex_wifi_channel_avoidance_bandwidth";

}  // namespace coex
}  // namespace keys
/**  @} adk_config_def*/
}  // namespace Connectivity
}  // namespace adk

#endif  // CONNECTIVITY_MANAGER_SRC_COEX_CONTROL_CONFIG_KEYS_H_
