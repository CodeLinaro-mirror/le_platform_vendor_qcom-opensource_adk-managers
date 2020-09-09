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

#ifndef CONNECTIVITY_MANAGER_SRC_WIFI_CONTROL_QCMAP_CONTROL_H_
#define CONNECTIVITY_MANAGER_SRC_WIFI_CONTROL_QCMAP_CONTROL_H_

#include <data/QCMAP_Client.h>
#include <qmi-framework/qmi_client.h>
#include "connectivity-queue.h"
#include "wifi-control/wifi-control.h"

#include <memory>

template <typename T>
struct CStyleCallback;

template <typename R, typename... P>
struct CStyleCallback<R(P...)> {
    template <typename... Params>
    static R cb(Params... params) {
        return member_func(params...);
    }
    static std::function<R(P...)> member_func;
};

/**
 * @class QCMAPControl
 * @brief Class containing the QCMAP interface required
 * by the Wi-Fi control block in the ADK Connectivity Manager.
 */
namespace adk {
class QCMAPControl final {
 public:
    QCMAPControl(adk::connectivity::wifi::WiFiControl *wifi_control);
    ~QCMAPControl();

    /**
     * @brief Verify the status of QCMAP Control object.
     * @returns true if success, else returns false.
     */
    bool QCMAPControlStatus();

    /**
     * @brief Enable QCMAP Client.
     * @returns true if success, else returns false.
     */
    bool enableMobileap();

    /**
     * @brief Enable WLAN.
     * @returns true if success, else returns false.
     */
    bool enableWlan(bool enable);

    /**
     * @brief Activate WLAN.
     * @returns true if success, else returns false.
     */
    bool activateWlan();

    /**
     * @brief Set WLAN STA mode.
     * @returns true if success, else returns false..
     */
    bool setWlanModeSta();

    /**
     * @brief Set WLAN AP mode.
     * @returns true if success, else returns false.
     */
    bool setWlanModeAp();

    /**
     * @brief Set WLAN AP+STA mode.
     * @returns true if success, else returns false..
     */
    bool setWlanModeApSTA();

    /**
     * @brief Set WLAN AP+STA bridge mode.
     * @returns set status.
     */
    bool setWlanModeApSTABridge();

    /**
     * @brief Enable WLAN at boot.
     * @returns true if success, else returns false.
     */
    bool enableWlanBoot(bool enable);

    /**
     * @brief activate Hostapd configuration
     * @returns true if success, else returns false.
     * @param enable Enable/disable flag
     */
    bool activateHostapdConfig(bool enable);

    /**
     * @brief set supplicant configuration
     * @param enable Enable/disable flag
     * @returns true if success, else returns false.
     */
    bool setSupplicantConfig(bool enable);

    /**
     * @brief Reload AP config.
     * @returns true if success, else returns false.
     */
    bool reloadApConfig();

    /**
     * @brief Reload STA config.
     * @returns true if success, else returns false.
     */
    bool reloadStaConfig();

    /**
     * @brief Activate WPA supplicant.
     * @returns true if success, else returns false.
     */
    bool activateSupplicantConfig();

    /**
     * @brief Get the STA connection status.
     * @returns true if STA is connected, else returns false
     */
    bool getStationModeStatus();

    /**
     * @brief Set NAT type to restrict the port numbers.
     * @returns true if type is set successfully, else returns false
     */
    bool setNATTypeToPortRestricted();

    /**
     * @brief SetLANConfig
     * @returns true if LAN configuration is successful, else returns false
     */
    bool setLANConfig(qcmap_msgr_lan_config_v01 lan_config);

    /**
     * @brief getLANConfig
     * @returns true if get LAN configuration is successful, else returns false
     */
    bool getLANConfig(qcmap_msgr_lan_config_v01 &lan_config);

    /**
     * @brief activateLAN
     * @returns true if LAN activation is successful, else returns false
     */
    bool activateLAN();

    /**
     * @brief Set webserver WWAN access
     * @param enable enable/disable the access
     * @returns true if the access is set successfully, else returns false
     */
     bool setWebserverWWANAccess(bool enable);

    /**
     * @brief getWLANRadioPref
     * @returns true if getting the current WLAN radio preference is successful,
     *               else returns false
     */
    bool getWLANRadioPref(uint8 &current_radio);

    /**
     * @brief setWLANRadioPref
     * @returns true if getting current WLAN preference is successful, else returns false
     */
    bool setWLANRadioPref(const uint8 radio);

    /**
     * @brief getRadioCount
     * @param radio_count Number of WLAN radios in the platform
     * @returns true if getting radio count is successful, else returns false
     */
    bool getRadioCount(int &radio_count);

    /**
     * @brief setAlwaysOnWLAN
     * @param always_on Always ON enable/disable
     * @returns true if invoking the API is successful
     */
    bool setAlwaysOnWLAN(bool always_on);

 private:
    /**
     * @brief Registers for WLAN Indications from QCMAP control layers
     */
    void registerWlanInd(bool register_ind);

    /** QCMAP Event handler callback
     * @brief Event handler for QCMAP unsolicited events
     */
    void QCMAPEventHandler(qmi_client_type user_handle, unsigned int msg_id,
                           void *ind_buf, unsigned int ind_buf_len,
                           void *ind_cb_data);

    /** Private data */
    struct Private;
    std::unique_ptr<Private> data_;
};
}  // namespace adk

#endif  // CONNECTIVITY_MANAGER_SRC_WIFI_CONTROL_QCMAP_CONTROL_H_
