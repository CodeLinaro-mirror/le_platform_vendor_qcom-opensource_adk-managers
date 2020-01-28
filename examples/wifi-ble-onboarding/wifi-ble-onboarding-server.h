/*
Copyright (c) 2019, The Linux Foundation. All rights reserved.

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

#ifndef WIFIBLEONBOARDINGSERVER_H_
#define WIFIBLEONBOARDINGSERVER_H_

#include <string>
#include <memory>
#include <cstdint>

#include "GattServer.hpp"
#include "GattLeAdvertiser.hpp"
#include "gatt-server-cb.h"

#include "wbo-messages.h"
#include "msgqueue.hpp"

using namespace gatt;
class gatt::GattLeAdvertiser;
class gatt::GattService;
class gatt::GattCharacteristic;
class gatt::GattDescriptor;
class gatt::AdvertisingSetParameters;
class gatt::AdvertiseData;


namespace wbo {
class AdvertisingSetCb;
class WifiBleOnboarding;

class WifiBleOnboardingServer final {
  public:
    enum class WBOState { kIdle, kStarting, kRunning };

    explicit WifiBleOnboardingServer(WifiBleOnboarding* parent);
    ~WifiBleOnboardingServer();

    void QueueBleCb(OnBoardingEvent *event);
    void Run();

    WBOState ServerState() const { return state_; }

  private:
    inline static const std::string& adv_data() {
        static const std::string adv_data{"Wifi BLE Onboarding Server App"};
            return adv_data;
    }

    // Wifi Ble Onboarding is not a standard BLE Service yet!
    // Service and Characteristic UUIDs to provisionally define this example service
    const Uuid SERVICE_UUID = Uuid::FromString("0000AA01-0000-1000-8000-008012340000");
    const Uuid SCAN_REQUEST_CHAR1_UUID = Uuid::FromString("0000AA01-0000-1000-8000-008012340001");
    const Uuid SCAN_RECORD_CHAR2_UUID = Uuid::FromString("0000AA01-0000-1000-8000-008012340002");
    const Uuid CONNECT_REQUEST_CHAR3_UUID = Uuid::FromString("0000AA01-0000-1000-8000-008012340003");
    const Uuid CONNECTED_CHAR4_UUID = Uuid::FromString("0000AA01-0000-1000-8000-008012340004");
    const Uuid CCCD_UUID = Uuid::From16Bit(0x2902);

    enum GattConnectionState {
      kDisconnect = 0,
      kConnected = 2
    };

    enum GattProperties {
      kGattPropRead = 0x02,
      kGattPropWrite = 0x08,
      kGattPropNotify = 0x10
    };

    enum GattPermissions {
      kGattPermRead = 0x01,
      kGattPermWrite = 0x10
    };

    const uint8_t kConnectable = 1;
    const uint8_t kScannable = 1;
    const uint8_t kLegacyMode = 1;
    const uint8_t kAnonymous = 0;
    const uint8_t kIncludeTxPower = 0;
    const uint8_t kTransport = 0;

    friend class GattServerCb;

    WifiBleOnboardingServer(const WifiBleOnboardingServer&) = delete;
    WifiBleOnboardingServer& operator=(const WifiBleOnboardingServer&) = delete;

    bool InitialiseService();
    void DisableBleServer();

    bool StartAdvertisement();
    void StopAdvertisement();

    void ServiceReady(bool ready);

    WifiBleOnboarding* parent_;

    GattLeAdvertiser *gattAdvertiser_ = nullptr; // Not owned

    GattServer gattServer_;
    GattServerCb gattServerCb_;
    GattService gattService_;

    GattCharacteristic *scan_request_characteristic_ = nullptr; // Owned by the Service
    GattCharacteristic *scan_record_characteristic_ = nullptr;  // Owned by the Service
    GattCharacteristic *connect_request_characteristic_ = nullptr; // Owned by the Service
    GattCharacteristic *connected_characteristic_ = nullptr;  // Owned by the Service
    GattDescriptor *scan_request_ccd_descriptor_ = nullptr;  // Owned by its Characteristic
    GattDescriptor *connected_cccd_descriptor_ = nullptr;  // Owned by its Characteristic

    AdvertisingSetCb * bleServerAdvCb_ = nullptr;  // Owned by GattLeAdvertiser

    AdvertisingSetParameters *advParameters_ = nullptr; // Owned
    AdvertiseData *advData_ = nullptr;  // Owned

    bool scan_request_notifications_enabled_ = false;
    bool connected_notifications_enabled_ = false;

    string clientRemoteAdr_ = "";
    WBOState state_ = WBOState::kIdle;

    bool initialised_ = false;

    MsgQueue<OnBoardingEvent*> eventQueue_;
};
}  // namespace wbo
#endif  // WIFIBLEONBOARDINGSERVER_H_

