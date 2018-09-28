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

#ifndef BUTTON_MANAGER_SRC_BUTTON_MANAGER_SERVICE_H_
#define BUTTON_MANAGER_SRC_BUTTON_MANAGER_SERVICE_H_

#include <memory>  // for std::shared_ptr

#include "button-manager.h"
#include "file-system.h"
#include "adk/ipc/serviceemitter.h"

namespace adk {
namespace button {

/**
 * @class ButtonManagerService
 * @brief Specialisation of the Emitter class, that runs an instance
 * of Button Manager to process input events from the Linux kernel, using an
 * implementation of the file system interface.
 */
class ButtonManagerService : public ipc::Emitter {
 public:
  typedef std::shared_ptr<ButtonManagerService> Ptr;  // For Emitter

  /**
   * @brief Connect to the ADK IPC bus and initialize the Button Manager.
   */
  ButtonManagerService();

  /**
   * @brief Stop running the Button Manager service.
   * @returns True if the service stopped successfully, false on error.
   */
  bool Stop();

 private:
  virtual bool StartServerService();  // For Emitter

  ButtonManager button_manager_;
  posix::FileSystem file_system_;
};

}  // namespace button
}  // namespace adk

#endif  // BUTTON_MANAGER_SRC_BUTTON_MANAGER_SERVICE_H_
