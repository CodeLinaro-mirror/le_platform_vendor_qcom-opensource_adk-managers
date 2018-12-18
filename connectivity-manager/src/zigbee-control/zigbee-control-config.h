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
#ifndef CONNECTIVITY_MANAGER_SRC_ZIGBEE_CONTROL_ZIGBEE_CONTROL_CONFIG_H_
#define CONNECTIVITY_MANAGER_SRC_ZIGBEE_CONTROL_ZIGBEE_CONTROL_CONFIG_H_
#include <adk/config/config.h>
#include <memory>
#include <string>
#include <map>
#include "qapi-control.h"
/** @brief adk namespace*/
namespace adk {

/** @brief Namespace for the Connectivity Manager*/
namespace connectivity {

struct DeviceConfig{
  std::string name;
  uint16_t short_address;
  uint64_t long_address;
};


class ZigbeeConfig {
 public:
    ZigbeeConfig() {}

    bool ReadDatabase();
    bool zigbee_enabled() const;

    uint32_t channel_mask() const;



    int8_t temperature_step() const;

    bool persistent_data_available() const;
    bool setPersistent_data_available(bool persistent_data_available);

    std::string persistent_data_file_path() const;
    bool SaveDevices(std::list<ZigbeeDevice> device_list);
    bool GetDevices(std::list<DeviceConfig>* device_list);
    bool SaveGroups(std::map<std::string, uint16_t> group_map);
    bool GetGroups(std::map<std::string, uint16_t>* group_map);

private:
    uint32_t channel_mask_;
    bool zigbee_enabled_;
    int8_t temperature_step_;
    bool persistent_data_available_;
    std::string persistent_data_file_path_;

    const char* database_name_ = CONFIG_PATH_CONNECTIVITY_ZIGBEE;
    const int32_t kDefaultChannelMask = 0x07FFF800;
    const int8_t kDefaultTemperatureStep = 50;
    const std::string kDefaultPersistFilePath = "/data/zigbee_persist.bin";

    std::unique_ptr<adk::config::Config> config_;
};
}  // namespace connectivity
}  // namespace adk
#endif  // CONNECTIVITY_MANAGER_SRC_ZIGBEE_CONTROL_ZIGBEE_CONTROL_CONFIG_H_
