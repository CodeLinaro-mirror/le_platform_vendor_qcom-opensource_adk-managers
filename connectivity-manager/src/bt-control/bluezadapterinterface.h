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

#include <sdbus-c++/Types.h>

namespace adk {
namespace connectivity {
namespace bluetooth {
  namespace Adapter1 {
      static const std::string InterfaceName{"org.bluez.Adapter1"};
    namespace Properties {
      static const std::string Address{"Address"};
      static const std::string Name{"Name"};
      static const std::string Alias{"Alias"};
      static const std::string Powered{"Powered"};
      static const std::string SplitMode{"SplitMode"};
      static const std::string Discovering{"Discovering"};
      static const std::string Discoverable{"Discoverable"};
      static const std::string Pairable{"Pairable"};
      static const std::string DiscoverableTimeout{"DiscoverableTimeout"};
      static const std::string PairableTimeout{"PairableTimeout"};
    }

    namespace Methods {
      static const std::string StartDiscovery{"StartDiscovery"};
      static const std::string StopDiscovery{"StopDiscovery"};
      static const std::string RemoveDevice{"RemoveDevice"};
      static const std::string SetAFHMap{"SetAFHMap"};
    }

    namespace TimeOut {
      static const std::chrono::microseconds StartDiscovery{std::chrono::seconds{10}};
      static const std::chrono::microseconds StopDiscovery{std::chrono::seconds{10}};
      static const std::chrono::microseconds RemoveDevice{std::chrono::seconds{60}};
      static const std::chrono::microseconds SetAFHMap{std::chrono::seconds{60}};
    }

  }

  namespace ObjectManager {
    static const std::string InterfaceName{"org.freedesktop.DBus.ObjectManager"};
    typedef std::map<sdbus::ObjectPath, std::map<std::string, std::map<std::string, sdbus::Variant>>> InterfacesAndProperties;
    namespace Methods {
      static const std::string GetManagedObjects{"GetManagedObjects"};
    }

    namespace TimeOut {
      static const std::chrono::microseconds GetManagedObjects{std::chrono::seconds{10}};
    }
  }

  namespace Media1 {
    static const std::string InterfaceName{"org.bluez.Media1"};

    namespace Properties {
      static const std::string RegisteredEndpoints{"RegisteredEndpoints"};
    }
  }

  namespace VoiceCallManager {
    static const std::string InterfaceName{"org.ofono.VoiceCallManager"};

    namespace Methods {
      static const std::string Dial{"Dial"};
    }

    namespace TimeOut {
      static const std::chrono::microseconds Dial{std::chrono::seconds{10}};
    }
  }

}  // namespace bluetooth
}  // namespace connectivity
}  // namespace adk
#endif  // CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BLUEZADAPTERINTERFACE_H_
