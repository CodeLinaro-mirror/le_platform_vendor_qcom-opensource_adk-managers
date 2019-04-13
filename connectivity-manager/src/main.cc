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

#include "connectivity-manager.h"
#include "utils/utils.h"

#include "adk/ipc/servicefactory.h"

#include <iostream>
#include <string>

#include <unistd.h>
#include <core/posix/signal.h>

#include <adk/wakelock.h>
#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDOUT
#define ADK_LOG_LEVEL adk_log_level::DEBUG
#include "adk/log.h"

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

  // Instantiate a SignalTrap object to handle blocking of the enumerated
  // list of system termination signals we wish to block. The signaltrap
  // object will allow this program to exit gracefully when intercepting
  // those signals.
  auto signaltrap = core::posix::trap_signals_for_process(
      {core::posix::Signal::sig_int, core::posix::Signal::sig_term,
       core::posix::Signal::sig_hup});

  // Register a callback function with the signaltrap object to be notified
  // whenever one of the blocked signals raised by the operating system
  // is trapped. The callback function will exit the trap listening loop
  // so that this program can perform any required cleanup of the running
  // service before terminating.
  signaltrap->signal_raised().connect([signaltrap](core::posix::Signal) {
    system_wake_lock_toggle(true, adk::connectivity::kWakelockMain, 0);
    signaltrap->stop();
  });

  adk::ConnectivityManager connectivity_manager;
  connectivity_manager.Start();

  // Start listening for system incoming signals and block program
  // until signaltrap->stop() is called.
  system_wake_lock_toggle(false, adk::connectivity::kWakelockMain, 0);
  signaltrap->run();
  system_wake_lock_toggle(true, adk::connectivity::kWakelockMain, 0);

  connectivity_manager.Stop();

  ADK_LOG_DEBUG("Connectivity Manager exiting...");

  // remove all locks
  system_wake_lock_toggle(false, adk::connectivity::kWakelockMain, 0);
  system_wake_lock_toggle(false, adk::connectivity::kWakelockBt, 0);
  system_wake_lock_toggle(false, adk::connectivity::kWakelockWifi, 0);
  system_wake_lock_toggle(false, adk::connectivity::kWakelockZigbee, 0);
  system_wake_lock_toggle(false, adk::connectivity::kWakelockQcmap, 0);
  system_wake_lock_toggle(false, adk::connectivity::kWakelockQapi, 0);
  return EXIT_SUCCESS;
}
