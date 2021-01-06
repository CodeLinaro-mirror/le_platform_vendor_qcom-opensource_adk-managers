/*
 * Copyright (c) 2018-2020, The Linux Foundation. All rights reserved.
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
 *  @file    device-arm-loopback.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef AUDIOMANAGER_SRC_DEVICE_ARMLOOPBACK_H_
#define AUDIOMANAGER_SRC_DEVICE_ARMLOOPBACK_H_

#include <pulse/pulseaudio.h>
#include <systemdq/sd-bus.h>
#include <list>
#include <string>
#include "adk/mediaplayer.h"
#include "audio-manager.h"

class DeviceController;

class ARMLoopback {
 public:
    ARMLoopback(adk::audiomanager::IAudioManager &audio_manager, DeviceController &device_controller);
    ~ARMLoopback();
    void Init();
    void CreateLoopback(std::string src, std::list<std::string> &snk_names);
    void TeardownLoopback();
#ifdef CONFIG_LSS_RESTART
    int  RestartLss(std::string src_name, std::string command_type);
#endif
    static void sink_input_info_cb(pa_context *c, const pa_sink_input_info *i, int eol, void *userdata);
    void ModuleRemoved(uint32_t id);

 private:
    adk::audiomanager::IAudioManager &audio_manager_;
    DeviceController &device_controller_;
    int loopback_id_ = PA_INVALID_INDEX;
    sd_bus *bus_ = NULL;
    std::mutex *sys_bus_mtx_ = NULL;
#ifdef CONFIG_LSS_RESTART
    sd_bus *lss_restart_sys_bus_ = NULL;
    std::mutex *lss_restart_sys_bus_mtx_ = NULL;
#endif
    std::unique_ptr<adk::MediaPlayer> player_arm_;
    uint32_t sink_input_index_ = 0;

    void OnStateChange(adk::MediaPlayer::State new_state);
    void WaitForPAOperationComplete(pa_operation *o);
    static void simple_cb(pa_context *c, int success, void *userdata);
    static void load_module_cb(pa_context *c, uint32_t idx, void *userdata);
};
#endif  //AUDIOMANAGER_SRC_DEVICE_ARMLOOPBACK_H_
