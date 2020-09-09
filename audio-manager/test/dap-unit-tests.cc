/*
 * Copyright (c) 2019-2020, The Linux Foundation. All rights reserved.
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

#include "adk/log.h"
#include "effect-controller-dap.h"
#include "effect-controller.h"
#include "gtest/gtest.h"

namespace adk {
namespace audiomanager {

class DapTest : public ::testing::Test {
 public:
    sd_bus_message *m = NULL;
    sd_bus *bus = NULL;
    const char *read_msg;

 protected:
    virtual void SetUp() {
        int r = sd_bus_open_user(&bus);
        if (r < 0) {
            ADK_LOG_ERROR("Line %d DapTest::%s Failed", __LINE__, __func__);
            return;
        }
    }
    virtual void TearDown() { sd_bus_flush_close_unref(bus); }
};

TEST_F(DapTest, Dap_Mode) {
    sd_bus_error error = SD_BUS_ERROR_NULL;

    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "ModeRange", &error, &m, "a{sv}");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    uint8_t min, max;
    char *str1, *str2;
    r = sd_bus_message_read(m, "a{sv}", 2, &str1, "y", &min, &str2, "y", &max);
    ASSERT_GT(r, -1);

    uint8_t mid = (min + max) / 2;
    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "Mode", &error, "y", mid);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "Mode", &error, &m, "y");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    uint8_t mode;
    r = sd_bus_message_read(m, "y", &mode);
    ASSERT_GT(r, -1);

    ASSERT_EQ(mid, mode);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_SpeakerPresenceMask) {
    sd_bus_error error = SD_BUS_ERROR_NULL;

    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "SpeakerPresenceMaskRange", &error, &m, "a{sv}");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    uint64_t min, max;
    char *str1, *str2;
    r = sd_bus_message_read(m, "a{sv}", 2, &str1, "t", &min, &str2, "t", &max);
    ASSERT_GT(r, -1);

    uint64_t mid = (min + max) / 2;
    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "SpeakerPresenceMask", &error, "t", mid);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "SpeakerPresenceMask", &error, &m, "t");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    uint64_t speakerpresencemask;
    r = sd_bus_message_read(m, "t", &speakerpresencemask);
    ASSERT_GT(r, -1);

    ASSERT_EQ(mid, speakerpresencemask);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_VirtualizationMode) {
    sd_bus_error error = SD_BUS_ERROR_NULL;

    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "VirtualizationModeRange", &error, &m, "a{sv}");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    uint8_t min, max;
    char *str1, *str2;
    r = sd_bus_message_read(m, "a{sv}", 2, &str1, "y", &min, &str2, "y", &max);
    ASSERT_GT(r, -1);

    uint8_t mid = (min + max) / 2;
    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "VirtualizationMode", &error, "y", mid);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "VirtualizationMode", &error, &m, "y");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    uint8_t virtualizationmode;
    r = sd_bus_message_read(m, "y", &virtualizationmode);
    ASSERT_GT(r, -1);

    ASSERT_EQ(mid, virtualizationmode);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_FrontSpeakerAngle) {
    sd_bus_error error = SD_BUS_ERROR_NULL;

    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "FrontSpeakerAngleRange", &error, &m, "a{sv}");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    uint8_t min, max;
    char *str1, *str2;
    r = sd_bus_message_read(m, "a{sv}", 2, &str1, "y", &min, &str2, "y", &max);
    ASSERT_GT(r, -1);

    uint8_t mid = (min + max) / 2;
    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "FrontSpeakerAngle", &error, "y", mid);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "FrontSpeakerAngle", &error, &m, "y");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    uint8_t frontspeakerangle;
    r = sd_bus_message_read(m, "y", &frontspeakerangle);
    ASSERT_GT(r, -1);

    ASSERT_EQ(mid, frontspeakerangle);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_SurroundSpeakerAngle) {
    sd_bus_error error = SD_BUS_ERROR_NULL;

    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "SurroundSpeakerAngleRange", &error, &m, "a{sv}");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    uint8_t min, max;
    char *str1, *str2;
    r = sd_bus_message_read(m, "a{sv}", 2, &str1, "y", &min, &str2, "y", &max);
    ASSERT_GT(r, -1);

    uint8_t mid = (min + max) / 2;
    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "SurroundSpeakerAngle", &error, "y", mid);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "SurroundSpeakerAngle", &error, &m, "y");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    uint8_t surroundspeakerangle;
    r = sd_bus_message_read(m, "y", &surroundspeakerangle);
    ASSERT_GT(r, -1);

    ASSERT_EQ(mid, surroundspeakerangle);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_RearSurroundSpeaker) {
    sd_bus_error error = SD_BUS_ERROR_NULL;

    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "RearSurroundSpeakerRange", &error, &m, "a{sv}");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    uint8_t min, max;
    char *str1, *str2;
    r = sd_bus_message_read(m, "a{sv}", 2, &str1, "y", &min, &str2, "y", &max);
    ASSERT_GT(r, -1);

    uint8_t mid = (min + max) / 2;
    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "RearSurroundSpeaker", &error, "y", mid);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "RearSurroundSpeaker", &error, &m, "y");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    uint8_t rearsurroundspeaker;
    r = sd_bus_message_read(m, "y", &rearsurroundspeaker);
    ASSERT_GT(r, -1);

    ASSERT_EQ(mid, rearsurroundspeaker);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_HeightSpeakerAngle) {
    sd_bus_error error = SD_BUS_ERROR_NULL;

    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "HeightSpeakerAngleRange", &error, &m, "a{sv}");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    uint8_t min, max;
    char *str1, *str2;
    r = sd_bus_message_read(m, "a{sv}", 2, &str1, "y", &min, &str2, "y", &max);
    ASSERT_GT(r, -1);

    uint8_t mid = (min + max) / 2;
    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "HeightSpeakerAngle", &error, "y", mid);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "HeightSpeakerAngle", &error, &m, "y");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    uint8_t heightspeakerangle;
    r = sd_bus_message_read(m, "y", &heightspeakerangle);
    ASSERT_GT(r, -1);

    ASSERT_EQ(mid, heightspeakerangle);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_RearHeightSpeakerAngle) {
    sd_bus_error error = SD_BUS_ERROR_NULL;

    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "RearHeightSpeakerAngleRange", &error, &m, "a{sv}");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    uint8_t min, max;
    char *str1, *str2;
    r = sd_bus_message_read(m, "a{sv}", 2, &str1, "y", &min, &str2, "y", &max);
    ASSERT_GT(r, -1);

    uint8_t mid = (min + max) / 2;
    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "RearHeightSpeakerAngle", &error, "y", mid);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "RearHeightSpeakerAngle", &error, &m, "y");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    uint8_t rearheightspeakerangle;
    r = sd_bus_message_read(m, "y", &rearheightspeakerangle);
    ASSERT_GT(r, -1);

    ASSERT_EQ(mid, rearheightspeakerangle);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_HeightFilterEn) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int enable = 1;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "HeightFilterEn", &error, "b", enable);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "HeightFilterEn", &error, &m, "b");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int heightfilteren;
    r = sd_bus_message_read(m, "b", &heightfilteren);
    ASSERT_GT(r, -1);

    ASSERT_EQ(enable, heightfilteren);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_VlampEn) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int enable = 1;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "VlampEn", &error, "b", enable);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "VlampEn", &error, &m, "b");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int vlampen;
    r = sd_bus_message_read(m, "b", &vlampen);
    ASSERT_GT(r, -1);

    ASSERT_EQ(enable, vlampen);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_UpmixEnable) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int enable = 1;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "UpmixEnable", &error, "b", enable);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "UpmixEnable", &error, &m, "b");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int upmixenable;
    r = sd_bus_message_read(m, "b", &upmixenable);
    ASSERT_GT(r, -1);

    ASSERT_EQ(enable, upmixenable);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_Vmcal) {
    sd_bus_error error = SD_BUS_ERROR_NULL;

    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "VmcalRange", &error, &m, "a{sv}");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    double min, max;
    char *str1, *str2;
    r = sd_bus_message_read(m, "a{sv}", 2, &str1, "d", &min, &str2, "d", &max);
    ASSERT_GT(r, -1);

    double mid = (min + max) / 2;
    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "Vmcal", &error, "d", mid);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "Vmcal", &error, &m, "d");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    double vmcal;
    r = sd_bus_message_read(m, "d", &vmcal);
    ASSERT_GT(r, -1);

    ASSERT_EQ(mid, vmcal);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_IntelligentEqEnable) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int enable = 1;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "IntelligentEqEnable", &error, "b", enable);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "IntelligentEqEnable", &error, &m, "b");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int intelligenteqenable;
    r = sd_bus_message_read(m, "b", &intelligenteqenable);
    ASSERT_GT(r, -1);

    ASSERT_EQ(enable, intelligenteqenable);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_IntelligentEqNumber) {
    sd_bus_error error = SD_BUS_ERROR_NULL;

    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "IntelligentEqNumberRange", &error, &m, "a{sv}");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    uint8_t min, max;
    char *str1, *str2;
    r = sd_bus_message_read(m, "a{sv}", 2, &str1, "y", &min, &str2, "y", &max);
    ASSERT_GT(r, -1);

    uint8_t mid = (min + max) / 2;
    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "IntelligentEqNumber", &error, "y", mid);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "IntelligentEqNumber", &error, &m, "y");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    uint8_t intelligenteqnumber;
    r = sd_bus_message_read(m, "y", &intelligenteqnumber);
    ASSERT_GT(r, -1);

    ASSERT_EQ(mid, intelligenteqnumber);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_IntelligentEqAmount) {
    sd_bus_error error = SD_BUS_ERROR_NULL;

    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "IntelligentEqAmountRange", &error, &m, "a{sv}");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    uint8_t min, max;
    char *str1, *str2;
    r = sd_bus_message_read(m, "a{sv}", 2, &str1, "y", &min, &str2, "y", &max);
    ASSERT_GT(r, -1);

    uint8_t mid = (min + max) / 2;
    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "IntelligentEqAmount", &error, "y", mid);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "IntelligentEqAmount", &error, &m, "y");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    uint8_t intelligenteqamount;
    r = sd_bus_message_read(m, "y", &intelligenteqamount);
    ASSERT_GT(r, -1);

    ASSERT_EQ(mid, intelligenteqamount);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_VolLevelerAmount) {
    sd_bus_error error = SD_BUS_ERROR_NULL;

    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "VolLevelerAmountRange", &error, &m, "a{sv}");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    uint8_t min, max;
    char *str1, *str2;
    r = sd_bus_message_read(m, "a{sv}", 2, &str1, "y", &min, &str2, "y", &max);
    ASSERT_GT(r, -1);

    uint8_t mid = (min + max) / 2;
    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "VolLevelerAmount", &error, "y", mid);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "VolLevelerAmount", &error, &m, "y");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    uint8_t volleveleramount;
    r = sd_bus_message_read(m, "y", &volleveleramount);
    ASSERT_GT(r, -1);

    ASSERT_EQ(mid, volleveleramount);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_GraphicEqEnable) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int enable = 1;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "GraphicEqEnable", &error, "b", enable);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "GraphicEqEnable", &error, &m, "b");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int graphiceqenable;
    r = sd_bus_message_read(m, "b", &graphiceqenable);
    ASSERT_GT(r, -1);

    ASSERT_EQ(enable, graphiceqenable);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_DialogueEnhancerEnable) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int enable = 1;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "DialogueEnhancerEnable", &error, "b", enable);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "DialogueEnhancerEnable", &error, &m, "b");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int dialogueenhancerenable;
    r = sd_bus_message_read(m, "b", &dialogueenhancerenable);
    ASSERT_GT(r, -1);

    ASSERT_EQ(enable, dialogueenhancerenable);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_DialogueEnhancerAmount) {
    sd_bus_error error = SD_BUS_ERROR_NULL;

    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "DialogueEnhancerAmountRange", &error, &m, "a{sv}");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    uint8_t min, max;
    char *str1, *str2;
    r = sd_bus_message_read(m, "a{sv}", 2, &str1, "y", &min, &str2, "y", &max);
    ASSERT_GT(r, -1);

    uint8_t mid = (min + max) / 2;
    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "DialogueEnhancerAmount", &error, "y", mid);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "DialogueEnhancerAmount", &error, &m, "y");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    uint8_t dialogueenhanceramount;
    r = sd_bus_message_read(m, "y", &dialogueenhanceramount);
    ASSERT_GT(r, -1);

    ASSERT_EQ(mid, dialogueenhanceramount);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_DialogueEnhancerDucking) {
    sd_bus_error error = SD_BUS_ERROR_NULL;

    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "DialogueEnhancerDuckingRange", &error, &m, "a{sv}");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    uint8_t min, max;
    char *str1, *str2;
    r = sd_bus_message_read(m, "a{sv}", 2, &str1, "y", &min, &str2, "y", &max);
    ASSERT_GT(r, -1);

    uint8_t mid = (min + max) / 2;
    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "DialogueEnhancerDucking", &error, "y", mid);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "DialogueEnhancerDucking", &error, &m, "y");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    uint8_t dialogueenhancerducking;
    r = sd_bus_message_read(m, "y", &dialogueenhancerducking);
    ASSERT_GT(r, -1);

    ASSERT_EQ(mid, dialogueenhancerducking);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_SurroundBoost) {
    sd_bus_error error = SD_BUS_ERROR_NULL;

    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "SurroundBoostRange", &error, &m, "a{sv}");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    uint8_t min, max;
    char *str1, *str2;
    r = sd_bus_message_read(m, "a{sv}", 2, &str1, "y", &min, &str2, "y", &max);
    ASSERT_GT(r, -1);

    uint8_t mid = (min + max) / 2;
    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "SurroundBoost", &error, "y", mid);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "SurroundBoost", &error, &m, "y");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    uint8_t surroundboost;
    r = sd_bus_message_read(m, "y", &surroundboost);
    ASSERT_GT(r, -1);

    ASSERT_EQ(mid, surroundboost);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_CenterSpread) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int enable = 1;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "CenterSpread", &error, "b", enable);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "CenterSpread", &error, &m, "b");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int centerspread;
    r = sd_bus_message_read(m, "b", &centerspread);
    ASSERT_GT(r, -1);

    ASSERT_EQ(enable, centerspread);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_DialogEnhancerEnable) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int enable = 1;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "DialogEnhancerEnable", &error, "b", enable);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "DialogEnhancerEnable", &error, &m, "b");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int dialogenhancerenable;
    r = sd_bus_message_read(m, "b", &dialogenhancerenable);
    ASSERT_GT(r, -1);

    ASSERT_EQ(enable, dialogenhancerenable);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_VolLevelerEnable) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int enable = 1;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "VolLevelerEnable", &error, "b", enable);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "VolLevelerEnable", &error, &m, "b");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int vollevelerenable;
    r = sd_bus_message_read(m, "b", &vollevelerenable);
    ASSERT_GT(r, -1);

    ASSERT_EQ(enable, vollevelerenable);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_IntEqEnable) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int enable = 1;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "IntEqEnable", &error, "b", enable);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "IntEqEnable", &error, &m, "b");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int inteqenable;
    r = sd_bus_message_read(m, "b", &inteqenable);
    ASSERT_GT(r, -1);

    ASSERT_EQ(enable, inteqenable);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_SurroundCompressorEnable) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int enable = 1;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "SurroundCompressorEnable", &error, "b", enable);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "SurroundCompressorEnable", &error, &m, "b");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int surroundcompressorenable;
    r = sd_bus_message_read(m, "b", &surroundcompressorenable);
    ASSERT_GT(r, -1);

    ASSERT_EQ(enable, surroundcompressorenable);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_VolumeModelerEnable) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int enable = 1;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "VolumeModelerEnable", &error, "b", enable);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "VolumeModelerEnable", &error, &m, "b");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int volumemodelerenable;
    r = sd_bus_message_read(m, "b", &volumemodelerenable);
    ASSERT_GT(r, -1);

    ASSERT_EQ(enable, volumemodelerenable);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_BassExtractionEnable) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int enable = 1;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "BassExtractionEnable", &error, "b", enable);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "BassExtractionEnable", &error, &m, "b");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int bassextractionenable;
    r = sd_bus_message_read(m, "b", &bassextractionenable);
    ASSERT_GT(r, -1);

    ASSERT_EQ(enable, bassextractionenable);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_BassEnhancementEnable) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int enable = 1;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "BassEnhancementEnable", &error, "b", enable);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "BassEnhancementEnable", &error, &m, "b");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int bassenhancementenable;
    r = sd_bus_message_read(m, "b", &bassenhancementenable);
    ASSERT_GT(r, -1);

    ASSERT_EQ(enable, bassenhancementenable);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_CalibrationBoost) {
    sd_bus_error error = SD_BUS_ERROR_NULL;

    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "CalibrationBoostRange", &error, &m, "a{sv}");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    uint8_t min, max;
    char *str1, *str2;
    r = sd_bus_message_read(m, "a{sv}", 2, &str1, "y", &min, &str2, "y", &max);
    ASSERT_GT(r, -1);

    uint8_t mid = (min + max) / 2;
    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "CalibrationBoost", &error, "y", mid);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "CalibrationBoost", &error, &m, "y");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    uint8_t calibrationboost;
    r = sd_bus_message_read(m, "y", &calibrationboost);
    ASSERT_GT(r, -1);

    ASSERT_EQ(mid, calibrationboost);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_AudioRegulatorEnable) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int enable = 1;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "AudioRegulatorEnable", &error, "b", enable);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "AudioRegulatorEnable", &error, &m, "b");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int audioregulatorenable;
    r = sd_bus_message_read(m, "b", &audioregulatorenable);
    ASSERT_GT(r, -1);

    ASSERT_EQ(enable, audioregulatorenable);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_RegulatorSpeakerDistortionEnable) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int enable = 1;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "RegulatorSpeakerDistortionEnable", &error, "b", enable);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "RegulatorSpeakerDistortionEnable", &error, &m, "b");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int regulatorspeakerdistortionenable;
    r = sd_bus_message_read(m, "b", &regulatorspeakerdistortionenable);
    ASSERT_GT(r, -1);

    ASSERT_EQ(enable, regulatorspeakerdistortionenable);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_RegulatorRelaxationAmount) {
    sd_bus_error error = SD_BUS_ERROR_NULL;

    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "RegulatorRelaxationAmountRange", &error, &m, "a{sv}");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    uint8_t min, max;
    char *str1, *str2;
    r = sd_bus_message_read(m, "a{sv}", 2, &str1, "y", &min, &str2, "y", &max);
    ASSERT_GT(r, -1);

    uint8_t mid = (min + max) / 2;
    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "RegulatorRelaxationAmount", &error, "y", mid);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "RegulatorRelaxationAmount", &error, &m, "y");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    uint8_t regulatorrelaxationamount;
    r = sd_bus_message_read(m, "y", &regulatorrelaxationamount);
    ASSERT_GT(r, -1);

    ASSERT_EQ(mid, regulatorrelaxationamount);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DapTest, Dap_RegulatorTimbrePreservation) {
    sd_bus_error error = SD_BUS_ERROR_NULL;

    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "RegulatorTimbrePreservationRange", &error, &m, "a{sv}");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    uint8_t min, max;
    char *str1, *str2;
    r = sd_bus_message_read(m, "a{sv}", 2, &str1, "y", &min, &str2, "y", &max);
    ASSERT_GT(r, -1);

    uint8_t mid = (min + max) / 2;
    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "RegulatorTimbrePreservation", &error, "y", mid);
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
        DAP_DBUS_IF_NAME, "RegulatorTimbrePreservation", &error, &m, "y");
    if (!error.message)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    uint8_t regulatortimbrepreservation;
    r = sd_bus_message_read(m, "y", &regulatortimbrepreservation);
    ASSERT_GT(r, -1);

    ASSERT_EQ(mid, regulatortimbrepreservation);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

}  // namespace audiomanager
}  // namespace adk
