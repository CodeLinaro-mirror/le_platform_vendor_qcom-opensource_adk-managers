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
/** @brief Onboard AP enable*/
const char* kWiFiOnboardAPEnable = "connectivity.wifi.onboard_ap_enable";
/** @brief Onboard AP gateway address*/
const char* kWiFiOnboardAPGatewayAddr = "connectivity.wifi.onboard_ap_gateway_address";
/** @brief Onboard AP netmask*/
const char* kWiFiOnboardAPNetmask = "connectivity.wifi.onboard_ap_netmask";
/** @brief Onboard AP DHCP start address*/
const char* kWiFiOnboardAPDHCPStartAddress = "connectivity.wifi.onboard_ap_dhcp_start_address";
/** @brief Onboard AP DHCP end address*/
const char* kWiFiOnboardAPDHCPEndAddress = "connectivity.wifi.onboard_ap_dhcp_end_address";
/** @brief Onboard AP DHCP lease time (in seconds)*/
const char* kWiFiOnboardAPDHCPLeaseTime = "connectivity.wifi.onboard_ap_dhcp_lease_time";

/** @brief MLAN AP SSID Prefix*/
const char* kWiFiMlanAPSSIDPrefix = "connectivity.wifi.mlan_ap_ssid_prefix";
/** @brief MLAN AP Password*/
const char* kWiFiMlanAPPassword = "connectivity.wifi.mlan_ap_password";
/** @brief MLAN AP HW mode*/
const char* kWiFiMlanAPHWMode = "connectivity.wifi.mlan_ap_hw_mode";
/** @brief MLAN AP channel*/
const char* kWiFiMlanAPChannel = "connectivity.wifi.mlan_ap_channel";
/** @brief MLAN AP HT Capability*/
const char* kWiFiMlanAPHTCapability = "connectivity.wifi.mlan_ap_ht_capab";
/** @brief MLAN AP Beacon Interval (in ms)*/
const char* kWiFiMlanAPBeaconInterval = "connectivity.wifi.mlan_ap_beacon_interval";
/** @brief MLAN AP Country Code*/
const char* kWiFiMlanAPCountryCode = "connectivity.wifi.mlan_ap_country_code";
/** @brief MLAN AP DTIM Period*/
const char* kWiFiMlanAPDTIMPeriod = "connectivity.wifi.mlan_ap_dtim_period";
/** @brief MLAN AP IEEE 802.11ac enable*/
const char* kWiFiMlanAP80211acEnable = "connectivity.wifi.mlan_ap_ieee80211ac";
/** @brief MLAN AP IEEE 802.11n enable*/
const char* kWiFiMlanAP80211nEnable = "connectivity.wifi.mlan_ap_ieee80211n";
/** @brief MLAN AP IEEE 802.11h enable*/
const char* kWiFiMlanAP80211hEnable = "connectivity.wifi.mlan_ap_ieee80211h";
/** @brief MLAN AP IEEE 802.11d enable*/
const char* kWiFiMlanAP80211dEnable = "connectivity.wifi.mlan_ap_ieee80211d";
/** @brief MLAN AP WMM Enable*/
const char* kWiFiMlanAPWMMEnable = "connectivity.wifi.mlan_ap_wmm_enable";
/** @brief MLAN AP maximum number of stations*/
const char* kWiFiMlanAPMaxNumStations = "connectivity.wifi.mlan_ap_max_num_sta";
/** @brief MLAN AP max Tx power(in dBm)*/
const char* kWiFiMlanAPMaxTxPower = "connectivity.wifi.mlan_ap_tx_power";
/** @brief MLAN AP Ignore broadcast SSID*/
const char* kWiFiMlanAPIgnoreBroadcastSSID = "connectivity.wifi.mlan_ap_ignore_broadcast_ssid";
/** @brief MLAN AP enable Automatic Channel Selection (ACS) */
const char* kWiFiMlanAPEnableACS = "connectivity.wifi.mlan_ap_enable_acs";
/** @brief MLAN AP exclude DFS channels during Automatic Channel Selection (ACS) */
const char* kWiFiMlanAPExcludeDFSInACS = "connectivity.wifi.mlan_ap_exclude_dfs_in_acs";
/** @brief MLAN AP VHT channel bandwidth */
const char* kWiFiMlanAPVhtChwidth = "connectivity.wifi.mlan_ap_vht_oper_chwidth";

/** @brief MLAN AP Disable TSF drift adjustments*/
const char* kWiFiMlanAPDisableTSFDriftAdjustment = "connectivity.wifi.mlan_ap_disable_tsf_drfit_adjustment";

/** @brief Radio for MLAN STA (slave) mode on dual radio platforms */
const char* kWiFiMlanStaRadio = "connectivity.wifi.mlan_slave_radio_on_dual_radio_platforms";

/** @brief Radio for MLAN AP (lead) mode on dual radio platforms */
const char* kWiFiMlanApRadio = "connectivity.wifi.mlan_lead_radio_on_dual_radio_platforms";

/** @brief Onboarding complete timeout (in seconds)*/
const char* kWiFiOnboardingCompleteTimeout = "connectivity.wifi.onboarding_complete_timeout";
/** @brief STA Connect Timeout (in seconds)*/
const char* kWiFiSTAConnectTimeout = "connectivity.wifi.sta_connect_timeout";
/** @brief MLAN AP gateway address*/
const char* kWiFiMlanAPGatewayAddr = "connectivity.wifi.mlan_ap_gateway_address";
/** @brief MLAN AP netmask*/
const char* kWiFiMlanAPNetmask = "connectivity.wifi.mlan_ap_netmask";
/** @brief MLAN AP DHCP start address*/
const char* kWiFiMlanAPDHCPStartAddress = "connectivity.wifi.mlan_ap_dhcp_start_address";
/** @brief MLAN AP DHCP end address*/
const char* kWiFiMlanAPDHCPEndAddress = "connectivity.wifi.mlan_ap_dhcp_end_address";
/** @brief MLAN AP DHCP lease time (in seconds) */
const char* kWiFiMlanAPDHCPLeaseTime = "connectivity.wifi.mlan_ap_dhcp_lease_time";
/** @brief Wi-Fi Onboarded internal status*/
const char* kWiFiOnboarded = "connectivity.states.wifi_onboarded";
/** @brief Wi-Fi MLAN internal status*/
const char* kWiFiMlanState = "connectivity.states.wifi_mlan_state";

/** @brief Wi-Fi bridge default gateway IP address*/
const char* kWiFiBridgeDefaultGatewayAddr = "connectivity.states.wifi_bridge_default_gateway_address";
/** @brief Wi-Fi bridge default netmask*/
const char* kWiFiBridgeDefaultNetmask = "connectivity.states.wifi_bridge_default_netmask_address";
/** @brief Wi-Fi bridge default DHCP enable status*/
const char* kWiFiBridgeDefaultDHCPEnabled = "connectivity.states.wifi_bridge_default_dhcp_enabled";
/** @brief Wi-Fi bridge default DHCP start address*/
const char* kWiFiBridgeDefaultDHCPStartAddr = "connectivity.states.wifi_bridge_default_dhcp_start_address";
/** @brief Wi-Fi bridge default DHCP end address*/
const char* kWiFiBridgeDefaultDHCPEndAddr = "connectivity.states.wifi_bridge_default_dhcp_end_address";
/** @brief Wi-Fi bridge default DHCP lease time */
const char* kWiFiBridgeDefaultDHCPLeaseTime = "connectivity.states.wifi_bridge_default_dhcp_lease_time";

/** @brief Configure Always ON WLAN */
const char* kWiFiDriverAlwaysON = "connectivity.wifi.driver_always_on";
/** @brief Default Key Mgmt when input key_mgmt is empty */
const char *kWiFiStaKeyMgmt = "connectivity.wifi.sta_key_mgmt";

/** @brief Ethernet up timeout */
// Wait for the timeout (in seconds) to detect the Ethernet connection status
// during boot.
const char* kEthernetUpTimeout = "connectivity.ethernet.reset_grace_period";

}  // namespace wifi
}  // namespace keys
/**  @} adk_config_def*/
}  // namespace Connectivity
}  // namespace adk

#endif  // CONNECTIVITY_MANAGER_SRC_WIFI_CONTROL_CONFIG_KEYS_H_
