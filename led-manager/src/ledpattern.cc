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

LedPattern::~LedPattern() {
}

void LedPattern::SetName(std::string name) {
  ADK_LOG_DEBUG("Set name to %s", name.c_str());
  name_ = name;
}

void LedPattern::Suspend() {
  std::unique_lock<std::mutex> lock(pattern_condition_var_mutex_);
  req_ = SUSPEND_PATTERN;
  ADK_LOG_INFO("Send SUSPEND thread command I am %s", name_.c_str());
  pattern_condition_var_.notify_all();
}

  //!< Resume the LED pattern; derived patterns must check for timeouts upon resume
void LedPattern::Resume() {
  std::unique_lock<std::mutex> lock(pattern_condition_var_mutex_);
  if (pattern_suspended_) {
    ADK_LOG_INFO("Send RESUME thread command I am %s", name_.c_str());
    req_ = RESUME_PATTERN;
    pattern_condition_var_.notify_all();
  }
}

void LedPattern::StopAll() {
  group_->StopAllPatterns(this);
}

void LedPattern::Stop() {
  if (!thread_started_) {
    ADK_LOG_DEBUG("Stop %s, but pattern not already started", name_.c_str());
    return;
  }
  {
    std::unique_lock<std::mutex> lock(pattern_condition_var_mutex_);
    req_ = STOP_PATTERN;
    ADK_LOG_DEBUG("Send STOP thread command I am %s", name_.c_str());
    pattern_condition_var_.notify_all();
  }
}

void LedPattern::EndThread() {
  if (thread_started_) {
    pattern_thread_.join();
    thread_started_ = false;
  }
  freeable_ = true;
}

/// Common function before informing the LED Group that this pattern
/// wish to start running.
void LedPattern::PreStart(int priority) {
  freeable_ = false;
  /// If this particular pattern was already running, then we
  /// should just inform the FN Group Queue manager that it
  /// should not replace the queue head with the new pattern.
  /// Instead, when the queue manager is notified that the
  /// existing thread has stopped, it should simply allow the
  /// same LED pattern thread to re-start.
  ADK_LOG_DEBUG("Prestart %s", name_.c_str());

  if (thread_started_) {
    pattern_replacement_ = true;
    Stop();  // This stops the thread and informs the Group queue manager,
             // but because pattern_replacement_ is set, the queue manager
             // ignores the PatternStopped signal. So we must stop the
             // thread ourselves and then restart it, to ensure that all
             // variables are set to their default values.
    EndThread();
    pattern_replacement_ = false;
  }
  // Set the pattern priority
  priority_ = priority;
  // Inform our group that we are starting; StartPattern() will return a
  // flag saying if we should start in a suspended state or note, for
  // example if a higher priority pattern is already running.
  pattern_suspended_ = group_->StartPattern(this);
  if (pattern_suspended_) {
    req_ = SUSPEND_PATTERN;
  } else {
    req_ = NO_REQ;
  }
  stop_thread_ = false;
}

/** CheckForCommands manages execution of this pattern.
  * It performs 2 function: it checks if a command has been received from the
  * LED manager system to signal that we should terminate or suspend the pattern.
  * Depending on the recieved command, the function sets the flag variables that
  * each LED pattern thread uses to control its animation state.
  *
  * Returns TRUE if a command was received. If timeout is <= 0 then we just wait for a command
  **/
bool LedPattern::CheckForCommands(std::chrono::milliseconds timeout) {
  std::cv_status ret = std::cv_status::no_timeout;
  std::unique_lock<std::mutex> lock(pattern_condition_var_mutex_);
    // We check if req_ was set here before entering the lock in case the other thread
    // called the CV write function just before the wait_for call here which would
    // otherwise cause this thread to miss the request.
  if (req_ == NO_REQ) {
    if (timeout <= std::chrono::milliseconds(0)) {
      pattern_condition_var_.wait(lock);
    } else {
      ret = pattern_condition_var_.wait_for(lock, timeout);
    }
  }
  cmd_copy_ = req_;
  req_ = NO_REQ;
// At this stage we are running again, either because of the timeout
// or because of an incoming instruction.
// That instruction might be stop, pause or resume
// If we get SUSPEND then stay in this loop. Any other command exits.
  if (ret == std::cv_status::no_timeout) {
    switch (cmd_copy_) {
      case STOP_PATTERN:
        ADK_LOG_DEBUG("got STOP command, set stop_thread_ = true");
        stop_thread_ = true;
        break;
      case SUSPEND_PATTERN:
        ADK_LOG_DEBUG("got suspend");
        pattern_suspended_ = true;
        break;
      case RESUME_PATTERN:
        ADK_LOG_DEBUG("got resume for %s", name_.c_str());
        pattern_suspended_ = false;
        break;
      default:
        ADK_LOG_INFO("Unexpected thread command %d for %s", cmd_copy_, name_.c_str());
        break;
    }
  }
  return ret == std::cv_status::no_timeout;
}

BasicLEDPattern::BasicLEDPattern(unsigned int t_on, unsigned int t_off,
                                 unsigned int t_delay, int repetitions,
                                 std::shared_ptr<AppFunctionInterface> group)
    : LedPattern(group),
      on_time_(t_on), off_time_(t_off), delay_time_(t_delay),
      on_rgb_(0, 0, 0), off_rgb_(0, 0, 0), use_rgb_(false),
      repeat_count_init_(repetitions), current_state_(IS_IDLE) {
        LedPattern::SetName("basic");
}


BasicLEDPattern::BasicLEDPattern(unsigned int t_on, unsigned int t_off,
                                unsigned int t_delay, int repetitions,
                                RGB t_on_rgb, RGB t_off_rgb,
                                std::shared_ptr<AppFunctionInterface> group)
    : LedPattern(group),
      on_time_(t_on), off_time_(t_off), delay_time_(t_delay),
      on_rgb_(t_on_rgb), off_rgb_(t_off_rgb), use_rgb_(true),
      repeat_count_init_(repetitions), current_state_(IS_IDLE) {
        LedPattern::SetName("basic rgb");
}

BasicLEDPattern::~BasicLEDPattern() {}

// Stop any currently running patterns on this pattern's
// group and then start this pattern.
void BasicLEDPattern::Start(int priority) {
  PreStart(priority);
  // start a thread, and remember the thread ID
  pattern_thread_ = std::thread(&BasicLEDPattern::ThreadFn, this);
  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
  thread_started_ = true;
}

// Move LED pattern state machine to next state and set the class's
// next_time_ to the time for the time of the next transition.
// Return FALSE if the end of the pattern was reached.
void BasicLEDPattern::ThreadFn() {
  if (group_ == NULL) {  // No LED group associated
    group()->PatternStopped(this);
    return;
  }
  std::chrono::milliseconds state_delay = std::chrono::milliseconds(50);
  system_wake_lock_toggle(true, kWakelockGroup, 0);
  while (!stop_thread_) {
    if (pattern_suspended_) {
      state_delay = std::chrono::milliseconds(0); 
    } else
    {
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
      }
      break;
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
      }
      break;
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
      }
      break;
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
        }
      break;
      default:
      break;
    }
    } // if ! suspended
    CheckForCommands(state_delay);
  }
  ADK_LOG_DEBUG("End of BASIC");
  group()->PatternStopped(this);
  system_wake_lock_toggle(false, kWakelockGroup, 0);
}

StaticLEDPattern::StaticLEDPattern(RGB t_rgb,
                                std::shared_ptr<AppFunctionInterface> group)
    : LedPattern(group),
      rgb_(t_rgb) {
  LedPattern::SetName("static");
}

StaticLEDPattern::~StaticLEDPattern() {}

// Stop any currently running patterns on this pattern's
// group and then start this pattern.
void StaticLEDPattern::Start(int priority) {
  // Inform our group that we are starting
  PreStart(priority);
  if (!pattern_suspended_) {
    group_->GetLedGroup()->Set(rgb_);
  }
  thread_started_ = false;
  group()->PatternStopped(this);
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
    : LedPattern(group),
      first_rgb_(first_rgb), second_rgb_(second_rgb),
      final_rgb_(final_rgb),
      first_hold_time_(t_first_hold),
      first_transition_time_(t_first_transition),
      second_hold_time_(t_second_hold),
      second_transition_time_(t_second_transition),
      repeat_count_(t_repeat),
      current_state_(IS_IDLE) {
        LedPattern::SetName("pulse");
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
void PulseLEDPattern::Start(int priority) {
  PreStart(priority);
  thread_started_ = true;
  pattern_thread_ = std::thread(&PulseLEDPattern::ThreadFn, this);
  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
}

// Animation thread for the Pulse pattern. 
// The thread handles the implementation of the 4 phases as described in ledpattern.h
void PulseLEDPattern::ThreadFn() {
  if (group_ == NULL) {  // No LED group associated
    group()->PatternStopped(this);
    return;
  }
  std::chrono::milliseconds state_delay_copy;
  std::chrono::milliseconds state_delay;
  bool once = false;

  float r_delta = 0.0, g_delta = 0.0, b_delta = 0.0;
  float r_cur = 0.0, g_cur = 0.0, b_cur = 0.0;
  int trans_count = 0;
  int transition_steps;
  int iterations = repeat_count_;

  current_state_ = IS_IDLE;
  system_wake_lock_toggle(true, kWakelockGroup, 0);
  // Calculate the expected end time for the patten. We should expect that the time
  // will be the sum of the 4 phases of a pulse multipled by the number of iterations,
  // but there are additional delays between each phase due to the loop processing
  // and other system loading. To ensure that the pattern does not end abnormally
  // early in terms of completing all the phases, we add 500ms per iteration.
  std::chrono::system_clock::time_point future = std::chrono::system_clock::now() +
          iterations * (first_transition_time_ + second_transition_time_ +
                          first_hold_time_ + second_hold_time_ +
                          std::chrono::milliseconds(500));
  std::chrono::system_clock::time_point start = std::chrono::system_clock::now();
  while (!stop_thread_) {
    if (pattern_suspended_) {
      if (!once) {
        once = true;
        // Copy the calculated delay because we don't calculate the delay every
        // iteration unlike other LED patterns. If we were suspended we need to
        // reset state_delay to the correct value based on current_state_.
        // The once flag simply ensure that we only take a copy once.
        state_delay_copy = state_delay;
      }
      std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
      state_delay = std::chrono::duration_cast<std::chrono::milliseconds>(future - now);
      // We might now be beyond the expected pattern end time due to processing after
      // the previous CheckForCommands. Only check this if we are configured to repeat.
      if (repeat_count_ && (state_delay <= std::chrono::milliseconds(0))) {
        stop_thread_ = true;
        break;
      }
    }
    else {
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
          // Calculate the amount to adjust RGB by each teration of the ramp phase
          // from first_rgb to second_rgb.
          r_delta = (second_rgb_.red_ - first_rgb_.red_) / transition_steps;
          g_delta = (second_rgb_.green_ - first_rgb_.green_) / transition_steps;
          b_delta = (second_rgb_.blue_ - first_rgb_.blue_) / transition_steps;
          r_cur = first_rgb_.red_;
          g_cur = first_rgb_.green_;
          b_cur = first_rgb_.blue_;

          current_state_ = IS_FIRST_TRANSITIONING;
          state_delay = first_transition_time_ / transition_steps;

          trans_count = transition_steps;
        }  // Fallthrough so we set the LED group colour on the 1st iteration of the 1st phase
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
          // Now initiate the loop to change back to the first RGB.
          transition_steps = second_transition_time_.count();
          if (transition_steps > 50) {
            transition_steps /= 50;  // convert to 50ms intervals
          } else {
            transition_steps = 1;
          }
          // Calculate the amount to adjust RGB by each teration of the ramp phase
          // from second_rgb back to first_rgb.
          r_delta = (first_rgb_.red_ - second_rgb_.red_) / transition_steps;
          g_delta = (first_rgb_.green_ - second_rgb_.green_) / transition_steps;
          b_delta = (first_rgb_.blue_ - second_rgb_.blue_) / transition_steps;
          r_cur = second_rgb_.red_;
          g_cur = second_rgb_.green_;
          b_cur = second_rgb_.blue_;
          current_state_ = IS_SECOND_TRANSITIONING;
          state_delay = second_transition_time_ / transition_steps;
          trans_count = transition_steps;
        }  // Fallthrough so we set the LED group colour on the 1st iteration of the 2nd phase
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
    }

    if (!CheckForCommands(state_delay)) {  // Timeout
      if (iterations && (std::chrono::system_clock::now() >= future)) {
        group()->GetLedGroup()->Set(final_rgb_);
        stop_thread_ = true;
      }
    } else {  // Command was received
      if (once && !pattern_suspended_) {
        once = false;
        state_delay = state_delay_copy;
      }
    }
  }
  group()->PatternStopped(this);
  system_wake_lock_toggle(false, kWakelockGroup, 0);
}

// Implementation for Trail patterns (spinning pattern consisting of a head,
// body and background)
TrailLEDPattern::~TrailLEDPattern() {}

TrailLEDPattern::TrailLEDPattern(RGB head_rgb, RGB body_rgb, RGB back_rgb,
                                 float head_size, float body_size,
                                 unsigned int initial_angle, float rps,
                                 bool body_grows, int t_repeat_count,
                                 RGB final_rgb,
                                 std::shared_ptr<AppFunctionInterface> group)
    : LedPattern(group),
      head_rgb_(head_rgb), body_rgb_(body_rgb), back_rgb_(back_rgb),
      final_rgb_(final_rgb),
      initial_angle_(initial_angle),
      repeat_count_(t_repeat_count),
      rps_(rps),
      head_size_(head_size), body_size_(body_size),
      body_grows_(body_grows) {
        LedPattern::SetName("trail");
  initial_angle_ %= kDegreesInACircle;
  if (repeat_count_ < 0) {
      repeat_count_ = 0;
  }
}

void TrailLEDPattern::Start(int priority) {
  PreStart(priority);
  thread_started_ = true;
  pattern_thread_ = std::thread(&TrailLEDPattern::ThreadFn, this);
  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
}

void TrailLEDPattern::ThreadFn() {
  if (group_ == NULL) {  // No LED group associated
    group()->PatternStopped(this);
    return;
  }
  float pos = initial_angle_ / kDegreesInACircle;  // convert to ratio for LED group API
  bool fwd = rps_ > 0.0 ? true : false;
  float vel = rps_ / kUpdateRateReciprocal;  // ratios per update rate
  float body_actual_size;
  std::chrono::milliseconds delay;
  if (body_grows_) {
    body_actual_size = 0.0;
  } else {
    body_actual_size = body_size_;
  }

  int iterations = std::abs((1000 * repeat_count_) / rps_);  // milliseconds
  std::chrono::system_clock::time_point future = std::chrono::system_clock::now() +
          std::chrono::milliseconds(iterations);
  iterations = iterations / kUpdateRate;

  system_wake_lock_toggle(true, kWakelockGroup, 0);
  while (!stop_thread_) {
    if (pattern_suspended_) {
      std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
      delay = std::chrono::duration_cast<std::chrono::milliseconds>(future - now);
      // We might now be beyond the expected pattern end time due to processing after
      // the previous CheckForCommands.
      if (repeat_count_ && (delay <= std::chrono::milliseconds(0))) {
        stop_thread_ = true;
        break;
      }
    } else {
      delay = (std::chrono::milliseconds)kUpdateRate;
      group()->GetLedGroup()->SetTrail(head_rgb_, body_rgb_, back_rgb_, pos,
                                     head_size_, fwd, body_actual_size);
    }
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

    if (!CheckForCommands(delay)) {
      if (iterations && (std::chrono::system_clock::now() > future)) {
          stop_thread_ = true;
      }
    }
        // Have we completed our number of repeat cycles?
    if (iterations == 1) {
        if (!pattern_suspended_) {
          group()->GetLedGroup()->Set(final_rgb_);
        }
        stop_thread_ = true;
        break;
    } else {
        if (iterations != 0) {  // if iterations == 0 then repeat forever
            --iterations;
        }
    }
  }
  group()->PatternStopped(this);
  system_wake_lock_toggle(false, kWakelockGroup, 0);
}

// class DirectionLEDPattern : public LedPattern
DirectionLEDPattern::~DirectionLEDPattern() {}

DirectionLEDPattern::DirectionLEDPattern(
    RGB head_rgb, RGB body_rgb, RGB back_rgb,
    float head_size, float body_size,
    bool body_grows,
    float rps,
    int offset_angle,
    std::shared_ptr<AppFunctionInterface> group)
    : LedPattern(group),
      head_rgb_(head_rgb), body_rgb_(body_rgb), back_rgb_(back_rgb),
      offset_angle_(offset_angle),
      rps_(rps),
      head_size_(head_size), body_size_(body_size),
      body_grows_(body_grows) {
        LedPattern::SetName("direction");
  // Normalise the offset angle and make it positive
  offset_angle_ %= kDegreesInACircle;
  if (offset_angle_ < 0) {
      offset_angle_ +=  kDegreesInACircle;
  }
  ADK_LOG_INFO("Direction pattern, offset_angle %d", offset_angle_);
}

// Note target_angle is unsigned
void DirectionLEDPattern::Start(unsigned int target_angle, int priority) {
  PreStart(priority);

  target_angle %= kDegreesInACircle;
  target_angle_ = (target_angle + static_cast<unsigned int>(offset_angle_)) % kDegreesInACircle;

  ADK_LOG_INFO("Start direction pattern, adjusted target angle %d", target_angle_);
  thread_started_ = true;
  pattern_thread_ = std::thread(&DirectionLEDPattern::ThreadFn, this);
  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
}

void DirectionLEDPattern::ThreadFn() {
  if (group_ == NULL) {
    group()->PatternStopped(this);
    return;
  }

  if (rps_ == kZeroRps) {  // illegal speed
    group()->PatternStopped(this);
    return;
  }

  int opposite_angle = target_angle_ + kDegreesInASemicircle;
  opposite_angle %= kDegreesInACircle;
  double pos1 = opposite_angle / (double)kDegreesInACircle;
  double sym = pos1;  // pos2 is the 'middle'
  std::chrono::milliseconds delay;

  float vel = fabs(rps_) / kUpdateRateReciprocal;  // degrees per update rate
  float body_actual_size;
  if (body_grows_) {
    body_actual_size = 0.0;
  } else {
    body_actual_size = body_size_;
  }

  int state = IS_HEAD;  // 0 is aiming for , 1 is body decaying
  int steps = std::abs((kHalfSecondMS  / rps_) / kUpdateRate);  // Run for 1 revolution
  steps++;  // Because we need to reach the target angle not stop just before it.
  std::chrono::system_clock::time_point future = std::chrono::system_clock::now() +
          steps * (std::chrono::milliseconds(kUpdateRate));
  system_wake_lock_toggle(true, kWakelockGroup, 0);
  while (!stop_thread_) {
    if (pattern_suspended_) {
      std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
      delay = std::chrono::duration_cast<std::chrono::milliseconds>(future - now);
      // We might now be beyond the expected pattern end time due to processing after
      // the previous CheckForCommands.
      if (delay <= std::chrono::milliseconds(0)) {
        stop_thread_ = true;
        break;
      }
    } else {
      delay = (std::chrono::milliseconds)kUpdateRate;
      group()->GetLedGroup()->Set2Trails(head_rgb_, body_rgb_, back_rgb_, pos1,
                                       sym, head_size_, body_actual_size);
    }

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

    if (!CheckForCommands(delay)) {
      if (std::chrono::system_clock::now() > future) {
          stop_thread_ = true;
      }
    }

    if (steps == 0) {
      if (state == IS_BODY) {
        stop_thread_ = true;
      } else {
        state = IS_BODY;  // Transition to "head stopped, body shrinking" state
        steps = std::abs((kHalfSecondMS  / rps_) / kUpdateRate);  // Iterate until body consumed
      }
    }
    --steps;
  }
  ADK_LOG_DEBUG("Direction stopped");
  group()->PatternStopped(this);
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
    : LedPattern(group),
      head_rgb_(head_rgb), body_rgb_(body_rgb), back_rgb_(back_rgb),
      offset_angle_(offset_angle),
      rps_(rps),
      head_size_(head_size),
      body_size_(body_size) {
      LedPattern::SetName("reverse direction");
  // Normalise the offset angle and make it positive
  offset_angle_ %= kDegreesInACircle;
  if (offset_angle_ < 0) {
      offset_angle_ +=  kDegreesInACircle;
  }
}

void ReverseDirectionLEDPattern::Start(unsigned int target_angle, int priority) {
  PreStart(priority);

  target_angle %= kDegreesInACircle;
  target_angle_ = (target_angle + static_cast<unsigned int>(offset_angle_)) % kDegreesInACircle;
  ADK_LOG_INFO("Start direction pattern, adjusted target angle %d", target_angle_);

  thread_started_ = true;
  pattern_thread_ = std::thread(&ReverseDirectionLEDPattern::ThreadFn, this);
  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
}

void ReverseDirectionLEDPattern::ThreadFn() {
  if (group_ == NULL) { 
    group()->PatternStopped(this);
    return;
  }

  if (rps_ == kZeroRps) {  // illegal speed
    group()->PatternStopped(this);
    return;
  }

  int current_angle = target_angle_;  // avoid rounding errors by tracking the current angle in degrees
  float current_head_size = head_size_;
  std::chrono::milliseconds delay;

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
  steps++;  // Because we need to reach the target angle not stop just before it.

  int angle_left = kDegreesInASemicircle;  // keep track of degrees remaining; to avoid rounding errors
  // We calculate the future time when this thread should have finished; this is so that
  // if we get a suspend command, we can sleep until the expected time when the pattern
  // would have ended.
  std::chrono::system_clock::time_point future = std::chrono::system_clock::now() +
                                   steps * (std::chrono::milliseconds(kUpdateRate));
  system_wake_lock_toggle(true, kWakelockGroup, 0);
  while (!stop_thread_) {
    if (pattern_suspended_) {
      std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
      delay = std::chrono::duration_cast<std::chrono::milliseconds>(future - now);
      // We might now be beyond the expected pattern end time due to processing after
      // the previous CheckForCommands.
      if (delay <= std::chrono::milliseconds(0)) {
        stop_thread_ = true;
        break;
      }
    } else {
      delay = (std::chrono::milliseconds)kUpdateRate;

      pos1 = current_angle / (double)kDegreesInACircle;
      group()->GetLedGroup()->Set2Trails(head_rgb_, body_rgb_, back_rgb_, pos1,
                                       sym, current_head_size, body_actual_size);
    }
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

    if (!CheckForCommands(delay)) {
      // If we were not interrupted by receiving a command (ie the
      // wait timeout expired), check if the time now if beyond the
      // expected pattern end time. If so, stop.
      if (std::chrono::system_clock::now() > future) {
          stop_thread_ = true;
      }
    }

    --steps;
    if (steps == 0) {
        stop_thread_ = true;
    }
  }
  group()->PatternStopped(this);
  system_wake_lock_toggle(false, kWakelockGroup, 0);
}

// Impementation for Percentage Indication patterns
PercentLEDPattern::~PercentLEDPattern() {}

PercentLEDPattern::PercentLEDPattern(RGB head_rgb, RGB body_rgb,
                                 unsigned int initial_angle,
                                 int t_timeout, bool clockwise,
                                 RGB final_rgb,
                                 std::shared_ptr<AppFunctionInterface> group)
    : LedPattern(group),
      head_rgb_(head_rgb), body_rgb_(body_rgb), back_rgb_(0, 0, 0),
      final_rgb_(final_rgb),
      initial_angle_(initial_angle),
      timeout_(t_timeout), clockwise_(clockwise) {
  LedPattern::SetName("percent");
  initial_angle_ %= kDegreesInACircle;
  if (timeout_ < 0) {
      timeout_ = 0;
  }
}
// Stop any currently running patterns on this pattern's
// group and then start this pattern.
void PercentLEDPattern::Start(unsigned int percent, int priority) {
  PreStart(priority);

  head_size_ = (float)percent/100;
  body_size_ = 1.0 - head_size_;

  // start a thread, and remember the thread ID
  thread_started_ = true;
  pattern_thread_ = std::thread(&PercentLEDPattern::ThreadFn, this);

  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
}

void PercentLEDPattern::ThreadFn(void) {
  if (group_ == NULL) {
    group()->PatternStopped(this);
    return;
  }
  float pos = initial_angle_ / kDegreesInACircle;  // convert to ratio for LED group API
  bool cmd_received;
  std::chrono::milliseconds delay;
  std::chrono::system_clock::time_point future = std::chrono::system_clock::now() +
          std::chrono::milliseconds(timeout_);
  system_wake_lock_toggle(true, kWakelockGroup, 0);
  while (!stop_thread_) {
    // We recalculate the delay every time because we may have been suspended previously and resumed,
    // So we don't want to just use the timeout_ value again.
    std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
    delay = std::chrono::duration_cast<std::chrono::milliseconds>(future - now);
    // We might now be beyond the expected pattern end time due to processing after
    // the previous CheckForCommands.
    if (pattern_suspended_) {
      if (timeout_ && (delay <= std::chrono::milliseconds(0))) {
        stop_thread_ = true;
        break;
      }
    } else {
      group()->GetLedGroup()->SetTrail(head_rgb_, body_rgb_, back_rgb_, pos,
                                     head_size_, clockwise_, body_size_);
    }
    // We need to be interruptible, in case of 'stop_pattern'
    cmd_received = CheckForCommands(delay);
    if (timeout_ != 0) {
      // if we stopped due to timeout then check if we are still suspended
      // and if not, show final RGB.
      // The use case here is that the user can be pressing
      // vol up/down multiple times and we don't want to see the
      // final RGB before the next percent is displayed.
      if (!cmd_received) {
        if (std::chrono::system_clock::now() >= future) {
          stop_thread_ = true;
        }
        if (!pattern_suspended_) {
          group()->GetLedGroup()->Set(final_rgb_);
          stop_thread_ = true;
        }
      }
    }
  }
  group()->PatternStopped(this);
  system_wake_lock_toggle(false, kWakelockGroup, 0);
}

// Implementation for Interference Indication patterns
WaveLEDPattern::~WaveLEDPattern() {}

WaveLEDPattern::WaveLEDPattern(RGB first_rgb, RGB second_rgb, RGB final_rgb,
        double peak_spacing, double rps, int initial_angle,
        int timeout_ms,
        std::shared_ptr<AppFunctionInterface> group)
    : LedPattern(group),
      first_rgb_(first_rgb), second_rgb_(second_rgb), final_rgb_(final_rgb),
      initial_angle_(initial_angle),
      timeout_ms_(timeout_ms),
      rps_(rps),
      peak_spacing_(peak_spacing) {
  LedPattern::SetName("wave");
  if (initial_angle < 0) {
    initial_angle = 0;
  }
  initial_angle_ %= kDegreesInACircle;
}

void WaveLEDPattern::Start(int priority) {
  PreStart(priority);
  thread_started_ = true;
  pattern_thread_ = std::thread(&WaveLEDPattern::ThreadFn, this);
  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
}

inline double wrapOne( double angle )
{
    return angle - 1.0 * floor( angle );
}
void WaveLEDPattern::ThreadFn() {
  if (group_ == NULL) {
    group()->PatternStopped(this);
    return;
  }
  double vel = rps_ / kUpdateRateReciprocal;  // ratios per update rate
  double offset = initial_angle_ / (double)kDegreesInACircle;  // LED Group needs 0 to 1.0
  int loops = timeout_ms_ / kUpdateRate;
  std::chrono::milliseconds delay;
  std::chrono::system_clock::time_point future = std::chrono::system_clock::now() +
                    std::chrono::milliseconds(timeout_ms_);

  system_wake_lock_toggle(true, kWakelockGroup, 0);
  while (!stop_thread_) {
    if (pattern_suspended_) {
      std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
      delay = std::chrono::duration_cast<std::chrono::milliseconds>(future - now);
      // We might now be beyond the expected pattern end time due to processing after
      // the previous CheckForCommands.
      if (timeout_ms_ && (delay <= std::chrono::milliseconds(0))) {
        stop_thread_ = true;
        break;
      }
    } else {
      delay = (std::chrono::milliseconds)kUpdateRate;
      group()->GetLedGroup()->SetWave(first_rgb_, second_rgb_,
            offset, peak_spacing_);
    }
    if (!CheckForCommands(delay)) {
      if (timeout_ms_ && (std::chrono::system_clock::now() > future)) {
          stop_thread_ = true;
      }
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
  if ((!pattern_suspended_) && (timeout_ms_ != 0)) {
      group()->GetLedGroup()->Set(final_rgb_);
  }
  group()->PatternStopped(this);
  system_wake_lock_toggle(false, kWakelockGroup, 0);
}

// Implementation for Quad Indication patterns
QuadLEDPattern::~QuadLEDPattern() {}

QuadLEDPattern::QuadLEDPattern(RGB first_rgb, RGB second_rgb, RGB back_rgb,
        double head_size, int second_offset,
        double rps,
        int repetitions,
        std::shared_ptr<AppFunctionInterface> group)
    : LedPattern(group),
      first_rgb_(first_rgb), second_rgb_(second_rgb), back_rgb_(back_rgb),
      head_size_(head_size), second_offset_(second_offset),
      rps_ (rps),
      repetitions_(repetitions) {
  LedPattern::SetName("quad");
  // Initialise the thread state variables including the flag to stop
  // the LED pattern thread.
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
void QuadLEDPattern::Start(int priority) {
  PreStart(priority);
  // Inform our group that we are starting
  pattern_suspended_ = group_->StartPattern(this);

  thread_started_ = true;
  pattern_thread_ = std::thread(&QuadLEDPattern::ThreadFn, this);
  pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
}

void QuadLEDPattern::ThreadFn() {
  if (group_ == NULL) { 
    group()->PatternStopped(this);
    return;
  }
  double vel = rps_ / kUpdateRateReciprocal;  // ratios per update rate
  int offset = 0;
  std::chrono::milliseconds delay;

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

  double head_pos = 0.0;
  int frame_wait = 0;  // Used to pause the animation
  std::chrono::system_clock::time_point future = std::chrono::system_clock::now() +
                    loops * (std::chrono::milliseconds(kUpdateRate));
  system_wake_lock_toggle(true, kWakelockGroup, 0);
  while (!stop_thread_) {
    if (pattern_suspended_) {
      std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
      delay = std::chrono::duration_cast<std::chrono::milliseconds>(future - now);
      // We might now be beyond the expected pattern end time due to processing after
      // the previous CheckForCommands.
      if (repetitions_ && (delay <= std::chrono::milliseconds(0))) {
        stop_thread_ = true;
        break;
      }
    } else {
      delay = (std::chrono::milliseconds)kUpdateRate;
      group()->GetLedGroup()->SetQuad(first_rgb_, second_rgb_, back_rgb_,
            head_pos, head_size_, offset / 360.0);
    }
    // We need to be interruptible, in case of 'stop_pattern'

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
    if (!CheckForCommands(delay)) {
       if (repetitions_ && (std::chrono::system_clock::now() > future)) {
          stop_thread_ = true;
      }
    }

    // Now check if we have completed all the repetitions as long as we
    // are not in infinite loop mode.
    if (repetitions_ && (loops == 0)) {
      stop_thread_ = true;
      if (!pattern_suspended_) {
        group()->GetLedGroup()->SetQuad(first_rgb_, second_rgb_, back_rgb_,
              0.0, head_size_, offset);
      }
    }
  }
  group()->PatternStopped(this);
  system_wake_lock_toggle(false, kWakelockGroup, 0);
}

AppFunctionInterface::~AppFunctionInterface() {
  // Signal to the Helper thread that we wish to
  // kill all patterns as we are shutting down.
  {
    std::unique_lock<std::mutex> lk(StoppingPatternQMutex_);
    FnMsgQ.push(nullptr);
    StoppingPatternQ_cv.notify_all();
  }
  // Now wait for the HelperThread to finish
  HelperThread_.join();
}

AppFunctionInterface::AppFunctionInterface(std::shared_ptr<LedGroup> led_group)
      : ledgroup_(led_group), dont_resume_(false) {
  // Start our HelperThread which is used to manage the Group Queue.
  HelperThread_ = std::thread (&AppFunctionInterface::Helper, this);
}

// This function is called when one pattern has stopped. We want to remove
// the current head from the queue as it is not longer running. Since the
// list is ordered by priority, the next item in the list is the highest
// priority thread now and can be resumed.
void AppFunctionInterface::StartNextPattern() {
  pattern_list_.pop_front();
  if (!dont_resume_) {
    if (!pattern_list_.empty()){
      (*pattern_list_.begin())->Resume();
    } else {
      ADK_LOG_DEBUG("Nothing left to resume");
    }
  } else {
    ADK_LOG_DEBUG("Dont resume any patterns");
 }
}

/// Helper thread. This thread is responsible for stopping LED pattern
/// threads and waiting for them to actually stop. Once a thread has
/// stopped, it checks if there is a new higher priority pattern in the
/// queue and starts it.
void AppFunctionInterface::Helper() {
  ADK_LOG_DEBUG("AppFN helper");
  bool quit = false;
  while (!quit) {
  // On MSG notification from a StoppedPattern we need to check
  // any other patterns are ready to run
    LedPattern*p;
    {
      std::unique_lock<std::mutex> lk(StoppingPatternQMutex_);
      while (FnMsgQ.empty()) {
        StoppingPatternQ_cv.wait(lk);
      }
      if (FnMsgQ.empty()) {
        continue;
      }
      p = FnMsgQ.front();
      FnMsgQ.pop();
    }
    // We use nullptr as a signal from the class destructor that we are
    // shutting down.
    if (p == nullptr) {
      quit = true;
    } else {
      ADK_LOG_DEBUG("End some Pattern thread (%s) from AppFN helper thread", (p->GetName()).c_str());
      p->EndThread();
      StartNextPattern();
    }
  }
}

// Stop any currently executing pattern on this Function
// and record the one that's starting
// Returns true if the calling pattern must start in a suspended
// state, false if the pattern is free to start executing.
// Called from the Pattern's PreStart() function
bool AppFunctionInterface::StartPattern(LedPattern *p) {
  int cur_pri, new_pri;
  bool ret = false;
  new_pri = p->GetPriority();
  dont_resume_ = false;

  if (!pattern_list_.empty()) {
    cur_pri = (*pattern_list_.begin())->GetPriority();
    if (*pattern_list_.begin() != p) {
      if (cur_pri == new_pri) {
        ADK_LOG_DEBUG("Stop the 1st pattern in list; add this after it so STOP can pop the head.");
        auto it = pattern_list_.begin();
        ++it;
        pattern_list_.insert(it, p);
        (*pattern_list_.begin())->Stop();
      } else if (new_pri > cur_pri) {
        (*pattern_list_.begin())->Suspend();
        pattern_list_.push_front(p);
      } else {
        // Start the new pattern in suspended mode
        // Find the place in the list of patterns to
        // add this new pattern
        for (auto it = pattern_list_.begin(); it != pattern_list_.end(); ++it)
        {
          ADK_LOG_DEBUG("Pattern in list pri %d %s ", (*it)->GetPriority(), (*it)->GetName().c_str());
          if ((*it)->GetPriority() < new_pri) {
            ADK_LOG_DEBUG("Insert new pattern after the previous one");
            pattern_list_.insert(it, p);
            ret = true;
            break;
          }
        }
        if (!ret) {
          // we must have reached the end of the list
          pattern_list_.push_back(p);
          ret = true;
        }
        ADK_LOG_DEBUG("Start suspended");
      }
    } else {
      ADK_LOG_DEBUG("Same pattern has been started again");
    }
  } else {
    ADK_LOG_DEBUG("Add new pattern at front, ret %d", ret);
    pattern_list_.push_front(p);
  }

  return ret;
}

void AppFunctionInterface::StopAllPatterns(LedPattern *p) {
// Free all patterns on the same group
  dont_resume_ = true;
  for (auto it = pattern_list_.begin(); it != pattern_list_.end(); ++it) {
    (*it)->Stop();
  }
}

// Called when an LedPattern stops.
// This simply messages the main AppFunctionInterface handler that
// a Pattern has finished. This allows the AppFunctionInterface to
// schedule the next pattern if appropriate
// This should allow
// the AppFunctionInterface to pop the head of the list
// and resume (or start?) the next pattern.
void AppFunctionInterface::PatternStopped(LedPattern *p) {
  // if we are just restarting then call Stop() and EndThread() from here
  // otherwise get the scheduler to figure it out.
  if (p->WasReplacing()) {
  } else {
    std::unique_lock<std::mutex> lk(StoppingPatternQMutex_);
    FnMsgQ.push(p);
    StoppingPatternQ_cv.notify_all();
  }
}

}  // namespace led
}  // namespace adk
