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

#ifndef RULES_MANAGER_SRC_RULES_MANAGER_SERVICE_H_
#define RULES_MANAGER_SRC_RULES_MANAGER_SERVICE_H_

#include <adk/ipc/serviceemitter.h>
#include <adk/ipc/servicelistener.h>
#include <list>
#include <memory>
#include <string>
#include "msgqueue.h"
#include "rules-manager.h"

namespace adk {
namespace rules {
/**
  * @class RulesManagerService
  *
  * @brief IPC connection class that is both a server and a client.
  */

class RulesManagerService : public ipc::Emitter, public ipc::Listener {
 public:
  /**
    * @brief default constructor that configures the client and server details
    * on the IPC
    * Server: com.qualcomm.qti.adk1.rulesmanager.server
    * client: com.qualcomm.qti.adk1.rulesmanager.client
    *
    */
  RulesManagerService();
  /**
    * @brief public access method to set the database to be used for
    * configuration
    * @param[in] db_file The database path from which to load from.
    */
  bool SetDatabasefile(std::string db_file);

  void Stop();
  bool IsRunning();

 private:
  /**
    * @brief Starts the server emitter thread
    */
  virtual bool StartServerService();
  /**
    * @brief Sets up the listener objects for the client listerner thread
    */
  virtual bool StartSignalListeners();
  /**
    * @brief Takes IPC messages from the shared message queue between the client
    * and server threads and emits them on the IPC
    */

 public:
  typedef std::shared_ptr<RulesManagerService> Ptr;

 private:
  RulesManager rules_manager_;
  bool running_;
};
}  // namespace rules
}  // namespace adk

//};

#endif  // RULES_MANAGER_SRC_RULES_MANAGER_SERVICE_H_
