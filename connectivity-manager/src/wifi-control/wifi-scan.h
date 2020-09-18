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

#ifndef CONNECTIVITY_MANAGER_SRC_WIFI_CONTROL_WIFI_SCAN_H_
#define CONNECTIVITY_MANAGER_SRC_WIFI_CONTROL_WIFI_SCAN_H_

#include <string.h>
#include <errno.h>
#include <string>
#include <vector>
#include <sstream>

/**
 * @Enum wpa
 * @brief enum for updating wpa info in SacnInfo struct.
 */
enum wpa {
  kWPA_PSK = 1,
  kWPA2_PSK = 2,
  kWPA3 = 4
};

/**
 * @Struct ScanInfo
 * @brief Structure for returning the Wi-Fi scan information.
 */
struct ScanInfo {
    ScanInfo() :
        rssi(0), caps(0), wpa(0) {
      memset(bssid, 0, sizeof(bssid));
    }

    std::string ssid;
    uint8_t bssid[6];
    int rssi;
    uint16_t caps;
    int wpa;
};

/**
 * @brief Perform Wi-Fi scan
 * @param[in] interface Interface to be used for performing the scan.
 * @param[in] scanList  Pointer to return the scan list.
 * @returns True if scan is successful, else returns false.
 */
bool performWiFiScan(const char *interface, std::vector<ScanInfo> *scanList);

/**
 * @brief Print the Wi-Fi scan list
 * @param[in] scanList  Scan list to print.
 */
void printWiFiScanlist(const std::vector<ScanInfo> &scanList);

#endif  // CONNECTIVITY_MANAGER_SRC_WIFI_CONTROL_WIFI_SCAN_H_
