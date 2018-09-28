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

#include "adk/ipc/serviceemitter.h"
#include "adk/ipc/servicelistener.h"
#include "adk/ipc/session-bus.h"

namespace dbus = core::dbus;

namespace adk {
namespace ipc {

dbus::Bus::Ptr the_session_bus() {
  dbus::Bus::Ptr session_bus =
      std::make_shared<dbus::Bus>(dbus::WellKnownBus::session);
  return session_bus;
}

Emitter::Emitter(const dbus::Bus::Ptr& bus,
                                         const std::string& conname)
    : Skeleton<Service>(bus) {}

Emitter::Emitter(const std::string& conname)
    : Emitter(the_session_bus(), conname) {}

bool Emitter::LaunchConnection() {
  return (StartServerService());
}

bool Emitter::EmitMessageSignal(
    const AdkMessageSignalPayload& payload) const {
  return true;
}

}  // namespace ipc
}  // namespace adk
