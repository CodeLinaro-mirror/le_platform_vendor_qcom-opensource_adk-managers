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

#include "wifi-ble-onboarding-server.h"

#include <vector>
#include <string>
#include <cstdint>
#include <adk/log.h>

#include "advertisingset-cb.h"
#include "gatt-server-cb.h"
#include "wifi-ble-onboarding.h"
#include "GattService.hpp"
#include "GattLeAdvertiser.hpp"
#include "AdvertisingSetParameters.hpp"
#include "AdvertiseData.hpp"
#include "uuid.h"


#define LOGTAG "WIFI_BLE_ONBOARDING_SERVER "

using namespace gatt;

namespace wbo {
WifiBleOnboardingServer::WifiBleOnboardingServer(WifiBleOnboarding* parent)
                                                : parent_(parent),
                                                  gattServer_(kTransport),
                                                  gattService_(SERVICE_UUID, GattService::SERVICE_TYPE_PRIMARY),
                                                  gattServerCb_(this) {
  ADK_LOG_DEBUG(LOGTAG" %s", __FUNCTION__);
}

WifiBleOnboardingServer::~WifiBleOnboardingServer() {
  ADK_LOG_DEBUG(LOGTAG"%s", __FUNCTION__);
  // GattDescriptors are owned by their GattCharacteristics
  // GattCharacteristics are owned by their GattService
  if (advParameters_ != nullptr) {
    delete(advParameters_);
  }
  if (advData_ != nullptr) {
    delete(advData_);
  }
  while (eventQueue_.size() != 0){
      auto event = eventQueue_.remove();
      delete event;
  }
}

bool WifiBleOnboardingServer::InitialiseService() {
  ADK_LOG_DEBUG(LOGTAG"%s", __FUNCTION__);
  gattServer_.registerCallback(gattServerCb_);

  if (!initialised_) {
    scan_request_characteristic_ = new GattCharacteristic(SCAN_REQUEST_CHAR1_UUID,
                                         kGattPropWrite | kGattPropRead | kGattPropNotify, kGattPermWrite | kGattPermRead);
    scan_request_ccd_descriptor_ = new GattDescriptor(CCCD_UUID,
                                         kGattPropWrite | kGattPropRead , kGattPermWrite | kGattPermRead);
    scan_request_characteristic_->setValue("Ready to Scan");
    // create the cccd descriptor and add to characteristic;
    scan_request_characteristic_->addDescriptor(scan_request_ccd_descriptor_);
    gattService_.addCharacteristic(scan_request_characteristic_);

    scan_record_characteristic_ = new GattCharacteristic(SCAN_RECORD_CHAR2_UUID, kGattPropRead, kGattPermRead);
    gattService_.addCharacteristic(scan_record_characteristic_);

    connect_request_characteristic_ = new GattCharacteristic(CONNECT_REQUEST_CHAR3_UUID, kGattPropWrite , kGattPermWrite);
    connect_request_characteristic_->setValue("<ssid>,<pwd>");
    gattService_.addCharacteristic(connect_request_characteristic_);

    connected_characteristic_ = new GattCharacteristic(CONNECTED_CHAR4_UUID, kGattPropRead | kGattPropNotify, kGattPermRead);
    // create the cccd descriptor and add to characteristic;
    connected_cccd_descriptor_ = new GattDescriptor(CCCD_UUID, kGattPropWrite | kGattPropRead, kGattPermWrite | kGattPermRead);
    connected_characteristic_->addDescriptor(connected_cccd_descriptor_);
    gattService_.addCharacteristic(connected_characteristic_);

    bleServerAdvCb_ = new AdvertisingSetCb();
    gattAdvertiser_ = GattLeAdvertiser::getGattLeAdvertiser();
    if (gattAdvertiser_ == nullptr) {
        ADK_LOG_ERROR(" --> Failed to acquire Advertiser");
      return false;
    }
    initialised_ = true;
  }

  gattServer_.addService(gattService_);
  return true;
}

void WifiBleOnboardingServer::DisableBleServer() {
  ADK_LOG_DEBUG(LOGTAG"%s", __FUNCTION__);
  gattServer_.clearServices();
  gattServer_.close();
}

bool WifiBleOnboardingServer::StartAdvertisement() {
  ADK_LOG_DEBUG(LOGTAG"%s", __FUNCTION__);
  advParameters_ = AdvertisingSetParameters::Builder()
                  .setConnectable(kConnectable)
                  .setScannable(kScannable)
                  .setLegacyMode(kLegacyMode)
                  .setAnonymous(kAnonymous)
                  .setIncludeTxPower(kIncludeTxPower)
                  .setInterval(AdvertisingSetParameters::INTERVAL_MEDIUM)
                  .setTxPowerLevel(AdvertisingSetParameters::TX_POWER_MEDIUM)
                  .build();
  AdvertiseData::Builder builder = AdvertiseData::Builder()
                                  .setIncludeDeviceName(true)
                                  .setIncludeTxPowerLevel(false);

  std::vector<uint8_t> vec(adv_data().begin(), adv_data().end());
  builder.addServiceUuid(SERVICE_UUID);
  // builder.addServiceData(SERVICE_UUID, vec); // Outside length limits in legacy mode
  advData_ = builder.build();
  try {
    gattAdvertiser_->startAdvertisingSet(advParameters_,
                                         advData_,
                                         NULL, NULL, NULL,
                                         bleServerAdvCb_);
  } catch(const std::exception &ex) {
    ADK_LOG_ERROR(LOGTAG"%s start Advertising exception  %s", __FUNCTION__, ex.what());
    return false;
  }
  return true;
}

void WifiBleOnboardingServer::StopAdvertisement() {
  ADK_LOG_DEBUG(LOGTAG"%s", __FUNCTION__);
  gattAdvertiser_->stopAdvertising(bleServerAdvCb_);
}

void WifiBleOnboardingServer::QueueBleCb(OnBoardingEvent* event) {
   eventQueue_.add(event);
}

void WifiBleOnboardingServer::ServiceReady(bool ready) {
  ADK_LOG_DEBUG(LOGTAG"%s ready %d", __FUNCTION__, ready?1:0);
  if (ready) {
    state_ = WBOState::kRunning;
  }
}

void WifiBleOnboardingServer::Run() {
  ADK_LOG_DEBUG(LOGTAG"%s", __FUNCTION__);
  if (state_ == WBOState::kIdle) {
    state_ = WBOState::kStarting;
    InitialiseService();
    while (state_ != WBOState::kIdle) {
      OnBoardingEvent* event = eventQueue_.remove();
      if (event->eventId != OnBoardingEvent::ADK_EXIT_EVENT) {
        // Discard events if the state is not running
        if (state_ == WBOState::kRunning) {
          switch(event->eventId) {
            case OnBoardingEvent::ADK_STARTADV_EVENT:
              ADK_LOG_DEBUG(LOGTAG  "ADK_STARTADV_EVENT");
              StartAdvertisement();
              break;
            case OnBoardingEvent::ADK_STOPADV_EVENT:
              ADK_LOG_DEBUG(LOGTAG  "ADK_STOPADV_EVENT");
              StopAdvertisement();
              break;
            case OnBoardingEvent::ADK_WIFI_SCAN_COMPLETE_EVENT:
              ADK_LOG_DEBUG(LOGTAG  "ADK_WIFI_SCAN_COMPLETE_EVENT");
              scan_record_characteristic_->setValue((dynamic_cast<AdkWifiScanCompleteEvent*>(event))->ssidList);
              scan_request_characteristic_->setValue("Scan Ready");
              if (scan_request_notifications_enabled_) {
                ADK_LOG_DEBUG(LOGTAG "%s -> notifications enabled sending", __FUNCTION__);
                gattServer_.notifyCharacteristicChanged(clientRemoteAdr_, *scan_request_characteristic_, false);
              }
              break;
            case OnBoardingEvent::ADK_WIFI_CONNECTED_EVENT:
              ADK_LOG_DEBUG(LOGTAG  "ADK_WIFI_CONNECTED_EVENT");
              connected_characteristic_->setValue((dynamic_cast<AdkWifiConnectedEvent*>(event))->status);
              if (connected_notifications_enabled_) {
                ADK_LOG_DEBUG(LOGTAG "%s -> notifications enabled sending", __FUNCTION__);
                gattServer_.notifyCharacteristicChanged(clientRemoteAdr_, *connected_characteristic_, false);
              }
              break;
            default:
              ADK_LOG_DEBUG(LOGTAG "Unhandled Event(%d)", event->eventId);
          }
        }
        else {
          ADK_LOG_WARNING(LOGTAG " Server is still starting. Message discarded");
        }
      }
      else {
        DisableBleServer();
        state_ = WBOState::kIdle;
      }
      delete (event);
    }
  }
}
}  // namespace wbo
