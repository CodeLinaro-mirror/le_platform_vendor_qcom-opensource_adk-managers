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
#include "adk/log.h"

#include <stdlib.h>
#include <condition_variable>
#include <regex>
#include <tuple>

using namespace std::placeholders;

#define MPRIS_NAME "org.mpris.MediaPlayer2"
#define MPRIS_PLAYER_NAME_POS_START 23

const char *BLUEZ_ADAPTER1_INTF = "org.bluez.Adapter1";
const char *BLUEZ_MEDIAPLAYER1_INTF = "org.bluez.MediaPlayer1";
const char *BLUEZ_MEDIACONTROL1_INTF = "org.bluez.MediaControl1";
const char *BLUEZ_DEVICE1_INTF = "org.bluez.Device1";

const char *BT_INTF_ADD_MATCH =
    "type='signal',sender='org.bluez',path='/',"
    "interface='org.freedesktop.DBus.ObjectManager',member='InterfacesAdded'";

const char *BT_INTF_REM_MATCH =
    "type='signal',sender='org.bluez',path='/',"
    "interface='org.freedesktop.DBus.ObjectManager',member='InterfacesRemoved'";

const char *BT_INTF_PROP_CHANGED_MATCH =
    "type='signal',sender='org.bluez',"
    "interface='org.freedesktop.DBus.Properties',"
    "member='PropertiesChanged'";

const char *AVRCPCT_SERVICE_SUFFIX = "am_a2dp_sink";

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
}

void PlayerController::AddSender() {
}

void PlayerController::HandleAudioTrackNext(const adk::msg::AdkMessage &command) {
    ADK_LOG_DEBUG("HandleAudioTrackNext\n");
    TrackNext();
}

void PlayerController::HandleAudioTrackPrev(const AdkMessage &command) {
    ADK_LOG_DEBUG("HandleAudioTrackPrev\n");
    TrackPrevious();
}

void PlayerController::HandleAudioTrackPlay(const AdkMessage &command) {
    ADK_LOG_DEBUG("HandleAudioTrackPlay\n");
    TrackPlay();
}

void PlayerController::HandleAudioTrackPause(const AdkMessage &command) {
    ADK_LOG_DEBUG("HandleAudioTrackPause\n");
    TrackPause();
}

void PlayerController::HandleAudioTrackStop(const AdkMessage &command) {
    ADK_LOG_DEBUG("HandleAudioTrackStop\n");
    TrackStop();
}

void PlayerController::HandleAudioTrackPlayPause(const AdkMessage &command) {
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
    audio_manager_.PostEvent(adk::audiomanager::IAudioManager::Event::PlayerChanged, msg);
}

int PlayerController::playback_status_cb(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_DEBUG("%s", __func__);
    const sd_bus_error *e;
    sd_bus_slot *slot = NULL;
    PlayerController *pc = static_cast<PlayerController *>(userdata);
    int ret = 0;

    if (pc == NULL)
        return -1;

    e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR("playback_status get failed %d : %s\n", sd_bus_error_get_errno(e), e->message);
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
    } while (false);
    return ret;
}

int PlayerController::AddPlayerToList(std::string player_name, bool async) {
    ADK_LOG_DEBUG("%s", __func__);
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
    ADK_LOG_DEBUG("%s", __func__);

    // create mediaplayer wrapper instance
    player_ = adk::MediaPlayer::Create(AVRCPCT_SERVICE_SUFFIX,
        adk::MediaPlayer::StreamType::ControlOnly);

    if (nullptr == player_) {
        ADK_LOG_ERROR("Mediaplayer creation failed");
    } else {
        adk::MediaPlayer::Result result = player_->Stop();
        if (adk::MediaPlayer::Result::Failure == result) {
            ADK_LOG_ERROR(
                "Stop status updated failed");
        }

        player_->SetOnStateChangedCb(
            std::bind(std::mem_fn(&PlayerController::PlaybackRequestHandler), this,
                _1));
        player_->SetNextCb(
            std::bind(std::mem_fn(&PlayerController::OnNext), this));
        player_->SetPreviousCb(
            std::bind(std::mem_fn(&PlayerController::OnPrevious), this));
    }

    if (sd_bus_open_system(&sys_bus_) < 0) {
        ADK_LOG_ERROR("System Bus is not Initialised: %s\n", strerror(errno));
    }

    if (sd_bus_request_name(sys_bus_, "com.qualcomm.qti.adk.audiomanager.bluetooth", 0) < 0) {
        ADK_LOG_ERROR("Failed to acquire name on system bus\n");
    }

    BluezInterfaceHelper();

    dbus_thread_ = std::move(
        std::thread(&PlayerController::ProcessRequest, this));

    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = NULL;
    const char *contents = NULL;
    int ret;

    do {
        // Connect to the session bus
        sdbus_ = (sd_bus *)audio_manager_.GetDBusConnection();
        if (sdbus_ == NULL) {
            ADK_LOG_ERROR("Failed to get user bus: %s\n", strerror(-ret));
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

        std::string rule;
        rule = "type='signal',sender='org.freedesktop.DBus',path='/org/freedesktop/DBus',interface='org.freedesktop.DBus',member='NameOwnerChanged'";

        // Create listeners for the nameowner added method to look for new service
        // getting added to the bus
        ret = sd_bus_add_match(sdbus_, NULL, rule.c_str(), nameowner_changed_cb, this);
        if (ret < 0) {
            ADK_LOG_ERROR("Failed to add match for NameOwnerChanged\n");
            break;
        }

        rule = "type='signal',path='/org/mpris/MediaPlayer2',interface='org.freedesktop.DBus.Properties',member='PropertiesChanged'";

        // Add match for the property change sinal on the bus name to handle event changes
        ret = sd_bus_add_match(sdbus_, NULL, rule.c_str(), properties_changed_cb, this);
        if (ret < 0) {
            ADK_LOG_ERROR("Failed to add match for PropertiesChanged\n");
            break;
        }
    } while (0);

    sd_bus_error_free(&error);
    sd_bus_message_unref(m);
}

int PlayerController::nameowner_changed_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *err) {
    ADK_LOG_DEBUG("%s", __func__);
    const char *name, *old_name, *new_name;
    PlayerController *pc = static_cast<PlayerController *>(userdata);
    int ret = sd_bus_message_read(m, "sss", &name, &old_name, &new_name);

    ADK_LOG_DEBUG("name: %s old: %s %zu New: %s %zu\n", name, old_name, strlen(old_name), new_name, strlen(new_name));

    std::string mpris_name(name), refname(MPRIS_NAME);
    if (mpris_name.compare(0, 22, refname) == 0) {
        if (strlen(new_name)) {
            ADK_LOG_INFO("MPRIS player service %s Added\n", name);
            std::string player_name = name;
            // Add the service to the player list
            pc->player_list_[new_name] = player_name.substr(MPRIS_PLAYER_NAME_POS_START, player_name.length() - MPRIS_PLAYER_NAME_POS_START);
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
    ADK_LOG_DEBUG("%s", __func__);
    PlayerController *pc = static_cast<PlayerController *>(userdata);
    const char *name = sd_bus_message_get_sender(m);

    std::string unique_name(name);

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

                        if ((strcmp(contents, "Playing") == 0) && (pc->active_player_ != unique_name)) {
                            pc->UpdatePlayerChange(unique_name);
                        }

                        r = sd_bus_message_exit_container(m);

                        if (pc->active_player_.compare(sd_bus_message_get_sender(m)) == 0)
                            pc->UpdateTrackPlayStatus(contents);
                        if (r < 0)
                            break;
                    } else if (name.compare("Metadata") == 0) {
                        ADK_LOG_DEBUG("Got Metadata Property: %s\n", contents);

                        if (pc->active_player_.compare(unique_name) == 0)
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

void PlayerController::BluezInterfaceHelper() {
    ADK_LOG_DEBUG("%s", __func__);

    int r = 0;
    char type;
    sd_bus_message *reply = NULL;
    const char *contents = NULL;

    do {
        r = sd_bus_add_match(sys_bus_, NULL, BT_INTF_ADD_MATCH,
            on_bluez_interface_added, this);
        if (r < 0) {
            ADK_LOG_ERROR(
                "Failed to add bt_intf-added match err: %s\n",
                strerror(-r));
            break;
        }

        r = sd_bus_add_match(sys_bus_, NULL, BT_INTF_REM_MATCH,
            on_bluez_interface_removed, this);
        if (r < 0) {
            ADK_LOG_ERROR(
                "Failed to add bt_intf-removed match err: %s\n",
                strerror(-r));
            break;
        }

        r = sd_bus_add_match(sys_bus_, NULL, BT_INTF_PROP_CHANGED_MATCH,
            bluez_properties_changed_cb, this);
        if (r < 0) {
            ADK_LOG_ERROR(
                "Failed to add bt_properties changed match err: %s\n",
                strerror(-r));
            break;
        }

        r = sd_bus_call_method(sys_bus_, "org.bluez", "/",
            "org.freedesktop.DBus.ObjectManager", "GetManagedObjects", NULL,
            &reply, "");
        if (r < 0) {
            ADK_LOG_ERROR(
                "Error calling GetManagedObjects on bluez service err: %s\n",
                strerror(-r));
            break;
        }

        r = sd_bus_message_peek_type(reply, &type, &contents);

        if (SD_BUS_TYPE_ARRAY == type) {
            int r = sd_bus_message_enter_container(reply, 'a', "{oa{sa{sv}}}");
            if (r < 0) {
                ADK_LOG_ERROR(
                    "Error parsing gmo enter array container failed results err: %s\n",
                    strerror(-r));
                break;
            }

            while ((r = sd_bus_message_enter_container(reply, 'e', "oa{sa{sv}}"))
                > 0) {
                r = on_bluez_interface_added(reply, this, NULL);
                if (r < 0) {
                    ADK_LOG_ERROR(
                        "Error parsing an interface entry err: %s\n",
                        strerror(-r));
                    break;
                }

                r = sd_bus_message_exit_container(reply);
                if (r < 0) {
                    ADK_LOG_ERROR(
                        "Error gmo exit dict entry container failed err: %s\n",
                        strerror(-r));
                    break;
                }
            }
            if (r < 0) {
                ADK_LOG_ERROR(
                    "Error gmo exit dict entry container failed err: %s\n",
                    strerror(-r));
            }

            r = sd_bus_message_exit_container(reply);
            if (r < 0) {
                ADK_LOG_ERROR(
                    "Error gmo exit array container failed err: %s\n",
                    strerror(-r));
            }
        } else {
            ADK_LOG_ERROR(
                "Error GetManagedObjects results contains no array err: %s\n",
                strerror(-r));
        }

    } while (0);
}

void PlayerController::ProcessRequest() {
    ADK_LOG_DEBUG("%s", __func__);

    struct pollfd fds_[2];

    stop_fd_ = eventfd(0, 0);

    if (stop_fd_ == -1) {
        ADK_LOG_ERROR("Stop eventfd creation failed: %s",
            strerror(errno));
    }

    ADK_LOG_DEBUG("Stopfd created: %d", stop_fd_);

    fds_[0].fd = stop_fd_;
    fds_[0].events = POLLIN;

    fds_[1].fd = sd_bus_get_fd(sys_bus_);
    fds_[1].events = POLLIN;

    for (;;) {
        /* Process requests */
        int r = sd_bus_process(sys_bus_, NULL);
        if (r < 0) {
            ADK_LOG_ERROR("Failed to process system bus: %s\n",
                strerror(-r));
        }

        /* we processed a request, try to process another one, right-away */
        if (r > 0) {
            continue;
        }

        /// Wait for the next request to process
        poll(fds_, 2, -1);
        if (fds_[0].revents & POLLIN) {
            ADK_LOG_DEBUG("Stop triggered, exiting process system bus");
            break;
        }
    }
}

void PlayerController::BluezInterfaceUpdated() {
    ADK_LOG_DEBUG("%s", __func__);

    if (!connected_device_path_.empty()) {
        std::string path = mp1_paths_[connected_device_path_];
        if (path.compare("") != 0) {
            mtx.lock();
            mediaplayer1_available = true;
            object_path_ = path;
            player_intf_ = BLUEZ_MEDIAPLAYER1_INTF;
            mtx.unlock();
            //Get all the properties of MediaPlayer1 interface
            int r = sd_bus_call_method_async(sys_bus_, NULL, "org.bluez",
                path.c_str(), "org.freedesktop.DBus.Properties", "GetAll",
                bluez_mp1_intf_properties_cb, this, "s",
                BLUEZ_MEDIAPLAYER1_INTF);

            if (r < 0) {
                ADK_LOG_ERROR(
                    "Failed to post Properties.GetAll on MediaPlayer1 interface\n");
            }
        } else {
            auto it = mc1_paths_.find(connected_device_path_);
            if (it != mc1_paths_.end()) {
                mtx.lock();
                mediacontrol1_available = true;
                object_path_ = *it;
                player_intf_ = BLUEZ_MEDIAPLAYER1_INTF;
                mtx.unlock();
                std::map<adk::MediaPlayer::Tag, std::string> metadata;
                player_->SetMetadata(metadata);
            } else {
                ADK_LOG_INFO("Connected device is not found in available interfaces");
            }
        }
    } else {
        mtx.lock();
        mediaplayer1_available = false;
        mediacontrol1_available = false;
        object_path_ = "";
        player_intf_ = "";
        mtx.unlock();

        std::map<adk::MediaPlayer::Tag, std::string> metadata;
        player_->SetMetadata(metadata);
    }
    ADK_LOG_DEBUG("Available path: %s intf: %s", object_path_.c_str(), player_intf_.c_str());
}

void PlayerController::BluezPlayerStatusUpdated(const char *status) {
    ADK_LOG_DEBUG("%s %s", __func__, status);
    adk::MediaPlayer::Result result;
    if (0 == strcmp(status, "playing")) {
        ADK_LOG_DEBUG("Update playing state");
        result = player_->Play();
        if (adk::MediaPlayer::Result::Failure == result) {
            ADK_LOG_ERROR(
                "Playing status updated failed");
        }
    } else if (0 == strcmp(status, "stopped")) {
        ADK_LOG_DEBUG("Update stopped state");
        result = player_->Stop();
        if (adk::MediaPlayer::Result::Failure == result) {
            ADK_LOG_ERROR(
                "Stopped status updated failed");
        }
    } else if (0 == strcmp(status, "paused")) {
        ADK_LOG_DEBUG("Update paused state");
        result = player_->Pause();
        if (adk::MediaPlayer::Result::Failure == result) {
            ADK_LOG_ERROR(
                "Paused status updated failed");
        }
    } else if (0 == strcmp(status, "error")) {
        ADK_LOG_ERROR(
            "Error playback status received");
    }
}

void PlayerController::PlaybackRequestHandler(adk::MediaPlayer::State state) {
    ADK_LOG_DEBUG("%s", __func__);

    mtx.lock();
    if (mediaplayer1_available || mediacontrol1_available) {
        switch (state) {
            case adk::MediaPlayer::State::Playing: {
                int r = sd_bus_call_method_async(sys_bus_, NULL, "org.bluez",
                    object_path_.c_str(), player_intf_.c_str(), "Play",
                    method_handler_cb, NULL, NULL);
                if (r < 0) {
                    ADK_LOG_ERROR(
                        "Failed to post Play call on intf: %s, path: %s",
                        player_intf_.c_str(), object_path_.c_str());
                }
                break;
            }

            case adk::MediaPlayer::State::Paused: {
                int r = sd_bus_call_method_async(sys_bus_, NULL, "org.bluez",
                    object_path_.c_str(), player_intf_.c_str(), "Pause",
                    method_handler_cb, NULL, NULL);
                if (r < 0) {
                    ADK_LOG_ERROR(
                        "Failed to post Pause call on intf: %s, path: %s",
                        player_intf_.c_str(), object_path_.c_str());
                }
                break;
            }

            case adk::MediaPlayer::State::Stopped: {
                int r = sd_bus_call_method_async(sys_bus_, NULL, "org.bluez",
                    object_path_.c_str(), player_intf_.c_str(), "Stop",
                    method_handler_cb, NULL, NULL);
                if (r < 0) {
                    ADK_LOG_ERROR(
                        "Failed to post Stop call on intf: %s, path: %s",
                        player_intf_.c_str(), object_path_.c_str());
                }
                break;
            }
        }
    } else {
        ADK_LOG_ERROR("Playback control interfaces not available!");
    }
    mtx.unlock();
}

void PlayerController::OnNext() {
    ADK_LOG_DEBUG("%s", __func__);
    mtx.lock();
    if (mediaplayer1_available || mediacontrol1_available) {
        int r = sd_bus_call_method_async(sys_bus_, NULL, "org.bluez",
            object_path_.c_str(), player_intf_.c_str(), "Next",
            method_handler_cb, NULL, NULL);
        if (r < 0) {
            ADK_LOG_ERROR(
                "Failed to post Next call on intf: %s, path: %s",
                player_intf_.c_str(), object_path_.c_str());
        }
    } else {
        ADK_LOG_ERROR("Playback control interfaces not available!");
    }
    mtx.unlock();
}

void PlayerController::OnPrevious() {
    ADK_LOG_DEBUG("%s", __func__);
    mtx.lock();
    if (mediaplayer1_available || mediacontrol1_available) {
        int r = sd_bus_call_method_async(sys_bus_, NULL, "org.bluez",
            object_path_.c_str(), player_intf_.c_str(), "Previous",
            method_handler_cb, NULL, NULL);
        if (r < 0) {
            ADK_LOG_ERROR(
                "Failed to post Previous call on intf: %s, path: %s",
                player_intf_.c_str(), object_path_.c_str());
        }
    } else {
        ADK_LOG_ERROR("Playback control interfaces not available!");
    }
    mtx.unlock();
}

int PlayerController::get_managed_objects_cb(sd_bus_message *msg, void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_DEBUG("%s", __func__);
    const sd_bus_error *e;
    PlayerController *pc = static_cast<PlayerController *>(userdata);
    e = sd_bus_message_get_error(msg);
    if (e) {
        ADK_LOG_ERROR("%s error %s:", __func__, e->message);
        return -1;
    }
    const char *contents = NULL;
    char type;
    int r = sd_bus_message_peek_type(msg, &type, &contents);
    if (SD_BUS_TYPE_ARRAY == type) {
        int r = sd_bus_message_enter_container(msg, 'a', "{oa{sa{sv}}}");
        if (r < 0) {
            ADK_LOG_ERROR("get_managed_objects_cb enter container failed err: %s\n", strerror(-r));
            return -1;
        }
        while ((r = sd_bus_message_enter_container(msg, 'e', "oa{sa{sv}}")) > 0) {
            r = on_bluez_interface_added(msg, userdata, NULL);
            if (r < 0) {
                ADK_LOG_ERROR("Error parsing an interface entry err: %s\n", strerror(-r));
                break;
            }
            r = sd_bus_message_exit_container(msg);
            if (r < 0) {
                ADK_LOG_ERROR("Error exit dict entry container failed err: %s\n", strerror(-r));
                break;
            }
        }
        if (r < 0) {
            ADK_LOG_ERROR("Error enter dict entry container failed err: %s\n", strerror(-r));
        }
        r = sd_bus_message_exit_container(msg);
        if (r < 0) {
            ADK_LOG_ERROR("Error exit array container failed err: %s\n", strerror(-r));
        }

    } else {
        ADK_LOG_ERROR("Error GetManagedObjects results contains no array err: %s\n", strerror(-r));
    }
    return 0;
}

int PlayerController::on_bluez_interface_added(sd_bus_message *m,
    void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_DEBUG("%s", __func__);

    PlayerController *pc = static_cast<PlayerController *>(userdata);

    sd_bus *bus = sd_bus_message_get_bus(m);
    const char *path = NULL;
    int r;

    r = sd_bus_message_has_signature(m, "oa{sa{sv}}");
    if (r < 0) {
        ADK_LOG_ERROR("Signature mismatch err: %s\n",
            strerror(-r));
        return r;
    }

    r = sd_bus_message_read(m, "o", &path);
    if (r < 0) {
        ADK_LOG_ERROR("Object parsing err: %s\n",
            strerror(-r));
        return r;
    }

    ADK_LOG_DEBUG("Object path:%s", path);

    r = sd_bus_message_enter_container(m, 'a', "{sa{sv}}");
    if (r < 0) {
        ADK_LOG_ERROR("Array parsing err: %s\n",
            strerror(-r));
        return r;
    }

    while (true) {
        const char *parent = NULL;
        const char *iface = NULL;
        const char *info = NULL;

        r = sd_bus_message_enter_container(m, 'e', "sa{sv}");
        if (r < 0) {
            ADK_LOG_ERROR(
                "Dict entry parsing err: %s\n",
                strerror(-r));
            return r;
        } else if (r == 0)
            break;

        r = sd_bus_message_read(m, "s", &iface);
        if (r < 0) {
            ADK_LOG_ERROR(
                "Interface parsing err: %s\n",
                strerror(-r));
            return r;
        }

        ADK_LOG_DEBUG("Object path:%s intf: %s added", path, iface);

        r = sd_bus_message_enter_container(m, 'a', "{sv}");
        if (r < 0) {
            ADK_LOG_ERROR("Array parsing err: %s\n",
                strerror(-r));
            return r;
        }

        if (0 == r) {
            ADK_LOG_DEBUG("Empty array of dict");
        }

        while (true) {
            const char *prop = NULL;

            r = sd_bus_message_enter_container(m, 'e', "sv");
            if (r < 0) {
                ADK_LOG_ERROR(
                    "Dict entry parsing err: %s\n",
                    strerror(-r));
                return r;
            } else if (r == 0) {
                ADK_LOG_DEBUG(
                    "Empty dict of properties");
                break;
            }

            r = sd_bus_message_read(m, "s", &prop);
            if (r < 0) {
                ADK_LOG_ERROR(
                    "Property parsing err: %s\n",
                    strerror(-r));
                return r;
            }

            ADK_LOG_DEBUG("Property: %s\n", prop);

            if (strcmp(iface, BLUEZ_ADAPTER1_INTF) == 0) {
                if (strcmp(prop, "Powered") == 0) {
                    int powered = 0;
                    r = sd_bus_message_read(m, "v", "b", &powered);
                    if (powered != 0) {
                        ADK_LOG_INFO("org.bluez.Adapter1 On\n");
                        ADK_LOG_INFO("Adapter1 path : %s", path);
                        pc->adapter_path_ = path;
                        if (!pc->adapter1_state) {
                            pc->adapter1_state = true;
                            int r = sd_bus_call_method_async(pc->sys_bus_, NULL, "org.bluez", "/",
                                "org.freedesktop.DBus.ObjectManager", "GetManagedObjects",
                                PlayerController::get_managed_objects_cb, pc, NULL, NULL);
                            if (r < 0) {
                                ADK_LOG_ERROR(
                                    "Error calling GetManagedObjects err: %s\n",
                                    strerror(-r));
                                break;
                            }
                        }
                    } else {
                        ADK_LOG_INFO("org.bluez.Adapter1 Off");
                        pc->adapter1_state = false;
                    }
                } else {
                    r = sd_bus_message_skip(m, "v");
                }

                if (r < 0) {
                    ADK_LOG_ERROR(
                        "property parsing err: %s\n",
                        strerror(-r));
                    return r;
                }
            } else if (strcmp(iface, BLUEZ_MEDIAPLAYER1_INTF) == 0) {
                ADK_LOG_INFO(
                    "org.bluez.MediaPlayer1 path: %s\n",
                    path);

                const char *contents = NULL;

                if (strcmp(prop, "Device") == 0) {
                    const char *device_path = NULL;

                    r = sd_bus_message_read(m, "v", "o", &device_path);

                    if (r < 0) {
                        ADK_LOG_ERROR(
                            "Error parsing property Device err: %s\n",
                            strerror(-r));
                        break;
                    }

                    pc->mp1_paths_[device_path] = path;
                    pc->BluezInterfaceUpdated();

                    ADK_LOG_INFO("DevicePath : %s PlayerPath: %s\n", device_path, path);

                } else {
                    r = sd_bus_message_skip(m, "v");
                }
            } else if (strcmp(iface, BLUEZ_MEDIACONTROL1_INTF) == 0) {
                if (strcmp(prop, "Connected") == 0) {
                    int connected = 0;
                    r = sd_bus_message_read(m, "v", "b", &connected);
                    if (connected != 0) {
                        ADK_LOG_INFO(
                            "org.bluez.MediaControl1 connected\n");

                        pc->mc1_paths_.insert(path);
                        pc->BluezInterfaceUpdated();
                    } else {
                        ADK_LOG_INFO(
                            "org.bluez.MediaControl1 not connected\n");
                    }
                } else {
                    r = sd_bus_message_skip(m, "v");
                }

                if (r < 0) {
                    ADK_LOG_ERROR(
                        "property parsing err: %s\n",
                        strerror(-r));
                    return r;
                }
            } else if (strcmp(iface, BLUEZ_DEVICE1_INTF) == 0) {
                if (strcmp(prop, "Connected") == 0) {
                    int connected = 0;
                    r = sd_bus_message_read(m, "v", "b", &connected);
                    if (connected != 0) {
                        ADK_LOG_INFO(
                            "org.bluez.Device1 connected\n");
                        ADK_LOG_INFO("New connected device path : %s, existing path: %s\n", path, pc->connected_device_path_.c_str());
                        pc->connected_device_path_ = path;
                        pc->BluezInterfaceUpdated();
                    } else {
                        ADK_LOG_INFO(
                            "org.bluez.Device1 not connected\n");
                        if (pc->connected_device_path_.compare(path) == 0) {
                            ADK_LOG_INFO("org.bluez.Device1 connected device got disconnected");
                            pc->connected_device_path_ = "";
                            pc->BluezInterfaceUpdated();
                        }
                    }
                } else {
                    r = sd_bus_message_skip(m, "v");
                }

                if (r < 0) {
                    ADK_LOG_ERROR(
                        "property parsing err: %s\n",
                        strerror(-r));
                    return r;
                }

            } else {
                r = sd_bus_message_skip(m, "v");
            }

            r = sd_bus_message_exit_container(m);
            if (r < 0) {
                ADK_LOG_ERROR(
                    "container exit parsing err: %s\n",
                    strerror(-r));
                return r;
            }
        }

        r = sd_bus_message_exit_container(m);
        if (r < 0) {
            ADK_LOG_ERROR(
                "container0 parsing err: %s\n",
                strerror(-r));
            return r;
        }

        r = sd_bus_message_exit_container(m);
        if (r < 0) {
            ADK_LOG_ERROR(
                "container1 parsing err: %s\n",
                strerror(-r));
            return r;
        }
    }

    r = sd_bus_message_exit_container(m);
    if (r < 0) {
        ADK_LOG_ERROR(
            "final container parsing err: %s\n",
            strerror(-r));
        return r;
    }
    return 0;
}

int PlayerController::on_bluez_interface_removed(sd_bus_message *m,
    void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_DEBUG("%s", __func__);

    PlayerController *pc = static_cast<PlayerController *>(userdata);

    const char *path = NULL;
    int r = 0;

    r = sd_bus_message_read(m, "o", &path);
    if (r < 0) {
        ADK_LOG_ERROR("object parsing err: %s\n",
            strerror(-r));
        return r;
    }

    r = sd_bus_message_enter_container(m, 'a', "s");
    if (r < 0) {
        ADK_LOG_ERROR("container parsing err: %s\n",
            strerror(-r));
        return r;
    }

    while (true) {
        const char *iface = NULL;

        r = sd_bus_message_read(m, "s", &iface);
        if (r < 0) {
            ADK_LOG_ERROR(
                "interface parsing err: %s\n",
                strerror(-r));
            return r;
        } else if (r == 0)
            break;

        if (strcmp(iface, BLUEZ_ADAPTER1_INTF) == 0) {
            ADK_LOG_INFO("org.bluez.Adapter1 removed");
            pc->adapter_path_ = "";
            pc->adapter1_state = false;
        } else if (strcmp(iface, BLUEZ_MEDIAPLAYER1_INTF) == 0) {
            ADK_LOG_INFO("org.bluez.MediaPlayer1 removed");
            if (pc->player_) {
                pc->mp1_paths_.erase(path);
                pc->BluezInterfaceUpdated();
            }
        } else if (strcmp(iface, BLUEZ_MEDIACONTROL1_INTF) == 0) {
            ADK_LOG_INFO("org.bluez.MediaControl1 removed");

            pc->mc1_paths_.erase(path);
            pc->BluezInterfaceUpdated();
        } else if (strcmp(iface, BLUEZ_DEVICE1_INTF) == 0) {
            ADK_LOG_INFO("org.bluez.Device1 removed");

            if (pc->connected_device_path_.compare(path) == 0) {
                pc->connected_device_path_ = "";
                pc->BluezInterfaceUpdated();
            }
        }
    }
    return sd_bus_message_exit_container(m);
}

int PlayerController::bluez_properties_changed_cb(sd_bus_message *m, void *userdata, sd_bus_error *err) {
    ADK_LOG_DEBUG("%s", __func__);

    PlayerController *pc = static_cast<PlayerController *>(userdata);

    const char *interface;
    int r = sd_bus_message_read_basic(m, 's', &interface);

    ADK_LOG_DEBUG("Intf: %s Properties changed", interface);

    if ((strcmp(interface, BLUEZ_MEDIAPLAYER1_INTF) == 0) || (strcmp(interface, BLUEZ_MEDIACONTROL1_INTF) == 0)
        || (strcmp(interface, BLUEZ_DEVICE1_INTF) == 0) || (strcmp(interface, BLUEZ_ADAPTER1_INTF) == 0)) {
        const char *contents = NULL;
        char type;

        r = sd_bus_message_peek_type(m, &type, &contents);

        if (SD_BUS_TYPE_ARRAY == type) {
            r = sd_bus_message_enter_container(m, type, contents);

            if (r < 0) {
                ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                return r;
            }

            for (;;) {
                r = sd_bus_message_peek_type(m, &type, &contents);

                if (r < 0) {
                    ADK_LOG_ERROR("parsing err: %s\n", strerror(-r));
                    break;
                }

                r = sd_bus_message_enter_container(m, type, contents);

                if (r < 0) {
                    ADK_LOG_ERROR("parsing err: %s\n", strerror(-r));
                    break;
                }

                r = sd_bus_message_read_basic(m, 's', &contents);

                if (r < 0) {
                    ADK_LOG_ERROR("error parsing property name err: %s\n", strerror(-r));
                    break;
                }

                if (r == 0)
                    break;

                std::string name(contents);

                if (0 == strcmp(interface, BLUEZ_MEDIAPLAYER1_INTF)) {
                    if (name.compare("Status") == 0) {
                        r = sd_bus_message_enter_container(m, 'v', "s");

                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                            break;
                        }

                        r = sd_bus_message_read_basic(m, 's', &contents);

                        if (r < 0) {
                            ADK_LOG_ERROR("error parsing property Status err: %s", strerror(-r));
                            break;
                        }

                        ADK_LOG_INFO("Status : %s", contents);

                        pc->BluezPlayerStatusUpdated(contents);

                        r = sd_bus_message_exit_container(m);

                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                            break;
                        }
                    } else if (name.compare("Position") == 0) {
                        uint32_t position_milli_sec;

                        r = sd_bus_message_enter_container(m, 'v', "u");

                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                            break;
                        }

                        r = sd_bus_message_read_basic(m, 'u', &position_milli_sec);

                        if (r < 0) {
                            ADK_LOG_ERROR("error parsing property Position err: %s", strerror(-r));
                            break;
                        }

                        ADK_LOG_INFO("Position : %u ms\n", position_milli_sec);

                        //Bluez position update is not periodic and Seek in COMI lib is not implemented yet
                        /*adk::MediaPlayer::Result result = pc->player_->Seek(std::chrono::milliseconds(position_milli_sec));
                        if (adk::MediaPlayer::Result::Failure == result) {
                            ADK_LOG_ERROR("position update failed");
                        }*/

                        r = sd_bus_message_exit_container(m);

                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                            break;
                        }
                    } else if (name.compare("Track") == 0) {
                        r = sd_bus_message_enter_container(m, 'v', "a{sv}");

                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                            break;
                        }

                        r = sd_bus_message_enter_container(m, 'a', "{sv}");

                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                            break;
                        }

                        for (;;) {
                            r = sd_bus_message_peek_type(m, &type, &contents);

                            if (r < 0) {
                                ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                                break;
                            }

                            r = sd_bus_message_enter_container(m, type, contents);

                            if (r < 0) {
                                ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                                break;
                            }

                            r = sd_bus_message_read_basic(m, 's', &contents);
                            if (r < 0) {
                                ADK_LOG_ERROR("error parsing property name err: %s", strerror(-r));
                                break;
                            }

                            if (r == 0) {
                                break;
                            }

                            std::string name(contents);

                            if (name.compare("Title") == 0) {
                                r = sd_bus_message_enter_container(m, 'v', "s");
                                if (r < 0) {
                                    ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                                    break;
                                }

                                r = sd_bus_message_read_basic(m, 's', &contents);
                                if (r < 0) {
                                    ADK_LOG_ERROR("error parsing property Title err: %s", strerror(-r));
                                    break;
                                }

                                ADK_LOG_INFO("Track Title : %s", contents);

                                pc->metadata_[adk::MediaPlayer::Tag::Title] = std::string(contents);

                                r = sd_bus_message_exit_container(m);
                                if (r < 0) {
                                    ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                                    break;
                                }
                            } else if (name.compare("Artist") == 0) {
                                r = sd_bus_message_enter_container(m, 'v', "s");
                                if (r < 0) {
                                    ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                                    break;
                                }

                                r = sd_bus_message_read_basic(m, 's', &contents);
                                if (r < 0) {
                                    ADK_LOG_ERROR("error parsing property Artist err: %s", strerror(-r));
                                    break;
                                }

                                ADK_LOG_INFO("Track Artist : %s", contents);

                                pc->metadata_[adk::MediaPlayer::Tag::Artist] = std::string(contents);

                                r = sd_bus_message_exit_container(m);
                                if (r < 0) {
                                    ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                                    break;
                                }
                            } else if (name.compare("Album") == 0) {
                                r = sd_bus_message_enter_container(m, 'v', "s");
                                if (r < 0) {
                                    ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                                    break;
                                }

                                r = sd_bus_message_read_basic(m, 's', &contents);
                                if (r < 0) {
                                    ADK_LOG_ERROR("error parsing property Album err: %s", strerror(-r));
                                    break;
                                }

                                ADK_LOG_INFO("Track Album : %s", contents);

                                pc->metadata_[adk::MediaPlayer::Tag::Album] = std::string(contents);

                                r = sd_bus_message_exit_container(m);
                                if (r < 0) {
                                    ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                                    break;
                                }
                            } else if (name.compare("Genre") == 0) {
                                r = sd_bus_message_enter_container(m, 'v', "s");
                                if (r < 0) {
                                    ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                                    break;
                                }

                                r = sd_bus_message_read_basic(m, 's', &contents);
                                if (r < 0) {
                                    ADK_LOG_ERROR("error parsing property Genre err: %s", strerror(-r));
                                    break;
                                }

                                ADK_LOG_INFO("Track Genre : %s\n", contents);

                                pc->metadata_[adk::MediaPlayer::Tag::Genre] = std::string(contents);

                                r = sd_bus_message_exit_container(m);
                                if (r < 0) {
                                    ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                                    break;
                                }
                            } else if (name.compare("Duration") == 0) {
                                uint32_t duration;

                                r = sd_bus_message_enter_container(m, 'v', "u");
                                if (r < 0) {
                                    ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                                    break;
                                }

                                r = sd_bus_message_read_basic(m, 'u', &duration);
                                if (r < 0) {
                                    ADK_LOG_ERROR("error parsing property Duration err: %s", strerror(-r));
                                    break;
                                }

                                ADK_LOG_INFO("Track Duration : %zu\n", duration);

                                int64_t tmp = ((int64_t)duration) * 1000000;  //milli to nano seconds

                                pc->metadata_[adk::MediaPlayer::Tag::Duration] = std::to_string(tmp);

                                ADK_LOG_DEBUG("Track Duration in str: %s\n", (pc->metadata_[adk::MediaPlayer::Tag::Duration]).c_str());

                                r = sd_bus_message_exit_container(m);
                                if (r < 0) {
                                    ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                                    break;
                                }
                            } else if (name.compare("TrackNumber") == 0) {
                                uint32_t track_number;

                                r = sd_bus_message_enter_container(m, 'v', "u");
                                if (r < 0) {
                                    ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                                    break;
                                }

                                r = sd_bus_message_read_basic(m, 'u', &track_number);
                                if (r < 0) {
                                    ADK_LOG_ERROR("error parsing property TrackNumber err: %s", strerror(-r));
                                    break;
                                }

                                ADK_LOG_INFO("Track TrackNumber : %u\n", track_number);

                                r = sd_bus_message_exit_container(m);
                                if (r < 0) {
                                    ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                                    break;
                                }
                            } else {
                                r = sd_bus_message_skip(m, "v");
                            }

                            r = sd_bus_message_exit_container(m);
                        }

                        r = sd_bus_message_exit_container(m);

                        pc->player_->SetMetadata(pc->metadata_);

                        r = sd_bus_message_exit_container(m);
                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                            break;
                        }
                    }
                } else if (0 == strcmp(interface, BLUEZ_MEDIACONTROL1_INTF)) {
                    if (name.compare("Connected") == 0) {
                        int connected = 0;

                        r = sd_bus_message_enter_container(m, 'v', "b");

                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                            break;
                        }

                        r = sd_bus_message_read_basic(m, 'b', &connected);

                        if (r < 0) {
                            ADK_LOG_ERROR("error parsing property Connected err: %s", strerror(-r));
                            break;
                        }

                        ADK_LOG_INFO("org.bluez.MediaControl1 connected : %d\n", connected);

                        const char *path = sd_bus_message_get_path(m);

                        if (0 != connected) {
                            pc->mc1_paths_.insert(path);
                        } else {
                            pc->mc1_paths_.erase(path);
                        }
                        pc->BluezInterfaceUpdated();

                        r = sd_bus_message_exit_container(m);

                        if (r < 0) {
                            ADK_LOG_ERROR("parsing err: %s\n", strerror(-r));
                            break;
                        }
                    }
                } else if (0 == strcmp(interface, BLUEZ_DEVICE1_INTF)) {
                    if (name.compare("Connected") == 0) {
                        int connected = 0;

                        r = sd_bus_message_enter_container(m, 'v', "b");

                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                            break;
                        }

                        r = sd_bus_message_read_basic(m, 'b', &connected);

                        if (r < 0) {
                            ADK_LOG_ERROR("error parsing Device1 property Connected err: %s", strerror(-r));
                            break;
                        }

                        const char *path = sd_bus_message_get_path(m);

                        ADK_LOG_INFO("org.bluez.Device1 connected : %d path: %s\n", connected, path);

                        if (0 != connected) {
                            ADK_LOG_INFO("New connected device path : %s, previously connected device path: %s\n",
                                path, pc->connected_device_path_.c_str());
                            pc->connected_device_path_ = path;
                            pc->BluezInterfaceUpdated();
                        } else {
                            if (pc->connected_device_path_.compare(path) == 0) {
                                ADK_LOG_INFO("Disconnected device path : %s", path);
                                pc->connected_device_path_ = "";
                                pc->BluezInterfaceUpdated();
                            }
                        }

                        r = sd_bus_message_exit_container(m);

                        if (r < 0) {
                            ADK_LOG_ERROR("parsing err: %s\n", strerror(-r));
                            break;
                        }
                    }
                } else if (0 == strcmp(interface, BLUEZ_ADAPTER1_INTF)) {
                    if (name.compare("Powered") == 0) {
                        int powered = 0;

                        r = sd_bus_message_enter_container(m, 'v', "b");

                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                            break;
                        }

                        r = sd_bus_message_read_basic(m, 'b', &powered);

                        if (r < 0) {
                            ADK_LOG_ERROR("error parsing Adapter1 property Powered err: %s", strerror(-r));
                            break;
                        }

                        ADK_LOG_INFO("org.bluez.Adapter1 Powered state : %d\n", powered);

                        const char *path = sd_bus_message_get_path(m);

                        if (powered != 0) {
                            ADK_LOG_INFO("org.bluez.Adapter1 On\n");
                            ADK_LOG_INFO("Adapter1 path : %s", path);
                            pc->adapter_path_ = path;
                            if (!pc->adapter1_state) {
                                pc->adapter1_state = true;
                                int r = sd_bus_call_method_async(pc->sys_bus_, NULL, "org.bluez", "/",
                                    "org.freedesktop.DBus.ObjectManager", "GetManagedObjects",
                                    PlayerController::get_managed_objects_cb, pc, NULL, NULL);
                                if (r < 0) {
                                    ADK_LOG_ERROR(
                                        "Error calling GetManagedObjects err: %s\n",
                                        strerror(-r));
                                    break;
                                }
                            }
                        } else {
                            ADK_LOG_INFO("org.bluez.Adapter1 Off");
                            pc->adapter1_state = false;
                        }

                        r = sd_bus_message_exit_container(m);

                        if (r < 0) {
                            ADK_LOG_ERROR("parsing err: %s\n", strerror(-r));
                            break;
                        }
                    }
                }
                /// Skip Processing of the rest of the containers data of variant type
                r = sd_bus_message_skip(m, "v");

                r = sd_bus_message_exit_container(m);
            }
            r = sd_bus_message_exit_container(m);

            if (r < 0) {
                ADK_LOG_ERROR("parsing err: %s\n", strerror(-r));
                return r;
            }
        }
    }
    return 1;
}

int PlayerController::bluez_mp1_intf_properties_cb(sd_bus_message *m,
    void *userdata, sd_bus_error *err) {
    ADK_LOG_DEBUG("%s", __func__);

    const sd_bus_error *e;
    PlayerController *pc = static_cast<PlayerController *>(userdata);

    e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR("error %s:", e->message);
        return -1;
    }

    const char *contents = NULL;
    char type;
    int r = sd_bus_message_peek_type(m, &type, &contents);

    if (SD_BUS_TYPE_ARRAY == type) {
        r = sd_bus_message_enter_container(m, type, contents);
        if (r < 0) {
            ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
            return r;
        }

        for (;;) {
            r = sd_bus_message_peek_type(m, &type, &contents);
            if (r < 0) {
                ADK_LOG_ERROR("parsing err: %s\n", strerror(-r));
                break;
            }
            r = sd_bus_message_enter_container(m, type, contents);
            if (r < 0) {
                ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                break;
            } else if (r == 0)
                break;

            r = sd_bus_message_read_basic(m, 's', &contents);
            if (r < 0) {
                ADK_LOG_ERROR("error parsing property name err: %s\n",
                    strerror(-r));
                break;
            }

            std::string name(contents);

            if (name.compare("Status") == 0) {
                r = sd_bus_message_enter_container(m, 'v', "s");
                if (r < 0) {
                    ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                    break;
                }

                r = sd_bus_message_read_basic(m, 's', &contents);
                if (r < 0) {
                    ADK_LOG_ERROR("error parsing property Status err: %s\n",
                        strerror(-r));
                    break;
                }

                ADK_LOG_DEBUG("Status : %s\n", contents);

                pc->BluezPlayerStatusUpdated(contents);

                r = sd_bus_message_exit_container(m);
                if (r < 0) {
                    ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                    break;
                }
            } else if (name.compare("Track") == 0) {
                r = sd_bus_message_enter_container(m, 'v', "a{sv}");

                if (r < 0) {
                    ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                    break;
                }

                r = sd_bus_message_enter_container(m, 'a', "{sv}");

                if (r < 0) {
                    ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                    break;
                }

                for (;;) {
                    r = sd_bus_message_peek_type(m, &type, &contents);

                    if (r < 0) {
                        ADK_LOG_ERROR("container parsing err: %s\n",
                            strerror(-r));
                        break;
                    }

                    r = sd_bus_message_enter_container(m, type, contents);

                    if (r < 0) {
                        ADK_LOG_ERROR("container parsing err: %s\n",
                            strerror(-r));
                        break;
                    }

                    r = sd_bus_message_read_basic(m, 's', &contents);
                    if (r < 0) {
                        ADK_LOG_ERROR("error parsing property name err: %s",
                            strerror(-r));
                        break;
                    }

                    if (r == 0) {
                        break;
                    }

                    std::string name(contents);

                    if (name.compare("Title") == 0) {
                        r = sd_bus_message_enter_container(m, 'v', "s");
                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n",
                                strerror(-r));
                            break;
                        }

                        r = sd_bus_message_read_basic(m, 's', &contents);
                        if (r < 0) {
                            ADK_LOG_ERROR(
                                "error parsing property Title err: %s",
                                strerror(-r));
                            break;
                        }

                        ADK_LOG_INFO("Track Title : %s", contents);

                        pc->metadata_[adk::MediaPlayer::Tag::Title] =
                            std::string(contents);

                        r = sd_bus_message_exit_container(m);
                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n",
                                strerror(-r));
                            break;
                        }
                    } else if (name.compare("Artist") == 0) {
                        r = sd_bus_message_enter_container(m, 'v', "s");
                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n",
                                strerror(-r));
                            break;
                        }

                        r = sd_bus_message_read_basic(m, 's', &contents);
                        if (r < 0) {
                            ADK_LOG_ERROR(
                                "error parsing property Artist err: %s",
                                strerror(-r));
                            break;
                        }

                        ADK_LOG_INFO("Track Artist : %s", contents);

                        pc->metadata_[adk::MediaPlayer::Tag::Artist] =
                            std::string(contents);

                        r = sd_bus_message_exit_container(m);
                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n",
                                strerror(-r));
                            break;
                        }
                    } else if (name.compare("Album") == 0) {
                        r = sd_bus_message_enter_container(m, 'v', "s");
                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n",
                                strerror(-r));
                            break;
                        }

                        r = sd_bus_message_read_basic(m, 's', &contents);
                        if (r < 0) {
                            ADK_LOG_ERROR(
                                "error parsing property Album err: %s",
                                strerror(-r));
                            break;
                        }

                        ADK_LOG_INFO("Track Album : %s", contents);

                        pc->metadata_[adk::MediaPlayer::Tag::Album] =
                            std::string(contents);

                        r = sd_bus_message_exit_container(m);
                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n",
                                strerror(-r));
                            break;
                        }
                    } else if (name.compare("Genre") == 0) {
                        r = sd_bus_message_enter_container(m, 'v', "s");
                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n",
                                strerror(-r));
                            break;
                        }

                        r = sd_bus_message_read_basic(m, 's', &contents);
                        if (r < 0) {
                            ADK_LOG_ERROR(
                                "error parsing property Genre err: %s",
                                strerror(-r));
                            break;
                        }

                        ADK_LOG_INFO("Track Genre : %s\n", contents);

                        pc->metadata_[adk::MediaPlayer::Tag::Genre] =
                            std::string(contents);

                        r = sd_bus_message_exit_container(m);
                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n",
                                strerror(-r));
                            break;
                        }
                    } else if (name.compare("Duration") == 0) {
                        uint32_t duration;

                        r = sd_bus_message_enter_container(m, 'v', "u");
                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n",
                                strerror(-r));
                            break;
                        }

                        r = sd_bus_message_read_basic(m, 'u', &duration);
                        if (r < 0) {
                            ADK_LOG_ERROR(
                                "error parsing property Duration err: %s",
                                strerror(-r));
                            break;
                        }

                        ADK_LOG_INFO("Track Duration : %zu\n", duration);

                        int64_t tmp = ((int64_t)duration) * 1000000;  //milli to nano seconds

                        pc->metadata_[adk::MediaPlayer::Tag::Duration] =
                            std::to_string(tmp);

                        ADK_LOG_DEBUG("Track Duration in str: %s\n",
                            (pc->metadata_[adk::MediaPlayer::Tag::Duration]).c_str());

                        r = sd_bus_message_exit_container(m);
                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n",
                                strerror(-r));
                            break;
                        }
                    } else if (name.compare("TrackNumber") == 0) {
                        uint32_t track_number;

                        r = sd_bus_message_enter_container(m, 'v', "u");
                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n",
                                strerror(-r));
                            break;
                        }

                        r = sd_bus_message_read_basic(m, 'u', &track_number);
                        if (r < 0) {
                            ADK_LOG_ERROR(
                                "error parsing property TrackNumber err: %s",
                                strerror(-r));
                            break;
                        }

                        ADK_LOG_INFO("Track TrackNumber : %u\n", track_number);

                        r = sd_bus_message_exit_container(m);
                        if (r < 0) {
                            ADK_LOG_ERROR("container parsing err: %s\n",
                                strerror(-r));
                            break;
                        }
                    } else {
                        r = sd_bus_message_skip(m, "v");
                    }

                    r = sd_bus_message_exit_container(m);
                }

                r = sd_bus_message_exit_container(m);

                pc->player_->SetMetadata(pc->metadata_);

                r = sd_bus_message_exit_container(m);
                if (r < 0) {
                    ADK_LOG_ERROR("container parsing err: %s\n", strerror(-r));
                    break;
                }
            } else {
                /// Skip Processing of the rest of the containers data of variant type
                r = sd_bus_message_skip(m, "v");
            }

            r = sd_bus_message_exit_container(m);
        }
        r = sd_bus_message_exit_container(m);
        if (r < 0)
            return r;
    }
    return 1;
}

void PlayerController::Deinit() {
    ADK_LOG_DEBUG("%s", __func__);

    eventfd_write(stop_fd_, 1ULL);
    stop_fd_ = -1;

    player_list_.clear();

    dbus_thread_.join();
    sd_bus_flush_close_unref(sys_bus_);
}

PlayerController::~PlayerController() = default;
