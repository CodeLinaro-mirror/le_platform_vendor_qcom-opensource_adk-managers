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

#define LOGTAG "DEVICE_BLUETOOTHHANDLER "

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
  bool is_enabled_;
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
};

EventMsg::EventMsg() {
}

EventMsg::~EventMsg() = default;

BluetoothHandler::BluetoothHandler() : priv_(new Private(*this)) {}

BluetoothHandler::~BluetoothHandler() { ADK_LOG_DEBUG(LOGTAG "%s", __func__); }

void BluetoothHandler::AddListeners() {
  BluetoothHandler::AddMessageListener(
      AdkMessage::kAudioBtControl,
      std::bind(&BluetoothHandler::HandleAudioBtControl, this, _1));
  BluetoothHandler::AddMessageListener(
      AdkMessage::kAudioPlayerUpdated,
      std::bind(&BluetoothHandler::HandleAudioPlayerUpdated, this, _1));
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

int BluetoothHandler::Start() {
  // Check for source information from DB
  priv_->config_ = adk::config::Config::Create(CONFIG_FILENAME);
  if (priv_->config_ == nullptr) {
    ADK_LOG_ERROR("Unable to load DB file %s\n", CONFIG_FILENAME);
  } else {
    // Get if bt manager is enabled or disabled
    if (priv_->config_->Read(&(priv_->is_enabled_), kIsBtManager)) {
      ADK_LOG_INFO("Bt Manager is %s in DB\n",
                   (priv_->is_enabled_) ? "enabled" : "disabled");
    } else {
      priv_->is_enabled_ = false;
      ADK_LOG_ERROR("Failed to load service enable / disable info from DB\n");
    }
  }

  /* Check if btmanager is enabled or disabled */
  if (!priv_->is_enabled_) {
    ADK_LOG_ERROR("bt manager is explicitly disabled\n");
    return 1;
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
    priv_->config_sources_.push_back("bluetooth");

    priv_->config_selected_source_ = "none";
  }

  /* filter which of configured sources are actually / currently supported */
  priv_->source_info_.clear();
  for (auto it = priv_->config_sources_.begin();
       it != priv_->config_sources_.end(); it++) {
    TrackedSourceType type = conv_source_type_string_to_enum(*it);
    if (type != TrackedSourceType::UNKNOWN) {
      priv_->source_info_.emplace(type, initializeSourceInfo(type, *it));
    }
  }

  // Check for valid source info.
  if (priv_->source_info_.size() == 0) {
    ADK_LOG_ERROR("BT source is not supported by this service\n");
  }

  // Bt auto switch is enabled or disabled.
  if (priv_->config_->Read(&(priv_->is_auto_switch_), kAutoBtSwitch)) {
    ADK_LOG_INFO("Auto Bt Switch is %s\n",
                 (priv_->is_auto_switch_ ? "enabled" : "disabled"));
  } else {
    ADK_LOG_INFO("Unable to load auto switch value from database\n");
    priv_->is_auto_switch_ = true;
  }

  // Get loopback mode from DB
  int mode;
  if (priv_->config_->Read(&mode, kLoopbackMode)) {
    priv_->loopback_mode_ = static_cast<LoopbackMode>(mode);
    ADK_LOG_INFO("Loaded loopback mode from DB as %d\n", priv_->loopback_mode_);
  } else {
    priv_->loopback_mode_ = LoopbackMode::ARM;
    ADK_LOG_ERROR("Unable to read loopback mode from DB, default - %d\n",
                  priv_->loopback_mode_);
  }

  // Bt split is not enabled
  priv_->bt_mode_ = BtMode::NON_SPLIT;

  /* Initialize DBUS connections */
  priv_->bh_dbus_ctx_.BluetoothHandlerDBusInit();
  priv_->message_service_.Initialise();

  Init();
  AddListeners();
  AddSender();

  return 0;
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

void BluetoothHandler::UpdateSplitMode(int splitmode_status) {
  priv_->bt_mode_ = splitmode_status ? BtMode::SPLIT : BtMode::NON_SPLIT;

  // TODO : call UpdateSplitMode method of bt-control
  // in the call, need to do below in bt-control
  // - update Splitmode to audio-manager
  // - based on the updated split mode, need to re-instantiate MPL and
  // device-handling if required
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
}  // namespace btmanager
}  // namespace adk
