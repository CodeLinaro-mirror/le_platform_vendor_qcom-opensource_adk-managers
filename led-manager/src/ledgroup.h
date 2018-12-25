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

#ifndef LED_MANAGER_SRC_LEDGROUP_H_
#define LED_MANAGER_SRC_LEDGROUP_H_

#include "led.h"

#include <chrono>
#include <condition_variable>
#include <functional>
#include <iostream>
#include <memory>
#include <queue>
#include <string>
#include <thread>
#include <vector>

namespace adk {
namespace led {

/**
  * @class LedGroup
  *
  * @brief LedGroup is a class of a list of LEDs.
  * A group can have LEDs added to it but not removed.
  * Calling set() on a group of LEDs causes all LEDs in
  * the group to be set.
  *
  * The groups are configured via the config database with
  * the following options:
  *
  * ui.led.num_groups = \<Num Groups>
  * A maximum of 64 groups can be added to the system. This is controlled by
  * max_num_led_groups in Led.cc. Group IDs above this number will not be
  * added.
  * Each LED must belong to a group. This is configured in the config file with:
  *
  * <tt>ui.led.N.group = \<Group></tt>\n
  *
  * If a group contains both RGB LEDs and GPIO LEDs then the set of LEDs that
  * gets activated will depend on the API called. Passing an RGB value to Set()
  * will set the 3-colour LEDs; passing a bool will drive the GPIO LEDs.
  *
  **/
class LedGroup {
 public:
  LedGroup();
  ~LedGroup();
  void
  AddLed(std::shared_ptr<BaseLED> led);  //!< Add an \e RGBLED to this LED group
  bool
  Set(bool en) const;  //!<  Turn on or off an LED group @param en is high/low
  bool
  Set(RGB rgb) const;  //!<  Set a group of RGB LEDs to the colour in @param rgb
  /**
   * \fn SetTrail
   * \brief Draw a Trail using the RGB LEDs
   * \param head_rgb The colour of the Head LED
   * \param body_rgb The colour of the body of the trail
   * \param back_rgb The colour for the remaining LEDs in the group
   * \param head_pos The angle in degrees to start the head at. 0 degree is
   *"East", positive angles are anticlockwise
   * \param head_size The ratio of the size of the head to the total number of
   *LEDs. At least 1 LED will be used.
   * \param forwards If TRUE then the trail is drawn using incrementing LEDs
   * \param body_size The ratio of the number of LEDs to the body (0.5 means use
   *half the LEDs for the body)
  **/
  void SetTrail(RGB head_rgb, RGB body_rgb, RGB back_rgb, double head_pos,
                float head_size, bool forwards, float body_size) const;

  /**
   * \fn Set2Trails
   * \brief Draw 2 Trails using the RGB LEDs
   * \param head_rgb The colour of the Head LED
   * \param body_rgb The colour of the body of the trail
   * \param back_rgb The colour for the remaining LEDs in the group
   * \param head1_pos The ratio between 0.0 and 0.1 to start the first trail at.
   * \param head2_pos The ratio between 0.0 and 1.0 to start the 2nd trail at.
   * \param head_size The ratio of the size of the head to the total number of
   *LEDs. At least 1 LED will be used.
   * \param body_size The ratio of the number of LEDs to the body (0.5 means use
   *half the LEDs for the body)
   *
   * The 1st trail starts with the head at head1 pos, then draws the body at
   *LEDs "decrementing".
   * The 2nd trail starts with the head at head2 pos, then draws the body at
   *LEDs "incrementing".
   *
   * All LEDs not in the head or body set are set to the back_rgb colour.
  **/
  void Set2Trails(RGB head_rgb, RGB body_rgb, RGB back_rgb,
          double head_pos, double symmetry_pos,
          float head_size, float body_size) const;

  /**
   * \fn SetWave
   * \brief Draw a pattern based on a sine wave
   * \param first The first color to use in the patten
   * \param second The second color to use in the pattern
   * \param offset The angle between 0 and 360 to start the interference at
   * \param peak_distance The distance between peaks (0.0 to 1.0)
  **/

  void SetWave(RGB first, RGB second,
          double offset, double peak_distance);

  /**
   * \fn SetQuad
   * \brief Draw a 4-way symmetrical pattern; note if head_size
   *        is > 0.25 then the whole LED Ring will be the head color.
   *        If head_pos > 0.25 then only LEDs below 0.25 will be used.
   * \param first The first color to use in the patten
   * \param second The second color to use in the pattern
   * \param back The background color to use in the pattern
   * \param head_pos The position to start drawing head from
   * \param head_size The size (0.0 to 0.25) of the head
  **/

  void SetQuad(RGB first, RGB second, RGB back,
          double head_pos, double head_size, double offset);

 private:
  std::vector<std::shared_ptr<BaseLED>>
      led_list_;
  const int kDegreesInACircle = 360;
  const int kDegreesInASemiCircle = 180;
};

}  // namespace led
}  // namespace adk

#endif  // LED_MANAGER_SRC_LEDGROUP_H_
