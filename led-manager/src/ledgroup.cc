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

static void clip(float *val) {
  if (*val > 1.0) {
    *val = 1.0;
  } else if (*val < 0.0) {
    *val = 0.0;
  }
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
                        float head_pos, float head_size, bool forwards,
                        float body_size) const {
  clip(&head_pos);
  clip(&head_size);
  clip(&body_size);
  int head_index = led_list_.size() * head_pos;
  int head_length = led_list_.size() * head_size;
  int body_length = led_list_.size() * body_size;
  int index;

  // Set the head colour
  index = head_index;
#ifdef DEBUG_LEDGROUP
  std::cout << std::endl
            << "Set head, head_length = " << head_length << std::endl;
  std::cout << "HEAD Index = " << index << std::endl;
#endif
  if (head_length == 0) {
    head_length = 1;
  }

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

#ifdef DEBUG_LEDGROUP
  std::cout << "Set body, body_length = " << body_length << std::endl;
  std::cout << "Index = " << index << std::endl;
#endif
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

#ifdef DEBUG_LEDGROUP
  std::cout << "Set tail, tail_length = " << tail_length << std::endl;
  std::cout << "Index is now " << index << "out of max " << led_list_.size();
#endif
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

void LedGroup::Set2Trails(RGB head_rgb, RGB body_rgb, RGB back_rgb,
                          float head1_pos, float head2_pos, float head_size,
                          float body_size) const {
  clip(&head1_pos);
  clip(&head2_pos);
  clip(&head_size);
  clip(&body_size);
  head1_pos = fabs(head1_pos);
  head2_pos = fabs(head2_pos);

  int head1_index = led_list_.size() * head1_pos;
  int head2_index = led_list_.size() * head2_pos;
  int head_length = led_list_.size() * head_size;
  int body_length = led_list_.size() * body_size;
  int index = 0;
  int max = led_list_.size() - 1;
  RGB *col = &head_rgb;

  // Set the head colour
  head1_index %= led_list_.size();
  head2_index %= led_list_.size();

  if (head_length == 0) {
    head_length = 1;
  }

  if (body_length > 0) {
    int max_body_length = (head1_index + led_list_.size() - head2_index) / 2;
    ADK_LOG_DEBUG("max body calc, 1 = %d", max_body_length);
    if (body_length > max_body_length) {
      ADK_LOG_DEBUG("Body too big.");

      body_length = max_body_length;
      ADK_LOG_DEBUG("Clipped to %d", body_length);
    }
  }

  ADK_LOG_DEBUG("HEAD1 Pos %f, head2_pos = %f, Index1 = %d, index2 = %d",
                head1_pos, head2_pos, head1_index, head2_index);
  ADK_LOG_DEBUG("Set head, head_length = %d", head_length);
  ADK_LOG_DEBUG("body length %d", body_length);
  ADK_LOG_DEBUG("Max = %d", max);

  ADK_LOG_DEBUG("1: head len %d body len %d\n", head_length, body_length);

  // Set LEDs from head1 to head2 to background

  col = &back_rgb;
  int state = 0; // back col, head col, body col, back col
  int temp;
  int temp_cnt = 0;
  if (head1_index != head2_index) {
    temp = head1_index + 1;
    temp %= led_list_.size();
    while (temp != head2_index) {
      led_list_[temp]->Set(*col);
      ++temp;
      if (temp == led_list_.size()) {
        temp = 0;
      }
      ++temp_cnt;
    }
  }

  col = &head_rgb;

  while (index < ((led_list_.size() - temp_cnt) + 1) / 2) {
    led_list_[head1_index]->Set(*col);
    if (head2_index != head1_index) {
      led_list_[head2_index]->Set(*col);
    }
    --head1_index;
    if (head1_index < 0) {
      head1_index = led_list_.size() - 1;
    }
    ++head2_index;
    if (head2_index == led_list_.size()) {
      head2_index = 0;
    }
    ++index;

    switch (state) {
    case 0:
      if (index == head_length) {
        ADK_LOG_DEBUG("Head length reached");

        if (body_length) {
          col = &body_rgb;
        } else {
          col = &back_rgb;
        }
        state = 1;
      }
      break;
    case 1:
      if (index == head_length + body_length) {
        ADK_LOG_DEBUG("Head and body length reached");

        col = &back_rgb;
        ADK_LOG_DEBUG("New col %x %x %x", col->red_, col->green_, col->blue_);
      }
      break;
    }
  }

  if (head1_index == head2_index) {
    led_list_[head1_index]->Set(*col);
  }

  ADK_LOG_DEBUG("Led Group done, h1 %d h2 %d", head1_index, head2_index);
}

} // namespace led
} // namespace adk
