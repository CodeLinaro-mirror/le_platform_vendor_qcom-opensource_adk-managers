/*
 * Copyright (c) 2018-2020, The Linux Foundation. All rights reserved.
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
#include <iostream>
#include <mutex>
#include <tuple>
#include "adk/ipc/servicefactory.h"
#include "adk/log.h"
#include "effect-controller.h"
using namespace std::placeholders;
std::mutex pa2;
const sd_bus_vtable Bassboost::bassboost_dbus_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("Enable", "q", NULL, Bassboost::method_enable, 0),
    SD_BUS_WRITABLE_PROPERTY("Enabled", "b", Bassboost::property_get_enabled,
                             Bassboost::property_set_enabled, 0,
                             SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Range", "a{sv}", Bassboost::property_get_range, 0,
                    SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Strength", "q", Bassboost::property_get_strength,
                             Bassboost::property_set_strength, 0,
                             SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_VTABLE_END};

/** Bassboost Constructor*/

Bassboost::Bassboost(EffectsController *effect_controller)
    : effect_controller_{effect_controller} {
  ADK_LOG_DEBUG("%s", __func__);
  enabled_ = 0;                   // initializing bassboost disabled
  sink_effect_handle_ = nullptr;  // effect handle null
  min_strength_ = 1;              // minimum supported strength is 1
  max_strength_ = 999;            // maximum supported strength is 999
  strength_ = min_strength_;      // initializing strength to default minimum
  is_offload_ = false;            // is offload flag initialzied to false
}

int Bassboost::Init() {
    SetPropertiesFromDB();
    // registering vtable with bus
    if (effect_controller_->GetDbusConn()) {
        int r = sd_bus_add_object_vtable(effect_controller_->GetDbusConn(), NULL,
            BASSBOOST_DBUS_OBJ_PATH,  // object path
            BASSBOOST_DBUS_IF_NAME,   // interface name
            bassboost_dbus_vtable, this);

        if (r < 0) {
            ADK_LOG_ERROR("Line %d Bassboost::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("VTable creation failed\n ");
        } else {
            ADK_LOG_DEBUG("Bassboost::%s VTable creation success \n", __func__);
            sd_bus_emit_object_added(effect_controller_->GetDbusConn(),
                BASSBOOST_DBUS_OBJ_PATH);
        }
    }
    return 0;
}

void Bassboost::SetPropertiesFromDB() {
    bool enabled;
    // restoring the state of bassboost from database to keep persistance after
    // restarting the process
    if (effect_controller_->GetAudioManger().Load(kbb_enabled, &enabled)) {
        ADK_LOG_INFO("Initial enabled_: %d\n", enabled);
        if (enabled == 1)
            Enable();
        else
            Disable();
    } else {
        ADK_LOG_INFO("Unable to load initial enabled_ from database\n");
    }
    int strength = strength_;  // initiazling strength with default value
    // restoring the state of bassboost strength from database to keep persistance
    // after restarting the process
    if (effect_controller_->GetAudioManger().Load(kbb_strength, &strength)) {
        ADK_LOG_INFO("Initial strength : %d\n", strength);
        if (strength >= min_strength_ && strength <= max_strength_)
            SetStrength(strength);
    } else {
        ADK_LOG_INFO("Unable to load initial strength from database\n");
    }
}

// Cretae, creates effect handle for bassboost effect
int Bassboost::Create() {
  int r = -1;
  pa2.lock();
  sink_effect_handle_ = pa_qti_sink_effect_create(
      SL_IID_BASSBOOST_UUID, effect_controller_->GetSinkId());
  pa2.unlock();
  if (nullptr == sink_effect_handle_) {
    ADK_LOG_ERROR("Line %d Bassboost::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    return r;
  }
  ADK_LOG_DEBUG("Line %d Bassboost::%s ", __LINE__, __func__);
  ADK_LOG_DEBUG("pa_qti_effect_create success \n");
  GetRange();
  return r;
}

// Release, release bassboost effect handle
int Bassboost::Release() {
  int r = Disable();
  if (r < 0) return r;
  pa2.lock();
  r = pa_qti_sink_effect_release(sink_effect_handle_);
  pa2.unlock();
  if (r < 0) {
    ADK_LOG_ERROR("Line %d Bassboost::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("pa_qti_sink_effect_release failed %d ", r);
    return r;
  }
  ADK_LOG_DEBUG("Line %d Bassboost::%s ", __LINE__, __func__);
  ADK_LOG_DEBUG("pa_qti_sink_effect_release success %d \n", r);
  sink_effect_handle_ = nullptr;
  return r;
}

// Offload, sets is_offload_ flag in pa_qti_effect lib
// enables get_property
int Bassboost::Offload(pa_qti_effect_handle_t effect_handle) {
  uint32_t cmd_size = sizeof(pa_qti_effect_offload_param_t);
  uint32_t reply_size = sizeof(uint32_t);
  void *reply_data = static_cast<void *>(malloc(reply_size));
  int r = -1;
  ADK_LOG_DEBUG("Line %d Bassboost::%s \n", __LINE__, __func__);
  pa_qti_effect_offload_param_t *cmd_data =
      new pa_qti_effect_offload_param_t[sizeof(pa_qti_effect_offload_param_t)];
  cmd_data->isOffload = true;
  cmd_data->ioHandle = 0;
  pa2.lock();
  r = pa_qti_effect_command(effect_handle, PA_QTI_EFFECT_CMD_OFFLOAD, cmd_size,
                            static_cast<void *>(cmd_data), reply_size,
                            reply_data);
  pa2.unlock();
  delete[] cmd_data;
  free(reply_data);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d Bassboost::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("Failed to set Offload\n");
    is_offload_ = false;
  } else {
    is_offload_ = true;
  }
  return r;
}

// Enable Bassboost effect on offload sink
int Bassboost::Enable() {
  uint32_t reply_size = sizeof(int);
  int data = -1, r = -1;
  uint32_t cmd_size = 0;
  void *cmd_data = NULL;
  void *reply_data = static_cast<void *>(&data);
  if (nullptr == sink_effect_handle_) {
    r = Create();
    if (r < 0) {
      return r;
    }
  }
  if (enabled_ == 1) {
    ADK_LOG_DEBUG("Bassboost::%s Already Enabled\n", __func__);
    return 0;
  }
  pa2.lock();
  r = pa_qti_effect_command(sink_effect_handle_, PA_QTI_EFFECT_CMD_ENABLE,
                            cmd_size, cmd_data, reply_size, reply_data);
  pa2.unlock();
  if (r < 0) {
    ADK_LOG_ERROR("Line %d Bassboost::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("Failed %d %s\n", r, strerror(-r));
    enabled_ = 0;
  } else {
    enabled_ = 1;
  }

  if (effect_controller_->GetAudioManger().Save(kbb_enabled, enabled_)) {
    ADK_LOG_INFO("Bassboost saved enable to database\n");
  } else {
    ADK_LOG_ERROR("Bassboost Unable to save enabled to database\n");
  }

  return r;
}

// Disable Bassboost effect on offload sink
int Bassboost::Disable() {
  uint32_t reply_size = sizeof(int);
  int data = -1, r = -1;
  void *reply_data = static_cast<void *>(&data);
  if (nullptr == sink_effect_handle_) {
    ADK_LOG_DEBUG("Bassboost::%s sink_effect_handle_ is NULL\n", __func__);
    return r;
  }
  if (enabled_ == 0) {
    ADK_LOG_DEBUG("Bassboost::%s Already Disabled\n", __func__);
    return 0;
  }
  pa2.lock();
  r = pa_qti_effect_command(sink_effect_handle_, PA_QTI_EFFECT_CMD_DISABLE, 0,
                            NULL, reply_size, reply_data);
  pa2.unlock();
  if (r < 0) {
    ADK_LOG_ERROR("Line %d Bassboost::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("Effect disable failed %d\n", r);
    enabled_ = 1;
  } else {
    enabled_ = 0;
  }
  if (effect_controller_->GetAudioManger().Save(kbb_enabled, enabled_)) {
    ADK_LOG_INFO("Bassboost saved enable to database\n");
  } else {
    ADK_LOG_DEBUG("Bassboost Unable to save enabled to database\n");
  }
  return r;
}

// sets bassboost effect strength between [1, 999]
int Bassboost::SetStrength(uint16_t strength) {
  uint32_t reply_size = sizeof(int);
  int data = -1, r = -1;
  void *reply_data = static_cast<void *>(&data);
  uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
  uint32_t buf32[sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t)];
  pa_qti_effect_param_t *values = NULL;
  if (nullptr == sink_effect_handle_) {
    r = Create();
    if (r < 0) {
      return r;
    }
  }
  if ((strength < min_strength_) || (strength > max_strength_)) {
    ADK_LOG_ERROR("Line %d Bassboost::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("Invalid strength value %d!\n ", strength);
    return r;
  }
  values = reinterpret_cast<pa_qti_effect_param_t *>(buf32);
  values->psize = sizeof(int32_t);
  values->vsize = sizeof(int32_t);
  *(int32_t *)values->data = BASSBOOST_PARAM_STRENGTH;
  int32_t tmp = (static_cast<int32_t> (strength));
  memcpy((values->data + values->psize), &tmp, values->vsize);
  pa2.lock();
  r = pa_qti_effect_command(sink_effect_handle_, PA_QTI_EFFECT_CMD_SET_PARAM,
                            array_size, static_cast<void *>(values), reply_size,
                            reply_data);
  pa2.unlock();
  if (r < 0) {
    ADK_LOG_ERROR("Line %d Bassboost::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("Failed %d\n", r);
  } else {
    strength_ = strength;
    if (effect_controller_->GetAudioManger().Save(
            kbb_strength, static_cast<int>(strength_))) {
      ADK_LOG_INFO("Bassboost saved strength to database\n");
    } else {
      ADK_LOG_DEBUG("Bassboost Unable to save strength to database\n");
    }
  }
  return r;
}

// get strength from server and update member variable strenght_
// if failed to get strength from server returns error
int Bassboost::GetStrength() {
  int r = -1;
  if (nullptr == sink_effect_handle_) {
    r = 0;
    ADK_LOG_INFO(
        "Line %d Bassboost::%s ,sink_effect_handle_ is NULL, using stored "
        "strength \n",
        __LINE__, __func__);
    // value stored in memeber variabe strength_ will be used
  } else {
    if (is_offload_ == false) Offload(sink_effect_handle_);
    uint32_t cmd_size = sizeof(pa_qti_effect_param_t) + sizeof(uint32_t);
    uint32_t reply_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(uint32_t);
    int cmd_code;
    void *value;
    int offset;
    uint32_t arr2[sizeof(pa_qti_effect_param_t) + 2 * sizeof(uint32_t)];
    pa_qti_effect_param_t *cmd_data = new pa_qti_effect_param_t[cmd_size];
    pa_qti_effect_param_t *reply_data;

    cmd_code = BASSBOOST_PARAM_STRENGTH;
    cmd_data->psize = sizeof(int32_t);
    cmd_data->vsize = sizeof(int32_t);
    memcpy(cmd_data->data, &cmd_code, sizeof(int32_t));
    reply_data = reinterpret_cast<pa_qti_effect_param_t *>(arr2);
    reply_data->psize = sizeof(int32_t);
    reply_data->vsize = sizeof(int32_t);
    pa2.lock();
    r = pa_qti_effect_command(sink_effect_handle_, PA_QTI_EFFECT_CMD_GET_PARAM,
                              cmd_size, static_cast<void *>(cmd_data),
                              reply_size, static_cast<void *>(reply_data));
    pa2.unlock();
    delete[] cmd_data;

    if (r < 0) {
      ADK_LOG_ERROR("Line %d Bassboost::%s pa_qti_effect_command failed %d\n",
                    __LINE__, __func__, r);
      return r;
    }

    offset = ((reply_data->psize - 1) / sizeof(int32_t) + 1) * sizeof(int32_t);
    value = reply_data->data + offset;
    uint16_t tmp = (*static_cast<uint32_t *>(value));
    if (tmp >= min_strength_ && tmp <= max_strength_) {
      strength_ = tmp;
    }
    ADK_LOG_DEBUG("Bassboost::%s GetStrength success , strength is %u",
                  __func__, strength_);
  }
  return r;
}

// Range is fix and can't be queried from server
// This function just print Range
int Bassboost::GetRange() {
  ADK_LOG_INFO("Line %d Bassboost::%s [%u, %u]\n ", __LINE__, __func__,
               min_strength_, max_strength_);
  return 0;
}

// method call exposed on user bus
// takes strength as arument and enable bassboost with given strength
int Bassboost::method_enable(sd_bus_message *reply, void *userdata,
                             sd_bus_error *error) {
  Bassboost *bb = static_cast<Bassboost *>(userdata);
  int r = -1;
  uint16_t strength;
  r = sd_bus_message_read(reply, "q", &strength);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d Bassboost::%s Failed to read message\n ", __LINE__,
                  __func__);
    return sd_bus_reply_method_return(reply, NULL);
  }
  bb->Enable();
  bb->SetStrength(strength);
  return sd_bus_reply_method_return(reply, NULL);
}

// Exposed on user bus, reply message takes state of Bassbosst effect,
// ture->Enable, false->Disbaled
int Bassboost::property_get_enabled(sd_bus *bus, const char *path,
                                    const char *interface, const char *property,
                                    sd_bus_message *reply, void *userdata,
                                    sd_bus_error *error) {
  Bassboost *bb = static_cast<Bassboost *>(userdata);
  // No API availabe to query enable status of effect.
  // returning a stored value of enable
  return sd_bus_message_append(reply, "b", bb->enabled_);
}

// Exposed on user bus, takes boolean arugment and Enable/Disbale Bassboost
// Effect
int Bassboost::property_set_enabled(sd_bus *bus, const char *path,
                                    const char *interface, const char *property,
                                    sd_bus_message *reply, void *userdata,
                                    sd_bus_error *error) {
  Bassboost *bb = static_cast<Bassboost *>(userdata);
  int r = -1;
  int enable;
  r = sd_bus_message_read(reply, "b", &enable);
  if (r < -1) {
    ADK_LOG_ERROR("Line %d Bassboost::%s Failed to read message\n ", __LINE__,
                  __func__);
    return r;
  }
  ADK_LOG_DEBUG("Line %d Bassboost::%s enable passed is %s\n ", __LINE__,
                __func__, enable ? "true" : "false");
  if (enable) {
    if (bb->Enable() < 0) return -1;
  } else {
    if (bb->Disable() < 0) return -1;
  }
  if (bb->effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(bb->effect_controller_->GetDbusConn(),
                                   BASSBOOST_DBUS_OBJ_PATH,
                                   BASSBOOST_DBUS_IF_NAME, "Enabled", NULL);
  }
  return sd_bus_reply_method_return(reply, NULL);
}

// Exposed on user bus, reply message takes range of strength
// return a array of two element , where element is a pair of {string,variant}
// here variant is uint16_t
int Bassboost::property_get_range(sd_bus *bus, const char *path,
                                  const char *interface, const char *property,
                                  sd_bus_message *reply, void *userdata,
                                  sd_bus_error *error) {
  Bassboost *bb = static_cast<Bassboost *>(userdata);
  bb->GetRange();

  // return sd_bus_message_append(reply, "a{sv}", 2, "Min", "q",
  // bb->min_strength_, "Max", "q", bb->max_strength_);
  int r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "{sv}");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container type array failed: %d - %s\n",
                  __LINE__, r, strerror(-r));
    return r;
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container type dict entry failed: %d - %s\n",
                  __LINE__, r, strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 's', "Min");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "q");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container type variant failed: %d - %s\n",
                  __LINE__, r, strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 'q', &(bb->min_strength_));
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container variant failed: %d - %s\n", __LINE__,
                  r, strerror(-r));
    return r;
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container dict failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 's', "Max");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "q");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 'q', &(bb->max_strength_));
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  return 0;
}

// Exposed on user bus , sd_bus_message reply appends element of type uint16_t
int Bassboost::property_get_strength(sd_bus *bus, const char *path,
                                     const char *interface,
                                     const char *property,
                                     sd_bus_message *reply, void *userdata,
                                     sd_bus_error *error) {
  Bassboost *bb = static_cast<Bassboost *>(userdata);
  bb->GetStrength();
  return sd_bus_message_append(reply, "q", bb->strength_);
}

// Exposed on user bus, takes value of type uint16_t as argument
int Bassboost::property_set_strength(sd_bus *bus, const char *path,
                                     const char *interface,
                                     const char *property,
                                     sd_bus_message *reply, void *userdata,
                                     sd_bus_error *error) {
  Bassboost *bb = static_cast<Bassboost *>(userdata);
  int r = -1;
  uint16_t strength;
  r = sd_bus_message_read(reply, "q", &strength);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d Bassboost::%s unable to read message %d\n ",
                  __LINE__, __func__, r);
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = bb->SetStrength(strength);
  if (bb->effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(bb->effect_controller_->GetDbusConn(),
                                   BASSBOOST_DBUS_OBJ_PATH,
                                   BASSBOOST_DBUS_IF_NAME, "Strength", NULL);
  }
  return sd_bus_reply_method_return(reply, NULL);
}
