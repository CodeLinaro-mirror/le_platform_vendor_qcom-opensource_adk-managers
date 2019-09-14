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

#include <fstream>
#include <iostream>
#include <mutex>
#include <tuple>
#include "adk/ipc/servicefactory.h"
#include "adk/log.h"
#include "effect-controller.h"
// #define ADK_LOG_BACKEND ADK_LOG_BACKEND_SYSLOG
using namespace std::placeholders;
std::mutex pa4;

const sd_bus_vtable PresetReverb::presetreverb_dbus_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("Enable", "s", NULL, PresetReverb::method_enable, 0),
    SD_BUS_WRITABLE_PROPERTY("Enabled", "b", PresetReverb::property_get_enabled,
                             PresetReverb::property_set_enabled, 0,
                             SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("CurrentPreset", "s",
                             PresetReverb::property_get_currentpreset,
                             PresetReverb::property_set_currentpreset, 0,
                             SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Presets", "as", PresetReverb::property_get_presets, 0,
                    SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_VTABLE_END};

PresetReverb::PresetReverb(EffectsController *effect_controller)
    : effect_controller_{effect_controller} {
  ADK_LOG_DEBUG("%s", __func__);
  sink_effect_handle_ = nullptr;
  effect_id_ = {
      std::pair<std::string, uint32_t>("None", REVERB_PRESET_NONE),
      std::pair<std::string, uint32_t>("SmallRoom", REVERB_PRESET_SMALLROOM),
      std::pair<std::string, uint32_t>("MediumRoom", REVERB_PRESET_MEDIUMROOM),
      std::pair<std::string, uint32_t>("LargeRoom", REVERB_PRESET_LARGEROOM),
      std::pair<std::string, uint32_t>("MediumHall", REVERB_PRESET_MEDIUMHALL),
      std::pair<std::string, uint32_t>("LargeHall", REVERB_PRESET_LARGEHALL),
      std::pair<std::string, uint32_t>("Plate", REVERB_PRESET_PLATE),
  };
  cur_preset_ = REVERB_PRESET_NONE;
  enabled_ = 0;
}

int PresetReverb::Init() {
  SetPropertiesFromDB();
  if (effect_controller_->GetDbusConn()) {
    int r =
        sd_bus_add_object_vtable(effect_controller_->GetDbusConn(), NULL,
                                 PRESETREVERB_DBUS_OBJ_PATH,  // object path
                                 PRESETREVERB_DBUS_IF_NAME,   // interface name
                                 presetreverb_dbus_vtable, this);

    if (r < 0) {
        ADK_LOG_ERROR(
            "EffectsController::%s PresetReverb VTable creation failed\n ",
            __func__);
    } else {
        ADK_LOG_DEBUG(
            "EffectsController::%s PresetReverb VTable creation success \n ",
            __func__);
        sd_bus_emit_object_added(effect_controller_->GetDbusConn(),
            PRESETREVERB_DBUS_OBJ_PATH);
    }
  }

  return 0;
}

void PresetReverb::SetPropertiesFromDB() {
  int enable = 0;
  int preset = 0;
  if (effect_controller_->GetAudioManger().Load(kpr_enabled, &enable)) {
    ADK_LOG_INFO("Initial enabled: %d\n", enable);
    if (enable == 1)
      Enable();
    else
      Disable();
  } else {
    ADK_LOG_INFO("Unable to load initial enabled_ from database\n");
  }

  if (effect_controller_->GetAudioManger().Load(kpr_cur_preset, &preset)) {
    ADK_LOG_INFO("Initial preset : %d\n", preset);
    if (preset > 0)
      SetCurPreset(preset);
  } else {
    ADK_LOG_INFO("Unable to load initial cur_preset from database\n");
  }

}

int PresetReverb::Create() {
  sink_effect_handle_ = pa_qti_sink_effect_create(
      SL_IID_INS_PRESETREVERB_UUID, effect_controller_->GetSinkId());
  if (sink_effect_handle_ == nullptr) {
    ADK_LOG_ERROR(
        "Line %d PresetReverb::%s PresetReverb pa_qti_effect_create failed\n",
        __LINE__, __func__);
    return -1;
  }
  ADK_LOG_DEBUG("PresetReverb::%s success sink_effect_handle_ %p \n", __func__,
                sink_effect_handle_);
  return 0;
}

int PresetReverb::Release() {
  int r = Disable();
  if (r < 0) {
    ADK_LOG_ERROR("Line %d PresetReverb::%s Disable failed\n", __LINE__,
                  __func__);
    return r;
  }
  r = pa_qti_sink_effect_release(sink_effect_handle_);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d PresetReverb::%s failed\n", __LINE__, __func__);
    return r;
  }
  sink_effect_handle_ = nullptr;
  return r;
}

int PresetReverb::Enable() {
  ADK_LOG_INFO("Line %d PresetReverb::%s \n ", __LINE__, __func__);

  uint32_t reply_size = sizeof(int);
  int data = -1, r = -1;
  void *reply_data = static_cast<void *>(&data);
  if (sink_effect_handle_ == nullptr) {
    r = Create();
    if (r < 0) return r;
  }
  if (enabled_ == 1) {
    ADK_LOG_DEBUG("PresetReverb::%s Already Enabled\n", __func__);
    return 0;
  }
  pa4.lock();
  r = pa_qti_effect_command(sink_effect_handle_, PA_QTI_EFFECT_CMD_ENABLE, 0,
                            NULL, reply_size, reply_data);
  pa4.unlock();
  if (r < 0) {
    ADK_LOG_ERROR("Line %d PresetReverb::%s failed %d\n ", __LINE__, __func__,
                  r);
  } else {
    enabled_ = 1;
  }
  if (effect_controller_->GetAudioManger().Save(kpr_enabled, enabled_)) {
    ADK_LOG_INFO("PresetReverb enabled saved in database\n");
  } else {
    ADK_LOG_ERROR("PresetReverb Unable to save enabled_ to database\n");
  }
  return r;
}

int PresetReverb::Disable() {
  uint32_t reply_size = sizeof(int);
  int data = -1, r = -1;
  void *reply_data = static_cast<void *>(&data);
  if (sink_effect_handle_ == nullptr) {
    ADK_LOG_DEBUG("Line %d PresetReverb::%s sink_effect_handle_ is NULL %d\n ",
                  __LINE__, __func__, r);
    return -1;
  }
  if (enabled_ == 0) {
    ADK_LOG_DEBUG("PresetReverb::%s Already Enabled\n", __func__);
    return -1;
  }
  pa4.lock();
  r = pa_qti_effect_command(sink_effect_handle_, PA_QTI_EFFECT_CMD_DISABLE, 0,
                            NULL, reply_size, reply_data);
  pa4.unlock();
  if (r < 0) {
    ADK_LOG_ERROR("Line %d PresetReverb::%s failed %d\n ", __LINE__, __func__,
                  r);
    enabled_ = 1;
  } else {
    enabled_ = 0;
  }
  if (effect_controller_->GetAudioManger().Save(kpr_enabled, enabled_)) {
    ADK_LOG_INFO("PresetReverb enabled saved in database\n");
  } else {
    ADK_LOG_ERROR("PresetReverb Unable to save enabled_ to database\n");
  }
  return r;
}

int PresetReverb::SetCurPreset(uint32_t preset) {
  ADK_LOG_INFO("Line %d PresetReverb::%s \n ", __LINE__, __func__);
  uint32_t reply_size = sizeof(int);
  int data = -1, r = -1;
  void *reply_data = reinterpret_cast<void *>(&data);
  uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
  // buf32[array_size]
  uint32_t buf32[sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t)];
  pa_qti_effect_param_t *values = nullptr;
  if (sink_effect_handle_ == nullptr) {
    ADK_LOG_ERROR("Line %d PresetReverb::%s sink_effect_handle_ is NULL ",
                  __LINE__, __func__);
    r = Create();
    if (r < 0) return r;
  }
  if ((preset < REVERB_PRESET_NONE) || (preset > REVERB_PRESET_LAST)) {
    ADK_LOG_ERROR("Line %d PresetReverb::%s: invalid preset!\n ", __LINE__,
                  __func__);
    return r;
  }
  values = reinterpret_cast<pa_qti_effect_param_t *>(buf32);
  values->psize = sizeof(int32_t);
  values->vsize = sizeof(int32_t);
  *(int32_t *)values->data = REVERB_PARAM_PRESET;
  memcpy((values->data + values->psize), &preset, values->vsize);
  pa4.lock();
  r = pa_qti_effect_command(sink_effect_handle_, PA_QTI_EFFECT_CMD_SET_PARAM,
                            array_size, static_cast<void *>(&values),
                            reply_size, reply_data);
  pa4.unlock();
  if (r < 0) {
    ADK_LOG_ERROR("Line %d PresetReverb::%s: failed!\n ", __LINE__, __func__);
  } else {
    cur_preset_ = preset;
    UpdatePresetChange();
  }
  if (effect_controller_->GetAudioManger().Save(
          kpr_cur_preset, static_cast<int>(cur_preset_))) {
    ADK_LOG_INFO("PresetReverb saved cur_preset\n");
  } else {
    ADK_LOG_ERROR("PresetReverb Failed to save cur_preset in database\n");
  }
  return r;
}

int PresetReverb::GetCurPreset() {
  ADK_LOG_INFO("PresetReverb::%s, current preset is %u", __func__, cur_preset_);
  return 0;
}

void PresetReverb::AddListeners() {
  effect_controller_->GetAudioManger().AddMessageListener(
      AdkMessage::kAudioReverbPresetNext,
      std::bind(&PresetReverb::HandleNextPreset, this, _1));
  effect_controller_->GetAudioManger().AddMessageListener(
      AdkMessage::kAudioReverbPresetPrev,
      std::bind(&PresetReverb::HandlePrevPreset, this, _1));
  effect_controller_->GetAudioManger().AddMessageListener(
      AdkMessage::kAudioReverbPresetSet,
      std::bind(&PresetReverb::HandleSetPreset, this, _1));
}

void PresetReverb::HandleNextPreset(const AdkMessage &command) {
  int preset = cur_preset_ + 1;
  if (preset > REVERB_PRESET_LAST) preset = REVERB_PRESET_NONE;
  SetCurPreset(preset);
}

void PresetReverb::HandlePrevPreset(const AdkMessage &command) {
  int preset = cur_preset_ - 1;
  if (preset < REVERB_PRESET_NONE) preset = REVERB_PRESET_LAST;
  SetCurPreset(preset);
}

void PresetReverb::HandleSetPreset(const AdkMessage &command) {
  int32_t value = command.audio_reverb_preset_set().preset();
  ADK_LOG_ERROR("Line %d PresetReverb::%s preset %d!\n ", __LINE__,
                  __func__, value);
  if ((value < REVERB_PRESET_NONE) || (value > REVERB_PRESET_LAST)) {
    ADK_LOG_ERROR("Line %d PresetReverb::%s invalid preset!\n ", __LINE__,
                  __func__);
    return;
  }
  SetCurPreset(value);
}

void PresetReverb::UpdatePresetChange() {
  AdkMessage message;
  auto mutable_message = message.mutable_audio_reverb_preset_updated();
  mutable_message->set_preset(cur_preset_);
  effect_controller_->GetAudioManger().SendMessageSignal(
      message);
  ADK_LOG_DEBUG("Line %d PresetReverb::%s preset = %d", __LINE__, __func__,
                cur_preset_);
#ifdef HAVE_SYSTEMD
  if (effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(
        effect_controller_->GetDbusConn(), PRESETREVERB_DBUS_OBJ_PATH,
        PRESETREVERB_DBUS_IF_NAME, "pr_preset", NULL);
  }
#endif
}

int PresetReverb::method_enable(sd_bus_message *reply, void *userdata,
                                sd_bus_error *error) {
  ADK_LOG_INFO("Line %d PresetReverb::%s \n ", __LINE__, __func__);
  PresetReverb *pr = static_cast<PresetReverb *>(userdata);
  uint32_t preset = 0;
  int r = -1;
  char *in_preset;
  /* Read the parameters */
  r = sd_bus_message_read(reply, "s", &in_preset);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d PresetReverb::%s failed to read message %r\n ",
                  __LINE__, __func__, r);
    return r;
  }
  if (pr->effect_id_.find(in_preset) != pr->effect_id_.end()) {
    preset = pr->effect_id_[in_preset];
  } else {
    ADK_LOG_ERROR(
        "%s: effect_id entered is wrong, enter correct effect_id for example "
        "\"EQ_PRESET_NORMAL\" \n ",
        __func__);
    return r;
  }
  r = pr->Enable();
  r = pr->SetCurPreset(preset);
  return sd_bus_reply_method_return(reply, NULL);
}

int PresetReverb::property_get_enabled(sd_bus *bus, const char *path,
                                       const char *interface,
                                       const char *property,
                                       sd_bus_message *reply, void *userdata,
                                       sd_bus_error *error) {
  PresetReverb *pr = static_cast<PresetReverb *>(userdata);
  return sd_bus_message_append(reply, "b", pr->enabled_);
}

int PresetReverb::property_set_enabled(sd_bus *bus, const char *path,
                                       const char *interface,
                                       const char *property,
                                       sd_bus_message *reply, void *userdata,
                                       sd_bus_error *error) {
  PresetReverb *pr = static_cast<PresetReverb *>(userdata);
  int r = -1;
  int enable;
  if (pr->sink_effect_handle_ == nullptr) {
    ADK_LOG_ERROR("Line %d PresetReverb::%s sink_effect_handle_ is NULL ",
                  __LINE__, __func__);
    return -1;
  }
  r = sd_bus_message_read(reply, "b", &enable);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d PresetReverb::%s Failed to read message\n ",
                  __LINE__, __func__);
    return r;
  }
  if (enable) {
    if (pr->Enable() < 0) return -1;
  } else {
    if (pr->Disable() < 0) return -1;
  }
  if (pr->effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(pr->effect_controller_->GetDbusConn(),
                                   PRESETREVERB_DBUS_OBJ_PATH,
                                   PRESETREVERB_DBUS_IF_NAME, "Enabled", NULL);
  }
  return sd_bus_reply_method_return(reply, NULL);
}

int PresetReverb::property_get_currentpreset(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
  PresetReverb *pr = static_cast<PresetReverb *>(userdata);
  pr->GetCurPreset();
  auto it = pr->effect_id_.begin();
  for (int j = 0; it != pr->effect_id_.end() && it->second != pr->cur_preset_;
       ++it, ++j) {
  }
  return sd_bus_message_append(reply, "s", (it->first).c_str());
}

int PresetReverb::property_set_currentpreset(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
  PresetReverb *pr = static_cast<PresetReverb *>(userdata);
  uint32_t preset = 0;
  char *in_preset;
  /* Read the parameters */
  int r = sd_bus_message_read(reply, "s", &in_preset);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d PresetReverb::%s failed to read message\n ",
                  __LINE__, __func__);
    return sd_bus_reply_method_return(reply, NULL);
  }
  if (pr->effect_id_.find(in_preset) != pr->effect_id_.end()) {
    preset = pr->effect_id_[in_preset];
  } else {
    ADK_LOG_ERROR(
        "%s: effect_id entered is wrong, enter correct effect_id for example "
        "\"Nome\" \n ",
        __func__);
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = pr->SetCurPreset(preset);
  if (pr->effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(pr->effect_controller_->GetDbusConn(),
                                   PRESETREVERB_DBUS_OBJ_PATH,
                                   PRESETREVERB_DBUS_IF_NAME, "CurrentPreset", NULL);
  }
  return sd_bus_reply_method_return(reply, NULL);
}

int PresetReverb::property_get_presets(sd_bus *bus, const char *path,
                                       const char *interface,
                                       const char *property,
                                       sd_bus_message *reply, void *userdata,
                                       sd_bus_error *error) {
  PresetReverb *pr = static_cast<PresetReverb *>(userdata);
  int r = sd_bus_message_open_container(reply, 'a', "s");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d PresetReverb::%s failed to open container\n ",
                  __LINE__, __func__);
    return r;
  }
  for (auto it = pr->effect_id_.begin(); it != pr->effect_id_.end(); ++it) {
    r = sd_bus_message_append(reply, "s", (it->first).c_str());
    if (r < 0) {
      ADK_LOG_ERROR("Line %d PresetReverb::%s failed to append message\n ",
                    __LINE__, __func__);
      return r;
    }
    ADK_LOG_INFO("Line %d PresetReverb::%s appened %s\n ", __LINE__, __func__,
                 (it->first).c_str());
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d PresetReverb::%s failed to close container\n ",
                  __LINE__, __func__);
    return r;
  }
  return r;
}
