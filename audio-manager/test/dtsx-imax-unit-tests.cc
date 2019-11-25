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
#include "effect-controller-dtsx-imax.h"
#include "effect-controller.h"
#include "gtest/gtest.h"

namespace adk {
namespace audiomanager {

class DtsximaxTest : public ::testing::Test {
 public:
    sd_bus_message *m = NULL;
    sd_bus *bus = NULL;
    const char *read_msg;

 protected:
    virtual void SetUp() {
        int r = sd_bus_open_user(&bus);
        if (r < 0) {
            ADK_LOG_ERROR("Line %d DtsimaxTest::%s Failed", __LINE__, __func__);
            return;
        }
    }
    virtual void TearDown() { sd_bus_flush_close_unref(bus); }
};

TEST_F(DtsximaxTest, DtsXimax_GetT1CCState_get) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DTSXIMAX_DBUS_OBJ_PATH,
        DTSXIMAX_DBUS_IF_NAME, "GetT1CCState", &error, &m, "i");
    if(r < 0)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DtsximaxTest, DtsXimax_GetInputLayout_get) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DTSXIMAX_DBUS_OBJ_PATH,
        DTSXIMAX_DBUS_IF_NAME, "GetInputLayout", &error, &m, "i");
    if(r < 0)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DtsximaxTest, DtsXimax_T1CCMode) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DTSXIMAX_DBUS_OBJ_PATH,
            DTSXIMAX_DBUS_IF_NAME, "T1CCMode", &error, "i", 2);
    if(r < 0)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DTSXIMAX_DBUS_OBJ_PATH,
        DTSXIMAX_DBUS_IF_NAME, "T1CCMode", &error, &m, "i");
    if(r < 0)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int32_t t1ccmode;
    r = sd_bus_message_read(m, "i", &t1ccmode);
    ASSERT_GT(r, -1);

    ASSERT_EQ(t1ccmode, 2);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DtsximaxTest, DtsXimax_ExtppChannelEnable) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DTSXIMAX_DBUS_OBJ_PATH,
            DTSXIMAX_DBUS_IF_NAME, "ExtppChannelEnable", &error, "i", 2);
    if(r < 0)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DTSXIMAX_DBUS_OBJ_PATH,
        DTSXIMAX_DBUS_IF_NAME, "ExtppChannelEnable", &error, &m, "i");
    if(r < 0)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int32_t extppchannelenable;
    r = sd_bus_message_read(m, "i", &extppchannelenable);
    ASSERT_GT(r, -1);

    ASSERT_EQ(extppchannelenable, 2);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DtsximaxTest, DtsXimax_ExtppBasslevel) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DTSXIMAX_DBUS_OBJ_PATH,
            DTSXIMAX_DBUS_IF_NAME, "ExtppBasslevel", &error, "d", 0.2);
    if(r < 0)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DTSXIMAX_DBUS_OBJ_PATH,
        DTSXIMAX_DBUS_IF_NAME, "ExtppBasslevel", &error, &m, "d");
    if(r < 0)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    double extppbasslevel;
    r = sd_bus_message_read(m, "d", &extppbasslevel);
    ASSERT_GT(r, -1);

    ASSERT_EQ(extppbasslevel, 0.2);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DtsximaxTest, DtsXimax_ExtppDynamics) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DTSXIMAX_DBUS_OBJ_PATH,
            DTSXIMAX_DBUS_IF_NAME, "ExtppDynamics", &error, "d", 0.2);
    if(r < 0)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DTSXIMAX_DBUS_OBJ_PATH,
        DTSXIMAX_DBUS_IF_NAME, "ExtppDynamics", &error, &m, "d");
    if(r < 0)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    double extppdynamics;
    r = sd_bus_message_read(m, "d", &extppdynamics);
    ASSERT_GT(r, -1);

    ASSERT_EQ(extppdynamics, 0.2);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DtsximaxTest, DtsXimax_ExtppSpeakersize) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DTSXIMAX_DBUS_OBJ_PATH,
            DTSXIMAX_DBUS_IF_NAME, "ExtppSpeakersize", &error, "i", 2);
    if(r < 0)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DTSXIMAX_DBUS_OBJ_PATH,
        DTSXIMAX_DBUS_IF_NAME, "ExtppSpeakersize", &error, &m, "i");
    if(r < 0)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int32_t extppspeakersize;
    r = sd_bus_message_read(m, "i", &extppspeakersize);
    ASSERT_GT(r, -1);

    ASSERT_EQ(extppspeakersize, 2);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

TEST_F(DtsximaxTest, DtsXimax_SmallSpeakerMask) {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int r =
        sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DTSXIMAX_DBUS_OBJ_PATH,
            DTSXIMAX_DBUS_IF_NAME, "SmallSpeakerMask", &error, "i", 2);
    if(r < 0)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);

    r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DTSXIMAX_DBUS_OBJ_PATH,
        DTSXIMAX_DBUS_IF_NAME, "SmallSpeakerMask", &error, &m, "i");
    if(r < 0)
        ADK_LOG_ERROR("error.message = %s", error.message);
    ASSERT_GT(r, -1);
    int32_t smallspeakermask;
    r = sd_bus_message_read(m, "i", &smallspeakermask);
    ASSERT_GT(r, -1);

    ASSERT_EQ(smallspeakermask, 2);
    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

}  // namespace audiomanager
}  // namespace adk
