/*
 * Copyright (c) 2018, The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 *       copyright notice, this list of conditions and the following
 *       disclaimer in the documentation and/or other materials provided
 *       with the distribution.
 *     * Neither the name of The Linux Foundation nor the names of its
 *       contributors may be used to endorse or promote products derived
 *       from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 * IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#ifndef LED_MANAGER_SRC_CONFIG_KEYS_H_
#define LED_MANAGER_SRC_CONFIG_KEYS_H_
/** @file
  * @brief Config definition file
  * @details This file contains the configuration keys for the application*/

/** @brief adk namespace*/
namespace adk {

/** @brief Namespace for the LED manager*/
namespace led {

/** @addtogroup adk_config_def
  * @{ */

/** @brief Configuration keys for the LED manager*/
namespace keys {

/** @brief Specified the number of LEDs in the config file */
const char *kLedCount = "ui.led.count";
/** @brief Prefix for each LED configuration subkey */
const char *kLedPrefix = "ui.led";
/** @brief GPIO which drives a basic LED */
const char *kLedGpio = "gpio";
/** @brief Define if a GPIO LED is active high or low */
const char *kLedActiveHigh = "active_high";
/** @brief LED group which each LED belongs to */
const char *kLedGroup = "group";

/** @brief Specified the number of RGB LEDs in the config file */
const char *kRgbLedCount = "ui.rgb_led.count";
/** @brief Prefix for each RGB LED configuration subkey */
const char *kRgbLedPrefix = "ui.rgb_led";
/** @brief Filepath for an RGB LED */
const char *kRgbLedFilepath = "filepath";

/** @brief Functional group which a pattern belongs to */
const char *kPatternGroup = "group";

/** @brief Number of patterns used by the system */
const char *kPatternCount = "ui.led.pattern.count";
/** @brief Key prefix for Pattern configuration. */
const char *kPattern = "ui.led.pattern";
/** @brief Type of pattern which this mapping refers to. */
const char *kPatternType = "type";
/** @brief Index into the pattern_type table which this pattern maps to. */
const char *kPatternIndex = "index";

/** @brief Number of Basic Patterns to configure */
const char *kBasicPatternCount = "ui.led.basic_pattern.count";
/** @brief Key prefix for Basic Pattern configuration */
const char *kBasicPattern = "ui.led.basic_pattern";
/** @brief On time for Basic Pattern pulse in milliseconds */
const char *kOnTime = "on_time";
/** @brief Off time for Basic Pattern pulse in milliseconds */
const char *kOffTime = "off_time";
/** @brief Pulse repeat count for pattern */
const char *kRepeat = "repeat";
/** @brief If set, specify the 'on' RGB color. Only works with RGB LEDs */
const char *kOnRgb = "on_rgb";
/** @brief If set, specify the 'off' RGB color. Only works with RGB LEDs */
const char *kOffRgb = "off_rgb";
/** @brief Delay time for Basic Pattern in milliseconds */
const char *kDelay = "delay_time";

/** @brief Number of Pulse Patterns to configure */
const char *kPulsePatternCount = "ui.led.pulse_pattern.count";
/** @brief Key prefix for Pulse Pattern configuration */
const char *kPulsePattern = "ui.led.pulse_pattern";
/** @brief Start RGB value for pulse pattern; specify in HTML format, #RRGGBB */
const char *kFirstRgb = "first_rgb";
/** @brief Target RGB value for pulse pattern; specify in HTML format, #RRGGBB
 */
const char *kSecondRgb = "second_rgb";
/** @brief Final RGB value for pulse pattern if repeats is non 0; specify in HTML format, #RRGGBB
 */
const char *kFinalRgb = "final_rgb";
/** @brief Duration to hold first colour for, in milliseconds */
const char *kFirstHoldTime = "first_hold_time";
/** @brief Time to transition from first to second colour, in milliseconds */
const char *kFirstTransitionTime = "first_transition_time";
/** @brief Duration to hold second colour for, in milliseconds */
const char *kSecondHoldTime = "second_hold_time";
/** @brief Time to transition from second back to first colour, in milliseconds
 */
const char *kSecondTransitionTime = "second_transition_time";

/** @brief Number of Trail Patterns to configure */
const char *kTrailPatternCount = "ui.led.trail_pattern.count";
/** @brief Key prefix for Trail Pattern configuration */
const char *kTrailPattern = "ui.led.trail_pattern";
/** @brief RGB value for trail pattern head; specify in HTML format, #RRGGBB */
const char *kHeadRgb = "head_rgb";
/** @brief RGB value for trail pattern body; specify in HTML format, #RRGGBB */
const char *kBodyRgb = "body_rgb";
/** @brief RGB value for trail pattern background; specify in HTML format,
 * #RRGGBB */
const char *kBackgroundRgb = "background_rgb";
/** @brief Size of Head in Trail pattern; specified as a ratio of LED ring size,
 * 0.0 to 1.0 */
const char *kHeadSize = "head_size";
/** @brief Size of Body in Trail pattern; specified as a ratio of LED ring size,
 * 0.0 to 1.0 */
const char *kBodySize = "body_size";
/** @brief Initial angle to start trail from, specified in degrees from 0 to 359
 */
const char *kInitialAngle = "initial_angle";
/** @brief Flag to configure whether the trail starts with no tail and as the
 * head moves
 * along the ring, the body grows behind it.  */
const char *kBodyGrows = "body_grows";
/** @brief Rotational speed of trail pattern, in revolutions per second. This
 * value can
 * include decimal points.
 * Note the pattern is updated every 50ms. */
const char *kRps = "rps";

/** @brief Number of Direction Patterns to configure */
const char *kDirectionPatternCount = "ui.led.direction_pattern.count";
/** @brief Key prefix for Directional Pattern configuration. The directional
 * pattern has
 * the same configuration as the Trail pattern, except there is no initial_angle
 * or
 * body_grows configuration. */
const char *kDirectionPattern = "ui.led.direction_pattern";

/** @brief Number of Percentage Patterns to configure */
const char *kPercentPatternCount = "ui.led.percent_pattern.count";
/** @brief Key prefix for Percent Pattern configuration */
const char *kPercentPattern = "ui.led.percent_pattern";
/** @brief Timeout to hold the percentage for before displaying the final RGB
 */
const char *kTimeout = "timeout";
/** @brief Set to 1 if the 'head' of the pattern is to be displayed clockwise round the LED Array
 */
const char *kDirection = "direction";

/** @brief Number of Reverse Direction Patterns to configure */
const char *kReverseDirectionPatternCount = "ui.led.reverse_direction_pattern.count";
/** @brief Key prefix for Reverse Directional Pattern configuration. The directional
 * pattern has
 * the same configuration as the Direction pattern, except there is no body_grows
*/
const char *kReverseDirectionPattern = "ui.led.reverse_direction_pattern";

/** @brief For patterns which take an angle, an adjustment to align 0 degrees to the real LED 0
 *  on the physical PCB. It should be between -180 and +180 degrees. This parameter is optional.
 */
const char *kOffsetAngle = "offset_angle";


/** @brief Number of Wave Patterns to configure */
const char *kWavePatternCount = "ui.led.wave_pattern.count";
/** @brief Key prefix for Wave Pattern configuration. */
const char *kWavePattern = "ui.led.wave_pattern";
/** @brief 0.0 to 1.0, spacing between peaks in LED wave pattern. */
const char *kPeakSpacing = "peak_spacing";

/** @brief Number of Quad Patterns to configure */
const char *kQuadPatternCount = "ui.led.quad_pattern.count";
/** @brief Key prefix for Quad Pattern configuration. The quad
 * pattern has the following configuration parameters:
 * first_rgb, second_rgb, background_rgb
 * head_size, 0.0 to 1.0
 * rps : speed in revolutions per second
 * second_offset :Degrees between first and second stage of animation
 * repeat : Number of times to run the back-and-forth animation
 *
 */
const char *kQuadPattern = "ui.led.quad_pattern";

/** @brief Second offset for quad pattern animation */
const char *kSecondOffset = "second_offset";
/** @brief Key prefix for Static Pattern configuration. The static
  * pattern has the following configuration parameters:
  * on_rgb
  *
 */
const char *kStaticPattern = "ui.led.static_pattern";
}  // namespace keys
/**  @} adk_config_def*/
}  // namespace led
}  // namespace adk

#endif  // LED_MANAGER_SRC_CONFIG_KEYS_H_
