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

#include "player-controller.h"
#include "adk/log.h"

#include <stdlib.h>
#include <condition_variable>
#include <regex>
#include <tuple>

using namespace std::placeholders;

#define LOGTAG "PLAYER_CONTROLLER "

#define MPRIS_NAME "org.mpris.MediaPlayer2"
#define MPRIS_PLAYER_NAME_POS_START 23

PlayerController::PlayerController(
    adk::audiomanager::IAudioManager &audio_manager)
    : audio_manager_(audio_manager) {
}

void PlayerController::AddListeners() {
    // Add the Command and Status messages which are of interest to the
    // PlayerController with audio manager object
    audio_manager_.AddMessageListener(AdkMessage::kAudioTrackNext,
        std::bind(&PlayerController::HandleAudioTrackNext, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioTrackPrevious,
        std::bind(&PlayerController::HandleAudioTrackPrev, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioTrackPlay,
        std::bind(&PlayerController::HandleAudioTrackPlay, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioTrackPause,
        std::bind(&PlayerController::HandleAudioTrackPause, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioTrackStop,
        std::bind(&PlayerController::HandleAudioTrackStop, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioTrackPlayPauseToggle,
        std::bind(&PlayerController::HandleAudioTrackPlayPause, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioTrackFastForward,
        std::bind(&PlayerController::HandleAudioTrackFastForward, this, _1));
    audio_manager_.AddMessageListener(AdkMessage::kAudioTrackRewind,
        std::bind(&PlayerController::HandleAudioTrackRewind, this, _1));
}

void PlayerController::AddSender() {
}

void PlayerController::HandleAudioTrackNext(const adk::msg::AdkMessage &command) {
    ADK_LOG_DEBUG(LOGTAG "HandleAudioTrackNext\n");
    TrackNext();
}

void PlayerController::HandleAudioTrackPrev(const AdkMessage &command) {
    ADK_LOG_DEBUG(LOGTAG "HandleAudioTrackPrev\n");
    TrackPrevious();
}

void PlayerController::HandleAudioTrackPlay(const AdkMessage &command) {
    ADK_LOG_DEBUG(LOGTAG "HandleAudioTrackPlay\n");
    TrackPlay();
}

void PlayerController::HandleAudioTrackPause(const AdkMessage &command) {
    ADK_LOG_DEBUG(LOGTAG "HandleAudioTrackPause\n");
    TrackPause();
}

void PlayerController::HandleAudioTrackStop(const AdkMessage &command) {
    ADK_LOG_DEBUG(LOGTAG "HandleAudioTrackStop\n");
    TrackStop();
}

void PlayerController::HandleAudioTrackPlayPause(const AdkMessage &command) {
    ADK_LOG_DEBUG(LOGTAG "HandleAudioTrackPlayPause\n");
    TrackPlayToggle();
}

void PlayerController::HandleAudioTrackFastForward(const AdkMessage &command) {
    ADK_LOG_DEBUG(LOGTAG "HandleAudioTrackFastForward\n");
    TrackFastForward();
}

void PlayerController::HandleAudioTrackRewind(const AdkMessage &command) {
    ADK_LOG_DEBUG(LOGTAG "HandleAudioTrackRewind\n");
    TrackRewind();
}

static int method_handler_cb(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    const sd_bus_error *e;

    e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR(LOGTAG "method failed %d : %s\n", sd_bus_error_get_errno(e), e->message);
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
            ADK_LOG_ERROR(LOGTAG "Failed to issue track Next call:\n");
    }
}

void PlayerController::TrackPrevious() {
    int ret = 0;

    if (sdbus_) {
        ret = sd_bus_call_method_async(
            sdbus_, NULL, active_player_.c_str(), "/org/mpris/MediaPlayer2",
            "org.mpris.MediaPlayer2.Player", "Previous", method_handler_cb, NULL, NULL);
        if (ret < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to issue track previous call:\n");
    }
}

void PlayerController::TrackPlay() {
    int ret = 0;

    if (sdbus_) {
        ret = sd_bus_call_method_async(
            sdbus_, NULL, active_player_.c_str(), "/org/mpris/MediaPlayer2",
            "org.mpris.MediaPlayer2.Player", "Play", method_handler_cb, NULL, NULL);
        if (ret < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to issue play call:\n");
    }
}

void PlayerController::TrackPause() {
    int ret = 0;

    if (sdbus_) {
        ret = sd_bus_call_method_async(
            sdbus_, NULL, active_player_.c_str(), "/org/mpris/MediaPlayer2",
            "org.mpris.MediaPlayer2.Player", "Pause", method_handler_cb, NULL, NULL);
        if (ret < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to issue pause call:\n");
    }
}

void PlayerController::TrackStop() {
    int ret = 0;

    if (sdbus_) {
        ret = sd_bus_call_method_async(
            sdbus_, NULL, active_player_.c_str(), "/org/mpris/MediaPlayer2",
            "org.mpris.MediaPlayer2.Player", "Stop", method_handler_cb, NULL, NULL);
        if (ret < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to issue track Stop call:\n");
    }
}

void PlayerController::TrackPlayToggle() {
    int ret = 0;

    if (sdbus_) {
        ret = sd_bus_call_method_async(
            sdbus_, NULL, active_player_.c_str(), "/org/mpris/MediaPlayer2",
            "org.mpris.MediaPlayer2.Player", "PlayPause", method_handler_cb, NULL, NULL);
        if (ret < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to issue track playpause toggle call:\n");
    }
}

void PlayerController::TrackFastForward() {
    int ret = 0;
    double rate = (rate_ < 0) ? 1.0 : rate_ + 1.0;
    if (sdbus_ && active_player_.length()) {
        ret = sd_bus_call_method_async(sdbus_, NULL, active_player_.c_str(), "/org/mpris/MediaPlayer2", "org.freedesktop.DBus.Properties",
            "Set", method_handler_cb, this, "ssv", "org.mpris.MediaPlayer2.Player", "Rate", "d", rate);
        if (ret < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to issue Set Rate Call on Active player: %s\n", active_player_.c_str());
    }
}

void PlayerController::TrackRewind() {
    int ret = 0;
    double rate = (rate_ > 0) ? -1.0 : rate_ - 1.0;
    if (sdbus_ && active_player_.length()) {
        ret = sd_bus_call_method_async(sdbus_, NULL, active_player_.c_str(), "/org/mpris/MediaPlayer2", "org.freedesktop.DBus.Properties",
            "Set", method_handler_cb, this, "ssv", "org.mpris.MediaPlayer2.Player", "Rate", "d", rate);
        if (ret < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to issue Set Rate Call on Active player: %s\n", active_player_.c_str());
    }
}

void PlayerController::UpdateTrackPlayStatus(const char *status) {
    AdkMessage message;
    auto mutable_message = message.mutable_audio_player_status_update();
    mutable_message->set_status(status);
    audio_manager_.SendMessageSignal(message);
}

void PlayerController::UpdateTrackMetadataChange() {
    const auto &iter = player_list_.find(active_player_);
    AdkMessage message;
    auto mutable_message = message.mutable_audio_player_metadata_updated();
    mutable_message->set_player(active_player_);
    mutable_message->set_player_name((iter != player_list_.end()) ? iter->second : "");
    audio_manager_.SendMessageSignal(message);
}

void PlayerController::UpdatePlayerChange(std::string unique_name) {
    const auto &iter = player_list_.find(unique_name);
    active_player_ = unique_name;
    std::string player_name = (iter != player_list_.end()) ? iter->second : "";

    AdkMessage message;
    auto mutable_message = message.mutable_audio_player_updated();
    mutable_message->set_unique_name(unique_name);
    mutable_message->set_player_name(player_name);
    audio_manager_.SendMessageSignal(message);

    std::shared_ptr<adk::audiomanager::EventMsg> msg(new adk::audiomanager::EventMsg());
    strcpy(msg->data.player_changed.player_name, player_name.c_str());
    strcpy(msg->data.player_changed.unique_name, unique_name.c_str());
    audio_manager_.PostEvent(adk::audiomanager::IAudioManager::Event::PlayerChanged, msg);
}

int PlayerController::get_rate_cb(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    const sd_bus_error *e;
    sd_bus_slot *slot = NULL;
    PlayerController *pc = static_cast<PlayerController *>(userdata);
    int ret = 0;

    if (pc == NULL)
        return -1;
    e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR(LOGTAG "Rate get failed %d : %s\n", sd_bus_error_get_errno(e), e->message);
        return -1;
    }

    do {
        double rate;
        std::string unique_name(sd_bus_message_get_sender(m));
        if (pc->active_player_.compare(unique_name) == 0) {
            ret = sd_bus_message_enter_container(m, 'v', "d");
            if (ret < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
                break;
            }

            ret = sd_bus_message_read_basic(m, 'd', &rate);
            if (ret < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
                break;
            }
            ret = sd_bus_message_exit_container(m);
            pc->rate_ = rate;
        }
    } while (false);
    return ret;
}

int PlayerController::playback_status_cb(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    const sd_bus_error *e;
    sd_bus_slot *slot = NULL;
    PlayerController *pc = static_cast<PlayerController *>(userdata);
    int ret = 0;

    if (pc == NULL)
        return -1;

    e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR(LOGTAG "playback_status get failed %d : %s\n", sd_bus_error_get_errno(e), e->message);
        return -1;
    }

    do {
        const char *playback_status;
        // Parse the response message to get the status
        std::string unique_name(sd_bus_message_get_sender(m));

        ret = sd_bus_message_enter_container(m, 'v', "s");
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
            break;
        }

        ret = sd_bus_message_read_basic(m, 's', &playback_status);
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
            break;
        }

        ADK_LOG_INFO(LOGTAG "player status %s\n", playback_status);

        ret = sd_bus_message_exit_container(m);
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
            break;
        }

        // If the player status is playing, set the player as the current player
        if (strcmp(playback_status, "Playing") == 0) {
            pc->UpdatePlayerChange(unique_name);
        }
    } while (false);

    return ret;
}

int PlayerController::AddPlayerToList(std::string player_name, bool async) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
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
                    ADK_LOG_ERROR(LOGTAG "Failed to issue Player status Get async call:\n");

                ret = sd_bus_call_method_async(sdbus_, NULL,
                    player_name.c_str(), "/org/mpris/MediaPlayer2",
                    "org.freedesktop.DBus.Properties", "Get", get_rate_cb, this, "ss",
                    "org.mpris.MediaPlayer2.Player", "Rate");
                if (ret < 0)
                    ADK_LOG_ERROR(LOGTAG "Failed to issue Get Rate async call:\n");

            } else {
                ret = sd_bus_call_method(
                    sdbus_, player_name.c_str(), "/org/mpris/MediaPlayer2",
                    "org.freedesktop.DBus.Properties", "Get", &error, &m, "ss",
                    "org.mpris.MediaPlayer2.Player", "PlaybackStatus");
                if (ret < 0) {
                    ADK_LOG_ERROR(LOGTAG "Failed to issue method call %s\n", error.message);
                    break;
                }

                // Parse the response message to get the status
                std::string unique_name(sd_bus_message_get_sender(m));
                const char *playback_status;

                ret = sd_bus_message_enter_container(m, 'v', "s");
                if (ret < 0) {
                    ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
                    break;
                }

                ret = sd_bus_message_read_basic(m, 's', &playback_status);
                if (ret < 0) {
                    ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
                    break;
                }

                ADK_LOG_INFO(LOGTAG "player status %s\n", playback_status);

                ret = sd_bus_message_exit_container(m);
                if (ret < 0) {
                    ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
                    break;
                }

                // If the player status is playing, set the player as the current player
                if (strcmp(playback_status, "Playing") == 0) {
                    UpdatePlayerChange(unique_name);
                    sd_bus_message_unref(m);
                    // Get an update on Current Player's playback rate
                    ret = sd_bus_call_method(
                        sdbus_, player_name.c_str(), "/org/mpris/MediaPlayer2",
                        "org.freedesktop.DBus.Properties", "Get", &error, &m, "ss",
                        "org.mpris.MediaPlayer2.Player", "Rate");
                    if (ret < 0) {
                        ADK_LOG_ERROR(LOGTAG "Failed to issue method call %s\n", error.message);
                        break;
                    }

                    // Parse the response message to get the status
                    double rate;

                    ret = sd_bus_message_enter_container(m, 'v', "d");
                    if (ret < 0) {
                        ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
                        break;
                    }

                    ret = sd_bus_message_read_basic(m, 'd', &rate);
                    if (ret < 0) {
                        ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
                        break;
                    }
                    ret = sd_bus_message_exit_container(m);
                    if (ret < 0) {
                        ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
                        break;
                    }
                    rate_ = rate;
                }

                player_list_[unique_name] = player_name.substr(MPRIS_PLAYER_NAME_POS_START, player_name.length() - MPRIS_PLAYER_NAME_POS_START);
            }
        }
    } while (0);

    sd_bus_error_free(&error);
    sd_bus_message_unref(m);

    return ret;
}

int PlayerController::RemovePlayerFromList(std::string unique_name) {
    const auto &iter = player_list_.find(unique_name);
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
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;
    const char *contents = NULL;
    int ret;

    do {
        // Connect to the session bus
        sdbus_ = (sd_bus *)audio_manager_.GetDBusConnection();
        if (sdbus_ == NULL) {
            ADK_LOG_ERROR(LOGTAG "Failed to get user bus: %s\n", strerror(-ret));
            break;
        }

        // Get already available player services on the session bus
        ret = sd_bus_call_method(sdbus_, "org.freedesktop.DBus",
            "/org/freedesktop/DBus", "org.freedesktop.DBus",
            "ListNames", &error, &m, NULL);
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to issue method call: %s\n", error.message);
            break;
        }

        ret = sd_bus_message_enter_container(m, 'a', "s");
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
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
                ADK_LOG_INFO(LOGTAG "Got a MPRIS player service %s\n", contents);
                // Add the service to the player list
                AddPlayerToList(name, false);
            }
        }
        ret = sd_bus_message_exit_container(m);
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
            break;
        }

        std::string rule;
        rule = "type='signal',sender='org.freedesktop.DBus',path='/org/freedesktop/DBus',interface='org.freedesktop.DBus',member='NameOwnerChanged'";

        // Create listeners for the nameowner added method to look for new service
        // getting added to the bus
        ret = sd_bus_add_match(sdbus_, NULL, rule.c_str(), nameowner_changed_cb, this);
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to add match for NameOwnerChanged\n");
            break;
        }

        rule = "type='signal',path='/org/mpris/MediaPlayer2',interface='org.freedesktop.DBus.Properties',member='PropertiesChanged'";

        // Add match for the property change sinal on the bus name to handle event changes
        ret = sd_bus_add_match(sdbus_, NULL, rule.c_str(), properties_changed_cb, this);
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to add match for PropertiesChanged\n");
            break;
        }
    } while (0);

    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

int PlayerController::nameowner_changed_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *err) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    const char *name, *old_name, *new_name;
    PlayerController *pc = static_cast<PlayerController *>(userdata);
    int ret = sd_bus_message_read(m, "sss", &name, &old_name, &new_name);

    ADK_LOG_DEBUG(LOGTAG "name: %s old: %s %zu New: %s %zu\n", name, old_name, strlen(old_name), new_name, strlen(new_name));

    std::string mpris_name(name), refname(MPRIS_NAME);
    if (mpris_name.compare(0, 22, refname) == 0) {
        if (strlen(new_name)) {
            ADK_LOG_INFO(LOGTAG "MPRIS player service %s Added\n", name);
            std::string player_name = name;
            // Add the service to the player list
            pc->player_list_[new_name] = player_name.substr(MPRIS_PLAYER_NAME_POS_START, player_name.length() - MPRIS_PLAYER_NAME_POS_START);
            pc->AddPlayerToList(mpris_name, true);
        } else {
            ADK_LOG_INFO(LOGTAG "MPRIS player service %s Removed\n", name);
            pc->RemovePlayerFromList(std::string(old_name));
        }
    }
    return 0;
}

int PlayerController::properties_changed_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *err) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    PlayerController *pc = static_cast<PlayerController *>(userdata);
    const char *name = sd_bus_message_get_sender(m);

    std::string unique_name(name);

    ADK_LOG_NOTICE(LOGTAG "!!!Property Changed for dbus_name = %s member = %s\n",
        name, sd_bus_message_get_member(m));

    const char *object;
    int r = sd_bus_message_read_basic(m, 's', &object);

    if (strcmp(object, "org.mpris.MediaPlayer2.Player") == 0) {
        const char *contents = NULL;
        char type;
        r = sd_bus_message_peek_type(m, &type, &contents);  // has to be a{sv}as

        if (SD_BUS_TYPE_ARRAY == type) {
            r = sd_bus_message_enter_container(m, type, contents);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-r));
                return 0;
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
                        ADK_LOG_DEBUG(LOGTAG "Got PlaybackStatus Property %s\n", contents);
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

                        ADK_LOG_DEBUG(LOGTAG "State: %s\n", contents);

                        if ((strcmp(contents, "Playing") == 0) && (pc->active_player_ != unique_name)) {
                            pc->UpdatePlayerChange(unique_name);
                            // Get the playback Rate of updated active player
                            sd_bus_call_method_async(pc->sdbus_, NULL, unique_name.c_str(), "/org/mpris/MediaPlayer2", "org.freedesktop.DBus.Properties",
                                "Get", PlayerController::get_rate_cb, pc, "ss", "org.mpris.MediaPlayer2.Player", "Rate");
                        }
                        if (pc->active_player_.compare(unique_name) == 0) {
                            pc->UpdateTrackPlayStatus(contents);
                        }

                        r = sd_bus_message_exit_container(m);

                        if (r < 0)
                            break;
                    } else if (name.compare("Metadata") == 0) {
                        ADK_LOG_DEBUG(LOGTAG "Got Metadata Property: %s\n", contents);

                        if (pc->active_player_.compare(unique_name) == 0)
                            pc->UpdateTrackMetadataChange();
                    } else if (name.compare("Rate") == 0) {
                        ADK_LOG_DEBUG(LOGTAG "Got %s Property change\n", name.c_str());
                        if (pc->active_player_.compare(unique_name) == 0) {
                            // update the current rate of the active player
                            double rate = 1.0;
                            r = sd_bus_message_peek_type(
                                m, &type, &contents);
                            if (r < 0)
                                break;
                            r = sd_bus_message_enter_container(m, type, contents);
                            if (r < 0)
                                break;
                            r = sd_bus_message_read_basic(m, 'd', &rate);
                            if (r < 0)
                                break;
                            r = sd_bus_message_exit_container(m);
                            pc->rate_ = rate;
                        }
                    }
                    // Skip Processing of the rest of the containers data of variant
                    // type
                    r = sd_bus_message_skip(m, "v");
                }
                r = sd_bus_message_exit_container(m);
            }
            r = sd_bus_message_exit_container(m);
        }
    }
    return 0;
}

void PlayerController::Deinit() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    player_list_.clear();
}

PlayerController::~PlayerController() = default;
