/*
Copyright (c) 2019, The Linux Foundation. All rights reserved.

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

#include "system-manager.h"
#include <unistd.h>
#include <string>

#include <adk/wakelock.h>
#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDOUT
#define ADK_LOG_LEVEL adk_log_level::INFO
#include "adk/log.h"

using adk::msg::AdkMessageService;

namespace adk {
namespace system {

struct SystemManager::Private {
    Private()
        : database_file_(CONFIG_FILENAME), message_service_(std::string("system_manager")) {}

    std::string database_file_;
    AdkMessageService message_service_;
};
SystemManager::~SystemManager() = default;

SystemManager::SystemManager()
    : self_(new Private()) {}

bool SystemManager::Start() {
    ADK_LOG_INFO("Start()");

    if (!self_->message_service_.Initialise()) {
        return false;
    }

    // Subscribe to all the system group messages
    if (!self_->message_service_.Subscribe(adk::msg::kGroupSystem,
            std::bind(&SystemManager::HandleSystemGroupMsg, this, std::placeholders::_1))) {
        return false;
    }

    return true;
}

/*
 * creates a second process, and calls the named application
 * returns True if success, False if failed to fork, quits if exec fails
 */
static bool fork_and_exec(const char* path, const char* name, std::vector<const char*> vec_args) {
    pid_t pid;
    pid = fork();

    // check which process we are
    if (pid == -1) {
        // failed to fork
        return false;
    } else if (pid == 0) {
        // child process
        // build the argument array for the exec call
        vec_args.insert(vec_args.begin(), name);
        vec_args.push_back(NULL);
        execv(path, (char**)&vec_args[0]);
        // if execv fails, exit the child process
        ADK_LOG_ERROR("Could not exec");
        std::exit(0);
    } else {
        // parent process
        return true;
    }

    return false;
}

// handle the ADK message "system" group messages
void SystemManager::HandleSystemGroupMsg(const AdkMessage& message) {
    system_wake_lock_toggle(true, kWakelockMain, 0);
    // get the type of the message, and handle accordingly
    switch (message.adk_msg_case()) {
        case AdkMessage::kSystemDeviceReboot: {
            ADK_LOG_INFO("Device reboot");
            std::vector<const char*> reboot_args;

            // handle display_message field
            if (message.system_device_reboot().has_display_message()) {
                // Display a message somewhere
            }

            // handle force_reboot field
            if (message.system_device_reboot().has_force_reboot()) {
                if (message.system_device_reboot().force_reboot()) {
                    reboot_args.push_back("-f");
                }
            }

            // reboot the device
            if (!fork_and_exec("/sbin/reboot", "reboot", reboot_args)) {
                ADK_LOG_DEBUG("fork and exec failed");
            }
        } break;

        case AdkMessage::kSystemDeviceShutdown: {
            ADK_LOG_INFO("Device shutdown");
            std::vector<const char*> shutdown_args;

            // handle message field
            if (message.system_device_shutdown().has_display_message()) {
                // Display a message somewhere
            }

            // handle the time field
            if (message.system_device_shutdown().has_delay_time()) {
                shutdown_args.push_back(message.system_device_shutdown().delay_time().c_str());
            } else {
                shutdown_args.push_back("now");
            }

            // shutdown the device
            if (!fork_and_exec("/sbin/shutdown", "shutdown", shutdown_args)) {
                ADK_LOG_DEBUG("fork and exec failed");
            }
        } break;

        default:
          break;

    }
    system_wake_lock_toggle(false, kWakelockMain, 0);
}

void SystemManager::Stop() {
    // Do a clean shutdown of anything
    return;
}

void SystemManager::SetDatabaseFile(std::string database_file) {
    self_->database_file_ = database_file;
}

}  // namespace system
}  // namespace adk
