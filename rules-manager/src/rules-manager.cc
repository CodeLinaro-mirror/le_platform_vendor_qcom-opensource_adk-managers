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

#include "rules-manager.h"
#include <unistd.h>  // sleep()
#include <functional>
#include <iostream>  // std::cout
#include <regex>
#include <string>
#include <tuple>
#include "adk/ipc/servicefactory.h"
#include "msgqueue.h"
#include "rules-manager-config.h"

#define DEBUG

namespace adk {
namespace rules {

struct RulesManager::Private {
  explicit Private(adk::rules::RulesManager* impl)
      : impl_(impl), database_file_(CONFIG_FILENAME) {}

  adk::rules::RulesManager* impl_;
  adk::MsgQueue<ipc::Emitter::AdkMessageSignalPayload> m_eventQ_;
  std::string database_file_;
  adk::ipc::Emitter* ipc_skeleton_service_;
  adk::ipc::Listener* ipc_stub_service_;
  bool running_;
  std::thread eventlistener_;
};
RulesManager::~RulesManager() = default;

RulesManager::RulesManager(ipc::Emitter* ipc_skeleton_service,
                           ipc::Listener* ipc_stub_service)
    : self_(new Private(this)) {
  self_->ipc_skeleton_service_ = ipc_skeleton_service;
  self_->ipc_stub_service_ = ipc_stub_service;
}

void RulesManager::RunEmitter() {
#ifdef DEBUG
  std::cout << "RulesManager::StartServerService()" << std::endl;
#endif  // DEBUG
  self_->eventlistener_ = std::thread([this]() { WorkerListenerThread(); });
}

void RulesManager::WorkerListenerThread() {
#ifdef DEBUG
  std::cout << "RulesManager::WorkerListenerThread()" << std::endl;
#endif  // DEBUG
  bool quit = false;
  while (!quit) {
    // Process any signals arriving to the event Q
    auto event = self_->m_eventQ_.remove();
    if (std::get<0>(event) == "RulesManager" &&
        std::get<1>(event) == "SIGINT") {
      quit = true;
      std::cout << "Rules Manager Server Thread Exiting" << std::endl;

    } else {
      self_->ipc_skeleton_service_->EmitMessageSignal(event);
#ifdef DEBUG
      std::cout << "RulesManager -> emitted AdkMessage signal with arguments "
                << std::get<0>(event) << " " << std::get<1>(event) << std::endl;
#endif  // DEBUG
    }
  }
}

bool RulesManager::RunListener() {
#ifdef DEBUG
  std::cout << "RulesManager::StartClientService()" << std::endl;
#endif  // DEBUG
  // Read all the rules from the config into the rules object
  // if there is no count key then the read will fail
  // if there are errors with individual rules then the the call will still
  // succeed. The failed key read will be ignored.

  RulesObject set_of_rules;
  std::cout << self_->database_file_ << std::endl;
  if (!set_of_rules.GetRulesFromConfig(self_->database_file_)) {
    std::cerr << "ERROR reading rules from config" << std::endl;
  }
#ifdef DEBUG
  // Print loaded rules:
  std::cout << "Rules Loaded from config database:" << std::endl;
  for (const SignalFilter& s : set_of_rules.signal_filter_list_) {
    std::cout << "Signal filter:" << std::endl;
    std::cout << s.emitter_namespace_ << std::endl;
    std::cout << s.name_ << std::endl;
    std::cout << std::endl << "Payload Rules:" << std::endl;
    for (const Rule& p : s.rule_list_) {
      std::cout << p.payload_ << std::endl;
      std::cout << p.output_.emitter_namespace_ << std::endl;
      std::cout << p.output_.name_ << std::endl;
      std::cout << std::endl;
    }
    std::cout << std::endl;
  }
  std::cout << "Creating listener objects with rules:" << std::endl;
#endif  // DEBUG
  // Create a listener object for each name and namespace signal dbus match rule
  for (const SignalFilter& signal : set_of_rules.signal_filter_list_) {
    adk::ipc::Listener::DBusMatchRuleArgs match_button_arg0{
        {0, signal.emitter_namespace_}, {1, signal.name_}};

    // self_->ipc_stub_service_->adk::ipc::Listener::ListenStatusSignalWithArgs(
    // //NA06
    self_->ipc_stub_service_->adk::ipc::Listener::ListenMessageSignalWithArgs(
        [this, signal](adk::ipc::Emitter::AdkMessageSignalPayload value) {
          // For each Rule in the SignalFilter check the if the payload
          // matches
          // the filter. If so add the output message to the event queue.
          // Extract variant payload map argument from the command signal
          auto payload_map = std::get<2>(value);
          std::map<std::string, std::string> check_map;
          std::map<std::string, core::dbus::types::Variant>::iterator
              variant_map_iterator;
          variant_map_iterator = payload_map.begin();
          while (variant_map_iterator != payload_map.end()) {
            check_map[variant_map_iterator->first] =
                variant_map_iterator->second.as<std::string>();
            variant_map_iterator++;
          }

          std::map<std::string, std::string>::iterator it;
          it = check_map.begin();
          std::cout << signal.emitter_namespace_ << " " << signal.name_
                    << " payloads:" << std::endl;
          while (it != check_map.end()) {
            std::cout << "KEY:" << it->first << " VALUE:" << it->second
                      << std::endl;
            it++;
          }

          for (const Rule& payload_rule : signal.rule_list_) {
            // match payload to rule payload regex
            std::map<std::string, std::string>::iterator it;
            it = check_map.find(payload_rule.key_);
            if (it != check_map.end()) {
              std::regex reg(payload_rule.payload_);
              std::string payload = it->second;

#ifdef DEBUG
              std::cout << "Handler called...  " << payload_rule.payload_
                        << " -> payload from map: " << payload << std::endl;
#endif  // DEBUG
              // if (std::regex_match(std::get<2>(value), reg)) {
              if (std::regex_match(payload, reg)) {
#ifdef DEBUG
                std::cout << "AdkStatus signal rule matched: "
                          << std::get<0>(value) << " " << std::get<1>(value)
                          << " \"" << payload << "\"" << std::endl;

                std::cout << "rule: " << signal.emitter_namespace_ << " "
                          << signal.name_ << " " << payload_rule.payload_
                          << " : ";
                std::cout << payload_rule.output_.emitter_namespace_ << " "
                          << payload_rule.output_.name_ << " " << std::endl;
#endif  // DEBUG
                auto output_msg = std::make_tuple(
                    payload_rule.output_.emitter_namespace_,
                    payload_rule.output_.name_, payload_rule.output_.payload_);
                // add output command to event queue for emitter thread.
                self_->m_eventQ_.add(output_msg);
              }
            }
          }
        },
        match_button_arg0);
  }
  return true;
}

void RulesManager::Stop() {
  std::map<std::string, core::dbus::types::Variant> empty_payload_map;
  auto stop_message =
      //      std::make_tuple("RulesManager", "SIGINT",empty_payload_map
      //                      core::dbus::types::Variant::encode<std::string>(""));
      std::make_tuple("RulesManager", "SIGINT", empty_payload_map);
  self_->m_eventQ_.add(stop_message);
  if (self_->eventlistener_.joinable()) self_->eventlistener_.join();
  return;
}

void RulesManager::SetDatabaseFile(std::string database_file) {
  self_->database_file_ = database_file;
}

}  // namespace rules
}  // namespace adk
