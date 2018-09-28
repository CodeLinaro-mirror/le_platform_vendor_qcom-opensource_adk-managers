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
#ifndef DISPLAY_MANAGER_DISPLAY_BRIDGE_SRC_SSE_SERVER_H_
#define DISPLAY_MANAGER_DISPLAY_BRIDGE_SRC_SSE_SERVER_H_
#include <functional>
#include <memory>
#include <string>

namespace adk {
namespace display {
/**
  * @class SSEServer
  *
  * @brief SSEServer class that handles the connection to the web application
  *front end and allows messages to be sent.
 **/
class SSEServer {
 public:
  SSEServer();
  ~SSEServer();

  /**
    * @brief Start the SSE Server. Set whether it should run in CGI mode or
    * Server mode.
    * @returns True if SSE server was successfully started.
    * @param[in] run_as_cgi set to true to make the SSE server run in CGI mode
    */
  bool StartServer(bool run_as_cgi);

  /**
    * @brief Stop the SSE Server. This method only needs to be called when
    * running in server mode
    * @returns True if the server was successfully stopped
    */
  bool StopServer();

  /**
    * @brief Decode the incoming HTTP GET request to extract the query string
    * @param[in] received_string The input HTTP GET string
    * @param[out] return_string The extracted query string
    *
    */
  void ParseString(const std::string& received_string,
                   std::string* return_string);

  /**
    * @brief Send a SSE event to the web application if running as a CGI script
   * this will send messages using stdout and if running as a server it will
   * send the messages using sockets
    * @param[in] data The SSE event data
    * @param[in] event_name The SSE event name
    *
    */
  bool SendEvent(const std::string& data, const std::string& event_name);

  /**
    * @brief Connection accept thread worker. This thread waits for a new
    * connection request and updates the socket file descriptor with the new
    * connection file handle
    *
    */
  void ConnectionListenWorker();

  /**
    * @brief Set the connection callback which will be called with the new query
    * string from the web application when a new connection is requested.
    * @param[in] ConnectionCallback A function pointer to a function returning
    * void and taking std::string as an argument
    *
    */
  void SetNewConnectionCallback(
      std::function<void(std::string)> ConnectionCallback);

 private:
  /**
    * @brief Port number to run the server on
    *
    */
  const int kPortNumber = 9000;
  const int kBacklog = 3;
  const int kLocalHostAddress = 2130706433;
  const int kReceiveBufferLength = 100;
  struct Private;

  std::unique_ptr<Private> self_; /*!< Private member data */
};
}  // namespace display
}  // namespace adk

#endif  // DISPLAY_MANAGER_DISPLAY_BRIDGE_SRC_SSE_SERVER_H_
