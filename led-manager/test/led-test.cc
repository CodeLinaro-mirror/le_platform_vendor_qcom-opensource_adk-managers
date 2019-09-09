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


#include "ledpattern.h"
#include "ledconfig.h"
#include "ledgroup.h"
#include "ledpattern.h"

#include <gtest/gtest.h>
#include <chrono>

#include  <iomanip>
#include <fstream>
#include <iostream>

#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDOUT
#define ADK_LOG_LEVEL adk_log_level::INFO
#include "adk/log.h"

/***
 LED Module test regime:

 Scheduler tests
   Start and then Stop
   StopPattern
   Replace pattern
   Single Pattern Tests:
     Start single pattern
     Stop single pattern
   Single Pattern Test 2:
     Start single pattern
     Replace single pattern
     Stop single pattern
   Multiple Pattern Tests:
     Start 2 patterns
     Stop 1 of the 2 patterns
     Stop the other pattern

 Pattern tests
 Type 1 Pattern tests
   Confirm state machine gives correct "next time"
 Group Test
   Single LED in a group tests, 1 pattern with the group:
     1 LED, active high
     1 LED, active low
   2 LEDs in a single group, 1 pattern with the group:
     2 LEDs in a group
       Confirm both LEDs are driven "together" - what is the tolerance of time delta?

  Configuration tests
  Load known config file
***/


namespace adk {
namespace led {

class testLED : public BaseLED {
 public:
    testLED() {}
    ~testLED() {}
    bool Set(bool en) {
        std::chrono::steady_clock::time_point SetTime =
            std::chrono::steady_clock::now();
        transition_times_.push_back(SetTime);
        transition_states_.push_back(en);
    }
    bool Set(RGB rgb) {
        std::chrono::steady_clock::time_point SetTime =
            std::chrono::steady_clock::now();
        transition_times_.push_back(SetTime);
        transition_cols_.push_back(rgb);
    }

    std::vector<std::chrono::steady_clock::time_point> transition_times_;  //!< List of transition times for the LED
    std::vector<bool> transition_states_;  //!< List of state changes for the LED
    std::vector<RGB> transition_cols_;  //!< List of state changes for the LED
};

}  // namespace led
}  // namespace adk


/*
 * Type 2 tests - fade between 2 colours
 *
 * NB rounding errors? tolerate 80 == 7f, what about 78 to 88 == 80?
 *
 * 0 to ff and back, confirm times for both holds and steps
 * 0 to ff and back, confirm RGB values when steps = 256
 * 0 to ff and back confirm RGB values when steps = 2 (ie 0, 80 or 7f, ff, 80 or 7f, 0)
 * confirm init hold time = 0 doesn't crash
 * confirm last fold time = 0 doesn't crash
 * what about step time = 0?
 **/


TEST(PulseTests, PulseTest1Pattern) {
    auto ledgp1 = std::make_shared<adk::led::LedGroup>();

    auto gp1 = std::make_shared<adk::led::AppFunctionInterface>(ledgp1);
    adk::led::LedPattern* pat1;

    adk::led::RGB col1(0xff, 0xff, 0xff);
    adk::led::RGB col2(0, 0, 0);
    adk::led::RGB final_rgb(0, 0, 0);

    auto led1 = std::make_shared<adk::led::testLED>();

    ledgp1->AddLed(led1);

    // Pulse
    const int first_delay = 130, steps_up = 5, second_delay = 220, steps_down = 4;
    pat1 = new adk::led::PulseLEDPattern(col1, col2,
            first_delay, 50*steps_up, second_delay, 50*steps_down,
            0 /* infinite pulses*/, final_rgb,
            gp1);
    pat1->Start(1);
    std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(first_delay + second_delay + 50*(steps_up+steps_down)+first_delay));
    pat1->Stop();
    //pat1->EndThread();
    while (pat1->Running()) {
      std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(20));
    }
    delete (pat1);

    /* Build up the expected times for a full cycle of start, ramp up, hold, ramp down and hold again. */
    std::vector<int> expected_transition_times;
    expected_transition_times.push_back(0);
    expected_transition_times.push_back(first_delay);
    for (int j=1; j < steps_up; j++) {
        expected_transition_times.push_back(50);
    }
    expected_transition_times.push_back(second_delay);
    for (int j=1; j < steps_down; j++) {
        expected_transition_times.push_back(50);
    }
    expected_transition_times.push_back(first_delay);

    std::chrono::steady_clock::time_point point1, point2;
    point1 = led1->transition_times_[0];
    int i = 0;
    for (   std::vector<std::chrono::steady_clock::time_point>::iterator it =
            led1->transition_times_.begin();
            it != led1->transition_times_.end(); ++it, ++i) {
        if (i == expected_transition_times.size()) {
            break;
        }
        point2 = *it;
        auto delta = (point2-point1);
        std::chrono::milliseconds ms =
                std::chrono::duration_cast<std::chrono::milliseconds>(delta);
        ASSERT_EQ(ms.count(), expected_transition_times[i]);
        point1 = point2;
    }
    /* Confirm colours are as expected. Check initial... */
    ASSERT_EQ(led1->transition_cols_[0].red_, col1.red_);
    ASSERT_EQ(led1->transition_cols_[0].green_, col1.green_);
    ASSERT_EQ(led1->transition_cols_[0].blue_, col1.blue_);
    /* Check colour after first ramp */
    ASSERT_EQ(led1->transition_cols_[steps_up].red_, col2.red_);
    ASSERT_EQ(led1->transition_cols_[steps_up].green_, col2.green_);
    ASSERT_EQ(led1->transition_cols_[steps_up].blue_, col2.blue_);
    /* Check colour after second ramp is the first */
    ASSERT_EQ(led1->transition_cols_[steps_up+steps_down].red_, col1.red_);
    ASSERT_EQ(led1->transition_cols_[steps_up+steps_down].green_, col1.green_);
    ASSERT_EQ(led1->transition_cols_[steps_up+steps_down].blue_, col1.blue_);


#ifdef OUTPUT_FOR_LED_SIMULATOR
    /* Prep for LED simulator */

    std::cout << "prep for led ring " << std::endl;
    std::cout << std::hex;
    for (int i=0; i < led1->transition_times_.size(); i++) {
            adk::led::RGB temp = led1->transition_cols_[i];
            std::cout << " #";
            std::cout << std::setfill('0') << std::setw(2) << temp.red_;
            std::cout << std::setfill('0') << std::setw(2) << temp.green_;
            std::cout << std::setfill('0') << std::setw(2) << temp.blue_;

        std::cout << std::endl;
    }
#endif
}


/*
 * Type 2 tests - fade between 2 colours
 *
 * confirm init hold time = 0 is valid
 * confirm last fold time = 0 is valid
 * confirm transitions of 0 become 50ms
 **/
TEST(PulseTests, CheckforInvalidTimes) {
    auto ledgp1 = std::make_shared<adk::led::LedGroup>();

    auto gp1 = std::make_shared<adk::led::AppFunctionInterface>(ledgp1);
    adk::led::LedPattern* pat1;

    adk::led::RGB col1(0xff, 0xff, 0xff);
    adk::led::RGB col2(0, 0, 0);
    adk::led::RGB final_rgb(0, 0, 0);

    auto led1 = std::make_shared<adk::led::testLED>();

    ledgp1->AddLed(led1);

    // Pulse
    const int first_delay = 0, steps_up = 0, second_delay = 0, steps_down = 0;
    pat1 = new adk::led::PulseLEDPattern(col1, col2,
            first_delay, 50*steps_up, second_delay, 50*steps_down,
            0 /* infinite pulses*/, final_rgb,
            gp1);
    pat1->Start(1);
    std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(first_delay + second_delay + 50*(steps_up+steps_down)+first_delay+200));
    pat1->Stop();
    while (pat1->Running()) {
      std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(20));
    }
    delete (pat1);

    /* Build up the expected times for a full cycle of start, ramp up, hold, ramp down and hold again. */
    std::vector<int> expected_transition_times;
    expected_transition_times.push_back(0);
    expected_transition_times.push_back(first_delay+50);
    for (int j=1; j < steps_up; j++) {
        expected_transition_times.push_back(50);
    }
    expected_transition_times.push_back(second_delay+50);
    for (int j=1; j < steps_down; j++) {
        expected_transition_times.push_back(50);
    }
    expected_transition_times.push_back(first_delay+50);

    std::chrono::steady_clock::time_point point1, point2;
    point1 = led1->transition_times_[0];
    int i = 0;
    for (   std::vector<std::chrono::steady_clock::time_point>::iterator it =
            led1->transition_times_.begin();
            it != led1->transition_times_.end(); ++it, ++i) {
        if (i == expected_transition_times.size()) {
            break;
        }
        point2 = *it;
        auto delta = (point2-point1);
        std::chrono::milliseconds ms =
                std::chrono::duration_cast<std::chrono::milliseconds>(delta);
        ASSERT_EQ(ms.count(), expected_transition_times[i]);
        point1 = point2;
    }
}

 /* LED trail tests
  * Forward
  * Backwards
  * leds = 10
  *   head = 0, body = 50
  *   head = 10 body = 50
  *   head = 50 body = 10
  *   head = 0 body = 0 => Update doxygen to state head =0 has minimum 1 LED for head but body =0 means no body,
  *
  */
TEST(TrailTests, TrailTestForwardsBodyDoesntGrow) {
    auto ledgp1 = std::make_shared<adk::led::LedGroup>();

    auto gp1 = std::make_shared<adk::led::AppFunctionInterface>(ledgp1);
    adk::led::LedPattern* pat1;

    adk::led::RGB col1(0xff, 0xff, 0xff);
    adk::led::RGB col2(0x80, 0, 0);
    adk::led::RGB col3(0, 0, 0x80);
    adk::led::RGB final_rgb(0, 0, 0);

    int max_leds = 20;

    std::vector<std::shared_ptr<adk::led::testLED>> leds(max_leds);
    for (int i=0; i < max_leds; i++) {
      leds[i] = std::make_shared<adk::led::testLED>();
    }

    // Create the LED list to run the 'trail' pattern on
    for (int i=0; i < max_leds; i++) {
        ledgp1->AddLed(leds[i]);
    }

    pat1 = new adk::led::TrailLEDPattern(col1, col2, col3,
            0.1, 0.3,  // head size is 10% of ring, body is 30% of ring
            0, 1.0,  // Start at 0 degrees, rotate at 1.0 rps (20 steps per second)
            false,
            0 /* infinite pulses*/, final_rgb,
            gp1);

    pat1->Start(1);
    std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(1200));
    pat1->Stop();
    while (pat1->Running()) {
      std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(20));
    }
    delete (pat1);

    // Type 3 pattern is spinning pattern
    // So test the RGB values for the head and body and tail are as expected
    // This test should confirm that the HEAD colour LED moves from 1 to 7
    // The BODY is the next 2 LEDs
    // The remaining LEDs are the background colour

#ifdef OUTPUT_FOR_LED_SIMULATOR
    std::cout << "prep for led ring " << std::endl;
    std::cout << std::hex;
    for (int j=0; j < leds[0]->transition_cols_.size(); j++) {
        for (int i=0; i < max_leds; i++) {
            adk::led::RGB temp = leds[i]->transition_cols_[j];
            std::cout << " #";
            std::cout << std::setfill('0') << std::setw(2) << temp.red_;
            std::cout << std::setfill('0') << std::setw(2) << temp.green_;
            std::cout << std::setfill('0') << std::setw(2) << temp.blue_;
        }
        std::cout << std::endl;
    }
#endif
    // Check head colour for 2 LEDs
    ASSERT_EQ(col1.red_, leds[0]->transition_cols_[0].red_);
    ASSERT_EQ(col1.red_, leds[max_leds-1]->transition_cols_[0].red_);
    // check body colour is "behind" head, size will be 6 LEDs
    ASSERT_EQ(col2.red_, leds[max_leds-2]->transition_cols_[0].red_);
    ASSERT_EQ(col2.red_, leds[max_leds-7]->transition_cols_[0].red_);
    // check background colour
    for (int i=8; i < max_leds; i++) {
        ASSERT_EQ(col3.red_, leds[max_leds-i]->transition_cols_[0].red_);
    }
}

/* Trail Type tests
 * Forward
 * Backwards
 * leds = 10
 *   head = 0, body = 50
 *   head = 10 body = 50
 *   head = 50 body = 10
 *   head = 0 body = 0 => Update doxygen to state head =0 has minimum 1 LED for head but body =0 means no body,
 *
 */
TEST(TrailTests, TrailTestForwardsBodyGrows) {
    auto ledgp1 = std::make_shared<adk::led::LedGroup>();

       auto gp1 = std::make_shared<adk::led::AppFunctionInterface>(ledgp1);
       adk::led::LedPattern* pat1;

       adk::led::RGB col1(0xff, 0xff, 0xff);
       adk::led::RGB col2(0x80, 0, 0);
       adk::led::RGB col3(0, 0, 0x80);
       adk::led::RGB final_rgb(0, 0, 0);

       int max_leds = 20;

       std::vector<std::shared_ptr<adk::led::testLED>> leds(max_leds);
       for (int i=0; i < max_leds; i++) {
         leds[i] = std::make_shared<adk::led::testLED>();
       }

       // Create the LED list to run the 'trail' pattern on
       for (int i=0; i < max_leds; i++) {
           ledgp1->AddLed(leds[i]);
       }

       pat1 = new adk::led::TrailLEDPattern(col1, col2, col3,
               0.1, 0.3,  // Head is 10%, body is 30% of LED ring size
               0, 1.0,    // Start at 0 degrees, 1.0 rps, or 20 steps
               true,
               0 /* infinite pulses*/, final_rgb,
               gp1);

       pat1->Start(1);
       std::this_thread::sleep_for(
               std::chrono::duration<int, std::milli>(1200));
       pat1->Stop();
       while (pat1->Running()) {
          std::this_thread::sleep_for(
              std::chrono::duration<int, std::milli>(20));
       }
       delete (pat1);

       // Type 3 pattern is spinning pattern
       // So test the RGB values for the head and body and tail are as expected
       // This test should confirm that the HEAD colour LED moves from 1 to 7
       // The BODY is the next 2 LEDs
       // The remaining LEDs are the background colour

#ifdef OUTPUT_FOR_LED_SIMULATOR
       std::cout << "prep for led ring " << std::endl;
       std::cout << std::hex;
       for (int j=0; j < leds[0]->transition_cols_.size(); j++) {
           for (int i=0; i < max_leds; i++) {
               adk::led::RGB temp = leds[i]->transition_cols_[j];
               std::cout << " #";
               std::cout << std::setfill('0') << std::setw(2) << temp.red_;
               std::cout << std::setfill('0') << std::setw(2) << temp.green_;
               std::cout << std::setfill('0') << std::setw(2) << temp.blue_;
           }
           std::cout << std::endl;
       }
#endif
       // Check first set is just HEAD and BACKGROUND
       ASSERT_EQ(col1.red_, leds[0]->transition_cols_[0].red_);
       ASSERT_EQ(col1.red_, leds[max_leds-1]->transition_cols_[0].red_);
       for (int i=1; i < max_leds-1; i++) {
           ASSERT_EQ(col3.red_, leds[i]->transition_cols_[0].red_);
       }
       // Check after 1 second, the set has Head, Body and Background
       // Check head colour for 2 LEDs
       ASSERT_EQ(col1.red_, leds[0]->transition_cols_[20].red_);
       ASSERT_EQ(col1.red_, leds[max_leds-1]->transition_cols_[20].red_);
       // check body colour is "behind" head, size will be 6 LEDs
       ASSERT_EQ(col2.red_, leds[max_leds-2]->transition_cols_[20].red_);
       ASSERT_EQ(col2.red_, leds[max_leds-7]->transition_cols_[20].red_);
       // check background colour
       for (int i=8; i < max_leds; i++) {
           ASSERT_EQ(col3.red_, leds[max_leds-i]->transition_cols_[20].red_);
       }
}

/* Trail Type tests
 * Forward
 * Backwards
 * leds = 10
 *   head = 0, body = 50
 *   head = 10 body = 50
 *   head = 50 body = 10
 *   head = 0 body = 0 => Update doxygen to state head =0 has minimum 1 LED for head but body =0 means no body,
 *
 */
TEST(TrailTests, TrailTestBackwardsBodyDoesntGrow) {
       auto ledgp1 = std::make_shared<adk::led::LedGroup>();

       auto gp1 = std::make_shared<adk::led::AppFunctionInterface>(ledgp1);
       adk::led::LedPattern* pat1;

       adk::led::RGB col1(0xff, 0xff, 0xff);
       adk::led::RGB col2(0xc8, 0, 0);
       adk::led::RGB col3(0, 0, 0x44);
       adk::led::RGB final_rgb(0, 0, 0);

       int max_leds = 20;

       std::vector<std::shared_ptr<adk::led::testLED>> leds(max_leds);
       for (int i=0; i < max_leds; i++) {
         leds[i] = std::make_shared<adk::led::testLED>();
       }

       // Create the LED list to run the 'trail' pattern on
       for (int i=0; i < max_leds; i++) {
           ledgp1->AddLed(leds[i]);
       }

       pat1 = new adk::led::TrailLEDPattern(col1, col2, col3,
               0.1, 0.3,  // head is 10%, body is 30%
               0, -1.0,   // Start angle 0 degrees, 1 rev per second or 20 steps per second
               false,     // body does not grow 
               0 /* infinite pulses*/, final_rgb,
               gp1);

       pat1->Start(1);
       std::this_thread::sleep_for(
               std::chrono::duration<int, std::milli>(1200));
       pat1->Stop();
       while (pat1->Running()) {
         std::this_thread::sleep_for(
               std::chrono::duration<int, std::milli>(20));
       }
       delete (pat1);

       // Test the RGB values for the head and body and tail are as expected
       // This test should confirm that the HEAD colour LED moves from 1 to 7
       // The BODY is the next 2 LEDs
       // The remaining LEDs are the background colour

#ifdef OUTPUT_FOR_LED_SIMULATOR
       std::cout << "prep for led ring " << std::endl;
       std::cout << std::hex;
       for (int j=0; j < leds[0]->transition_cols_.size(); j++) {
           std::cout << "\"";
           for (int i=0; i < max_leds; i++) {
               adk::led::RGB temp = leds[i]->transition_cols_[j];
               std::cout << " #";
               std::cout << std::setfill('0') << std::setw(2) << temp.red_;
               std::cout << std::setfill('0') << std::setw(2) << temp.green_;
               std::cout << std::setfill('0') << std::setw(2) << temp.blue_;
           }
           std::cout << "\"," << std::endl;
       }
#endif
       // Check head colour for 2 LEDs
       std::cout << std::hex;
       ASSERT_EQ(col1.red_, leds[0]->transition_cols_[0].red_);
       ASSERT_EQ(col1.red_, leds[1]->transition_cols_[0].red_);
       // check body colour is "behind" head, size will be 6 LEDs
       ASSERT_EQ(col2.red_, leds[2]->transition_cols_[0].red_);
       ASSERT_EQ(col2.red_, leds[7]->transition_cols_[0].red_);
       // check background colour
       for (int i=8; i < max_leds; i++) {
           ASSERT_EQ(col3.red_, leds[i]->transition_cols_[0].red_);
       }
}

class DirectionTestsSet :
    public ::testing::TestWithParam<float> {
};


TEST_P(DirectionTestsSet, DirectionTestsNoBody) {
  auto ledgp1 = std::make_shared<adk::led::LedGroup>();

  auto gp1 = std::make_shared<adk::led::AppFunctionInterface>(ledgp1);
  adk::led::DirectionLEDPattern* pat1;

  adk::led::RGB col1(0xff, 0xff, 0xff);
  adk::led::RGB col2(0xc8, 0, 0);
  adk::led::RGB col3(0, 0, 0x44);

  int max_leds = 10;  // The test assertions assume max_leds = 10
  unsigned int target_angle = static_cast<unsigned int>(GetParam());

  std::vector<std::shared_ptr<adk::led::testLED>> leds(max_leds);
  for (int i=0; i < max_leds; i++) {
    leds[i] = std::make_shared<adk::led::testLED>();
  }

  // Create the LED list to run the 'trail' pattern on
  for (int i=0; i < max_leds; i++) {
      ledgp1->AddLed(leds[i]);
  }

  pat1 = new adk::led::DirectionLEDPattern(col1, col2, col3,
          0.1, 0.0,  // head size, body size
          false,  // body does not grow; tests the Alexa use case
          1.0,    // revs per second
          0,      // offset angle
          gp1);

  pat1->Start(target_angle, 1);  // target_angle in the API is unsigned
  std::this_thread::sleep_for(
          std::chrono::duration<int, std::milli>(1100));
  pat1->Stop();
  while (pat1->Running()) {
    std::this_thread::sleep_for(
          std::chrono::duration<int, std::milli>(20));
  }
  delete (pat1);

  target_angle %= 360;
  /* Check that the first set of LED colours has the HEAD at the target-180 degrees
   * and that the last one has the head colour at target position.
   */
  int expected_start_led_index = 0.5 + (max_leds/2) + ((max_leds * target_angle)/360.0);
  int expected_end_led_index = 0.5 + (max_leds * target_angle)/360.0;
  int test_set_size = leds[0]->transition_cols_.size()-1;
  expected_start_led_index %= max_leds;
  expected_end_led_index %= max_leds;

  // Start should be just head and background
  std::cout << std::hex;
  ASSERT_EQ(leds[expected_start_led_index]->transition_cols_[0].red_, col1.red_);
  ASSERT_EQ(leds[expected_end_led_index]->transition_cols_[0].red_, col3.red_);
  // Final should be head and back in this test because body size is 0.0
  ASSERT_NE(leds[expected_start_led_index]->transition_cols_[test_set_size].red_, col2.red_);
  ASSERT_EQ(leds[expected_end_led_index]->transition_cols_[test_set_size].red_, col1.red_);
}

TEST_P(DirectionTestsSet, DirectionTestsFullBody) {
  auto ledgp1 = std::make_shared<adk::led::LedGroup>();

  auto gp1 = std::make_shared<adk::led::AppFunctionInterface>(ledgp1);
  adk::led::DirectionLEDPattern* pat1;

  adk::led::RGB col1(0xff, 0xff, 0xff);
  adk::led::RGB col2(0xc8, 0, 0);
  adk::led::RGB col3(0, 0, 0x44);

  int max_leds = 10;
  unsigned int target_angle = static_cast<unsigned int>(GetParam());

  std::vector<std::shared_ptr<adk::led::testLED>> leds(max_leds);
  for (int i=0; i < max_leds; i++) {
    leds[i] = std::make_shared<adk::led::testLED>();
  }

  // Create the LED list to run the 'trail' pattern on
  for (int i=0; i < max_leds; i++) {
      ledgp1->AddLed(leds[i]);
  }

  pat1 = new adk::led::DirectionLEDPattern(col1, col2, col3,
          0.1, 1.0,  // head size, body size
          false,  // body does not grow; tests the Alexa use case
          1.0,   // revs per second
          0,     // offset angle
          gp1);

  pat1->Start(target_angle, 1);
  std::this_thread::sleep_for(
          std::chrono::duration<int, std::milli>(400 + 1100));
  pat1->Stop();
  while (pat1->Running()) {
    std::this_thread::sleep_for(
          std::chrono::duration<int, std::milli>(20));
  }
  delete (pat1);

#ifdef OUTPUT_FOR_LED_SIMULATOR
    std::cout << "prep for led ring " << std::endl;
    std::cout << std::hex;
    for (int j=0; j < leds[0]->transition_cols_.size(); j++) {
        for (int i=0; i < max_leds; i++) {
            adk::led::RGB temp = leds[i]->transition_cols_[j];
            std::cout << " #";
            std::cout << std::setfill('0') << std::setw(2) << temp.red_;
            std::cout << std::setfill('0') << std::setw(2) << temp.green_;
            std::cout << std::setfill('0') << std::setw(2) << temp.blue_;
        }
        std::cout << std::endl;
    }
#endif

  /* Check that the first set of LED colours has the HEAD at the target-180 degrees
   * and that the last one has the head colour at target position.
   */
  target_angle %= 360;
  int expected_start_led_index = 0.5 + (max_leds/2) + ((max_leds * target_angle)/360.0);
  int expected_end_led_index = 0.5 + (max_leds * target_angle)/360.0;

  int test_set_size = leds[0]->transition_cols_.size()-1;
  expected_start_led_index %= max_leds;
  expected_end_led_index %= max_leds;

  std::cout << std::hex;
  // Start should be just head and background
  ASSERT_EQ(leds[expected_start_led_index]->transition_cols_[0].red_, col1.red_);
  ASSERT_EQ(leds[expected_end_led_index]->transition_cols_[0].red_, col3.red_);
  // Final should be head and body in this test because body size is 1.0
  ASSERT_EQ(leds[expected_start_led_index]->transition_cols_[test_set_size].red_, col2.red_);
  // Head is just 0.1 so there should only be 1 'head_col'
  int other_side = (expected_end_led_index+1) % max_leds;
  ASSERT_NE(leds[other_side]->transition_cols_[test_set_size].red_, col1.red_);
  other_side =  (expected_end_led_index - 1);
  if (other_side < 0) {
    other_side += max_leds;
  }
  ASSERT_NE(leds[other_side]->transition_cols_[test_set_size].red_, col1.red_);
}

TEST_P(DirectionTestsSet, DirectionTestsHalfBody) {
  auto ledgp1 = std::make_shared<adk::led::LedGroup>();

  auto gp1 = std::make_shared<adk::led::AppFunctionInterface>(ledgp1);
  adk::led::DirectionLEDPattern* pat1;

  adk::led::RGB col1(0xff, 0xff, 0xff);
  adk::led::RGB col2(0xc8, 0, 0);
  adk::led::RGB col3(0, 0, 0x44);

  int max_leds = 10;  // The test assertions assume max_leds = 10
  unsigned int target_angle = static_cast<unsigned int>(GetParam());

  std::vector<std::shared_ptr<adk::led::testLED>> leds(max_leds);
  for (int i=0; i < max_leds; i++) {
    leds[i] = std::make_shared<adk::led::testLED>();
  }

  // Create the LED list to run the 'trail' pattern on
  for (int i=0; i < max_leds; i++) {
      ledgp1->AddLed(leds[i]);
  }

  pat1 = new adk::led::DirectionLEDPattern(col1, col2, col3,
          0.1, 0.2,  // head size, body size
          false,  // body does not grow; tests the Alexa use case
          1.0,    // revs per second
          0,      // offset angle
          gp1);

  pat1->Start(target_angle, 1);
  std::this_thread::sleep_for(
          std::chrono::duration<int, std::milli>(1100));
  pat1->Stop();
  while (pat1->Running()) {
    std::this_thread::sleep_for(
          std::chrono::duration<int, std::milli>(20));
  }
  delete (pat1);

  /* Check that the first set of LED colours has the HEAD at the target-180 degrees
   * and that the last one has the head colour at target position.
   */
  target_angle %= 360;
  int expected_start_led_index = 0.5 + (max_leds/2) + ((max_leds * target_angle)/360.0);
  int expected_end_led_index = 0.5 + (max_leds * target_angle)/360.0;
  int test_set_size = leds[0]->transition_cols_.size()-1;
  expected_start_led_index %= max_leds;
  expected_end_led_index %= max_leds;

  // Start should be just head and background
  ASSERT_EQ(leds[expected_start_led_index]->transition_cols_[0].red_, col1.red_);
  ASSERT_EQ(leds[expected_end_led_index]->transition_cols_[0].red_, col3.red_);
  // Final should be head and body in this test because body size is 0.2
  ASSERT_EQ(leds[expected_start_led_index]->transition_cols_[test_set_size].red_, col3.red_);
  // Since body is 0.2, we should have 2 body colours after the head
  int check_idx = (expected_end_led_index+1) % max_leds;
  for (int i =0; i< 2; i++) {
      ASSERT_EQ(leds[check_idx]->transition_cols_[test_set_size].red_, col2.red_);
      ++check_idx;
      check_idx %= max_leds;
  }
  // check next one is background
  ASSERT_EQ(leds[check_idx]->transition_cols_[test_set_size].red_, col3.red_);
  check_idx = (expected_end_led_index-1);
  if (check_idx == -1) {
      check_idx = max_leds-1;
  }
  for (int i =0; i< 2; i++) {
      ASSERT_EQ(leds[check_idx]->transition_cols_[test_set_size].red_, col2.red_);
      --check_idx;
      if (check_idx == -1) {
          check_idx = max_leds-1;
      }
  }
  // check next one is background
  ASSERT_EQ(leds[check_idx]->transition_cols_[test_set_size].red_, col3.red_);
}


class ReverseDirectionTestsSet :
    public ::testing::TestWithParam<float> {
};

TEST_P(ReverseDirectionTestsSet, ReverseDirectionTestsFullBody) {
  auto ledgp1 = std::make_shared<adk::led::LedGroup>();

  auto gp1 = std::make_shared<adk::led::AppFunctionInterface>(ledgp1);
  adk::led::ReverseDirectionLEDPattern* pat1;

  adk::led::RGB col1(0xff, 0xff, 0xff);
  adk::led::RGB col2(0xc8, 0, 0);
  adk::led::RGB col3(0, 0, 0x44);

  int max_leds = 10;  // The test assertions assume max_leds = 10
  unsigned int target_angle = static_cast<unsigned int>(GetParam());

  std::vector<std::shared_ptr<adk::led::testLED>> leds(max_leds);
  for (int i=0; i < max_leds; i++) {
    leds[i] = std::make_shared<adk::led::testLED>();
  }

  // Create the LED list to run the 'reverse direction' pattern on
  for (int i=0; i < max_leds; i++) {
      ledgp1->AddLed(leds[i]);
  }

  pat1 = new adk::led::ReverseDirectionLEDPattern(col1, col2, col3,
          0.1, 0.5, // head size, body size
          1.0,      // revs per second
          0,        // offset angle
          gp1);

  pat1->Start(target_angle, 1);
  std::this_thread::sleep_for(
          std::chrono::duration<int, std::milli>(1100));
  pat1->Stop();
  while (pat1->Running()) {
    std::this_thread::sleep_for(
          std::chrono::duration<int, std::milli>(20));
  }
  delete (pat1);


#ifdef OUTPUT_FOR_LED_SIMULATOR
    std::cout << "prep for led ring " << std::endl;
    std::cout << std::hex;
    for (int j=0; j < leds[0]->transition_cols_.size(); j++) {
        for (int i=0; i < max_leds; i++) {
            adk::led::RGB temp = leds[i]->transition_cols_[j];
            std::cout << " #";
            std::cout << std::setfill('0') << std::setw(2) << temp.red_;
            std::cout << std::setfill('0') << std::setw(2) << temp.green_;
            std::cout << std::setfill('0') << std::setw(2) << temp.blue_;
        }
        std::cout << std::endl;
    }
#endif


  /* Check that the last set of LED colours has the HEAD at the target-180 degrees
   * and that the first one has the head colour at target position.
   */
  target_angle %= 360;

  int expected_start_led_index = 0.5 + (max_leds/2) + ((max_leds * target_angle)/360.0);
  int expected_end_led_index = 0.5 + (max_leds * target_angle)/360.0;
  int test_set_size = leds[0]->transition_cols_.size()-1;
  expected_start_led_index %= max_leds;
  expected_end_led_index %= max_leds;

  // Start should be just head and body
  ASSERT_EQ(leds[expected_end_led_index]->transition_cols_[0].red_, col1.red_);
  ASSERT_EQ(leds[expected_start_led_index]->transition_cols_[0].red_, col2.red_);
  // Penultimate line should have head and background
  ASSERT_EQ(leds[expected_start_led_index]->transition_cols_[test_set_size - 1].red_, col1.red_);
  int tmp = expected_start_led_index + 1;
  tmp = tmp % max_leds;
  for (int i = 0; i < max_leds-1; i++) {
      ASSERT_EQ(leds[tmp]->transition_cols_[test_set_size - 1].red_, col3.red_);
      ++tmp;
      if (tmp == max_leds) {
          tmp= 0;
      }
  }

  // Final should be just background
  ASSERT_EQ(leds[expected_end_led_index]->transition_cols_[test_set_size].red_, col3.red_);
  for (int i =0; i< max_leds; i++) {
      ASSERT_EQ(leds[i]->transition_cols_[test_set_size].red_, col3.red_);
  }
}

TEST(BasicTypeTests, BasicTest1Pattern) {
    auto ledgp1 = std::make_shared<adk::led::LedGroup>();

    auto gp1 = std::make_shared<adk::led::AppFunctionInterface>(ledgp1);
    adk::led::LedPattern* pat1;

    adk::led::RGB col1(250, 128, 240);

    auto led1 = std::make_shared<adk::led::testLED>();
    ledgp1->AddLed(led1);

    const int on = 10, off = 20, rep = 2, delay = 50;
    const int min_runtime = (on+off)*rep+delay;
    std::vector<int> expected_transition_times;
    expected_transition_times.push_back(0);
    for (int j=0; j < 2; j++) {
        for (int i=0; i < rep; i++) {
            expected_transition_times.push_back(on);
            expected_transition_times.push_back(off);
        }
        expected_transition_times.pop_back();
        expected_transition_times.push_back(off+delay);
    }

    pat1 = new adk::led::BasicLEDPattern(on, off, delay, rep, gp1);
    pat1->Start(1);

    std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(min_runtime*2));
    pat1->Stop();
    while (pat1->Running()) {
      std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(20));
    }
    delete (pat1);

    // Confirm that the transition times are as expected for 1 pattern
    std::chrono::steady_clock::time_point point1, point2;
    point1 = led1->transition_times_[0];

    int i = 0;
    for (   std::vector<std::chrono::steady_clock::time_point>::iterator it =
            led1->transition_times_.begin();
            it != led1->transition_times_.end(); ++it, ++i) {
        point2 = *it;
        auto delta = (point2-point1);
        std::chrono::milliseconds ms =
                std::chrono::duration_cast<std::chrono::milliseconds>(delta);
        ASSERT_EQ(ms.count(), expected_transition_times[i]);
        point1 = point2;
    }
}

TEST(BasicTests, BasicTest2Patterns) {
    auto ledgp1 = std::make_shared<adk::led::LedGroup>();
    auto gp1 = std::make_shared<adk::led::AppFunctionInterface>(ledgp1);
    adk::led::LedPattern* pat1;
    adk::led::LedPattern* pat2;
    auto led1 = std::make_shared<adk::led::testLED>();
    ledgp1->AddLed(led1);

    const int on1 = 10, off1 = 20, rep1 = 2, delay1 = 50;
    const int min_runtime1 = (on1 + off1) * rep1 + delay1;
    std::vector<int> expected_transition_times1;
    expected_transition_times1.push_back(0);
    for (int j=0; j < 2; j++) {
        for (int i=0; i < rep1; i++) {
            expected_transition_times1.push_back(on1);
            expected_transition_times1.push_back(off1);
        }
        expected_transition_times1.pop_back();
        expected_transition_times1.push_back(off1 + delay1);
    }

    const int on2 = 20, off2 = 10, rep2 = 3, delay2 = 25;
    const int min_runtime2 = (on2 + off2) * rep2 + delay2;
    std::vector<int> expected_transition_times2;
    expected_transition_times2.push_back(0);
    for (int j=0; j < 2; j++) {
        for (int i=0; i < rep2; i++) {
            expected_transition_times2.push_back(on2);
            expected_transition_times2.push_back(off2);
        }
        expected_transition_times2.pop_back();
        expected_transition_times2.push_back(off2 + delay2);
    }

    pat1 = new adk::led::BasicLEDPattern(on1, off1, delay1, rep1, gp1);
    pat2 = new adk::led::BasicLEDPattern(on2, off2, delay2, rep2, gp1);
    // Run Pattern1 for a short while
    pat1->Start(1);
    // Ensure the min run time allows for the time to start the pattern
    // If we don't allow the pattern to run through
    std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(min_runtime1 + 100));
    // Now run pattern 2. Pattern 2 uses the same group as pattern 1
    // so we should see the deltas change to the pattern 2 deltas.
    int pat1_ended_index = led1->transition_times_.size();
    pat2->Start(1);
    while (pat1->Running()) {
      std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(2));
    }
    std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(min_runtime2 + 100));
    //  Update the test to confirm that stopping ALL patterns is successful
    pat1->StopAll();
    // Wait for confirmation that the patterns have stopped
    int pat2_ended_index = led1->transition_times_.size();
    while (pat2->Running()) {
      std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(2));
    }
    // Note that the loops above could add 4 ms to the stop time if the
    // 'running' flag is set just after the check, and before we start
    // the 2ms wait. Later on we allow 4ms leeway.

    std::this_thread::sleep_for(std::chrono::duration<int, std::milli>(500));
    std::chrono::steady_clock::time_point StopTime =
          std::chrono::steady_clock::now();

    // Read the last transition time from group1.
    std::chrono::steady_clock::time_point FinalTransition =
            led1->transition_times_.back();
    auto delta = (FinalTransition - StopTime);

    // delta should be negative
    std::chrono::milliseconds ms =
            std::chrono::duration_cast<std::chrono::milliseconds>(delta);

    ASSERT_LT(ms.count(), -500);

    // Confirm that the transition times are as expected for 1 pattern
    std::chrono::steady_clock::time_point point1, point2;
    point1 = led1->transition_times_[0];

    std::vector<std::chrono::steady_clock::time_point>::iterator it;
    it = led1->transition_times_.begin();
    for (int i=0 ;
          i < pat1_ended_index;
          ++it, ++i) {
        point2 = *it;
        auto delta = (point2-point1);
        std::chrono::milliseconds ms =
                std::chrono::duration_cast<std::chrono::milliseconds>(delta);
        ASSERT_EQ(expected_transition_times1[i], ms.count());
        point1 = point2;
    }

    // Confirm that the transition times are as expected for 2 pattern
    point1 = led1->transition_times_[pat1_ended_index];

    for (int i=0 ;
            i < (pat2_ended_index - pat1_ended_index);
            ++it, ++i) {
        point2 = *it;
        auto delta = (point2 - point1);
        std::chrono::milliseconds ms =
                std::chrono::duration_cast<std::chrono::milliseconds>(delta);
        ASSERT_EQ(ms.count(), expected_transition_times2[i]);
        point1 = point2;
    }
    delete (pat1);
    delete (pat2);
}

/* 2 groups, each with differend LEDs */
TEST(BasicTests, BasicTest2Groups) {
    auto ledgp1 = std::make_shared<adk::led::LedGroup>();
    auto ledgp2 = std::make_shared<adk::led::LedGroup>();
    auto gp1 = std::make_shared<adk::led::AppFunctionInterface>(ledgp1);
    auto gp2 = std::make_shared<adk::led::AppFunctionInterface>(ledgp2);
    auto led1 = std::make_shared<adk::led::testLED>();
    auto led2 = std::make_shared<adk::led::testLED>();
    ledgp1->AddLed(led1);
    ledgp2->AddLed(led2);

    adk::led::LedPattern* pat1;
    adk::led::LedPattern* pat2;

    const int on = 10, off = 20, rep = 2, delay = 50;
    const int min_runtime = (on+off)*rep+delay;
    std::vector<int> expected_transition_times;
    expected_transition_times.push_back(0);
    for (int j=0; j < 2; j++) {
        for (int i=0; i < rep; i++) {
            expected_transition_times.push_back(on);
            expected_transition_times.push_back(off);
        }
        expected_transition_times.pop_back();
        expected_transition_times.push_back(off+delay);
    }

    pat1 = new adk::led::BasicLEDPattern(on, off, delay, rep, gp1);
    pat2 = new adk::led::BasicLEDPattern(on, off, delay, rep, gp2);
    pat1->Start(1);
    pat2->Start(1);
    std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(min_runtime*2));
    pat1->Stop();
    pat2->Stop();
    while (pat1->Running()) {
      std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(20));
    }
    while (pat2->Running()) {
      std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(20));
    }
    delete (pat1);
    delete (pat2);

    // Confirm that the transition times are as expected for 1 pattern
    std::chrono::steady_clock::time_point point1, point2;
    point1 = led1->transition_times_[0];

    int i = 0;
    for (   std::vector<std::chrono::steady_clock::time_point>::iterator it =
            led1->transition_times_.begin();
            it != led1->transition_times_.end(); ++it, ++i) {
        point2 = *it;
        auto delta = (point2-point1);
        std::chrono::milliseconds ms =
                std::chrono::duration_cast<std::chrono::milliseconds>(delta);
        ASSERT_EQ(ms.count(), expected_transition_times[i]);
        point1 = point2;
    }

    // Confirm that the transition times are as expected for 1 pattern
    point1 = led2->transition_times_[0];
    i = 0;
    for (   std::vector<std::chrono::steady_clock::time_point>::iterator it =
            led2->transition_times_.begin();
            it != led2->transition_times_.end(); ++it, ++i) {
        point2 = *it;
        auto delta = (point2-point1);
        std::chrono::milliseconds ms =
                std::chrono::duration_cast<std::chrono::milliseconds>(delta);
        ASSERT_EQ(ms.count(), expected_transition_times[i]);
        point1 = point2;
    }
}

TEST(BasicTests, BasicTest2Groupstop1BeforeTheOther) {
    auto ledgp1 = std::make_shared<adk::led::LedGroup>();
    auto ledgp2 = std::make_shared<adk::led::LedGroup>();
    auto gp1 = std::make_shared<adk::led::AppFunctionInterface>(ledgp1);
    auto gp2 = std::make_shared<adk::led::AppFunctionInterface>(ledgp2);
    auto led1 = std::make_shared<adk::led::testLED>();
    auto led2 = std::make_shared<adk::led::testLED>();
    ledgp1->AddLed(led1);
    ledgp2->AddLed(led2);
    adk::led::LedPattern* pat1;
    adk::led::LedPattern* pat2;

    const int on = 10, off = 20, rep = 2, delay = 50;
    const int min_runtime = (on+off)*rep+delay;
    std::vector<int> expected_transition_times;
    expected_transition_times.push_back(0);
    // Prepare the list of expected transition times
    for (int j=0; j < 4; j++) {
        for (int i=0; i < rep; i++) {
            expected_transition_times.push_back(on);
            expected_transition_times.push_back(off);
        }
        expected_transition_times.pop_back();
        expected_transition_times.push_back(off+delay);
    }

    pat1 = new adk::led::BasicLEDPattern(on, off, delay, rep, gp1);
    pat1->Start(1);

    pat2 = new adk::led::BasicLEDPattern(on, off, delay, rep, gp2);
    pat2->Start(1);
    std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(min_runtime*2));
    pat1->Stop();
    // Keep running for another 2 cycles now, confirm that group 1 has stopped
    std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(min_runtime*2));
    pat2->Stop();
    while (pat1->Running()) {
      std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(20));
    }
    while (pat2->Running()) {
      std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(20));
    }
    delete (pat1);
    delete (pat2);

    // Confirm that the transition times are as expected for 1 pattern
    std::chrono::steady_clock::time_point point1, point2;
    point1 = led1->transition_times_[0];

    int i = 0;
    for (   std::vector<std::chrono::steady_clock::time_point>::iterator it =
            led1->transition_times_.begin();
            it != led1->transition_times_.end(); ++it, ++i) {
        point2 = *it;
        auto delta = (point2-point1);
        std::chrono::milliseconds ms =
                std::chrono::duration_cast<std::chrono::milliseconds>(delta);
        ASSERT_EQ(ms.count(), expected_transition_times[i]);
        point1 = point2;
    }

    // Confirm that the transition times are as expected for the 2nd pattern
    point1 = led2->transition_times_[0];
    i = 0;
    for (   std::vector<std::chrono::steady_clock::time_point>::iterator it =
            led2->transition_times_.begin();
            it != led2->transition_times_.end(); ++it, ++i) {
        point2 = *it;
        auto delta = (point2-point1);
        std::chrono::milliseconds ms =
                std::chrono::duration_cast<std::chrono::milliseconds>(delta);
        ASSERT_EQ(ms.count(), expected_transition_times[i]);
        point1 = point2;
    }

    // group2 should have more transitions than group 1
    ASSERT_GT(led2->transition_times_.size(), led1->transition_times_.size());
}

TEST(StaticTypeTests, StaticTest1Pattern) {
    auto ledgp1 = std::make_shared<adk::led::LedGroup>();

    auto gp1 = std::make_shared<adk::led::AppFunctionInterface>(ledgp1);
    adk::led::LedPattern* pat1;
    adk::led::RGB col1(0xff, 0x00, 0xff); // Magenta
    adk::led::RGB col2(0x00, 0xff, 0x00); // Green

    int max_leds = 16;
    std::vector<std::shared_ptr<adk::led::testLED>> leds(max_leds);
    for (int i=0; i < max_leds; i++) {
      leds[i] = std::make_shared<adk::led::testLED>();
    }
    // Create the LED list to run the 'interference' pattern on
    for (int i=0; i < max_leds; i++) {
        ledgp1->AddLed(leds[i]);
    }

    pat1 = new adk::led::StaticLEDPattern(col1, gp1);
    pat1->Start(1);
    pat1->Stop();


    while (pat1->Running()) {
            std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(200));
    }
    delete (pat1);

    pat1 = new adk::led::StaticLEDPattern(col2, gp1);
    pat1->Start(1);
    pat1->Stop();
    while (pat1->Running()) {
      std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(20));
    }
    delete (pat1);

    // Confirm that the LEDs are initially set to col1
    for (int i = 0; i< max_leds; i++) {
      ASSERT_EQ(leds[i]->transition_cols_[0].red_, col1.red_);
      ASSERT_EQ(leds[i]->transition_cols_[0].green_, col1.green_);
      ASSERT_EQ(leds[i]->transition_cols_[0].blue_, col1.blue_);
    }
    // Confirm that the LEDs are next set to col2
    for (int i = 0; i< max_leds; i++) {
      ASSERT_EQ(leds[i]->transition_cols_[1].red_, col2.red_);
      ASSERT_EQ(leds[i]->transition_cols_[1].green_, col2.green_);
      ASSERT_EQ(leds[i]->transition_cols_[1].blue_, col2.blue_);
    }
}


TEST(ConfigTests, ConfirmDbLoadsCorrectly) {
    std::unique_ptr<adk::led::LedConfig> led_config_ =
            std::move(adk::led::LedConfig::Create());

    // Confirm that the LedConfig_ struct could be created using
    // the db file supplied for unit tests.
    ASSERT_FALSE(NULL == led_config_.get());
}

TEST(WavePatternTests, WavePattern1Peak) {
    auto ledgp1 = std::make_shared<adk::led::LedGroup>();

    auto gp1 = std::make_shared<adk::led::AppFunctionInterface>(ledgp1);
    adk::led::WaveLEDPattern* pat1;

    adk::led::RGB col1(0x00, 0x00, 0x00);
    adk::led::RGB col2(0xff, 0xff, 0xff);
    adk::led::RGB col3(0x80, 0xc0, 0x40);

    int max_leds = 16;

    std::vector<std::shared_ptr<adk::led::testLED>> leds(max_leds);
    for (int i=0; i < max_leds; i++) {
      leds[i] = std::make_shared<adk::led::testLED>();
    }

    // Create the LED list to run the 'interference' pattern on
    for (int i=0; i < max_leds; i++) {
        ledgp1->AddLed(leds[i]);
    }

    pat1 = new adk::led::WaveLEDPattern(col1, col2, col3,
            1.0, 0,  // peak_dist, speed in rps
            0,  // initial offset
            0, // timeout
            gp1);

    pat1->Start(1);
    std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(200));
    pat1->Stop();
    while (pat1->Running()) {
      std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(20));
    }
    delete (pat1);


#ifdef OUTPUT_FOR_LED_SIMULATOR
       std::cout << "prep for led ring " << std::endl;
       std::cout << std::hex;
       for (int j=0; j < leds[0]->transition_cols_.size(); j++) {
           std::cout << "\"";
           for (int i=0; i < max_leds; i++) {
               adk::led::RGB temp = leds[i]->transition_cols_[j];
               std::cout << " #";
               std::cout << std::setfill('0') << std::setw(2) << temp.red_;
               std::cout << std::setfill('0') << std::setw(2) << temp.green_;
               std::cout << std::setfill('0') << std::setw(2) << temp.blue_;
           }
           std::cout << "\"," << std::endl;
       }
#endif

    /* Test assertions...
     * Ensure that each transition row is the same, since "speed" is 0
     * Ensure that the first colour entry is col1, and that the middle is col2
     */
   int mid = max_leds/2;
   int last_row = leds[0]->transition_times_.size()-1;

   // Start should have col1 at LED0 pos and col2 and middle LED pos
   ASSERT_EQ(leds[0]->transition_cols_[0].red_, col2.red_);
   ASSERT_EQ(leds[mid]->transition_cols_[0].red_, col1.red_);
   ASSERT_EQ(leds[0]->transition_cols_[0].green_, col2.green_);
   ASSERT_EQ(leds[mid]->transition_cols_[0].green_, col1.green_);
   ASSERT_EQ(leds[0]->transition_cols_[0].blue_, col2.blue_);
   ASSERT_EQ(leds[mid]->transition_cols_[0].blue_, col1.blue_);
   // check that a later LED colour is the same as the first
   ASSERT_EQ(leds[0]->transition_cols_[0].red_, leds[0]->transition_cols_[last_row].red_);
   ASSERT_EQ(leds[0]->transition_cols_[0].green_, leds[0]->transition_cols_[last_row].green_);
   ASSERT_EQ(leds[0]->transition_cols_[0].blue_, leds[0]->transition_cols_[last_row].blue_);
}

TEST(WavePatternTests, WavePattern2Peaks) {
    auto ledgp1 = std::make_shared<adk::led::LedGroup>();

    auto gp1 = std::make_shared<adk::led::AppFunctionInterface>(ledgp1);
    adk::led::WaveLEDPattern* pat1;

    adk::led::RGB col1(0x00, 0x00, 0x00);
    adk::led::RGB col2(0xff, 0xff, 0xff);
    adk::led::RGB col3(0x80, 0xc0, 0x40);

    int max_leds = 16;

    std::vector<std::shared_ptr<adk::led::testLED>> leds(max_leds);
    for (int i=0; i < max_leds; i++) {
      leds[i] = std::make_shared<adk::led::testLED>();
    }

    // Create the LED list to run the 'interference' pattern on
    for (int i=0; i < max_leds; i++) {
        ledgp1->AddLed(leds[i]);
    }

    pat1 = new adk::led::WaveLEDPattern(col1, col2, col3,
            0.5, 0,  // peak_dist, speed in rps
            0,  // initial offset
            0, // timeout
            gp1);

    pat1->Start(1);
    std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(200));
    pat1->Stop();
    while (pat1->Running()) {
      std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(20));
    }
    delete (pat1);


#ifdef OUTPUT_FOR_LED_SIMULATOR
       std::cout << "prep for led ring " << std::endl;
       std::cout << std::hex;
       for (int j=0; j < leds[0]->transition_cols_.size(); j++) {
           std::cout << "\"";
           for (int i=0; i < max_leds; i++) {
               adk::led::RGB temp = leds[i]->transition_cols_[j];
               std::cout << " #";
               std::cout << std::setfill('0') << std::setw(2) << temp.red_;
               std::cout << std::setfill('0') << std::setw(2) << temp.green_;
               std::cout << std::setfill('0') << std::setw(2) << temp.blue_;
           }
           std::cout << "\"," << std::endl;
       }
#endif

   // 2 peaks, so check quarter points
    int mid = max_leds/2;
    int quarter = max_leds/4;

    // Check start and quarter points - Note that due to sine rounding
    // we check that the values in the LED are close to the ranges, not
    // an exact match
    ASSERT_GE(leds[0]->transition_cols_[0].red_, col2.red_ - 1);
    ASSERT_LE(leds[0]->transition_cols_[0].red_, col2.red_ + 1);
    ASSERT_GE(leds[quarter]->transition_cols_[0].red_, col1.red_ -1);
    ASSERT_LE(leds[quarter]->transition_cols_[0].red_, col1.red_ +1);
    ASSERT_GE(leds[0]->transition_cols_[0].green_, col2.green_ -1);
    ASSERT_LE(leds[0]->transition_cols_[0].green_, col2.green_ +1);
    ASSERT_GE(leds[quarter]->transition_cols_[0].green_, col1.green_ - 1);
    ASSERT_LE(leds[quarter]->transition_cols_[0].green_, col1.green_ + 1);
    ASSERT_GE(leds[0]->transition_cols_[0].blue_, col2.blue_ - 1);
    ASSERT_LE(leds[0]->transition_cols_[0].blue_, col2.blue_ + 1);
    ASSERT_GE(leds[quarter]->transition_cols_[0].blue_, col1.blue_ - 1);
    ASSERT_LE(leds[quarter]->transition_cols_[0].blue_, col1.blue_ + 1);
    // Check middlie
    ASSERT_GE(leds[mid]->transition_cols_[0].red_, col2.red_ - 1);
    ASSERT_LE(leds[mid]->transition_cols_[0].red_, col2.red_ + 1);
    ASSERT_GE(leds[mid]->transition_cols_[0].green_, col2.green_ - 1);
    ASSERT_LE(leds[mid]->transition_cols_[0].green_, col2.green_ + 1);
    ASSERT_GE(leds[mid]->transition_cols_[0].blue_, col2.blue_ - 1);
    ASSERT_LE(leds[mid]->transition_cols_[0].blue_, col2.blue_ + 2);
}


TEST(QuadPatternTests, QuadPattern1) {
    auto ledgp1 = std::make_shared<adk::led::LedGroup>();

    auto gp1 = std::make_shared<adk::led::AppFunctionInterface>(ledgp1);
    adk::led::QuadLEDPattern* pat1;

    adk::led::RGB col1(0x80, 0xc0, 0x40);
    adk::led::RGB col2(0xff, 0xff, 0xff);
    adk::led::RGB col3(0x00, 0x00, 0x00);

    int max_leds = 16;

    std::vector<std::shared_ptr<adk::led::testLED>> leds(max_leds);
    for (int i=0; i < max_leds; i++) {
      leds[i] = std::make_shared<adk::led::testLED>();
    }

    // Create the LED list to run the 'interference' pattern on
    for (int i=0; i < max_leds; i++) {
        ledgp1->AddLed(leds[i]);
    }

    pat1 = new adk::led::QuadLEDPattern(col1, col2, col3,
            0.1, // head size
            30, // second offset
            1.0,  // speed in rps
            2, // repeats
            gp1);

    pat1->Start(1);
    std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(2000));
    pat1->Stop();
    while (pat1->Running()) {
      std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(20));
    }
    delete (pat1);

#ifdef OUTPUT_FOR_LED_SIMULATOR
       std::cout << "prep for led ring " << std::endl;
       std::cout << std::hex;
       for (int j=0; j < leds[0]->transition_cols_.size(); j++) {
           std::cout << "\"";
           for (int i=0; i < max_leds; i++) {
               adk::led::RGB temp = leds[i]->transition_cols_[j];
               std::cout << " #";
               std::cout << std::setfill('0') << std::setw(2) << temp.red_;
               std::cout << std::setfill('0') << std::setw(2) << temp.green_;
               std::cout << std::setfill('0') << std::setw(2) << temp.blue_;
           }
           std::cout << "\"," << std::endl;
       }
#endif
}

class PercentTestsSet :
    public ::testing::TestWithParam<int> {
};

TEST_P(PercentTestsSet, PercentAngle) {
    auto ledgp1 = std::make_shared<adk::led::LedGroup>();

    auto gp1 = std::make_shared<adk::led::AppFunctionInterface>(ledgp1);
    adk::led::PercentLEDPattern* pat1;

    adk::led::RGB col1(0x80, 0xc0, 0x40);
    adk::led::RGB col2(0xff, 0xff, 0xff);
    adk::led::RGB col3(0x01, 0x02, 0x04);

    int max_leds = 10;

    std::vector<std::shared_ptr<adk::led::testLED>> leds(max_leds);
    for (int i=0; i < max_leds; i++) {
      leds[i] = std::make_shared<adk::led::testLED>();
    }

    // Create the LED list to run the 'interference' pattern on
    for (int i=0; i < max_leds; i++) {
        ledgp1->AddLed(leds[i]);
    }

    pat1 = new adk::led::PercentLEDPattern(col1, col2, 
            0, // initial angle
            50, // timeout
            false,  // clockwise
            col3, // final
            gp1);

    pat1->Start(GetParam(), 1);
    std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(100));
    pat1->Stop();
    while (pat1->Running()) {
      std::this_thread::sleep_for(
            std::chrono::duration<int, std::milli>(20));
    }
    delete (pat1);

#ifdef OUTPUT_FOR_LED_SIMULATOR
       std::cout << "prep for led ring " << std::endl;
       std::cout << std::hex;
       for (int j=0; j < leds[0]->transition_cols_.size(); j++) {
           std::cout << "\"";
           for (int i=0; i < max_leds; i++) {
               adk::led::RGB temp = leds[i]->transition_cols_[j];
               std::cout << " #";
               std::cout << std::setfill('0') << std::setw(2) << temp.red_;
               std::cout << std::setfill('0') << std::setw(2) << temp.green_;
               std::cout << std::setfill('0') << std::setw(2) << temp.blue_;
           }
           std::cout << "\"," << std::endl;
       }
#endif

  // Check that the expected number of LEDs are lit and that the 2nd
  // row is the 'final' colour

  // Check that N LEDs are col1 and the rest are col2, note that this assumes
  // that the test was run with 'clockwise' = FALSE
  int i = 0;
  if (GetParam() > 0) {
    for (; i < max_leds * GetParam() / 100; i++) {
    ASSERT_GE(leds[i]->transition_cols_[0].red_, col1.red_);
    ASSERT_LE(leds[i]->transition_cols_[0].green_, col1.green_);
    ASSERT_LE(leds[i]->transition_cols_[0].blue_, col1.blue_);
    }
  }

  if (GetParam() < 100) {
    for (; i < max_leds; i++) {
    ASSERT_GE(leds[i]->transition_cols_[0].red_, col2.red_);
    ASSERT_LE(leds[i]->transition_cols_[0].green_, col2.green_);
    ASSERT_LE(leds[i]->transition_cols_[0].blue_, col2.blue_);
    }
  }
  
  // Check that the 'final' colour is set correctly
  for (int i = 0; i < max_leds; i++) {
    ASSERT_GE(leds[i]->transition_cols_[1].red_, col3.red_);
    ASSERT_LE(leds[i]->transition_cols_[1].green_, col3.green_);
    ASSERT_LE(leds[i]->transition_cols_[1].blue_, col3.blue_);
  }
}

const float test_dir_angles[] = {
    -360.0, -90.0,
    320.0, 330.0, 350.0, 0.0, 10.0, 35.0, 50.0,
    90.0,
    140.0, 150.0, 170.0, 180.0, 190.0, 215.0, 220.0,
    270.0,
    720.0
};
INSTANTIATE_TEST_CASE_P(DirectionTests, DirectionTestsSet, ::testing::ValuesIn(test_dir_angles));

const float rev_test_dir_angles[] = {-360.0, -90.0, 0.0, 90.0, 180.0, 270.0, 720.0};
INSTANTIATE_TEST_CASE_P(ReverseDirectionTests, ReverseDirectionTestsSet, ::testing::ValuesIn(rev_test_dir_angles));

const int percent_test_percents[] = {0, 10, 20, 30, 40, 50, 90, 100};
INSTANTIATE_TEST_CASE_P(PercentAngle, PercentTestsSet, ::testing::ValuesIn(percent_test_percents));

int main(int argc, char **argv) {
    testing::InitGoogleTest(&argc, argv);

    return RUN_ALL_TESTS();
}

