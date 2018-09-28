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
#ifndef RULES_MANAGER_SRC_RULES_MANAGER_H_
#define RULES_MANAGER_SRC_RULES_MANAGER_H_
#include <list>
#include <map>
#include <string>

#include <adk/ipc/serviceemitter.h>
#include <adk/ipc/servicelistener.h>

namespace adk {
namespace rules {

class RulesManager {
 public:
  RulesManager(ipc::Emitter* ipc_skeleton_service,
               ipc::Listener* ipc_stub_service);
  void RunEmitter();
  bool RunListener();
  void Stop();
  void SetDatabaseFile(std::string database_file);
  ~RulesManager();

 private:
  struct Private;
  std::unique_ptr<Private> self_;
  void WorkerListenerThread();
};
}  // namespace rules
}  // namespace adk

#endif  // RULES_MANAGER_SRC_RULES_MANAGER_H_
