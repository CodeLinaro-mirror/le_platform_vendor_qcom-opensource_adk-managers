/*
Copyright (c) 2018-2019, The Linux Foundation. All rights reserved.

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

#include "ledpattern.h"
#include "./led-manager-service.h"

#include <errno.h>
#include <unistd.h>

#include "adk/wakelock.h"
#include <adk/config/config.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <deque>
#include <fstream>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>

#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDOUT
#define ADK_LOG_LEVEL adk_log_level::INFO
#include "adk/log.h"

namespace adk {
namespace led {

LedPattern::~LedPattern() {}

BasicLEDPattern::BasicLEDPattern(unsigned int t_on, unsigned int t_off,
                                 unsigned int t_delay, int repetitions,
                                 std::shared_ptr<AppFunctionInterface> group)
    : on_time_(t_on), off_time_(t_off), delay_time_(t_delay),
      repeat_count_init_(repetitions), current_state_(IS_IDLE),
      thread_started_(false), LedPattern(group),
      on_rgb_(0, 0, 0), off_rgb_(0, 0, 0), use_rgb_(false) {
}

BasicLEDPattern::BasicLEDPattern(unsigned int t_on, unsigned int t_off,
                                unsigned int t_delay, int repetitions,
                                RGB t_on_rgb, RGB t_off_rgb,
                                std::shared_ptr<AppFunctionInterface> group)
    : on_time_(t_on), off_time_(t_off), delay_time_(t_delay),
      on_rgb_(t_on_rgb), off_rgb_(t_off_rgb),
      repeat_count_init_(repetitions), current_state_(IS_IDLE),
      thread_started_(false), LedPattern(group), use_rgb_(true) {
}

BasicLEDPattern::~BasicLEDPattern() {}

// Stop any currently running patterns on this pattern's
// group and then start this pattern.
void BasicLEDPattern::Start() {
  if (thread_started_) {
      Stop();
  }
  // Inform our group that we are starting
  group_->StartPattern(this);

  // start a thread, and remember the thread ID
  stop_thread_ = false;
  pattern_thread_ = std::thread(&BasicLEDPattern::ThreadFn, this);

  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);

  thread_started_ = true;
}

void BasicLEDPattern::Stop() {
  group_->StopPattern(this);
  if (!thread_started_) {
    return;
  }
  {
    std::unique_lock<std::mutex> lock(pattern_condition_var_mutex_);
    stop_thread_ = true;
    pattern_condition_var_.notify_all();
  }
  pattern_thread_.join();
  thread_started_ = false;
}

// Move LED pattern state machine to next state and set the class's
// next_time_ to the time for the time of the next transition.
// Return FALSE if the end of the pattern was reached.
void BasicLEDPattern::ThreadFn() {
  if (group_ == NULL) {  // No LED group associated
    return;
  }
  std::chrono::milliseconds state_delay;

  system_wake_lock_toggle(true, kWakelockGroup, 0);
  while (!stop_thread_) {
    switch (current_state_) {
    case IS_IDLE: {
      current_state_ = IS_ON;
      if (on_time_ > std::chrono::milliseconds(0)) {
          if (use_rgb_) {
              group()->GetLedGroup()->Set(on_rgb_);
          } else {
              group()->GetLedGroup()->Set(true);
          }
      }
      repeats_ = repeat_count_init_;
      state_delay = on_time_;
    } break;
    case IS_ON: {  // from here we always go to OFF, after off_time_
      current_state_ = IS_OFF;
      if (off_time_ > std::chrono::milliseconds(0)) {
          if (use_rgb_) {
              group()->GetLedGroup()->Set(off_rgb_);
          } else {
              group()->GetLedGroup()->Set(false);
          }
      }
      state_delay = off_time_;
    } break;
    case IS_OFF: { // from here, we move to either ON or DELAYING,
                   // depending on repeat_count
      --repeats_;
      if (repeats_ > 0) {
        current_state_ = IS_ON;
        if (on_time_ > std::chrono::milliseconds(0)) {
            if (use_rgb_) {
                group()->GetLedGroup()->Set(on_rgb_);
            } else {
                group()->GetLedGroup()->Set(true);
            }
        }
        state_delay = on_time_;
      } else {
        current_state_ = IS_DELAYING;
        state_delay = delay_time_;
      }
    } break;
    case IS_DELAYING: {
      current_state_ = IS_ON;
      if (on_time_ > std::chrono::milliseconds(0)) {
          if (use_rgb_) {
              group()->GetLedGroup()->Set(on_rgb_);
          } else {
              group()->GetLedGroup()->Set(true);
          }
      }
      repeats_ = repeat_count_init_;
      state_delay = on_time_;
    } break;
    default:
      break;
    }

    {
      std::unique_lock<std::mutex> lock(pattern_condition_var_mutex_);
      if (!stop_thread_) {
        pattern_condition_var_.wait_for(lock, state_delay);
      }
    }
  }
  system_wake_lock_toggle(false, kWakelockGroup, 0);
}

StaticLEDPattern::StaticLEDPattern(RGB t_rgb,
                                std::shared_ptr<AppFunctionInterface> group)
    : rgb_(t_rgb),
      LedPattern(group) {
}

StaticLEDPattern::~StaticLEDPattern() {}

// Stop any currently running patterns on this pattern's
// group and then start this pattern.
void StaticLEDPattern::Start() {
  group_->StopPattern(this);
  // Inform our group that we are starting
  group_->StartPattern(this);
  group_->GetLedGroup()->Set(rgb_);
}

void StaticLEDPattern::Stop() {
}

PulseLEDPattern::~PulseLEDPattern() {}

PulseLEDPattern::PulseLEDPattern(RGB first_rgb, RGB second_rgb,
                                 unsigned int t_first_hold,
                                 unsigned int t_first_transition,
                                 unsigned int t_second_hold,
                                 unsigned int t_second_transition,
                                 int t_repeat,
                                 RGB final_rgb,
                                 std::shared_ptr<AppFunctionInterface> group)
    : first_rgb_(first_rgb), second_rgb_(second_rgb),
      first_hold_time_(t_first_hold),
      first_transition_time_(t_first_transition),
      second_hold_time_(t_second_hold),
      second_transition_time_(t_second_transition),
      repeat_count_(t_repeat),
      final_rgb_(final_rgb),
      current_state_(IS_IDLE),
      thread_started_(false), LedPattern(group) {
  if (first_hold_time_ < std::chrono::milliseconds(0)) {
    first_hold_time_ = std::chrono::milliseconds(0);
  }
  if (second_hold_time_ < std::chrono::milliseconds(0)) {
    second_hold_time_ = std::chrono::milliseconds(0);
  }
  if (first_transition_time_ < std::chrono::milliseconds(50)) {
    first_transition_time_ = std::chrono::milliseconds(50);
  }
  if (second_transition_time_ < std::chrono::milliseconds(50)) {
    second_transition_time_ = std::chrono::milliseconds(50);
  }
  if (repeat_count_ < 0) {
      repeat_count_ = 0;
  }
}
// Stop any currently running patterns on this pattern's
// group and then start this pattern.
void PulseLEDPattern::Start() {
  if (thread_started_) {
    Stop();
  }
  // Inform our group that we are starting
  group_->StartPattern(this);

  // start a thread, and remember the thread ID
  stop_thread_ = false;
  thread_started_ = true;
  pattern_thread_ = std::thread(&PulseLEDPattern::ThreadFn, this);

  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
}

void PulseLEDPattern::Stop() {
  group_->StopPattern(this);
  if (!thread_started_) {
    return;
  }
  {
    std::unique_lock<std::mutex> lock(pattern_condition_var_mutex_);
    stop_thread_ = true;
    pattern_condition_var_.notify_all();
  }
  pattern_thread_.join();
  thread_started_ = false;
  stop_thread_ = false;
}

// Move LED pattern state machine to next state and set the class's
// next_time_ to the time for the time of the next transition.
void PulseLEDPattern::ThreadFn() {
  if (group_ == NULL) {  // No LED group associated
    thread_started_ = false;
    return;
  }
  std::chrono::milliseconds state_delay;
  float r_delta = 0.0, g_delta = 0.0, b_delta = 0.0;
  float r_cur = 0.0, g_cur = 0.0, b_cur = 0.0;
  int trans_count = 0;
  int transition_steps;
  int iterations = repeat_count_;

  current_state_ = IS_IDLE;
  system_wake_lock_toggle(true, kWakelockGroup, 0);
  while (!stop_thread_) {
    switch (current_state_) {
    case IS_IDLE: {
      current_state_ = IS_FIRST_HOLDING;
      group()->GetLedGroup()->Set(first_rgb_);
      state_delay = first_hold_time_;
    } break;
    case IS_FIRST_HOLDING: {
      // We've finished the first colour pattern.
      // Now initiate the loop to change from the first to the
      // second RGB colour.
      transition_steps = first_transition_time_.count();
      if (transition_steps > 50) {
        transition_steps /= 50;
      } else {
        transition_steps = 1;
      }
      r_delta = (second_rgb_.red_ - first_rgb_.red_) / transition_steps;
      g_delta = (second_rgb_.green_ - first_rgb_.green_) / transition_steps;
      b_delta = (second_rgb_.blue_ - first_rgb_.blue_) / transition_steps;
      r_cur = first_rgb_.red_;
      g_cur = first_rgb_.green_;
      b_cur = first_rgb_.blue_;

      current_state_ = IS_FIRST_TRANSITIONING;
      state_delay = first_transition_time_ / transition_steps;

      trans_count = transition_steps;
    } break;
    case IS_FIRST_TRANSITIONING: {
      trans_count--;
      if (trans_count == 0) {
        group()->GetLedGroup()->Set(second_rgb_);
        current_state_ = IS_SECOND_HOLDING;
        state_delay = second_hold_time_;
      } else {
        r_cur += r_delta;
        g_cur += g_delta;
        b_cur += b_delta;
        // convert the float rgb to int rgb
        RGB temp_rgb(r_cur, g_cur, b_cur);
        group()->GetLedGroup()->Set(temp_rgb);
      }
    } break;
    case IS_SECOND_HOLDING: {
      // We've finished the second colour pattern.
      // Now initiate the loop to change back to the first RGB
      transition_steps = second_transition_time_.count();
      if (transition_steps > 50) {
        transition_steps /= 50;  // convert to 50ms intervals
      } else {
        transition_steps = 1;
      }
      r_delta = (first_rgb_.red_ - second_rgb_.red_) / transition_steps;
      g_delta = (first_rgb_.green_ - second_rgb_.green_) / transition_steps;
      b_delta = (first_rgb_.blue_ - second_rgb_.blue_) / transition_steps;
      r_cur = second_rgb_.red_;
      g_cur = second_rgb_.green_;
      b_cur = second_rgb_.blue_;
      current_state_ = IS_SECOND_TRANSITIONING;
      state_delay = second_transition_time_ / transition_steps;
      trans_count = transition_steps;
    } break;
    case IS_SECOND_TRANSITIONING: {
      trans_count--;
      if (trans_count == 0) {
          // Have we completed our number of repeat cycles?
          if (iterations == 1) {
              group()->GetLedGroup()->Set(final_rgb_);
              stop_thread_ = true;
              break;
          } else {
              if (iterations != 0) {  // if iterations == 0 then repeat forever
                  --iterations;
              }
          }
        group()->GetLedGroup()->Set(first_rgb_);
        current_state_ = IS_FIRST_HOLDING;
        state_delay = first_hold_time_;
      } else {
        r_cur += r_delta;
        g_cur += g_delta;
        b_cur += b_delta;
        // convert the float rgb to int rgb
        RGB temp_rgb(r_cur, g_cur, b_cur);
        group()->GetLedGroup()->Set(temp_rgb);
      }
    } break;

    default:
      break;
    }

    // Wait for the designated time before advancing the pattern state machine.
    // We need to be interruptible, in case of 'stop_pattern'
    {
      std::unique_lock<std::mutex> lock(pattern_condition_var_mutex_);
      if (!stop_thread_) {
        pattern_condition_var_.wait_for(lock, state_delay);
      }
    }
  }
  system_wake_lock_toggle(false, kWakelockGroup, 0);
}

// Implementation for Type 3 patterns (spinning pattern consisting of a head,
// body and background)
TrailLEDPattern::~TrailLEDPattern() {}

// LedPattern class implementation for Type 3 patterns
TrailLEDPattern::TrailLEDPattern(RGB head_rgb, RGB body_rgb, RGB back_rgb,
                                 float head_size, float body_size,
                                 unsigned int initial_angle, float rps,
                                 bool body_grows, int t_repeat_count,
                                 RGB final_rgb,
                                 std::shared_ptr<AppFunctionInterface> group)
    : head_rgb_(head_rgb), body_rgb_(body_rgb), back_rgb_(back_rgb),
      head_size_(head_size), body_size_(body_size),
      initial_angle_(initial_angle), rps_(rps), body_grows_(body_grows),
      repeat_count_(t_repeat_count), final_rgb_(final_rgb),
      thread_started_(false), LedPattern(group) {
  initial_angle_ %= kDegreesInACircle;
  if (repeat_count_ < 0) {
      repeat_count_ = 0;
  }
}
// Stop any currently running patterns on this pattern's
// group and then start this pattern.
void TrailLEDPattern::Start() {
    if (thread_started_) {
      Stop();
    } 
  // Inform our group that we are starting
  group_->StartPattern(this);

  // start a thread, and remember the thread ID
  stop_thread_ = false;
  thread_started_ = true;
  pattern_thread_ = std::thread(&TrailLEDPattern::ThreadFn, this);

  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
}

void TrailLEDPattern::Stop() {
  group_->StopPattern(this);
  if (!thread_started_) {
    return;
  }
  {
    std::unique_lock<std::mutex> lock(pattern_condition_var_mutex_);
    stop_thread_ = true;
    pattern_condition_var_.notify_all();
  }
  pattern_thread_.join();
  thread_started_ = false;
}

void TrailLEDPattern::ThreadFn() {
  if (group_ == NULL) {  // No LED group associated
    thread_started_ = false;
    return;
  }
  float pos = initial_angle_ / kDegreesInACircle;  // convert to ratio for LED group API
  bool fwd = rps_ > 0.0 ? true : false;
  float vel = rps_ / kUpdateRateReciprocal;  // ratios per update rate
  float body_actual_size;
  if (body_grows_) {
    body_actual_size = 0.0;
  } else {
    body_actual_size = body_size_;
  }

  int iterations = std::abs((1000 * repeat_count_) / rps_);  // milliseconds
  iterations = iterations / kUpdateRate;

  system_wake_lock_toggle(true, kWakelockGroup, 0);
  while (!stop_thread_) {
    group()->GetLedGroup()->SetTrail(head_rgb_, body_rgb_, back_rgb_, pos,
                                     head_size_, fwd, body_actual_size);
    pos = pos + vel;

    if (pos > 1.0) {
      pos -= 1.0;
    } else if (pos < 0.0) {
      pos += 1.0;
    }

    if (body_grows_ && body_actual_size < body_size_) {
      body_actual_size += fabs(vel);
      if (body_actual_size > body_size_) {
        body_actual_size = body_size_;
      }
    }
    // We need to be interruptible, in case of 'stop_pattern'
    {
      std::unique_lock<std::mutex> lock(pattern_condition_var_mutex_);
      if (!stop_thread_) {
        pattern_condition_var_.wait_for(lock,
                                      (std::chrono::milliseconds)kUpdateRate);
      }
    }

    // Have we completed our number of repeat cycles?
    if (iterations == 1) {
        group()->GetLedGroup()->Set(final_rgb_);
        stop_thread_ = true;
        break;
    } else {
        if (iterations != 0) {  // if iterations == 0 then repeat forever
            --iterations;
        }
    }
  }
  system_wake_lock_toggle(false, kWakelockGroup, 0);
}

// class DirectionLEDPattern : public LedPattern
DirectionLEDPattern::~DirectionLEDPattern() {}

// LedPattern class implementation for Type 3 patterns
DirectionLEDPattern::DirectionLEDPattern(
    RGB head_rgb, RGB body_rgb, RGB back_rgb,
    float head_size, float body_size,
    bool body_grows,
    float rps,
    int offset_angle,
    std::shared_ptr<AppFunctionInterface> group)
    : head_rgb_(head_rgb), body_rgb_(body_rgb), back_rgb_(back_rgb),
      head_size_(head_size), body_size_(body_size),
      body_grows_(body_grows), rps_(rps),
      offset_angle_(offset_angle),
      thread_started_(false), LedPattern(group) {
  // Normalise the offset angle and make it positive
  offset_angle_ %= kDegreesInACircle;
  if (offset_angle_ < 0) {
      offset_angle_ +=  kDegreesInACircle;
  }
  ADK_LOG_INFO("Direction pattern, offset_angle %d", offset_angle_);
}

// Note target_angle is unsigned
void DirectionLEDPattern::Start(unsigned int target_angle) {
  if (thread_started_) {
    Stop();      // Call Stop() to ensure the thread is in a known state
  }

  target_angle %= kDegreesInACircle;
  target_angle_ = (target_angle + static_cast<unsigned int>(offset_angle_)) % kDegreesInACircle;

  ADK_LOG_INFO("Start direction pattern, adjusted target angle %d", target_angle_);
  group_->StopPattern(this);
  // Inform our group that we are starting
  group_->StartPattern(this);

  // start a thread, and remember the thread ID
  stop_thread_ = false;
  thread_started_ = true;
  pattern_thread_ = std::thread(&DirectionLEDPattern::ThreadFn, this);
  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
}

void DirectionLEDPattern::Stop() {
  group_->StopPattern(this);
  if (!thread_started_) {
    return;
  }
  {
    std::unique_lock<std::mutex> lock(pattern_condition_var_mutex_);
    stop_thread_ = true;
    pattern_condition_var_.notify_all();
  }
  pattern_thread_.join();
  thread_started_ = false;
}

void DirectionLEDPattern::ThreadFn() {
  if (group_ == NULL) {  // No LED group associated
    return;
  }

  if (rps_ == kZeroRps) {  // illegal speed
    return;
  }

  int opposite_angle = target_angle_ + kDegreesInASemicircle;
  opposite_angle %= kDegreesInACircle;
  double pos1 = opposite_angle / (double)kDegreesInACircle;
  double sym = pos1;  // pos2 is the 'middle'

  float vel = fabs(rps_) / kUpdateRateReciprocal;  // degrees per update rate
  float body_actual_size;
  if (body_grows_) {
    body_actual_size = 0.0;
  } else {
    body_actual_size = body_size_;
  }

  int state = IS_HEAD;  // 0 is aiming for target, 1 is body decaying
  int steps = std::abs((kHalfSecondMS  / rps_) / kUpdateRate);  // Iterations in 180 degrees

  system_wake_lock_toggle(true, kWakelockGroup, 0);
  while (!stop_thread_) {
      group()->GetLedGroup()->Set2Trails(head_rgb_, body_rgb_, back_rgb_, pos1,
                                       sym, head_size_, body_actual_size);

      // Update head position for each of the trails
    if (state == IS_HEAD) {  // Head moving towards target
      pos1 = pos1 + vel;
      if (pos1 > 1.0) {
        pos1 -= 1.0;
      }
    }

    // Update body size
    if (state == IS_HEAD) {
      if (body_grows_ && body_actual_size < body_size_) {
        body_actual_size += fabs(vel);
        if (body_actual_size > body_size_) {
          body_actual_size = body_size_;
        }
      }
    } else {
      if (body_grows_ && body_actual_size > 0.0) {
        body_actual_size -= fabs(vel);
        if (body_actual_size < 0.0) {
          body_actual_size = 0.0;
          stop_thread_ = true;  // No need to continue, pattern is complete
        }
      }
    }

    // We need to be interruptible, in case of 'stop_pattern'
    {
      std::unique_lock<std::mutex> lock(pattern_condition_var_mutex_);
      if (!stop_thread_) {
        pattern_condition_var_.wait_for(lock,
                                      (std::chrono::milliseconds) kUpdateRate);
      }
    }
    --steps;
    if (steps == 0) {
      if (state == IS_BODY) {
        stop_thread_ = true;
      } else {
        state = IS_BODY;  // Transition to "head stopped, body shrinking" state
        steps = std::abs((kHalfSecondMS  / rps_) / kUpdateRate);  // Iterate until body consumed
      }
    }
  }
  system_wake_lock_toggle(false, kWakelockGroup, 0);
}

// class ReverseDirectionLEDPattern : public LedPattern
ReverseDirectionLEDPattern::~ReverseDirectionLEDPattern() {}

// LedPattern class implementation for ReverseDirection pattern
ReverseDirectionLEDPattern::ReverseDirectionLEDPattern(
    RGB head_rgb, RGB body_rgb, RGB back_rgb,
    float head_size, float body_size,
    float rps,
    int offset_angle,
    std::shared_ptr<AppFunctionInterface> group)
    : head_rgb_(head_rgb), body_rgb_(body_rgb), back_rgb_(back_rgb),
      head_size_(head_size), body_size_(body_size),
      rps_(rps),
      offset_angle_(offset_angle),
      thread_started_(false), LedPattern(group) {
  // Normalise the offset angle and make it positive
  offset_angle_ %= kDegreesInACircle;
  if (offset_angle_ < 0) {
      offset_angle_ +=  kDegreesInACircle;
  }
}

void ReverseDirectionLEDPattern::Start(unsigned int target_angle) {
  if (thread_started_) {
    Stop();      // Call Stop() to ensure the thread is in a known state
  }

  target_angle %= kDegreesInACircle;
  target_angle_ = (target_angle + static_cast<unsigned int>(offset_angle_)) % kDegreesInACircle;
  ADK_LOG_INFO("Start direction pattern, adjusted target angle %d", target_angle_);

  group_->StopPattern(this);
  // Inform our group that we are starting
  group_->StartPattern(this);

  // start a thread, and remember the thread ID
  stop_thread_ = false;
  thread_started_ = true;
  pattern_thread_ = std::thread(&ReverseDirectionLEDPattern::ThreadFn, this);
  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
}

void ReverseDirectionLEDPattern::Stop() {
  group_->StopPattern(this);
  if (!thread_started_) {
    return;
  }
  {
    std::unique_lock<std::mutex> lock(pattern_condition_var_mutex_);
    stop_thread_ = true;
    pattern_condition_var_.notify_all();
  }
  pattern_thread_.join();
  thread_started_ = false;
}

void ReverseDirectionLEDPattern::ThreadFn() {
  if (group_ == NULL) {  // No LED group associated
    return;
  }

  if (rps_ == kZeroRps) {  // illegal speed
    return;
  }

  int current_angle = target_angle_;  // avoid rounding errors by tracking the current angle in degrees
  float current_head_size = head_size_;

  int opposite_angle = target_angle_;
  target_angle_ += kDegreesInASemicircle;
  target_angle_ %= kDegreesInACircle;
  double pos1; // = opposite_angle / (double)kDegreesInACircle;
  double sym = target_angle_ / (double) kDegreesInACircle;

  double vel = fabs(rps_) / kUpdateRateReciprocal;  // units per update rate
  double angular_vel = fabs(rps_ * 360.0) / kUpdateRateReciprocal;  // degrees per update rate

  float body_actual_size = body_size_;

  // animation is as follows:
  // Start at 'target' angle with head colour and body - potentially even background
  // Move head back towards opposite angle
  // If body reaches opposite then reduce body
  // Head moves until totally gone
  // LED ring is now background colour

  int state = IS_HEAD;
  int steps = std::abs((kSecondMS  / rps_) / kUpdateRate);  // Run for 1 revolution

  int angle_left = kDegreesInASemicircle;  // keep track of degrees remaining; to avoid rounding errors

  system_wake_lock_toggle(true, kWakelockGroup, 0);
  while (!stop_thread_) {
      pos1 = current_angle / (double)kDegreesInACircle;
      group()->GetLedGroup()->Set2Trails(head_rgb_, body_rgb_, back_rgb_, pos1,
                                       sym, current_head_size, body_actual_size);

    if (angle_left > 0) {
        angle_left -= angular_vel;
        if (angle_left <= 0 ) {
            state = IS_BODY;
        }
        current_angle -= angular_vel;
        if (current_angle <= 0.0) {
            current_angle += 360.0;
        }
    }

    if (state == IS_BODY) {
        current_head_size -= fabs(vel);
      if (current_head_size < 0.0 ) {
          current_head_size = 0.0;
          steps = 1;  // run for 1 more iteration
      }
    }

    // We need to be interruptible, in case of 'stop_pattern'
    {
      std::unique_lock<std::mutex> lock(pattern_condition_var_mutex_);
      if (!stop_thread_) {
        pattern_condition_var_.wait_for(lock,
                                      (std::chrono::milliseconds) kUpdateRate);
      }
    }
    --steps;
    if (steps == 0) {
        stop_thread_ = true;
    }
  }
  system_wake_lock_toggle(false, kWakelockGroup, 0);
}

// Impementation for Percentage Indication patterns
PercentLEDPattern::~PercentLEDPattern() {}

PercentLEDPattern::PercentLEDPattern(RGB head_rgb, RGB body_rgb,
                                 unsigned int initial_angle,
                                 int t_timeout, bool clockwise,
                                 RGB final_rgb,
                                 std::shared_ptr<AppFunctionInterface> group)
    : head_rgb_(head_rgb), body_rgb_(body_rgb), back_rgb_(0, 0, 0),
      initial_angle_(initial_angle),
      timeout_(t_timeout), clockwise_(clockwise),
      final_rgb_(final_rgb),
      thread_started_(false), LedPattern(group) {
  initial_angle_ %= kDegreesInACircle;
  if (timeout_ < 0) {
      timeout_ = 0;
  }
}
// Stop any currently running patterns on this pattern's
// group and then start this pattern.
void PercentLEDPattern::Start(unsigned int percent) {
  ADK_LOG_INFO("Percent start; thread_started(%d) = %d", percent, thread_started_);

  if (thread_started_) {
      Stop();
  }
  // Inform our group that we are starting
  group_->StartPattern(this);
  head_size_ = (float)percent/100;
  body_size_ = 1.0 - head_size_;

  // start a thread, and remember the thread ID
  thread_started_ = true;
  stop_thread_ = false;
  pattern_thread_ = std::thread(&PercentLEDPattern::ThreadFn, this);
  ADK_LOG_DEBUG("created pattern ID %x\n", pattern_thread_.get_id());

  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
}

void PercentLEDPattern::Stop() {
  group_->StopPattern(this);
  if (!thread_started_) {
    return;
  }
  ADK_LOG_DEBUG("stop notify (%x)", std::this_thread::get_id());
  {
    std::unique_lock<std::mutex> lck(pattern_condition_var_mutex_);
    // the wait_for() function releases the lock and waits for the cv atomically
    stop_thread_ = true;
    pattern_condition_var_.notify_all();
  }
  pattern_thread_.join();
  ADK_LOG_DEBUG("stop join complete, set var to false (%x)", std::this_thread::get_id());
  thread_started_ = false;
}

void PercentLEDPattern::ThreadFn(void) {
  ADK_LOG_DEBUG("Thread called; my id is %x\n", std::this_thread::get_id());
  if (group_ == NULL) {  // No LED group associated
    return;
  }
  float pos = initial_angle_ / kDegreesInACircle;  // convert to ratio for LED group API
  std::cv_status ret = std::cv_status::no_timeout;
  system_wake_lock_toggle(true, kWakelockGroup, 0);
  ADK_LOG_DEBUG("Percent thread starting; %x \n", std::this_thread::get_id());
  group()->GetLedGroup()->SetTrail(head_rgb_, body_rgb_, back_rgb_, pos,
                                   head_size_, clockwise_, body_size_);
  // We need to be interruptible, in case of 'stop_pattern'
  {
    std::unique_lock<std::mutex> lock(pattern_condition_var_mutex_);
    if (!stop_thread_) {
      ret = pattern_condition_var_.wait_for(lock,
                                    (std::chrono::milliseconds)timeout_);
    }
  }

  if (timeout_ != 0) {
          // if we stopped due to timeout then show final RGB otherwise
          // don't. The use case here is that the user can be pressing
          // vol up/down multiple times and we don't want to see the
          // final RGB before the next percent is displayed.
      if (ret == std::cv_status::timeout) {
        ADK_LOG_DEBUG("Percent thread completed without interruption; (%x) \n", std::this_thread::get_id());
        group()->GetLedGroup()->Set(final_rgb_);
      } else {
        ADK_LOG_DEBUG("Percent thread was interrupted (%x) \n", std::this_thread::get_id());
      }
  }

  ADK_LOG_DEBUG("Percent thread ending; %x\n", std::this_thread::get_id());
  system_wake_lock_toggle(false, kWakelockGroup, 0);
}

// Implementation for Interference Indication patterns
WaveLEDPattern::~WaveLEDPattern() {}

WaveLEDPattern::WaveLEDPattern(RGB first_rgb, RGB second_rgb, RGB final_rgb,
        double peak_spacing, double rps, int initial_angle,
        int timeout_ms,
        std::shared_ptr<AppFunctionInterface> group)
    : first_rgb_(first_rgb), second_rgb_(second_rgb), final_rgb_(final_rgb),
      peak_spacing_(peak_spacing), rps_ (rps),
      initial_angle_(initial_angle),
      timeout_ms_(timeout_ms),
      thread_started_(false), LedPattern(group) {
  thread_started_ = false;
  stop_thread_ = false;
  if (initial_angle < 0) {
    initial_angle = 0;
  }
  initial_angle_ %= kDegreesInACircle;
}

// Stop any currently running patterns on this pattern's
// group and then start this pattern.
void WaveLEDPattern::Start(void) {
    if (thread_started_) {
      Stop();
    }
  // Inform our group that we are starting
  group_->StartPattern(this);

  // start a thread, and remember the thread ID
  stop_thread_ = false;
  thread_started_ = true;
  pattern_thread_ = std::thread(&WaveLEDPattern::ThreadFn, this);

  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
}


void WaveLEDPattern::Stop() {
  group_->StopPattern(this);
  if (!thread_started_) {
    return;
  }
  {
    std::unique_lock<std::mutex> lock(pattern_condition_var_mutex_);
    stop_thread_ = true;
    pattern_condition_var_.notify_all();
  }
  pattern_thread_.join();
  thread_started_ = false;
}

inline double wrapOne( double angle )
{
    return angle - 1.0 * floor( angle );
}
void WaveLEDPattern::ThreadFn() {
  if (group_ == NULL) {  // No LED group associated
      thread_started_ = false;
    return;
  }
  double vel = rps_ / kUpdateRateReciprocal;  // ratios per update rate
  double offset = initial_angle_ / (double)kDegreesInACircle;  // LED Group needs 0 to 1.0

  int loops = timeout_ms_ / kUpdateRate;

  system_wake_lock_toggle(true, kWakelockGroup, 0);
  while (!stop_thread_) {
    group()->GetLedGroup()->SetWave(first_rgb_, second_rgb_,
            offset, peak_spacing_);
    // We need to be interruptible, in case of 'stop_pattern'
    {
      std::unique_lock<std::mutex> lock(pattern_condition_var_mutex_);
      if (!stop_thread_) {
        pattern_condition_var_.wait_for(lock,
                                      (std::chrono::milliseconds)kUpdateRate);
      }
      // stop_thread can be set by the interrupting thread
    }
    offset += vel;
    // keep offset between 0 and 1.
    offset = wrapOne (offset);
    if (timeout_ms_ != 0) {
        --loops;
        if (loops == 0) {
            stop_thread_ = true;
        }
    }
  }
  // Have we completed our number of repeat cycles?
  if (timeout_ms_ != 0) {
      group()->GetLedGroup()->Set(final_rgb_);
  }
  system_wake_lock_toggle(false, kWakelockGroup, 0);
}

// Implementation for Quad Indication patterns
QuadLEDPattern::~QuadLEDPattern() {}

QuadLEDPattern::QuadLEDPattern(RGB first_rgb, RGB second_rgb, RGB back_rgb,
        double head_size, int second_offset,
        double rps,
        int repetitions,
        std::shared_ptr<AppFunctionInterface> group)
    : first_rgb_(first_rgb), second_rgb_(second_rgb), back_rgb_(back_rgb),
      head_size_(head_size), second_offset_(second_offset),
      rps_ (rps),
      repetitions_(repetitions),
      thread_started_(false), LedPattern(group) {
  // Initialise the thread state variables including the flag to stop
  // the LED pattern thread.
  thread_started_ = false;
  stop_thread_ = false;
  if (second_offset_ < 0) {
      second_offset_ = 0;
  } else if (second_offset_ > kDegreesInACircle) {
      second_offset_ = kDegreesInACircle;
  }
  if (repetitions_ < 0) {
      repetitions_ = 0;
  }
  if (head_size_ > 1.0) {
      head_size_ = 1.0;
  } else if (head_size_ < 0.0 ) {
      head_size_ = 0.0;
  }
}

// Stop any currently running patterns on this pattern's
// group and then start this pattern.
void QuadLEDPattern::Start(void) {
    if (thread_started_) {
      Stop();
    }
  // Inform our group that we are starting
  group_->StartPattern(this);

  // start a thread, and remember the thread ID
  stop_thread_ = false;
  thread_started_ = true;
  pattern_thread_ = std::thread(&QuadLEDPattern::ThreadFn, this);

  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
}

void QuadLEDPattern::Stop() {
  group_->StopPattern(this);
  if (!thread_started_) {
    return;
  }
  {
    std::unique_lock<std::mutex> lock(pattern_condition_var_mutex_);
    stop_thread_ = true;
    pattern_condition_var_.notify_all();
  }
  pattern_thread_.join();
  thread_started_ = false;
}

void QuadLEDPattern::ThreadFn() {
  if (group_ == NULL) {  // No LED group associated
      thread_started_ = false;
    return;
  }
  double vel = rps_ / kUpdateRateReciprocal;  // ratios per update rate
  int offset = 0;

  bool toggle = false;
  int loops = repetitions_;

  // animation consists of 2 lots of 2 steps.
  // First, the head starts at pos 0, and moves to 0.25 (ie, 1 quarter circle)
  // Once at 0.25, the direction is reversed and the head moves back to 0.
  // After completing 1 "there and back" animation, the starting point is
  // changed from "offset 0" in the LED group to the variable offset as
  // supplied when the pattern was created. The control of these 2 offsets
  // is handled with the "toggle" flag.
  //
  // The LED group should set LEDs from 0.25 to head to back_rgb
  // Then from head to head - head_length to head_rgb
  // Then set the rest until 0 to body_rgb.

  int animation_sm = 0; // 0 = moving to target, 1 = moving back to origin
  double head_pos = 0.0;
  int frame_wait = 0;  // Used to pause the animation

  system_wake_lock_toggle(true, kWakelockGroup, 0);
  while (!stop_thread_) {
    group()->GetLedGroup()->SetQuad(first_rgb_, second_rgb_, back_rgb_,
            head_pos, head_size_, offset / 360.0);
    // We need to be interruptible, in case of 'stop_pattern'
    {
      std::unique_lock<std::mutex> lock(pattern_condition_var_mutex_);
      if (!stop_thread_) {
        pattern_condition_var_.wait_for(lock,
                                      (std::chrono::milliseconds)kUpdateRate);
      }
      // stop_thread can be set by the interrupting thread
    }

    if (frame_wait == 0) {
        head_pos += vel;
        // Move in one direction until the head is near the end but
        // not out of sight then change direction and repeat.
        // Check 1: Have we moved "there"?
        if (head_pos >= kQuadReturnPoint) {
            head_pos = kQuadReturnPoint;
            vel = -vel;
            // Set the animation pause duration
            frame_wait = (head_size_ * 1000.0) / kUpdateRate;
        } else if (head_pos < 0.0) {  // Check 2, have we moved "back"?
            head_pos = 0.0;
            vel = -vel;
            // Set the animation pause duration
            frame_wait = (head_size_ * 1000.0) / kUpdateRate;
            --loops;
            // We have completed a "there-and-back" phase, now toggle
            // between the two offsets which define where "LED 0" is.
            if (toggle) {
                offset = second_offset_;
            } else {
                offset = 0;
            }
            toggle = !toggle;
        }
    } else {
        // Do nothing; this pauses the animation.
        --frame_wait;
    }

    // Now check if we have completed all the repetitions as long as we
    // are not in infinite loop mode.
    if (repetitions_ && (loops == 0)) {
      stop_thread_ = true;
      group()->GetLedGroup()->SetQuad(first_rgb_, second_rgb_, back_rgb_,
              0.0, head_size_, offset);
    }
  }
  system_wake_lock_toggle(false, kWakelockGroup, 0);
}

AppFunctionInterface::~AppFunctionInterface() {}

// Stop any currently executing pattern on this Function
// and record the one that's starting
void AppFunctionInterface::StartPattern(LedPattern *p) {
  if (current_pattern_ != nullptr) {
    if (current_pattern_ != p) {
      current_pattern_->Stop();
    }
  }

  current_pattern_ = p;
}

void AppFunctionInterface::StopPattern(LedPattern *p) {
  // Free all patterns
  if (current_pattern_ != nullptr) {
    // Avoid circular dependencies
    if (current_pattern_ != p) {
      current_pattern_->Stop();
    }
  } else {
    current_pattern_ = nullptr;
  }
}

}  // namespace led
}  // namespace adk
