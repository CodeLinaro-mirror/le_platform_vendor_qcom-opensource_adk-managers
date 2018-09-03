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
#include "adk/log.h"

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
                ADK_LOG_DEBUG(" %u", n);

            } else if (type == SD_BUS_TYPE_VARIANT) {
                ADK_LOG_DEBUG(" %s", contents);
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

        ADK_LOG_DEBUG(" ");

        switch (type) {
            case SD_BUS_TYPE_BYTE:
                ADK_LOG_DEBUG("%hhu", basic_data.u8);
                break;
            case SD_BUS_TYPE_BOOLEAN:
                ADK_LOG_DEBUG("%d", basic_data.i);
                break;
            case SD_BUS_TYPE_INT16:
                ADK_LOG_DEBUG("%hd", basic_data.s16);
                break;
            case SD_BUS_TYPE_UINT16:
                ADK_LOG_DEBUG("%hu", basic_data.u16);
                break;
            case SD_BUS_TYPE_INT32:
                ADK_LOG_DEBUG("%d", basic_data.s32);
                break;
            case SD_BUS_TYPE_UINT32:
                ADK_LOG_DEBUG("%u", basic_data.u32);
                break;
            case SD_BUS_TYPE_INT64:
                ADK_LOG_DEBUG("%ld", basic_data.s64);
                break;
            case SD_BUS_TYPE_UINT64:
                ADK_LOG_DEBUG("%lu", basic_data.u64);
                break;
            case SD_BUS_TYPE_DOUBLE:
                ADK_LOG_DEBUG("%lf", basic_data.d64);
                break;
            case SD_BUS_TYPE_STRING:
            case SD_BUS_TYPE_OBJECT_PATH:
            case SD_BUS_TYPE_SIGNATURE: {
                const char *b = NULL;
                b = basic_data.string;
                if (!b)
                    return -1;
                ADK_LOG_DEBUG("\" %s \"", b);
                break;
            }
            case SD_BUS_TYPE_UNIX_FD:
                ADK_LOG_DEBUG("%d", basic_data.i);
                break;
            default:
                ADK_LOG_DEBUG("Unknown basic type.\n");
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
    ADK_LOG_DEBUG("HandleAudioTrackNext\n");
    TrackNext();
}

void PlayerController::HandleAudioTrackPrev(
    adk::ipc::Emitter::AdkMessageSignalPayload &command) {
    ADK_LOG_DEBUG("HandleAudioTrackPrev\n");
    TrackPrevious();
}

void PlayerController::HandleAudioTrackPlay(
    adk::ipc::Emitter::AdkMessageSignalPayload &command) {
    ADK_LOG_DEBUG("HandleAudioTrackPlay\n");
    TrackPlay();
}

void PlayerController::HandleAudioTrackPause(
    adk::ipc::Emitter::AdkMessageSignalPayload &command) {
    ADK_LOG_DEBUG("HandleAudioTrackPause\n");
    TrackPause();
}

void PlayerController::HandleAudioTrackStop(
    adk::ipc::Emitter::AdkMessageSignalPayload &command) {
    ADK_LOG_DEBUG("HandleAudioTrackStop\n");
    TrackStop();
}

void PlayerController::HandleAudioTrackPlayPause(
    adk::ipc::Emitter::AdkMessageSignalPayload &command) {
    ADK_LOG_DEBUG("HandleAudioTrackPlayPause\n");
    TrackPlayToggle();
}

static int method_handler_cb(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    const sd_bus_error *e;

    e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR("method failed %d : %s\n", sd_bus_error_get_errno(e), e->message);
    }
    return 1;
}

void PlayerController::TrackNext() {
    int ret = 0;

    if (sdbus_) {
        ret = sd_bus_call_method_async(
            sdbus_, NULL, active_player_.c_str(), "/org/mpris/MediaPlayer2",
            "org.mpris.MediaPlayer2.Player", "Next", method_handler_cb, NULL, NULL);
        if (ret < 0)
            ADK_LOG_ERROR("Failed to issue track Next call:\n");
    }
}

void PlayerController::TrackPrevious() {
    int ret = 0;

    if (sdbus_) {
        ret = sd_bus_call_method_async(
            sdbus_, NULL, active_player_.c_str(), "/org/mpris/MediaPlayer2",
            "org.mpris.MediaPlayer2.Player", "Previous", method_handler_cb, NULL, NULL);
        if (ret < 0)
            ADK_LOG_ERROR("Failed to issue track previous call:\n");
    }
}

void PlayerController::TrackPlay() {
    int ret = 0;

    if (sdbus_) {
        ret = sd_bus_call_method_async(
            sdbus_, NULL, active_player_.c_str(), "/org/mpris/MediaPlayer2",
            "org.mpris.MediaPlayer2.Player", "Play", method_handler_cb, NULL, NULL);
        if (ret < 0)
            ADK_LOG_ERROR("Failed to issue play call:\n");
    }
}

void PlayerController::TrackPause() {
    int ret = 0;

    if (sdbus_) {
        ret = sd_bus_call_method_async(
            sdbus_, NULL, active_player_.c_str(), "/org/mpris/MediaPlayer2",
            "org.mpris.MediaPlayer2.Player", "Pause", method_handler_cb, NULL, NULL);
        if (ret < 0)
            ADK_LOG_ERROR("Failed to issue pause call:\n");
    }
}

void PlayerController::TrackStop() {
    int ret = 0;

    if (sdbus_) {
        ret = sd_bus_call_method_async(
            sdbus_, NULL, active_player_.c_str(), "/org/mpris/MediaPlayer2",
            "org.mpris.MediaPlayer2.Player", "Stop", method_handler_cb, NULL, NULL);
        if (ret < 0)
            ADK_LOG_ERROR("Failed to issue track Stop call:\n");
    }
}

void PlayerController::TrackPlayToggle() {
    int ret = 0;

    if (sdbus_) {
        ret = sd_bus_call_method_async(
            sdbus_, NULL, active_player_.c_str(), "/org/mpris/MediaPlayer2",
            "org.mpris.MediaPlayer2.Player", "PlayPause", method_handler_cb, NULL, NULL);
        if (ret < 0)
            ADK_LOG_ERROR("Failed to issue track playpause toggle call:\n");
    }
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

int PlayerController::playback_status_cb(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    const sd_bus_error *e;
    sd_bus_slot *slot = NULL;
    PlayerController *pc = static_cast<PlayerController *>(userdata);
    int ret = 0;

    if (pc == NULL)
        return -1;

    e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR("method failed %d : %s\n", sd_bus_error_get_errno(e), e->message);
        return -1;
    }

    do {
        const char *playback_status;
        // Parse the response message to get the status
        std::string unique_name(sd_bus_message_get_sender(m));

        ret = sd_bus_message_enter_container(m, 'v', "s");
        if (ret < 0) {
            ADK_LOG_ERROR("Failed to parse response message %s\n", strerror(-ret));
            break;
        }

        ret = sd_bus_message_read_basic(m, 's', &playback_status);
        if (ret < 0) {
            ADK_LOG_ERROR("Failed to parse response message %s\n", strerror(-ret));
            break;
        }

        ADK_LOG_INFO("player status %s\n", playback_status);

        ret = sd_bus_message_exit_container(m);
        if (ret < 0) {
            ADK_LOG_ERROR("Failed to parse response message %s\n", strerror(-ret));
            break;
        }

        // If the player status is playing, set the player as the current player
        if (strcmp(playback_status, "Playing") == 0) {
            pc->UpdatePlayerChange(unique_name);
        }

        pc->player_list_.push_back(unique_name);
    } while (false);

    return ret;
}

int PlayerController::AddPlayerToList(std::string player_name, bool async) {
    int ret;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;
    sd_bus_slot *slot = NULL;

    do {
        // create a playerinfo object and add to the list
        // Get the status of the service
        if (sdbus_) {
            if (async) {
                ret = sd_bus_call_method_async(sdbus_, NULL,
                    player_name.c_str(), "/org/mpris/MediaPlayer2",
                    "org.freedesktop.DBus.Properties", "Get", playback_status_cb, this, "ss",
                    "org.mpris.MediaPlayer2.Player", "PlaybackStatus");
                if (ret < 0)
                    ADK_LOG_ERROR("Failed to issue Player status Get async call:\n");
            } else {
                ret = sd_bus_call_method(
                    sdbus_, player_name.c_str(), "/org/mpris/MediaPlayer2",
                    "org.freedesktop.DBus.Properties", "Get", &error, &m, "ss",
                    "org.mpris.MediaPlayer2.Player", "PlaybackStatus");
                if (ret < 0) {
                    ADK_LOG_ERROR("Failed to issue method call %s\n", error.message);
                    break;
                }

                // Parse the response message to get the status
                std::string unique_name(sd_bus_message_get_sender(m));
                const char *playback_status;

                ret = sd_bus_message_enter_container(m, 'v', "s");
                if (ret < 0) {
                    ADK_LOG_ERROR("Failed to parse response message %s\n", strerror(-ret));
                    break;
                }

                ret = sd_bus_message_read_basic(m, 's', &playback_status);
                if (ret < 0) {
                    ADK_LOG_ERROR("Failed to parse response message %s\n", strerror(-ret));
                    break;
                }

                ADK_LOG_INFO("player status %s\n", playback_status);

                ret = sd_bus_message_exit_container(m);
                if (ret < 0) {
                    ADK_LOG_ERROR("Failed to parse response message %s\n", strerror(-ret));
                    break;
                }

                // If the player status is playing, set the player as the current player
                if (strcmp(playback_status, "Playing") == 0) {
                    UpdatePlayerChange(unique_name);
                }

                player_list_.push_back(unique_name);
            }
        }
    } while (0);

    sd_bus_error_free(&error);
    sd_bus_message_unref(m);

    return ret;
}

int PlayerController::RemovePlayerFromList(std::string unique_name) {
    const auto &iter = std::find(std::begin(player_list_), std::end(player_list_), unique_name);
    if (iter != std::end(player_list_)) {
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
        sdbus_ = (sd_bus *)audio_manager_.GetDBusConnection();
        if (sdbus_ == NULL) {
            ADK_LOG_ERROR("Failed to get to user bus: %s\n", strerror(-ret));
            break;
        }

        // Get already available player services on the session bus
        ret = sd_bus_call_method(sdbus_, "org.freedesktop.DBus",
            "/org/freedesktop/DBus", "org.freedesktop.DBus",
            "ListNames", &error, &m, NULL);
        if (ret < 0) {
            ADK_LOG_ERROR("Failed to issue method call: %s\n", error.message);
            break;
        }

        ret = sd_bus_message_enter_container(m, 'a', "s");
        if (ret < 0) {
            ADK_LOG_ERROR("Failed to parse response message %s\n", strerror(-ret));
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
                ADK_LOG_INFO("Got a MPRIS player service %s\n", contents);
                // Add the service to the player list
                AddPlayerToList(name, false);
            }
        }
        ret = sd_bus_message_exit_container(m);
        if (ret < 0) {
            ADK_LOG_ERROR("Failed to parse response message %s\n", strerror(-ret));
            break;
        }

        // Create listeners for the nameowner added method to look for new service
        // getting added to the bus
        ret = sd_bus_add_match(sdbus_, &noc_slot_,
            "type='signal',sender='org.freedesktop.DBus',path='/org/freedesktop/"
            "DBus',interface='org.freedesktop.DBus',member='NameOwnerChanged'",
            nameowner_changed_cb, this);
        if (ret < 0) {
            ADK_LOG_ERROR("Failed to add match\n");
            break;
        }

        std::string rule;
        rule = "type='signal',path='/org/mpris/MediaPlayer2',interface='org.freedesktop.DBus.Properties',member='PropertiesChanged'";

        // Add match for the property change sinal on the bus name to handle event changes
        ret = sd_bus_add_match(sdbus_, &prop_changed_slot_, rule.c_str(), properties_changed_cb, this);
        if (ret < 0) {
            ADK_LOG_ERROR("Failed to add match\n");
            break;
        }
    } while (0);

    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

int PlayerController::nameowner_changed_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *err) {
    const char *name, *old_name, *new_name;
    PlayerController *pc = (PlayerController *)userdata;
    int ret = sd_bus_message_read(m, "sss", &name, &old_name, &new_name);

    ADK_LOG_DEBUG("name: %s old: %s %d New: %s %d\n", name, old_name, strlen(old_name), new_name, strlen(new_name));

    std::string mpris_name(name), refname(MPRIS_NAME);
    if (mpris_name.compare(0, 22, refname) == 0) {
        if (strlen(new_name)) {
            ADK_LOG_INFO("MPRIS player service %s Added\n", name);
            // Add the service to the player list
            pc->AddPlayerToList(mpris_name, true);
        } else {
            ADK_LOG_INFO("MPRIS player service %s Removed\n", name);
            pc->RemovePlayerFromList(std::string(old_name));
        }
    }
    return 0;
}

int PlayerController::properties_changed_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *err) {
    PlayerController *pc = (PlayerController *)userdata;
    const char *name = sd_bus_message_get_sender(m);

    std::string unique_name(name);

    const auto &iter = std::find(std::begin(pc->player_list_), std::end(pc->player_list_), unique_name);

    if (iter == std::end(pc->player_list_)) {
        ADK_LOG_INFO("Added Player to list %s\n", name);
        // Add the player to the player list
        pc->player_list_.push_back(unique_name);
    }

    ADK_LOG_NOTICE("!!!Property Changed for dbus_name = %s member = %s\n",
        sd_bus_message_get_sender(m), sd_bus_message_get_member(m));

    const char *object;
    int r = sd_bus_message_read_basic(m, 's', &object);

    if (strcmp(object, "org.mpris.MediaPlayer2.Player") == 0) {
        const char *contents = NULL;
        char type;
        r = sd_bus_message_peek_type(m, &type, &contents);  // has to be a{sv}as

        if (SD_BUS_TYPE_ARRAY == type) {
            r = sd_bus_message_enter_container(m, type, contents);
            if (r < 0) {
                ADK_LOG_ERROR("Failed to parse response message %s\n", strerror(-r));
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
                        ADK_LOG_DEBUG("Got PlaybackStatus Property %s\n", contents);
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

                        ADK_LOG_DEBUG("State: %s\n", contents);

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
                        ADK_LOG_DEBUG("Got Metadata Property: %s\n", contents);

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
    ADK_LOG_DEBUG("PlayerController::Deinit()\n");

    player_list_.clear();

    if (noc_slot_) {
        sd_bus_slot_unref(noc_slot_);
        noc_slot_ = NULL;
    }

    if (prop_changed_slot_) {
        sd_bus_slot_unref(prop_changed_slot_);
        prop_changed_slot_ = NULL;
    }
}

PlayerController::~PlayerController() = default;
