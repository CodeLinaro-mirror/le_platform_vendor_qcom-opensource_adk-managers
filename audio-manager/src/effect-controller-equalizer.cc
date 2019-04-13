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

using namespace std::placeholders;
std::mutex pa3;

const sd_bus_vtable Equalizer::equalizer_dbus_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("Enable", "s", NULL, Equalizer::method_enable, 0),
    SD_BUS_METHOD("GetPresetDetails", "s", "a{sv}",
                  Equalizer::method_getpresetdetails, 0),
    SD_BUS_METHOD("SetCustomProperty", "an", NULL,
                  Equalizer::method_setcustomproperty, 0),
    SD_BUS_WRITABLE_PROPERTY("Enabled", "b", Equalizer::property_get_enabled,
                             Equalizer::property_set_enabled, 0,
                             SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("CurrentPreset", "s",
                             Equalizer::property_get_currentpreset,
                             Equalizer::property_set_currentpreset, 0,
                             SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Presets", "as", Equalizer::property_get_presets, 0,
                    SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Property", "a{sv}", Equalizer::property_get_property, 0,
                    SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_VTABLE_END};

Equalizer::Equalizer(EffectsController *effect_controller)
    : effect_controller_{effect_controller} {
  ADK_LOG_DEBUG("Equalizer::%s", __func__);
  sink_effect_handle_ = nullptr;
  effect_id_ = {
      std::pair<std::string, uint32_t>("Normal", EQ_PRESET_NORMAL),
      std::pair<std::string, uint32_t>("Classical", EQ_PRESET_CLASSICAL),
      std::pair<std::string, uint32_t>("Dance", EQ_PRESET_DANCE),
      std::pair<std::string, uint32_t>("Flat", EQ_PRESET_FLAT),
      std::pair<std::string, uint32_t>("Folk", EQ_PRESET_FOLK),
      std::pair<std::string, uint32_t>("HeavyMetal", EQ_PRESET_HEAVY_METAL),
      std::pair<std::string, uint32_t>("HipHop", EQ_PRESET_HIPHOP),
      std::pair<std::string, uint32_t>("Jazz", EQ_PRESET_JAZZ),
      std::pair<std::string, uint32_t>("Pop", EQ_PRESET_POP),
      std::pair<std::string, uint32_t>("Rock", EQ_PRESET_ROCK),
      std::pair<std::string, uint32_t>("Fx-Booster", EQ_PRESET_FX_BOOSTER),
      std::pair<std::string, uint32_t>("Last", EQ_PRESET_LAST)};
  is_offload_ = false;
  is_custom_ = false;
  cur_preset_ = 0;
  enabled_ = 0;
  num_bands_ = 5;
  cur_band_level_.reserve(num_bands_);
  center_frequency_.reserve(num_bands_);
  supported_band_level_.min = -1500;
  supported_band_level_.max = 1500;
}

int Equalizer::Init() {
  bool enabled;
  if (effect_controller_->GetAudioManger().Load(keq_enabled, &enabled)) {
    if (enabled == 1)
      Enable();
    else
      Disable();
  } else {
    ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("Unable to load initial enabled from DB\n");
  }
  int preset = 0;
  bool is_custom = false;
  if (effect_controller_->GetAudioManger().Load(keq_custom, &is_custom)) {
    ADK_LOG_INFO("Initial is_custom : %d\n", is_custom);
  } else {
    ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("Unable to load initial cur_preset from DB\n");
  }
  if (!is_custom) {
    if (effect_controller_->GetAudioManger().Load(keq_cur_preset, &preset)) {
      ADK_LOG_INFO("Initial cur_preset : %d\n", preset);
      if (preset > 0) SetCurPreset(preset);
    } else {
      ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
      ADK_LOG_ERROR("Unable to load initial cur_preset from DB\n");
    }
  } else {
    if (effect_controller_->GetAudioManger().Load(keq_bands,
                                                  &str_band_level_)) {
      if (str_band_level_ != "") {
        std::string temp;
        std::stringstream check1(str_band_level_);
        int i = 0;
        std::vector<int16_t> tmp_band_level;
        getline(check1, temp, ',');
        while (getline(check1, temp, ',')) {
          ADK_LOG_INFO("DB band[%d] = %d\n", i++, std::stoi(temp));
          tmp_band_level.push_back(std::stoi(temp));
        }
        SetCustomProperty(tmp_band_level);
      }
    } else {
      ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
      ADK_LOG_ERROR("Unable to load initial bands from database\n");
    }
  }
  if (effect_controller_->GetDbusConn()) {
    int r = sd_bus_add_object_vtable(effect_controller_->GetDbusConn(), NULL,
                                     EQUALIZER_DBUS_OBJ_PATH,  // object path
                                     EQUALIZER_DBUS_IF_NAME,   // interface name
                                     equalizer_dbus_vtable, this);

    if (r < 0) {
      ADK_LOG_ERROR("EffectsController::%s ", __func__);
      ADK_LOG_ERROR("Equalizer VTable creation failed\n");
    } else {
      ADK_LOG_DEBUG("EffectsController::%s ", __func__);
      ADK_LOG_DEBUG("Equalizer VTable creation success \n");
    }
  }
  return 0;
}

int Equalizer::Offload(pa_qti_effect_handle_t effect_handle) {
  uint32_t cmd_size = sizeof(pa_qti_effect_offload_param_t);
  uint32_t reply_size = sizeof(uint32_t);
  void *reply_data = static_cast<void *>(malloc(reply_size));
  int r = -1;
  // pa_qti_effect_offload_param_t[cmd_size]
  pa_qti_effect_offload_param_t *cmd_data =
      new pa_qti_effect_offload_param_t[sizeof(pa_qti_effect_offload_param_t)];
  cmd_data->isOffload = true;
  cmd_data->ioHandle = 0;
  pa3.lock();
  r = pa_qti_effect_command(effect_handle, PA_QTI_EFFECT_CMD_OFFLOAD, cmd_size,
                            static_cast<void *>(cmd_data), reply_size,
                            reply_data);
  pa3.unlock();
  delete[] cmd_data;
  free(reply_data);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d Bassboost::%s ", __func__, __LINE__);
    ADK_LOG_ERROR("Failed to set Offload\n");
    is_offload_ = false;
    return r;
  }
  is_offload_ = true;
  return r;
}

int Equalizer::Create() {
  pa3.lock();
  sink_effect_handle_ = pa_qti_sink_effect_create(
      SL_IID_EQUALIZER_UUID, effect_controller_->GetSinkId());
  pa3.unlock();
  if (nullptr == sink_effect_handle_) {
    ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("pa_qti_effect_create failed\n");
    return -1;
  }
  ADK_LOG_DEBUG("Equalizer::%s ", __func__);
  ADK_LOG_DEBUG("success sink_effect_handle_ %p \n", sink_effect_handle_);
  return 0;
}

int Equalizer::Release() {
  int r = Disable();
  if (r < 0) return r;
  pa3.lock();
  r = pa_qti_sink_effect_release(sink_effect_handle_);
  pa3.unlock();
  if (r < 0) {
    ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("pa_qti_sink_effect_release failed %d", r);
    return r;
  }
  sink_effect_handle_ = nullptr;
  return r;
}

int Equalizer::Enable() {
  uint32_t reply_size = sizeof(int);
  int data = -1, r = -1;
  void *reply_data = static_cast<void *>(&data);
  if (nullptr == sink_effect_handle_) {
    r = Create();
    if (r < 0) return r;
  }
  if (enabled_ == 1) {
    ADK_LOG_DEBUG("Equalizer::%s Already Enabled\n", __func__);
    return 0;
  }
  pa3.lock();
  r = pa_qti_effect_command(sink_effect_handle_, PA_QTI_EFFECT_CMD_ENABLE, 0,
                            NULL, reply_size, reply_data);
  pa3.unlock();
  if (r < 0) {
    ADK_LOG_ERROR("Line %d Equalizer::%s failed \n ", __LINE__, __func__);
    enabled_ = 0;
  } else {
    enabled_ = 1;
  }

  if (effect_controller_->GetAudioManger().Save(keq_enabled, enabled_))
    ADK_LOG_INFO("Equalizer saved enabled to database\n");
  else
    ADK_LOG_ERROR("Equalizer Unable to save enabled to database\n");
  return r;
}

int Equalizer::Disable() {
  uint32_t reply_size = sizeof(int);
  int data = -1, r = -1;
  void *reply_data = static_cast<void *>(&data);
  if (nullptr == sink_effect_handle_) {
    ADK_LOG_DEBUG("Equalizer::%s sink_effect_handle_ is NULL ", __func__);
    return 0;
  }
  if (enabled_ == 0) {
    ADK_LOG_DEBUG("Equalizer::%s Already Disable\n", __func__);
    return 0;
  }
  pa3.lock();
  r = pa_qti_effect_command(sink_effect_handle_, PA_QTI_EFFECT_CMD_DISABLE, 0,
                            NULL, reply_size, reply_data);
  pa3.unlock();
  if (r < 0) {
    ADK_LOG_ERROR("Line %d Equalizer::%s failed \n ", __LINE__, __func__);
    enabled_ = 1;
  } else {
    enabled_ = 0;
  }
  if (effect_controller_->GetAudioManger().Save(keq_enabled, enabled_))
    ADK_LOG_INFO("Equalizer saved enabled to database\n");
  else
    ADK_LOG_ERROR("Equalizer Unable to save enabled to database\n");
  return r;
}

int Equalizer::SetCurPreset(uint32_t preset) {
  uint32_t reply_size = sizeof(int);
  int data = -1, r = -1;
  void *reply_data = static_cast<void *>(&data);
  uint32_t array_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t);
  // buf32[array_size]
  uint32_t buf32[sizeof(pa_qti_effect_param_t) + 2 * sizeof(int32_t)];
  pa_qti_effect_param_t *values = NULL;
  if (nullptr == sink_effect_handle_) {
    r = Create();
    if (r < 0) return r;
  }
  if ((preset < EQ_PRESET_NORMAL) || (preset > EQ_PRESET_LAST)) {
    ADK_LOG_DEBUG("Line %d Equalizer::%s ", __LINE__, __func__);
    if (preset == EQ_PRESET_CUSTOM)
      ADK_LOG_DEBUG("custom preset!\n ");
    else
      ADK_LOG_ERROR("invalid preset!\n ");
    return -1;
  }
  values = reinterpret_cast<pa_qti_effect_param_t *>(buf32);
  values->psize = sizeof(int32_t);
  values->vsize = sizeof(int32_t);
  *(int32_t *)values->data = EQ_PARAM_CUR_PRESET;
  memcpy((values->data + values->psize), &preset, values->vsize);
  ADK_LOG_ERROR("Line %d Equalizer::%s preset %d", __LINE__, __func__, preset);
  pa3.lock();
  r = pa_qti_effect_command(sink_effect_handle_, PA_QTI_EFFECT_CMD_SET_PARAM,
                            array_size, static_cast<void *>(values), reply_size,
                            reply_data);
  pa3.unlock();
  if (r < 0) {
    ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("pa_qti_effect_command failed %d - %s\n ", r, strerror(-r));
  } else {
    cur_preset_ = preset;
    UpdatePresetChange();
    ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
    if (effect_controller_->GetAudioManger().Save(
            keq_cur_preset, static_cast<int>(cur_preset_))) {
      ADK_LOG_INFO("Equalizer current preset saved to database\n");
    } else {
      ADK_LOG_ERROR("Equalizer failed  to save cur_preset to database\n");
    }
  }
  return r;
}

int Equalizer::GetCurPreset() {
  int r = -1;
  if (nullptr == sink_effect_handle_) {
    r = 0;
    ADK_LOG_DEBUG("Equalizer effect_handle_ is NULL\n");
    ADK_LOG_INFO("returning stored preset \n");
  } else {
    if (is_offload_ == false) Offload(sink_effect_handle_);
    uint32_t cmd_size = sizeof(pa_qti_effect_param_t) + sizeof(uint32_t);
    uint32_t reply_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(uint32_t);
    uint32_t arr2[sizeof(pa_qti_effect_param_t) + 2 * sizeof(uint32_t)];
    int cmd_code;
    void *value;
    int offset;

    pa_qti_effect_param_t *cmd_data = new pa_qti_effect_param_t[cmd_size];
    pa_qti_effect_param_t *reply_data;

    cmd_code = EQ_PARAM_CUR_PRESET;
    cmd_data->psize = sizeof(int32_t);
    cmd_data->vsize = sizeof(int32_t);
    memcpy(cmd_data->data, &cmd_code, sizeof(int32_t));
    reply_data = reinterpret_cast<pa_qti_effect_param_t *>(arr2);
    reply_data->psize = sizeof(int16_t);
    reply_data->vsize = sizeof(int16_t);
    pa3.lock();
    r = pa_qti_effect_command(sink_effect_handle_, PA_QTI_EFFECT_CMD_GET_PARAM,
                              cmd_size, static_cast<void *>(cmd_data),
                              reply_size, static_cast<void *>(reply_data));
    pa3.unlock();
    delete[] cmd_data;

    if (r < 0) {
      ADK_LOG_ERROR("Line %d Equalizer::%s", __LINE__, __func__);
      ADK_LOG_ERROR("pa_qti_effect_command failed %d\n", r);
      return r;
    }

    offset = ((reply_data->psize - 1) / sizeof(int16_t) + 1) * sizeof(int16_t);
    value = reply_data->data + offset;
    uint16_t temp = (*static_cast<uint16_t *>(value));
    if (EQ_PRESET_NORMAL <= temp && temp < EQ_PRESET_LAST) {
      cur_preset_ = temp;
      is_custom_ = false;
    } else if (EQ_PRESET_CUSTOM == temp) {
      is_custom_ = true;
    }
    ADK_LOG_DEBUG("Equalizer::%s GetCurPreset success\n", __func__);
  }
  return r;
}

int Equalizer::GetPresetDetails(uint32_t preset) {
  int r = GetProperty();
  return r;
}

int Equalizer::SetCustomProperty(std::vector<int16_t> custom_band_level) {
  uint32_t reply_size = sizeof(int);
  int data = -1, r = -1, level = -1;
  void *reply_data = static_cast<void *>(&data);
  uint32_t array_size = sizeof(pa_qti_effect_param_t) + 3 * sizeof(int32_t);
  // buf32[arrau_size]
  uint32_t buf32[sizeof(pa_qti_effect_param_t) + 3 * sizeof(int32_t)];
  pa_qti_effect_param_t *values =
      reinterpret_cast<pa_qti_effect_param_t *>(buf32);
  if (nullptr == sink_effect_handle_) {
    r = Create();
    if (r < 0) return r;
  }
  str_band_level_ = "";
  values = reinterpret_cast<pa_qti_effect_param_t *>(buf32);

  values->psize = 2 * sizeof(int32_t);
  *(int32_t *)values->data = EQ_PARAM_BAND_LEVEL;

  values->vsize = sizeof(int32_t);
  for (uint16_t band_idx = 0; band_idx < num_bands_; ++band_idx) {
    level = custom_band_level[band_idx];
    if (level < supported_band_level_.min ||
        level > supported_band_level_.max) {
      ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
      ADK_LOG_ERROR("custom_band_level[%d] = %d is invalid \n", band_idx,
                    level);
      level = 0;
    }
    *((int32_t *)values->data + 1) = band_idx;
    memcpy((values->data + values->psize), &level, values->vsize);
    pa3.lock();
    r = pa_qti_effect_command(sink_effect_handle_, PA_QTI_EFFECT_CMD_SET_PARAM,
                              array_size, static_cast<void *>(values),
                              reply_size, reply_data);
    pa3.unlock();
    if (r < 0) {
      ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
      ADK_LOG_ERROR("Failed at band_idx %u \n", band_idx);
      return r;
    }
    if (cur_band_level_.capacity() > band_idx)
      cur_band_level_[band_idx] = level;
    else
      cur_band_level_.push_back(level);
    str_band_level_ = str_band_level_ + "," + std::to_string(level);
  }
  ADK_LOG_DEBUG("Line %d Equalizer::%s ", __LINE__, __func__);
  ADK_LOG_DEBUG("cur_band_level_ %s \n", str_band_level_.c_str());
  // cur_preset_ = -1;
  is_custom_ = true;
  if (effect_controller_->GetAudioManger().Save(keq_bands,
                                                str_band_level_.c_str()))
    ADK_LOG_INFO("Equalizer saved cur band levels to database\n");
  else
    ADK_LOG_DEBUG("Equalizer Unable to save cur bands to database\n");
  return r;
}

int Equalizer::GetProperty() {
  int r = -1;
  if (nullptr == sink_effect_handle_) {
    ADK_LOG_DEBUG("Equalizer effect_handle_ is NULL\n");
    ADK_LOG_INFO("returning stored property \n");
    return 0;
  } else {
    if (is_offload_ == false) Offload(sink_effect_handle_);
    uint32_t cmd_size = sizeof(pa_qti_effect_param_t) + sizeof(uint32_t);
    uint32_t reply_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(uint32_t);
    // arr2[reply_size]
    uint32_t arr2[sizeof(pa_qti_effect_param_t) + 2 * sizeof(uint32_t)];
    int cmd_code;
    void *value;
    int offset;

    pa_qti_effect_param_t *reply_data;

    // Get Number of bands
    pa_qti_effect_param_t *cmd_data = new pa_qti_effect_param_t[cmd_size];

    cmd_code = EQ_PARAM_NUM_BANDS;
    cmd_data->psize = sizeof(int32_t);
    cmd_data->vsize = sizeof(int32_t);
    memcpy(cmd_data->data, &cmd_code, sizeof(int32_t));
    reply_data = reinterpret_cast<pa_qti_effect_param_t *>(arr2);
    reply_data->psize = sizeof(int32_t);
    reply_data->vsize = sizeof(int32_t);
    pa3.lock();
    r = pa_qti_effect_command(sink_effect_handle_, PA_QTI_EFFECT_CMD_GET_PARAM,
                              cmd_size, static_cast<void *>(cmd_data),
                              reply_size, static_cast<void *>(reply_data));
    pa3.unlock();
    delete[] cmd_data;

    if (r < 0) {
      ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
      ADK_LOG_ERROR("pa_qti_effect_command failed %d\n", r);
      return r;
    }

    offset = ((reply_data->psize - 1) / sizeof(int16_t) + 1) * sizeof(int16_t);
    value = reply_data->data + offset;
    num_bands_ = (*static_cast<uint32_t *>(value));
    ADK_LOG_DEBUG("%s number of bands is %u", __func__, num_bands_);

    /* band levels range */
    cmd_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(int16_t);
    uint32_t reply_size1 = sizeof(pa_qti_effect_param_t) + 3 * sizeof(int32_t);
    uint32_t arr21[sizeof(pa_qti_effect_param_t) + 3 * sizeof(int32_t)];
    cmd_data = new pa_qti_effect_param_t[cmd_size];

    cmd_code = EQ_PARAM_LEVEL_RANGE;
    cmd_data->psize = sizeof(int32_t);
    cmd_data->vsize = sizeof(int32_t);
    memcpy(cmd_data->data, &cmd_code, sizeof(int16_t));
    reply_data = reinterpret_cast<pa_qti_effect_param_t *>(arr21);
    reply_data->psize = sizeof(int32_t);
    reply_data->vsize = 2 * sizeof(int16_t);
    pa3.lock();
    r = pa_qti_effect_command(sink_effect_handle_, PA_QTI_EFFECT_CMD_GET_PARAM,
                              cmd_size, static_cast<void *>(cmd_data),
                              reply_size, static_cast<void *>(reply_data));
    pa3.unlock();
    delete[] cmd_data;

    if (r < 0) {
      ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
      ADK_LOG_ERROR("pa_qti_effect_command failed %d\n", r);
      return r;
    }

    offset = ((reply_data->psize - 1) / sizeof(int32_t) + 1) * sizeof(int32_t);
    value = reply_data->data + offset;
    supported_band_level_.min = (*static_cast<int16_t *>(value));
    supported_band_level_.max = (*(static_cast<int16_t *>(value) + 1));
    ADK_LOG_DEBUG(
        "Equalizer::%s GetProperty success %d,\n supported_band_level_.min %d "
        "\n supported_band_level_.max %d \n",
        __func__, r, supported_band_level_.min, supported_band_level_.max);

    /*current band level*/
    cmd_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(uint32_t);

    reply_data = reinterpret_cast<pa_qti_effect_param_t *>(arr2);
    reply_data->psize = sizeof(int32_t);
    reply_data->vsize = sizeof(int32_t);
    cmd_data = new pa_qti_effect_param_t[cmd_size];
    cmd_data->psize = sizeof(uint32_t);
    cmd_data->vsize = sizeof(uint32_t);
    cmd_code = EQ_PARAM_BAND_LEVEL;
    *(uint32_t *)cmd_data->data = cmd_code;
    for (uint32_t band_idx = 0; band_idx < num_bands_; ++band_idx) {
      uint32_t temp = band_idx;
      memcpy((cmd_data->data + cmd_data->psize), &temp, sizeof(uint32_t));
      pa3.lock();
      r = pa_qti_effect_command(sink_effect_handle_,
                                PA_QTI_EFFECT_CMD_GET_PARAM, cmd_size,
                                static_cast<void *>(cmd_data), reply_size,
                                static_cast<void *>(reply_data));
      pa3.unlock();
      if (r < 0) {
        ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("failed get param at band_idx %u\n ", band_idx);
        return r;
      }
      offset =
          ((reply_data->psize - 1) / sizeof(uint32_t) + 1) * sizeof(uint32_t);
      value = reply_data->data + offset;
      int32_t band = (*static_cast<int32_t *>(value));
      if (cur_band_level_.capacity() > band_idx)
        cur_band_level_[band_idx] = band;
      else
        cur_band_level_.push_back(band);
      ADK_LOG_DEBUG("GetProperty cur_band_[%d] = %d \n", band_idx, band);
    }
    delete[] cmd_data;

    /* frequency */
    cmd_size = sizeof(pa_qti_effect_param_t) + 2 * sizeof(uint32_t);
    cmd_data = new pa_qti_effect_param_t[cmd_size];

    cmd_code = EQ_PARAM_CENTER_FREQ;
    cmd_data->psize = sizeof(int32_t);
    cmd_data->vsize = sizeof(int32_t);
    memcpy(cmd_data->data, &cmd_code, sizeof(int32_t));
    reply_data = reinterpret_cast<pa_qti_effect_param_t *>(arr2);
    reply_data->psize = sizeof(int32_t);
    reply_data->vsize = sizeof(int32_t);
    for (uint16_t band_idx = 0; band_idx < num_bands_; ++band_idx) {
      uint16_t temp = band_idx;
      memcpy(cmd_data->data + 1, &temp, sizeof(int32_t));
      pa3.lock();
      r = pa_qti_effect_command(sink_effect_handle_,
                                PA_QTI_EFFECT_CMD_GET_PARAM, cmd_size,
                                static_cast<void *>(cmd_data), reply_size,
                                static_cast<void *>(reply_data));
      pa3.unlock();
      if (r < 0) {
        ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
        ADK_LOG_ERROR("failed get param at band_idx %u\n ", band_idx);
        return r;
      }
      offset =
          ((reply_data->psize - 1) / sizeof(int32_t) + 1) * sizeof(int32_t);
      value = reply_data->data + offset;
      uint32_t frq = (*static_cast<uint32_t *>(value));
      if (center_frequency_.capacity() > band_idx)
        center_frequency_[band_idx] = frq;
      else
        center_frequency_.push_back(frq);
      ADK_LOG_DEBUG("center_frequency_[%u] = %u \n", band_idx, frq);
    }
    delete[] cmd_data;
  }
  return r;
}

void Equalizer::AddListeners() {
  effect_controller_->GetAudioManger().AddMessageListener(
      AdkMessage::kAudioEqualizerPresetNext,
      std::bind(&Equalizer::HandleNextPreset, this, _1));
  effect_controller_->GetAudioManger().AddMessageListener(
      AdkMessage::kAudioEqualizerPresetPrev,
      std::bind(&Equalizer::HandlePrevPreset, this, _1));
  effect_controller_->GetAudioManger().AddMessageListener(
      AdkMessage::kAudioEqualizerPresetSet,
      std::bind(&Equalizer::HandleSetPreset, this, _1));
}

void Equalizer::HandleNextPreset(const AdkMessage &command) {
  int preset = cur_preset_ + 1;
  if (preset > EQ_PRESET_LAST) preset = EQ_PRESET_NORMAL;
  SetCurPreset(preset);
}

void Equalizer::HandlePrevPreset(const AdkMessage &command) {
  int preset = cur_preset_ - 1;
  if (preset < EQ_PRESET_NORMAL) preset = EQ_PRESET_LAST;
  SetCurPreset(preset);
}

void Equalizer::HandleSetPreset(const AdkMessage &command) {
  int32_t value = command.audio_equalizer_preset_set().preset();
  ADK_LOG_ERROR("Line %d Equalizer::%s preset %d", __LINE__, __func__, value);
  if ((value < EQ_PRESET_NORMAL) || (value > EQ_PRESET_LAST)) {
    ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("invalid preset!\n");
    return;
  }
  SetCurPreset(value);
}

void Equalizer::UpdatePresetChange() {
  AdkMessage message;
  auto mutable_message = message.mutable_audio_equalizer_preset_updated();
  mutable_message->set_preset(cur_preset_);
  ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
  effect_controller_->GetAudioManger().SendMessageSignal(message);
  ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
#ifdef HAVE_SYSTEMD
  if (effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(effect_controller_->GetDbusConn(),
                                   EQUALIZER_DBUS_OBJ_PATH,
                                   EQUALIZER_DBUS_IF_NAME, "eq_preset", NULL);
  }
#endif
}

int Equalizer::method_enable(sd_bus_message *reply, void *userdata,
                             sd_bus_error *error) {
  Equalizer *eq = static_cast<Equalizer *>(userdata);
  char *in_preset;
  uint32_t preset;
  /* Read the parameters */
  int r = sd_bus_message_read(reply, "s", &in_preset);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("failed to read bus message\n");
    return sd_bus_reply_method_return(reply, NULL);
  }
  if (eq->effect_id_.find(in_preset) != eq->effect_id_.end()) {
    preset = eq->effect_id_[in_preset];
  } else {
    ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("Invalid Preset %s\n ", in_preset);
    return r;
  }
  r = eq->Enable();
  r = eq->SetCurPreset(preset);
  if (eq->effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(eq->effect_controller_->GetDbusConn(),
                                   EQUALIZER_DBUS_OBJ_PATH,
                                   EQUALIZER_DBUS_IF_NAME, "Enabled", NULL);
  }
  return sd_bus_reply_method_return(reply, NULL);
}

int Equalizer::method_getpresetdetails(sd_bus_message *reply1, void *userdata,
                                       sd_bus_error *error) {
  Equalizer *eq = static_cast<Equalizer *>(userdata);
  char *in_preset;
  uint32_t preset;
  sd_bus_message *reply = NULL;
  /* Read the parameters */
  int r = sd_bus_message_read(reply1, "s", &in_preset);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("Failed to read bus message %d - %s\n ", r, strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  if (eq->effect_id_.find(in_preset) != eq->effect_id_.end()) {
    preset = eq->effect_id_[in_preset];
  } else {
    ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("Invalid Preset %s\n ", in_preset);
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = eq->GetPresetDetails(preset);
  if (r < 0) return sd_bus_reply_method_return(reply, NULL);

    // r = sd_bus_message_append(
    //     reply, "a{sv}", 1,
    //     "NoOfBands", "q", eq->num_bands_,
    //     "MinBandLevel", "n", eq->supported_band_level_.min,
    //     "MaxBandLevel", "n", eq->supported_band_level_.max,
    //     "CurBand0", "u", eq->cur_band_level_[0],
    //     "CurBand1", "u", eq->cur_band_level_[1],
    //     "CurBand2", "u", eq->cur_band_level_[2],
    //     "CurBand3", "u", eq->cur_band_level_[3],
    //     "CurBand4", "u", eq->cur_band_level_[4],
    //     "CenterFrq0", "i", eq->center_frequency_[0],
    //     "CenterFrq1", "i", eq->center_frequency_[1],
    //     "CenterFrq2", "i", eq->center_frequency_[2],
    //     "CenterFrq3", "i", eq->center_frequency_[3],
    //     "CenterFrq4", "i", eq->center_frequency_[4]);
    // if (r < 0) {
    //   ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
    //   ADK_LOG_ERROR("Failed , error %d - %s\n ", r, strerror(-r));
    //   return sd_bus_reply_method_return(reply, NULL);
    // }

#if 1
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "{sv}");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container type array failed: %d - %s\n",
                  __LINE__, r, strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  // Number of Bands
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container type dict entry failed: %d - %s\n",
                  __LINE__, r, strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 's', "NumberOfBands");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "q");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container type variant failed: %d - %s\n",
                  __LINE__, r, strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 'q', &(eq->num_bands_));
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container variant failed: %d - %s\n", __LINE__,
                  r, strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container dict failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  // Minimum band level
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 's', "MinBandLevel");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "n");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 'n', &(eq->supported_band_level_.min));
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  // Minimum band level
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container type dict entry failed: %d - %s\n",
                  __LINE__, r, strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 's', "MaxBandLevel");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "n");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container type variant failed: %d - %s\n",
                  __LINE__, r, strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 'n', &(eq->supported_band_level_.max));
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container variant failed: %d - %s\n", __LINE__,
                  r, strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container dict failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  // current band level 0
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 's', "MinBandLevel");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "u");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 'u', &(eq->cur_band_level_[0]));
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  // current band level 1
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 's', "MinBandLevel");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "u");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 'u', &(eq->cur_band_level_[1]));
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  // current band level 2
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 's', "MinBandLevel");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "u");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 'u', &(eq->cur_band_level_[2]));
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  // current band level 3
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 's', "MinBandLevel");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "u");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 'u', &(eq->cur_band_level_[3]));
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  // current band level 4
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 's', "MinBandLevel");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "u");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 'u', &(eq->cur_band_level_[4]));
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  // centeral frequency 0
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 's', "MinBandLevel");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "i");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 'i', &(eq->center_frequency_[0]));
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  // center frequency 1
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 's', "MinBandLevel");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "i");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 'i', &(eq->center_frequency_[1]));
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  // center frequency 2
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 's', "MinBandLevel");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "i");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 'i', &(eq->center_frequency_[2]));
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  // center frequency level 3
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 's', "MinBandLevel");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "i");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 'i', &(eq->center_frequency_[3]));
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  // center frequency 4
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 's', "MinBandLevel");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "i");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_append_basic(reply, 'i', &(eq->center_frequency_[4]));
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d close container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return sd_bus_reply_method_return(reply, NULL);
  }
#endif
  return sd_bus_reply_method_return(reply, NULL);
}

int Equalizer::method_setcustomproperty(sd_bus_message *reply, void *userdata,
                                        sd_bus_error *error) {
  ADK_LOG_DEBUG("Line %d Equalizer::%s \n", __LINE__, __func__);
  Equalizer *eq = static_cast<Equalizer *>(userdata);
  std::vector<int16_t> custom_band_level;
  int16_t band_level;
  int r = -1;
  if (eq->sink_effect_handle_ == nullptr) {
    ADK_LOG_ERROR("Line %d Equalizer::%s sink_effect_handle_ is NULL ",
                  __LINE__, __func__);
    r = eq->Create();
    if (r < 0) return r;
  }
  r = sd_bus_message_enter_container(reply, 'a', "n");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("Failed to Open Container, error %d - %s\n ", r,
                  strerror(-r));
    return r;
  }
  while (r > 0) {
    ADK_LOG_DEBUG("Line %d Equalizer::%s \n", __LINE__, __func__);
    r = sd_bus_message_read_basic(reply, 'n', &band_level);
    if (r < 0) {
      ADK_LOG_ERROR("%s: message read basic failed %d\n ", __func__, r);
      return r;
    }
    if ((band_level < eq->supported_band_level_.min) ||
        (band_level > eq->supported_band_level_.max)) {
      ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
      ADK_LOG_ERROR("%d out of range\n ", band_level);
      return r;
    }
    custom_band_level.push_back(band_level);
  }
  r = eq->SetCustomProperty(custom_band_level);
  return sd_bus_reply_method_return(reply, NULL);
}

int Equalizer::property_get_enabled(sd_bus *bus, const char *path,
                                    const char *interface, const char *property,
                                    sd_bus_message *reply, void *userdata,
                                    sd_bus_error *error) {
  Equalizer *eq = static_cast<Equalizer *>(userdata);
  return sd_bus_message_append(reply, "b", eq->enabled_);
}

int Equalizer::property_set_enabled(sd_bus *bus, const char *path,
                                    const char *interface, const char *property,
                                    sd_bus_message *reply, void *userdata,
                                    sd_bus_error *error) {
  Equalizer *eq = static_cast<Equalizer *>(userdata);
  int r = 0;
  int enable;
  r = sd_bus_message_read(reply, "b", &enable);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("Failed to read bus message, error %d - %s\n ", r,
                  strerror(-r));
    return r;
  }
  if (enable) {
    if (eq->Enable() < 0) return -1;
  } else {
    if (eq->Disable() < 0) return -1;
  }
  if (eq->effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(eq->effect_controller_->GetDbusConn(),
                                   EQUALIZER_DBUS_OBJ_PATH,
                                   EQUALIZER_DBUS_IF_NAME, "Enabled", NULL);
  }
  return sd_bus_reply_method_return(reply, NULL);
}

int Equalizer::property_get_currentpreset(sd_bus *bus, const char *path,
                                          const char *interface,
                                          const char *property,
                                          sd_bus_message *reply, void *userdata,
                                          sd_bus_error *error) {
  Equalizer *eq = static_cast<Equalizer *>(userdata);
  eq->GetCurPreset();
  if (eq->is_custom_ == false) {
    auto it = eq->effect_id_.begin();
    for (int j = 0; it != eq->effect_id_.end() && it->second != eq->cur_preset_;
         ++it, ++j) {
    }
    return sd_bus_message_append(reply, "s", (it->first).c_str());
  } else {
    return sd_bus_message_append(reply, "s", "Custom");
  }
}

int Equalizer::property_set_currentpreset(sd_bus *bus, const char *path,
                                          const char *interface,
                                          const char *property,
                                          sd_bus_message *reply, void *userdata,
                                          sd_bus_error *error) {
  Equalizer *eq = static_cast<Equalizer *>(userdata);
  uint32_t preset;
  char *in_preset;
  /* Read the parameters */
  int r = sd_bus_message_read(reply, "s", &in_preset);
  if (r < 0) {
    ADK_LOG_ERROR("%s: unable to read message\n ", __func__);
    return r;
  }
  if (eq->effect_id_.find(in_preset) != eq->effect_id_.end()) {
    preset = eq->effect_id_[in_preset];
  } else {
    ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("%s invalid preset\n ", in_preset);
    return r;
  }
  r = eq->SetCurPreset(preset);
  if (eq->effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(
        eq->effect_controller_->GetDbusConn(), EQUALIZER_DBUS_OBJ_PATH,
        EQUALIZER_DBUS_IF_NAME, "CurrentPreset", NULL);
  }
  return sd_bus_reply_method_return(reply, NULL);
}

int Equalizer::property_get_presets(sd_bus *bus, const char *path,
                                    const char *interface, const char *property,
                                    sd_bus_message *reply, void *userdata,
                                    sd_bus_error *error) {
  Equalizer *eq = static_cast<Equalizer *>(userdata);
  int r = sd_bus_message_open_container(reply, 'a', "s");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("Failed to Open Container, error %d - %s\n ", r,
                  strerror(-r));
    return r;
  }
  for (auto it = eq->effect_id_.begin(); it != eq->effect_id_.end(); ++it) {
    r = sd_bus_message_append(reply, "s", (it->first).c_str());
    if (r < 0) {
      sd_bus_message_close_container(reply);
      ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
      ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
                    strerror(-r));
      return r;
    }
  }
  r = sd_bus_message_close_container(reply);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d Equalizer::%s ", __LINE__, __func__);
    ADK_LOG_ERROR("Failed to Close Container, error %d - %s\n ", r,
                  strerror(-r));
    return r;
  }
  return r;
}

int Equalizer::property_get_property(sd_bus *bus, const char *path,
                                     const char *interface,
                                     const char *property,
                                     sd_bus_message *reply, void *userdata,
                                     sd_bus_error *error) {
  Equalizer *eq = static_cast<Equalizer *>(userdata);
  eq->GetProperty();
  ADK_LOG_DEBUG("Line %d Equalizer::%s \n ", __LINE__, __func__);
#if 1
  // (q an au ai)   a{sv}
  int r = sd_bus_message_open_container(reply, SD_BUS_TYPE_ARRAY, "{sv}");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container type array failed: %d - %s\n",
                  __LINE__, r, strerror(-r));
    return r;
  }
  // Number of Bands
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container type dict entry failed: %d - %s\n",
                  __LINE__, r, strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 's', "NumberOfBands");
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
  r = sd_bus_message_append_basic(reply, 'q', &(eq->num_bands_));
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
  // Minimum band level
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 's', "MinBandLevel");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "n");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 'n', &(eq->supported_band_level_.min));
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
  // Minimum band level
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container type dict entry failed: %d - %s\n",
                  __LINE__, r, strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 's', "MaxBandLevel");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "n");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container type variant failed: %d - %s\n",
                  __LINE__, r, strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 'n', &(eq->supported_band_level_.max));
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
  // current band level 0
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 's', "CurBand0");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "u");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 'u', &(eq->cur_band_level_[0]));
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
  // current band level 1
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 's', "CurBand1");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "u");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 'u', &(eq->cur_band_level_[1]));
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
  // current band level 2
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 's', "CurBand2");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "u");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 'u', &(eq->cur_band_level_[2]));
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
  // current band level 3
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 's', "CurBand3");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "u");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 'u', &(eq->cur_band_level_[3]));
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
  // current band level 4
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 's', "CurBand4");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "u");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 'u', &(eq->cur_band_level_[4]));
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
  // centeral frequency 0
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 's', "CenterFrq0");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "i");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 'i', &(eq->center_frequency_[0]));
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
  // center frequency 1
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 's', "CenterFrq1");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "i");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 'i', &(eq->center_frequency_[1]));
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
  // center frequency 2
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 's', "CenterFrq2");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "i");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 'i', &(eq->center_frequency_[2]));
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
  // center frequency level 3
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 's', "CenterFrq3");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "i");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 'i', &(eq->center_frequency_[3]));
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
  // center frequency 4
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_DICT_ENTRY, "sv");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 's', "CenterFrq4");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d append basic failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_open_container(reply, SD_BUS_TYPE_VARIANT, "i");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d open container failed: %d - %s\n", __LINE__, r,
                  strerror(-r));
    return r;
  }
  r = sd_bus_message_append_basic(reply, 'i', &(eq->center_frequency_[4]));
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
#endif
  return r;
}
