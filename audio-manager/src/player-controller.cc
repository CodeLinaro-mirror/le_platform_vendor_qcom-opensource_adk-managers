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

#include "player-controller.h"
#include "adk/ipc/servicefactory.h"

#include <stdlib.h>
#include <condition_variable>
#include <regex>
#include <tuple>

using namespace std::placeholders;

#define MPRIS_NAME "org.mpris.MediaPlayer2"

#ifdef DEBUG
int is_bus_type_container(char c) {
    static const char valid[] = {SD_BUS_TYPE_ARRAY, SD_BUS_TYPE_VARIANT,
        SD_BUS_TYPE_STRUCT, SD_BUS_TYPE_DICT_ENTRY};

    return !!memchr(valid, c, sizeof(valid));
}

static int print_message(sd_bus_message *m) {
    int r;
    unsigned count = 0;
    for (;;) {
        const char *contents = NULL;
        char type;
        union {
            uint8_t u8;
            uint16_t u16;
            int16_t s16;
            uint32_t u32;
            int32_t s32;
            uint64_t u64;
            int64_t s64;
            double d64;
            const char *string;
            int i;
        } basic_data;

        r = sd_bus_message_peek_type(m, &type, &contents);
        if (r < 0)
            return r;
        if (r == 0)
            return 1;

        if (is_bus_type_container(type) > 0) {
            r = sd_bus_message_enter_container(m, type, contents);
            if (r < 0)
                return r;

            if (type == SD_BUS_TYPE_ARRAY) {
                unsigned n = 0;
                /* count array entries */
                for (;;) {
                    r = sd_bus_message_skip(m, contents);
                    if (r < 0)
                        return r;
                    if (r == 0)
                        break;
                    n++;
                }
                r = sd_bus_message_rewind(m, 0);
                if (r < 0)
                    return r;

                count = n;
                std::cout << " " << n;

            } else if (type == SD_BUS_TYPE_VARIANT) {
                std::cout << " " << contents;
            }

            r = format_message(m);
            if (r < 0)
                return r;

            r = sd_bus_message_exit_container(m);
            if (r < 0)
                return r;
            continue;
        }

        r = sd_bus_message_read_basic(m, type, &basic_data);
        if (r < 0)
            return r;

        std::cout << " ";

        switch (type) {
            case SD_BUS_TYPE_BYTE:
                std::cout << basic_data.u8;
                break;
            case SD_BUS_TYPE_BOOLEAN:
                std::cout << basic_data.i;
                break;
            case SD_BUS_TYPE_INT16:
                std::cout << basic_data.s16;
                break;
            case SD_BUS_TYPE_UINT16:
                std::cout << basic_data.u16;
                break;
            case SD_BUS_TYPE_INT32:
                std::cout << basic_data.s32;
                break;
            case SD_BUS_TYPE_UINT32:
                std::cout << basic_data.u32;
                break;
            case SD_BUS_TYPE_INT64:
                std::cout << basic_data.s64;
                break;
            case SD_BUS_TYPE_UINT64:
                std::cout << basic_data.u64;
                break;
            case SD_BUS_TYPE_DOUBLE:
                std::cout << basic_data.d64;
                break;
            case SD_BUS_TYPE_STRING:
            case SD_BUS_TYPE_OBJECT_PATH:
            case SD_BUS_TYPE_SIGNATURE: {
                const char *b = NULL;
                b = basic_data.string;
                if (!b)
                    return -1;
                std::cout << "\"" << b << "\"";
                break;
            }
            case SD_BUS_TYPE_UNIX_FD:
                std::cout << basic_data.i;
                break;
            default:
                std::cout << "Unknown basic type.\n";
        }
    }
}
#endif  // DEBUG

PlayerController::PlayerController(
    adk::audiomanager::IAudioManager &audio_manager)
    : audio_manager_(audio_manager) {
}

void PlayerController::AddListeners() {
    // Add the Command and Status messages which are of interest to the
    // PlayerController with audio manager object
    audio_manager_.AddMessageListener(COMMAND_TRACK_NEXT,
        std::bind(&PlayerController::HandleAudioTrackNext, this, _1));
    audio_manager_.AddMessageListener(COMMAND_TRACK_PREV,
        std::bind(&PlayerController::HandleAudioTrackPrev, this, _1));
    audio_manager_.AddMessageListener(COMMAND_TRACK_PLAY,
        std::bind(&PlayerController::HandleAudioTrackPlay, this, _1));
    audio_manager_.AddMessageListener(COMMAND_TRACK_PAUSE,
        std::bind(&PlayerController::HandleAudioTrackPause, this, _1));
    audio_manager_.AddMessageListener(COMMAND_TRACK_STOP,
        std::bind(&PlayerController::HandleAudioTrackStop, this, _1));
    audio_manager_.AddMessageListener(COMMAND_TRACK_PLAYPAUSE,
        std::bind(&PlayerController::HandleAudioTrackPlayPause, this, _1));
}

void PlayerController::AddSender() {
}

void PlayerController::HandleAudioTrackNext(
    adk::ipc::Emitter::AdkMessageSignalPayload &command) {
    std::cout << "HandleAudioTrackNext" << std::endl;
    TrackNext();
}

void PlayerController::HandleAudioTrackPrev(
    adk::ipc::Emitter::AdkMessageSignalPayload &command) {
    std::cout << "HandleAudioTrackPrev" << std::endl;
    TrackPrevious();
}

void PlayerController::HandleAudioTrackPlay(
    adk::ipc::Emitter::AdkMessageSignalPayload &command) {
    std::cout << "HandleAudioTrackPlay" << std::endl;
    TrackPlay();
}

void PlayerController::HandleAudioTrackPause(
    adk::ipc::Emitter::AdkMessageSignalPayload &command) {
    std::cout << "HandleAudioTrackPause" << std::endl;
    TrackPause();
}

void PlayerController::HandleAudioTrackStop(
    adk::ipc::Emitter::AdkMessageSignalPayload &command) {
    std::cout << "HandleAudioTrackStop" << std::endl;
    TrackStop();
}

void PlayerController::HandleAudioTrackPlayPause(
    adk::ipc::Emitter::AdkMessageSignalPayload &command) {
    std::cout << "HandleAudioTrackPlayPause" << std::endl;
    TrackPlayToggle();
}

static int method_handler_cb(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    const sd_bus_error *e;

    e = sd_bus_message_get_error(m);
    if (e) {
        std::cout << "method failed" << sd_bus_error_get_errno(e) << ":" 
                  << e->message << std::endl;
    }
    return 1;
}

void PlayerController::TrackNext() {
    int ret = 0;
  
    ret = sd_bus_call_method_async(
        sdbus_, NULL, active_player_.c_str(), "/org/mpris/MediaPlayer2",
        "org.mpris.MediaPlayer2.Player", "Next", method_handler_cb, NULL, NULL);
    if (ret < 0)
        std::cout << "Failed to issue track Next call:" << std::endl;
}

void PlayerController::TrackPrevious() {
    int ret = 0;

    ret = sd_bus_call_method_async(
        sdbus_, NULL, active_player_.c_str(), "/org/mpris/MediaPlayer2",
        "org.mpris.MediaPlayer2.Player", "Previous", method_handler_cb, NULL, NULL);
    if (ret < 0)
        std::cout << "Failed to issue track previous call:" << std::endl;
}

void PlayerController::TrackPlay() {
    int ret = 0;

    ret = sd_bus_call_method_async(
        sdbus_, NULL, active_player_.c_str(), "/org/mpris/MediaPlayer2",
        "org.mpris.MediaPlayer2.Player", "Play", method_handler_cb, NULL, NULL);
    if (ret < 0)
        std::cout << "Failed to issue play call:" << std::endl;
}

void PlayerController::TrackPause() {
    int ret = 0;

    ret = sd_bus_call_method_async(
        sdbus_, NULL, active_player_.c_str(), "/org/mpris/MediaPlayer2",
        "org.mpris.MediaPlayer2.Player", "Pause", method_handler_cb, NULL, NULL);
    if (ret < 0)
        std::cout << "Failed to issue pause call:" << std::endl;
}

void PlayerController::TrackStop() {
    int ret = 0;

    ret = sd_bus_call_method_async(
        sdbus_, NULL, active_player_.c_str(), "/org/mpris/MediaPlayer2",
        "org.mpris.MediaPlayer2.Player", "Stop", method_handler_cb, NULL, NULL);
    if (ret < 0)
        std::cout << "Failed to issue track Stop call:" << std::endl;
}

void PlayerController::TrackPlayToggle() {
    int ret = 0;

    ret = sd_bus_call_method_async(
        sdbus_, NULL, active_player_.c_str(), "/org/mpris/MediaPlayer2",
        "org.mpris.MediaPlayer2.Player", "PlayPause", method_handler_cb, NULL, NULL);
    if (ret < 0)
        std::cout << "Failed to issue track playpause toggle call:" << std::endl;
}

void PlayerController::UpdateTrackPlayStatus(const char *status) {
    std::map<std::string, adk::ipc::Service::AdkVariant> event_map;
    std::tuple<std::string, std::string,
        std::map<std::string, adk::ipc::Service::AdkVariant>>
        arg_sig;

    event_map["status"] = adk::ipc::Service::AdkVariant::encode<std::string>(status);
    arg_sig = std::make_tuple(AM_IPC_NAMESPACE, STATUS_PLAYER_STATUS_UPDATE, event_map);
    audio_manager_.SendMessageSignal(arg_sig);
}

void PlayerController::UpdateTrackMetadataChange() {
    std::map<std::string, adk::ipc::Service::AdkVariant> event_map;
    std::tuple<std::string, std::string,
        std::map<std::string, adk::ipc::Service::AdkVariant>>
        arg_sig;

    event_map["player"] = adk::ipc::Service::AdkVariant::encode<std::string>(active_player_);
    arg_sig = std::make_tuple(AM_IPC_NAMESPACE, STATUS_PLAYER_METADATA_UPDATED, event_map);
    audio_manager_.SendMessageSignal(arg_sig);
}

void PlayerController::UpdatePlayerChange(std::string player_name) {
    std::map<std::string, adk::ipc::Service::AdkVariant> event_map;
    std::tuple<std::string, std::string,
        std::map<std::string, adk::ipc::Service::AdkVariant>>
        arg_sig;

    active_player_ = player_name;

    event_map["name"] = adk::ipc::Service::AdkVariant::encode<std::string>(player_name);
    arg_sig = std::make_tuple(AM_IPC_NAMESPACE, STATUS_PLAYER_UPDATED, event_map);
    audio_manager_.SendMessageSignal(arg_sig);
}

int PlayerController::AddPlayerToList(std::string player_name) {
    int ret;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;
    sd_bus_slot *slot = NULL;
    const char *contents = NULL;

    do {
        // create a playerinfo object and add to the list
        // Get the status of the service
        ret = sd_bus_call_method(
            sdbus_, player_name.c_str(), "/org/mpris/MediaPlayer2",
            "org.freedesktop.DBus.Properties", "Get", &error, &m, "ss",
            "org.mpris.MediaPlayer2.Player", "PlaybackStatus");
        if (ret < 0) {
            std::cout << "Failed to issue method call " << error.message << std::endl;
            break;
        }

        // Parse the response message to get the status
        std::string unique_name(sd_bus_message_get_sender(m));
        const char *playback_status;
        ret = sd_bus_message_enter_container(m, 'v', "s");
        if (ret < 0) {
            std::cout << "Failed to parse response message" << strerror(-ret)
                      << std::endl;
            break;
        }
        ret = sd_bus_message_read_basic(m, 's', &playback_status);
        if (ret < 0) {
            std::cout << "Failed to parse response message" << strerror(-ret)
                      << std::endl;
            break;
        }
        std::cout << "player status " << playback_status << std::endl;
        ret = sd_bus_message_exit_container(m);
        if (ret < 0) {
            std::cout << "Failed to parse response message" << strerror(-ret)
                      << std::endl;
            break;
        }

        std::string rule;
        rule = "type='signal',";
        rule += "sender='";
        rule += player_name;
        rule += "',path='/org/mpris/MediaPlayer2',interface='org.freedesktop.DBus.Properties',member='PropertiesChanged'";
        // Add match for the property change sinal on the bus name to handle event changes
        ret = sd_bus_add_match(sdbus_, &slot, rule.c_str(), properties_changed_cb, this);
        if (ret < 0) {
            std::cout << "Failed to add match\n";
            break;
        }

        // If the player status is playing, set the player as the current player
        if (strcmp(playback_status, "Playing") == 0) {
            UpdatePlayerChange(unique_name);
        }

        player_list_.insert({unique_name, slot});
    } while (0);

    sd_bus_error_free(&error);
    sd_bus_message_unref(m);

    return ret;
}

int PlayerController::RemovePlayerFromList(std::string unique_name) {
    const auto &iter = player_list_.find(unique_name);
    if (iter != player_list_.end()) {
        sd_bus_slot_unref(iter->second);
        player_list_.erase(iter);
        if (active_player_.compare(unique_name) == 0) {
            active_player_ = "";
            UpdatePlayerChange(active_player_);
        }
    }
    return 0;
}

void PlayerController::Init() {
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;
    const char *contents = NULL;
    int ret;

    do {
        // Connect to the session bus
        ret = sd_bus_open_user(&sdbus_);
        if (ret < 0) {
            std::cout << "Failed to connect to system bus:" << strerror(-ret)
                      << std::endl;
            break;
        }

        // Get already available player services on the session bus
        ret = sd_bus_call_method(sdbus_, "org.freedesktop.DBus",
            "/org/freedesktop/DBus", "org.freedesktop.DBus",
            "ListNames", &error, &m, NULL);
        if (ret < 0) {
            std::cout << "Failed to issue method call:" << error.message << std::endl;
            break;
        }

        ret = sd_bus_message_enter_container(m, 'a', "s");
        if (ret < 0) {
            std::cout << "Failed to parse response message" << strerror(-ret)
                      << std::endl;
            break;
        }
        for (;;) {
            ret = sd_bus_message_read_basic(m, 's', &contents);
            if (ret == 0 || ret < 0)
                break;
            // Check if the service name matches the mpris format and add to the
            // player list
            std::string name(contents), refname(MPRIS_NAME);
            if (name.compare(0, 22, refname) == 0) {
                std::cout << "Got a MPRIS player service " << contents << std::endl;
                // Add the service to the player list
                AddPlayerToList(name);
            }
        }
        ret = sd_bus_message_exit_container(m);
        if (ret < 0) {
            std::cout << "Failed to parse response message" << strerror(-ret)
                      << std::endl;
            break;
        }

        // Create listeners for the nameowner added method to look for new service
        // getting added to the bus
        ret = sd_bus_add_match(sdbus_, &nocslot_,
            "type='signal',sender='org.freedesktop.DBus',path='/org/freedesktop/"
            "DBus',interface='org.freedesktop.DBus',member='NameOwnerChanged'",
            nameowner_changed_cb, this);
        if (ret < 0) {
            std::cout << "Failed to add match\n";
            break;
        }

        thread_ = std::move(std::thread{[this]() { ProcessBusMessages(); }});
    } while (0);

    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

int PlayerController::ProcessBusMessages() {
    stopfd_ = eventfd(0, 0);
    dbusfd_ = sd_bus_get_fd(sdbus_);

    fds_[0].fd = stopfd_;
    fds_[0].events = POLLIN;

    fds_[1].fd = dbusfd_;
    fds_[1].events = POLLIN;

    for (;;) {
        if (sd_bus_process(sdbus_, NULL) > 0) {
            continue;
        }

        // Wait for the next request to process
        poll(fds_, 2, -1);
        if (fds_[0].revents & POLLIN) {
            break;
        }
    }
    return 0;
}

int PlayerController::nameowner_changed_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *err) {
    const char *name, *old_name, *new_name;
    PlayerController *pc = (PlayerController *)userdata;
    int ret = sd_bus_message_read(m, "sss", &name, &old_name, &new_name);

    std::cout << "name:" << name << " old:" << old_name << strlen(old_name)
              << " New:" << new_name << strlen(new_name) << std::endl;

    std::string mpris_name(name), refname(MPRIS_NAME);
    if (mpris_name.compare(0, 22, refname) == 0) {
        if (strlen(new_name)) {
            std::cout << "MPRIS player service " << name << " Added" << std::endl;
            // Add the service to the player list
            pc->AddPlayerToList(mpris_name);
        } else {
            std::cout << "MPRIS player service " << name << " Removed" << std::endl;
            pc->RemovePlayerFromList(std::string(old_name));
        }
    }
    return 0;
}

int PlayerController::properties_changed_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *err) {
    std::cout << "!!!Property Changed for dbus_name="
              << sd_bus_message_get_sender(m)
              << " member=" << sd_bus_message_get_member(m) << std::endl;
    PlayerController *pc = (PlayerController *)userdata;
    // std::cout<< sd_bus_message_get_signature(m,1) << std::endl;

    const char *object;
    int r = sd_bus_message_read_basic(m, 's', &object);

    if (strcmp(object, "org.mpris.MediaPlayer2.Player") == 0) {
        const char *contents = NULL;
        char type;
        r = sd_bus_message_peek_type(m, &type, &contents);  // has to be a{sv}as

        if (SD_BUS_TYPE_ARRAY == type) {
            r = sd_bus_message_enter_container(m, type, contents);
            if (r < 0) {
                std::cout << "Failed to parse response message" << strerror(-r)
                          << std::endl;
                return r;
            }
            for (;;) {
                r = sd_bus_message_peek_type(m, &type, &contents);  // has to be sv
                if (r < 0)
                    break;
                r = sd_bus_message_enter_container(m, type, contents);
                if (r < 0)
                    break;
                {
                    r = sd_bus_message_read_basic(m, 's', &contents);
                    if (r == 0 || r < 0)
                        break;
                    // Check if the service name matches the mpris format and add to the
                    // player list
                    std::string name(contents);
                    if (name.compare("PlaybackStatus") == 0) {
                        std::cout << "Got PlaybackStatus Property" << contents;
                        r = sd_bus_message_peek_type(
                            m, &type, &contents);  // has to be variant type s
                        if (r < 0)
                            break;
                        r = sd_bus_message_enter_container(m, type, contents);
                        if (r < 0)
                            break;
                        r = sd_bus_message_read_basic(m, 's', &contents);
                        if (r < 0)
                            break;

                        std::cout << "State:" << contents << std::endl;

                        if (strcmp(contents, "Playing") == 0) {
                            pc->UpdatePlayerChange(std::string(sd_bus_message_get_sender(m)));
                        }

                        r = sd_bus_message_exit_container(m);

                        if (pc->active_player_.compare(sd_bus_message_get_sender(m)) == 0)
                            pc->UpdateTrackPlayStatus(contents);
                        if (r < 0)
                            break;
                    }
                    if (name.compare("Metadata") == 0) {
                        std::cout << "Got Metadata Property" << contents << std::endl;

                        if (pc->active_player_.compare(name) == 0)
                            pc->UpdateTrackMetadataChange();
                    }
                    // Skip Processing of the rest of the containers data of variant
                    // type
                    r = sd_bus_message_skip(m, "v");
                }
                r = sd_bus_message_exit_container(m);
            }
            r = sd_bus_message_exit_container(m);
            if (r < 0)
                return r;
        }
    }
    return 0;
}

void PlayerController::Deinit() {
    std::cout << "PlayerController::Deinit()\n";

    eventfd_write(stopfd_, 1ULL);
    stopfd_ = -1;
    thread_.join();

    for (const auto &iter : player_list_) {
        sd_bus_slot_unref(iter.second);
    }
    player_list_.clear();

    sd_bus_slot_unref(nocslot_);
    sd_bus_unref(sdbus_);
}

PlayerController::~PlayerController() = default;
