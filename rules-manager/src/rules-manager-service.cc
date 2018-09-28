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

#include "rules-manager-service.h"
#include <adk/config/config.h>
#include <unistd.h>  // sleep()
#include <fstream>
#include <functional>
#include <iostream>  // std::cout
#include <regex>
#include <string>
#include <tuple>
#include "adk/ipc/servicefactory.h"

#define DEBUG

namespace adk {
namespace rules {

RulesManagerService::RulesManagerService()
    : Emitter("com.qualcomm.qti.adk1.rulesmanager.server"),
      Listener("com.qualcomm.qti.adk1.rulesmanager.client"),
      rules_manager_(this, this),
      running_(false) {}

bool RulesManagerService::StartServerService() {
  rules_manager_.RunEmitter();
  return true;
}
bool RulesManagerService::SetDatabasefile(std::string db_file) {
  std::ifstream check_file(db_file.c_str());
  if (!check_file) {
    return false;
  }
  rules_manager_.SetDatabaseFile(db_file);
  return true;
}

void RulesManagerService::Stop() {
  rules_manager_.Stop();
  running_ = false;
}

bool RulesManagerService::IsRunning() { return running_; }

bool RulesManagerService::StartSignalListeners() {
  rules_manager_.RunListener();
  return true;
}
}  // namespace rules
}  // namespace adk
