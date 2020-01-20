ADK Connectivity Manager
=============================

The Connectivity Manager (CM) is responsible for configuration (OEM configurations), bring up and establishing
the control path of Wi-Fi (using QCMAP interface) and Bluetooth (using BT-daemon BlueZ interface) technologies
in the ADK platform.

Set "WITH_CONNECTIVITY_MANAGER_BT" to "ON" in "connectivity-manager/src/CMakeLists.txt"
to enable BT-control feature in Connectivity Manager.


Requirements
------------

* Git
* CMake
* A C++ compiler, e.g., GCC,

How to build
-----------

```
rebake adk-managers
```

How to run in the target
------------------------
dbus-launch
export $(cat /tmp/dbus-session)
./connectivity-manager
```
```

Supported Connectivity Manager related configurations
-----------------------------------------------------
1. adk.device.db
-----------------
1. serial_num - Configure the serial number (key=serial_num) for the device. Default:SN-123456789. This gets used in the Onboard-AP and MLAN-AP SSID.

NOTE: Please change the serial_num so to assign a distinct SSID to the onboard/MLAN-AP SSIDs.

2. adk.connectivity.wifi_db
----------------------------
1. onboard_ap_ssid_prefix   - SSID prefix (to the device serial_num) for the onboard AP to connect mobile phone. Default:QSAP-Onboard-AP.
2. onboard_ap_channel       - Channel for the onboard-AP. Default:6
3. onboard_ap_hw_mode       - Hardware mode for the onboard-AP. Default:80211g
4. onboard_ap_country_code  - Country code for the onboard-AP. Default:US
5. onboard_ap_ht_capab      - HT capability for the onboard-AP. Default:HT40-
6. onboard_ap_ignore_broadcast_ssid  - Broadcast onboard AP SSID. Default:0 (broadcast)


NOTE: Apart from onboard_ap_ssid_prefix key, please take a look in the device "/data/misc/wifi_hostapd.conf"
      file for the supported values.

1. mlan_ap_ssid_prefix      - SSID prefix (to the device serial_num) for the MLAN AP to connect other surround/satellite speakers.
                              Default:QSAP-MLAN-AP
2. mlan_ap_password         - MLAN AP Password. Default:1233456789
3. mlan_ap_hw_mode          - MLAN AP hardware mode. Default:80211a
4. mlan_ap_channel          - MLAN AP channel. Default:36
5. mlan_ap_ht_capab         - MLAN AP HT capability. Default:HT40+
6. mlan_ap_beacon           - MLAN AP Beacon interval. Default:100
7. mlan_ap_country_code     - MLAN AP country code. Default:US
8. mlan_ap_dtim_period      - MLAN AP DTIM period. Default:2
9. mlan_ap_ieee80211ac      - MLAN AP enable 80211ac. Default:1 (enabled)
10. mlan_ap_ieee80211n      - MLAN AP enable 80211n. Default:1 (enabled)
11. mlan_ap_ieee80211h      - MLAN AP enable 80211h. Default:1 (enabled)
12. mlan_ap_ieee80211d      - MLAN AP enable 80211d. Default:1 (enabled)
13. mlan_ap_wmm_enabled     - MLAN AP enable WMM. Default:1 (enabled)
14. mlan_ap_max_num_sta     - MLAN AP max number of STA supported. Default:7
15. mlan_ap_tx_power        - MLAN AP Tx power. Default:20dBm (supported range:0 to 31)
16. mlan_ap_enable          - Enable MLAN AP (for soundbar) to connect satellite Wi-Fi speakers (default: disabled)
17. mlan_ap_ignore_broadcast_ssid - Broadcast MLAN AP SSID. Default:0 (broadcast)

1. wifi_sta_connect_timeout - Timeout (in seconds) to wait for STA to connect to AP.


NOTE: Apart from mlan_ap_ssid_prefix, mlan_ap_passpharase and mlan_ap_tx_power keys,
      please take a look in the device "/data/misc/wifi_sta_mode_hostapd.conf" file for the supported values.


3. adk.connectivity.bt_db
----------------------------
1. enable        - Enable BT in the platform. Default:1
2. device_name   - BT device name. Default:apq8017-test.
3. discoverable_timeout - Timeout on keeping the device as discoverable when BT is enabled.
   NOTE: It's required to re-enable (disable and then enable) the BT to be discoverable again after the timeout.
4. auto_connect - Connect with the paired BT devices automatically when the BT is re-enabled.


Supported Connectivity Manager ADK-IPC messages (see ADK message lib for full list)
-----------------------------------------------------------------------------------

Wi-Fi
------

1.  connectivityi_wifi_enable {}     - enable Wi-Fi on the platform

    Expected responses:

    connectivity_wifi_enabled {status:success} - if enabling Wi-Fi is successful
    or
    connectivity_wifi_enabled {status:fail}    - if enabling Wi-Fi failed

2.  connectivity_wifi_onboard {}       - to start the onboard procedure again (it's started automatically at reset)

    Expected responses:

    connectivity_wifi_onboarding {status:success action:scan/connect} - if Wi-Fi onboard procedure has started successfully
    or
    connectivity_wifi_onboarding {status:fail} - if Wi-Fi onboard procedure has failed

3.  connectivity_wifi_disable {}    - disable Wi-Fi on the platform

    Expected responses:

    connectivity_wifi_disabled {status:success} - if disabling Wi-Fi is successful
    or
    connectivity_wifi_disabled {status:fail}    - if disabling Wi-Fi failed

4.  connectivity_wifi_scan {}       - scan for nearby Wi-Fi APs

    Expected responses:

    connectivity_wifi_scan_result {status:success [scan_entry_1 scan_entry_2 ...]} - if Wi-Fi scan is successful
    or
    connectivity_wifi_scan_result {status:fail}                                 - if Wi-Fi scan failed

5.  connectivity_wifi_connect {ssid:xxx password:xxx homeAP:x}  - Connect with the input AP

    "password" need not be passed if the connection is open.

    The expected "homeAP" values are:
    1 - if connecting to home-AP.
    0 - if not connecting to home-AP, e.g. when connecting to soundbar MLAN AP.

    Expected responses:

    connectivity_wifi_connected {status:success, ssid:xxx} - if Wi-Fi connect is successful
    or
    connectivity_wifi_connected {status:fail,ssid:xxx}    - if Wi-Fi connect failed

6.  connectivity_wifi_complete_onboarding {}       - Complete onboarding

    connectivity_wifi_onboarded {status:success ssid:xxx} - if Wi-Fi onboard is successful
    or
    connectivity_wifi_onboarded {status:fail}    - if Wi-Fi onboard failed

7.  connectivity_wifi_mlan_onboarding_start {ssid:Onboard-SSID-of-surround} - Start MLAN (in soundbar) onboarding to connect with the input SSID of surround Onboard-AP.

    connectivity_wifi_connected {status:success ssid:xxx} - if STA connection to onboard-SSID is successful
    and
    connectivity_wifi_mlan_onboarding_started {status:success} - if MLAN onboarding is started successfully

    or
    connectivity_wifi_mlan_onboarding_started {status:fail}    - if MLAN onboarding failed

8.  connectivity_wifi_mlan_start_lead {} - Enable MLAN AP (in soundbar)

    connectivity_wifi_mlan_lead_started {status:success ssid:MLAN-AP-SSID password:MLAN-AP-password} - if MLAN AP is enabled
    or
    connectivity_wifi_mlan_lead_started {status:fail}    - if MLAN AP enable failed

9.  connectivity_wifi_mlan_get_credentials {} - Get MLAN AP (in soundbar) credentials

    connectivity_wifi_mlan_credentials {status:success ssid:MLAN-AP-SSID password:MLAN-AP-password} - if MLAN AP credentials can be returned
    or
    connectivity_wifi_mlan_credentials {status:fail} - if MLAN AP credentials cannot be returned

10. connectivity_wifi_mlan_start_slave {ssid:MLAN-AP-SSID password:MLAN-AP-password} - Connect (surround) with MLAN AP (in soundbar)

    connectivity_wifi_connected {status:success ssid:MLAN-AP-SSID} - if STA connection (in surround) to MLAN AP (soundbar) is successful
    and
    connectivity_wifi_mlan_slave_started {status:success} - if MLAN start slave is successful

    or
    connectivity_wifi_mlan_slave_started {status:fail} - if MLAN start slave has failed

11. connectivity_wifi_mlan_stop {}  - Stop MLAN mode

    connectivity_wifi_connected {status:success ssid:home-AP} - if STA connection (in surround) is successfully connected to home-AP in surround
    and/or
    connectivity_wifi_mlan_stopped {status:success} - if MLAN stop is successful

    or
    connectivity_wifi_mlan_stopped {status:fail} - if MLAN stop has failed


BT
---

1.  connectivity_bt_enable {}     - enable BT on the platform

    Expected responses:

    connectivity_bt_enabled {status:success} - if enabling BT is successful
    or
    connectivity_bt_enabled {status:fail}    - if enabling BT failed

2.  connectivity_bt_disable {}     - disable BT on the platform

    Expected responses:

    connectivity_bt_disabled {status:success} - if disabling BT is successful
    or
    connectivity_bt_disabled {status:fail}    - if disabling BT failed

3.  connectivity_bt_scan_start {}     - Start scanning for peer BT devices

    Expected responses:

    connectivity_bt_scan_result {name:xxxx address:xxxxxxxxxxxx} - Scan result
    and
    connectivity_bt_scan_stopped {status:success}    - Scan completed

    or
    connectivity_bt_error_response {message:bt_not_enabled}  - Error response if BT is not enabled

4.  connectivity_bt_scan_stop {}     - Stop scanning for peer BT devices

    Expected responses:

    connectivity_bt_scan_stopped {status:success}    - Scan completed
    or
    connectivity_bt_error_response {message:bt_not_enabled}  - Error response if BT is not enabled

5.  connectivity_bt_pair {address:xxxxxxxxxxxx }     - Pair with the input peer device, needed before connecting

    Expected responses in the sequence:

    connectivity_bt_paired {} - Pairing successful
    and
    connectivity_bt_connected {}      - Initial connection as part of pairing
    and
    connectivity_bt_disconnected {}   - Disconnection after pairing

    or
    connectivity_bt_error_response {message:bt_not_enabled}  - Error response if BT is not enabled

6.  connectivity_bt_connect {address:xxxxxxxxxxxx}  - Connect A2DP with the peer device

    Expected responses:

    connectivity_bt_connected {}       - Connection established
    or
    connectivity_bt_disconnected {}   - Disconnection after connection
    or
    connectivity_bt_error_response {message:bt_not_enabled}  - Error response if BT is not enabled

7.  connectivity_bt_disconnect {address:xxxxxxxxxxxx}  - Disconnect from the peer device

    Expected responses:

    connectivity_bt_disconnected {}   - Disconnection after connection
    or
    connectivity_bt_error_response {message:bt_not_enabled}  - Error response if BT is not enabled

8.  connectivity_bt_clear_paired_list {} - Clear the paired list

    Expected responses:

    connectivity_bt_cleared_paired_list {status:success}    - Paired list cleared
    or
    connectivity_bt_error_response {message:bt_not_enabled}  - Error response if BT is not enabled

9.  connectivity_bt_unpair {address:xxxxxxxxxxxx} - Unpair the input BT device

    Expected responses:

    connectivity_bt_unpaired {}       - BT unpaired response
    and
    connectivity_bt_disconnected {}   - BT disconnected if it was already connected

    or
    connectivity_bt_error_response message=bt_not_enabled  - Error response if BT is not enabled

10. connectivity_bt_set_discoverable {timeout:xx}  -  Make the BT device discoverable and  pairable. Timeout in seconds.

    Expected responses:

    connectivity_bt_discoverable {status:true}      - BT is in discoverable mode
    or
    connectivity_bt_discoverable {status:false}     - BT is not in discoverable mode

    or
    connectivity_bt_error_response {message:bt_not_enabled}  - Error response if BT is not enabled

11. connectivity_bt_get_paired_list {} -  Get paired device list

    Expected responses:

    connectivity_bt_paired_list {address:name address:name}  - List of paired devices, address and name
    or
    connectivity_bt_error_response {message:bt_not_enabled}  - Error response if BT is not enabled

12. connectivity_bt_get_state {} -  Get the current enable state of BT in the device

    Expected responses:

    connectivity_bt_state {status:enabled}   - BT is enabled in the device.
    or
    connectivity_bt_state {status:disabled}  - BT is disabled in the device.

13. connectivity_bt_exit_discoverable {} -  Exit discoverable (also pairable) mode

    Expected responses:

    connectivity_bt_discoverable {status:false}     - BT is not in discoverable mode

    or
    connectivity_bt_error_response {message:bt_not_enabled}  - Error response if BT is not enabled


Known issues:
--------------

There are no known issues.


Demo using adk-message-send
------------------------------------------


adk-message-send.py 'connectivity_wifi_disable {}'

adk-message-send.py 'connectivity_wifi_enable {}'

adk-message-send.py 'connectivity_wifi_scan {}'

adk-message-send.py 'connectivity_wifi_connect {ssid:HOME-AP-SSID password:HOME-AP-PASSWORD homeAP:1}'

adk-message-send.py 'connectivity_wifi_complete_onboarding {}'


adk-message-send.py 'connectivity_wifi_mlan_onboarding_start {ssid:SURROND-ONBOARD-AP-SSID}'

adk-message-send.py 'connectivity_wifi_mlan_start_lead {}'

adk-message-send.py 'connectivity_wifi_mlan_get_credentials {}'

adk-message-send.py 'connectivity_wifi_mlan_onboarding_stop {}'

adk-message-send.py 'connectivity_wifi_mlan_start_slave {ssid:MLAN-AP-SSID password:MLAN-AP-PASSWORD}'

adk-message-send.py 'connectivity_wifi_mlan_stop {}'



adk-message-send.py 'connectivity_bt_disable {}'

adk-message-send.py 'connectivity_bt_enable {}'

adk-message-send.py 'connectivity_bt_scan_start {}'

adk-message-send.py 'connectivity_bt_pair {address:xxxxxxxxxxxx}'

adk-message-send.py 'connectivity_bt_connect {address:xxxxxxxxxxxx}'

adk-message-send.py 'connectivity_bt_disconnect {address:xxxxxxxxxxxx}'

adk-message-send.py 'connectivity_bt_unpair {address:xxxxxxxxxxxx}'

adk-message-send.py 'connectivity_bt_clear_paired_list {}'

adk-message-send.py 'connectivity_bt_get_state {}'

adk-message-send.py 'connectivity_bt_set_discoverable {timeout:100}'

adk-message-send.py 'connectivity_bt_exit_discoverable {}'


```
