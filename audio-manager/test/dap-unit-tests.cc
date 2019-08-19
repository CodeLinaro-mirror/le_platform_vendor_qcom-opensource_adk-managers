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

TEST_F(DapTest, RunDapTest) {
    {
        int r =
            sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
                DAP_DBUS_IF_NAME, "UpmixEnable", NULL, "b", false);

        EXPECT_GT(r, 0);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "UpmixEnable", NULL, &m, "b");
        ASSERT_GT(r, -1);
        bool upmixenable;
        r = sd_bus_message_read(m, "b", &upmixenable);
        ASSERT_GT(r, -1);

        EXPECT_EQ(upmixenable, false);
        sd_bus_message_unref(m);
    }
    {
        int r =
            sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
                DAP_DBUS_IF_NAME, "VlampEn", NULL, "b", true);

        EXPECT_GT(r, 0);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "VlampEn", NULL, &m, "b");
        ASSERT_GT(r, -1);
        bool vlampen;
        r = sd_bus_message_read(m, "b", &vlampen);
        ASSERT_GT(r, -1);

        EXPECT_EQ(vlampen, true);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            DAP_DBUS_OBJ_PATH, DAP_DBUS_IF_NAME,
            "VirtualizationEnable", NULL, "b", true);

        EXPECT_GT(r, 0);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "VirtualizationEnable", NULL, &m,
            "b");
        ASSERT_GT(r, -1);
        bool virtualizationenable;
        r = sd_bus_message_read(m, "b", &virtualizationenable);
        ASSERT_GT(r, -1);

        EXPECT_EQ(virtualizationenable, true);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            DAP_DBUS_OBJ_PATH, DAP_DBUS_IF_NAME,
            "VirtualizerFrontSpeakerAngle", NULL, "y", 30);

        EXPECT_GT(r, 0);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "VirtualizerFrontSpeakerAngle",
            NULL, &m, "y");
        ASSERT_GT(r, -1);
        uint8_t virtualizerfrontspeakerangle;
        r = sd_bus_message_read(m, "y", &virtualizerfrontspeakerangle);
        ASSERT_GT(r, -1);

        EXPECT_EQ(virtualizerfrontspeakerangle, 30);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH, DAP_DBUS_IF_NAME,
            "VirtualizerSurroundSpeakerAngle", NULL, "y", 30);

        EXPECT_GT(r, 0);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "VirtualizerSurroundSpeakerAngle",
            NULL, &m, "y");
        ASSERT_GT(r, -1);
        uint8_t virtualizersurroundspeakerangle;
        r = sd_bus_message_read(m, "y", &virtualizersurroundspeakerangle);
        ASSERT_GT(r, -1);

        EXPECT_EQ(virtualizersurroundspeakerangle, 30);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            DAP_DBUS_OBJ_PATH, DAP_DBUS_IF_NAME,
            "VirtualizerHeightSpeakerAngle", NULL, "y", 30);

        EXPECT_GT(r, 0);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "VirtualizerHeightSpeakerAngle",
            NULL, &m, "y");
        ASSERT_GT(r, -1);
        uint8_t virtualizerheightspeakerangle;
        r = sd_bus_message_read(m, "y", &virtualizerheightspeakerangle);
        ASSERT_GT(r, -1);

        EXPECT_EQ(virtualizerheightspeakerangle, 30);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(
            bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH, DAP_DBUS_IF_NAME,
            "VirtualizerRearSurroundSpeaker", NULL, "y", 30);

        EXPECT_GT(r, 0);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "VirtualizerRearSurroundSpeaker",
            NULL, &m, "y");
        ASSERT_GT(r, -1);
        uint8_t virtualizerrearsurroundspeaker;
        r = sd_bus_message_read(m, "y", &virtualizerrearsurroundspeaker);
        ASSERT_GT(r, -1);

        EXPECT_EQ(virtualizerrearsurroundspeaker, 30);
        sd_bus_message_unref(m);
    }
    {
        int r =
            sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
                DAP_DBUS_IF_NAME, "Post", NULL, "b", true);

        EXPECT_GT(r, 0);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "Post", NULL, &m, "b");
        ASSERT_GT(r, -1);
        bool post;
        r = sd_bus_message_read(m, "b", &post);
        ASSERT_GT(r, -1);

        EXPECT_EQ(post, true);
        sd_bus_message_unref(m);
    }
    {
        int r =
            sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
                DAP_DBUS_IF_NAME, "Mode", NULL, "y", 2);

        EXPECT_GT(r, 0);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "Mode", NULL, &m, "y");
        ASSERT_GT(r, -1);
        uint8_t mode;
        r = sd_bus_message_read(m, "y", &mode);
        ASSERT_GT(r, -1);

        EXPECT_EQ(mode, 2);
        sd_bus_message_unref(m);
    }
    {
        int r =
            sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
                DAP_DBUS_IF_NAME, "Vmcal", NULL, "d", 0.00);

        EXPECT_GT(r, 0);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "Vmcal", NULL, &m, "d");
        ASSERT_GT(r, -1);
        double vmcal;
        r = sd_bus_message_read(m, "d", &vmcal);
        ASSERT_GT(r, -1);

        EXPECT_EQ(vmcal, 0.00);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            DAP_DBUS_OBJ_PATH, DAP_DBUS_IF_NAME,
            "HeightFilterEn", NULL, "b", true);

        EXPECT_GT(r, 0);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "HeightFilterEn", NULL, &m, "b");
        ASSERT_GT(r, -1);
        bool heightfilteren;
        r = sd_bus_message_read(m, "b", &heightfilteren);
        ASSERT_GT(r, -1);

        EXPECT_EQ(heightfilteren, true);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            DAP_DBUS_OBJ_PATH, DAP_DBUS_IF_NAME,
            "SpeakerPresenceMask", NULL, "t", UINT64_MAX);

        EXPECT_GT(r, 0);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "SpeakerPresenceMask", NULL, &m,
            "t");
        ASSERT_GT(r, -1);
        uint64_t speakerpresencemask;
        r = sd_bus_message_read(m, "t", &speakerpresencemask);
        ASSERT_GT(r, -1);

        EXPECT_EQ(speakerpresencemask, UINT64_MAX);
        sd_bus_message_unref(m);
    }
}

}  // namespace audiomanager
}  // namespace adk