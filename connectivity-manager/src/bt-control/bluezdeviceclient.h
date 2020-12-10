/*
Copyright (c) 2018-2020, The Linux Foundation. All rights reserved.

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

#ifndef CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BLUEZDEVICECLIENT_H_
#define CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BLUEZDEVICECLIENT_H_

#include <sdbus-c++/Error.h>
#include <sdbus-c++/IProxy.h>
#include <sdbus-c++/Message.h>
#include <sdbus-c++/Types.h>
#include <unistd.h>

#include <memory>
#include <string>

#include "adk/log.h"
#include "bluezdeviceinterface.h"

/** @file bluezdeviceclient.h */

/**
 * @class BluezdeviceClient
 *
 * @brief BluezDeviceClient is a class for interfacing with the Bluez Device interface.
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
class BluezDeviceClient {
 private:
    static constexpr const char* org_bluez_error_prefix = "org.bluez.Error";
    // Only propagate errors from BT Daemon upwards; This is because dbus-cpp passes
    // up errors via the exception handler rather than via a normal return code in
    // the set/get property call.
    // Full dbus exception logging is done using the ADK LOG macro; this ensures that
    // from the Applicaiton point of view, method calls and Property access gets
    // return codes in the same manner.
    inline void filter_org_bluez_errors(const sdbus::Error& e, std::string* err) {
        std::string temp = e.getName();
        if (temp.find(org_bluez_error_prefix) != std::string::npos) {
            *err = e.getName();
        }
    }

 public:
    typedef std::shared_ptr<adk::connectivity::bluetooth::BluezDeviceClient> Ptr;
    BluezDeviceClient(std::string object_path) {  // NO LINT

        ADK_LOG_DEBUG("BluezDeviceClient::BluezDeviceClient()");

        const char* destinationName = "org.bluez";
        device_ = sdbus::createProxy(destinationName, object_path.c_str());
    }

    ~BluezDeviceClient() { ADK_LOG_DEBUG("BluezDeviceClient::~BluezDeviceClient()"); }

    /** @fn Pair
     *  @brief Invoke BlueZ Pair method with callback
     *  @returns None
     */
    inline void Pair(std::function<void(const sdbus::Error*)> Callback) {
        ADK_LOG_DEBUG("BluezDeviceClient::Pair(callback) -->");

        try {
            device_->callMethodAsync(DeviceInterfaces::Methods::Pair)
                .onInterface(DeviceInterfaces::InterfaceName)
                .withTimeout(DeviceInterfaces::TimeOut::Pair)
                .uponReplyInvoke([this](const sdbus::Error* e) {
                    if ((e != nullptr) && e->isValid()) {
                        ADK_LOG_ERROR("BluezDeviceClient::Pair <-- %s", e->getMessage().c_str());
                    }
                });
        } catch (const sdbus::Error& e) {
            ADK_LOG_ERROR("BluezDeviceClient::Pair: %s", e.getMessage().c_str());
        }
    }

    /** @fn Connect
     *  @brief Invoke BlueZ Connect method
     *  @returns None
     */
    inline void Connect() {
        ADK_LOG_DEBUG("BluezDeviceClient::Connect -->");

        try {
            device_->callMethodAsync(DeviceInterfaces::Methods::Connect)
                .onInterface(DeviceInterfaces::InterfaceName)
                .withTimeout(DeviceInterfaces::TimeOut::Connect)
                .uponReplyInvoke([this](const sdbus::Error* e) {
                    if ((e != nullptr) && e->isValid()) {
                        ADK_LOG_ERROR("BluezDeviceClient::Connect <-- %s", e->getMessage().c_str());
                    }
                });
        } catch (const sdbus::Error& e) {
            // Only filter property responses, method calls can be handled in the async callback
            ADK_LOG_ERROR("BluezDeviceClient::Connect: %s", e.getMessage().c_str());
        }
    }

    /** @fn Connect
     *  @brief Invoke BlueZ Connect method with a callback that handles dbus return
     *  @returns None
     */
    template <typename _Function>
    inline void Connect(_Function&& Callback) {
        ADK_LOG_DEBUG("BluezDeviceClient::Connect with callback -->");

        try {
            device_->callMethodAsync(DeviceInterfaces::Methods::Connect)
                .onInterface(DeviceInterfaces::InterfaceName)
                .withTimeout(DeviceInterfaces::TimeOut::Connect)
                .uponReplyInvoke(Callback);
        } catch (const sdbus::Error& e) {
            ADK_LOG_ERROR("BluezDeviceClient::Connect: %s", e.getMessage().c_str());
        }
    }

    /** @fn ConnectProfile
     *  @brief Invoke BlueZ ConnectProfile method with a callback that handles dbus return
     *  @returns None
     */
    template <typename _Function>
    inline void ConnectProfile(std::string uuid, _Function&& Callback) {
        ADK_LOG_DEBUG("BluezDeviceClient::ConnectProfile %s -->", uuid.c_str());
        try {
            device_->callMethodAsync(DeviceInterfaces::Methods::ConnectProfile)
                .onInterface(DeviceInterfaces::InterfaceName)
                .withTimeout(DeviceInterfaces::TimeOut::ConnectProfile)
                .withArguments(uuid)
                .uponReplyInvoke(Callback);
        } catch (const sdbus::Error& e) {
            ADK_LOG_ERROR("BluezDeviceClient::ConnectProfile: %s", e.getMessage().c_str());
        }
    }

    /** @fn DisconnectProfile
     *  @brief Invoke BlueZ DisconnectProfile method with a callback that handles dbus return
     *  @returns None
     */
    template <typename _Function>
    inline void DisconnectProfile(std::string uuid, _Function&& Callback) {
        ADK_LOG_DEBUG("BluezDeviceClient::DisconnectProfile %s -->", uuid.c_str());
        try {
            device_->callMethodAsync(DeviceInterfaces::Methods::DisconnectProfile)
                .onInterface(DeviceInterfaces::InterfaceName)
                .withTimeout(DeviceInterfaces::TimeOut::DisconnectProfile)
                .withArguments(uuid)
                .uponReplyInvoke(Callback);
        } catch (const sdbus::Error& e) {
            ADK_LOG_ERROR("BluezDeviceClient::DisconnectProfile: %s", e.getMessage().c_str());
        }
    }

    /** @fn Disconnect
     *  @brief Invoke BlueZ Disconnect method
     *  @returns None
     */
    inline void Disconnect() {
        ADK_LOG_DEBUG("BluezDeviceClient::Disconnect -->");

        try {
            device_->callMethodAsync(DeviceInterfaces::Methods::Disconnect)
                .onInterface(DeviceInterfaces::InterfaceName)
                .withTimeout(DeviceInterfaces::TimeOut::Disconnect)
                .uponReplyInvoke([this](const sdbus::Error* e) {
                    if ((e != nullptr) && e->isValid()) {
                        ADK_LOG_ERROR("BluezDeviceClient::Disconnect <-- %s", e->getMessage().c_str());
                    }
                });
        } catch (const sdbus::Error& e) {
            ADK_LOG_ERROR("BluezDeviceClient::Disconnect: %s", e.getMessage().c_str());
        }
    }

    /** @fn CancelPairing
     *  @brief Invoke BlueZ CancelPairing method
     *  @returns None
     */
    inline void CancelPairing() {
        ADK_LOG_DEBUG("BluezDeviceClient::CancelPairing -->");

        try {
            device_->callMethodAsync(DeviceInterfaces::Methods::CancelPairing)
                .onInterface(DeviceInterfaces::InterfaceName)
                .withTimeout(DeviceInterfaces::TimeOut::CancelPairing)
                .uponReplyInvoke([this](const sdbus::Error* e) {
                    if ((e != nullptr) && e->isValid()) {
                        ADK_LOG_ERROR("BluezDeviceClient::CancelPairing <-- %s", e->getMessage().c_str());
                    }
                });
        } catch (const sdbus::Error& e) {
            ADK_LOG_ERROR("BluezDeviceClient::CancelPairing: %s", e.getMessage().c_str());
        }
    }

    /** @fn GetRemoteName
     *  @brief Get BlueZ device name
     *  @param name Pointer to return the name of remote device
     *  @returns true if name property value is retrieved successfully, else returns false.
     */
    inline bool GetRemoteName(std::string* name, std::string* err = nullptr) {
        ADK_LOG_DEBUG("BluezDeviceClient::GetRemoteName -->");

        assert(name != nullptr);

        try {
            *name = device_->getProperty(DeviceInterfaces::Properties::Name)
                        .onInterface(DeviceInterfaces::InterfaceName)
                        .get<std::string>();
            return true;
        } catch (const sdbus::Error& e) {
            if (err != nullptr) {
                filter_org_bluez_errors(e, err);
            }
            ADK_LOG_ERROR("BluezDeviceClient::GetRemoteName: %s", e.getMessage().c_str());
            return false;
        }
    }

    /** @fn GetPaired
     *  @brief Get device paired flag
     *  @param paired Pointer to return the paired status
     *  @returns true if Paired property is retrieved successfully,
     *           else returns false.
     */
    inline bool GetPaired(bool* paired, std::string* err = nullptr) {
        ADK_LOG_DEBUG("BluezDeviceClient::GetPaired -->");

        assert(paired != nullptr);

        try {
            *paired = device_->getProperty(DeviceInterfaces::Properties::Paired)
                          .onInterface(DeviceInterfaces::InterfaceName)
                          .get<bool>();
            return true;
        } catch (const sdbus::Error& e) {
            if (err != nullptr) {
                filter_org_bluez_errors(e, err);
            }
            ADK_LOG_ERROR("BluezDeviceClient::GetPaired: %s", e.getMessage().c_str());
            return false;
        }
    }

    /** @fn GetConnected
     *  @brief Get device connected flag
     *  @param connected Pointer to return the connected status
     *  @returns true if Connected property is retrieved successfully,
     *           else returns false.
     */
    inline bool GetConnected(bool* connected, std::string* err = nullptr) {
        ADK_LOG_DEBUG("BluezDeviceClient::GetConnected -->");

        assert(connected != nullptr);

        try {
            *connected = device_->getProperty(DeviceInterfaces::Properties::Connected)
                             .onInterface(DeviceInterfaces::InterfaceName)
                             .get<bool>();
            return true;
        } catch (const sdbus::Error& e) {
            if (err != nullptr) {
                filter_org_bluez_errors(e, err);
            }
            ADK_LOG_ERROR("BluezDeviceClient::GetConnected: %s", e.getMessage().c_str());
            return false;
        }
    }

    /** @fn GetDisconnectReason
     *  @brief Get code for last disconnect
     *  @param reason Reference for disconnect reason code
     *  @returns true if name property value is retrieved successfully, else returns false.
     */
    inline bool GetDisconnectReason(uint32_t& reason) {
        ADK_LOG_DEBUG("BluezDeviceClient::GetDisconnectReason -->");

        try {
            reason = device_->getProperty(DeviceInterfaces::Properties::DisconnectReason)
                         .onInterface(DeviceInterfaces::InterfaceName)
                         .get<uint32_t>();
            return true;
        } catch (const sdbus::Error& e) {
            ADK_LOG_ERROR("BluezDeviceClient::GetDisconnectReason: %s", e.getMessage().c_str());
            return false;
        }
    }
    /** @fn GetClass
     *  @brief Get Class of Device
     *  @param connected Pointer to return the class
     *  @returns true if Class property is retrieved successfully,
     *           else returns false.
     */
    inline bool GetClass(uint32_t* cod, std::string* err = nullptr) {
        ADK_LOG_DEBUG("BluezDeviceClient::GetClass -->");

        assert(cod != nullptr);

        try {
            *cod = device_->getProperty(DeviceInterfaces::Properties::Class)
                       .onInterface(DeviceInterfaces::InterfaceName)
                       .get<uint32_t>();
            return true;
        } catch (const sdbus::Error& e) {
            if (err != nullptr) {
                filter_org_bluez_errors(e, err);
            }
            ADK_LOG_ERROR("BluezDeviceClient::GetClass: %s", e.getMessage().c_str());
            return false;
        }
    }

    /** @fn GetUUIDs
     *  @brief Get remote device's UUID list
     *  @param connected Pointer to return the UUIDs
     *  @returns true if UUIDs property is retrieved successfully,
     *           else returns false.
     */
    inline bool GetUUIDs(std::vector<std::string>* uuids, std::string* err = nullptr) {
        ADK_LOG_DEBUG("BluezDeviceClient::GetUUIDs -->");

        assert(uuids != nullptr);

        try {
            *uuids = device_->getProperty(DeviceInterfaces::Properties::UUIDs)
                         .onInterface(DeviceInterfaces::InterfaceName)
                         .get<std::vector<std::string>>();
            return true;
        } catch (const sdbus::Error& e) {
            if (err != nullptr) {
                filter_org_bluez_errors(e, err);
            }
            ADK_LOG_ERROR("BluezDeviceClient::GetUUIDs: %s", e.getMessage().c_str());
            return false;
        }
    }

    /** @fn GetConnectedUUIDs
     *  @brief Get Connected UUID list
     *  @param connected Pointer to return the UUIDs
     *  @returns true if ConnectedUUIDs property is retrieved successfully,
     *           else returns false.
     */
    inline bool GetConnectedUUIDs(std::vector<std::string>* uuids, std::string* err = nullptr) {
        ADK_LOG_DEBUG("BluezDeviceClient::GetConnectedUUIDs -->");

        assert(uuids != nullptr);

        try {
            *uuids = device_->getProperty(DeviceInterfaces::Properties::ConnectedUUIDs)
                         .onInterface(DeviceInterfaces::InterfaceName)
                         .get<std::vector<std::string>>();
            return true;
        } catch (const sdbus::Error& e) {
            if (err != nullptr) {
                filter_org_bluez_errors(e, err);
            }
            ADK_LOG_ERROR("BluezDeviceClient::GetConnectedUUIDs: %s", e.getMessage().c_str());
            return false;
        }
    }

 public:
    std::unique_ptr<sdbus::IProxy> device_;
};
}  //  namespace bluetooth
}  //  namespace connectivity
}  //  namespace adk
#endif  // CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BLUEZDEVICECLIENT_H_
