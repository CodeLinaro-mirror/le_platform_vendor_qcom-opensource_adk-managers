/*
Copyright (c) 2019-2020, The Linux Foundation. All rights reserved.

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

#ifndef GATTSERVERCB_H_
#define GATTSERVERCB_H_

#include <string>
#include <cstdint>

#include "GattServerCallback.hpp"
#include "GattCharacteristic.hpp"
#include "GattDescriptor.hpp"
#include "GattService.hpp"

using namespace gatt;
using std::string;

namespace wbo {
class WifiBleOnboardingServer;

class GattServerCb final : public GattServerCallback {
  public:
    explicit GattServerCb(WifiBleOnboardingServer *server) : bleServer_(server) {}
    ~GattServerCb() = default;

    void onConnectionStateChange(string deviceAddress,
                                 int status,
                                 int newState);
    void onServiceAdded(int status,
                        GattService *service);
    void onCharacteristicReadRequest(string deviceAddress,
                                     int requestId,
                                     int offset,
                                     GattCharacteristic *characteristic);
    void onCharacteristicWriteRequest(string deviceAddress,
                                      int requestId,
                                      GattCharacteristic *characteristic,
                                      bool preparedWrite,
                                      bool responseNeeded,
                                      int offset,
                                      uint8_t* value, int length);
    void onExecuteWrite(string deviceAddress,
                        int requestId,
                        bool execute);
    void onDescriptorReadRequest(string deviceAddress,
                                int requestId,
                                int offset,
                                GattDescriptor *descriptor);
    void onDescriptorWriteRequest(string deviceAddress,
                                  int requestId,
                                  GattDescriptor *descriptor,
                                  bool preparedWrite,
                                  bool responseNeeded,
                                  int offset,
                                  uint8_t* value, int length);

    void onMtuChanged(string deviceAddress, int mtu);

    void onConnectionUpdated(string deviceAddress,
                             int interval,
                             int latency,
                             int timeout,
                             int status);

  private:
    // GATT Status error code defines
    static const int GATT_INVALID_ATTRIBUTE_LENGTH = 0xd;
    static const int GATT_SUCCESS = 0x0;

    GattServerCb(const GattServerCb&) = delete;
    GattServerCb& operator=(const GattServerCb&) = delete;

    void WifiConnectRequest(const string& params) const;

    WifiBleOnboardingServer *bleServer_;
    string receivedConnectionParams_;
    GattCharacteristic *executeWriteCharacteristic_;

};
}  // namespace wbo

#endif  // GATTSERVERCB_H_

