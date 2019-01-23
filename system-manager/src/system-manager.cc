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
#include <string>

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

// handle the ADK message "system" group messages
void SystemManager::HandleSystemGroupMsg(const AdkMessage& message) {
    // get the type of the message, and handle accordingly
    switch (message.adk_msg_case()) {
        case AdkMessage::kSystemDeviceReboot: {
            ADK_LOG_INFO("Device reboot");
            std::string reboot_command = "/sbin/reboot";

            // handle message field
            if (message.system_device_reboot().has_display_message()) {
                // Display a message somewhere
            }

            // handle force field
            if (message.system_device_reboot().has_force_reboot()) {
                if (message.system_device_reboot().force_reboot()) {
                    reboot_command += " -f";
                }
            }

            // reboot the device
            std::system(reboot_command.c_str());
        } break;

        case AdkMessage::kSystemDeviceShutdown: {
            ADK_LOG_INFO("Device shutdown");
            std::string shutdown_command = "/sbin/shutdown";

            // handle message field
            if (message.system_device_shutdown().has_display_message()) {
                // Display a message somewhere
            }

            // handle the time field
            if (message.system_device_shutdown().has_delay_time()) {
                shutdown_command += " " + message.system_device_shutdown().delay_time();
            } else {
                shutdown_command += " now ";
            }

            // shutdown the device
            std::system(shutdown_command.c_str());
        } break;
    }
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
