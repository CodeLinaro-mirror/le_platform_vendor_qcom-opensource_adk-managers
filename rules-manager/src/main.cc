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

#include <adk/config/config.h>
#include <adk/ipc/servicefactory.h>
#include <unistd.h>
#include <csignal>
#include <iostream>
#include "rules-manager-service.h"

int main(int argc, char* argv[]) {
  bool fflag = false;
  std::string foptions;
  int options_char;
  while ((options_char = getopt(argc, argv, "f:")) != -1) {
    switch (options_char) {
      case 'f':
        fflag = true;
        foptions = std::string(optarg);
        break;

      default:
        break;
    }
  }
  sigset_t signal_set;
  if (sigemptyset(&signal_set) < 0) {
    std::cout << "ERROR: Unable to create process signal mask" << std::endl;
    std::exit(EXIT_FAILURE);
  }
  if (sigaddset(&signal_set, SIGINT) < 0) {
    std::cout << "ERROR: Unable to add to process signal mask" << std::endl;
    std::exit(EXIT_FAILURE);
  }
  if (sigprocmask(SIG_BLOCK, &signal_set, nullptr) < 0) {
    std::cout << "ERROR: Unable to set process signal mask" << std::endl;
    std::exit(EXIT_FAILURE);
  }
  // Instantiate a RulesManagerService Passing a bus pointer wrapper to
  // access
  // DBus functionality for internal purposes.
  auto rules_manager_service = adk::ipc::announce_service_on_bus_with_listener<
      adk::ipc::Service, adk::rules::RulesManagerService>();
  if (fflag) {
    rules_manager_service->SetDatabasefile(foptions);
  }
  // Run client DBus listener on its own thread
  auto clientthread = std::thread{[rules_manager_service]() {
    rules_manager_service->adk::ipc::Listener::LaunchConnection();
  }};
  // Run server DBus listener on its own thread
  auto serverthread = std::thread{[rules_manager_service]() {
    rules_manager_service->adk::ipc::Emitter::LaunchConnection();
  }};

  bool success;
  // Main loop waiting for signals
  bool waiting_for_signals = true;
  while (waiting_for_signals) {
    // Block until a signal arrives
    int signal_number;
    int error = sigwait(&signal_set, &signal_number);

    // Check there was no error
    if (error) {
      std::cout << "WARN: Error " << error
                << " while waiting for process signals" << std::endl;
      success = false;
      break;
    }

    // Check which signal it was
    switch (signal_number) {
      case SIGINT:
        // Exit loop, terminate gracefully
        waiting_for_signals = false;
        break;

      default:
        std::cout << "ERROR: Received unexpected process signal" << std::endl;
        waiting_for_signals = false;
        success = false;
        break;
    }
  }

  rules_manager_service->Stop();
  // auto hand = clientthread.native_handle();
  // pthread_kill(hand, SIGTERM);
  if (clientthread.joinable()) clientthread.join();
  if (serverthread.joinable()) serverthread.join();

  return 0;
}
