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

#ifndef LED_MANAGER_SRC_LED_H_
#define LED_MANAGER_SRC_LED_H_

#include <chrono>
#include <condition_variable>
#include <functional>
#include <fstream>
#include <iostream>
#include <queue>
#include <string>
#include <thread>
#include <vector>

namespace adk {
namespace led {

/** @file led.h */

/**
  * @class Led
  *
  * @brief Led is a class representing a simple GPIO.
  *
  * The LED configuration is controlled by the configuration
  * file with the following settings:
  *
  * <tt>ui.led.count = \<num LEDs></tt>
  *
  * A maximum of 64 LEDs can be added to the system. This is controlled by
  * \c max_num_leds in Led.cc. LED IDs above this number will not be added.
  *
  * Each \c LED can either be a simple LED driven via a GPIO, or a 3 colour
  *(RGB)
  * \c LED.
  *
  * For each \c GPIO LED, it must be configured with these options:
  * <tt>ui.led.N.gpio = \<phys GPIO></tt>\n
  * <tt>ui.led.N.active_high = \<bool></tt> where 1 is true and 0 is false\n
  *
  * If \c active_high is not specified then the default is "1".
  * If \c gpio is not specified then LED ID \<N> will not be available to the
  * groups or pattern.
  *
  * The LED GPIO is expected to be configured as an accessible GPIO
  * via the DTS file.
  * The LED driver will open the GPIO using the sysfs system, via
  * <tt>/sys/class/gpio\<N>/</tt>\n
  *
  * For each \c RGB LED, it must be configured with these options:
  * <tt>ui.rgb_led.N.filepath = <LED filespec></tt>\n
  * For example if the LEDs appear as "/sys/class/leds/ring_r", "./ring_g" and
  *"./ring_b"
  * then the config item would specify '/sys/class/leds/ring'
  *
  * The LED driver expects to write to separate red, green and
  * blue files to control the LED colour, where each file takes a value
  * between 0 and 255 (8 bit value) to the following files:
  * <tt><LED filespec>_[r|g|b]/brightness</tt>\n
  **/

class RGB {
 public:
  int red_;
  int green_;
  int blue_;
  RGB(int r, int g, int b) : red_(r), green_(g), blue_(b) {}
};

class BaseLED {
 public:
  virtual ~BaseLED() {}
  virtual bool Set(bool) = 0;
  virtual bool Set(RGB rgb) {
    std::cout << "SetRGB not supported on this LED type" << std::endl;
    return false;
  }
};

class Led : public BaseLED {
 public:
  ~Led();
  /** @fn Set
   *  @brief Sets an gpio-based LED high or low
   *  @param en True enables the LED, False turns it off
   *  @return True if the LED could be set
   */
  bool Set(bool en);
  /** @fn Create
   *  @brief Factory method to create an LED object
   *  @param phys_gpio Physical GPIO for the LED; this corresponds to
   * /sys/class/gpio/gpioN
   *  @param gpio_is_active_high True if the GPIO is on when '1' is written to
   * the
   *                             gpioN/value file
   *  @return Pointer to an LED object if successful, null otherwise
   */
  static Led *Create(unsigned int phys_gpio, bool gpio_is_active_high);

 private:
  Led(unsigned int phys_gpio, bool gpio_is_active_high);
  int gpio_;
  int active_high_;
};

class RGBLed : public BaseLED {
 public:
  ~RGBLed();
  /** @fn Set
   *  @brief Sets a 3-colour LED to the specified colour
   *  @param colour RGB value to set the LED to
   *  @return True if the LED could be set
   */
  bool Set(bool en);
  bool Set(RGB colour);
  /** @fn Create
   *  @brief Factory method to create an RGB LED object
   *  The RGBLed class expects 3 files to exist, prefixed with the FilePath.
   *  The files should be _r/brightness _g/brightness and _b/brightness.
   *  The files must be writable and take a decimal number from 0 (off)
   *  to 255 (fully on).
   *  @return Pointer to an LED object if successful, null otherwise
   */
  static RGBLed *Create(std::string FilePath);

 private:
  std::string RGBLEDFilePath_;

  // Optimisation: open the LED nodes during the LED constructor so we
  // don't need to do so every time we change the brightness.
  std::ofstream setvalgpio_r;
  std::ofstream setvalgpio_g;
  std::ofstream setvalgpio_b;

  explicit RGBLed(std::string FilePath);
};

}  // namespace led
}  // namespace adk
#endif  // LED_MANAGER_SRC_LED_H_
