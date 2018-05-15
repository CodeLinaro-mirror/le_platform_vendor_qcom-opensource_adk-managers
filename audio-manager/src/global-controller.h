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

/*************************************************************
 *  @file    GlobalController.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef AUDIOMANAGER_SRC_GLOBAL_CONTROLLER_H_
#define AUDIOMANAGER_SRC_GLOBAL_CONTROLLER_H_

#include <pulse/pulseaudio.h>
#include "audio-manager.h"

// Command Signals
// Volume
#define COMMAND_VOLUME_UP "volume_up"
#define COMMAND_VOLUME_DOWN "volume_down"
#define COMMAND_VOLUME_SET "volume_set"

// Mute
#define COMMAND_MUTE_TOGGLE "mute_toggle"
#define COMMAND_MUTE_SET "mute_set"

#define STATUS_VOLUME_UPDATED "volume_updated"
#define STATUS_MUTE_UPDATED "mute_updated"

class SinkInfo {
 public:
    std::string sink_name_;
    int sink_id_;
    double volume_;
    bool mute_;
};

typedef struct _sink_volume_info {
    pa_threaded_mainloop *mainloop_;
    std::string name_;
    int id_;
    double volume_;
    unsigned int channels_;
    bool mute_;
} SinkVolumeInfo;

class GlobalController : public adk::audiomanager::IController {
 public:
    GlobalController(adk::audiomanager::IAudioManager &audio_manager);
    ~GlobalController();

    virtual void AddListeners();
    virtual void AddSender();
    virtual void Init();
    virtual void Deinit();

 private:
    std::list<SinkInfo> sink_list_;
    SinkInfo default_sink_;

    adk::audiomanager::IAudioManager &audio_manager_;

    void HandleAudioMuteSet(adk::ipc::Emitter::AdkMessageSignalPayload &command);
    void HandleAudioMuteToggle(
        adk::ipc::Emitter::AdkMessageSignalPayload &command);
    void HandleAudioVolumeSet(
        adk::ipc::Emitter::AdkMessageSignalPayload &command);
    void HandleAudioVolumeUp(adk::ipc::Emitter::AdkMessageSignalPayload &command);
    void HandleAudioVolumeDown(
        adk::ipc::Emitter::AdkMessageSignalPayload &command);

    std::list<std::string> global_cmd_list_;

    void AudioMuteSet(bool mute);
    void AudioMuteToggle();
    void AudioVolumeSet(double volume);
    void AudioVolumeUp(double step);
    void AudioVolumeDown(double step);

    void UpdateVolumeChange(double volume);
    void UpdateMuteChange(bool mute);
    void UpdateDefaultSinkInfo(std::string sink_name);

    // Pulse audio specific members
    pa_threaded_mainloop *mainloop_ = NULL;
    pa_mainloop_api *mainloop_api_ = NULL;
    pa_context *context_ = NULL;

    bool PAInit();
    void PAQuit(int ret = 0);
    int PARun();

    // These are members so they have access to private members
    static void sink_info_callback(pa_context *c, const pa_sink_info *i, int eol,
        void *userdata);
    static void subscribe_callback(pa_context *c,
        pa_subscription_event_type_t type,
        uint32_t idx, void *userdata);
    static void server_info_callback(pa_context *c, const pa_server_info *i,
        void *userdata);
    static void context_state_callback(pa_context *c, void *userdata);
    static void get_sink_volume_callback(pa_context *c, const pa_sink_info *i,
        int is_last, void *userdata);
    static void get_sink_info_callback(pa_context *c, const pa_sink_info *i,
        int eol, void *userdata);
    static void simple_callback(pa_context *c, int success, void *userdata);
};

#endif  // AUDIOMANAGER_SRC_GLOBAL_CONTROLLER_H_
