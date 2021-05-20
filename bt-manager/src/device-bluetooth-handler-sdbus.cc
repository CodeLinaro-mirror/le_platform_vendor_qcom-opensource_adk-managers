/*
 * Copyright (c) 2021, The Linux Foundation. All rights reserved.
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

/*************************************************************
 *  @file    device-bluetooth-handler-sdbus.cc
 *  @brief   This file contains APIs to communicate with SD bus
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#include <poll.h>
#include <sys/eventfd.h>
#include <unistd.h>

#include <thread>

#include "adk/log.h"
#include "sd-bus-utility.h"

#define LOGTAG "DEVICE_BLUETOOTH_HANDLER_SDBUS "

const char kAMServiceName[] = "com.qualcomm.qti.adk.audiomanager";
const char kDeviceControllerObjectPath[] =
    "/com/qualcomm/qti/adk/audiomanager/device_controller";
const char kDeviceControllerInterface[] =
    "com.qualcomm.qti.adk.audiomanager.device_controller";

const char *const SOURCE_INTERFACE_ADDED_MATCH =
    "type='signal',"
    "sender='com.qualcomm.qti.adk.audiomanager',"
    "interface='org.freedesktop.DBus.ObjectManager',"
    "member='InterfacesAdded'";

const char *const SOURCE_DEVICE_ADDED_MATCH =
    "type='signal',"
    "path='/com/qualcomm/qti/adk/audiomanager/device_controller',"
    "interface='com.qualcomm.qti.adk.audiomanager.device_controller',"
    "member='PASourceDeviceAdded'";

const char *const SOURCE_DEVICE_UPDATED_MATCH =
    "type='signal',"
    "path='/com/qualcomm/qti/adk/audiomanager/device_controller',"
    "interface='com.qualcomm.qti.adk.audiomanager.device_controller',"
    "member='PASourceDeviceUpdated'";

const char *const SOURCE_DEVICE_REMOVED_MATCH =
    "type='signal',"
    "path='/com/qualcomm/qti/adk/audiomanager/device_controller',"
    "interface='com.qualcomm.qti.adk.audiomanager.device_controller',"
    "member='PASourceDeviceRemoved'";

const char *const SINK_DEVICE_ADDED_MATCH =
    "type='signal',"
    "path='/com/qualcomm/qti/adk/audiomanager/device_controller',"
    "interface='com.qualcomm.qti.adk.audiomanager.device_controller',"
    "member='PASinkDeviceAdded'";

const char *const DEVICE_CONTROLLER_PROPERTIES_CHANGED_MATCH =
    "type='signal',"
    "sender='com.qualcomm.qti.adk.audiomanager',"
    "path='/com/qualcomm/qti/adk/audiomanager/device_controller',"
    "interface='org.freedesktop.DBus.Properties',"
    "member='PropertiesChanged'";

namespace adk {
namespace btmanager {

typedef struct SystemdBus_ {
  std::thread thread_;
  sd_bus *connection_;
  sd_bus_slot *interface_added_slot = NULL;
  sd_bus_slot *source_added_slot = NULL;
  sd_bus_slot *source_removed_slot = NULL;
  sd_bus_slot *sink_added_slot = NULL;
  sd_bus_slot *prop_changed_slot = NULL;
  sd_bus_slot *source_updated_slot = NULL;
  int thread_stop_fd_;
  std::mutex bus_mtx_;
} SystemdBus;

struct Private {
  explicit Private(adk::btmanager::BluetoothHandler *bt_handler) {
    bt_handler_ = bt_handler;
  }

  SystemdBus bus_[DBusConnectionType::TYPE_COUNT];
  adk::btmanager::BluetoothHandler *bt_handler_;
};

static void InitBus(BluetoothHandlerDBus *bh_dbus, DBusConnectionType type) {
  if (DBusConnectionType::PA_ADDRESS_BUS == type) {
    int r = sd_bus_new(&(bh_dbus->priv_->bus_[type].connection_));
    if (r < 0) {
      ADK_LOG_ERROR("PA Address bus Creation Failed with %d - %s", r,
                    strerror(-r));
      return;
    }
    r = sd_bus_set_address(bh_dbus->priv_->bus_[type].connection_,
                           "unix:path=/var/run/pulse/dbus-socket");
    if (r < 0) {
      ADK_LOG_ERROR("Set PA bus address Failed %d - %s", r, strerror(-r));
      sd_bus_unref(bh_dbus->priv_->bus_[type].connection_);
      return;
    }
    r = sd_bus_set_anonymous(bh_dbus->priv_->bus_[type].connection_, 1);
    if (r < 0) {
      ADK_LOG_ERROR("PA bus set anonymous Failed: %d - %s", r, strerror(-r));
      sd_bus_unref(bh_dbus->priv_->bus_[type].connection_);
      return;
    }
    r = sd_bus_start(bh_dbus->priv_->bus_[type].connection_);
    if (r < 0) {
      ADK_LOG_ERROR("Couldn't Start the PA Address Bus\n");
      sd_bus_unref(bh_dbus->priv_->bus_[type].connection_);
      return;
    }
  } else {
    if (DBusConnectionType::SESSION_BUS == type) {
      if (sd_bus_open_user(&(bh_dbus->priv_->bus_[type].connection_)) < 0) {
        ADK_LOG_ERROR("Session Bus is not Initialised\n");
        return;
      }
      if (sd_bus_request_name(bh_dbus->priv_->bus_[type].connection_,
                              "com.qualcomm.qti.adk.btmanager", 0) < 0) {
        ADK_LOG_ERROR("Failed to acquire name on bus\n");
      }
    } else {
      if (sd_bus_open_system(&(bh_dbus->priv_->bus_[type].connection_)) < 0) {
        ADK_LOG_ERROR("System Bus is not Initialised\n");
        return;
      }
      if (sd_bus_request_name(bh_dbus->priv_->bus_[type].connection_,
                              "org.mpris.MediaPlayer2.btplayerproxy", 0) < 0) {
        ADK_LOG_ERROR("Failed to acquire name on bus\n");
      }
    }

    int r = sd_bus_add_object_manager(bh_dbus->priv_->bus_[type].connection_,
                                      NULL, "/");
    if (r < 0) {
      ADK_LOG_ERROR(
          "Failed to add object manager on root object path: %d - %s\n", -r,
          strerror(-r));
    }
  }
  ADK_LOG_INFO("%s type:%d bus: %p mutex:%p", __func__, type,
               bh_dbus->priv_->bus_[type].connection_,
               &(bh_dbus->priv_->bus_[type].bus_mtx_));
}

static void DeinitBus(BluetoothHandlerDBus *bh_dbus, DBusConnectionType type) {
  eventfd_write(bh_dbus->priv_->bus_[type].thread_stop_fd_, 1ULL);
  if (bh_dbus->priv_->bus_[type].thread_.joinable())
    bh_dbus->priv_->bus_[type].thread_.join();
  close(bh_dbus->priv_->bus_[type].thread_stop_fd_);
  bh_dbus->priv_->bus_[type].thread_stop_fd_ = -1;
  sd_bus_flush_close_unref(bh_dbus->priv_->bus_[type].connection_);
}

static void ProcessRequest(BluetoothHandlerDBus *bh_dbus,
                           DBusConnectionType type) {
  struct pollfd fds_[2];
  int r;
  ADK_LOG_INFO(" ProcessRequest %d\n", type);
  bh_dbus->priv_->bus_[type].thread_stop_fd_ = eventfd(0, 0);

  fds_[0].fd = bh_dbus->priv_->bus_[type].thread_stop_fd_;
  fds_[0].events = POLLIN;

  fds_[1].fd = sd_bus_get_fd(bh_dbus->priv_->bus_[type].connection_);
  fds_[1].events = POLLIN;

  for (;;) {
    /* Process requests */
    {
      std::lock_guard<std::mutex> bus_lock(bh_dbus->priv_->bus_[type].bus_mtx_);
      r = sd_bus_process(bh_dbus->priv_->bus_[type].connection_, NULL);
      if (r < 0) {
        ADK_LOG_ERROR("Failed to process bus request: %s\n", strerror(-r));
      }
    }
    /* we processed a request, try to process another one, right-away */
    if (r > 0) {
      continue;
    }

    /// Wait for the next request to process
    poll(fds_, 2, -1);
    if (fds_[0].revents & POLLIN) {
      break;
    }
  }
}

bool BluetoothHandlerDBus::IsAudioManagerAvailable(DBusConnectionType type) {
  char **names = NULL;
  bool ret = false;

  /* read current list of available services */
  int r = sd_bus_list_names(priv_->bus_[type].connection_, &names, NULL);
  if (r < 0) {
    ADK_LOG_ERROR("sd_bus_list_names failed : %d - %s\n", -r, strerror(-r));
  } else {
    char **temp = names;
    while (*temp) {
      if (strcmp(*temp, kAMServiceName) == 0) {
        ret = true;
      }
      free(*temp);
      temp++;
    }
    free(names);
  }

  ADK_LOG_DEBUG("Audio manager is %s\n", (ret) ? "available" : "not available");
  return ret;
}

std::vector<format_info_t> processFormatInfo(sd_bus_message *msg) {
  std::vector<format_info_t> sup_formats;
  format_info_t format_info;

  int r = sd_bus_message_enter_container(
      msg, SD_BUS_TYPE_VARIANT,
      dbus_type_to_str<SD_BUS_TYPE_ARRAY, SD_BUS_TYPE_DICT_ENTRY_BEGIN,
                       SD_BUS_TYPE_STRING, SD_BUS_TYPE_VARIANT,
                       SD_BUS_TYPE_DICT_ENTRY_END>::value);
  if (r < 0) {
    ADK_LOG_ERROR("parsing variant array err: %d - %s\n", -r, strerror(-r));
    return sup_formats;
  }

  r = sd_bus_message_enter_container(
      msg, SD_BUS_TYPE_ARRAY,
      dbus_type_to_str<SD_BUS_TYPE_DICT_ENTRY_BEGIN, SD_BUS_TYPE_STRING,
                       SD_BUS_TYPE_VARIANT, SD_BUS_TYPE_DICT_ENTRY_END>::value);
  if (r < 0) {
    ADK_LOG_ERROR("parsing array dict : %d - %s\n", -r, strerror(-r));
    sd_bus_message_exit_container(msg);  // exit variant container
    return sup_formats;
  }

  for (;;) {
    r = sd_bus_message_enter_container(
        msg, SD_BUS_TYPE_DICT_ENTRY,
        dbus_type_to_str<SD_BUS_TYPE_STRING, SD_BUS_TYPE_VARIANT>::value);

    // Parse error
    if (r < 0) {
      ADK_LOG_ERROR("parsing dict entry err: %d - %s\n", -r, strerror(-r));
      break;
    }

    // end of array
    if (r == 0) {
      break;
    }

    std::string key = sdbusGetString(msg);
    format_info.encoding_format_ = key;
    format_info.format_proplist_ = sdbusGetStringFromVariant(msg);
    ADK_LOG_DEBUG("%s format:%s Proplist: %s", __func__, key.c_str(),
                  format_info.format_proplist_.c_str());
    sup_formats.push_back(format_info);
    sd_bus_message_exit_container(msg);  // exit dict entry
  }
  sd_bus_message_exit_container(msg);  // exit array container
  sd_bus_message_exit_container(msg);  // exit variant container

  return sup_formats;
}

PADeviceSampleSpec_t processPASourceSampleSpec(sd_bus_message *msg) {
  PADeviceSampleSpec_t pa_spec;

  int r = sd_bus_message_enter_container(
      msg, SD_BUS_TYPE_VARIANT,
      dbus_type_to_str<SD_BUS_TYPE_ARRAY, SD_BUS_TYPE_DICT_ENTRY_BEGIN,
                       SD_BUS_TYPE_STRING, SD_BUS_TYPE_VARIANT,
                       SD_BUS_TYPE_DICT_ENTRY_END>::value);
  if (r < 0) {
    ADK_LOG_ERROR("parsing variant array err: %d - %s\n", -r, strerror(-r));
    return pa_spec;
  }

  r = sd_bus_message_enter_container(
      msg, SD_BUS_TYPE_ARRAY,
      dbus_type_to_str<SD_BUS_TYPE_DICT_ENTRY_BEGIN, SD_BUS_TYPE_STRING,
                       SD_BUS_TYPE_VARIANT, SD_BUS_TYPE_DICT_ENTRY_END>::value);
  if (r < 0) {
    ADK_LOG_ERROR("parsing array dict : %d - %s\n", -r, strerror(-r));
    sd_bus_message_exit_container(msg);  // exit variant container
    return pa_spec;
  }

  for (;;) {
    r = sd_bus_message_enter_container(
        msg, SD_BUS_TYPE_DICT_ENTRY,
        dbus_type_to_str<SD_BUS_TYPE_STRING, SD_BUS_TYPE_VARIANT>::value);

    // Parse error
    if (r < 0) {
      ADK_LOG_ERROR("parsing dict entry err: %d - %s\n", -r, strerror(-r));
      break;
    }

    // end of array
    if (r == 0) {
      break;
    }

    std::string key = sdbusGetString(msg);
    if (key == "Format") {
      pa_spec.format_ = sdbusGetStringFromVariant(msg);
    } else if (key == "Rate") {
      pa_spec.rate_ = sdbusGetUint32FromVariant(msg);
    } else if (key == "Channels") {
      pa_spec.channels_ = sdbusGetByteFromVariant(msg);
    } else {
      sd_bus_message_skip(msg, dbus_type_to_str<SD_BUS_TYPE_VARIANT>::value);
    }
    sd_bus_message_exit_container(msg);  // exit dict entry
  }
  sd_bus_message_exit_container(msg);  // exit array container
  sd_bus_message_exit_container(msg);  // exit variant container

  return pa_spec;
}

PASourceDeviceInfo_t processSourceDeviceInfo(sd_bus_message *msg) {
  PASourceDeviceInfo_t pa_si;

  int r = sd_bus_message_has_signature(msg, "sa{sv}");
  if (r < 0) {
    ADK_LOG_ERROR("Signature mismatch err: %d - %s\n", -r, strerror(-r));
    return pa_si;
  }

  pa_si.name_ = sdbusGetString(msg);

  r = sd_bus_message_enter_container(
      msg, SD_BUS_TYPE_ARRAY,
      dbus_type_to_str<SD_BUS_TYPE_DICT_ENTRY_BEGIN, SD_BUS_TYPE_STRING,
                       SD_BUS_TYPE_VARIANT, SD_BUS_TYPE_DICT_ENTRY_END>::value);
  if (r < 0) {
    ADK_LOG_ERROR("parsing err: %d - %s\n", -r, strerror(-r));
    return pa_si;
  }

  for (;;) {
    r = sd_bus_message_enter_container(
        msg, SD_BUS_TYPE_DICT_ENTRY,
        dbus_type_to_str<SD_BUS_TYPE_STRING, SD_BUS_TYPE_VARIANT>::value);

    // Parse error
    if (r < 0) {
      ADK_LOG_ERROR("parsing err: %d - %s\n", -r, strerror(-r));
      break;
    }

    // end of array
    if (r == 0) {
      break;
    }

    std::string key = sdbusGetString(msg);
    if (key == "Id") {
      pa_si.id_ = sdbusGetUint32FromVariant(msg);
    } else if (key == "SampleSpec") {
      pa_si.sample_spec_ = processPASourceSampleSpec(msg);
    } else if (key == "SupportedEncoding") {
      pa_si.supported_formats_ = processFormatInfo(msg);
    } else if (key == "Channels") {
      pa_si.channels_ = sdbusGetByteFromVariant(msg);
    } else if (key == "ChannelMap") {
      pa_si.channel_map_ = sdbusGetVectorOfStringsFromVariant(msg);
    } else if (key == "BufferSize") {
      pa_si.buffer_size_ = sdbusGetUint64FromVariant(msg);
    } else if (key == "State") {
      pa_si.state_ = sdbusGetInt16FromVariant(msg);
    } else if (key == "Card") {
      pa_si.card_ = sdbusGetUint32FromVariant(msg);
    } else if (key == "OwnerModule") {
      pa_si.owner_module_ = sdbusGetUint32FromVariant(msg);
    } else {
      sd_bus_message_skip(msg, dbus_type_to_str<SD_BUS_TYPE_VARIANT>::value);
    }
    sd_bus_message_exit_container(msg);  // exit dict entry
  }
  sd_bus_message_exit_container(msg);  // exit array container
  return pa_si;
}

std::string BluetoothHandlerDBus::GetCurrentSource(DBusConnectionType type) {
  ADK_LOG_DEBUG("Entry %s", __func__);
  sd_bus_message *reply = NULL;
  std::string CurrentSource = "none";

  int r = sd_bus_get_property(priv_->bus_[type].connection_, kAMServiceName,
                              kDeviceControllerObjectPath,
                              kDeviceControllerInterface, "CurrentSource", NULL,
                              &reply, "s");
  if (r < 0) {
    ADK_LOG_ERROR("GetCurrentSource failed : %d - %s\n", -r, strerror(-r));
  }

  const char *contents = NULL;
  r = sd_bus_message_read_basic(reply, 's', &contents);
  if (r == 0 || r < 0) {
    ADK_LOG_ERROR("%s Failed to read sd bus message\n", __func__);
  }

  if (r > 0) {
    CurrentSource = (std::string)contents;
  }
  else {
    ADK_LOG_ERROR("%s Failed to get currentsource from Audio manager\n", __func__);
  }

  return CurrentSource;
}

std::map<std::string, uint32_t> BluetoothHandlerDBus::GetCurrentDevicesList(
    DBusConnectionType type) {
  ADK_LOG_DEBUG("Enter %s", __func__);

  std::map<std::string, uint32_t> devices_list;
  devices_list.clear();

  /* read current sources list */
  sd_bus_message *msg = NULL;
  int r = sd_bus_call_method(priv_->bus_[type].connection_, kAMServiceName,
                             kDeviceControllerObjectPath,
                             kDeviceControllerInterface, "GetPASourcesList",
                             NULL, &msg, NULL);
  if (r < 0) {
    ADK_LOG_ERROR("GetPASourcesList failed : %d - %s\n", -r, strerror(-r));
    return devices_list;
  }

  r = sd_bus_message_has_signature(msg, "a{su}");
  if (r < 0) {
    ADK_LOG_ERROR("Signature mismatch err: %d - %s\n", -r, strerror(-r));
    return devices_list;
  }

  r = sd_bus_message_enter_container(
      msg, SD_BUS_TYPE_ARRAY,
      dbus_type_to_str<SD_BUS_TYPE_DICT_ENTRY_BEGIN, SD_BUS_TYPE_STRING,
                       SD_BUS_TYPE_UINT32, SD_BUS_TYPE_DICT_ENTRY_END>::value);
  if (r < 0) {
    ADK_LOG_ERROR("parsing err: %d - %s\n", -r, strerror(-r));
    return devices_list;
  }

  for (;;) {
    r = sd_bus_message_enter_container(
        msg, SD_BUS_TYPE_DICT_ENTRY,
        dbus_type_to_str<SD_BUS_TYPE_STRING, SD_BUS_TYPE_UINT32>::value);

    // Parse error
    if (r < 0) {
      ADK_LOG_ERROR("parsing err: %d - %s\n", -r, strerror(-r));
      devices_list.clear();
      break;
    }

    // end of array
    if (r == 0) {
      break;
    }

    std::string device_name = sdbusGetString(msg);
    uint32_t device_id = sdbusGetUint32(msg);
    devices_list.insert(
        std::map<std::string, uint32_t>::value_type(device_name, device_id));
    sd_bus_message_exit_container(msg);  // exit dict entry
  }
  sd_bus_message_exit_container(msg);  // exit array container

  ADK_LOG_DEBUG("Exit %s", __func__);
  return devices_list;
}

PASourceDeviceInfo_t BluetoothHandlerDBus::GetCurrentDeviceInfo(
    std::string device_name, DBusConnectionType type, int *error) {
  PASourceDeviceInfo_t pa_si;

  /* read current sources list */
  sd_bus_message *m = NULL;
  int r = sd_bus_call_method(
      priv_->bus_[type].connection_, kAMServiceName,
      kDeviceControllerObjectPath, kDeviceControllerInterface,
      "GetPASourceDeviceInfo", NULL, &m, "s", device_name.c_str());
  if (r < 0) {
    ADK_LOG_ERROR("GetPASourceDeviceInfo failed : %d - %s\n", -r, strerror(-r));
  } else {
    pa_si = processSourceDeviceInfo(m);
  }

  *error = r;
  return pa_si;
}

void BluetoothHandlerDBus::SetBTSrcSinkInputMute()
{
  int mute_status = 0;
  sd_bus_message *m = NULL;

  std::mutex *am_bus_mutex =
        static_cast<std::mutex *>(GetDBusProcessThreadMutex(DBusConnectionType::SESSION_BUS));
  std::lock_guard<std::mutex> bus_lock(*am_bus_mutex);
  int r = sd_bus_call_method(priv_->bus_[DBusConnectionType::SESSION_BUS].connection_, kAMServiceName,
                             kDeviceControllerObjectPath,
                             kDeviceControllerInterface, "BTSourceSinkInputMute",
                             NULL, &m, "b", mute_status);
  if (r < 0) {
    ADK_LOG_ERROR("BTSourceSinkInputMute failed : %d - %s\n", -r, strerror(-r));
  }
  else
  {
    ADK_LOG_INFO("success SetBTSrcSinkInputMute \n");
  }

}

void BluetoothHandlerDBus::SetCurrentSourceToBt(DBusConnectionType type) {
  int r = sd_bus_set_property(priv_->bus_[type].connection_, kAMServiceName,
                              kDeviceControllerObjectPath,
                              kDeviceControllerInterface, "CurrentSource", NULL,
                              "s", "bluetooth");
  if (r < 0) {
    ADK_LOG_ERROR("SetCurrentSourceToBt failed : %d - %s\n", -r, strerror(-r));
  }
}

void BluetoothHandlerDBus::SetCardProfileByIndex(uint32_t card,
                                                 std::string profile,
                                                 DBusConnectionType type) {
  sd_bus_message *m = NULL;
  int r = sd_bus_call_method(
      priv_->bus_[type].connection_, kAMServiceName,
      kDeviceControllerObjectPath, kDeviceControllerInterface,
      "SetCardProfileByIndex", NULL, &m, "us", card, profile.c_str());
  if (r < 0) {
    ADK_LOG_ERROR("SetCardProfileByIndex failed : %d - %s\n", -r, strerror(-r));
  }
}

int BluetoothHandlerDBus::method_handler_btswitch_cb(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
     const sd_bus_error *e;
   ADK_LOG_DEBUG("%s ENTRY", __func__);
   BluetoothHandlerDBus *bhbus = static_cast<BluetoothHandlerDBus *>(userdata);
     e = sd_bus_message_get_error(m);
     if (e) {
         ADK_LOG_ERROR("method failed %d : %s\n", sd_bus_error_get_errno(e), e->message);
         return 0;
     }

  return 1;
}

void BluetoothHandlerDBus::UpdateAutoBtSwitchToAudioManager(
    DBusConnectionType type) {
  sd_bus_message *m = NULL;

  int auto_bt_switch = (int)(priv_->bt_handler_->GetAutoBtSwitch());
  int r = sd_bus_call_method_async(priv_->bus_[type].connection_, NULL, kAMServiceName, kDeviceControllerObjectPath, kDeviceControllerInterface,
             "UpdateAutoBtSwitch", method_handler_btswitch_cb, this, "b", auto_bt_switch);

  if (r < 0) {
    ADK_LOG_ERROR("UpdateAutoBtSwitch failed : %d - %s\n", -r, strerror(-r));
  }
}

void BluetoothHandlerDBus::UpdateSplitModeToAudioManager(
    DBusConnectionType type) {
  sd_bus_message *m = NULL;
  // ToDo : As of now sending 1 if mode is split else 0,
  //        use conversion from enum to int if we have more than two modes.
  int32_t split_mode =
      (priv_->bt_handler_->GetSplitMode() == BtMode::SPLIT) ? 1 : 0;
  int r = sd_bus_call_method(priv_->bus_[type].connection_, kAMServiceName,
                             kDeviceControllerObjectPath,
                             kDeviceControllerInterface, "UpdateSplitMode",
                             NULL, &m, "i", split_mode);
  if (r < 0) {
    ADK_LOG_ERROR("UpdateSplitMode failed : %d - %s\n", -r, strerror(-r));
  }
}

static int source_interface_added_cb(sd_bus_message *msg, void *userdata,
                                     sd_bus_error *err) {
  BluetoothHandlerDBus *bhbus = static_cast<BluetoothHandlerDBus *>(userdata);

  if (bhbus == nullptr) {
    ADK_LOG_ERROR("Userdata is null\n");
    return 0;
  }

  std::string object_path = sdbusGetObjPath(msg);
  if (object_path == kDeviceControllerObjectPath) {
    /* Possible restart of device monitor, just reset all device information */
    bhbus->priv_->bt_handler_->ResetDeviceInfo();
    bhbus->UpdateSplitModeToAudioManager(DBusConnectionType::SESSION_BUS);
    bhbus->UpdateAutoBtSwitchToAudioManager(DBusConnectionType::SESSION_BUS);
    bhbus->priv_->bt_handler_->InitDeviceInfo();
  }

  /* skip remaining message */
  sd_bus_message_skip(
      msg, dbus_type_to_str<SD_BUS_TYPE_ARRAY, SD_BUS_TYPE_DICT_ENTRY_BEGIN,
                            SD_BUS_TYPE_STRING, SD_BUS_TYPE_ARRAY,
                            SD_BUS_TYPE_DICT_ENTRY_BEGIN, SD_BUS_TYPE_STRING,
                            SD_BUS_TYPE_VARIANT, SD_BUS_TYPE_DICT_ENTRY_END,
                            SD_BUS_TYPE_DICT_ENTRY_END>::value);

  return 0;
}

static int source_device_added_cb(sd_bus_message *msg, void *userdata,
                                  sd_bus_error *err) {
  BluetoothHandlerDBus *bhbus = static_cast<BluetoothHandlerDBus *>(userdata);

  if (bhbus == nullptr) {
    ADK_LOG_ERROR("Userdata is null\n");
    return 0;
  }

  PASourceDeviceInfo_t pa_si = processSourceDeviceInfo(msg);
  bhbus->priv_->bt_handler_->AddSourceDevice(pa_si);

  return 0;
}

static int source_device_updated_cb(sd_bus_message *msg, void *userdata,
                                    sd_bus_error *err) {
  BluetoothHandlerDBus *bhbus = static_cast<BluetoothHandlerDBus *>(userdata);

  if (bhbus == nullptr) {
    ADK_LOG_ERROR("Userdata is null\n");
    return 0;
  }

  PASourceDeviceInfo_t pa_si = processSourceDeviceInfo(msg);
  bhbus->priv_->bt_handler_->UpdateSourceDevice(pa_si);

  return 0;
}

static int source_device_removed_cb(sd_bus_message *msg, void *userdata,
                                    sd_bus_error *err) {
  BluetoothHandlerDBus *bhbus = static_cast<BluetoothHandlerDBus *>(userdata);

  if (bhbus == nullptr) {
    ADK_LOG_ERROR("Userdata is null\n");
    return 0;
  }

  int r = sd_bus_message_has_signature(msg, "u");
  if (r < 0) {
    ADK_LOG_ERROR("Signature mismatch err: %d - %s\n", -r, strerror(-r));
    return r;
  }

  uint32_t device_id = sdbusGetUint32(msg);
  ADK_LOG_ERROR("Received PASourceDeviceRemoved for device id : %d\n",
                device_id);
  bhbus->priv_->bt_handler_->RemoveSourceDevice(device_id);

  return 0;
}

static int sink_device_added_cb(sd_bus_message *msg, void *userdata,
                                    sd_bus_error *err) {
  ADK_LOG_DEBUG("%s \n", __func__);
  BluetoothHandlerDBus *bhbus = static_cast<BluetoothHandlerDBus *>(userdata);

  if (bhbus == nullptr) {
    ADK_LOG_ERROR("Userdata is null\n");
    return 0;
  }

  const char* sink_name;
  int r = sd_bus_message_read_basic(msg, 's', &sink_name);
  if (r < 0) {
    ADK_LOG_ERROR("Reading sink device name failed\n");
  }

  std::string sink = (std::string)sink_name;
  ADK_LOG_DEBUG("sink_name: %s \n", sink);
  if ((sink.find("bluez_sink") != std::string::npos) || (sink.find("offload-bta2dp") != std::string::npos)) {
    ADK_LOG_DEBUG("BT sink device added \n");
    bhbus->priv_->bt_handler_->UpdateInitialSinkVolume();
  }

  return 0;
}

int BluetoothHandlerDBus::method_pause_bt_source(sd_bus_message *msg, void *userdata,
        sd_bus_error *ret_error) {
    ADK_LOG_DEBUG("%s \n", __func__);

    BluetoothHandlerDBus *bhbus = static_cast<BluetoothHandlerDBus *>(userdata);

    bhbus->priv_->bt_handler_->HandleBtSourceMuteEvent();
    return 1;
}

int BluetoothHandlerDBus::method_handler_padelay_cb(sd_bus_message *m, void *userdata, sd_bus_error *ret_error) {
     const sd_bus_error *e;
   ADK_LOG_DEBUG("%s", __func__);
   BluetoothHandlerDBus *bhbus = static_cast<BluetoothHandlerDBus *>(userdata);
   uint64_t snk_graph_delay = 0;
     e = sd_bus_message_get_error(m);
     if (e) {
         ADK_LOG_ERROR("method failed %d : %s\n", sd_bus_error_get_errno(e), e->message);
         return 0;
     }

  int r = sd_bus_message_enter_container(m, 'v', "t");
  if (r < 0) {

    ADK_LOG_DEBUG("read failed  %d and %s\n", r, strerror(-r));
    sd_bus_message_exit_container(m);
    return 0;
  }

  r = sd_bus_message_read_basic(m, 't', &snk_graph_delay);
  if (r < 0) {
    ADK_LOG_ERROR("Failed to parse response message:%s\n", strerror(-r));
    return 0;
  }
  r = sd_bus_message_exit_container(m);

  ADK_LOG_INFO("snk_graph_delay %d\n", snk_graph_delay);
  bhbus->priv_->bt_handler_->SetTTP(snk_graph_delay);
  return 1;
}

uint64_t BluetoothHandlerDBus::GetPADelayfromAMSync() {
  ADK_LOG_DEBUG(LOGTAG "%s", __func__);
  sd_bus_message *msg = NULL;
  sd_bus_error error = SD_BUS_ERROR_NULL;
  int r = 0;
  sd_bus *bus =
      priv_->bus_[DBusConnectionType::SESSION_BUS].connection_;
  uint64_t snk_graph_delay = 0;
  {
  std::lock_guard<std::mutex> sys_bus_lock(*(static_cast<std::mutex *>(
      GetDBusProcessThreadMutex(DBusConnectionType::SESSION_BUS))));
  r = sd_bus_call_method(bus, kAMServiceName, kDeviceControllerObjectPath,
                             "org.freedesktop.DBus.Properties", "Get", &error,
                             &msg, "ss", kDeviceControllerInterface, "PADelay");
  }
  if (r < 0) {
    ADK_LOG_ERROR(LOGTAG "Failed to issue Get PADelay sync call:%s\n",
                  error.message);
    return 0;
  }

  r = sd_bus_message_enter_container(msg, 'v', "t");
  if (r < 0) {
    ADK_LOG_ERROR(LOGTAG "read failed  %d and %s\n", r, strerror(-r));
    sd_bus_message_exit_container(msg);
    return 0;
  }

  r = sd_bus_message_read_basic(msg, 't', &snk_graph_delay);
  if (r < 0) {
    ADK_LOG_ERROR(LOGTAG "Failed to parse response message:%s\n", strerror(-r));
    return 0;
  }
  r = sd_bus_message_exit_container(msg);

  ADK_LOG_INFO("snk_graph_delay %d\n", snk_graph_delay);
  return snk_graph_delay;
}

void BluetoothHandlerDBus::GetPADelayfromAM(DBusConnectionType type) {
  ADK_LOG_DEBUG("%s", __func__);
  sd_bus_message *msg = NULL;
  sd_bus_error error = SD_BUS_ERROR_NULL;

  int r = sd_bus_call_method_async(priv_->bus_[type].connection_, NULL, kAMServiceName, kDeviceControllerObjectPath, "org.freedesktop.DBus.Properties",
             "Get", method_handler_padelay_cb, this, "ss", kDeviceControllerInterface, "PADelay");

  if (r < 0) {
    ADK_LOG_ERROR("Failed to issue Get PADelay async call:%s\n",
                  error.message);
    return;
  }
}

void BluetoothHandlerDBus::UpdateTTPoffsetToPA(DBusConnectionType type,
                                               uint32_t src_id,
                                               uint64_t TTPOffset) {
  ADK_LOG_DEBUG("%s", __func__);

  sd_bus_error error = SD_BUS_ERROR_NULL;
  sd_bus_message *m = NULL;
  std::string obj_path("/org/pulseaudio/bt/a2dp/sink");

  do {
    ADK_LOG_DEBUG("%s PA source index: %" PRIu32, __func__, src_id);
    obj_path = obj_path + std::to_string(src_id);

    int r = sd_bus_message_new_method_call(
        priv_->bus_[type].connection_, &m, "org.pulseaudio.Server",
        obj_path.c_str(), "org.PulseAudio.Bt.A2dp.Sink", "SetTTPOffset");

    if (r < 0) {
      ADK_LOG_ERROR(
          "Failed to create method call message object for update TTP offset "
          "error %d - %s\n",
          r, strerror(-r));
      break;
    }

    r = sd_bus_message_append(m, "t", TTPOffset);
    if (r < 0) {
      ADK_LOG_ERROR("Failed to append delay %d - %s", r, strerror(-r));
      break;
    }
    std::mutex *pa_addr_mutex =
        static_cast<std::mutex *>(GetDBusProcessThreadMutex(type));
    std::lock_guard<std::mutex> bus_lock(*pa_addr_mutex);
    r = sd_bus_call(priv_->bus_[type].connection_, m, 0, &error, NULL);

    if (r < 0) {
      ADK_LOG_ERROR("%s sd_bus_call_method failed error %d - %s:%s\n", __func__,
                    r, strerror(-r), error.message);
      break;
    }

  } while (0);

  if (NULL != m) sd_bus_message_unref(m);
  sd_bus_error_free(&error);
}

void BluetoothHandlerDBus::UpdateTTPoffsetToQAHW(DBusConnectionType type,
                                                 uint32_t src_id,
                                                 uint64_t TTPOffset) {
  ADK_LOG_DEBUG("%s", __func__);

  sd_bus_error error = SD_BUS_ERROR_NULL;
  sd_bus_message *m = NULL;
  std::string obj_path("/org/pulseaudio/ext/qahw/source");

  do {
    ADK_LOG_DEBUG("%s PA source index: %" PRIu32, __func__, src_id);
    obj_path = obj_path + std::to_string(src_id);

    int r = sd_bus_message_new_method_call(
        priv_->bus_[type].connection_, &m, "org.pulseaudio.Server",
        obj_path.c_str(), "org.PulseAudio.Ext.Qahw.Source", "SetTTPOffset");

    if (r < 0) {
      ADK_LOG_ERROR(
          "Failed to create method call message object for update TTP offset "
          "error %d - %s\n",
          r, strerror(-r));
      break;
    }

    r = sd_bus_message_append(m, "t", TTPOffset);
    if (r < 0) {
      ADK_LOG_ERROR("Failed to append delay %d - %s", r, strerror(-r));
      break;
    }
    std::mutex *pa_addr_mutex =
        static_cast<std::mutex *>(GetDBusProcessThreadMutex(type));
    std::lock_guard<std::mutex> bus_lock(*pa_addr_mutex);
    r = sd_bus_call(priv_->bus_[type].connection_, m, 0, &error, NULL);

    if (r < 0) {
      ADK_LOG_ERROR("%s sd_bus_call_method failed error %d - %s:%s\n", __func__,
                    r, strerror(-r), error.message);
      break;
    }

  } while (0);

  if (NULL != m) sd_bus_message_unref(m);
  sd_bus_error_free(&error);
}

static int device_controller_properties_changed_cb(sd_bus_message *msg,
                                                   void *userdata,
                                                   sd_bus_error *err) {
  BluetoothHandlerDBus *bhbus = static_cast<BluetoothHandlerDBus *>(userdata);

  if (bhbus == nullptr) {
    ADK_LOG_ERROR("Userdata is null\n");
    return 0;
  }

  const char *iface_name;
  int r = sd_bus_message_read_basic(msg, 's', &iface_name);
  if (r < 0) {
    ADK_LOG_ERROR("Reading interface name failed\n");
  }

  if (strcmp(iface_name, kDeviceControllerInterface) == 0) {
    const char *contents = NULL;
    char type;
    r = sd_bus_message_peek_type(msg, &type, &contents);

    if (type == SD_BUS_TYPE_ARRAY) {
      r = sd_bus_message_enter_container(msg, type, contents);
      if (r < 0) {
        return r;
      }
      for (;;) {
        r = sd_bus_message_peek_type(msg, &type, &contents);
        if (r < 0) {
          break;
        }
        r = sd_bus_message_enter_container(msg, type, contents);
        if (r <= 0) {
          break;
        }
        {
          r = sd_bus_message_read_basic(msg, 's', &contents);
          if (r == 0 || r < 0) {
            ADK_LOG_ERROR("%s Failed to read sd bus message\n", __func__);
            break;
          }

          if (strcmp(contents, "CurrentSource") == 0) {

            r = sd_bus_message_peek_type(msg, &type, &contents);
            if (r < 0) {
              break;
            }

            r = sd_bus_message_enter_container(msg, type, contents);
            if (r < 0) {
              break;
            }

            r = sd_bus_message_read_basic(msg, 's', &contents);
            if (r < 0) {
              break;
            }
            ADK_LOG_DEBUG(
                "Received Properties Changed signal for CurrentSource property,"
                " value is - %s\n",
                contents);

            if (strcmp(contents, "bluetooth") == 0) {
              bhbus->priv_->bt_handler_->SetCurrentSourceType("bluetooth");
            } else {
              bhbus->priv_->bt_handler_->SetCurrentSourceType("none");
            }
            bhbus->priv_->bt_handler_->UpdateRemoteBtAptxADMode(contents);

            r = sd_bus_message_exit_container(msg);
          }
          else if (strcmp(contents, "CurrentSinks") == 0)
          {
            ADK_LOG_DEBUG("Received Properties Changed signal for CurrentSinks"
                            " property");
            r = bhbus->priv_->bt_handler_->parse_selected_sinks(msg, userdata, err);
            if (r<0) {
              ADK_LOG_ERROR("Failed parsing CurrentSinks Property");
              break;
            }
          }
          else if(strcmp(contents, "PADelay") == 0)
          {
            uint64_t value;
            r = sd_bus_message_enter_container(msg, 'v', "t");
            if (r < 0) {
              ADK_LOG_DEBUG("read failed  %d and %s\n", r, strerror(-r));
              sd_bus_message_exit_container(msg);
              break;
            }
            r = sd_bus_message_read_basic(msg, 't', &value);
            bhbus->priv_->bt_handler_->SetTTP(value);

            sd_bus_message_exit_container(msg);
          }
          /// Skip Processing of the rest of the containers data of variant type
          r = sd_bus_message_skip(msg, "v");
        }
        r = sd_bus_message_exit_container(msg);
      }
      r = sd_bus_message_exit_container(msg);
      if (r < 0) {
        return r;
      }
    }
  }
  return 0;
}

int BluetoothHandlerDBus::property_get_available_sources(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
  BluetoothHandlerDBus *bhbus = static_cast<BluetoothHandlerDBus *>(userdata);

  if (bhbus == nullptr) {
    ADK_LOG_ERROR("Userdata is null\n");
    return 0;
  }

  int r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "s");
  if (r < 0) return r;

  std::list<std::string> &sources =
      bhbus->priv_->bt_handler_->GetSupportedSources();
  for (auto it = sources.begin(); it != sources.end(); it++) {
    r = sd_bus_message_append_basic(reply, 's', ((*it).c_str()));
    if (r < 0) return r;
  }

  r = sd_bus_message_close_container(reply);
  return r;
}

int BluetoothHandlerDBus::property_get_selected_source(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
  BluetoothHandlerDBus *bhbus = static_cast<BluetoothHandlerDBus *>(userdata);

  if (bhbus == nullptr) {
    ADK_LOG_ERROR("Userdata is null\n");
    return 0;
  }

  return sd_bus_message_append(
      reply, "s", bhbus->priv_->bt_handler_->GetCurrentSourceType().c_str());
}

void BluetoothHandlerDBus::StartDeviceMonitoring(DBusConnectionType type) {
  ADK_LOG_DEBUG("Enter %s", __func__);

  static const sd_bus_vtable dbus_vtable[] = {
      SD_BUS_VTABLE_START(0),
      SD_BUS_METHOD(BTMANAGER_METHOD_PAUSE_BT_SOURCE, NULL, NULL, BluetoothHandlerDBus::method_pause_bt_source, 0),
      SD_BUS_PROPERTY(BTMANAGER_PROP_GET_AVAILABLE_SOURCES, "as",
                      BluetoothHandlerDBus::property_get_available_sources, 0,
                      SD_BUS_VTABLE_PROPERTY_CONST),
      SD_BUS_PROPERTY(BTMANAGER_PROP_GET_CURRENT_SOURCE, "s",
                      BluetoothHandlerDBus::property_get_selected_source, 0,
                      SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
      SD_BUS_VTABLE_END};
  int r = sd_bus_add_object_vtable(priv_->bus_[type].connection_, NULL,
                                   BTMANAGER_DBUS_OBJ_PATH,  // object path
                                   BTMANAGER_DBUS_IF_NAME,   // interface name
                                   dbus_vtable, this);
  if (r < 0) {
    ADK_LOG_ERROR("VTable creation failed: %d and %s\n", r, strerror(-r));
  } else {
    r = sd_bus_emit_object_added(priv_->bus_[type].connection_,
                                 BTMANAGER_DBUS_OBJ_PATH);
    if (r < 0) {
      ADK_LOG_ERROR("object added emit signal for %s failed: %d and %s\n",
                    BTMANAGER_DBUS_OBJ_PATH, r, strerror(-r));
    }
  }

  r = sd_bus_add_match(
      priv_->bus_[type].connection_, &(priv_->bus_[type].interface_added_slot),
      SOURCE_INTERFACE_ADDED_MATCH, source_interface_added_cb, this);
  if (r < 0) {
    ADK_LOG_ERROR("Listener for interface added failed: %d - %s\n", -r,
                  strerror(-r));
  }

  r = sd_bus_add_match(priv_->bus_[type].connection_,
                       &(priv_->bus_[type].source_added_slot),
                       SOURCE_DEVICE_ADDED_MATCH, source_device_added_cb, this);
  if (r < 0) {
    ADK_LOG_ERROR("Listener for SourceDeviceAdded failed: %d - %s\n", -r,
                  strerror(-r));
  }

  r = sd_bus_add_match(
      priv_->bus_[type].connection_, &(priv_->bus_[type].source_updated_slot),
      SOURCE_DEVICE_UPDATED_MATCH, source_device_updated_cb, this);
  if (r < 0) {
    ADK_LOG_ERROR("Listener for SourceDeviceUpdated failed: %d - %s\n", -r,
                  strerror(-r));
  }

  r = sd_bus_add_match(
      priv_->bus_[type].connection_, &(priv_->bus_[type].source_removed_slot),
      SOURCE_DEVICE_REMOVED_MATCH, source_device_removed_cb, this);
  if (r < 0) {
    ADK_LOG_ERROR("Listener for SourceDeviceRemoved failed: %d - %s\n", -r,
                  strerror(-r));
  }

  r = sd_bus_add_match(
      priv_->bus_[type].connection_, &(priv_->bus_[type].sink_added_slot),
      SINK_DEVICE_ADDED_MATCH, sink_device_added_cb, this);
  if (r < 0) {
    ADK_LOG_ERROR("Listener for SinkDeviceAdded failed: %d - %s\n", -r,
                  strerror(-r));
  }

  r = sd_bus_add_match(priv_->bus_[type].connection_,
                       &(priv_->bus_[type].prop_changed_slot),
                       DEVICE_CONTROLLER_PROPERTIES_CHANGED_MATCH,
                       device_controller_properties_changed_cb, this);
  if (r < 0) {
    ADK_LOG_ERROR(
        "Listener for PropertiesChanged signal from device controller failed:"
        " %d - %s\n",
        -r, strerror(-r));
  }

  ADK_LOG_DEBUG("Exit %s", __func__);
}

void BluetoothHandlerDBus::StopDeviceMonitoring(DBusConnectionType type) {
  ADK_LOG_DEBUG("Enter %s", __func__);

  if (priv_->bus_[type].interface_added_slot) {
    sd_bus_slot_unref(priv_->bus_[type].interface_added_slot);
    priv_->bus_[type].interface_added_slot = NULL;
  }

  if (priv_->bus_[type].source_added_slot) {
    sd_bus_slot_unref(priv_->bus_[type].source_added_slot);
    priv_->bus_[type].source_added_slot = NULL;
  }

  if (priv_->bus_[type].source_updated_slot) {
    sd_bus_slot_unref(priv_->bus_[type].source_updated_slot);
    priv_->bus_[type].source_updated_slot = NULL;
  }

  if (priv_->bus_[type].source_removed_slot) {
    sd_bus_slot_unref(priv_->bus_[type].source_removed_slot);
    priv_->bus_[type].source_removed_slot = NULL;
  }

  if (priv_->bus_[type].sink_added_slot) {
    sd_bus_slot_unref(priv_->bus_[type].sink_added_slot);
    priv_->bus_[type].sink_added_slot = NULL;
  }

  if (priv_->bus_[type].prop_changed_slot) {
    sd_bus_slot_unref(priv_->bus_[type].prop_changed_slot);
    priv_->bus_[type].prop_changed_slot = NULL;
  }

  ADK_LOG_DEBUG("Exit %s", __func__);
}

BluetoothHandlerDBus::BluetoothHandlerDBus(
    adk::btmanager::BluetoothHandler *am) {
  priv_ = std::make_shared<Private>(am);
}

void *BluetoothHandlerDBus::GetDBusConnection(DBusConnectionType type) {
  return priv_->bus_[type].connection_;
}

void *BluetoothHandlerDBus::GetDBusThreadContext() { return nullptr; }

void *BluetoothHandlerDBus::GetDBusProcessThreadMutex(DBusConnectionType type) {
  return &(priv_->bus_[type].bus_mtx_);
}

void BluetoothHandlerDBus::ProcessDBusRequest() {
  priv_->bus_[DBusConnectionType::SESSION_BUS].thread_ = std::move(
      std::thread(ProcessRequest, this, DBusConnectionType::SESSION_BUS));
  priv_->bus_[DBusConnectionType::SYSTEM_BUS].thread_ = std::move(
      std::thread(ProcessRequest, this, DBusConnectionType::SYSTEM_BUS));
  priv_->bus_[DBusConnectionType::PA_ADDRESS_BUS].thread_ = std::move(
      std::thread(ProcessRequest, this, DBusConnectionType::PA_ADDRESS_BUS));
}

void BluetoothHandlerDBus::BluetoothHandlerDBusInit() {
  InitBus(this, DBusConnectionType::SESSION_BUS);
  InitBus(this, DBusConnectionType::SYSTEM_BUS);
  InitBus(this, DBusConnectionType::PA_ADDRESS_BUS);
}

void BluetoothHandlerDBus::BluetoothHandlerDBusDeInit() {
  DeinitBus(this, DBusConnectionType::SESSION_BUS);
  DeinitBus(this, DBusConnectionType::SYSTEM_BUS);
  DeinitBus(this, DBusConnectionType::PA_ADDRESS_BUS);
}

}  // namespace btmanager
}  // namespace adk
