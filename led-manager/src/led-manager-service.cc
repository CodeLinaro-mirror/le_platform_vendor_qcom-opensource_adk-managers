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

#include "./led-manager-service.h"
#include "./led.h"
#include "./ledconfig.h"
#include "./ledpattern.h"
#include <algorithm>
#include <csignal>
#include <iostream>
#include <map>
#include <regex>
#include <string>
#include <unistd.h>

#include <adk/ipc/serviceemitter.h>
#include <adk/ipc/servicelistener.h>

#include <adk/config/config.h>
#include <adk/ipc/servicefactory.h>

#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDOUT
#define ADK_LOG_LEVEL adk_log_level::DEBUG
#include "adk/log.h"

using adk::led::LedMgrService;

namespace adk {
namespace led {

LedManager::LedManager() { led_config_ = std::move(LedConfig::Create()); }

LedManager::~LedManager() = default;

LedMgrService::~LedMgrService() = default;

// Set up the ADK IPC commands to act on
LedMgrService::LedMgrService()
    : Listener("com.qualcomm.qti.adk1.led-manager"), priv_(new LedManager()) {
  led_messages_.emplace("start_pattern", &LedMgrService::HandleStartPattern);
  led_messages_.emplace("stop_pattern", &LedMgrService::HandleStopPattern);
  led_messages_.emplace("indicate_direction_pattern", &LedMgrService::HandleDirectionPattern);
  led_messages_.emplace("indicate_percent_pattern", &LedMgrService::HandleIndicatePercentPattern);
}

// Helper function to get a given key's value if it exists
static bool
FindValueForKey(std::string key, int *value,
                const ipc::Emitter::AdkMessageSignalPayload &command) {
  auto payload_map = std::get<2>(command);

  if (payload_map.find(key) == payload_map.end()) {
    return false;
  } else {
    std::string payload(payload_map.find(key)->second.as<std::string>());

    int val(std::stoi(payload));

    *value = val;
  }
  return true;
}

// Handler function for the "start_pattern" IPC message
void LedMgrService::HandleStartPattern(const AdkMessageSignalPayload &command) {
  int pattern;
  if (FindValueForKey("pattern", &pattern, command)) {
    if (pattern < priv_->led_config_->GetPatternCount()) {
      priv_->led_config_->GetPattern(pattern).Start();
    } else {
      ADK_LOG_INFO("Start pattern %d out of bounds", pattern);
    }
  } else {
    ADK_LOG_INFO("Start pattern key not found");
  }
}

// Handler function for the "stop_pattern" IPC message
void LedMgrService::HandleStopPattern(const AdkMessageSignalPayload &command) {
  auto payload_map = std::get<2>(command);

  int pattern;
  if (FindValueForKey("pattern", &pattern, command)) {
    if (pattern < priv_->led_config_->GetPatternCount()) {
      priv_->led_config_->GetPattern(pattern).Stop();
    } else {
      ADK_LOG_INFO("Stop pattern %d out of bounds", pattern);
    }
  } else {
    ADK_LOG_INFO("Stop pattern key not found");
  }
}

// Handler function for the "indicate_direction_pattern" IPC message
void LedMgrService::HandleDirectionPattern(const AdkMessageSignalPayload &command) {
  auto payload_map = std::get<2>(command);

  int pattern, direction;
  if (FindValueForKey("pattern", &pattern, command)) {
    if (pattern < priv_->led_config_->GetPatternCount()) {  // Does the pattern exist?
        if (FindValueForKey("direction", &direction, command)) {  // What angle do we indicate?
            priv_->led_config_->GetPattern(pattern).StartTarget(direction);
        } else {
            ADK_LOG_INFO("No 'direction' key given for indicate_direction", pattern);
        }
    } else {
      ADK_LOG_INFO("Start direction pattern %d out of bounds", pattern);
    }
  } else {
    ADK_LOG_INFO("Start direction key not found");
  }
}

// Handler function for the "indicate_direction_pattern" IPC message
void LedMgrService::HandleIndicatePercentPattern(const AdkMessageSignalPayload &command) {
  auto payload_map = std::get<2>(command);

  int pattern, percent;
  if (FindValueForKey("pattern", &pattern, command)) {
    if (pattern < priv_->led_config_->GetPatternCount()) {  // Does the pattern exist?
        if (FindValueForKey("percent", &percent, command)) {  // How complete
            priv_->led_config_->GetPattern(pattern).StartPercent(percent);
        } else {
            ADK_LOG_INFO("No 'percent' key given for indicate_direction", pattern);
        }
    } else {
      ADK_LOG_INFO("Start percent pattern %d out of bounds", pattern);
    }
  } else {
    ADK_LOG_INFO("Start direction key not found");
  }
}

bool LedMgrService::StartSignalListeners() {
  // Match the namespace of the listened signal to Led (i.e arg0="Led")
  for (std::map<std::string, handler>::iterator it = led_messages_.begin();
       it != led_messages_.end(); ++it) {
    DBusMatchRuleArgs match_arg0{{0, "led"}, {1, it->first}};

    // Register handler for this particular signal
    // with the desired maching args (i.e AdkMessage arg0="Led").
    ListenMessageSignalWithArgs(
        [this](AdkMessageSignalPayload command) {
          // Private implementation of the LedMgrService event handler to
          // process command signal
          auto iter = led_messages_.find(std::get<1>(command));
          if (iter != led_messages_.end()) {
            (this->*iter->second)(command);
          }
        },
        match_arg0);
  }
  return true;
}

void LedMgrService::Stop() {}

}  // namespace led
}  // namespace adk

int main(void) {
  sigset_t signal_set;
  if (sigemptyset(&signal_set) < 0) {
    ADK_LOG_DEBUG("ERROR: Unable to create process signal mask");
    std::exit(EXIT_FAILURE);
  }
  if (sigaddset(&signal_set, SIGINT) < 0) {
    ADK_LOG_DEBUG("ERROR: Unable to add to process signal mask");
    std::exit(EXIT_FAILURE);
  }
  if (sigprocmask(SIG_BLOCK, &signal_set, nullptr) < 0) {
    ADK_LOG_DEBUG("ERROR: Unable to set process signal mask");
    std::exit(EXIT_FAILURE);
  }

  // Instantiate a LedMgrService. Passing a bus pointer (wrapper to access
  // DBus functionality for internal purposes).
  auto stub =
      adk::ipc::resolve_service_on_bus<adk::ipc::Service, LedMgrService>();

  // Launch a ADK connection for this service
  auto clientthread = std::thread{[stub]() { stub->LaunchConnection(); }};

  bool success;
  // Main loop waiting for signals
  bool waiting_for_signals = true;
  while (waiting_for_signals) {
    // Block until a signal arrives
    int signal_number;
    int error = sigwait(&signal_set, &signal_number);
    // Check there was no error
    if (error) {
        ADK_LOG_INFO("WARN: Error %d while waiting for process signals", error);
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
      ADK_LOG_INFO("ERROR: Received unexpected process signal");
      waiting_for_signals = false;
      success = false;
      break;
    }
  }

  stub->Stop();
  auto hand = clientthread.native_handle();
  pthread_kill(hand, SIGTERM);
  if (clientthread.joinable())
    clientthread.join();
  return EXIT_SUCCESS;
}
