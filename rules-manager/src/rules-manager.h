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
#ifndef RULES_MANAGER_SRC_RULES_MANAGER_H_
#define RULES_MANAGER_SRC_RULES_MANAGER_H_
#include <list>
#include <map>
#include <string>

#include <list>
#include "adk/message-service/adk-message-service.h"
#include "json-c/json.h"
#include "rules-manager-config.h"

namespace adk {
namespace rules {
// Wakelock name
const std::string kWakelockMain = "adk.rules-manager.main";
const std::string kWakelockThread = "adk.rules-manager.thread";

using adk::msg::AdkMessage;

class RulesManager {
 public:
  RulesManager();
  bool Start();
  void Stop();
  void SetDatabaseFile(std::string database_file);
  ~RulesManager();

 private:
  struct ADK_Message_signal {
    AdkMessage adk_messsage_;
    std::list<Rule> rule_list_;
    bool stop_ = false;
  };
  struct Private;
  std::unique_ptr<Private> self_;
  const char *kVolume = "volume";
  const char *kDirection = "angle";
  const int kMaxVolumePercent = 100;
  const int kMinVolumePercent = 0;
  const int kMaxAngle = 359;
  const int kMinAngle = 0;

  void WorkerEmitterThread();
  bool MatchMessage(const google::protobuf::Message *message,
                    json_object *rule_object);

  void VolumeRuleMessage(const google::protobuf::Message *message, Rule rule,
                         std::string &output_message);
  void DirectionRuleMessage(const google::protobuf::Message *message, Rule rule,
                            std::string &output_message);
  bool GeneralRuleMessage(const google::protobuf::Message *message, Rule rule);

  void StartEmitterThread();
};
}  // namespace rules
}  // namespace adk

#endif  // RULES_MANAGER_SRC_RULES_MANAGER_H_
