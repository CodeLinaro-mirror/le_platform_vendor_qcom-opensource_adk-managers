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

#ifndef CONNECTIVITY_MANAGER_SRC_UTILS_UTILS_H_
#define CONNECTIVITY_MANAGER_SRC_UTILS_UTILS_H_

#include <string>
#include <vector>

namespace adk {
namespace connectivity {
// main function
const std::string kWakelockMain = "adk.connectivity-manager.main";

// Bluetooth thread
const std::string kWakelockBt  = "adk.connectivity-manager.bt_thread";

// Wifi thread and the qcmap interface
const std::string kWakelockWifi = "adk.connectivity-manager.wifi_thread";
const std::string kWakelockQcmap = "adk.connectivity-manager.qcmap";

// Zigbee thread and the qapi
const std::string kWakelockZigbee = "adk.connectivity-manager.zigbee_thread";
const std::string kWakelockQapi = "adk.connectivity-manager.qapi";

//Declaring UNUSED for warning free compilation for unused variables in callbacks
#ifdef __GNUC__
#define UNUSED(x) UNUSED_##x __attribute__((__unused__))
#else
#define UNUSED(x) UNUSED_##x
#endif

}	// namespace connectivity
}	// namespace adk

void CleanStringForShell(std::string *str);
bool ExecuteSystem(const char *cmd);

/** @fn ExecuteSystemReturn
 *  @brief Run system command and return the result
 *  @param cmd - System Command to run
 *  @return outcome\result of executed command
 */
std::string ExecuteSystemReturn(const char *cmd);


/** @fn ExecuteWiFiDriverCmd
 *  @brief Execute the input Wi-Fi driver command and return the output string on successful execution
 *  @param cmd - command to run
 *  @param cmd_return - command return string (if successfully executed)
 *  @return True if command executed successfully, else returns False
 */
bool ExecuteWiFiDriverCmd(const std::string cmd, std::string &cmd_return);

/** @fn ExecuteWiFiDriverCmd
 *  @brief Execute the input Wi-Fi driver command
 *  @param cmd - command to run
 *  @return True if command executed successfully, else returns False
 */
bool ExecuteWiFiDriverCmd(const std::string cmd);

#endif  //  CONNECTIVITY_MANAGER_SRC_UTILS_UTILS_H_
