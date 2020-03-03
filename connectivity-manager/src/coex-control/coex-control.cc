/*
Copyright (c) 2019-2020, The Linux Foundation. All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted (subject to the limitations in the
disclaimer below) provided that the following conditions are met:

   * Redistributions of source code must retain the above copyright
     notice, this list of conditions and the following disclaimer.

   * Redistributions in binary form must reproduce the above
     copyright notice, this list of conditions and the following
     disclaimer in the documentation and/or other materials provided
     with the distribution.

   * Neither the name of The Linux Foundation nor the names of its
     contributors may be used to endorse or promote products derived
     from this software without specific prior written permission.

NO EXPRESS OR IMPLIED LICENSES TO ANY PARTY'S PATENT RIGHTS ARE
GRANTED BY THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT
HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED
WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR
ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE
GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER
IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#include "coex-control.h"
#include "config-keys.h"
#include "utils/utils.h"
#include "connectivity-queue.h"

#include <adk/config/config.h>
#include <adk/ipc/service.h>
#include <adk/ipc/serviceemitter.h>

#include <unistd.h>
#include <iostream>
#include <regex>
#include <string>
#include <tuple>

#include <boost/assign/list_of.hpp>
#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>

#include "adk/log.h"

using adk::config::Config;
using adk::msg::AdkMessage;
using adk::msg::AdkMessageService;

#define ZIGBEE_START_FREQ 2405
#define ZIGBEE_END_FREQ 2480
#define ZIGBEE_START_CHANNEL 11
#define ZIGBEE_END_CHANNEL 26
#define WIFI_START_FREQ 2412
#define WIFI_END_FREQ 2484
#define WIFI_START_CHANNEL 1
#define WIFI_END_CHANNEL 14
#define MIN_AVAILABLE_BT_CHANNEL 20
#define BT_CHANNEL_AVOIDANCE_WIFI_DEFAULT_BANDWIDTH 20
#define BT_CHANNEL_AVOIDANCE_ZIGBEE_DEFAULT_BANDWIDTH 5
#define ZIGBEE_FREQ_GAP 5

namespace adk {
namespace connectivity {
namespace coex {

//  Private data structure for Coex Control
class CoexControl::Private {
 public:
  Private(AdkMessageService *message_service,
      std::shared_ptr<adk::connectivity::bluetooth::BTControl> bt_control)
    : message_service_(message_service),
      bt_control_(bt_control) {}

  // Message listener thread for processing commands from the connectivity queue
  std::thread rx_thread_;

  //  Connectivity Manager object for sending status signals
  AdkMessageService *message_service_;

  // Config object
  std::unique_ptr<Config> coex_config_;

  // BT control object for invoking AFH channel map calls
  std::shared_ptr<adk::connectivity::bluetooth::BTControl> bt_control_;

  //  coex_control message queue
  MessageQueue<ConnectivityMessage*> coex_queue_;

  // Current AFH map
  // Initialising with all 0s as this is an invalid value for setting AFH map
  // therefore first comparison won't block valid afh map from being applied.
  // See ValidateBTChannelCount(...) for valid map conditions.
  uint8_t current_afhMap_[AFH_MAP_SIZE] = { 0 };

  //  Coex control receiver thread
  void CoexControlThread(std::shared_ptr<adk::connectivity::bluetooth::BTControl> bt_control, Afh_Map &map);

  // Generate the map for BT bad channel
  void CalculateBTbadChannelMap(int channelFrequency, int bandwidthMhzPerChannel,
                                uint8_t afhMap[], int startFreq, int endFreq);

  // Apply existing AFH setting on new AFH map (due to WiFi\ZigBee event)
  void UpdateMapWithSetAfhMap(Afh_Map &map);

  // Based on WiFi\ZigBee channel set bad channels for BT
  void SetCoexBTAFHMap(uint8_t afhMap[]);

  // Check BT channels status
  bool ValidateBTChannelCount(uint8_t afhMap[]);

  // Check if BT channels have changed
  bool HasBTAFHMapChanged(uint8_t afhMap[]);

  int channelFrequency;
  // Wi-Fi default BT Channel Avoidance Width Mhz
  int wifi_channel_avoidance_bandwidth = BT_CHANNEL_AVOIDANCE_WIFI_DEFAULT_BANDWIDTH;
  //ZigBee default BT Channel Avoidance Width Mhz
  int zigbee_channel_avoidance_bandwidth = BT_CHANNEL_AVOIDANCE_ZIGBEE_DEFAULT_BANDWIDTH;
};


//  Coex Control service
CoexControl::CoexControl(
  AdkMessageService *message_service,
  std::shared_ptr<adk::connectivity::bluetooth::BTControl> bt_control)
  : data_(new Private(message_service, bt_control)) {
  ADK_LOG_DEBUG("CoexControl::CoexControl Started()");
}

CoexControl::~CoexControl() {
  if (data_->rx_thread_.joinable()) {
    ADK_LOG_ERROR("CoexControl::Destructor called before stopping RX thread");
    Stop();
   }

  // delete all the pending events in the coex message queue
  while (data_->coex_queue_.size()){
    auto event =  data_->coex_queue_.remove();
    delete event;
  }

  ADK_LOG_DEBUG("CoexControl::CoexControl Ended()");
}

// Start the coex control
bool CoexControl::Init() {

  ADK_LOG_DEBUG("CoexControl::Init()");

  data_->coex_config_ =  adk::config::Config::Create(CONFIG_PATH_CONNECTIVITY_COEX);
  if (data_->coex_config_ == nullptr) {
    ADK_LOG_ERROR("CoexControl::Failed to open db file: %s ",
                  CONFIG_PATH_CONNECTIVITY_COEX);
    return false;
  }

  // allow all freq (set all channels to good)
  memset(map.wifi_afhMap, 0xff, sizeof(map.wifi_afhMap));
  memset(map.zigbee_afhMap, 0xff, sizeof(map.zigbee_afhMap));
  memset(map.afhMap, 0xff, sizeof(map.afhMap));

  //Subscribe to the relevant Wi-Fi/BT/ZigBee ADK Messages
  if (data_->message_service_ != nullptr) {
    AdkMessage::AdkMsgCase MessageSubscriptionTable[] =
      {
        AdkMessage::kConnectivityWifiConnected,
        AdkMessage::kConnectivityWifiDisabled,
        AdkMessage::kConnectivityZigbeeNetworkFormed,
        AdkMessage::kConnectivityZigbeeDisabled,
        AdkMessage::kConnectivityBtEnabled
      };

    for (auto const& Message_handler : MessageSubscriptionTable) {
      data_->message_service_->Subscribe(Message_handler,
                                       [this, Message_handler](adk::msg::AdkMessage& adk_message) {
                                         data_->coex_queue_.add(new ConnectivityAdkMessage(adk_message));
                                       });
    }
  } else {
    ADK_LOG_ERROR("coex-control::null adk_message_service");
    return false;
  }

  //  Start Coex Control listener thread
  data_->rx_thread_ = std::thread([this]() { data_->CoexControlThread(data_->bt_control_, map); });
  return true;
}

void CoexControl::Stop() {
  // Send the exit command to RX thread
  ConnectivityMessage *event = new ConnectivityMessage(ConnectivityMessage::ConnectivityMessage::COEX_EXIT);
  data_->coex_queue_.add(event);

  // Wait for thread to exit
  if (data_->rx_thread_.joinable()) {
     data_->rx_thread_.join();
  }
}

void CoexControl::Private::CoexControlThread(std::shared_ptr<adk::connectivity::bluetooth::BTControl> bt_control, Afh_Map &map) {
  ADK_LOG_INFO("CoexControl::CoexControlThread()");

  bool running = true;

  // Read from config file
  coex_config_->Read(&wifi_channel_avoidance_bandwidth,
     adk::Connectivity::keys::coex::kBtCoexWifiChannelAvoidance);

  //Read the config file
  coex_config_->Read(&zigbee_channel_avoidance_bandwidth,
      adk::Connectivity::keys::coex::kBtCoexZigbeeChannelAvoidance);

  // Wait for the Wi-Fi\ZigBee messages in the MessageQueue
  while (running) {
    // Get the input Wi-Fi\ZigBee control commands from the connectivity queue
    ConnectivityMessage* received_message = coex_queue_.remove();

    ADK_LOG_INFO("CoexControl::command received: %d", received_message->message_id);

    switch (received_message->message_id) {
      // Exit command from connectivity manager (internal)
      case ConnectivityMessage::ConnectivityMessage::COEX_EXIT: {
        ADK_LOG_DEBUG("CoexControl::Exit command");
        running = false;
        break;
      }

      case ConnectivityMessage::ConnectivityMessageID::ADK_IPC_MESSAGE: {
        // ADK-IPC commands
        adk::msg::AdkMessage adk_message = (dynamic_cast<ConnectivityAdkMessage*>(received_message))->adk_message;

        switch (adk_message.adk_msg_case()) {
          // BT enabled indication
          case AdkMessage::kConnectivityBtEnabled: {
            if (adk_message.connectivity_bt_enabled().status() == "success") {
              // On BT enabled set the existing AFH map
              SetCoexBTAFHMap(map.afhMap);
            }
            break;
          }

          // Wi-Fi STA connected
          case AdkMessage::kConnectivityWifiConnected: {
            memset(map.wifi_afhMap, 0xff, sizeof(map.wifi_afhMap));
            // Get the connected channel frequency
            if (adk_message.connectivity_wifi_connected().has_freq() &&
                  adk_message.connectivity_wifi_connected().status() == "success") {
              ADK_LOG_DEBUG("CoexControl:: WiFi STA connected");
              channelFrequency = adk_message.connectivity_wifi_connected().freq();
              if (channelFrequency >= WIFI_START_FREQ && channelFrequency <= WIFI_END_FREQ) {
                // Clear any previous AFH map
                UpdateMapWithSetAfhMap(map);
                // Calculated AFH map based on latest connection
                CalculateBTbadChannelMap(channelFrequency, wifi_channel_avoidance_bandwidth,
                                     map.wifi_afhMap, WIFI_START_FREQ, WIFI_END_FREQ);
              } else {
                ADK_LOG_ERROR( "CoexControl::WiFi is connected on 5GHz, no coex required");
              }
            } else {
              ADK_LOG_DEBUG( "CoexControl::WiFi STA disconnected");
            }
            UpdateMapWithSetAfhMap(map);
            SetCoexBTAFHMap(map.afhMap);
            break;
          }

          // WiFi disabled - No coex
          case AdkMessage::kConnectivityWifiDisabled: {
            ADK_LOG_DEBUG("CoexControl:: WiFi Disabled");
            if (adk_message.connectivity_wifi_disabled()
                    .status() == "success") {
              // Free all the BT channels blocked by WiFi coex
              memset(map.wifi_afhMap, 0xff, sizeof(map.wifi_afhMap));
              UpdateMapWithSetAfhMap(map);
              SetCoexBTAFHMap(map.afhMap);
            }
            break;
          }

          //  ZigBee network formed indication
          case AdkMessage::kConnectivityZigbeeNetworkFormed: {
            memset(map.zigbee_afhMap, 0xff, sizeof(map.zigbee_afhMap));
            // ZigBee has total of 16 channels from channel-11 to channel-26 for 2.4GHz
            // ZigBee start (2405MHz) and end (2480MHz) frequency
            // For every next channel frequency goes up by 5 MHz

            // Get the connected channel frequency
            if (adk_message.connectivity_zigbee_network_formed().has_channel() &&
                adk_message.connectivity_zigbee_network_formed().status()) {
              ADK_LOG_DEBUG("CoexControl:: ZigBee network formed has_channel");
              int channel = adk_message.connectivity_zigbee_network_formed().channel();

              if (channel >= ZIGBEE_START_CHANNEL || channel <= ZIGBEE_END_CHANNEL) {
                // Calculate ZigBee freq based on connected channel
                channelFrequency = (channel - ZIGBEE_START_CHANNEL) * ZIGBEE_FREQ_GAP + ZIGBEE_START_FREQ;

                // Clear any previous AFH mapping
                UpdateMapWithSetAfhMap(map);
                // Block BT bad channels
                CalculateBTbadChannelMap(channelFrequency, zigbee_channel_avoidance_bandwidth,
                                         map.zigbee_afhMap, ZIGBEE_START_FREQ, ZIGBEE_END_FREQ);
              } else {
                ADK_LOG_ERROR( "CoexControl::Not valid 2.4GHz ZigBee channel");
              }
            } else {
              ADK_LOG_ERROR( "CoexControl::ZigBee network formation failed or message doesn't have channel information");
            }
            UpdateMapWithSetAfhMap(map);
            SetCoexBTAFHMap(map.afhMap);
            break;
          }

          // ZigBee disconnected indication - no coex
          case AdkMessage::kConnectivityZigbeeDisabled: {
            if (adk_message.connectivity_zigbee_disabled().status()) {
              // Free all the BT channels blocked by ZigBee coex
              memset(map.zigbee_afhMap, 0xff, sizeof(map.zigbee_afhMap));
              UpdateMapWithSetAfhMap(map);
              SetCoexBTAFHMap(map.afhMap);
            }
            break;
          }

          default: {
            ADK_LOG_ERROR("CoexControl::ADK-IPC not yet supported: %d", adk_message.adk_msg_case());
            break;
          }
        } // switch for adk-message-id
        break;
      }
      default: {
        ADK_LOG_ERROR("CoexControl::COEX message not yet supported: %d", received_message->message_id);
        break;
      }
    } // switch for coex message id

    delete(received_message);

  }  // end of while loop
}

//Send the bad channel map to BT-Control
void CoexControl::Private::SetCoexBTAFHMap(uint8_t afhMap[]) {
  std::string str;
  std::string coex_afhMap;

  // Only update when map has been changed
  if (HasBTAFHMapChanged(afhMap)) {
    if (ValidateBTChannelCount(afhMap)) {
      for (int index=0; index<=AFH_MAP_SIZE-1; index++) {
        str = std::to_string(afhMap[index]);
        coex_afhMap += str  + ',';
      }
      ADK_LOG_DEBUG("CoexControl::SetCoexBTAFHMap value: %s", coex_afhMap.c_str());
      bt_control_->SetBTAFHMap(coex_afhMap);
    }
  }
}

//Calculate the BT bad channel map based on WiFi\ZigBee channel
void CoexControl::Private::CalculateBTbadChannelMap(int channelFrequency, int bandwidthMhzPerChannel, uint8_t afhMap[],
                                   int startFreq, int endFreq) {
  ADK_LOG_DEBUG("CoexControl::CalculateBTbadChannelMap");
  int halfBandwidth = (bandwidthMhzPerChannel + 1) / 2;
  if (channelFrequency && (channelFrequency >= (startFreq)) && (channelFrequency <= (endFreq))) {
    if ((channelFrequency == startFreq) || (channelFrequency == endFreq)) {
      if (startFreq == WIFI_START_FREQ && endFreq == WIFI_END_FREQ){
        halfBandwidth += 10;
      } else if (startFreq == ZIGBEE_START_FREQ && endFreq == ZIGBEE_END_FREQ) {
        halfBandwidth += 5;
      }
    }
    int minFreq = (channelFrequency) - halfBandwidth;
    int maxFreq = (channelFrequency) + halfBandwidth;

    // BT range 2.400-2.4835GHz each 1MHz wide
    // f(MHz) = 2402+k; k =[0..78]
    // afhMap[0] contain least significant byte
    for (int i = 0; i < AFH_MAP_SIZE; i++) {
      uint8_t afhByte = 0xff; // default all valid
      for (int j = 0; j < 8; j++) {
        int testFreq = 2402 + (i * 8) + j;
        if ((testFreq >= minFreq) && (testFreq <= maxFreq)) {
          // zero out this freq
          afhByte &= (~((uint8_t) (1 << j)));
        }
      }
      afhMap[i] &= afhByte;
    }
  }
  ADK_LOG_DEBUG("CoexControl::CalculateBTbadChannelMap AFH map updated with BT bad channels");
}

// Apply existing AFH setting on new AFH map (due to WiFi\ZigBee event)
// Generate the final bad channel map
void CoexControl::Private::UpdateMapWithSetAfhMap(Afh_Map &map) {

  ADK_LOG_DEBUG("CoexControl::UpdateMapWithSetAfhMap");
  for (int i = 0; i < AFH_MAP_SIZE; i++) {
    // ADK_LOG_DEBUG("wifi_afhMap   value: %d -> %d", i+1, map.wifi_afhMap[i]);
    // ADK_LOG_DEBUG("zigbee_afhMap value: %d -> %d", i+1, map.zigbee_afhMap[i]);
    // zero out already bad freq
    map.afhMap[i] = map.wifi_afhMap[i] & map.zigbee_afhMap[i];
  }
}

// Check BT channels status
// Atleast 20 channel should be available for BT
bool CoexControl::Private::ValidateBTChannelCount(uint8_t afhMap[]) {

  int available_channel_count = 0;
  bool status = true;
  uint8_t bitCount_afhMap;

  // Check atleast 20 channels are free for BT
  // In case of less than 20 good channels
  // AFH Mapping will be ignored
  for (int i = 0; i< AFH_MAP_SIZE; i++) {
    bitCount_afhMap = afhMap[i];
    while (bitCount_afhMap) {
      available_channel_count += bitCount_afhMap & 1;
      bitCount_afhMap >>= 1;
    }
  }
  // Only 79 BT channels, ignore 80th channel count if set to 1 (8th bit of afhMap[AFH_MAP_SIZE-1])
  if (afhMap[AFH_MAP_SIZE-1] & 0x80) {
    available_channel_count -= 1;
  }
  ADK_LOG_DEBUG("CoexControl::available_channel_count for BT %d", available_channel_count);
  if (available_channel_count < MIN_AVAILABLE_BT_CHANNEL) {
    status = false;
  }
  return(status);
}

// Check that AFH map has changed since it was last called
bool CoexControl::Private::HasBTAFHMapChanged(uint8_t afhMap[]) {

  bool map_has_changed = (memcmp(afhMap, current_afhMap_, AFH_MAP_SIZE) != 0);

  if (map_has_changed) {
    memcpy(current_afhMap_, afhMap, AFH_MAP_SIZE);
  }

  return map_has_changed;
}

} //  namespace coex
} //  namespace connectivity
} //  namespace adk
