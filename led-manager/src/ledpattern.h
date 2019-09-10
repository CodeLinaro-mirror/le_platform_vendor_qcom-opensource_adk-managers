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

#ifndef LED_MANAGER_SRC_LEDPATTERN_H_
#define LED_MANAGER_SRC_LEDPATTERN_H_

#include "led.h"
#include "ledgroup.h"

#include <chrono>
#include <condition_variable>
#include <functional>
#include <iostream>
#include <queue>
#include <string>
#include <thread>
#include <vector>
#include <list>
#include <mutex>

// Wakelock name
const std::string kWakelockName = "adk.led-manager";

namespace adk {
namespace led {

class AppFunctionInterface;

/**
  * @class LedPattern
  *
  * @brief LedPattern is a pure virtual base class. New LED patterns
  * should inherit from this and provide implementations for all
  * the required functions.
  *
  * Each pattern has a type identifier which will be referenced
  * by the configuration file.
  * Patterns can repeat infinitely
  * Patterns are started via the \c Start() function which in turn
  * invokes the Pattern's group Start function. The Pattern Group
  * will stop its current pattern, then start up the new pattern
  * thread.\n
  * Patterns need a priority; a pattern can only interrupt a
  * currently running pattern (on a group) if its priority
  * is greater than or equal to the current pattern.
  *
  * A pattern must belong to a group. This is configured with the group item:
  * <tt>ui.led.pattern.\<Pattern Num>.group = \<GROUP></tt>
  * There is no default group.
  */

class LedPattern {
 public:
  /** @fn LedPattern
   *  @brief Constructor for an LedPattern
   *  @param group Adds this pattern to the specified group
   *  @param priority The priority of this pattern
   */
  explicit LedPattern(std::shared_ptr<AppFunctionInterface> group)
      : group_(group), pattern_replacement_(false)  {
              thread_started_ = false; pattern_suspended_ = false; req_ = NO_REQ; freeable_ = false;}
  virtual ~LedPattern();

  virtual void Start(int /* priority */) = 0;  //!< Start the LED pattern
  virtual void StartTarget(unsigned int /* target */, int /* priority */) { }  //!< Start the LED
                                      // pattern with target parameter
  virtual void StartPercent(unsigned int /* percent */, int /* priority */ ) { }  //!< Start the LED
  // pattern with percentage parameter

  bool WasReplacing() { return pattern_replacement_; }
  //!< Set the name of the pattern (for logging purposes)
  void SetName(std::string name);
  std::string GetName() { return name_;}
  //!< Temporarily suspend the LED pattern
  void Suspend();
  //!< Resume the LED pattern; derived patterns must check for timeouts upon resume
  void Resume();
  /** @fn group
   *  @brief Return the group to which this LED Pattern belongs
   */
  std::shared_ptr<AppFunctionInterface> group() const { return group_; }

  void Stop(); //!< Stop just the specfied pattern; the next lowest priority pattern will continue after

  void StopAll(); //!< Stop all patterns on the same Function Group
  void EndThread(); //!< Wait for pattern thread to end
  bool Running()  { return !freeable_; } //!<Check if a pattern is in the LED Manager control; if so, is must not be freed
  bool CheckForCommands(std::chrono::milliseconds); //!< Derived classes must call this to see if
  //! the animation needs to suspend etc. Supply a timeout.
  //! true means that a command was recieved; the function sets the
  //! base class's suspended or thread_stop flags depending on the recieved
  //! command.

  virtual int GetPriority() { return priority_; }
 protected:
  enum PatternStateReq { NO_REQ, STOP_PATTERN, SUSPEND_PATTERN, RESUME_PATTERN};
  const int kUpdateRate = 50;  // milliseconds between LED pattern updates
  const int kUpdateRateReciprocal =
      (1000 / kUpdateRate);    // milliseconds between LED pattern updates
  const int kHalfSecondMS = 500;
  const int kSecondMS = 1000;

  const int kDegreesInACircle = 360;
  const int kDegreesInASemicircle = 180;

  const double kZeroRps = 0.0;

  bool freeable_;    //! True if the pattern *not* currently in the LED
                     //! manager's list and can be freed 

  int priority_ = 0; //! Pattern priority, higher numbers are higher priority.
                     //! Starting a pattern at the same priority as another
                     //! pattern of the same priority will cause the existing
                     //! pattern to stop running.
                     //! Starting a pattern with a higher priority than the
                     //! current pattern causes the existing pattern to be
                     //! paused.
  std::shared_ptr<AppFunctionInterface> group_;  //!< Pointer to group which is
                                                 //! called by the pattern during
                                                 //! its transitions.
  PatternStateReq req_;
  std::mutex pattern_condition_var_mutex_;
  std::condition_variable pattern_condition_var_;
  virtual void ThreadFn() = 0;  //!< The thread for this LED pattern
  bool thread_started_;  //!< Flag to say if pattern animation thread is running or not
  bool pattern_suspended_;  //!< Flag set when animation is suspended
  bool stop_thread_;  //!< Set if needed to quit animation thread
  std::thread pattern_thread_;
  PatternStateReq cmd_copy_;

  void PreStart(int priority);  //! All derived classes must call this to set up the thread variables

  std::string name_;
  bool pattern_replacement_;
};

/**
  * @class StaticLEDPattern
  *
  * @brief StaticLEDPattern sets all LEDs in the pattern group
  *
  *  It is configured from the configuration file with the following options:
  *
  * ui.led.static_pattern.\<Pattern Num>.on_rgb = RGB colour for the LEDs
  *belongs to>\n
  * ui.led.static_pattern.\<Pattern Num>.group = \<Functional group this pattern
  *belongs to>\n
  *
  * If any of the configuration parameters are not given in the file then
  * the pattern will not be defined. There are no defaults.
  **/
class StaticLEDPattern : public LedPattern {
 public:
  /** @fn StaticLEDPattern
   *  @brief Creates a Static LED pattern
   *  @param t_rgb specify the RGB value to set the LEDs to
   *  @param group The group to which this LED pattern belongs
   *  @param priority The priority of this pattern
   */

    StaticLEDPattern(RGB t_rgb,
                    std::shared_ptr<AppFunctionInterface> group);
  ~StaticLEDPattern();

  void Start(int priority);  //!< Start the LED pattern
  void Stop();   //!< Stop the LED pattern (does nothing)

 private:
  RGB rgb_;
  void ThreadFn() {};  //!< The thread for this LED pattern
};


/**
  * @class BasicLEDPattern
  *
  * @brief BasicLEDPattern is a basic pattern.
  *  It consists of a loop of \a repetition pulses of duration \a t_on and \a
  *t_off
  *  Then a delay of \a t_delay. After this delay, the pattern starts again.
  *  The pattern continues indefinitely.
  *
  *  It is configured from the configuration file with the following options:
  *
  * <tt>ui.led.num_basic_patterns = \<Num Basic Patterns></tt>
  * A maximum of 64 patterns can be added to the system. This is controlled by
  * max_num_led_patterns in Led.cc. Pattern IDs above this number will
  * not be added.
  *
  * <tt>ui.led.basic_pattern.\<Pattern Num>.on_time = \<On time in
  *milliseconds>\n
  * ui.led.basic_pattern.\<Pattern Num>.off_time = \<Off time in milliseconds>\n
  * ui.led.basic_pattern.\<Pattern Num>.repeat = \<Number of on/off
  *repetitions>\n
  * ui.led.basic_pattern.\<Pattern Num>.delay_time = \<Delay in milliseconds
  *before
  *                                             restarting the pattern>\n
  *                                             </tt>
  * ui.led.basic_pattern.\<Pattern Num>.group = \<Functional group this pattern
  *belongs to>\n
  *
  * If any of the configuration parameters are not given in the file then
  * the pattern will not be defined. There are no defaults.
  **/
class BasicLEDPattern : public LedPattern {
 public:
  /** @fn BasicLEDPattern
   *  @brief Creates a basic LED pattern
   *  @param t_on, t_off Set the high and low time in ms
   *  @param repetition Number of times the on/off blinking happens
   *  @param t_delay Time delay in ms after the final blink before the pattern
   * restarts
   * @param t_on_rgb and t_off_rgb If used, will set an RGB LED to these colors
   *  @param group The group to which this LED pattern belongs
   *  @param priority The priority of this pattern
   */

    BasicLEDPattern(unsigned int t_on, unsigned int t_off, unsigned int t_delay,
                    int repetition,
                    std::shared_ptr<AppFunctionInterface> group);

    BasicLEDPattern(unsigned int t_on, unsigned int t_off, unsigned int t_delay,
                    int repetition,
                    RGB t_on_rgb, RGB t_off_rgb,
                    std::shared_ptr<AppFunctionInterface> group);
  ~BasicLEDPattern();

  void Start(int priority);  //!< Start the LED pattern
  void Suspend();
  void Resume();

 private:
  enum BasicLEDPatternState { IS_IDLE, IS_ON, IS_OFF, IS_DELAYING };

  std::chrono::milliseconds on_time_;
  std::chrono::milliseconds off_time_;
  std::chrono::milliseconds delay_time_;
  RGB on_rgb_;
  RGB off_rgb_;
  bool use_rgb_;
  int repeats_;            //!<  Repetition counts for the current loop
  int repeat_count_init_;  //!<  Number of repetitions in each loop

  BasicLEDPatternState current_state_;
  void ThreadFn();  //!< The thread for this LED pattern
};

/**
  * @class PulseLEDPattern
  *
  * @brief PulseLEDPattern is pulsing pattern.
  *
  * The pulse pattern alternates between 2 RGB values on the set of LEDs.
  * The pulse duration is configured by 3 parameters:
  *
  * RGB start (first) where each of RGB is 0 to 255
  * RGB target (second) where each of RGB is 0 to 255
  * Time to hold start
  * Time from start to target
  * Time to hold target
  * Time from target to start
  *
  * <tt>ui.led.pulse_pattern.count = \<Num Patterns></tt>
  *
  * ui.led.pulse_pattern.N.first_colour.rgb = RRGGBB
  * ui.led.pulse_pattern.N.second_colour.rgb = RRGGBB
  * ui.led.pulse_pattern.N.first_hold_time = <time in milliseconds to hold the
  *first colour>
  * ui.led.pulse_pattern.N.first_transition_time = <time in milliseconds to
  *transition from the first to the second colour>
  * ui.led.pulse_pattern.N.second_hold_time = <time in milliseconds to hold the
  *second colour>
  * ui.led.pulse_pattern.N.second_transition_time = <time in milliseconds to
  *transition from the second to the first colour>
  * ui.led.pulse_pattern.\<Pattern Num>.group = \<Functional group this pattern
  *belongs to>\n
  * If any of the configuration parameters are not given in the file then
  * the pattern will not be defined. There are no defaults.
  *
  * The pattern will transition between the colours in 50m time intervals.
  **/

class PulseLEDPattern : public LedPattern {
 public:
  /** @fn PulseLEDPattern
   *  @brief Creates a pulse LED pattern
   *  @param group The group to which this LED pattern belongs
   *  @param t_first_hold Time to hold the first colour for. Any negative value
   * is treated as 0
   *  @param t_transition_time Time to take to transition from the first to
   * second colour. Values < 50ms are treated as 50ms.
   *  @param t_second_hold Time to hold the second colour for. Any negative
   * value is treated as 0
   *  @param t_second_time Time to take to transition from the second back to
   * the first colour. Values < 50ms are treated as 50ms.
   *  @param t_repeat_count If 0 then repeat forever otherwise specifies the
   * number of pattern repeats.
   *  @param final_rgb If repeats is non-0, the final color of the LED group
   *  @param priority The priority of this pattern
   */

  PulseLEDPattern(RGB first_rgb, RGB second_rgb, unsigned int t_first_hold,
                  unsigned int t_first_transition, unsigned int t_second_hold,
                  unsigned int t_second_transition, int t_repeat_count,
                  RGB final_rgb,
                  std::shared_ptr<AppFunctionInterface> group);
  ~PulseLEDPattern();

  void Start(int priority);  //!< Start the LED pattern

 private:
  enum PulseLEDPatternState {
    IS_IDLE,
    IS_FIRST_HOLDING,
    IS_FIRST_TRANSITIONING,
    IS_SECOND_HOLDING,
    IS_SECOND_TRANSITIONING
  };

  RGB first_rgb_;
  RGB second_rgb_;
  RGB final_rgb_;
  std::chrono::milliseconds first_hold_time_;
  std::chrono::milliseconds first_transition_time_;
  std::chrono::milliseconds second_hold_time_;
  std::chrono::milliseconds second_transition_time_;
  int repeat_count_;

  PulseLEDPatternState current_state_;
  void ThreadFn();  //!< The thread for this LED pattern
};

/**
  * @class TrailLEDPattern
  *
  * @brief TrailLEDPattern is spinning pattern.
  *
  * The spinning pattern is an trail, corresponding to a head and a body.
  * The trail can move either clockwise or anti-clockwise (or be stationary)
  *
  * RGB for the Trail head where each of RGB is 0 to 255
  * RGB for the Body where each of RGB is 0 to 255
  * RGB for the remaining LEDs in the target group where each of RGB is 0 to 255
  * Initial angle (0 to 360 degrees, 0 is "East", positive is anti clockwise)
  * RPM
  *
  * <tt>ui.led.trail_pattern.count = \<Num Patterns></tt>
  *
  * ui.led.trail_pattern.N.head_rgb = RRGGBB
  * ui.led.trail_pattern.N.body_rgb = RRGGBB
  * ui.led.trail_pattern.N.background_rgb = RRGGBB
  * ui.led.trail_pattern.N.head_size = <float> range 0 to 1 as a ratio of the
  *set of LEDs in the groups
  * ui.led.trail_pattern.N.body_size = <float> range 0 to 1 as a ratio of the
  *set of LEDs in the groups
  * ui.led.trail_pattern.N.initial_angle = Value from 0 to 360
  * ui.led.trail_pattern.N.rps = <float> Speed or trail in revolutions per
  *second (update rate is 50ms)
  * ui.led.trail_pattern.N.body_grows = <bool> If true then the trail body grows
  *from 0.0 to the target in 0.1 steps
  * ui.led.trail_pattern.\<Pattern Num>.group = \<Functional group this pattern
  *belongs to>\n
  *
  * If any of the configuration parameters are not given in the file then
  * the pattern will not be defined. There are no defaults.
  **/

class TrailLEDPattern : public LedPattern {
 public:
  /** @fn TrailLEDPattern
   *  @brief Creates a Trail LED pattern
   *  @param head_rgb RGB value of the 'head' of the trail
   *  @param body_rgb RGB value of the 'body' of the trail
   *  @param back_rgb RGB value of the background
   *  @param head_size Size of head as a ratio 0.0 to 1.0 of the LED group
   *  @param body_size Size of body as a ratio 0.0 to 1.0 of the LED group
   *  @param initial_angle Angle 0 to 360 from where to start the trail
   *  @param rps Speed of rotation of trail in revolutions per second
   *  @param body_grows If 'true' then the trail start with no body
   *  @param repeat_count How many times to spin before stopping, 0 is infinite
   *  @param final_rgb If repeat_count is non 0, the final colour of the LEDs
   *  @param group The group to which this LED pattern belongs
   *  @param priority The priority of this pattern
   */

  TrailLEDPattern(RGB head_rgb, RGB body_rgb, RGB back_rgb, float head_size,
                  float body_size, unsigned int initial_angle, float rps,
                  bool body_grows,  int t_repeat_count,
                  RGB final_rgb, std::shared_ptr<AppFunctionInterface> group);
  ~TrailLEDPattern();

  void Start(int priority);  //!< Start the LED pattern

 private:
  const int kUpdateRate = (50);  // milliseconds between LED pattern updates
  const int kUpdateRateReciprocal =
      (1000 / kUpdateRate);  // milliseconds between LED pattern updates
  RGB head_rgb_;
  RGB body_rgb_;
  RGB back_rgb_;
  RGB final_rgb_;
  unsigned int initial_angle_;
  int repeat_count_;
  float rps_;
  float head_size_;
  float body_size_;
  bool body_grows_;
  void ThreadFn();  //!< The thread for this LED pattern
};

/**
  * @class DirectionLEDPattern
  *
  * @brief DirectionLEDPattern is pattern to indicate a direction.
  *
  * The Direction pattern is 2 trails which converge on a target.
  *
  * RGB for the Trail head where each of RGB is 0 to 255
  * RGB for the Body where each of RGB is 0 to 255
  * RGB for the remaining LEDs in the target group where each of RGB is 0 to 255
  *
  * Note there is no "initial angle"; the pattern is initiated with a target
  *direction.
  * The pattern starts from the opposite side (180 degrees); 2 trails then
  *converge
  * on the target position.
  *
  * <tt>ui.led.direction_pattern.count = \<Num Patterns></tt>
  *
  * ui.led.direction_pattern.N.head_rgb = RRGGBB
  * ui.led.direction_pattern.N.body_rgb = RRGGBB
  * ui.led.direction_pattern.N.background_rgb = RRGGBB
  * ui.led.direction_pattern.N.head_size = <float> range 0 to 1 as a ratio of
  *the set of LEDs in the groups
  * ui.led.direction_pattern.N.body_size = <float> range 0 to 1 as a ratio of
  *the set of LEDs in the groups
  * ui.led.direction_pattern.N.body_grows = <bool> If set the body of the
  *pattern will fade after the direction has been indicated.
  * ui.led.direction_pattern.N.rps = <float> Speed or trail in revolutions per
  *second (update rate is 50ms)
  * ui.led.direction_pattern.\<Pattern Num>.group = \<Functional group this
  *pattern belongs to>\n
  * ui.led.direction_pattern.offset_angle = Angle adjustment between physical
  *PCB "0 degrees"
  *
  * If any of the configuration parameters are not given in the file then
  * the pattern will not be defined. There are no defaults.
  **/

class DirectionLEDPattern : public LedPattern {
 public:
  /** @fn DirectionLEDPattern
   *  @brief Creates a direction indicator LED pattern
   *  @param head_rgb RGB value of the 'head' of the trail
   *  @param body_rgb RGB value of the 'body' of the trail
   *  @param back_rgb RGB value of the background
   *  @param head_size Size of head as a ratio 0.0 to 1.0 of the LED group
   *  @param body_size Size of body as a ratio 0.0 to 1.0 of the LED group
   *  @param rps Speed of rotation of trail in revolutions per second
   *  @param offset_angle Apply an adjustment to the initial_angle parameter when Start() is called
   *  @param final_rgb If repeat_count is non 0, the final colour of the LEDs
   *  @param group The group to which this LED pattern belongs
   *  @param priority The priority of this pattern
   */

  DirectionLEDPattern(RGB head_rgb, RGB body_rgb, RGB back_rgb,
                      float head_size, float body_size,
                      bool body_grows, float rps,
                      int offset_angle,
                      std::shared_ptr<AppFunctionInterface> group);
  ~DirectionLEDPattern();

  void StartTarget(unsigned int initial_angle_, int priority) { Start(initial_angle_);}  //!< Start the LED pattern with target direction
  void Start(unsigned int initial_angle_, int priority);  //!< Start the LED pattern
  void Start(int priority) {}                           //!< Start the LED pattern, does nothing without target

 private:
  enum DirectionLEDPatternState { IS_HEAD, IS_BODY, IS_BACK };

  RGB head_rgb_;
  RGB body_rgb_;
  RGB back_rgb_;
  unsigned int target_angle_;
  int offset_angle_;
  float rps_;
  float head_size_;
  float body_size_;
  bool body_grows_;
  void ThreadFn();  //!< The thread for this LED pattern
};

/**
  * @class ReverseDirectionLEDPattern
  *
  * @brief ReverseDirectionLEDPattern is pattern to indicate a direction.
  *
  * The ReverseDirection pattern is 2 trails which converge on a target.
  *
  * RGB for the Trail head where each of RGB is 0 to 255
  * RGB for the Body where each of RGB is 0 to 255
  * RGB for the remaining LEDs in the target group where each of RGB is 0 to 255
  *
  * Note there is no "initial angle"; the pattern is initiated with a target
  * direction.
  * The pattern starts from the target side and then 2 trails move round the
  * circle to the opposite position (target + 180 degrees). Eventually the
  * head and body parts of the trail will be 'consumed' and the LED group will
  * be just the background colour.
  *
  * <tt>ui.led.reverse_direction_pattern.count = \<Num Patterns></tt>
  *
  * ui.led.reverse_direction_pattern.N.head_rgb = RRGGBB
  * ui.led.reverse_direction_pattern.N.body_rgb = RRGGBB
  * ui.led.reverse_direction_pattern.N.background_rgb = RRGGBB
  * ui.led.reverse_direction_pattern.N.head_size = <float> range 0 to 1 as a ratio of
  *  the set of LEDs in the groups
  * ui.led.reverse_direction_pattern.N.body_size = <float> range 0 to 1 as a ratio of
  *  the set of LEDs in the groups
  * ui.led.reverse_direction_pattern.N.rps = <float> Speed or trail in revolutions per
  *  second (update rate is 50ms)
  * ui.led.reverse_direction_pattern.\<Pattern Num>.group = \<Functional group this
  *  pattern belongs to>\n
  * ui.led.direction_pattern.offset_angle = Angle adjustment between physical
  *PCB "0 degrees"
  *
  * If any of the configuration parameters are not given in the file then
  * the pattern will not be defined. There are no defaults.
  **/

class ReverseDirectionLEDPattern : public LedPattern {
 public:
  /** @fn ReverseDirectionLEDPattern
   *  @brief Creates a reverse direction indicator LED pattern
   *  @param head_rgb RGB value of the 'head' of the trail
   *  @param body_rgb RGB value of the 'body' of the trail
   *  @param back_rgb RGB value of the background
   *  @param head_size Size of head as a ratio 0.0 to 1.0 of the LED group
   *  @param body_size Size of body as a ratio 0.0 to 1.0 of the LED group
   *  @param rps Speed of rotation of trail in revolutions per second
   *  @param offset_angle Apply an adjustment to the initial_angle parameter when Start() is called
   *  @param final_rgb If repeat_count is non 0, the final colour of the LEDs
   *  @param group The group to which this LED pattern belongs
   */

  ReverseDirectionLEDPattern(RGB head_rgb, RGB body_rgb, RGB back_rgb,
                      float head_size, float body_size,
                      float rps,
                      int offset_angle,
                      std::shared_ptr<AppFunctionInterface> group);
  ~ReverseDirectionLEDPattern();

  void StartTarget(unsigned int initial_angle_, int priority) { Start(initial_angle_, priority);}  //!< Start the LED pattern with target direction
  void Start(unsigned int initial_angle_, int priority);  //!< Start the LED pattern
  void Start(int priority) { }                           //!< Start the LED pattern, does nothing without target

 private:
  enum ReverseDirectionLEDPatternState { IS_HEAD, IS_BODY, IS_BACK };

  RGB head_rgb_;
  RGB body_rgb_;
  RGB back_rgb_;
  unsigned int target_angle_;
  int offset_angle_;
  float rps_;
  float head_size_;
  float body_size_;
  void ThreadFn();  //!< The thread for this LED pattern
};

class PercentLEDPattern : public LedPattern {
 public:
  /** @fn PercentLEDPattern
   *  @brief Creates a Percent LED pattern
   *  @param head_rgb RGB value of the 'head' of the trail
   *  @param body_rgb RGB value of the 'body' of the trail
   *  @param back_rgb RGB value of the background
   *  @param head_size Size of head as a ratio 0.0 to 1.0 of the LED group
   *  @param body_size Size of body as a ratio 0.0 to 1.0 of the LED group
   *  @param initial_angle Angle 0 to 360 from where to start the trail
   *  @param t_timeout How many ms to hold the pattern for, 0 is infinite
   *  @param final_rgb If t_timeout is non 0, the final colour of the LEDs
   *  @param group The group to which this LED pattern belongs
   *  @param priority The priority of this pattern
   */

   PercentLEDPattern(RGB head_rgb, RGB body_rgb,
                  unsigned int initial_angle,
                  int t_timeout, bool clockwise,
                  RGB final_rgb, std::shared_ptr<AppFunctionInterface> group);
  ~PercentLEDPattern();

  void StartPercent(unsigned int percent_, int priority) { Start(percent_, priority);}   //!< Start the Percent pattern
  void Start(unsigned int percent_, int priority) ; //!< Start the LED pattern
  void Start(int priority) { };  //!< Start the LED pattern, does nothing without percent

 private:
  const int kUpdateRate = (50);  // milliseconds between LED pattern updates
  const int kUpdateRateReciprocal =
      (1000 / kUpdateRate);  // milliseconds between LED pattern updates
  RGB head_rgb_;
  RGB body_rgb_;
  RGB back_rgb_;
  RGB final_rgb_;
  unsigned int initial_angle_;
  int timeout_;
  bool clockwise_;
  float head_size_;
  float body_size_;
  void ThreadFn();  //!< The thread for this LED pattern
};

class WaveLEDPattern : public LedPattern {
 public:
  /** @fn WaveLEDPattern, pattern is sinusoidal
   *  @brief Creates a WaveLED pattern
   *  @param first_rgb First RGB value
   *  @param second_rgb Second RGB value
   *  @param final_rgb RGB value after the pattern has finished
   *  @param peak_spacing 0.0 to 1.0; Spacing between peaks
   *  @param rps speed to move the pattern along, in revs per second
   *  @param initial_angle Angle 0 to 360 from where to start the trail
   *  @param timeout_ms Number of milliseconds to display the pattern for
   *  @param group The group to which this LED pattern belongs
   *  @param priority The priority of this pattern
   */

    WaveLEDPattern(RGB first_rgb, RGB second_rgb, RGB final_rgb,
                  double peak_spacing, double rps, int initial_angle,
                  int timeout_ms,
                  std::shared_ptr<AppFunctionInterface> group);
  ~WaveLEDPattern();

  void Start(int priority) ; //!< Start the LED pattern

 private:
  const int kUpdateRate = (50);  // milliseconds between LED pattern updates
  const int kUpdateRateReciprocal =
      (1000 / kUpdateRate);  // milliseconds between LED pattern updates
  RGB first_rgb_;
  RGB second_rgb_;
  RGB final_rgb_;
  int initial_angle_;
  int timeout_ms_;
  double rps_;
  double peak_spacing_;
  void ThreadFn();  //!< The thread for this LED pattern
};


class QuadLEDPattern : public LedPattern {
 public:
  /** @fn QuadLEDPattern,
   *  @brief Creates a Quad LED pattern
   *         Pattern starts off all LEDs 'background'
   *         Then the 'head' appears, pulling the tail behind it.
   *         The head will disappear into the outside, leaving only body colour.
   *         Then the direction reverses and the head reappears.
   *         As the head consumes the body, the background colour is left behind.
   *         TODO: After the first full sequence
   *         Pattern is symmetrical about both axes.
   *  @param first_rgb First RGB value; the head, in effect
   *  @param second_rgb Second RGB value; the body
   *  @param back_rgb RGB of LEDs not in sausage (initial)
   *  @param rps speed to move the pattern along, in revs per second
   *  @param second_offset Degrees offset between the first and second stage of the animation
   *  @param repetitions Number of times to run the pattern
   *  @param group The group to which this LED pattern belongs
   *  @param priority The priority of this pattern
   */

    QuadLEDPattern(RGB first_rgb, RGB second_rgb, RGB back_rgb,
                  double head_size, int second_offset,
                  double rps,
                  int repetitions,
                  std::shared_ptr<AppFunctionInterface> group);
  ~QuadLEDPattern();

  void Start(int priority) ; //!< Start the LED pattern

 private:
  const double kQuadReturnPoint = 0.25;
  RGB first_rgb_;
  RGB second_rgb_;
  RGB back_rgb_;
  double head_size_;
  int second_offset_;
  double rps_;
  int repetitions_;
  void ThreadFn();  //!< The thread for this LED pattern
};

/**
  * @class AppFunctionInterface
  *
  * @brief AppFunctionInterface is a basic class for an functional group.
  * A simple implementation would consist of an \a LED which is toggled by
  * the LedPattern running.
  *
  * Calling StartPattern() will cause the current pattern to stop, then
  * the new pattern will start.
  **/

class AppFunctionInterface {
 public:
  explicit AppFunctionInterface(std::shared_ptr<LedGroup> led_group);
  virtual ~AppFunctionInterface();
  bool StartPattern(LedPattern *);  //!< Start the LED pattern on this Group
  void StopAllPatterns(LedPattern *);   //!< Stop all LED patterns on the group
  void PatternStopped(LedPattern *);
                                    //! others in its group, from running
  std::shared_ptr<LedGroup> GetLedGroup() const { return ledgroup_; }

 private:
  bool dont_resume_; //!< Flag used to determine if other patterns should be resumed when one has stopped
  std::list<LedPattern*> pattern_list_; //!< List of patterns, 1 per priority level
  std::shared_ptr<LedGroup> ledgroup_;
  std::mutex StoppingPatternQMutex_;
  std::condition_variable StoppingPatternQ_cv;
  std::queue<LedPattern*> FnMsgQ; //!< Used to notify AppFunctionInterface when Pattern has stopped
  std::thread HelperThread_;  //!< Used to manage LED pattern stopping
  void Helper();
  void StartNextPattern(); //!< Called when one pattern informs us that it has finished and we confirm its thread is dead
};

}  // namespace led
}  // namespace adk
#endif  // LED_MANAGER_SRC_LEDPATTERN_H_
