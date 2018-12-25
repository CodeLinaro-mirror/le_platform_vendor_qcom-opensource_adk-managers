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
 *  @file    prompt-controller.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#ifndef AUDIOMANAGER_SRC_PROMPT_CONTROLLER_H
#define AUDIOMANAGER_SRC_PROMPT_CONTROLLER_H

#include <list>
#include "adk/mediaplayer.h"
#include "audio-manager.h"

const uint64_t pass_code = 1ULL;
const uint64_t invalid_code = 3ULL;
const uint64_t error_code = 5ULL;
const uint64_t stop_code = 7ULL;

const char kPromptLocation[] = "audio.manager.prompt_location";
const char kFormatCount[] = "audio.manager.file.format.count";
const char kFormat[] = "audio.manager.file.format";
const char kExtn[] = "extn";

class PromptController : public adk::audiomanager::IController {
 public:
    PromptController(adk::audiomanager::IAudioManager &audio_manager);

    ~PromptController();

    virtual void AddListeners();
    virtual void AddSender();
    virtual void Init();
    virtual void Deinit();
    void OnError(adk::MediaPlayer::ErrorType error_type, std::string error_msg, std::string debug_msg);
    void PromptSearchHandler(std::string voice_prompt_search, std::string voice_prompt_type);
    void OnAsyncDone(void);
    void OnEndOfStream(void);
#ifdef UNIT_TESTS
    std::map<std::string, uint64_t> exit_map_;
#endif
 private:
    int exit_fd_;
    adk::audiomanager::IAudioManager &audio_manager_;
    void HandleAudioPrompt(const AdkMessage &command);
    std::string dir_loc_;
    std::list<std::string> formats;
    size_t format_count_;
};
#endif
