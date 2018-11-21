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
#include "adk/message-service/adk-message-service.h"
#include "google/protobuf/util/json_util.h"
#include "sse-server.h"

#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDERR
#define ADK_LOG_LEVEL adk_log_level::INFO
#include "adk/log.h"

#define DEBUG

using adk::display::DisplayBridge;
using adk::display::SSEServer;
using adk::msg::AdkMessageService;
using adk::msg::AdkMessage;

struct DisplayBridge::SubscriptionArgument {
  enum SubscriptionType {Group = 0, MessageName = 1, Unknown = 2};
  SubscriptionArgument(SubscriptionType subscription_type, std::string argument)
      : subscription_type_(subscription_type), argument_(argument) {}
  SubscriptionType subscription_type_;
  std::string argument_;
};

struct DisplayBridge::Private {
  Private()
      : run_as_cgi(false), message_service_(std::string("display_bridge")) {}

  std::list<adk::msg::SubscriptionToken> command_handler_token_list;
  AdkMessageService message_service_;
  SSEServer sse_server;
  bool run_as_cgi;
};

DisplayBridge::DisplayBridge() : self_(new Private()) {}

DisplayBridge::~DisplayBridge() {
#ifdef DEBUG
  ADK_LOG_INFO("~DisplayBridge()");
#endif  // DEBUG
}
bool DisplayBridge::Start() {
  // Bind this class instance of Load Listeners and create the function callback
  // object
  if (!self_->message_service_.Initialise()) {
    return false;
  }
  std::function<void(std::string)> load_listener_callback =
      std::bind(&DisplayBridge::LoadListeners, this, std::placeholders::_1);

  // Set the callback that the SSEServer should use when it receives a new
  // connection
  self_->sse_server.SetNewConnectionCallback(load_listener_callback);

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
    ADK_LOG_INFO("sse_server stopped");
#endif  // DEBUG
    return true;
  }
  return false;
}

void DisplayBridge::LoadListeners(const std::string& query_string) {
  // If there are any currently stored registered event handlers. Unregister
  // them.
  if (self_->command_handler_token_list.size() != 0) {
    for (auto token : self_->command_handler_token_list) {
      self_->message_service_.Unsubscribe(token);
    }
  }
  // Get a list of event namespace and name mappings from the input query string
  std::list<SubscriptionArgument> subscription_list = GetSubscriptionsFromQuery(query_string);
  // For each mapping create and store a handler.
  for (const SubscriptionArgument& subscription_argument : subscription_list) {
    adk::msg::SubscriptionToken token;
    if (subscription_argument.subscription_type_ == DisplayBridge::SubscriptionArgument::Group) {
#ifdef DEBUG
      ADK_LOG_INFO("Display Manager: Subscribing to group: %s", subscription_argument.argument_.c_str());
#endif  // DEBUG
      // Register handler for the group of interest.
      self_->message_service_.Subscribe(
          subscription_argument.argument_,
          std::bind(&DisplayBridge::HandleMessage, this, std::placeholders::_1),
          &token);
      self_->command_handler_token_list.push_back(token);
    }

    if (subscription_argument.subscription_type_ == DisplayBridge::SubscriptionArgument::MessageName) {
#ifdef DEBUG
      ADK_LOG_INFO("Display Manager: Subscribing to message: %s", subscription_argument.argument_.c_str());
#endif  // DEBUG
      // Find the message case from the string name
      auto it = adk::msg::msg_name_to_oneof_id.find(subscription_argument.argument_);
      if (it == adk::msg::msg_name_to_oneof_id.end()) {
        ADK_LOG_ERROR("ERROR: Message not matched to one of id");
        continue;
      }
      AdkMessage::AdkMsgCase msg_case = it->second;
      // Register handler for the message of interest.
      self_->message_service_.Subscribe(
          msg_case,
          std::bind(&DisplayBridge::HandleMessage, this, std::placeholders::_1),
          &token);
      // Store the event handle so that it can be unregistered later.
      self_->command_handler_token_list.push_back(token);
    }
  }
}

void DisplayBridge::HandleMessage(const adk::msg::AdkMessage &command) {
  std::string payload;
  // create the JSON format of the payload
  google::protobuf::util::JsonOptions json_options;
  json_options.preserve_proto_field_names = true;
  google::protobuf::util::MessageToJsonString(command, &payload, json_options);
  std::string send_string = payload;
  // Send the event to the SSE server to handle
  self_->sse_server.SendEvent(send_string, "msg");
}

std::list<DisplayBridge::SubscriptionArgument> DisplayBridge::GetSubscriptionsFromQuery(
    const std::string& query_string) {
  std::istringstream iss(query_string);
  std::list<SubscriptionArgument> return_list;

  std::string token;
  // get each ';' seperated value
  while (!std::getline(iss, token, ';').fail()) {
    // find the key/value pairs either side of the '='
    size_t pos = token.find('=');
    std::string subscription_type_string = (token.substr(0, pos));
    std::string argument_string = token.substr(pos + 1);
    DisplayBridge::SubscriptionArgument::SubscriptionType subscription_type;
    if (subscription_type_string == "group") {
      subscription_type = DisplayBridge::SubscriptionArgument::Group;
    } else if (subscription_type_string == "name") {
      subscription_type = DisplayBridge::SubscriptionArgument::MessageName;
    } else {
      subscription_type = DisplayBridge::SubscriptionArgument::Unknown;
    }
    // push the Filter object unto the return list
    return_list.push_back(SubscriptionArgument(subscription_type, argument_string));
  }
  return return_list;
}
