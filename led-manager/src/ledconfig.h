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

#ifndef LED_MANAGER_SRC_LEDCONFIG_H_
#define LED_MANAGER_SRC_LEDCONFIG_H_

#include "led.h"
#include "ledpattern.h"

#include <adk/config/config.h>

#include <chrono>
#include <condition_variable>
#include <functional>
#include <iostream>
#include <queue>
#include <string>
#include <thread>
#include <vector>

using adk::config::Config;

namespace adk {
namespace led {
/**
  * @class LedConfig
  *
  * @brief LedConfig class holds all the configuration data for the LED
  * manager.
 **/

class LedConfig {
 public:
  ~LedConfig();
  /** @fn Create
   *  @brief Factory method to create an LEDConfig object
   *  @return A pointer to an LedConfig object, or null
   */
  static std::unique_ptr<LedConfig> Create();
  /** @fn GetPattern
   *  @brief Return an LedPattern from the Configuration file
   *  @param pattern Specify the pattern ID (from the config file) to retrieve
   *  @return A reference to the requested pattern
   */
  LedPattern &GetPattern(int pattern) const { return *pattern_list_[pattern]; }

  /** @fn GetLedCount
   *  @brief Return the number of LEDs in the config file
   */
  int GetLedCount() const { return led_list_.size(); }
  /** @fn GetPatternCount
   *  @brief Return the number of LED Patterns in the config file
   */
  int GetPatternCount() const { return pattern_list_.size(); }

  enum ConfigPatternType { unknown = 0, basic, pulse, trail, direction, reverse, percent, wave, quad, stat };
 private:
  static const int max_num_leds = 64;  //!< Possible number of LEDs in the system
  static const int max_num_led_groups = 4;  //!< Limit on the number of LED groups
  static const int max_num_led_patterns = 64;  //!< Limit on the number of LED patterns

  /** @fn CreateBasicPattern
    *  @brief Read in config data for a Basic pattern
    *  @param pattern_index Index of the Basic to read in
    *  @returns a pointer to a LedPattern or nullptr
    */
  std::shared_ptr<LedPattern>
  CreateBasicPattern(std::unique_ptr<Config> &led_config, int pattern_index);
  /** @fn CreatePulsePattern
    *  @brief Read in config data for a Pulse pattern
    *  @param pattern_index Index of the Pulse to read in
    *  @returns a pointer to a LedPattern or nullptr
    */
  std::shared_ptr<LedPattern>
  CreatePulsePattern(std::unique_ptr<Config> &led_config, int pattern_index);
  /** @fn CreateTrailPattern
    *  @brief Read in config data for a Trail pattern
    *  @param pattern_index Index of the Trail to read in
    *  @returns a pointer to a LedPattern or nullptr
    */
  std::shared_ptr<LedPattern>
  CreateTrailPattern(std::unique_ptr<Config> &led_config, int pattern_index);
  /** @fn CreatePercentPattern
    *  @brief Read in config data for a Percent pattern
    *  @param pattern_index Index of the Percent to read in
    *  @returns a pointer to a LedPattern or nullptr
    */
  std::shared_ptr<LedPattern>
  CreatePercentPattern(std::unique_ptr<Config> &led_config, int pattern_index);
  /** @fn CreateDirectionPattern
    *  @brief Read in config data for a Direction pattern
    *  @param pattern_index Index of the Direction to read in
    *  @returns a pointer to a LedPattern or nullptr
    */
  std::shared_ptr<LedPattern>
  CreateDirectionPattern(std::unique_ptr<Config> &led_config,
                         int pattern_index);
  /** @fn CreateReverseDirectionPattern
    *  @brief Read in config data for a Reverse Direction pattern
    *  @param pattern_index Index of the Reverse Direction to read in
    *  @returns a pointer to a LedPattern or nullptr
    */
  std::shared_ptr<LedPattern>
  CreateReverseDirectionPattern(std::unique_ptr<Config> &led_config,
          int pattern_index);

  /** @fn CreateWavePattern
    *  @brief Read in config data for a Wave pattern
    *  @param pattern_index Index of the Wave to read in
    *  @returns a pointer to a LedPattern or nullptr
    */
  std::shared_ptr<LedPattern>
  CreateWavePattern(std::unique_ptr<Config> &led_config,
                         int pattern_index);
  /** @fn CreateQuadPattern
    *  @brief Read in config data for a Quad pattern
    *  @param pattern_index Index of the Quad to read in
    *  @returns a pointer to a LedPattern or nullptr
    */
  std::shared_ptr<LedPattern>
  CreateQuadPattern(std::unique_ptr<Config> &led_config,
                         int pattern_index);
  /** @fn CreateStaticPattern
    *  @brief Read in config data for a Static pattern
    *  @param pattern_index Index of the Static to read in
    *  @returns a pointer to a LedPattern or nullptr
    */
  std::shared_ptr<LedPattern>
  CreateStaticPattern(std::unique_ptr<Config> &led_config,
                           int pattern_index);
  /** @fn LedConfig
    *  @brief Private constructor; public access if via Create()
    */
  LedConfig();
  // helper to read an int configuration
  bool ReadConfigInt(std::string key, int *ptr);
  // led_list_ has shared pointers because leds can be used by
  // more than one functional group.
  std::vector<std::shared_ptr<BaseLED>> led_list_;
  std::vector<std::shared_ptr<AppFunctionInterface>> function_list_;
  std::vector<std::shared_ptr<LedPattern>> pattern_list_;
};

}  // namespace led
}  // namespace adk
#endif  // LED_MANAGER_SRC_LEDCONFIG_H_
