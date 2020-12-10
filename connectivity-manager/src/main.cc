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

#include "connectivity-manager.h"
#include "utils/utils.h"

#include <iostream>
#include <string>

#include <unistd.h>
#include <csignal>

#include <adk/wakelock.h>
#include "adk/log.h"

static void RemoveAllWakelocks() {
  // remove all locks
  system_wake_lock_toggle(false, adk::connectivity::kWakelockMain, 0);
  system_wake_lock_toggle(false, adk::connectivity::kWakelockBt, 0);
  system_wake_lock_toggle(false, adk::connectivity::kWakelockWifi, 0);
  system_wake_lock_toggle(false, adk::connectivity::kWakelockZigbee, 0);
  system_wake_lock_toggle(false, adk::connectivity::kWakelockQcmap, 0);
  system_wake_lock_toggle(false, adk::connectivity::kWakelockQapi, 0);
}

int main(void) {
  // acquire a wakelock for main, and clear all the others
  // in case we crashed and are restarting
  system_wake_lock_toggle(true, adk::connectivity::kWakelockMain, 0);
  system_wake_lock_toggle(false, adk::connectivity::kWakelockBt, 0);
  system_wake_lock_toggle(false, adk::connectivity::kWakelockWifi, 0);
  system_wake_lock_toggle(false, adk::connectivity::kWakelockZigbee, 0);
  system_wake_lock_toggle(false, adk::connectivity::kWakelockQcmap, 0);
  system_wake_lock_toggle(false, adk::connectivity::kWakelockQapi, 0);

  ADK_LOG_DEBUG("Connectivity Manager starting");

    sigset_t signal_set;
    if (sigemptyset(&signal_set) < 0) {
        ADK_LOG_ERROR("ERROR: Unable to create process signal mask\n");
        RemoveAllWakelocks();
        std::exit(EXIT_FAILURE);
    }
    if (sigaddset(&signal_set, SIGINT) < 0) {
        ADK_LOG_ERROR("ERROR: Unable to add to process signal mask\n");
        RemoveAllWakelocks();
        std::exit(EXIT_FAILURE);
    }
    if (sigaddset(&signal_set, SIGTERM) < 0) {
        ADK_LOG_ERROR("Unable to add to process signal mask");
        RemoveAllWakelocks();
        std::exit(EXIT_FAILURE);
    }
    if (sigprocmask(SIG_BLOCK, &signal_set, nullptr) < 0) {
        ADK_LOG_ERROR("ERROR: Unable to set process signal mask\n");
        RemoveAllWakelocks();
        std::exit(EXIT_FAILURE);
    }

    // Create the Connectivity manager object and start the service
    adk::ConnectivityManager connectivity_manager;
    connectivity_manager.Start();
#ifdef HAVE_SYSTEMD
    sd_notify(0, "READY=1");
#endif

    bool success;
    // Main loop waiting for signals
    bool waiting_for_signals = true;
    while (waiting_for_signals) {
        // Block until a signal arrives
        int signal_number;
        system_wake_lock_toggle(false, adk::connectivity::kWakelockMain, 0);
        int error = sigwait(&signal_set, &signal_number);
        system_wake_lock_toggle(true, adk::connectivity::kWakelockMain, 0);
        // Check there was no error
        if (error) {
            ADK_LOG_WARNING("WARN: Error %d while waiting for process signals\n", error);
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
                ADK_LOG_ERROR("ERROR: Received unexpected process signal\n");
                waiting_for_signals = false;
                success = false;
                break;
        }
    }

  // Stop Button Manager service
  connectivity_manager.Stop();
  RemoveAllWakelocks();

  ADK_LOG_DEBUG("Connectivity Manager exiting...");
  return EXIT_SUCCESS;
}
