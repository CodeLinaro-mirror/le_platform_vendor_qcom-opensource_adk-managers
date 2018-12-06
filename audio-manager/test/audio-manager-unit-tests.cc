/*
 * Copyright (c) 2018, The Linux Foundation. All rights reserved.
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

#include <cmath>
#include <condition_variable>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <gtest/gtest.h>
#include "adk/log.h"
#include "adk/messages/messages.h"
#include <adk/config/config.h>
#include "audio-manager.h"
#include "global-controller.h"

#ifdef WITH_SYSTEMD
#    include <adk/mediaplayer.h>
#    include "player-controller.h"
#    include "prompt-controller.h"
#endif

namespace adk {
namespace audiomanager {

enum class AMFlags {
    NONE,
    MUTE_UPDATE,
    VOLUME_UPDATE,
    PLAYER_UPDATED,
    PLAYER_STATUS_UPDATED,
    METADATA_UPDATED,
    MIC_MUTE_UPDATE
};

class AMResponse {
 public:
    AMFlags flag_;
    double value_;
    std::string str_value_;
};

static constexpr unsigned int IpcSignalHash(const char *s, int off = 0) {
    return !s[off] ? 5381 : (IpcSignalHash(s, off + 1) * 33) ^ s[off];
}

AMResponse gResp_;

using namespace std::placeholders;

class MockAudioManagerService {
 public:
    MockAudioManagerService()
        : audio_manager_(), running_(false) {}

    void Start() {
        audio_manager_.Start();
        StartSignalListeners();
    }

    void Stop() {
        ADK_LOG_INFO("inside stop\n");
        audio_manager_.Stop();
        running_ = false;
    }

    bool IsRunning() {
        return running_;
    }

    AudioManager audio_manager_;
    std::string cVal;

 private:
    void HandleMessages(const AdkMessage &command) {
    }

    void HandleAudioMuteUpdated(const AdkMessage &command) {
        bool mute = command.audio_mute_updated().mute();
        ADK_LOG_DEBUG("Mute update with: %d\n", mute);

        gResp_.flag_ = AMFlags::MUTE_UPDATE;
        gResp_.value_ = mute;
    }

    void HandleAudioVolumeUpdated(const AdkMessage &command) {
        double volume = command.audio_volume_updated().volume();

        ADK_LOG_DEBUG("Volume update with: %lf\n", volume);

        gResp_.flag_ = AMFlags::VOLUME_UPDATE;
        gResp_.value_ = volume;
    }

    void HandleAudioPlayerUpdated(const AdkMessage &command) {
        std::string player_name = command.audio_player_updated().name();
        ADK_LOG_DEBUG("player update with: %s\n", player_name.c_str());

        gResp_.flag_ = AMFlags::PLAYER_UPDATED;
        gResp_.str_value_ = player_name;
    }

    void HandleAudioPlayerStateUpdate(const AdkMessage &command) {
        std::string player_status = command.audio_player_status_update().status();
        ADK_LOG_DEBUG("player status update with: %s\n", player_status.c_str());

        gResp_.flag_ = AMFlags::PLAYER_STATUS_UPDATED;
        gResp_.str_value_ = player_status;
    }

    void HandleAudioMicMuteUpdated(const AdkMessage &command) {
        bool mic_mute = command.audio_mic_mute_updated().mute();
        ADK_LOG_DEBUG("Mute update with: %d\n", mic_mute);

        gResp_.flag_ = AMFlags::MIC_MUTE_UPDATE;
        gResp_.value_ = mic_mute;
    }

    virtual bool StartSignalListeners() {
        audio_manager_.AddMessageListener(AdkMessage::kAudioMuteUpdated,
            std::bind(&MockAudioManagerService::HandleAudioMuteUpdated, this, _1));
        audio_manager_.AddMessageListener(AdkMessage::kAudioVolumeUpdated,
            std::bind(&MockAudioManagerService::HandleAudioVolumeUpdated, this, _1));
        audio_manager_.AddMessageListener(AdkMessage::kAudioPlayerUpdated,
            std::bind(&MockAudioManagerService::HandleAudioPlayerUpdated, this, _1));
        audio_manager_.AddMessageListener(AdkMessage::kAudioPlayerStatusUpdate,
            std::bind(&MockAudioManagerService::HandleAudioPlayerStateUpdate, this, _1));
        audio_manager_.AddMessageListener(AdkMessage::kAudioMicMuteUpdated,
            std::bind(&MockAudioManagerService::HandleAudioMicMuteUpdated, this, _1));

        return true;
    }

    bool running_;

 public:
    typedef std::shared_ptr<MockAudioManagerService> Ptr;
};

class AudioManagerTest : public ::testing::Test {
 public:
    AudioManagerTest() {
        ipc_service_ = std::make_shared<MockAudioManagerService>();
        ipc_service_->Start();
    }

    ~AudioManagerTest() {
        ipc_service_->Stop();
    }

    virtual void SetUp() {
        // Do Nothing
    }

    virtual void TearDown() {
        // Do not Teardown
    }
#ifdef WITH_SYSTEMD
    void OnNext(void) {
        onNext_ = true;
    }

    void OnPrevious(void) {
        onPrev_ = true;
    }
    std::unique_ptr<adk::MediaPlayer> player_;
    std::unique_ptr<adk::config::Config> config_;
    bool onNext_ = false, onPrev_ = false;
#endif

    MockAudioManagerService::Ptr ipc_service_;
};

TEST_F(AudioManagerTest, RunUnitTests) {
    AdkMessage send_message;
    config_ = adk::config::Config::Create(CONFIG_FILENAME);

    /// Unit test for prompt location.
    {
        std::string prompt_location;
        config_->Read(&prompt_location, kPromptLocation);
        ASSERT_EQ(0, prompt_location.compare("/usr/share/sounds/vipertooth/"));
    }

    /// Unit test for supported file formats list in prompt controller.
    {
        int max_supported_formats;
        config_->Read(&max_supported_formats, kFormatCount);
        ASSERT_EQ(3, max_supported_formats);

        std::list<std::string> formats;
        std::string file_format;
        for (int i = 0; i < max_supported_formats; i++) {
            config_->Read(&file_format, i, kFormat, kExtn);
            formats.push_back(file_format);
        }

        ASSERT_EQ(0, (formats.front()).compare("wav"));
        formats.pop_front();
        ASSERT_EQ(0, (formats.front()).compare("ogg"));
        formats.pop_front();
        ASSERT_EQ(0, (formats.front()).compare("mp3"));
        formats.pop_front();
    }

    ///Mic Mute Toggle.
    gResp_.flag_ = AMFlags::NONE;
    {
        auto mic_mute_toggle_msg = send_message.mutable_audio_mic_mute_toggle();
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Mute Toggle::SENDING MESSAGE:audio_mic_mute_toggle()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Mute Toggle::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Mic Mute Toggle::audio_mic_mute_toggle() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::MIC_MUTE_UPDATE, gResp_.flag_);
    bool mic_mute = gResp_.value_;

    ///Mic Mute Set.
    gResp_.flag_ = AMFlags::NONE;
    // Set Mute state to opposite of current
    {
        auto mic_mute_set_msg = send_message.mutable_audio_mic_mute_set();
        mic_mute_set_msg->set_mute(!mic_mute);
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Mic Mute Set::SENDING MESSAGE:audio_mic_mute_set()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Mic Mute Set::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Mic Mute Set::audio_mic_mute_set() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::MIC_MUTE_UPDATE, gResp_.flag_);
    ASSERT_EQ(!mic_mute, gResp_.value_);

    ///Set the same value again, no update is expected
    gResp_.flag_ = AMFlags::NONE;
    {
        auto mic_mute_set_msg = send_message.mutable_audio_mic_mute_set();
        mic_mute_set_msg->set_mute(!mic_mute);
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Mic Mute Set::SENDING MESSAGE:audio_mic_mute_set()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Mic Mute Set::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Mic Mute Set::audio_mic_mute_set() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::NONE, gResp_.flag_);

    gResp_.flag_ = AMFlags::NONE;
    {
        auto mute_toggle_msg = send_message.mutable_audio_mute_toggle();
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Mute Toggle::SENDING MESSAGE:audio_mute_toggle()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Mute Toggle::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Mute Toggle::audio_mute_toggle() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::MUTE_UPDATE, gResp_.flag_);
    bool mute = gResp_.value_;

    gResp_.flag_ = AMFlags::NONE;
    // Set Mute state to opposite of current
    {
        auto mute_set_msg = send_message.mutable_audio_mute_set();
        mute_set_msg->set_mute(!mute);
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Mute Set::SENDING MESSAGE:audio_mute_set()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Mute Set::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Mute Set::audio_mute_set() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::MUTE_UPDATE, gResp_.flag_);
    ASSERT_EQ(!mute, gResp_.value_);

    // Set the same value again, no update is expected
    gResp_.flag_ = AMFlags::NONE;
    {
        auto mute_set_msg = send_message.mutable_audio_mute_set();
        mute_set_msg->set_mute(!mute);
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Mute Set::SENDING MESSAGE:audio_mute_set()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Mute Set::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Mute Set::audio_mute_set() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::NONE, gResp_.flag_);

    // read mute status from database after setting it.
    gResp_.flag_ = AMFlags::NONE;
    {
        auto mute_set_msg = send_message.mutable_audio_mute_set();
        mute_set_msg->set_mute(false);
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Mute Set::SENDING MESSAGE:audio_mute_set()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Mute Set::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Mute Set::audio_mute_set() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    mute = gResp_.value_;
    bool db_mute;
    config_->Read(&db_mute, kMute);
    ASSERT_EQ(mute, db_mute);

    // Valid volume values
    {
        auto volume_set_msg = send_message.mutable_audio_volume_set();
        volume_set_msg->set_value(0.5);
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Volume Set::SENDING MESSAGE:audio_volume_set()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Volume Set::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Volume Set::audio_volume_set() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::VOLUME_UPDATE, gResp_.flag_);
    double volume = gResp_.value_;
    ASSERT_EQ(0, round(volume * 100 - 50));

    //valid volume values
    gResp_.flag_ = AMFlags::NONE;
    {
        auto volume_up_msg = send_message.mutable_audio_volume_up();
        volume_up_msg->set_step(0.1);
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Volume Up::SENDING MESSAGE:audio_volume_up()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Volume Up::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Volume Up::audio_volume_up() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::VOLUME_UPDATE, gResp_.flag_);
    ASSERT_EQ(0, round(gResp_.value_ * 100 - 60));

    //valid volume values
    gResp_.flag_ = AMFlags::NONE;
    {
        auto volume_down_msg = send_message.mutable_audio_volume_down();
        volume_down_msg->set_step(0.1);
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Volume Down::SENDING MESSAGE:audio_volume_down()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Volume Down::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Volume Down::audio_volume_down() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::VOLUME_UPDATE, gResp_.flag_);
    ASSERT_EQ(0, round(gResp_.value_ * 100 - 50));

    // out of bound volume more than 100%
    gResp_.flag_ = AMFlags::NONE;
    {
        auto volume_set_msg = send_message.mutable_audio_volume_set();
        volume_set_msg->set_value(10.5);
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Volume Set::SENDING MESSAGE:audio_volume_set()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Volume Set::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Volume Set::audio_volume_set() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::VOLUME_UPDATE, gResp_.flag_);
    ASSERT_EQ(100, round(gResp_.value_ * 100));

    // Step after max: should not exceed max vol
    gResp_.flag_ = AMFlags::NONE;
    {
        auto volume_up_msg = send_message.mutable_audio_volume_up();
        volume_up_msg->set_step(0.5);
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Volume Up::SENDING MESSAGE:audio_volume_up()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Volume Up::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Volume Up::audio_volume_up() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::NONE, gResp_.flag_);

    // out of bound volume negative
    gResp_.flag_ = AMFlags::NONE;
    {
        auto volume_set_msg = send_message.mutable_audio_volume_set();
        volume_set_msg->set_value(-0.5);
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Volume Set::SENDING MESSAGE:audio_volume_set()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Volume Set::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Volume Set::audio_volume_set() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::VOLUME_UPDATE, gResp_.flag_);
    ASSERT_EQ(0, round(gResp_.value_ * 100));

    // Step down after min
    gResp_.flag_ = AMFlags::NONE;
    {
        auto volume_down_msg = send_message.mutable_audio_volume_down();
        volume_down_msg->set_step(0.5);
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Volume Down::SENDING MESSAGE:audio_volume_down()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Volume Down::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Volume Down::audio_volume_down() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::NONE, gResp_.flag_);

    // read volume from database after setting it.
    gResp_.flag_ = AMFlags::NONE;
    {
        auto volume_set_msg = send_message.mutable_audio_volume_set();
        volume_set_msg->set_value(0.4);
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Volume Set::SENDING MESSAGE:audio_volume_set()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Volume Set::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Volume Set::audio_volume_set() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::VOLUME_UPDATE, gResp_.flag_);
    volume = gResp_.value_;
    double db_volume;
    config_->Read(&db_volume, kVolume);
    ASSERT_EQ(round(volume), round(db_volume));

#ifdef WITH_SYSTEMD
    // Start Media player instance using adk-mediaplayer-lib and check if it's notified
    gResp_.flag_ = AMFlags::NONE;
    player_ = adk::MediaPlayer::Create(std::string{"am-unittest"});
    player_->SetSource("file:///usr/share/adk-mediaplayer-lib/media/Pierce_Murphy_-_05_-_Hey_Mercy.ogg");

    player_->Play();
    std::this_thread::sleep_for(std::chrono::milliseconds(5000));
    ASSERT_EQ(1, (gResp_.str_value_.length() > 0));

    // Issue pause command and check the player status
    gResp_.flag_ = AMFlags::NONE;
    {
        auto track_pause_msg = send_message.mutable_audio_track_pause();
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Track Pause::SENDING MESSAGE:audio_track_pause()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Track Pause::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Track Pause::audio_track_pause() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(adk::MediaPlayer::State::Paused, player_->GetState());

    // Issue playpause toggle command and check player status
    gResp_.flag_ = AMFlags::NONE;
    {
        auto track_play_pause_toggle_msg = send_message.mutable_audio_track_play_pause_toggle();
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Track Play Pause Toggle::SENDING MESSAGE:audio_track_play_pause_toggle()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Track Play Pause Toggle::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Track Play Pause Toggle::audio_track_play_pause_toggle() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(adk::MediaPlayer::State::Playing, player_->GetState());

    // Issue stop command and check player status
    gResp_.flag_ = AMFlags::NONE;
    {
        auto track_stop_msg = send_message.mutable_audio_track_stop();
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Track Stop::SENDING MESSAGE:audio_track_stop()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Track Stop::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Track Stop::audio_track_stop() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(adk::MediaPlayer::State::Stopped, player_->GetState());

    // Issue play command and check for the status update
    gResp_.flag_ = AMFlags::NONE;
    player_->Play();
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(0, gResp_.str_value_.compare("Playing"));

    // Issue Stop on player and check the status update
    gResp_.flag_ = AMFlags::NONE;
    player_->Stop();
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(0, gResp_.str_value_.compare("Stopped"));

    auto onNext = std::bind(std::mem_fn(&AudioManagerTest::OnNext), this);
    auto onPrevious = std::bind(std::mem_fn(&AudioManagerTest::OnPrevious), this);
    player_->SetNextCb(onNext);
    player_->SetPreviousCb(onPrevious);

    // Issue Next command and check player callback status variable
    onNext_ = false;
    gResp_.flag_ = AMFlags::NONE;
    {
        auto track_next_msg = send_message.mutable_audio_track_next();
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Track Next::SENDING MESSAGE:audio_track_next()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Track Next::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Track Next::audio_track_next() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(true, onNext_);

    // Issue Prev command and check player callback status variable
    onPrev_ = false;
    gResp_.flag_ = AMFlags::NONE;
    {
        auto track_previous_msg = send_message.mutable_audio_track_previous();
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Track Previous::SENDING MESSAGE:audio_track_previous()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Track Previous::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Track Previous::audio_track_previous() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(true, onPrev_);

    // Release the media player instance and check the current player instance
    gResp_.flag_ = AMFlags::NONE;
    player_.reset(nullptr);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(0, gResp_.str_value_.compare(""));

    //successful playback of a prompt
    gResp_.flag_ = AMFlags::NONE;
    {
        auto prompt_play_msg = send_message.mutable_audio_prompt_play();
        prompt_play_msg->set_type("tone");
        prompt_play_msg->set_name("bluetooth.pairing_success");
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Prompt Play::SENDING MESSAGE:audio_prompt_play()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Prompt Play::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Prompt Play::audio_prompt_play() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(3000));

    PromptController *pc = (PromptController *)ipc_service_->audio_manager_.GetPromptControllerObject();
    ASSERT_EQ(pc->exit_map_.at("bluetooth.pairing_success"), pass_code);

    //playback of a invalid prompt
    gResp_.flag_ = AMFlags::NONE;
    {
        auto prompt_play_msg = send_message.mutable_audio_prompt_play();
        prompt_play_msg->set_type("tone");
        prompt_play_msg->set_name("bluetooth_pairing_error");
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Prompt Play::SENDING MESSAGE:audio_prompt_play()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Prompt Play::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Prompt Play::audio_prompt_play() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    ASSERT_EQ(pc->exit_map_.at("bluetooth_pairing_error"), error_code);

    //playback of two consecutive prompts
    gResp_.flag_ = AMFlags::NONE;
    {
        auto prompt_play_msg = send_message.mutable_audio_prompt_play();
        prompt_play_msg->set_type("tone");
        prompt_play_msg->set_name("bluetooth.pairing_success");
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Prompt Play::SENDING MESSAGE:audio_prompt_play()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Prompt Play::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Prompt Play::audio_prompt_play() message not Initialised");
        }
    }
    {
        auto prompt_play_msg = send_message.mutable_audio_prompt_play();
        prompt_play_msg->set_type("tone");
        prompt_play_msg->set_name("bluetooth_pairing_fail");
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Prompt Play::SENDING MESSAGE:audio_prompt_play()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Prompt Play::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Prompt Play::audio_prompt_play() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(3000));
    ASSERT_EQ(pc->exit_map_.at("bluetooth.pairing_success"), pass_code);
    ASSERT_EQ(pc->exit_map_.at("bluetooth_pairing_fail"), pass_code);

    //invalid prompt
    {
        auto prompt_play_msg = send_message.mutable_audio_prompt_play();
        prompt_play_msg->set_type("tone");
        prompt_play_msg->set_name("bluetooth_pairing_invalid");
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG("Prompt Play::SENDING MESSAGE:audio_prompt_play()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR("Prompt Play::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR("Prompt Play::audio_prompt_play() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    ASSERT_EQ(pc->exit_map_.at("bluetooth_pairing_invalid"), invalid_code);
}
#endif
}  // namespace audiomanager
}  // namespace adk

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
