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

#include "device-bluetooth-handler.h"

#include <poll.h>
#include <sys/eventfd.h>
#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <mutex>
#include <sstream>
#include <future>

#include "adk/message-service/adk-message-service.h"
#include "bt-audio.h"
#include "bt-control.h"
#include "a2dp-split.h"

#define LOGTAG "DEVICE_BLUETOOTHHANDLER "
#define PA_SOURCE_DEVICE_RUNNING  0
#define PA_SOURCE_DEVICE_IDLE     1
#define PA_SOURCE_DEVICE_SUSPNDED 2

#define MAX_DURATION_AFTER_SRC_SWITCH  4.0  //4 sec.
#define MAX_BUFFER_LATENCY  (200 * 1000) //200 milli sec in micro.

const char *const BT_ADAPTER_PROP_CHANGED_MATCH =
    "type='signal',sender='org.bluez',"
    "interface='org.freedesktop.DBus.Properties',"
    "member='PropertiesChanged',"
    "path='/org/bluez/hci0',"
    "arg0='org.bluez.Adapter1'";

const char *const NAME_OWNER_CHANGED_MATCH =
    "type='signal',sender='org.freedesktop.DBus',"
    "path='/org/freedesktop/DBus',"
    "interface='org.freedesktop.DBus',member='NameOwnerChanged'";

using namespace std::placeholders;
using adk::msg::AdkMessage;
using adk::msg::AdkMessageService;

namespace adk {
namespace btmanager {

struct BluetoothHandler::Private {
  explicit Private(adk::btmanager::BluetoothHandler &impl)
      : message_service_("bt_manager"),
        bt_audio_(impl),
        bt_control_(impl),
        bh_dbus_ctx_(&impl) {}

  // Static Configurations
  BtMode bt_mode_;
  bool is_auto_switch_;
  LoopbackMode loopback_mode_;

  /* Database / configuration related */
  std::unique_ptr<adk::config::Config> config_;
  std::list<std::string> config_sources_;
  std::string config_selected_source_;

  /* ADK Message service related */
  AdkMessageService message_service_;

  /* DBUS related */
  BluetoothHandlerDBus bh_dbus_ctx_;

  BtControl bt_control_;
  BtAudio bt_audio_;
  int adapter_pwr_status_ = 0;
  std::map<int, std::pair<BluetoothHandler::Event, std::function<void(std::shared_ptr<adk::btmanager::EventMsg>)>>> event_map_;

  /* lock to control parallel access of source info */
  std::mutex m_mutex_src_info_;

  /* place holders for currently used devices */
  std::map<uint32_t, TrackedSourceType> active_device_ids_;

  /* place holders for input source info */
  std::map<TrackedSourceType, InputSourceInfo> source_info_;

  // This is to check whether PA source device is in running state or not.
  bool is_pa_source_running_ = false;
};

EventMsg::EventMsg() {
}

EventMsg::~EventMsg() = default;

BluetoothHandler::BluetoothHandler() : priv_(new Private(*this)) {}

BluetoothHandler::~BluetoothHandler() {
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);
  /* Clear device information */
  ResetDeviceInfo();

  /* Clear media players */
  for (auto iter = priv_->source_info_.begin();
       iter != priv_->source_info_.end(); iter++) {
    if ((iter->first == TrackedSourceType::BLUETOOTH) &&
        (true == priv_->bt_control_.IsPlayerAvailable())) {
      priv_->bt_control_.PlayerReset();
    }
  }
}

void BluetoothHandler::AddListeners() {
  BluetoothHandler::AddMessageListener(
      AdkMessage::kAudioBtControl,
      std::bind(&BluetoothHandler::HandleAudioBtControl, this, _1));
  BluetoothHandler::AddMessageListener(
      AdkMessage::kAudioPlayerUpdated,
      std::bind(&BluetoothHandler::HandleAudioPlayerUpdated, this, _1));
  BluetoothHandler::AddMessageListener(
      AdkMessage::kAudioTrackPlay,
      std::bind(&BluetoothHandler::HandleAudioTrackPlay, this, _1));
}

void BluetoothHandler::AddSender() {}

void BluetoothHandler::Init() {
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);

  // Perform all the sync call before creating the process thread
  priv_->bt_audio_.Init(std::make_pair(
      static_cast<sd_bus *>(GetDBusConnection(DBusConnectionType::SYSTEM_BUS)),
      static_cast<std::mutex *>(
          GetDBusProcessThreadMutex(DBusConnectionType::SYSTEM_BUS))));
  priv_->bt_control_.Init(std::make_pair(
      static_cast<sd_bus *>(GetDBusConnection(DBusConnectionType::SYSTEM_BUS)),
      static_cast<std::mutex *>(
          GetDBusProcessThreadMutex(DBusConnectionType::SYSTEM_BUS))));

  InitAdapterState();
  SetupMatchHandlers();

  priv_->bt_audio_.SetAsyncSystemd(true);
  priv_->bt_control_.SetAsyncSystemd(true);

  priv_->bh_dbus_ctx_.ProcessDBusRequest();
}

void BluetoothHandler::Deinit() {
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);

  priv_->bt_control_.Deinit();
  priv_->bt_audio_.Deinit();

  priv_->bh_dbus_ctx_.BluetoothHandlerDBusDeInit();
}

void BluetoothHandler::UpdateDelayToRemoteSource(uint16_t delay) {
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);
  priv_->bt_control_.OnDelayUpdate(delay);
}

void BluetoothHandler::HandleBtSourceMuteEvent() {
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);
  priv_->bt_control_.HandleBtSourceMuteEvent();
}

void BluetoothHandler::HandleAudioBtControl(const AdkMessage &command) {
  if (command.audio_bt_control().has_disable_output()) {
    bool disable = command.audio_bt_control().disable_output();
    ADK_LOG_DEBUG("Received BT audio control, disable_output: %d\n", disable);

    priv_->bt_control_.UpdateBtSinkInputMuteStatus(disable);
  }
}

void BluetoothHandler::HandleAudioPlayerUpdated(const AdkMessage &command) {
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);
  if (command.audio_player_updated().has_unique_name()) {
    std::string unique_name = command.audio_player_updated().unique_name();
    priv_->bt_control_.UpdateActivePlayerEvent(unique_name);
  } else {
    ADK_LOG_DEBUG(LOGTAG "%s, unique name is not present", __func__);
  }

  if (command.audio_player_updated().has_player_name()) {
    std::string player_name = command.audio_player_updated().player_name();
    ADK_LOG_DEBUG(LOGTAG "%s, player name is : %s", __func__,
                  player_name.c_str());
  } else {
    ADK_LOG_DEBUG(LOGTAG "%s, player name is not present", __func__);
  }
}

void BluetoothHandler::HandleAudioTrackPlay(const AdkMessage &command) {
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);
  priv_->bt_control_.AudioTrackPlay();
}

void BluetoothHandler::SetupMatchHandlers() {
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);

  int r = sd_bus_add_match(
      static_cast<sd_bus *>(GetDBusConnection(DBusConnectionType::SYSTEM_BUS)),
      NULL, BT_ADAPTER_PROP_CHANGED_MATCH, bluez_adapter_properties_changed_cb,
      this);
  if (r < 0) {
    ADK_LOG_ERROR(LOGTAG "Failed to add bt_properties changed match err: %s",
                  strerror(-r));
  }

  r = sd_bus_add_match(
      static_cast<sd_bus *>(GetDBusConnection(DBusConnectionType::SYSTEM_BUS)),
      NULL, NAME_OWNER_CHANGED_MATCH, system_bus_name_owner_changed_cb, this);
  if (r < 0) {
    ADK_LOG_ERROR(LOGTAG "Failed to add match for NameOwnerChanged\n");
  }
}

void BluetoothHandler::InitAdapterState() {
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);

  int r;
  sd_bus_error error = SD_BUS_ERROR_NULL;
  sd_bus_message *m = NULL;
  // Adpater state
  int powered_status = 0;

  do {
    r = sd_bus_call_method(static_cast<sd_bus *>(GetDBusConnection(
                               DBusConnectionType::SYSTEM_BUS)),
                           BLUEZ_SERVICE, BLUEZ_SERVICE_HCI_PATH,
                           "org.freedesktop.DBus.Properties", "Get", &error, &m,
                           "ss", BLUEZ_ADAPTER1_INTF, "Powered");
    if (r < 0) {
      ADK_LOG_ERROR(LOGTAG
                    "Failed to issue Adapter1.Get(Powered) call "
                    "err msg:%s",
                    error.message);
      break;
    }

    r = sd_bus_message_enter_container(m, 'v', "b");
    if (r < 0) {
      ADK_LOG_ERROR(LOGTAG "Container parsing failed, message:%s",
                    strerror(-r));
      break;
    }

    r = sd_bus_message_read_basic(m, 'b', &powered_status);
    if (r < 0) {
      ADK_LOG_ERROR(LOGTAG "Failed to parse response message:%s", strerror(-r));
      break;
    }

    sd_bus_message_exit_container(m);

    ADK_LOG_INFO(LOGTAG "powered_status %d\n", powered_status);
    AdapterPowerStateChanged(powered_status);
  } while (false);

  if (NULL != m) sd_bus_message_unref(m);
  sd_bus_error_free(&error);
}

void BluetoothHandler::AdapterPowerStateChanged(int newState) {
  ADK_LOG_DEBUG(LOGTAG "%s powered: %d", __func__, newState);

  if (priv_->adapter_pwr_status_ != newState) {
    if (newState) {
      priv_->bt_audio_.HandlePowerOn();
      priv_->bt_control_.HandlePowerOn();
    } else {
      priv_->bt_audio_.HandlePowerOff();
      priv_->bt_control_.HandlePowerOff();
    }
    priv_->adapter_pwr_status_ = newState;
  }
}

void BluetoothHandler::BtDaemonAppeared() {
  // Update the Audio Object based on the Splitmode status
  priv_->bt_audio_.InitSplitMode(false);

  // Update Bt Handlers based on the Power status of Adapter
  int r = sd_bus_call_method_async(
      static_cast<sd_bus *>(GetDBusConnection(DBusConnectionType::SYSTEM_BUS)),
      NULL, BLUEZ_SERVICE, BLUEZ_SERVICE_HCI_PATH,
      "org.freedesktop.DBus.Properties", "Get", adapter_get_power_cb, this,
      "ss", BLUEZ_ADAPTER1_INTF, "Powered");
}

int BluetoothHandler::system_bus_name_owner_changed_cb(sd_bus_message *m,
                                                       void *userdata,
                                                       sd_bus_error *err) {
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);
  BluetoothHandler *btHandler = static_cast<BluetoothHandler *>(userdata);

  const char *name, *old_name, *new_name;
  int ret = sd_bus_message_read(m, "sss", &name, &old_name, &new_name);

  ADK_LOG_DEBUG(LOGTAG "name: %s old_name: %s new: %s\n", name, old_name,
                new_name);

  std::string bluez_name(name);
  if (bluez_name.compare("org.bluez") == 0) {
    if (strlen(old_name)) {
      ADK_LOG_INFO(LOGTAG "BT Daemon Exited %s\n", old_name);
      // Cleanup the Control and Data handlers
    }
    if (strlen(new_name)) {
      ADK_LOG_INFO(LOGTAG "BT Daemon Available %s\n", new_name);
      // Initialize the control and Data handlers if not already available
      std::thread th(&BluetoothHandler::BtDaemonAppeared, btHandler);
      th.detach();
    }
  }
  return 0;
}

int BluetoothHandler::adapter_get_power_cb(sd_bus_message *m, void *userdata,
                                           sd_bus_error *ret_error) {
  const sd_bus_error *e;
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);
  BluetoothHandler *btHandler = static_cast<BluetoothHandler *>(userdata);

  e = sd_bus_message_get_error(m);
  if (e) {
    ADK_LOG_ERROR(LOGTAG "Power Status  async get failed %d : %s\n",
                  sd_bus_error_get_errno(e), e->message);
    return -1;
  }

  do {
    int r;
    int powered = 0;

    r = sd_bus_message_enter_container(m, 'v', "b");
    if (r < 0) {
      ADK_LOG_ERROR(LOGTAG "Container parsing failed, message:%s\n",
                    strerror(-r));
      break;
    }

    r = sd_bus_message_read_basic(m, 'b', &powered);
    if (r < 0) {
      ADK_LOG_ERROR(LOGTAG "Failed to parse response message:%s\n",
                    strerror(-r));
      break;
    }

    ADK_LOG_INFO(LOGTAG "Adapter Powered: %d\n", powered);
    r = sd_bus_message_exit_container(m);

    btHandler->AdapterPowerStateChanged(powered);
  } while (0);

  return 0;
}

TrackedSourceType BluetoothHandler::IsDeviceTrackable(std::string name) {
  TrackedSourceType ret = TrackedSourceType::UNKNOWN;
  if (((name.find("bluez_source") != std::string::npos) &&
       (name.find("monitor") == std::string::npos)) ||
      (name.find("regular-bta2dp") != std::string::npos)) {
    ret = TrackedSourceType::BLUETOOTH;
  }
  return ret;
}

int BluetoothHandler::bluez_adapter_properties_changed_cb(sd_bus_message *m,
                                                          void *userdata,
                                                          sd_bus_error *err) {
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);

  BluetoothHandler *btHandler = static_cast<BluetoothHandler *>(userdata);

  do {
    int r;
    const char *contents = NULL;
    char type;

    r = sd_bus_message_read_basic(m, 's', &contents);
    if (r < 0) {
      ADK_LOG_ERROR(LOGTAG "container parsing err: %s\n", strerror(-r));
      break;
    }

    r = sd_bus_message_peek_type(m, &type, &contents);
    if (type != SD_BUS_TYPE_ARRAY) {
      ADK_LOG_ERROR(LOGTAG "container parsing err: Invalid Type %c", type);
      break;
    }
    r = sd_bus_message_enter_container(m, type, contents);
    if (r < 0) {
      ADK_LOG_ERROR(LOGTAG "container parsing err: %s\n", strerror(-r));
      break;
    }

    for (;;) {
      r = sd_bus_message_peek_type(m, &type, &contents);
      if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "parsing err: %s\n", strerror(-r));
        break;
      }

      if (r == 0) break;

      r = sd_bus_message_enter_container(m, type, contents);
      if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "parsing err: %s\n", strerror(-r));
        break;
      }

      r = sd_bus_message_read_basic(m, 's', &contents);
      if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "error parsing property name err: %s",
                      strerror(-r));
        break;
      }

      std::string prop_name(contents);

      if (prop_name.compare("Powered") == 0) {
        int powered = 0;

        r = sd_bus_message_enter_container(m, 'v', "b");

        if (r < 0) {
          ADK_LOG_ERROR(LOGTAG "container parsing err: %s\n", strerror(-r));
          break;
        }

        r = sd_bus_message_read_basic(m, 'b', &powered);

        if (r < 0) {
          ADK_LOG_ERROR(LOGTAG
                        "error parsing Adapter1 property Powered "
                        "err: %s",
                        strerror(-r));
          break;
        }

        ADK_LOG_INFO(LOGTAG "org.bluez.Adapter1 Powered state : %d", powered);

        btHandler->AdapterPowerStateChanged(powered);

        r = sd_bus_message_exit_container(m);
        break;
      } else {
        /// Skip Processing of the rest of the containers data of variant type
        r = sd_bus_message_skip(m, "v");
      }

      r = sd_bus_message_exit_container(m);
    }

    r = sd_bus_message_exit_container(m);
  } while (0);

  return 0;
}

TrackedSourceType BluetoothHandler::conv_source_type_string_to_enum(
    std::string source_type) {
  TrackedSourceType ret = TrackedSourceType::UNKNOWN;

  if (source_type == "none") {
    ret = TrackedSourceType::NONE;
  } else if (source_type == "bluetooth") {
    ret = TrackedSourceType::BLUETOOTH;
  } else {
    ret = TrackedSourceType::UNKNOWN;
    ADK_LOG_ERROR("Unknown source type %s\n", source_type.c_str());
  }
  return ret;
}

void BluetoothHandler::UpdateInitialSinkVolume()
{
  priv_->bt_control_.UpdatePASinkVolume();
}

void BluetoothHandler::PlayResumeEvent()
{
  //send BT source sink input unmute request
  std::thread unmute_th(&BluetoothHandlerDBus::SetBTSrcSinkInputMute, &priv_->bh_dbus_ctx_);
  unmute_th.detach();
}

void BluetoothHandler::SetSourceToBTBasedOnPADevStatus()
{
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);

  //Get current time and check the time elapse from the time when source switched.
  float duration = difftime(time(NULL),time_when_src_switched_);

  if((is_dev_removed_after_src_switch_ == false) &&
     (duration <= MAX_DURATION_AFTER_SRC_SWITCH)) {
    if (priv_->config_selected_source_ != "bluetooth" &&
        priv_->is_auto_switch_) {
      std::mutex *bus_mutex =
        static_cast<std::mutex *>(GetDBusProcessThreadMutex(DBusConnectionType::SESSION_BUS));
      std::lock_guard<std::mutex> bus_lock(*bus_mutex);
      priv_->bh_dbus_ctx_.SetCurrentSourceToBt(DBusConnectionType::SESSION_BUS);
    }

    std::unique_lock<std::mutex> lock(priv_->m_mutex_src_info_);
    std::string source_name = "bluetooth";
    TrackedSourceType type = conv_source_type_string_to_enum(source_name);
    auto iter = priv_->source_info_.find(type);
    if (iter == priv_->source_info_.end()) {
      ADK_LOG_ERROR("No source info for %s source type\n", source_name.c_str());
      return;
    }

    if ((priv_->config_selected_source_ == "bluetooth") && 
        (!iter->second.is_player_running_)) {
        iter->second.is_player_running_ =
               priv_->bt_control_.SetSource(iter->second.dev_info_);
        if (iter->second.is_player_running_) {
          ADK_LOG_DEBUG("%s SetSource successful\n", __func__);
       } else {
          ADK_LOG_DEBUG("%s SetSource failed\n", __func__);
        }
    }
  }
}

void BluetoothHandler::CheckSrcStatusAndUpdateTTP()
{
  InputSourceInfo_ src_info;
  GetSourceInfo("bluetooth", src_info);
  PASourceDeviceInfo_t dev_info = src_info.dev_info_.device_info;

  if((dev_info.state_ == PA_SOURCE_DEVICE_RUNNING) && (priv_->bt_mode_ == BtMode::SPLIT))
  {
    //calculate final TTPoffset and send to PulseAudio.
    CalFinalOffsetAndUpdate(dev_info);
  }
  else {
    ADK_LOG_ERROR(LOGTAG "%s, device is not in running state \n", __func__);
  }
}

void BluetoothHandler::CalFinalOffsetAndUpdate(PASourceDeviceInfo_t dev_info)
{
  ADK_LOG_DEBUG(LOGTAG "%s, offset: %"PRIu64, __func__, priv_->bt_control_.local_ttpoffset);

  //Calculate TTPoffset
  uint64_t final_ttpOffset = MAX_BUFFER_LATENCY + priv_->bt_control_.local_ttpoffset;

  ADK_LOG_DEBUG(LOGTAG "%s update TTPoffset: %"PRIu64, __func__, final_ttpOffset);

  //Update TTP offset.
  UpdateTTPoffset(dev_info, final_ttpOffset);

  // converting value to milliseconds before passing
   UpdateRemoteBtLatencyRangeMS(priv_->bt_control_.local_ttpoffset/1000);
}

void BluetoothHandler::GetSourceInfo(std::string source_name, InputSourceInfo_ &src_info) {
  ADK_LOG_DEBUG("%s ENTRY:", __func__);
  std::unique_lock<std::mutex> lock(priv_->m_mutex_src_info_);

  TrackedSourceType type = conv_source_type_string_to_enum(source_name);
  auto iter = priv_->source_info_.find(type);
  if (iter == priv_->source_info_.end()) {
    return;
  }

  src_info = iter->second;

  return;
}

void BluetoothHandler::UpdateTTPoffset(PASourceDeviceInfo_t device_info, uint64_t TTPOffset)
{
  ADK_LOG_DEBUG("%s ENTRY:", __func__);
  if (priv_->bt_mode_ == BtMode::SPLIT)
  {
    // Dont UpdateTTPoffsetToQAHW when codec is aptx-ad
    // In case of aptx-ad remote src will add ttp-offset to timestamps
    if (priv_->bt_audio_.getSplitA2dpSinkCodec() != A2dpCodec::APTX_AD)
      priv_->bh_dbus_ctx_.UpdateTTPoffsetToQAHW(DBusConnectionType::PA_ADDRESS_BUS, device_info.id_, TTPOffset);
  }
  else if(priv_->bt_mode_ == BtMode::NON_SPLIT)
  {
    priv_->bh_dbus_ctx_.UpdateTTPoffsetToPA(DBusConnectionType::PA_ADDRESS_BUS, device_info.owner_module_, TTPOffset);
  }
}

int BluetoothHandler::parse_selected_sinks(sd_bus_message *m, void *userdata, sd_bus_error *error)
{
  return priv_->bt_control_.get_selected_sinks(m, userdata, error);
}

void BluetoothHandler::UpdatebluetoothPlayer() {
  std::unique_lock<std::mutex> lock(priv_->m_mutex_src_info_);

  //Reset flag when new BT device added or
  //current source changed to BT from other source.
  priv_->is_pa_source_running_ = false;

  std::string source_name = "bluetooth";
  TrackedSourceType type = conv_source_type_string_to_enum(source_name);
  auto iter = priv_->source_info_.find(type);
  if (iter == priv_->source_info_.end()) {
    ADK_LOG_ERROR("No source info for %s source type\n", source_name.c_str());
    return;
  }

  if (!iter->second.is_dev_available_) {
    ADK_LOG_ERROR("No device available for %s source type\n",
                  source_name.c_str());
    return;
  }

  if (false == priv_->bt_control_.IsPlayerAvailable()) {
    ADK_LOG_ERROR("No player available for %s source type\n",
                  source_name.c_str());
    return;
  }

  ADK_LOG_DEBUG("Start playback for %s with device name %s %d\n",
                source_name.c_str(),
                iter->second.dev_info_.device_info.name_.c_str(),
                iter->second.dev_info_.device_info.id_);
  // update delay to remote source
  UpdateDelayToRemoteSource(200);
  iter->second.is_player_running_ =
      priv_->bt_control_.SetSource(iter->second.dev_info_);
  if (iter->second.is_player_running_) {
    ADK_LOG_DEBUG("%s SetSource successful\n", __func__);

    if(priv_->bt_mode_ == BtMode::NON_SPLIT)
    {
        //update TTPoffset to pulse Audio for non-split mode.
        CalFinalOffsetAndUpdate(iter->second.dev_info_.device_info);
    }
  } else {
    ADK_LOG_DEBUG("%s SetSource failed\n", __func__);
  }

}

void BluetoothHandler::AddSourceDevice(PASourceDeviceInfo_t pa_si) {
  /* check if device is supported or not */
  TrackedSourceType type = IsDeviceTrackable(pa_si.name_);
  if (type == TrackedSourceType::UNKNOWN) {
    ADK_LOG_ERROR("%s %s-%d is not trackable\n", __func__, pa_si.name_.c_str(),
                  pa_si.id_);
    return;
  }

  std::unique_lock<std::mutex> lock(priv_->m_mutex_src_info_);
  auto iter = priv_->source_info_.find(type);
  if (iter == priv_->source_info_.end()) {
    ADK_LOG_ERROR("%s source type not found for %s - %d\n", __func__,
                  pa_si.name_.c_str(), pa_si.id_);
    return;
  }

  /* Update device information as per latest add request */
  if (iter->second.is_dev_available_) {
    ADK_LOG_DEBUG(
        "for source type %s, got new device %s - %d, current %s - %d\n",
        iter->second.name_.c_str(), pa_si.name_.c_str(), pa_si.id_,
        iter->second.dev_info_.device_info.name_.c_str(),
        iter->second.dev_info_.device_info.id_);
    RemoveDeviceInfo(iter->second.dev_info_.device_info.id_);
  }

  /* update device details for given source type */
  iter->second.dev_info_.device_info = pa_si;
  iter->second.is_dev_available_ = true;
  priv_->active_device_ids_.emplace(pa_si.id_, type);
  ADK_LOG_DEBUG("%s successfully added new device %s - %d to %s type\n",
                __func__, pa_si.name_.c_str(), pa_si.id_,
                iter->second.name_.c_str());
  lock.unlock();  //release lock.

  if (type == TrackedSourceType::BLUETOOTH) {
    /* if current source is not bluetooth, but auto switch is enabled */
    /* Update Audio manager with current source as 'bluetooth' */
    if (priv_->config_selected_source_ != "bluetooth" &&
        priv_->is_auto_switch_) {
      priv_->bh_dbus_ctx_.SetCurrentSourceToBt(DBusConnectionType::SESSION_BUS);
    }

    /* if current source is bluetooth, then update bluetooth playback */
    if (priv_->config_selected_source_ == "bluetooth") {
      UpdatebluetoothPlayer();
    }
  }

  /* if current source is not bluetooth && auto switch is not enabled, then no
   * work */
  return;
}

void BluetoothHandler::InitDeviceInfo() {
  priv_->config_selected_source_ =
      priv_->bh_dbus_ctx_.GetCurrentSource(DBusConnectionType::SESSION_BUS);
  // Fill-in device information , if available, for every input type
  std::map<std::string, uint32_t> devices_list =
      priv_->bh_dbus_ctx_.GetCurrentDevicesList(
          DBusConnectionType::SESSION_BUS);
  for (auto it = devices_list.begin(); it != devices_list.end(); it++) {
    /* check if device is supported or not */
    TrackedSourceType type = IsDeviceTrackable(it->first);
    if (type == TrackedSourceType::UNKNOWN) {
      continue;
    }
    ADK_LOG_DEBUG("For source type %d, found device %s with ID %d\n", type,
                  it->first.c_str(), it->second);

    /* Get device information */
    int r;
    PASourceDeviceInfo_t dev_info = priv_->bh_dbus_ctx_.GetCurrentDeviceInfo(
        it->first, DBusConnectionType::SESSION_BUS, &r);
    if (r < 0) {
      ADK_LOG_ERROR("Error while retrieving device info for %s\n",
                    it->first.c_str());
    } else {
      /* Fill-in device information */
      AddSourceDevice(dev_info);
    }
  }
  return;
}

void displaySourceDeviceInfo(PASourceDeviceInfo_t si) {
  ADK_LOG_DEBUG("Device details:\n");
  ADK_LOG_DEBUG("Name %s\n", si.name_.c_str());
  ADK_LOG_DEBUG("ID %d\n", si.id_);
  ADK_LOG_DEBUG("SampleSpec : Format %s\n", si.sample_spec_.format_.c_str());
  ADK_LOG_DEBUG("SampleSpec : Rate %d\n", si.sample_spec_.rate_);
  ADK_LOG_DEBUG("SampleSpec : Channels %d\n", si.sample_spec_.channels_);
  ADK_LOG_DEBUG("Supporting Encoding :\n");
  ADK_LOG_DEBUG("Supporting Format :\n");
  for (int i = 0; i < si.supported_formats_.size(); i++) {
    ADK_LOG_DEBUG("Encoding format %s\n", (si.supported_formats_[i].encoding_format_).c_str());
    ADK_LOG_DEBUG("Format prop list %s\n",
                si.supported_formats_[i].format_proplist_.c_str());
  }
  ADK_LOG_DEBUG("Channels %d\n", si.channels_);
  ADK_LOG_DEBUG("Channel map :\n");
  for (int i = 0; i < si.channel_map_.size(); i++) {
    ADK_LOG_DEBUG("%s\n", (si.channel_map_[i]).c_str());
  }
  ADK_LOG_DEBUG("BufferSize : %" PRIu64, si.buffer_size_);
}

void displayInputSourceInfo(InputSourceInfo *si, BtControl &bt_control_) {
  ADK_LOG_DEBUG("InputSourceInfo details:\n");
  ADK_LOG_DEBUG("Name %s\n", si->name_.c_str());
  ADK_LOG_DEBUG("Type %d\n", si->type_);
  ADK_LOG_DEBUG("is_dev_available_ %d\n", si->is_dev_available_);
  displaySourceDeviceInfo(si->dev_info_.device_info);
  if ((si->type_ == TrackedSourceType::BLUETOOTH) &&
      (true == bt_control_.IsPlayerAvailable())) {
    ADK_LOG_DEBUG("Media player is successfully initialized\n");
  } else {
    ADK_LOG_DEBUG("Media player is NOT initialized\n");
  }
}

void BluetoothHandler::DisplayInfo() {
  // Display current snap shot of variables
  ADK_LOG_DEBUG("Input source types:\n");
  for (auto it = priv_->config_sources_.begin();
       it != priv_->config_sources_.end(); it++) {
    ADK_LOG_DEBUG("%s\n", (*it).c_str());
  }
  ADK_LOG_DEBUG("User selection: %s\n", priv_->config_selected_source_.c_str());
  ADK_LOG_DEBUG("Current source device info:\n");
  for (auto iter1 = priv_->source_info_.begin();
       iter1 != priv_->source_info_.end(); iter1++) {
    displayInputSourceInfo(&(iter1->second), priv_->bt_control_);
  }
}


int BluetoothHandler::Start() {
  // Check for source information from DB
  priv_->config_ = adk::config::Config::Create(CONFIG_FILENAME);
  adk::MediaPlayer::StreamType PlayerType = adk::MediaPlayer::StreamType::Music;
  if (priv_->config_ == nullptr) {
      ADK_LOG_ERROR("Unable to load DB file %s, retrying\n", CONFIG_FILENAME);

      for (int i=0; i<10; i++) {
          priv_->config_ = adk::config::Config::Create(CONFIG_FILENAME);
          if (priv_->config_ == nullptr) {
              std::this_thread::sleep_for(std::chrono::milliseconds(20));
          } else {
              ADK_LOG_INFO("able to load DB file %s\n", CONFIG_FILENAME);
              break;
          }
      }
  }

  if (priv_->config_ == nullptr) {
    ADK_LOG_ERROR("Unable to load DB file %s even after retrying\n", CONFIG_FILENAME);

    priv_->loopback_mode_ = LoopbackMode::ARM;
    ADK_LOG_INFO("default loopback mode - %d\n", priv_->loopback_mode_);

    priv_->config_sources_.push_back("none");
    priv_->config_sources_.push_back(kSrcBluetooth);

    priv_->config_selected_source_ = "none";

    priv_->is_auto_switch_ = true;
  } else {

    // Get loopback mode from DB and updtae player type.
    int mode;
    if (priv_->config_->Read(&mode, kLoopbackMode)) {
      priv_->loopback_mode_ = static_cast<LoopbackMode>(mode);
      ADK_LOG_INFO("Loaded loopback mode from DB as %d\n", priv_->loopback_mode_);
      if (priv_->loopback_mode_ == LoopbackMode::DSP) {
        PlayerType = adk::MediaPlayer::StreamType::ControlOnly;
      }
    } else {
      priv_->loopback_mode_ = LoopbackMode::ARM;
      ADK_LOG_ERROR("Unable to read loopback mode from DB, default - %d\n",
                    priv_->loopback_mode_);
    }

    // Get supported sources from DB as per OEM configuration
    int tmp;
    if (priv_->config_->Read(&tmp, kSourceListCount)) {
      priv_->config_sources_.clear();
      for (int i = 0; i < tmp; i++) {
        std::string source_name;
        bool is_enabled = false;
        priv_->config_->Read(&source_name, i, kSourceList, kSourceName);
        priv_->config_->Read(&is_enabled, i, kSourceList, kSourceValue);
        ADK_LOG_INFO("Source type %s is %s in DB\n", source_name.c_str(),
                     (is_enabled) ? "enabled" : "not enabled");
        priv_->config_sources_.push_back(source_name);
      }
    } else {
      ADK_LOG_ERROR("Unable to load list of sources from DB\n");
      priv_->config_sources_.push_back("none");
      priv_->config_sources_.push_back(kSrcBluetooth);

      priv_->config_selected_source_ = "none";
    }

    // Bt auto switch is enabled or disabled.
    if (priv_->config_->Read(&(priv_->is_auto_switch_), kAutoBtSwitch)) {
      ADK_LOG_INFO("Auto Bt Switch is %s\n",
                   (priv_->is_auto_switch_ ? "enabled" : "disabled"));
    } else {
      ADK_LOG_INFO("Unable to load auto switch value from database\n");
      priv_->is_auto_switch_ = true;
    }
  }

  /* filter which of configured sources are actually / currently supported */
  priv_->source_info_.clear();
  for (auto it = priv_->config_sources_.begin();
       it != priv_->config_sources_.end(); it++) {
    TrackedSourceType type = conv_source_type_string_to_enum(*it);
    if (type != TrackedSourceType::UNKNOWN) {
      InputSourceInfo temp;
      temp.type_ = type;
      temp.name_ = *it;
      temp.is_dev_available_ = false;
      temp.is_player_running_ = false;
      priv_->bt_control_.initializeSourceInfo(PlayerType, type, *it);
      priv_->source_info_.emplace(type, temp);
    }
  }

  // Check for valid source info.
  if (priv_->source_info_.size() == 0) {
    ADK_LOG_ERROR("BT source is not supported by this service\n");
  }

  // Bt split is not enabled
  priv_->bt_mode_ = BtMode::NON_SPLIT;

  /* Initialize DBUS connections */
  priv_->bh_dbus_ctx_.BluetoothHandlerDBusInit();

  // Check if audio manager is already active
  if (priv_->bh_dbus_ctx_.IsAudioManagerAvailable(
          DBusConnectionType::SESSION_BUS)) {
    InitDeviceInfo();
  }

  // Start device monitoring
  priv_->bh_dbus_ctx_.StartDeviceMonitoring(DBusConnectionType::SESSION_BUS);

  // Display initialized data
  DisplayInfo();

  /* Initialize adk message service */
  priv_->message_service_.Initialise();

  Init();
  AddListeners();
  AddSender();

  //update Auto Bt switch value to Audio manager
  priv_->bh_dbus_ctx_.UpdateAutoBtSwitchToAudioManager(DBusConnectionType::SESSION_BUS);
  return 0;
}

void BluetoothHandler::UpdateSourceMuteAndCardProfile(uint32_t card,
                                                      std::string profile,
                                                      DBusConnectionType type) {
  // Send pause request to BT source and card profile to off.
  HandleBtSourceMuteEvent();
  priv_->bh_dbus_ctx_.SetCardProfileByIndex(card, profile, type);
}

void BluetoothHandler::SetCurrentSourceType(std::string source_name) {

  // Check if same name is set again
  if (priv_->config_selected_source_ == source_name) {
    ADK_LOG_ERROR("Trying to set same input name %s", source_name.c_str());
    return;
  }

  UpdateRemoteBtAptxADMode(source_name);

  // Check if new source type is a proper one
  bool is_selected_source_valid = false;
  for (auto it = priv_->config_sources_.begin();
       it != priv_->config_sources_.end(); it++) {
    if (*it == source_name) {
      is_selected_source_valid = true;
      break;
    }
  }
  if (!is_selected_source_valid) {
    ADK_LOG_ERROR("Unsupported source type %s", source_name.c_str());
    return;
  }

  /* Update global input type */
  ADK_LOG_DEBUG("Update input type %s -> %s\n",
                priv_->config_selected_source_.c_str(), source_name.c_str());
  priv_->config_selected_source_ = source_name;

  /* if none, then stop current player, if any */
  if (source_name == "none") {
    for (auto it = priv_->source_info_.begin(); it != priv_->source_info_.end();
         it++) {
      if (it->second.is_player_running_) {
        priv_->bt_control_.DeviceRemoved();
        it->second.is_player_running_ = false;
        ADK_LOG_DEBUG("Stopped media player instance for %s type\n",
                      it->second.name_.c_str());
      }
    }
  }

  /* if bluetooth, then update bluetooth playback, if any */
  if (source_name == "bluetooth") {
    UpdatebluetoothPlayer();
  }

  return;
}

void BluetoothHandler::UpdateSourceDevice(PASourceDeviceInfo_t pa_si) {
  std::unique_lock<std::mutex> lock(priv_->m_mutex_src_info_);

  /* check if update for given id is really required */
  auto iter = priv_->active_device_ids_.find(pa_si.id_);
  if (iter == priv_->active_device_ids_.end()) {
    return;
  }

  ADK_LOG_DEBUG("Update device indication %s with ID %d\n", pa_si.name_.c_str(),
                pa_si.id_);

  /* update device information */
  auto source_info = priv_->source_info_.find(iter->second);
  // source_info->second.active_dev_info_ = pa_si;
  source_info->second.dev_info_.device_info = pa_si;

  if (source_info->second.dev_info_.device_info.state_ == PA_SOURCE_DEVICE_RUNNING)
  {
    //Whenever we added device for first time, getting PASourceDeviceAdded and PASourceDeviceUpdated
    //at a time with source suspended state. For PASourceDeviceAdded, creating pipeline and
    //for PASourceDeviceUpdated, sending pause to BT daemon and card profile index to "off".
    //So that added device, getting removed immediately. To avoid this and to make sure
    //to send "off" to card profile and pause only after device coming out from running state to suspend.
    priv_->is_pa_source_running_ = true;

    //calculate final TTPoffset and send to PulseAudio in split mode only.
    if (priv_->bt_mode_ == BtMode::SPLIT){
        CalFinalOffsetAndUpdate(pa_si);
    }
  }

  // check if the state of bt source is suspend
  if ((source_info->second.dev_info_.device_info.state_ == PA_SOURCE_DEVICE_SUSPNDED)
       && (priv_->is_pa_source_running_)) {
    UpdateSourceMuteAndCardProfile(
        source_info->second.dev_info_.device_info.card_, "off",
        DBusConnectionType::SESSION_BUS);
    priv_->is_pa_source_running_ = false;
  }

  /* Handle mediaplayer control */
  if (!source_info->second.is_player_running_) {
    ADK_LOG_DEBUG("Updated %s device info, but no player running for %s type\n",
                  pa_si.name_.c_str(), source_info->second.name_.c_str());
    return;
  }

  source_info->second.is_player_running_ =
      priv_->bt_control_.SetSource(source_info->second.dev_info_);
  if (source_info->second.is_player_running_) {
    ADK_LOG_DEBUG("SetSource successful for %s with ID %d\n",
                  pa_si.name_.c_str(), pa_si.id_);
  } else {
    ADK_LOG_ERROR("SetSource failed for %s with ID %d\n", pa_si.name_.c_str(),
                  pa_si.id_);
  }

  return;
}

void BluetoothHandler::RemoveDeviceOnSrcSwitch()
{
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);
  std::unique_lock<std::mutex> lock(priv_->m_mutex_src_info_);
  auto iter = priv_->source_info_.find(TrackedSourceType::BLUETOOTH);
  if (iter == priv_->source_info_.end()) {
    ADK_LOG_ERROR("%s source type not found \n", __func__);
    return;
  }

  // Remove device
  if (iter->second.is_player_running_) {
    priv_->bt_control_.DeviceRemoved();
    iter->second.is_player_running_ = false;
    ADK_LOG_DEBUG("%s Stopped media player instance for %s type\n",
                  __func__, iter->second.name_.c_str());
    //This flag will set to true after removing PA BT src device.
    is_dev_removed_after_src_switch_ = false;
    time(&time_when_src_switched_);
  }
}

void BluetoothHandler::RemoveDeviceInfo(uint32_t device_id) {
  /* check if update for given id is really required */
  auto iter = priv_->active_device_ids_.find(device_id);
  if (iter == priv_->active_device_ids_.end()) {
    return;
  }
  ADK_LOG_DEBUG("Remove device indication for ID %d\n", device_id);

  /* update device information */
  auto source_info = priv_->source_info_.find(iter->second);
  source_info->second.is_dev_available_ = false;
  priv_->active_device_ids_.erase(device_id);
  //Removed PA BT src device. set flag to true.
  is_dev_removed_after_src_switch_ = true;

  /* Handle mediaplayer control */
  if (!source_info->second.is_player_running_) {
    ADK_LOG_DEBUG("Removed %d device, but no player running for %s type\n",
                  device_id, source_info->second.name_.c_str());
    return;
  }

  priv_->bt_control_.DeviceRemoved();
  source_info->second.is_player_running_ = false;
  ADK_LOG_DEBUG("Stopped media player instance for %s type\n",
                source_info->second.name_.c_str());

  return;
}

void BluetoothHandler::RemoveSourceDevice(uint32_t device_id) {
  std::unique_lock<std::mutex> lock(priv_->m_mutex_src_info_);
  RemoveDeviceInfo(device_id);

  return;
}

void BluetoothHandler::ResetDeviceInfo() {
  // reset device information of possible source types
  std::map<uint32_t, TrackedSourceType> temp = priv_->active_device_ids_;
  for (auto iter = temp.begin(); iter != temp.end(); iter++) {
    RemoveSourceDevice(iter->first);
  }
  return;
}

void BluetoothHandler::PropagateRemoteBtSinkDelay(uint16_t delay) {
  priv_->bt_control_.PropagateRemoteBtSinkDelay(delay);
}

uint64_t BluetoothHandler::GetPADelayfromAM() {
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);
  uint64_t snk_graph_delay = priv_->bh_dbus_ctx_.GetPADelayfromAMSync();
  ADK_LOG_INFO("snk_graph_delay %d\n", snk_graph_delay);
  return snk_graph_delay;
}

std::string BluetoothHandler::GetCurrentSource() {
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);
  return priv_->bh_dbus_ctx_.GetCurrentSource(DBusConnectionType::SESSION_BUS);
}

void BluetoothHandler::UpdateRemoteBtLatencyRangeMS(uint32_t sink_delay_ms) {
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);
  ADK_LOG_INFO(LOGTAG "LatencyRange Update is %d : ", sink_delay_ms);
  priv_->bt_audio_.onAptxAdRangeUpdate(sink_delay_ms);
  return;
}

// mode { High_Quality = 0,  Low_Latency = 1, }
void BluetoothHandler::UpdateRemoteBtAptxADMode(std::string source_name) {
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);
  uint8_t mode = AptxADMode::High_Quality;
  if (source_name == "hdmi-in")
    mode = AptxADMode::Low_Latency;
  ADK_LOG_INFO(LOGTAG "AptxADMode Update for source %s is %d", source_name.c_str(),
               mode);
  priv_->bt_audio_.onAptxAdModeUpdate(mode);
  return;
}

void BluetoothHandler::Stop() { Deinit(); }

void *BluetoothHandler::GetDBusConnection(DBusConnectionType type) {
  return priv_->bh_dbus_ctx_.GetDBusConnection(type);
}

void *BluetoothHandler::GetDBusThreadContext() {
  return priv_->bh_dbus_ctx_.GetDBusThreadContext();
}

void *BluetoothHandler::GetDBusProcessThreadMutex(DBusConnectionType type) {
  return priv_->bh_dbus_ctx_.GetDBusProcessThreadMutex(type);
}

BtMode BluetoothHandler::GetSplitMode() { return priv_->bt_mode_; }

bool BluetoothHandler::GetAutoBtSwitch() { return priv_->is_auto_switch_; }

std::list<std::string> &BluetoothHandler::GetSupportedSources() {
    return priv_->config_sources_;
}

std::string BluetoothHandler::GetCurrentSourceType() {
    return priv_->config_selected_source_;
}

void BluetoothHandler::UpdateSplitMode(int splitmode_status) {
  priv_->bt_mode_ = splitmode_status ? BtMode::SPLIT : BtMode::NON_SPLIT;

  // call UpdateSplitMode method of audio-manager
  priv_->bh_dbus_ctx_.UpdateSplitModeToAudioManager(
      DBusConnectionType::SESSION_BUS);
}

int BluetoothHandler::RegisterEvent(
    BluetoothHandler::Event event,
    std::function<void(std::shared_ptr<adk::btmanager::EventMsg>)> EventHanlder) {
  int key;

  if (priv_->event_map_.size() == 0)
    key = priv_->event_map_.size();
  else
    key = (priv_->event_map_.rbegin())->first + 1;

  priv_->event_map_[key].first = event;
  priv_->event_map_[key].second = EventHanlder;

  return key;
}

void BluetoothHandler::UnRegisterEvent(int key) {
     if (!priv_->event_map_.empty()) {
         for (auto it = priv_->event_map_.begin(); it != priv_->event_map_.end(); ++it) {
             if (it->first == key) {
                 priv_->event_map_.erase(it);
                 break;
             }
         }
     } else {
         ADK_LOG_ERROR("Event is not Registered\n");
     }
}

void BluetoothHandler::PostEvent(
    BluetoothHandler::Event event,
    std::shared_ptr<adk::btmanager::EventMsg> event_msg) {
  for (auto it = priv_->event_map_.begin(); it != priv_->event_map_.end();
       ++it) {
    if ((it->second).first == event) {
      std::async(std::launch::async, (it->second).second, event_msg);
    }
  }
}

void BluetoothHandler::AddMessageListener(
    adk::msg::AdkMessage::AdkMsgCase message_case,
    BluetoothHandler::message_handler handler) {
  auto it = adk::msg::msg_name_to_oneof_id.begin();
  for (; it != adk::msg::msg_name_to_oneof_id.end(); it++) {
    if (it->second == message_case) break;
  }
  if (it == adk::msg::msg_name_to_oneof_id.end()) {
    ADK_LOG_ERROR("Not able to find Message Case provided %d\n", message_case);
    return;
  }

  priv_->message_service_.Subscribe(
      message_case, [handler](AdkMessage &command) {
        ADK_LOG_DEBUG("AdkMessage (audio) has been received with argument: %s",
                      command.DebugString().c_str());
        (handler)(command);
      });
}

bool BluetoothHandler::SendMessageSignal(const AdkMessage &payload) {
  ADK_LOG_DEBUG("BluetoothHandler send AdkMessageSignal with arguments %s",
                payload.DebugString().c_str());
  return priv_->message_service_.Send(payload);
}

int BluetoothHandler::getSplitA2dpSinkCodec() {
  return priv_->bt_audio_.getSplitA2dpSinkCodec();
}

int BluetoothHandler::getSplitA2dpSourceCodec() {
  return priv_->bt_audio_.getSplitA2dpSourceCodec();
}
}  // namespace btmanager
}  // namespace adk
