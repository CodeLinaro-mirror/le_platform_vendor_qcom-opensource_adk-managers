/*
Copyright (c) 2018-2019, The Linux Foundation. All rights reserved.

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

#ifndef BUTTON_MANAGER_SRC_BUTTON_MANAGER_H_
#define BUTTON_MANAGER_SRC_BUTTON_MANAGER_H_

#include <memory>

#include "file-system-interface.h"
#include <adk/message-service/adk-message-service.h>

namespace adk {
namespace button {

// Wakelock name
const std::string kWakelockMain = "adk.button-manager.main";
const std::string kWakelockThread = "adk.button-manager.thread";

/**
 * @class ButtonManager
 * @brief Class containing the main button manager functionality.
 * Handles events from the Linux /dev/input subsystem, or kernel uevents over a
 * netlink interface and processes them, extracts key press/release times
 * and emits the appropriate status signals on the ADK IPC bus.
 */
class ButtonManager {
 public:
  /**
   * @brief Initialise button manager with a pointer to an
   * implementation of the file system interface that shall be used to access
   * the /dev/input subsystem, monitor for events, etc.
   * @param[in] file_system Pointer to the Linux file system interface.
   */
  explicit ButtonManager(adk::msg::AdkMessageService* message_service_ptr, posix::FileSystemInterface* file_system);

  ~ButtonManager();

  /**
   * @brief Starts the main event handler loop in a separate thread, and
   * returns once it is set up and listening for input events.
   * @param[in] test_mode (allows uevents to be written through a file pipe); only
   *            valid if HAVE_UEVENT_BUTTONS is defined.
   * @returns True if started successfully, false indicates an error.
   */
  bool Run(bool test_mode=false);

  /**
   * @brief Terminates the main event handler loop, blocks until the thread has
   * exited cleanly and input events are no longer being processed.
   * @returns True if terminated successfully, false indicates an error.
   */
  bool Stop();

 private:
  class Private;
  std::unique_ptr<Private> self_;
};

}  // namespace button
}  // namespace adk

#endif  // BUTTON_MANAGER_SRC_BUTTON_MANAGER_H_
