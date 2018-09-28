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

#include "rules-manager-config.h"
#include <adk/config/config.h>
#include <core/dbus/stub.h>
#include <iostream>
#include <istream>
#include <sstream>
#include <string>
#include "config-keys.h"

namespace adk {
namespace rules {

bool RulesObject::GetRulesFromConfig(std::string database_file) {
  // If any data is stored clear it.
  signal_filter_list_.clear();

  int rule_count;
  using adk::config::Config;
  std::unique_ptr<Config> config_ =
      adk::config::Config::Create(database_file);
  if (config_ == nullptr) {
    return false;
  }

  if (!config_->Read(&rule_count, keys::kRulesCount)) {
    return false;
  }
  if (rule_count > kMaxRuleCount_) {
    return false;
  }

  for (int i = 0; i < rule_count; i++) {
    std::string input_namespace;
    std::string input_name;
    std::string input_payload;
    std::string input_key;
    std::string output_namespace;
    std::string output_name;
    std::string output_payload;

    if (!config_->Read(&input_namespace, i, keys::kRules,
                      keys::kRulesSubNamespace)) {
      continue;
    }
    if (!config_->Read(&input_name, i, keys::kRules, keys::kRulesSubName)) {
      continue;
    }
    if (!config_->Read(&input_payload, i, keys::kRules,
                      keys::kRulesSubInputPayload)) {
      continue;
    }
    if (!config_->Read(&input_key, i, keys::kRules, keys::kRulesSubInputKey)) {
      continue;
    }
    if (!config_->Read(&output_namespace, i, keys::kRules,
                      keys::kRulesSubOutputNamespace)) {
      continue;
    }
    if (!config_->Read(&output_name, i, keys::kRules,
                      keys::kRulesSubOutputName)) {
      continue;
    }
    if (!config_->Read(&output_payload, i, keys::kRules,
                      keys::kRulesSubOutputPayload)) {
      continue;
    }

    Rule rule;
    rule.payload_ = input_payload;
    rule.key_ = input_key;
    rule.output_.emitter_namespace_ = output_namespace;
    rule.output_.name_ = output_name;
    std::map<std::string, core::dbus::types::Variant> output_payload_map;
    if (output_payload.length() == 0) {
      output_payload_map["key"] =
          core::dbus::types::Variant::encode<std::string>("");
    } else {
      std::istringstream iss(output_payload);
      std::string token;
      while (!std::getline(iss, token, ',').fail()) {
        size_t pos = token.find('=');
        std::string key = (token.substr(0, pos));
        std::string value = token.substr(pos + 1);
        output_payload_map[key] =
            core::dbus::types::Variant::encode<std::string>(value);
      }
    }
    rule.output_.payload_ = output_payload_map;

    bool match_exists = false;
    for (SignalFilter& signal : signal_filter_list_) {
      if (signal.emitter_namespace_ == input_namespace &&
          signal.name_ == input_name) {
        match_exists = true;
        signal.rule_list_.push_back(rule);
        break;
      }
    }
    if (!match_exists) {
      SignalFilter new_signal;
      new_signal.emitter_namespace_ = input_namespace;
      new_signal.name_ = input_name;
      new_signal.rule_list_.push_back(rule);
      signal_filter_list_.push_back(new_signal);
    }
  }
  return true;
}
}  // namespace rules
}  // namespace adk
