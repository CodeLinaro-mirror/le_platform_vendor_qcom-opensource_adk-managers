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

#include "button-manager.h"

#include <linux/input.h>
#include <cerrno>
#include <chrono>
#include <iostream>
#include <map>
#include <memory>
#include <thread>
#include <tuple>

#include <adk/wakelock.h>
#include "adk/log.h"
#include "adk/message-service/adk-message-service.h"
#include "button-config.h"
#include "file-system-interface.h"

using adk::msg::AdkMessage;
using adk::msg::AdkMessageService;

namespace adk {
namespace button {

using std::cerr;
using std::cout;
using std::endl;
using std::exit;

using IpcStatusPayload = std::map<std::string, ipc::Service::AdkVariant>;

// Path to database file containing configuration (provided by cmake)
const char kConfigDatabaseFilePath[] = CONFIG_PATH;

// Namespace to use for emitting ADK IPC status signals
const char kIpcEmitterNamespace[] = "Button";

// Map of button events to ADK IPC status signal names
const std::map<ButtonEvent, std::string> kIpcStatusNames = {
    {kButtonEventShortPress, "pressed"},
    {kButtonEventLongPress, "long_pressed"},
    {kButtonEventVeryLongPress, "very_long_pressed"},
};

// Private implementation methods and variables
class ButtonManager::Private {
 public:
  explicit Private(AdkMessageService* message_service_ptr,posix::FileSystemInterface* file_system)
      :
        file_system_(file_system),
        running_(false),
        processing_keys_(true) {message_service_ = message_service_ptr;}

  void EventHandler();

  ButtonConfig button_config_;
  AdkMessageService* message_service_;
  posix::FileSystemInterface* file_system_;
  std::thread event_handler_thread_;
  bool running_;
  int self_pipe_[posix::kPipeSize];
  std::vector<int> input_devices_;

 private:
  void ProcessInput(const struct input_event& event);
  void HandleKeyPress(uint16_t key_code,
                      const std::chrono::milliseconds& press_time);
  void HandleKeyRelease(uint16_t key_code,
                        const std::chrono::milliseconds& release_time);
  void SendButtonEvent(ButtonEvent button_event,
                       const std::string& button_name);

  bool processing_keys_;
  KeyCombo keys_pressed_;
  std::map<uint16_t, std::chrono::milliseconds> key_press_times_;
};

ButtonManager::ButtonManager(adk::msg::AdkMessageService* message_service_ptr, posix::FileSystemInterface* file_system)
    : self_(new Private(message_service_ptr,file_system)) {
  self_->button_config_.LoadConfigFrom(kConfigDatabaseFilePath);
}

// Destructor - Must be in same compilation unit as self_ is constructed
ButtonManager::~ButtonManager() {}

bool ButtonManager::Run() {
  // Check not already running
  if (self_->running_) {
    ADK_LOG_WARNING("ButtonManager::Run called when already running");
    return false;
  }

  // Check parameters passed in constructor were valid
  if (self_->message_service_ == nullptr) {
    ADK_LOG_ERROR("ButtonManager constructed with invalid parameters");
    return false;
  }

  // Check parameters passed in constructor were valid
  if (self_->file_system_ == nullptr) {
    ADK_LOG_ERROR("ButtonManager constructed with invalid parameters");
    return false;
  }

  // Open input devices
  for (auto& path : self_->button_config_.GetInputDevicePaths()) {
    int input_device = self_->file_system_->Open(path, O_RDONLY);
    if (input_device < 0) {
      ADK_LOG_WARNING("Unable to open configured input device \"%s\".",
                      path.c_str());
      continue;
    }
    self_->input_devices_.push_back(input_device);
  }

  // Check if we actually have any input devices to monitor
  if (self_->input_devices_.empty()) {
    ADK_LOG_ERROR("ButtonManager misconfigured; no input device paths");
    return false;
  }

  // Set up a self-pipe to allow exiting of the event handler poll() loop
  if (self_->file_system_->Pipe(self_->self_pipe_, O_NONBLOCK) < 0) {
    ADK_LOG_ERROR("Error opening self-pipe");
    for (auto& input_device : self_->input_devices_) {
      if (self_->file_system_->Close(input_device) < 0) {
        ADK_LOG_ERROR("Error closing input device file descriptor: %d",
                      input_device);
      }
    }
    return false;
  }

  // Start the message service on the IPC
  if (!self_->message_service_->Initialise()) {
    return false;
  }

  // Start event handler in a separate thread
  self_->running_ = true;
  self_->event_handler_thread_ =
      std::thread([this]() { self_->EventHandler(); });

  return true;
}

// Entry point to the main input event handler loop (does not return until
// Stop() is called). Provides the core functionality of the button manager.
void ButtonManager::Private::EventHandler() {
  // Set up read file descriptors for poll()
  enum { kPollSelfPipe = 0, kPollInputDevicesBase };
  const unsigned int num_poll_fds =
      kPollInputDevicesBase + input_devices_.size();
  struct pollfd poll_fds[num_poll_fds];
  poll_fds[kPollSelfPipe] = {self_pipe_[posix::kPipeReadFd], POLLIN, 0};
  for (int i = 0; i < input_devices_.size(); i++) {
    poll_fds[kPollInputDevicesBase + i] = {input_devices_[i], POLLIN, 0};
  }

  // Start event reading poll() loop
  struct input_event event;
  while (running_) {
    // Block until poll() detects activity on a file descriptor
    system_wake_lock_toggle(false, kWakelockThread, 0);
    if (file_system_->Poll(poll_fds, num_poll_fds, -1) <= 0) {
      // Error - probably a signal interrupt so break out
      ADK_LOG_WARNING("poll failed errno = %d", errno);
      break;
    }

    // Activity detected, acquire the wakelock
    system_wake_lock_toggle(true, kWakelockThread, 0);

    // check if it was triggered by the self-pipe
    if (poll_fds[kPollSelfPipe].revents & POLLIN) {
      // It was, read all data out of the pipe in a loop then exit cleanly
      uint8_t byte;
      while (file_system_->Read(self_pipe_[posix::kPipeReadFd], &byte,
                                sizeof(byte)) == sizeof(byte)) {
        continue;
      }
      break;
    } else if (poll_fds[kPollSelfPipe].revents) {
      // Some error occurred, exit cleanly in any case
      ADK_LOG_ERROR("poll error on self-pipe: %d",
                    poll_fds[kPollSelfPipe].revents);
      break;
    }

    // Otherwise, poll() must have detected an event from an input device
    bool error = false;
    for (int i = 0; i < input_devices_.size(); i++) {
      if (poll_fds[kPollInputDevicesBase + i].revents & POLLIN) {
        if (file_system_->Read(input_devices_[i], &event, sizeof(event)) ==
            sizeof(event)) {
          // Process the input event
          ProcessInput(event);
        } else {
          ADK_LOG_ERROR("Error reading input device %d file descriptor: %d", i,
                        input_devices_[i]);
          error = true;
          break;
        }
      }

      // Check if it was triggered by an error on this input device
      if (poll_fds[kPollInputDevicesBase + i].revents & ~POLLIN) {
        ADK_LOG_ERROR("poll error on input device %d: %d", i,
                      poll_fds[kPollInputDevicesBase + i].revents);
        error = true;
        break;
      }
    }
    if (error) {
      break;
    }
  }

  // Clean up, close input device file descriptor
  for (auto& input_device : input_devices_) {
    if (file_system_->Close(input_device) < 0) {
      ADK_LOG_ERROR("Error closing file descriptor: %d", input_device);
    }
  }

  // Close both ends of self-pipe
  for (int i = 0; i < posix::kPipeSize; i++) {
    if (file_system_->Close(self_pipe_[i]) < 0) {
      ADK_LOG_ERROR("Error closing self-pipe descriptor: %d", self_pipe_[i]);
    }
  }

  // release the wakelock
  system_wake_lock_toggle(false, kWakelockThread, 0);
}

bool ButtonManager::Stop() {
  // Check already running
  if (!self_->running_) {
    ADK_LOG_WARNING("ButtonManager::Stop called when not running");
    return true;
  }

  // Stop main event handler loop by writing to self-pipe
  const uint8_t byte = 0;
  if (self_->file_system_->Write(self_->self_pipe_[posix::kPipeWriteFd], &byte,
                                 sizeof(byte)) == -1 &&
      errno != EAGAIN) {
    ADK_LOG_ERROR("Error writing to self-pipe");
    return false;
  }

  // Wait for thread to terminate cleanly
  if (self_->event_handler_thread_.joinable()) {
    self_->event_handler_thread_.join();
  }

  // Clear running flag
  self_->running_ = false;

  return true;
}

// Process input events from the kernel and call the appropriate handler.
void ButtonManager::Private::ProcessInput(const struct input_event& event) {
  if (event.type != EV_KEY) {
    // Ignore non-key events
    return;
  }

  // Calculate event time in milliseconds from posix timeval c struct
  auto event_time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
      std::chrono::seconds(event.time.tv_sec) +
      std::chrono::microseconds(event.time.tv_usec));

  if (event.value == 1) {
    // Key press
    HandleKeyPress(event.code, event_time_ms);
  } else if (event.value == 0) {
    // Key release
    HandleKeyRelease(event.code, event_time_ms);
  }
  // else ignore
}

// Handle a press of a key with the given time stamp.
// Check if there is a mapping for the key and if so, record the press and time
void ButtonManager::Private::HandleKeyPress(
    uint16_t key_code, const std::chrono::milliseconds& press_time) {
  ADK_LOG_DEBUG("key code: %04x", key_code);

  if (!button_config_.MapContains(key_code)) {
    // Key not in any combo - ignore
    return;
  }

  // Add key to pressed list and record its press time
  keys_pressed_.insert(key_code);
  key_press_times_[key_code] = press_time;

  if (!button_config_.MapContains(keys_pressed_)) {
    // Not a valid key combination, stop processing until all keys released
    processing_keys_ = false;
  }
}

// Handle a release of a key with the given time stamp.
// Calculate press duration, look up event and send it on the ADK IPC bus.
void ButtonManager::Private::HandleKeyRelease(
    uint16_t key_code, const std::chrono::milliseconds& release_time) {
  if (keys_pressed_.count(key_code) == 0) {
    // No previous press for this key, ignore
    return;
  }

  if (processing_keys_) {
    // Calculate initial press time of combination
    auto press_time = key_press_times_[key_code];
    for (auto& key : keys_pressed_) {
      // Look for latest press time
      if (key_press_times_[key] > press_time) {
        press_time = key_press_times_[key];
      }
    }

    // Get button event and name from config mappings
    auto press_duration = release_time - press_time;
    auto button_event = button_config_.GetButtonEvent(press_duration);
    auto button_name = button_config_.GetButtonName(keys_pressed_);

    // Send event out on ADK IPC bus
    SendButtonEvent(button_event, button_name);

    // Don't process any more keys until all are released
    processing_keys_ = false;
  }

  keys_pressed_.erase(key_code);
  key_press_times_.erase(key_code);

  if (keys_pressed_.empty()) {
    // All keys released, start processing key combinations again
    processing_keys_ = true;
  }
}

// Send a status signal for given button event using the parent IPC service
void ButtonManager::Private::SendButtonEvent(ButtonEvent button_event,
                                             const std::string& button_name) {
  AdkMessage send_message;

  switch (button_event) {
    case kButtonEventShortPress: {
      auto pressed = send_message.mutable_button_pressed();
      pressed->set_button(button_name);
      break;
    }
    case kButtonEventLongPress: {
      auto long_pressed = send_message.mutable_button_long_pressed();
      long_pressed->set_button(button_name);
      break;
    }
    case kButtonEventVeryLongPress: {
      auto very_long_pressed = send_message.mutable_button_very_long_pressed();
      very_long_pressed->set_button(button_name);
      break;
    }
    default:
      break;
  }

  message_service_->Send(send_message);
  auto dbus_args =
      adk::msg::oneof_id_to_dbus_args.at(send_message.adk_msg_case());

  ADK_LOG_DEBUG("Emit status signal: %s.%s, payload: button=\"%s\"",
                dbus_args.group.c_str(), dbus_args.name.c_str(),
                button_name.c_str());
}

}  // namespace button
}  // namespace adk
