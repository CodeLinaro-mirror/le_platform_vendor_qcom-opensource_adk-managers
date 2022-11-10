/*
 * Copyright (c) 2020-2021, The Linux Foundation. All rights reserved.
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

#include "livesource-service.h"
#include <algorithm>
#include <mutex>

namespace adk {
namespace livesourceservice {

struct LiveSourceService::Private {
    explicit Private(adk::livesourceservice::LiveSourceService& impl)
        : lss_dbus_ctx(&impl)
    {}

    bool is_enabled = false;
    LiveSourceServiceDBus lss_dbus_ctx;

    /* Database / configuration related */
    std::unique_ptr<adk::config::Config> config;
    std::list<std::string> config_sources = {"none", "hdmi-in", "spdif-in", "linein", "bluetooth"};
    std::string config_selected_source = "none";

    /* Currently supported devices list */
    std::map<std::string, TrackedSourceType> tracked_devices = {
        { "regular-hdmi-in", TrackedSourceType::HDMI },
        { "regular-hdmi-arc", TrackedSourceType::HDMI },
        { "iec61937-hdmi-in", TrackedSourceType::HDMI },
        { "iec61937-hdmi-arc", TrackedSourceType::HDMI },
        { "dsd-hdmi-in", TrackedSourceType::HDMI },
        { "regular-spdif-in", TrackedSourceType::SPDIF },
        { "iec61937-spdif-in", TrackedSourceType::SPDIF },
        { "regular-linein", TrackedSourceType::LINEIN }
        };

    /* lock to control parallel access of source info */
    std::mutex m_mutex_src_info;
    /* place holders for currently used devices */
    std::map<uint32_t, TrackedSourceType> active_device_ids;
    /* place holders for input source info */
    std::map<TrackedSourceType, InputSourceInfo> source_info;
    /* place holders for global player instance */
    bool is_global_player_enabled = false;
    std::unique_ptr<adk::MediaPlayer> global_player;
};

LiveSourceService::~LiveSourceService() {
    /* Clear device information */
    ResetDeviceInfo();

    /* Clear media players */
    if (nullptr != priv_->global_player) {
        priv_->global_player.reset();
    }

    for (auto iter = priv_->source_info.begin();
            iter != priv_->source_info.end(); iter++) {
        if (iter->second.player) {
            iter->second.player.reset();
        }
    }
}

LiveSourceService::LiveSourceService()
    : priv_(new Private(*this)) {
}

static void DisplaySourceDeviceInfo(PASourceDeviceInfo_t si) {

    ADK_LOG_DEBUG("Device details:");
    ADK_LOG_DEBUG("Name %s", si.name_.c_str());
    ADK_LOG_DEBUG("ID %d", si.id_);
    ADK_LOG_DEBUG("SampleSpec : Format %s", si.sample_spec_.format_.c_str());
    ADK_LOG_DEBUG("SampleSpec : Rate %d", si.sample_spec_.rate_);
    ADK_LOG_DEBUG("SampleSpec : Channels %d", si.sample_spec_.channels_);
    ADK_LOG_DEBUG("Supporting Encoding :");
    for (int i = 0; i < si.supported_formats_.size(); i++) {
        ADK_LOG_DEBUG("Format :%s", (si.supported_formats_[i].encoding_format_).c_str());
        ADK_LOG_DEBUG("Format prop list %s", si.supported_formats_[i].format_proplist_.c_str());
    }

    ADK_LOG_DEBUG("Channels %d", si.channels_);
    ADK_LOG_DEBUG("Channel map :");
    for (int i = 0; i < si.channel_map_.size(); i++) {
        ADK_LOG_DEBUG("%s", (si.channel_map_[i]).c_str());
    }
    ADK_LOG_DEBUG("BufferSize : %" PRIu64, si.buffer_size_);
}

static void DisplayInputSourceInfo(InputSourceInfo *si) {
    ADK_LOG_DEBUG("InputSourceInfo details:");
    ADK_LOG_DEBUG("Name %s", si->name.c_str());
    ADK_LOG_DEBUG("Type %d", si->type);
    ADK_LOG_DEBUG("is_dev_available %d", si->is_dev_available);
    DisplaySourceDeviceInfo(si->dev_info.device_info);
    if (si->player == nullptr) {
        ADK_LOG_DEBUG("Media player is NOT initialized");
    } else {
        ADK_LOG_DEBUG("Media player is successfully initialized");
    }
}

static TrackedSourceType ConvSourceTypeStringToEnum(const std::string& source_type) {
    TrackedSourceType ret = TrackedSourceType::UNKNOWN;

    if (source_type == "none") {
        ret = TrackedSourceType::NONE;
    } else if (source_type == "hdmi-in") {
        ret = TrackedSourceType::HDMI;
    } else if (source_type == "spdif-in") {
        ret = TrackedSourceType::SPDIF;
    } else if (source_type == "linein") {
        ret = TrackedSourceType::LINEIN;
    } else if (source_type == "bluetooth") {
        ret = TrackedSourceType::BLUETOOTH;
    } else {
        ret = TrackedSourceType::UNKNOWN;
        ADK_LOG_ERROR("Unknown source type %s", source_type.c_str());
    }
    return ret;
}

static InputSourceInfo InitializeSourceInfo(TrackedSourceType type,
    const std::string &name, bool is_global_enabled) {
    InputSourceInfo temp;
    temp.type = type;
    temp.name = name;
    temp.is_dev_available = false;
    temp.player = nullptr;

    bool is_player_required = false;
    switch(type) {
        case TrackedSourceType::HDMI:
        case TrackedSourceType::SPDIF:
        case TrackedSourceType::LINEIN:
            is_player_required = true;
            break;
        /* As of now, bluetooth is not supported */
        case TrackedSourceType::BLUETOOTH:
        case TrackedSourceType::NONE:
        default:
            ADK_LOG_ERROR("Media player not required for %s", name.c_str());
            break;
    }

    if (is_player_required && !is_global_enabled) {
        //Initialize individual media player instance
        temp.player = adk::MediaPlayer::Create(name,
                           adk::MediaPlayer::StreamType::Music,
                           adk::MediaPlayer::Flags::EnableLiveSource);
        if (nullptr == temp.player) {
            ADK_LOG_ERROR("Mediaplayer creation failed for %s", name.c_str());
        } else {
            ADK_LOG_DEBUG("Mediaplayer creation success for %s", name.c_str());
        }
    }
    temp.is_player_running = false;

    return temp;
}

TrackedSourceType LiveSourceService::IsDeviceTrackable(std::string name) {
    TrackedSourceType ret = TrackedSourceType::UNKNOWN;
    auto iter = priv_->tracked_devices.find(name);
    if (iter != priv_->tracked_devices.end()) {
        ret = iter->second;
    }
    return ret;
}

void LiveSourceService::DisplayInfo() {
    //Display current snap shot of variables
    ADK_LOG_DEBUG("Global player is %s",
            (priv_->is_global_player_enabled)? "enabled" : "disabled");
    if (priv_->global_player == nullptr) {
        ADK_LOG_DEBUG("Global Media player is NOT initialized");
    } else {
        ADK_LOG_DEBUG("Global Media player is successfully initialized");
    }

    ADK_LOG_DEBUG("Input source types:");
    for (auto it = priv_->config_sources.begin();
            it != priv_->config_sources.end(); it++) {
        ADK_LOG_DEBUG("%s", (*it).c_str());
    }
    ADK_LOG_DEBUG("User selection: %s", priv_->config_selected_source.c_str());

    ADK_LOG_DEBUG("Supported source devices:");
    for (auto iter = priv_->tracked_devices.begin();
            iter != priv_->tracked_devices.end(); iter++) {
        ADK_LOG_DEBUG("%s - %d", iter->first.c_str(), iter->second);
    }

    ADK_LOG_DEBUG("Current source device info:");
    for (auto iter1 = priv_->source_info.begin();
            iter1 != priv_->source_info.end(); iter1++) {
        DisplayInputSourceInfo(&(iter1->second));
    }
}

void LiveSourceService::ResetDeviceInfo() {
    //reset device information of possible source types
    std::map<uint32_t, TrackedSourceType> temp = priv_->active_device_ids;
    for (auto iter = temp.begin(); iter != temp.end(); iter++) {
        RemoveSourceDevice(iter->first);
    }
    return;
}

void LiveSourceService::InitDeviceInfo() {
    //Fill-in device information , if available, for every input type
    std::map<std::string, uint32_t> devices_list = priv_->lss_dbus_ctx.GetCurrentDevicesList();
    for (auto it = devices_list.begin(); it != devices_list.end(); it++) {
        /* check if device is supported or not */
        TrackedSourceType type = IsDeviceTrackable(it->first);
        if (type == TrackedSourceType::UNKNOWN) {
            continue;
        }
        ADK_LOG_DEBUG("For source type %d, found device %s with ID %d", type,
                it->first.c_str(), it->second);

        /* Get device information */
        int r;
        PASourceDeviceInfo_t dev_info = priv_->lss_dbus_ctx.GetCurrentDeviceInfo(it->first, &r);
        if (r < 0) {
            ADK_LOG_ERROR("Error while retrieving device info for %s", it->first.c_str());
        } else {
            /* Fill-in device information */
            AddSourceDevice(dev_info);
        }
    }

    return;
}

void LiveSourceService::OnMediaPlayerSignal(MediaPlayer::MessageSignal msg_signal, bool status,
    std::string detected_format) {
    ADK_LOG_DEBUG("%s received %d signal with %d status, detected_format : %s", __func__,
        msg_signal, status, detected_format.c_str());
    switch (msg_signal) {
        case MediaPlayer::MessageSignal::DUALMONO:
            priv_->lss_dbus_ctx.emitAACDualMonoSignal();
            break;
        case MediaPlayer::MessageSignal::PAUSE_BURST:
            priv_->lss_dbus_ctx.emitPauseBurstSignal();
            break;
        case MediaPlayer::MessageSignal::DETECTED_FORMAT:
            priv_->lss_dbus_ctx.emitDetectedFormatSignal(detected_format);
            break;
        default:
            ADK_LOG_ERROR("%s unsupported signal %d with %d status, detected_format : %s", __func__,
                msg_signal, status, detected_format.c_str());
            break;
    }
    return;
}

int LiveSourceService::Start() {
    // Check for source information from DB
    priv_->config = adk::config::Config::Create(CONFIG_FILENAME);
    if (priv_->config == nullptr) {
        ADK_LOG_ERROR("Unable to load DB file %s, retrying", CONFIG_FILENAME);

        for (int i=0; i<10; i++) {
            priv_->config = adk::config::Config::Create(CONFIG_FILENAME);
            if (priv_->config == nullptr) {
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
            } else {
                ADK_LOG_INFO("able to load DB file %s", CONFIG_FILENAME);
                break;
            }
        }
    }

    if (priv_->config == nullptr) {
        ADK_LOG_ERROR("Unable to load DB file %s even after retrying\n", CONFIG_FILENAME);
        //In case, not able to load DB, to retain behaviour same as the case where
        // DB load is successul, setting the default values of the members holding the values
        // read from DB to the current default values in DB
        priv_->is_global_player_enabled = true;
        priv_->is_enabled = true;
        priv_->config_sources = {"none", "hdmi-in", "spdif-in", "linein", "bluetooth"};
    } else {
        // Get if live source service is enabled or disabled
        if (priv_->config->Read(&(priv_->is_enabled), kIsLiveSourceService)) {
            ADK_LOG_INFO("Livesource service is %s in DB",
                    (priv_->is_enabled)? "enabled" : "disabled");
        } else {
            ADK_LOG_ERROR("Failed to load service enable / disable info from DB");
            priv_->is_enabled = true;
        }

        // Get supported sources from DB as per OEM configuration
        int tmp;
        if (priv_->config->Read(&tmp, kSourceListCount)) {
            priv_->config_sources.clear();

            for (int i = 0; i < tmp; i++) {
                std::string source_name;
                bool is_enabled = false;
                priv_->config->Read(&source_name, i, kSourceList, kSourceName);
                priv_->config->Read(&is_enabled, i, kSourceList, kSourceValue);
                ADK_LOG_INFO("Source type %s is %s in DB", source_name.c_str(),
                        (is_enabled)? "enabled" : "not enabled");
                priv_->config_sources.push_back(source_name);
            }
        } else {
            ADK_LOG_ERROR("Unable to load list of sources from DB");
            priv_->config_sources = {"none", "hdmi-in", "spdif-in", "linein", "bluetooth"};
        }

        // Get if global player is required or not
        if (priv_->config->Read(&(priv_->is_global_player_enabled), kIsGlobalPlayerEnabled)) {
            ADK_LOG_INFO("Global player is %s in DB",
                    (priv_->is_global_player_enabled)? "enabled" : "disabled");
        } else {
            ADK_LOG_ERROR("Failed to load global player enabled or disabled info from DB");
            priv_->is_global_player_enabled = true;
        }
    }

    /* Check if livesource service is enabled or disabled */
    if (!priv_->is_enabled) {
        ADK_LOG_ERROR("live source service is explicitly disabled");
        return 1;
    }

    /* If required, initialize global media player instance */
    if (priv_->is_global_player_enabled) {
        //Initialize global media player instance
        priv_->global_player = adk::MediaPlayer::Create(lssGlobalPlayerName,
                           adk::MediaPlayer::StreamType::Music,
                           adk::MediaPlayer::Flags::EnableLiveSource);
        if (nullptr == priv_->global_player) {
            ADK_LOG_ERROR("Global Mediaplayer creation failed for %s",
                    lssGlobalPlayerName.c_str());
        } else {
            ADK_LOG_DEBUG("Global Mediaplayer creation success for %s",
                    lssGlobalPlayerName.c_str());

            /* register callback for signals / indications from media player */
            auto onMediaPlayerSignalCb = std::bind(std::mem_fn(&LiveSourceService::OnMediaPlayerSignal), this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
            priv_->global_player->RegisterMessageSignalCallback(onMediaPlayerSignalCb);
        }
    } else {
        ADK_LOG_DEBUG("Global Mediaplayer is not enabled");
        priv_->global_player = nullptr;
    }

    /* filter which of configured sources are actually / currently supported */
    priv_->source_info.clear();
    for (auto it = priv_->config_sources.begin(); it != priv_->config_sources.end(); it++) {
        TrackedSourceType type = ConvSourceTypeStringToEnum(*it);
        if (type != TrackedSourceType::UNKNOWN) {
            priv_->source_info.emplace(type, InitializeSourceInfo(type, *it, priv_->is_global_player_enabled));
        }
    }

    /* Check for valid source info */
    if (priv_->source_info.size() == 0) {
        ADK_LOG_ERROR("No live sources are supported by this service");
    }

    //Initialize DBUS connection
    priv_->lss_dbus_ctx.DBusInit();

    //Check if audio manager is already active
    if (priv_->lss_dbus_ctx.IsAudioManagerAvailable()) {
        InitDeviceInfo();
    }

    //Start device monitoring
    priv_->lss_dbus_ctx.StartDeviceMonitoring();

    //Display initialized data
    DisplayInfo();

    priv_->lss_dbus_ctx.ProcessDBusRequest();
    return 0;
}


void LiveSourceService::Stop() {
    priv_->lss_dbus_ctx.DBusDeinit();
}

void* LiveSourceService::GetDBusConnection() {
    return priv_->lss_dbus_ctx.GetDBusConnection();
}

void* LiveSourceService::GetDBusThreadContext() {
    return priv_->lss_dbus_ctx.GetDBusThreadContext();
}

std::list<std::string> LiveSourceService::GetSupportedSources() {
    return priv_->config_sources;
}

std::vector<TrackedSourceType> LiveSourceService::GetAvailableSourceTypes() {
    ADK_LOG_ERROR("LiveSourceService::GetAvailableSourceTypes\n");
    std::vector<TrackedSourceType> availableSourceTypes;

    priv_->m_mutex_src_info.lock();
    for (auto iter = priv_->source_info.begin(); iter != priv_->source_info.end(); iter++)
        availableSourceTypes.emplace_back(iter->first);
    priv_->m_mutex_src_info.unlock();

    return availableSourceTypes;
}

std::string LiveSourceService::GetCurrentSourceType() {
    return priv_->config_selected_source;
}

void LiveSourceService::SetCurrentSourceType(std::string source_name) {
    //Check if same name is set again
    if (priv_->config_selected_source == source_name) {
        ADK_LOG_ERROR("Trying to set same input name %s", source_name.c_str());
        return;
    }

    //Check if new source type is a proper one
    bool is_selected_source_valid = false;
    for (auto it = priv_->config_sources.begin(); it != priv_->config_sources.end(); it++) {
        if (*it == source_name) {
            is_selected_source_valid = true;
            break;
        }
    }
    if (!is_selected_source_valid) {
        ADK_LOG_ERROR("Unsupported source type %s", source_name.c_str());
        return;
    }

#ifdef CONFIGURE_SINGLE_PLAYBACK
    /* Stop current player, if any */
    priv_->m_mutex_src_info.lock();
    TrackedSourceType current_type =
            ConvSourceTypeStringToEnum(priv_->config_selected_source);
    auto current_iter = priv_->source_info.find(current_type);
    if (current_iter != priv_->source_info.end()) {
        /* Handle mediaplayer control */
        if (current_iter->second.is_player_running) {
            ADK_LOG_DEBUG("Stop current %s player instance",
                    current_iter->second.name.c_str());
            if (nullptr == priv_->global_player) {
                current_iter->second.player->DeviceRemoved();
            } else {
                priv_->global_player->DeviceRemoved();
            }
            current_iter->second.is_player_running = false;
        }
    }
    priv_->m_mutex_src_info.unlock();
#endif

    /* Update global input type */
    ADK_LOG_DEBUG("Update input type %s -> %s",
            priv_->config_selected_source.c_str(), source_name.c_str());
    priv_->config_selected_source = source_name;

#ifdef CONFIGURE_SINGLE_PLAYBACK
    /* Start new player, if any */
    priv_->m_mutex_src_info.lock();
    TrackedSourceType type = ConvSourceTypeStringToEnum(source_name);
    auto iter = priv_->source_info.find(type);
    if (iter == priv_->source_info.end()) {
        ADK_LOG_ERROR("No source info for %s source type", source_name.c_str());
        priv_->m_mutex_src_info.unlock();
        return;
    }

    if (!iter->second.is_dev_available) {
        ADK_LOG_ERROR("No device available for %s source type", source_name.c_str());
        priv_->m_mutex_src_info.unlock();
        return;
    }

    if ((nullptr == iter->second.player) && (nullptr == priv_->global_player)) {
        ADK_LOG_ERROR("No player available for %s source type", source_name.c_str());
        priv_->m_mutex_src_info.unlock();
        return;
    }

    ADK_LOG_DEBUG("Start playback for %s with device name %s %d", source_name.c_str(),
            iter->second.dev_info.device_info.name_.c_str(),
            iter->second.dev_info.device_info.id_);
    iter->second.is_player_running = (nullptr == priv_->global_player) ?
            iter->second.player->SetSource(iter->second.dev_info) :
            priv_->global_player->SetSource(iter->second.dev_info);
    if (iter->second.is_player_running) {
        ADK_LOG_DEBUG("%s SetSource successful", __func__);
    } else {
        ADK_LOG_DEBUG("%s SetSource failed", __func__);
    }
    priv_->m_mutex_src_info.unlock();
#endif

    return;
}

void LiveSourceService::AddSourceDevice(PASourceDeviceInfo_t pa_si) {
    /* check if device is supported or not */
    TrackedSourceType type = IsDeviceTrackable(pa_si.name_);
    if (type == TrackedSourceType::UNKNOWN) {
        ADK_LOG_ERROR("%s %s-%d is not trackable", __func__,
                pa_si.name_.c_str(), pa_si.id_);
        return;
    }

    priv_->m_mutex_src_info.lock();
    auto iter = priv_->source_info.find(type);
    if (iter == priv_->source_info.end()) {
        ADK_LOG_ERROR("%s source type not found for %s - %d", __func__,
                pa_si.name_.c_str(), pa_si.id_);
        priv_->m_mutex_src_info.unlock();
        return;
    }

    /* Update device information as per latest add request */
    if (iter->second.is_dev_available) {
        ADK_LOG_DEBUG("for source type %s, got new device %s - %d, current %s - %d",
                iter->second.name.c_str(), pa_si.name_.c_str(), pa_si.id_,
                iter->second.dev_info.device_info.name_.c_str(),
                iter->second.dev_info.device_info.id_);
        RemoveDeviceInfo(iter->second.dev_info.device_info.id_);
    }

    /* update device details for given source type */
    iter->second.dev_info.device_info = pa_si;
    iter->second.is_dev_available = true;
    priv_->active_device_ids.emplace(pa_si.id_, type);
    ADK_LOG_DEBUG("%s successfully added new device %s - %d to %s type", __func__,
            pa_si.name_.c_str(), pa_si.id_, iter->second.name.c_str());

#ifdef CONFIGURE_SINGLE_PLAYBACK
    if (iter->second.name != priv_->config_selected_source) {
        ADK_LOG_DEBUG("Deviced added for %s , current user preference %s",
                iter->second.name.c_str(), priv_->config_selected_source.c_str());
        priv_->m_mutex_src_info.unlock();
        return;
    }
#endif

    /* Handle mediaplayer control */
    if ((nullptr == iter->second.player) && (nullptr == priv_->global_player)) {
        ADK_LOG_ERROR("Added %d device, but no player instance for %s type",
                pa_si.id_, iter->second.name.c_str());
        priv_->m_mutex_src_info.unlock();
        return;
    }

    if (iter->second.is_player_running) {
        ADK_LOG_ERROR("Added %d device, but player already running for %s type",
                pa_si.id_, iter->second.name.c_str());
        priv_->m_mutex_src_info.unlock();
        return;
    }

    iter->second.is_player_running = (nullptr == priv_->global_player) ?
            iter->second.player->SetSource(iter->second.dev_info) :
            priv_->global_player->SetSource(iter->second.dev_info);
    if (iter->second.is_player_running) {
        ADK_LOG_DEBUG("%s SetSource successful for %s - %s - %d", __func__,
                iter->second.name.c_str(), pa_si.name_.c_str(), pa_si.id_);
    } else {
        ADK_LOG_DEBUG("%s SetSource failed for %s - %s - %d", __func__,
                iter->second.name.c_str(), pa_si.name_.c_str(), pa_si.id_);
    }

    priv_->m_mutex_src_info.unlock();
    return;
}

void LiveSourceService::UpdateSourceDevice(PASourceDeviceInfo_t pa_si) {
    /* check if update for given id is really required */
    priv_->m_mutex_src_info.lock();
    auto iter = priv_->active_device_ids.find(pa_si.id_);
    if (iter == priv_->active_device_ids.end()) {
        priv_->m_mutex_src_info.unlock();
        return;
    }
    ADK_LOG_DEBUG("Update device indication %s with ID %d", pa_si.name_.c_str(), pa_si.id_);

    /* update device information */
    auto source_info = priv_->source_info.find(iter->second);
    //source_info->second.active_dev_info_ = pa_si;
    source_info->second.dev_info.device_info = pa_si;

    /* Handle mediaplayer control */
    if (!source_info->second.is_player_running) {
        ADK_LOG_DEBUG("Updated %s device info, but no player running for %s type",
                pa_si.name_.c_str(), source_info->second.name.c_str());
        priv_->m_mutex_src_info.unlock();
        return;
    }

    source_info->second.is_player_running = (nullptr == priv_->global_player) ?
                source_info->second.player->SetSource(source_info->second.dev_info) :
                priv_->global_player->SetSource(source_info->second.dev_info);
    if (source_info->second.is_player_running) {
        ADK_LOG_DEBUG("SetSource successful for %s with ID %d", pa_si.name_.c_str(), pa_si.id_);
    } else {
        ADK_LOG_ERROR("SetSource failed for %s with ID %d", pa_si.name_.c_str(), pa_si.id_);
    }

    priv_->m_mutex_src_info.unlock();
    return;
}

void LiveSourceService::RemoveDeviceInfo(uint32_t device_id) {
    /* check if update for given id is really required */
    auto iter = priv_->active_device_ids.find(device_id);
    if (iter == priv_->active_device_ids.end()) {
        return;
    }
    ADK_LOG_DEBUG("Remove device indication for ID %d", device_id);

    /* update device information */
    auto source_info = priv_->source_info.find(iter->second);
    source_info->second.is_dev_available = false;
    priv_->active_device_ids.erase(device_id);

    /* Handle mediaplayer control */
    if (!source_info->second.is_player_running) {
        ADK_LOG_DEBUG("Removed %d device, but no player running for %s type",
                device_id, source_info->second.name.c_str());
        return;
    }

    if (nullptr == priv_->global_player) {
        source_info->second.player->DeviceRemoved();
    } else {
        priv_->global_player->DeviceRemoved();
    }
    source_info->second.is_player_running = false;
    ADK_LOG_DEBUG("Stopped media player instance for %s type", source_info->second.name.c_str());

    return;
}

void LiveSourceService::RemoveSourceDevice(uint32_t device_id) {

    priv_->m_mutex_src_info.lock();
    RemoveDeviceInfo(device_id);
    priv_->m_mutex_src_info.unlock();

    return;
}

bool LiveSourceService::IsGlobalPlayerEnabled() {
    return priv_->is_global_player_enabled;
}

int LiveSourceService::GetDecoderProperty(TrackedSourceType source, decoder_t decoder,
         std::string property_name, void *value, Types type) {
    ADK_LOG_DEBUG("LiveSourceService::GetDecoderProperty");
    int r = -1;

    //calling the appropriate mediaplayer instance corresponding to the source
    if (priv_->is_global_player_enabled) {
        r = priv_->global_player->HandleDecoderGetProp(decoder, property_name, value, type);
    } else {
        priv_->m_mutex_src_info.lock();
        auto iter = priv_->source_info.find(source);
        if (iter != priv_->source_info.end()) {
            r = iter->second.player->HandleDecoderGetProp(decoder, property_name, value, type);
            priv_->m_mutex_src_info.unlock();
        } else {
            ADK_LOG_ERROR("LiveSourceService::GetDecoderProperty -  failed, "
            "source- %d is not supported\n", source);
            priv_->m_mutex_src_info.unlock();
            return r;
        }
    }

    if (r < 0)
        ADK_LOG_ERROR("LiveSourceService::GetDecoderProperty - failed");
    else
        ADK_LOG_DEBUG("LiveSourceService::GetDecoderProperty - success");

    return r;
}

int LiveSourceService::SetDecoderProperty(TrackedSourceType source, decoder_t decoder,
         std::string property_name, void *value, Types type) {
    ADK_LOG_DEBUG("LiveSourceService::SetDecoderProperty");
    int r = -1;

    //calling the appropriate mediaplayer instance corresponding to the source
    if (priv_->is_global_player_enabled) {
        r = priv_->global_player->HandleDecoderSetProp(decoder, property_name, value, type);
    } else {
        priv_->m_mutex_src_info.lock();
        auto iter = priv_->source_info.find(source);
        if (iter != priv_->source_info.end()) {
            r = iter->second.player->HandleDecoderSetProp(decoder, property_name, value, type);
            priv_->m_mutex_src_info.unlock();
        } else {
            ADK_LOG_ERROR("LiveSourceService::SetDecoderProperty -  failed, "
            "source- %d is not supported\n", source);
            priv_->m_mutex_src_info.unlock();
            return r;
        }
    }

    if (r < 0)
        ADK_LOG_ERROR("LiveSourceService::SetDecoderProperty - failed");
    else
        ADK_LOG_DEBUG("LiveSourceService::SetDecoderProperty - success");

    return r;
}
}  // namespace livesourceservice
}  // namespace adk
