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

#include "qcmap-control.h"
#include <iostream>
#include <functional>
#include <arpa/inet.h>
#include <data/QCMAP_Client.h>
#include "utils/utils.h"

#include <adk/wakelock.h>
#include "adk/log.h"

template <typename R, typename... P>
std::function<R(P...)> CStyleCallback<R(P...)>::member_func;

struct adk::QCMAPControl::Private {
  // QCMAP Client object
  QCMAP_Client *qcmap_client;
  adk::connectivity::wifi::WiFiControl *wifi_control_;
};

adk::QCMAPControl::QCMAPControl(adk::connectivity::wifi::WiFiControl *wifi_control)
    : data_(new Private()) {
  ADK_LOG_DEBUG("QCMAPControl::QCMAPControl created()");

  CStyleCallback<void(qmi_client_type, unsigned int, void *,
          unsigned int, void *)>::member_func =
      std::bind(&adk::QCMAPControl::QCMAPEventHandler, this,
              std::placeholders::_1, std::placeholders::_2,
              std::placeholders::_3, std::placeholders::_4,
              std::placeholders::_5);
  void(*call_back)(qmi_client_type, unsigned int, void *, unsigned int, void *)
      = static_cast<decltype(call_back)>(CStyleCallback<void(qmi_client_type,
                      unsigned int, void *, unsigned int, void *)>::cb);

  data_->qcmap_client = new QCMAP_Client(call_back);
  data_->wifi_control_ = wifi_control;
  registerWlanInd(true);
}

adk::QCMAPControl::~QCMAPControl() {
  ADK_LOG_DEBUG("QCMAPControl::QCMAPControl Ended()");
  registerWlanInd(false);
  delete data_->qcmap_client;
}

void adk::QCMAPControl::registerWlanInd(bool register_ind) {

  ADK_LOG_DEBUG("QCMAPControl::RegisterForWLANStatusIND()");

  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;
  bool result = data_->qcmap_client->RegisterForWLANStatusIND(&qmiErrNum,
          register_ind);

  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to register for WLAN Indications: %x",
            qmiErrNum);
  }
}

void adk::QCMAPControl::QCMAPEventHandler(qmi_client_type user_handle,
    unsigned int msg_id, void *ind_buf, unsigned int ind_buf_len,
    void *) {
  system_wake_lock_toggle(true, adk::connectivity::kWakelockQcmap, 0);

  qmi_client_error_type qmi_error;
  ADK_LOG_DEBUG("QCMAPEventHandler: user_handle %d msg_id 0x%x ind_buf_len %d",
        user_handle, msg_id, ind_buf_len);

  switch (msg_id) {
    // This case "QMI_QCMAP_MSGR_WLAN_STATUS_IND_V01" is not used at the moment
    case QMI_QCMAP_MSGR_WLAN_STATUS_IND_V01:
    {
      ADK_LOG_DEBUG("QMI_QCMAP_MSGR_WLAN_STATUS_IND_V01");
      qcmap_msgr_wlan_status_ind_msg_v01 ind_data;
      qmi_error = qmi_client_message_decode(user_handle, QMI_IDL_INDICATION,
                        msg_id, ind_buf, ind_buf_len, &ind_data,
                        sizeof(qcmap_msgr_wlan_status_ind_msg_v01));
      if (qmi_error != QMI_NO_ERR) {
        ADK_LOG_ERROR("QCMAPControl::qmi_client_message_decode error %x",
                      qmi_error);
        break;
      }

      if (ind_data.wlan_status == QCMAP_MSGR_WLAN_ENABLED_V01) {
        ADK_LOG_DEBUG("QCMAPControl::WLAN Enabled");
      }
      if (ind_data.wlan_status == QCMAP_MSGR_WLAN_DISABLED_V01) {
        ADK_LOG_DEBUG("QCMAPControl::WLAN Disabled");
      }

      for (int i = 0; i < static_cast<int>(ind_data.wlan_state_len); i++) {
        qcmap_msgr_wlan_iface_state_v01 wlan_state  = ind_data.wlan_state[i];
        struct in_addr ip_addr;
        ip_addr.s_addr = wlan_state.ip4_addr;
        ADK_LOG_DEBUG("QCMAPControl::Iface Name %s IP Address %s Iface Type %d State %d",
                wlan_state.wlan_iface_name, inet_ntoa(ip_addr),
                wlan_state.wlan_iface_type, wlan_state.wlan_iface_state);
      }
      ADK_LOG_DEBUG("QCMAPControl::wlan_mode %d bridge_mode_valid %d bridge_mode %d",
              ind_data.wlan_mode, ind_data.bridge_mode_valid, ind_data.bridge_mode);
      break;
    }
    case QMI_QCMAP_MSGR_STATION_MODE_STATUS_IND_V01:
    {
      ADK_LOG_DEBUG("QCMAPControl::QMI_QCMAP_MSGR_STATION_MODE_STATUS_IND_V01");
      qcmap_msgr_station_mode_status_ind_msg_v01 ind_data;
      qmi_error = qmi_client_message_decode(user_handle, QMI_IDL_INDICATION,
                        msg_id, ind_buf, ind_buf_len, &ind_data,
                        sizeof(qcmap_msgr_station_mode_status_ind_msg_v01));
      if (qmi_error != QMI_NO_ERR) {
        ADK_LOG_ERROR("QCMAPControl::qmi_client_message_decode error %x", qmi_error);
        break;
      }

      if (ind_data.station_mode_status == QCMAP_MSGR_STATION_MODE_CONNECTED_V01) {
        ADK_LOG_DEBUG("QCMAPControl::Station mode Connected");

        //  Forward the connected indication to Wi-Fi control
        ConnectivityMessage *event = new ConnectivityMessage(ConnectivityMessage::ConnectivityMessage::QCMAP_WIFI_STA_CONNECTED);
        data_->wifi_control_->InsertMessage(event);
      } else if (ind_data.station_mode_status == QCMAP_MSGR_STATION_MODE_DISCONNECTED_V01) {
        ADK_LOG_DEBUG("QCMAPControl::Station mode Disconnected");

        //  Forward the disconnected indication to Wi-Fi control
        ConnectivityMessage *event = new ConnectivityMessage(ConnectivityMessage::ConnectivityMessage::QCMAP_WIFI_STA_DISCONNECTED);
        data_->wifi_control_->InsertMessage(event);

      } else if (ind_data.station_mode_status == QCMAP_MSGR_STATION_MODE_ASSOCIATION_FAIL_V01) {
        ADK_LOG_DEBUG("QCMAPControl::Station mode Association Failed");
      } else if (ind_data.station_mode_status == QCMAP_MSGR_STATION_MODE_DHCP_IP_ASSIGNMENT_FAIL_V01) {
        ADK_LOG_DEBUG("QCMAPControl::Station mode IP Assignment via DHCP Failed");
      }
      break;
    }
    case QMI_QCMAP_MSGR_BACKHAUL_STATUS_IND_V01: {
      ADK_LOG_DEBUG("QCMAPControl::QMI_QCMAP_MSGR_BACKHAUL_STATUS_IND_V01");
      qcmap_msgr_backhaul_status_ind_msg_v01 ind_data;
      qmi_error = qmi_client_message_decode(
          user_handle, QMI_IDL_INDICATION, msg_id, ind_buf, ind_buf_len,
          &ind_data, sizeof(qcmap_msgr_backhaul_status_ind_msg_v01));
      if (qmi_error != QMI_NO_ERR) {
        ADK_LOG_ERROR("QCMAPControl::qmi_client_message_decode error %x",
                      qmi_error);
        break;
      }
      if (ind_data.backhaul_type_valid) {
        switch (ind_data.backhaul_type) {
          case QCMAP_MSGR_WWAN_BACKHAUL_V01:
            ADK_LOG_DEBUG("QCMAPControl:: Backhaul type = WWAN (Mobile)");
            break;
          case QCMAP_MSGR_USB_CRADLE_BACKHAUL_V01:
            ADK_LOG_DEBUG("QCMAPControl:: Backhaul type = USB Cradle");
            break;
          case QCMAP_MSGR_WLAN_BACKHAUL_V01:
            ADK_LOG_DEBUG("QCMAPControl:: Backhaul type = WLAN (WiFi)");
            break;
          case QCMAP_MSGR_ETHERNET_BACKHAUL_V01:
            ADK_LOG_DEBUG("QCMAPControl:: Backhaul type = Ethernet");
            break;
          case QCMAP_MSGR_BT_BACKHAUL_V01:
            ADK_LOG_DEBUG("QCMAPControl:: Backhaul type = BT (Tethering)");
            break;
          default:
            ADK_LOG_DEBUG("QCMAPControl:: Backhaul type = <unknown>");
            break;
        }
      }
      if (ind_data.backhaul_v4_status_valid) {
        if (ind_data.backhaul_v4_status) {
          ADK_LOG_DEBUG("QCMAPControl:: IPV4 Connected");
        } else {
          ADK_LOG_DEBUG("QCMAPControl:: IPV4 Disconnected");
        }
      }
      if (ind_data.backhaul_v6_status_valid) {
        if (ind_data.backhaul_v6_status) {
          ADK_LOG_DEBUG("QCMAPControl:: IPV6 Connected");
        } else {
          ADK_LOG_DEBUG("QCMAPControl:: IPV6 Disconnected");
        }
      }
      // Check if the event is of interest
      if (ind_data.backhaul_type_valid &&
          ind_data.backhaul_type == QCMAP_MSGR_ETHERNET_BACKHAUL_V01 &&
          (ind_data.backhaul_v4_status_valid ||
           ind_data.backhaul_v6_status_valid)) {
        bool ethernet_connected = false;
        if (ind_data.backhaul_v4_status_valid && ind_data.backhaul_v4_status) {
          ethernet_connected = true;
        }
        if (ind_data.backhaul_v6_status_valid && ind_data.backhaul_v6_status) {
          ethernet_connected = true;
        }
        if (ethernet_connected) {
          ADK_LOG_DEBUG("QCMAPControl::Ethernet Connected");
          ConnectivityMessage *event = new ConnectivityMessage(ConnectivityMessage::ConnectivityMessage::QCMAP_ETHERNET_CONNECTED);
          data_->wifi_control_->InsertMessage(event);

        } else {
          ADK_LOG_DEBUG("QCMAPControl::Ethernet Disconnected");
          ConnectivityMessage *event = new ConnectivityMessage(ConnectivityMessage::ConnectivityMessage::QCMAP_ETHERNET_DISCONNECTED);
          data_->wifi_control_->InsertMessage(event);
        }
      }
      break;
    }
  }
  system_wake_lock_toggle(false, adk::connectivity::kWakelockQcmap, 0);
}

bool adk::QCMAPControl::QCMAPControlStatus() {
  if (data_->qcmap_client->qmi_qcmap_msgr_handle == 0) {
    ADK_LOG_ERROR("QCMAPControl::Failed to setup client");
    return false;
  }
  return true;
}

bool adk::QCMAPControl::enableMobileap() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::EnableMobileAP()");

  bool result = data_->qcmap_client->EnableMobileAP(&qmiErrNum);
  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to enable MobileAP: %x", qmiErrNum);
  }
  return result;
}

bool adk::QCMAPControl::setNATTypeToPortRestricted() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::setNATTypeToPortRestricted()");

  bool result =
    data_->qcmap_client->SetNatType(QCMAP_MSGR_NAT_PORT_RESTRICTED_CONE_NAT_V01,
                                    &qmiErrNum);
  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed setNatTYpe: %x", qmiErrNum);
  }
  return result;
}

bool adk::QCMAPControl::enableWlan(bool enable) {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::enableWlan(%d)", enable);

  bool result = (
      enable ?
          data_->qcmap_client->EnableWLAN(&qmiErrNum) :
          data_->qcmap_client->DisableWLAN(&qmiErrNum));
  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to enable/disable Wlan: %x",qmiErrNum);
  }
  return result;
}

bool adk::QCMAPControl::activateWlan() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::ActivateWLAN()");

  bool result = data_->qcmap_client->ActivateWLAN(&qmiErrNum);
  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to activate WLAN: %x", qmiErrNum);
  }
  return result;
}

bool adk::QCMAPControl::activateSupplicantConfig() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::ActivateSupplicantConfig()");

  bool result = data_->qcmap_client->ActivateSupplicantConfig(&qmiErrNum);
  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed activate WPA supplicant: %x",
                  qmiErrNum);
  }
  return result;
}

bool adk::QCMAPControl::getStationModeStatus() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;
  qcmap_msgr_station_mode_status_enum_v01 status;

  ADK_LOG_DEBUG("QCMAPControl::getStationModeStatus()");

  bool result =
      data_->qcmap_client->GetStationModeStatus(&status, &qmiErrNum);
  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to get GetStationModeStatus: %x",
                   qmiErrNum);
    return false;
  }
  if (status != QCMAP_MSGR_STATION_MODE_CONNECTED_V01) {
    ADK_LOG_ERROR("QCMAPControl::GetStationModeStatus: status: %x", qmiErrNum);
    return false;
  }
  return true;
}

bool adk::QCMAPControl::setWlanModeSta() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::SetWLANConfig() mode=QCMAP_MSGR_WLAN_MODE_STA_ONLY_V01");

  qcmap_msgr_wlan_mode_enum_v01 wlanMode = QCMAP_MSGR_WLAN_MODE_STA_ONLY_V01;
  qcmap_msgr_access_profile_v01 guestApAccessProfile =
      QCMAP_MSGR_ACCESS_PROFILE_MIN_ENUM_VAL_V01;
  qcmap_msgr_station_mode_config_v01 stationConfig = {
      QCMAP_MSGR_STA_CONNECTION_DYNAMIC_V01, { 0, 0, 0, 0 }, 0 };

  bool result = data_->qcmap_client->SetWLANConfig(wlanMode,
      guestApAccessProfile, stationConfig, &qmiErrNum);
  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to set WLAN mode:  %x", qmiErrNum);
  }
  return result;
}

bool adk::QCMAPControl::setWlanModeAp() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::SetWLANConfig() mode=QCMAP_MSGR_WLAN_MODE_AP_V01");

  qcmap_msgr_wlan_mode_enum_v01 wlanMode = QCMAP_MSGR_WLAN_MODE_AP_V01;
  qcmap_msgr_access_profile_v01 guestApAccessProfile =
      QCMAP_MSGR_ACCESS_PROFILE_MIN_ENUM_VAL_V01;
  qcmap_msgr_station_mode_config_v01 stationConfig = {
      QCMAP_MSGR_STA_CONNECTION_DYNAMIC_V01, { 0, 0, 0, 0 }, 0 };

  bool result = data_->qcmap_client->SetWLANConfig(wlanMode,
      guestApAccessProfile, stationConfig, &qmiErrNum);
  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to set WLAN mode: %x", qmiErrNum);
  }
  return result;
}

bool adk::QCMAPControl::setWlanModeApSTA() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::SetWLANConfig() mode=QCMAP_MSGR_WLAN_MODE_AP_STA_V01");

  qcmap_msgr_wlan_mode_enum_v01 wlanMode = QCMAP_MSGR_WLAN_MODE_AP_STA_V01;
  qcmap_msgr_access_profile_v01 guestApAccessProfile =
      QCMAP_MSGR_ACCESS_PROFILE_MIN_ENUM_VAL_V01;
  qcmap_msgr_station_mode_config_v01 stationConfig = {
      QCMAP_MSGR_STA_CONNECTION_DYNAMIC_V01, { 0, 0, 0, 0 }, 0 };

  bool result = data_->qcmap_client->SetWLANConfig(wlanMode,
      guestApAccessProfile, stationConfig, &qmiErrNum);
  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to set WLAN mode: %x", qmiErrNum);
  }
  return result;
}

bool adk::QCMAPControl::setWlanModeApSTABridge() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::SetWLANConfig() mode=QCMAP_MSGR_WLAN_MODE_AP_STA_BRIDGE_V01");

  qcmap_msgr_wlan_mode_enum_v01 wlanMode =
      QCMAP_MSGR_WLAN_MODE_AP_STA_BRIDGE_V01;
  qcmap_msgr_access_profile_v01 guestApAccessProfile =
      QCMAP_MSGR_ACCESS_PROFILE_MIN_ENUM_VAL_V01;
  qcmap_msgr_station_mode_config_v01 stationConfig = {
      QCMAP_MSGR_STA_CONNECTION_DYNAMIC_V01, { 0, 0, 0, 0 }, 0 };

  bool result = data_->qcmap_client->SetWLANConfig(wlanMode,
      guestApAccessProfile, stationConfig, &qmiErrNum);
  if (!result) {
    ADK_LOG_ERROR("Failed to set WLAN mode: %x", qmiErrNum);
  }
  return result;
}

bool adk::QCMAPControl::enableWlanBoot(bool enable) {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::SetQCMAPBootupCfg(%d)", enable);

  qcmap_msgr_bootup_flag_v01 mobileapEnable =
      QCMAP_MSGR_BOOTUP_FLAG_MIN_ENUM_VAL_V01;
  qcmap_msgr_bootup_flag_v01 wlanEnable = (
      enable ? QCMAP_MSGR_ENABLE_ON_BOOT_V01 : QCMAP_MSGR_DISABLE_ON_BOOT_V01);

  bool result = data_->qcmap_client->SetQCMAPBootupCfg(mobileapEnable,
      wlanEnable, &qmiErrNum);
  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to enable/disable WLAN boot: %x",
                  qmiErrNum);
  }
  return result;
}

bool adk::QCMAPControl::reloadApConfig() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::ActivateHostapdConfig() action=QCMAP_MSGR_HOSTAPD_RESTART_V01");

  qcmap_msgr_activate_hostapd_ap_enum_v01 apType = QCMAP_MSGR_PRIMARY_AP_V01;
  qcmap_msgr_activate_hostapd_action_enum_v01 actionType =
      QCMAP_MSGR_HOSTAPD_RESTART_V01;

  bool result = data_->qcmap_client->ActivateHostapdConfig(apType, actionType,
      &qmiErrNum);
  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to reload AP config: %x", qmiErrNum);
  }
  return result;
}

bool adk::QCMAPControl::reloadStaConfig() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::reloadStaConfig()");

  bool result = data_->qcmap_client->ActivateSupplicantConfig(&qmiErrNum);
  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to reload STA config: %x", qmiErrNum);
  }
  return result;
}

bool adk::QCMAPControl::setLANConfig(qcmap_msgr_lan_config_v01 lan_config) {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::SetLANConfig()");

  bool result = data_->qcmap_client->SetLANConfig(lan_config, &qmiErrNum);
  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to set LAN config: %x", qmiErrNum);
  }
  return result;
}

bool adk::QCMAPControl::getLANConfig(qcmap_msgr_lan_config_v01 &lan_config) {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::GetLANConfig()");

  bool result = data_->qcmap_client->GetLANConfig(&lan_config, &qmiErrNum);
  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to get LAN config: %x", qmiErrNum);
  }
  return result;
}

bool adk::QCMAPControl::activateLAN() {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::ActivateLAN()");

  bool result = data_->qcmap_client->ActivateLAN(&qmiErrNum);
  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to activate LAN config: %x", qmiErrNum);
  }
  return result;
}

bool adk::QCMAPControl::activateHostapdConfig(bool enable) {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::ActivateHostapdConfig(%d)", enable);

  qcmap_msgr_activate_hostapd_ap_enum_v01 ap_type = QCMAP_MSGR_PRIMARY_AP_V01;
  qcmap_msgr_activate_hostapd_action_enum_v01 action_type = enable ? QCMAP_MSGR_HOSTAPD_START_V01 : QCMAP_MSGR_HOSTAPD_STOP_V01;

  bool result = data_->qcmap_client->ActivateHostapdConfig(ap_type, action_type, &qmiErrNum);

  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to activate Hostapd config: %x", qmiErrNum);
  }
  return result;
}

bool adk::QCMAPControl::setSupplicantConfig(bool enable) {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::SetSupplicantConfig(%d)", enable);

  bool result = data_->qcmap_client->SetSupplicantConfig(enable, &qmiErrNum);

  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to set supplicant config: %x", qmiErrNum);
  }
  return result;
}

bool adk::QCMAPControl::setWebserverWWANAccess(bool enable) {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;
  ADK_LOG_DEBUG("QCMAPControl::setWebserverWWANAccess()");

  bool result = data_->qcmap_client->SetWebserverWWANAccess(enable,
                                               &qmiErrNum);
  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to set WebserverWWANAccess: %x", qmiErrNum);
  }
  return result;
}

bool adk::QCMAPControl::getWLANRadioPref(uint8 &current_radio) {
#ifdef DUAL_RADIO_SUPPORT
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::GetWLANRadioPref()");

  bool result = data_->qcmap_client->GetWLANRadioPref(&current_radio, &qmiErrNum);
  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to getWLANRadioPref : %x", qmiErrNum);
  }
  return result;
#else
  return true;
#endif
}

bool adk::QCMAPControl::setWLANRadioPref(const uint8 set_radio) {
#ifdef DUAL_RADIO_SUPPORT
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::SetWLANRadioPref(%d)", set_radio);

  bool result = data_->qcmap_client->SetWLANRadioPref(set_radio, &qmiErrNum);
  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to getWLANRadioPref : %x", qmiErrNum);
  }
  return result;
#else
  return true;
#endif
}

bool adk::QCMAPControl::getRadioCount(int &radio_count) {
#ifdef DUAL_RADIO_SUPPORT
  ADK_LOG_DEBUG("QCMAPControl::getRadioCount()");

  qmi_error_type_v01 qmi_err_num = QMI_ERR_NONE_V01;
  qcmap_msgr_wlan_radio_info_t radio_list;
  memset(&radio_list, 0, sizeof(qcmap_msgr_wlan_radio_info_t));

  bool result = data_->qcmap_client->GetWLANRadioList(&radio_list, &qmi_err_num);

  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Get WLAN Radio List failed %x", qmi_err_num);
    return false;
  }

  // Log the radio info
  for(int index = 0; index < static_cast<int>(radio_list.wlan_radio_list_len); index++){
    ADK_LOG_DEBUG("QCMAP::WLAN Radio list index %d", radio_list.wlan_radio_arr[index].radio_index);
    if(radio_list.wlan_radio_arr[index].radio_name_len > 0) {
      ADK_LOG_DEBUG("QCMAP::WLAN Radio names: %s", radio_list.wlan_radio_arr[index].radio_name);
    }
  }

  // Set the radio count
  radio_count = radio_list.wlan_radio_list_len;

  return true;
#else
  return true;
#endif
}

bool adk::QCMAPControl::setAlwaysOnWLAN(bool always_on) {
  qmi_error_type_v01 qmiErrNum = QMI_ERR_NONE_V01;

  ADK_LOG_DEBUG("QCMAPControl::setAlwaysOnWLAN always_on:%d", always_on);

  bool result = data_->qcmap_client->SetAlwaysOnWLAN(always_on, &qmiErrNum);
  if (!result) {
    ADK_LOG_ERROR("QCMAPControl::Failed to SetAlwaysOnWLAN : %x", qmiErrNum);
  }
  return result;
}

