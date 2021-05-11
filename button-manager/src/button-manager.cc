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

#include "button-manager.h"

#include <linux/input.h>
#include <cerrno>
#include <chrono>
#include <iostream>
#include <map>
#include <memory>
#include <thread>
#include <tuple>

#ifdef HAVE_UEVENT_BUTTONS
#include <asm/types.h>
#include <linux/netlink.h>
#include <stddef.h>
#include <sys/mman.h>
#include <sys/socket.h>

#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#endif /* HAVE_UEVENT_BUTTONS */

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

using IpcStatusPayload = std::map<std::string, ipc::AdkVariant>;

enum InitState {
  kInitStateInputDevicesOpen,
  kInitStateOneTimerCreated,
  kInitStateBothTimersCreated,
  kInitStateSelfPipeOpen,
  kInitStateFullyInitialised
};

// Path to database file containing configuration (provided by cmake)
const char kConfigDatabaseFilePath[] = CONFIG_PATH;

#ifdef HAVE_UEVENT_BUTTONS
struct uevent_action_s {
  bool keypress;  // true = press false = release
  unsigned int keycode;
  unsigned long event_time_ms;
};
#endif

// Private implementation methods and variables
class ButtonManager::Private {
 public:
  explicit Private(AdkMessageService* message_service_ptr,
                   posix::FileSystemInterface* file_system)
      : message_service_(message_service_ptr),
        file_system_(file_system),
        running_(false),
        processing_keys_(true) {

    // Load config
    button_config_.LoadConfigFrom(kConfigDatabaseFilePath);

    // Calculate Linux timespec values for the long hold timer, and pre-fill an
    // itimerspec structure, as it will be identical for every run of the timer.
    auto whole_seconds = std::chrono::duration_cast<std::chrono::seconds>(
        button_config_.GetLongPressDuration());
    auto remainder_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
        button_config_.GetLongPressDuration() - whole_seconds);
    long_hold_duration_.it_value.tv_sec = whole_seconds.count();
    long_hold_duration_.it_value.tv_nsec = remainder_ns.count();
    long_hold_duration_.it_interval = {0, 0}; // disable periodic interval

    // Do the same for the very long hold timer
    whole_seconds = std::chrono::duration_cast<std::chrono::seconds>(
        button_config_.GetVeryLongPressDuration());
    remainder_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
        button_config_.GetVeryLongPressDuration() - whole_seconds);
    very_long_hold_duration_.it_value.tv_sec = whole_seconds.count();
    very_long_hold_duration_.it_value.tv_nsec = remainder_ns.count();
    very_long_hold_duration_.it_interval = {0, 0}; // disable periodic interval
  }

  void Cleanup(InitState from_state);
  void EventHandler();
#ifdef HAVE_UEVENT_BUTTONS
  void EventHandlerTestStub();
#endif /*HAVE_UEVENT_BUTTONS*/

  ButtonConfig button_config_;
  AdkMessageService* message_service_;
  posix::FileSystemInterface* file_system_;
  std::thread event_handler_thread_;
  bool running_;
  int self_pipe_[posix::kPipeSize];
  int long_hold_timer_;
  int very_long_hold_timer_;
  std::vector<int> input_devices_;

 private:
#ifdef HAVE_UEVENT_BUTTONS
  bool ExtractValue(std::vector<std::string>& list, const std::string& key,
                    std::string& value);
#ifdef TEST_UEVENT
  void TestProcessInput();
#endif  // TEST_UEVENT
  void ProcessInput(const char* k_str, int len);
  bool ParseUevent(std::vector<std::string>& event_info,
                   struct uevent_action_s& key_event);
#else   // HAVE_UEVENT_BUTTONS
  void ProcessInput(const struct input_event& event);
#endif  // HAVE_UEVENT_BUTTONS
  void HandleKeyPress(uint16_t key_code,
                      const std::chrono::milliseconds& press_time);
  void HandleKeyRelease(uint16_t key_code,
                        const std::chrono::milliseconds& release_time);
  bool HandleHoldTimerExpiry(int timer_fd);
  void SendButtonHoldEvent(ButtonEvent button_event,
                           const std::string& button_name);
  void SendButtonPressedEvent(ButtonEvent button_event,
                              const std::string& button_name);

  bool processing_keys_;
  KeyCombo keys_pressed_;
  std::map<uint16_t, std::chrono::milliseconds> key_press_times_;
  struct itimerspec long_hold_duration_;
  struct itimerspec very_long_hold_duration_;
};

ButtonManager::ButtonManager(adk::msg::AdkMessageService* message_service_ptr,
                             posix::FileSystemInterface* file_system)
    : self_(new Private(message_service_ptr, file_system)) {}

// Destructor - Must be in same compilation unit as self_ is constructed
ButtonManager::~ButtonManager() {}

bool ButtonManager::Run(bool test_mode) {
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

  // Start the message service on the IPC
  if (!self_->message_service_->Initialise()) {
    ADK_LOG_ERROR("Failed to initialise ADK message service");
    return false;
  }

#ifdef HAVE_UEVENT_BUTTONS
  if (self_->button_config_.GetInputButtonsCount() == 0) {
    ADK_LOG_INFO("No configured uevent buttons");
    return false;
  }
#else   // HAVE_UEVENT_BUTTONS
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
#endif  // HAVE_UEVENT_BUTTONS

  // Set up timer_fd's to provide access to timers in poll() event loop
  self_->long_hold_timer_ =
      self_->file_system_->TimerCreate(CLOCK_BOOTTIME_ALARM, 0);
  if (self_->long_hold_timer_ < 0) {
    ADK_LOG_ERROR("Error creating long hold timer file descriptor");
    self_->Cleanup(kInitStateInputDevicesOpen);
    return false;
  }
  self_->very_long_hold_timer_ =
      self_->file_system_->TimerCreate(CLOCK_BOOTTIME_ALARM, 0);
  if (self_->very_long_hold_timer_ < 0) {
    ADK_LOG_ERROR("Error creating very long hold timer file descriptor");
    self_->Cleanup(kInitStateOneTimerCreated);
    return false;
  }

  // Set up a self-pipe to allow exiting of the event handler poll() loop
  if (self_->file_system_->Pipe(self_->self_pipe_, O_NONBLOCK) < 0) {
    ADK_LOG_ERROR("Error opening self-pipe");
    self_->Cleanup(kInitStateBothTimersCreated);
    return false;
  }

  // Start event handler in a separate thread
  self_->running_ = true;
#ifdef HAVE_UEVENT_BUTTONS
  if (test_mode) {
    self_->event_handler_thread_ =
        std::thread([this]() { self_->EventHandlerTestStub(); });
  } else {
    self_->event_handler_thread_ =
        std::thread([this]() { self_->EventHandler(); });
  }
#else   // HAVE_UEVENT_BUTTONS
  //unused variable
  (void)(test_mode);
  self_->event_handler_thread_ =
      std::thread([this]() { self_->EventHandler(); });
#endif  // HAVE_UEVENT_BUTTONS
  return true;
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

// Perform cleanup (close open file descriptors etc), depending on how far
// through the initialisation process we got
void ButtonManager::Private::Cleanup(InitState from_state) {
  switch (from_state) {
    case kInitStateFullyInitialised:
    case kInitStateSelfPipeOpen:
      // Close both ends of the self-pipe
      for (int i = 0; i < posix::kPipeSize; i++) {
        if (file_system_->Close(self_pipe_[i]) < 0) {
          ADK_LOG_ERROR("Error closing self-pipe file descriptor: %d",
                        self_pipe_[i]);
        }
      }
      // Fall through

    case kInitStateBothTimersCreated:
      // Close the very long hold timer_fd
      if (file_system_->Close(very_long_hold_timer_) < 0) {
        ADK_LOG_ERROR("Error closing very long hold timer file descriptor: %d",
                      very_long_hold_timer_);
      }
      // Fall through

    case kInitStateOneTimerCreated:
      // Close the long hold timer_fd
      if (file_system_->Close(long_hold_timer_) < 0) {
        ADK_LOG_ERROR("Error closing long hold timer file descriptor: %d",
                      long_hold_timer_);
      }
      // Fall through

    case kInitStateInputDevicesOpen: {
      // Close input device file descriptors
      for (auto& input_device : input_devices_) {
        if (file_system_->Close(input_device) < 0) {
          ADK_LOG_ERROR("Error closing input device file descriptor: %d",
                        input_device);
        }
      }
      // Fall through
    }

    default:
      break;
  }
}

// Replace EventHandler depending on the platform capabilities
#ifdef HAVE_UEVENT_BUTTONS
#ifdef TEST_UEVENT
char press_test[] =
    "pressed@\0HOME=/\0PATH=/sbin:/bin:/usr/sbin:/usr/"
    "bin\0SUBSYSTEM=button\0ACTION=pressed\0BUTTON=wps\0SEEN=12\0SEQNUM=1454\0";
char release_test[] =
    "released@\0HOME=/\0PATH=/sbin:/bin:/usr/sbin:/usr/"
    "bin\0SUBSYSTEM=button\0ACTION=released\0BUTTON=wps\0SEEN=106\0SEQNUM="
    "1455\0";
void ButtonManager::Private::TestProcessInput() {
  ADK_LOG_DEBUG("test process input");
  ADK_LOG_DEBUG("Press buf size %d", sizeof(press_test));
  ProcessInput(press_test, sizeof(press_test));
  ProcessInput(release_test, sizeof(release_test));
  ADK_LOG_DEBUG("test process input done");
}
#endif  // TEST_UEVENT

#define BUFFER_SIZE 16 * 1024

#ifndef SO_RCVBUFFORCE
#define SO_RCVBUFFORCE 33
#endif  // SO_RCVBUFFORCE

enum { RCVBUF = 2 * 1024 * 1024 };

// Entry point to the main input event handler loop (does not return until
// Stop() is called). Provides the core functionality of the button manager.
// in this case it reads from a stub file
//
// A simple test for this is
// echo -e
// "pressed@\0HOME=/\0PATH=/sbin:/bin:/usr/sbin:/usr/bin\0SUBSYSTEM=button\0ACTION=pressed\0BUTTON=mute\0SEEN=12\0SEQNUM=1454\0"
// >> /tmp/button_manager.pipe echo -e
// "released@\0HOME=/\0PATH=/sbin:/bin:/usr/sbin:/usr/bin\0SUBSYSTEM=button\0ACTION=released\0BUTTON=mute\0SEEN=106\0SEQNUM=1455\0"
// >> /tmp/button_manager.pipe
void ButtonManager::Private::EventHandlerTestStub() {
#define TEST_BUFFER_SIZE 1024
  char netbuf[TEST_BUFFER_SIZE];

  // Set up read file descriptors for poll()
  enum {
    kPollSelfPipe = 0,
    kPollLongHoldTimer,
    kPollVeryLongHoldTimer,
    kPollInputButtons,
    kPollMax
  };
  struct pollfd poll_fds[kPollMax];
  poll_fds[kPollSelfPipe] = {self_pipe_[posix::kPipeReadFd], POLLIN, 0};
  poll_fds[kPollLongHoldTimer] = {long_hold_timer_, POLLIN, 0};
  poll_fds[kPollVeryLongHoldTimer] = {very_long_hold_timer_, POLLIN, 0};

  std::string file_pipe_name = TEST_FILE_PIPE;  // note file path set in cmake.

  // Create an FD for the netlink kernel events
  mkfifo(file_pipe_name.c_str(), 0666);

  poll_fds[kPollInputButtons].fd = file_system_->Open(file_pipe_name, O_RDONLY);
  if (poll_fds[kPollInputButtons].fd <= 0) {
    ADK_LOG_ERROR("failed to open test pipe errno = %d", errno);
    Cleanup(kInitStateFullyInitialised);
    return;
  }

  /* Set up the file polling options */
  poll_fds[kPollInputButtons].events = POLLIN /*|POLLPRI*/;
  poll_fds[kPollInputButtons].revents = 0;

  // Start event reading poll() loop
  while (running_) {
    // Block until poll() detects activity on a file descriptor
    if (file_system_->Poll(poll_fds, kPollMax, -1) <= 0) {
      // Error - probably a signal interrupt so break out
      ADK_LOG_WARNING("poll failed errno = %d", errno);
      break;
    }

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

    // Check if it was triggered by the long hold timer
    if (poll_fds[kPollLongHoldTimer].revents & POLLIN) {
      // It was, handle the timer expiry
      if (!HandleHoldTimerExpiry(long_hold_timer_)) break;
    } else if (poll_fds[kPollLongHoldTimer].revents) {
      // Some error occurred, exit cleanly in any case
      ADK_LOG_ERROR("poll error on long hold timer: %d",
                    poll_fds[kPollLongHoldTimer].revents);
      break;
    }

    // Check if it was triggered by the very long hold timer
    if (poll_fds[kPollVeryLongHoldTimer].revents & POLLIN) {
      // It was, handle the timer expiry
      if (!HandleHoldTimerExpiry(very_long_hold_timer_)) break;
    } else if (poll_fds[kPollVeryLongHoldTimer].revents) {
      // Some error occurred, exit cleanly in any case
      ADK_LOG_ERROR("poll error on very long hold timer: %d",
                    poll_fds[kPollVeryLongHoldTimer].revents);
      break;
    }

    // Otherwise, poll() must have detected an event from an input device
    if (poll_fds[kPollInputButtons].revents & POLLIN) {
      int len =
          file_system_->Read(poll_fds[kPollInputButtons].fd, netbuf, TEST_BUFFER_SIZE - 1);
      char* end;
      if (len > 0) {
        end = netbuf + len;
        *end = '\0';
        // Process the input event
        ProcessInput(netbuf, len);
      }
    }

    // we have a hangup signal, this is when the other end has closed the
    // file pipe, just close and reopen it.
    if ((poll_fds[kPollInputButtons].revents & POLLHUP)) {
      file_system_->Close(poll_fds[kPollInputButtons].fd);
      poll_fds[kPollInputButtons].fd = file_system_->Open(file_pipe_name, O_RDONLY);
      if (poll_fds[kPollInputButtons].fd <= 0) {
        ADK_LOG_ERROR("failed to reopen test pipe errno = %d", errno);
        break;
      }
    }
  }

  // Clean up, close input device file descriptor
  if (file_system_->Close(poll_fds[kPollInputButtons].fd) < 0) {
    ADK_LOG_ERROR("Error closing netlink socket");
  }

  // Close all other file descriptors
  Cleanup(kInitStateFullyInitialised);
}

// Entry point to the main input event handler loop (does not return until
// Stop() is called). Provides the core functionality of the button manager.
void ButtonManager::Private::EventHandler() {
  struct sockaddr_nl sa;
  int netlink_fd;
  int nlbufsize = 512 * 1024;

#ifdef TEST_UEVENT
  TestProcessInput();
  return;
#endif  // TEST_UEVENT
  // Subscribe for UEVENT kernel messages
  sa.nl_family = AF_NETLINK;
  sa.nl_pad = 0;
  sa.nl_pid = getpid();
  sa.nl_groups = 1 << 0;

  // Create an FD for the netlink kernel events
  netlink_fd =
      socket(PF_NETLINK, SOCK_DGRAM | SOCK_CLOEXEC, NETLINK_KOBJECT_UEVENT);
  bind(netlink_fd, reinterpret_cast<struct sockaddr*>(&sa), sizeof(sa));

  setsockopt(netlink_fd, SOL_SOCKET, SO_RCVBUF, &nlbufsize, sizeof(nlbufsize));
  setsockopt(netlink_fd, SOL_SOCKET, SO_RCVBUFFORCE, &nlbufsize,
             sizeof(nlbufsize));

  // Set up read file descriptors for poll()
  enum {
    kPollSelfPipe = 0,
    kPollLongHoldTimer,
    kPollVeryLongHoldTimer,
    kPollInputDevicesBase,
    kPollMax
  };
  struct pollfd poll_fds[kPollMax];
  poll_fds[kPollSelfPipe] = {self_pipe_[posix::kPipeReadFd], POLLIN, 0};
  poll_fds[kPollLongHoldTimer] = {long_hold_timer_, POLLIN, 0};
  poll_fds[kPollVeryLongHoldTimer] = {very_long_hold_timer_, POLLIN, 0};
  poll_fds[kPollInputDevicesBase] = {netlink_fd, POLLIN, 0};

  // Start event reading poll() loop
  while (running_) {
    bool error = false;
    // In many cases, a system sits for *days* waiting
    // for a new uevent notification to come in.
    // We use a fresh mmap so that buffer is not allocated
    // until kernel actually starts filling it.
    char* netbuf = reinterpret_cast<char*>(
        mmap(nullptr, BUFFER_SIZE, PROT_READ | PROT_WRITE,
             MAP_PRIVATE | MAP_ANON, /* ignored: */ -1, 0));
    if (netbuf == MAP_FAILED) {
      perror("mmap");
    }

    // Block until poll() detects activity on a file descriptor
    system_wake_lock_toggle(false, kWakelockThread, 0);
    if (file_system_->Poll(poll_fds, kPollMax, -1) <= 0) {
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

    // Check if it was triggered by the long hold timer
    if (poll_fds[kPollLongHoldTimer].revents & POLLIN) {
      // It was, handle the timer expiry
      if (!HandleHoldTimerExpiry(long_hold_timer_)) break;
    } else if (poll_fds[kPollLongHoldTimer].revents) {
      // Some error occurred, exit cleanly in any case
      ADK_LOG_ERROR("poll error on long hold timer: %d",
                    poll_fds[kPollLongHoldTimer].revents);
      break;
    }

    // Check if it was triggered by the very long hold timer
    if (poll_fds[kPollVeryLongHoldTimer].revents & POLLIN) {
      // It was, handle the timer expiry
      if (!HandleHoldTimerExpiry(very_long_hold_timer_)) break;
    } else if (poll_fds[kPollVeryLongHoldTimer].revents) {
      // Some error occurred, exit cleanly in any case
      ADK_LOG_ERROR("poll error on very long hold timer: %d",
                    poll_fds[kPollVeryLongHoldTimer].revents);
      break;
    }

    // Otherwise, poll() must have detected an event from an input device
    if (poll_fds[kPollInputDevicesBase].revents & POLLIN) {
      int len = file_system_->Read(netlink_fd, netbuf, BUFFER_SIZE - 1);
      char* end;
      if (len < 0) {
        ADK_LOG_ERROR("Uevent read error");
        error = true;
      } else {
        end = netbuf + len;
        *end = '\0';
        // Process the input event
        ProcessInput(netbuf, len);
      }
    }

    // Free mmap memory
    munmap(netbuf, BUFFER_SIZE);

    // Check if it was triggered by an error on this input device
    if (poll_fds[kPollInputDevicesBase].revents & ~POLLIN) {
      ADK_LOG_ERROR("poll error on input device: %d",
                    poll_fds[kPollInputDevicesBase].revents);
      error = true;
      break;
    }

    if (error) {
      break;
    }
  }

  // Clean up, close input device file descriptor
  if (file_system_->Close(netlink_fd) < 0) {
    ADK_LOG_ERROR("Error closing netlink socket");
  }

  // Close all other file descriptors
  Cleanup(kInitStateFullyInitialised);

  // release the wakelock
  system_wake_lock_toggle(false, kWakelockThread, 0);
}

bool ButtonManager::Private::ExtractValue(std::vector<std::string>& list,
                                          const std::string& key,
                                          std::string& value) {
  int pos = 0;
  bool found_key = false;
  std::string temp;
  //  pos = block.find(key);
  //  temp =
  //  block.find_first_not_of("0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_.",
  //  pos + key.length()); if ((pos == std::string::npos) || (temp ==
  //  std::string::npos)) {
  //    return false;
  //  }
  for (std::vector<std::string>::iterator it = list.begin(); it != list.end();
       ++it) {
    if ((pos = (*it).find(key, 0)) != std::string::npos) {
      found_key = true;
      temp = *it;
      break;
    }
  }

  if (!found_key) {
    return false;
  }

  pos += key.length();
  value = temp.substr(pos);

  return true;
}

static bool FindInList(std::vector<std::string>& list, std::string seek) {
  for (std::vector<std::string>::iterator it = list.begin(); it != list.end();
       ++it) {
    if ((*it).find(seek, 0) != std::string::npos) {
      return true;
    }
  }
  return false;
}

bool ButtonManager::Private::ParseUevent(std::vector<std::string>& event_info,
                                         struct uevent_action_s& key_event) {
  // string comes in in this format:
  std::string subs;
  // Now parse the uevent
  // We are looking for the following:
  // Each uevent starts with "ACTION@/path"
  // (which we currently ignore),
  // followed by environment variables.
  // read buf: pressed@
  //
  // ----HOME=/----
  // ----PATH=/sbin:/bin:/usr/sbin:/usr/bin----
  // ----SUBSYSTEM=button----
  // ----ACTION=pressed----
  // ----BUTTON=wps----
  // ----SEEN=12----
  // ----SEQNUM=1454----
  //
  // check this message is intended for us if not just return

  if (!FindInList(event_info, "SUBSYSTEM=button")) {
    return false;
  }

  if (!FindInList(event_info, "pressed") &&
      !FindInList(event_info, "released")) {
    ADK_LOG_DEBUG("Error parsing uevent - not a pressed or released event\n");
    return false;
  }

  if (!ExtractValue(event_info, "BUTTON=", subs)) {
    ADK_LOG_DEBUG("Error parsing uevent - button= not found\n");
    return false;
  }

  // call button_config->map(subs) to get the key_event.keycode from the string
  if (!button_config_.GetButtonEnum(subs, key_event.keycode)) {
    ADK_LOG_DEBUG("Error parsing ulink event - enum value not found\n");
    return false;
  }

  if (!ExtractValue(event_info, "ACTION=", subs)) {
    ADK_LOG_DEBUG("Error parsing uevent - ACTION= missing in message\n");
    return false;
  }
  if (subs == "pressed") {
    key_event.keypress = true;
  } else if (subs == "released") {
    key_event.keypress = false;
  } else {
    return false;
  }

  if (!ExtractValue(event_info, "SEEN=", subs)) {
    ADK_LOG_DEBUG("Error parsing uevent - SEEN= missing in message\n");
    return false;
  }
  // The driver provides "SEEN", which is the time since the last button press in
  // seconds this is unique for each button. Ignore the pressed time and set it to 0,
  // that means the release time is our pressed duration in seconds.
  if (key_event.keypress) {
    key_event.event_time_ms = 0;
  } else {
    key_event.event_time_ms = std::stoul(subs) * 1000;
  }
  return true;
}

// Process uevents and call the appropriate handler.
void ButtonManager::Private::ProcessInput(const char* k_str, int len) {
  struct uevent_action_s ev;
  // Calculate event time in milliseconds from posix timeval c struct
  std::vector<std::string> env_list;

  const char* s = k_str;
  const char* end = s + len;
  while (s < end) {
    if (strchr(s, '=')) {
      env_list.push_back(s);
    }
    s += strlen(s) + 1;
  }

  if (ParseUevent(env_list, ev)) {
    auto event_time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::milliseconds(ev.event_time_ms));
    if (ev.keypress) {
      HandleKeyPress(ev.keycode, event_time_ms);
    } else {
      HandleKeyRelease(ev.keycode, event_time_ms);
    }
  }
}
#else   // HAVE_UEVENT_BUTTONS
// Entry point to the main input event handler loop (does not return until
// Stop() is called). Provides the core functionality of the button manager.
void ButtonManager::Private::EventHandler() {
  // Set up read file descriptors for poll()
  enum {
    kPollSelfPipe = 0,
    kPollLongHoldTimer,
    kPollVeryLongHoldTimer,
    kPollInputDevicesBase
  };
  const unsigned int num_poll_fds =
      kPollInputDevicesBase + input_devices_.size();
  struct pollfd poll_fds[num_poll_fds];
  poll_fds[kPollSelfPipe] = {self_pipe_[posix::kPipeReadFd], POLLIN, 0};
  poll_fds[kPollLongHoldTimer] = {long_hold_timer_, POLLIN, 0};
  poll_fds[kPollVeryLongHoldTimer] = {very_long_hold_timer_, POLLIN, 0};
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

    // Check if it was triggered by the self-pipe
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

    // Check if it was triggered by the long hold timer
    if (poll_fds[kPollLongHoldTimer].revents & POLLIN) {
      // It was, handle the timer expiry
      if (!HandleHoldTimerExpiry(long_hold_timer_)) break;
    } else if (poll_fds[kPollLongHoldTimer].revents) {
      // Some error occurred, exit cleanly in any case
      ADK_LOG_ERROR("poll error on long hold timer: %d",
                    poll_fds[kPollLongHoldTimer].revents);
      break;
    }

    // Check if it was triggered by the very long hold timer
    if (poll_fds[kPollVeryLongHoldTimer].revents & POLLIN) {
      // It was, handle the timer expiry
      if (!HandleHoldTimerExpiry(very_long_hold_timer_)) break;
    } else if (poll_fds[kPollVeryLongHoldTimer].revents) {
      // Some error occurred, exit cleanly in any case
      ADK_LOG_ERROR("poll error on very long hold timer: %d",
                    poll_fds[kPollVeryLongHoldTimer].revents);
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

  // Clean up, close all file descriptors
  Cleanup(kInitStateFullyInitialised);

  // release the wakelock
  system_wake_lock_toggle(false, kWakelockThread, 0);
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
#endif  // HAVE_UEVENT_BUTTONS

// Handle a press of a key with the given time stamp.
// Check if there is a mapping for the key and if so, record the press and time
void ButtonManager::Private::HandleKeyPress(
    uint16_t key_code, const std::chrono::milliseconds& press_time) {
  ADK_LOG_DEBUG("key pressed: %04x, at: %lld", key_code, press_time.count());

  if (!button_config_.MapContains(key_code)) {
    ADK_LOG_DEBUG("keycode not in map");
    // Key not in any combo - ignore
    return;
  }

  // Add key to pressed list and record its press time
  keys_pressed_.insert(key_code);
  key_press_times_[key_code] = press_time;

  if (!button_config_.MapContains(keys_pressed_)) {
    ADK_LOG_DEBUG("not a valid key combo");
    // Not a valid key combination, stop processing until all keys released
    processing_keys_ = false;

    // Cancel hold timers
    if (file_system_->TimerCancel(long_hold_timer_) < 0) {
      ADK_LOG_ERROR("Error clearing long hold timer");
    }
    if (file_system_->TimerCancel(very_long_hold_timer_) < 0) {
      ADK_LOG_ERROR("Error clearing very long hold timer");
    }
  }

  if (processing_keys_) {
    // Start hold timers (or reset them if already running)
    if (file_system_->TimerStart(long_hold_timer_, 0,
                                 &long_hold_duration_, nullptr) < 0) {
      ADK_LOG_ERROR("Error setting long hold timer");
    }
    if (file_system_->TimerStart(very_long_hold_timer_, 0,
                                 &very_long_hold_duration_, nullptr) < 0) {
      ADK_LOG_ERROR("Error setting very long hold timer");
    }
  }
}

// Handle a release of a key with the given time stamp.
// Calculate press duration, look up event and send it on the ADK IPC bus.
void ButtonManager::Private::HandleKeyRelease(
    uint16_t key_code, const std::chrono::milliseconds& release_time) {
  ADK_LOG_DEBUG("key released: %04x, at: %lld", key_code, release_time.count());
  if (keys_pressed_.count(key_code) == 0) {
    // No previous press for this key, ignore
    ADK_LOG_DEBUG("no record of previous press, ignore");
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
    if(!button_name.empty()) {
      ADK_LOG_DEBUG("Button name: %s, press duration: %lld ms",
                    button_name.c_str(), press_duration.count());
      // Send event out on ADK IPC bus
      SendButtonPressedEvent(button_event, button_name);
    } else {
      ADK_LOG_DEBUG("final key combo is not valid");
    }

    // Don't process any more keys until all are released
    processing_keys_ = false;

    // Cancel hold timers
    if (file_system_->TimerCancel(long_hold_timer_) < 0) {
      ADK_LOG_ERROR("Error clearing long hold timer");
    }
    if (file_system_->TimerCancel(very_long_hold_timer_) < 0) {
      ADK_LOG_ERROR("Error clearing very long hold timer");
    }
  }

  keys_pressed_.erase(key_code);
  key_press_times_.erase(key_code);

  if (keys_pressed_.empty()) {
    // All keys released, start processing key combinations again
    processing_keys_ = true;
  }
}

// Handle a button hold timer expiry. Read from the file descriptor, determine
// the currently held set of keys, and semd a button event if appropriate.
// Returns False if there is an error reading from the timer_fd, True otherwise.
bool ButtonManager::Private::HandleHoldTimerExpiry(int timer_fd) {
  // Read from the timer file descriptor to clear out data
  uint64_t num_expiries;
  if (file_system_->Read(timer_fd, &num_expiries, sizeof(num_expiries)) !=
      sizeof(num_expiries)) {
    ADK_LOG_ERROR("Error reading timer file descriptor: %d", timer_fd);
    return false;
  }

  if (!processing_keys_) {
    // Timer was cancelled between expiry and processing, ignore
    ADK_LOG_DEBUG("ignoring cancelled hold timer expiry");
    return true;
  }

  // Convert currently held set of keys into a logical button name
  auto button_name = button_config_.GetButtonName(keys_pressed_);

  // Determine which timer fired and send the appropriate button event
  if (timer_fd == long_hold_timer_) {
    SendButtonHoldEvent(kButtonEventLong, button_name);
  } else if (timer_fd == very_long_hold_timer_) {
    SendButtonHoldEvent(kButtonEventVeryLong, button_name);
  }

  return true;
}

// Send an ADK "hold" message for the given button, signifying that it has been
// held down for a length of time exceeding that defined by the specified button
// event, and is currently still being held down (it has not yet been released).
void ButtonManager::Private::SendButtonHoldEvent(
    ButtonEvent button_event, const std::string& button_name) {
  AdkMessage send_message;

  switch (button_event) {
    case kButtonEventLong: {
      auto long_hold = send_message.mutable_button_long_hold();
      long_hold->set_button(button_name);
      break;
    }
    case kButtonEventVeryLong: {
      auto very_long_hold = send_message.mutable_button_very_long_hold();
      very_long_hold->set_button(button_name);
      break;
    }
    default:
      ADK_LOG_ERROR("Invalid button hold event: %d", button_event);
      return;
  }

  message_service_->Send(send_message);
  auto dbus_args =
      adk::msg::oneof_id_to_dbus_args.at(send_message.adk_msg_case());

  ADK_LOG_DEBUG("Emit status signal: %s.%s, payload: button=\"%s\"",
                dbus_args.group.c_str(), dbus_args.name.c_str(),
                button_name.c_str());
}

// Send an ADK "pressed" message for a given button, signifying that it has been
// released, after being pressed for a length of time exceeding that defined by
// the specified button event.
void ButtonManager::Private::SendButtonPressedEvent(
    ButtonEvent button_event, const std::string& button_name) {
  AdkMessage send_message;

  switch (button_event) {
    case kButtonEventShort: {
      auto pressed = send_message.mutable_button_pressed();
      pressed->set_button(button_name);
      break;
    }
    case kButtonEventLong: {
      auto long_pressed = send_message.mutable_button_long_pressed();
      long_pressed->set_button(button_name);
      break;
    }
    case kButtonEventVeryLong: {
      auto very_long_pressed = send_message.mutable_button_very_long_pressed();
      very_long_pressed->set_button(button_name);
      break;
    }
    default:
      ADK_LOG_ERROR("Invalid button pressed event: %d", button_event);
      return;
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
