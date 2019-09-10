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
#include "effect-controller.h"
#include "gtest/gtest.h"

class EffectControllerTest : public ::testing::Test {
 public:
    sd_bus_message *m = NULL;
    sd_bus *bus = NULL;
    const char *read_msg;

 protected:
    virtual void SetUp() {
        int r = sd_bus_open_user(&bus);
        if (r < 0) {
            ADK_LOG_ERROR("Line %d EffectControllerTest::%s Failed", __LINE__,
                __func__);
            return;
        }
    }

    virtual void TearDown() { sd_bus_flush_close_unref(bus); }
};

// Bassboost Tests
TEST_F(EffectControllerTest, Bassboost_Introspect) {
    int r = sd_bus_call_method(
        bus, AUDIOMANAGER_DBUS_IF_NAME, BASSBOOST_DBUS_OBJ_PATH,
        "org.freedesktop.DBus.Introspectable", "Introspect", NULL, &m, NULL);
    EXPECT_GT(r, 0);
    sd_bus_message_unref(m);
}
TEST_F(EffectControllerTest, Bassboost_PropertyGetRange) {
    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        BASSBOOST_DBUS_OBJ_PATH, BASSBOOST_DBUS_IF_NAME,
        "Range", NULL, &m, "aq");

    EXPECT_GT(r, -1);
    char *Min, *Max;
    uint16_t min, max;
    r = sd_bus_message_read(m, "a{sv}", 2, &Min, &min, &Max, &max);
    EXPECT_GT(r, -1);

    std::unique_ptr<adk::config::Config> config_ =
        adk::config::Config::Create(CONFIG_FILENAME);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(1, min);
    ASSERT_EQ(999, max);
    sd_bus_message_unref(m);
}
TEST_F(EffectControllerTest, Bassboost_PropertyStrength) {
    int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        BASSBOOST_DBUS_OBJ_PATH, BASSBOOST_DBUS_IF_NAME,
        "Strength", NULL, "q", 137);

    EXPECT_GT(r, 0);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        BASSBOOST_DBUS_OBJ_PATH, BASSBOOST_DBUS_IF_NAME,
        "Strength", NULL, &m, "q");
    EXPECT_GT(r, -1);
    int strength;
    r = sd_bus_message_read(m, "q", &strength);
    EXPECT_GT(r, -1);

    ASSERT_EQ(strength, 137);
    sd_bus_message_unref(m);
}
TEST_F(EffectControllerTest, Bassboost_PropertyEnabled) {
    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        BASSBOOST_DBUS_OBJ_PATH, BASSBOOST_DBUS_IF_NAME,
        "Enabled", NULL, &m, "b");
    EXPECT_GT(r, -1);
    int get_enable;
    r = sd_bus_message_read(m, "b", &get_enable);
    EXPECT_GT(r, -1);

    int set_enabled = get_enable ? 0 : 1;

    ADK_LOG_DEBUG("Line %d Bassboost_PropertySetEnabled::%s %s", __LINE__,
        __func__, set_enabled ? "True" : "False");

    // set enabled true
    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        BASSBOOST_DBUS_OBJ_PATH, BASSBOOST_DBUS_IF_NAME,
        "Enabled", NULL, "b", set_enabled);

    EXPECT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        BASSBOOST_DBUS_OBJ_PATH, BASSBOOST_DBUS_IF_NAME,
        "Enabled", NULL, &m, "b");
    EXPECT_GT(r, -1);

    r = sd_bus_message_read(m, "b", &get_enable);
    EXPECT_GT(r, -1);

    ASSERT_EQ(set_enabled, get_enable);

    sd_bus_message_unref(m);
}
TEST_F(EffectControllerTest, Bassboost_MethodEnable) {
    int r = sd_bus_call_method(bus, AUDIOMANAGER_DBUS_IF_NAME,
        BASSBOOST_DBUS_OBJ_PATH, BASSBOOST_DBUS_IF_NAME,
        "Enable", NULL, &m, "b", 123);
    EXPECT_GT(r, -1);
    ADK_LOG_DEBUG("Line %d  ", __LINE__);
    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        BASSBOOST_DBUS_OBJ_PATH, BASSBOOST_DBUS_IF_NAME,
        "Enabled", NULL, &m, "b");
    EXPECT_GT(r, -1);
    int enable;
    r = sd_bus_message_read(m, "b", &enable);
    EXPECT_GT(r, -1);
    ASSERT_EQ(1, enable);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        BASSBOOST_DBUS_OBJ_PATH, BASSBOOST_DBUS_IF_NAME,
        "Strength", NULL, &m, "b");
    EXPECT_GT(r, -1);
    int strength;
    r = sd_bus_message_read(m, "s", &strength);
    EXPECT_GT(r, -1);
    ASSERT_EQ(strength, 123);
    sd_bus_message_unref(m);
}

// Equalizer Tests
TEST_F(EffectControllerTest, Equalizer_Introspect) {
    /* Issue the method call and store the respons message in m */
    int r = sd_bus_call_method(
        bus, AUDIOMANAGER_DBUS_IF_NAME, EQUALIZER_DBUS_OBJ_PATH,
        "org.freedesktop.DBus.Introspectable", "Introspect", NULL, &m, NULL);
    EXPECT_GT(r, 0);
    sd_bus_message_unref(m);
}
TEST_F(EffectControllerTest, Equalizer_PropertyGetPresets) {
    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        EQUALIZER_DBUS_OBJ_PATH, EQUALIZER_DBUS_IF_NAME,
        "Presets", NULL, &m, "as");

    EXPECT_GT(r, -1);
    r = sd_bus_message_enter_container(m, 'a', "s");
    EXPECT_GT(r, -1);
    std::vector<std::string> presets = {
        "Normal", "Classical", "Dance", "Flat", "Folk", "HeavyMetal",
        "Fx-Booster", "HipHop", "Jazz", "Pop", "Rock", "Last"};
    char *preset;
    int i = 11;
    while (r > 0) {
        r = sd_bus_message_read_basic(m, 's', &preset);
        EXPECT_GT(r, -1);
        if (i > -1)
            ASSERT_EQ(preset, presets[i--]);
        // preset = "";
    }

    sd_bus_message_unref(m);
}
TEST_F(EffectControllerTest, Equalizer_PropertyCurrPreset) {
    int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        EQUALIZER_DBUS_OBJ_PATH, EQUALIZER_DBUS_IF_NAME,
        "CurrentPreset", NULL, "s", "HipHop");
    EXPECT_GT(r, 0);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        EQUALIZER_DBUS_OBJ_PATH, EQUALIZER_DBUS_IF_NAME,
        "CurrentPreset", NULL, &m, "s");
    EXPECT_GT(r, -1);
    char *preset;
    r = sd_bus_message_read(m, "s", &preset);
    EXPECT_GT(r, -1);
    ASSERT_EQ(strcmp(preset, "HipHop"), 0);
    sd_bus_message_unref(m);
}
TEST_F(EffectControllerTest, Equalizer_PropertyEnabled) {
    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        EQUALIZER_DBUS_OBJ_PATH, EQUALIZER_DBUS_IF_NAME,
        "Enabled", NULL, &m, "b");
    EXPECT_GT(r, -1);
    int get_enable;
    r = sd_bus_message_read(m, "b", &get_enable);
    EXPECT_GT(r, -1);

    int set_enabled = get_enable ? 0 : 1;

    ADK_LOG_DEBUG("Line %d Equalizer_PropertySetEnabled::%s %s", __LINE__,
        __func__, set_enabled ? "True" : "False");

    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        EQUALIZER_DBUS_OBJ_PATH, EQUALIZER_DBUS_IF_NAME,
        "Enabled", NULL, "b", set_enabled);

    EXPECT_GT(r, -1);
    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        EQUALIZER_DBUS_OBJ_PATH, EQUALIZER_DBUS_IF_NAME,
        "Enabled", NULL, &m, "b");
    EXPECT_GT(r, -1);

    r = sd_bus_message_read(m, "b", &get_enable);
    EXPECT_GT(r, -1);

    ASSERT_EQ(set_enabled, get_enable);

    sd_bus_message_unref(m);
}
TEST_F(EffectControllerTest, Equalizer_MethodEnable) {
    int r = sd_bus_call_method(bus, AUDIOMANAGER_DBUS_IF_NAME,
        EQUALIZER_DBUS_OBJ_PATH, EQUALIZER_DBUS_IF_NAME,
        "Enable", NULL, &m, "s", "Normal");
    EXPECT_GT(r, -1);
    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        EQUALIZER_DBUS_OBJ_PATH, EQUALIZER_DBUS_IF_NAME,
        "Enabled", NULL, &m, "b");
    EXPECT_GT(r, -1);
    int enable;
    r = sd_bus_message_read(m, "b", &enable);
    EXPECT_GT(r, -1);
    ASSERT_EQ(1, enable);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        EQUALIZER_DBUS_OBJ_PATH, EQUALIZER_DBUS_IF_NAME,
        "CurrentPreset", NULL, &m, "s");
    char *preset;
    r = sd_bus_message_read(m, "s", &preset);
    EXPECT_GT(r, -1);
    ASSERT_EQ(strcmp("Normal", preset), 0);
    sd_bus_message_unref(m);
}
TEST_F(EffectControllerTest, Equalizer_MethodSetCustomProperty) {
    int r = sd_bus_call_method(bus, AUDIOMANAGER_DBUS_IF_NAME,
        EQUALIZER_DBUS_OBJ_PATH, EQUALIZER_DBUS_IF_NAME,
        "SetCustomProperty", NULL, &m, "an", 5, 1000, 1000,
        -1000, 1500, -1500);
    EXPECT_GT(r, -1);
    std::string bands = "";
    std::unique_ptr<adk::config::Config> config_ =
        adk::config::Config::Create(CONFIG_FILENAME);
    config_->Read(&bands, keq_bands);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(bands, ",1000,1000,-1000,1500,-1500");
    sd_bus_message_unref(m);
}

// PresetReverb

TEST_F(EffectControllerTest, PresetReverb_PropertyGetPresets) {
    int r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, PRESETREVERB_DBUS_OBJ_PATH,
        PRESETREVERB_DBUS_IF_NAME, "Presets", NULL, &m, "as");

    EXPECT_GT(r, -1);
    r = sd_bus_message_enter_container(m, 'a', "s");
    EXPECT_GT(r, -1);
    std::vector<std::string> presets = {"None", "SmallRoom", "MediumRoom",
        "LargeRoom", "MediumHall", "LargeHall",
        "Plate", "Last"};
    char *preset;
    int i = 7;
    while (r > 0) {
        r = sd_bus_message_read_basic(m, 's', &preset);
        EXPECT_GT(r, -1);
        if (i > -1)
            ASSERT_EQ(preset, presets[i--]);
        preset = "";
    }

    sd_bus_message_unref(m);
}
TEST_F(EffectControllerTest, PresetReverb_PropertyCurrPreset) {
    int r = sd_bus_set_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, PRESETREVERB_DBUS_OBJ_PATH,
        PRESETREVERB_DBUS_IF_NAME, "CurrentPreset", NULL, "s", "LargeRoom");
    EXPECT_GT(r, 0);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        PRESETREVERB_DBUS_OBJ_PATH, PRESETREVERB_DBUS_IF_NAME,
        "CurrentPreset", NULL, &m, "s");
    EXPECT_GT(r, -1);
    char *preset;
    r = sd_bus_message_read(m, "s", &preset);
    EXPECT_GT(r, -1);
    ASSERT_EQ(strcmp(preset, "LargeRoom"), 0);
    sd_bus_message_unref(m);
}
TEST_F(EffectControllerTest, PresetReverb_PropertyEnabled) {
    int r = sd_bus_get_property(
        bus, AUDIOMANAGER_DBUS_IF_NAME, PRESETREVERB_DBUS_OBJ_PATH,
        PRESETREVERB_DBUS_IF_NAME, "Enabled", NULL, &m, "b");
    EXPECT_GT(r, -1);
    int get_enable;
    r = sd_bus_message_read(m, "b", &get_enable);
    EXPECT_GT(r, -1);

    int set_enabled = get_enable ? 0 : 1;

    ADK_LOG_DEBUG("Line %d Equalizer_PropertySetEnabled::%s %s", __LINE__,
        __func__, set_enabled ? "True" : "False");

    r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        PRESETREVERB_DBUS_OBJ_PATH, PRESETREVERB_DBUS_IF_NAME,
        "Enabled", NULL, "b", set_enabled);

    EXPECT_GT(r, -1);
    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        PRESETREVERB_DBUS_OBJ_PATH, PRESETREVERB_DBUS_IF_NAME,
        "Enabled", NULL, &m, "b");
    EXPECT_GT(r, -1);

    r = sd_bus_message_read(m, "b", &get_enable);
    EXPECT_GT(r, -1);

    ASSERT_EQ(set_enabled, get_enable);

    sd_bus_message_unref(m);
}
TEST_F(EffectControllerTest, PresetReverb_MethodEnable) {
    int r = sd_bus_call_method(
        bus, AUDIOMANAGER_DBUS_IF_NAME, PRESETREVERB_DBUS_OBJ_PATH,
        PRESETREVERB_DBUS_IF_NAME, "Enable", NULL, &m, "s", "None");
    EXPECT_GT(r, -1);
    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        PRESETREVERB_DBUS_OBJ_PATH, PRESETREVERB_DBUS_IF_NAME,
        "Enabled", NULL, &m, "b");
    EXPECT_GT(r, -1);
    int enable;
    r = sd_bus_message_read(m, "b", &enable);
    EXPECT_GT(r, -1);
    ASSERT_EQ(1, enable);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
        PRESETREVERB_DBUS_OBJ_PATH, PRESETREVERB_DBUS_IF_NAME,
        "CurrentPreset", NULL, &m, "s");
    EXPECT_GT(r, -1);
    char *preset;
    r = sd_bus_message_read(m, "s", &preset);
    EXPECT_GT(r, -1);
    ASSERT_EQ(strcmp("None", preset), 0);
    sd_bus_message_unref(m);
}
