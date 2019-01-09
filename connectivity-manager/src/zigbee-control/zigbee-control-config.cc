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
#include "zigbee-control-config.h"
#include "config-keys.h"
#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDOUT
#define ADK_LOG_LEVEL adk_log_level::INFO
#include "adk/log.h"
/** @brief adk namespace*/
namespace adk {

/** @brief Namespace for the Connectivity Manager*/
namespace connectivity {
bool ZigbeeConfig::ReadDatabase() {
    config_ = adk::config::Config::Create(database_name_);
    if (config_ == nullptr) {
        ADK_LOG_ERROR("Could not read database: %s", database_name_);
        ADK_LOG_INFO("Using default values");
        channel_mask_ = kDefaultChannelMask;
        zigbee_enabled_ = true;
        temperature_step_ = kDefaultTemperatureStep;
        return true;
    }
    if (!config_->Read(&zigbee_enabled_, keys::zigbee::kZigbeeEnable)) {
        ADK_LOG_ERROR("Could not read key: %s", keys::zigbee::kZigbeeEnable);
        ADK_LOG_INFO("Using default value");
        zigbee_enabled_ = true;
    }
    std::string bitmask_string;
    if (!config_->Read(&bitmask_string, keys::zigbee::kZigbeeChannelmask)) {
        ADK_LOG_ERROR("Could not read key: %s", keys::zigbee::kZigbeeChannelmask);
        ADK_LOG_INFO("Using default value");
        channel_mask_ = kDefaultChannelMask;
    } else {
        bool use_default = false;
        try {
            ADK_LOG_INFO("Bitmask string: %s", bitmask_string.c_str());
            channel_mask_ = std::stoul(bitmask_string, nullptr, 0);
        } catch (const std::invalid_argument &ia) {
            ADK_LOG_ERROR("invalid_argument. Using Default");
            use_default = true;
        } catch (const std::out_of_range &oa) {
            ADK_LOG_ERROR("out_of_range. Using Default");
            use_default = true;
        }
        if (channel_mask_ <= 0 || use_default) {
            channel_mask_ = kDefaultChannelMask;
        }
    }
    int temperature_step_read;
    if (!config_->Read(&temperature_step_read, keys::zigbee::kZigbeeTemperatureStep)) {
        ADK_LOG_ERROR("Could not read key: %s", keys::zigbee::kZigbeeTemperatureStep);
        ADK_LOG_INFO("Using default value");
        temperature_step_ = kDefaultTemperatureStep;
    } else {
        if (temperature_step_read > INT8_MAX) {
            temperature_step_ = INT8_MAX;
        } else if (temperature_step_read < 0) {
            temperature_step_ = 0;
        } else {
            temperature_step_ = temperature_step_read;
        }
    }

    if (!config_->Read(&persistent_data_available_, keys::zigbee::kZigbeePersistDataAvailable)) {
        ADK_LOG_ERROR("Could not read key: %s", keys::zigbee::kZigbeePersistDataAvailable);
        ADK_LOG_INFO("Using default value");
        persistent_data_available_ = false;
    }

    std::string persist_data_file_path;
    bool use_default = false;
    ;
    if (!config_->Read(&persist_data_file_path, keys::zigbee::kZigbeePersistDataFilePath)) {
        ADK_LOG_ERROR("Could not read key: %s", keys::zigbee::kZigbeePersistDataFilePath);
        ADK_LOG_INFO("Using default value");
        use_default = true;
    }
    if (persist_data_file_path.length() == 0) {
        ADK_LOG_ERROR("Persistent data file path length is zero");
        ADK_LOG_INFO("Using default value");
        use_default = true;
    }
    if (use_default) {
        persistent_data_file_path_ = kDefaultPersistFilePath;
    } else {
        persistent_data_file_path_ = persist_data_file_path;
    }

    return true;
}

bool ZigbeeConfig::zigbee_enabled() const {
    return zigbee_enabled_;
}

uint32_t ZigbeeConfig::channel_mask() const {
    return channel_mask_;
}

int8_t ZigbeeConfig::temperature_step() const {
    return temperature_step_;
}

bool ZigbeeConfig::persistent_data_available() const {
    return persistent_data_available_;
}

bool ZigbeeConfig::setPersistent_data_available(bool persistent_data_available) {
    persistent_data_available_ = persistent_data_available;
    if (config_ == nullptr) {
        return false;
    }
    return config_->Write(persistent_data_available, keys::zigbee::kZigbeePersistDataAvailable, true);
}

std::string ZigbeeConfig::persistent_data_file_path() const {
    return persistent_data_file_path_;
}

bool ZigbeeConfig::SaveDevices(std::list<ZigbeeDevice> device_list) {
    int list_size = device_list.size();
    // write the count
    if (!config_->Write(list_size, keys::zigbee::kZigbeePersistDevicesCount, true)) {
        ADK_LOG_ERROR("Could not write key: %s", keys::zigbee::kZigbeePersistDevicesCount);
        return false;
    }
    int index = 0;
    for (auto device : device_list) {
        std::string read_device_name;
        if (config_->Read(&read_device_name, index, keys::zigbee::kZigbeePersistDevices, keys::zigbee::kZigbeePersistDevicesSubName)) {
            // skip saving if device already saved or it is not fully onboarded
            if (read_device_name == device.name_ || device.name_.length()==0) {
                index++;
                continue;
            }
        }
        std::string device_name_key;
        device_name_key = std::string(keys::zigbee::kZigbeePersistDevices) + "." + std::to_string(index) + "." + std::string(keys::zigbee::kZigbeePersistDevicesSubName);
        if (!config_->Write(device.name_, device_name_key, true)) {
            ADK_LOG_ERROR("Could not write key: %s", device_name_key.c_str());
            return false;
        }
        std::string device_short_address_key;
        device_short_address_key = std::string(keys::zigbee::kZigbeePersistDevices) + "." + std::to_string(index) + "." + std::string(keys::zigbee::kZigbeePersistDevicesSubAddress);
        if (!config_->Write(device.address_.ShortAddress, device_short_address_key, true)) {
            ADK_LOG_ERROR("Could not write key: %s", device_short_address_key.c_str());
            return false;
        }
        std::string device_long_address_key;
        device_long_address_key = std::string(keys::zigbee::kZigbeePersistDevices) + "." + std::to_string(index) + "." + std::string(keys::zigbee::kZigbeePersistDevicesSubLongAddress);
        if (!config_->Write((int)device.address_.ExtendedAddress, device_long_address_key, true)) {
            ADK_LOG_ERROR("Could not write key: %s", device_long_address_key.c_str());
            return false;
        }
        index++;
    }
    return true;
}  // namespace connectivity

bool ZigbeeConfig::GetDevices(std::list<DeviceConfig> *device_list) {
    int device_count;
    if (!config_->Read(&device_count, keys::zigbee::kZigbeePersistDevicesCount)) {
        ADK_LOG_ERROR("Could not read key: %s", keys::zigbee::kZigbeePersistDevicesCount);
        return false;
    }
    for (int i = 0; i < device_count; i++) {
        std::string device_name;
        int device_short_address;
        int device_long_address;

        if (!config_->Read(&device_name, i, keys::zigbee::kZigbeePersistDevices, keys::zigbee::kZigbeePersistDevicesSubName)) {
            ADK_LOG_ERROR("Could not read key: %s", keys::zigbee::kZigbeePersistGroupsSubName);
            return false;
        }
        if (!config_->Read(&device_short_address, i, keys::zigbee::kZigbeePersistDevices, keys::zigbee::kZigbeePersistDevicesSubAddress)) {
            ADK_LOG_ERROR("Could not read key: %s", keys::zigbee::kZigbeePersistDevicesSubAddress);
            return false;
        }
        if (!config_->Read(&device_long_address, i, keys::zigbee::kZigbeePersistDevices, keys::zigbee::kZigbeePersistDevicesSubLongAddress)) {
            ADK_LOG_ERROR("Could not read key: %s", keys::zigbee::kZigbeePersistDevicesSubLongAddress);
            return false;
        }
        uint16_t short_address = device_short_address;
        uint64_t long_address = device_long_address;

        DeviceConfig new_device;
        new_device.name = device_name;
        new_device.short_address = short_address;
        new_device.long_address = long_address;
        device_list->push_back(new_device);
    }
    return true;
}

bool ZigbeeConfig::SaveGroups(std::map<std::string, uint16_t> group_map) {
    int map_size = group_map.size();
    // write the count
    if (!config_->Write(map_size, keys::zigbee::kZigbeePersistGroupsCount, true)) {
        ADK_LOG_ERROR("Could not write key: %s", keys::zigbee::kZigbeePersistGroupsCount);
        return false;
    }
    int index = 0;
    for (auto group : group_map) {
        std::string group_name_key;
        group_name_key = std::string(keys::zigbee::kZigbeePersistGroups) + "." + std::to_string(index) + "." + std::string(keys::zigbee::kZigbeePersistGroupsSubName);
        if (!config_->Write(group.first, group_name_key, true)) {
            ADK_LOG_ERROR("Could not write key: %s", group_name_key.c_str());
            return false;
        }
        std::string group_id_key;
        group_id_key = std::string(keys::zigbee::kZigbeePersistGroups) + "." + std::to_string(index) + "." + std::string(keys::zigbee::kZigbeePersistGroupsSubId);
        if (!config_->Write(group.second, group_id_key, true)) {
            ADK_LOG_ERROR("Could not write key: %s", group_id_key.c_str());
            return false;
        }
        index++;
    }
    return true;
}

bool ZigbeeConfig::GetGroups(std::map<std::string, uint16_t> *group_map) {
    int group_count;
    if (!config_->Read(&group_count, keys::zigbee::kZigbeePersistGroupsCount)) {
        ADK_LOG_ERROR("Could not read key: %s", keys::zigbee::kZigbeePersistGroupsCount);
        return false;
    }
    for (int i = 0; i < group_count; i++) {
        std::string group_name;
        int group_id_read;
        //uint16_t group_id;

        if (!config_->Read(&group_name, i, keys::zigbee::kZigbeePersistGroups, keys::zigbee::kZigbeePersistGroupsSubName)) {
            ADK_LOG_ERROR("Could not read key: %s", keys::zigbee::kZigbeePersistGroupsSubName);
            return false;
        }
        if (!config_->Read(&group_id_read, i, keys::zigbee::kZigbeePersistGroups, keys::zigbee::kZigbeePersistGroupsSubId)) {
            ADK_LOG_ERROR("Could not read key: %s", keys::zigbee::kZigbeePersistGroupsSubName);
            return false;
        }
        uint16_t group_id = group_id_read;
        group_map->insert(std::map<std::string, uint16_t>::value_type(group_name, group_id));
    }
    return true;
}

}  // namespace connectivity
}  // namespace adk
