/*
 * Copyright (c) 2019, The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 *       copyright notice, this list of conditions and the following
 *       disclaimer in the documentation and/or other materials provided
 *       with the distribution.
 *     * Neither the name of The Linux Foundation nor the names of its
 *       contributors may be used to endorse or promote products derived
 *       from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 * IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <adk/config/config.h>
#include <thread>
#include "adk/log.h"
#include "effect-controller-dap.h"
#include "effect-controller.h"
#include "gtest/gtest.h"

namespace adk {
namespace audiomanager {

// virtualx soundx unit tests

class VirtualxSoundxTest : public ::testing::Test {
 public:
    sd_bus_message *m = NULL;
    sd_bus *bus = NULL;
    const char *read_msg;

 protected:
    virtual void SetUp() {
        int r = sd_bus_open_user(&bus);
        if (r < 0) {
            ADK_LOG_ERROR("Line %d VirtualxSoundxTest::%s Failed", __LINE__,
                __func__);
            return;
        }
    }

    virtual void TearDown() { sd_bus_flush_close_unref(bus); }
};

TEST_F(VirtualxSoundxTest, RunSoundxTest) {
    int r = -1;
    uint32_t min_uint32_t, max_uint32_t;
    double min_double, max_double;
    char *s1, *s2;
    std::unique_ptr<adk::config::Config> config_ =
        adk::config::Config::Create(CONFIG_FILENAME);
    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Enabled", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Enabled", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int enabled;
    r = sd_bus_message_read(m, "b", &enabled);
    ASSERT_GT(r, -1);

    EXPECT_EQ(enabled, 1);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Discard", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Discard", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int discard;
    r = sd_bus_message_read(m, "b", &discard);
    ASSERT_GT(r, -1);

    EXPECT_EQ(discard, 1);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "HeightDiscard", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "HeightDiscard", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int heightdiscard;
    r = sd_bus_message_read(m, "b", &heightdiscard);
    ASSERT_GT(r, -1);

    EXPECT_EQ(heightdiscard, 1);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "InModeRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min_uint32_t, s2, "u",
        &max_uint32_t);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0, min_uint32_t);
    EXPECT_EQ(5, max_uint32_t);

    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "InMode", NULL, "u", 5);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "InMode", NULL, &m, "u");
    ASSERT_GT(r, -1);
    uint32_t inmode;
    r = sd_bus_message_read(m, "u", &inmode);
    ASSERT_GT(r, -1);

    EXPECT_EQ(inmode, 5);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "OutModeRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min_uint32_t, s2, "u",
        &max_uint32_t);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0, min_uint32_t);
    EXPECT_EQ(4, max_uint32_t);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "OutMode", NULL, "u", 4);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "OutMode", NULL, &m, "u");
    ASSERT_GT(r, -1);
    uint32_t outmode;
    r = sd_bus_message_read(m, "u", &outmode);
    ASSERT_GT(r, -1);

    EXPECT_EQ(outmode, 4);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "InGainRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.003906250, min_double);
    EXPECT_EQ(1.000000000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "InGain", NULL, "d", 1.000000000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "InGain", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double ingain;
    r = sd_bus_message_read(m, "d", &ingain);
    ASSERT_GT(r, -1);

    EXPECT_EQ(ingain, 1.000000000);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "OutGainRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.062500000, min_double);
    EXPECT_EQ(4.00000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "OutGain", NULL, "d", 4.00000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "OutGain", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double outgain;
    r = sd_bus_message_read(m, "d", &outgain);
    ASSERT_GT(r, -1);

    EXPECT_EQ(outgain, 4.00000);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "DownMixCoEffRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.062500000, min_double);
    EXPECT_EQ(2.00000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "DownMixCoEff", NULL, "d", 2.00000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "DownMixCoEff", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double downmixcoeff;
    r = sd_bus_message_read(m, "d", &downmixcoeff);
    ASSERT_GT(r, -1);

    EXPECT_EQ(downmixcoeff, 2.00000);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "VirtualHeightEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "VirtualHeightEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int virtualheightenable;
    r = sd_bus_message_read(m, "b", &virtualheightenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(virtualheightenable, 1);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "VirtualHeightDecorrEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "VirtualHeightDecorrEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int virtualheightdecorrenable;
    r = sd_bus_message_read(m, "b", &virtualheightdecorrenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(virtualheightdecorrenable, 1);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "VirtualHeightElevfltEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "VirtualHeightElevfltEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int virtualheightelevfltenable;
    r = sd_bus_message_read(m, "b", &virtualheightelevfltenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(virtualheightelevfltenable, 1);

    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "VirtualHeightSurroundEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "VirtualHeightSurroundEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int virtualheightsurroundenable;
    r = sd_bus_message_read(m, "b", &virtualheightsurroundenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(virtualheightsurroundenable, 1);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "VirtualHeightToneAdjust", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "VirtualHeightToneAdjust", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int virtualheighttoneadjust;
    r = sd_bus_message_read(m, "b", &virtualheighttoneadjust);
    ASSERT_GT(r, -1);

    EXPECT_EQ(virtualheighttoneadjust, 1);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "VirtualHeightUpmixEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "VirtualHeightUpmixEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int virtualheightupmixenable;
    r = sd_bus_message_read(m, "b", &virtualheightupmixenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(virtualheightupmixenable, 1);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "HeightUpmixDelayRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min_uint32_t, s2, "u",
        &max_uint32_t);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0, min_uint32_t);
    EXPECT_EQ(1024, max_uint32_t);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "HeightUpmixDelay", NULL, "u", 1024);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "HeightUpmixDelay", NULL, &m, "u");
    ASSERT_GT(r, -1);
    uint32_t heightupmixdelay;
    r = sd_bus_message_read(m, "u", &heightupmixdelay);
    ASSERT_GT(r, -1);

    EXPECT_EQ(heightupmixdelay, 1024);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "HeightUpmixHpbEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "HeightUpmixHpbEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int heightupmixhpbenable;
    r = sd_bus_message_read(m, "b", &heightupmixhpbenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(heightupmixhpbenable, 1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "HeightUpmixHpbPanRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "HeightUpmixHpbPan", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "HeightUpmixHpbPan", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double heightupmixhpbpan;
    r = sd_bus_message_read(m, "d", &heightupmixhpbpan);
    ASSERT_GT(r, -1);

    EXPECT_EQ(heightupmixhpbpan, 1.0000);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "HeightUpmixQclsCutGainRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "HeightUpmixQclsCutGain", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "HeightUpmixQclsCutGain", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double heightupmixqclscutgain;
    r = sd_bus_message_read(m, "d", &heightupmixqclscutgain);
    ASSERT_GT(r, -1);

    EXPECT_EQ(heightupmixqclscutgain, 1.0000);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "HeightUpmixQclsBoostGainRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(4.0000, max_double);

    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "HeightUpmixQclsBoostGain", NULL, "d", 4.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "HeightUpmixQclsBoostGain", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double heightupmixqclsboostgain;
    r = sd_bus_message_read(m, "d", &heightupmixqclsboostgain);
    ASSERT_GT(r, -1);

    EXPECT_EQ(heightupmixqclsboostgain, 4.0000);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int tshd2horizenable;
    r = sd_bus_message_read(m, "b", &tshd2horizenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizenable, 1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizCentFrntMixRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizCentFrntMix", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizCentFrntMix", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double tshd2horizcentfrntmix;
    r = sd_bus_message_read(m, "d", &tshd2horizcentfrntmix);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizcentfrntmix, 1.0000);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int tshd2horizsurenable;
    r = sd_bus_message_read(m, "b", &tshd2horizsurenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizsurenable, 1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizSurLevelRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurLevel", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurLevel", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double tshd2horizsurlevel;
    r = sd_bus_message_read(m, "d", &tshd2horizsurlevel);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizsurlevel, 1.0000);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizPercurSelEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizPercurSelEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int tshd2horizpercurselenable;
    r = sd_bus_message_read(m, "b", &tshd2horizpercurselenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizpercurselenable, 1);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFtrTbhdxEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFtrTbhdxEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int tshd2horizftrtbhdxenable;
    r = sd_bus_message_read(m, "b", &tshd2horizftrtbhdxenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizftrtbhdxenable, 1);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFtrTbhdxProcMode", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizFtrTbhdxProcMode", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int tshd2horizftrtbhdxprocmode;
    r = sd_bus_message_read(m, "b", &tshd2horizftrtbhdxprocmode);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizftrtbhdxprocmode, 1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizFrtTbhdxSpkSzRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min_uint32_t, s2, "u",
        &max_uint32_t);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_uint32_t);
    EXPECT_EQ(12, max_uint32_t);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFrtTbhdxSpkSz", NULL, "u", 12);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFrtTbhdxSpkSz", NULL, &m, "u");
    ASSERT_GT(r, -1);
    uint32_t tshd2horizfrttbhdxspksz;
    r = sd_bus_message_read(m, "u", &tshd2horizfrttbhdxspksz);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizfrttbhdxspksz, 12);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizFrtTbhdxDynmsRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizFrtTbhdxDynms", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFrtTbhdxDynms", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double tshd2horizfrttbhdxdynms;
    r = sd_bus_message_read(m, "d", &tshd2horizfrttbhdxdynms);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizfrttbhdxdynms, 1.0000);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFrtTbhdxHpEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizFrtTbhdxHpEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int tshd2horizfrttbhdxhpenable;
    r = sd_bus_message_read(m, "b", &tshd2horizfrttbhdxhpenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizfrttbhdxhpenable, 1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizFrtTbhdxHpOrderRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min_uint32_t, s2, "u",
        &max_uint32_t);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(1, min_uint32_t);
    EXPECT_EQ(8, max_uint32_t);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFrtTbhdxHpOrder", NULL, "u", 8);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFrtTbhdxHpOrder", NULL, &m, "u");
    ASSERT_GT(r, -1);
    uint32_t tshd2horizfrttbhdxhporder;
    r = sd_bus_message_read(m, "u", &tshd2horizfrttbhdxhporder);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizfrttbhdxhporder, 8);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizFrtTbhdxBassRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0010, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizFrtTbhdxBass", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFrtTbhdxBass", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double tshd2horizfrttbhdxbass;
    r = sd_bus_message_read(m, "d", &tshd2horizfrttbhdxbass);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizfrttbhdxbass, 1.0000);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFrtTbhdxExtraBassRange", NULL,
        &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizFrtTbhdxExtraBass", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizFrtTbhdxExtraBass", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double tshd2horizfrttbhdxextrabass;
    r = sd_bus_message_read(m, "d", &tshd2horizfrttbhdxextrabass);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizfrttbhdxextrabass, 1.0000);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizCtrTbhdxEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizCtrTbhdxEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int tshd2horizctrtbhdxenable;
    r = sd_bus_message_read(m, "b", &tshd2horizctrtbhdxenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizctrtbhdxenable, 1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizCtrTbhdxSpkSzRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min_uint32_t, s2, "u",
        &max_uint32_t);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_uint32_t);
    EXPECT_EQ(12, max_uint32_t);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizCtrTbhdxSpkSz", NULL, "u", 12);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizCtrTbhdxSpkSz", NULL, &m, "u");
    ASSERT_GT(r, -1);
    uint32_t tshd2horizctrtbhdxspksz;
    r = sd_bus_message_read(m, "u", &tshd2horizctrtbhdxspksz);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizctrtbhdxspksz, 12);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizCtrTbhdxDynmsRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizCtrTbhdxDynms", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizCtrTbhdxDynms", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double tshd2horizctrtbhdxdynms;
    r = sd_bus_message_read(m, "d", &tshd2horizctrtbhdxdynms);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizctrtbhdxdynms, 1.0000);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizCtrTbhdxHpEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizCtrTbhdxHpEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int tshd2horizctrtbhdxhpenable;
    r = sd_bus_message_read(m, "b", &tshd2horizctrtbhdxhpenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizctrtbhdxhpenable, 1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizCtrTbhdxHpOrderRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min_uint32_t, s2, "u",
        &max_uint32_t);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(1, min_uint32_t);
    EXPECT_EQ(8, max_uint32_t);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizCtrTbhdxHpOrder", NULL, "u", 8);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizCtrTbhdxHpOrder", NULL, &m, "u");
    ASSERT_GT(r, -1);
    uint32_t tshd2horizctrtbhdxhporder;
    r = sd_bus_message_read(m, "u", &tshd2horizctrtbhdxhporder);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizctrtbhdxhporder, 8);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizCtrTbhdxBassRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0010, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizCtrTbhdxBass", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizCtrTbhdxBass", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double tshd2horizctrtbhdxbass;
    r = sd_bus_message_read(m, "d", &tshd2horizctrtbhdxbass);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizctrtbhdxbass, 1.0000);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizCtrTbhdxExtraBassRange", NULL,
        &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizCtrTbhdxExtraBass", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizCtrTbhdxExtraBass", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double tshd2horizctrtbhdxextrabass;
    r = sd_bus_message_read(m, "d", &tshd2horizctrtbhdxextrabass);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizctrtbhdxextrabass, 1.0000);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurTbhdxEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurTbhdxEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int tshd2horizsurtbhdxenable;
    r = sd_bus_message_read(m, "b", &tshd2horizsurtbhdxenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizsurtbhdxenable, 1);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurTbhdxProcMode", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizSurTbhdxProcMode", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int tshd2horizsurtbhdxprocmode;
    r = sd_bus_message_read(m, "b", &tshd2horizsurtbhdxprocmode);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizsurtbhdxprocmode, 1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizSurTbhdxSpkSzRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min_uint32_t, s2, "u",
        &max_uint32_t);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0, min_uint32_t);
    EXPECT_EQ(12, max_uint32_t);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurTbhdxSpkSz", NULL, "u", 12);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurTbhdxSpkSz", NULL, &m, "u");
    ASSERT_GT(r, -1);
    uint32_t tshd2horizsurtbhdxspksz;
    r = sd_bus_message_read(m, "u", &tshd2horizsurtbhdxspksz);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizsurtbhdxspksz, 12);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizSurTbhdxDynmsRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizSurTbhdxDynms", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurTbhdxDynms", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double tshd2horizsurtbhdxdynms;
    r = sd_bus_message_read(m, "d", &tshd2horizsurtbhdxdynms);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizsurtbhdxdynms, 1.0000);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurTbhdxHpEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizSurTbhdxHpEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int tshd2horizsurtbhdxhpenable;
    r = sd_bus_message_read(m, "b", &tshd2horizsurtbhdxhpenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizsurtbhdxhpenable, 1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizSurTbhdxHpOrderRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min_uint32_t, s2, "u",
        &max_uint32_t);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(1, min_uint32_t);
    EXPECT_EQ(8, max_uint32_t);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurTbhdxHpOrder", NULL, "u", 8);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurTbhdxHpOrder", NULL, &m, "u");
    ASSERT_GT(r, -1);
    uint32_t tshd2horizsurtbhdxhporder;
    r = sd_bus_message_read(m, "u", &tshd2horizsurtbhdxhporder);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizsurtbhdxhporder, 8);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizSurTbhdxBassRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0010, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizSurTbhdxBass", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurTbhdxBass", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double tshd2horizsurtbhdxbass;
    r = sd_bus_message_read(m, "d", &tshd2horizsurtbhdxbass);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizsurtbhdxbass, 1.0000);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurTbhdxExtraBassRange", NULL,
        &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizSurTbhdxExtraBass", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizSurTbhdxExtraBass", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double tshd2horizsurtbhdxextrabass;
    r = sd_bus_message_read(m, "d", &tshd2horizsurtbhdxextrabass);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizsurtbhdxextrabass, 1.0000);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizLfeTbhdxProcMode", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizLfeTbhdxProcMode", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int tshd2horizlfetbhdxprocmode;
    r = sd_bus_message_read(m, "b", &tshd2horizlfetbhdxprocmode);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizlfetbhdxprocmode, 1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizLfeTbhdxSpkSzRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min_uint32_t, s2, "u",
        &max_uint32_t);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0, min_uint32_t);
    EXPECT_EQ(12, max_uint32_t);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizLfeTbhdxSpkSz", NULL, "u", 12);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizLfeTbhdxSpkSz", NULL, &m, "u");
    ASSERT_GT(r, -1);
    uint32_t tshd2horizlfetbhdxspksz;
    r = sd_bus_message_read(m, "u", &tshd2horizlfetbhdxspksz);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizlfetbhdxspksz, 12);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizLfeTbhdxBassRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0010, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizLfeTbhdxBass", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizLfeTbhdxBass", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double tshd2horizlfetbhdxbass;
    r = sd_bus_message_read(m, "d", &tshd2horizlfetbhdxbass);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizlfetbhdxbass, 1.0000);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizLfeTbhdxGainRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.250000, min_double);
    EXPECT_EQ(4.000000, max_double);

    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizLfeTbhdxGain", NULL, "d", 4.000000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizLfeTbhdxGain", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double tshd2horizlfetbhdxgain;
    r = sd_bus_message_read(m, "d", &tshd2horizlfetbhdxgain);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizlfetbhdxgain, 4.000000);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFrtDefEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFrtDefEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int tshd2horizfrtdefenable;
    r = sd_bus_message_read(m, "b", &tshd2horizfrtdefenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizfrtdefenable, 1);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFrtDefRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFrtDef", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFrtDef", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double tshd2horizfrtdef;
    r = sd_bus_message_read(m, "d", &tshd2horizfrtdef);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizfrtdef, 1.0000);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurDefEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurDefEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int tshd2horizsurdefenable;
    r = sd_bus_message_read(m, "b", &tshd2horizsurdefenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizsurdefenable, 1);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurDefRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.000000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurDef", NULL, "d", 1.000000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurDef", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double tshd2horizsurdef;
    r = sd_bus_message_read(m, "d", &tshd2horizsurdef);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizsurdef, 1.000000);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizCtrDefEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizCtrDefEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int tshd2horizctrdefenable;
    r = sd_bus_message_read(m, "b", &tshd2horizctrdefenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizctrdefenable, 1);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizCtrDefRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.000000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizCtrDef", NULL, "d", 1.000000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizCtrDef", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double tshd2horizctrdef;
    r = sd_bus_message_read(m, "d", &tshd2horizctrdef);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizctrdef, 1.000000);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizDialogCEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizDialogCEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int tshd2horizdialogcenable;
    r = sd_bus_message_read(m, "b", &tshd2horizdialogcenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizdialogcenable, 1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizDialogCRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.000000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizDialogC", NULL, "d", 1.000000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizDialogC", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double tshd2horizdialogc;
    r = sd_bus_message_read(m, "d", &tshd2horizdialogc);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizdialogc, 1.000000);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFrtShpfEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFrtShpfEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int tshd2horizfrtshpfenable;
    r = sd_bus_message_read(m, "b", &tshd2horizfrtshpfenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizfrtshpfenable, 1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizFrtShpfFreqRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min_uint32_t, s2, "u",
        &max_uint32_t);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0, min_uint32_t);
    EXPECT_EQ(10, max_uint32_t);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFrtShpfFreq", NULL, "u", 10);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizFrtShpfFreq", NULL, &m, "u");
    ASSERT_GT(r, -1);
    uint32_t tshd2horizfrtshpffreq;
    r = sd_bus_message_read(m, "u", &tshd2horizfrtshpffreq);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizfrtshpffreq, 10);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurShpfEnable", NULL, "b", 1);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurShpfEnable", NULL, &m, "b");
    ASSERT_GT(r, -1);
    int tshd2horizsurshpfenable;
    r = sd_bus_message_read(m, "b", &tshd2horizsurshpfenable);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizsurshpfenable, 1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "Tshd2HorizSurShpfFreqRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min_uint32_t, s2, "u",
        &max_uint32_t);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0, min_uint32_t);
    EXPECT_EQ(10, max_uint32_t);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurShpfFreq", NULL, "u", 10);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "Tshd2HorizSurShpfFreq", NULL, &m, "u");
    ASSERT_GT(r, -1);
    uint32_t tshd2horizsurshpffreq;
    r = sd_bus_message_read(m, "u", &tshd2horizsurshpffreq);
    ASSERT_GT(r, -1);

    EXPECT_EQ(tshd2horizsurshpffreq, 10);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "AppFrtSpacehpfFreqRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(80.0000, min_double);
    EXPECT_EQ(1200.000000, max_double);

    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppFrtSpacehpfFreq",
        NULL, "d", 1200.000000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppFrtSpacehpfFreq", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double appfrtspacehpffreq;
    r = sd_bus_message_read(m, "d", &appfrtspacehpffreq);
    ASSERT_GT(r, -1);

    EXPECT_EQ(appfrtspacehpffreq, 1200.000000);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "AppSurSpacehpfFreqRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(80.0000, min_double);
    EXPECT_EQ(1200.000000, max_double);

    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSurSpacehpfFreq",
        NULL, "d", 1200.000000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSurSpacehpfFreq", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double appsurspacehpffreq;
    r = sd_bus_message_read(m, "d", &appsurspacehpffreq);
    ASSERT_GT(r, -1);

    EXPECT_EQ(appsurspacehpffreq, 1200.000000);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "AppFrtTbhdxSpkSizeRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min_uint32_t, s2, "u",
        &max_uint32_t);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(40, min_uint32_t);
    EXPECT_EQ(600, max_uint32_t);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppFrtTbhdxSpkSize", NULL, "u", 600);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppFrtTbhdxSpkSize", NULL, &m, "u");
    ASSERT_GT(r, -1);
    uint32_t appfrttbhdxspksize;
    r = sd_bus_message_read(m, "u", &appfrttbhdxspksize);
    ASSERT_GT(r, -1);

    EXPECT_EQ(appfrttbhdxspksize, 600);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppFrtTbhdxGainRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0010, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppFrtTbhdxGain", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppFrtTbhdxGain", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double appfrttbhdxgain;
    r = sd_bus_message_read(m, "d", &appfrttbhdxgain);
    ASSERT_GT(r, -1);

    EXPECT_EQ(appfrttbhdxgain, 1.0000);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppFrtTbhdxHprRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppFrtTbhdxHpr", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppFrtTbhdxHpr", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double appfrttbhdxhpr;
    r = sd_bus_message_read(m, "d", &appfrttbhdxhpr);
    ASSERT_GT(r, -1);

    EXPECT_EQ(appfrttbhdxhpr, 1.0000);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "AppFrtTbhdxExtBassRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppFrtTbhdxExtBass", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppFrtTbhdxExtBass", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double appfrttbhdxextbass;
    r = sd_bus_message_read(m, "d", &appfrttbhdxextbass);
    ASSERT_GT(r, -1);

    EXPECT_EQ(appfrttbhdxextbass, 1.0000);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "AppCtrTbhdxSpkSizeRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min_uint32_t, s2, "u",
        &max_uint32_t);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(40, min_uint32_t);
    EXPECT_EQ(600, max_uint32_t);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppCtrTbhdxSpkSize", NULL, "u", 600);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppCtrTbhdxSpkSize", NULL, &m, "u");
    ASSERT_GT(r, -1);
    uint32_t appctrtbhdxspksize;
    r = sd_bus_message_read(m, "u", &appctrtbhdxspksize);
    ASSERT_GT(r, -1);

    EXPECT_EQ(appctrtbhdxspksize, 600);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppCtrTbhdxGainRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0010, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppCtrTbhdxGain", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppCtrTbhdxGain", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double appctrtbhdxgain;
    r = sd_bus_message_read(m, "d", &appctrtbhdxgain);
    ASSERT_GT(r, -1);

    EXPECT_EQ(appctrtbhdxgain, 1.0000);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppCtrTbhdxHprRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppCtrTbhdxHpr", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppCtrTbhdxHpr", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double appctrtbhdxhpr;
    r = sd_bus_message_read(m, "d", &appctrtbhdxhpr);
    ASSERT_GT(r, -1);

    EXPECT_EQ(appctrtbhdxhpr, 1.0000);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "AppCtrTbhdxExtBassRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppCtrTbhdxExtBass", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppCtrTbhdxExtBass", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double appctrtbhdxextbass;
    r = sd_bus_message_read(m, "d", &appctrtbhdxextbass);
    ASSERT_GT(r, -1);

    EXPECT_EQ(appctrtbhdxextbass, 1.0000);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "AppSurTbhdxSpkSizeRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min_uint32_t, s2, "u",
        &max_uint32_t);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(40, min_uint32_t);
    EXPECT_EQ(600, max_uint32_t);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSurTbhdxSpkSize", NULL, "u", 600);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSurTbhdxSpkSize", NULL, &m, "u");
    ASSERT_GT(r, -1);
    uint32_t appsurtbhdxspksize;
    r = sd_bus_message_read(m, "u", &appsurtbhdxspksize);
    ASSERT_GT(r, -1);

    EXPECT_EQ(appsurtbhdxspksize, 600);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSurTbhdxGainRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0010, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSurTbhdxGain", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSurTbhdxGain", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double appsurtbhdxgain;
    r = sd_bus_message_read(m, "d", &appsurtbhdxgain);
    ASSERT_GT(r, -1);

    EXPECT_EQ(appsurtbhdxgain, 1.0000);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSurTbhdxHprRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSurTbhdxHpr", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSurTbhdxHpr", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double appsurtbhdxhpr;
    r = sd_bus_message_read(m, "d", &appsurtbhdxhpr);
    ASSERT_GT(r, -1);

    EXPECT_EQ(appsurtbhdxhpr, 1.0000);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "AppSurTbhdxExtBassRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSurTbhdxExtBass", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSurTbhdxExtBass", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double appsurtbhdxextbass;
    r = sd_bus_message_read(m, "d", &appsurtbhdxextbass);
    ASSERT_GT(r, -1);

    EXPECT_EQ(appsurtbhdxextbass, 1.0000);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "AppSubTbhdxSpkSizeRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min_uint32_t, s2, "u",
        &max_uint32_t);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(40, min_uint32_t);
    EXPECT_EQ(600, max_uint32_t);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSubTbhdxSpkSize", NULL, "u", 600);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSubTbhdxSpkSize", NULL, &m, "u");
    ASSERT_GT(r, -1);
    uint32_t appsubtbhdxspksize;
    r = sd_bus_message_read(m, "u", &appsubtbhdxspksize);
    ASSERT_GT(r, -1);

    EXPECT_EQ(appsubtbhdxspksize, 600);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSubTbhdxGainRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0010, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSubTbhdxGain", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSubTbhdxGain", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double appsubtbhdxgain;
    r = sd_bus_message_read(m, "d", &appsubtbhdxgain);
    ASSERT_GT(r, -1);

    EXPECT_EQ(appsubtbhdxgain, 1.0000);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSubTbhdxHprRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSubTbhdxHpr", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSubTbhdxHpr", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double appsubtbhdxhpr;
    r = sd_bus_message_read(m, "d", &appsubtbhdxhpr);
    ASSERT_GT(r, -1);

    EXPECT_EQ(appsubtbhdxhpr, 1.0000);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME,
        "AppSubTbhdxExtBassRange", NULL, &m, "a{sv}");

    ASSERT_GT(r, -1);

    r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min_double, s2, "d",
        &max_double);
    ASSERT_GT(r, -1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(0.0000, min_double);
    EXPECT_EQ(1.0000, max_double);

    r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSubTbhdxExtBass", NULL, "d", 1.0000);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
        VIRTUALX_SOUNDX_DBUS_IF_NAME, "AppSubTbhdxExtBass", NULL, &m, "d");
    ASSERT_GT(r, -1);
    double appsubtbhdxextbass;
    r = sd_bus_message_read(m, "d", &appsubtbhdxextbass);
    ASSERT_GT(r, -1);

    EXPECT_EQ(appsubtbhdxextbass, 1.0000);
    sd_bus_message_unref(m);
}

// virtualx Mcdynamics unit test
class VirtualxMCDynamicsTest : public ::testing::Test {
 public:
    sd_bus_message *m = NULL;
    sd_bus *bus = NULL;
    const char *read_msg;

 protected:
    virtual void SetUp() {
        int r = sd_bus_open_user(&bus);
        if (r < 0) {
            ADK_LOG_ERROR("Line %d VirtualxMCDynamicsTest::%s Failed", __LINE__,
                __func__);
            return;
        }
    }

    virtual void TearDown() { sd_bus_flush_close_unref(bus); }
};
TEST_F(VirtualxMCDynamicsTest, MCDynamics_PropertyEnabled) {
    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "Enabled", NULL, "b", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "Enabled", NULL, &m, "b");
        ASSERT_GT(r, -1);
        int enabled;
        r = sd_bus_message_read(m, "b", &enabled);
        EXPECT_GT(r, -1);

        EXPECT_EQ(enabled, 1);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlIoModeRange", NULL, &m, "a{sv}");

        ASSERT_GT(r, -1);

        char *s1, *s2;
        uint32_t min, max;
        r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min, s2, "u", &max);
        ASSERT_GT(r, -1);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        EXPECT_EQ(0, min);
        EXPECT_EQ(5, max);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlIoMode", NULL, "u", 5);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlIoMode", NULL, &m, "u");
        ASSERT_GT(r, -1);
        uint32_t mbhliomode;
        r = sd_bus_message_read(m, "u", &mbhliomode);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhliomode, 5);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlMVolEnable", NULL, "b", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlMVolEnable", NULL, &m, "b");
        ASSERT_GT(r, -1);
        int mbhlmvolenable;
        r = sd_bus_message_read(m, "b", &mbhlmvolenable);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhlmvolenable, 1);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "MbhlMVolStepRange", NULL, &m, "a{sv}");

        ASSERT_GT(r, -1);

        char *s1, *s2;
        uint32_t min, max;
        r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min, s2, "u", &max);
        ASSERT_GT(r, -1);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        EXPECT_EQ(0, min);
        EXPECT_EQ(100, max);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlMVol", NULL, "u", 100);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlMVol", NULL, &m, "u");
        ASSERT_GT(r, -1);
        uint32_t mbhlmvol;
        r = sd_bus_message_read(m, "u", &mbhlmvol);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhlmvol, 100);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlMVolMute", NULL, "b", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlMVolMute", NULL, &m, "b");
        ASSERT_GT(r, -1);
        int mbhlmvolmute;
        r = sd_bus_message_read(m, "b", &mbhlmvolmute);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhlmvolmute, 1);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlEnable", NULL, "b", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlEnable", NULL, &m, "b");
        ASSERT_GT(r, -1);
        int mbhlenable;
        r = sd_bus_message_read(m, "b", &mbhlenable);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhlenable, 1);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "MbhlOutputGainRange", NULL, &m, "a{sv}");

        ASSERT_GT(r, -1);

        char *s1, *s2;
        double min, max;
        r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min, s2, "d", &max);
        ASSERT_GT(r, -1);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        EXPECT_EQ(0.0000, min);
        EXPECT_EQ(1.0000, max);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlOutputGain", NULL, "d", 1.0000);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlOutputGain", NULL, &m, "d");
        ASSERT_GT(r, -1);
        double mbhloutputgain;
        r = sd_bus_message_read(m, "d", &mbhloutputgain);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhloutputgain, 1.0000);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "MbhlAntiClipRange", NULL, &m, "a{sv}");

        ASSERT_GT(r, -1);

        char *s1, *s2;
        double min, max;
        r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min, s2, "d", &max);
        ASSERT_GT(r, -1);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        EXPECT_EQ(0.0000, min);
        EXPECT_EQ(1.0000, max);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlAntiClip", NULL, "d", 1.0000);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlAntiClip", NULL, &m, "d");
        ASSERT_GT(r, -1);
        double mbhlanticlip;
        r = sd_bus_message_read(m, "d", &mbhlanticlip);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhlanticlip, 1.0000);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "MbhlCompAttacksRange", NULL, &m, "a{sv}");

        ASSERT_GT(r, -1);

        char *s1, *s2;
        uint32_t min, max;
        r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min, s2, "u", &max);
        ASSERT_GT(r, -1);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        EXPECT_EQ(0, min);
        EXPECT_EQ(100, max);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlCompAttacks", NULL, "u", 100);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlCompAttacks", NULL, &m, "u");
        ASSERT_GT(r, -1);
        uint32_t mbhlcompattacks;
        r = sd_bus_message_read(m, "u", &mbhlcompattacks);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhlcompattacks, 100);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "MbhlLowCompDecayRange", NULL, &m, "a{sv}");

        ASSERT_GT(r, -1);

        char *s1, *s2;
        uint32_t min, max;
        r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min, s2, "u", &max);
        ASSERT_GT(r, -1);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        EXPECT_EQ(100, min);
        EXPECT_EQ(2000, max);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlLowCompDecay", NULL, "u", 2000);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlLowCompDecay", NULL, &m, "u");
        ASSERT_GT(r, -1);
        uint32_t mbhllowcompdecay;
        r = sd_bus_message_read(m, "u", &mbhllowcompdecay);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhllowcompdecay, 2000);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "MbhlMidCompDecayRange", NULL, &m, "a{sv}");

        ASSERT_GT(r, -1);

        char *s1, *s2;
        uint32_t min, max;
        r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min, s2, "u", &max);
        ASSERT_GT(r, -1);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        EXPECT_EQ(100, min);
        EXPECT_EQ(2000, max);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlMidCompDecay", NULL, "u", 2000);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlMidCompDecay", NULL, &m, "u");
        ASSERT_GT(r, -1);
        uint32_t mbhlmidcompdecay;
        r = sd_bus_message_read(m, "u", &mbhlmidcompdecay);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhlmidcompdecay, 2000);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "MbhlHighCompDecayRange", NULL, &m, "a{sv}");

        ASSERT_GT(r, -1);

        char *s1, *s2;
        uint32_t min, max;
        r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min, s2, "u", &max);
        ASSERT_GT(r, -1);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        EXPECT_EQ(100, min);
        EXPECT_EQ(2000, max);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlHighCompDecay", NULL, "u", 2000);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlHighCompDecay", NULL, &m, "u");
        ASSERT_GT(r, -1);
        uint32_t mbhlhighcompdecay;
        r = sd_bus_message_read(m, "u", &mbhlhighcompdecay);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhlhighcompdecay, 2000);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "MbhlCompRatioRange", NULL, &m, "a{sv}");

        ASSERT_GT(r, -1);

        char *s1, *s2;
        double min, max;
        r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min, s2, "d", &max);
        ASSERT_GT(r, -1);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        EXPECT_EQ(1.0000, min);
        EXPECT_EQ(20.0000, max);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlCompRatio", NULL, "d", 20.0000);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlCompRatio", NULL, &m, "d");
        ASSERT_GT(r, -1);
        double mbhlcompratio;
        r = sd_bus_message_read(m, "d", &mbhlcompratio);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhlcompratio, 20.0000);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlModeRange", NULL, &m, "a{sv}");

        ASSERT_GT(r, -1);

        char *s1, *s2;
        uint32_t min, max;
        r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min, s2, "u", &max);
        ASSERT_GT(r, -1);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        EXPECT_EQ(0, min);
        EXPECT_EQ(3, max);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlMode", NULL, "u", 3);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlMode", NULL, &m, "u");
        ASSERT_GT(r, -1);
        uint32_t mbhlmode;
        r = sd_bus_message_read(m, "u", &mbhlmode);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhlmode, 3);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlBoostRange", NULL, &m, "a{sv}");

        ASSERT_GT(r, -1);

        char *s1, *s2;
        double min, max;
        r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min, s2, "d", &max);
        ASSERT_GT(r, -1);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        EXPECT_EQ(0.00025, min);
        EXPECT_EQ(4000.0000, max);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlBoost", NULL, "d", 4000.0000);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlBoost", NULL, &m, "d");
        ASSERT_GT(r, -1);
        double mbhlboost;
        r = sd_bus_message_read(m, "d", &mbhlboost);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhlboost, 4000.0000);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "MbhlLowCrossRange", NULL, &m, "a{sv}");

        ASSERT_GT(r, -1);

        char *s1, *s2;
        uint32_t min, max;
        r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min, s2, "u", &max);
        ASSERT_GT(r, -1);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        EXPECT_EQ(0, min);
        EXPECT_EQ(16, max);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlLowCross", NULL, "u", 16);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlLowCross", NULL, &m, "u");
        ASSERT_GT(r, -1);
        uint32_t mbhllowcross;
        r = sd_bus_message_read(m, "u", &mbhllowcross);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhllowcross, 16);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "MbhlMidCrossRange", NULL, &m, "a{sv}");

        ASSERT_GT(r, -1);

        char *s1, *s2;
        uint32_t min, max;
        r = sd_bus_message_read(m, "a{sv}", 2, s1, "u", &min, s2, "u", &max);
        ASSERT_GT(r, -1);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        EXPECT_EQ(0, min);
        EXPECT_EQ(9, max);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlMidCross", NULL, "u", 9);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlMidCross", NULL, &m, "u");
        ASSERT_GT(r, -1);
        uint32_t mbhlmidcross;
        r = sd_bus_message_read(m, "u", &mbhlmidcross);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhlmidcross, 9);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "MbhlLowCompThreshRange", NULL, &m, "a{sv}");

        ASSERT_GT(r, -1);

        char *s1, *s2;
        double min, max;
        r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min, s2, "d", &max);
        ASSERT_GT(r, -1);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        EXPECT_EQ(0.000065, min);
        EXPECT_EQ(1.0000, max);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "MbhlLowCompThresh", NULL, "d", 1.0000);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlLowCompThresh", NULL, &m, "d");
        ASSERT_GT(r, -1);
        double mbhllowcompthresh;
        r = sd_bus_message_read(m, "d", &mbhllowcompthresh);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhllowcompthresh, 1.0000);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "MbhlMidCompThreshRange", NULL, &m, "a{sv}");

        ASSERT_GT(r, -1);

        char *s1, *s2;
        double min, max;
        r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min, s2, "d", &max);
        ASSERT_GT(r, -1);
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        EXPECT_EQ(0.000065, min);
        EXPECT_EQ(1.0000, max);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "MbhlMidCompThresh", NULL, "d", 1.0000);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlMidCompThresh", NULL, &m, "d");
        ASSERT_GT(r, -1);
        double mbhlmidcompthresh;
        r = sd_bus_message_read(m, "d", &mbhlmidcompthresh);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhlmidcompthresh, 1.0000);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "MbhlHighCompThreshRange", NULL, &m, "a{sv}");

        ASSERT_GT(r, -1);

        char *s1, *s2;
        double min, max;
        r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min, s2, "d", &max);
        ASSERT_GT(r, -1);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        EXPECT_EQ(0.000065, min);
        EXPECT_EQ(1.0000, max);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "MbhlHighCompThresh", NULL, "d", 1.0000);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlHighCompThresh", NULL, &m, "d");
        ASSERT_GT(r, -1);
        double mbhlhighcompthresh;
        r = sd_bus_message_read(m, "d", &mbhlhighcompthresh);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhlhighcompthresh, 1.0000);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "MbhlCompMakeUpGainRange", NULL, &m, "a{sv}");

        ASSERT_GT(r, -1);

        char *s1, *s2;
        double min, max;
        r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min, s2, "d", &max);
        ASSERT_GT(r, -1);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        EXPECT_EQ(1.0000, min);
        EXPECT_EQ(8.0000, max);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "MbhlCompMakeUpGain", NULL, "d", 8.0000);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "MbhlCompMakeUpGain", NULL, &m, "d");
        ASSERT_GT(r, -1);
        double mbhlcompmakeupgain;
        r = sd_bus_message_read(m, "d", &mbhlcompmakeupgain);
        EXPECT_GT(r, -1);

        EXPECT_EQ(mbhlcompmakeupgain, 8.0000);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "SoundXAppFrtMcdynLowCrossRange",
            NULL, &m, "a{sv}");

        ASSERT_GT(r, -1);

        char *s1, *s2;
        double min, max;
        r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min, s2, "d", &max);
        ASSERT_GT(r, -1);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        EXPECT_EQ(40.0000, min);
        EXPECT_EQ(600.0000, max);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "SoundXAppFrtMcdynLowCross", NULL,
            "d", 600.0000);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "SoundXAppFrtMcdynLowCross", NULL, &m, "d");
        ASSERT_GT(r, -1);
        double soundxappfrtmcdynlowcross;
        r = sd_bus_message_read(m, "d", &soundxappfrtmcdynlowcross);
        EXPECT_GT(r, -1);

        EXPECT_EQ(soundxappfrtmcdynlowcross, 600.0000);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_get_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "SoundXAppFrtMcdynMidCrossRange",
            NULL, &m, "a{sv}");

        ASSERT_GT(r, -1);

        char *s1, *s2;
        double min, max;
        r = sd_bus_message_read(m, "a{sv}", 2, s1, "d", &min, s2, "d", &max);
        ASSERT_GT(r, -1);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        EXPECT_EQ(800.0000, min);
        EXPECT_EQ(10000.0000, max);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME, "SoundXAppFrtMcdynMidCross", NULL,
            "d", 10000.0000);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            VIRTUALX_MCDYNAMICS_DBUS_OBJ_PATH,
            VIRTUALX_MCDYNAMICS_DBUS_IF_NAME,
            "SoundXAppFrtMcdynMidCross", NULL, &m, "d");
        ASSERT_GT(r, -1);
        double soundxappfrtmcdynmidcross;
        r = sd_bus_message_read(m, "d", &soundxappfrtmcdynmidcross);
        EXPECT_GT(r, -1);

        EXPECT_EQ(soundxappfrtmcdynmidcross, 10000.0000);
        sd_bus_message_unref(m);
    }
}

}  // namespace audiomanager
}  // namespace adk