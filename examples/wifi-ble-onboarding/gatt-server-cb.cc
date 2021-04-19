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

#include "gatt-server-cb.h"

#include <sstream>
#include <iomanip>
#include <adk/log.h>

#include "wifi-ble-onboarding-server.h"
#include "wifi-ble-onboarding.h"
#include "wbo-messages.h"
#include "uuid.h"

#define LOGTAG "GATTSERVER_CB "

using bt::Uuid;

namespace wbo {
void GattServerCb::onConnectionStateChange(string deviceAddress,
                                           int status,
                                           int newState) {
  ADK_LOG_DEBUG(LOGTAG "%s status: %d newState: %d", __FUNCTION__, status, newState);

  if (newState == WifiBleOnboardingServer::GattConnectionState::kConnected) {
    bleServer_->clientRemoteAdr_.assign(deviceAddress);
  }
  else{
    bleServer_->clientRemoteAdr_.clear();
  }
}

void GattServerCb::onServiceAdded(int status,
                                  GattService *service) {
  ADK_LOG_DEBUG(LOGTAG"%s status: %d", __FUNCTION__, status);
  bleServer_->ServiceReady(status ? "false" : "true");
}

void GattServerCb::onCharacteristicReadRequest(string deviceAddress, int requestId, int offset, GattCharacteristic *characteristic) {
  ADK_LOG_DEBUG(LOGTAG "%s requestId %d, offset= %d ", __FUNCTION__, requestId, offset);
  uint8_t *value = NULL;
  Uuid char_uuid = characteristic->getUuid();
  value = characteristic->getValue();
  if (offset > characteristic->getValueLength()) {
    ADK_LOG_DEBUG(LOGTAG "%s -> offset is invalid ", __FUNCTION__);
    return;
  }
  std::stringstream value_string;
  for (int i = 0; i < characteristic->getValueLength() ; i++){
    value_string << std::hex << "0x" <<std::setfill('0')<<std::setw(2)<< static_cast<int>(value[i]) << " ";
  }
  ADK_LOG_DEBUG(LOGTAG"%s Characteristic UUID: %s  value = %s", __FUNCTION__, char_uuid.ToString().c_str(), value_string.str().c_str());
  size_t len = strlen((char*)(value+offset));
  bool status = bleServer_->gattServer_.sendResponse(deviceAddress, requestId, GATT_SUCCESS, offset, value+offset, len);
  if(status) {
    ADK_LOG_DEBUG(LOGTAG" ==> Response sent ");
  }
}

void GattServerCb::onCharacteristicWriteRequest(string deviceAddress,
                                                int requestId,
                                                GattCharacteristic *characteristic,
                                                bool preparedWrite,
                                                bool responseNeeded,
                                                int offset,
                                                uint8_t* value, int length) {
  ADK_LOG_DEBUG(LOGTAG "%s requestId %d value = %s responseNeeded = %d preparedWrite = %d",
                        __FUNCTION__, requestId, value, responseNeeded?1:0, preparedWrite?1:0);
  size_t len = strlen((char *)value);
  if (characteristic == bleServer_->scan_request_characteristic_)
  {
    // Only one expected value: "Start", anything else is ignored!
    string start((char *)value);
    if (start == "Start") {
      characteristic->setValue(value, length);
      ADK_LOG_DEBUG(LOGTAG" --> Send WBO_START_WIFI_SCAN_REQUEST_EVENT");
      bleServer_->parent_->WifiStartScan();
    } else {
      characteristic->setValue("Start?");
    }
    if (responseNeeded) {
      bleServer_->gattServer_.sendResponse(deviceAddress, requestId, GATT_SUCCESS, offset, value, len);
    }
    if((characteristic->getProperties() & GattCharacteristic::PROPERTY_NOTIFY) != 0) {
      bleServer_->gattServer_.notifyCharacteristicChanged(deviceAddress, *characteristic, false);
    }
  }
  else if (characteristic == bleServer_->connect_request_characteristic_)
  {
    string temp((char *)value);
    if (preparedWrite) {
      // If the prepare write flag is set then append the current connection
      // parameter data and store which characteristic prepared the write.
      // This will be handled in the ExecuteWrite callback.
      executeWriteCharacteristic_ = characteristic;
      receivedConnectionParams_ += temp;
    } else {
      characteristic->setValue(value, length);
      ADK_LOG_DEBUG(LOGTAG" --> Send WBO_WIFI_CONNECT_REQUEST_EVENT");
      WifiConnectRequest((char *)value);
    }
    if (responseNeeded) {
      bleServer_->gattServer_.sendResponse(deviceAddress, requestId, GATT_SUCCESS, offset, value, len);
    }
  }
}

void GattServerCb::onExecuteWrite(string deviceAddress, int requestId, bool execute) {
  ADK_LOG_DEBUG(LOGTAG "%s requestId %d execute = %d", __FUNCTION__, requestId, execute?1:0);
  if (execute){
    uint8_t * mValue = new uint8_t[receivedConnectionParams_.length() + 1];
    std::memcpy (mValue, receivedConnectionParams_.data(), receivedConnectionParams_.length());
    mValue[receivedConnectionParams_.length()] = '\0';
    // if the last prepared write gatt write request was for the connect request
    // Characterestic then start the wifi connect.
    if (executeWriteCharacteristic_ == bleServer_->connect_request_characteristic_) {
      bleServer_->gattServer_.sendResponse(
          deviceAddress, requestId, GATT_SUCCESS, 0, mValue,
          receivedConnectionParams_.length() + 1);
      bleServer_->connect_request_characteristic_->setValue(mValue, receivedConnectionParams_.length() + 1);

      if((executeWriteCharacteristic_->getProperties() & GattCharacteristic::PROPERTY_NOTIFY) != 0) {
        bleServer_->gattServer_.notifyCharacteristicChanged(deviceAddress, *executeWriteCharacteristic_, false);
      }

      WifiConnectRequest(receivedConnectionParams_);
    }
    else {
      // Send the error response for unsupported long write requests
      bleServer_->gattServer_.sendResponse(
          deviceAddress, requestId, GATT_INVALID_ATTRIBUTE_LENGTH, 0, mValue,
          receivedConnectionParams_.length() + 1);
    }
    // mValue is copied into memory so we can delete it.
    delete[] mValue;
  }
  // Reset the prepared variables
  executeWriteCharacteristic_ = nullptr;
  receivedConnectionParams_ = "";
}

void GattServerCb::WifiConnectRequest(const string& params) const {
  stringstream ss(params);
  string ssid;
  getline(ss, ssid, ',');
  string password;
  getline(ss, password);
  bleServer_->parent_->WifiConnectRequest(ssid, password);
}

void GattServerCb::onDescriptorReadRequest(string deviceAddress,
                                          int requestId,
                                          int offset,
                                          GattDescriptor *descriptor)
{
  ADK_LOG_DEBUG(LOGTAG "%s requestId %d ", __FUNCTION__, requestId);
  uint8_t *value = NULL;
  Uuid desc_uuid = descriptor->getUuid();
  value = descriptor->getValue();
  if (offset > descriptor->getValueLength()){
    ADK_LOG_DEBUG(LOGTAG "%s -> offset is invalid ", __FUNCTION__);
    return;
  }
  std::stringstream value_string;
  for (int i = 0; i < descriptor->getValueLength() ; i++){
    value_string << std::hex << "0x" <<std::setfill('0')<<std::setw(2)<< static_cast<int>(value[i]) << " ";
  }
  ADK_LOG_DEBUG(LOGTAG"%s Descriptor UUID: %s value = %s", __FUNCTION__, desc_uuid.ToString().c_str(),
                                                            value_string.str().c_str());
  size_t len = strlen((char *)(value+offset));
  bool status = bleServer_->gattServer_.sendResponse(deviceAddress, requestId, GATT_SUCCESS, offset, value+offset, len);
  if(status) {
    ADK_LOG_DEBUG(LOGTAG" ==> Response sent ");
  }
}

void GattServerCb::onDescriptorWriteRequest(string deviceAddress,
                                            int requestId,
                                            GattDescriptor *descriptor,
                                            bool preparedWrite,
                                            bool responseNeeded,
                                            int offset,
                                            uint8_t* value,
                                            int length) {
  ADK_LOG_DEBUG(LOGTAG "%s requestId %d value = %s", __FUNCTION__, requestId, value);
  string temp((char *)value);
  Uuid d_uid = descriptor->getUuid();
  ADK_LOG_DEBUG(LOGTAG"%s  descriptor_uuid: %s value = %s", __FUNCTION__, d_uid.ToString().c_str(),
                                                            temp.c_str());

  descriptor->setValue(value, length);
  if (descriptor == bleServer_->scan_request_ccd_descriptor_) {
    ADK_LOG_DEBUG(LOGTAG" %s -> Scan Request CCCD value = %s", __FUNCTION__, value);
    // if fist byte has been set to true enable notifications
    if (value[0] != 0){
      bleServer_->scan_request_notifications_enabled_ = true;
    }
    else
    {
      bleServer_->scan_request_notifications_enabled_ = false;
    }
  }
  if (descriptor == bleServer_->connected_cccd_descriptor_) {
    ADK_LOG_DEBUG(LOGTAG" %s -> Connected CCCD value  = %s", __FUNCTION__, value);
    // if fist byte has been set to true enable notifications
    if (value[0] != 0){
      bleServer_->connected_notifications_enabled_ = true;
    }
    else
    {
      bleServer_->connected_notifications_enabled_ = false;
    }
  }

  if (responseNeeded) {
    size_t len = strlen((char *)value);
    bool status = bleServer_->gattServer_.sendResponse(deviceAddress, requestId, GATT_SUCCESS, offset, value, len);
    if (status) {
      ADK_LOG_DEBUG(LOGTAG"%s response sent ", __FUNCTION__);
    }
  }
}

void GattServerCb::onMtuChanged(string deviceAddress, int mtu)
{
  ADK_LOG_INFO(LOGTAG "%s address: %s, mtu: %d ", __FUNCTION__, deviceAddress.c_str(), mtu);
}

void GattServerCb::onConnectionUpdated(string deviceAddress, int interval, int latency, int timeout, int status)
{
  ADK_LOG_INFO(LOGTAG "%s address: %s, interval: %d, latency: %d, timeout: %d, status: %d",
                __FUNCTION__, deviceAddress.c_str(), interval, latency, timeout, status);

}
}  // namespace wbo
