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

#ifndef CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BLUEZOBJECTADAPTERCLIENT_H_
#define CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BLUEZOBJECTADAPTERCLIENT_H_

#include <core/dbus/service.h>
#include <core/dbus/skeleton.h>
#include <core/dbus/stub.h>

#include <core/dbus/asio/executor.h>
#include <core/dbus/bus.h>
#include <core/dbus/object.h>
#include <core/dbus/signal.h>

#include <memory>
#include <string>

#include <unistd.h>

#include <unistd.h>
#include <iostream>
#include <string>
#include <tuple>
#include <map>
#include <vector>

#include "bluezobjectadapterinterface.h"

namespace adk {
namespace connectivity {
namespace bluetooth {
class BluezObjectAdapterClient final : public dbus::Stub<Interfaces> {
 public:
  typedef std::shared_ptr<adk::connectivity::bluetooth::BluezObjectAdapterClient>
      Ptr;

  explicit BluezObjectAdapterClient(const dbus::Bus::Ptr& bus)
      : dbus::Stub<Interfaces>(bus),
        object_manager_(access_service()->object_for_path(
            dbus::types::ObjectPath("/"))) {
    std::cout << "BluezObjectAdapterClient::BluezObjectAdapterClient <-->" << std::endl;

    adapter_ = object_manager_->add_object_for_path(dbus::types::ObjectPath("/org/bluez/hci0"));

    signals.interfacesadded = object_manager_->get_signal<Interfaces::ObjectManager::Signals::InterfacesAdded>();  // NO LINT
    signals.interfacesremoved = object_manager_->get_signal<Interfaces::ObjectManager::Signals::InterfacesRemoved>();  // NO LINT

    properties.address =
        adapter_->get_property<Interfaces::Adapter1::Properties::Address>();
    properties.name =
        adapter_->get_property<Interfaces::Adapter1::Properties::Name>();
    properties.alias =
        adapter_->get_property<Interfaces::Adapter1::Properties::Alias>();
    properties.powered =
        adapter_->get_property<Interfaces::Adapter1::Properties::Powered>();
    properties.discovering =
        adapter_->get_property<Interfaces::Adapter1::Properties::Discovering>();
    properties.discoverable =
        adapter_->get_property<Interfaces::Adapter1::Properties::Discoverable>();
    properties.pairable =
        adapter_->get_property<Interfaces::Adapter1::Properties::Pairable>();
    properties.discoverabletimeout = adapter_->get_property<
        Interfaces::Adapter1::Properties::DiscoverableTimeout>();
    properties.pairabletimeout =
        adapter_
            ->get_property<Interfaces::Adapter1::Properties::PairableTimeout>();
  }

  ~BluezObjectAdapterClient() {
    std::cout << "BluezObjectAdapterClient::~BluezObjectAdapterClient()" << std::endl;
    access_bus()->stop();
  }

  void Init() {
    std::cout << "BluezObjectAdapterClient::Init -->" << std::endl;

    std::thread dbus_systemlistener{std::bind(&dbus::Bus::run, access_bus())};
    dbus_systemlistener.detach();
    std::cout << "BluezObjectAdapterClient::Init <--" << std::endl;
  }

  core::dbus::Object::Ptr GetObjectPtr() {
    std::cout << "BluezObjectAdapterClient::GetObjectPtr -->" << std::endl;
    return object_manager_;
  }

  std::shared_ptr<
      core::dbus::Signal<Interfaces::ObjectManager::Signals::InterfacesAdded, Interfaces::ObjectManager::Signals::InterfacesAdded::ArgumentType>>  //  NO LINT
      InterfacesAdded() {
    return signals.interfacesadded;
  }

  std::shared_ptr<
      core::dbus::Signal<Interfaces::ObjectManager::Signals::InterfacesRemoved, Interfaces::ObjectManager::Signals::InterfacesRemoved::ArgumentType>>  //  NO LINT
      InterfacesRemoved() {
    return signals.interfacesremoved;
  }

  inline  core::dbus::Result<adk::connectivity::bluetooth::Interfaces::ObjectManager::bluezObjectManagerInterfacesAndProperties> GetManagedObjects() {  // NO LINT
     std::cout << "BluezObjectAdapterClient::GetManagedObjects -->" << std::endl;
     return object_manager_->invoke_method_synchronously<Interfaces::ObjectManager::Methods::GetManagedObjects,  // NO LINT
                     adk::connectivity::bluetooth::Interfaces::ObjectManager::bluezObjectManagerInterfacesAndProperties>();  // NO LINT
  }

  inline void SetAlias(std::string name) {
    std::cout << "BluezObjectAdapterClient::SetAlias -->" << name << std::endl;
    properties.alias->set(name);
  }

  inline void SetPowered(bool b) {
    std::cout << "BluezObjectAdapterClient::SetPowered -->" << b << std::endl;
    properties.powered->set(b);
  }

  inline void SetDiscoverable(bool b) {
    std::cout << "BluezObjectAdapterClient::SetDiscoverable -->" << b << std::endl;
    properties.discoverable->set(b);
  }

  inline void SetPairable(bool b) {
    std::cout << "BluezObjectAdapterClient::SetPairable -->" << b << std::endl;
    properties.pairable->set(b);
  }
  inline void SetDiscoverableTimeout(std::uint32_t t) {
    std::cout << "BluezObjectAdapterClient::SetDiscoverableTimeout -->"
              << t << std::endl;
    properties.discoverabletimeout->set(t);
  }

  inline void SetPairableTimeout(std::uint32_t t) {
    std::cout << "BluezObjectAdapterClient::SetPairableTimeout -->"
              << t << std::endl;
    properties.pairabletimeout->set(t);
  }

  inline void StartDiscovery() {
    std::cout << "BluezObjectAdapterClient::StartDiscovery -->" << std::endl;
    adapter_->invoke_method_asynchronously<
        Interfaces::Adapter1::Methods::StartDiscovery, void>();
    return;
  }

  inline void StopDiscovery() {
    std::cout << "BluezObjectAdapterClient::StopDiscovery -->" << std::endl;
    adapter_->invoke_method_asynchronously<
        Interfaces::Adapter1::Methods::StopDiscovery, void>();
    return;
  }

  inline void RemoveDevice(core::dbus::types::ObjectPath object) {
    std::cout << "BluezObjectAdapterClient::RemoveDevice -->" << std::endl;
    adapter_->invoke_method_asynchronously<
        Interfaces::Adapter1::Methods::RemoveDevice, void>(object);
    return;
  }

  std::shared_ptr<
      core::dbus::Property<Interfaces::Adapter1::Properties::Address>>
  Address() {
    return properties.address;
  }

  std::shared_ptr<
      core::dbus::Property<Interfaces::Adapter1::Properties::Name>>
  Name() {
    return properties.name;
  }

  std::shared_ptr<
      core::dbus::Property<Interfaces::Adapter1::Properties::Alias>>
  Alias() {
    return properties.alias;
  }

  std::shared_ptr<
      core::dbus::Property<Interfaces::Adapter1::Properties::Powered>>
  Powered() {
    return properties.powered;
  }

  std::shared_ptr<
      core::dbus::Property<Interfaces::Adapter1::Properties::Discovering>>
      Discovering() {
    return properties.discovering;
  }

  std::shared_ptr<
      core::dbus::Property<Interfaces::Adapter1::Properties::Discoverable>>
  Discoverable() {
    return properties.discoverable;
  }
  std::shared_ptr<
      core::dbus::Property<Interfaces::Adapter1::Properties::Pairable>>
  Pairable() {
    return properties.pairable;
  }
  std::shared_ptr<core::dbus::Property<
      Interfaces::Adapter1::Properties::DiscoverableTimeout>>
  DiscoverableTimeout() {
    return properties.discoverabletimeout;
  }
  std::shared_ptr<
      core::dbus::Property<Interfaces::Adapter1::Properties::PairableTimeout>>
  PairableTimeout() {
    return properties.pairabletimeout;
  }

 private:
  struct {
    std::shared_ptr<
    core::dbus::Signal<Interfaces::ObjectManager::Signals::InterfacesAdded, Interfaces::ObjectManager::Signals::InterfacesAdded::ArgumentType>>  //  NO LINT
    interfacesadded;
    std::shared_ptr<
    core::dbus::Signal<Interfaces::ObjectManager::Signals::InterfacesRemoved, Interfaces::ObjectManager::Signals::InterfacesRemoved::ArgumentType>>  //  NO LINT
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
  } properties;

  core::dbus::Object::Ptr object_manager_;
  core::dbus::Object::Ptr adapter_;
};
}  // namespace bluetooth
}  // namespace connectivity
}  // namespace adk

#endif  // CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BLUEZOBJECTADAPTERCLIENT_H_
