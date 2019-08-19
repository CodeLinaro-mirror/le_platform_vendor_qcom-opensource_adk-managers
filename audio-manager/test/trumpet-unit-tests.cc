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

class TrumpetTest : public ::testing::Test {
 public:
    sd_bus_message *m = NULL;
    sd_bus *bus = NULL;
    const char *read_msg;

 protected:
    virtual void SetUp() {
        int r = sd_bus_open_user(&bus);
        if (r < 0) {
            ADK_LOG_ERROR("Line %d TrumpetTest::%s Failed", __LINE__, __func__);
            return;
        }
    }
    virtual void TearDown() { sd_bus_flush_close_unref(bus); }
};

TEST_F(TrumpetTest, RunTrumpetTest) {
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Enable", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Enable", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t enable;
        r = sd_bus_message_read(m, "i", &enable);
        EXPECT_GT(r, -1);

        EXPECT_EQ(enable, 1);
        // ADK_LOG_INFO("Line %d Enable passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Pregain", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Pregain", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t pregain;
        r = sd_bus_message_read(m, "i", &pregain);
        EXPECT_GT(r, -1);

        EXPECT_EQ(pregain, 1);
        // ADK_LOG_INFO("Line %d Pregain passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Postgain", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Postgain", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t postgain;
        r = sd_bus_message_read(m, "i", &postgain);
        EXPECT_GT(r, -1);

        EXPECT_EQ(postgain, 1);
        // ADK_LOG_INFO("Line %d Postgain passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Systemgain", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Systemgain", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t systemgain;
        r = sd_bus_message_read(m, "i", &systemgain);
        EXPECT_GT(r, -1);

        EXPECT_EQ(systemgain, 1);
        // ADK_LOG_INFO("Line %d Systemgain passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "MiDvLevelerSteering", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "MiDvLevelerSteering", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t midvlevelersteering;
        r = sd_bus_message_read(m, "i", &midvlevelersteering);
        EXPECT_GT(r, -1);

        EXPECT_EQ(midvlevelersteering, 1);
        // ADK_LOG_INFO("Line %d MiDvLevelerSteering passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "MiDialogEnhancer", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "MiDialogEnhancer", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t midialogenhancer;
        r = sd_bus_message_read(m, "i", &midialogenhancer);
        EXPECT_GT(r, -1);

        EXPECT_EQ(midialogenhancer, 1);
        // ADK_LOG_INFO("Line %d MiDialogEnhancer passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "MiSurroundCompressor", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "MiSurroundCompressor", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t misurroundcompressor;
        r = sd_bus_message_read(m, "i", &misurroundcompressor);
        EXPECT_GT(r, -1);

        EXPECT_EQ(misurroundcompressor, 1);
        // ADK_LOG_INFO("Line %d MiSurroundCompressor passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "MiIeqSteering", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "MiIeqSteering", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t miieqsteering;
        r = sd_bus_message_read(m, "i", &miieqsteering);
        EXPECT_GT(r, -1);

        EXPECT_EQ(miieqsteering, 1);
        // ADK_LOG_INFO("Line %d MiIeqSteering passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "DialogAmount", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "DialogAmount", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t dialogamount;
        r = sd_bus_message_read(m, "i", &dialogamount);
        EXPECT_GT(r, -1);

        EXPECT_EQ(dialogamount, 1);
        // ADK_LOG_INFO("Line %d DialogAmount passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "DialogDucking", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "DialogDucking", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t dialogducking;
        r = sd_bus_message_read(m, "i", &dialogducking);
        EXPECT_GT(r, -1);

        EXPECT_EQ(dialogducking, 1);
        // ADK_LOG_INFO("Line %d DialogDucking passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "DialogEnable", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "DialogEnable", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t dialogenable;
        r = sd_bus_message_read(m, "i", &dialogenable);
        EXPECT_GT(r, -1);

        EXPECT_EQ(dialogenable, 1);
        // ADK_LOG_INFO("Line %d DialogEnable passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolumeLevelerAmount", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolumeLevelerAmount", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t volumeleveleramount;
        r = sd_bus_message_read(m, "i", &volumeleveleramount);
        EXPECT_GT(r, -1);

        EXPECT_EQ(volumeleveleramount, 1);
        // ADK_LOG_INFO("Line %d VolumeLevelerAmount passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolumeLevelerInTarget", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolumeLevelerInTarget", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t volumelevelerintarget;
        r = sd_bus_message_read(m, "i", &volumelevelerintarget);
        EXPECT_GT(r, -1);

        EXPECT_EQ(volumelevelerintarget, 1);
        // ADK_LOG_INFO("Line %d VolumeLevelerInTarget passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolumeLevelerOutTarget", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolumeLevelerOutTarget", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t volumelevelerouttarget;
        r = sd_bus_message_read(m, "i", &volumelevelerouttarget);
        EXPECT_GT(r, -1);

        EXPECT_EQ(volumelevelerouttarget, 1);
        // ADK_LOG_INFO("Line %d VolumeLevelerOutTarget passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolumeLevelerEnable", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolumeLevelerEnable", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t volumelevelerenable;
        r = sd_bus_message_read(m, "i", &volumelevelerenable);
        EXPECT_GT(r, -1);

        EXPECT_EQ(volumelevelerenable, 1);
        // ADK_LOG_INFO("Line %d VolumeLevelerEnable passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolumeModelerCalibration", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolumeModelerCalibration", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t volumemodelercalibration;
        r = sd_bus_message_read(m, "i", &volumemodelercalibration);
        EXPECT_GT(r, -1);

        EXPECT_EQ(volumemodelercalibration, 1);
        // ADK_LOG_INFO("Line %d VolumeModelerCalibration passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolumeModelerEnable", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolumeModelerEnable", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t volumemodelerenable;
        r = sd_bus_message_read(m, "i", &volumemodelerenable);
        EXPECT_GT(r, -1);

        EXPECT_EQ(volumemodelerenable, 1);
        // ADK_LOG_INFO("Line %d VolumeModelerEnable passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolmaxBoost", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VolmaxBoost", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t volmaxboost;
        r = sd_bus_message_read(m, "i", &volmaxboost);
        EXPECT_GT(r, -1);

        EXPECT_EQ(volmaxboost, 1);
        // ADK_LOG_INFO("Line %d VolmaxBoost passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "BassBoost", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "BassBoost", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t bassboost;
        r = sd_bus_message_read(m, "i", &bassboost);
        EXPECT_GT(r, -1);

        EXPECT_EQ(bassboost, 1);
        // ADK_LOG_INFO("Line %d BassBoost passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "BassCutoffFreq", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "BassCutoffFreq", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t basscutofffreq;
        r = sd_bus_message_read(m, "i", &basscutofffreq);
        EXPECT_GT(r, -1);

        EXPECT_EQ(basscutofffreq, 1);
        // ADK_LOG_INFO("Line %d BassCutoffFreq passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "BassWidth", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "BassWidth", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t basswidth;
        r = sd_bus_message_read(m, "i", &basswidth);
        EXPECT_GT(r, -1);

        EXPECT_EQ(basswidth, 1);
        // ADK_LOG_INFO("Line %d BassWidth passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "BassEnable", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "BassEnable", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t bassenable;
        r = sd_bus_message_read(m, "i", &bassenable);
        EXPECT_GT(r, -1);

        EXPECT_EQ(bassenable, 1);
        // ADK_LOG_INFO("Line %d BassEnable passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "BassExtractCutoffFreq", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "BassExtractCutoffFreq", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t bassextractcutofffreq;
        r = sd_bus_message_read(m, "i", &bassextractcutofffreq);
        EXPECT_GT(r, -1);

        EXPECT_EQ(bassextractcutofffreq, 1);
        // ADK_LOG_INFO("Line %d BassExtractCutoffFreq passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "BassExtractEnable", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "BassExtractEnable", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t bassextractenable;
        r = sd_bus_message_read(m, "i", &bassextractenable);
        EXPECT_GT(r, -1);

        EXPECT_EQ(bassextractenable, 1);
        // ADK_LOG_INFO("Line %d BassExtractEnable passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "RegulatorSet", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "RegulatorSet", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t regulatorset;
        r = sd_bus_message_read(m, "i", &regulatorset);
        EXPECT_GT(r, -1);

        EXPECT_EQ(regulatorset, 1);
        // ADK_LOG_INFO("Line %d RegulatorSet passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "RegulatorOverdrive", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "RegulatorOverdrive", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t regulatoroverdrive;
        r = sd_bus_message_read(m, "i", &regulatoroverdrive);
        EXPECT_GT(r, -1);

        EXPECT_EQ(regulatoroverdrive, 1);
        // ADK_LOG_INFO("Line %d RegulatorOverdrive passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "RegulatorTimbrePreserve", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "RegulatorTimbrePreserve", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t regulatortimbrepreserve;
        r = sd_bus_message_read(m, "i", &regulatortimbrepreserve);
        EXPECT_GT(r, -1);

        EXPECT_EQ(regulatortimbrepreserve, 1);
        // ADK_LOG_INFO("Line %d RegulatorTimbrePreserve passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "RegulatorRelaxationAmt", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "RegulatorRelaxationAmt", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t regulatorrelaxationamt;
        r = sd_bus_message_read(m, "i", &regulatorrelaxationamt);
        EXPECT_GT(r, -1);

        EXPECT_EQ(regulatorrelaxationamt, 1);
        // ADK_LOG_INFO("Line %d RegulatorRelaxationAmt passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "RegulatorSpkrDistEnable", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "RegulatorSpkrDistEnable", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t regulatorspkrdistenable;
        r = sd_bus_message_read(m, "i", &regulatorspkrdistenable);
        EXPECT_GT(r, -1);

        EXPECT_EQ(regulatorspkrdistenable, 1);
        // ADK_LOG_INFO("Line %d RegulatorSpkrDistEnable passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "RegulatorEnable", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "RegulatorEnable", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t regulatorenable;
        r = sd_bus_message_read(m, "i", &regulatorenable);
        EXPECT_GT(r, -1);

        EXPECT_EQ(regulatorenable, 1);
        // ADK_LOG_INFO("Line %d RegulatorEnable passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VirtualBassMode", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VirtualBassMode", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t virtualbassmode;
        r = sd_bus_message_read(m, "i", &virtualbassmode);
        EXPECT_GT(r, -1);

        EXPECT_EQ(virtualbassmode, 1);
        // ADK_LOG_INFO("Line %d VirtualBassMode passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VirtualBassSrcFreq", NULL, "u", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VirtualBassSrcFreq", NULL, &m, "u");
        ASSERT_GT(r, -1);
        uint32_t virtualbasssrcfreq;
        r = sd_bus_message_read(m, "u", &virtualbasssrcfreq);
        EXPECT_GT(r, -1);

        EXPECT_EQ(virtualbasssrcfreq, 1);
        // ADK_LOG_INFO("Line %d VirtualBassSrcFreq passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VirtualBassMixFreq", NULL, "u", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VirtualBassMixFreq", NULL, &m, "u");
        ASSERT_GT(r, -1);
        uint32_t virtualbassmixfreq;
        r = sd_bus_message_read(m, "u", &virtualbassmixfreq);
        EXPECT_GT(r, -1);

        EXPECT_EQ(virtualbassmixfreq, 1);
        // ADK_LOG_INFO("Line %d VirtualBassMixFreq passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VirtualBassOverallGain", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VirtualBassOverallGain", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t virtualbassoverallgain;
        r = sd_bus_message_read(m, "i", &virtualbassoverallgain);
        EXPECT_GT(r, -1);

        EXPECT_EQ(virtualbassoverallgain, 1);
        // ADK_LOG_INFO("Line %d VirtualBassOverallGain passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VirtualBassSubgains", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VirtualBassSubgains", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t virtualbasssubgains;
        r = sd_bus_message_read(m, "i", &virtualbasssubgains);
        EXPECT_GT(r, -1);

        EXPECT_EQ(virtualbasssubgains, 1);
        // ADK_LOG_INFO("Line %d VirtualBassSubgains passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VirtualBassSlopeGain", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "VirtualBassSlopeGain", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t virtualbassslopegain;
        r = sd_bus_message_read(m, "i", &virtualbassslopegain);
        EXPECT_GT(r, -1);

        EXPECT_EQ(virtualbassslopegain, 1);
        // ADK_LOG_INFO("Line %d VirtualBassSlopeGain passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "FrontSpkAng", NULL, "u", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "FrontSpkAng", NULL, &m, "u");
        ASSERT_GT(r, -1);
        uint32_t frontspkang;
        r = sd_bus_message_read(m, "u", &frontspkang);
        EXPECT_GT(r, -1);

        EXPECT_EQ(frontspkang, 1);
        // ADK_LOG_INFO("Line %d FrontSpkAng passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "SurroundSpkAng", NULL, "u", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "SurroundSpkAng", NULL, &m, "u");
        ASSERT_GT(r, -1);
        uint32_t surroundspkang;
        r = sd_bus_message_read(m, "u", &surroundspkang);
        EXPECT_GT(r, -1);

        EXPECT_EQ(surroundspkang, 1);
        // ADK_LOG_INFO("Line %d SurroundSpkAng passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "HeightSpkAng", NULL, "u", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "HeightSpkAng", NULL, &m, "u");
        ASSERT_GT(r, -1);
        uint32_t heightspkang;
        r = sd_bus_message_read(m, "u", &heightspkang);
        EXPECT_GT(r, -1);

        EXPECT_EQ(heightspkang, 1);
        // ADK_LOG_INFO("Line %d HeightSpkAng passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "HeightFilterMode", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "HeightFilterMode", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t heightfiltermode;
        r = sd_bus_message_read(m, "i", &heightfiltermode);
        EXPECT_GT(r, -1);

        EXPECT_EQ(heightfiltermode, 1);
        // ADK_LOG_INFO("Line %d HeightFilterMode passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "SurroundBoost", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "SurroundBoost", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t surroundboost;
        r = sd_bus_message_read(m, "i", &surroundboost);
        EXPECT_GT(r, -1);

        EXPECT_EQ(surroundboost, 1);
        // ADK_LOG_INFO("Line %d SurroundBoost passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "SurroundDecoderEnable", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "SurroundDecoderEnable", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t surrounddecoderenable;
        r = sd_bus_message_read(m, "i", &surrounddecoderenable);
        EXPECT_GT(r, -1);

        EXPECT_EQ(surrounddecoderenable, 1);
        // ADK_LOG_INFO("Line %d SurroundDecoderEnable passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Calibration", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Calibration", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t calibration;
        r = sd_bus_message_read(m, "i", &calibration);
        EXPECT_GT(r, -1);

        EXPECT_EQ(calibration, 1);
        // ADK_LOG_INFO("Line %d Calibration passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r =
            sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
                TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
                "Graphics_eq", NULL, "a{sv}", 3, "bands", 'i', 1, "freq", "au", 1, 5, "gain", "ai", 1, 6);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Graphics_eq", NULL, &m, "a{sv}");
        ASSERT_GT(r, -1);

        char *s1, *s2, *s3;
        uint32_t number_of_band, temp_fr, temp_gain;

        r = sd_bus_message_enter_container(m, 'a', "{sv}");
        ASSERT_GT(r, -1);

        // reading number of bands
        r = sd_bus_message_enter_container(m, SD_BUS_TYPE_DICT_ENTRY, "sv");
        ASSERT_GT(r, -1);

        r = sd_bus_message_read(m, "s", &s1);
        ASSERT_GT(r, -1);
        r = sd_bus_message_enter_container(m, SD_BUS_TYPE_VARIANT, "i");
        ASSERT_GT(r, -1);
        r = sd_bus_message_read(m, "i", &number_of_band);
        ASSERT_GT(r, -1);
        r = sd_bus_message_exit_container(m);
        ASSERT_GT(r, -1);

        r = sd_bus_message_exit_container(m);
        ASSERT_GT(r, -1);
        if (number_of_band < 0 || number_of_band > 20) {
            ADK_LOG_ERROR("%s: Enter number of bands between [0,20] %d\n ", __func__,
                r);
            r = -1;
            ASSERT_GT(r, -1);
        }
        ADK_LOG_DEBUG("Line %d number of bands entered %d", __LINE__,
            number_of_band);

        // reading frequencies
        r = sd_bus_message_enter_container(m, SD_BUS_TYPE_DICT_ENTRY, "sv");
        ASSERT_GT(r, -1);
        r = sd_bus_message_read(m, "s", &s2);
        ASSERT_GT(r, -1);
        r = sd_bus_message_enter_container(m, SD_BUS_TYPE_VARIANT, "au");
        ASSERT_GT(r, -1);
        r = sd_bus_message_enter_container(m, 'a', "u");
        ASSERT_GT(r, -1);

        std::vector<uint32_t> frequencies(number_of_band);
        for (int i = 0; i < number_of_band; i++) {
            r = sd_bus_message_read(m, "u", &temp_fr);
            ASSERT_GT(r, -1);
            frequencies[i] = static_cast<uint32_t>(temp_fr);
            ADK_LOG_INFO("Line %d freq %d", __LINE__, temp_fr);
        }

        r = sd_bus_message_exit_container(m);
        ASSERT_GT(r, -1);
        r = sd_bus_message_exit_container(m);
        ASSERT_GT(r, -1);
        r = sd_bus_message_exit_container(m);
        ASSERT_GT(r, -1);

        // reading gains
        r = sd_bus_message_enter_container(m, SD_BUS_TYPE_DICT_ENTRY, "sv");
        ASSERT_GT(r, -1);

        r = sd_bus_message_read(m, "s", &s3);
        ASSERT_GT(r, -1);
        r = sd_bus_message_enter_container(m, SD_BUS_TYPE_VARIANT, "ai");
        ASSERT_GT(r, -1);
        r = sd_bus_message_enter_container(m, 'a', "i");
        ASSERT_GT(r, -1);

        std::vector<int32_t> gains(number_of_band);
        for (int i = 0; i < number_of_band; i++) {
            r = sd_bus_message_read(m, "i", &temp_gain);
            ASSERT_GT(r, -1);
            gains[i] = temp_gain;
            ADK_LOG_INFO("Line %d gain %d", __LINE__, temp_gain);
        }
        r = sd_bus_message_exit_container(m);
        ASSERT_GT(r, -1);
        r = sd_bus_message_exit_container(m);
        ASSERT_GT(r, -1);
        r = sd_bus_message_exit_container(m);
        ASSERT_GT(r, -1);
        r = sd_bus_message_exit_container(m);
        ASSERT_GT(r, -1);

        EXPECT_EQ(number_of_band, 1);
        EXPECT_EQ(frequencies[0], 5);
        EXPECT_EQ(gains[0], 6);

        // ADK_LOG_INFO("Line %d GraphicsEqualizer passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "AudioOptimizerEnable", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "AudioOptimizerEnable", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t audiooptimizerenable;
        r = sd_bus_message_read(m, "i", &audiooptimizerenable);
        EXPECT_GT(r, -1);

        EXPECT_EQ(audiooptimizerenable, 1);
        // ADK_LOG_INFO("Line %d AudioOptimizerEnable passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "AudioOptimizerSet", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "AudioOptimizerSet", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t audiooptimizerset;
        r = sd_bus_message_read(m, "i", &audiooptimizerset);
        EXPECT_GT(r, -1);

        EXPECT_EQ(audiooptimizerset, 1);
        // ADK_LOG_INFO("Line %d AudioOptimizerSet passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "ProcessOptimizerEnable", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "ProcessOptimizerEnable", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t processoptimizerenable;
        r = sd_bus_message_read(m, "i", &processoptimizerenable);
        EXPECT_GT(r, -1);

        EXPECT_EQ(processoptimizerenable, 1);
        // ADK_LOG_INFO("Line %d ProcessOptimizerEnable passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "ProcessOptimizerSet", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "ProcessOptimizerSet", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t processoptimizerset;
        r = sd_bus_message_read(m, "i", &processoptimizerset);
        EXPECT_GT(r, -1);

        EXPECT_EQ(processoptimizerset, 1);
        // ADK_LOG_INFO("Line %d ProcessOptimizerSet passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "IeqEnable", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "IeqEnable", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t ieqenable;
        r = sd_bus_message_read(m, "i", &ieqenable);
        EXPECT_GT(r, -1);

        EXPECT_EQ(ieqenable, 1);
        // ADK_LOG_INFO("Line %d IeqEnable passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "IeqAmount", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "IeqAmount", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t ieqamount;
        r = sd_bus_message_read(m, "i", &ieqamount);
        EXPECT_GT(r, -1);

        EXPECT_EQ(ieqamount, 1);
        // ADK_LOG_INFO("Line %d IeqAmount passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "IeqSet", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "IeqSet", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t ieqset;
        r = sd_bus_message_read(m, "i", &ieqset);
        EXPECT_GT(r, -1);

        EXPECT_EQ(ieqset, 1);
        // ADK_LOG_INFO("Line %d IeqSet passed!", __LINE__);
        sd_bus_message_unref(m);
    }
    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Virtualization", NULL, "i", 1);

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Virtualization", NULL, &m, "i");
        ASSERT_GT(r, -1);
        int32_t opmode;
        r = sd_bus_message_read(m, "i", &opmode);
        EXPECT_GT(r, -1);

        EXPECT_EQ(opmode, 1);
        // ADK_LOG_INFO("Line %d Virtualization passed!", __LINE__);
        sd_bus_message_unref(m);
    }

    {
        int r = sd_bus_set_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Preset", NULL, "s", "movie");

        ASSERT_GT(r, -1);

        r = sd_bus_get_property(bus, AUDIOMANAGER_DBUS_IF_NAME,
            TRUMPET_DBUS_OBJ_PATH, TRUMPET_DBUS_IF_NAME,
            "Preset", NULL, &m, "s");
        ASSERT_GT(r, -1);
        char *preset;
        r = sd_bus_message_read(m, "s", &preset);
        EXPECT_GT(r, -1);

        EXPECT_EQ(preset, "movie");
        // ADK_LOG_INFO("Line %d Preset passed!", __LINE__);
        sd_bus_message_unref(m);
    }
}

}  // namespace audiomanager
}  // namespace adk