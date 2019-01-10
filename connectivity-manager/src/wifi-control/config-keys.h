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

#ifndef CONNECTIVITY_MANAGER_SRC_WIFI_CONTROL_CONFIG_KEYS_H_
#define CONNECTIVITY_MANAGER_SRC_WIFI_CONTROL_CONFIG_KEYS_H_
/** @file
  * @brief Config definition file
  * @details This file contains the configuration keys for the connectivity manager application*/

/** @brief adk namespace*/
namespace adk {

/** @brief Namespace for the Connectivity Manager*/
namespace Connectivity {

/** @addtogroup adk_config_def
  * @{ */

/** @brief Configuration keys for the Connectivity Manager*/
namespace keys {

/** @brief Configuration keys for wifi*/
namespace wifi {

/** @brief Device serial number*/
const char* kDeviceSerialNum = "device.serial_number";

/** @brief Enable Wi-Fi*/
const char* kWiFiEnable = "connectivity.wifi.enable";

/** @brief Prefix for Onboard AP SSID*/
const char* kWiFiOnboardAPSSIDPrefix = "connectivity.wifi.onboard_ap_ssid_prefix";
/** @brief Onboard AP Channel*/
const char* kWiFiOnboardAPChannel = "connectivity.wifi.onboard_ap_channel";
/** @brief Onboard AP HW mode*/
const char* kWiFiOnboardAPHWMode = "connectivity.wifi.onboard_ap_hw_mode";
/** @brief Onboard AP HW mode*/
const char* kWiFiOnboardAPCountryCode = "connectivity.wifi.onboard_ap_country_code";
/** @brief Onboard AP HT capability*/
const char* kWiFiOnboardAPHTCapability = "connectivity.wifi.onboard_ap_ht_capab";
/** @brief Onboard AP ignore broadcast SSID*/
const char* kWiFiOnboardAPIgnoreBroadcastSSID = "connectivity.wifi.onboard_ap_ignore_broadcast_ssid";

/** @brief MLAN AP enable (enabled on soundbar)*/
const char* kWiFiMLANAPEnable = "connectivity.wifi.mlan_ap_enable";
/** @brief MLAN AP SSID Prefix*/
const char* kWiFiMLANAPSSIDPrefix = "connectivity.wifi.mlan_ap_ssid_prefix";
/** @brief MLAN AP Password*/
const char* kWiFiMLANAPPassword = "connectivity.wifi.mlan_ap_password";
/** @brief MLAN AP HW mode*/
const char* kWiFiMLANAPHWMode = "connectivity.wifi.mlan_ap_hw_mode";
/** @brief MLAN AP channel*/
const char* kWiFiMLANAPChannel = "connectivity.wifi.mlan_ap_channel";
/** @brief MLAN AP HT Capability*/
const char* kWiFiMLANAPHTCapability = "connectivity.wifi.mlan_ap_ht_capab";
/** @brief MLAN AP Beacon Interval (in ms)*/
const char* kWiFiMLANAPBeaconInterval = "connectivity.wifi.mlan_ap_beacon_interval";
/** @brief MLAN AP Country Code*/
const char* kWiFiMLANAPCountryCode = "connectivity.wifi.mlan_ap_country_code";
/** @brief MLAN AP DTIM Period*/
const char* kWiFiMLANAPDTIMPeriod = "connectivity.wifi.mlan_ap_dtim_period";
/** @brief MLAN AP IEEE 802.11ac enable*/
const char* kWiFiMLANAP80211acEnable = "connectivity.wifi.mlan_ap_ieee80211ac";
/** @brief MLAN AP IEEE 802.11n enable*/
const char* kWiFiMLANAP80211nEnable = "connectivity.wifi.mlan_ap_ieee80211n";
/** @brief MLAN AP IEEE 802.11h enable*/
const char* kWiFiMLANAP80211hEnable = "connectivity.wifi.mlan_ap_ieee80211h";
/** @brief MLAN AP IEEE 802.11d enable*/
const char* kWiFiMLANAP80211dEnable = "connectivity.wifi.mlan_ap_ieee80211d";
/** @brief MLAN AP WMM Enable*/
const char* kWiFiMLANAPWMMEnable = "connectivity.wifi.mlan_ap_wmm_enable";
/** @brief MLAN AP maximum number of stations*/
const char* kWiFiMLANAPMaxNumStations = "connectivity.wifi.mlan_ap_max_num_sta";
/** @brief MLAN AP max Tx power(in dBm)*/
const char* kWiFiMLANAPMaxTxPower = "connectivity.wifi.mlan_ap_tx_power";
/** @brief MLAN AP Ignore broadcast SSID*/
const char* kWiFiMLANAPIgnoreBroadcastSSID = "connectivity.wifi.mlan_ap_ignore_broadcast_ssid";

/** @brief STA Connect Timeout (in seconds)*/
const char* kWiFiSTAConnectTimeout = "connectivity.wifi.sta_connect_timeout";
/** @brief STA Home-AP auto connect*/
const char* kWiFiSTAHomeAPAutoConnect = "connectivity.wifi.sta_home_ap_auto_connect";

/** @brief MLAN AP gateway address*/
const char* kWiFiMLANAPGatewayAddr = "connectivity.wifi.mlan_ap_gateway_address";
/** @brief MLAN AP netmask*/
const char* kWiFiMLANAPNetmask = "connectivity.wifi.mlan_ap_netmask";
/** @brief MLAN AP DHCP start address*/
const char* kWiFiMLANAPDHCPStartAddress = "connectivity.wifi.mlan_ap_dhcp_start_address";
/** @brief MLAN AP DHCP end address*/
const char* kWiFiMLANAPDHCPEndAddress = "connectivity.wifi.mlan_ap_dhcp_end_address";
/** @brief MLAN AP DHCP lease time*/
const char* kWiFiMLANAPDHCPLeaseTime = "connectivity.wifi.mlan_ap_dhcp_lease_time";

/** @brief Wi-Fi Onboarded internal status*/
const char* kWiFiOnboarded = "connectivity.states.wifi_onboarded";
/** @brief Wi-Fi STA Home-AP connected internal status*/
const char* kWiFiSTAHomeAPConnected = "connectivity.states.wifi_sta_home_ap_connected";
/** @brief Wi-Fi STA MLAN lead internal status*/
const char* kWiFiMLANLead = "connectivity.states.wifi_mlan_lead";

/** @brief Path of wpa_supplicant conf file*/
const char* kWpaSupplicantConfFile = "/etc/misc/wifi/wpa_supplicant.conf";

}  // namespace wifi
}  // namespace keys
/**  @} adk_config_def*/
}  // namespace Connectivity
}  // namespace adk

#endif  // CONNECTIVITY_MANAGER_SRC_WIFI_CONTROL_CONFIG_KEYS_H_
