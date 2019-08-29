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

#include "ledconfig.h"
#include "config-keys.h"
#include "led.h"

#include <errno.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <deque>
#include <fstream>
#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>

#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDOUT
#define ADK_LOG_LEVEL adk_log_level::INFO
#include "adk/log.h"

using adk::config::Config;

namespace adk {
namespace led {
// Path to database file containing configuration (provided by cmake)
const char kConfigDatabaseFilePath[] = LED_CONFIG_FILENAME;

LedConfig::LedConfig() {}

static bool ValidateRGB(std::string rgb) {
  if (rgb.c_str()[0] != '#') {
    return false;
  }
  for (int i = 1; i < 7; i++) {
    if (!isxdigit(rgb.c_str()[i])) {
      return false;
    }
  }
  return true;
}

static const std::unordered_map<std::string, int> pattern_type_string_to_case{
    {"basic", LedConfig::basic},
    {"pulse", LedConfig::pulse},
    {"trail", LedConfig::trail},
    {"direction", LedConfig::direction},
    {"reverse", LedConfig::reverse},
    {"percent", LedConfig::percent},
    {"wave", LedConfig::wave},
    {"quad", LedConfig::quad},
    {"static", LedConfig::stat}};

std::shared_ptr<LedPattern>
LedConfig::CreateBasicPattern(std::unique_ptr<Config> &led_config,
                              int pattern_index) {
  int on, off, delay, repeat, group;
  bool success;
  bool use_rgb;
  std::string col;

  // Load in the RGB values for "on" and "off". If the RGB values do
  // not exist in the database, or they are invalid, and the LEDs
  // in the Basic Pattern group are RGB LEDs, then the default i
  // on means 'white', #FFFFFF and off means 'black', #000000
  use_rgb = led_config->Read(&col, pattern_index, keys::kBasicPattern,
                             keys::kOnRgb) &&
            ValidateRGB(col);
  RGB on_rgb(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
               std::strtol(col.substr(3, 2).c_str(), NULL, 16),
               std::strtol(col.substr(5, 2).c_str(), NULL, 16));
  use_rgb &= led_config->Read(&col, pattern_index, keys::kBasicPattern,
                                 keys::kOffRgb) &&
                  ValidateRGB(col);
  RGB off_rgb(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
             std::strtol(col.substr(3, 2).c_str(), NULL, 16),
             std::strtol(col.substr(5, 2).c_str(), NULL, 16));
  // Now read in the mandatory configuration keys for this pattern
  success = led_config->Read(&on, pattern_index, keys::kBasicPattern,
                             keys::kOnTime) &&
            led_config->Read(&off, pattern_index, keys::kBasicPattern,
                             keys::kOffTime) &&
            led_config->Read(&delay, pattern_index, keys::kBasicPattern,
                             keys::kDelay) &&
            led_config->Read(&repeat, pattern_index, keys::kBasicPattern,
                             keys::kRepeat) &&
            led_config->Read(&group, pattern_index, keys::kBasicPattern,
                             keys::kPatternGroup);
  int priority = 0;
  if (success) {
    std::shared_ptr<LedPattern> qpattern;
    if (use_rgb) {
        ADK_LOG_INFO("Basic LED pattern with RGB %d: on %d off %d repeat %d delay %d group %d, priority %d",
                     pattern_index, on, off, repeat, delay, group, priority);
         qpattern = std::make_shared<BasicLEDPattern>(
            on, off, delay, repeat,
            on_rgb, off_rgb,
            function_list_[group], priority);
    } else {
        ADK_LOG_INFO("Basic LED pattern %d: on %d off %d repeat %d delay %d group %d, priority %d",
                     pattern_index, on, off, repeat, delay, group, priority);
        qpattern = std::make_shared<BasicLEDPattern>(
            on, off, delay, repeat, function_list_[group], priority);
    }
    return qpattern;
  } else {
    ADK_LOG_INFO("Could not create basic pattern %d, missing key.",
                 pattern_index);
    return nullptr;
  }
}

std::shared_ptr<LedPattern>
LedConfig::CreatePulsePattern(std::unique_ptr<Config> &led_config,
                              int pattern_index) {
  std::string col;
  int hold1, hold2, trans1, trans2, repeat, group, priority;
  bool success;
  success = led_config->Read(&col, pattern_index, keys::kPulsePattern,
                             keys::kFirstRgb) &&
            ValidateRGB(col);
  RGB rgb1(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
           std::strtol(col.substr(3, 2).c_str(), NULL, 16),
           std::strtol(col.substr(5, 2).c_str(), NULL, 16));

  success &= led_config->Read(&col, pattern_index, keys::kPulsePattern,
                             keys::kSecondRgb) &&
            ValidateRGB(col);
  RGB rgb2(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
           std::strtol(col.substr(3, 2).c_str(), NULL, 16),
           std::strtol(col.substr(5, 2).c_str(), NULL, 16));

  success &= led_config->Read(&col, pattern_index, keys::kPulsePattern,
                             keys::kFinalRgb) &&
            ValidateRGB(col);
  RGB final_rgb(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
           std::strtol(col.substr(3, 2).c_str(), NULL, 16),
           std::strtol(col.substr(5, 2).c_str(), NULL, 16));

  success &= led_config->Read(&hold1, pattern_index, keys::kPulsePattern,
                             keys::kFirstHoldTime) &&
            led_config->Read(&trans1, pattern_index, keys::kPulsePattern,
                             keys::kFirstTransitionTime) &&
            led_config->Read(&hold2, pattern_index, keys::kPulsePattern,
                             keys::kSecondHoldTime) &&
            led_config->Read(&trans2, pattern_index, keys::kPulsePattern,
                             keys::kSecondTransitionTime) &&
            led_config->Read(&group, pattern_index, keys::kPulsePattern,
                              keys::kPatternGroup) &&
            led_config->Read(&repeat, pattern_index, keys::kPulsePattern,
                               keys::kRepeat);
  priority = 0;

  if (success) {
    ADK_LOG_INFO(
        "Pulse Pattern %d, hold1 %d, trans1 %d, hold2 %d, trans2 %d, group %d, priority %d",
        pattern_index, hold1, trans1, hold2, trans2, group, priority);
    std::shared_ptr<LedPattern> qpattern = std::make_shared<PulseLEDPattern>(
        rgb1, rgb2, hold1, trans1, hold2, trans2, repeat, final_rgb, 
        function_list_[group], priority);
    return qpattern;
  } else {
    ADK_LOG_INFO("Could not create Pulse Pattern %d, missing key.",
                 pattern_index);
    return nullptr;
  }
}

std::shared_ptr<LedPattern>
LedConfig::CreateTrailPattern(std::unique_ptr<Config> &led_config,
                              int pattern_index) {
  std::string col;
  double head_size, body_size, rps;
  int angle, group, repeat, priority;
  bool grows;
  bool success;
  success = led_config->Read(&col, pattern_index, keys::kTrailPattern,
                             keys::kHeadRgb) &&
            ValidateRGB(col);
  RGB rgb1(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
           std::strtol(col.substr(3, 2).c_str(), NULL, 16),
           std::strtol(col.substr(5, 2).c_str(), NULL, 16));

  success &= led_config->Read(&col, pattern_index, keys::kTrailPattern,
                             keys::kBodyRgb) &&
            ValidateRGB(col);
  RGB rgb2(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
           std::strtol(col.substr(3, 2).c_str(), NULL, 16),
           std::strtol(col.substr(5, 2).c_str(), NULL, 16));

  success &= led_config->Read(&col, pattern_index, keys::kTrailPattern,
                             keys::kBackgroundRgb) &&
            ValidateRGB(col);
  RGB rgb3(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
           std::strtol(col.substr(3, 2).c_str(), NULL, 16),
           std::strtol(col.substr(5, 2).c_str(), NULL, 16));

  success &= led_config->Read(&col, pattern_index, keys::kTrailPattern,
                             keys::kFinalRgb) &&
            ValidateRGB(col);
  RGB final_rgb(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
           std::strtol(col.substr(3, 2).c_str(), NULL, 16),
           std::strtol(col.substr(5, 2).c_str(), NULL, 16));

  success &=
      led_config->Read(&head_size, pattern_index, keys::kTrailPattern,
                       keys::kHeadSize) &&
      led_config->Read(&body_size, pattern_index, keys::kTrailPattern,
                       keys::kBodySize) &&
      led_config->Read(&angle, pattern_index, keys::kTrailPattern,
                       keys::kInitialAngle) &&
      led_config->Read(&rps, pattern_index, keys::kTrailPattern, keys::kRps) &&
      led_config->Read(&grows, pattern_index, keys::kTrailPattern,
                       keys::kBodyGrows) &&
       led_config->Read(&repeat, pattern_index, keys::kTrailPattern,
                      keys::kRepeat) &&
      led_config->Read(&group, pattern_index, keys::kTrailPattern,
                  keys::kPatternGroup);
  priority = 0;

  if (success) {
    ADK_LOG_INFO("Trail Pattern %d: Head %f, Body %f, Init angle %d, rps %f, "
                 "repeat %d grows? %s, group %d, priority %d",
                 pattern_index, head_size, body_size, angle, rps,
                 repeat,
                 grows ? "yes" : "no", group, priority);

    std::shared_ptr<LedPattern> qpattern = std::make_shared<TrailLEDPattern>(
        rgb1, rgb2, rgb3, head_size, body_size, angle, rps, grows,
        repeat, final_rgb,
        function_list_[group], priority);
    return qpattern;
  } else {
    ADK_LOG_INFO("Could not create Trail Pattern %d, missing key.",
                 pattern_index);
    return nullptr;
  }
}

std::shared_ptr<LedPattern>
LedConfig::CreateDirectionPattern(std::unique_ptr<Config> &led_config,
                                  int pattern_index) {
  std::string col;
  double head_size, body_size, rps;
  int group, offset_angle = 0, priority;
  bool grows;
  bool success;
  success = led_config->Read(&col, pattern_index, keys::kDirectionPattern,
                             keys::kHeadRgb) &&
            ValidateRGB(col);
  RGB rgb1(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
           std::strtol(col.substr(3, 2).c_str(), NULL, 16),
           std::strtol(col.substr(5, 2).c_str(), NULL, 16));

  success = led_config->Read(&col, pattern_index, keys::kDirectionPattern,
                             keys::kBodyRgb) &&
            ValidateRGB(col);
  RGB rgb2(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
           std::strtol(col.substr(3, 2).c_str(), NULL, 16),
           std::strtol(col.substr(5, 2).c_str(), NULL, 16));

  success = led_config->Read(&col, pattern_index, keys::kDirectionPattern,
                             keys::kBackgroundRgb) &&
            ValidateRGB(col);
  RGB rgb3(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
           std::strtol(col.substr(3, 2).c_str(), NULL, 16),
           std::strtol(col.substr(5, 2).c_str(), NULL, 16));

  success = led_config->Read(&head_size, pattern_index, keys::kDirectionPattern,
                             keys::kHeadSize) &&
            led_config->Read(&body_size, pattern_index, keys::kDirectionPattern,
                             keys::kBodySize) &&
            led_config->Read(&grows, pattern_index, keys::kDirectionPattern,
                       keys::kBodyGrows) &&
            led_config->Read(&rps, pattern_index, keys::kDirectionPattern,
                             keys::kRps) &&
            led_config->Read(&group, pattern_index, keys::kDirectionPattern,
                             keys::kPatternGroup);
  // Read optional parameters
  led_config->Read(&offset_angle, pattern_index, keys::kDirectionPattern,
                   keys::kOffsetAngle);
  priority = 0;

  if (success) {
    ADK_LOG_INFO("Direction Pattern %d: Head %f, Body %f, grows %d, rps %f, offset %d, group %d, priority %d",
                 pattern_index, head_size, body_size, grows, rps, offset_angle, group, priority);
    std::shared_ptr<LedPattern> qpattern =
        std::make_shared<DirectionLEDPattern>(
            rgb1, rgb2, rgb3, head_size, body_size, grows, rps,
            offset_angle, function_list_[group], priority);
    return qpattern;

  } else {
    ADK_LOG_INFO("Could not create Direction Pattern %i; missing key.",
                 pattern_index);
  }
  return nullptr;
}

std::shared_ptr<LedPattern>
LedConfig::CreateReverseDirectionPattern(std::unique_ptr<Config> &led_config,
                                  int pattern_index) {
  std::string col;
  double head_size, body_size, rps;
  int group, offset_angle = 0, priority;
  bool success;
  success = led_config->Read(&col, pattern_index, keys::kReverseDirectionPattern,
                             keys::kHeadRgb) &&
            ValidateRGB(col);
  if (!success) {
      ADK_LOG_INFO("Could not read kReverseDirectionPattern HeadRgb ");
      return nullptr;
  }
  RGB rgb1(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
           std::strtol(col.substr(3, 2).c_str(), NULL, 16),
           std::strtol(col.substr(5, 2).c_str(), NULL, 16));

  success = led_config->Read(&col, pattern_index, keys::kReverseDirectionPattern,
                             keys::kBodyRgb) &&
            ValidateRGB(col);
  if (!success) {
      ADK_LOG_INFO("Could not read kReverseDirectionPattern BodyRgb ");
      return nullptr;
  }
  RGB rgb2(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
           std::strtol(col.substr(3, 2).c_str(), NULL, 16),
           std::strtol(col.substr(5, 2).c_str(), NULL, 16));

  success = led_config->Read(&col, pattern_index, keys::kReverseDirectionPattern,
                             keys::kBackgroundRgb) &&
            ValidateRGB(col);
  if (!success) {
      ADK_LOG_INFO("Could not read kReverseDirectionPattern BackgroundRgb ");
      return nullptr;
  }
  RGB rgb3(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
           std::strtol(col.substr(3, 2).c_str(), NULL, 16),
           std::strtol(col.substr(5, 2).c_str(), NULL, 16));

  success = led_config->Read(&head_size, pattern_index, keys::kReverseDirectionPattern,
                             keys::kHeadSize) &&
            led_config->Read(&body_size, pattern_index, keys::kReverseDirectionPattern,
                             keys::kBodySize) &&
            led_config->Read(&rps, pattern_index, keys::kReverseDirectionPattern,
                             keys::kRps) &&
            led_config->Read(&group, pattern_index, keys::kReverseDirectionPattern,
                             keys::kPatternGroup);
  // Read optional parameters
  led_config->Read(&offset_angle, pattern_index, keys::kReverseDirectionPattern,
                   keys::kOffsetAngle);
  priority = 0;

  if (success) {
    ADK_LOG_INFO("Reverse Pattern %d: Head %f, Body %f, rps %f, offset %d, group %d, priority %d",
                 pattern_index, head_size, body_size, rps, offset_angle, group, priority);
    std::shared_ptr<LedPattern> qpattern =
        std::make_shared<ReverseDirectionLEDPattern>(
            rgb1, rgb2, rgb3, head_size, body_size, rps, offset_angle, 
            function_list_[group], priority);
    return qpattern;

  } else {
    ADK_LOG_INFO("Could not create Reverse Direction Pattern %i; missing key.",
                 pattern_index);
  }
  return nullptr;
}

std::shared_ptr<LedPattern>
LedConfig::CreatePercentPattern(std::unique_ptr<Config> &led_config,
                              int pattern_index) {
  std::string col;
  int angle, group, timeout, clockwise, priority;
  bool success;
  success = led_config->Read(&col, pattern_index, keys::kPercentPattern,
                             keys::kHeadRgb) &&
            ValidateRGB(col);
  RGB rgb1(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
           std::strtol(col.substr(3, 2).c_str(), NULL, 16),
           std::strtol(col.substr(5, 2).c_str(), NULL, 16));

  success &= led_config->Read(&col, pattern_index, keys::kPercentPattern,
                             keys::kBodyRgb) &&
            ValidateRGB(col);
  RGB rgb2(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
           std::strtol(col.substr(3, 2).c_str(), NULL, 16),
           std::strtol(col.substr(5, 2).c_str(), NULL, 16));

  success &= led_config->Read(&col, pattern_index, keys::kPercentPattern,
                             keys::kFinalRgb) &&
            ValidateRGB(col);
  RGB final_rgb(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
           std::strtol(col.substr(3, 2).c_str(), NULL, 16),
           std::strtol(col.substr(5, 2).c_str(), NULL, 16));

  success &=
      led_config->Read(&angle, pattern_index, keys::kPercentPattern,
                       keys::kInitialAngle) &&
       led_config->Read(&timeout, pattern_index, keys::kPercentPattern,
                      keys::kTimeout) &&
       led_config->Read(&clockwise, pattern_index, keys::kPercentPattern,
                      keys::kDirection) &&
      led_config->Read(&group, pattern_index, keys::kPercentPattern,
                  keys::kPatternGroup);
  priority = 1;  // For now percent patterns are always higher priority than the others

  if (success) {
    ADK_LOG_INFO("Percent Pattern %d: Init angle %d, "
                 "repeat %d , group %d, priority %d",
                 pattern_index, angle,
                 timeout, group, priority);

    std::shared_ptr<LedPattern> qpattern = std::make_shared<PercentLEDPattern>(
        rgb1, rgb2, angle,
        timeout, clockwise==1, final_rgb,
        function_list_[group], priority);

    return qpattern;
  } else {
    ADK_LOG_INFO("Could not create Percent Pattern %d, missing key.",
                 pattern_index);
    return nullptr;
  }
}

std::shared_ptr<LedPattern>
LedConfig::CreateWavePattern(std::unique_ptr<Config> &led_config,
                              int pattern_index) {
  bool success;
  std::string col;
  double peak_space, rps;
  int initial_angle, timeout, group, priority;

  // Load in the RGB values for "on" and "off". If the RGB values do
  // not exist in the database, or they are invalid, and the LEDs
  // in the Basic Pattern group are RGB LEDs, then the default i
  // on means 'white', #FFFFFF and off means 'black', #000000
  led_config->Read(&col, pattern_index, keys::kWavePattern,
                                 keys::kFirstRgb) &&
                ValidateRGB(col);
  RGB first_rgb(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
               std::strtol(col.substr(3, 2).c_str(), NULL, 16),
               std::strtol(col.substr(5, 2).c_str(), NULL, 16));
  led_config->Read(&col, pattern_index, keys::kWavePattern,
                                 keys::kSecondRgb) &&
                ValidateRGB(col);
  RGB second_rgb(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
           std::strtol(col.substr(3, 2).c_str(), NULL, 16),
           std::strtol(col.substr(5, 2).c_str(), NULL, 16));
  led_config->Read(&col, pattern_index, keys::kWavePattern,
                                 keys::kFinalRgb) &&
                ValidateRGB(col);
  RGB final_rgb(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
               std::strtol(col.substr(3, 2).c_str(), NULL, 16),
               std::strtol(col.substr(5, 2).c_str(), NULL, 16));

  // Now read in the mandatory configuration keys for this pattern
  success = led_config->Read(&peak_space, pattern_index, keys::kWavePattern,
                             keys::kPeakSpacing) &&
            led_config->Read(&rps, pattern_index, keys::kWavePattern,
                             keys::kRps) &&
            led_config->Read(&initial_angle, pattern_index, keys::kWavePattern,
                             keys::kInitialAngle)  &&
             led_config->Read(&timeout, pattern_index, keys::kWavePattern,
                              keys::kTimeout)  &&
             led_config->Read(&group, pattern_index, keys::kWavePattern,
                              keys::kPatternGroup);
  priority = 0;
  if (success) {
    std::shared_ptr<LedPattern> qpattern;
    ADK_LOG_INFO("Wave LED pattern %d with peak space %f speed %f angle %f group %d, priority %d",
                 pattern_index, peak_space, rps, initial_angle, group, priority);
     qpattern = std::make_shared<WaveLEDPattern>(
        first_rgb, second_rgb, final_rgb, peak_space, rps, initial_angle, timeout,
        function_list_[group], priority);
    return qpattern;
  } else {
    ADK_LOG_INFO("Could not create wave pattern %d, missing key.",
                 pattern_index);
    return nullptr;
  }
}

std::shared_ptr<LedPattern>
LedConfig::CreateQuadPattern(std::unique_ptr<Config> &led_config,
                              int pattern_index) {
  bool success;
  std::string col;
  double head_size, rps;
  int second_offset;
  int repetitions, group, priority;

  // Load in the RGB values for the first, second and back colours.
  success = led_config->Read(&col, pattern_index, keys::kQuadPattern,
                                 keys::kFirstRgb) &&
                ValidateRGB(col);
  RGB first_rgb(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
               std::strtol(col.substr(3, 2).c_str(), NULL, 16),
               std::strtol(col.substr(5, 2).c_str(), NULL, 16));
  success &= led_config->Read(&col, pattern_index, keys::kQuadPattern,
                                 keys::kSecondRgb) &&
                ValidateRGB(col);
  RGB second_rgb(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
           std::strtol(col.substr(3, 2).c_str(), NULL, 16),
           std::strtol(col.substr(5, 2).c_str(), NULL, 16));
  success &= led_config->Read(&col, pattern_index, keys::kQuadPattern,
                                 keys::kBackgroundRgb) &&
                ValidateRGB(col);
  RGB back_rgb(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
               std::strtol(col.substr(3, 2).c_str(), NULL, 16),
               std::strtol(col.substr(5, 2).c_str(), NULL, 16));

  // Now read in the mandatory configuration keys for this pattern
  success &= led_config->Read(&head_size, pattern_index, keys::kQuadPattern,
                             keys::kHeadSize) &&
            led_config->Read(&rps, pattern_index, keys::kQuadPattern,
                             keys::kRps) &&
            led_config->Read(&second_offset, pattern_index, keys::kQuadPattern,
                             keys::kSecondOffset)  &&
             led_config->Read(&repetitions, pattern_index, keys::kQuadPattern,
                              keys::kRepeat)  &&
             led_config->Read(&group, pattern_index, keys::kQuadPattern,
                              keys::kPatternGroup);
   priority = 0;
   if (success) {
    std::shared_ptr<LedPattern> qpattern;
    ADK_LOG_INFO("Quad LED pattern %d with head_size %f speed %f second_offset %d group %d, priority %d",
                 pattern_index, head_size, rps, second_offset, group, priority);
     qpattern = std::make_shared<QuadLEDPattern>(first_rgb, second_rgb, back_rgb,
                     head_size, second_offset, rps,
                     repetitions, function_list_[group], priority);
    return qpattern;
  } else {
    ADK_LOG_INFO("Could not create quad pattern %d, missing key.",
                 pattern_index);
    return nullptr;
  }
}

std::shared_ptr<LedPattern>
LedConfig::CreateStaticPattern(std::unique_ptr<Config> &led_config,
                               int pattern_index) {
  bool success = true;
  std::string col;
  int group, priority;
  // Load in the RGB values for "on" and "off". If the RGB values do
  // not exist in the database, or they are invalid, and the LEDs
  // in the Basic Pattern group are RGB LEDs, then the default i
  // on means 'white', #FFFFFF and off means 'black', #000000
  success = led_config->Read(&col, pattern_index, keys::kStaticPattern,
                    keys::kOnRgb) &&
                  ValidateRGB(col);
  if (success) {
    RGB rgb(std::strtol(col.substr(1, 2).c_str(), NULL, 16),
             std::strtol(col.substr(3, 2).c_str(), NULL, 16),
             std::strtol(col.substr(5, 2).c_str(), NULL, 16));
    success = ValidateRGB(col);

    priority = 0;
    if (success) {
      success = led_config->Read(&group, pattern_index, keys::kStaticPattern,
                         keys::kPatternGroup);
    }
    if (success) {
      std::shared_ptr<LedPattern> spattern;
      ADK_LOG_INFO("Static LED pattern with RGB %d: group %d",
                 pattern_index, rgb, group);
      spattern = std::make_shared<StaticLEDPattern>(
              rgb,
              function_list_[group], priority);
      return spattern;
    } else {
      ADK_LOG_INFO("Could not create static pattern %d, missing key.",
                 pattern_index);
      return nullptr;
    }
  }
  return nullptr;
}

std::unique_ptr<LedConfig> LedConfig::Create() {
  ADK_LOG_INFO("Loading LED config database from %s", LED_CONFIG_FILENAME);
  std::unique_ptr<Config> led_config =
      adk::config::Config::Create(kConfigDatabaseFilePath);
  if (led_config == nullptr) {
    ADK_LOG_INFO("Failed to open ADK LED database");
    return nullptr;
  }

  std::unique_ptr<LedConfig> new_LedConfig(new LedConfig());

  int num_leds = 0, num_groups, num_pattern_maps;

  bool success = led_config->Read(&num_leds, keys::kLedCount);
  if (!success) {
    ADK_LOG_INFO("Could not read %s", keys::kLedCount);
    //return nullptr;
  }
  if (num_leds == 0) {
    ADK_LOG_DEBUG("No LEDs defined.");
  }

  // Clamp num_leds to the maximum to defend against malformed data files
  if (num_leds > max_num_leds) {
    ADK_LOG_INFO("Limiting maximum LEDs to %d", max_num_leds);
    num_leds = max_num_leds;
  }

  success = led_config->Read(&num_pattern_maps, keys::kPatternCount);
  if (!success) {
    ADK_LOG_INFO("Could not read %s, aborting", keys::kPatternCount);
    return nullptr;
  }
  if (num_pattern_maps == 0) {
    ADK_LOG_INFO("No pattern maps defined; LED manager going to quit");
    return nullptr;
  }

  num_groups = max_num_led_groups;

  if (num_groups > max_num_led_groups) {
    ADK_LOG_INFO("Limiting maximum LED groups to %d", max_num_led_groups);
    num_groups = max_num_led_groups;
  }

  std::vector<std::unique_ptr<LedGroup>> groups(num_groups);
  for (int i = 0; i < num_groups; i++) {
    groups[i] = std::unique_ptr<LedGroup>(new LedGroup);
  }

  ADK_LOG_DEBUG("Read in %d LEDs", num_leds);
  // for each LED, read gpio_ and active_high_
  for (int i = 0; i < num_leds; i++) {
    int group_, gpio_, active_high_;
    success = led_config->Read(&gpio_, i, keys::kLedPrefix, keys::kLedGpio);

    if (!success) {  // there is no default gpio_ for a given LED
      ADK_LOG_INFO("LED %d missing gpio", i);
      continue;
    }
    success = led_config->Read(&active_high_, i, keys::kLedPrefix,
                               keys::kLedActiveHigh);
    if (!success) {
      ADK_LOG_INFO("LED %d missing polairty, setting to active high.", i);
      active_high_ = 1;  // default is active high
    }

    success = led_config->Read(&group_, i, keys::kLedPrefix, keys::kLedGroup);
    if (!success) {  // there is no default group for an LED
      ADK_LOG_INFO("LED %d missing group", i);
      continue;
    }

    if (group_ >= num_groups) {
      ADK_LOG_INFO("LED group %d is out of range. Max is %d", group_,
                    num_groups);
      continue;
    }
    ADK_LOG_INFO("LED %d goes into group %d", i, group_);

    std::shared_ptr<Led> new_led;
    new_led.reset(adk::led::Led::Create(gpio_, active_high_));
    if (new_led) {
      new_LedConfig->led_list_.push_back(new_led);
      groups[group_]->AddLed(new_led);  // Assign this LED to its specified group
    }
  }

  success = led_config->Read(&num_leds, keys::kRgbLedCount);
  if (!success) {
    ADK_LOG_INFO("Could not read %s", keys::kRgbLedCount);
    num_leds = 0;
  }

  // Clamp num_leds to the maximum to defend against malformed data files
  if (num_leds > max_num_leds) {
    num_leds = max_num_leds;
  }
  /* Read in RGB LEDs now */
  ADK_LOG_INFO("Read in %d RGB LEDs", num_leds);

  for (int i = 0; i < num_leds; i++) {
    int group_;
    std::string ledpath;
    success = led_config->Read(&ledpath, i, keys::kRgbLedPrefix,
                               keys::kRgbLedFilepath);

    if (!success) {  // there is no default filepath for a given LED
      ADK_LOG_INFO("Missing LED filepath for LED %d", i);
      continue;
    }

    ADK_LOG_INFO("Config read RGB LED filepath %s", ledpath.c_str());
    success =
        led_config->Read(&group_, i, keys::kRgbLedPrefix, keys::kLedGroup);
    if (!success) {  // there is no default group for an LED
      ADK_LOG_INFO("Missing LED group for LED %d", i);
      continue;
    }

    ADK_LOG_DEBUG("RGB LED %d goes into group %d", i, group_);

    if (group_ >= num_groups) {
        ADK_LOG_INFO("LED group %d out of range. Max is %d.", group_, num_groups);
      continue;
    }

    std::shared_ptr<RGBLed> new_led;
    ADK_LOG_DEBUG("Config, read RGB LED filepath %s", ledpath.c_str());
    new_led.reset(adk::led::RGBLed::Create(ledpath));
    if (new_led) {
      new_LedConfig->led_list_.push_back(new_led);
      groups[group_]->AddLed(new_led);  // Assign this LED to its specified group
    }
  }

  // Now create functional groups for the all LED groups and reassign the
  // pointer ownership
  for (int i = 0; i < num_groups; i++) {
    std::shared_ptr<AppFunctionInterface> function =
        std::make_shared<AppFunctionInterface>(std::move(groups[i]));
    new_LedConfig->function_list_.push_back(function);
  }

  int map_index;
  std::string map_type;

  for (int i = 0; i < num_pattern_maps; i++) {
    success =
        led_config->Read(&map_type, i, keys::kPattern, keys::kPatternType);
    ADK_LOG_DEBUG("Read %s.%d.%s, success? %d Val = %s\n", keys::kPattern, i,
                  keys::kPatternType, success, map_type.c_str());
    success =
        led_config->Read(&map_index, i, keys::kPattern, keys::kPatternIndex);
    ADK_LOG_DEBUG("Read %s.%d.%s, success? %d Val = %d\n", keys::kPattern, i,
                  keys::kPatternIndex, success, map_index);
    if (success) {
      switch (pattern_type_string_to_case.at(map_type)) {
      case LedConfig::basic:
        new_LedConfig->pattern_list_.push_back(std::move(
            new_LedConfig->CreateBasicPattern(led_config, map_index)));
        break;
      case LedConfig::pulse:
        new_LedConfig->pattern_list_.push_back(std::move(
            new_LedConfig->CreatePulsePattern(led_config, map_index)));
        break;
      case LedConfig::trail:
        new_LedConfig->pattern_list_.push_back(std::move(
            new_LedConfig->CreateTrailPattern(led_config, map_index)));
        break;
      case LedConfig::direction:
        new_LedConfig->pattern_list_.push_back(std::move(
            new_LedConfig->CreateDirectionPattern(led_config, map_index)));
        break;
      case LedConfig::reverse:
        new_LedConfig->pattern_list_.push_back(std::move(
            new_LedConfig->CreateReverseDirectionPattern(led_config, map_index)));
        break;
      case LedConfig::percent:
        new_LedConfig->pattern_list_.push_back(std::move(
            new_LedConfig->CreatePercentPattern(led_config, map_index)));
        break;
      case LedConfig::wave:
        new_LedConfig->pattern_list_.push_back(std::move(
            new_LedConfig->CreateWavePattern(led_config, map_index)));
        break;
      case LedConfig::quad:
        new_LedConfig->pattern_list_.push_back(std::move(
            new_LedConfig->CreateQuadPattern(led_config, map_index)));
        break;
      case LedConfig::stat:
        new_LedConfig->pattern_list_.push_back(std::move(
            new_LedConfig->CreateStaticPattern(led_config, map_index)));
        break;
      default:
        ADK_LOG_INFO("Unknown pattern type, %s", map_type.c_str());
      }
    } else {
      // push back a NULL message to keep the pattern indices accurate
      new_LedConfig->pattern_list_.push_back(nullptr);
    }
  }

  return new_LedConfig;
}

LedConfig::~LedConfig() {}

}  // namespace led
}  // namespace adk
