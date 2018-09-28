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

#include <core/dbus/bus.h>
#include <core/dbus/message.h>
#include <core/dbus/service.h>

namespace core {
namespace dbus {

struct Bus::Private {};
Bus::Bus(const std::string& address) {}
Bus::Bus(WellKnownBus bus) {}
Bus::~Bus() noexcept {}

struct Message::Reader::Private {};
Message::Reader::Reader() {}
Message::Reader::Reader(const std::shared_ptr<Message>& msg) {}
Message::Reader::Reader(Message::Reader&& that) {}
Message::Reader& Message::Reader::operator=(Message::Reader&& rhs) {
  return *this;
}
Message::Reader::~Reader() {}

struct Message::Writer::Private {};
Message::Writer::Writer(const std::shared_ptr<Message>& msg) {}
Message::Writer::Writer(Message::Writer&& that) {}
Message::Writer& Message::Writer::operator=(Message::Writer&& rhs) {
  return *this;
}
Message::Writer::~Writer() {}
void Message::Writer::push_stringn(const char* value, std::size_t) {}

struct Message::Private {};
Message::Message(std::unique_ptr<Message::Private> p) {}
Message::~Message() {}

Service::Service(const Bus::Ptr& connection, const std::string& name) {}
Service::Service(const Bus::Ptr& connection, const std::string& name,
                 const Bus::RequestNameFlag& flags) {}

}  // namespace dbus
}  // namespace core
