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
    return true;
}

bool ZigbeeConfig::zigbee_enabled() const {
    return zigbee_enabled_;
}

uint32_t ZigbeeConfig::channel_mask() const {
    return channel_mask_;
}

int8_t ZigbeeConfig::temperature_step() const
{
  return temperature_step_;
}
}  // namespace connectivity
}  // namespace adk
