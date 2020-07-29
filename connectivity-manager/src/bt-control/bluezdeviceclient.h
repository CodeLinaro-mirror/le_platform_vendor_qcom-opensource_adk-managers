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

#include "bluezdeviceinterface.h"

#include <core/dbus/service.h>
#include <core/dbus/skeleton.h>
#include <core/dbus/stub.h>

#include <core/dbus/asio/executor.h>
#include <core/dbus/bus.h>
#include <core/dbus/interfaces/properties.h>
#include <core/dbus/object.h>
#include <core/dbus/property.h>

#include <memory>
#include <string>
#include <unistd.h>

#include "adk/log.h"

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
    static constexpr const char * org_bluez_error_prefix = "org.bluez.Error";
    // Only propagate errors from BT Daemon upwards; This is because dbus-cpp passes
    // up errors via the exception handler rather than via a normal return code in
    // the set/get property call.
    // Full dbus exception logging is done using the ADK LOG macro; this ensures that
    // from the Applicaiton point of view, method calls and Property access gets
    // return codes in the same manner.
    inline void filter_org_bluez_errors(const std::runtime_error &e, std::string *err) {
               std::string temp = e.what();
               if (temp.find(org_bluez_error_prefix) != std::string::npos) {
                 *err = e.what();
               }
             }

 public:
  typedef std::shared_ptr<adk::connectivity::bluetooth::BluezDeviceClient> Ptr;
    BluezDeviceClient(const core::dbus::Object::Ptr object_ptr,
                      const core::dbus::types::ObjectPath path)
    : object_(object_ptr->add_object_for_path(path)) {  // NO LINT

    ADK_LOG_DEBUG("BluezDeviceClient::BluezDeviceClient()");

    properties.address =
        object_->get_property<DeviceInterfaces::Device1::Properties::Address>();
    properties.name =
        object_->get_property<DeviceInterfaces::Device1::Properties::Name>();
    properties.paired =
        object_->get_property<DeviceInterfaces::Device1::Properties::Paired>();
    properties.connected =
        object_->get_property<DeviceInterfaces::Device1::Properties::Connected>();
    properties.Class =
        object_->get_property<DeviceInterfaces::Device1::Properties::Class>();
    properties.UUIDs =
        object_->get_property<DeviceInterfaces::Device1::Properties::UUIDs>();
    properties.disconnectreason =
        object_->get_property<DeviceInterfaces::Device1::Properties::DisconnectReason>();
    properties.connectedA2DPUUID =
        object_->get_property<DeviceInterfaces::Device1::Properties::ConnectedA2DPUUID>();
    properties.ConnectedUUIDs =
           object_->get_property<DeviceInterfaces::Device1::Properties::ConnectedUUIDs>();
  }

  ~BluezDeviceClient() {
    ADK_LOG_DEBUG("BluezDeviceClient::~BluezDeviceClient()");
  }

  /** @fn Address
   *  @brief Get pointer for BT remote device Name property.
   *  @returns BT device Name pointer.
   */
  std::shared_ptr<
      core::dbus::Property<DeviceInterfaces::Device1::Properties::Address>>
      Address() {
    return properties.address;
  }

  /** @fn Name
   *  @brief Get pointer for BT remote device Name property.
   *  @returns BT device Name pointer.
   */
  std::shared_ptr<
      core::dbus::Property<DeviceInterfaces::Device1::Properties::Name>>
  Name() {
    return properties.name;
  }

  /** @fn Paired
   *  @brief Get pointer for BT remote device Paired property.
   *  @returns BT device Paired pointer.
   */
  std::shared_ptr<
      core::dbus::Property<DeviceInterfaces::Device1::Properties::Paired>>
  Paired() {
    return properties.paired;
  }

  /** @fn Connected
   *  @brief Get pointer for BT remote device Connected property.
   *  @returns BT device Connected pointer.
   */
  std::shared_ptr<
      core::dbus::Property<DeviceInterfaces::Device1::Properties::Connected>>
  Connected() {
    return properties.connected;
  }

  /** @fn Class
   *  @brief Get pointer for BT remote device Class property.
   *  @returns BT device Class pointer.
   */
  std::shared_ptr<
      core::dbus::Property<DeviceInterfaces::Device1::Properties::Class>>
  Class() {
    return properties.Class;
  }

  /** @fn UUIDs
   *  @brief Get pointer for BT remote device UUIDs property.
   *  @returns BT device UUIDs pointer.
   */
  std::shared_ptr<
      core::dbus::Property<DeviceInterfaces::Device1::Properties::UUIDs>>
  UUIDs() {
    return properties.UUIDs;
  }

  /** @fn ConnectedUUIDs
   *  @brief Get pointer for BT remote device UUID property.
   *  @returns BT device ConnectedUUID pointer.
   */
  std::shared_ptr<
      core::dbus::Property<DeviceInterfaces::Device1::Properties::ConnectedUUIDs>>
  ConnectedUUIDs() {
    return properties.ConnectedUUIDs;
  }

  /** @fn ConnectedA2DPUUID
   *  @brief Get pointer for BT remote device ConnectedA2DPUUID property.
   *  @returns BT device UUIDs pointer.
   */
  std::shared_ptr<
      core::dbus::Property<DeviceInterfaces::Device1::Properties::ConnectedA2DPUUID>>
  ConnectedA2DPUUID() {
    return properties.connectedA2DPUUID;
  }

  /** @fn Pair
   *  @brief Invoke BlueZ Pair method with callback
   *  @returns None
   */
  inline void Pair(std::function<void(const core::dbus::Result<void>&)> Callback) {
    ADK_LOG_DEBUG("BluezDeviceClient::Pair(callback) -->");

    try {
       object_->invoke_method_asynchronously_with_callback<
      DeviceInterfaces::Device1::Methods::Pair, void>(Callback);
    } catch (const std::runtime_error& e) {
      ADK_LOG_ERROR("BluezDeviceClient::Pair: %s", e.what());
    }
  }

  /** @fn Connect
   *  @brief Invoke BlueZ Connect method
   *  @returns None
   */
  inline void Connect() {
    ADK_LOG_DEBUG("BluezDeviceClient::Connect -->");

    try {
      object_->invoke_method_asynchronously<
        DeviceInterfaces::Device1::Methods::Connect, void>();
    } catch (const std::runtime_error& e) {
      // Only filter property responses, method calls can be handled in the async callback
      ADK_LOG_ERROR("BluezDeviceClient::Connect: %s", e.what());
    }
  }

  /** @fn Connect
   *  @brief Invoke BlueZ Connect method with a callback that handles dbus return
   *  @returns None
   */
  inline void Connect(std::function<void(const core::dbus::Result<void>&)> Callback) {
    ADK_LOG_DEBUG("BluezDeviceClient::Connect with callback -->");

    try {
      object_->invoke_method_asynchronously_with_callback<
      DeviceInterfaces::Device1::Methods::Connect, void>(Callback);
    } catch (const std::runtime_error& e) {
      ADK_LOG_ERROR("BluezDeviceClient::Connect: %s", e.what());
    }
  }

  /** @fn ConnectProfile
   *  @brief Invoke BlueZ ConnectProfile method with a callback that handles dbus return
   *  @returns None
   */
  inline void ConnectProfile(std::string uuid, std::function<void(const core::dbus::Result<void>&)> Callback) {
    ADK_LOG_DEBUG("BluezDeviceClient::ConnectProfile %s -->", uuid.c_str());
    try {
      object_->invoke_method_asynchronously_with_callback<
      DeviceInterfaces::Device1::Methods::ConnectProfile, void, std::string>(Callback, uuid);
    } catch (const std::runtime_error& e) {
      ADK_LOG_ERROR("BluezDeviceClient::ConnectProfile: %s", e.what());
    }
  }

   /** @fn DisconnectProfile
   *  @brief Invoke BlueZ DisconnectProfile method with a callback that handles dbus return
   *  @returns None
   */
  inline void DisconnectProfile(std::string uuid, std::function<void(const core::dbus::Result<void>&)> Callback) {
    ADK_LOG_DEBUG("BluezDeviceClient::DisconnectProfile %s -->", uuid.c_str());
    try {
      object_->invoke_method_asynchronously_with_callback<
      DeviceInterfaces::Device1::Methods::DisconnectProfile, void, std::string>(Callback, uuid);
    } catch (const std::runtime_error& e) {
      ADK_LOG_ERROR("BluezDeviceClient::DisconnectProfile: %s", e.what());
    }
  }

  /** @fn Disconnect
   *  @brief Invoke BlueZ Disconnect method
   *  @returns None
   */
  inline void Disconnect() {
    ADK_LOG_DEBUG("BluezDeviceClient::Disconnect -->");

    try {
      object_->invoke_method_asynchronously<
      DeviceInterfaces::Device1::Methods::Disconnect, void>();
    } catch (const std::runtime_error& e) {
      ADK_LOG_ERROR("BluezDeviceClient::Disconnect: %s", e.what());
    }
  }

  /** @fn CancelPairing
   *  @brief Invoke BlueZ CancelPairing method
   *  @returns None
   */
  inline void CancelPairing() {
    ADK_LOG_DEBUG("BluezDeviceClient::CancelPairing -->");

    try {
      object_->invoke_method_asynchronously<
      DeviceInterfaces::Device1::Methods::CancelPairing, void>();
    } catch (const std::runtime_error& e) {
      ADK_LOG_ERROR("BluezDeviceClient::CancelPairing: %s", e.what());
    }
  }

  /** @fn GetRemoteName
   *  @brief Get BlueZ device name
   *  @param name Pointer to return the name of remote device
   *  @returns true if name property value is retrieved successfully, else returns false.
   */
  inline bool GetRemoteName(std::string *name, std::string *err = nullptr) {
    ADK_LOG_DEBUG("BluezAdapterClient::GetRemoteName -->");

    assert(name != nullptr);

    try {
      *name = properties.name->get();
      return true;
    } catch (const std::runtime_error& e) {
      if (err != nullptr) {
        filter_org_bluez_errors(e, err);
      }
      ADK_LOG_ERROR("BluezAdapterClient::name: %s", e.what());
      return false;
    }
  }

  /** @fn GetPaired
   *  @brief Get device paired flag
   *  @param paired Pointer to return the paired status
   *  @returns true if Paired property is retrieved successfully,
   *           else returns false.
   */
  inline bool GetPaired(bool* paired, std::string *err = nullptr) {
      ADK_LOG_DEBUG("BluezDeviceClient::GetPaired -->");

      assert(paired != nullptr);

      try {
          *paired = properties.paired->get();
          return true;
      } catch (const std::runtime_error& e) {
        if (err != nullptr) {
            filter_org_bluez_errors(e, err);
        }
        ADK_LOG_ERROR("BluezDeviceClient::GetPaired: %s", e.what());
        return false;
      }
  }

  /** @fn GetConnected
   *  @brief Get device connected flag
   *  @param connected Pointer to return the connected status
   *  @returns true if Connected property is retrieved successfully,
   *           else returns false.
   */
  inline bool GetConnected(bool* connected, std::string *err = nullptr) {
      ADK_LOG_DEBUG("BluezDeviceClient::GetConnected -->");

      assert(connected != nullptr);

      try {
          *connected = properties.connected->get();
          return true;
      } catch (const std::runtime_error& e) {
        if (err != nullptr) {
            filter_org_bluez_errors(e, err);
        }
        ADK_LOG_ERROR("BluezDeviceClient::GetConnected: %s", e.what());
        return false;
      }
  }

  /** @fn GetDisconnectReason
   *  @brief Get code for last disconnect
   *  @param reason Reference for disconnect reason code
   *  @returns true if name property value is retrieved successfully, else returns false.
   */
  inline bool GetDisconnectReason(uint32_t &reason) {
  ADK_LOG_DEBUG("BluezAdapterClient::GetDisconnectReason -->");

  try {
    reason = properties.disconnectreason->get();
    return true;
  } catch (const std::runtime_error& e) {
    ADK_LOG_ERROR("BluezAdapterClient::name: %s", e.what());
    return false;
  }
 }
  /** @fn GetClass
   *  @brief Get Class of Device
   *  @param connected Pointer to return the class
   *  @returns true if Class property is retrieved successfully,
   *           else returns false.
   */
  inline bool GetClass(std::uint32_t* cod, std::string *err = nullptr) {
      ADK_LOG_DEBUG("BluezDeviceClient::GetClass -->");

      assert(cod != nullptr);

      try {
          *cod = properties.Class->get();
          return true;
      } catch (const std::runtime_error& e) {
        if (err != nullptr) {
            filter_org_bluez_errors(e, err);
        }
        ADK_LOG_ERROR("BluezDeviceClient::GetClass: %s", e.what());
        return false;
      }
  }

    /** @fn GetUUIDs
     *  @brief Get remote device's UUID list
     *  @param connected Pointer to return the UUIDs
     *  @returns true if UUIDs property is retrieved successfully,
     *           else returns false.
     */
    inline bool GetUUIDs(std::vector<std::string>* uuids, std::string *err = nullptr) {
        ADK_LOG_DEBUG("BluezDeviceClient::GetUUIDs -->");

        assert(uuids != nullptr);

        try {
            *uuids = properties.UUIDs->get();
            return true;
        } catch (const std::runtime_error& e) {
          if (err != nullptr) {
            filter_org_bluez_errors(e, err);
          }
          ADK_LOG_ERROR("BluezDeviceClient::GetUUIDs: %s", e.what());
          return false;
        }
    }

    /** @fn GetConnectedUUIDs
     *  @brief Get Connected UUID list
     *  @param connected Pointer to return the UUIDs
     *  @returns true if ConnectedUUIDs property is retrieved successfully,
     *           else returns false.
     */
    inline bool GetConnectedUUIDs(std::vector<std::string>* uuids, std::string *err = nullptr) {
        ADK_LOG_DEBUG("BluezDeviceClient::GetConnectedUUIDs -->");

        assert(uuids != nullptr);

        try {
            *uuids = properties.ConnectedUUIDs->get();
            return true;
        } catch (const std::runtime_error& e) {
          if (err != nullptr) {
            filter_org_bluez_errors(e, err);
          }
          ADK_LOG_ERROR("BluezDeviceClient::GetUUIDs: %s", e.what());
          return false;
        }
    }

 private:
  struct {
    std::shared_ptr<
        core::dbus::Property<DeviceInterfaces::Device1::Properties::Address>>
        address;
    std::shared_ptr<
        core::dbus::Property<DeviceInterfaces::Device1::Properties::Name>>
        name;
    std::shared_ptr<
        core::dbus::Property<DeviceInterfaces::Device1::Properties::Paired>>
        paired;
    std::shared_ptr<
        core::dbus::Property<DeviceInterfaces::Device1::Properties::Connected>>
        connected;
    std::shared_ptr<
        core::dbus::Property<DeviceInterfaces::Device1::Properties::Class>>
        Class;
     std::shared_ptr<
        core::dbus::Property<DeviceInterfaces::Device1::Properties::UUIDs>>
        UUIDs;
    std::shared_ptr<
        core::dbus::Property<DeviceInterfaces::Device1::Properties::DisconnectReason>>
        disconnectreason;
    std::shared_ptr<
       core::dbus::Property<DeviceInterfaces::Device1::Properties::ConnectedA2DPUUID>>
       connectedA2DPUUID;
    std::shared_ptr<
        core::dbus::Property<DeviceInterfaces::Device1::Properties::ConnectedUUIDs>>
        ConnectedUUIDs;
  } properties;

  core::dbus::Object::Ptr object_;
};
}  //  namespace bluetooth
}  //  namespace connectivity
}  //  namespace adk
#endif  // CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BLUEZDEVICECLIENT_H_
