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
#include "sse-server.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstring>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#define RECEIVE_BUFFER_LENGTH 500

#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDERR
#define ADK_LOG_LEVEL adk_log_level::INFO
#include "adk/log.h"

#define DEBUG

using adk::display::SSEServer;
struct SSEServer::Private {
  explicit Private(int port_number) : port_no(port_number), run_as_cgi(false) {}
  int server_socket;
  int server_file_descriptor;
  int port_no;
  bool run;
  bool run_as_cgi;
  std::string query_string;
  std::thread listen_thread;
  std::function<void(std::string)> connection_callback;
};

SSEServer::SSEServer() : self_(new SSEServer::Private(kPortNumber)) {}

SSEServer::~SSEServer() {
  close(self_->server_socket);
  close(self_->server_file_descriptor);
#ifdef DEBUG
  ADK_LOG_INFO("SSE Server closed");
#endif  // DEBUG
}

bool SSEServer::StartServer(bool run_as_cgi) {
  self_->run_as_cgi = run_as_cgi;
  // If the program is running in CGI mode get the CGI query string from the
  // QUERY_STRING environment variable
  if (self_->connection_callback == 0) {
    ADK_LOG_ERROR("Server Started without callback");
    return false;
  }
  if (run_as_cgi) {
    char *environment_variable;
    if ((environment_variable = std::getenv("QUERY_STRING")) != NULL) {
      self_->connection_callback(environment_variable);
    } else {
      ADK_LOG_ERROR("QUERY_STRING environment variable not found");
      return false;
    }
    // Emit an event to tell the web application that the SSE server has started
    std::string header =
        "HTTP/1.1 200 OK\r\nAccess-Control-Allow-Origin: "
        "*\r\nContent-Type: "
        "text/event-stream\r\n\r\n";
    std::string event_string = "event: info\r\n";
    std::string data_string = "data: Display Bridge Launched\r\n\r\n";
    std::cout << header << event_string << data_string << std::endl;

  } else {
    // If the SSE server is running in server mode then create a tcp/ip socket
    // connection and start the thread listening to incomming connections
    int server_fd;
    self_->run = true;
    struct sockaddr_in address;
    int opt = 1;
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
      ADK_LOG_ERROR("Failed to create socket");
      close(server_fd);
      return false;
    }
    self_->server_file_descriptor = server_fd;

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt,
                   sizeof(opt))) {
      ADK_LOG_ERROR("Failed to set socket options");
      return false;
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(self_->port_no);

    // bind the socket to the address.
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
      ADK_LOG_ERROR("Failed to bind socket");
      return false;
    }
    // begin listening to incomming connections the backlog determines the
    // number of pending connections that cna exist
    if (listen(server_fd, kBacklog) < 0) {
      ADK_LOG_ERROR("Failed to begin listening for connections");
      return false;
    }
    // Start the connection handling thread.
    self_->listen_thread =
        std::move(std::thread{[this]() { ConnectionListenWorker(); }});
  }
  return true;
}

bool SSEServer::StopServer() {
  self_->run = false;
  // shutdown the the socket file descriptor so that the accept() will exit and
  // allow the thread to complete
  shutdown(self_->server_file_descriptor, 2);
  if (self_->listen_thread.joinable()) {
    self_->listen_thread.join();
    return true;
  }
  // Thread could not be closed
  return false;
}

bool SSEServer::SendEvent(const std::string &data,
                          const std::string &event_name) {
  std::string header =
      "HTTP/1.1 200 OK\r\nAccess-Control-Allow-Origin: "
      "*\r\nContent-Type: "
      "text/event-stream\r\n\r\n";
  std::string event_string = "event: " + event_name + "\r\n";
  std::string data_string = "data: " + data + "\r\n\r\n";

  ADK_LOG_INFO("Sending SSE Event:\n%s\n%s\n%s", header.c_str(),
               event_string.c_str(),
               data_string.c_str());
  // If running in CGI mode then send the SSE event to stdout
  if (self_->run_as_cgi) {
    std::cout << header;
    std::cout << event_string;
    std::cout << data_string;
  } else {
    // If running in server mode then send the SSE event using the server socket
    // connection.
    send(self_->server_socket, header.c_str(), strlen(header.c_str()),
         MSG_NOSIGNAL);

    send(self_->server_socket, event_string.c_str(),
         strlen(event_string.c_str()), MSG_NOSIGNAL);

    send(self_->server_socket, data_string.c_str(), strlen(data_string.c_str()),
         MSG_NOSIGNAL);
  }

  return true;
}

void SSEServer::ConnectionListenWorker() {
  int server_socket;
  struct sockaddr_in address;
  int addrlen = sizeof(address);
  while (self_->run) {
    // Will block on accept and wait for a new connetion request
    if ((server_socket =
             accept(self_->server_file_descriptor, (struct sockaddr *)&address,
                    reinterpret_cast<socklen_t *>(&addrlen))) < 0) {
      close(server_socket);
    } else {
#ifdef DEBUG
      // Print out the connecting ip address as known to the application
      char address_string[INET_ADDRSTRLEN];
      inet_ntop(AF_INET, &(address.sin_addr), address_string, INET_ADDRSTRLEN);
      ADK_LOG_INFO("Connection request from: %s", address_string);
#endif  // DEBUG
      // Block connections if not from localhost
      if (ntohl(address.sin_addr.s_addr) == kLocalHostAddress) {
        // Receive a new HTTP GET request
        char receive_buffer[RECEIVE_BUFFER_LENGTH] = {0};
        recv(server_socket, receive_buffer, sizeof(receive_buffer), 0);
#ifdef DEBUG
        ADK_LOG_INFO("RECEIVED: %s", receive_buffer);
#endif  // DEBUG
        // Update server_socket for active connection.
        self_->server_socket = server_socket;

        // Inform the web application that the Display bridge has started
        SendEvent("Display Bridge connected", "info");

        // extract the query string from the HTTP GET request string
        ParseString(std::string(receive_buffer), &self_->query_string);

        // call the stored callback. The callback should handle the query string
        // and subscribe to the display signals acordingly
        self_->connection_callback(self_->query_string);
      } else {
        close(server_socket);
      }
    }
  }
}

void SSEServer::SetNewConnectionCallback(
    std::function<void(std::string)> connection_callback) {
  self_->connection_callback = connection_callback;
}

void SSEServer::ParseString(const std::string &received_string,
                            std::string *return_string) {
  std::istringstream string_stream(received_string);

  std::string http_get_line;
  // remove first and second ' ' from HTTP GET string
  std::getline(string_stream, http_get_line, ' ');
  std::getline(string_stream, http_get_line, ' ');

  // The query string follows after the '?' in the GET request
  size_t pos = http_get_line.find('?');
  *return_string = http_get_line.substr(pos + 1);
}
