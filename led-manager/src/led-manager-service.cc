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

#include <adk/config/config.h>

#include <adk/wakelock.h>
#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDOUT
#define ADK_LOG_LEVEL adk_log_level::INFO
#include "adk/log.h"

using adk::led::LedMgrService;

static void RemoveAllWakelocks() {
  system_wake_lock_toggle(false, adk::led::kWakelockMain, 0);
  system_wake_lock_toggle(false, adk::led::kWakelockGroup, 0);
  system_wake_lock_toggle(false, adk::led::kWakelockMessage, 0);
}

namespace adk {
namespace led {

LedManager::LedManager() : message_service_(std::string("led_manager")) {
  led_config_ = std::move(LedConfig::Create());
}

LedManager::~LedManager() = default;

LedMgrService::~LedMgrService() = default;

// Set up the ADK IPC commands to act on
LedMgrService::LedMgrService() : priv_(new LedManager()) {
  if (priv_->led_config_) {
  led_messages_.emplace(AdkMessage::kLedStartPattern,
                        &LedMgrService::HandleStartPattern);
  led_messages_.emplace(AdkMessage::kLedStopPattern,
                        &LedMgrService::HandleStopPattern);
  led_messages_.emplace(AdkMessage::kLedIndicateDirectionPattern,
                        &LedMgrService::HandleDirectionPattern);
  led_messages_.emplace(AdkMessage::kLedReverseDirectionPattern,
                        &LedMgrService::HandleReverseDirectionPattern);
  led_messages_.emplace(AdkMessage::kLedIndicatePercentPattern,
                        &LedMgrService::HandleIndicatePercentPattern);
  } else {
    ADK_LOG_ERROR("No LED config loaded; not subscribing to ADK Messages");
  }
}

void LedMgrService::HandleStartPattern(const AdkMessage& command) {
  if (command.led_start_pattern().has_pattern()) {
    int pattern = command.led_start_pattern().pattern();
    if (pattern < priv_->led_config_->GetPatternCount()) {
      int priority = default_pattern_priority;
      if (command.led_start_pattern().has_priority()) {
        priority = command.led_start_pattern().priority();
      }
      ADK_LOG_INFO("Start pattern %d Priority %d", pattern, priority);
      priv_->led_config_->GetPattern(pattern).Start(priority);
    } else {
      ADK_LOG_INFO("Start pattern %d out of bounds", pattern);
    }
  } else {
    ADK_LOG_INFO("Start pattern key not found");
  }
}

void LedMgrService::HandleStopPattern(const AdkMessage& command) {
  if (command.led_stop_pattern().has_pattern()) {
    int pattern = command.led_stop_pattern().pattern();
    if (pattern < priv_->led_config_->GetPatternCount()) {
      priv_->led_config_->GetPattern(pattern).StopAll();  // Stop all associated patterns
    } else {
      ADK_LOG_INFO("Stop pattern %d out of bounds", pattern);
    }
  } else {
    ADK_LOG_INFO("Stop pattern key not found");
  }
}

bool LedMgrService::Start() {
  // Match the namespace of the listened signal to Led (i.e arg0="Led")

  if (!priv_->message_service_.Initialise()) {
    ADK_LOG_INFO("Could not initialise ADK message service for LED");
    return false;
  }
  priv_->message_service_.Subscribe(
      "led",
      [this](AdkMessage command) {
      system_wake_lock_toggle(true, kWakelockMessage, 0);
        // Private implementation of the LedMgrService event handler to
        // process command signal
        auto iter = led_messages_.find(command.adk_msg_case());
        if (iter != led_messages_.end()) {
          (this->*iter->second)(command);
        }
        system_wake_lock_toggle(false, kWakelockMessage, 0);
      });
  return true;
}

// Handler function for the "reverse_direction_pattern" IPC message
void LedMgrService::HandleReverseDirectionPattern(const AdkMessage &command) {
    int pattern, direction;
    direction = command.led_reverse_direction_pattern().direction();
    pattern = command.led_reverse_direction_pattern().pattern();
    if (pattern < priv_->led_config_->GetPatternCount()) {  // Does the pattern exist?
      int priority = default_pattern_priority;
      if (command.led_reverse_direction_pattern().has_priority()) {
        priority = command.led_reverse_direction_pattern().priority();
      }
      if (direction == 0 ) {  // used cached direction if necessary
        // Get Group ptr from LedPattern
        std::shared_ptr<AppFunctionInterface> g = priv_->led_config_->GetPattern(pattern).group();
        // See if we have a cached direction value for this group
        auto it = doa_indication_map_t.find(g);
        if (it != doa_indication_map_t.end()) {
          // found the key, update it
          direction = it->second;
          ADK_LOG_INFO("Update direction with cached value, %d", direction);
        } else {
          ADK_LOG_INFO("No cached direction value found for reverse direction");
        }
      }
      priv_->led_config_->GetPattern(pattern).StartTarget(direction, priority);
    } else {
    ADK_LOG_INFO("Start reverse direction pattern %d out of bounds", pattern);
    }
  }

// Handler function for the "indicate_direction_pattern" IPC message
void LedMgrService::HandleDirectionPattern(const AdkMessage &command) {
  int pattern, direction;
  direction = command.led_indicate_direction_pattern().direction();
  pattern = command.led_indicate_direction_pattern().pattern();
  if (pattern < priv_->led_config_->GetPatternCount()) {  // Does the pattern exist?

    // Get group for this pattern
    std::shared_ptr<AppFunctionInterface> g = priv_->led_config_->GetPattern(pattern).group();
    // Have we already cached a direction?
    auto it = doa_indication_map_t.find(g);
    if (it != doa_indication_map_t.end()) {
      ADK_LOG_INFO("Replace cached direction (%d) for this group.", direction);
      // found the group, replace the cached direction
      it->second = direction;
    } else {
      // Cache the direction for this group
      ADK_LOG_INFO("Cache the direction for this group, dir %d", direction);
      doa_indication_map_t.emplace(std::make_pair(g, direction));
    }
      int priority = default_pattern_priority;
      if (command.led_indicate_direction_pattern().has_priority()) {
        priority = command.led_indicate_direction_pattern().priority();
      }
    priv_->led_config_->GetPattern(pattern).StartTarget(direction, priority);
  } else {
  ADK_LOG_INFO("Start direction pattern %d out of bounds", pattern);
  }
}

// Handler function for the "indicate_percent_pattern" IPC message
void LedMgrService::HandleIndicatePercentPattern(const AdkMessage &command) {
  int pattern, percent;
  percent = command.led_indicate_percent_pattern().percent();
      ADK_LOG_INFO("Main got percent pattern %d", percent);
  pattern = command.led_indicate_percent_pattern().pattern();
  if (pattern < priv_->led_config_->GetPatternCount()) {  // Does the pattern exist?
    int priority = default_pattern_priority;
    if (command.led_indicate_percent_pattern().has_priority()) {
      priority = command.led_indicate_percent_pattern().priority();
      ADK_LOG_INFO("Main got percent pattern %d pri %d", percent, priority);
    }
    priv_->led_config_->GetPattern(pattern).StartPercent(percent, priority);
  } else {
  ADK_LOG_INFO("Start direction pattern %d out of bounds", pattern);
  }
}

void LedMgrService::Stop() {
  // Ensure all threads are stopped
  for (int i=0; i< priv_->led_config_->GetPatternCount(); i++) {
    priv_->led_config_->GetPattern(i).Stop();
  }
}

}  // namespace led
}  // namespace adk

int main(void) {
  system_wake_lock_toggle(true, adk::led::kWakelockMain, 0);
  
  sigset_t signal_set;
  if (sigemptyset(&signal_set) < 0) {
    ADK_LOG_DEBUG("ERROR: Unable to create process signal mask");
    RemoveAllWakelocks();
    std::exit(EXIT_FAILURE);
  }
  if (sigaddset(&signal_set, SIGINT) < 0) {
    ADK_LOG_DEBUG("ERROR: Unable to add to process signal mask");
    RemoveAllWakelocks();
    std::exit(EXIT_FAILURE);
  }
  if (sigaddset(&signal_set, SIGTERM) < 0) {
    ADK_LOG_DEBUG("ERROR: Unable to add to process signal mask");
    RemoveAllWakelocks();
    std::exit(EXIT_FAILURE);
  }
  if (sigprocmask(SIG_BLOCK, &signal_set, nullptr) < 0) {
    ADK_LOG_DEBUG("ERROR: Unable to set process signal mask");
    RemoveAllWakelocks();
    std::exit(EXIT_FAILURE);
  }

  // Instantiate a LedMgrService. Passing a bus pointer (wrapper to access
  // DBus functionality for internal purposes).
  LedMgrService led_manager;

  // Launch a ADK connection for this service
  bool success = true;
  if ((success = led_manager.Start())) {
  // Main loop waiting for signals
    bool waiting_for_signals = true;
    while (waiting_for_signals) {
      // Block until a signal arrives
      int signal_number;
      system_wake_lock_toggle(false, adk::led::kWakelockMain, 0);
      int error = sigwait(&signal_set, &signal_number);
      system_wake_lock_toggle(true, adk::led::kWakelockMain, 0);
      // Check there was no error
      if (error) {
        ADK_LOG_INFO("WARN: Error %d while waiting for process signals", error);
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
        ADK_LOG_INFO("ERROR: Received unexpected process signal");
        waiting_for_signals = false;
        success = false;
        break;
      }
    }
  }
  led_manager.Stop();
  RemoveAllWakelocks();
  return success ? EXIT_SUCCESS : EXIT_FAILURE;
}
