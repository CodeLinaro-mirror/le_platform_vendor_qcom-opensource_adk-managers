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

#ifndef DISPLAY_MANAGER_DISPLAY_BRIDGE_SRC_DISPLAY_BRIDGE_SERVICE_H_
#define DISPLAY_MANAGER_DISPLAY_BRIDGE_SRC_DISPLAY_BRIDGE_SERVICE_H_
#include <adk/ipc/servicefactory.h>
#include <adk/ipc/servicelistener.h>
#include <memory>
#include "display-bridge.h"
#include "sse-server.h"
namespace adk {
namespace display {
/**
  * @class DisplayBridgeService
  *
  * @brief DisplayBridgeService class inherites from the ipc::Listener object
  *and provides methods for registering callbacks to incomming IPC signals.
 **/

class DisplayBridgeService final : public ipc::Listener {
 public:
  // Needed by resolve_service_on_bus()
  typedef std::shared_ptr<DisplayBridgeService> Ptr;

 public:
  inline DisplayBridgeService()
      : ipc::Listener("com.qualcomm.qti.adk1.displaybridge"),
        display_bridge_(this) {}

  /**
    * @brief Set the Display Bridge to run in CGI Mode
    * @param[in] run_as_cgi set to true to run in CGI Mode
    */
  void SetRunAsCGI(bool run_as_cgi);
  /**
    * @brief Stop the Display Bridge Service
    * @returns True if the Display Bridge Service could be succesfully stopped.
    */
  bool Stop();

 private:
  // From Listener
  /**
    * @brief Overridden from the Listener. This is the entry point to running
    * the Display Bridge Service functionality
    * @returns True if the Display Bridge Service could be succesfully started.
    */
  bool StartSignalListeners() override;

  /**
    * @brief Display Bridge Object. This will be run when the Display Bridge
    * Service is started
    */
  DisplayBridge display_bridge_;
};
}  // namespace display
}  // namespace adk
#endif  // DISPLAY_MANAGER_DISPLAY_BRIDGE_SRC_DISPLAY_BRIDGE_SERVICE_H_
