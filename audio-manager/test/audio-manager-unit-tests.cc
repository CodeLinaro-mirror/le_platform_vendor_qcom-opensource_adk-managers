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

#include <adk/ipc/servicefactory.h>
#include <gtest/gtest.h>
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
    METADATA_UPDATED
};

class AMResponse {
 public:
    AMFlags flag_;
    double value_;
    std::string str_value_;
};

static constexpr unsigned int IpcSignalHash(const char* s, int off = 0) {
    return !s[off] ? 5381 : (IpcSignalHash(s, off + 1) * 33) ^ s[off];
}

AMResponse gResp_;

class GtestMockSender : public adk::ipc::Emitter {
 public:
    // Needed by announce_service_on_bus()
    typedef std::shared_ptr<GtestMockSender> Ptr;
    // For Sync between StartServerService and gtest main
    std::mutex mtx;
    std::condition_variable cv;
    bool ready = false;

 public:
    GtestMockSender(const std::string& conname)
        : adk::ipc::Emitter(conname) {}

    /*  inline void GtestMockSenderWaitForDbus() {
    std::unique_lock<std::mutex> lck(mtx);
    while (!ready)
        cv.wait(lck);
    }

  inline void GtestMockSenderSignalDbusReady() {
    std::unique_lock<std::mutex> lck(mtx);
    ready = true;
    cv.notify_all();
  }*/
};

class GtestMockReceiver : public adk::ipc::Listener {
 public:
    // Needed by resolve_service_on_bus()
    typedef std::shared_ptr<GtestMockReceiver> Ptr;
    // For Sync between StartSignalListeners, rx callbacks and gtest main
    std::mutex mtx;
    std::condition_variable cv;
    bool ready = false;

    GtestMockReceiver(const std::string& conname)
        : adk::ipc::Listener(conname) {}

    void GtestMockReceiverWaitForDbus() {
        std::unique_lock<std::mutex> lck(mtx);
        ready = false;
        while (!ready)
            cv.wait(lck);
    }

    void GtestMockReceiverSignalDbusReady() {
        std::unique_lock<std::mutex> lck(mtx);
        ready = true;
        cv.notify_all();
    }
};

class MockAudioManagerService : public GtestMockSender,
                                public GtestMockReceiver {
 public:
    MockAudioManagerService()
        : GtestMockSender("com.qualcomm.qti.adk1.audiomanager.server"), GtestMockReceiver("com.qualcomm.qti.adk1.audiomanager.client"), audio_manager_(*this, *this), running_(false) {}

    void Start() {
        audio_manager_.Start();
    }

    void Stop() {
        std::cout << "inside stop " << std::endl;
        audio_manager_.Stop();
        running_ = false;
    }

    bool IsRunning() {
        return running_;
    }

    AudioManager audio_manager_;
    std::string cVal;

 private:
    virtual bool StartServerService() {
        audio_manager_.RunSender();
        return true;
    }
    virtual bool StartSignalListeners() {
        audio_manager_.RunReceiver();

        adk::ipc::Listener::DBusMatchRuleArgs match_arg_status_namespace{
            {0, AM_IPC_NAMESPACE}};

        ListenMessageSignalWithArgs(
            [this](adk::ipc::Emitter::AdkMessageSignalPayload status) {
                std::cout << "Message (audio) has been received with argument:" << std::get<0>(status).c_str() << " " << std::get<1>(status).c_str() << std::endl;

                auto ipc_signal = std::get<1>(status);
                auto name_value_map = std::get<2>(status);

                switch (IpcSignalHash(ipc_signal.c_str())) {
                    case IpcSignalHash(STATUS_MUTE_UPDATED): {
                        if (name_value_map.find("mute") != name_value_map.end()) {
                            bool mute = name_value_map.at("mute").as<bool>();
                            std::cout << "Mute update with:" << mute << std::endl;
                            gResp_.flag_ = AMFlags::MUTE_UPDATE;
                            gResp_.value_ = mute;
                        }
                    } break;

                    case IpcSignalHash(STATUS_VOLUME_UPDATED): {
                        if (name_value_map.find("volume") != name_value_map.end()) {
                            double volume = name_value_map.at("volume").as<double>();
                            std::cout << "Volume update with:" << volume << std::endl;
                            gResp_.flag_ = AMFlags::VOLUME_UPDATE;
                            gResp_.value_ = volume;
                        }
                    } break;

#ifdef WITH_SYSTEMD
                    case IpcSignalHash(STATUS_PLAYER_UPDATED): {
                        if (name_value_map.find("name") != name_value_map.end()) {
                            std::string player_name = name_value_map.at("name").as<std::string>();
                            std::cout << "player update with:" << player_name << std::endl;
                            gResp_.flag_ = AMFlags::PLAYER_UPDATED;
                            gResp_.str_value_ = player_name;
                        }
                    } break;
                    case IpcSignalHash(STATUS_PLAYER_STATUS_UPDATE): {
                        if (name_value_map.find("status") != name_value_map.end()) {
                            std::string status = name_value_map.at("status").as<std::string>();
                            std::cout << "player status update with:" << status << std::endl;
                            gResp_.flag_ = AMFlags::PLAYER_STATUS_UPDATED;
                            gResp_.str_value_ = status;
                        }
                    } break;
#endif
                }
            },
            match_arg_status_namespace);

        GtestMockReceiverSignalDbusReady();
        return true;
    }

    bool running_;

 public:
    typedef std::shared_ptr<MockAudioManagerService> Ptr;
};

class AudioManagerTest : public ::testing::Test {
 public:
    AudioManagerTest() {}

    void Configure() {
        ipc_service_ = adk::ipc::announce_service_on_bus_with_listener<
            adk::ipc::Service, MockAudioManagerService>();
        ipc_service_->Start();
    }

    void Shutdown() {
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
    bool onNext_ = false, onPrev_ = false;
#endif

    MockAudioManagerService::Ptr ipc_service_;
};

TEST_F(AudioManagerTest, RunUnitTests) {
    Configure();
    ipc_service_->GtestMockReceiverWaitForDbus();
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));

    // Mute settings
    // Toggle Mute

    gResp_.flag_ = AMFlags::NONE;
    {
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        arg_br = std::make_tuple(AM_IPC_NAMESPACE, "mute_toggle", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::MUTE_UPDATE, gResp_.flag_);
    bool mute = gResp_.value_;

    // Set Mute state to opposite of current
    {
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        event_map["mute"] = ipc::Service::AdkVariant::encode<bool>(!mute);
        arg_br = std::make_tuple(AM_IPC_NAMESPACE, "mute_set", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::MUTE_UPDATE, gResp_.flag_);
    ASSERT_EQ(!mute, gResp_.value_);

    // Set the same value again, no update is expected
    gResp_.flag_ = AMFlags::NONE;
    {
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        event_map["mute"] = ipc::Service::AdkVariant::encode<bool>(!mute);
        arg_br = std::make_tuple(AM_IPC_NAMESPACE, "mute_set", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::NONE, gResp_.flag_);

    // Valid volume values
    {
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        event_map["value"] = ipc::Service::AdkVariant::encode<double>(0.5);
        arg_br = std::make_tuple(AM_IPC_NAMESPACE, "volume_set", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::VOLUME_UPDATE, gResp_.flag_);
    double volume = gResp_.value_;
    ASSERT_EQ(0, round(volume * 100 - 50));

    {
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        event_map["step"] = ipc::Service::AdkVariant::encode<double>(0.1);
        arg_br = std::make_tuple(AM_IPC_NAMESPACE, "volume_up", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::VOLUME_UPDATE, gResp_.flag_);
    ASSERT_EQ(0, round(gResp_.value_ * 100 - 60));

    {
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        event_map["step"] = ipc::Service::AdkVariant::encode<double>(0.1);
        arg_br = std::make_tuple(AM_IPC_NAMESPACE, "volume_down", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::VOLUME_UPDATE, gResp_.flag_);
    ASSERT_EQ(0, round(gResp_.value_ * 100 - 50));

    // out of bound volume more than 100%
    {
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        event_map["value"] = ipc::Service::AdkVariant::encode<double>(10.5);
        arg_br = std::make_tuple(AM_IPC_NAMESPACE, "volume_set", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::VOLUME_UPDATE, gResp_.flag_);
    ASSERT_EQ(100, round(gResp_.value_ * 100));

    // Step after max: should not exceed max vol
    gResp_.flag_ = AMFlags::NONE;
    {
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        event_map["step"] = ipc::Service::AdkVariant::encode<double>(0.5);
        arg_br = std::make_tuple(AM_IPC_NAMESPACE, "volume_up", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::NONE, gResp_.flag_);

    // out of bound volume negative
    {
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        event_map["value"] = ipc::Service::AdkVariant::encode<double>(-0.5);
        arg_br = std::make_tuple(AM_IPC_NAMESPACE, "volume_set", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::VOLUME_UPDATE, gResp_.flag_);
    ASSERT_EQ(0, round(gResp_.value_ * 100));

    // Step down after min
    gResp_.flag_ = AMFlags::NONE;
    {
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        event_map["step"] = ipc::Service::AdkVariant::encode<double>(0.5);
        arg_br = std::make_tuple(AM_IPC_NAMESPACE, "volume_down", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(AMFlags::NONE, gResp_.flag_);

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
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        arg_br = std::make_tuple(AM_IPC_NAMESPACE, "track_pause", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(adk::MediaPlayer::State::Paused, player_->GetState());

    // Issue playpause toggle command and check player status
    gResp_.flag_ = AMFlags::NONE;
    {
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        arg_br = std::make_tuple(AM_IPC_NAMESPACE, "track_playpause", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(adk::MediaPlayer::State::Playing, player_->GetState());

    // Issue stop command and check player status
    gResp_.flag_ = AMFlags::NONE;
    {
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        arg_br = std::make_tuple(AM_IPC_NAMESPACE, "track_stop", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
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
    {
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        arg_br = std::make_tuple(AM_IPC_NAMESPACE, "track_next", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(true, onNext_);

    // Issue Prev command and check player callback status variable
    onPrev_ = false;
    {
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        arg_br = std::make_tuple(AM_IPC_NAMESPACE, "track_prev", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(true, onPrev_);

    // Release the media player instance and check the current player instance
    gResp_.flag_ = AMFlags::NONE;
    player_.reset(nullptr);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(0, gResp_.str_value_.compare(""));

    //successful playback of a prompt
    {
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        event_map["type"] = ipc::Service::AdkVariant::encode<std::string>("tone");
        event_map["name"] = ipc::Service::AdkVariant::encode<std::string>("bluetooth.pairing_success");
        arg_br = std::make_tuple("audio", "prompt_play", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(3000));
    PromptController* pc = (PromptController*)ipc_service_->audio_manager_.GetPromptControllerObject();
    ASSERT_EQ( pc->exit_map_.at("bluetooth.pairing_success"), pass_code);

    //playback of a invalid prompt
    {
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        event_map["type"] = ipc::Service::AdkVariant::encode<std::string>("tone");
        event_map["name"] = ipc::Service::AdkVariant::encode<std::string>("bluetooth_pairing_error");
        arg_br = std::make_tuple("audio", "prompt_play", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    ASSERT_EQ(pc->exit_map_.at("bluetooth_pairing_error"), error_code);

    //playback of two consecutive prompts
    {
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        event_map["type"] = ipc::Service::AdkVariant::encode<std::string>("tone");
        event_map["name"] = ipc::Service::AdkVariant::encode<std::string>("bluetooth.pairing_success");
        arg_br = std::make_tuple("audio", "prompt_play", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
    }
    {
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        event_map["type"] = ipc::Service::AdkVariant::encode<std::string>("tone");
        event_map["name"] = ipc::Service::AdkVariant::encode<std::string>("bluetooth_pairing_fail");
        arg_br = std::make_tuple("audio", "prompt_play", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(3000));
    ASSERT_EQ(pc->exit_map_.at("bluetooth.pairing_success"), pass_code);
    ASSERT_EQ(pc->exit_map_.at("bluetooth_pairing_fail"), pass_code);

    //invalid prompt
    {
        std::map<std::string, ipc::Service::AdkVariant> event_map;
        std::tuple<std::string, std::string, std::map<std::string, ipc::Service::AdkVariant>> arg_br;
        event_map["type"] = ipc::Service::AdkVariant::encode<std::string>("tone");
        event_map["name"] = ipc::Service::AdkVariant::encode<std::string>("bluetooth_pairing_invalid");
        arg_br = std::make_tuple("audio", "prompt_play", event_map);
        ipc_service_->EmitMessageSignal(arg_br);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    ASSERT_EQ(pc->exit_map_.at("bluetooth_pairing_invalid"), invalid_code);
#endif
    Shutdown();
}
}  // namespace audiomanager
}  // namespace adk

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
