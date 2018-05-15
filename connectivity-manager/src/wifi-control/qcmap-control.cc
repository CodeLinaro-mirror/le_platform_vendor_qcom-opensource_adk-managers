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

#include "qcmap-control.h"
#include <iostream>
#include <boost/tokenizer.hpp>
#include <data/QCMAP_Client.h>

using std::cout;
using std::cin;
using std::endl;

struct adk::QCMAPControl::Private {
  // QCMAP Client object
  QCMAP_Client *qcmap_client;
};

void qcmapStatusCb(qmi_client_type /*user_handle*/, unsigned int /*msg_id*/,
    void* /*ind_buf*/, unsigned int /*ind_buf_len*/, void* /*ind_cb_data*/) {
}

adk::QCMAPControl::QCMAPControl() : data_(new Private()) {
  cout << "QCMAPControl::QCMAPControl created()" << endl;
  data_->qcmap_client = new QCMAP_Client(qcmapStatusCb);
}

adk::QCMAPControl::~QCMAPControl() {
  cout << "QCMAPControl::QCMAPControl Ended()" << endl;
  delete data_->qcmap_client;
}

bool adk::QCMAPControl::QCMAPControlStatus() {
  if (data_->qcmap_client->qmi_qcmap_msgr_handle == 0) {
    std::cerr << "QCMAPControl::Failed to setup client" << std::endl;
    return false;
  }
  return true;
}

bool adk::QCMAPControl::enableMobileap() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  bool result = data_->qcmap_client->EnableMobileAP(&qmiErrNum);
  if (!result) {
    std::cerr << "QCMAPControl::Failed to enable MobileAP: "
        << std::hex << qmiErrNum << std::dec << std::endl;
  }
  return result;
}

bool adk::QCMAPControl::enableWlan(bool enable) {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  bool result = (
      enable ?
          data_->qcmap_client->EnableWLAN(&qmiErrNum) :
          data_->qcmap_client->DisableWLAN(&qmiErrNum));
  if (!result) {
    std::cerr << "QCMAPControl::Failed to enable/disable Wlan: "
        << std::hex << qmiErrNum << std::dec << std::endl;
  }
  return result;
}

bool adk::QCMAPControl::activateWlan() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  bool result = data_->qcmap_client->ActivateWLAN(&qmiErrNum);
  if (!result) {
    std::cerr << "QCMAPControl::Failed to activate WLAN: "
        << std::hex << qmiErrNum << std::dec << std::endl;
  }
  return result;
}

bool adk::QCMAPControl::activateSupplicantConfig() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  bool result = data_->qcmap_client->ActivateSupplicantConfig(&qmiErrNum);
  if (!result) {
    std::cerr << "QCMAPControl::Failed activate WPA supplicant: "
        << std::hex << qmiErrNum << std::dec << std::endl;
  }
  return result;
}

bool adk::QCMAPControl::getStationModeStatus() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;
  qcmap_msgr_station_mode_status_enum_v01 status;

  bool result =
      data_->qcmap_client->GetStationModeStatus(&status, &qmiErrNum);
  if (!result) {
    std::cerr << "QCMAPControl::Failed to get GetStationModeStatus: "
        << std::hex << qmiErrNum << std::dec << std::endl;
    return false;
  }
  if (status != QCMAP_MSGR_STATION_MODE_CONNECTED_V01) {
    std::cerr << "QCMAPControl::GetStationModeStatus: status: "
        << std::hex << status << std::dec << std::endl;
    return false;
  }
  return true;
}

bool adk::QCMAPControl::setWlanModeSta() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  qcmap_msgr_wlan_mode_enum_v01 wlanMode = QCMAP_MSGR_WLAN_MODE_STA_ONLY_V01;
  qcmap_msgr_access_profile_v01 guestApAccessProfile =
      QCMAP_MSGR_ACCESS_PROFILE_MIN_ENUM_VAL_V01;
  qcmap_msgr_station_mode_config_v01 stationConfig = {
      QCMAP_MSGR_STA_CONNECTION_DYNAMIC_V01, { 0, 0, 0, 0 }, 0 };

  bool result = data_->qcmap_client->SetWLANConfig(wlanMode,
      guestApAccessProfile, stationConfig, &qmiErrNum);
  if (!result) {
    std::cerr << "Failed to set WLAN mode: " << std::hex << qmiErrNum
        << std::dec << std::endl;
  }
  return result;
}

bool adk::QCMAPControl::setWlanModeAp() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  qcmap_msgr_wlan_mode_enum_v01 wlanMode = QCMAP_MSGR_WLAN_MODE_AP_V01;
  qcmap_msgr_access_profile_v01 guestApAccessProfile =
      QCMAP_MSGR_ACCESS_PROFILE_MIN_ENUM_VAL_V01;
  qcmap_msgr_station_mode_config_v01 stationConfig = {
      QCMAP_MSGR_STA_CONNECTION_DYNAMIC_V01, { 0, 0, 0, 0 }, 0 };

  bool result = data_->qcmap_client->SetWLANConfig(wlanMode,
      guestApAccessProfile, stationConfig, &qmiErrNum);
  if (!result) {
    std::cerr << "QCMAPControl::Failed to set WLAN mode: "
        << std::hex << qmiErrNum << std::dec << std::endl;
  }
  return result;
}

bool adk::QCMAPControl::setWlanModeApSTA() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  qcmap_msgr_wlan_mode_enum_v01 wlanMode = QCMAP_MSGR_WLAN_MODE_AP_STA_V01;
  qcmap_msgr_access_profile_v01 guestApAccessProfile =
      QCMAP_MSGR_ACCESS_PROFILE_MIN_ENUM_VAL_V01;
  qcmap_msgr_station_mode_config_v01 stationConfig = {
      QCMAP_MSGR_STA_CONNECTION_DYNAMIC_V01, { 0, 0, 0, 0 }, 0 };

  bool result = data_->qcmap_client->SetWLANConfig(wlanMode,
      guestApAccessProfile, stationConfig, &qmiErrNum);
  if (!result) {
    std::cerr << "QCMAPControl::Failed to set WLAN mode: "
        << std::hex << qmiErrNum << std::dec << std::endl;
  }
  return result;
}

bool adk::QCMAPControl::setWlanModeApSTABridge() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  qcmap_msgr_wlan_mode_enum_v01 wlanMode =
      QCMAP_MSGR_WLAN_MODE_AP_STA_BRIDGE_V01;
  qcmap_msgr_access_profile_v01 guestApAccessProfile =
      QCMAP_MSGR_ACCESS_PROFILE_MIN_ENUM_VAL_V01;
  qcmap_msgr_station_mode_config_v01 stationConfig = {
      QCMAP_MSGR_STA_CONNECTION_DYNAMIC_V01, { 0, 0, 0, 0 }, 0 };

  bool result = data_->qcmap_client->SetWLANConfig(wlanMode,
      guestApAccessProfile, stationConfig, &qmiErrNum);
  if (!result) {
    std::cerr << "Failed to set WLAN mode: " << std::hex << qmiErrNum
        << std::dec << std::endl;
  }
  return result;
}

bool adk::QCMAPControl::enableWlanBoot(bool enable) {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  qcmap_msgr_bootup_flag_v01 mobileapEnable =
      QCMAP_MSGR_BOOTUP_FLAG_MIN_ENUM_VAL_V01;
  qcmap_msgr_bootup_flag_v01 wlanEnable = (
      enable ? QCMAP_MSGR_ENABLE_ON_BOOT_V01 : QCMAP_MSGR_DISABLE_ON_BOOT_V01);

  bool result = data_->qcmap_client->SetQCMAPBootupCfg(mobileapEnable,
      wlanEnable, &qmiErrNum);
  if (!result) {
    std::cerr << "QCMAPControl::Failed to enable/disable WLAN boot: "
        << std::hex << qmiErrNum << std::dec << std::endl;
  }
  return result;
}

bool adk::QCMAPControl::reloadApConfig() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  qcmap_msgr_activate_hostapd_ap_enum_v01 apType = QCMAP_MSGR_PRIMARY_AP_V01;
  qcmap_msgr_activate_hostapd_action_enum_v01 actionType =
      QCMAP_MSGR_HOSTAPD_RESTART_V01;

  bool result = data_->qcmap_client->ActivateHostapdConfig(apType, actionType,
      &qmiErrNum);
  if (!result) {
    std::cerr << "QCMAPControl::Failed to reload AP config: "
        << std::hex << qmiErrNum << std::dec << std::endl;
  }
  return result;
}

bool adk::QCMAPControl::reloadStaConfig() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  bool result = data_->qcmap_client->ActivateSupplicantConfig(&qmiErrNum);
  if (!result) {
    std::cerr << "QCMAPControl::Failed to reload STA config: "
        << std::hex << qmiErrNum << std::dec << std::endl;
  }
  return result;
}
