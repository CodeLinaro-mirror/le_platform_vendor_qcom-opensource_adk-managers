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

#ifndef CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BLUEZDEVICEINTERFACE_H_
#define CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BLUEZDEVICEINTERFACE_H_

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
struct DeviceInterfaces {
  struct Device1 {
    static const std::string& name() {
      static const std::string s{"org.bluez.Device1"};
      return s;
    }
    struct Properties {
      struct Address {
        inline static std::string name() { return "Address"; }
        typedef Device1 Interface;
        typedef std::string ValueType;
        static const bool readable = true;
        static const bool writable = false;
      };
      struct Name {
        inline static std::string name() { return "Name"; }
        typedef Device1 Interface;
        typedef std::string ValueType;
        static const bool readable = true;
        static const bool writable = false;
      };
      struct Paired {
        static std::string name() { return "Paired"; }
        typedef Device1 Interface;
        typedef bool ValueType;
        static const bool readable = true;
        static const bool writable = false;
      };
      struct Connected {
        static std::string name() { return "Connected"; }
        typedef Device1 Interface;
        typedef bool ValueType;
        static const bool readable = true;
        static const bool writable = false;
      };
      struct DisconnectReason {
        static std::string name() { return "DisconnectReason"; }
        typedef Device1 Interface;
        typedef std::uint32_t ValueType;
        static const bool readable = true;
        static const bool writable = false;
      };
      struct Class {
        static std::string name() { return "Class"; }
        typedef Device1 Interface;
        typedef std::uint32_t ValueType;
        static const bool readable = true;
        static const bool writable = false;
      };
      struct UUIDs {
        static std::string name() { return "UUIDs"; }
        typedef Device1 Interface;
        typedef std::vector<std::string> ValueType;
        static const bool readable = true;
        static const bool writable = false;
      };
      struct ConnectedA2DPUUID {
        static std::string name() { return "ConnectedA2DPUUID"; }
        typedef Device1 Interface;
        typedef std::string ValueType;
        static const bool readable = true;
        static const bool writable = false;
      };
      struct ConnectedUUIDs {
        static std::string name() { return "ConnectedUUIDs"; }
        typedef Device1 Interface;
        typedef std::vector<std::string> ValueType;
        static const bool readable = true;
        static const bool writable = false;
      };
    };

    struct Methods {
      struct Pair {
        typedef Device1 Interface;
        inline static const std::string& name() {
          static const std::string s{"Pair"};
          return s;
        }
        inline static const std::chrono::milliseconds default_timeout() {
          return std::chrono::seconds{60};  // Pairing can take a very long time
        }
      };
     struct Connect {
        typedef Device1 Interface;
        inline static const std::string& name() {
          static const std::string s{"Connect"};
          return s;
        }
        inline static const std::chrono::milliseconds default_timeout() {
          return std::chrono::seconds{60};  // In case of renegotiating bonding
        }
      };
     struct ConnectProfile {
        typedef Device1 Interface;
        inline static const std::string& name() {
          static const std::string s{"ConnectProfile"};
          return s;
        }
        inline static const std::chrono::milliseconds default_timeout() {
          return std::chrono::seconds{60};  // In case of renegotiating bonding
        }
      };
     struct DisconnectProfile {
        typedef Device1 Interface;
        inline static const std::string& name() {
          static const std::string s{"DisconnectProfile"};
          return s;
        }
        inline static const std::chrono::milliseconds default_timeout() {
          return std::chrono::seconds{60};  // In case of renegotiating bonding
        }
      };
     struct Disconnect {
        typedef Device1 Interface;
        inline static const std::string& name() {
          static const std::string s{"Disconnect"};
          return s;
        }
        inline static const std::chrono::milliseconds default_timeout() {
          return std::chrono::seconds{60};  // In case of BT link issue
        }
      };
      struct CancelPairing {
        typedef Device1 Interface;
        inline static const std::string& name() {
          static const std::string s{"CancelPairing"};
          return s;
        }
        inline static const std::chrono::milliseconds default_timeout() {
          return std::chrono::seconds{60};  // In case of renegotiating bonding
        }
      };
    };
    virtual ~Device1() = default;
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
struct Service<adk::connectivity::bluetooth::DeviceInterfaces> {
  static std::string interface_name() {
    ADK_LOG_DEBUG("traits::Service<Interfaces>::interface_name() -->");
    return "org.bluez";
  }
};
}  // namespace traits
}  // namespace dbus
}  // namespace core

namespace dbus = core::dbus;

#endif  // CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BLUEZDEVICEINTERFACE_H_
