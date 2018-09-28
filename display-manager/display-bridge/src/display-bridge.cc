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

#include "display-bridge.h"
#include <adk/ipc/servicefactory.h>
#include <adk/ipc/servicelistener.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <functional>
#include <iostream>
#include <list>
#include <string>
#include "sse-server.h"
#define DEBUG

using std::cerr;
using std::endl;
using adk::display::DisplayBridge;
using adk::display::SSEServer;

struct DisplayBridge::Filter {
  Filter(std::string new_namespace, std::string new_name)
      : filter_namespace(new_namespace), filter_name(new_name) {}
  std::string filter_namespace;
  std::string filter_name;
};

struct DisplayBridge::Private {
  Private() : run_as_cgi(false) {}

  std::list<adk::ipc::Listener::DBusAdkMessageSignal::SubscriptionToken>
      command_handler_token_list;
  adk::ipc::Listener* ipc_stub_service_;
  SSEServer sse_server;
  bool run_as_cgi;
};

DisplayBridge::DisplayBridge(adk::ipc::Listener* ipc_stub_service)
    : self_(new Private()) {
  self_->ipc_stub_service_ = ipc_stub_service;
}

DisplayBridge::~DisplayBridge() {
#ifdef DEBUG
  std::cout << "~DisplayBridge()" << std::endl;
#endif  // DEBUG
}
bool DisplayBridge::Run() {
  // Bind this class instance of Load Listeners and create the function callback
  // object
  std::function<void(std::string)> f_ptr =
      std::bind(&DisplayBridge::LoadListeners, this, std::placeholders::_1);

  // Set the callback that the SSEServer should use when it receives a new
  // connection
  self_->sse_server.SetNewConnectionCallback(f_ptr);

  if (!self_->sse_server.StartServer(self_->run_as_cgi)) {
    return false;
  }

  return true;
}

void DisplayBridge::SetRunAsCGI(bool run_as_cgi) {
  self_->run_as_cgi = run_as_cgi;
}

bool DisplayBridge::Stop() {
  if (self_->sse_server.StopServer()) {
#ifdef DEBUG
    std::cout << "sse_server stopped" << std::endl;
#endif  // DEBUG
    return true;
  }
  return false;
}

void DisplayBridge::LoadListeners(const std::string& query_string) {
  // If there are any currently stored registered event handlers. Unregister
  // them.
  if (self_->command_handler_token_list.size() != 0) {
    for (adk::ipc::Listener::DBusAdkMessageSignal::SubscriptionToken token :
         self_->command_handler_token_list) {
      self_->ipc_stub_service_->UnregisterMessageListener(token);
    }
  }
  // Get a list of event namespace and name mappings from the input query string
  std::list<Filter> filter_list = GetFilterfromQuery(query_string);

  // For each mapping create and store a handler.
  for (const Filter& filter : filter_list) {
    adk::ipc::Listener::DBusMatchRuleArgs match_arg_command0{
        {0, filter.filter_namespace}, {1, filter.filter_name}};

#ifdef DEBUG
    std::cerr << "Creating Handler for dbus-match-args:"
              << filter.filter_namespace << " : " << filter.filter_name
              << std::endl;
#endif  // DEBUG
    // Register handler for the signals and matching arguments of interest.
    auto command_handler_token =
        self_->ipc_stub_service_->ListenMessageSignalWithArgs(
            [this](adk::ipc::Listener::AdkMessageSignalPayload command) {
              std::string namespace_ = std::get<0>(command);
              std::string name_ = std::get<1>(command);
              std::string payload_ = "";
              std::string send_string;
              auto payload_map = std::get<2>(command);
              std::map<std::string, std::string> decoded_map;
              std::map<std::string, core::dbus::types::Variant>::iterator
                  incomming_map_iterator;
              // Decode the incomming message and create a usable map
              incomming_map_iterator = payload_map.begin();
              while (incomming_map_iterator != payload_map.end()) {
                decoded_map[incomming_map_iterator->first] =
                    incomming_map_iterator->second.as<std::string>();
                incomming_map_iterator++;
              }

              std::map<std::string, std::string>::iterator it;
              // create the JSON format of the payload
              payload_ = "{";
              it = decoded_map.begin();
              if (it != decoded_map.end()) {
                payload_ += "\"" + it->first + "\":\"" + it->second + "\"";
                it++;
                while (it != decoded_map.end()) {
                  payload_ += ",\"" + it->first + "\":\"" + it->second + "\"";
                  it++;
                }
              }
              payload_ += "}";

              send_string = "{ \"namespace\":\"" + namespace_ +
                            "\", \"name\":\"" + name_ + "\", \"payload\":" +
                            payload_ + "}\r\n\r\n";
              // Send the event to the SSE server to handle
              self_->sse_server.SendEvent(send_string, "dbus");
#ifdef DEBUG
              std::cerr << send_string << std::endl;
#endif  // DEBUG
            },
            match_arg_command0);
    // Store the event handle so that it can be unregistered later.
    self_->command_handler_token_list.push_back(command_handler_token);
  }
}

std::list<DisplayBridge::Filter> DisplayBridge::GetFilterfromQuery(
    const std::string& query_string) {
  std::istringstream iss(query_string);
  std::list<Filter> return_list;

  std::string token;
  // get each ';' seperated value
  while (!std::getline(iss, token, ';').fail()) {
    // find the key/value pairs either side of the '='
    size_t pos = token.find('=');
    std::string ipc_namespace = (token.substr(0, pos));
    std::string ipc_name = token.substr(pos + 1);

    // push the Filter object unto the return list
    return_list.push_back(Filter(ipc_namespace, ipc_name));
  }
  return return_list;
}
