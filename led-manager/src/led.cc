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
#include "led.h"
#include "ledpattern.h"

#include <errno.h>
#include <unistd.h>

#include <adk/config/config.h>

#include <algorithm>
#include <chrono>
#include <deque>
#include <fstream>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>

#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDOUT
#define ADK_LOG_LEVEL adk_log_level::DEBUG
#include "adk/log.h"

namespace adk {
namespace led {

Led *Led::Create(unsigned int phys_gpio, bool gpio_is_active_high) {
  // export the gpio_
  // Set the direction to OUT
  {
    std::string export_str = "/sys/class/gpio/export";
    std::ofstream exportgpio(export_str.c_str());  // Open "export" file.
    if (!exportgpio.is_open()) {
      ADK_LOG_INFO("Could not export GPIO %s", export_str.c_str());
      return nullptr;
    }

    exportgpio << phys_gpio;  // write gpio_ number to export
  }

  {
    std::string setdir_str =
        "/sys/class/gpio/gpio" + std::to_string(phys_gpio) + "/direction";
    std::ofstream setdirgpio(setdir_str.c_str());  // open direction for gpio_

    if (!setdirgpio.is_open()) {
      // release the gpio_
      // Set the direction to OUT
      std::string export_str = "/sys/class/gpio/unexport";
      std::ofstream exportgpio(export_str.c_str());  // Open "unexport" file.
      exportgpio << phys_gpio;  // write gpio_ number to unexport
      ADK_LOG_INFO("Could not open GPIO %s", export_str.c_str());
      return nullptr;
    }
  }

  return new Led(phys_gpio, gpio_is_active_high);
}

Led::~Led() {
  // unexport the gpio_
  std::string unexport_str = "/sys/class/gpio/unexport";
  std::ofstream unexportgpio(unexport_str.c_str());  // Open unexport file
  if (!unexportgpio.is_open()) {
    ADK_LOG_INFO("Could not unexport GPIO %s", unexport_str.c_str());
    return;
  }

  unexportgpio << this->gpio_;  // unexport gpio_
}

Led::Led(unsigned int phys_gpio, bool gpio_is_active_high)
    : gpio_(phys_gpio), active_high_(gpio_is_active_high) {
}

bool Led::Set(bool enable) {
  std::string setval_str =
      "/sys/class/gpio/gpio" + std::to_string(gpio_) + "/value";
  std::string val;
  std::string on, off;

  if (active_high_) {
    on = "1";
    off = "0";
  } else {
    on = "0";
    off = "1";
  }

  if (enable) {
    val = on;
  } else {
    val = off;
  }

  // open gpio_ sysfs file
  std::ofstream setvalgpio(setval_str.c_str(), std::ofstream::out);

  if (!setvalgpio.is_open() < 0) {
    ADK_LOG_INFO("Could not Set GPIO %s", setval_str.c_str());
    return false;
  }

  setvalgpio << val;   // write value to value file
  setvalgpio.close();  // close value file

  return true;
}

RGBLed *RGBLed::Create(std::string FilePath) { return new RGBLed(FilePath); }

RGBLed::~RGBLed() {
  // Close the RGB files
  setvalgpio_r.close();
  setvalgpio_g.close();
  setvalgpio_b.close();
}

RGBLed::RGBLed(std::string FilePath) : RGBLEDFilePath_(FilePath) {
  // Open each required LED file (red, green and blue) to save cycles during
  // the main pattern thread execution.
  std::string col =  RGBLEDFilePath_ + "_r/brightness";
  setvalgpio_r.open(col.c_str(), std::ios::app | std::ios::out);

  col = RGBLEDFilePath_ + "_g/brightness";
  setvalgpio_g.open(col.c_str(), std::ios::app | std::ios::out);

  col = RGBLEDFilePath_ + "_b/brightness";
  setvalgpio_b.open(col.c_str(), std::ios::app | std::ios::out);
}

bool RGBLed::Set(bool en) {
  std::string val;
  if (en) {
    val = "255";
  } else {
    val = "0";
  }

  // Set Red, green and blue brightness to the same value
  setvalgpio_r << val;   // write value to value file
  setvalgpio_g << val;   // write value to value file
  setvalgpio_b << val;   // write value to value file

  // Ensure the values get written to the LEDs now
 setvalgpio_r.flush();
 setvalgpio_g.flush();
 setvalgpio_b.flush();

 return true;
}

bool RGBLed::Set(RGB colour) {
  int val;

  // Set RED brightness
  val = colour.red_ & 0xff;
  setvalgpio_r << val;

  // Set GREEN brightness
  val = colour.green_ & 0xff;
  setvalgpio_g << val;

  // Set BLUE brightness
  val = colour.blue_ & 0xff;
  setvalgpio_b << val;

  // Ensure the values get written to the LEDs now
 setvalgpio_r.flush();
 setvalgpio_g.flush();
 setvalgpio_b.flush();

  return true;
}

}  // namespace led
}  // namespace adk
