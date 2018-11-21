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

#include <memory>
#include <string>
#include <list>
#include <adk/messages/messages.h>
#ifndef DISPLAY_MANAGER_DISPLAY_BRIDGE_SRC_DISPLAY_BRIDGE_H_
#define DISPLAY_MANAGER_DISPLAY_BRIDGE_SRC_DISPLAY_BRIDGE_H_

namespace adk {
namespace display {
/**
  * @class DisplayBridge
  *
  * @brief DisplayBridge class provides the IPC connection and the main body of
  * the Display Bridge functionality.
 **/

class DisplayBridge {
 public:
  /**
    * @brief Constructor for Display Bridge.
    * @param[in] ipc_stub_service Pointer to the Listener service.
    */
  DisplayBridge();
  ~DisplayBridge();

  /**
    * @brief Start the Display Bridge
    * @returns True if the Display Bridge could successfully be started.
    */
  bool Start();
  /**
    * @brief Set whether the display bridge should run as a CGI script or as a
   * standalone server.
    * @param[in] run_as_cgi If set to true the Display Bridge will run in CGI
   * mode
    */
  void SetRunAsCGI(bool run_as_cgi);
  /**
    * @brief Stop the Display Bridge
    * @returns True if the Display Bridge could be succesfully stopped.
    */
  bool Stop();

  /**
    * @brief This fucntion will unregister an existing registered listerner
   * event handlers. It will then reload its configuration based on the input
   * query string.
    * @param[in] query_string The query string from the web application
   * containing the listerner handlers to subscribe to.
    * @returns True If the listerners were succesfully registered.
    */
  void LoadListeners(const std::string& query_string);

  // Disallowing copy and assignment operations
  DisplayBridge(const DisplayBridge&) = delete;
  DisplayBridge& operator=(const DisplayBridge&) = delete;

 private:
  struct SubscriptionArgument;
  struct Private;

  std::unique_ptr<Private> self_; /*!< Private member data */
  /**
    * @brief This function decodes the query string format of
   * <namespace1>=<name1>;<namespace2>=<name2> received from the https query to
   * a filter list of IPC signals to subscribe to
    * @param[in] query_string The query string to extract the signals to
   * subscribe to from
    * @returns A list containing the filters to subscribe to.
    */
  std::list<SubscriptionArgument> GetSubscriptionsFromQuery(const std::string& query_string);

  void HandleMessage(const adk::msg::AdkMessage& command);
};
}  // namespace display
}  // namespace adk
#endif  // DISPLAY_MANAGER_DISPLAY_BRIDGE_SRC_DISPLAY_BRIDGE_H_
