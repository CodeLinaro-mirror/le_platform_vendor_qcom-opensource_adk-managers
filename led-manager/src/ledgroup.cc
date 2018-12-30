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

#include "ledgroup.h"
#include "led.h"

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
#include <cmath>

#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDOUT
#define ADK_LOG_LEVEL adk_log_level::INFO
#include "adk/log.h"

namespace adk {
namespace led {

const double PI = 3.141592653589793;

// Helper to scale a number and round to the nearest whole
template <typename T> int scale_and_round(int scale, T n) {
  return (scale * n) + (T)0.5;
}

// Helper to clip a number to 0.0 or 1.0
template <typename T> void clip(T *n) {
  *n = std::max((T)0.0, std::min(*n, (T)1.0));
}

// implementation for group of LEDs
LedGroup::LedGroup() = default;

// destructor for led group
LedGroup::~LedGroup() = default;

void LedGroup::AddLed(std::shared_ptr<BaseLED> led) {
  led_list_.push_back(led);
}

bool LedGroup::Set(bool en) const {
  bool ret = true;
  std::vector<std::shared_ptr<BaseLED>>::const_iterator i;

  // iterate through list and call Led.Set(en) on each
  for (i = led_list_.begin(); i != led_list_.end(); ++i) {
    if (!(*i)->Set(en)) {
      ret = false;
    }
  }
  return ret;
}

bool LedGroup::Set(RGB rgb) const {
  bool ret = true;
  std::vector<std::shared_ptr<BaseLED>>::const_iterator i;

  // iterate through list and call Led.Set(rgb) on each
  for (i = led_list_.begin(); i != led_list_.end(); ++i) {
    if (!(*i)->Set(rgb)) {
      ret = false;
    }
  }
  return ret;
}

void LedGroup::SetTrail(RGB head_rgb, RGB body_rgb, RGB back_rgb,
                        double head_pos, float head_size, bool forwards,
                        float body_size) const {
  clip(&head_pos);
  clip(&head_size);
  clip(&body_size);

  int head_index = scale_and_round(led_list_.size(), head_pos);
  head_index = head_index % led_list_.size();
  int head_length = scale_and_round(led_list_.size(), head_size);
  int body_length = scale_and_round(led_list_.size(), body_size);
  int index;

  // Set the head colour
  index = head_index;

  int tail_length = led_list_.size() - body_length - head_length;
  
  while (head_length > 0) {
    led_list_[index]->Set(head_rgb);
    if (forwards) {
      index--;
      if (index < 0) {
        index = led_list_.size() - 1;
      }
    } else {
      index++;
      if (index >= led_list_.size()) {
        index = 0;
      }
    }
    head_length--;
  }

  // Set the body colour
  while (body_length > 0) {
    led_list_[index]->Set(body_rgb);
    if (forwards) {
      index--;
      if (index < 0) {
        index = led_list_.size() - 1;
      }
    } else {
      index++;
      if (index >= led_list_.size()) {
        index = 0;
      }
    }
    body_length--;
  }

  // Set the background colour
  while (tail_length > 0) {
    led_list_[index]->Set(back_rgb);
    if (forwards) {
      index--;
      if (index < 0) {
        index = led_list_.size() - 1;
      }
    } else {
      index++;
      if (index >= led_list_.size()) {
        index = 0;
      }
    }
    tail_length--;
  }
}

// Plot 2 symmetrical trails centred around 'symmetry_pos'
void LedGroup::Set2Trails(RGB head_rgb, RGB body_rgb, RGB back_rgb,
                          double head1_pos, double symmetry_pos,
                          float head_size, float body_size) const {
  // Ensure the input values are between 0.0 and 1.0
  clip(&head1_pos);
  clip(&symmetry_pos);
  clip(&head_size);
  clip(&body_size);

  ADK_LOG_DEBUG("Set2Trails");

  int symmetry_index = scale_and_round(led_list_.size(), symmetry_pos);
  ADK_LOG_DEBUG("Symmetry point = %d, led_list size= %d, body size %f, head pos %f symmetry_pos %f head_size %f",
          symmetry_index, led_list_.size(), body_size, head1_pos, symmetry_pos, head_size);

  int head1_index = scale_and_round(led_list_.size(), head1_pos);
  int head_length = scale_and_round(led_list_.size(), head_size);
  int body_length = scale_and_round(led_list_.size(), body_size);

  enum Set2TrailStates {
    kPlotHead = 0,
    kPlotBody,
    kPlotBack,
  };

  int index = 0;
  int index2;
  int max = led_list_.size() - 1;
  /* After the scale_and_round, symmetry_pos could be 1.0, which leads to out of bounds array access */
  symmetry_index %= led_list_.size();

  RGB *col;

  head1_index %= led_list_.size();

  ADK_LOG_DEBUG("Set head, pos %f, head_length = %d, body len %d", head1_pos, head_length, body_length);

  int state = kPlotHead;
  int temp;
  int tmp_count = 0;
  
  index = head1_index;
  // If we have a head to draw, always plot it.
  // Otherwise draw the body if the number of 'body' LEDs is at least 1
  // Default is to set all LEDs to the background colour.
  if (head_length != 0 ) {
    col = &head_rgb;
  } else if ((body_length != 0) && (index != symmetry_index)) {
    col = &body_rgb;
    state = kPlotBody;
  } else {
    col = &back_rgb;
    state = kPlotBack;
  }

  ADK_LOG_DEBUG("index = %d, group size %d", index, led_list_.size());
  ADK_LOG_DEBUG("symmetry index %d", symmetry_index);

  do {
    led_list_[index]->Set(*col);
    {
      int dist = index - symmetry_index;
      dist = -dist;
      index2 = symmetry_index + dist;
      if (index2 < 0) {
        index2 += led_list_.size();
      } else if(index2 >= led_list_.size()) {
        index2 -= led_list_.size();
      }
    }
    ADK_LOG_DEBUG("Setting col_r %d at indexes %d and %d", col->red_, index, index2);
    if (index2 != index) {
      led_list_[index2]->Set(*col);
    }
    if (index == symmetry_index ) {
      col = &back_rgb;
      state = kPlotBack;
      index += led_list_.size() / 2;
      if (index < 0) {
        index += led_list_.size();
      } else if(index >= led_list_.size()) {
        index -= led_list_.size();
      }
    } else {
      --index;
    }
    ++tmp_count;
    if (index < 0) {
      index = led_list_.size() - 1;
    }
    switch (state) {
    case kPlotHead:
      if (tmp_count == head_length) {
        ADK_LOG_DEBUG("Head length reached");

        if (body_length) {
          ADK_LOG_DEBUG("Now use body colour, index %d", index);
          col = &body_rgb;
        } else {
          col = &back_rgb;
        }
        state = kPlotBody;
      }
      break;
    case kPlotBody:
      if (tmp_count == head_length + body_length) {
        ADK_LOG_DEBUG("Head and body length reached at index %d", index);

        col = &back_rgb;
        ADK_LOG_DEBUG("New col %x %x %x", col->red_, col->green_, col->blue_);
      }
      break;
    }
  } while (tmp_count <= led_list_.size()/2);
}

// Draw a sort of sine wave pattern
void LedGroup::SetWave(RGB first, RGB second,
        double offset, double peak_distance) {
  int angle;
  double intensity, intensity2;

  // Since a "peak distance" of 1.0 should display 1 peak in 360 degrees,
  // and we're using the absolute value of sin(theta), we need to double the
  // peak_distance otherwise we'd get 2 peaks in 360 degrees: one at 0 degreed
  // and one at 180 degrees
  peak_distance = peak_distance * 2;

  RGB col(0,0,0);

  for (int i = 0; i < led_list_.size(); ++i) {
    angle = (kDegreesInACircle * i) / led_list_.size();
    if (peak_distance != 0) {
        angle = angle / peak_distance;
    }
    angle += offset * (double)kDegreesInACircle;
    angle = angle % kDegreesInACircle;
    intensity = fabs(sin( ((double) (angle)) * PI / (double)kDegreesInASemiCircle));
    intensity2 = 1 - intensity;
    // calculate a colour based on part of col1 and part of col2
    col.red_ = first.red_ * intensity + second.red_ * intensity2;
    col.green_ = first.green_ * intensity + second.green_  * intensity2;
    col.blue_ = first.blue_ * intensity + second.blue_ * intensity2;
    // Set the LED to the combined colour
    led_list_[i]->Set(col);
    }
}

// Set the LEDs in the group to a "quad" pattern so called because the
// first/second and back colours are set the same in each quadrant.
void LedGroup::SetQuad(RGB first, RGB second, RGB back,
        double head_pos, double head_size, double offset) {

  clip(&offset);
  clip(&head_pos);
  clip(&head_pos);

  int offs = offset * led_list_.size();

  int head_index = scale_and_round(led_list_.size(), head_pos);
  head_index = head_index % led_list_.size();
  int head_length = scale_and_round(led_list_.size(), head_size);
  int body_index = head_index - head_length;

  int max = led_list_.size() - 1;
  int half = led_list_.size() / 2;

  RGB col(0,0,0);

  // Draw a quarter but replicate the design accross both symmetries
  // For each LED[i], also draw LED[(max-i)]
  // and LED[max/2 -i] and LED[max/2 + i]
  for (int i = 0; i < led_list_.size() / 4; ++i) {
      if (i >= head_index ) {
           col = back;
      } else if (i >= body_index) {
          col = second;
      } else {
          col = first;
      }

      int i1 = i + offs; i1 = i1 %  led_list_.size();
      led_list_[i1]->Set(col);
      i1 = (max- i) + offs; i1 = i1 %  led_list_.size();
      led_list_[i1]->Set(col);
      i1 = (led_list_.size()/2 - 1 - i) + offs; i1 = i1 %  led_list_.size();
      led_list_[i1]->Set(col);
      i1 = (led_list_.size()/2 + i) + offs; i1 = i1 %  led_list_.size();
      led_list_[i1]->Set(col);
    }
}

}  // namespace led
}  // namespace adk
