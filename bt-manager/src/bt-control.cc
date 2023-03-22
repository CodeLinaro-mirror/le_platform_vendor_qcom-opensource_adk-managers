/*
 * Copyright (c) 2019-2021, The Linux Foundation. All rights reserved.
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
#include "a2dp-split.h"

#define LOGTAG "BT_CONTROL "
#define ACCEPTABLE_DIFFERENCE 1

#define A2DP_CODEC_SBC 0x00     // SBC
#define A2DP_CODEC_MP3 0x01     // MP3
#define A2DP_CODEC_AAC 0x02     // AAC
#define A2DP_CODEC_VENDOR 0xFF  // Vendor specific codec

#define QTI_VENDOR_ID 0x000000D7       // Bluetooth SIG VendorID for "Qualcomm Technologies, Inc. Vendor"
#define APTX_CODEC_ID_ADAPTIVE 0x00AD  // Aptx Adaptive Vendor Codec ID
#define APTX_CODEC_ID_HD 0x0024        // Aptx HD Vendor Codec ID

#define APT_VENDOR_ID 0x0000004F       // Bluetooth SIG Vendor ID for "APT Ltd Vendor"
#define APTX_CODEC_ID_CLASSIC 0x0001   // Aptx Classic Vendor Codec ID

#define DEFAULT_TTPOFFSET  (20 * 1000) //20 milli sec in micro.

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

const char *const MPRIS_INTF_PROP_CHANGED_MATCH =
    "type='signal',path='/org/mpris/MediaPlayer2',"
    "interface='org.freedesktop.DBus.Properties',member='PropertiesChanged'";

const char *const AVRCPCT_SERVICE_SUFFIX = "am_a2dp_sink";

const char *const MPRIS_PLAYER_SEEKED_MATCH =
    "type='signal',path='/org/mpris/MediaPlayer2',"
    "interface='org.mpris.MediaPlayer2.Player',member='Seeked'";


const char *const UUID_A2DP[2] = {
    "0000110a-0000-1000-8000-00805f9b34fb",
    "0000110b-0000-1000-8000-00805f9b34fb"};  // SRC,SNK

template <typename T>
static int parse_property_internal(sd_bus_message *m, const char *type, T *value) {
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
static int append_mpris_property(sd_bus_message *msg, const char *name,
    const char *type, T value) {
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

static int append_mpris_array_property(sd_bus_message *msg,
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
static int parse_array_property(sd_bus_message *m, T *value, std::size_t *size,
    const char *arr_type, char ele_type) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    int r = 0;
    do {
        r = sd_bus_message_enter_container(m, SD_BUS_TYPE_VARIANT, arr_type);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to enter variant container %s\n",
                strerror(-r));
            return r;
        }

        r = sd_bus_message_read_array(m, ele_type,
            reinterpret_cast<const void **>(value), size);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to read array %s\n", strerror(-r));
            return r;
        }

        r = sd_bus_message_exit_container(m);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to exit variant container %s\n",
                strerror(-r));
            return r;
        }
    } while (false);

    return r;
}

static int parse_metadata(sd_bus_message *m,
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

static TransportState get_transport_state_from_string(std::string state) {
    if (state.compare("active") == 0)
        return TransportState::ACTIVE;
    else if (state.compare("pending") == 0)
        return TransportState::PENDING;
    else
        return TransportState::IDLE;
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

BtControl::BtControl(adk::btmanager::BluetoothHandler &bt_handler)
    : bt_handler_(bt_handler) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
}

void BtControl::Init(std::pair<sd_bus *, std::mutex *> sys_bus) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    sdbus_ = static_cast<sd_bus *>(bt_handler_.GetDBusConnection(adk::btmanager::DBusConnectionType::SESSION_BUS));
    session_bus_mtx_ = static_cast<std::mutex *>(bt_handler_.GetDBusProcessThreadMutex(adk::btmanager::DBusConnectionType::SESSION_BUS));

    sys_bus_ = sys_bus.first;
    sys_bus_mtx_ = sys_bus.second;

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

        r = sd_bus_add_match(sdbus_, NULL, MPRIS_INTF_PROP_CHANGED_MATCH, mpris_properties_changed_cb, this);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to add match for MPRIS PropertiesChanged\n");
        }
    }

    InitBluezIntfChangeHandlers();
    GetSelectedSinks();
}

bool BtControl::SetSource(setup_info_t dev_info_)
{
    // Disable ttp offset computation in MPL for aptx-ad codec
    if (bt_handler_.getSplitA2dpSinkCodec() == A2dpCodec::APTX_AD) {
        player_->EnableTTPOffsetComputation(false);
    } else {
        player_->EnableTTPOffsetComputation(true);
    }

    return (player_->SetSource(dev_info_));
}

void BtControl::DeviceRemoved()
{
    player_->DeviceRemoved();
    is_unmute_requested_ = false;
}

void BtControl::PlayerReset()
{
    player_.reset();
}

bool BtControl::IsPlayerAvailable()
{
    if(player_ != nullptr)
    {
        return true;
    }
    else
    {
        return false;
    }
}

void BtControl::initializeSourceInfo(adk::MediaPlayer::StreamType PlayerType, adk::btmanager::TrackedSourceType type, std::string name) {
    bool is_player_required = false;
    local_ttpoffset = DEFAULT_TTPOFFSET;

    switch(type) {
        case adk::btmanager::TrackedSourceType::BLUETOOTH:
            is_player_required = true;
            break;
        case adk::btmanager::TrackedSourceType::NONE:
        default:
            ADK_LOG_ERROR("Media player not required for %s\n", name.c_str());
            break;
    }

    if (is_player_required) {
        player_ = nullptr;
        is_player_controlonly_ = false;
        is_unmute_requested_ = false;

        adk::MediaPlayer::Flags PlayerFlag =
            static_cast<adk::MediaPlayer::Flags>(
                adk::MediaPlayer::Flags::EnableLiveSource |
                adk::MediaPlayer::Flags::DisableDecoder);
        if (PlayerType == adk::MediaPlayer::StreamType::ControlOnly)
        {
            is_player_controlonly_ = true;
            PlayerFlag = adk::MediaPlayer::Flags::None;
        }
        //Initialize media player instance
        player_ = adk::MediaPlayer::Create(name,
                           PlayerType,
                           PlayerFlag);
        if (nullptr == player_) {
            ADK_LOG_ERROR("Mediaplayer creation failed for %s\n", name.c_str());
        } else {
            ADK_LOG_DEBUG("Mediaplayer creation success for %s\n", name.c_str());

            adk::MediaPlayer::Result result = player_->Stop();
            if (adk::MediaPlayer::Result::Failure == result) {
                ADK_LOG_ERROR(LOGTAG "Stop status updated failed");
            }

            if (PlayerType == adk::MediaPlayer::StreamType::ControlOnly)
            {
                ADK_LOG_ERROR("This is ControlOnly media player \n");
                player_->SetOnStateChangedCb(
                        std::bind(std::mem_fn(&BtControl::PlaybackRequestHandler), this, std::placeholders::_1));
            }
            else
            {
                ADK_LOG_ERROR("This is Music media player \n");
                player_->SetPlayCb(
                       std::bind(std::mem_fn(&BtControl::onPlay), this));
                player_->SetPauseCb(
                       std::bind(std::mem_fn(&BtControl::onPause), this));
                player_->SetStopCb(
                       std::bind(std::mem_fn(&BtControl::onStop), this));
                player_->SetPlayPauseCb(
                       std::bind(std::mem_fn(&BtControl::onPlayPauseToggle), this));
                player_->SetOnPlaybackLatencyChangeCb(
                       std::bind(std::mem_fn(&BtControl::OnTTPOffsetUpdate), this, std::placeholders::_1));
            }

            player_->SetNextCb(std::bind(std::mem_fn(&BtControl::OnNext), this));
            player_->SetPreviousCb(std::bind(std::mem_fn(&BtControl::OnPrevious), this));
            player_->SetOnVolumeUpdatedCb(std::bind(std::mem_fn(&BtControl::OnSystemVolumeUpdated), this, std::placeholders::_1));
            player_->SetOnMuteUpdatedCb(
                       std::bind(std::mem_fn(&BtControl::OnSystemMuteStatusUpdated), this, std::placeholders::_1));
            player_->SetOnRateChangeRequestCallback(
                       std::bind(std::mem_fn(&BtControl::OnPlaybackRateUpdateRequest), this, std::placeholders::_1));
            player_->SetSupportedRateRange(-5.0, 5.0);
        }
    }

    return;
}

void BtControl::Deinit() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    if (adapter1_state_) {
        UnregisterMPRISObject();
    }

    if (session_bus_mtx_)
        session_bus_mtx_ = NULL;

    if (sys_bus_mtx_)
        sys_bus_mtx_ = NULL;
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

void BtControl::SetAsyncSystemd(bool status) {
    ADK_LOG_DEBUG(LOGTAG "%s %d", __func__, status);
    // Post init all the dbus methods have to be async
    sd_async_ = status;
}

void BtControl::UpdateActivePlayerEvent(std::string unique_name) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    active_mpris_player_ = unique_name;
    ADK_LOG_INFO(LOGTAG "Player changed, uniquename: %s", active_mpris_player_.c_str());

    if (!active_mpris_player_.empty()) {
        int r = sd_bus_call_method_async(sdbus_, NULL, active_mpris_player_.c_str(),
            MPRIS_PLAYER_PATH, "org.freedesktop.DBus.Properties", "GetAll",
            active_player_get_all_cb, this, "s",
            MPRIS_PLAYER_INTF);
    }
    ADK_LOG_DEBUG(LOGTAG "EXIT %s", __func__);
}

void BtControl::HandleBtSourceMuteEvent() {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    if (bluez_player_status_ == "playing") {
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
        || (strcmp(interface, BLUEZ_DEVICE1_INTF) == 0)
        || (strcmp(interface, BLUEZ_MEDIATRANSPORT1_INTF) == 0)
        || (strcmp(interface, OFONO_CALLVOLUME_INTF) == 0)) {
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
                        btctrl->BluezInterfaceUpdated(static_cast<std::string>(path));
                    }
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
                                "New connected device path : %s",path);
                            btctrl->connected_device_paths_.insert(path);
                            btctrl->BluezInterfaceUpdated(static_cast<std::string>(path));
                        } else {
                            if (btctrl->IsDeviceAlreadyConnected(path) == true) {
                                ADK_LOG_INFO(LOGTAG
                                    "Disconnected device "
                                    "path: %s",
                                    path);
                                btctrl->connected_device_paths_.erase(path);
                                btctrl->BluezInterfaceUpdated(static_cast<std::string>(path));
                                btctrl->dev_path_profiles_.erase(path);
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
                                "Volume err: %s",
                                strerror(-r));
                            break;
                        }

                        ADK_LOG_INFO(LOGTAG "org.bluez.MediaTransport1 volume: %" PRIu16,
                            volume);

                        const char *path = sd_bus_message_get_path(m);
                        btctrl->OnTransportVolumeChange(path, volume);
                    } else if (name.compare("State") == 0) {
                        const char *state = NULL;
                        r = parse_property_internal<const char *>(m, "s", &state);
                        if (r < 0) {
                            ADK_LOG_ERROR(LOGTAG
                                "error parsing MediaTransport1 property "
                                "State err: %s",
                                strerror(-r));
                            break;
                        }

                        ADK_LOG_INFO(LOGTAG "org.bluez.MediaTransport1 State: %s",
                            state);

                        const char *path = sd_bus_message_get_path(m);
                        auto it = btctrl->transports.find(path);
                        if (it != btctrl->transports.end()) {
                            it->second.state = get_transport_state_from_string(state);
                            if ((A2dpTypes::SINK == it->second.profile) && (TransportState::ACTIVE == it->second.state) && (it->second.delay)) {
                                btctrl->UpdateBtTransport<uint16_t>(path, "Delay", "q", it->second.delay);
                            }
                        }
                    } else if (name.compare("Delay") == 0) {
                        uint16_t delay = 0;
                        r = parse_property_internal<uint16_t>(m, "q", &delay);
                        if (r < 0) {
                            ADK_LOG_ERROR(LOGTAG
                                "error parsing MediaTransport1 property "
                                "Delay err: %s",
                                strerror(-r));
                            break;
                        }

                        ADK_LOG_INFO(LOGTAG "org.bluez.MediaTransport1 delay: %" PRIu16,
                            delay);

                        // Read delay over the transport for A2dp source and sink connection.
                        // Update the remote bt sink delay to device-controller to compute sink-graph latency
                        const char *path = sd_bus_message_get_path(m);
                        auto it = btctrl->transports.find(path);
                        if (it != btctrl->transports.end()) {
                            it->second.delay = delay;
                            if ((A2dpTypes::SOURCE == it->second.profile) && (btctrl->bt_handler_.getSplitA2dpSourceCodec() != A2dpCodec::APTX_AD)){
                                btctrl->PropagateRemoteBtSinkDelay(it->second.delay);
                            }
                        }
                    }
                } else if (0 == strcmp(interface, OFONO_CALLVOLUME_INTF)) {
                    if (name.compare("Muted") == 0) {
                        int isMuted = 0;
                        r = parse_property_internal<int>(m, "b", &isMuted);
                        if (r < 0) {
                            ADK_LOG_ERROR(LOGTAG
                                "error parsing %s Mute property, err: %s",
                                OFONO_CALLVOLUME_INTF,
                                strerror(-r));
                            break;
                        }

                        ADK_LOG_INFO(LOGTAG "%s Muted: %d", OFONO_CALLVOLUME_INTF, isMuted);
                        const char *path = sd_bus_message_get_path(m);
                        btctrl->OnHfpMicMuteStatusChange(path, (bool)isMuted);

                    } else if (name.compare("SpeakerVolume") == 0) {
                        uint8_t volume = 0;
                        r = parse_property_internal<uint8_t>(m, "y", &volume);
                        if (r < 0) {
                            ADK_LOG_ERROR(LOGTAG
                                "error parsing %s SpeakerVolume property, err: %s",
                                OFONO_CALLVOLUME_INTF,
                                strerror(-r));
                            break;
                        }
                        ADK_LOG_INFO(LOGTAG "org.ofono.CallVolume SpeakerVolume: %" PRIu8, volume);
                        const uint8_t maxOfonoVolume = 100;
                        const uint8_t maxDeviceVolume = 15;
                        uint8_t mappedSpeakerVolume = ((static_cast<double>(volume)/maxOfonoVolume)) * maxDeviceVolume;
                        ADK_LOG_INFO(LOGTAG "org.ofono.CallVolume mappedSpeakerVolume: %" PRIu8, volume);
                        const char *path = sd_bus_message_get_path(m);
                        btctrl->OnHfpSpeakerVolumeChange(path, mappedSpeakerVolume);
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
}

bool BtControl::IsDeviceAlreadyConnected(std::string path) {
    auto it = connected_device_paths_.find(path);
    if (it != connected_device_paths_.end())
    {
        return true;
    }

    return false;
}

A2dpTypes BtControl::GetDeviceProfile(std::string dev_path) {
    A2dpTypes profile = A2dpTypes::INVALID;
    auto it = dev_path_profiles_.find(dev_path);
    if (it != dev_path_profiles_.end()) {
        profile = it->second;
    }

    return profile;
}

void BtControl::BluezInterfaceUpdated(std::string dev_path) {
    ADK_LOG_DEBUG(LOGTAG "%s, %s", __func__, dev_path.c_str());

    if (GetDeviceProfile(dev_path) == A2dpTypes::SINK) {
        if (IsDeviceAlreadyConnected(dev_path) == true) {
            //checking for Mediaplayer1 path for given dev_path.
            std::string path = "";
            auto it = mp1_paths_.find(dev_path);
            if (it != mp1_paths_.end()) {
               path = it->second;
            }

            if (path.compare("") != 0) {
                player_prop_mtx_.lock();
                if (bluez_player_obj_path_.compare(path) == 0) {
                    /* Since we still have MediaPlayer1 interface available with same path,
                     * we don't bother about MediaControl1 interface update */
                    player_prop_mtx_.unlock();
                    return;
                }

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
                auto it = mc1_paths_.find(dev_path);
                if (it != mc1_paths_.end()) {
                    player_prop_mtx_.lock();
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
            //when the connected device removed.
            //For remote sink device, mp1 and mc1 paths not available.
            //these are only for remote source devicce. So bluez_player_obj_path_ and bluez_player_intf_
            //are clearing only when remote source device is disconnected.
            auto itr = mp1_paths_.find(dev_path);
            auto it = mc1_paths_.find(dev_path);
            if ((it != mc1_paths_.end()) || (itr != mp1_paths_.end())) {
                player_prop_mtx_.lock();
                bluez_player_obj_path_ = "";
                bluez_player_intf_ = "";
                player_prop_mtx_.unlock();

                std::map<adk::MediaPlayer::Tag, std::string> metadata;
                player_->SetMetadata(metadata);
            }
        }
    } else {
        ADK_LOG_INFO(LOGTAG
            "Either still transport interface not available or it is A2DPSource device");
    }
    ADK_LOG_DEBUG(LOGTAG "Available path: %s intf: %s",
        bluez_player_obj_path_.c_str(), bluez_player_intf_.c_str());
}

void BtControl::BluezPlayerStatusUpdated(const char *status) {
    ADK_LOG_DEBUG(LOGTAG "%s %s", __func__, status);
    bluez_player_status_ = (std::string)status;

    if (is_player_controlonly_ == true)
    {
        adk::MediaPlayer::Result result = adk::MediaPlayer::Result::Success;
        if (0 == strcmp(status, "playing")) {
            ADK_LOG_DEBUG(LOGTAG "Update playing state");
            result = player_->Play();

            if (adk::MediaPlayer::Result::Failure == result) {
                ADK_LOG_ERROR(LOGTAG "Playing status updated failed");
            }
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

    if ((0 == strcmp(status, "playing")) && (is_unmute_requested_ == false)) {
        is_unmute_requested_ = true;
        //Send BT src sink input unmute request if it is in mute state
        bt_handler_.PlayResumeEvent();
        //set source to BT in case if playback started from mobile within 5sec
        //after src switched from BT to any other source.
        bt_handler_.SetSourceToBTBasedOnPADevStatus();
    } else if (0 == strcmp(status, "paused")) {
        is_unmute_requested_ = false;
    }

}

void BtControl::OnTTPOffsetUpdate(uint64_t ttpoffset)
{
    ADK_LOG_DEBUG(LOGTAG "%s: TTPoffset received: %"PRIu64, __func__, ttpoffset);
    //update local offset value with the latest value.
    local_ttpoffset = ttpoffset;

    //Check PA device status is in running state or not.
    //then update TTPOffset to PA/QAHW.
    bt_handler_.CheckSrcStatusAndUpdateTTP();
}

void BtControl::AudioTrackPlay()
{
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    // in case active_mpris_player exist , onPlay will be called from MPL
    if(active_mpris_player_.empty())
        onPlay();
}

void BtControl::onPlay()
{
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    PlaybackRequestHandler(adk::MediaPlayer::State::Playing);
}

void BtControl::onPause()
{
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    PlaybackRequestHandler(adk::MediaPlayer::State::Paused);
}

void BtControl::onStop()
{
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    PlaybackRequestHandler(adk::MediaPlayer::State::Stopped);
    bt_handler_.RemoveDeviceOnSrcSwitch();
}

void BtControl::onPlayPauseToggle()
{
    if (bluez_player_status_ == "playing") {
        ADK_LOG_DEBUG(LOGTAG "%s device in playing state, sending pause \n", __func__);
        PlaybackRequestHandler(adk::MediaPlayer::State::Paused);
    }
    else {
        ADK_LOG_DEBUG(LOGTAG "%s device in paused/stopped state, sending play \n", __func__);
        PlaybackRequestHandler(adk::MediaPlayer::State::Playing);
    }
}

void BtControl::PlaybackRequestHandler(adk::MediaPlayer::State state) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    player_prop_mtx_.lock();
    if ((bluez_player_obj_path_.compare("") != 0) && (bluez_player_intf_.compare("") != 0)) {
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
    if ((bluez_player_obj_path_.compare("") != 0) && (bluez_player_intf_.compare("") != 0)) {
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
    if ((bluez_player_obj_path_.compare("") != 0) && (bluez_player_intf_.compare("") != 0)) {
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
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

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

                    res = append_mpris_properties_on_registration(msg);
                    if (res < 0) {
                        ADK_LOG_ERROR(LOGTAG
                            "Failed to append mpris properties: "
                            "erro: %s",
                            strerror(-r));
                        break;
                    }

                    if (sd_async_) {
                        res = sd_bus_call_async(sys_bus_, NULL, msg,
                            method_handler_cb, NULL, 0);
                    } else {
                        res = sd_bus_call(sys_bus_, msg, 0, &error, NULL);
                    }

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

void BtControl::PostMPRISPlaybackControlCmd(std::string command) {
    const char *cmd = command.c_str();
    ADK_LOG_DEBUG(LOGTAG "%s cmd:%s", __func__, cmd);
    int r = 0;

    if (sdbus_) {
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

    for (auto it : btProxyPlayerProps.trackMetadata_) {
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

std::string BtControl::GetDevPathFromTransportPath(std::string path)
{
    /* Getting device path from transport path */
    uint8_t pos = path.find("/fd");
    std::string path_tail = path.substr(pos);
    std::string dev_path = path.substr(0, (path.length() - path_tail.length()));
    ADK_LOG_DEBUG(LOGTAG "transport path: %s, dev path: %s", path.c_str(), dev_path.c_str());
    return dev_path;
}

int BtControl::on_bluez_interface_added(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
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
                    btctrl->BluezInterfaceUpdated(static_cast<std::string>(device_path));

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
                        btctrl->BluezInterfaceUpdated(static_cast<std::string>(path));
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
                            "Connected device path : %s", path);
                        btctrl->connected_device_paths_.insert(path);
                        btctrl->BluezInterfaceUpdated(static_cast<std::string>(path));
                    } else {
                        ADK_LOG_INFO(LOGTAG "org.bluez.Device1 not connected");
                        if (btctrl->IsDeviceAlreadyConnected(path) == true) {
                            ADK_LOG_INFO(LOGTAG
                                "org.bluez.Device1 connected device disconnected, %s", path);
                            btctrl->connected_device_paths_.erase(path);
                            btctrl->BluezInterfaceUpdated(static_cast<std::string>(path));
                            btctrl->dev_path_profiles_.erase(path);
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
                    if (r < 0) {
                        ADK_LOG_ERROR(LOGTAG
                                "error parsing MediaTransport1 property "
                                "Codec err: %s",
                                strerror(-r));
                    } else {
                        ADK_LOG_INFO(LOGTAG "org.bluez.MediaTransport1 Codec: %d", codec);
                        transport.codec = codec;
                    }
                } else if (strcmp(prop, "UUID") == 0) {
                    const char *uuid = NULL;
                    r = sd_bus_message_read(m, "v", "s", &uuid);
                    if (r < 0) {
                        ADK_LOG_ERROR(LOGTAG
                            "error parsing MediaTransport1 property "
                            "UUID err: %s",
                            strerror(-r));
                    } else {
                        ADK_LOG_INFO(LOGTAG "Transport UUID : %s", uuid);
                        std::string dev_path = btctrl->GetDevPathFromTransportPath(path);
                        if (strcmp(UUID_A2DP[0], uuid) == 0) {
                            transport.profile = A2dpTypes::SOURCE;
                        } else if (strcmp(UUID_A2DP[1], uuid) == 0) {
                            transport.profile = A2dpTypes::SINK;
                        } else {
                            ADK_LOG_ERROR(LOGTAG "Invalid transport UUID");
                        }
                        btctrl->dev_path_profiles_[dev_path] = transport.profile;
                        btctrl->BluezInterfaceUpdated(dev_path);
                    }
                } else if (strcmp(prop, "AbsVolumeSupport") == 0) {
                    int absSupport = 0;
                    r = sd_bus_message_read(m, "v", "b", &absSupport);
                    if (r < 0) {
                        ADK_LOG_ERROR(LOGTAG
                            "error parsing MediaTransport1 property "
                            "AbsVolumeSupport err: %s",
                            strerror(-r));
                    } else {
                        transport.abs_volume_support = (absSupport) ? true : false;
                        ADK_LOG_INFO(LOGTAG "AbsVolumeSupport: %d", transport.abs_volume_support);
                    }
                } else if (strcmp(prop, "Volume") == 0) {
                    uint16_t volume = 0;
                    r = sd_bus_message_read(m, "v", "q", &volume);
                    if (r < 0) {
                        ADK_LOG_ERROR(LOGTAG
                            "error parsing MediaTransport1 property "
                            "Volume err: %s",
                            strerror(-r));
                    } else {
                        ADK_LOG_INFO(LOGTAG "Initial transport volume : %" PRIu16, volume);
                        transport.transport_volume = volume;
                    }
                } else if (strcmp(prop, "Muted") == 0) {
                    int isMuted = 0;
                    r = sd_bus_message_read(m, "v", "b", &isMuted);
                    if (r < 0) {
                        ADK_LOG_ERROR(LOGTAG
                            "error parsing MediaTransport1 property "
                            "Muted err: %s",
                            strerror(-r));
                    } else {
                        ADK_LOG_INFO(LOGTAG "Initial mute status: %d", isMuted);
                        transport.mute = (isMuted) ? true : false;
                    }
                } else if (strcmp(prop, "State") == 0) {
                    const char *state = NULL;
                    r = sd_bus_message_read(m, "v", "s", &state);
                    if (r < 0) {
                        ADK_LOG_ERROR(LOGTAG
                            "error parsing MediaTransport1 property "
                            "State err: %s",
                            strerror(-r));
                    } else {
                        ADK_LOG_INFO(LOGTAG "Initial transport state: %s", state);
                        transport.state = get_transport_state_from_string(state);
                    }
                } else if (strcmp(prop, "Delay") == 0) {
                    uint16_t delay = 0;
                    r = sd_bus_message_read(m, "v", "q", &delay);
                    if (r < 0) {
                        ADK_LOG_ERROR(LOGTAG
                            "error parsing MediaTransport1 property "
                            "Delay err: %s",
                            strerror(-r));
                    } else {
                        ADK_LOG_INFO(LOGTAG "Initial Delay: %" PRIu16, delay);
                        transport.delay = delay;
                    }
                } else if (strcmp(prop, "Configuration") == 0) {
                    r = parse_array_property<const uint8_t *>(m, &(transport.config), &(transport.config_size), "ay", 'y');
                    if (r < 0) {
                        ADK_LOG_ERROR(LOGTAG
                                "error parsing MediaTransport1 property "
                                "Configuration err: %s",
                                strerror(-r));
                    } else {
                        for (auto i = 0; i < transport.config_size; i++)
                            ADK_LOG_DEBUG(LOGTAG "byte: %" PRIu8 "\n", transport.config[i]);
                    }
                } else {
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

        if (strcmp(iface, BLUEZ_MEDIATRANSPORT1_INTF) == 0) {
            btctrl->transports[path] = transport;
            btctrl->SendCodecInfoOfTransport(path);
        }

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
                    std::string dev_path;
                    //find the device path for the mediaplayer interface.
                    for (auto& it : btctrl->mp1_paths_) {
                      if (it.second == path) {
                        dev_path = it.first;
                        break;
                      }
                    }

                    btctrl->mp1_paths_.erase(path);
                    btctrl->BluezInterfaceUpdated(static_cast<std::string>(dev_path));
                }
            } else if (strcmp(iface, BLUEZ_MEDIACONTROL1_INTF) == 0) {
                ADK_LOG_INFO(LOGTAG "org.bluez.MediaControl1 %s removed", path);
                btctrl->mc1_paths_.erase(path);
                btctrl->BluezInterfaceUpdated(static_cast<std::string>(path));
            } else if (strcmp(iface, BLUEZ_DEVICE1_INTF) == 0) {
                ADK_LOG_INFO(LOGTAG "org.bluez.Device1 %s removed", path);

                if (btctrl->IsDeviceAlreadyConnected(path) == true) {
                    btctrl->connected_device_paths_.erase(path);
                    btctrl->BluezInterfaceUpdated(static_cast<std::string>(path));
                    btctrl->dev_path_profiles_.erase(path);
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

int BtControl::mpris_properties_changed_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *err) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    BtControl *btctrl = static_cast<BtControl *>(userdata);

    if (btctrl == nullptr)
        return 0;

    const char *name = sd_bus_message_get_sender(m);

    std::string unique_name(name);

    ADK_LOG_NOTICE(LOGTAG "!!!Property Changed for dbus_name = %s ActivePlayerUniqueName = %s\n", name, btctrl->active_mpris_player_.c_str());

    const char *contents = NULL;
    const char *interface = NULL;
    char type;

    int r = sd_bus_message_read_basic(m, 's', &interface);

    if (strcmp(interface, "org.mpris.MediaPlayer2.Player") == 0) {
        if (!btctrl->active_mpris_player_.empty()) {
            if (unique_name.compare(btctrl->active_mpris_player_) == 0) {
                r = sd_bus_message_peek_type(m, &type, &contents);

                if (SD_BUS_TYPE_ARRAY == type) {
                    r = sd_bus_message_enter_container(m, type, contents);
                    if (r < 0) {
                        ADK_LOG_ERROR(LOGTAG "array container parsing err: %s", strerror(-r));
                        return 0;
                    }

                    for (;;) {
                        r = sd_bus_message_peek_type(m, &type, &contents);
                        if (r < 0) {
                            ADK_LOG_ERROR(LOGTAG "peek type parsing err: %s", strerror(-r));
                            break;
                        }
                        r = sd_bus_message_enter_container(m, type, contents);
                        if (r < 0) {
                            ADK_LOG_ERROR(LOGTAG "dict container parsing err: %s", strerror(-r));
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

                        r = btctrl->parse_mpris_property(m, contents);
                        if (r < 0) {
                            ADK_LOG_ERROR(LOGTAG "Error parsing property value: %s", strerror(-r));
                            return 0;
                        }

                        if (btctrl->mpris_player_slot_) {
                            std::lock_guard<std::mutex> sys_bus_lock(*(btctrl->sys_bus_mtx_));
                            r = sd_bus_emit_properties_changed(btctrl->sys_bus_, MPRIS_PLAYER_PATH,
                                MPRIS_PLAYER_INTF, contents, NULL);
                            if (r < 0)
                                ADK_LOG_ERROR(LOGTAG "Failed to emit Property %s Changed signal: %s", contents, strerror(-r));
                        }

                        r = sd_bus_message_exit_container(m);
                    }
                    r = sd_bus_message_exit_container(m);
                }
            }
        }
    }
    return 0;
}

int BtControl::property_set_cb(sd_bus_message *msg, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    BtControl *btctrl = static_cast<BtControl *>(userdata);
    const sd_bus_error *e = sd_bus_message_get_error(msg);
    if (e) {
        ADK_LOG_ERROR(LOGTAG "%s error %s:", __func__, e->message);
    }
    return 0;
}

int BtControl::append_mpris_properties_on_registration(sd_bus_message *msg) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    int r = sd_bus_message_open_container(msg, SD_BUS_TYPE_ARRAY, "{sv}");
    if (r < 0)
        return r;

    append_mpris_property<const char *>(msg, "PlaybackStatus", "s", btProxyPlayerProps.playbackStatus_.c_str());
    append_mpris_property<const char *>(msg, "LoopStatus", "s", btProxyPlayerProps.loopStatus_.c_str());
    append_mpris_property<double>(msg, "Rate", "d", btProxyPlayerProps.rate_);
    append_mpris_property<int>(msg, "Shuffle", "b", btProxyPlayerProps.shuffle_);

    append_metadata_on_registration(msg);

    append_mpris_property<double>(msg, "Volume", "d", btProxyPlayerProps.volume_);
    append_mpris_property<int64_t>(msg, "Position", "x", btProxyPlayerProps.position_);
    append_mpris_property<double>(msg, "MinimumRate", "d", btProxyPlayerProps.minRate_);
    append_mpris_property<double>(msg, "MaximumRate", "d", btProxyPlayerProps.maxRate_);
    append_mpris_property<int>(msg, "CanGoNext", "b", btProxyPlayerProps.bCanNext_);
    append_mpris_property<int>(msg, "CanGoPrevious", "b", btProxyPlayerProps.bCanPrev_);
    append_mpris_property<int>(msg, "CanPlay", "b", btProxyPlayerProps.bCanPlay_);
    append_mpris_property<int>(msg, "CanPause", "b", btProxyPlayerProps.bCanPause_);
    append_mpris_property<int>(msg, "CanSeek", "b", btProxyPlayerProps.bCanSeek_);
    append_mpris_property<int>(msg, "CanControl", "b", btProxyPlayerProps.bCanControl_);

    r = sd_bus_message_close_container(msg);
    ADK_LOG_DEBUG(LOGTAG "%s exit", __func__);
    return r;
}

int BtControl::append_metadata_on_registration(sd_bus_message *msg) {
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

    if (active_mpris_player_.empty()) {
        r = sd_bus_message_open_container(msg, SD_BUS_TYPE_ARRAY, "{sv}");
        if (r < 0)
            return r;

        append_mpris_property<const char *>(msg, "mpris:trackid", "o", "/TrackId/0");
        track_id_ = "/TrackId/0";

        r = sd_bus_message_close_container(msg);
        if (r < 0)
            return r;
    } else {
        r = AppendCurrentMetadata(msg);
        if (r < 0)
            return r;
    }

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
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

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

        r = sd_bus_call_async(btctrl->sdbus_, NULL, msg, method_handler_cb, NULL, 0);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to issue Seek method call");
            break;
        }

    } while (0);

    if (NULL != msg)
        sd_bus_message_unref(msg);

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

    do {
        r = sd_bus_message_new_method_call(btctrl->sdbus_, &msg,
            btctrl->active_mpris_player_.c_str(), MPRIS_PLAYER_PATH,
            MPRIS_PLAYER_INTF, "SetPosition");

        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG
                "Failed to create method call message object for SetPosition");
            break;
        }

        r = sd_bus_message_append(msg, "ox", track_id, t);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Append SetPosition failed");
            break;
        }

        r = sd_bus_call_async(btctrl->sdbus_, NULL, msg, method_handler_cb, NULL, 0);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to issue SetPosition method call");
            break;
        }

    } while (0);

    if (NULL != msg)
        sd_bus_message_unref(msg);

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

        r = sd_bus_call(btctrl->sdbus_, msg, 0, &error, NULL);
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

    if (btctrl == nullptr)
        return 0;

    const char *name = sd_bus_message_get_sender(m);

    std::string unique_name(name);
    int64_t position;

    int r = sd_bus_message_read_basic(m, 'x', &position);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to parse Seeked position %s", strerror(-r));
    } else {
        ADK_LOG_INFO(LOGTAG "position: %ld", position);

        btctrl->btProxyPlayerProps.position_ = position;
        if ((!btctrl->active_mpris_player_.empty()) && (btctrl->mpris_player_slot_)) {
            if (unique_name.compare(btctrl->active_mpris_player_) == 0) {
                std::lock_guard<std::mutex> sys_bus_lock(*(btctrl->sys_bus_mtx_));
                r = sd_bus_emit_signal(btctrl->sys_bus_, MPRIS_PLAYER_PATH,
                    MPRIS_PLAYER_INTF, "Seeked", "x", btctrl->btProxyPlayerProps.position_);
                if (r < 0)
                    ADK_LOG_ERROR(LOGTAG "Failed to emit signal: %s", strerror(-r));
            }
        }
    }
    return 0;
}

int BtControl::property_get_playback_status(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    std::string playbackStatus = btctrl->btProxyPlayerProps.playbackStatus_;
    return sd_bus_message_append(reply, "s", playbackStatus.c_str());
}

int BtControl::property_get_loop_status(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    std::string loopStatus = btctrl->btProxyPlayerProps.loopStatus_;
    return sd_bus_message_append(reply, "s", loopStatus.c_str());
}

int BtControl::property_set_loop_status(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    const char *loop_status;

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
        ADK_LOG_ERROR(LOGTAG "Failed to issue LoopStatus set method call %s", error->message);
    }
    return r;
}

int BtControl::property_get_rate(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    double rate = btctrl->btProxyPlayerProps.rate_;
    return sd_bus_message_append(reply, "d", rate);
}

int BtControl::property_set_rate(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    double rate;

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
        ADK_LOG_ERROR(LOGTAG "Failed to issue Rate set method call %s", error->message);
    }
    return r;
}

int BtControl::property_get_shuffle(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    bool shuffle = static_cast<bool>(btctrl->btProxyPlayerProps.shuffle_);
    return sd_bus_message_append(reply, "b", shuffle);
}

int BtControl::property_set_shuffle(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    int shuffle;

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
        ADK_LOG_ERROR(LOGTAG "Failed to issue Shuffle set method call %s", error->message);
    }
    return r;
}

int BtControl::property_get_metadata(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    int r = btctrl->AppendCurrentMetadata(reply);
    ADK_LOG_DEBUG(LOGTAG "%s exit", __func__);
    return r;
}

int BtControl::property_get_volume(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    double volume = btctrl->btProxyPlayerProps.volume_;
    return sd_bus_message_append(reply, "d", volume);
}

int BtControl::property_set_volume(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    double volume;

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
    return r;
}

int BtControl::property_get_position(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    int64_t position = btctrl->btProxyPlayerProps.position_;
    return sd_bus_message_append(reply, "x", position);
}

int BtControl::property_get_min_rate(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    double minRate = btctrl->btProxyPlayerProps.minRate_;
    return sd_bus_message_append(reply, "d", minRate);
}

int BtControl::property_get_max_rate(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    double maxRate = btctrl->btProxyPlayerProps.maxRate_;
    return sd_bus_message_append(reply, "d", maxRate);
}

int BtControl::property_get_can_go_next(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    bool bCanNext = static_cast<bool>(btctrl->btProxyPlayerProps.bCanNext_);
    return sd_bus_message_append(reply, "b", bCanNext);
}

int BtControl::property_get_can_go_previous(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    bool bCanPrev = static_cast<bool>(btctrl->btProxyPlayerProps.bCanPrev_);
    return sd_bus_message_append(reply, "b", bCanPrev);
}

int BtControl::property_get_can_play(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    bool bCanPlay = static_cast<bool>(btctrl->btProxyPlayerProps.bCanPlay_);
    return sd_bus_message_append(reply, "b", bCanPlay);
}

int BtControl::property_get_can_pause(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    bool bCanPause = static_cast<bool>(btctrl->btProxyPlayerProps.bCanPause_);
    return sd_bus_message_append(reply, "b", bCanPause);
}

int BtControl::property_get_can_seek(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    bool bCanSeek = static_cast<bool>(btctrl->btProxyPlayerProps.bCanSeek_);
    return sd_bus_message_append(reply, "b", bCanSeek);
}

int BtControl::property_get_can_control(sd_bus *bus, const char *path,
    const char *interface, const char *property, sd_bus_message *reply,
    void *userdata, sd_bus_error *error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);
    bool bCanControl = static_cast<bool>(btctrl->btProxyPlayerProps.bCanControl_);
    return sd_bus_message_append(reply, "b", bCanControl);
}

int BtControl::parse_mpris_metadata(sd_bus_message *m) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    const char *contents = NULL;
    char type;

    int r = sd_bus_message_peek_type(m, &type, &contents);

    r = sd_bus_message_enter_container(m, type, contents);

    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to enter variant %s", strerror(-r));
        return r;
    }

    r = sd_bus_message_peek_type(m, &type, &contents);

    if (SD_BUS_TYPE_ARRAY == type) {
        r = sd_bus_message_enter_container(m, type, contents);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to parse response message %s\n", strerror(-r));
            return 0;
        }
        for (;;) {
            r = sd_bus_message_peek_type(m, &type, &contents);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "error peek: %s",
                    strerror(-r));
                break;
            }

            r = sd_bus_message_enter_container(m, type, contents);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "error enter container: %s",
                    strerror(-r));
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
                track_id_ = contents;
            } else if (name.compare("mpris:artUrl") == 0) {
                r = parse_property_internal<const char *>(m, "s", &contents);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing mpris:artUrl msg: %s",
                        strerror(-r));
                    break;
                }
                btProxyPlayerProps.trackMetadata_[adk::MediaPlayer::Tag::CoverArt] = contents;
            } else if (name.compare("mpris:length") == 0) {
                int64_t track_len;
                r = parse_property_internal<int64_t>(m, "x", &track_len);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing mpris:length msg: %s",
                        strerror(-r));
                    break;
                }
                btProxyPlayerProps.trackMetadata_[adk::MediaPlayer::Tag::Duration] = std::to_string(track_len);

            } else if (name.compare("xesam:title") == 0) {
                r = parse_property_internal<const char *>(m, "s", &contents);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing xesam:title msg: %s",
                        strerror(-r));
                    break;
                }
                btProxyPlayerProps.trackMetadata_[adk::MediaPlayer::Tag::Title] = contents;
            } else if (name.compare("xesam:album") == 0) {
                r = parse_property_internal<const char *>(m, "s", &contents);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing xesam:album msg: %s",
                        strerror(-r));
                    break;
                }
                btProxyPlayerProps.trackMetadata_[adk::MediaPlayer::Tag::Album] = contents;
            } else if ((name.compare("xesam:artist") == 0) || (name.compare("xesam:genre") == 0)) {
                std::string str = "";
                r = sd_bus_message_enter_container(m, 'v', "as");
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error entering variant container: %s",
                        strerror(-r));
                    break;
                }

                r = sd_bus_message_enter_container(m, 'a', "s");
                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error entering array container: %s",
                        strerror(-r));
                    break;
                }
                for (;;) {
                    r = sd_bus_message_read_basic(m, 's', &contents);
                    if (r < 0) {
                        ADK_LOG_ERROR(LOGTAG "error parsing artist name: %s",
                            strerror(-r));
                        break;
                    }

                    if (r == 0)
                        break;
                    if (str.length())
                        str.append(",");
                    str.append(contents);
                }
                r = sd_bus_message_exit_container(m);
                r = sd_bus_message_exit_container(m);

                if (name.compare("xesam:artist") == 0) {
                    btProxyPlayerProps.trackMetadata_[adk::MediaPlayer::Tag::Artist] = str;
                    ADK_LOG_INFO(LOGTAG "xesam:artist : %s",
                        btProxyPlayerProps.trackMetadata_[adk::MediaPlayer::Tag::Artist].c_str());
                } else {
                    btProxyPlayerProps.trackMetadata_[adk::MediaPlayer::Tag::Genre] = str;
                    ADK_LOG_INFO(LOGTAG "xesam:genre : %s",
                        btProxyPlayerProps.trackMetadata_[adk::MediaPlayer::Tag::Genre].c_str());
                }
            } else if (name.compare("xesam:audioBitrate") == 0) {
                int32_t tmp;
                r = parse_property_internal<int32_t>(m, "i", &tmp);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing xesam:audioBitrate msg: %s",
                        strerror(-r));
                    break;
                }
                btProxyPlayerProps.trackMetadata_[adk::MediaPlayer::Tag::AudioBitrate] = std::to_string(tmp);
            } else if (name.compare("xesam:audioChannels") == 0) {
                r = parse_property_internal<const char *>(m, "s", &contents);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing xesam:audioChannels msg: %s",
                        strerror(-r));
                    break;
                }
                btProxyPlayerProps.trackMetadata_[adk::MediaPlayer::Tag::Channels] = contents;
            } else if (name.compare("xesam:url") == 0) {
                r = parse_property_internal<const char *>(m, "s", &contents);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing xesam:url msg: %s",
                        strerror(-r));
                    break;
                }
                btProxyPlayerProps.trackMetadata_[adk::MediaPlayer::Tag::Url] = contents;
            } else if (name.compare("xesam:audioSampleRate") == 0) {
                double tmp;
                r = parse_property_internal<double>(m, "d", &tmp);

                if (r < 0) {
                    ADK_LOG_ERROR(LOGTAG "error parsing xesam:audioSampleRate msg: %s",
                        strerror(-r));
                    break;
                }
                btProxyPlayerProps.trackMetadata_[adk::MediaPlayer::Tag::SampleRate] = std::to_string(tmp);
            } else {
                /// Skip Processing of the rest of the properties
                r = sd_bus_message_skip(m, "v");
            }
            r = sd_bus_message_exit_container(m);
        }
        r = sd_bus_message_exit_container(m);
    } else {
        ADK_LOG_ERROR(LOGTAG "Not an array container");
    }

    r = sd_bus_message_exit_container(m);

    return r;
}

template <typename T, typename U>
int BtControl::parse_property(sd_bus_message *m, const char *type, U &value) {
    const sd_bus_error *e = sd_bus_message_get_error(m);
    if (e) {
        ADK_LOG_ERROR(LOGTAG "%s errno:%d error:%s", __func__,
            sd_bus_error_get_errno(e), e->message);
        return -1;
    }

    T tmp_value;
    int r = parse_property_internal<T>(m, type, &tmp_value);
    value = tmp_value;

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
                    if ((it->second.abs_volume_support)) {
                        if(abs(it->second.transport_volume - tvolume) > ACCEPTABLE_DIFFERENCE) {
                            if((!it->second.volume_update_in_progress)
                                || (!it->second.volume_update_in_que)) {
                                ADK_LOG_DEBUG(LOGTAG "%s volume update in progress : %d,"
                                    "volume update in que : %d", __func__,
                                    it->second.volume_update_in_progress,
                                    it->second.volume_update_in_que);
                                it->second.transport_volume = tvolume;
                                UpdateBtTransport<uint16_t>(it->first.c_str(), "Volume", "q", it->second.transport_volume);
                            }
                        } else {
                            ADK_LOG_DEBUG(LOGTAG "%s transport volume update in progress completed", __func__);
                            it->second.volume_update_in_progress = false;
                        }
                    }
                }
            } break;
            case A2dpTypes::SOURCE: {
                double volume_modified = volume;
                uint16_t tvolume_modified = tvolume;
                if(volume > 0.01 && volume < .5 && it->second.abs_volume_support) {
                    // In case of bluetooth absolute volume supported, we are keeping System Volume and Sink volume
                    // in sync. In this case when decreasing volume it is inaudible after certain threshold because
                    // both bluez_sink/offload-bta2dp volume and remote speaker/headset volume is very low.
                    // Following logic maps (.01-.50) range to (.30-.50) which make sure volume doesn't go down 30 and
                    // volume increment and decrement are always propotional.
                    volume_modified = (.3 + volume*(.4));
                    tvolume_modified = (uint16_t)round((round(volume_modified * 100) * 1.27));
                    ADK_LOG_DEBUG(LOGTAG "Modified SysVolume for bt: %lf TVolume: %" PRIu16, volume_modified, tvolume_modified);
                }

                UpdateBtPulseSinkVolume(volume_modified);
                if(it->second.abs_volume_support && abs(it->second.transport_volume - tvolume_modified) > ACCEPTABLE_DIFFERENCE) {
                   it->second.transport_volume = tvolume_modified;
                   UpdateBtTransport<uint16_t>(it->first.c_str(), "Volume", "q", it->second.transport_volume);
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

                if (!is_speaker_as_sink) {
                    it->second.transport_volume = volume;
                }

                if (is_speaker_as_sink) {

                    if(it->second.volume_update_in_progress) {
                        it->second.volume_update_in_que = true;
                        ADK_LOG_DEBUG(LOGTAG "%s previous transport volume update is still in progress", __func__);
                        for(int i=0; i<30; i++) {
                            if(!it->second.volume_update_in_progress) {
                                ADK_LOG_DEBUG(LOGTAG "%s looks like transport volume update in "
                                    "progress was completed", __func__);
                                break;
                            }
                            std::this_thread::sleep_for(std::chrono::milliseconds(10));
                        }
                    }
                    ADK_LOG_DEBUG(LOGTAG "%s proceeding further with new transport volume update", __func__);
                    it->second.volume_update_in_progress = true;
                    it->second.transport_volume = volume;

                    double svolume = round((double)it->second.transport_volume / 1.27) / 100;
                    player_->SetVolume(svolume);
                    for (auto itr = transports.begin(); itr != transports.end(); itr++) {
                        if (itr->second.profile == A2dpTypes::SOURCE) {

                            if (itr->second.abs_volume_support && itr->second.transport_volume != volume) {
                                double volume_modified = svolume;
                                uint16_t tvolume_modified = volume;
                                if(svolume > 0.01 && svolume < .5 ) {
                                    // In this case when decreasing volume it is inaudible after certain threshold because
                                    // both bluez_sink/offload-bta2dp volume and remote speaker/headset volume is very low.
                                    // Following logic maps (.01-.50) range to (.30-.50) which make sure volume doesn't go down .30 and
                                    // volume increment and decrement are always propotional.
                                    volume_modified = (.3 + svolume*(.4));
                                    tvolume_modified = (uint16_t)round((round(volume_modified * 100) * 1.27));
                                    ADK_LOG_DEBUG(LOGTAG "Modified SysVolume for bt: %lf TVolume: %" PRIu16, volume_modified, tvolume_modified);
                                }
                                itr->second.transport_volume = tvolume_modified;

                                //Update the BT Volume for the sink device
                                UpdateBtPulseSinkVolume(volume_modified);
                                UpdateBtTransport<uint16_t>(itr->first.c_str(), "Volume", "q", itr->second.transport_volume);

                            } else {
                                double btvolume = round((double)volume / 1.27) / 100;
                                UpdateBtPulseSinkVolume(btvolume);
                            }
                        }
                    }
                    it->second.volume_update_in_que = false;
                }
            }
        } break;
        case A2dpTypes::SOURCE: {
            if ((it->second.abs_volume_support) && (it->second.transport_volume != volume)) {
                it->second.transport_volume = volume;
                //Update the BT Volume for the sink device
                remote_bt_snk_volume = round((double)(it->second.transport_volume) / 1.27) / 100;
                UpdateBtPulseSinkVolume(remote_bt_snk_volume);

                if (!is_speaker_as_sink) {
                    for (auto itr = transports.begin(); itr != transports.end(); itr++) {
                        if (itr->second.profile == A2dpTypes::SINK) {
                            if (itr->second.abs_volume_support && itr->second.transport_volume != volume) {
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

void BtControl::OnDelayUpdate(uint16_t delay) {
    ADK_LOG_DEBUG(LOGTAG "%s, delay is : %d", __func__, delay);
    // Get the Transports info from Transport list and update the delay for the transport associated to A2dpSink
    for (auto itr = transports.begin(); itr != transports.end(); itr++) {
        if (itr->second.profile == A2dpTypes::SINK) {
            itr->second.delay = delay * 10;
            // codec != 3, is codec != APTX_AD
            // for APTX_AD, LatencyRange will be used instead of Delay
            if ((itr->second.state == TransportState::ACTIVE) && (bt_handler_.getSplitA2dpSinkCodec() != A2dpCodec::APTX_AD)) {
              UpdateBtTransport<uint16_t>(itr->first.c_str(), "Delay", "q",
                                          itr->second.delay);
            }
        }
    }
}

void BtControl::UpdateBtSinkInputMuteStatus(bool status) {
    ADK_LOG_DEBUG(LOGTAG "%s, mute value : %d", __func__, status);
    int r = 0;

    if (sdbus_) {
        r = sd_bus_call_method_async(sdbus_,
            NULL,
            AUDIOMANAGER_SERVICE_NAME,
            AUDIOMANAGER_DEVICE_CONTROLLER_OBJECT_PATH,
            AUDIOMANAGER_DEVICE_CONTROLLER_INTERFACE,
            "SetSinkInputMute",
            method_handler_cb,
            NULL,
            "a{sb}", 1, "bluetooth", status);
        if (r < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to issue SetSinkInputMute method call : %s ",
                strerror(-r));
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

void BtControl::UpdatePASinkVolume()
{
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);
  for (auto itr = transports.begin(); itr != transports.end(); itr++) {
    if (itr->second.profile == A2dpTypes::SOURCE) {
        ADK_LOG_DEBUG(LOGTAG "volume is : %d", itr->second.transport_volume);
        double volume = round((double)(itr->second.transport_volume) / 1.27) / 100;
        UpdateBtPulseSinkVolume(volume);
        break;
    }
  }
}

void BtControl::UpdateBtPulseSinkVolume(double bt_pa_snk_volume) {
    ADK_LOG_DEBUG(LOGTAG "%s, volume is : %lf", __func__, bt_pa_snk_volume);
    int r = 0;

    if (sdbus_) {
        r = sd_bus_call_method_async(sdbus_,
            NULL,
            AUDIOMANAGER_SERVICE_NAME,
            AUDIOMANAGER_DEVICE_CONTROLLER_OBJECT_PATH,
            AUDIOMANAGER_DEVICE_CONTROLLER_INTERFACE,
            "SetSinkVolume",
            method_handler_cb,
            NULL,
            "a{sd}", 1, "bluetooth", bt_pa_snk_volume);
        if (r < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to issue SetSinkVolume method call : %s ", strerror(-r));
    }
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

void BtControl::SendCodecInfoOfTransport(std::string path) {
    ADK_LOG_DEBUG(LOGTAG " %s", __func__);
    if(path.empty())
        return;

    auto it = transports.find(path);
    if(it == transports.end())
        return;

    AdkMessage send_message;
    auto bt_connected_codec_info = send_message.mutable_audio_bt_connected_codec_info();

    std::string profile = (it->second.profile == A2dpTypes::SINK) ? "A2DPSink" : "A2DPSource";
    bt_connected_codec_info->set_profile(profile.c_str());

    switch (it->second.codec) {
    case A2DP_CODEC_SBC:
        bt_connected_codec_info->set_codec("SBC");
        break;
    case A2DP_CODEC_MP3:
        bt_connected_codec_info->set_codec("MP3");
        break;
    case A2DP_CODEC_AAC:
        bt_connected_codec_info->set_codec("AAC");
        break;
    case A2DP_CODEC_VENDOR: {
        if(it->second.config && it->second.config_size) {
            uint32_t *vendor_id = (uint32_t *)(it->second.config);
            if (QTI_VENDOR_ID == *vendor_id) {
                uint16_t *codec_id = (uint16_t *)&(it->second.config[4]);
                if (APTX_CODEC_ID_ADAPTIVE == *codec_id) {
                    bt_connected_codec_info->set_codec("aptX Adaptive");
                } else if (APTX_CODEC_ID_HD == *codec_id) {
                    bt_connected_codec_info->set_codec("aptX HD");
                } else {
                    ADK_LOG_ERROR(LOGTAG " Unknown Codec Type of aptX");
                }
            } else if (APT_VENDOR_ID == *vendor_id) {
                uint16_t *codec_id = (uint16_t *)&(it->second.config[4]);
                if (APTX_CODEC_ID_CLASSIC == *codec_id) {
                    bt_connected_codec_info->set_codec("aptX Classic");
                } else {
                    ADK_LOG_ERROR(LOGTAG " Unknown Codec Type of aptX");
                }
            } else {
                ADK_LOG_ERROR(LOGTAG " Unknown Vendor ID");
            }
        } else {
            ADK_LOG_ERROR(LOGTAG " A2dp vender codec configuration unavailable");
        }
    } break;
    default:
        ADK_LOG_DEBUG(LOGTAG "%s Unknown A2dp codec", __func__);
        break;
    }

    bt_handler_.SendMessageSignal(send_message);
}

int BtControl::get_selected_sinks(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
  return get_selected_sinks_cb(m, userdata, ret_error);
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

        bool speaker_is_present = false;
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
                speaker_is_present = true;
            }
        }
        if (r < 0) {
            return r;
        }
        btctrl->is_speaker_as_sink = speaker_is_present;
        ADK_LOG_DEBUG(LOGTAG "Speaker as sink: %s", btctrl->is_speaker_as_sink ? "true" : "false");
        r = sd_bus_message_exit_container(m);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to exit container message:%s",
                strerror(-r));
            return r;
        }
    }
    r = sd_bus_message_exit_container(m);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to exit container message:%s",
            strerror(-r));
        return r;
    }
    return r;
}

void BtControl::OnSystemMuteStatusUpdated(bool status) {
    ADK_LOG_DEBUG(LOGTAG "%s Mute: %d", __func__, status);

    auto it = transports.begin();
    for (; it != transports.end(); it++) {
        ADK_LOG_DEBUG(LOGTAG "Object path: %s\n", it->first.c_str());
        ADK_LOG_DEBUG(LOGTAG "OldStatus: %d NewStatus: %d Profile: %d",
            it->second.mute, status, static_cast<int>(it->second.profile));

        A2dpTypes transport_type = it->second.profile;
        switch (transport_type) {
            case A2dpTypes::SINK: {
                if (is_speaker_as_sink) {
                    if (it->second.mute != status) {
                        it->second.mute = status;

                        UpdateBtTransport<bool>(it->first.c_str(), "Muted", "b", it->second.mute);
                    }
                }

            } break;
            case A2dpTypes::SOURCE: {
                if (it->second.mute != status) {
                    it->second.mute = status;
                    UpdateBtSinkMuteStatus(it->second.mute);
                }
            } break;
        }
    }

    ADK_LOG_DEBUG(LOGTAG "%s EXIT", __func__);
}

void BtControl::OnPlaybackRateUpdateRequest(double rate) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);
    if (rate > 1.0) {
        // Call BlueZ's MediaPlayer Interface FastForward Method as a passthrough and dont update the rate.
        int r = sd_bus_call_method_async(sys_bus_, NULL, BLUEZ_SERVICE,
            bluez_player_obj_path_.c_str(), bluez_player_intf_.c_str(),
            "FastForward", method_handler_cb, NULL, NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to post FastForward call on intf: %s, path: %s",
                bluez_player_intf_.c_str(), bluez_player_obj_path_.c_str());
        }
    } else if (rate <= -1.0) {
        // Call BlueZ's MediaPLayer Interface Rewind method as a Passthrough and dont update the rate.
        int r = sd_bus_call_method_async(sys_bus_, NULL, BLUEZ_SERVICE,
            bluez_player_obj_path_.c_str(), bluez_player_intf_.c_str(),
            "Rewind", method_handler_cb, NULL, NULL);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Failed to post Rewind call on intf: %s, path: %s",
                bluez_player_intf_.c_str(), bluez_player_obj_path_.c_str());
        }
    }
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

void BtControl::OnHfpMicMuteStatusChange(const char *path, bool muted) {
    std::shared_ptr<adk::btmanager::EventMsg> msg(new adk::btmanager::EventMsg());
    // Consider posting the path also
    msg->data.update_bt_hfp_mic_muted_status.muted = muted;
    bt_handler_.PostEvent(adk::btmanager::BluetoothHandler::Event::UpdateHfpMicMutedStatus, msg);
}

void BtControl::OnHfpSpeakerVolumeChange(const char *path, uint8_t vol) {
    std::shared_ptr<adk::btmanager::EventMsg> msg(new adk::btmanager::EventMsg());
    // Consider posting the path also
    msg->data.update_bt_hfp_speaker_volume.volume = vol;
    bt_handler_.PostEvent(adk::btmanager::BluetoothHandler::Event::UpdateHfpSpeakerVolume, msg);
}

void BtControl::UpdateBtSinkMuteStatus(bool status) {
    ADK_LOG_DEBUG(LOGTAG "%s, mute : %d", __func__, status);
    int r = 0;

    if (sdbus_) {
        r = sd_bus_call_method_async(sdbus_,
            NULL,
            AUDIOMANAGER_SERVICE_NAME,
            AUDIOMANAGER_DEVICE_CONTROLLER_OBJECT_PATH,
            AUDIOMANAGER_DEVICE_CONTROLLER_INTERFACE,
            "SetSinkMute",
            method_handler_cb,
            NULL,
            "a{sb}", 1, "bluetooth", status);
        if (r < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to issue SetSinkMute method call : %s ", strerror(-r));
    }
}

void BtControl::PropagateRemoteBtSinkDelay(uint16_t delay) {
    ADK_LOG_DEBUG(LOGTAG "%s, delay : %d", __func__, delay);
    int r = 0;
    uint64_t delay_ms = (delay * 100); // To convert delay from 1/10 millisecond to microsecond scale.

    std::string sink_name;
    if(bt_handler_.GetSplitMode() == adk::btmanager::BtMode::SPLIT)
        sink_name = "offload-bta2dp";
    else
        sink_name = "bluez_sink";

    if (sdbus_) {
        r = sd_bus_call_method_async(sdbus_,
            NULL,
            AUDIOMANAGER_SERVICE_NAME,
            AUDIOMANAGER_DEVICE_CONTROLLER_OBJECT_PATH,
            AUDIOMANAGER_DEVICE_CONTROLLER_INTERFACE,
            "SetSinkDelay",
            method_handler_cb,
            NULL,
            "sut", sink_name.c_str(), 0, delay_ms);
            //Note : as sink id of bluetooth is not known here and,
            //also currently in audio-manager handling of SetSinkDelay method,
            //sink id is not being used during handling, hence sending sink id as '0' in above call
        if (r < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to issue SetSinkMute method call : %s ", strerror(-r));
    }
}

int BtControl::active_player_get_all_cb(sd_bus_message *m, void *userdata,
    sd_bus_error *ret_error) {
    ADK_LOG_DEBUG(LOGTAG "%s", __func__);

    BtControl *btctrl = static_cast<BtControl *>(userdata);

    if (btctrl == nullptr)
        return -1;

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
            ADK_LOG_ERROR(LOGTAG "array container parsing err: %s", strerror(-r));
            return r;
        }

        for (;;) {
            r = sd_bus_message_peek_type(m, &type, &contents);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "peek type parsing err: %s", strerror(-r));
                break;
            }
            r = sd_bus_message_enter_container(m, type, contents);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "dict container parsing err: %s", strerror(-r));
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

            r = btctrl->parse_mpris_property(m, contents);
            if (r < 0) {
                ADK_LOG_ERROR(LOGTAG "Error parsing property value: %s", strerror(-r));
                break;
            }

            r = sd_bus_message_exit_container(m);
        }
        r = sd_bus_message_exit_container(m);
    }

    if (btctrl->mpris_player_slot_) {
        std::lock_guard<std::mutex> sys_bus_lock(*(btctrl->sys_bus_mtx_));
        r = sd_bus_emit_properties_changed_strv(btctrl->sys_bus_, MPRIS_PLAYER_PATH,
            MPRIS_PLAYER_INTF, NULL);
        if (r < 0)
            ADK_LOG_ERROR(LOGTAG "Failed to emit Property Changed signal: %s", strerror(-r));
    }
    return r;
}

int BtControl::parse_mpris_property(sd_bus_message *m, const char *property) {
    ADK_LOG_DEBUG(LOGTAG "%s Property: %s", __func__, property);

    std::lock_guard<std::mutex> mpris_prop_lock(mpris_prop_mtx);

    std::string name(property);
    int r = 0;

    if (name.compare("PlaybackStatus") == 0) {
        const char *status = NULL;
        r = parse_property_internal<const char *>(m, "s", &status);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Error parsing property %s err: %s", name.c_str(), strerror(-r));
        }
        btProxyPlayerProps.playbackStatus_ = status;
        ADK_LOG_DEBUG(LOGTAG "PlaybackStatus: %s", btProxyPlayerProps.playbackStatus_.c_str());

    } else if (name.compare("LoopStatus") == 0) {
        const char *status = NULL;
        r = parse_property_internal<const char *>(m, "s", &status);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Error parsing property %s err: %s", name.c_str(), strerror(-r));
        }
        btProxyPlayerProps.loopStatus_ = status;
        ADK_LOG_DEBUG(LOGTAG "LoopStatus: %s", btProxyPlayerProps.loopStatus_.c_str());

    } else if (name.compare("Rate") == 0) {
        r = parse_property_internal<double>(m, "d", &btProxyPlayerProps.rate_);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Error parsing property %s err: %s", name.c_str(), strerror(-r));
        }
        ADK_LOG_DEBUG(LOGTAG "Rate: %lf", btProxyPlayerProps.rate_);

    } else if (name.compare("Shuffle") == 0) {
        r = parse_property_internal<int>(m, "b", &btProxyPlayerProps.shuffle_);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Error parsing property %s err: %s", name.c_str(), strerror(-r));
        }
        ADK_LOG_DEBUG(LOGTAG "Shuffle: %d", btProxyPlayerProps.shuffle_);

    } else if (name.compare("Volume") == 0) {
        r = parse_property_internal<double>(m, "d", &btProxyPlayerProps.volume_);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Error parsing property %s err: %s", name.c_str(), strerror(-r));
        }
        ADK_LOG_DEBUG(LOGTAG "Volume: %lf", btProxyPlayerProps.volume_);

    } else if (name.compare("Position") == 0) {
        r = parse_property_internal<int64_t>(m, "x", &btProxyPlayerProps.position_);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Error parsing property %s err: %s", name.c_str(), strerror(-r));
        }
        ADK_LOG_DEBUG(LOGTAG "Position: %" PRId64, btProxyPlayerProps.position_);

    } else if (name.compare("MinimumRate") == 0) {
        r = parse_property_internal<double>(m, "d", &btProxyPlayerProps.minRate_);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Error parsing property %s err: %s", name.c_str(), strerror(-r));
        }
        ADK_LOG_DEBUG(LOGTAG "MinimumRate: %lf", btProxyPlayerProps.minRate_);

    } else if (name.compare("MaximumRate") == 0) {
        r = parse_property_internal<double>(m, "d", &btProxyPlayerProps.maxRate_);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Error parsing property %s err: %s", name.c_str(), strerror(-r));
        }
        ADK_LOG_DEBUG(LOGTAG "MaximumRate: %lf", btProxyPlayerProps.maxRate_);

    } else if (name.compare("CanGoNext") == 0) {
        r = parse_property_internal<int>(m, "b", &btProxyPlayerProps.bCanNext_);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Error parsing property %s err: %s", name.c_str(), strerror(-r));
        }
        ADK_LOG_DEBUG(LOGTAG "CanGoNext: %d", btProxyPlayerProps.bCanNext_);

    } else if (name.compare("CanGoPrevious") == 0) {
        r = parse_property_internal<int>(m, "b", &btProxyPlayerProps.bCanPrev_);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Error parsing property %s err: %s", name.c_str(), strerror(-r));
        }
        ADK_LOG_DEBUG(LOGTAG "CanGoPrevious: %d", btProxyPlayerProps.bCanPrev_);

    } else if (name.compare("CanPlay") == 0) {
        r = parse_property_internal<int>(m, "b", &btProxyPlayerProps.bCanPlay_);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Error parsing property %s err: %s", name.c_str(), strerror(-r));
        }
        ADK_LOG_DEBUG(LOGTAG "CanPlay: %d", btProxyPlayerProps.bCanPlay_);

    } else if (name.compare("CanPause") == 0) {
        r = parse_property_internal<int>(m, "b", &btProxyPlayerProps.bCanPause_);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Error parsing property %s err: %s", name.c_str(), strerror(-r));
        }
        ADK_LOG_DEBUG(LOGTAG "CanPause: %d", btProxyPlayerProps.bCanPause_);

    } else if (name.compare("CanSeek") == 0) {
        r = parse_property_internal<int>(m, "b", &btProxyPlayerProps.bCanSeek_);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Error parsing property %s err: %s", name.c_str(), strerror(-r));
        }
        ADK_LOG_DEBUG(LOGTAG "CanSeek: %d", btProxyPlayerProps.bCanSeek_);

    } else if (name.compare("CanControl") == 0) {
        r = parse_property_internal<int>(m, "b", &btProxyPlayerProps.bCanControl_);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Error parsing property %s err: %s", name.c_str(), strerror(-r));
        }
        ADK_LOG_DEBUG(LOGTAG "CanControl: %d", btProxyPlayerProps.bCanControl_);

    } else if (name.compare("Metadata") == 0) {
        btProxyPlayerProps.trackMetadata_.clear();
        r = parse_mpris_metadata(m);
        if (r < 0) {
            ADK_LOG_ERROR(LOGTAG "Error parsing property %s err: %s", name.c_str(), strerror(-r));
        }
    } else {
        // Skip Processing of the rest of the containers data of variant type
        r = sd_bus_message_skip(m, "v");
    }

    return r;
}
