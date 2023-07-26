/*
 * Copyright (c) 2019, 2020-2021, The Linux Foundation. All rights reserved.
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
/*
 * Changes from Qualcomm Innovation Center are provided under the following license:
 *
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

/*************************************************************
 *  @file    player-controller-sdbus.cc
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#include <systemd/sd-bus.h>
#include "adk/log.h"
#include "player-controller.h"

#define LOGTAG "PLAYER_CONTROLLER_SDBUS "

struct Private {
    Private(PlayerController *pc) {
        player_controller_ = pc;
    }

    sd_bus *sdbus_connection_ = nullptr;
    std::mutex *session_bus_mtx_ = NULL;
    sd_bus_slot *slot_;
    PlayerController *player_controller_;
};

static int method_handler_cb(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    const sd_bus_error *e;

    e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR(LOGTAG "method failed %d : %s\n", sd_bus_error_get_errno(e), e->message);
    }
    return 1;
}

static int get_rate_cb(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    const sd_bus_error *e;
    auto pc_dbus = (PlayerControllerDBus *)userdata;
    int ret = 0;

    if (pc_dbus == NULL)
        return -1;
    e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR(LOGTAG "Rate get failed %d : %s\n", sd_bus_error_get_errno(e), e->message);
        return -1;
    }

    do {
        double rate;
        std::string unique_name(sd_bus_message_get_sender(m));
        if (pc_dbus->GetActivePlayer().compare(unique_name) == 0) {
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
            pc_dbus->SetPlaybackRate(rate);
        }
    } while (false);
    return ret;
}

static int playback_status_cb(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    const sd_bus_error *e;
    auto pc_dbus = (PlayerControllerDBus *)userdata;
    int ret = 0;

    if (pc_dbus == NULL)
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
            pc_dbus->UpdatePlayerChange(unique_name);
        }
    } while (false);

    return ret;
}

static int get_gst_pipeline_delay_cb(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    const sd_bus_error *e;
    auto pc_dbus = (PlayerControllerDBus *)userdata;
    int ret = 0;

    if (pc_dbus == NULL)
        return -1;
    e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR(LOGTAG "GSTPipelineDelay get failed %d : %s\n", sd_bus_error_get_errno(e), e->message);
        return -1;
    }

    do {
        uint64_t delay;
        std::string unique_name(sd_bus_message_get_sender(m));

        ret = sd_bus_message_enter_container(m, 'v', "t");
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
            break;
        }

        ret = sd_bus_message_read_basic(m, 't', &delay);
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
            break;
        }

        ADK_LOG_INFO(LOGTAG "player delay %" PRIu64, delay);

        ret = sd_bus_message_exit_container(m);
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
            break;
        }
        pc_dbus->UpdateGSTPipelineDelay(unique_name, delay);

    } while (false);
    return ret;
}

static int nameowner_changed_cb(sd_bus_message *m, void *userdata, sd_bus_error *err) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    const char *name = "", *new_owner = "", *old_owner = "";
    auto pc_dbus = (PlayerControllerDBus *)userdata;

    int ret = sd_bus_message_read(m, "sss", &name, &new_owner, &old_owner);
    ADK_LOG_DEBUG(LOGTAG "\nname: %s \nnew_owner: %s \nold_owner: %s\n", name, new_owner, old_owner);

    std::string mpris_name(name), refname(MPRIS_NAME);
    if (mpris_name.compare(0, 22, refname) == 0) {
        if (strlen(old_owner)) {
            ADK_LOG_INFO(LOGTAG "MPRIS player service %s Added\n", name);
            std::string player_name = name;
            // Add the service to the player list
            pc_dbus->UpdatePlayerList(old_owner,
                player_name.substr(MPRIS_PLAYER_NAME_POS_START, player_name.length() - MPRIS_PLAYER_NAME_POS_START));
            pc_dbus->AddPlayerToList(mpris_name, true);
        } else {
            ADK_LOG_INFO(LOGTAG "MPRIS player service %s Removed\n", name);
            pc_dbus->RemovePlayerFromList(std::string(new_owner));
        }
    }

    return 0;
}

static int properties_changed_cb(sd_bus_message *m, void *userdata, sd_bus_error *err) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    auto pc_dbus = (PlayerControllerDBus *)userdata;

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
                        r = sd_bus_message_peek_type(m, &type, &contents);  // has to be variant type s
                        if (r < 0)
                            break;
                        r = sd_bus_message_enter_container(m, type, contents);
                        if (r < 0)
                            break;
                        r = sd_bus_message_read_basic(m, 's', &contents);
                        if (r < 0)
                            break;

                        ADK_LOG_DEBUG(LOGTAG "State: %s\n", contents);

                        if ((strcmp(contents, "Playing") == 0) && (pc_dbus->GetActivePlayer() != unique_name)) {
                            pc_dbus->UpdatePlayerChange(unique_name);
                            // Get the playback Rate of updated active player
                            sd_bus_call_method_async(pc_dbus->priv_->sdbus_connection_, NULL, unique_name.c_str(), "/org/mpris/MediaPlayer2", "org.freedesktop.DBus.Properties",
                                "Get", get_rate_cb, userdata, "ss", "org.mpris.MediaPlayer2.Player", "Rate");
                        }
                        if (pc_dbus->GetActivePlayer().compare(unique_name) == 0) {
                            pc_dbus->UpdateTrackPlayStatus(contents);
                        }

                        r = sd_bus_message_exit_container(m);

                        if (r < 0)
                            break;
                    } else if (name.compare("Metadata") == 0) {
                        ADK_LOG_DEBUG(LOGTAG "Got Metadata Property: %s\n", contents);

                        if (pc_dbus->GetActivePlayer().compare(unique_name) == 0)
                            pc_dbus->UpdateTrackMetadataChange();
                    } else if (name.compare("Rate") == 0) {
                        ADK_LOG_DEBUG(LOGTAG "Got %s Property change\n", name.c_str());
                        if (pc_dbus->GetActivePlayer().compare(unique_name) == 0) {
                            // update the current rate of the active player
                            double rate = 1.0;
                            r = sd_bus_message_peek_type(m, &type, &contents);
                            if (r < 0)
                                break;
                            r = sd_bus_message_enter_container(m, type, contents);
                            if (r < 0)
                                break;
                            r = sd_bus_message_read_basic(m, 'd', &rate);
                            if (r < 0)
                                break;
                            r = sd_bus_message_exit_container(m);
                            pc_dbus->SetPlaybackRate(rate);
                        }
                    } else if (name.compare("GSTPipelineDelay") == 0) {
                        ADK_LOG_DEBUG(LOGTAG "Got %s Property change\n", name.c_str());

                        // update the pipeline delay of the player
                        uint64_t delay;
                        r = sd_bus_message_peek_type(m, &type, &contents);
                        if (r < 0)
                            break;
                        r = sd_bus_message_enter_container(m, type, contents);
                        if (r < 0)
                            break;
                        r = sd_bus_message_read_basic(m, 't', &delay);
                        if (r < 0)
                            break;
                        r = sd_bus_message_exit_container(m);

                        pc_dbus->UpdateGSTPipelineDelay(unique_name, delay);
                    } else if (name == "TTPOffset") {
                        ADK_LOG_DEBUG(LOGTAG "Got %s Property change\n", name.c_str());

                        // update the pipeline delay of the player
                        uint64_t ttp_offset, pipeline_delay;
                        sd_bus_message_enter_container(m, SD_BUS_TYPE_VARIANT , "(tt)");
                        if (r < 0) {
                            break;
                        }
                        r = sd_bus_message_read(m, "(tt)", &ttp_offset, &pipeline_delay);
                        if (r < 0) {
                            break;
                        }
                        r = sd_bus_message_exit_container(m);

                        pc_dbus->SetTTPOffset(unique_name, ttp_offset, pipeline_delay);
                    } else if (name == "drift") {
                        ADK_LOG_DEBUG(LOGTAG "Got %s Property change\n", name.c_str());
                        double drift_value;
                        r = sd_bus_message_enter_container(m, SD_BUS_TYPE_VARIANT , "d");
                        if (r < 0) {
                            break;
                        }
                        r = sd_bus_message_read(m, "d", &drift_value);
                        if (r < 0) {
                            break;
                        }
                        r = sd_bus_message_exit_container(m);

                        ADK_LOG_DEBUG(LOGTAG "drift value = %lf", drift_value);

                        pc_dbus->SetDriftValue(unique_name, drift_value);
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

PlayerControllerDBus::PlayerControllerDBus(PlayerController *pc) {
    priv_ = std::make_shared<Private>(pc);
}

int PlayerControllerDBus::RemovePlayerFromList(std::string unique_name) {
    return priv_->player_controller_->RemovePlayerFromList(unique_name);
}

void PlayerControllerDBus::UpdatePlayerList(std::string old_owner, std::string name) {
    priv_->player_controller_->player_list_[old_owner] = name;
}

void PlayerControllerDBus::UpdatePlayerChange(std::string player_name) {
    priv_->player_controller_->UpdatePlayerChange(player_name);
}

void PlayerControllerDBus::UpdateTrackPlayStatus(const char *status) {
    priv_->player_controller_->UpdateTrackPlayStatus(status);
}

void PlayerControllerDBus::UpdateTrackMetadataChange() {
    priv_->player_controller_->UpdateTrackMetadataChange();
}

void PlayerControllerDBus::UpdateGSTPipelineDelay(std::string unique_name, uint64_t delay) {
    priv_->player_controller_->UpdateGSTPipelineDelay(unique_name, delay);
}

void PlayerControllerDBus::SetTTPOffset(std::string unique_name, uint64_t ttp_offset, uint64_t pipeline_delay) {
    priv_->player_controller_->SetTTPOffset(unique_name, ttp_offset, pipeline_delay);
}

void PlayerControllerDBus::SetDriftValue(std::string unique_name, double drift_value) {
    priv_->player_controller_->SetDriftValue(unique_name, drift_value);
}

std::string PlayerControllerDBus::GetActivePlayer() {
    return priv_->player_controller_->active_player_;
}

void PlayerControllerDBus::SetPlaybackRate(double rate) {
    priv_->player_controller_->rate_ = rate;
}

void PlayerControllerDBus::PlayerControllerDBusInit() {
    priv_->sdbus_connection_ = static_cast<sd_bus *>(priv_->player_controller_->audio_manager_.GetDBusConnection(adk::audiomanager::DBusConnectionType::SESSION_BUS));
    priv_->session_bus_mtx_ = static_cast<std::mutex *>(priv_->player_controller_->audio_manager_.GetDBusProcessThreadMutex(adk::audiomanager::DBusConnectionType::SESSION_BUS));

    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;
    const char *contents = NULL;

    do {
        if (priv_->sdbus_connection_ == NULL) {
            ADK_LOG_ERROR(LOGTAG "Failed to get user bus: \n");
            break;
        }

        // Get already available player services on the session bus
        int ret = sd_bus_call_method(priv_->sdbus_connection_, "org.freedesktop.DBus",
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
                priv_->player_controller_->AddPlayerToList(name, false);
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
        ret = sd_bus_add_match(priv_->sdbus_connection_, NULL, rule.c_str(), nameowner_changed_cb, this);
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to add match for NameOwnerChanged\n");
            break;
        }

        rule = "type='signal',path='/org/mpris/MediaPlayer2',interface='org.freedesktop.DBus.Properties',member='PropertiesChanged'";

        // Add match for the property change sinal on the bus name to handle event changes
        ret = sd_bus_add_match(priv_->sdbus_connection_, NULL, rule.c_str(), properties_changed_cb, this);
        if (ret < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to add match for PropertiesChanged\n");
            break;
        }
    } while (0);

    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

void PlayerControllerDBus::PlayerControllerDBusDeInit() {
    if (priv_->slot_)
        sd_bus_slot_unref(priv_->slot_);

    if (priv_->session_bus_mtx_)
        priv_->session_bus_mtx_ = NULL;
}

void PlayerControllerDBus::CallMPRISMethod(std::string method_name) {
    int ret = 0;

    if (priv_->sdbus_connection_) {
        ret = sd_bus_call_method_async(
            priv_->sdbus_connection_, NULL, priv_->player_controller_->active_player_.c_str(), "/org/mpris/MediaPlayer2",
            "org.mpris.MediaPlayer2.Player", method_name.c_str(), method_handler_cb, NULL, NULL);
        if (ret < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to issue method call for %s\n", method_name.c_str());
    }
}

void PlayerControllerDBus::SetRateMPRIS(double rate) {
    if (priv_->sdbus_connection_ && priv_->player_controller_->active_player_.length()) {
        int ret = sd_bus_call_method_async(priv_->sdbus_connection_, NULL, priv_->player_controller_->active_player_.c_str(), "/org/mpris/MediaPlayer2", "org.freedesktop.DBus.Properties",
            "Set", method_handler_cb, this, "ssv", "org.mpris.MediaPlayer2.Player", "Rate", "d", rate);

        if (ret < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to issue Set Rate Call on Active player: %s\n", priv_->player_controller_->active_player_.c_str());
    }
}

int PlayerControllerDBus::AddPlayerToList(std::string player_name, bool async) {
    int ret = -1;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;

    do {
        // create a playerinfo object and add to the list
        // Get the status of the service
        if (priv_->sdbus_connection_) {
            if (async) {
                ret = sd_bus_call_method_async(priv_->sdbus_connection_, NULL,
                    player_name.c_str(), "/org/mpris/MediaPlayer2",
                    "org.freedesktop.DBus.Properties", "Get", playback_status_cb, this, "ss",
                    "org.mpris.MediaPlayer2.Player", "PlaybackStatus");
                if (ret < 0)
                    ADK_LOG_ERROR(LOGTAG "Failed to issue Player status Get async call:\n");

                ret = sd_bus_call_method_async(priv_->sdbus_connection_, NULL,
                    player_name.c_str(), "/org/mpris/MediaPlayer2",
                    "org.freedesktop.DBus.Properties", "Get", get_rate_cb, this, "ss",
                    "org.mpris.MediaPlayer2.Player", "Rate");
                if (ret < 0)
                    ADK_LOG_ERROR(LOGTAG "Failed to issue Get Rate async call:\n");

                ret = sd_bus_call_method_async(priv_->sdbus_connection_, NULL,
                    player_name.c_str(), "/org/mpris/MediaPlayer2",
                    "org.freedesktop.DBus.Properties", "Get", get_gst_pipeline_delay_cb, this, "ss",
                    "org.mpris.MediaPlayer2.Player", "GSTPipelineDelay");
                if (ret < 0)
                    ADK_LOG_ERROR(LOGTAG "Failed to issue Get GSTPipelineDelay async call:\n");

            } else {
                ret = sd_bus_call_method(
                    priv_->sdbus_connection_, player_name.c_str(), "/org/mpris/MediaPlayer2",
                    "org.freedesktop.DBus.Properties", "Get", &error, &m, "ss",
                    "org.mpris.MediaPlayer2.Player", "PlaybackStatus");
                if (ret < 0) {
                    ADK_LOG_ERROR(LOGTAG "Failed to issue method call %s\n", error.message);
                    break;
                }

                // Parse the response message to get the status
                std::string unique_name(sd_bus_message_get_sender(m));
                const char *playback_status;

                UpdatePlayerList(unique_name,
                    player_name.substr(MPRIS_PLAYER_NAME_POS_START, player_name.length() - MPRIS_PLAYER_NAME_POS_START));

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
                    priv_->player_controller_->UpdatePlayerChange(unique_name);
                    sd_bus_message_unref(m);
                    // Get an update on Current Player's playback rate
                    ret = sd_bus_call_method(
                        priv_->sdbus_connection_, player_name.c_str(), "/org/mpris/MediaPlayer2",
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
                    priv_->player_controller_->rate_ = rate;
                }

                // Get an update on Player's GST Pipeline Delay
                ret = sd_bus_call_method(
                    priv_->sdbus_connection_, player_name.c_str(), "/org/mpris/MediaPlayer2",
                    "org.freedesktop.DBus.Properties", "Get", &error, &m, "ss",
                    "org.mpris.MediaPlayer2.Player", "GSTPipelineDelay");
                if (ret < 0) {
                    ADK_LOG_ERROR(LOGTAG "Failed to issue method call %s\n", error.message);
                    break;
                }
                // Parse the response message to get the value
                uint64_t delay;

                ret = sd_bus_message_enter_container(m, 'v', "t");
                if (ret < 0) {
                    ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
                    break;
                }
                ret = sd_bus_message_read_basic(m, 't', &delay);
                if (ret < 0) {
                    ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
                    break;
                }
                ret = sd_bus_message_exit_container(m);
                if (ret < 0) {
                    ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-ret));
                    break;
                }
                UpdateGSTPipelineDelay(unique_name, delay);

            }
        }
    } while (0);

    sd_bus_error_free(&error);
    sd_bus_message_unref(m);

    return ret;
}
