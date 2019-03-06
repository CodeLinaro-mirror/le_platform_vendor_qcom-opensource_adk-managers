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

#include "device-controller.h"
#include "adk/log.h"
#include "device-ioevents-handler.h"

#include <condition_variable>
#include <regex>
#include <thread>
#include <tuple>

DeviceController::DeviceController(
    adk::audiomanager::IAudioManager &audio_manager)
    : audio_manager_(audio_manager)
    , io_event_handler_(audio_manager, *this)
    , arm_loopback_(*this)
    , dsp_loopback_(*this) {
}

void DeviceController::Init() {
    io_event_handler_.Init();

    std::string source_name, sink_name, selected_sink_name;

    /// Get the Supported Sources from the DB as per OEM configuration
    int tmp;
    if (audio_manager_.Load(kSourceListCount, &tmp)) {
        sources_cnt_ = tmp;
        ADK_LOG_INFO("Number of sources in list: %d\n", sources_cnt_);

        for (int i = 0; i < sources_cnt_; i++) {
            audio_manager_.Load(kSourceList, i, kSourceName, &source_name);
            sources_.push_back(source_name);
        }
    } else {
        ADK_LOG_INFO("Unable to load Number of sources in list from database\n");
        sources_cnt_ = 5;
        sources_.push_back("none");
        sources_.push_back("hdmi-in");
        sources_.push_back("spdif-in");
        sources_.push_back("linein");
        sources_.push_back("bluetooth");
    }

    /// Get the Current Selected selected source name.
    if (audio_manager_.Load(kSelectedSource, &selected_source_))
        ADK_LOG_INFO("Current Selected Source Name: %s\n",
            selected_source_.c_str());
    else {
        ADK_LOG_INFO("Unable to load Current Selected Source Name from database\n");
        selected_source_ = "none";
    }

    /// Get the Supported Sinks from the DB as per OEM configuration
    if (audio_manager_.Load(kSinkListCount, &tmp)) {
        sinks_cnt_ = tmp;
        ADK_LOG_INFO("Number of sinks in list: %d\n", sinks_cnt_);

        for (int i = 0; i < sinks_cnt_; i++) {
            audio_manager_.Load(kSinkList, i, kSinkName, &sink_name);
            sinks_.push_back(sink_name);
        }
    } else {
        ADK_LOG_INFO("Unable to load Number of sinks in list from database\n");
        sinks_cnt_ = 2;
        sinks_.push_back("speaker");
        sinks_.push_back("bluetooth");
    }

    /// Get the Current Selected selected sinks list.
    if (audio_manager_.Load(kSelectedSinksCount, &tmp)) {
        selected_sinks_cnt_ = tmp;
        ADK_LOG_INFO("Number of selected sinks: %d\n", selected_sinks_cnt_);

        for (int i = 0; i < selected_sinks_cnt_; i++) {
            audio_manager_.Load(kSelectedSinks, i, kSelectedSinkName,
                &selected_sink_name);
            selected_sinks_.push_back(selected_sink_name);
        }
    } else {
        ADK_LOG_INFO("Unable to load Number of selected sinks from database\n");
        selected_sinks_cnt_ = 1;
        selected_sinks_.push_back("speaker");
    }

    /// Bt as switch is enabled or disabled.
    if (audio_manager_.Load(kAutoBtSwitch, &is_auto_switch_))
        ADK_LOG_INFO("Auto Bt Switch is %s\n", (is_auto_switch_ ? "enabled" : "disabled"));
    else {
        ADK_LOG_INFO("Unable to load Ato switch value from database\n");
        is_auto_switch_ = true;
    }

    // Arm loopback if dolby dts enabled or else dsp loopback
    if (audio_manager_.Load(kIsDtsDolby, &isDtsDolby_))
        ADK_LOG_INFO("Dolby dts is %s\n", (isDtsDolby_ ? "enabled" : "disabled"));
    else {
        ADK_LOG_INFO("Unable to load dolby dts value from database\n");
        isDtsDolby_ = true;
    }

    //Predict the Mode for current Sink configuration + selected source
    LoopbackMode mode = LoopbackMode::DSP;
    if ((LoopbackMode::ARM == PredictForSource(selected_source_)) || (LoopbackMode::ARM == PredictForSinks(selected_sinks_))) {
        mode = LoopbackMode::ARM;
    }

    switch (mode) {
        case LoopbackMode::ARM: {
            // dsp_loopback_.TeardownLoopback();
            arm_loopback_.CreateLoopback(selected_source_, selected_sinks_);
        } break;

        case LoopbackMode::DSP: {
            // dsp_loopback_.CreateLoopback();
        } break;
    }

    isAllplay_ = false;
    io_event_handler_.SourceUpdated();
    io_event_handler_.SinksUpdated();

    auto player_changed_event_handler = std::bind(std::mem_fn(&DeviceController::UpdateSourceOnPlayerChangedEvt), this, std::placeholders::_1);
    player_changed_event_key = audio_manager_.RegisterEvent(adk::audiomanager::IAudioManager::Event::PlayerChanged, player_changed_event_handler);

    if (!PAInit())
        PAQuit();
    PARun();
}

void DeviceController::Deinit() {
    audio_manager_.UnRegisterEvent(player_changed_event_key);
    dsp_loopback_.Deinit();
    PAQuit();
}

void DeviceController::AddListeners() {
    // Add the Command and Status messages which are of interest to the
    // DeviceController with audio manager object
    io_event_handler_.AddIPCListeners();
}

void DeviceController::AddSender() {
}

std::list<std::string> &DeviceController::GetSupportedSources() {
    return sources_;
}

std::list<std::string> &DeviceController::GetSupportedSinks() {
    return sinks_;
}

std::string DeviceController::GetSelectedSource() {
    return selected_source_;
}

std::list<std::string> &DeviceController::GetSelectedSinks() {
    return selected_sinks_;
}

std::string DeviceController::GetBluetoothSourceDevice() {
    if (bt_src_id_ != PA_INVALID_INDEX)
        return bt_src_name_;
    return "";
}

void DeviceController::UpdateSource(std::string src_name) {
    LoopbackMode mode = LoopbackMode::DSP;

    //check is the current src is same as previous src
    if (src_name == GetSelectedSource()) {
        ADK_LOG_INFO("trying to set same source\n");
        return;
    }
    //selected_source_ = src_name;
    //Predict the Mode for current Sink configuration + selected source
    if ((LoopbackMode::ARM == PredictForSource(src_name)) || (LoopbackMode::ARM == PredictForSinks(selected_sinks_))) {
        mode = LoopbackMode::ARM;
    }

    switch (mode) {
        case LoopbackMode::ARM: {
            ADK_LOG_INFO("inside arm loopback\n");
            active_mode_ = mode;
            dsp_loopback_.TeardownLoopback();
            arm_loopback_.CreateLoopback(src_name, GetSelectedSinks());
        } break;

        case LoopbackMode::DSP: {
            ADK_LOG_INFO("inside dsp loopback\n");
            active_mode_ = mode;
            arm_loopback_.TeardownLoopback();
            dsp_loopback_.CreateLoopback(src_name, GetSelectedSinks());
        } break;
    }

    active_mode_ = mode;
    selected_source_ = src_name;
    io_event_handler_.SourceUpdated();
}

void DeviceController::UpdateSinks(std::list<std::string> &snk_names) {
    LoopbackMode mode = LoopbackMode::DSP;
    // Predict the Mode for current Sink configuration + selected source
    if ((LoopbackMode::ARM == PredictForSource(selected_source_)) || (LoopbackMode::ARM == PredictForSinks(snk_names))) {
        mode = LoopbackMode::ARM;
    }

    selected_sinks_ = snk_names;
    selected_sinks_cnt_ = selected_sinks_.size();

    // Set the Sink Hierarchy to cater other system application
    // UpdateSinkHierarchy();

    switch (mode) {
        case LoopbackMode::ARM: {
            //dsp_loopback_.TeardownLoopback();
            arm_loopback_.CreateLoopback(GetSelectedSource(), snk_names);
        } break;
        case LoopbackMode::DSP: {
            arm_loopback_.TeardownLoopback();
            //dsp_loopback_.CreateLoopback(src_name);
        } break;
    }
    active_mode_ = mode;
    io_event_handler_.SinksUpdated();
}

void DeviceController::UpdateSourceOnPlayerChangedEvt(std::shared_ptr<adk::audiomanager::EventMsg> msg) {
    ADK_LOG_INFO("UpdateSourceOnPlayerChangedEvt\n");
    const char *player_name = msg->data.player_changed.player_name;
    /** TODO: The source needs to be updated to none on
    * if it is not a player created for the live source.*/
    ADK_LOG_INFO("Player name is %s\n", player_name);
    if ((strcmp(player_name, "linein") == 0) || (strcmp(player_name, "spdif-in") == 0) || (strcmp(player_name, "hdmi-in") == 0) || (strcmp(player_name, "am_a2dp_sink") == 0)) {
        ADK_LOG_INFO("Player changed for Live Source\n");
    } else {
        ADK_LOG_INFO("Player changed new player is : %s\n", player_name);
        UpdateSource("none");
    }
}

std::unique_ptr<adk::MediaPlayer> DeviceController::AcquirePlayer(std::string src_name) {
    ADK_LOG_INFO("Creating player\n");
    std::unique_ptr<adk::MediaPlayer> player = adk::MediaPlayer::Create(src_name, adk::MediaPlayer::StreamType::ControlOnly);
    if (!player) {
        //media player creation failed. signal the poll;
        ADK_LOG_ERROR("Media player instance creation failed");
        return NULL;
    } else {
        ADK_LOG_INFO("player created for source %s\n", src_name);
    }
    return player;
}

void DeviceController::ReleasePlayer(std::unique_ptr<adk::MediaPlayer> player) {
    ADK_LOG_INFO("Releasing player\n");
    //player->Stop();
    player.reset();
    if (player.get() == nullptr)
        ADK_LOG_INFO("player released\n");
}

LoopbackMode DeviceController::PredictForSource(std::string src_name) {
    if (isAllplay_)
        return LoopbackMode::ARM;
    if (src_name == "hdmi-in" || src_name == "spdif-in") {
        if (isDtsDolby_) {
            return LoopbackMode::ARM;
        }
    }
    if (src_name == "bluetooth") {
        switch (bt_mode_) {
            case BtMode::SPLIT:
                return LoopbackMode::DSP;
                break;
            case BtMode::NON_SPLIT:
                return LoopbackMode::ARM;
                break;
        }
    }
    return LoopbackMode::DSP;
}

LoopbackMode DeviceController::PredictForSinks(
    std::list<std::string> &snk_names) {
    if (isAllplay_)
        return LoopbackMode::ARM;
    auto it = snk_names.begin();
    if (snk_names.size() == 1) {
        if (*it == "speaker") {
            return LoopbackMode::DSP;
        }
    }
    it = std::find(snk_names.begin(), snk_names.end(), "bluetooth");
    if (it != snk_names.end()) {
        switch (bt_mode_) {
            case BtMode::SPLIT:
                return LoopbackMode::DSP;
                break;
            case BtMode::NON_SPLIT:
                return LoopbackMode::ARM;
                break;
        }
    }
    return LoopbackMode::DSP;
}

void DeviceController::BluetoothSourceDeviceAdded(std::string bt_src_name,
    uint32_t index) {
    // Update the name and index of the new BT Source
    bt_src_name_ = bt_src_name;
    bt_src_id_ = index;

    // Check if the current source is BT or there's a auto source option set then
    // create a loopback for the Added Device
    if ((selected_source_ == "bluetooth" || is_auto_switch_) && active_mode_ == LoopbackMode::ARM) {
        arm_loopback_.CreateLoopback(GetSelectedSource(), GetSelectedSinks());
    }
}

void DeviceController::BluetoothSourceDeviceRemoved(std::string bt_src_name,
    uint32_t index) {
    // Update the name and index of the new BT Source
    bt_src_name_ = "";
    bt_src_id_ = PA_INVALID_INDEX;

    // Check if the current source is BT or there's a auto source option set then
    // create a loopback for the Added Device
    if (selected_source_ == "bluetooth" && active_mode_ == LoopbackMode::ARM) {
        arm_loopback_.TeardownLoopback();
    }
}

pa_context *DeviceController::GetPAContext() {
    if (bPAReady_) {
        ADK_LOG_INFO("returning context from DC\n");
        return context_;
    }
    return NULL;
}

pa_threaded_mainloop *DeviceController::GetPAMainloop() {
    if (bPAReady_) {
        return mainloop_;
    }
    return NULL;
}

void DeviceController::context_state_callback(pa_context *c, void *userdata) {
    assert(c && userdata);
    DeviceController *dc = static_cast<DeviceController *>(userdata);
    pa_operation *o;

    switch (pa_context_get_state(c)) {
        case PA_CONTEXT_CONNECTING:
        case PA_CONTEXT_AUTHORIZING:
        case PA_CONTEXT_SETTING_NAME:
            break;

        case PA_CONTEXT_READY: {
            ADK_LOG_INFO("PulseAudio connection established\n");
            dc->bPAReady_ = true;
            pa_operation_unref(pa_context_subscribe(
                dc->context_, PA_SUBSCRIPTION_MASK_ALL, pa_simple_cb, userdata));
            pa_context_set_subscribe_callback(dc->context_, pa_subscribe_cb,
                userdata);
            ADK_LOG_INFO("calling dsp loopback init\n");
            std::thread th(&DSPLoopback::Init, &dc->dsp_loopback_);
            th.detach();
        } break;

        case PA_CONTEXT_TERMINATED:
            dc->PAQuit(0);
            ADK_LOG_INFO("PulseAudio connection terminated\n");
            break;

        case PA_CONTEXT_FAILED:
            ADK_LOG_ERROR("Connection failure: %s\n",
                pa_strerror(pa_context_errno(c)));
            dc->PAQuit(1);
            break;
    }
}

bool DeviceController::PAInit() {
    mainloop_ = pa_threaded_mainloop_new();

    if (!mainloop_) {
        ADK_LOG_ERROR("%s pa_mainloop_new() failed\n", __func__);
        return false;
    }

    mainloop_api_ = pa_threaded_mainloop_get_api(mainloop_);
    context_ = pa_context_new(mainloop_api_, "AM-DeviceController");
    if (!context_) {
        ADK_LOG_ERROR("%s pa_context_new() failed\n", __func__);
        return false;
    }

    pa_context_set_state_callback(context_, context_state_callback, this);
    if (pa_context_connect(context_, NULL, PA_CONTEXT_NOAUTOSPAWN, NULL) < 0) {
        ADK_LOG_ERROR("%s pa_context_connect() failed: %s\n", __func__,
            pa_strerror(pa_context_errno(context_)));
        return false;
    }
    return true;
}

void DeviceController::PAQuit(int ret) {
    if (context_) {
        pa_context_unref(context_);
        context_ = NULL;
    }

    if (mainloop_) {
        pa_threaded_mainloop_stop(mainloop_);
        pa_threaded_mainloop_free(mainloop_);
        mainloop_ = NULL;
    }
}

int DeviceController::PARun() {
    int ret = 1;

    if (mainloop_) {
        ret = pa_threaded_mainloop_start(mainloop_);
        if (ret < 0)
            ADK_LOG_ERROR("%s pa_threaded_mainloop_start() failed\n", __func__);
    }
    return ret;
}

void DeviceController::pa_simple_cb(pa_context *c, int success,
    void *userdata) {
    if (success) {
        ADK_LOG_INFO("%s Success\n", __func__);
    } else {
        ADK_LOG_INFO("%s Failure\n", __func__);
    }
}

void DeviceController::pa_src_new_cb(pa_context *c, const pa_source_info *si,
    int eol, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    if (eol)
        return;

    std::string src_name = si->name;

    if ((src_name.find("bluez_source") >= 0) && (src_name.find("monitor") == std::string::npos)) {
        // BT source device is Added/Connected
        dc->BluetoothSourceDeviceAdded(src_name, si->index);
    }
}

void DeviceController::pa_subscribe_cb(pa_context *c,
    pa_subscription_event_type_t type,
    uint32_t idx, void *userdata) {
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    unsigned facility = type & PA_SUBSCRIPTION_EVENT_FACILITY_MASK;
    unsigned evt_type = type & PA_SUBSCRIPTION_EVENT_TYPE_MASK;

    switch (facility) {
        case PA_SUBSCRIPTION_EVENT_SINK: {
        } break;
        case PA_SUBSCRIPTION_EVENT_SOURCE: {
            switch (evt_type) {
                case PA_SUBSCRIPTION_EVENT_NEW:
                    // Get the new source's information
                    pa_operation_unref(pa_context_get_source_info_by_index(
                        dc->context_, idx, pa_src_new_cb, userdata));
                    break;
                case PA_SUBSCRIPTION_EVENT_CHANGE:
                    break;
                case PA_SUBSCRIPTION_EVENT_REMOVE:
                    if (dc->bt_src_id_ == idx) {
                        dc->BluetoothSourceDeviceRemoved(dc->bt_src_name_, idx);
                    }
                    break;
                default:
                    break;
            }
        } break;
        case PA_SUBSCRIPTION_EVENT_SINK_INPUT: {
            switch (evt_type) {
                case PA_SUBSCRIPTION_EVENT_NEW:
                    ADK_LOG_INFO("Sink input event new");
                    pa_operation_unref(pa_context_get_sink_input_info(dc->context_, idx, pa_sink_input_new_cb, userdata));
                    //dc->OnSinkInputCreated(idx);
                    break;
                case PA_SUBSCRIPTION_EVENT_CHANGE:
                    ADK_LOG_INFO("Sink input event change");
                    pa_operation_unref(pa_context_get_sink_input_info(dc->context_, idx, pa_sink_input_change_cb, userdata));
                    //dc->OnSinkInputChanged(idx);
                    break;
                case PA_SUBSCRIPTION_EVENT_REMOVE:
                    break;
                default:
                    break;
            }
        } break;
        default:
            // Got event we aren't expecting.
            break;
    }
}

void DeviceController::pa_sink_input_new_cb(pa_context *c, const pa_sink_input_info *si, int eol, void *userdata) {
    ADK_LOG_INFO("Called %s", __func__);
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    if (eol)
        return;

    if (dc->active_mode_ == LoopbackMode::ARM) {
        ARMLoopback::sink_input_info_cb(c, si, eol, &dc->arm_loopback_);
    } else {
        DSPLoopback::sink_input_info_cb(c, si, eol, &dc->dsp_loopback_);
    }
}

void DeviceController::pa_sink_input_change_cb(pa_context *c, const pa_sink_input_info *si, int eol, void *userdata) {
    ADK_LOG_INFO("Called %s", __func__);
    DeviceController *dc = static_cast<DeviceController *>(userdata);

    if (eol)
        return;

    if (dc->active_mode_ == LoopbackMode::ARM) {
        ARMLoopback::sink_input_info_cb(c, si, eol, &dc->arm_loopback_);
    } else {
        DSPLoopback::sink_input_info_cb(c, si, eol, &dc->dsp_loopback_);
    }
}

DeviceController::~DeviceController() = default;
