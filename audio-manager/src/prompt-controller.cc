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
 *  @file    PromptController.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#include <dirent.h>

#include <poll.h>
#include <sys/eventfd.h>

#include <unistd.h>
#include <condition_variable>
#include <functional>
#include <regex>
#include <string>
#include <thread>
#include <tuple>

#include "adk/log.h"
#include "adk/mediaplayer.h"
#include "audio-manager.h"
#include "prompt-controller.h"

using namespace std::placeholders;

#define MAX_DBUS_NAME_LENGTH 255

PromptController::PromptController(adk::audiomanager::IAudioManager &audio_manager)
    : audio_manager_(audio_manager) {
}

PromptController::~PromptController() = default;

class PCPlayer {
 public:
    std::unique_ptr<adk::MediaPlayer> player_;

    void OnError(adk::MediaPlayer::ErrorType error_type,
        std::string error_msg, std::string debug_msg) {
        write(player_fd_, &error_code, sizeof(error_code));
    }

    void OnAsyncDone(void) {
        //do nothing
    }

    void OnEndOfStream(void) {
        write(player_fd_, &pass_code, sizeof(pass_code));
    }

    PCPlayer(std::string pc_thread_id, adk::MediaPlayer::StreamType type, int thread_fd)
        : player_fd_(thread_fd) {
        player_ = adk::MediaPlayer::Create(pc_thread_id, type);
        if (!player_) {
            //media player creation failed. signal the poll;
            ADK_LOG_ERROR("Media player instance creation failed");
            write(player_fd_, &error_code, sizeof(error_code));
        }
        player_->SetOnErrorCb(std::bind(std::mem_fn(&PCPlayer::OnError), this, _1, _2, _3));
        player_->SetOnAsyncDoneCb(std::bind(std::mem_fn(&PCPlayer::OnAsyncDone), this));
        player_->SetOnEndOfStreamCb(std::bind(std::mem_fn(&PCPlayer::OnEndOfStream), this));
    }

    ~PCPlayer() {
        player_.reset(nullptr);
    }

 private:
    int player_fd_;
};

void PromptController::PromptSearchHandler(std::string voice_prompt_search, std::string voice_prompt_type) {
    DIR *dir_loc;
    struct dirent *dir;
    dir_loc = opendir(dir_loc_.c_str());
    struct pollfd fds_[2];
    bool prompt_found = false;
    bool pref_format[(int)format_count_] = {false};
    std::string f_format;

    if (dir_loc) {
        while ((dir = readdir(dir_loc)) != NULL) {
            std::string file_name = dir->d_name;
            std::size_t prompt_sep = file_name.find_last_of(".");

            if (prompt_sep != std::string::npos) {
                auto file_search = file_name.substr(0, prompt_sep);
                auto format_search = file_name.substr(prompt_sep + 1);
                if (voice_prompt_search == file_search) {
                    int i = 0;
                    for (auto it = formats.begin(); it != formats.end(); it++, i++) {
                        if (((*it).compare(format_search) == 0)) {
                            prompt_found = true;
                            pref_format[i] = true;
                            if (i == 0)
                                break;
                        }
                    }
                }
            }
        }
    } else if (!dir_loc) {
        ADK_LOG_ERROR("Invalid Directory Location");
    }

    if (prompt_found) {
        int i = 0;
        for (auto it = formats.begin(); it != formats.end(); it++, i++) {
            if (pref_format[i] == true) {
                f_format = (*it);
                break;
            }
        }

        adk::MediaPlayer::StreamType type;
        if (voice_prompt_type.compare("tone") == 0) {
            type = adk::MediaPlayer::StreamType::Tone;
        } else if (voice_prompt_type.compare("cue") == 0) {
            type = adk::MediaPlayer::StreamType::Cue;
        } else {
            //if type is not specified as tone/cue, by default it will be made as tone.
            ADK_LOG_WARNING("Converting all Stream Type to Tone if anything other than tone/cue");
            type = adk::MediaPlayer::StreamType::Tone;
        }
        int thread_fd = eventfd(0, 0);

        unsigned int des_length;
        std::string unique_id;
        auto myid = std::this_thread::get_id();
        std::stringstream ss;
        ss << myid;
        std::string thread_id = ss.str();
        if (voice_prompt_search.length() + thread_id.length() > MAX_DBUS_NAME_LENGTH - 1) {
            des_length = MAX_DBUS_NAME_LENGTH - thread_id.length() - 1;
            unique_id = voice_prompt_search.substr(0, (des_length - 1)) + "_" + thread_id;
        } else {
            unique_id = voice_prompt_search + "_" + thread_id;
        }

        PCPlayer pc_player(unique_id, type, thread_fd);

        if (!pc_player.player_) {
            ADK_LOG_ERROR("Media player instance creation failed");
            return;
        }

        uint64_t val;
        bool res = pc_player.player_->SetSource("file://" + dir_loc_ + voice_prompt_search + "." + f_format);
        adk::MediaPlayer::Result mediaResult = pc_player.player_->Play();

        fds_[0].fd = exit_fd_;
        fds_[0].events = POLLIN;

        fds_[1].fd = thread_fd;
        fds_[1].events = POLLIN;

        poll(fds_, 2, -1);

        if (fds_[0].revents & POLLIN) {
            read(fds_[0].fd, &val, sizeof(val));
        } else if (fds_[1].revents & POLLIN) {
            read(fds_[1].fd, &val, sizeof(val));
        }
#ifdef UNIT_TESTS
        exit_map_.insert(std::pair<std::string, uint64_t>(voice_prompt_search, val));
#endif
    } else {
        //prompt to be played was not found.
        ADK_LOG_WARNING("Invalid prompt");
#ifdef UNIT_TESTS
        exit_map_.insert(std::pair<std::string, uint64_t>(voice_prompt_search, invalid_code));
#endif
    }

    closedir(dir_loc);
}

void PromptController::AddListeners() {
    audio_manager_.AddMessageListener(AdkMessage::kAudioPromptPlay,
        std::bind(&PromptController::HandleAudioPrompt, this, _1));
}

void PromptController::HandleAudioPrompt(const adk::msg::AdkMessage &command) {
    if (command.audio_prompt_play().has_name() && command.audio_prompt_play().has_type()) {
        std::string arg_name = command.audio_prompt_play().name();
        std::string type_name = command.audio_prompt_play().type();
        std::thread th(&PromptController::PromptSearchHandler, this, arg_name, type_name);
        if (th.joinable()) {
            th.detach();
        }
    } else {
        ADK_LOG_ERROR("Audio Prompt Play does not contain play and name fields");
    }
}

void PromptController::AddSender() {
}

void PromptController::Init() {
    /// Loads location of prompts from database.
    if (audio_manager_.Load(kPromptLocation, &dir_loc_))
        ADK_LOG_INFO("Prompt Location: %s\n", dir_loc_.c_str());
    else {
        ADK_LOG_INFO("Unable to load Prompt Location from database\n");
        dir_loc_ = "/usr/share/sounds/vipertooth/";
    }

    /// Loads list of supported file formats from database.
    std::string file_format;
    int count;

    if (audio_manager_.Load(kFormatCount, &count)) {
        format_count_ = count;
        for (int i = 0; i < format_count_; i++) {
            audio_manager_.Load(kFormat, i, kExtn, &file_format);
            formats.push_back(file_format);
        }
    } else {
        format_count_ = 3;
        formats = {"wav", "ogg", "mp3"};
    }

    ADK_LOG_INFO("Supported file format list: ");

    for (auto it = formats.cbegin(); it != formats.cend(); it++)
        ADK_LOG_INFO("%s ", (*it).c_str());

    ADK_LOG_INFO("\n");

    exit_fd_ = eventfd(0, 0);
}

void PromptController::Deinit() {
    write(exit_fd_, &stop_code, sizeof(stop_code));
}
