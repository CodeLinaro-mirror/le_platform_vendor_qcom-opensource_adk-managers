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

#ifndef CONNECTIVITY_MANAGER_SRC_COEX_CONTROL_COEX_CONTROL_H_
#define CONNECTIVITY_MANAGER_SRC_COEX_CONTROL_COEX_CONTROL_H_

#include "adk/message-service/adk-message-service.h"
#include "bt-control/bt-control.h"
#include "connectivity-manager.h"
#include "connectivity-queue.h"

using adk::msg::AdkMessage;
using adk::msg::AdkMessageService;

#include <memory>

#define AFH_MAP_SIZE 10

/**
 * @class CoexControl
 * @brief Class containing the Coex control functionality.
 * Handles the ADK commands received over the message queue
 * from the connectivity manager and emits the appropriate status signals
 * on the ADK IPC bus.
 */
namespace adk {
namespace connectivity {
namespace coex {
class CoexControl {
 public:
  CoexControl(AdkMessageService* connectivity,
              std::shared_ptr<ConnectivityQueue<ConnectivityCommand>> queue,
              std::shared_ptr<adk::connectivity::bluetooth::BTControl> bt);

  ~CoexControl();

  /*
   * @brief Initialise the Wi-Fi control.
   * @returns true if init is successful, else returns false.
   */
  bool Init();

  /*
   * @brief Shut down coex control, wait for message listener thread to exit.
   */
  void Stop();

 private:
  /** Private data */

  /*
   * AFH Host Channel Classification 10 Bytes - map (array of 10)
   * This contains 80 1-bit fields.
   * The nth such field (range 0 to 78) contains the value for BT channel n:
   * 0: channel n is bad
   * 1: channel n is unknown
   * Least significant bit (LSB) - represents channel 0
   */
  struct Afh_Map {
    uint8_t afhMap[AFH_MAP_SIZE];
    uint8_t wifi_afhMap[AFH_MAP_SIZE];
    uint8_t zigbee_afhMap[AFH_MAP_SIZE];
  };
  Afh_Map map;

  class Private;
  std::unique_ptr<Private> data_;
};
}  // coex
}  // namespace connectivity
}  // namespace adk
#endif  // CONNECTIVITY_MANAGER_SRC_COEX_CONTROL_COEX_CONTROL_H_
