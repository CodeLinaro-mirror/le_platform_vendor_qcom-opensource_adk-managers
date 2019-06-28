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

#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include "button-config.h"

using ::testing::AtLeast;
using ::testing::Return;
using ::testing::StartsWith;
using ::testing::_;

namespace {

class ButtonConfigPreDatabaseLoadTest : public ::testing::Test {
 public:
  adk::button::ButtonConfig button_config_;
};

TEST_F(ButtonConfigPreDatabaseLoadTest, GetInputDevicePathHasDefault) {
  EXPECT_EQ(0, button_config_.GetInputDevicePaths().size());
}

TEST_F(ButtonConfigPreDatabaseLoadTest, GetButtonNameReturnsNothing) {
  adk::button::KeyCombo empty_combo;
  EXPECT_EQ("", button_config_.GetButtonName(empty_combo));
}

TEST_F(ButtonConfigPreDatabaseLoadTest, MapContainsNoKeys) {
  EXPECT_FALSE(button_config_.MapContains(0));
}

TEST_F(ButtonConfigPreDatabaseLoadTest, MapContainsNoCombos) {
  adk::button::KeyCombo empty_combo;
  adk::button::KeyCombo dummy_combo({0});
  EXPECT_FALSE(button_config_.MapContains(empty_combo));
  EXPECT_FALSE(button_config_.MapContains(dummy_combo));
}

}  // namespace
