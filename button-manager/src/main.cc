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

#include <csignal>
#include <iostream>

#include <adk/wakelock.h>
#include "adk/log.h"
#include "button-manager.h"
#include "file-system.h"

static void RemoveAllWakelocks() {
  system_wake_lock_toggle(false, adk::button::kWakelockMain, 0);
  system_wake_lock_toggle(false, adk::button::kWakelockThread, 0);
}

using adk::button::ButtonManager;
int main(int, char**) {
  system_wake_lock_toggle(true, adk::button::kWakelockMain, 0);

  // Set up a group of signals that we will block and then later wait for
  sigset_t signal_set;
  if (sigemptyset(&signal_set) < 0) {
    ADK_LOG_ERROR("Unable to create process signal mask");
    RemoveAllWakelocks();
    std::exit(EXIT_FAILURE);
  }
  if (sigaddset(&signal_set, SIGINT) < 0) {
    ADK_LOG_ERROR("Unable to add to process signal mask");
    RemoveAllWakelocks();
    std::exit(EXIT_FAILURE);
  }
  if (sigaddset(&signal_set, SIGTERM) < 0) {
    ADK_LOG_ERROR("Unable to add to process signal mask");
    RemoveAllWakelocks();
    std::exit(EXIT_FAILURE);
  }
  if (sigprocmask(SIG_BLOCK, &signal_set, nullptr) < 0) {
    ADK_LOG_ERROR("Unable to set process signal mask");
    RemoveAllWakelocks();
    std::exit(EXIT_FAILURE);
  }
  adk::posix::FileSystem file_system_;
  adk::msg::AdkMessageService message_service("button_manager");
  ButtonManager service(&message_service,&file_system_);
  // Launch a ADK connection for this service
  bool success = service.Run();

  // Check Button Manager started successfully
  if (!success) {
      ADK_LOG_INFO("Button manager did not start correctly");
  }

  // Main loop waiting for signals
  bool waiting_for_signals = true;
  while (waiting_for_signals) {
    // Block until a signal arrives
    int signal_number;
    system_wake_lock_toggle(false, adk::button::kWakelockMain, 0);
    int error = sigwait(&signal_set, &signal_number);
    system_wake_lock_toggle(true, adk::button::kWakelockMain, 0);

    // Check there was no error
    if (error) {
      ADK_LOG_WARNING(" Error code: %d while waiting for process signals",
                      error);
      success = false;
      break;
    }

    // Check which signal it was
    switch (signal_number) {
      case SIGINT:
      case SIGTERM:
        // Exit loop, terminate gracefully
        waiting_for_signals = false;
        break;

      default:
        ADK_LOG_ERROR("Received unexpected process signal");
        waiting_for_signals = false;
        success = false;
        break;
    }
  }

  // Stop Button Manager service
  if (!service.Stop()) {
    success = false;
  }

  RemoveAllWakelocks();
  if (success) {
    return EXIT_SUCCESS;
  } else {
    return EXIT_FAILURE;
  }
}
