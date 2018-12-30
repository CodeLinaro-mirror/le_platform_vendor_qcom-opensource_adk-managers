/*
 * Copyright (c) 2018, The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 *       copyright notice, this list of conditions and the following
 *       disclaimer in the documentation and/or other materials provided
 *       with the distribution.
 *     * Neither the name of The Linux Foundation nor the names of its
 *       contributors may be used to endorse or promote products derived
 *       from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 * IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#ifndef CONNECTIVITY_MANAGER_SRC_ZIGBEE_CONTROL_CONFIG_KEYS_H_
#define CONNECTIVITY_MANAGER_SRC_ZIGBEE_CONTROL_CONFIG_KEYS_H_
/** @file
  * @brief Config definition file
  * @details This file contains the configuration keys for the application*/

/** @brief adk namespace*/
namespace adk {

/** @brief Namespace for the Connectivity Manager*/
namespace connectivity {

/** @addtogroup adk_config_def
  * @{ */

/** @brief Configuration keys for the Connectivity Manager*/
namespace keys {

/** @brief Configuration keys for zigbee*/
namespace zigbee {

/** @brief Enable Zigbee*/
const char* kZigbeeEnable = "connectivity.zigbee.enable";

/** @brief 32 bit channel mask for which channels to form network on*/
const char* kZigbeeChannelmask = "connectivity.zigbee.channelmask";

/** @brief Temperature step in 0.1c for increase and decrease temperature messages*/
const char* kZigbeeTemperatureStep = "connectivity.zigbee.temperature_step";

/** @brief Is there persistent data available for zigbee*/
const char* kZigbeePersistDataAvailable = "connectivity.zigbee.persist_data_available";

/** @brief The file path for the zigbee persistent data*/
const char* kZigbeePersistDataFilePath = "connectivity.zigbee.persist_data_file_path";

const char* kZigbeePersistGroupsCount = "connectivity.zigbee.persist_groups.count";

const char* kZigbeePersistGroups = "connectivity.zigbee.persist_groups";

const char* kZigbeePersistGroupsSubName = "name";

const char* kZigbeePersistGroupsSubId = "id";



const char* kZigbeePersistDevicesCount = "connectivity.zigbee.persist_devices.count";

const char* kZigbeePersistDevices = "connectivity.zigbee.persist_devices";

const char* kZigbeePersistDevicesSubName = "name";

const char* kZigbeePersistDevicesSubAddress = "address";

const char* kZigbeePersistDevicesSubLongAddress = "long_address";




}  // namespace zigbee
/**  @} adk_config_def*/
}  // namespace keys
}  // namespace connectivity
}  // namespace adk
#endif  // CONNECTIVITY_MANAGER_SRC_ZIGBEE_CONTROL_CONFIG_KEYS_H_
