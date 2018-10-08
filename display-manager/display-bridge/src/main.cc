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

#include <core/posix/signal.h>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include "display-bridge.h"

#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDERR
#define ADK_LOG_LEVEL adk_log_level::INFO
#include "adk/log.h"

#define DEBUG
using adk::display::DisplayBridge;

int main(int argc, const char* argv[]) {
  std::string program_name(argv[0]);
  bool running_as_cgi = false;
  // If the name of the program is .cgi then configure then configure the
  // program to run as a cgi script.
  if (program_name.find("display-bridge.cgi") != std::string::npos) {
    running_as_cgi = true;
  }
  if (running_as_cgi) {
    // Get dbus environment variable from file.
    std::ifstream myfile;
    myfile.open("/tmp/dbus-session");
    std::string line;
    if (myfile.is_open()) {
      std::getline(myfile, line);

      size_t pos = line.find('=');
      // set the dbus session environment variable.
      if (setenv("DBUS_SESSION_BUS_ADDRESS", line.substr(pos + 1).c_str(),
                 true) != 0) {
        ADK_LOG_ERROR("FATAL: Unable to set environment variable");
        exit(EXIT_FAILURE);
      }
    }
    myfile.close();
  }
  // if the environment variable cannot be found. exit the program.
  if (getenv("DBUS_SESSION_BUS_ADDRESS") == NULL) {
    ADK_LOG_ERROR("ERROR FATAL: DBUS_SESSION_BUS_ADDRESS environment variable not found");
    exit(EXIT_FAILURE);
  }

  // Instantiate a SignalTrap object to handle blocking of the enumerated
  // list of system termination signals we wish to block. The signaltrap
  // object will allow this program to exit gracefully when intercepting
  // those signals.
  auto signaltrap = core::posix::trap_signals_for_process(
      {core::posix::Signal::sig_int, core::posix::Signal::sig_term});

  // Register a callback function with the signaltrap object to be notified
  // whenever one of the blocked signals raised by the operating system
  // is trapped. The callback function will exit the trap listening loop
  // so that this program can perform any required cleanup of the running
  // service before terminating.
  signaltrap->signal_raised().connect(
      [signaltrap](core::posix::Signal) { signaltrap->stop(); });
  DisplayBridge display_manager;

  display_manager.SetRunAsCGI(running_as_cgi);
  // Launch a ADK connection for this service
  display_manager.Start();

  // Start listening for system incoming signals and block program
  // until signaltrap->stop() is called.
  signaltrap->run();

  display_manager.Stop();
#ifdef DEBUG
  ADK_LOG_INFO("Display manager Stopped");
#endif  // DEBUG

  return 0;
}
