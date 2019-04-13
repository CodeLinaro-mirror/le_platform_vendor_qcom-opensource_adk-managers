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

#ifndef CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BT_CONTROL_H_
#define CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BT_CONTROL_H_

#include "connectivity-manager.h"
#include "connectivity-queue.h"

#include "bluezadapterclient.h"
#include "bluezdeviceclient.h"

#include <memory>
#include "adk/message-service/adk-message-service.h"

using adk::msg::AdkMessage;
using adk::msg::AdkMessageService;

/** @file bt-control.h */

/**
  * @class BTControl
  *
  * @brief BTControl is a class which provides functionalities for controlling
  * BT.
  *
  * The BTControl class handles BT control ADK-IPC messages for
  * enabling/disabling BT in the platform, scan/pair/connect/disconnect, etc.
  *
  **/
namespace adk {
namespace connectivity {
namespace bluetooth {
class BTControl {
 public:
  BTControl(AdkMessageService* message_service,
            std::shared_ptr<ConnectivityQueue<ConnectivityCommand>> queue);

  ~BTControl();

  /** @fn Init
   *  @brief Initialise the BT control, start message listener thread.
   *  @returns true if init is successful, else returns false.
   */
  bool Init();

  /**
   * @brief Shut down BT control, wait for message listener thread to exit.
   */
  void Stop();

  /** @fn SetBTAFHMap
   *  @brief Set BT AFH map.
   *  @param afhMap - AFH map value for BT channels
   */
  void SetBTAFHMap(std::string afhMap);

 private:
  // Private data
  class Private;
  std::unique_ptr<Private> data_;
};
}  // bluetooth
}  // namespace connectivity
}  // namespace adk
#endif  // CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BT_CONTROL_H_
