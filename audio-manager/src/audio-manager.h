/*
 * Copyright (c) 2018-2021, The Linux Foundation. All rights reserved.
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

/*************************************************************
 *  @file    audio-manager.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#ifndef AUDIOMANAGER_SRC_AUDIO_MANAGER_H_
#define AUDIOMANAGER_SRC_AUDIO_MANAGER_H_

#include <pulse/pulseaudio.h>
#include <syslog.h>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include "adk/messages/messages.h"

#include "icontroller.h"

static constexpr const char kLatencyLevel[] = "audio.manager.latency_level";
static constexpr const char kTimestampMode[] = "audio.manager.timestamp_mode";

using adk::msg::AdkMessage;

namespace adk {
namespace audiomanager {

#define AM_IPC_NAMESPACE "audio"
#define AUDIOMANAGER_DBUS_IF_NAME "com.qualcomm.qti.adk.audiomanager"
#define AUDIOMANAGER_DBUS_OBJ_PATH "/com/qualcomm/qti/adk/audiomanager"

enum DBusConnectionType {
    SESSION_BUS,
    SYSTEM_BUS,
    PA_ADDRESS_BUS,
    TYPE_COUNT
};

typedef struct Private Private;
class AudioManager;

class AudioManagerDBus {
 public:
    AudioManagerDBus(AudioManager* am);
    ~AudioManagerDBus(){};

    // Methods to access parent objects members of methods
    void AudioManagerDBusInit();
    void AudioManagerDBusDeInit();
    void* GetDBusConnection(DBusConnectionType type);
    void* GetDBusProcessThreadMutex(DBusConnectionType type);
    void* GetDBusThreadContext();
    void ProcessDBusRequest();

    std::shared_ptr<Private> priv_;
};

struct PlayerChanged {
    char unique_name[256];
    char player_name[256];
};

struct UpdateBtSinkVolume {
    double volume;
};

struct UpdateBtSinkMuteStatus {
    bool mute;
};

struct SinkListUpdated {
    char sinks_list[256];
};

struct BtDelayInfo {
    uint16_t delay;  // delay value in millisecs for bluetooth
};

struct SourceGstPipelineDelayInfo {
    char src_name[256];
    uint64_t src_delay;  // delay value in millisecs
};

enum class LatencyLevel {
    NORMAL = 0,
    LOW,
};

static std::map<LatencyLevel, std::string> LatencySinkNames{
    {LatencyLevel::NORMAL, std::string{"offload0"}},
    {LatencyLevel::LOW, std::string{"offload-low-latency"}}};

struct LatencyLevelInfo {
    LatencyLevel level;
};

struct BtOutputControl {
    bool disable_audio;
};

struct UpdateHfpMicMutedStatus {
    bool muted;
};

struct UpdateHfpSpeakerVolume {
    uint8_t volume;
};

struct TTPOffset {
    char player_unique_name[256];
    uint64_t ttp_offset;
    uint64_t pipeline_delay;
};

class EventMsg {
 public:
    union EventMsgData {
        struct PlayerChanged player_changed;
        struct UpdateBtSinkVolume update_bt_sink_volume;
        struct UpdateBtSinkMuteStatus update_bt_sink_mute_status;
        struct SinkListUpdated sink_list_updated;
        struct BtDelayInfo bt_delay_update;
        struct LatencyLevelInfo latency_level;
        struct SourceGstPipelineDelayInfo src_pipeline_delay_update;
        struct BtOutputControl bt_output_control;
        struct UpdateHfpMicMutedStatus update_bt_hfp_mic_muted_status;
        struct UpdateHfpSpeakerVolume update_bt_hfp_speaker_volume;
        struct TTPOffset ttp_offset_data;
        bool split_mode;

        EventMsgData() {}
        ~EventMsgData() {}
    };

    union EventMsgData data;

    EventMsg();
    ~EventMsg();
};

class IAudioManager {
 public:
    /** The current state of the media player */
    enum class Event {
        None = 0,
        PlayerChanged,
        BtSourceMuted,
        BtSourceSuspended,
        BtSourcePlayResumed,
        SplitModeStatus,
        UpdateBtSinkVolume,
        SinkListUpdated,
        UpdateBtSinkMuteStatus,
        UpdateDelayToRemoteSource,  // Communicate sink delay to source for A2dp sink case
        LatencyLevelChanged,
        UpdateDelayFromRemoteSink,  // Communicate sink delay to source for A2dp source case
        GSTPipelineDelayUpdate,
        BtOutputControl,
        UpdateHfpMicMutedStatus,
        UpdateHfpSpeakerVolume,
        TTPOffsetUpdate
    };

    virtual void AddMessageListener(adk::msg::AdkMessage::AdkMsgCase message_case,
        IController::message_handler handler) = 0;

    virtual bool SendMessageSignal(
        const AdkMessage& payload) = 0;

    /// Any operation performed after Controller's Init() should always be async.
    virtual void* GetDBusConnection(DBusConnectionType type) = 0;
    virtual void* GetDBusProcessThreadMutex(DBusConnectionType type) = 0;

    virtual void* GetDBusThreadContext() = 0;

    ///Writes value to a key in table.
    virtual bool Save(const std::string key, double value) = 0;
    virtual bool Save(const std::string key, int value) = 0;
    virtual bool Save(const std::string key, bool value) = 0;
    virtual bool Save(const std::string key, std::string value) = 0;
    virtual bool Save(const std::string key, const char* value) = 0;

    ///Reads value to a key in table.
    virtual bool Load(const std::string key, double* value) = 0;
    virtual bool Load(const std::string key, int* value) = 0;
    virtual bool Load(const std::string key, bool* value) = 0;
    virtual bool Load(const std::string key, std::string* value) = 0;
    virtual bool Load(const std::string key, int index, const std::string subkey, double* value) = 0;
    virtual bool Load(const std::string key, int index, const std::string subkey, int* value) = 0;
    virtual bool Load(const std::string key, int index, const std::string subkey, bool* value) = 0;
    virtual bool Load(const std::string key, int index, const std::string subkey, std::string* value) = 0;

    /// Subscribe and notification methods.
    virtual int RegisterEvent(IAudioManager::Event event, std::function<void(std::shared_ptr<adk::audiomanager::EventMsg>)> EventHanlder) = 0;
    virtual void UnRegisterEvent(int key) = 0;
    virtual void PostEvent(IAudioManager::Event, std::shared_ptr<adk::audiomanager::EventMsg> event_msg) = 0;

    // Check whether time-stamp mode is enabled/disabled
    virtual bool IsTimestampModeEnabled() = 0;
};

class AudioManager : public IAudioManager {
 public:
    AudioManager();
    ~AudioManager();

    void AddMessageListener(adk::msg::AdkMessage::AdkMsgCase message_case,
        IController::message_handler handler) override;

    bool SendMessageSignal(const AdkMessage& payload) override;

    void RunSender();
    bool RunReceiver();

    void Stop();
    void Start();

    void* GetDBusConnection(DBusConnectionType type) override;
    void* GetDBusProcessThreadMutex(DBusConnectionType type) override;
    void* GetDBusThreadContext() override;

    ///Writes value to a key in table.
    virtual bool Save(const std::string key, double value) override;
    virtual bool Save(const std::string key, int value) override;
    virtual bool Save(const std::string key, bool value) override;
    virtual bool Save(const std::string key, std::string value) override;
    virtual bool Save(const std::string key, const char* value) override;

    ///Reads value to a key in table.
    virtual bool Load(const std::string key, double* value) override;
    virtual bool Load(const std::string key, int* value) override;
    virtual bool Load(const std::string key, bool* value) override;
    virtual bool Load(const std::string key, std::string* value) override;
    virtual bool Load(const std::string key, int index, const std::string subkey, double* value) override;
    virtual bool Load(const std::string key, int index, const std::string subkey, int* value) override;
    virtual bool Load(const std::string key, int index, const std::string subkey, bool* value) override;
    virtual bool Load(const std::string key, int index, const std::string subkey, std::string* value) override;

    /// Subscribe and notification methods.
    virtual int RegisterEvent(IAudioManager::Event event, std::function<void(std::shared_ptr<adk::audiomanager::EventMsg>)> EventHanlder) override;
    virtual void UnRegisterEvent(int key) override;
    virtual void PostEvent(IAudioManager::Event, std::shared_ptr<adk::audiomanager::EventMsg> event_msg) override;

    // Check whether time-stamp mode is enabled/disabled
    virtual bool IsTimestampModeEnabled() override;

#if defined UNIT_TESTS && defined HAVE_SYSTEMD
    void* GetPromptControllerObject();
    void* GetPlayerControllerObject();
    void* GetBluetoothHandlerObject();
#endif

    friend class AudioManagerDBus;

 private:
    struct Private;
    std::unique_ptr<Private> priv_;
    bool timestamp_mode_;
};

}  // namespace audiomanager
}  // namespace adk
#endif /* AUDIOMANAGER_SRC_AUDIO_MANAGER_H_ */
