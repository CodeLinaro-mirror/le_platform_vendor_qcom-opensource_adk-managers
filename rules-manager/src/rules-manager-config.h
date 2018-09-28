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

#ifndef RULES_MANAGER_SRC_RULES_MANAGER_CONFIG_H_
#define RULES_MANAGER_SRC_RULES_MANAGER_CONFIG_H_
#include <list>
#include <map>
#include <string>
#include <core/dbus/stub.h>

namespace adk {
namespace rules {
/**
  * @class Message
  *
  * @brief Container class that contains the three elements that makes up a
  * message on the IPC.
  */
class Message {
 public:
  std::string emitter_namespace_;
  std::string name_;
  std::map<std::string, core::dbus::types::Variant> payload_;  // in regex form
  Message() {}
};

/**
  * @class Rule
  *
  * @brief Container class which maps an input payload filter to an output
  * message
  */
class Rule {
 public:
  std::string key_;
  std::string payload_;
  Message output_;
};

/**
  * @class SignalFilter
  *
  * @brief Container class which maps a list of payload rules to a namespace and
  * name to filter for using dbus match arguments
  */
class SignalFilter {
 public:
  std::string emitter_namespace_;
  std::string name_;
  std::list<Rule> rule_list_;
};

/**
  * @class RulesObject
  *
  * @brief All the configured SignalFilters should be stored in this class.
  */
class RulesObject {
 public:
  /**
    * @brief Load all rules from the configuration database file
    *
    * @returns True rules were successfully loaded
    * @param[in] database_file The database path from which to load from.
    */
  bool GetRulesFromConfig(std::string database_file);

 public:
  std::list<SignalFilter> signal_filter_list_;
  // std::map<Input_message, Output_message> rule_list;
 private:
  const int kMaxRuleCount_ = 100;
  const int kMaxFilterCount_ = 100;
};
}  // namespace rules
}  // namespace adk
#endif  // RULES_MANAGER_SRC_RULES_MANAGER_CONFIG_H_
