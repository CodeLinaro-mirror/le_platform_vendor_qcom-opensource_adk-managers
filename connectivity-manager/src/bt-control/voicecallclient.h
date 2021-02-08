/*
Copyright (c) 2020-2021, The Linux Foundation. All rights reserved.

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

#ifndef CONNECTIVITY_MANAGER_SRC_BT_CONTROL_VOICECALLCLIENT_H_
#define CONNECTIVITY_MANAGER_SRC_BT_CONTROL_VOICECALLCLIENT_H_

#include "voicecallinterface.h"

#include <sdbus-c++/Error.h>
#include <sdbus-c++/IProxy.h>
#include <sdbus-c++/Message.h>
#include <sdbus-c++/Types.h>

#include <string>

#include "adk/log.h"

/** @file voicecallclient.h */

/**
 * @class VoiceCallClient
 *
 * @brief VoiceCallClient is a class for interfacing with the Ofono VoiceCall interface.
 *
 * Adding any calls to get or set properties should pass in a std:error and
 * return errors which came from org.bluez, filtering out all others.
 * Method calls which can return errors should be called using the one of
 * the _with_callback() methods and handle the response with the Result
 * parameter in the callback handler.
 *
 **/
namespace adk {
namespace connectivity {
namespace bluetooth {
class VoiceCallClient {
 public:
    typedef std::shared_ptr<adk::connectivity::bluetooth::VoiceCallClient> Ptr;
    VoiceCallClient(std::string object_path) {  // NO LINT

        ADK_LOG_DEBUG("VoiceCallClient::VoiceCallClient()");

        const char* destinationName = "org.bluez";
        voicecall_client_ = sdbus::createProxy(destinationName, object_path.c_str());
    }

    ~VoiceCallClient() { ADK_LOG_DEBUG("VoiceCallClient::~VoiceCallClient()"); }

    /** @fn GetLineIdentification
     *  @brief Get VoiceCall LineIdentification number
     *  @param lineIdentification Pointer to return the line id number
     *  @returns true if property is retrieved successfully,
     *           else returns false with error returned by err.
     */
    inline bool GetLineIdentification(std::string* lineIdentification, std::string* err = nullptr) {
        ADK_LOG_DEBUG("%s ", __func__);

        assert(lineIdentification != nullptr);

        try {
            *lineIdentification =
                std::string(voicecall_client_->getProperty(VoiceCallInterfaces::Properties::LineIdentification)
                                .onInterface(VoiceCallInterfaces::InterfaceName));
            return true;
        } catch (const sdbus::Error& e) {
            ADK_LOG_ERROR("%s %s", __func__, e.getMessage().c_str());
            return false;
        }
    }

    /** @fn GetState
     *  @brief Get VoiceCall State
     *  @param state Pointer to return the state status
     *  @returns true if property is retrieved successfully,
     *           else returns false with error returned by err.
                Current supported states:
                    - "active" - The call is active
                    - "dialing" - The call is being dialed
                    - "alerting" - The remote party is being alerted
                    - "incoming" - Incoming call in progress
                    - "disconnected" - call is disconnected and VoiceCall will be destroyed.
     */
    inline bool GetState(std::string* state, std::string* err = nullptr) {
        ADK_LOG_DEBUG("%s ", __func__);

        assert(state != nullptr);

        try {
            *state = std::string(voicecall_client_->getProperty(VoiceCallInterfaces::Properties::State)
                                     .onInterface(VoiceCallInterfaces::InterfaceName));
            return true;
        } catch (const sdbus::Error& e) {
            ADK_LOG_ERROR("%s %s", __func__, e.getMessage().c_str());
            return false;
        }
    }

    /** @fn GetRingTone
     *  @brief Get VoiceCall RingTone mode
     *  @param ringtone Pointer to return the RingTone mode
     *  @returns true if property is retrieved successfully,
     *           else returns false with error returned by err.
     */
    inline bool GetRingTone(std::string* ringtone, std::string* err = nullptr) {
        ADK_LOG_DEBUG("%s ", __func__);

        assert(ringtone != nullptr);

        try {
            *ringtone = std::string(voicecall_client_->getProperty(VoiceCallInterfaces::Properties::RingTone)
                                        .onInterface(VoiceCallInterfaces::InterfaceName));
            return true;
        } catch (const sdbus::Error& e) {
            ADK_LOG_ERROR("%s %s", __func__, e.getMessage().c_str());
            return false;
        }
    }

    /** @fn Answer
     *  @brief Invoke VoiceCall Answer method with a callback that handles dbus return
     *  @returns None
     */
    template <typename _Function>
    inline void Answer(_Function&& Callback) {
        ADK_LOG_DEBUG("%s %s", __func__);

        try {
            voicecall_client_->callMethodAsync(VoiceCallInterfaces::Methods::Answer)
                .onInterface(VoiceCallInterfaces::InterfaceName)
                .uponReplyInvoke(Callback);
        } catch (const sdbus::Error& e) {
            ADK_LOG_ERROR("%s %s", __func__, e.getMessage().c_str());
        }
    }

    /** @fn Hangup
     *  @brief Invoke VoiceCall Hangup method with a callback that handles dbus return
     *  @returns None
     */
    template <typename _Function>
    inline void Hangup(_Function&& Callback) {
        ADK_LOG_DEBUG("%s %s", __func__);
        try {
            voicecall_client_->callMethodAsync(VoiceCallInterfaces::Methods::Hangup)
                .onInterface(VoiceCallInterfaces::InterfaceName)
                .uponReplyInvoke(Callback);
        } catch (const sdbus::Error& e) {
            ADK_LOG_ERROR("%s %s", __func__, e.getMessage().c_str());
        }
    }

    std::unique_ptr<sdbus::IProxy> voicecall_client_;
};
}  //  namespace bluetooth
}  //  namespace connectivity
}  //  namespace adk
#endif  // CONNECTIVITY_MANAGER_SRC_BT_CONTROL_VOICECALLCLIENT_H_
