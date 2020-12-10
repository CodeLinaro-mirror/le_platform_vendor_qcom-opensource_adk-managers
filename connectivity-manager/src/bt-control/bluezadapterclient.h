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

#ifndef CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BLUEZADAPTERCLIENT_H_
#define CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BLUEZADAPTERCLIENT_H_

#include <cutils/properties.h>
#include <sdbus-c++/Error.h>
#include <sdbus-c++/IProxy.h>
#include <sdbus-c++/Message.h>
#include <sdbus-c++/Types.h>
#include <unistd.h>

#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "bluezadapterinterface.h"

#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDOUT
#define ADK_LOG_LEVEL adk_log_level::DEBUG
#include "adk/log.h"

/** @file bluezadapterclient.h */

/**
 * @class BluezAdapterClient
 *
 * @brief BluezAdapterClient is a class for interfacing with the Bluez Adapter
 * interface.
 *
 * Adding any calls to get or set properties should pass in a std:error and
 * return errors which came from org.bluez, filtering out all others.
 * Method calls which can return errors should be called using the one of
 * the _with_callback() methods and handle the response with the Result
 * parameter in the callback handler.
 *
 *
 **/
namespace adk {
namespace connectivity {
namespace bluetooth {
class BluezAdapterClient {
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
    typedef std::shared_ptr<adk::connectivity::bluetooth::BluezAdapterClient> Ptr;

    explicit BluezAdapterClient() {
        ADK_LOG_DEBUG("BluezAdapterClient::BluezAdapterClient <-->");

        const char* destinationName = "org.bluez";
        const char* objectPath = "/org/bluez/hci0";
        adapter_ = sdbus::createProxy(destinationName, objectPath);
        object_ = sdbus::createProxy(destinationName, "/");
    }

    ~BluezAdapterClient() {
        ADK_LOG_DEBUG("BluezAdapterClient::~BluezAdapterClient()");
        // if (sdbus_systemlistener_.joinable()) {
        //     sdbus_systemlistener_.join();
        // }
    }

    /** @fn Init
     *  @brief Initialise BluezAdapterClient and start D-bus listener thread
     *  @returns None.
     */
    void Init() {
        ADK_LOG_DEBUG("BluezAdapterClient::Init -->");

        // sdbus_systemlistener_ = std::thread();
        ADK_LOG_DEBUG("BluezAdapterClient::Init <--");
    }

    /** @fn SetAlias
     *  @brief Set BlueZ device alias
     *  @returns true if alias property is set successfully, else returns false.
     */
    inline bool SetAlias(std::string name, std::string* err = nullptr) {
        ADK_LOG_DEBUG("BluezAdapterClient::SetAlias: %s", name.c_str());

        try {
            adapter_->setProperty(Adapter1::Properties::Alias)
                .onInterface(Adapter1::InterfaceName)
                .toValue<std::string>(name);
            return true;
        } catch (const sdbus::Error& e) {
            if (err != nullptr) {
                filter_org_bluez_errors(e, err);
            }
            ADK_LOG_ERROR("BluezAdapterClient::SetAlias: %s", e.getMessage().c_str());
            return false;
        }
    }

    /** @fn GetAlias
     *  @brief Get BlueZ device alias
     *  @returns true if alias property is retrieved successfully, else returns false.
     */
    inline bool GetAlias(std::string& alias, std::string* err = nullptr) {
        ADK_LOG_DEBUG("BluezAdapterClient::GetAlias");

        try {
            char* str = adapter_->getProperty(Adapter1::Properties::Alias).onInterface(Adapter1::InterfaceName);
            alias = std::string(str);
            return true;
        } catch (const sdbus::Error& e) {
            if (err != nullptr) {
                filter_org_bluez_errors(e, err);
            }
            ADK_LOG_ERROR("BluezAdapterClient::GetAlias: %s", e.getMessage().c_str());
            return false;
        }
    }

    /** @fn SetPowered
     *  @brief Set BlueZ powered flag
     *  @param value value to set
     *  @returns true if Powered property is set successfully, else returns false.
     */
    inline bool SetPowered(bool value, std::string* err = nullptr) {
        ADK_LOG_DEBUG("BluezAdapterClient::SetPowered: %d, %p", value, err);

        try {
            adapter_->setProperty(Adapter1::Properties::Powered)
                .onInterface(Adapter1::InterfaceName)
                .toValue<bool>(value);
            return true;
        } catch (const sdbus::Error& e) {
            if (err != nullptr) {
                filter_org_bluez_errors(e, err);
            }
            ADK_LOG_ERROR("BluezAdapterClient::SetPowered: %s", e.getMessage().c_str());
            return false;
        }
    }

    /** @fn GetPowered
     *  @brief Get BlueZ powered flag
     *  @param powered Pointer to return the powered status
     *  @returns true if Powered property is retrieved successfully,
     *           else returns false.
     */
    inline bool GetPowered(bool* powered, std::string* err = nullptr) {
        ADK_LOG_DEBUG("BluezAdapterClient::GetPowered -->");

        assert(powered != nullptr);

        try {
            *powered = adapter_->getProperty(Adapter1::Properties::Powered).onInterface(Adapter1::InterfaceName);
            return true;
        } catch (const sdbus::Error& e) {
            if (err != nullptr) {
                filter_org_bluez_errors(e, err);
            }
            ADK_LOG_ERROR("BluezAdapterClient::GetPowered: %s", e.getMessage().c_str());
            return false;
        }
    }

    /** @fn SetSplitMode
     *  @brief Set A2DP split mode
     *  @param value value to set
     *  @returns true if splitmode property is set successfully,
     *           else returns false.
     */
    inline bool SetSplitMode(bool value, std::string* err = nullptr) {
        ADK_LOG_DEBUG("BluezAdapterClient::SetSplitMode: %d", value);

        try {
            adapter_->setProperty(Adapter1::Properties::SplitMode)
                .onInterface(Adapter1::InterfaceName)
                .toValue<bool>(value);
            // set the split source codecs in the audio HAL
            // format is: <codec1>-<codec2>-<codec3>... e.g. "sbc-aptx-aptxtws-aptxhd-aac-ldac"
            const char* codec_list = "sbc-aac-aptx-aptxadaptive";
            if (value) {
                ADK_LOG_DEBUG("BluezAdapterClient::SetSplitMode: Setting audio HAL source split to %s", codec_list);
                if (property_set("persist.bt.a2dp_offload_cap", codec_list) < 0) {
                    throw std::runtime_error("property_set persist.bt.a2dp_offload_cap failed");
                }
                if (property_set("persist.vendor.bt.a2dp_offload_cap", codec_list) < 0) {
                    throw std::runtime_error("property_set persist.vendor.bt.a2dp_offload_cap failed");
                }
            } else {
                if (property_set("persist.bt.a2dp_offload_cap", "") < 0) {
                    throw std::runtime_error("property_set persist.bt.a2dp_offload_cap failed");
                }
                if (property_set("persist.vendor.bt.a2dp_offload_cap", "") < 0) {
                    throw std::runtime_error("property_set persist.vendor.bt.a2dp_offload_cap failed");
                }
            }

            return true;
        } catch (const sdbus::Error& e) {
            if (err != nullptr) {
                filter_org_bluez_errors(e, err);
            }
            ADK_LOG_ERROR("BluezAdapterClient::SetSplitMode: %s", e.getMessage().c_str());
            return false;
        }
    }

    /** @fn SetDiscoverable
     *  @brief Set BlueZ discoverable flag
     *  @param value value to set
     *  @returns true if discoverable property is set successfully,
     *           else returns false.
     */
    inline bool SetDiscoverable(bool value, std::string* err = nullptr) {
        ADK_LOG_DEBUG("BluezAdapterClient::SetDiscoverable: %d", value);

        try {
            adapter_->setProperty(Adapter1::Properties::Discoverable)
                .onInterface(Adapter1::InterfaceName)
                .toValue<bool>(value);
            return true;
        } catch (const sdbus::Error& e) {
            if (err != nullptr) {
                filter_org_bluez_errors(e, err);
            }
            ADK_LOG_ERROR("BluezAdapterClient::SetDiscoverable: %s", e.getMessage().c_str());
            return false;
        }
    }

    /** @fn SetPairable
     *  @brief Set BlueZ pairable flag
     *  @param value value to set
     *  @returns true if pairable property is set successfully,
     *           else returns false.
     */
    inline bool SetPairable(bool value, std::string* err = nullptr) {
        ADK_LOG_DEBUG("BluezAdapterClient::SetPairable: %d", value);

        try {
            adapter_->setProperty(Adapter1::Properties::Pairable)
                .onInterface(Adapter1::InterfaceName)
                .toValue<bool>(value);
            return true;
        } catch (const sdbus::Error& e) {
            if (err != nullptr) {
                filter_org_bluez_errors(e, err);
            }
            ADK_LOG_ERROR("BluezAdapterClient::SetPairable: %s", e.getMessage().c_str());
            return false;
        }
    }

    /** @fn SetDiscoverableTimeout
     *  @brief Set BlueZ discoverable timeout
     *  @param value value to set
     *  @returns true if discoverabletimeout property is changed successfully,
     *           else returns false.
     */
    inline bool SetDiscoverableTimeout(std::uint32_t value, std::string* err = nullptr) {
        ADK_LOG_DEBUG("BluezAdapterClient::SetDiscoverableTimeout: %d", value);

        try {
            adapter_->setProperty(Adapter1::Properties::DiscoverableTimeout)
                .onInterface(Adapter1::InterfaceName)
                .toValue<std::uint32_t>(value);
            return true;
        } catch (const sdbus::Error& e) {
            if (err != nullptr) {
                filter_org_bluez_errors(e, err);
            }
            ADK_LOG_ERROR("BluezAdapterClient::SetDiscoverableTimeout: %s", e.getMessage().c_str());
            return false;
        }
    }

    /** @fn SetPairableTimeout
     *  @brief Set BlueZ pairable timeout
     *  @param value value to set
     *  @returns true if pairabletimeout property is changed successfully,
     *           else returns false.
     */
    inline bool SetPairableTimeout(std::uint32_t value, std::string* err = nullptr) {
        ADK_LOG_DEBUG("BluezAdapterClient::SetPairableTimeout: %d", value);

        try {
            adapter_->setProperty(Adapter1::Properties::PairableTimeout)
                .onInterface(Adapter1::InterfaceName)
                .toValue<std::uint32_t>(value);
            return true;
        } catch (const sdbus::Error& e) {
            if (err != nullptr) {
                filter_org_bluez_errors(e, err);
            }
            ADK_LOG_ERROR("BluezAdapterClient::SetPairableTimeout: %s", e.getMessage().c_str());
            return false;
        }
    }

    /** @fn StartDiscovery
     *  @brief Start BlueZ device discover
     *  @returns None
     */
    inline void StartDiscovery() {
        ADK_LOG_DEBUG("BluezAdapterClient::StartDiscovery -->");

        try {
            adapter_->callMethodAsync(Adapter1::Methods::StartDiscovery)
                .onInterface(Adapter1::InterfaceName)
                .withTimeout(Adapter1::TimeOut::StartDiscovery)
                .uponReplyInvoke([](const sdbus::Error* e) {
                    if ((e != nullptr) && e->isValid()) {
                        ADK_LOG_DEBUG("BluezAdapterClient::StartDiscovery %s", e->getMessage().c_str());
                    }
                });
        } catch (const sdbus::Error& e) {
            ADK_LOG_ERROR("BluezAdapterClient::StartDiscovery: %s", e.getMessage().c_str());
        }
    }

    /** @fn GetDiscoverable
     *  @brief Get BlueZ Discoverable  flag
     *  @param discoverable Pointer to return the value of the BlueZ Discoverable
     *  flag.
     *  @returns true if discoverable property is retrieved successfully,
     *           else returns false.
     */
    inline bool GetDiscoverable(bool* discoverable, std::string* err = nullptr) {
        ADK_LOG_DEBUG("BluezAdapterClient::GetDiscoverable  -->");

        assert(discoverable != nullptr);

        try {
            *discoverable = adapter_->getProperty(Adapter1::Properties::Discoverable)
                                .onInterface(Adapter1::InterfaceName)
                                .get<bool>();
            return true;
        } catch (const sdbus::Error& e) {
            if (err != nullptr) {
                filter_org_bluez_errors(e, err);
            }
            ADK_LOG_ERROR("BluezAdapterClient::GetDiscoverable: %s", e.getMessage().c_str());
            return false;
        }
    }

    /** @fn GetDiscovering
     *  @brief Get BlueZ Discovering  flag
     *  @param discovering Pointer to return the value of the BlueZ Discovering
     * flag.
     *  @returns true if discovering property is retrieved successfully,
     *           else returns false.
     */
    inline bool GetDiscovering(bool* discovering, std::string* err = nullptr) {
        ADK_LOG_DEBUG("BluezAdapterClient::GetDiscovering  -->");

        assert(discovering != nullptr);

        try {
            *discovering = adapter_->getProperty(Adapter1::Properties::Discovering)
                               .onInterface(Adapter1::InterfaceName)
                               .get<bool>();
            return true;
        } catch (const sdbus::Error& e) {
            if (err != nullptr) {
                filter_org_bluez_errors(e, err);
            }
            ADK_LOG_ERROR("BluezAdapterClient::GetDiscovering: %s", e.getMessage().c_str());
            return false;
        }
    }

    /** @fn StopDiscovery
     *  @brief Stop BlueZ device discover
     *  @returns None
     */
    inline void StopDiscovery() {
        ADK_LOG_DEBUG("BluezAdapterClient::StopDiscovery -->");

        try {
            adapter_->callMethodAsync(Adapter1::Methods::StopDiscovery)
                .onInterface(Adapter1::InterfaceName)
                .withTimeout(Adapter1::TimeOut::StopDiscovery)
                .uponReplyInvoke([](const sdbus::Error* e) {
                    if ((e != nullptr) && e->isValid()) {
                        ADK_LOG_DEBUG("BluezAdapterClient::StopDiscovery <-- %s ", e->getMessage().c_str());
                    }
                });
        } catch (const sdbus::Error& e) {
            ADK_LOG_ERROR("BluezAdapterClient::StopDiscovery: %s", e.getMessage().c_str());
        }
    }

    /** @fn RemoveDevice
     *  @brief Remove device in BlueZ interface
     *  @param object object path to be removed
     *  @returns None
     */
    inline void RemoveDevice(sdbus::ObjectPath object_path) {
        ADK_LOG_DEBUG("BluezAdapterClient::RemoveDevice -->");

        try {
            adapter_->callMethodAsync(Adapter1::Methods::RemoveDevice)
                .onInterface(Adapter1::InterfaceName)
                .withTimeout(Adapter1::TimeOut::RemoveDevice)
                .withArguments(object_path)
                .uponReplyInvoke([](const sdbus::Error* e) {
                    if ((e != nullptr) && e->isValid()) {
                        ADK_LOG_DEBUG("BluezAdapterClient::RemoveDevice <-- %s", e->getMessage().c_str());
                    }
                });
        } catch (const sdbus::Error& e) {
            ADK_LOG_ERROR("BluezAdapterClient::RemoveDevice: %s", e.getMessage().c_str());
        }
    }

    /** @fn SetAFHMap
     *  @brief Set BT bad channels
     *  @param bad channel map
     *  @returns None
     */
    inline void SetAFHMap(std::string afhMap) {
        ADK_LOG_DEBUG("BluezAdapterClient::SetAFHMap -->");

        try {
            adapter_->callMethodAsync(Adapter1::Methods::SetAFHMap)
                .onInterface(Adapter1::InterfaceName)
                .withTimeout(Adapter1::TimeOut::SetAFHMap)
                .withArguments(afhMap)
                .uponReplyInvoke([](const sdbus::Error* e) {
                    if ((e != nullptr) && e->isValid()) {
                        ADK_LOG_DEBUG("BluezAdapterClient::SetAFHMap: %s", e->getMessage().c_str());
                    }
                });
        } catch (const sdbus::Error& e) {
            ADK_LOG_ERROR("BluezAdapterClient::SetAFHMap: %s", e.getMessage().c_str());
        }
    }

    /** @fn Dial
     *  @brief Invoke Ofono Dial method with a callback that handles dbus return
     *  @returns None
     */
    template <typename _Function>
    inline void Dial(std::string number, _Function&& Callback) {
        ADK_LOG_DEBUG("VoiceCallManager::Dial %s", number.c_str());
        try {
            adapter_->callMethodAsync(VoiceCallManager::Methods::Dial)
                .onInterface(VoiceCallManager::InterfaceName)
                .withTimeout(VoiceCallManager::TimeOut::Dial)
                .withArguments(number)
                .uponReplyInvoke(Callback);
        } catch (const sdbus::Error& e) {
            ADK_LOG_ERROR("VoiceCallManager::Dial: %s", e.getMessage().c_str());
        }
    }

    /** <Currently Not in Use>
     *  @fn GetRegisteredEndpoints
     *  @brief Get currently registered endpoints.
     *  @param .
     *  @returns True if dbus method call is successful, false otherwise.
     */
    inline bool GetRegisteredEndpoints(std::vector<std::string>* endpoints, std::string* err = nullptr) {
        ADK_LOG_DEBUG("BluezAdapterClient::GetRegisteredEndpoints  -->");

        assert(endpoints != nullptr);

        try {
            *endpoints = adapter_->getProperty(Media1::Properties::RegisteredEndpoints)
                             .onInterface(Media1::InterfaceName)
                             .get<std::vector<std::string>>();
            return true;
        } catch (const sdbus::Error& e) {
            if (err != nullptr) {
                filter_org_bluez_errors(e, err);
            }
            ADK_LOG_ERROR("BluezAdapterClient::GetRegisteredEndpoints: %s", e.getMessage().c_str());
            return false;
        }
    }

    /** @fn GetManagedObjects
     *  @brief Get current dbus object tree from object manager.
     *  @param objects Reference to a map to populate with returned dbus objects,
     *         and their respective interfaces and properties.
     *  @returns True if dbus method call is successful, false otherwise.
     */
    template <typename _Function>
    inline bool GetManagedObjects(_Function&& Callback) {
        ADK_LOG_DEBUG("BluezAdapterClient::GetManagedObjects -->");
        try {
            object_->callMethodAsync(ObjectManager::Methods::GetManagedObjects)
                .onInterface(ObjectManager::InterfaceName)
                .withTimeout(ObjectManager::TimeOut::GetManagedObjects)
                .uponReplyInvoke(Callback);
        } catch (const sdbus::Error& e) {
            ADK_LOG_ERROR("BluezAdapterClient::GetManagedObjects: %s", e.getMessage().c_str());
            return false;
        }
        return true;
    }

 public:
    std::unique_ptr<sdbus::IProxy> adapter_;
    std::unique_ptr<sdbus::IProxy> object_;
    std::thread sdbus_systemlistener_;
};
}  // namespace bluetooth
}  // namespace connectivity
}  // namespace adk

#endif  // CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BLUEZADAPTERCLIENT_H_
