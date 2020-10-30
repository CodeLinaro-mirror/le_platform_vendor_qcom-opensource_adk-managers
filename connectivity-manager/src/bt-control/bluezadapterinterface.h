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

#ifndef CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BLUEZADAPTERINTERFACE_H_
#define CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BLUEZADAPTERINTERFACE_H_

#include <core/dbus/service.h>
#include <core/dbus/skeleton.h>
#include <core/dbus/stub.h>

#include <core/dbus/asio/executor.h>
#include <core/dbus/bus.h>
#include <core/dbus/impl/object.h>
#include <core/dbus/object.h>
#include <core/dbus/property.h>

#include <memory>
#include <string>
#include <vector>

#include <unistd.h>

#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDOUT
#define ADK_LOG_LEVEL adk_log_level::DEBUG
#include "adk/log.h"

namespace adk {
namespace connectivity {
namespace bluetooth {
struct Interfaces {
  struct Adapter1 {
    static const std::string& name() {
      static const std::string s{"org.bluez.Adapter1"};
      return s;
    }
    struct Properties {
      struct Address {
        inline static std::string name() { return "Address"; }
        typedef Adapter1 Interface;
        typedef std::string ValueType;
        static const bool readable = true;
        static const bool writable = false;
      };
      struct Name {
        inline static std::string name() { return "Name"; }
        typedef Adapter1 Interface;
        typedef std::string ValueType;
        static const bool readable = true;
        static const bool writable = false;
      };
      struct Alias {
        inline static std::string name() { return "Alias"; }
        typedef Adapter1 Interface;
        typedef std::string ValueType;
        static const bool readable = true;
        static const bool writable = true;
      };
      struct Powered {
        static std::string name() { return "Powered"; }
        typedef Adapter1 Interface;
        typedef bool ValueType;
        static const bool readable = true;
        static const bool writable = true;
      };
      struct SplitMode {
        static std::string name() { return "SplitMode"; }
        typedef Adapter1 Interface;
        typedef bool ValueType;
        static const bool readable = true;
        static const bool writable = true;
      };
      struct Discovering  {
        static std::string name() { return "Discovering"; }
        typedef Adapter1 Interface;
        typedef bool ValueType;
        static const bool readable = true;
        static const bool writable = true;
      };
      struct Discoverable {
        static std::string name() { return "Discoverable"; }
        typedef Adapter1 Interface;
        typedef bool ValueType;
        static const bool readable = true;
        static const bool writable = true;
      };
      struct Pairable {
        static std::string name() { return "Pairable"; }
        typedef Adapter1 Interface;
        typedef bool ValueType;
        static const bool readable = true;
        static const bool writable = true;
      };
      struct DiscoverableTimeout {
        static std::string name() { return "DiscoverableTimeout"; }
        typedef Adapter1 Interface;
        typedef std::uint32_t ValueType;
        static const bool readable = true;
        static const bool writable = true;
      };
      struct PairableTimeout {
        static std::string name() { return "PairableTimeout"; }
        typedef Adapter1 Interface;
        typedef std::uint32_t ValueType;
        static const bool readable = true;
        static const bool writable = true;
      };
    };

    struct Methods {
      struct StartDiscovery {
        typedef Adapter1 Interface;
        inline static const std::string& name() {
          static const std::string s{"StartDiscovery"};
          return s;
        }
        inline static const std::chrono::milliseconds default_timeout() {
          return std::chrono::seconds{10};
        }
      };
      struct StopDiscovery {
        typedef Adapter1 Interface;
        inline static const std::string& name() {
          static const std::string s{"StopDiscovery"};
          return s;
        }
        inline static const std::chrono::milliseconds default_timeout() {
          return std::chrono::seconds{10};
        }
      };
      struct RemoveDevice {
        typedef Adapter1 Interface;
        inline static const std::string& name() {
          static const std::string s{"RemoveDevice"};
          return s;
        }
        inline static const std::chrono::milliseconds default_timeout() {
          return std::chrono::seconds{60};  // In case of BT link issues
        }
      };

      struct SetAFHMap {
        typedef Adapter1 Interface;
        inline static const std::string& name() {
          static const std::string s{"SetAFHMap"};
          return s;
        }
        inline static const std::chrono::milliseconds default_timeout() {
          return std::chrono::seconds{60};  // In case of BT link issues
        }
      };
    };
    virtual ~Adapter1() = default;
  };

  struct Media1 {
    static const std::string& name() {
      static const std::string s{"org.bluez.Media1"};
      return s;
    }
    struct Properties {
      struct RegisteredEndpoints {
        inline static std::string name() { return "RegisteredEndpoints"; }
        typedef Media1 Interface;
        typedef std::vector<std::string> ValueType;
        static const bool readable = true;
        static const bool writable = false;
      };
    };
    virtual ~Media1() = default;
  };

  struct VoiceCallManager {
    static const std::string& name() {
      static const std::string s{"org.ofono.VoiceCallManager"};
        return s;
    }
    struct Methods {
      struct Dial {
        typedef VoiceCallManager Interface;
        inline static const std::string& name() {
          static const std::string s{"Dial"};
          return s;
        }
        inline static const std::chrono::milliseconds default_timeout() {
          return std::chrono::seconds{10};
        }
      };
    };
  };

  struct ObjectManager {
    static const std::string& name() {
      static const std::string s{"org.freedesktop.DBus.ObjectManager"};
      return s;
    }

    struct Methods {
      struct GetManagedObjects {
        typedef ObjectManager Interface;
        inline static const std::string& name() {
          static const std::string s{"GetManagedObjects"};
          return s;
        }
        inline static const std::chrono::milliseconds default_timeout() {
          return std::chrono::seconds{10};
        }
        // org.freedesktop.DBus.ObjectManager.GetManagedObjects (out DICT<OBJPATH,DICT<STRING,DICT<STRING,VARIANT>>> objpath_interfaces_and_properties);
        typedef std::map<core::dbus::types::ObjectPath, std::map<std::string, std::map<std::string, core::dbus::types::Variant>>> ResultType;  //  NO LINT
      };
    };

    struct Signals {
       struct InterfacesAdded {
         inline static std::string name() { return "InterfacesAdded"; }
         typedef ObjectManager Interface;

//         org.freedesktop.DBus.ObjectManager.InterfacesAdded (OBJPATH object_path,
//                                                             DICT<STRING,DICT<STRING,VARIANT>> interfaces_and_properties);  // NO LINT
         typedef std::tuple<core::dbus::types::ObjectPath,
             std::map<std::string, std::map<std::string, core::dbus::types::Variant>>>
             ArgumentType;
       };
       struct InterfacesRemoved {
         inline static std::string name() { return "InterfacesRemoved"; }
         typedef ObjectManager Interface;

//         org.freedesktop.DBus.ObjectManager.InterfacesRemoved (OBJPATH object_path,
//                                                               ARRAY<STRING> interfaces);
         typedef std::tuple<core::dbus::types::ObjectPath, std::vector<std::string>> ArgumentType;  //  NO LINT
       };
    };
    typedef Interfaces::ObjectManager::Signals::InterfacesAdded::ArgumentType InterfaceAdded;  //  NO LINT
    typedef Interfaces::ObjectManager::Signals::InterfacesRemoved::ArgumentType InterfaceRemoved;  //  NO LINT
    typedef Interfaces::ObjectManager::Methods::GetManagedObjects::ResultType InterfacesAndProperties;   // NO LINT

    virtual ~ObjectManager() = default;
  };
};
}  // namespace bluetooth
}  // namespace connectivity
}  // namespace adk

namespace core {
namespace dbus {
namespace traits {
template <>
// struct Service<org::bluez::Adapter1> {
//    static std::string interface_name() { return "org.bluez.Adapter1"; }
//};
struct Service<adk::connectivity::bluetooth::Interfaces> {
  static std::string interface_name() {
    ADK_LOG_DEBUG("traits::Service<Interfaces>::interface_name() -->");
    return "org.bluez";
  }
};
}  // namespace traits
}  // namespace dbus
}  // namespace core

namespace dbus = core::dbus;

#endif  // CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BLUEZADAPTERINTERFACE_H_
