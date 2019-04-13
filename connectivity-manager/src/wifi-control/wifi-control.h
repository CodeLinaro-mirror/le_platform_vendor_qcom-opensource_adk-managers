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

#ifndef CONNECTIVITY_MANAGER_SRC_WIFI_CONTROL_WIFI_CONTROL_H_
#define CONNECTIVITY_MANAGER_SRC_WIFI_CONTROL_WIFI_CONTROL_H_

#include "adk/message-service/adk-message-service.h"
#include "connectivity-manager.h"
#include "connectivity-queue.h"
#include "wifi-scan.h"

using adk::msg::AdkMessage;
using adk::msg::AdkMessageService;

#include <memory>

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
  WiFiControl(AdkMessageService* message_service,
              std::shared_ptr<ConnectivityQueue<ConnectivityCommand>> queue);

  ~WiFiControl();

  /**
   * @brief Initialise the Wi-Fi control, start message listener thread.
   * @returns true if init is successful, else returns false.
   */
  bool Init();

  /**
   * @brief Shut down Wi-Fi control, wait for message listener thread to exit.
   */
  void Stop();

 private:
  /** Private data */
  class Private;
  std::unique_ptr<Private> data_;
};
}  // wifi
}  // namespace connectivity
}  // namespace adk
#endif  // CONNECTIVITY_MANAGER_SRC_WIFI_CONTROL_WIFI_CONTROL_H_
