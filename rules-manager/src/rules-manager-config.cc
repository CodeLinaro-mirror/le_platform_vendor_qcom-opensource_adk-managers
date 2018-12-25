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
#include <iostream>
#include <istream>
#include <sstream>
#include <string>
#include "config-keys.h"

#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDOUT
#define ADK_LOG_LEVEL adk_log_level::INFO
#include "adk/log.h"
#define DEBUG

namespace adk {
namespace rules {

bool RulesObject::GetRulesFromConfig(std::string database_file) {
  // If any data is stored clear it.
  signal_filter_list_.clear();

  int rule_count, volume_rule_count, direction_rule_count;
  using adk::config::Config;
  std::unique_ptr<Config> config_ = adk::config::Config::Create(database_file);
  if (config_ == nullptr) {
    return false;
  }

  // Update signal filter queue with all the general rule messages
  if (!config_->Read(&rule_count, keys::kRulesCount)) {
    rule_count = 0;
    ADK_LOG_ERROR("Rules Manager::Config read for general rule count failed");
  }

  for (int i = 0; i < rule_count; i++) {
    std::string input_name;
    std::string input_json_string;
    std::string output_proto_string;

    if (!config_->Read(&input_name, i, keys::kRules, keys::kRulesSubName)) {
      continue;
    }
    if (!config_->Read(&input_json_string, i, keys::kRules,
                       keys::kRulesSubInputJsonMatch)) {
      continue;
    }
    if (!config_->Read(&output_proto_string, i, keys::kRules,
                       keys::kRulesSubOutputPayloadProto)) {
      continue;
    }

    Rule rule;
    rule.match_json = json_tokener_parse(input_json_string.c_str());
    rule.output_proto_text = output_proto_string;
    rule.rule_type = rule.GENERAL;

    bool match_exists = false;
    for (SignalFilter& signal : signal_filter_list_) {
      if (signal.name_ == input_name) {
        match_exists = true;
        signal.rule_list_.push_back(rule);
        break;
      }
    }
    if (!match_exists) {
      SignalFilter new_signal;
      new_signal.name_ = input_name;
      new_signal.rule_list_.push_back(rule);
      signal_filter_list_.push_back(new_signal);
    }
  }

  // Update signal filter queue with all the direction rule messages
  if (!config_->Read(&direction_rule_count, keys::kDirectionRulesCount)) {
    direction_rule_count = 0;
    ADK_LOG_ERROR("Rules Manager::Config read for direction rule count failed");
  }

  for (int i = 0; i < direction_rule_count; i++) {
    std::string direction_input_name;
    std::string direction_output_proto_string;

    if (!config_->Read(&direction_input_name, i, keys::kDirectionRules,
                       keys::kDirectionRulesSubName)) {
      continue;
    }

    if (!config_->Read(&direction_output_proto_string, i, keys::kDirectionRules,
                       keys::kDirectionRulesSubOutputPayloadProto)) {
      continue;
    }

    Rule direction_rule;
    direction_rule.output_proto_text = direction_output_proto_string;
    direction_rule.rule_type = direction_rule.DIRECTION;
    bool match_exists = false;

    for (SignalFilter& signal : signal_filter_list_) {
      if (signal.name_ == direction_input_name) {
        match_exists = true;
        signal.rule_list_.push_back(direction_rule);
        break;
      }
    }
    if (!match_exists) {
      SignalFilter direction_new_signal;
      direction_new_signal.name_ = direction_input_name;
      direction_new_signal.rule_list_.push_back(direction_rule);
      signal_filter_list_.push_back(direction_new_signal);
    }
  }

 // Update signal filter queue with all the volume rule messages
  if (!config_->Read(&volume_rule_count, keys::kVolumeRulesCount)) {
    volume_rule_count = 0;
    ADK_LOG_ERROR("Rules Manager::Config read for volume rule count failed");
  }

  for (int i = 0; i < volume_rule_count; i++) {
    std::string volume_input_name;
    std::string volume_output_proto_string;

    if (!config_->Read(&volume_input_name, i, keys::kVolumeRules,
                       keys::kVolumeRulesSubName)) {
      continue;
    }

    if (!config_->Read(&volume_output_proto_string, i, keys::kVolumeRules,
                       keys::kVolumeRulesSubOutputPayloadProto)) {
      continue;
    }

    Rule volume_rule;
    volume_rule.output_proto_text = volume_output_proto_string;
    volume_rule.rule_type = volume_rule.VOLUME;
    bool match_exists = false;

    for (SignalFilter& signal : signal_filter_list_) {
      if (signal.name_ == volume_input_name) {
        match_exists = true;
        signal.rule_list_.push_back(volume_rule);
        break;
      }
    }
    if (!match_exists) {
      SignalFilter volume_new_signal;
      volume_new_signal.name_ = volume_input_name;
      volume_new_signal.rule_list_.push_back(volume_rule);
      signal_filter_list_.push_back(volume_new_signal);
    }
  }

  int total_rule_count = rule_count + direction_rule_count + volume_rule_count;

  if (total_rule_count == 0) {
    return false;
  }

  return true;

}
}  // namespace rules
}  // namespace adk
