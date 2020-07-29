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

#include "bluezadapterinterface.h"

#include <core/dbus/service.h>
#include <core/dbus/skeleton.h>
#include <core/dbus/stub.h>

#include <core/dbus/asio/executor.h>
#include <core/dbus/bus.h>
#include <core/dbus/object.h>
#include <core/dbus/signal.h>

#include <cutils/properties.h>

#include <unistd.h>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <vector>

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
class BluezAdapterClient final : public dbus::Stub<Interfaces> {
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
  typedef std::shared_ptr<adk::connectivity::bluetooth::BluezAdapterClient> Ptr;

  explicit BluezAdapterClient(const dbus::Bus::Ptr& bus)
      : dbus::Stub<Interfaces>(bus),
        object_manager_(
            access_service()->object_for_path(dbus::types::ObjectPath("/"))) {
    ADK_LOG_DEBUG("BluezAdapterClient::BluezAdapterClient <-->");

    adapter_ = object_manager_->add_object_for_path(
        dbus::types::ObjectPath("/org/bluez/hci0"));

    signals.interfacesadded = object_manager_->get_signal<
        Interfaces::ObjectManager::Signals::InterfacesAdded>();  // NO LINT
    signals.interfacesremoved = object_manager_->get_signal<
        Interfaces::ObjectManager::Signals::InterfacesRemoved>();  // NO LINT

    properties.address =
        adapter_->get_property<Interfaces::Adapter1::Properties::Address>();
    properties.name =
        adapter_->get_property<Interfaces::Adapter1::Properties::Name>();
    properties.alias =
        adapter_->get_property<Interfaces::Adapter1::Properties::Alias>();
    properties.powered =
        adapter_->get_property<Interfaces::Adapter1::Properties::Powered>();
    properties.splitmode =
        adapter_->get_property<Interfaces::Adapter1::Properties::SplitMode>();
    properties.discovering =
        adapter_->get_property<Interfaces::Adapter1::Properties::Discovering>();
    properties.discoverable =
        adapter_
            ->get_property<Interfaces::Adapter1::Properties::Discoverable>();
    properties.pairable =
        adapter_->get_property<Interfaces::Adapter1::Properties::Pairable>();
    properties.discoverabletimeout = adapter_->get_property<
        Interfaces::Adapter1::Properties::DiscoverableTimeout>();
    properties.pairabletimeout =
        adapter_
            ->get_property<Interfaces::Adapter1::Properties::PairableTimeout>();
    properties.registered_endpoints = adapter_->get_property<
        Interfaces::Media1::Properties::RegisteredEndpoints>();
  }

  ~BluezAdapterClient() {
    ADK_LOG_DEBUG("BluezAdapterClient::~BluezAdapterClient()");
    access_bus()->stop();

    if (dbus_systemlistener_.joinable()) {
      dbus_systemlistener_.join();
    }
  }

  /** @fn Init
   *  @brief Initialise BluezAdapterClient and start D-bus listener thread
   *  @returns None.
   */
  void Init() {
    ADK_LOG_DEBUG("BluezAdapterClient::Init -->");

    dbus_systemlistener_ =
        std::thread(std::bind(&dbus::Bus::run, access_bus()));
    ADK_LOG_DEBUG("BluezAdapterClient::Init <--");
  }

  /** @fn Address
   *  @brief Get pointer for BT device address property.
   *  @returns BT device address pointer.
   */
  std::shared_ptr<
      core::dbus::Property<Interfaces::Adapter1::Properties::Address>>
  Address() {
    return properties.address;
  }

  /** @fn Name
   *  @brief Get pointer for BT device name property.
   *  @returns BT device name pointer.
   */
  std::shared_ptr<core::dbus::Property<Interfaces::Adapter1::Properties::Name>>
  Name() {
    return properties.name;
  }

  /** @fn Alias
   *  @brief Get pointer for BT device alias property.
   *  @returns BT device alias pointer.
   */
  std::shared_ptr<core::dbus::Property<Interfaces::Adapter1::Properties::Alias>>
  Alias() {
    return properties.alias;
  }

  /** @fn Powered
   *  @brief Get pointer for BT device Powered property.
   *  @returns BT device Powered pointer.
   */
  std::shared_ptr<
      core::dbus::Property<Interfaces::Adapter1::Properties::Powered>>
  Powered() {
    return properties.powered;
  }

  /** @fn SplitMode
   *  @brief Get pointer for BT device SplitMode property.
   *  @returns BT device Powered pointer.
   */
  std::shared_ptr<
      core::dbus::Property<Interfaces::Adapter1::Properties::SplitMode>>
  SplitMode() {
    return properties.splitmode;
  }

  /** @fn Discovering
   *  @brief Get pointer for BT device Discovering property.
   *  @returns BT device Discovering pointer.
   */
  std::shared_ptr<
      core::dbus::Property<Interfaces::Adapter1::Properties::Discovering>>
  Discovering() {
    return properties.discovering;
  }

  /** @fn Discoverable
   *  @brief Get pointer for BT device Discoverable property.
   *  @returns BT device Discoverable pointer.
   */
  std::shared_ptr<
      core::dbus::Property<Interfaces::Adapter1::Properties::Discoverable>>
  Discoverable() {
    return properties.discoverable;
  }

  /** @fn Pairable
   *  @brief Get pointer for BT device Pairable property.
   *  @returns BT device Pairable pointer.
   */
  std::shared_ptr<
      core::dbus::Property<Interfaces::Adapter1::Properties::Pairable>>
  Pairable() {
    return properties.pairable;
  }

  /** @fn DiscoverableTimeout
   *  @brief Get pointer for BT device DiscoverableTimeout property.
   *  @returns BT device DiscoverableTimeout pointer.
   */
  std::shared_ptr<core::dbus::Property<
      Interfaces::Adapter1::Properties::DiscoverableTimeout>>
  DiscoverableTimeout() {
    return properties.discoverabletimeout;
  }

  /** @fn PairableTimeout
   *  @brief Get pointer for BT device PairableTimeout property.
   *  @returns BT device PairableTimeout pointer.
   */
  std::shared_ptr<
      core::dbus::Property<Interfaces::Adapter1::Properties::PairableTimeout>>
  PairableTimeout() {
    return properties.pairabletimeout;
  }

  /** @fn RegisteredEndpoints
   *  @brief Get pointer for BT device RegisteredEndpoints property.
   *  @returns BT device RegisteredEndpoints pointer.
   */
  std::shared_ptr<
      core::dbus::Property<Interfaces::Media1::Properties::RegisteredEndpoints>>
  RegisteredEndpoints() {
      return properties.registered_endpoints;
  }

  /** @fn GetObjectPtr
   *  @brief Get object manager pointer
   *  @returns object manager pointer.
   */
  core::dbus::Object::Ptr GetObjectPtr() {
    ADK_LOG_DEBUG("BluezAdapterClient::GetObjectPtr -->");
    return object_manager_;
  }

  /** @fn InterfacesAdded
   *  @brief Get pointer to invoke BT device interface added methods.
   *  @returns BT device interface added pointer.
   */
  std::shared_ptr<
      core::dbus::Signal<Interfaces::ObjectManager::Signals::InterfacesAdded,
                         Interfaces::ObjectManager::Signals::InterfacesAdded::
                             ArgumentType>>  //  NO LINT
      InterfacesAdded() {
    return signals.interfacesadded;
  }

  /** @fn InterfacesRemoved
   *  @brief Get pointer to invoke BT device interface removed methods.
   *  @returns BT device interface removed pointer.
   */
  std::shared_ptr<
      core::dbus::Signal<Interfaces::ObjectManager::Signals::InterfacesRemoved,
                         Interfaces::ObjectManager::Signals::InterfacesRemoved::
                             ArgumentType>>  //  NO LINT
      InterfacesRemoved() {
    return signals.interfacesremoved;
  }

  /** @fn SetAlias
   *  @brief Set BlueZ device alias
   *  @returns true if alias property is set successfully, else returns false.
   */
  inline bool SetAlias(std::string name, std::string* err = nullptr) {
    ADK_LOG_DEBUG("BluezAdapterClient::SetAlias: %s", name.c_str());

    try {
      set_property<Interfaces::Adapter1::Properties::Alias>(name);
      return true;
    } catch (const std::runtime_error& e) {
      if (err != nullptr) {
        filter_org_bluez_errors(e, err);
      }
      ADK_LOG_ERROR("BluezAdapterClient::SetAlias: %s", e.what());
      return false;
    }
  }

  /** @fn GetAlias
   *  @brief Get BlueZ device alias
   *  @returns true if alias property is retrieved successfully, else returns false.
   */
  inline bool GetAlias(std::string &alias, std::string* err = nullptr) {
    ADK_LOG_DEBUG("BluezAdapterClient::GetAlias");

    try {
      alias = get_property<Interfaces::Adapter1::Properties::Alias>();
      return true;
    } catch (const std::runtime_error& e) {
      if (err != nullptr) {
        filter_org_bluez_errors(e, err);
      }
      ADK_LOG_ERROR("BluezAdapterClient::GetAlias: %s", e.what());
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
      set_property<Interfaces::Adapter1::Properties::Powered>(value);
      return true;
    } catch (const std::runtime_error& e) {
      if (err != nullptr) {
        filter_org_bluez_errors(e, err);
      }
      ADK_LOG_ERROR("BluezAdapterClient::SetPowered: %s", e.what());
      return false;
    }
  }

  /** @fn GetPowered
   *  @brief Get BlueZ powered flag
   *  @param powered Pointer to return the powered status
   *  @returns true if Powered property is retrieved successfully,
   *           else returns false.
   */
  inline bool GetPowered(bool* powered, std::string * err = nullptr) {
    ADK_LOG_DEBUG("BluezAdapterClient::GetPowered -->");

    assert(powered != nullptr);

    try {
      *powered = get_property<Interfaces::Adapter1::Properties::Powered>();
      return true;
    } catch (const std::runtime_error& e) {
      if (err != nullptr) {
        filter_org_bluez_errors(e, err);
      }
      ADK_LOG_ERROR("BluezAdapterClient::GetPowered: %s", e.what());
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
      set_property<Interfaces::Adapter1::Properties::SplitMode>(value);

      // set the split source codecs in the audio HAL
      // format is: <codec1>-<codec2>-<codec3>... e.g. "sbc-aptx-aptxtws-aptxhd-aac-ldac"
      const char *codec_list = "sbc-aac-aptx-aptxadaptive";
      if (value) {
        ADK_LOG_DEBUG("BluezAdapterClient::SetSplitMode: Setting audio HAL source split to %s", codec_list );
        if ( property_set("persist.bt.a2dp_offload_cap", codec_list ) < 0) {
          throw std::runtime_error("property_set persist.bt.a2dp_offload_cap failed");
        }
        if ( property_set("persist.vendor.bt.a2dp_offload_cap", codec_list ) < 0) {
          throw std::runtime_error("property_set persist.vendor.bt.a2dp_offload_cap failed");
        }
      } else {
        if ( property_set("persist.bt.a2dp_offload_cap", "") < 0) {
          throw std::runtime_error("property_set persist.bt.a2dp_offload_cap failed");
        }
        if ( property_set("persist.vendor.bt.a2dp_offload_cap", "") < 0) {
          throw std::runtime_error("property_set persist.vendor.bt.a2dp_offload_cap failed");
        }
      }

      return true;
    } catch (const std::runtime_error& e) {
      if (err != nullptr) {
        filter_org_bluez_errors(e, err);
      }
      ADK_LOG_ERROR("BluezAdapterClient::SetSplitMode: %s", e.what());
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
      set_property<Interfaces::Adapter1::Properties::Discoverable>(value);
      return true;
    } catch (const std::runtime_error& e) {
      if (err != nullptr) {
        filter_org_bluez_errors(e, err);
      }
      ADK_LOG_ERROR("BluezAdapterClient::SetDiscoverable: %s", e.what());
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
      set_property<Interfaces::Adapter1::Properties::Pairable>(value);
      return true;
    } catch (const std::runtime_error& e) {
      if (err != nullptr) {
        filter_org_bluez_errors(e, err);
      }
      ADK_LOG_ERROR("BluezAdapterClient::SetPairable: %s", e.what());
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
    ADK_LOG_DEBUG("BluezAdapterClient::SetDiscoverableTimeout: %d",
                  value);

    try {
      set_property<Interfaces::Adapter1::Properties::DiscoverableTimeout>(value);
      return true;
    } catch (const std::runtime_error& e) {
      if (err != nullptr) {
        filter_org_bluez_errors(e, err);
      }
      ADK_LOG_ERROR("BluezAdapterClient::SetDiscoverableTimeout: %s", e.what());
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
      set_property<Interfaces::Adapter1::Properties::PairableTimeout>(value);
      return true;
    } catch (const std::runtime_error& e) {
      if (err != nullptr) {
        filter_org_bluez_errors(e, err);
      }
      ADK_LOG_ERROR("BluezAdapterClient::SetPairableTimeout: %s", e.what());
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
      adapter_->invoke_method_asynchronously<
          Interfaces::Adapter1::Methods::StartDiscovery, void>();
    } catch (const std::runtime_error& e) {
      ADK_LOG_ERROR("BluezDeviceClient::StartDiscovery: %s", e.what());
    }
  }

  /** @fn GetDiscoverable
   *  @brief Get BlueZ Discoverable  flag
   *  @param discoverable Pointer to return the value of the BlueZ Discoverable
   *  flag.
   *  @returns true if discoverable property is retrieved successfully,
   *           else returns false.
   */
  inline bool GetDiscoverable (bool* discoverable, std::string* err = nullptr) {
    ADK_LOG_DEBUG("BluezAdapterClient::GetDiscoverable  -->");

    assert(discoverable != nullptr);

    try {
      *discoverable = get_property<Interfaces::Adapter1::Properties::Discoverable>();
      return true;
    } catch (const std::runtime_error& e) {
      if (err != nullptr) {
        filter_org_bluez_errors(e, err);
      }
      ADK_LOG_ERROR("BluezAdapterClient::GetDiscoverable: %s", e.what());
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
      *discovering = get_property<Interfaces::Adapter1::Properties::Discovering>();
      return true;
    } catch (const std::runtime_error& e) {
      if (err != nullptr) {
        filter_org_bluez_errors(e, err);
      }
      ADK_LOG_ERROR("BluezAdapterClient::GetDiscovering: %s", e.what());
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
      adapter_->invoke_method_asynchronously<
          Interfaces::Adapter1::Methods::StopDiscovery, void>();
    } catch (const std::runtime_error& e) {
      ADK_LOG_ERROR("BluezDeviceClient::StopDiscovery: %s", e.what());
    }
  }

  /** @fn RemoveDevice
   *  @brief Remove device in BlueZ interface
   *  @param object object path to be removed
   *  @returns None
   */
  inline void RemoveDevice(core::dbus::types::ObjectPath object) {
    ADK_LOG_DEBUG("BluezAdapterClient::RemoveDevice -->");

    try {
      adapter_->invoke_method_asynchronously<
          Interfaces::Adapter1::Methods::RemoveDevice, void>(object);
    } catch (const std::runtime_error& e) {
      ADK_LOG_ERROR("BluezDeviceClient::RemoveDevice: %s", e.what());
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
      adapter_->invoke_method_asynchronously<
          Interfaces::Adapter1::Methods::SetAFHMap, void>(afhMap);
    } catch (const std::runtime_error& e) {
      ADK_LOG_ERROR("BluezDeviceClient::SetAFHMap: %s", e.what());
    }
  }

  /** @fn Dial
   *  @brief Invoke Ofono Dial method with a callback that handles dbus return
   *  @returns None
   */
  inline void Dial(std::string number, std::function<void(const core::dbus::Result<void>&)> Callback) {
    ADK_LOG_DEBUG("VoiceCallManager::Dial %s", number.c_str());
    try {
      adapter_->invoke_method_asynchronously_with_callback<
          Interfaces::VoiceCallManager::Methods::Dial, void, std::string>(Callback, number);
    } catch (const std::runtime_error& e) {
      ADK_LOG_ERROR("VoiceCallManager::Dial: %s", e.what());
    }
  }

  /** @fn GetManagedObjects
   *  @brief Get current dbus object tree from object manager.
   *  @param objects Reference to a map to populate with returned dbus objects,
   *         and their respective interfaces and properties.
   *  @returns True if dbus method call is successful, false otherwise.
   */
  inline bool GetManagedObjects(Interfaces::ObjectManager::InterfacesAndProperties& objects) {
    ADK_LOG_DEBUG("BluezAdapterClient::GetManagedObjects -->");
    try {
      objects = object_manager_->invoke_method_asynchronously<
          Interfaces::ObjectManager::Methods::GetManagedObjects,
          Interfaces::ObjectManager::InterfacesAndProperties>().get().value();
    } catch (const std::runtime_error& e) {
      ADK_LOG_ERROR("BluezAdapterClient::GetManagedObjects: %s", e.what());
      return false;
    }
    return true;
  }

 private:
  /** @fn set_property
   *  @brief Call org.freedesktop.DBus.Properties.Set() on a remote DBus object
   *  @param Property Type of property to set the value of (template parameter)
   *  @param value New value to set the property to
   *  @returns None
   */
  template <typename PropertyType>
  void inline set_property(const typename PropertyType::ValueType& value) {
    if (!PropertyType::writable) {
        throw std::runtime_error("Property is not writable");
    }
    adapter_->invoke_method_synchronously<
        core::dbus::interfaces::Properties::Set, void>(
        PropertyType::Interface::name(), PropertyType::name(),
        core::dbus::types::TypedVariant<typename PropertyType::ValueType>(value));
  }

  /** @fn get_property
   *  @brief Call org.freedesktop.DBus.Properties.Set() on a remote DBus object
   *  @param Property Type of property to get the value of (template parameter)
   *  @param value New value to set the property to
   *  @returns Type of Property
   */
  template <typename PropertyType>
  inline typename PropertyType::ValueType get_property() {
    if (!PropertyType::readable) {
      throw std::runtime_error("Property is not readable");
    }

    return adapter_->invoke_method_synchronously<
        core::dbus::interfaces::Properties::Get,
        core::dbus::types::TypedVariant<typename PropertyType::ValueType>>(
        PropertyType::Interface::name(), PropertyType::name()).value().get();
  }

  struct {
    std::shared_ptr<
        core::dbus::Signal<Interfaces::ObjectManager::Signals::InterfacesAdded,
                           Interfaces::ObjectManager::Signals::InterfacesAdded::
                               ArgumentType>>  //  NO LINT
        interfacesadded;
    std::shared_ptr<core::dbus::Signal<
        Interfaces::ObjectManager::Signals::InterfacesRemoved,
        Interfaces::ObjectManager::Signals::InterfacesRemoved::
            ArgumentType>>  //  NO LINT
        interfacesremoved;
  } signals;

  struct {
    std::shared_ptr<
        core::dbus::Property<Interfaces::Adapter1::Properties::Address>>
        address;
    std::shared_ptr<
        core::dbus::Property<Interfaces::Adapter1::Properties::Name>>
        name;
    std::shared_ptr<
        core::dbus::Property<Interfaces::Adapter1::Properties::Alias>>
        alias;
    std::shared_ptr<
        core::dbus::Property<Interfaces::Adapter1::Properties::Powered>>
        powered;
    std::shared_ptr<
        core::dbus::Property<Interfaces::Adapter1::Properties::SplitMode>>
        splitmode;
    std::shared_ptr<
        core::dbus::Property<Interfaces::Adapter1::Properties::Discovering>>
        discovering;
    std::shared_ptr<
        core::dbus::Property<Interfaces::Adapter1::Properties::Discoverable>>
        discoverable;
    std::shared_ptr<
        core::dbus::Property<Interfaces::Adapter1::Properties::Pairable>>
        pairable;
    std::shared_ptr<core::dbus::Property<
        Interfaces::Adapter1::Properties::DiscoverableTimeout>>
        discoverabletimeout;
    std::shared_ptr<
        core::dbus::Property<Interfaces::Adapter1::Properties::PairableTimeout>>
        pairabletimeout;
    std::shared_ptr<
        core::dbus::Property<Interfaces::Media1::Properties::RegisteredEndpoints>>
        registered_endpoints;
  } properties;

  core::dbus::Object::Ptr object_manager_;
  core::dbus::Object::Ptr adapter_;
  std::thread dbus_systemlistener_;
};
}  // namespace bluetooth
}  // namespace connectivity
}  // namespace adk

#endif  // CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BLUEZADAPTERCLIENT_H_
