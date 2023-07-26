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
/*
 * Changes from Qualcomm Innovation Center are provided under the following license:
 *
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

/*************************************************************
 *  @file    livesource-service.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#ifndef LIVESOURCESERVICE_SRC_LIVESOURCE_SERVICE_H_
#define LIVESOURCESERVICE_SRC_LIVESOURCE_SERVICE_H_

#include <adk/config/config.h>
#include <adk/log.h>
#include <adk/mediaplayer.h>
#include <list>
#include <map>
#include <memory>
#include <systemd/sd-bus.h>
#include <vector>
#include <unordered_map>
#include <thread>

namespace adk {
namespace livesourceservice {

static constexpr const char kLivesourceServiceDBusServiceName[] =
    "com.qualcomm.qti.adk.livesourceservice";
static constexpr const char kLivesourceServiceDBusObjPath[] =
    "/com/qualcomm/qti/adk/livesourceservice";
static constexpr const char kLivesourceServiceDBusIfName[] =
    "com.qualcomm.qti.adk.livesourceservice";
static constexpr const char kLivesourcePropAvailableSources[] = "AvailableSources";
static constexpr const char kLivesourceMethodSetCurrentSource[] = "SetCurrentSource";
static constexpr const char kLivesourcePropGetCurrentSource[] = "GetCurrentSource";

static constexpr const char kIsLiveSourceService[] = "audio.manager.livesource_service";
static constexpr const char kSourceListCount[] = "audio.manager.sources_list.count";
static constexpr const char kSourceList[] = "audio.manager.sources_list";
static constexpr const char kSourceName[] = "source_name";
static constexpr const char kSourceValue[] = "source_value";
static constexpr const char kSelectedSource[] = "audio.manager.selected_source";

static constexpr const char kIsGlobalPlayerEnabled[] = "audio.manager.lss_global_player";
static const std::string lssGlobalPlayerName = "LSSGlobalPlayerName";
static const std::string Unknown_string = "Unknown";

template <char... Args>
struct dbus_type_to_str {
    static constexpr const char value[] = {Args..., '\0'};
};
template <char... Args>
constexpr const char dbus_type_to_str<Args...>::value[];

enum class TrackedSourceType {
    NONE = 0,
    HDMI,
    SPDIF,
    LINEIN,
    BLUETOOTH,
    UNKNOWN
};

struct InputSourceInfo {
    TrackedSourceType type;
    std::string name;
    bool is_dev_available;
    setup_info_t dev_info;
    bool is_player_running;
    std::unique_ptr<adk::MediaPlayer> player;
};

class LiveSourceService;

class LiveSourceServiceDBus {
 public:
    LiveSourceServiceDBus(LiveSourceService* lss);
    ~LiveSourceServiceDBus(){};

    // Methods to access parent objects members of methods
    void DBusInit();
    void DBusDeinit();
    void* GetDBusConnection();
    void* GetDBusThreadContext();
    void ProcessDBusRequest();
    void StartDeviceMonitoring();
    void StopDeviceMonitoring();
    bool IsAudioManagerAvailable();

    std::map<std::string, uint32_t> GetCurrentDevicesList();
    PASourceDeviceInfo_t GetCurrentDeviceInfo(std::string device_name, int *error);

    static int SetSelectedSource(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);
    static int PropertyGetAvailableSources(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int PropertyGetSelectedSource(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);

    static int SourceInterfaceAddedCb(sd_bus_message *msg, void *userdata, sd_bus_error *err);
    static int SourceDeviceAddedCb(sd_bus_message *msg, void *userdata, sd_bus_error *err);
    static int SourceDeviceUpdatedCb(sd_bus_message *msg, void *userdata, sd_bus_error *err);
    static int SourceDeviceRemovedCb(sd_bus_message *msg, void *userdata, sd_bus_error *err);

    struct Private;
    std::shared_ptr<Private> priv_;

    //map of dbus friendly source type name and TrackedSourceType
    //for which object paths need to be created
    std::map<std::string, TrackedSourceType> sources_info_for_dbus = {
        {"HDMI", TrackedSourceType::HDMI},
        {"SPDIF", TrackedSourceType::SPDIF},
        {"LINEIN", TrackedSourceType::LINEIN},
    };

    //sd-bus vtables for decoders
    static const sd_bus_vtable ddp_dbus_vtable[];
    static const sd_bus_vtable mat_dbus_vtable[];
    static const sd_bus_vtable thd_dbus_vtable[];
    static const sd_bus_vtable dtsx_dbus_vtable[];
    static const sd_bus_vtable dtsx_pro_dbus_vtable[];
    static const sd_bus_vtable pcm_dbus_vtable[];
    static const sd_bus_vtable dsd_dbus_vtable[];
    static const sd_bus_vtable aac_dbus_vtable[];
    static const sd_bus_vtable stream_dbus_vtable[];

    //map {name used in dbus interface of decoder: vtable of decoder, decoder_t}
    std::map<std::string, std::tuple<const sd_bus_vtable *, decoder_t>> decoders_info_for_dbus = {
        {"DDP", std::make_tuple(ddp_dbus_vtable, decoder_t::DDP)},
        {"MAT", std::make_tuple(mat_dbus_vtable, decoder_t::MAT)},
        {"THD", std::make_tuple(thd_dbus_vtable, decoder_t::THD)},
        {"DTSX", std::make_tuple(dtsx_dbus_vtable, decoder_t::DTSX)},
        {"DTSX_PRO", std::make_tuple(dtsx_pro_dbus_vtable, decoder_t::DTSX_PRO)},
        {"PCM", std::make_tuple(pcm_dbus_vtable, decoder_t::PCM)},
        {"DSD", std::make_tuple(dsd_dbus_vtable, decoder_t::IDEC)},
        {"AAC", std::make_tuple(aac_dbus_vtable, decoder_t::AAC)},
        {"stream", std::make_tuple(stream_dbus_vtable, decoder_t::IDEC)}
    };

    void InitAvailableLivesourcesOnDbus();
    static int decoder_get_property(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int decoder_get_iu_property(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int decoder_get_ib_property(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int decoder_get_ui_property(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int decoder_set_property(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int decoder_set_ib_property(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int decoder_set_ui_property(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int ddp_get_streamtype(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int decoder_get_drcmode(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int decoder_set_drcmode(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int ddp_set_decchconfig(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int mat_thd_get_decodeformat(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int dtsx_pro_get_blindparma(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int dtsx_pro_set_blindparma(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int dtsx_pro_get_directmode(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int dtsx_pro_set_directmode(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int pcm_get_samplingrate(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int pcm_get_chconfig(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int method_decoder_restart(sd_bus_message *m, void *userdata,
         sd_bus_error *ret_error);
    static int method_dsd_path(sd_bus_message *m, void *userdata,
         sd_bus_error *ret_error);
    void emitPauseBurstSignal();
    void emitDetectedFormatSignal(std::string detected_format);

    void emitAACDualMonoSignal();
    static int aac_get_dualmono_channel_mode(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int aac_set_dualmono_channel_mode(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);

    template <typename T>
    bool ReadMsg(sd_bus_message *m, const char sig[], T &value, int &r);

    //map {DbusPropName: element-property-name/NameExposedByMediaPlayerLib}
    typedef std::unordered_map<std::string, std::string> DTable;
    std::unordered_map<decoder_t, DTable> dec_prop_match;
    void InitDecPropMatchTables();
    DTable GetDecPropMatchTable(decoder_t decoder);
};

class LiveSourceService {
 public:
    LiveSourceService();
    ~LiveSourceService();

    int Start();
    void Stop();

    void* GetDBusConnection();
    void* GetDBusThreadContext();

    void AddSourceDevice(PASourceDeviceInfo_t pa_si);
    void UpdateSourceDevice(PASourceDeviceInfo_t pa_si);
    void RemoveSourceDevice(uint32_t device_id);

    TrackedSourceType IsDeviceTrackable(std::string name);

    std::list<std::string> GetSupportedSources();
    std::string GetCurrentSourceType();
    void SetCurrentSourceType(std::string source_name);

    void ResetDeviceInfo();
    void InitDeviceInfo();

    std::vector<TrackedSourceType> GetAvailableSourceTypes();
    bool IsGlobalPlayerEnabled();
    int GetDecoderProperty(TrackedSourceType source, decoder_t decoder,
        std::string property_name, void *value, Types type);
    int SetDecoderProperty(TrackedSourceType source, decoder_t decoder,
        std::string property_name, void *value, Types type);

    friend class LiveSourceServiceDBus;

 protected:
    void RemoveDeviceInfo(uint32_t device_id);
    void DisplayInfo();

 private:
    struct Private;
    std::unique_ptr<Private> priv_;

    void OnMediaPlayerSignal(MediaPlayer::MessageSignal msg_signal, bool status,
        std::string detected_format);
};

}  // namespace livesourceservice
}  // namespace adk
#endif /* LIVESOURCESERVICE_SRC_LIVESOURCE_SERVICE_H_ */
