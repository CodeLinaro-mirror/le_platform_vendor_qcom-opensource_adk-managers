/*
 * Copyright (c) 2018, The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 *       copyright notice, this list of conditions and the following
 *       disclaimer in the documentation and/or other materials provided
 *       with the distribution.
 *     * Neither the name of The Linux Foundation nor the names of its
 *       contributors may be used to endorse or promote products derived
 *       from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 * IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*************************************************************
 *  @file    AudioManagerService.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef AUDIOMANAGER_SRC_AUDIOMANAGERSERVICE_H_
#define AUDIOMANAGER_SRC_AUDIOMANAGERSERVICE_H_

#include <list>
#include <memory>
#include <string>

#include <adk/ipc/serviceemitter.h>
#include <adk/ipc/servicefactory.h>
#include <adk/ipc/servicelistener.h>

#include "audio-manager.h"

namespace adk {
namespace audiomanager {
/**
  * @class RulesManagerService
  *
  * @brief IPC connection class that is both a server and a client.
  */

class AudioManagerService : public ipc::Emitter, public ipc::Listener {
 public:
    /**
    * @brief default constructor that configures the client and server details
    * on the IPC
    * Server: com.qualcomm.qti.adk1.audiomanager.server
    * client: com.qualcomm.qti.adk1.audiomanager.client
    *
    */
    AudioManagerService();

    void Start();
    void Stop();
    bool IsRunning();

 private:
    /**
    * @brief Starts the server emitter
    */
    virtual bool StartServerService() override;
    /**
    * @brief Sets up the listener objects for the client listerner
    */
    virtual bool StartSignalListeners() override;

 public:
    typedef std::shared_ptr<AudioManagerService> Ptr;

 private:
    AudioManager audio_manager_;
    bool running_;
};
}  // namespace audiomanager
}  // namespace adk

#endif  //AUDIOMANAGER_SRC_AUDIOMANAGERSERVICE_H_
