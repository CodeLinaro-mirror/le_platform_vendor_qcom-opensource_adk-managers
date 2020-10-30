/*
Copyright (c) 2020, The Linux Foundation. All rights reserved.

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

#ifndef VOICECALLINTERFACE_H_
#define VOICECALLINTERFACE_H_

#include <string>

#include "adk/log.h"

#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDOUT
#define ADK_LOG_LEVEL adk_log_level::DEBUG

namespace adk {
namespace connectivity {
namespace bluetooth {
struct VoiceCallInterfaces {
  struct VoiceCall {
    static const std::string& name() {
      static const std::string s{"org.ofono.VoiceCall"};
      return s;
    }

    struct Methods {
      struct Answer {
        typedef VoiceCall Interface;
        inline static const std::string& name() {
          static const std::string s{"Answer"};
          return s;
        }
        inline static const std::chrono::milliseconds default_timeout() {
          return std::chrono::seconds{60};  // TODO: Revisit this timer
        }
      };

      struct Hangup {
        typedef VoiceCall Interface;
        inline static const std::string& name() {
          static const std::string s{"Hangup"};
          return s;
        }
        inline static const std::chrono::milliseconds default_timeout() {
          return std::chrono::seconds{60};  // TODO: Revisit this timer
        }
      };
    };

    struct Properties {
      struct LineIdentification {
        inline static std::string name() { return "LineIdentification"; }
        typedef VoiceCall Interface;
        typedef std::string ValueType;
        static const bool readable = true;
        static const bool writable = false;
      };

      struct State {
        inline static std::string name() { return "State"; }
        typedef VoiceCall Interface;
        typedef std::string ValueType;
        static const bool readable = true;
        static const bool writable = false;
      };

      struct RingTone {
        inline static std::string name() { return "RingTone"; }
        typedef VoiceCall Interface;
        typedef std::string ValueType;
        static const bool readable = true;
        static const bool writable = false;
      };
    };
  };
};
}  // namespace bluetooth
}  // namespace connectivity
}  // namespace adk

// As defined in core/dbus/traits/service.h
namespace core {
namespace dbus {
namespace traits {
template <>
struct Service<adk::connectivity::bluetooth::VoiceCallInterfaces> {
  static std::string interface_name() {
    ADK_LOG_DEBUG("traits::Service<VoiceCallInterfaces>::interface_name()");
    return "org.bluez";
  }
};
}  // namespace traits
}  // namespace dbus
}  // namespace core

namespace dbus = core::dbus;

#endif  // VOICECALLINTERFACE_H_
