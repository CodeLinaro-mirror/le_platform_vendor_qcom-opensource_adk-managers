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

#ifndef CONNECTIVITY_MANAGER_SRC_CONNECTIVITY_MANAGER_H_
#define CONNECTIVITY_MANAGER_SRC_CONNECTIVITY_MANAGER_H_

#include <memory>
#include "utils/utils.h"

/**
 * @class ConnectivityManager
 * @brief Class containing the main connectivity manager functionality.
 * Provides a configurable interface between the ADK IPC bus and lower level
 * libraries/buses in order to control Bluetooth, WiFi and Zigbee and manage
 * connections with various devices that support these protocols.
 * Handles commands from the ADK IPC bus and emits the appropriate status
 * signals back to the ADK IPC bus, via the adk-message-service.
 */
namespace adk {
class ConnectivityManager {
 public:
  ConnectivityManager();
  virtual ~ConnectivityManager();

  /**
   * @brief Start signal listeners and initiate control of wireless adapters.
   * @returns Status of starting listeners.
   */
  bool Start();

  /**
   * @brief Stop signal listeners and de-initialise wireless adapter control.
   */
  void Stop();

 private:
  /** Private data */
  struct Private;
  std::unique_ptr<Private> data_;
};
}  // namespace adk

#endif  // CONNECTIVITY_MANAGER_SRC_CONNECTIVITY_MANAGER_H_
