/*
 * Copyright (c) 2018-2019, The Linux Foundation. All rights reserved.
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

#include <adk/config/config.h>
#include <gtest/gtest.h>
#include "adk/log.h"
#include "adk/messages/messages.h"
#include "audio-manager.h"
#include "global-controller.h"

#define LOGTAG "AM_UNIT_TEST "

#ifdef WITH_SYSTEMD

#    include <adk/mediaplayer.h>
#    include "bt-audio.h"
#    include "bt-control.h"
#    include "device-bluetooth-handler.h"
#    include "player-controller.h"
#    include "prompt-controller.h"
#    include "effect-controller.h"
#    include "effect-controller-dap.h"

const char *MPRIS_PLAYER_PROP_CHANGED =
    "type='signal', sender='org.mpris', path='/org/mpris/MediaPlayer2',"
    "interface='org.freedesktop.DBus.Properties',member='PropertiesChanged'";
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
    MIC_MUTE_UPDATE,
    EQUALIZER_PRESET_UPDATED,
    REVERB_PRESET_UPDATED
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
        ADK_LOG_INFO(LOGTAG "inside stop\n");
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
        ADK_LOG_DEBUG(LOGTAG "Mute update with: %d\n", mute);

        gResp_.flag_ = AMFlags::MUTE_UPDATE;
        gResp_.value_ = mute;
    }

    void HandleAudioVolumeUpdated(const AdkMessage &command) {
        double volume = command.audio_volume_updated().volume();

        ADK_LOG_DEBUG(LOGTAG "Volume update with: %lf\n", volume);

        gResp_.flag_ = AMFlags::VOLUME_UPDATE;
        gResp_.value_ = volume;
    }

    void HandleAudioPlayerUpdated(const AdkMessage &command) {
        std::string player_name = command.audio_player_updated().player_name();
        ADK_LOG_DEBUG(LOGTAG "player update with: %s\n", player_name.c_str());

        gResp_.flag_ = AMFlags::PLAYER_UPDATED;
        gResp_.str_value_ = player_name;
    }

    void HandleAudioPlayerStateUpdate(const AdkMessage &command) {
        std::string player_status = command.audio_player_status_update().status();
        ADK_LOG_DEBUG(LOGTAG "player status update with: %s\n", player_status.c_str());

      gResp_.flag_ = AMFlags::PLAYER_STATUS_UPDATED;
      gResp_.str_value_ = player_status;
    }
    void HandleAudioEqualizerPresetUpdated(const AdkMessage &command) {
        int32_t preset = command.audio_equalizer_preset_updated().preset();
        ADK_LOG_DEBUG("Equalzer Preset update with: %d\n", preset);

        gResp_.flag_ = AMFlags::EQUALIZER_PRESET_UPDATED;
        gResp_.value_ = preset;
    }
    void HandleAudioReverbPresetUpdated(const AdkMessage &command) {
        int32_t preset = command.audio_reverb_preset_updated().preset();
        ADK_LOG_DEBUG("Reverb Preset update with: %d\n", preset);

        gResp_.flag_ = AMFlags::REVERB_PRESET_UPDATED;
        gResp_.value_ = preset;
    }
    void HandleAudioMicMuteUpdated(const AdkMessage &command) {
        bool mic_mute = command.audio_mic_mute_updated().mute();
        ADK_LOG_DEBUG(LOGTAG "Mute update with: %d\n", mic_mute);

        gResp_.flag_ = AMFlags::MIC_MUTE_UPDATE;
        gResp_.value_ = mic_mute;
    }
  
    virtual bool StartSignalListeners() {
      audio_manager_.AddMessageListener(
          AdkMessage::kAudioMuteUpdated,
          std::bind(&MockAudioManagerService::HandleAudioMuteUpdated, this,
                    _1));
      audio_manager_.AddMessageListener(
          AdkMessage::kAudioVolumeUpdated,
          std::bind(&MockAudioManagerService::HandleAudioVolumeUpdated, this,
                    _1));
      audio_manager_.AddMessageListener(
          AdkMessage::kAudioPlayerUpdated,
          std::bind(&MockAudioManagerService::HandleAudioPlayerUpdated, this,
                    _1));
      audio_manager_.AddMessageListener(
          AdkMessage::kAudioPlayerStatusUpdate,
          std::bind(&MockAudioManagerService::HandleAudioPlayerStateUpdate,
                    this, _1));
      audio_manager_.AddMessageListener(
          AdkMessage::kAudioEqualizerPresetUpdated,
          std::bind(&MockAudioManagerService::HandleAudioEqualizerPresetUpdated,
                    this, _1));
      audio_manager_.AddMessageListener(
          AdkMessage::kAudioReverbPresetUpdated,
          std::bind(&MockAudioManagerService::HandleAudioReverbPresetUpdated,
                    this, _1));
      audio_manager_.AddMessageListener(
          AdkMessage::kAudioMicMuteUpdated,
          std::bind(&MockAudioManagerService::HandleAudioMicMuteUpdated, this,
                    _1));
      return true;
    }

    bool running_;

 public:
    typedef std::shared_ptr<MockAudioManagerService> Ptr;
};

static const char *state_enum_to_string(adk::MediaPlayer::State state) {
    switch (state) {
        case adk::MediaPlayer::State::Playing:
            return "Playing";

        case adk::MediaPlayer::State::Paused:
            return "Paused";

        case adk::MediaPlayer::State::Stopped:
            return "Stopped";
    }
}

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
        /*
#ifdef WITH_SYSTEMD
        if (sd_bus_open_system(&sys_bus_) < 0) {
            ADK_LOG_ERROR(LOGTAG "System Bus is not Initialised: %s\n", strerror(errno));
        }

        dbus_thread_ = std::move(
            std::thread(&AudioManagerTest::ProcessRequest, this));
#endif
*/
    }

    virtual void TearDown() {
        /*
#ifdef WITH_SYSTEMD
        eventfd_write(stop_fd_, 1ULL);
        stop_fd_ = -1;
        if (dbus_thread_.joinable())
            dbus_thread_.join();
        sd_bus_flush_close_unref(sys_bus_);
#endif
*/
    }

#ifdef WITH_SYSTEMD
    void OnNext(void) {
        onNext_ = true;
    }

    void OnPrevious(void) {
        onPrev_ = true;
    }

    void OnLoopModeChanged(adk::MediaPlayer::LoopMode mode) {
        ADK_LOG_INFO(LOGTAG "OnLoopModeChanged");
        loop_mode_ = mode;
    }

    void OnShuffleStatusChanged(bool status) {
        ADK_LOG_INFO(LOGTAG "OnShuffleStatusChanged");
        shuffleStatus_ = status;
    }

    void PrintMetadata(std::map<MediaPlayer::Tag, std::string> meta1) {
        std::cout << "PrintMetadata" << std::endl
                  << "Album:" << meta1[MediaPlayer::Tag::Album] << std::endl
                  << "Artist:" << meta1[MediaPlayer::Tag::Artist] << std::endl
                  << "AudioBitrate:" << meta1[MediaPlayer::Tag::AudioBitrate] << std::endl
                  << "CoverArt:" << meta1[MediaPlayer::Tag::CoverArt] << std::endl
                  << "Duration:" << meta1[MediaPlayer::Tag::Duration] << std::endl
                  << "Genre:" << meta1[MediaPlayer::Tag::Genre] << std::endl
                  << "Title:" << meta1[MediaPlayer::Tag::Title] << std::endl
                  << "Url:" << meta1[MediaPlayer::Tag::Url] << std::endl
                  << std::endl;
    }

    bool IsMetadataEqual(std::map<MediaPlayer::Tag, std::string> meta1, std::map<MediaPlayer::Tag, std::string> meta2) {
        if (meta1[MediaPlayer::Tag::Album].compare(meta2[MediaPlayer::Tag::Album]) != 0
            || meta1[MediaPlayer::Tag::Artist].compare(meta2[MediaPlayer::Tag::Artist]) != 0
            || meta1[MediaPlayer::Tag::Genre].compare(meta2[MediaPlayer::Tag::Genre]) != 0
            || meta1[MediaPlayer::Tag::Title].compare(meta2[MediaPlayer::Tag::Title]) != 0
            || meta1[MediaPlayer::Tag::Duration].compare(meta2[MediaPlayer::Tag::Duration]) != 0) {
            return false;
        } else {
            return true;
        }
    }

    /*void ProcessRequest() {
        ADK_LOG_DEBUG(LOGTAG "%s", __func__);

        struct pollfd fds_[2];

        stop_fd_ = eventfd(0, 0);

        if (stop_fd_ == -1) {
            ADK_LOG_ERROR(LOGTAG "Stop eventfd creation failed: %s",
                strerror(errno));
        }

        ADK_LOG_DEBUG(LOGTAG "Stopfd created: %d", stop_fd_);

        fds_[0].fd = stop_fd_;
        fds_[0].events = POLLIN;

        fds_[1].fd = sd_bus_get_fd(sys_bus_);
        fds_[1].events = POLLIN;

        for (;;) {
            //Process requests
            int r = sd_bus_process(sys_bus_, NULL);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to process system bus: %s\n",
                    strerror(-r));
            }

            //We processed a request, try to process another one, right-away
            if (r > 0) {
                continue;
            }

            //Wait for the next request to process
            poll(fds_, 2, -1);
            if (fds_[0].revents & POLLIN) {
                ADK_LOG_DEBUG(LOGTAG "Stop triggered, exiting process system bus");
                break;
            }
        }
    }*/
#endif

    void NoneEventHandler(std::shared_ptr<adk::audiomanager::EventMsg> msg) {
        none_handler_ = true;
    }

    void NoneEventHandler1(std::shared_ptr<adk::audiomanager::EventMsg> msg) {
        none_handler_1_ = true;
    }

    bool none_handler_ = false, none_handler_1_ = false;

    MockAudioManagerService::Ptr ipc_service_;

#ifdef WITH_SYSTEMD
    std::unique_ptr<adk::MediaPlayer> player_;
    std::unique_ptr<adk::config::Config> config_;
    bool onNext_ = false, onPrev_ = false;

    sd_bus *sys_bus_ = NULL;
    volatile int stop_fd_;
    std::thread dbus_thread_;
    adk::MediaPlayer::LoopMode loop_mode_;
    bool shuffleStatus_;
#endif
};

TEST_F(AudioManagerTest, RunUnitTests) {
    AdkMessage send_message;

    gResp_.flag_ = AMFlags::NONE;
    {
        auto none_event_handler = std::bind(std::mem_fn(&AudioManagerTest::NoneEventHandler), this, std::placeholders::_1);
        auto none_event_handler_1 = std::bind(std::mem_fn(&AudioManagerTest::NoneEventHandler1), this, std::placeholders::_1);
        int none_event_key = ipc_service_->audio_manager_.RegisterEvent(IAudioManager::Event::None, none_event_handler);
        int none_event_key_1 = ipc_service_->audio_manager_.RegisterEvent(IAudioManager::Event::None, none_event_handler_1);

        ipc_service_->audio_manager_.PostEvent(adk::audiomanager::IAudioManager::Event::None, NULL);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        ipc_service_->audio_manager_.UnRegisterEvent(none_event_key);
        ipc_service_->audio_manager_.UnRegisterEvent(none_event_key_1);
    }
    EXPECT_TRUE(none_handler_1_);
    EXPECT_TRUE(none_handler_);
    none_handler_ = false;
    none_handler_1_ = false;

    {
        auto none_event_handler = std::bind(std::mem_fn(&AudioManagerTest::NoneEventHandler), this, std::placeholders::_1);
        int none_event_key = ipc_service_->audio_manager_.RegisterEvent(IAudioManager::Event::None, none_event_handler);

        ipc_service_->audio_manager_.UnRegisterEvent(none_event_key);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_FALSE(none_handler_);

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
            ADK_LOG_DEBUG(LOGTAG "Mute Toggle::SENDING MESSAGE:audio_mic_mute_toggle()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Mute Toggle::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Mic Mute Toggle::audio_mic_mute_toggle() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Mic Mute Set::SENDING MESSAGE:audio_mic_mute_set()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Mic Mute Set::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Mic Mute Set::audio_mic_mute_set() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Mic Mute Set::SENDING MESSAGE:audio_mic_mute_set()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Mic Mute Set::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Mic Mute Set::audio_mic_mute_set() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::NONE, gResp_.flag_);

    gResp_.flag_ = AMFlags::NONE;
    {
        auto mute_toggle_msg = send_message.mutable_audio_mute_toggle();
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG(LOGTAG "Mute Toggle::SENDING MESSAGE:audio_mute_toggle()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Mute Toggle::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Mute Toggle::audio_mute_toggle() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Mute Set::SENDING MESSAGE:audio_mute_set()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Mute Set::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Mute Set::audio_mute_set() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Mute Set::SENDING MESSAGE:audio_mute_set()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Mute Set::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Mute Set::audio_mute_set() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Mute Set::SENDING MESSAGE:audio_mute_set()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Mute Set::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Mute Set::audio_mute_set() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Volume Set::SENDING MESSAGE:audio_volume_set()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Volume Set::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Volume Set::audio_volume_set() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Volume Up::SENDING MESSAGE:audio_volume_up()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Volume Up::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Volume Up::audio_volume_up() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Volume Down::SENDING MESSAGE:audio_volume_down()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Volume Down::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Volume Down::audio_volume_down() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Volume Set::SENDING MESSAGE:audio_volume_set()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Volume Set::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Volume Set::audio_volume_set() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Volume Up::SENDING MESSAGE:audio_volume_up()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Volume Up::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Volume Up::audio_volume_up() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Volume Set::SENDING MESSAGE:audio_volume_set()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Volume Set::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Volume Set::audio_volume_set() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Volume Down::SENDING MESSAGE:audio_volume_down()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Volume Down::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Volume Down::audio_volume_down() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Volume Set::SENDING MESSAGE:audio_volume_set()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Volume Set::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Volume Set::audio_volume_set() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Track Pause::SENDING MESSAGE:audio_track_pause()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Track Pause::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Track Pause::audio_track_pause() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Track Play Pause Toggle::SENDING MESSAGE:audio_track_play_pause_toggle()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Track Play Pause Toggle::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Track Play Pause Toggle::audio_track_play_pause_toggle() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Track Stop::SENDING MESSAGE:audio_track_stop()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Track Stop::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Track Stop::audio_track_stop() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Track Next::SENDING MESSAGE:audio_track_next()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Track Next::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Track Next::audio_track_next() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Track Previous::SENDING MESSAGE:audio_track_previous()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Track Previous::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Track Previous::audio_track_previous() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Prompt Play::SENDING MESSAGE:audio_prompt_play()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Prompt Play::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Prompt Play::audio_prompt_play() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Prompt Play::SENDING MESSAGE:audio_prompt_play()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Prompt Play::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Prompt Play::audio_prompt_play() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Prompt Play::SENDING MESSAGE:audio_prompt_play()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Prompt Play::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Prompt Play::audio_prompt_play() message not Initialised");
        }
    }
    {
        auto prompt_play_msg = send_message.mutable_audio_prompt_play();
        prompt_play_msg->set_type("tone");
        prompt_play_msg->set_name("bluetooth_pairing_fail");
        //  Creation of mutable object initializes the AdkMessage obejct
        if (send_message.IsInitialized()) {
            ADK_LOG_DEBUG(LOGTAG "Prompt Play::SENDING MESSAGE:audio_prompt_play()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Prompt Play::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Prompt Play::audio_prompt_play() message not Initialised");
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
            ADK_LOG_DEBUG(LOGTAG "Prompt Play::SENDING MESSAGE:audio_prompt_play()");
            if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
                ADK_LOG_ERROR(LOGTAG "Prompt Play::ERROR: FAILED TO SEND MESSAGE");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG "Prompt Play::audio_prompt_play() message not Initialised");
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    ASSERT_EQ(pc->exit_map_.at("bluetooth_pairing_invalid"), invalid_code);
#endif
}

#ifdef WITH_SYSTEMD
TEST_F(AudioManagerTest, AvrcpControllerTest) {
    auto bt_handler = (BluetoothHandler *)ipc_service_->audio_manager_.GetBluetoothHandlerObject();
    auto player = (adk::MediaPlayer *)(bt_handler->GetBtControlObject()->GetPlayerObject());
    pid_t pid;

    std::cout << "AvrcpControllerTest" << std::endl;

    if (adk::MediaPlayer::State::Playing == player->GetState()) {
        std::cout << "Pause the player first........" << std::endl;
        pid = fork();
        if (pid == -1) {
            std::cout << "can't fork, error occured" << std::endl;
            exit(EXIT_FAILURE);
        } else if (pid == 0) {
            // pid == 0 means child process created
            // getpid() returns process id of calling process
            std::cout << "child process send pause " << getpid() << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(1));

            //sudo dbus-send --session --type=method_call --dest=org.mpris.MediaPlayer2.am_a2dp_sink /org/mpris/MediaPlayer2 org.mpris.MediaPlayer2.Player.Play
            execl("/usr/bin/dbus-send", "dbus-send", "--session", "--print-reply", "--type=method_call",
                "--dest=org.mpris.MediaPlayer2.am_a2dp_sink", "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player.Pause", NULL);
            exit(EXIT_SUCCESS);
        }
        std::cout << "wait for playback status property update.." << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(3));
        std::cout << "Playback State:" << state_enum_to_string(player->GetState()) << std::endl;
    }

    //Test play
    std::cout << "testing play........" << std::endl;
    pid = fork();
    if (pid == -1) {
        std::cout << "can't fork, error occured" << std::endl;
        exit(EXIT_FAILURE);
    } else if (pid == 0) {
        // pid == 0 means child process created
        // getpid() returns process id of calling process
        std::cout << "child process send play " << getpid() << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));

        //sudo dbus-send --session --type=method_call --dest=org.mpris.MediaPlayer2.am_a2dp_sink /org/mpris/MediaPlayer2 org.mpris.MediaPlayer2.Player.Play
        execl("/usr/bin/dbus-send", "dbus-send", "--session", "--print-reply", "--type=method_call",
            "--dest=org.mpris.MediaPlayer2.am_a2dp_sink", "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player.Play", NULL);
        exit(EXIT_SUCCESS);
    }
    std::cout << "wait for playback status property update.." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    std::cout << "Playback State:" << state_enum_to_string(player->GetState()) << std::endl;
    ASSERT_EQ(adk::MediaPlayer::State::Playing, player->GetState());

    //Test Pause
    std::cout << "testing pause........" << std::endl;
    pid = fork();
    if (pid == -1) {
        std::cout << "can't fork, error occured" << std::endl;
        exit(EXIT_FAILURE);
    } else if (pid == 0) {
        std::cout << "child process send pause " << getpid() << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        execl("/usr/bin/dbus-send", "dbus-send", "--session", "--print-reply", "--type=method_call",
            "--dest=org.mpris.MediaPlayer2.am_a2dp_sink", "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player.Pause", NULL);
        exit(0);
    }
    std::cout << "wait for playback status property update.." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    std::cout << "Playback State:" << state_enum_to_string(player->GetState()) << std::endl;
    ASSERT_EQ(MediaPlayer::State::Paused, player->GetState());

    //Test Stop
    std::cout << "testing stop........" << std::endl;
    pid = fork();
    if (pid == -1) {
        std::cout << "can't fork, error occured" << std::endl;
        exit(EXIT_FAILURE);
    } else if (pid == 0) {
        std::cout << "child process send play first before sending stop " << getpid() << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        execl("/usr/bin/dbus-send", "dbus-send", "--session", "--print-reply", "--type=method_call",
            "--dest=org.mpris.MediaPlayer2.am_a2dp_sink", "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player.Play", NULL);
        exit(EXIT_SUCCESS);
    }
    std::cout << "wait for playback status property update.." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    std::cout << "Playback State:" << state_enum_to_string(player->GetState()) << std::endl;
    ASSERT_EQ(adk::MediaPlayer::State::Playing, player->GetState());

    pid = fork();
    if (pid == -1) {
        std::cout << "can't fork, error occured" << std::endl;
        exit(EXIT_FAILURE);
    } else if (pid == 0) {
        // pid == 0 means child process created
        // getpid() returns process id of calling process
        std::cout << "child process send stop " << getpid() << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));

        execl("/usr/bin/dbus-send", "dbus-send", "--session", "--print-reply", "--type=method_call",
            "--dest=org.mpris.MediaPlayer2.am_a2dp_sink", "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player.Stop", NULL);
        exit(EXIT_SUCCESS);
    }
    std::cout << "wait for playback status property update.." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    std::cout << "Playback State:" << state_enum_to_string(player->GetState()) << std::endl;
    ASSERT_NE(adk::MediaPlayer::State::Playing, player->GetState());

    //Test PlayPause
    std::cout << "testing PlayPause........" << std::endl;
    auto state = player->GetState();
    pid = fork();
    if (pid == -1) {
        std::cout << "can't fork, error occured" << std::endl;
        exit(EXIT_FAILURE);
    } else if (pid == 0) {
        std::cout << "child process send PlayPause " << getpid() << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        execl("/usr/bin/dbus-send", "dbus-send", "--session", "--print-reply", "--type=method_call",
            "--dest=org.mpris.MediaPlayer2.am_a2dp_sink", "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player.PlayPause", NULL);
        exit(EXIT_SUCCESS);
    }
    std::cout << "wait for playback status property update.." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    std::cout << "Playback State:" << state_enum_to_string(player->GetState()) << std::endl;
    ASSERT_NE(state, player->GetState());

    state = player->GetState();
    pid = fork();
    if (pid == -1) {
        std::cout << "can't fork, error occured" << std::endl;
        exit(EXIT_FAILURE);
    } else if (pid == 0) {
        std::cout << "child process send PlayPause " << getpid() << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));

        execl("/usr/bin/dbus-send", "dbus-send", "--session", "--print-reply", "--type=method_call",
            "--dest=org.mpris.MediaPlayer2.am_a2dp_sink", "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player.PlayPause", NULL);
        exit(EXIT_SUCCESS);
    }
    std::cout << "wait for playback status property update.." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    std::cout << "Playback State:" << state_enum_to_string(player->GetState()) << std::endl;
    ASSERT_NE(state, player->GetState());

    //Test Next
    std::cout << "testing next........" << std::endl;
    auto metadata_current = player->GetMetadata();
    PrintMetadata(metadata_current);
    pid = fork();
    if (pid == -1) {
        std::cout << "can't fork, error occured" << std::endl;
        exit(EXIT_FAILURE);
    } else if (pid == 0) {
        std::cout << "child process send Next " << getpid() << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        execl("/usr/bin/dbus-send", "dbus-send", "--session", "--print-reply", "--type=method_call",
            "--dest=org.mpris.MediaPlayer2.am_a2dp_sink", "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player.Next", NULL);
        exit(EXIT_SUCCESS);
    }
    std::cout << "wait for metadata update.." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    auto metadata_new = player->GetMetadata();
    PrintMetadata(metadata_new);
    ASSERT_FALSE(IsMetadataEqual(metadata_current, metadata_new));

    //Test Previous
    std::cout << "testing Previous........" << std::endl;
    metadata_current = player->GetMetadata();
    pid = fork();
    if (pid == -1) {
        std::cout << "can't fork, error occured" << std::endl;
        exit(EXIT_FAILURE);
    } else if (pid == 0) {
        std::cout << "child process send Previous " << getpid() << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        execl("/usr/bin/dbus-send", "dbus-send", "--session", "--print-reply", "--type=method_call",
            "--dest=org.mpris.MediaPlayer2.am_a2dp_sink", "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player.Previous", NULL);
        exit(EXIT_SUCCESS);
    }
    std::cout << "wait for metadata update.." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    metadata_new = player->GetMetadata();
    PrintMetadata(metadata_new);
    ASSERT_FALSE(IsMetadataEqual(metadata_current, metadata_new));
}

TEST_F(AudioManagerTest, AvrcpTargetTest_PlaybackControl) {
    pid_t pid;

    std::cout << "AvrcpTargetTest_PlaybackControl" << std::endl;

    gResp_.flag_ = AMFlags::NONE;
    gResp_.str_value_ = "";

    player_ = adk::MediaPlayer::Create(std::string{"am-avrcptg-pbctrl-test"});
    player_->SetSource("file:///usr/share/adk-mediaplayer-lib/media/EaglesHotelCalifornia.mp3");

    player_->Play();

    std::this_thread::sleep_for(std::chrono::milliseconds(3000));

    std::cout << "Player Status:" << gResp_.str_value_ << std::endl;
    if (0 == gResp_.str_value_.compare("Playing")) {
        std::cout << "Pause the player first........" << std::endl;
        pid = fork();
        if (pid == -1) {
            std::cout << "can't fork, error occurred" << std::endl;
            exit(EXIT_FAILURE);
        } else if (pid == 0) {
            // pid == 0 means child process created
            // getpid() returns process id of calling process
            std::cout << "child process send pause " << getpid() << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(1));

            //sudo dbus-send --session --type=method_call --dest=org.mpris.MediaPlayer2.btplayerproxy /org/mpris/MediaPlayer2 org.mpris.MediaPlayer2.Player.Play
            execl("/usr/bin/dbus-send", "dbus-send", "--system", "--print-reply", "--type=method_call",
                "--dest=org.mpris.MediaPlayer2.btplayerproxy", "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player.Pause", NULL);
            exit(EXIT_SUCCESS);
        }
        std::cout << "wait for playback status property update.." << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(3));
        ASSERT_STREQ("Paused", gResp_.str_value_.c_str());
    }

    //Test play
    std::cout << "testing play........" << std::endl;
    pid = fork();
    if (pid == -1) {
        std::cout << "can't fork, error occurred" << std::endl;
        exit(EXIT_FAILURE);
    } else if (pid == 0) {
        // pid == 0 means child process created
        // getpid() returns process id of calling process
        std::cout << "child process send play " << getpid() << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));

        //sudo dbus-send --system --type=method_call --dest=org.mpris /org/mpris/MediaPlayer2 org.mpris.MediaPlayer2.Player.Play
        execl("/usr/bin/dbus-send", "dbus-send", "--system", "--print-reply", "--type=method_call",
            "--dest=org.mpris.MediaPlayer2.btplayerproxy", "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player.Play", NULL);
        exit(EXIT_SUCCESS);
    }
    std::cout << "wait for playback status property update.." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    std::cout << "Playback State:" << gResp_.str_value_ << std::endl;
    ASSERT_STREQ("Playing", gResp_.str_value_.c_str());

    //Test Pause
    std::cout << "testing pause........" << std::endl;
    pid = fork();
    if (pid == -1) {
        std::cout << "can't fork, error occurred" << std::endl;
        exit(EXIT_FAILURE);
    } else if (pid == 0) {
        std::cout << "child process send pause " << getpid() << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        execl("/usr/bin/dbus-send", "dbus-send", "--system", "--print-reply", "--type=method_call",
            "--dest=org.mpris.MediaPlayer2.btplayerproxy", "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player.Pause", NULL);
        exit(0);
    }
    std::cout << "wait for playback status property update.." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    std::cout << "Playback State:" << gResp_.str_value_ << std::endl;
    ASSERT_STREQ("Paused", gResp_.str_value_.c_str());

    //Test Stop
    std::cout << "testing stop........" << std::endl;
    pid = fork();
    if (pid == -1) {
        std::cout << "can't fork, error occurred" << std::endl;
        exit(EXIT_FAILURE);
    } else if (pid == 0) {
        std::cout << "child process send play first before sending stop " << getpid() << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        execl("/usr/bin/dbus-send", "dbus-send", "--system", "--print-reply", "--type=method_call",
            "--dest=org.mpris.MediaPlayer2.btplayerproxy", "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player.Play", NULL);
        exit(EXIT_SUCCESS);
    }
    std::cout << "wait for playback status property update.." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    std::cout << "Playback State:" << gResp_.str_value_ << std::endl;
    ASSERT_STREQ("Playing", gResp_.str_value_.c_str());

    pid = fork();
    if (pid == -1) {
        std::cout << "can't fork, error occurred" << std::endl;
        exit(EXIT_FAILURE);
    } else if (pid == 0) {
        // pid == 0 means child process created
        // getpid() returns process id of calling process
        std::cout << "child process send stop " << getpid() << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));

        execl("/usr/bin/dbus-send", "dbus-send", "--system", "--print-reply", "--type=method_call",
            "--dest=org.mpris.MediaPlayer2.btplayerproxy", "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player.Stop", NULL);
        exit(EXIT_SUCCESS);
    }
    std::cout << "wait for playback status property update.." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    std::cout << "Playback State:" << gResp_.str_value_ << std::endl;
    ASSERT_STREQ("Stopped", gResp_.str_value_.c_str());

    //Test PlayPause
    std::cout << "testing PlayPause........" << std::endl;
    auto state = gResp_.str_value_;
    pid = fork();
    if (pid == -1) {
        std::cout << "can't fork, error occurred" << std::endl;
        exit(EXIT_FAILURE);
    } else if (pid == 0) {
        std::cout << "child process send PlayPause " << getpid() << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        execl("/usr/bin/dbus-send", "dbus-send", "--system", "--print-reply", "--type=method_call",
            "--dest=org.mpris.MediaPlayer2.btplayerproxy", "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player.PlayPause", NULL);
        exit(EXIT_SUCCESS);
    }
    std::cout << "wait for playback status property update.." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    std::cout << "Playback State:" << gResp_.str_value_ << std::endl;
    ASSERT_STRNE(state.c_str(), gResp_.str_value_.c_str());

    state = gResp_.str_value_;
    pid = fork();
    if (pid == -1) {
        std::cout << "can't fork, error occurred" << std::endl;
        exit(EXIT_FAILURE);
    } else if (pid == 0) {
        std::cout << "child process send PlayPause " << getpid() << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));

        execl("/usr/bin/dbus-send", "dbus-send", "--system", "--print-reply", "--type=method_call",
            "--dest=org.mpris.MediaPlayer2.btplayerproxy", "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player.PlayPause", NULL);
        exit(EXIT_SUCCESS);
    }
    std::cout << "wait for playback status property update.." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    std::cout << "Playback State:" << gResp_.str_value_ << std::endl;
    ASSERT_STRNE(state.c_str(), gResp_.str_value_.c_str());

    //Test Next
    auto onNext = std::bind(std::mem_fn(&AudioManagerTest::OnNext), this);
    auto onPrevious = std::bind(std::mem_fn(&AudioManagerTest::OnPrevious), this);
    player_->SetNextCb(onNext);
    player_->SetPreviousCb(onPrevious);
    std::cout << "testing next........" << std::endl;
    onNext_ = false;
    pid = fork();
    if (pid == -1) {
        std::cout << "can't fork, error occurred" << std::endl;
        exit(EXIT_FAILURE);
    } else if (pid == 0) {
        std::cout << "child process send Next " << getpid() << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        execl("/usr/bin/dbus-send", "dbus-send", "--system", "--print-reply", "--type=method_call",
            "--dest=org.mpris.MediaPlayer2.btplayerproxy", "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player.Next", NULL);
        exit(EXIT_SUCCESS);
    }
    std::cout << "wait for metadata update.." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    ASSERT_EQ(true, onNext_);

    //Test Previous
    std::cout << "testing Previous........" << std::endl;
    onPrev_ = false;
    pid = fork();
    if (pid == -1) {
        std::cout << "can't fork, error occurred" << std::endl;
        exit(EXIT_FAILURE);
    } else if (pid == 0) {
        std::cout << "child process send Previous " << getpid() << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        execl("/usr/bin/dbus-send", "dbus-send", "--system", "--print-reply", "--type=method_call",
            "--dest=org.mpris.MediaPlayer2.btplayerproxy", "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player.Previous", NULL);
        exit(EXIT_SUCCESS);
    }
    std::cout << "wait for metadata update.." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    ASSERT_EQ(true, onPrev_);
}

TEST_F(AudioManagerTest, AvrcpTargetTest_PropertiesControl) {
    pid_t pid;

    std::cout << "AvrcpTargetTest_PropertiesControl" << std::endl;

    gResp_.str_value_ = "";
    auto player_ = adk::MediaPlayer::Create(std::string{"am-avrcptg-prop-test"});
    player_->SetSource("file:///usr/share/adk-mediaplayer-lib/media/EaglesHotelCalifornia.mp3");

    player_->Play();

    std::this_thread::sleep_for(std::chrono::milliseconds(3000));

    auto onLoopModeChanged = std::bind(std::mem_fn(&AudioManagerTest::OnLoopModeChanged), this, _1);
    player_->SetLoopModeChangeCb(onLoopModeChanged);

    adk::MediaPlayer::LoopMode loop_mode = player_->GetLoopMode();
    auto initial_loop_mode = loop_mode;

    std::cout << "LoopMode:" << static_cast<std::underlying_type<adk::MediaPlayer::LoopMode>::type>(loop_mode) << std::endl;

    while (true) {
        switch (loop_mode) {
            case adk::MediaPlayer::LoopMode::None: {
                std::cout << "Test LoopStatus.Set(Track)" << std::endl;
                pid = fork();
                if (pid == -1) {
                    std::cout << "can't fork, error occurred" << std::endl;
                    exit(EXIT_FAILURE);
                } else if (pid == 0) {
                    // pid == 0 means child process created
                    // getpid() returns process id of calling process
                    std::cout << "child process set loopstatus : Track " << std::endl;
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                    //                    sd_bus_error error = SD_BUS_ERROR_NULL;
                    //                    std::this_thread::sleep_for(std::chrono::seconds(2));
                    //                    int r = sd_bus_call_method(sys_bus_, "org.mpris.MediaPlayer2.btplayerproxy", "/org/mpris/MediaPlayer2",
                    //                        "org.freedesktop.DBus.Properties", "Set", &error, NULL, "ssv",
                    //                        "org.mpris.MediaPlayer2.Player", "LoopStatus", "s", "Track");
                    //                    if (r < 0) {
                    //                        ADK_LOG_ERROR(LOGTAG "Failed to issue LoopStatus set method call %s\n", error.message);
                    //                    }
                    //                    std::cout << "exit child process " << std::endl;
                    execl("/usr/bin/dbus-send", "dbus-send", "--system", "--print-reply", "--type=method_call",
                        "--dest=org.mpris.MediaPlayer2.btplayerproxy", "/org/mpris/MediaPlayer2", "org.freedesktop.DBus.Properties.Set",
                        "string:org.mpris.MediaPlayer2.Player", "string:LoopStatus", "variant:string:Track", NULL);
                    exit(EXIT_SUCCESS);
                }
                std::cout << "wait for LoopStatus callback.." << std::endl;
                std::this_thread::sleep_for(std::chrono::seconds(3));
                ASSERT_EQ(adk::MediaPlayer::LoopMode::Track, loop_mode_);
            } break;

            case adk::MediaPlayer::LoopMode::Track: {
                std::cout << "Test LoopStatus.Set(Playlist)" << std::endl;
                pid = fork();
                if (pid == -1) {
                    std::cout << "can't fork, error occurred" << std::endl;
                    exit(EXIT_FAILURE);
                } else if (pid == 0) {
                    // pid == 0 means child process created
                    // getpid() returns process id of calling process
                    std::cout << "child process set loopstatus : Playlist " << std::endl;
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                    //                    sd_bus_error error = SD_BUS_ERROR_NULL;
                    //                    int r = sd_bus_call_method(sys_bus_, "org.mpris.MediaPlayer2.btplayerproxy", "/org/mpris/MediaPlayer2",
                    //                        "org.freedesktop.DBus.Properties", "Set", &error, NULL, "ssv",
                    //                        "org.mpris.MediaPlayer2.Player", "LoopStatus", "s", "Playlist");
                    //                    if (r < 0) {
                    //                        ADK_LOG_ERROR(LOGTAG "Failed to issue LoopStatus set method call %s\n", error.message);
                    //                    }
                    //                    std::cout << "exit child process " << std::endl;
                    execl("/usr/bin/dbus-send", "dbus-send", "--system", "--print-reply", "--type=method_call",
                        "--dest=org.mpris.MediaPlayer2.btplayerproxy", "/org/mpris/MediaPlayer2", "org.freedesktop.DBus.Properties.Set",
                        "string:org.mpris.MediaPlayer2.Player", "string:LoopStatus", "variant:string:Playlist", NULL);
                    exit(EXIT_SUCCESS);
                }
                std::cout << "wait for loopstatus callback.." << std::endl;
                std::this_thread::sleep_for(std::chrono::seconds(3));
                ASSERT_EQ(adk::MediaPlayer::LoopMode::Playlist, loop_mode_);
            } break;
            case adk::MediaPlayer::LoopMode::Playlist: {
                std::cout << "Test LoopStatus.Set(None)" << std::endl;
                pid = fork();
                if (pid == -1) {
                    std::cout << "can't fork, error occurred" << std::endl;
                    exit(EXIT_FAILURE);
                } else if (pid == 0) {
                    // pid == 0 means child process created
                    // getpid() returns process id of calling process
                    std::cout << "child process set loopstatus : None " << getpid() << std::endl;
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                    //                    sd_bus_error error = SD_BUS_ERROR_NULL;
                    //                    int r = sd_bus_call_method(sys_bus_, "org.mpris.MediaPlayer2.btplayerproxy", "/org/mpris/MediaPlayer2",
                    //                        "org.freedesktop.DBus.Properties", "Set", &error, NULL, "ssv",
                    //                        "org.mpris.MediaPlayer2.Player", "LoopStatus", "s", "None");
                    //                    if (r < 0) {
                    //                        ADK_LOG_ERROR(LOGTAG "Failed to issue LoopStatus set method call %s\n", error.message);
                    //                    }
                    //                    std::cout << "exit child process " << std::endl;
                    execl("/usr/bin/dbus-send", "dbus-send", "--system", "--print-reply", "--type=method_call",
                        "--dest=org.mpris.MediaPlayer2.btplayerproxy", "/org/mpris/MediaPlayer2", "org.freedesktop.DBus.Properties.Set",
                        "string:org.mpris.MediaPlayer2.Player", "string:LoopStatus", "variant:string:None", NULL);
                    exit(EXIT_SUCCESS);
                }
                std::cout << "wait for loopstatus callback.." << std::endl;
                std::this_thread::sleep_for(std::chrono::seconds(3));
                ASSERT_EQ(adk::MediaPlayer::LoopMode::None, loop_mode_);
            } break;
        }
        if (initial_loop_mode == loop_mode_)
            break;

        loop_mode = player_->GetLoopMode();
    }

    auto onShuffleStatusChanged = std::bind(std::mem_fn(&AudioManagerTest::OnShuffleStatusChanged), this, _1);
    player_->SetShuffleStatusChangeCb(onShuffleStatusChanged);

    auto shuffleStatus = player_->GetShuffleStatus();
    auto initialShuffleStatus = shuffleStatus;

    while (true) {
        if (shuffleStatus) {
            std::cout << "Test Shuffle.Set(false)" << std::endl;
            pid = fork();
            if (pid == -1) {
                std::cout << "can't fork, error occurred" << std::endl;
                exit(EXIT_FAILURE);
            } else if (pid == 0) {
                // pid == 0 means child process created
                // getpid() returns process id of calling process
                std::cout << "child process set shuffle false " << getpid() << std::endl;
                std::this_thread::sleep_for(std::chrono::seconds(1));

                execl("/usr/bin/dbus-send", "dbus-send", "--system", "--print-reply", "--type=method_call",
                    "--dest=org.mpris.MediaPlayer2.btplayerproxy", "/org/mpris/MediaPlayer2", "org.freedesktop.DBus.Properties.Set",
                    "string:org.mpris.MediaPlayer2.Player", "string:Shuffle", "variant:boolean:false", NULL);
                exit(EXIT_SUCCESS);
            }
            std::cout << "wait for shuffleStatus callback.." << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(3));
            ASSERT_FALSE(shuffleStatus_);
        } else {
            std::cout << "Test Shuffle.Set(true)" << std::endl;
            pid = fork();
            if (pid == -1) {
                std::cout << "can't fork, error occurred" << std::endl;
                exit(EXIT_FAILURE);
            } else if (pid == 0) {
                // pid == 0 means child process created
                // getpid() returns process id of calling process
                std::cout << "child process set shuffle true " << std::endl;
                std::this_thread::sleep_for(std::chrono::seconds(1));

                execl("/usr/bin/dbus-send", "dbus-send", "--system", "--print-reply", "--type=method_call",
                    "--dest=org.mpris.MediaPlayer2.btplayerproxy", "/org/mpris/MediaPlayer2", "org.freedesktop.DBus.Properties.Set",
                    "string:org.mpris.MediaPlayer2.Player", "string:Shuffle", "variant:boolean:true", NULL);
                exit(EXIT_SUCCESS);
            }
            std::cout << "wait for shuffleStatus callback.." << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(3));
            ASSERT_TRUE(shuffleStatus_);
        }

        if (initialShuffleStatus == shuffleStatus_)
            break;

        shuffleStatus = player_->GetShuffleStatus();
    }
}

#endif

#if WITH_SYSTEMD

class EffectControllerTest : public AudioManagerTest {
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

TEST_F(EffectControllerTest, Signals) {
  int read_preset;
  AdkMessage send_message;
  config_ = adk::config::Config::Create(CONFIG_FILENAME);
  //  equalizer_next_preset
  gResp_.flag_ = AMFlags::NONE;
  {
    auto equalizer_preset_next_msg =
        send_message.mutable_audio_equalizer_preset_next();
    config_->Read(&read_preset, keq_cur_preset);
    if (send_message.IsInitialized()) {
      ADK_LOG_DEBUG("SENDING MESSAGE:equalizer_preset_next_msg");
      if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
        ADK_LOG_ERROR("ERROR: FAILED TO SEND MESSAGE");
      }
    } else {
      ADK_LOG_ERROR("equalizer_next_preset_msg() message not Initialised");
    }
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(500));
  ASSERT_EQ(AMFlags::EQUALIZER_PRESET_UPDATED, gResp_.flag_);
  ASSERT_EQ(read_preset + 1, gResp_.value_);

  // equilizer_prev_preset
  gResp_.flag_ = AMFlags::NONE;
  {
    auto equalizer_preset_prev_msg =
        send_message.mutable_audio_equalizer_preset_prev();
    config_->Read(&read_preset, keq_cur_preset);
    if (send_message.IsInitialized()) {
      ADK_LOG_DEBUG("SENDING MESSAGE:equalizer_preset_prev_msg");
      if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
        ADK_LOG_ERROR("ERROR: FAILED TO SEND MESSAGE");
      }
    } else {
      ADK_LOG_ERROR("equalizer_preset_prev_msg() message not Initialised");
    }
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(500));
  ASSERT_EQ(AMFlags::EQUALIZER_PRESET_UPDATED, gResp_.flag_);
  ASSERT_EQ(read_preset - 1, gResp_.value_);
  // equilizer_set_preset
  gResp_.flag_ = AMFlags::NONE;
  {
    auto equalizer_preset_set_msg =
        send_message.mutable_audio_equalizer_preset_set();
    equalizer_preset_set_msg->set_preset(4);
    if (send_message.IsInitialized()) {
      ADK_LOG_DEBUG("SENDING MESSAGE:equalizer_preset_set_msg");
      if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
        ADK_LOG_ERROR("ERROR: FAILED TO SEND MESSAGE");
      }
    } else {
      ADK_LOG_ERROR("equalizer_preset_set_msg() message not Initialised");
    }
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(500));
  ASSERT_EQ(AMFlags::EQUALIZER_PRESET_UPDATED, gResp_.flag_);
  ASSERT_EQ(4, gResp_.value_);

  //  presetreverb_next_preset
  gResp_.flag_ = AMFlags::NONE;
  {
    auto reverb_preset_next_msg =
        send_message.mutable_audio_reverb_preset_next();
    config_->Read(&read_preset, kpr_cur_preset);
    if (send_message.IsInitialized()) {
      ADK_LOG_DEBUG("SENDING MESSAGE:reverb_preset_next_msg");
      if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
        ADK_LOG_ERROR("ERROR: FAILED TO SEND MESSAGE");
      }
    } else {
      ADK_LOG_ERROR("reverb_next_preset_msg() message not Initialised");
    }
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(500));
  ASSERT_EQ(AMFlags::REVERB_PRESET_UPDATED, gResp_.flag_);
  ASSERT_EQ(read_preset + 1, gResp_.value_);

  // presetreverb_prev_preset
  gResp_.flag_ = AMFlags::NONE;
  {
    auto reverb_preset_prev_msg =
        send_message.mutable_audio_reverb_preset_prev();
    config_->Read(&read_preset, kpr_cur_preset);
    if (send_message.IsInitialized()) {
      ADK_LOG_DEBUG("SENDING MESSAGE:reverb_preset_prev_msg");
      if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
        ADK_LOG_ERROR("ERROR: FAILED TO SEND MESSAGE");
      }
    } else {
      ADK_LOG_ERROR("reverb_preset_prev_msg() message not Initialised");
    }
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(500));
  ASSERT_EQ(AMFlags::REVERB_PRESET_UPDATED, gResp_.flag_);
  ASSERT_EQ(read_preset - 1, gResp_.value_);

  // presetreverb_set_preset
  gResp_.flag_ = AMFlags::NONE;
  {
    auto reverb_preset_set_msg =
        send_message.mutable_audio_reverb_preset_set();
    reverb_preset_set_msg->set_preset(4);
    config_->Read(&read_preset, kpr_cur_preset);
    if (send_message.IsInitialized()) {
      ADK_LOG_DEBUG("SENDING MESSAGE:reverb_preset_set_msg");
      if (!ipc_service_->audio_manager_.SendMessageSignal(send_message)) {
        ADK_LOG_ERROR("ERROR: FAILED TO SEND MESSAGE");
      }
    } else {
      ADK_LOG_ERROR("reverb_preset_set_msg() message not Initialised");
    }
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(500));
  //ASSERT_EQ(AMFlags::REVERB_PRESET_UPDATED, gResp_.flag_);
  ASSERT_EQ(4, gResp_.value_);

  ADK_LOG_DEBUG("Line %d ", __LINE__);
}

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
      "Normal",     "Classical", "Dance", "Flat", "Folk", "HeavyMetal",
      "Fx-Booster", "HipHop",    "Jazz",  "Pop",  "Rock", "Last"};
  char *preset;
  int i = 11;
  while (r > 0) {
    r = sd_bus_message_read_basic(m, 's', &preset);
    EXPECT_GT(r, -1);
    if (i > -1) ASSERT_EQ(preset, presets[i--]);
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
  std::vector<std::string> presets = {"None",      "SmallRoom",  "MediumRoom",
                                      "LargeRoom", "MediumHall", "LargeHall",
                                      "Plate",     "Last"};
  char *preset;
  int i = 7;
  while (r > 0) {
    r = sd_bus_message_read_basic(m, 's', &preset);
    EXPECT_GT(r, -1);
    if (i > -1) ASSERT_EQ(preset, presets[i--]);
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
class DapTest : public AudioManagerTest {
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
  virtual void TearDown() { sd_bus_flush_close_unref(bus);}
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

class TrumpetTest : public AudioManagerTest {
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

#endif

}  // namespace audiomanager
}  // namespace adk

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
