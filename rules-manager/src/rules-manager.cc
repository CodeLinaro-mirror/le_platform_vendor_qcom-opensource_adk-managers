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

#include "rules-manager.h"
#include <unistd.h>  // sleep()
#include <functional>
#include <iostream>
#include <regex>
#include <string>
#include <thread>
#include <tuple>
#include "google/protobuf/text_format.h"
#include "json-c/json.h"
#include "msgqueue.h"
#include "rules-manager-config.h"

#include <adk/wakelock.h>
#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDOUT
#define ADK_LOG_LEVEL adk_log_level::INFO
#include "adk/log.h"
#define DEBUG

using adk::msg::AdkMessageService;
using google::protobuf::Reflection;
using google::protobuf::Descriptor;
using google::protobuf::FieldDescriptor;
namespace adk {
namespace rules {

struct RulesManager::Private {
  explicit Private(adk::rules::RulesManager* impl)
      : impl_(impl),
        database_file_(CONFIG_FILENAME),
        message_service_(std::string("rules_manager")) {}

  adk::rules::RulesManager* impl_;
  adk::MsgQueue<ADK_Message_signal> m_eventQ_;
  std::string database_file_;
  bool running_;
  std::thread eventlistener_;
  AdkMessageService message_service_;
  const char* kEmitterBusName = "org.qualcomm.adk1.rulesmanager.server";
  const char* kListenerBusName = "org.qualcomm.adk1.rulesmanager.client";
};
RulesManager::~RulesManager() = default;

RulesManager::RulesManager() : self_(new Private(this)) {}

bool RulesManager::Start() {
#ifdef DEBUG
  ADK_LOG_INFO("RulesManager::StartClientService()");
#endif  // DEBUG
  // Read all the rules from the config into the rules object
  // if there is no count key then the read will fail
  // if there are errors with individual rules then the the call will still
  // succeed. The failed key read will be ignored.
  self_->message_service_.Initialise();
  RulesObject set_of_rules;
  if (!set_of_rules.GetRulesFromConfig(self_->database_file_)) {
    ADK_LOG_ERROR("Failed to read rules from config");
    return false;
  }
#ifdef DEBUG
  // Print loaded rules:
  ADK_LOG_INFO("Rules Loaded from config database:");

  for (const SignalFilter& s : set_of_rules.signal_filter_list_) {
    ADK_LOG_INFO("Message name:%s\nRules for message:", s.name_.c_str());
    for (const Rule& p : s.rule_list_) {
      if (p.rule_type == p.GENERAL) {
        ADK_LOG_INFO("Rule:%s\nSend Message:%s",
                     json_object_to_json_string(p.match_json),
                     p.output_proto_text.c_str());
      }
    }
  }
#endif  // DEBUG
  // Create a listener object for each name and namespace signal dbus match rule
  for (const SignalFilter& signal : set_of_rules.signal_filter_list_) {
    auto it = adk::msg::msg_name_to_oneof_id.find(signal.name_);
    if (it == adk::msg::msg_name_to_oneof_id.end()) {
      ADK_LOG_ERROR("Message: %s, does not exist in adk-messages",
                    signal.name_.c_str());
      continue;
    }
    AdkMessage::AdkMsgCase msg_case = it->second;

    self_->message_service_.Subscribe(
        msg_case, [this, signal](AdkMessage& dbus_received_message) {
          // acquire the wakelock
          system_wake_lock_toggle(true, kWakelockThread, 0);

          ADK_Message_signal handle_message;
          handle_message.adk_messsage_ = dbus_received_message;
          handle_message.rule_list_ = signal.rule_list_;
          handle_message.adk_messsage_.PrintDebugString();
          self_->m_eventQ_.add(handle_message);
        });
  }

  StartEmitterThread();
  return true;
}

void RulesManager::StartEmitterThread() {
#ifdef DEBUG
  ADK_LOG_INFO("RulesManager::StartServerService()");
#endif  // DEBUG
  self_->eventlistener_ = std::thread([this]() { WorkerEmitterThread(); });
}

void RulesManager::WorkerEmitterThread() {
#ifdef DEBUG
  ADK_LOG_INFO("RulesManager::WorkerListenerThread()");
#endif  // DEBUG
  bool quit = false;
  while (!quit) {
    // Process any signals arriving to the event Q
    system_wake_lock_toggle(false, kWakelockThread, 0);
    auto event = self_->m_eventQ_.remove();
    if (event.stop_) {
      quit = true;
      ADK_LOG_INFO("Rules Manager Server Thread Exiting");
    } else {
      ADK_LOG_INFO("Message received: %s",
                   event.adk_messsage_.DebugString().c_str());
      auto recv_refl = event.adk_messsage_.GetReflection();
      auto recv_desc = event.adk_messsage_.GetDescriptor();

      // Find the field number of the payload case.
      AdkMessage::AdkMsgCase my_payload_case =
          event.adk_messsage_.adk_msg_case();

      // Get the payload field descriptor from the payload case
      auto my_payload_field_descriptor =
          recv_desc->FindFieldByNumber(my_payload_case);

      // Get a message pointer for the payload
      const google::protobuf::Message* message = &recv_refl->GetMessage(
          event.adk_messsage_, my_payload_field_descriptor);

      for (auto rule : event.rule_list_) {
        // String to store output message
        std::string output_message;
        switch (rule.rule_type) {
          // Received message - volume_rule
          case rule.VOLUME: {
            // Assume all the volume rule message will have mandatory volume
            // field
            // Get the volume field and copy the value to emitting message
            // volume field
            VolumeRuleMessage(message, rule, output_message);
            break;
          }
          // Received message - direction_rule
          case rule.DIRECTION: {
            // Assume all the direction rule message will have mandatory angle
            // field
            // Get the angle filed and copy the value to emitting message
            // direction field
            DirectionRuleMessage(message, rule, output_message);
            break;
          }
          // Received message - general_rule
          case rule.GENERAL: {
            if (!GeneralRuleMessage(message, rule)) {
              continue;
            }
            output_message = rule.output_proto_text.c_str();
            break;
          }
          default:
            ADK_LOG_INFO("Rules Manager:: Rule not defined");
            break;
        }

        if (!output_message.empty()) {
          AdkMessage send_message;
          google::protobuf::TextFormat::ParseFromString(output_message,
                                                        &send_message);

          if (send_message.IsInitialized()) {
            ADK_LOG_INFO("Sending Message: %s",
                         send_message.DebugString().c_str());
            if (!self_->message_service_.Send(send_message)) {
              ADK_LOG_ERROR("Failed to send message");
            }
          } else {
            ADK_LOG_ERROR(
                "Message not initialised, required fields might not have been "
                "set");
          }
        }
      }
    }
  }
  ADK_LOG_INFO("Exiting WorkerEmitterThread");
  // acquire the wakelock  
}

// Method to generate emitting message with payload for general rule
bool RulesManager::GeneralRuleMessage(const google::protobuf::Message* message,
                                      Rule rule) {
  if (rule.match_json != nullptr) {
    if (!MatchMessage(message, rule.match_json)) {
      return false;
    }
  }
  return true;
}

// Method to generate emitting message with payload (updated direction filed)
void RulesManager::DirectionRuleMessage(
    const google::protobuf::Message* message, Rule rule,
    std::string& output_message) {
  // Get the received message direction field using reflection
  const Reflection* refl = message->GetReflection();
  const Descriptor* desc = message->GetDescriptor();
  const FieldDescriptor* field = desc->FindFieldByName(kDirection);
  if (field != nullptr) {
    auto direction = refl->GetInt32(*message, field);
    // Make sure direction angle between MIN=0 and MAX=359
    if (direction < kMinAngle) {
      direction = kMinAngle;
    } else if (direction > kMaxAngle) {
      direction = kMaxAngle;
    }
    // TODO:: replace regex with reflection to update emitting message filed
    std::regex re("(direction:)([A-Za-z0-9]+)");
    std::string direction_replacement("direction:" + std::to_string(direction));
    output_message = std::regex_replace(rule.output_proto_text.c_str(), re,
                                        direction_replacement);
  }
}

// Method to generate emitting message with payload (updated volume filed)
void RulesManager::VolumeRuleMessage(const google::protobuf::Message* message,
                                     Rule rule, std::string& output_message) {
  const double percent = 100.0;
  // Get the received message volume field using reflection
  const Reflection* refl = message->GetReflection();
  const Descriptor* desc = message->GetDescriptor();
  const FieldDescriptor* field = desc->FindFieldByName(kVolume);
  if (field != nullptr) {
    auto volume = refl->GetDouble(*message, field);
    // Convert volume to percent
    int final_volume = volume * percent;
    // Make sure volume percentage between MIN=0 and MAX=100
    if (final_volume < kMinVolumePercent) {
      final_volume = kMinVolumePercent;
    } else if (final_volume > kMaxVolumePercent) {
      final_volume = kMaxVolumePercent;
    }
    // TODO:: replace regex with reflection to update emitting message filed
    std::string percentage_volume = std::to_string(final_volume);
    std::regex re("(percent:)([A-Za-z0-9]+)");
    std::string volume_replacement("percent:" + percentage_volume);
    output_message = std::regex_replace(rule.output_proto_text.c_str(), re,
                                        volume_replacement);
  }
}

void RulesManager::Stop() {
  ADK_Message_signal stop_message;
  stop_message.stop_ = true;

  self_->m_eventQ_.add(stop_message);
  if (self_->eventlistener_.joinable()) self_->eventlistener_.join();

  return;
}

void RulesManager::SetDatabaseFile(std::string database_file) {
  self_->database_file_ = database_file;
}

bool RulesManager::MatchMessage(const google::protobuf::Message* message,
                                json_object* rule_object) {
  // Get the reflection and descriptor object for the message
  const Reflection* refl = message->GetReflection();
  const Descriptor* desc = message->GetDescriptor();
  json_object_object_foreach(rule_object, key, value) {
    // get a descriptor for the current field
    const FieldDescriptor* field = desc->FindFieldByName(key);
    if (field == nullptr) {
      return false;
    }
    // Check the type of the field
    switch (field->type()) {
      case FieldDescriptor::TYPE_STRING: {
        // If the field is repeated use the repeated field methods
        if (field->is_repeated()) {
          int repeated_count = refl->FieldSize(*message, field);
          int rule_array_count = json_object_array_length(value);
          // Check each rule in the array against all message array elements
          for (int j = 0; j < rule_array_count; j++) {
            bool found = false;

            std::string rule_string =
                json_object_get_string(json_object_array_get_idx(value, j));
            std::regex reg(rule_string);
            // Check rule against each message array element
            for (int i = 0; i < repeated_count; i++) {
              std::string message_string = refl->GetRepeatedString(*message, field, i);
              // Use regex to match strings
              if (std::regex_match(message_string, reg)) {
                found = true;
                // Rule value was found in the list. stop checking the rest of the
                // list for that value
                break;
              }
            }
            if (!found) {
              // If the rule value was not found in the list then return false
              // as the rule does not match.
              return false;
            }
          }
        } else {
          // Get the string for the field
          std::string message_string = refl->GetString(*message, field);
          std::string rule_string = json_object_get_string(value);

          std::regex reg(rule_string);
          // Use regex to match
          if (!std::regex_match(message_string, reg)) {
            // If the rule value does not regex match the message then return false
            // as the rule does not match.
            return false;
          }
        }
        break;
      }

      case FieldDescriptor::TYPE_INT32: {
        // Use the reflection object to get the data at the given field
        if (field->is_repeated()) {
          int repeated_count = refl->FieldSize(*message, field);
          int rule_array_count = json_object_array_length(value);

          for (int j = 0; j < rule_array_count; j++) {
            bool found = false;
            int32_t rule_int =
                json_object_get_int(json_object_array_get_idx(value, j));
            for (int i = 0; i < repeated_count; i++) {
              int32_t message_int = refl->GetRepeatedInt32(*message, field, i);
              if (message_int == rule_int) {
                found = true;
                // Rule value was found in the list. stop checking the rest of the
                // list for that value
                break;
              }
            }
            if (!found) {
              // If the rule value was not found in the list then return false
              // as the rule does not match.
              return false;
            }
          }
        } else {
          // Get both ints to verify they are equal
          int32_t message_int = refl->GetInt32(*message, field);
          int32_t rule_int = json_object_get_int(value);
          if (message_int != rule_int) {
            // If the rule value does not match the message value then return false
            // as the rule does not match.
            return false;
          }
        }
        break;
      }

      case FieldDescriptor::TYPE_INT64: {
        // Use the reflection object to get the data at the given field
        if (field->is_repeated()) {
          int repeated_count = refl->FieldSize(*message, field);
          int rule_array_count = json_object_array_length(value);

          for (int j = 0; j < rule_array_count; j++) {
            bool found = false;
            int64_t rule_int =
                json_object_get_int64(json_object_array_get_idx(value, j));
            for (int i = 0; i < repeated_count; i++) {
              int64_t message_int = refl->GetRepeatedInt64(*message, field, i);
              if (message_int == rule_int) {
                found = true;
                // Rule value was found in the list. stop checking the rest of the
                // list for that value
                break;
              }
            }
            if (!found) {
              // If the rule value was not found in the list then return false
              // as the rule does not match.
              return false;
            }
          }
        } else {
          // Get both ints to verify they are equal
          int64_t message_int = refl->GetInt64(*message, field);
          int64_t rule_int = json_object_get_int64(value);
          if (message_int != rule_int) {
            // If the rule value does not match the message value then return false
            // as the rule does not match.
            return false;
          }
        }
        break;
      }

      case FieldDescriptor::TYPE_UINT32: {
        // Use the reflection object to get the data at the given field
        if (field->is_repeated()) {
          int repeated_count = refl->FieldSize(*message, field);
          int rule_array_count = json_object_array_length(value);

          for (int j = 0; j < rule_array_count; j++) {
            bool found = false;
            uint32_t rule_int = static_cast<uint32_t>(json_object_get_int(json_object_array_get_idx(value, j)));
            for (int i = 0; i < repeated_count; i++) {
              uint32_t message_int = refl->GetRepeatedUInt32(*message, field, i);
              if (message_int == rule_int) {
                found = true;
                // Rule value was found in the list. stop checking the rest of the
                // list for that value
                break;
              }
            }
            if (!found) {
              // If the rule value was not found in the list then return false
              // as the rule does not match.
              return false;
            }
          }
        } else {
          // Get both ints to verify they are equal
          uint32_t message_int = refl->GetUInt32(*message, field);
          uint32_t rule_int = static_cast<uint32_t>(json_object_get_int(value));
          if (message_int != rule_int) {
            // If the rule value does not match the message value then return false
            // as the rule does not match.
            return false;
          }
        }
        break;
      }

      case FieldDescriptor::TYPE_UINT64: {
        // Use the reflection object to get the data at the given field
        if (field->is_repeated()) {
          int repeated_count = refl->FieldSize(*message, field);
          int rule_array_count = json_object_array_length(value);

          for (int j = 0; j < rule_array_count; j++) {
            bool found = false;
            uint64_t rule_int =
                static_cast<uint64_t>(json_object_get_int64(json_object_array_get_idx(value, j)));
            for (int i = 0; i < repeated_count; i++) {
              uint64_t message_int = refl->GetRepeatedUInt64(*message, field, i);
              if (message_int == rule_int) {
                found = true;
                // Rule value was found in the list. stop checking the rest of the
                // list for that value
                break;
              }
            }
            if (!found) {
              // If the rule value was not found in the list then return false
              // as the rule does not match.
              return false;
            }
          }
        } else {
          // Get both ints to verify they are equal
          uint64_t message_int = refl->GetUInt64(*message, field);
          uint64_t rule_int = static_cast<uint64_t>(json_object_get_int64(value));
          if (message_int != rule_int) {
            // If the rule value does not match the message value then return false
            // as the rule does not match.
            return false;
          }
        }
        break;
      }

      case FieldDescriptor::TYPE_BOOL: {
        // Use the reflection object to get the data at the given field
        bool message_bool = refl->GetBool(*message, field);
        bool rule_bool = json_object_get_boolean(value);
        if (message_bool != rule_bool) {
          // If the rule value does not match the message value then return false
          // as the rule does not match.
          return false;
        }
        break;
      }

      case FieldDescriptor::TYPE_MESSAGE: {
        if (field->is_repeated()) {
          int repeated_count = refl->FieldSize(*message, field);
          int rule_array_count = json_object_array_length(value);
          // Check each rule in the array against all message array elements
          for (int j = 0; j < rule_array_count; j++) {
            bool found = false;
            json_object* rule_array_obj = json_object_array_get_idx(value, j);
            // Check rule against each message array element
            for (int i = 0; i < repeated_count; i++) {
              if (MatchMessage(&refl->GetRepeatedMessage(*message, field, i),
                               rule_array_obj)) {
                found = true;
                // A message in the list matched against the rule stop checking the rest of the
                // list for that message
                break;
              }
            }
            if (!found) {
              // If a matching message was not found in the list then return false
              // as the rule does not match.
              return false;
            }
          }
        } else {
          // Recursively call this method
          if (!MatchMessage(&refl->GetMessage(*message, field), value)) {
            // If the rule value does not match the message value then return false
            // as the rule does not match.
            return false;
          }
        }
        break;
      }

      default:
      // If no handler exists for a message data type then rule cannot match and
      // should return false.
      return false;
    }
  }
  // If all of the checks passed and did not return false then the rule is a
  // match and returns true
  return true;
}

}  // namespace rules
}  // namespace adk
