/*
 * Copyright (c) 2018-2021, The Linux Foundation. All rights reserved.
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
 *  @file    device-bluetooth-handler.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef BTMANAGER_SRC_DEVICE_BLUETOOTHHANDLER_H_
#define BTMANAGER_SRC_DEVICE_BLUETOOTHHANDLER_H_

#include <adk/config/config.h>
#include <adk/log.h>
#include <adk/mediaplayer.h>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <systemd/sd-bus.h>
#include <thread>
#include <utility>
#include <vector>

#include "adk/messages/messages.h"

const char *const BLUEZ_SERVICE = "org.bluez";
const char *const BLUEZ_SERVICE_PATH = "/org/bluez";
const char *const BLUEZ_SERVICE_HCI_PATH = "/org/bluez/hci0";
const char *const BLUEZ_MEDIA1_INTF = "org.bluez.Media1";
const char *const BLUEZ_MEDIAENDPOINT1_INTF = "org.bluez.MediaEndpoint1";
const char *const BLUEZ_MEDIATRANSPORT1_INTF = "org.bluez.MediaTransport1";
const char *const BLUEZ_ADAPTER1_INTF = "org.bluez.Adapter1";
const char *const BLUEZ_PROFILE1_INTF = "org.bluez.Profile1";
const char *const BLUEZ_PROFILEMANAGER1_INTF = "org.bluez.ProfileManager1";
const char *const OFONO_CALLVOLUME_INTF = "org.ofono.CallVolume";

const char *const AUDIOMANAGER_SERVICE_NAME = "com.qualcomm.qti.adk.audiomanager";
const char *const AUDIOMANAGER_DEVICE_CONTROLLER_OBJECT_PATH =
    "/com/qualcomm/qti/adk/audiomanager/device_controller";
const char *const AUDIOMANAGER_DEVICE_CONTROLLER_INTERFACE =
    "com.qualcomm.qti.adk.audiomanager.device_controller";


#define BTMANAGER_DBUS_SERVICE_NAME "com.qualcomm.qti.adk.btmanager"
#define BTMANAGER_DBUS_OBJ_PATH "/com/qualcomm/qti/adk/btmanager"
#define BTMANAGER_DBUS_IF_NAME "com.qualcomm.qti.adk.btmanager"
#define BTMANAGER_PROP_GET_AVAILABLE_SOURCES "AvailableSources"
#define BTMANAGER_PROP_GET_CURRENT_SOURCE "GetCurrentSource"
#define BTMANAGER_METHOD_PAUSE_BT_SOURCE "PauseBTSource"

static constexpr const char kSourceListCount[] = "audio.manager.sources_list.count";
static constexpr const char kSourceList[] = "audio.manager.sources_list";
static constexpr const char kSourceName[] = "source_name";
static constexpr const char kSourceValue[] = "source_value";
static constexpr const char kSelectedSource[] = "audio.manager.selected_source";

static constexpr const char kAutoBtSwitch[] = "audio.manager.auto_bt_switch";
static constexpr const char kLoopbackMode[] = "audio.manager.loopback_mode";

static const std::string kSrcBluetooth = "bluetooth";

using adk::msg::AdkMessage;
namespace adk {
namespace btmanager {


template <char... Args>
struct dbus_type_to_str {
    static constexpr const char value[] = {Args..., '\0'};
};
template <char... Args>
constexpr const char dbus_type_to_str<Args...>::value[];

enum class TrackedSourceType {
    NONE = 0,
    BLUETOOTH,
    UNKNOWN
};

enum class BtMode {
    UNKNOWN,
    SPLIT,
    NON_SPLIT
};

enum class LoopbackMode {
    ARM = 0,
    DSP,
};

enum DBusConnectionType {
    SESSION_BUS,
    SYSTEM_BUS,
    PA_ADDRESS_BUS,
    TYPE_COUNT
};

enum AptxADMode {
    High_Quality = 0,
    Low_Latency = 1,
    MODE_COUNT
};

typedef struct InputSourceInfo_ {
    TrackedSourceType type_;
    std::string name_;
    bool is_dev_available_;
    setup_info_t dev_info_;
    bool is_player_running_;
} InputSourceInfo;

typedef struct Private Private;
class BluetoothHandler;

class BluetoothHandlerDBus {
    public:
        BluetoothHandlerDBus(BluetoothHandler* bh);
        ~BluetoothHandlerDBus(){};

        // Methods to access parent objects members of methods
        void BluetoothHandlerDBusInit();
        void BluetoothHandlerDBusDeInit();
        void* GetDBusConnection(DBusConnectionType type);
        void* GetDBusProcessThreadMutex(DBusConnectionType type);
        void* GetDBusThreadContext();
        void ProcessDBusRequest();

        bool IsAudioManagerAvailable(DBusConnectionType type);
        std::map<std::string, uint32_t> GetCurrentDevicesList(DBusConnectionType type);
        PASourceDeviceInfo_t BlGetCurrentDeviceInfo(std::string device_name, DBusConnectionType type, int *error);
        void SetCurrentSourceToBt(DBusConnectionType type);
        void SetCardProfileByIndex(uint32_t card, std::string profile, DBusConnectionType type);
        void UpdateSplitModeToAudioManager(DBusConnectionType type);
        void StartDeviceMonitoring(DBusConnectionType type);
        void StopDeviceMonitoring(DBusConnectionType type);
        PASourceDeviceInfo_t GetCurrentDeviceInfo(std::string device_name, DBusConnectionType type, int *error);
        void UpdateTTPoffsetToPA(DBusConnectionType type, uint32_t src_id, uint64_t TTPOffset);
        void UpdateTTPoffsetToQAHW(DBusConnectionType type, uint32_t src_id, uint64_t TTPOffset);
        void UpdateAutoBtSwitchToAudioManager(DBusConnectionType type);
        void SetBTSrcSinkInputMute();
        std::string GetCurrentSource(DBusConnectionType type);
        uint64_t GetPADelayfromAMSync();
        static int method_pause_bt_source(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);

        std::shared_ptr<Private> priv_;

        static int property_get_available_sources(sd_bus *bus, const char *path,
                                                  const char *interface,
                                                  const char *property,
                                                  sd_bus_message *reply,
                                                  void *userdata,
                                                  sd_bus_error *error);
        static int property_get_selected_source(sd_bus *bus, const char *path,
                                                const char *interface,
                                                const char *property,
                                                sd_bus_message *reply,
                                                void *userdata,
                                                sd_bus_error *error);
        static int method_handler_btswitch_cb(sd_bus_message *m, void *userdata,
                                              sd_bus_error *ret_error);
};

struct UpdateHfpMicMutedStatus {
     bool muted;
};

 struct UpdateHfpSpeakerVolume {
     uint8_t volume;
};

class EventMsg {
    public:
     union EventMsgData {
         struct UpdateHfpMicMutedStatus update_bt_hfp_mic_muted_status;
         struct UpdateHfpSpeakerVolume update_bt_hfp_speaker_volume;

         EventMsgData() {}
         ~EventMsgData() {}
     };

     union EventMsgData data;

     EventMsg();
     ~EventMsg();
};

class BluetoothHandler {
 public:
    BluetoothHandler();
    ~BluetoothHandler();

    int Start();
    void Stop();
    void AddListeners();
    void AddSender();
    void Init();
    void Deinit();

    enum class Event {
         None = 0,
         UpdateHfpMicMutedStatus,
         UpdateHfpSpeakerVolume
    };

    // Method type for Message handlers of QSAP IPC bus
    typedef std::function<void(
        AdkMessage)>
        message_handler;
    void AddMessageListener(adk::msg::AdkMessage::AdkMsgCase message_case,
        BluetoothHandler::message_handler handler);
    bool SendMessageSignal(const AdkMessage& payload);

    // Subscribe and notification methods.
    int RegisterEvent(
        BluetoothHandler::Event event,
        std::function<void(std::shared_ptr<adk::btmanager::EventMsg>)> EventHanlder);
    void UnRegisterEvent(int key);
    void PostEvent(BluetoothHandler::Event, std::shared_ptr<adk::btmanager::EventMsg> event_msg);

    void* GetDBusConnection(DBusConnectionType type);
    void* GetDBusProcessThreadMutex(DBusConnectionType type);
    void* GetDBusThreadContext();

    std::list<std::string> &GetSupportedSources();
    std::string GetCurrentSourceType();
    void SetCurrentSourceType(std::string source_name);

    BtMode GetSplitMode();
    bool GetAutoBtSwitch();
    void UpdateSplitMode(int splitmode_status);
    void InitDeviceInfo();
    void AddSourceDevice(PASourceDeviceInfo_t pa_si);
    void RemoveDeviceInfo(uint32_t device_id);
    void StartDeviceMonitoring(DBusConnectionType type);
    void StopDeviceMonitoring(DBusConnectionType type);
    void RemoveSourceDevice(uint32_t device_id);
    void ResetDeviceInfo();
    void DisplayInfo();
    void UpdateSourceDevice(PASourceDeviceInfo_t pa_si);
    TrackedSourceType IsDeviceTrackable(std::string name);
    void UpdatebluetoothPlayer();
    TrackedSourceType conv_source_type_string_to_enum(std::string source_type);
    void UpdateInitialSinkVolume();
    void CalFinalOffsetAndUpdate(PASourceDeviceInfo_t dev_info);
    void CheckSrcStatusAndUpdateTTP();
    int parse_selected_sinks(sd_bus_message *m, void *userdata, sd_bus_error *error);
    void PlayResumeEvent();
    void SetSourceToBTBasedOnPADevStatus();

    // take input value in milliseconds
    void UpdateRemoteBtLatencyRangeMS(uint32_t sink_delay_ms);
    void UpdateRemoteBtAptxADMode(std::string source_name);

    void UpdateDelayToRemoteSource(uint16_t delay);
    void HandleBtSourceMuteEvent();
    void RemoveDeviceOnSrcSwitch();

    uint64_t GetPADelayfromAM();
    std::string GetCurrentSource();
    void PropagateRemoteBtSinkDelay(uint16_t delay);
    int getSplitA2dpSinkCodec();
    int getSplitA2dpSourceCodec();

#ifdef UNIT_TESTS
    BtControl *GetBtControlObject() {
        return &bt_control_;
    }
#endif

    friend class BluetoothHandlerDBus;

 private:
    struct Private;
    std::unique_ptr<Private> priv_;
    //This flag will be used to switch back the source to BT if playback started
    //from remote device before removing the previous PA BT src device after
    //source swtiched from BT to any other source.
    bool is_dev_removed_after_src_switch_= true;
    time_t time_when_src_switched_;

    void HandleAudioBtControl(const AdkMessage &command);
    void HandleAudioPlayerUpdated(const AdkMessage &command);
    void HandleAudioTrackPlay(const AdkMessage &command);

    void SetupMatchHandlers();
    void AdapterPowerStateChanged(int newState);
    void InitAdapterState();
    void BtDaemonAppeared();
    void UpdateSourceMuteAndCardProfile(uint32_t card, std::string profile,
                                        DBusConnectionType type);
    //Use the below API for getting the source info but not for setting.
    void GetSourceInfo(std::string source_name, InputSourceInfo_ &src_info);
    void UpdateTTPoffset(PASourceDeviceInfo_t device_info, uint64_t TTPOffset);

    // DBus Async callback handlers
    static int adapter_get_power_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int bluez_adapter_properties_changed_cb(sd_bus_message *m,
        void *userdata, sd_bus_error *err);
    static int system_bus_name_owner_changed_cb(sd_bus_message *m,
        void *userdata, sd_bus_error *err);

};

}  // namespace btmanager
}  // namespace adk
#endif  //BTMANAGER_SRC_DEVICE_BLUETOOTHHANDLER_H_
