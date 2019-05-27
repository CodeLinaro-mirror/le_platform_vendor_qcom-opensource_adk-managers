/*
 * Copyright (c) 2019, The Linux Foundation. All rights reserved.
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

#include <condition_variable>
#include <map>
#include <mutex>
#include <set>
#include <thread>

#include "adk/log.h"
#include "adk/mediaplayer.h"
#include "bt-control.h"
#include "device-bluetooth-handler.h"

#define LOGTAG "BT_CONTROL "
#define ACCEPTABLE_DIFFERENCE 1

const char *const BLUEZ_MEDIAPLAYER1_INTF = "org.bluez.MediaPlayer1";
const char *const BLUEZ_MEDIACONTROL1_INTF = "org.bluez.MediaControl1";
const char *const BLUEZ_DEVICE1_INTF = "org.bluez.Device1";
const char *const MPRIS_PLAYER_PATH = "/org/mpris/MediaPlayer2";
const char *const MPRIS_PLAYER_INTF = "org.mpris.MediaPlayer2.Player";

const char *const BT_INTF_ADD_MATCH =
    "type='signal',sender='org.bluez',path='/',"
    "interface='org.freedesktop.DBus.ObjectManager',member='InterfacesAdded'";

const char *const BT_INTF_REM_MATCH =
    "type='signal',sender='org.bluez',path='/',"
    "interface='org.freedesktop.DBus.ObjectManager',member='InterfacesRemoved'";

const char *const BT_INTF_PROP_CHANGED_MATCH =
    "type='signal',sender='org.bluez',"
    "interface='org.freedesktop.DBus.Properties',"
    "member='PropertiesChanged'";

const char *const AVRCPCT_SERVICE_SUFFIX = "am_a2dp_sink";

const char *const MPRIS_PLAYER_SEEKED_MATCH =
    "type='signal',path='/org/mpris/MediaPlayer2',"
    "interface='org.mpris.MediaPlayer2.Player',member='Seeked'";

const char *const UUID_A2DP[2] = {
    "0000110a-0000-1000-8000-00805f9b34fb",
    "0000110b-0000-1000-8000-00805f9b34fb"};  // SRC,SNK

static std::string str_prop_status;
static int int_prop_status;
static double double_prop_status;
static int64_t int64_prop_status;

template <typename T>
int parse_property_internal(sd_bus_message *m, const char *type, T *value) {
    int r = 0;
    do {
        r = sd_bus_message_enter_container(m, 'v', type);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to enter container message:%s",
                strerror(-r));
            break;
        }

        r = sd_bus_message_read(m, type, value);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to parse response message:%s",
                strerror(-r));
            break;
        }

        r = sd_bus_message_exit_container(m);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to exit container message:%s",
                strerror(-r));
            break;
        }
    } while (false);
    return r;
}

template <typename T>
int append_mpris_property(sd_bus_message *msg, const char *name,
    const char *type, T value) {
    //    ADK_LOG_DEBUG(LOGTAG "%s name: %s type: %s", __func__, name, type);
    int r = sd_bus_message_open_container(msg, SD_BUS_TYPE_DICT_ENTRY, "sv");
    if (r < 0)
        return r;

    r = sd_bus_message_append(msg, "s", name);
    if (r < 0)
        return r;

    r = sd_bus_message_open_container(msg, SD_BUS_TYPE_VARIANT, type);
    if (r < 0)
        return r;

    r = sd_bus_message_append(msg, type, value);
    if (r < 0)
        return r;

    r = sd_bus_message_close_container(msg);
    if (r < 0)
        return r;

    r = sd_bus_message_close_container(msg);
    return r;
}

int append_mpris_array_property(sd_bus_message *msg,
    const char *name, const char *type, const char *value) {
    std::istringstream ss(value);
    std::string tmp;

    int r = sd_bus_message_open_container(msg, SD_BUS_TYPE_DICT_ENTRY, "sv");
    if (r < 0)
        return r;

    r = sd_bus_message_append(msg, "s", name);
    if (r < 0)
        return r;

    r = sd_bus_message_open_container(msg, SD_BUS_TYPE_VARIANT, type);
    if (r < 0)
        return r;

    r = sd_bus_message_open_container(msg, SD_BUS_TYPE_ARRAY, "s");
    if (r < 0)
        return r;

    while (std::getline(ss, tmp, ',')) {
        r = sd_bus_message_append_basic(msg, 's', tmp.c_str());
        if (r < 0)
            return r;
    }

    r = sd_bus_message_close_container(msg);
    if (r < 0)
        return r;

    r = sd_bus_message_close_container(msg);
    if (r < 0)
        return r;

    r = sd_bus_message_close_container(msg);
    return r;
}

template <typename T>
int parse_array_property(sd_bus_message *m, T *value) {
    int r = 0;
    do {
        size_t sz = 0;

        r = sd_bus_message_enter_container(m, SD_BUS_TYPE_VARIANT, "as");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to enter variant container %s",
                strerror(-r));
            return r;
        }

        r = sd_bus_message_read_array(m, 's',
            reinterpret_cast<const void **>(value), &sz);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to read array %s", strerror(-r));
            return r;
        }

        ADK_LOG_ERROR(LOGTAG "array value: %s: ", value);

        r = sd_bus_message_exit_container(m);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to exit variant container %s",
                strerror(-r));
            return r;
        }
    } while (false);

    return r;
}

int parse_metadata(sd_bus_message *m,
    std::map<adk::MediaPlayer::Tag, std::string> &metadata_) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    const char *contents = NULL;
    char type;
    int r = 0;
    do {
        r = sd_bus_message_enter_container(m, 'v', "a{sv}");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "container parsing err: %s", strerror(-r));
            break;
        }

        r = sd_bus_message_enter_container(m, 'a', "{sv}");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "container parsing err: %s", strerror(-r));
            break;
        }

        for (;;) {
            r = sd_bus_message_peek_type(m, &type, &contents);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "container parsing err:%s", strerror(-r));
                break;
            }

            r = sd_bus_message_enter_container(m, type, contents);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "container parsing err:%s", strerror(-r));
                break;
            }

            r = sd_bus_message_read_basic(m, 's', &contents);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "error parsing property name err: %s",
                    strerror(-r));
                break;
            } else if (r == 0) {
                break;
            }

            std::string name(contents);

            if (name.compare("Title") == 0) {
                r = parse_property_internal<const char *>(m, "s", &contents);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG
                        "error parsing property Title "
                        "err msg: %s",
                        strerror(-r));
                    break;
                }
                ADK_LOG_INFO(LOGTAG "Track Title : %s", contents);
                metadata_[adk::MediaPlayer::Tag::Title] = std::string(
                    contents);
            } else if (name.compare("Artist") == 0) {
                r = parse_property_internal<const char *>(m, "s", &contents);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG
                        "error parsing property Artist "
                        "err msg: %s",
                        strerror(-r));
                    break;
                }
                ADK_LOG_INFO(LOGTAG "Track Artist : %s", contents);
                metadata_[adk::MediaPlayer::Tag::Artist] = std::string(
                    contents);
            } else if (name.compare("Album") == 0) {
                r = parse_property_internal<const char *>(m, "s", &contents);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG
                        "error parsing property Album "
                        "err msg: %s",
                        strerror(-r));
                    break;
                }
                ADK_LOG_INFO(LOGTAG "Track Album : %s", contents);
                metadata_[adk::MediaPlayer::Tag::Album] = std::string(
                    contents);
            } else if (name.compare("Genre") == 0) {
                r = parse_property_internal<const char *>(m, "s", &contents);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG
                        "error parsing property Genre "
                        "err msg: %s",
                        strerror(-r));
                    break;
                }
                ADK_LOG_INFO(LOGTAG "Track Genre : %s", contents);
                metadata_[adk::MediaPlayer::Tag::Genre] = std::string(
                    contents);
            } else if (name.compare("Duration") == 0) {
                uint32_t duration;
                r = parse_property_internal<uint32_t>(m, "u", &duration);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG
                        "error parsing property Duration "
                        "err msg: %s",
                        strerror(-r));
                    break;
                }
                ADK_LOG_INFO(LOGTAG "Track Duration : %" PRIu32 "", duration);
                int64_t tmp = ((int64_t)duration) * 1000000;  //milli to nano s
                metadata_[adk::MediaPlayer::Tag::Duration] = std::to_string(tmp);
            } else if (name.compare("TrackNumber") == 0) {
                uint32_t track_number;
                r = parse_property_internal<uint32_t>(m, "u", &track_number);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG
                        "error parsing property TrackNumber "
                        "err msg: %s",
                        strerror(-r));
                    break;
                }
                ADK_LOG_INFO(LOGTAG "Track TrackNumber : %" PRIu32,
                    track_number);
            } else {
                r = sd_bus_message_skip(m, "v");
            }
            r = sd_bus_message_exit_container(m);
        }
        r = sd_bus_message_exit_container(m);
        r = sd_bus_message_exit_container(m);
    } while (false);

    ADK_LOG_DEBUG(LOGTAG "%s exit", __func__);
    return r;
}

static int method_handler_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    const sd_bus_error *e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR(LOGTAG "method failed %d : %s",
            sd_bus_error_get_errno(e), e->message);
    }
    return 1;
}

BtControl::BtControl(adk::audiomanager::IAudioManager &audio_manager)
    : audio_manager_(audio_manager) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
}

void BtControl::Init(sd_bus *sys_bus) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    sys_bus_ = sys_bus;

    sdbus_ = (sd_bus *)audio_manager_.GetDBusConnection();
    if (sdbus_ == NULL) {
        ADK_LOG_ERROR(LOGTAG "Failed to get user bus");
    } else {
        int r = sd_bus_add_match(sdbus_, NULL, MPRIS_PLAYER_SEEKED_MATCH,
            mpris_player_seeked, this);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to add mpris-player seeked match "
                "err: %s",
                strerror(-r));
        }
    }

    auto player_changed_event_handler = std::bind(
        std::mem_fn(&BtControl::UpdateActivePlayerEvent), this,
        std::placeholders::_1);
    player_changed_event_key = audio_manager_.RegisterEvent(
        adk::audiomanager::IAudioManager::Event::PlayerChanged,
        player_changed_event_handler);
    auto source_changed_event_handler = std::bind(
        std::mem_fn(&BtControl::HandleBtSourceMuteEvent), this,
        std::placeholders::_1);
    bt_src_muted_event_key = audio_manager_.RegisterEvent(
        adk::audiomanager::IAudioManager::Event::BtSourceMuted,
        source_changed_event_handler);
    auto source_suspended_event_handler = std::bind(
        std::mem_fn(&BtControl::HandleBtSourceMuteEvent), this,
        std::placeholders::_1);
    bt_src_suspended_event_key = audio_manager_.RegisterEvent(
        adk::audiomanager::IAudioManager::Event::BtSourceSuspended,
        source_suspended_event_handler);

    auto sink_list_updated_event_handler = std::bind(
        std::mem_fn(&BtControl::OnSinkListUpdate), this,
        std::placeholders::_1);
    sink_list_updated_event_key = audio_manager_.RegisterEvent(
        adk::audiomanager::IAudioManager::Event::SinkListUpdated,
        sink_list_updated_event_handler);

    auto delay_update_event_handler = std::bind(
        std::mem_fn(&BtControl::OnDelayUpdate), this,
        std::placeholders::_1);
    delay_update_event_key = audio_manager_.RegisterEvent(
        adk::audiomanager::IAudioManager::Event::DelayUpdate,
        delay_update_event_handler);

    // create mediaplayer wrapper instance for AVRCP CT
    player_ = adk::MediaPlayer::Create(AVRCPCT_SERVICE_SUFFIX,
        adk::MediaPlayer::StreamType::ControlOnly);

    if (nullptr == player_) {
        ADK_LOG_ERROR(LOGTAG "Mediaplayer creation failed");
    } else {
        adk::MediaPlayer::Result result = player_->Stop();
        if (adk::MediaPlayer::Result::Failure == result) {
            ADK_LOG_ERROR(LOGTAG "Stop status updated failed");
        }

        player_->SetOnStateChangedCb(
            std::bind(std::mem_fn(&BtControl::PlaybackRequestHandler), this,
                std::placeholders::_1));
        player_->SetNextCb(std::bind(std::mem_fn(&BtControl::OnNext), this));
        player_->SetPreviousCb(
            std::bind(std::mem_fn(&BtControl::OnPrevious), this));
        player_->SetOnVolumeUpdatedCb(
            std::bind(std::mem_fn(&BtControl::OnSystemVolumeUpdated), this, std::placeholders::_1));
        player_->SetOnMuteUpdatedCb(
            std::bind(std::mem_fn(&BtControl::OnSystemMuteStatusUpdated), this, std::placeholders::_1));
    }

    prop_change_notif_thread_ = std::move(
        std::thread(&BtControl::EmitMPRISPlayerPropChangedSignal, this));

    InitBluezIntfChangeHandlers();
    GetSelectedSinks();
}

void BtControl::Deinit() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    audio_manager_.UnRegisterEvent(player_changed_event_key);
    audio_manager_.UnRegisterEvent(bt_src_muted_event_key);
    audio_manager_.UnRegisterEvent(bt_src_suspended_event_key);
    audio_manager_.UnRegisterEvent(sink_list_updated_event_key);
    audio_manager_.UnRegisterEvent(delay_update_event_key);

    if (adapter1_state_) {
        UnregisterMPRISObject();
    }

    run_prop_notif_thread_ = false;
    mpris_player_prop_updated_ = true;
    emit_mpris_prop_cv_.notify_one();
    if (prop_change_notif_thread_.joinable())
        prop_change_notif_thread_.join();
}

void BtControl::HandlePowerOn() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    adapter1_state_ = true;
    RegisterMPRISObject();

    if (sd_async_) {  //always async
        int r = sd_bus_call_method_async(sys_bus_, NULL, BLUEZ_SERVICE, "/",
            "org.freedesktop.DBus.ObjectManager", "GetManagedObjects",
            BtControl::get_managed_objects_cb, this, NULL, NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Error calling GetManagedObjects err: %s",
                strerror(-r));
        }
    }
}

void BtControl::HandlePowerOff() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    adapter1_state_ = false;
    UnregisterMPRISObject();
}

void BtControl::UpdateActivePlayerEvent(
    std::shared_ptr<adk::audiomanager::EventMsg> msg) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    active_mpris_player_ = msg->data.player_changed.unique_name;
    ADK_LOG_INFO(LOGTAG "Player changed new player is : %s : uniquename: %s",
        msg->data.player_changed.player_name, active_mpris_player_.c_str());
}

void BtControl::HandleBtSourceMuteEvent(
    std::shared_ptr<adk::audiomanager::EventMsg> msg) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    if (adk::MediaPlayer::State::Playing == player_->GetState()) {
        PlaybackRequestHandler(adk::MediaPlayer::State::Paused);
    } else {
        ADK_LOG_DEBUG(LOGTAG "Bluez player already in Paused state");
    }
}

int BtControl::bluez_properties_changed_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *err) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    const char *interface;
    int r = sd_bus_message_read_basic(m, 's', &interface);

    ADK_LOG_DEBUG(LOGTAG "Intf: %s Properties changed", interface);

    if ((strcmp(interface, BLUEZ_MEDIAPLAYER1_INTF) == 0)
        || (strcmp(interface, BLUEZ_MEDIACONTROL1_INTF) == 0)
        || (strcmp(interface, MPRIS_PLAYER_INTF) == 0)
        || (strcmp(interface, BLUEZ_DEVICE1_INTF) == 0)
        || (strcmp(interface, BLUEZ_MEDIATRANSPORT1_INTF) == 0)) {
        const char *contents = NULL;
        char type;

        r = sd_bus_message_peek_type(m, &type, &contents);

        if (SD_BUS_TYPE_ARRAY == type) {
            r = sd_bus_message_enter_container(m, type, contents);

            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "container parsing err:%s", strerror(-r));
                return r;
            }

            for (;;) {
                r = sd_bus_message_peek_type(m, &type, &contents);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "parsing err: %s", strerror(-r));
                    break;
                }

                r = sd_bus_message_enter_container(m, type, contents);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "parsing err: %s", strerror(-r));
                    break;
                }

                r = sd_bus_message_read_basic(m, 's', &contents);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing property name err: %s",
                        strerror(-r));
                    break;
                }

                if (r == 0)
                    break;

                std::string name(contents);

                if (0 == strcmp(interface, BLUEZ_MEDIAPLAYER1_INTF)) {
                    if (name.compare("Status") == 0) {
                        r = parse_property_internal<const char *>(m, "s",
                            &contents);
                        if (r < 0) {
                            ADK_LOG_ERROR(LOGTAG
                                "error parsing property "
                                "Status err msg: %s",
                                strerror(-r));
                            break;
                        }
                        ADK_LOG_INFO(LOGTAG "Status : %s", contents);
                        btctrl->BluezPlayerStatusUpdated(contents);
                    } else if (name.compare("Position") == 0) {
                        uint32_t position_milli_sec;
                        r = parse_property_internal<uint32_t>(m, "u",
                            &position_milli_sec);
                        if (r < 0) {
                            ADK_LOG_ERROR(LOGTAG
                                "error parsing property "
                                "Position err: %s",
                                strerror(-r));
                            break;
                        }
                        ADK_LOG_INFO(LOGTAG "Position : %" PRIu32 "ms",
                            position_milli_sec);
                    } else if (name.compare("Track") == 0) {
                        parse_metadata(m, btctrl->track_metadata_);
                        if (r < 0) {
                            ADK_LOG_ERROR(LOGTAG "metadata parsing error : %s",
                                strerror(-r));
                            break;
                        }
                        btctrl->player_->SetMetadata(btctrl->track_metadata_);
                    }
                } else if (0 == strcmp(interface, BLUEZ_MEDIACONTROL1_INTF)) {
                    if (name.compare("Connected") == 0) {
                        int connected = 0;
                        r = parse_property_internal<int>(m, "b", &connected);
                        if (r < 0) {
                            ADK_LOG_ERROR(LOGTAG
                                "error parsing property "
                                "Connected err: %s",
                                strerror(-r));
                            break;
                        }
                        ADK_LOG_INFO(LOGTAG
                            "org.bluez.MediaControl1 "
                            "connected: %d",
                            connected);

                        const char *path = sd_bus_message_get_path(m);

                        if (0 != connected) {
                            btctrl->mc1_paths_.insert(path);
                        } else {
                            btctrl->mc1_paths_.erase(path);
                        }
                        btctrl->BluezInterfaceUpdated();
                    }
                } else if (0 == strcmp(interface, MPRIS_PLAYER_INTF)) {
                    //Emit properties changed signal if mpris player
                    std::lock_guard<std::mutex> lk(
                        btctrl->emit_mpris_prop_mutex_);
                    btctrl->mpris_player_prop_updated_ = true;
                    btctrl->updated_mrpis_property_ = name;
                    btctrl->emit_mpris_prop_cv_.notify_one();
                } else if (0 == strcmp(interface, BLUEZ_DEVICE1_INTF)) {
                    if (name.compare("Connected") == 0) {
                        int connected = 0;
                        r = parse_property_internal<int>(m, "b", &connected);
                        if (r < 0) {
                            ADK_LOG_ERROR(LOGTAG
                                "error parsing property "
                                "Connected err msg: %s",
                                strerror(-r));
                            break;
                        }
                        const char *path = sd_bus_message_get_path(m);

                        ADK_LOG_INFO(LOGTAG
                            "org.bluez.Device1 connected : %d path: %s",
                            connected, path);

                        if (0 != connected) {
                            ADK_LOG_INFO(LOGTAG
                                "New connected device path : %s, previously "
                                "connected device path: %s",
                                path,
                                btctrl->connected_device_path_.c_str());
                            btctrl->connected_device_path_ = path;
                            btctrl->BluezInterfaceUpdated();
                        } else {
                            if (btctrl->connected_device_path_.compare(path)
                                == 0) {
                                ADK_LOG_INFO(LOGTAG
                                    "Disconnected device "
                                    "path: %s",
                                    path);
                                btctrl->connected_device_path_ = "";
                                btctrl->BluezInterfaceUpdated();
                            }
                        }
                    }
                } else if (0 == strcmp(interface, BLUEZ_MEDIATRANSPORT1_INTF)) {
                    if (name.compare("Codec") == 0) {
                        uint8_t codec = 0;
                        r = parse_property_internal<uint8_t>(m, "y", &codec);
                        if (r < 0) {
                            ADK_LOG_ERROR(LOGTAG
                                "error parsing MediaTransport1 property "
                                "codec err: %s",
                                strerror(-r));
                            break;
                        }
                        ADK_LOG_INFO(LOGTAG
                            "org.bluez.MediaTransport1 "
                            "codec: %" PRIu8,
                            codec);
                    } else if (name.compare("AbsVolumeSupport") == 0) {
                        int absSupport = 0;
                        r = parse_property_internal<int>(m, "b", &absSupport);
                        if (r < 0) {
                            ADK_LOG_ERROR(LOGTAG
                                "error parsing MediaTransport1 property "
                                "AbsVolumeSupport err: %s",
                                strerror(-r));
                            break;
                        }

                        ADK_LOG_INFO(LOGTAG "org.bluez.MediaTransport1 AbsVolumeSupport: %d",
                            absSupport);
                        const char *path = sd_bus_message_get_path(m);
                        (btctrl->transports[path]).abs_volume_support = (absSupport) ? true : false;
                        //                        btctrl->PrintTransportDetails();

                    } else if (name.compare("Muted") == 0) {
                        int isMuted = 0;
                        r = parse_property_internal<int>(m, "b", &isMuted);
                        if (r < 0) {
                            ADK_LOG_ERROR(LOGTAG
                                "error parsing MediaTransport1 property "
                                "Mute err: %s",
                                strerror(-r));
                            break;
                        }

                        ADK_LOG_INFO(LOGTAG "org.bluez.MediaTransport1 Mute: %d",
                            isMuted);
                        const char *path = sd_bus_message_get_path(m);
                        btctrl->OnTransportMuteStatusChange(path, (bool)isMuted);

                    } else if (name.compare("Volume") == 0) {
                        uint16_t volume = 0;
                        r = parse_property_internal<uint16_t>(m, "q", &volume);
                        if (r < 0) {
                            ADK_LOG_ERROR(LOGTAG
                                "error parsing MediaTransport1 property "
                                "UUID err: %s",
                                strerror(-r));
                            break;
                        }

                        ADK_LOG_INFO(LOGTAG "org.bluez.MediaTransport1 volume: %" PRIu16,
                            volume);

                        const char *path = sd_bus_message_get_path(m);
                        btctrl->OnTransportVolumeChange(path, volume);
                    }
                }
                // Skip Processing of the rest of the containers
                // data of variant type
                r = sd_bus_message_skip(m, "v");

                r = sd_bus_message_exit_container(m);
            }
            r = sd_bus_message_exit_container(m);

            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "parsing err: %s", strerror(-r));
                return r;
            }
        }
    }
    return 0;
}

void BtControl::InitBluezIntfChangeHandlers() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    int r = 0;
    char type;
    sd_bus_message *reply = NULL;
    const char *contents = NULL;

    do {
        r = sd_bus_add_match(sys_bus_, NULL, BT_INTF_ADD_MATCH,
            on_bluez_interface_added, this);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to add bt_intf-added match err: %s",
                strerror(-r));
            break;
        }

        r = sd_bus_add_match(sys_bus_, NULL, BT_INTF_REM_MATCH,
            on_bluez_interface_removed, this);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to add bt_intf-removed match err: %s",
                strerror(-r));
            break;
        }

        r = sd_bus_add_match(sys_bus_, NULL, BT_INTF_PROP_CHANGED_MATCH,
            bluez_properties_changed_cb, this);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to add bt_properties changed "
                "match err: %s",
                strerror(-r));
            break;
        }

        r = sd_bus_call_method(sys_bus_, BLUEZ_SERVICE, "/",
            "org.freedesktop.DBus.ObjectManager", "GetManagedObjects", NULL,
            &reply, "");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Error calling GetManagedObjects on bluez service err: %s",
                strerror(-r));
            break;
        }

        r = sd_bus_message_peek_type(reply, &type, &contents);

        if (SD_BUS_TYPE_ARRAY == type) {
            int r = sd_bus_message_enter_container(reply, 'a', "{oa{sa{sv}}}");
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG
                    "Error parsing gmo enter array container "
                    "failed results err: %s",
                    strerror(-r));
                break;
            }

            while ((r = sd_bus_message_enter_container(reply, 'e', "oa{sa{sv}}"))
                > 0) {
                r = on_bluez_interface_added(reply, this, NULL);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG
                        "Error parsing an interface entry "
                        "err: %s",
                        strerror(-r));
                    break;
                }

                r = sd_bus_message_exit_container(reply);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG
                        "Error gmo exit dict entry container failed err: %s",
                        strerror(-r));
                    break;
                }
            }
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG
                    "Error gmo exit dict entry container failed err: %s",
                    strerror(-r));
            }

            r = sd_bus_message_exit_container(reply);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG
                    "Error gmo exit array container failed "
                    "err: %s",
                    strerror(-r));
            }
        } else {
            ADK_LOG_ERROR(LOGTAG
                "Error gmo contains no array err: %s",
                strerror(-r));
        }

    } while (0);

    if (NULL != reply)
        sd_bus_message_unref(reply);
    // Post init all the dbus methods have to be async
    sd_async_ = true;
}

void BtControl::BluezInterfaceUpdated() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    if (!connected_device_path_.empty()) {
        std::string path = mp1_paths_[connected_device_path_];
        if (path.compare("") != 0) {
            player_prop_mtx_.lock();
            if (mp1_intf_available_ && (bluez_player_obj_path_.compare(path) == 0)) {
                /* Since we still have MediaPlayer1 interface available with same path,
                 * we don't bother about MediaControl1 interface update */
                player_prop_mtx_.unlock();
                return;
            }
            mp1_intf_available_ = true;
            bluez_player_obj_path_ = path;
            bluez_player_intf_ = BLUEZ_MEDIAPLAYER1_INTF;
            player_prop_mtx_.unlock();
            // Get all the properties of MediaPlayer1 interface
            int r = sd_bus_call_method_async(sys_bus_, NULL, BLUEZ_SERVICE,
                path.c_str(), "org.freedesktop.DBus.Properties", "GetAll",
                bluez_mp1_intf_properties_cb, this, "s",
                BLUEZ_MEDIAPLAYER1_INTF);

            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG
                    "Failed to post Properties.GetAll on MediaPlayer1 interface");
            }
        } else {
            auto it = mc1_paths_.find(connected_device_path_);
            if (it != mc1_paths_.end()) {
                player_prop_mtx_.lock();
                mc1_intf_available_ = true;
                bluez_player_obj_path_ = *it;
                bluez_player_intf_ = BLUEZ_MEDIACONTROL1_INTF;
                player_prop_mtx_.unlock();
                std::map<adk::MediaPlayer::Tag, std::string> metadata;
                player_->SetMetadata(metadata);
            } else {
                ADK_LOG_INFO(LOGTAG
                    "Connected device is not found in available interfaces");
            }
        }
    } else {
        player_prop_mtx_.lock();
        mp1_intf_available_ = false;
        mc1_intf_available_ = false;
        bluez_player_obj_path_ = "";
        bluez_player_intf_ = "";
        player_prop_mtx_.unlock();

        std::map<adk::MediaPlayer::Tag, std::string> metadata;
        player_->SetMetadata(metadata);
    }
    ADK_LOG_DEBUG(LOGTAG "Available path: %s intf: %s",
        bluez_player_obj_path_.c_str(), bluez_player_intf_.c_str());
}

void BtControl::BluezPlayerStatusUpdated(const char *status) {
    ADK_LOG_DEBUG(LOGTAG "%s %s", __func__, status);
    adk::MediaPlayer::Result result;
    if (0 == strcmp(status, "playing")) {
        ADK_LOG_DEBUG(LOGTAG "Update playing state");
        result = player_->Play();
        if (adk::MediaPlayer::Result::Failure == result) {
            ADK_LOG_ERROR(LOGTAG "Playing status updated failed");
        }
        std::shared_ptr<adk::audiomanager::EventMsg> msg(
            new adk::audiomanager::EventMsg());
        audio_manager_.PostEvent(
            adk::audiomanager::IAudioManager::Event::BtSourcePlayResumed,
            msg);
    } else if (0 == strcmp(status, "stopped")) {
        ADK_LOG_DEBUG(LOGTAG "Update stopped state");
        result = player_->Stop();
        if (adk::MediaPlayer::Result::Failure == result) {
            ADK_LOG_ERROR(LOGTAG "Stopped status updated failed");
        }
    } else if (0 == strcmp(status, "paused")) {
        ADK_LOG_DEBUG(LOGTAG "Update paused state");
        result = player_->Pause();
        if (adk::MediaPlayer::Result::Failure == result) {
            ADK_LOG_ERROR(LOGTAG "Paused status updated failed");
        }
    } else if (0 == strcmp(status, "error")) {
        ADK_LOG_ERROR(LOGTAG "Error playback status received");
    }
}

void BtControl::PlaybackRequestHandler(adk::MediaPlayer::State state) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    player_prop_mtx_.lock();
    if (mp1_intf_available_ || mc1_intf_available_) {
        switch (state) {
            case adk::MediaPlayer::State::Playing: {
                int r = sd_bus_call_method_async(sys_bus_, NULL, BLUEZ_SERVICE,
                    bluez_player_obj_path_.c_str(), bluez_player_intf_.c_str(),
                    "Play", method_handler_cb, NULL, NULL);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG
                        "Failed to post Play call on intf: %s, "
                        "path: %s",
                        bluez_player_intf_.c_str(),
                        bluez_player_obj_path_.c_str());
                }
                break;
            }

            case adk::MediaPlayer::State::Paused: {
                int r = sd_bus_call_method_async(sys_bus_, NULL, BLUEZ_SERVICE,
                    bluez_player_obj_path_.c_str(), bluez_player_intf_.c_str(),
                    "Pause", method_handler_cb, NULL, NULL);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG
                        "Failed to post Pause call on intf: %s, "
                        "path: %s",
                        bluez_player_intf_.c_str(),
                        bluez_player_obj_path_.c_str());
                }
                break;
            }

            case adk::MediaPlayer::State::Stopped: {
                int r = sd_bus_call_method_async(sys_bus_, NULL, BLUEZ_SERVICE,
                    bluez_player_obj_path_.c_str(), bluez_player_intf_.c_str(),
                    "Stop", method_handler_cb, NULL, NULL);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG
                        "Failed to post Stop call on intf: %s, "
                        "path: %s",
                        bluez_player_intf_.c_str(),
                        bluez_player_obj_path_.c_str());
                }
                break;
            }
        }
    } else {
        ADK_LOG_ERROR(LOGTAG "Playback control interfaces not available!");
    }
    player_prop_mtx_.unlock();
}

void BtControl::OnNext() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    player_prop_mtx_.lock();
    if (mp1_intf_available_ || mc1_intf_available_) {
        int r = sd_bus_call_method_async(sys_bus_, NULL, BLUEZ_SERVICE,
            bluez_player_obj_path_.c_str(), bluez_player_intf_.c_str(), "Next",
            method_handler_cb, NULL, NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to post Next call on intf: %s, path: %s",
                bluez_player_intf_.c_str(), bluez_player_obj_path_.c_str());
        }
    } else {
        ADK_LOG_ERROR(LOGTAG "Playback control interfaces not available!");
    }
    player_prop_mtx_.unlock();
}

void BtControl::OnPrevious() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    player_prop_mtx_.lock();
    if (mp1_intf_available_ || mc1_intf_available_) {
        int r = sd_bus_call_method_async(sys_bus_, NULL, BLUEZ_SERVICE,
            bluez_player_obj_path_.c_str(), bluez_player_intf_.c_str(),
            "Previous", method_handler_cb, NULL, NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to post Previous call on intf: %s, "
                "path: %s",
                bluez_player_intf_.c_str(),
                bluez_player_obj_path_.c_str());
        }
    } else {
        ADK_LOG_ERROR(LOGTAG "Playback control interfaces not available!");
    }
    player_prop_mtx_.unlock();
}

void BtControl::RegisterMPRISObject() {  //Should happen only on Adapter ON
    ADK_LOG_DEBUG(LOGTAG "%%s", __func__);

    if (sys_bus_) {
        // The mpris root vtable object, implements the org.mpris.MediaPlayer2 intf
        static const sd_bus_vtable root_mediaplayer_vtable[] = {
            SD_BUS_VTABLE_START(0), SD_BUS_VTABLE_END};

        // Mpris player vtable obj implements the org.mpris.MediaPlayer2.Player intf
        static const sd_bus_vtable mediaplayer_vtable[] = {
            SD_BUS_VTABLE_START(0),
            SD_BUS_METHOD("Next", NULL, NULL, BtControl::method_next,
                0),
            SD_BUS_METHOD("Previous", NULL, NULL,
                BtControl::method_previous, 0),
            SD_BUS_METHOD("Pause", NULL,
                NULL, BtControl::method_pause, 0),
            SD_BUS_METHOD("PlayPause",
                NULL, NULL, BtControl::method_play_pause, 0),
            SD_BUS_METHOD(
                "Stop", NULL, NULL, BtControl::method_stop, 0),
            SD_BUS_METHOD(
                "Play", NULL, NULL, BtControl::method_play, 0),
            SD_BUS_METHOD(
                "Seek", "x", NULL, BtControl::method_seek, 0),
            SD_BUS_METHOD(
                "SetPosition", "ox", NULL, BtControl::method_set_position, 0),
            SD_BUS_METHOD("OpenUri", "s", NULL, BtControl::method_open_uri,
                0),
            SD_BUS_SIGNAL("Seeked", "x", 0),
            SD_BUS_PROPERTY("PlaybackStatus", "s",
                BtControl::property_get_playback_status, 0,
                SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
            SD_BUS_WRITABLE_PROPERTY("LoopStatus", "s",
                BtControl::property_get_loop_status,
                BtControl::property_set_loop_status, 0,
                SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
            SD_BUS_WRITABLE_PROPERTY("Rate", "d",
                BtControl::property_get_rate,
                BtControl::property_set_rate, 0,
                SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
            SD_BUS_WRITABLE_PROPERTY("Shuffle", "b",
                BtControl::property_get_shuffle,
                BtControl::property_set_shuffle, 0,
                SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
            SD_BUS_PROPERTY(
                "Metadata", "a{sv}", BtControl::property_get_metadata,
                0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
            SD_BUS_WRITABLE_PROPERTY("Volume", "d",
                BtControl::property_get_volume,
                BtControl::property_set_volume, 0,
                SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
            SD_BUS_PROPERTY(
                "Position", "x", BtControl::property_get_position, 0,
                0),
            SD_BUS_PROPERTY("MinimumRate", "d",
                BtControl::property_get_min_rate, 0,
                SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
            SD_BUS_PROPERTY(
                "MaximumRate", "d", BtControl::property_get_max_rate, 0,
                SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
            SD_BUS_PROPERTY(
                "CanGoNext", "b", BtControl::property_get_can_go_next,
                0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
            SD_BUS_PROPERTY("CanGoPrevious", "b",
                BtControl::property_get_can_go_previous, 0,
                SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
            SD_BUS_PROPERTY(
                "CanPlay", "b", BtControl::property_get_can_play, 0,
                SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
            SD_BUS_PROPERTY(
                "CanPause", "b", BtControl::property_get_can_pause, 0,
                SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
            SD_BUS_PROPERTY(
                "CanSeek", "b", BtControl::property_get_can_seek, 0,
                SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
            SD_BUS_PROPERTY(
                "CanControl", "b", BtControl::property_get_can_control,
                0, 0),
            SD_BUS_VTABLE_END};

        int res = sd_bus_add_object_vtable(sys_bus_, &mpris_slot_,
            MPRIS_PLAYER_PATH,         // object path
            "org.mpris.MediaPlayer2",  // interface name
            root_mediaplayer_vtable, NULL);

        if (res < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to register MPRIS root vtable object");
            if (mpris_slot_) {
                sd_bus_slot_unref(mpris_slot_);
                mpris_slot_ = NULL;
            }
        } else {
            res = sd_bus_add_object_vtable(sys_bus_, &mpris_player_slot_,
                MPRIS_PLAYER_PATH,  // object path
                MPRIS_PLAYER_INTF,  // interface name
                mediaplayer_vtable, this);

            if (res < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to register MPRIS Player vtable obj");
                if (mpris_slot_) {
                    sd_bus_slot_unref(mpris_slot_);
                    mpris_slot_ = NULL;
                }

                if (mpris_player_slot_) {
                    sd_bus_slot_unref(mpris_player_slot_);
                    mpris_player_slot_ = NULL;
                }
            } else {
                //RegisterPlayer:objpath,properties

                sd_bus_message *msg = NULL;
                sd_bus_error error = SD_BUS_ERROR_NULL;

                // Get mpris properties, create register player method call,
                // append path, copy the properties
                do {
                    res = sd_bus_message_new_method_call(sys_bus_, &msg,
                        BLUEZ_SERVICE, BLUEZ_SERVICE_HCI_PATH, BLUEZ_MEDIA1_INTF,
                        "RegisterPlayer");

                    if (res < 0) {
                        ADK_LOG_ERROR(LOGTAG
                            "Failed to create method call message object");
                        break;
                    }

                    int r = sd_bus_message_append_basic(msg, 'o',
                        MPRIS_PLAYER_PATH);
                    if (r < 0) {
                        ADK_LOG_ERROR(LOGTAG "Failed to append mpris player path");
                        break;
                    }

                    res = BtControl::append_default_mpris_properties(msg);
                    if (res < 0) {
                        ADK_LOG_ERROR(LOGTAG
                            "Failed to append mpris properties: "
                            "erro: %s",
                            strerror(-r));
                        break;
                    }

                    res = sd_bus_call(sys_bus_, msg, 0, &error, NULL);
                    if (res < 0) {
                        ADK_LOG_ERROR(LOGTAG
                            "Failed to issue RegisterPlayer method call: %s",
                            error.message);
                    }
                } while (0);

                if (NULL != msg)
                    sd_bus_message_unref(msg);
                sd_bus_error_free(&error);
            }
        }

    } else {
        ADK_LOG_ERROR(LOGTAG "User bus not available");
    }
}

void BtControl::UnregisterMPRISObject() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    if (mpris_slot_) {
        sd_bus_slot_unref(mpris_slot_);
        mpris_slot_ = NULL;
    }

    if (mpris_player_slot_) {
        sd_bus_slot_unref(mpris_player_slot_);
        mpris_player_slot_ = NULL;
    }

    sd_bus_message *msg = NULL;

    do {
        // Get mpris properties, create register player
        // method call, append path, copy the properties
        int r = sd_bus_message_new_method_call(sys_bus_, &msg, BLUEZ_SERVICE,
            BLUEZ_SERVICE_HCI_PATH, BLUEZ_MEDIA1_INTF, "UnregisterPlayer");

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to create UnregisterPlayer"
                " method call message object");
            break;
        }

        r = sd_bus_message_append_basic(msg, 'o', MPRIS_PLAYER_PATH);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to append mpris player path");
            break;
        }

        r = sd_bus_call_async(sys_bus_, NULL, msg, method_handler_cb, NULL, 0);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to issue UnregisterPlayer method call: %s",
                strerror(-r));
        }
    } while (0);

    if (NULL != msg)
        sd_bus_message_unref(msg);
}

void BtControl::EmitMPRISPlayerPropChangedSignal() {
    ADK_LOG_DEBUG(LOGTAG "%s emit thread:%ld", __func__, std::this_thread::get_id());

    while (run_prop_notif_thread_) {
        std::unique_lock<std::mutex> lk(emit_mpris_prop_mutex_);
        mpris_player_prop_updated_ = false;
        emit_mpris_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyUpdated, this));

        //Emit properties changed signal if mpris player
        if (!(active_mpris_player_.empty()) && sys_bus_ && mpris_player_slot_) {
            int r = 0;
            if (updated_mrpis_property_.empty()) {
                r = sd_bus_emit_signal(sys_bus_, active_mpris_player_.c_str(),
                    MPRIS_PLAYER_INTF, "Seeked", "x", seeked_position_);
                if (r < 0)
                    ADK_LOG_ERROR(LOGTAG "Failed to emit Seeked signal: %s",
                        strerror(-r));
            } else {
                r = sd_bus_emit_properties_changed(sys_bus_, MPRIS_PLAYER_PATH,
                    MPRIS_PLAYER_INTF, updated_mrpis_property_.c_str(), NULL);
                if (r < 0)
                    ADK_LOG_ERROR(LOGTAG
                        "Failed to emit Property %s Changed signal: %s",
                        updated_mrpis_property_.c_str(), strerror(-r));
            }
        }
        ADK_LOG_DEBUG(LOGTAG "%s emitted property: %s update", __func__,
            updated_mrpis_property_.c_str());
        updated_mrpis_property_ = "";
        mpris_player_prop_updated_ = false;
    }
    ADK_LOG_DEBUG(LOGTAG "%s exit", __func__);
}

void BtControl::PostMPRISPlaybackControlCmd(std::string command) {
    const char *cmd = command.c_str();
    ADK_LOG_DEBUG(LOGTAG "%s cmd:%s", __func__, cmd);
    int r = 0;

    if (sys_bus_) {
        r = sd_bus_call_method_async(sdbus_, NULL, active_mpris_player_.c_str(),
            MPRIS_PLAYER_PATH, MPRIS_PLAYER_INTF, cmd, method_handler_cb,
            NULL, NULL);
        if (r < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to issue %s call msg: %s player: %s", cmd,
                strerror(-r), active_mpris_player_.c_str());
    }
}

int BtControl::AppendCurrentMetadata(sd_bus_message *reply) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    const char *tag, *value;

    int r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "{sv}");
    if (r < 0)
        return r;

    for (auto it : track_metadata_) {
        switch (it.first) {
            case adk::MediaPlayer::Tag::CoverArt:
                tag = "mpris:artUrl";
                break;

            case adk::MediaPlayer::Tag::Duration:
                tag = "mpris:length";
                break;

            case adk::MediaPlayer::Tag::Album:
                tag = "xesam:album";
                break;

            case adk::MediaPlayer::Tag::Artist:
                tag = "xesam:artist";
                break;

            case adk::MediaPlayer::Tag::AudioBitrate:
                tag = "xesam:audioBitrate";
                break;

            case adk::MediaPlayer::Tag::Genre:
                tag = "xesam:genre";
                break;

            case adk::MediaPlayer::Tag::Title:
                tag = "xesam:title";
                break;

            case adk::MediaPlayer::Tag::Url:
                tag = "xesam:url";
                break;

            case adk::MediaPlayer::Tag::Channels:
                tag = "xesam:audioChannels";
                break;

            case adk::MediaPlayer::Tag::SampleRate:
                tag = "xesam:audioSampleRate";
                break;

            default:
                /* Unknown tag, we just skip it */
                continue;
        }

        value = it.second.c_str();

        if (strcmp(tag, "xesam:album") == 0 || strcmp(tag, "xesam:title") == 0
            || strcmp(tag, "xesam:url") == 0
            || strcmp(tag, "mpris:artUrl") == 0
            || strcmp(tag, "adk:SampleFormat") == 0
            || strcmp(tag, "xesam:audioChannels") == 0) {
            r = append_mpris_property<const char *>(reply, tag, "s", value);
            if (r < 0)
                return r;
        } else if (strcmp(tag, "mpris:length") == 0) {
            int64_t tmp;

            sscanf(value, "%ld", &tmp);

            r = append_mpris_property<int64_t>(reply, tag, "x", tmp);
            if (r < 0)
                return r;
        } else if (strcmp(tag, "xesam:audioBitrate") == 0) {
            int32_t tmp;

            sscanf(value, "%d", &tmp);

            r = append_mpris_property<int32_t>(reply, tag, "i", tmp);
            if (r < 0)
                return r;
        } else if (strcmp(tag, "xesam:audioSampleRate") == 0) {
            double tmp;

            sscanf(value, "%lf", &tmp);

            r = append_mpris_property<double>(reply, tag, "d", tmp);
            if (r < 0)
                return r;
        } else if (strcmp(tag, "xesam:artist") == 0
            || strcmp(tag, "xesam:genre") == 0) {
            r = append_mpris_array_property(reply, tag, "as", value);

            if (r < 0)
                return r;
        } else {
            //Unknown property
        }
    }

    r = append_mpris_property<const char *>(reply, "mpris:trackid", "o",
        track_id_.c_str());
    ADK_LOG_DEBUG(LOGTAG "%s exit", __func__);
    return sd_bus_message_close_container(reply);
}

int BtControl::get_managed_objects_cb(sd_bus_message *msg, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    BtControl *btctrl = static_cast<BtControl *>(userdata);
    const sd_bus_error *e = sd_bus_message_get_error(msg);
    if (e) {
        ADK_LOG_ERROR(LOGTAG "%s error %s:", __func__, e->message);
        return -1;
    }
    const char *contents = NULL;
    char type;
    int r = sd_bus_message_peek_type(msg, &type, &contents);
    if (SD_BUS_TYPE_ARRAY == type) {
        int r = sd_bus_message_enter_container(msg, 'a', "{oa{sa{sv}}}");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "get_managed_objects_cb enter container failed err: %s",
                strerror(-r));
            return -1;
        }
        while ((r = sd_bus_message_enter_container(msg, 'e', "oa{sa{sv}}")) > 0) {
            r = on_bluez_interface_added(msg, userdata, NULL);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Error parsing an interface entry err: %s",
                    strerror(-r));
                break;
            }
            r = sd_bus_message_exit_container(msg);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG
                    "Error exit dict entry container failed err: %s",
                    strerror(-r));
                break;
            }
        }
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Error enter dict entry container failed err: %s",
                strerror(-r));
        }
        r = sd_bus_message_exit_container(msg);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Error exit array container failed err: %s",
                strerror(-r));
        }

    } else {
        ADK_LOG_ERROR(LOGTAG
            "Error get_managed_objects_cb results contains no array err: %s",
            strerror(-r));
    }
    return 0;
}

int BtControl::on_bluez_interface_added(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    sd_bus *bus = sd_bus_message_get_bus(m);
    const char *path = NULL;
    int r;

    r = sd_bus_message_has_signature(m, "oa{sa{sv}}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Signature mismatch err: %s", strerror(-r));
        return r;
    }

    r = sd_bus_message_read(m, "o", &path);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Object parsing err: %s", strerror(-r));
        return r;
    }

    ADK_LOG_DEBUG(LOGTAG "Object path:%s", path);

    r = sd_bus_message_enter_container(m, 'a', "{sa{sv}}");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Array parsing err: %s", strerror(-r));
        return r;
    }

    while (true) {
        const char *parent = NULL;
        const char *iface = NULL;
        const char *info = NULL;
        a2dp_transport_info transport;

        r = sd_bus_message_enter_container(m, 'e', "sa{sv}");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Dict entry parsing err: %s", strerror(-r));
            return r;
        } else if (r == 0)
            break;

        r = sd_bus_message_read(m, "s", &iface);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Interface parsing err: %s", strerror(-r));
            return r;
        }

        ADK_LOG_DEBUG(LOGTAG "Object path:%s intf: %s added", path, iface);

        r = sd_bus_message_enter_container(m, 'a', "{sv}");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Array parsing err: %s", strerror(-r));
            return r;
        }

        if (0 == r) {
            ADK_LOG_DEBUG(LOGTAG "Empty array of dict");
        }

        while (true) {
            const char *prop = NULL;

            r = sd_bus_message_enter_container(m, 'e', "sv");
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Dict entry parsing err: %s", strerror(-r));
                return r;
            } else if (r == 0) {
                break;
            }

            r = sd_bus_message_read(m, "s", &prop);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Property parsing err: %s", strerror(-r));
                return r;
            }

            ADK_LOG_DEBUG(LOGTAG "Property: %s", prop);

            if (strcmp(iface, BLUEZ_MEDIAPLAYER1_INTF) == 0) {
                ADK_LOG_INFO(LOGTAG "org.bluez.MediaPlayer1 path: %s", path);

                const char *contents = NULL;

                if (strcmp(prop, "Device") == 0) {
                    const char *device_path = NULL;

                    r = sd_bus_message_read(m, "v", "o", &device_path);

                    if (r < 0) {
                        ADK_LOG_ERROR(LOGTAG
                            "Error parsing property Device err: "
                            "err: %s",
                            strerror(-r));
                        break;
                    }

                    btctrl->mp1_paths_[device_path] = path;
                    btctrl->BluezInterfaceUpdated();

                    ADK_LOG_INFO(LOGTAG "DevicePath : %s PlayerPath: %s",
                        device_path, path);

                } else {
                    r = sd_bus_message_skip(m, "v");
                }
            } else if (strcmp(iface, BLUEZ_MEDIACONTROL1_INTF) == 0) {
                if (strcmp(prop, "Connected") == 0) {
                    int connected = 0;
                    r = sd_bus_message_read(m, "v", "b", &connected);
                    if (connected != 0) {
                        ADK_LOG_INFO(LOGTAG "org.bluez.MediaControl1 connected");

                        btctrl->mc1_paths_.insert(path);
                        btctrl->BluezInterfaceUpdated();
                    } else {
                        ADK_LOG_INFO(LOGTAG "org.bluez.MediaControl1 not connected");
                    }
                } else {
                    r = sd_bus_message_skip(m, "v");
                }

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "property parsing err: %s", strerror(-r));
                    return r;
                }
            } else if (strcmp(iface, BLUEZ_DEVICE1_INTF) == 0) {
                if (strcmp(prop, "Connected") == 0) {
                    int connected = 0;
                    r = sd_bus_message_read(m, "v", "b", &connected);
                    if (connected != 0) {
                        ADK_LOG_INFO(LOGTAG "org.bluez.Device1 connected");
                        ADK_LOG_INFO(LOGTAG
                            "New connected device path : %s, existing path: %s",
                            path, btctrl->connected_device_path_.c_str());
                        btctrl->connected_device_path_ = path;
                        btctrl->BluezInterfaceUpdated();
                    } else {
                        ADK_LOG_INFO(LOGTAG "org.bluez.Device1 not connected");
                        if (btctrl->connected_device_path_.compare(path) == 0) {
                            ADK_LOG_INFO(LOGTAG
                                "org.bluez.Device1 connected device disconnected");
                            btctrl->connected_device_path_ = "";
                            btctrl->BluezInterfaceUpdated();
                        }
                    }
                } else {
                    r = sd_bus_message_skip(m, "v");
                }

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "property parsing err: %s", strerror(-r));
                    return r;
                }
            } else if (strcmp(iface, BLUEZ_MEDIATRANSPORT1_INTF) == 0) {
                if (strcmp(prop, "Codec") == 0) {
                    uint8_t codec = 0;
                    r = sd_bus_message_read(m, "v", "y", &codec);

                    ADK_LOG_INFO(LOGTAG "org.bluez.MediaTransport1 codec: %d", codec);
                } else if (strcmp(prop, "UUID") == 0) {
                    const char *uuid = NULL;
                    r = sd_bus_message_read(m, "v", "s", &uuid);
                    if (r < 0) {
                        ADK_LOG_ERROR(LOGTAG
                            "error parsing MediaTransport1 property "
                            "UUID err: %s",
                            strerror(-r));
                    }
                    ADK_LOG_INFO(LOGTAG "Transport UUID : %s", uuid);

                    if (strcmp(UUID_A2DP[0], uuid) == 0) {
                        transport.profile = A2dpTypes::SOURCE;
                    } else if (strcmp(UUID_A2DP[1], uuid) == 0) {
                        transport.profile = A2dpTypes::SINK;
                    } else {
                        ADK_LOG_ERROR(LOGTAG "Invalid transport UUID");
                    }
                }

                else if (strcmp(prop, "AbsVolumeSupport") == 0) {
                    int absSupport = 0;
                    r = sd_bus_message_read(m, "v", "b", &absSupport);
                    if (r < 0) {
                        ADK_LOG_ERROR(LOGTAG
                            "error parsing MediaTransport1 property "
                            "AbsVolumeSupport err: %s",
                            strerror(-r));
                    }

                    transport.abs_volume_support = (absSupport) ? true : false;
                    ADK_LOG_INFO(LOGTAG "AbsVolumeSupport: %d", transport.abs_volume_support);

                } else if (strcmp(prop, "Volume") == 0) {
                    uint16_t volume = 0;
                    r = sd_bus_message_read(m, "v", "q", &volume);
                    if (r < 0) {
                        ADK_LOG_ERROR(LOGTAG
                            "error parsing MediaTransport1 property "
                            "AbsVolumeSupport err: %s",
                            strerror(-r));
                    }

                    ADK_LOG_INFO(LOGTAG "Initial transport volume : %" PRIu16, volume);
                    transport.transport_volume = volume;

                } else if (strcmp(prop, "Muted") == 0) {
                    int isMuted = 0;
                    r = sd_bus_message_read(m, "v", "b", &isMuted);
                    if (r < 0) {
                        ADK_LOG_ERROR(LOGTAG
                            "error parsing MediaTransport1 property "
                            "Mute err: %s",
                            strerror(-r));
                    }

                    ADK_LOG_INFO(LOGTAG "Initial mute status: %d", isMuted);
                    transport.mute = (isMuted) ? true : false;
                }

                else {
                    r = sd_bus_message_skip(m, "v");
                }

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "property parsing err: %s", strerror(-r));
                    return r;
                }
            } else {
                r = sd_bus_message_skip(m, "v");
            }

            r = sd_bus_message_exit_container(m);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "container exit parsing err: %s", strerror(-r));
                return r;
            }
        }

        if (strcmp(iface, BLUEZ_MEDIATRANSPORT1_INTF) == 0)
            btctrl->transports[path] = transport;

        r = sd_bus_message_exit_container(m);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "container0 parsing err: %s", strerror(-r));
            return r;
        }

        r = sd_bus_message_exit_container(m);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "container1 parsing err: %s", strerror(-r));
            return r;
        }
    }

    r = sd_bus_message_exit_container(m);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "final container parsing err: %s", strerror(-r));
        return r;
    }
    return 0;
}

int BtControl::on_bluez_interface_removed(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    int r = 0;

    do {
        BtControl *btctrl = static_cast<BtControl *>(userdata);

        const char *path = NULL;

        r = sd_bus_message_read(m, "o", &path);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "object parsing err: %s", strerror(-r));
            break;
        }

        r = sd_bus_message_enter_container(m, 'a', "s");
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "container parsing err: %s", strerror(-r));
            break;
        }

        while (true) {
            const char *iface = NULL;

            r = sd_bus_message_read(m, "s", &iface);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "interface parsing err: %s", strerror(-r));
                return r;
            } else if (r == 0)
                break;

            if (strcmp(iface, BLUEZ_ADAPTER1_INTF) == 0) {
                ADK_LOG_INFO(LOGTAG "org.bluez.Adapter1 %s removed", path);
                if (btctrl->adapter1_state_) {
                    btctrl->adapter1_state_ = false;
                    btctrl->UnregisterMPRISObject();
                }
            } else if (strcmp(iface, BLUEZ_MEDIAPLAYER1_INTF) == 0) {
                ADK_LOG_INFO(LOGTAG "org.bluez.MediaPlayer1 %s removed", path);
                if (btctrl->player_) {
                    btctrl->mp1_paths_.erase(path);
                    btctrl->BluezInterfaceUpdated();
                }
            } else if (strcmp(iface, BLUEZ_MEDIACONTROL1_INTF) == 0) {
                ADK_LOG_INFO(LOGTAG "org.bluez.MediaControl1 %s removed", path);

                btctrl->mc1_paths_.erase(path);
                btctrl->BluezInterfaceUpdated();
            } else if (strcmp(iface, BLUEZ_DEVICE1_INTF) == 0) {
                ADK_LOG_INFO(LOGTAG "org.bluez.Device1 %s removed", path);

                if (btctrl->connected_device_path_.compare(path) == 0) {
                    btctrl->connected_device_path_ = "";
                    btctrl->BluezInterfaceUpdated();
                }
            } else if (strcmp(iface, BLUEZ_MEDIATRANSPORT1_INTF) == 0) {
                ADK_LOG_INFO(LOGTAG "org.bluez.MediaTransport1 %s removed", path);
                btctrl->transports.erase(path);
            }
        }
        r = sd_bus_message_exit_container(m);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "object parsing err: %s", strerror(-r));
        }
    } while (0);

    ADK_LOG_DEBUG(LOGTAG "%s exit", __func__);
    return 0;
}

int BtControl::bluez_mp1_intf_properties_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *err) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    BtControl *btctrl = static_cast<BtControl *>(userdata);

    const sd_bus_error *e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR(LOGTAG "error %s:", e->message);
        return -1;
    }

    const char *contents = NULL;
    char type;
    int r = sd_bus_message_peek_type(m, &type, &contents);

    if (SD_BUS_TYPE_ARRAY == type) {
        r = sd_bus_message_enter_container(m, type, contents);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "container parsing err: %s", strerror(-r));
            return r;
        }

        for (;;) {
            r = sd_bus_message_peek_type(m, &type, &contents);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "parsing err: %s", strerror(-r));
                break;
            }
            r = sd_bus_message_enter_container(m, type, contents);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "container parsing err: %s", strerror(-r));
                break;
            } else if (r == 0)
                break;

            r = sd_bus_message_read_basic(m, 's', &contents);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "error parsing property name err: %s",
                    strerror(-r));
                break;
            }

            std::string name(contents);

            if (name.compare("Status") == 0) {
                r = parse_property_internal<const char *>(m, "s", &contents);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG
                        "error parsing Adapter1 property "
                        "Status err: %s",
                        strerror(-r));
                    break;
                }
                ADK_LOG_DEBUG(LOGTAG "Status : %s", contents);
                btctrl->BluezPlayerStatusUpdated(contents);
            } else if (name.compare("Track") == 0) {
                parse_metadata(m, btctrl->track_metadata_);
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing property Track error : %s",
                        strerror(-r));
                    break;
                }
                btctrl->player_->SetMetadata(btctrl->track_metadata_);
            } else {
                // Skip Processing of the rest of the containers data of variant type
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

int BtControl::property_set_cb(sd_bus_message *msg, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    BtControl *btctrl = static_cast<BtControl *>(userdata);
    std::lock_guard<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = true;

    const sd_bus_error *e = sd_bus_message_get_error(msg);
    if (e) {
        ADK_LOG_ERROR(LOGTAG "%s error %s:", __func__, e->message);
        btctrl->property_set_status_ = -1;
        btctrl->mpris_player_prop_cv_.notify_one();
        return -1;
    }

    btctrl->property_set_status_ = 0;
    btctrl->mpris_player_prop_cv_.notify_one();
    return 0;
}

int BtControl::append_default_mpris_properties(sd_bus_message *msg) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    int r = sd_bus_message_open_container(msg, SD_BUS_TYPE_ARRAY, "{sv}");
    if (r < 0)
        return r;

    append_mpris_property<const char *>(msg, "PlaybackStatus", "s", "stopped");
    append_mpris_property<const char *>(msg, "LoopStatus", "s", "None");
    append_mpris_property<double>(msg, "Rate", "d", 1.0);
    append_mpris_property<int>(msg, "Shuffle", "b", 1);

    append_default_metadata(msg);

    append_mpris_property<double>(msg, "Volume", "d", 1.0);
    append_mpris_property<int64_t>(msg, "Position", "x", 0);
    append_mpris_property<double>(msg, "MinimumRate", "d", 1.0);
    append_mpris_property<double>(msg, "MaximumRate", "d", 1.0);
    append_mpris_property<int>(msg, "CanGoNext", "b", 1);
    append_mpris_property<int>(msg, "CanGoPrevious", "b", 1);
    append_mpris_property<int>(msg, "CanPlay", "b", 1);
    append_mpris_property<int>(msg, "CanPause", "b", 1);
    append_mpris_property<int>(msg, "CanSeek", "b", 1);
    append_mpris_property<int>(msg, "CanControl", "b", 1);

    r = sd_bus_message_close_container(msg);
    ADK_LOG_DEBUG(LOGTAG "%s exit", __func__);
    return r;
}

int BtControl::append_default_metadata(sd_bus_message *msg) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    int r = sd_bus_message_open_container(msg, SD_BUS_TYPE_DICT_ENTRY, "sv");
    if (r < 0)
        return r;

    r = sd_bus_message_append_basic(msg, 's', "Metadata");
    if (r < 0)
        return r;

    r = sd_bus_message_open_container(msg, SD_BUS_TYPE_VARIANT, "a{sv}");
    if (r < 0)
        return r;

    r = sd_bus_message_open_container(msg, SD_BUS_TYPE_ARRAY, "{sv}");
    if (r < 0)
        return r;

    append_mpris_property<const char *>(msg, "xesam:title", "s", "Title");
    append_mpris_array_property(msg, "xesam:artist", "as", "Artist");
    append_mpris_property<const char *>(msg, "xesam:album", "s", "Album");
    append_mpris_array_property(msg, "xesam:genre", "as", "Genre");
    append_mpris_property<const char *>(msg, "xesam:url", "s", "Url");
    append_mpris_property<const char *>(msg, "mpris:artUrl", "s", "ArtUrl");
    append_mpris_property<const char *>(msg, "xesam:audioChannels", "s",
        "AudioChannels");

    append_mpris_property<int64_t>(msg, "mpris:length", "x", 10000000);
    append_mpris_property<int32_t>(msg, "xesam:audioBitrate", "i", 32);
    append_mpris_property<double>(msg, "xesam:audioSampleRate", "d", 44100.0);

    append_mpris_property<const char *>(msg, "mpris:trackid", "o",
        "/TrackId/0");

    r = sd_bus_message_close_container(msg);
    if (r < 0)
        return r;

    r = sd_bus_message_close_container(msg);
    if (r < 0)
        return r;

    r = sd_bus_message_close_container(msg);
    ADK_LOG_DEBUG(LOGTAG "%s exit", __func__);
    return r;
}

int BtControl::method_next(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    btctrl->PostMPRISPlaybackControlCmd("Next");
    return sd_bus_reply_method_return(m, NULL);
}

int BtControl::method_previous(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    btctrl->PostMPRISPlaybackControlCmd("Previous");
    return sd_bus_reply_method_return(m, NULL);
}

int BtControl::method_pause(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    btctrl->PostMPRISPlaybackControlCmd("Pause");
    return sd_bus_reply_method_return(m, NULL);
}

int BtControl::method_play_pause(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    btctrl->PostMPRISPlaybackControlCmd("PlayPause");
    return sd_bus_reply_method_return(m, NULL);
}

int BtControl::method_stop(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    btctrl->PostMPRISPlaybackControlCmd("Stop");
    return sd_bus_reply_method_return(m, NULL);
}

int BtControl::method_play(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    //    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    ADK_LOG_DEBUG(LOGTAG "%s thread:%ld", __func__, std::this_thread::get_id());

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    btctrl->PostMPRISPlaybackControlCmd("Play");
    return sd_bus_reply_method_return(m, NULL);
}

int BtControl::method_seek(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    int64_t t;

    int r = sd_bus_message_read(m, "x", &t);
    if (r < 0) {
        return r;
    }

    sd_bus_message *msg = NULL;
    sd_bus_error error = SD_BUS_ERROR_NULL;

    do {
        r = sd_bus_message_new_method_call(btctrl->sdbus_, &msg,
            btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
            MPRIS_PLAYER_INTF, "Seek");

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to create method call message object for Seek");
            break;
        }

        r = sd_bus_message_append_basic(msg, 'x', &t);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Append seek value failed");
            break;
        }

        r = sd_bus_call(btctrl->sys_bus_, msg, 0, &error, NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to issue Seek method call: %s",
                error.message);
            break;
        }
    } while (0);

    if (NULL != msg)
        sd_bus_message_unref(msg);
    sd_bus_error_free(&error);

    if (r < 0) {
        return -1;
    }

    return sd_bus_reply_method_return(m, NULL);
}

int BtControl::method_set_position(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    int64_t t;
    char *track_id;

    int r = sd_bus_message_read(m, "ox", &track_id, &t);
    if (r < 0) {
        return r;
    }

    sd_bus_message *msg = NULL;
    sd_bus_error error = SD_BUS_ERROR_NULL;

    do {
        r = sd_bus_message_new_method_call(btctrl->sdbus_, &msg,
            btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
            MPRIS_PLAYER_INTF, "SetPosition");

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to create method call message object for Seek");
            break;
        }

        r = sd_bus_message_append(msg, "ox", track_id, t);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Append SetPosition failed");
            break;
        }

        r = sd_bus_call(btctrl->sys_bus_, msg, 0, &error, NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to issue SetPosition method call: %s",
                error.message);
            break;
        }
    } while (0);

    if (NULL != msg)
        sd_bus_message_unref(msg);
    sd_bus_error_free(&error);

    if (r < 0) {
        return -1;
    }

    return sd_bus_reply_method_return(m, NULL);
}

int BtControl::method_open_uri(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    const char *uri;

    int r = sd_bus_message_read(m, "s", &uri);
    if (r < 0) {
        return r;
    }

    sd_bus_message *msg = NULL;
    sd_bus_error error = SD_BUS_ERROR_NULL;

    do {
        r = sd_bus_message_new_method_call(btctrl->sdbus_, &msg,
            btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
            MPRIS_PLAYER_INTF, "OpenUri");

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to create method call message object for Seek");
            break;
        }

        r = sd_bus_message_append_basic(msg, 's', uri);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Append OpenUri failed");
            break;
        }

        r = sd_bus_call(btctrl->sys_bus_, msg, 0, &error, NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to issue OpenUri method call: %s",
                error.message);
            break;
        }
    } while (0);

    if (NULL != msg)
        sd_bus_message_unref(msg);
    sd_bus_error_free(&error);

    if (r < 0) {
        return -1;
    }

    return sd_bus_reply_method_return(m, NULL);
}

int BtControl::mpris_player_seeked(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    int64_t position;

    int r = sd_bus_message_read_basic(m, 'x', &position);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to parse Seeked position %s", strerror(-r));
    } else {
        ADK_LOG_INFO(LOGTAG "position: %ld", position);

        btctrl->seeked_position_ = position;
        std::lock_guard<std::mutex> lk(btctrl->emit_mpris_prop_mutex_);
        btctrl->mpris_player_prop_updated_ = true;
        btctrl->updated_mrpis_property_ = "";
        btctrl->emit_mpris_prop_cv_.notify_one();
    }
    return 0;
}

int BtControl::property_get_playback_status(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s thread:%ld", __func__, std::this_thread::get_id());

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    std::unique_lock<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = false;

    int r = sd_bus_call_method_async(btctrl->sdbus_, NULL,
        btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
        "org.freedesktop.DBus.Properties", "Get", playback_status_get_cb,
        btctrl, "ss", MPRIS_PLAYER_INTF, "PlaybackStatus");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue PlaybackStatus.Get async call");
        return r;
    } else
        ADK_LOG_INFO(LOGTAG "Issued PlaybackStatus.Get async call");

    btctrl->mpris_player_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyReady, btctrl));
    ADK_LOG_INFO(LOGTAG "%s appending playback status: %s", __func__,
        str_prop_status.c_str());
    return sd_bus_message_append(reply, "s", str_prop_status.c_str());
}

int BtControl::property_get_loop_status(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s thread:%ld", __func__, std::this_thread::get_id());

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    std::unique_lock<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = false;

    int r = sd_bus_call_method_async(btctrl->sdbus_, NULL,
        btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
        "org.freedesktop.DBus.Properties", "Get", loopstatus_get_cb, btctrl,
        "ss", MPRIS_PLAYER_INTF, "LoopStatus");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue LoopStatus.Get async call");

        return r;
    } else
        ADK_LOG_INFO(LOGTAG "Issued LoopStatus.Get async call");

    btctrl->mpris_player_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyReady, btctrl));
    return sd_bus_message_append(reply, "s", str_prop_status.c_str());
}

int BtControl::property_set_loop_status(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    const char *loop_status;

    std::unique_lock<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = false;

    int r = sd_bus_message_read(reply, "s", &loop_status);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s message reading failed", __func__);
        return r;
    }

    ADK_LOG_DEBUG(LOGTAG "Loop Status: %s", loop_status);

    r = sd_bus_call_method_async(btctrl->sdbus_, NULL,
        btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
        "org.freedesktop.DBus.Properties", "Set", property_set_cb, btctrl,
        "ssv", MPRIS_PLAYER_INTF, "LoopStatus", "s", loop_status);

    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue LoopStatus set method call %s",
            error->message);
        return r;
    }
    btctrl->mpris_player_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyReady, btctrl));
    return btctrl->property_set_status_;
}

int BtControl::property_get_rate(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    std::unique_lock<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = false;

    int r = sd_bus_call_method_async(btctrl->sdbus_, NULL,
        btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
        "org.freedesktop.DBus.Properties", "Get", rate_get_cb, btctrl, "ss",
        MPRIS_PLAYER_INTF, "Rate");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue Rate.Get async call");

        return r;
    } else
        ADK_LOG_INFO(LOGTAG "Issued Rate.Get async call");

    btctrl->mpris_player_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyReady, btctrl));
    return sd_bus_message_append(reply, "d", double_prop_status);
}

int BtControl::property_set_rate(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    double rate;

    std::unique_lock<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = false;

    int r = sd_bus_message_read(reply, "d", &rate);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s message reading failed", __func__);
        return r;
    }

    ADK_LOG_DEBUG(LOGTAG "rate: %lf", rate);

    r = sd_bus_call_method_async(btctrl->sdbus_, NULL,
        btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
        "org.freedesktop.DBus.Properties", "Set", property_set_cb, btctrl,
        "ssv", MPRIS_PLAYER_INTF, "Rate", "d", rate);

    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue Rate set method call %s",
            error->message);
        return r;
    }
    btctrl->mpris_player_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyReady, btctrl));
    return btctrl->property_set_status_;
}

int BtControl::property_get_shuffle(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    std::unique_lock<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = false;

    int r = sd_bus_call_method_async(btctrl->sdbus_, NULL,
        btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
        "org.freedesktop.DBus.Properties", "Get", shuffle_get_cb, btctrl,
        "ss", MPRIS_PLAYER_INTF, "Shuffle");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue Shuffle.Get async call");

        return r;
    } else
        ADK_LOG_INFO(LOGTAG "Issued Shuffle.Get async call");

    btctrl->mpris_player_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyReady, btctrl));
    return sd_bus_message_append(reply, "b", int_prop_status);
}

int BtControl::property_set_shuffle(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    int shuffle;

    std::unique_lock<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = false;

    int r = sd_bus_message_read(reply, "b", &shuffle);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s message reading failed", __func__);
        return r;
    }

    ADK_LOG_DEBUG(LOGTAG "shuffle: %d", shuffle);

    r = sd_bus_call_method_async(btctrl->sdbus_, NULL,
        btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
        "org.freedesktop.DBus.Properties", "Set", property_set_cb, btctrl,
        "ssv", MPRIS_PLAYER_INTF, "Shuffle", "b", shuffle);

    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue Shuffle set method call %s",
            error->message);
        return r;
    }
    btctrl->mpris_player_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyReady, btctrl));
    return btctrl->property_set_status_;
}

int BtControl::property_get_metadata(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s thread:%ld ", __func__, std::this_thread::get_id());

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    if (nullptr == btctrl) {
        ADK_LOG_ERROR(LOGTAG "%s btctrl is null", __func__);
    }

    std::unique_lock<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = false;
    int r = sd_bus_call_method_async(btctrl->sdbus_, NULL,
        btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
        "org.freedesktop.DBus.Properties", "Get", metadata_get_cb, btctrl,
        "ss", MPRIS_PLAYER_INTF, "Metadata");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue Metadata.Get async call");
        return r;
    } else
        ADK_LOG_INFO(LOGTAG "Issued Metadata.Get async call");

    btctrl->mpris_player_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyReady, btctrl));
    r = btctrl->AppendCurrentMetadata(reply);
    ADK_LOG_DEBUG(LOGTAG "%s exit", __func__);
    return r;
}

int BtControl::property_get_volume(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    std::unique_lock<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = false;

    int r = sd_bus_call_method_async(btctrl->sdbus_, NULL,
        btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
        "org.freedesktop.DBus.Properties", "Get", volume_get_cb, btctrl,
        "ss", MPRIS_PLAYER_INTF, "Volume");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue Volume.Get async call");

        return r;
    } else
        ADK_LOG_INFO(LOGTAG "Issued Volume.Get async call");

    btctrl->mpris_player_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyReady, btctrl));
    return sd_bus_message_append(reply, "d", double_prop_status);
}

int BtControl::property_set_volume(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    double volume;

    std::unique_lock<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = false;

    int r = sd_bus_message_read(reply, "d", &volume);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "%s message reading failed", __func__);
        return r;
    }

    ADK_LOG_DEBUG(LOGTAG "volume: %lf", volume);

    r = sd_bus_call_method_async(btctrl->sdbus_, NULL,
        btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
        "org.freedesktop.DBus.Properties", "Set", property_set_cb, btctrl,
        "ssv", MPRIS_PLAYER_INTF, "Volume", "d", volume);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue Rate set method call %s",
            error->message);
    }

    btctrl->mpris_player_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyReady, btctrl));
    return btctrl->property_set_status_;
}

int BtControl::property_get_position(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    std::unique_lock<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = false;

    int r = sd_bus_call_method_async(btctrl->sdbus_, NULL,
        btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
        "org.freedesktop.DBus.Properties", "Get", position_get_cb, btctrl,
        "ss", MPRIS_PLAYER_INTF, "Position");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue Position.Get async call");

        return r;
    } else
        ADK_LOG_INFO(LOGTAG "Issued Position.Get async call");

    btctrl->mpris_player_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyReady, btctrl));
    return sd_bus_message_append(reply, "x", int64_prop_status);
}

int BtControl::property_get_min_rate(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    std::unique_lock<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = false;

    int r = sd_bus_call_method_async(btctrl->sdbus_, NULL,
        btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
        "org.freedesktop.DBus.Properties", "Get", minrate_get_cb, btctrl,
        "ss", MPRIS_PLAYER_INTF, "MinimumRate");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue MinimumRate.Get async call");

        return r;
    } else
        ADK_LOG_INFO(LOGTAG "Issued MinimumRate.Get async call");

    btctrl->mpris_player_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyReady, btctrl));
    return sd_bus_message_append(reply, "d", double_prop_status);
}

int BtControl::property_get_max_rate(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    std::unique_lock<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = false;

    int r = sd_bus_call_method_async(btctrl->sdbus_, NULL,
        btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
        "org.freedesktop.DBus.Properties", "Get", maxrate_get_cb, btctrl,
        "ss", MPRIS_PLAYER_INTF, "MaximumRate");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue MaximumRate.Get async call");

        return r;
    } else
        ADK_LOG_INFO(LOGTAG "Issued MaximumRate.Get async call");

    btctrl->mpris_player_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyReady, btctrl));
    return sd_bus_message_append(reply, "d", double_prop_status);
}

int BtControl::property_get_can_go_next(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    std::unique_lock<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = false;

    int r = sd_bus_call_method_async(btctrl->sdbus_, NULL,
        btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
        "org.freedesktop.DBus.Properties", "Get", can_go_nxt_get_cb, btctrl,
        "ss", MPRIS_PLAYER_INTF, "CanGoNext");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue CanGoNext.Get async call");

        return r;
    } else
        ADK_LOG_INFO(LOGTAG "Issued CanGoNext.Get async call");

    btctrl->mpris_player_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyReady, btctrl));
    return sd_bus_message_append(reply, "b", int_prop_status);
}

int BtControl::property_get_can_go_previous(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    std::unique_lock<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = false;

    int r = sd_bus_call_method_async(btctrl->sdbus_, NULL,
        btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
        "org.freedesktop.DBus.Properties", "Get", can_go_prev_get_cb,
        btctrl, "ss", MPRIS_PLAYER_INTF, "CanGoPrevious");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue CanGoPrevious.Get async call");

        return r;
    } else
        ADK_LOG_INFO(LOGTAG "Issued CanGoPrevious.Get async call");

    btctrl->mpris_player_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyReady, btctrl));
    return sd_bus_message_append(reply, "b", int_prop_status);
}

int BtControl::property_get_can_play(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    std::unique_lock<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = false;

    int r = sd_bus_call_method_async(btctrl->sdbus_, NULL,
        btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
        "org.freedesktop.DBus.Properties", "Get", can_play_get_cb, btctrl,
        "ss", MPRIS_PLAYER_INTF, "CanPlay");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue CanPlay.Get async call");

        return r;
    } else
        ADK_LOG_INFO(LOGTAG "Issued CanPlay.Get async call");

    btctrl->mpris_player_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyReady, btctrl));
    return sd_bus_message_append(reply, "b", int_prop_status);
}

int BtControl::property_get_can_pause(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    std::unique_lock<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = false;

    int r = sd_bus_call_method_async(btctrl->sdbus_, NULL,
        btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
        "org.freedesktop.DBus.Properties", "Get", can_pause_get_cb, btctrl,
        "ss", MPRIS_PLAYER_INTF, "CanPause");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue CanPause.Get async call");

        return r;
    } else
        ADK_LOG_INFO(LOGTAG "Issued CanPause.Get async call");

    btctrl->mpris_player_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyReady, btctrl));
    return sd_bus_message_append(reply, "b", int_prop_status);
}

int BtControl::property_get_can_seek(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    std::unique_lock<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = false;

    int r = sd_bus_call_method_async(btctrl->sdbus_, NULL,
        btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
        "org.freedesktop.DBus.Properties", "Get", can_seek_get_cb, btctrl,
        "ss", MPRIS_PLAYER_INTF, "CanSeek");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue CanSeek.Get async call");

        return r;
    } else
        ADK_LOG_INFO(LOGTAG "Issued CanSeek.Get async call");

    btctrl->mpris_player_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyReady, btctrl));
    return sd_bus_message_append(reply, "b", int_prop_status);
}

int BtControl::property_get_can_control(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    std::unique_lock<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
    btctrl->mpris_player_prop_ready_ = false;

    int r = sd_bus_call_method_async(btctrl->sdbus_, NULL,
        btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
        "org.freedesktop.DBus.Properties", "Get", can_control_get_cb,
        btctrl, "ss", MPRIS_PLAYER_INTF, "CanControl");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue CanControl.Get async call");

        return r;
    } else
        ADK_LOG_INFO(LOGTAG "Issued CanControl.Get async call");

    btctrl->mpris_player_prop_cv_.wait(lk, std::bind(&BtControl::isPropertyReady, btctrl));
    return sd_bus_message_append(reply, "b", int_prop_status);
}

int BtControl::playback_status_get_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    if (btctrl == NULL) {
        std::lock_guard<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
        btctrl->mpris_player_prop_ready_ = true;
        btctrl->mpris_player_prop_cv_.notify_one();
        return -1;
    }

    int r = btctrl->parse_property<const char *>(m, "s", str_prop_status);
    ADK_LOG_INFO(LOGTAG "Playback Status: %s", str_prop_status.c_str());
    return r;
}

int BtControl::loopstatus_get_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    if (btctrl == NULL) {
        std::lock_guard<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
        btctrl->mpris_player_prop_ready_ = true;
        btctrl->mpris_player_prop_cv_.notify_one();
        return -1;
    }
    int r = btctrl->parse_property<const char *>(m, "s", str_prop_status);
    ADK_LOG_INFO(LOGTAG "Loop Status: %s", str_prop_status.c_str());
    return r;
}

int BtControl::shuffle_get_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    if (btctrl == NULL) {
        std::lock_guard<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
        btctrl->mpris_player_prop_ready_ = true;
        btctrl->mpris_player_prop_cv_.notify_one();
        return -1;
    }

    int r = btctrl->parse_property<int>(m, "b", int_prop_status);
    ADK_LOG_INFO(LOGTAG "Shuffle: %d", int_prop_status);
    return r;
}

int BtControl::rate_get_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    if (btctrl == NULL) {
        std::lock_guard<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
        btctrl->mpris_player_prop_ready_ = true;
        btctrl->mpris_player_prop_cv_.notify_one();
        return -1;
    }

    int r = btctrl->parse_property<double>(m, "d", double_prop_status);
    ADK_LOG_INFO(LOGTAG "Rate: %lf", double_prop_status);
    return r;
}

int BtControl::metadata_get_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    std::lock_guard<std::mutex> lk(btctrl->mpris_player_prop_mutex_);

    if (btctrl == NULL) {
        btctrl->mpris_player_prop_ready_ = true;
        btctrl->mpris_player_prop_cv_.notify_one();
        return -1;
    }

    const sd_bus_error *e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR(LOGTAG "%s errno:%d error:%s", __func__,
            sd_bus_error_get_errno(e), e->message);
        btctrl->mpris_player_prop_ready_ = true;
        btctrl->mpris_player_prop_cv_.notify_one();
        return -1;
    }

    const char *contents = NULL;
    char type;

    int r = sd_bus_message_peek_type(m, &type, &contents);

    r = sd_bus_message_enter_container(m, type, contents);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to enter variant %s", strerror(-r));
        btctrl->mpris_player_prop_ready_ = true;
        btctrl->mpris_player_prop_cv_.notify_one();
        return r;
    }

    r = sd_bus_message_peek_type(m, &type, &contents);

    if (SD_BUS_TYPE_ARRAY == type) {
        r = sd_bus_message_enter_container(m, type, contents);

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "container parsing err: %s", strerror(-r));
            btctrl->mpris_player_prop_ready_ = true;
            btctrl->mpris_player_prop_cv_.notify_one();
            return r;
        }

        for (;;) {
            r = sd_bus_message_peek_type(m, &type, &contents);

            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "parsing err: %s", strerror(-r));
                break;
            }

            r = sd_bus_message_enter_container(m, type, contents);

            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "parsing err: %s", strerror(-r));
                break;
            }

            r = sd_bus_message_read_basic(m, 's', &contents);

            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "error parsing property name err: %s",
                    strerror(-r));
                break;
            }

            if (r == 0)
                break;

            ADK_LOG_INFO(LOGTAG "Property name : %s", contents);

            std::string name(contents);

            if (name.compare("mpris:trackid") == 0) {
                r = parse_property_internal<const char *>(m, "o", &contents);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing mpris:trackid msg: %s",
                        strerror(-r));
                    break;
                }
                btctrl->track_id_ = contents;
            } else if (name.compare("mpris:artUrl") == 0) {
                r = parse_property_internal<const char *>(m, "s", &contents);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing mpris:artUrl msg: %s",
                        strerror(-r));
                    break;
                }
                btctrl->track_metadata_[adk::MediaPlayer::Tag::CoverArt] = contents;
            } else if (name.compare("mpris:length") == 0) {
                int64_t track_len;
                r = parse_property_internal<int64_t>(m, "x", &track_len);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing mpris:length msg: %s",
                        strerror(-r));
                    break;
                }
                btctrl->track_metadata_[adk::MediaPlayer::Tag::Duration] =
                    std::to_string(track_len);

            } else if (name.compare("xesam:title") == 0) {
                r = parse_property_internal<const char *>(m, "s", &contents);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing xesam:title msg: %s",
                        strerror(-r));
                    break;
                }
                btctrl->track_metadata_[adk::MediaPlayer::Tag::Title] = contents;
            } else if (name.compare("xesam:album") == 0) {
                r = parse_property_internal<const char *>(m, "s", &contents);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing xesam:album msg: %s",
                        strerror(-r));
                    break;
                }
                btctrl->track_metadata_[adk::MediaPlayer::Tag::Album] = contents;
            } else if (name.compare("xesam:artist") == 0) {
                r = parse_array_property<const char *>(m, &contents);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing xesam:artist msg: %s",
                        strerror(-r));
                    break;
                }
                btctrl->track_metadata_[adk::MediaPlayer::Tag::Artist] = contents;
                ADK_LOG_INFO(LOGTAG "xesam:artist : %s",
                    btctrl->track_metadata_[adk::MediaPlayer::Tag::Artist].c_str());
            } else if (name.compare("xesam:genre") == 0) {
                r = parse_array_property<const char *>(m, &contents);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing xesam:genre msg: %s",
                        strerror(-r));
                    break;
                }
                btctrl->track_metadata_[adk::MediaPlayer::Tag::Genre] = contents;
                ADK_LOG_INFO(LOGTAG "xesam:genre : %s",
                    btctrl->track_metadata_[adk::MediaPlayer::Tag::Genre].c_str());
            } else if (name.compare("xesam:audioBitrate") == 0) {
                int32_t tmp;
                r = parse_property_internal<int32_t>(m, "i", &tmp);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing xesam:audioBitrate msg: %s",
                        strerror(-r));
                    break;
                }
                btctrl->track_metadata_[adk::MediaPlayer::Tag::AudioBitrate] =
                    std::to_string(tmp);
            } else if (name.compare("xesam:audioChannels") == 0) {
                r = parse_property_internal<const char *>(m, "s", &contents);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing xesam:audioChannels msg: %s",
                        strerror(-r));
                    break;
                }
                btctrl->track_metadata_[adk::MediaPlayer::Tag::Channels] = contents;
            } else if (name.compare("xesam:url") == 0) {
                r = parse_property_internal<const char *>(m, "s", &contents);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing xesam:url msg: %s",
                        strerror(-r));
                    break;
                }
                btctrl->track_metadata_[adk::MediaPlayer::Tag::Url] = contents;
            } else if (name.compare("xesam:audioSampleRate") == 0) {
                double tmp;
                r = parse_property_internal<double>(m, "d", &tmp);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing xesam:audioSampleRate msg: %s",
                        strerror(-r));
                    break;
                }
                btctrl->track_metadata_[adk::MediaPlayer::Tag::SampleRate] =
                    std::to_string(tmp);
            } else {
                /// Skip Processing of the rest of the properties
                r = sd_bus_message_skip(m, "v");
            }

            r = sd_bus_message_exit_container(m);
        }
        r = sd_bus_message_exit_container(m);

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "parsing err: %s", strerror(-r));
        }
    } else {
        ADK_LOG_ERROR(LOGTAG "Not an array container %d %s", type, strerror(-r));
    }

    btctrl->mpris_player_prop_ready_ = true;
    btctrl->mpris_player_prop_cv_.notify_one();

    return r;
}

int BtControl::volume_get_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    if (btctrl == NULL) {
        std::lock_guard<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
        btctrl->mpris_player_prop_ready_ = true;
        btctrl->mpris_player_prop_cv_.notify_one();
        return -1;
    }

    int r = btctrl->parse_property<double>(m, "d", double_prop_status);
    ADK_LOG_INFO(LOGTAG "Volume: %lf", double_prop_status);
    return r;
}

int BtControl::position_get_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    if (btctrl == NULL) {
        std::lock_guard<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
        btctrl->mpris_player_prop_ready_ = true;
        btctrl->mpris_player_prop_cv_.notify_one();
        return -1;
    }

    int r = btctrl->parse_property<int64_t>(m, "x", int64_prop_status);
    ADK_LOG_INFO(LOGTAG "Position: %" PRId64 "", int64_prop_status);
    return r;
}

int BtControl::minrate_get_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    if (btctrl == NULL) {
        std::lock_guard<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
        btctrl->mpris_player_prop_ready_ = true;
        btctrl->mpris_player_prop_cv_.notify_one();
        return -1;
    }

    int r = btctrl->parse_property<double>(m, "d", double_prop_status);
    ADK_LOG_INFO(LOGTAG "MinRate: %lf", double_prop_status);
    return r;
}

int BtControl::maxrate_get_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    if (btctrl == NULL) {
        std::lock_guard<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
        btctrl->mpris_player_prop_ready_ = true;
        btctrl->mpris_player_prop_cv_.notify_one();
        return -1;
    }

    int r = btctrl->parse_property<double>(m, "d", double_prop_status);
    ADK_LOG_INFO(LOGTAG "MinRate: %lf", double_prop_status);
    return r;
}

int BtControl::can_go_nxt_get_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    if (btctrl == NULL) {
        std::lock_guard<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
        btctrl->mpris_player_prop_ready_ = true;
        btctrl->mpris_player_prop_cv_.notify_one();
        return -1;
    }

    int r = btctrl->parse_property<int>(m, "b", int_prop_status);
    ADK_LOG_INFO(LOGTAG "CanGoNext: %d", int_prop_status);
    return r;
}

int BtControl::can_go_prev_get_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    if (btctrl == NULL) {
        std::lock_guard<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
        btctrl->mpris_player_prop_ready_ = true;
        btctrl->mpris_player_prop_cv_.notify_one();
        return -1;
    }

    int r = btctrl->parse_property<int>(m, "b", int_prop_status);
    ADK_LOG_INFO(LOGTAG "CanGoPrevious: %d", int_prop_status);
    return r;
}

int BtControl::can_play_get_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    if (btctrl == NULL) {
        std::lock_guard<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
        btctrl->mpris_player_prop_ready_ = true;
        btctrl->mpris_player_prop_cv_.notify_one();
        return -1;
    }

    int r = btctrl->parse_property<int>(m, "b", int_prop_status);
    ADK_LOG_INFO(LOGTAG "CanPlay: %d", int_prop_status);
    return r;
}

int BtControl::can_pause_get_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    if (btctrl == NULL) {
        std::lock_guard<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
        btctrl->mpris_player_prop_ready_ = true;
        btctrl->mpris_player_prop_cv_.notify_one();
        return -1;
    }

    int r = btctrl->parse_property<int>(m, "b", int_prop_status);
    ADK_LOG_INFO(LOGTAG "CanPause: %d", int_prop_status);
    return r;
}

int BtControl::can_seek_get_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    if (btctrl == NULL) {
        std::lock_guard<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
        btctrl->mpris_player_prop_ready_ = true;
        btctrl->mpris_player_prop_cv_.notify_one();
        return -1;
    }

    int r = btctrl->parse_property<int>(m, "b", int_prop_status);
    ADK_LOG_INFO(LOGTAG "CanSeek: %d", int_prop_status);
    return r;
}

int BtControl::can_control_get_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    if (btctrl == NULL) {
        std::lock_guard<std::mutex> lk(btctrl->mpris_player_prop_mutex_);
        btctrl->mpris_player_prop_ready_ = true;
        btctrl->mpris_player_prop_cv_.notify_one();
        return -1;
    }

    int r = btctrl->parse_property<int>(m, "b", int_prop_status);
    ADK_LOG_INFO(LOGTAG "CanControl: %d", int_prop_status);
    return r;
}

template <typename T, typename U>
int BtControl::parse_property(sd_bus_message *m, const char *type, U &value) {
    std::lock_guard<std::mutex> lk(mpris_player_prop_mutex_);
    const sd_bus_error *e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR(LOGTAG "%s errno:%d error:%s", __func__,
            sd_bus_error_get_errno(e), e->message);
        mpris_player_prop_ready_ = true;
        mpris_player_prop_cv_.notify_one();
        return -1;
    }

    T tmp_value;
    int r = parse_property_internal<T>(m, type, &tmp_value);
    value = tmp_value;

    mpris_player_prop_ready_ = true;
    mpris_player_prop_cv_.notify_one();
    return r;
}

void BtControl::OnSystemVolumeUpdated(double volume) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    uint16_t tvolume = (uint16_t)round((round(volume * 100) * 1.27));

    ADK_LOG_DEBUG(LOGTAG "SysVolume: %lf TVolume: %" PRIu16, volume, tvolume);

    auto it = transports.begin();
    for (; it != transports.end(); it++) {
        ADK_LOG_DEBUG(LOGTAG "Object path: %s\n", it->first.c_str());
        ADK_LOG_DEBUG(LOGTAG "TransportVolume: %" PRIu16 " AbsoluteSupport: %d Profile: %d",
            it->second.transport_volume, it->second.abs_volume_support, static_cast<int>(it->second.profile));
        A2dpTypes transport_type = it->second.profile;
        switch (transport_type) {
            case A2dpTypes::SINK: {
                if (is_speaker_as_sink) {
                    if ((it->second.abs_volume_support) && (abs(it->second.transport_volume - tvolume) > ACCEPTABLE_DIFFERENCE)) {
                        it->second.transport_volume = tvolume;

                        UpdateBtTransport<uint16_t>(it->first.c_str(), "Volume", "q", it->second.transport_volume);
                    }
                }
            } break;
            case A2dpTypes::SOURCE: {
                if (!it->second.abs_volume_support) {
                    UpdateBtPulseSinkVolume(volume);
                }
            } break;
        }
    }

    ADK_LOG_DEBUG(LOGTAG "%s EXIT", __func__);
}

void BtControl::OnTransportVolumeChange(const char *path, uint16_t volume) {
    ADK_LOG_DEBUG(LOGTAG "%s Transport Path %s", __func__, path);

    auto it = transports.find(path);

    if (it == transports.end())
        return;

    ADK_LOG_DEBUG(LOGTAG "OldVolumeLevel: %" PRIu16 " NewVolumeLevel: %" PRIu16 " AbsoluteSupport: %d Profile: %d",
        it->second.transport_volume, volume, it->second.abs_volume_support, static_cast<int>(it->second.profile));

    A2dpTypes transport_type = it->second.profile;
    switch (transport_type) {
        case A2dpTypes::SINK: {
            if ((it->second.abs_volume_support) && (it->second.transport_volume != volume)) {
                it->second.transport_volume = volume;

                if (is_speaker_as_sink) {
                    double svolume = round((double)it->second.transport_volume / 1.27) / 100;
                    player_->SetVolume(svolume);
                } else {
                    for (auto itr = transports.begin(); itr != transports.end(); itr++) {
                        if (itr->second.profile == A2dpTypes::SOURCE) {
                            if (itr->second.abs_volume_support) {
                                itr->second.transport_volume = volume;

                                // TODO:Update the BT Volume for the sink device
                                remote_bt_snk_volume = round((double)itr->second.transport_volume / 1.27) / 100;
                                UpdateBtTransport<uint16_t>(itr->first.c_str(), "Volume", "q", itr->second.transport_volume);

                            } else {
                                double btvolume = round((double)volume / 1.27) / 100;
                                UpdateBtPulseSinkVolume(btvolume);
                            }
                        }
                    }
                }
            }
        } break;
        case A2dpTypes::SOURCE: {
            if ((it->second.abs_volume_support) && (it->second.transport_volume != volume)) {
                it->second.transport_volume = volume;
                // TODO:Update the BT Volume for the sink device
                remote_bt_snk_volume = round((double)(it->second.transport_volume) / 1.27) / 100;

                if (!is_speaker_as_sink) {
                    for (auto itr = transports.begin(); itr != transports.end(); itr++) {
                        if (itr->second.profile == A2dpTypes::SINK) {
                            if (itr->second.abs_volume_support) {
                                itr->second.transport_volume = volume;

                                UpdateBtTransport<uint16_t>(itr->first.c_str(), "Volume", "q", itr->second.transport_volume);
                            }
                        }
                    }
                }
            }
        } break;
    }
}

/*void BtControl::PrintTransportDetails() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    for (auto it = transports.begin(); it != transports.end(); it++) {
        ADK_LOG_DEBUG(LOGTAG "Object path: %s\n", it->first.c_str());
        ADK_LOG_DEBUG(LOGTAG "TuVolume: %" PRIu16 " Abs: %d Profile: %d", it->second.transport_volume, it->second.abs_volume_support, static_cast<int>(it->second.profile));
    }
}*/

void BtControl::OnSinkListUpdate(std::shared_ptr<adk::audiomanager::EventMsg> msg) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    std::string sink_list(msg->data.sink_list_updated.sinks_list);
    is_speaker_as_sink = (sink_list.find("speaker") != std::string::npos);
    ADK_LOG_DEBUG(LOGTAG "Speaker as sink: %d", is_speaker_as_sink);
}

void BtControl::OnDelayUpdate(std::shared_ptr<adk::audiomanager::EventMsg> msg) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    uint16_t delay = msg->data.delay_update.delay;
    // Get the Transports info from Transport list and update the delay for the transport associated to A2DpSink
    for (auto itr = transports.begin(); itr != transports.end(); itr++) {
        if (itr->second.profile == A2dpTypes::SINK) {
                UpdateBtTransport<uint16_t>(itr->first.c_str(), "Delay", "q", delay*10);
        }
    }
}

template <typename T>
void BtControl::UpdateBtTransport(const char *obj_path, const char *property, const char *type, const T &value) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    int r = sd_bus_call_method_async(sys_bus_, NULL, BLUEZ_SERVICE, obj_path, "org.freedesktop.DBus.Properties", "Set",
        method_handler_cb, this, "ssv",
        BLUEZ_MEDIATRANSPORT1_INTF, property, type, value);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to issue set property async call");
    }
}

void BtControl::UpdateBtPulseSinkVolume(double bt_pa_snk_volume) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    std::shared_ptr<adk::audiomanager::EventMsg> msg(new adk::audiomanager::EventMsg());
    msg->data.update_bt_sink_info.volume = bt_pa_snk_volume;
    audio_manager_.PostEvent(adk::audiomanager::IAudioManager::Event::UpdateBtSinkVolume, msg);
}

void BtControl::GetSelectedSinks() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    int r = sd_bus_call_method_async(sdbus_, NULL, "com.qualcomm.qti.adk.audiomanager", "/com/qualcomm/qti/adk/audiomanager/device_controller",
        "org.freedesktop.DBus.Properties", "Get", get_selected_sinks_cb, this, "ss", "com.qualcomm.qti.adk.audiomanager.device_controller",
        "CurrentSinks");

    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Error getting selected sinks: %s", strerror(-r));
    }
}

int BtControl::get_selected_sinks_cb(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    BtControl *btctrl = static_cast<BtControl *>(userdata);

    if (btctrl == nullptr)
        return -1;

    const char *contents = NULL;
    char type;

    int r = sd_bus_message_peek_type(m, &type, &contents);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to get the type of container:%s", strerror(-r));
        return r;
    }

    r = sd_bus_message_enter_container(m, type, contents);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "container parsing err:%s", strerror(-r));
        return r;
    }

    r = sd_bus_message_peek_type(m, &type, &contents);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to get the type of container:%s", strerror(-r));
        return r;
    }

    if (SD_BUS_TYPE_ARRAY == type) {
        r = sd_bus_message_enter_container(m, type, contents);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "container parsing err:%s", strerror(-r));
            return r;
        }

        for (;;) {
            r = sd_bus_message_read(m, "s", &contents);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Failed to parse response message:%s",
                    strerror(-r));
                break;
            }

            if (r == 0)
                break;

            ADK_LOG_DEBUG(LOGTAG "Sink is: %s", contents);

            if (strcmp(contents, "speaker") == 0) {
                btctrl->is_speaker_as_sink = true;
                break;
            } else {
                btctrl->is_speaker_as_sink = false;
            }
        }
        ADK_LOG_DEBUG(LOGTAG "Speaker as sink: %d", btctrl->is_speaker_as_sink);
        r = sd_bus_message_exit_container(m);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to exit container message:%s",
                strerror(-r));
        }
    }
    r = sd_bus_message_exit_container(m);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to exit container message:%s",
            strerror(-r));
    }
}

void BtControl::OnSystemMuteStatusUpdated(bool status) {
    ADK_LOG_DEBUG(LOGTAG "%s Mute: %d", __func__, status);

    auto it = transports.begin();
    for (; it != transports.end(); it++) {
        ADK_LOG_DEBUG(LOGTAG "Object path: %s\n", it->first.c_str());
        ADK_LOG_DEBUG(LOGTAG "OldStatus: %d NewStatus: %d Profile: %d",
            it->second.mute, status, static_cast<int>(it->second.profile));

        if (it->second.profile == A2dpTypes::SINK) {
            if (is_speaker_as_sink) {
                if (it->second.mute != status) {
                    it->second.mute = status;

                    UpdateBtTransport<bool>(it->first.c_str(), "Muted", "b", it->second.mute);
                }
            }
        }
    }

    ADK_LOG_DEBUG(LOGTAG "%s EXIT", __func__);
}

void BtControl::OnTransportMuteStatusChange(const char *path, bool status) {
    ADK_LOG_DEBUG(LOGTAG "%s Transport Path %s", __func__, path);

    auto it = transports.find(path);
    if (it == transports.end())
        return;

    ADK_LOG_DEBUG(LOGTAG "OldStatus: %d NewStatus: %d Profile: %d", it->second.mute, status, static_cast<int>(it->second.profile));

    A2dpTypes transport_type = it->second.profile;
    switch (transport_type) {
        case A2dpTypes::SINK:
            break;
        case A2dpTypes::SOURCE: {
            if (it->second.mute != status) {
                it->second.mute = status;

                if (!is_speaker_as_sink) {
                    for (auto itr = transports.begin(); itr != transports.end(); itr++) {
                        if (itr->second.profile == A2dpTypes::SINK) {
                            if (itr->second.mute != status) {
                                itr->second.mute = status;

                                UpdateBtTransport<bool>(itr->first.c_str(), "Muted", "b", itr->second.mute);
                            }
                        }
                    }
                }
                UpdateBtSinkMuteStatus(it->second.mute);
            }
        } break;
    }
}

void BtControl::UpdateBtSinkMuteStatus(bool status) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    std::shared_ptr<adk::audiomanager::EventMsg> msg(new adk::audiomanager::EventMsg());
    msg->data.update_bt_sink_info.mute = status;
    audio_manager_.PostEvent(adk::audiomanager::IAudioManager::Event::UpdateBtSinkMuteStatus, msg);
}
