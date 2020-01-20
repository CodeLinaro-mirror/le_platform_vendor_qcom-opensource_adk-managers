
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
#include <adk/config/config.h>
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
    std::unique_ptr<adk::config::Config> config_ = adk::config::Config::Create(CONFIG_FILENAME);;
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

TEST_F(DapTest, Dap_ModeMin){
		sd_bus_error error = SD_BUS_ERROR_NULL;
        int r =
            sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
                DAP_DBUS_IF_NAME, "Mode", &error, "y", 0);
        if(!error.message)
            ADK_LOG_ERROR("error.message = %s", error.message);
        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "Mode", &error, &m, "y");
        if(!error.message)
            ADK_LOG_ERROR("error.message = %s", error.message);
        ASSERT_GT(r, -1);
        uint8_t mode;
        r = sd_bus_message_read(m, "y", &mode);
        ASSERT_GT(r, -1);

        ASSERT_EQ(0, mode);
        sd_bus_error_free(&error);
        sd_bus_message_unref(m);
    }
    
TEST_F(DapTest, Dap_ModeMax){
    	sd_bus_error error = SD_BUS_ERROR_NULL;
        int r =
            sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
                DAP_DBUS_IF_NAME, "Mode", &error, "y", 11);
        if(!error.message)
            ADK_LOG_ERROR("error.message = %s", error.message);
        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
            DAP_DBUS_IF_NAME, "Mode", &error, &m, "y");
        if(!error.message)
            ADK_LOG_ERROR("error.message = %s", error.message);
        ASSERT_GT(r, -1);
        uint8_t mode;
        r = sd_bus_message_read(m, "y", &mode);
        ASSERT_GT(r, -1);

        ASSERT_EQ(11, mode);
        sd_bus_error_free(&error);
        sd_bus_message_unref(m);
    }
    
TEST_F(DapTest, Dap_ModeDB){
        sd_bus_error error = SD_BUS_ERROR_NULL;
        int r =
            sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
                DAP_DBUS_IF_NAME, "Mode", &error, "y", 1);
        if(!error.message)
            ADK_LOG_ERROR("error.message = %s", error.message);
        ASSERT_GT(r, -1);

        int mode;
        config_->Read(&mode, kdp_mode);
        ASSERT_EQ(11, mode);

        sd_bus_error_free(&error);
        sd_bus_message_unref(m);
    }
    
// TEST_F(DapTest, Dap_SpeakerPresenceMaskMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "SpeakerPresenceMask", &error, "t", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "SpeakerPresenceMask", &error, &m, "t");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint64_t speakerpresencemask;
//         r = sd_bus_message_read(m, "t", &speakerpresencemask);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, speakerpresencemask);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_SpeakerPresenceMaskMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "SpeakerPresenceMask", &error, "t", 18446744073709551615);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "SpeakerPresenceMask", &error, &m, "t");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint64_t speakerpresencemask;
//         r = sd_bus_message_read(m, "t", &speakerpresencemask);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(18446744073709551615, speakerpresencemask);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_SpeakerPresenceMaskDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "SpeakerPresenceMask", &error, "t", 18446744073709551615);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int speakerpresencemask;
//         config_->Read(&speakerpresencemask, kdp_speakerpresencemask);
//         ASSERT_EQ(18446744073709551615, speakerpresencemask);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VirtualizationModeMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VirtualizationMode", &error, "y", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "VirtualizationMode", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t virtualizationmode;
//         r = sd_bus_message_read(m, "y", &virtualizationmode);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, virtualizationmode);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VirtualizationModeMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VirtualizationMode", &error, "y", 2);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "VirtualizationMode", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t virtualizationmode;
//         r = sd_bus_message_read(m, "y", &virtualizationmode);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(2, virtualizationmode);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VirtualizationModeDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VirtualizationMode", &error, "y", 2);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int virtualizationmode;
//         config_->Read(&virtualizationmode, kdp_virtualizationmode);
//         ASSERT_EQ(2, virtualizationmode);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_FrontSpeakerAngleMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "FrontSpeakerAngle", &error, "y", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "FrontSpeakerAngle", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t frontspeakerangle;
//         r = sd_bus_message_read(m, "y", &frontspeakerangle);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, frontspeakerangle);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_FrontSpeakerAngleMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "FrontSpeakerAngle", &error, "y", 30);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "FrontSpeakerAngle", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t frontspeakerangle;
//         r = sd_bus_message_read(m, "y", &frontspeakerangle);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(30, frontspeakerangle);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_FrontSpeakerAngleDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "FrontSpeakerAngle", &error, "y", 30);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int frontspeakerangle;
//         config_->Read(&frontspeakerangle, kdp_frontspeakerangle);
//         ASSERT_EQ(30, frontspeakerangle);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_SurroundSpeakerAngleMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "SurroundSpeakerAngle", &error, "y", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "SurroundSpeakerAngle", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t surroundspeakerangle;
//         r = sd_bus_message_read(m, "y", &surroundspeakerangle);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, surroundspeakerangle);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_SurroundSpeakerAngleMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "SurroundSpeakerAngle", &error, "y", 30);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "SurroundSpeakerAngle", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t surroundspeakerangle;
//         r = sd_bus_message_read(m, "y", &surroundspeakerangle);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(30, surroundspeakerangle);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_SurroundSpeakerAngleDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "SurroundSpeakerAngle", &error, "y", 30);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int surroundspeakerangle;
//         config_->Read(&surroundspeakerangle, kdp_surroundspeakerangle);
//         ASSERT_EQ(30, surroundspeakerangle);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_RearSurroundSpeakerMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "RearSurroundSpeaker", &error, "y", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "RearSurroundSpeaker", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t rearsurroundspeaker;
//         r = sd_bus_message_read(m, "y", &rearsurroundspeaker);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, rearsurroundspeaker);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_RearSurroundSpeakerMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "RearSurroundSpeaker", &error, "y", 30);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "RearSurroundSpeaker", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t rearsurroundspeaker;
//         r = sd_bus_message_read(m, "y", &rearsurroundspeaker);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(30, rearsurroundspeaker);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_RearSurroundSpeakerDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "RearSurroundSpeaker", &error, "y", 30);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int rearsurroundspeaker;
//         config_->Read(&rearsurroundspeaker, kdp_rearsurroundspeaker);
//         ASSERT_EQ(30, rearsurroundspeaker);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_HeightSpeakerAngleMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "HeightSpeakerAngle", &error, "y", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "HeightSpeakerAngle", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t heightspeakerangle;
//         r = sd_bus_message_read(m, "y", &heightspeakerangle);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, heightspeakerangle);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_HeightSpeakerAngleMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "HeightSpeakerAngle", &error, "y", 30);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "HeightSpeakerAngle", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t heightspeakerangle;
//         r = sd_bus_message_read(m, "y", &heightspeakerangle);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(30, heightspeakerangle);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_HeightSpeakerAngleDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "HeightSpeakerAngle", &error, "y", 30);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int heightspeakerangle;
//         config_->Read(&heightspeakerangle, kdp_heightspeakerangle);
//         ASSERT_EQ(30, heightspeakerangle);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_HeightFilterEnMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "HeightFilterEn", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "HeightFilterEn", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int heightfilteren;
//         r = sd_bus_message_read(m, "b", &heightfilteren);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, heightfilteren);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_HeightFilterEnMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "HeightFilterEn", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "HeightFilterEn", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int heightfilteren;
//         r = sd_bus_message_read(m, "b", &heightfilteren);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, heightfilteren);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_HeightFilterEnDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "HeightFilterEn", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int heightfilteren;
//         config_->Read(&heightfilteren, kdp_heightfilteren);
//         ASSERT_EQ(1, heightfilteren);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VlampEnMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VlampEn", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "VlampEn", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int vlampen;
//         r = sd_bus_message_read(m, "b", &vlampen);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, vlampen);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VlampEnMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VlampEn", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "VlampEn", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int vlampen;
//         r = sd_bus_message_read(m, "b", &vlampen);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, vlampen);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VlampEnDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VlampEn", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int vlampen;
//         config_->Read(&vlampen, kdp_vlampen);
//         ASSERT_EQ(1, vlampen);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_UpmixEnableMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "UpmixEnable", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "UpmixEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int upmixenable;
//         r = sd_bus_message_read(m, "b", &upmixenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, upmixenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_UpmixEnableMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "UpmixEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "UpmixEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int upmixenable;
//         r = sd_bus_message_read(m, "b", &upmixenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, upmixenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_UpmixEnableDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "UpmixEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int upmixenable;
//         config_->Read(&upmixenable, kdp_upmixenable);
//         ASSERT_EQ(1, upmixenable);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VmcalMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "Vmcal", &error, "d", -20);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "Vmcal", &error, &m, "d");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         double vmcal;
//         r = sd_bus_message_read(m, "d", &vmcal);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(-20, vmcal);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VmcalMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "Vmcal", &error, "d", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "Vmcal", &error, &m, "d");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         double vmcal;
//         r = sd_bus_message_read(m, "d", &vmcal);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, vmcal);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VmcalDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "Vmcal", &error, "d", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         double vmcal;
//         config_->Read(&vmcal, kdp_vmcal);
//         ASSERT_EQ(0, vmcal);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_PostMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "Post", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "Post", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int post;
//         r = sd_bus_message_read(m, "b", &post);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, post);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_PostMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "Post", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "Post", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int post;
//         r = sd_bus_message_read(m, "b", &post);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, post);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_PostDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "Post", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int post;
//         config_->Read(&post, kdp_post);
//         ASSERT_EQ(1, post);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_XmlFileMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "XmlFile", &error, "s", "");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "XmlFile", &error, &m, "s");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         std::string xmlfile;
//         r = sd_bus_message_read(m, "s", &xmlfile);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ("", xmlfile);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_XmlFileMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "XmlFile", &error, "s", "");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "XmlFile", &error, &m, "s");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         std::string xmlfile;
//         r = sd_bus_message_read(m, "s", &xmlfile);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ("", xmlfile);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_XmlFileDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "XmlFile", &error, "s", "");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         std::string xmlfile;
//         config_->Read(&xmlfile, kdp_xmlfile);
//         ASSERT_EQ("", xmlfile);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_IntelligentEqEnableMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "IntelligentEqEnable", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "IntelligentEqEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int intelligenteqenable;
//         r = sd_bus_message_read(m, "b", &intelligenteqenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, intelligenteqenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_IntelligentEqEnableMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "IntelligentEqEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "IntelligentEqEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int intelligenteqenable;
//         r = sd_bus_message_read(m, "b", &intelligenteqenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, intelligenteqenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_IntelligentEqEnableDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "IntelligentEqEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int intelligenteqenable;
//         config_->Read(&intelligenteqenable, kdp_intelligenteqenable);
//         ASSERT_EQ(1, intelligenteqenable);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_IntelligentEqNumberMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "IntelligentEqNumber", &error, "y", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "IntelligentEqNumber", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t intelligenteqnumber;
//         r = sd_bus_message_read(m, "y", &intelligenteqnumber);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, intelligenteqnumber);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_IntelligentEqNumberMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "IntelligentEqNumber", &error, "y", 255);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "IntelligentEqNumber", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t intelligenteqnumber;
//         r = sd_bus_message_read(m, "y", &intelligenteqnumber);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(255, intelligenteqnumber);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_IntelligentEqNumberDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "IntelligentEqNumber", &error, "y", 255);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int intelligenteqnumber;
//         config_->Read(&intelligenteqnumber, kdp_intelligenteqnumber);
//         ASSERT_EQ(255, intelligenteqnumber);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_IntelligentEqAmountMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "IntelligentEqAmount", &error, "y", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "IntelligentEqAmount", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t intelligenteqamount;
//         r = sd_bus_message_read(m, "y", &intelligenteqamount);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, intelligenteqamount);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_IntelligentEqAmountMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "IntelligentEqAmount", &error, "y", 255);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "IntelligentEqAmount", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t intelligenteqamount;
//         r = sd_bus_message_read(m, "y", &intelligenteqamount);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(255, intelligenteqamount);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_IntelligentEqAmountDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "IntelligentEqAmount", &error, "y", 255);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int intelligenteqamount;
//         config_->Read(&intelligenteqamount, kdp_intelligenteqamount);
//         ASSERT_EQ(255, intelligenteqamount);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VolLevelerAmountMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VolLevelerAmount", &error, "y", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "VolLevelerAmount", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t volleveleramount;
//         r = sd_bus_message_read(m, "y", &volleveleramount);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, volleveleramount);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VolLevelerAmountMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VolLevelerAmount", &error, "y", 255);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "VolLevelerAmount", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t volleveleramount;
//         r = sd_bus_message_read(m, "y", &volleveleramount);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(255, volleveleramount);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VolLevelerAmountDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VolLevelerAmount", &error, "y", 255);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int volleveleramount;
//         config_->Read(&volleveleramount, kdp_volleveleramount);
//         ASSERT_EQ(255, volleveleramount);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VolLevelerInTargetMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VolLevelerInTarget", &error, "i", -2147483648);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "VolLevelerInTarget", &error, &m, "i");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int32_t vollevelerintarget;
//         r = sd_bus_message_read(m, "i", &vollevelerintarget);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(-2147483648, vollevelerintarget);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VolLevelerInTargetMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VolLevelerInTarget", &error, "i", 2147483647);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "VolLevelerInTarget", &error, &m, "i");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int32_t vollevelerintarget;
//         r = sd_bus_message_read(m, "i", &vollevelerintarget);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(2147483647, vollevelerintarget);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VolLevelerInTargetDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VolLevelerInTarget", &error, "i", 2147483647);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int vollevelerintarget;
//         config_->Read(&vollevelerintarget, kdp_vollevelerintarget);
//         ASSERT_EQ(2147483647, vollevelerintarget);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VolLevelerOutTargetMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VolLevelerOutTarget", &error, "i", -2147483648);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "VolLevelerOutTarget", &error, &m, "i");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int32_t vollevelerouttarget;
//         r = sd_bus_message_read(m, "i", &vollevelerouttarget);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(-2147483648, vollevelerouttarget);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VolLevelerOutTargetMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VolLevelerOutTarget", &error, "i", 2147483647);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "VolLevelerOutTarget", &error, &m, "i");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int32_t vollevelerouttarget;
//         r = sd_bus_message_read(m, "i", &vollevelerouttarget);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(2147483647, vollevelerouttarget);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VolLevelerOutTargetDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VolLevelerOutTarget", &error, "i", 2147483647);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int vollevelerouttarget;
//         config_->Read(&vollevelerouttarget, kdp_vollevelerouttarget);
//         ASSERT_EQ(2147483647, vollevelerouttarget);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_GraphicEqEnableMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "GraphicEqEnable", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "GraphicEqEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int graphiceqenable;
//         r = sd_bus_message_read(m, "b", &graphiceqenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, graphiceqenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_GraphicEqEnableMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "GraphicEqEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "GraphicEqEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int graphiceqenable;
//         r = sd_bus_message_read(m, "b", &graphiceqenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, graphiceqenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_GraphicEqEnableDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "GraphicEqEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int graphiceqenable;
//         config_->Read(&graphiceqenable, kdp_graphiceqenable);
//         ASSERT_EQ(1, graphiceqenable);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DialogueEnhancerEnableMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DialogueEnhancerEnable", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "DialogueEnhancerEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int dialogueenhancerenable;
//         r = sd_bus_message_read(m, "b", &dialogueenhancerenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, dialogueenhancerenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DialogueEnhancerEnableMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DialogueEnhancerEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "DialogueEnhancerEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int dialogueenhancerenable;
//         r = sd_bus_message_read(m, "b", &dialogueenhancerenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, dialogueenhancerenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DialogueEnhancerEnableDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DialogueEnhancerEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int dialogueenhancerenable;
//         config_->Read(&dialogueenhancerenable, kdp_dialogueenhancerenable);
//         ASSERT_EQ(1, dialogueenhancerenable);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DialogueEnhancerAmountMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DialogueEnhancerAmount", &error, "y", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "DialogueEnhancerAmount", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t dialogueenhanceramount;
//         r = sd_bus_message_read(m, "y", &dialogueenhanceramount);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, dialogueenhanceramount);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DialogueEnhancerAmountMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DialogueEnhancerAmount", &error, "y", 255);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "DialogueEnhancerAmount", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t dialogueenhanceramount;
//         r = sd_bus_message_read(m, "y", &dialogueenhanceramount);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(255, dialogueenhanceramount);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DialogueEnhancerAmountDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DialogueEnhancerAmount", &error, "y", 255);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int dialogueenhanceramount;
//         config_->Read(&dialogueenhanceramount, kdp_dialogueenhanceramount);
//         ASSERT_EQ(255, dialogueenhanceramount);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DialogueEnhancerDuckingMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DialogueEnhancerDucking", &error, "y", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "DialogueEnhancerDucking", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t dialogueenhancerducking;
//         r = sd_bus_message_read(m, "y", &dialogueenhancerducking);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, dialogueenhancerducking);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DialogueEnhancerDuckingMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DialogueEnhancerDucking", &error, "y", 255);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "DialogueEnhancerDucking", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t dialogueenhancerducking;
//         r = sd_bus_message_read(m, "y", &dialogueenhancerducking);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(255, dialogueenhancerducking);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DialogueEnhancerDuckingDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DialogueEnhancerDucking", &error, "y", 255);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int dialogueenhancerducking;
//         config_->Read(&dialogueenhancerducking, kdp_dialogueenhancerducking);
//         ASSERT_EQ(255, dialogueenhancerducking);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_SurroundBoostMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "SurroundBoost", &error, "y", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "SurroundBoost", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t surroundboost;
//         r = sd_bus_message_read(m, "y", &surroundboost);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, surroundboost);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_SurroundBoostMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "SurroundBoost", &error, "y", 255);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "SurroundBoost", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t surroundboost;
//         r = sd_bus_message_read(m, "y", &surroundboost);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(255, surroundboost);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_SurroundBoostDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "SurroundBoost", &error, "y", 255);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int surroundboost;
//         config_->Read(&surroundboost, kdp_surroundboost);
//         ASSERT_EQ(255, surroundboost);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_CenterSpreadMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "CenterSpread", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "CenterSpread", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int centerspread;
//         r = sd_bus_message_read(m, "b", &centerspread);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, centerspread);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_CenterSpreadMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "CenterSpread", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "CenterSpread", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int centerspread;
//         r = sd_bus_message_read(m, "b", &centerspread);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, centerspread);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_CenterSpreadDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "CenterSpread", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int centerspread;
//         config_->Read(&centerspread, kdp_centerspread);
//         ASSERT_EQ(1, centerspread);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DialogEnhancerEnableMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DialogEnhancerEnable", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "DialogEnhancerEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int dialogenhancerenable;
//         r = sd_bus_message_read(m, "b", &dialogenhancerenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, dialogenhancerenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DialogEnhancerEnableMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DialogEnhancerEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "DialogEnhancerEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int dialogenhancerenable;
//         r = sd_bus_message_read(m, "b", &dialogenhancerenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, dialogenhancerenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DialogEnhancerEnableDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DialogEnhancerEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int dialogenhancerenable;
//         config_->Read(&dialogenhancerenable, kdp_dialogenhancerenable);
//         ASSERT_EQ(1, dialogenhancerenable);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VolLevelerEnableMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VolLevelerEnable", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "VolLevelerEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int vollevelerenable;
//         r = sd_bus_message_read(m, "b", &vollevelerenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, vollevelerenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VolLevelerEnableMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VolLevelerEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "VolLevelerEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int vollevelerenable;
//         r = sd_bus_message_read(m, "b", &vollevelerenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, vollevelerenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VolLevelerEnableDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VolLevelerEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int vollevelerenable;
//         config_->Read(&vollevelerenable, kdp_vollevelerenable);
//         ASSERT_EQ(1, vollevelerenable);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_IntEqEnableMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "IntEqEnable", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "IntEqEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int inteqenable;
//         r = sd_bus_message_read(m, "b", &inteqenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, inteqenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_IntEqEnableMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "IntEqEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "IntEqEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int inteqenable;
//         r = sd_bus_message_read(m, "b", &inteqenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, inteqenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_IntEqEnableDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "IntEqEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int inteqenable;
//         config_->Read(&inteqenable, kdp_inteqenable);
//         ASSERT_EQ(1, inteqenable);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_SurroundCompressorEnableMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "SurroundCompressorEnable", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "SurroundCompressorEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int surroundcompressorenable;
//         r = sd_bus_message_read(m, "b", &surroundcompressorenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, surroundcompressorenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_SurroundCompressorEnableMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "SurroundCompressorEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "SurroundCompressorEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int surroundcompressorenable;
//         r = sd_bus_message_read(m, "b", &surroundcompressorenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, surroundcompressorenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_SurroundCompressorEnableDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "SurroundCompressorEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int surroundcompressorenable;
//         config_->Read(&surroundcompressorenable, kdp_surroundcompressorenable);
//         ASSERT_EQ(1, surroundcompressorenable);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VolumeModelerEnableMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VolumeModelerEnable", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "VolumeModelerEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int volumemodelerenable;
//         r = sd_bus_message_read(m, "b", &volumemodelerenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, volumemodelerenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VolumeModelerEnableMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VolumeModelerEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "VolumeModelerEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int volumemodelerenable;
//         r = sd_bus_message_read(m, "b", &volumemodelerenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, volumemodelerenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VolumeModelerEnableDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VolumeModelerEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int volumemodelerenable;
//         config_->Read(&volumemodelerenable, kdp_volumemodelerenable);
//         ASSERT_EQ(1, volumemodelerenable);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VolumeMaxBoostMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VolumeMaxBoost", &error, "i", -2147483648);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "VolumeMaxBoost", &error, &m, "i");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int32_t volumemaxboost;
//         r = sd_bus_message_read(m, "i", &volumemaxboost);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(-2147483648, volumemaxboost);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VolumeMaxBoostMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VolumeMaxBoost", &error, "i", 2147483647);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "VolumeMaxBoost", &error, &m, "i");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int32_t volumemaxboost;
//         r = sd_bus_message_read(m, "i", &volumemaxboost);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(2147483647, volumemaxboost);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_VolumeMaxBoostDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "VolumeMaxBoost", &error, "i", 2147483647);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int volumemaxboost;
//         config_->Read(&volumemaxboost, kdp_volumemaxboost);
//         ASSERT_EQ(2147483647, volumemaxboost);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_BassExtractionEnableMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "BassExtractionEnable", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "BassExtractionEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int bassextractionenable;
//         r = sd_bus_message_read(m, "b", &bassextractionenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, bassextractionenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_BassExtractionEnableMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "BassExtractionEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "BassExtractionEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int bassextractionenable;
//         r = sd_bus_message_read(m, "b", &bassextractionenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, bassextractionenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_BassExtractionEnableDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "BassExtractionEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int bassextractionenable;
//         config_->Read(&bassextractionenable, kdp_bassextractionenable);
//         ASSERT_EQ(1, bassextractionenable);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_BassLfeGainMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "BassLfeGain", &error, "i", -2147483648);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "BassLfeGain", &error, &m, "i");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int32_t basslfegain;
//         r = sd_bus_message_read(m, "i", &basslfegain);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(-2147483648, basslfegain);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_BassLfeGainMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "BassLfeGain", &error, "i", 2147483647);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "BassLfeGain", &error, &m, "i");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int32_t basslfegain;
//         r = sd_bus_message_read(m, "i", &basslfegain);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(2147483647, basslfegain);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_BassLfeGainDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "BassLfeGain", &error, "i", 2147483647);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int basslfegain;
//         config_->Read(&basslfegain, kdp_basslfegain);
//         ASSERT_EQ(2147483647, basslfegain);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_BassCutoffFreqMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "BassCutoffFreq", &error, "i", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "BassCutoffFreq", &error, &m, "i");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int32_t basscutofffreq;
//         r = sd_bus_message_read(m, "i", &basscutofffreq);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, basscutofffreq);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_BassCutoffFreqMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "BassCutoffFreq", &error, "i", 500);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "BassCutoffFreq", &error, &m, "i");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int32_t basscutofffreq;
//         r = sd_bus_message_read(m, "i", &basscutofffreq);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(500, basscutofffreq);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_BassCutoffFreqDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "BassCutoffFreq", &error, "i", 500);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int basscutofffreq;
//         config_->Read(&basscutofffreq, kdp_basscutofffreq);
//         ASSERT_EQ(500, basscutofffreq);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_PreGainMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "PreGain", &error, "i", -2147483648);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "PreGain", &error, &m, "i");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int32_t pregain;
//         r = sd_bus_message_read(m, "i", &pregain);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(-2147483648, pregain);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_PreGainMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "PreGain", &error, "i", 2147483647);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "PreGain", &error, &m, "i");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int32_t pregain;
//         r = sd_bus_message_read(m, "i", &pregain);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(2147483647, pregain);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_PreGainDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "PreGain", &error, "i", 2147483647);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int pregain;
//         config_->Read(&pregain, kdp_pregain);
//         ASSERT_EQ(2147483647, pregain);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_PostGainMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "PostGain", &error, "i", -2147483648);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "PostGain", &error, &m, "i");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int32_t postgain;
//         r = sd_bus_message_read(m, "i", &postgain);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(-2147483648, postgain);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_PostGainMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "PostGain", &error, "i", 2147483647);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "PostGain", &error, &m, "i");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int32_t postgain;
//         r = sd_bus_message_read(m, "i", &postgain);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(2147483647, postgain);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_PostGainDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "PostGain", &error, "i", 2147483647);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int postgain;
//         config_->Read(&postgain, kdp_postgain);
//         ASSERT_EQ(2147483647, postgain);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_SystemGainMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "SystemGain", &error, "i", -2147483648);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "SystemGain", &error, &m, "i");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int32_t systemgain;
//         r = sd_bus_message_read(m, "i", &systemgain);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(-2147483648, systemgain);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_SystemGainMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "SystemGain", &error, "i", 2147483647);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "SystemGain", &error, &m, "i");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int32_t systemgain;
//         r = sd_bus_message_read(m, "i", &systemgain);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(2147483647, systemgain);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_SystemGainDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "SystemGain", &error, "i", 2147483647);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int systemgain;
//         config_->Read(&systemgain, kdp_systemgain);
//         ASSERT_EQ(2147483647, systemgain);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_CalibrationBoostMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "CalibrationBoost", &error, "y", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "CalibrationBoost", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t calibrationboost;
//         r = sd_bus_message_read(m, "y", &calibrationboost);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, calibrationboost);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_CalibrationBoostMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "CalibrationBoost", &error, "y", 255);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "CalibrationBoost", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t calibrationboost;
//         r = sd_bus_message_read(m, "y", &calibrationboost);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(255, calibrationboost);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_CalibrationBoostDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "CalibrationBoost", &error, "y", 255);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int calibrationboost;
//         config_->Read(&calibrationboost, kdp_calibrationboost);
//         ASSERT_EQ(255, calibrationboost);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_AudioOptimizerEnableMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "AudioOptimizerEnable", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "AudioOptimizerEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int audiooptimizerenable;
//         r = sd_bus_message_read(m, "b", &audiooptimizerenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, audiooptimizerenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_AudioOptimizerEnableMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "AudioOptimizerEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "AudioOptimizerEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int audiooptimizerenable;
//         r = sd_bus_message_read(m, "b", &audiooptimizerenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, audiooptimizerenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_AudioOptimizerEnableDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "AudioOptimizerEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int audiooptimizerenable;
//         config_->Read(&audiooptimizerenable, kdp_audiooptimizerenable);
//         ASSERT_EQ(1, audiooptimizerenable);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_AudioRegulatorEnableMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "AudioRegulatorEnable", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "AudioRegulatorEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int audioregulatorenable;
//         r = sd_bus_message_read(m, "b", &audioregulatorenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, audioregulatorenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_AudioRegulatorEnableMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "AudioRegulatorEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "AudioRegulatorEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int audioregulatorenable;
//         r = sd_bus_message_read(m, "b", &audioregulatorenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, audioregulatorenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_AudioRegulatorEnableDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "AudioRegulatorEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int audioregulatorenable;
//         config_->Read(&audioregulatorenable, kdp_audioregulatorenable);
//         ASSERT_EQ(1, audioregulatorenable);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_RegulatorSpeakerDistortionEnableMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "RegulatorSpeakerDistortionEnable", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "RegulatorSpeakerDistortionEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int regulatorspeakerdistortionenable;
//         r = sd_bus_message_read(m, "b", &regulatorspeakerdistortionenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, regulatorspeakerdistortionenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_RegulatorSpeakerDistortionEnableMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "RegulatorSpeakerDistortionEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "RegulatorSpeakerDistortionEnable", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int regulatorspeakerdistortionenable;
//         r = sd_bus_message_read(m, "b", &regulatorspeakerdistortionenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, regulatorspeakerdistortionenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_RegulatorSpeakerDistortionEnableDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "RegulatorSpeakerDistortionEnable", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int regulatorspeakerdistortionenable;
//         config_->Read(&regulatorspeakerdistortionenable, kdp_regulatorspeakerdistortionenable);
//         ASSERT_EQ(1, regulatorspeakerdistortionenable);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_RegulatorRelaxationAmountMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "RegulatorRelaxationAmount", &error, "y", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "RegulatorRelaxationAmount", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t regulatorrelaxationamount;
//         r = sd_bus_message_read(m, "y", &regulatorrelaxationamount);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, regulatorrelaxationamount);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_RegulatorRelaxationAmountMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "RegulatorRelaxationAmount", &error, "y", 255);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "RegulatorRelaxationAmount", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t regulatorrelaxationamount;
//         r = sd_bus_message_read(m, "y", &regulatorrelaxationamount);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(255, regulatorrelaxationamount);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_RegulatorRelaxationAmountDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "RegulatorRelaxationAmount", &error, "y", 255);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int regulatorrelaxationamount;
//         config_->Read(&regulatorrelaxationamount, kdp_regulatorrelaxationamount);
//         ASSERT_EQ(255, regulatorrelaxationamount);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_RegulatorTimbrePreservationMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "RegulatorTimbrePreservation", &error, "y", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "RegulatorTimbrePreservation", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t regulatortimbrepreservation;
//         r = sd_bus_message_read(m, "y", &regulatortimbrepreservation);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, regulatortimbrepreservation);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_RegulatorTimbrePreservationMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "RegulatorTimbrePreservation", &error, "y", 255);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "RegulatorTimbrePreservation", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t regulatortimbrepreservation;
//         r = sd_bus_message_read(m, "y", &regulatortimbrepreservation);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(255, regulatortimbrepreservation);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_RegulatorTimbrePreservationDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "RegulatorTimbrePreservation", &error, "y", 255);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int regulatortimbrepreservation;
//         config_->Read(&regulatortimbrepreservation, kdp_regulatortimbrepreservation);
//         ASSERT_EQ(255, regulatortimbrepreservation);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DirectDecMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DirectDec", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "DirectDec", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int directdec;
//         r = sd_bus_message_read(m, "b", &directdec);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, directdec);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DirectDecMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DirectDec", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "DirectDec", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int directdec;
//         r = sd_bus_message_read(m, "b", &directdec);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, directdec);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DirectDecDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DirectDec", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int directdec;
//         config_->Read(&directdec, kdp_directdec);
//         ASSERT_EQ(1, directdec);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_TuningModeMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "TuningMode", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "TuningMode", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int tuningmode;
//         r = sd_bus_message_read(m, "b", &tuningmode);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, tuningmode);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_TuningModeMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "TuningMode", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "TuningMode", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int tuningmode;
//         r = sd_bus_message_read(m, "b", &tuningmode);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, tuningmode);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_TuningModeDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "TuningMode", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int tuningmode;
//         config_->Read(&tuningmode, kdp_tuningmode);
//         ASSERT_EQ(1, tuningmode);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_LoudnessManagementMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "LoudnessManagement", &error, "b", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "LoudnessManagement", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int loudnessmanagement;
//         r = sd_bus_message_read(m, "b", &loudnessmanagement);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, loudnessmanagement);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_LoudnessManagementMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "LoudnessManagement", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "LoudnessManagement", &error, &m, "b");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         int loudnessmanagement;
//         r = sd_bus_message_read(m, "b", &loudnessmanagement);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1, loudnessmanagement);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_LoudnessManagementDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "LoudnessManagement", &error, "b", 1);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int loudnessmanagement;
//         config_->Read(&loudnessmanagement, kdp_loudnessmanagement);
//         ASSERT_EQ(1, loudnessmanagement);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DrcEnableMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DrcEnable", &error, "y", 0);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "DrcEnable", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t drcenable;
//         r = sd_bus_message_read(m, "y", &drcenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0, drcenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DrcEnableMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DrcEnable", &error, "y", 2);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "DrcEnable", &error, &m, "y");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         uint8_t drcenable;
//         r = sd_bus_message_read(m, "y", &drcenable);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(2, drcenable);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DrcEnableDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DrcEnable", &error, "y", 2);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         int drcenable;
//         config_->Read(&drcenable, kdp_drcenable);
//         ASSERT_EQ(2, drcenable);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DrcCutMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DrcCut", &error, "d", 0.00);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "DrcCut", &error, &m, "d");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         double drccut;
//         r = sd_bus_message_read(m, "d", &drccut);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0.00, drccut);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DrcCutMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DrcCut", &error, "d", 1.00);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "DrcCut", &error, &m, "d");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         double drccut;
//         r = sd_bus_message_read(m, "d", &drccut);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1.00, drccut);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DrcCutDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DrcCut", &error, "d", 1.00);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         double drccut;
//         config_->Read(&drccut, kdp_drccut);
//         ASSERT_EQ(1.00, drccut);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DrcBoostMin){
// 		sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DrcBoost", &error, "d", 0.00);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "DrcBoost", &error, &m, "d");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         double drcboost;
//         r = sd_bus_message_read(m, "d", &drcboost);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(0.00, drcboost);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DrcBoostMax){
//     	sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DrcBoost", &error, "d", 1.00);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//             DAP_DBUS_IF_NAME, "DrcBoost", &error, &m, "d");
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);
//         double drcboost;
//         r = sd_bus_message_read(m, "d", &drcboost);
//         ASSERT_GT(r, -1);

//         ASSERT_EQ(1.00, drcboost);
//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    
// TEST_F(DapTest, Dap_DrcBoostDB){
//         sd_bus_error error = SD_BUS_ERROR_NULL;
//         int r =
//             sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME, DAP_DBUS_OBJ_PATH,
//                 DAP_DBUS_IF_NAME, "DrcBoost", &error, "d", 1.00);
//         if(!error.message)
//             ADK_LOG_ERROR("error.message = %s", error.message);
//         ASSERT_GT(r, -1);

//         double drcboost;
//         config_->Read(&drcboost, kdp_drcboost);
//         ASSERT_EQ(1.00, drcboost);

//         sd_bus_error_free(&error);
//         sd_bus_message_unref(m);
//     }
    


}  // namespace audiomanager
}  // namespace adk
