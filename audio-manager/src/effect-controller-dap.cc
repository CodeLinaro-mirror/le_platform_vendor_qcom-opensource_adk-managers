/*
 * Copyright (c) 2019, The Linux Foundation. All rights reserved.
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
 *  @file    Effect-Controller-dap.cc
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    This code provide sdbus interface for audio-manager.
 *    Audio-manager can call dap dbus method/properties using
 *    these wrappers.
 ***************************************************************/
#include <iostream>
#include <mutex>
#include <tuple>
#include "adk/ipc/servicefactory.h"
#include "adk/log.h"
#include "effect-controller.h"
using namespace std::placeholders;

const sd_bus_vtable Dap::dap_dbus_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_PROPERTY("VirtualizerFrontSpeakerAngleRange", "a{sv}",
                    Dap::property_get_virtualizerfrontspeakeranglerange, 0,
                    SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("VirtualizerSurroundSpeakerAngleRange", "a{sv}",
                    Dap::property_get_virtualizersurroundspeakeranglerange, 0,
                    SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("VirtualizerHeightSpeakerAngleRange", "a{sv}",
                    Dap::property_get_virtualizerheightspeakeranglerange, 0,
                    SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("VirtualizerRearSurroundSpeakerRange", "a{sv}",
                    Dap::property_get_virtualizerrearsurroundspeakerrange, 0,
                    SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("ModeRange", "a{sv}", Dap::property_get_moderange, 0,
                    SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("VmcalRange", "a{sv}", Dap::property_get_vmcalrange, 0,
                    SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("SpeakerPresenceMaskRange", "a{sv}",
                    Dap::property_get_speakerpresencemaskrange, 0,
                    SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("UpmixEnable", "b", Dap::property_get_upmixenable,
                             Dap::property_set_upmixenable, 0,
                             SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VlampEn", "b", Dap::property_get_vlampen,
                             Dap::property_set_vlampen, 0,
                             SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VirtualizationEnable", "b",
                             Dap::property_get_virtualizationenable,
                             Dap::property_set_virtualizationenable, 0,
                             SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VirtualizerFrontSpeakerAngle", "y",
                             Dap::property_get_virtualizerfrontspeakerangle,
                             Dap::property_set_virtualizerfrontspeakerangle, 0,
                             SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VirtualizerSurroundSpeakerAngle", "y",
                             Dap::property_get_virtualizersurroundspeakerangle,
                             Dap::property_set_virtualizersurroundspeakerangle,
                             0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VirtualizerHeightSpeakerAngle", "y",
                             Dap::property_get_virtualizerheightspeakerangle,
                             Dap::property_set_virtualizerheightspeakerangle, 0,
                             SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VirtualizerRearSurroundSpeaker", "y",
                             Dap::property_get_virtualizerrearsurroundspeaker,
                             Dap::property_set_virtualizerrearsurroundspeaker,
                             0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Post", "b", Dap::property_get_post,
                             Dap::property_set_post, 0,
                             SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Mode", "y", Dap::property_get_mode,
                             Dap::property_set_mode, 0,
                             SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Vmcal", "d", Dap::property_get_vmcal,
                             Dap::property_set_vmcal, 0,
                             SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("HeightFilterEn", "b",
                             Dap::property_get_heightfilteren,
                             Dap::property_set_heightfilteren, 0,
                             SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("SpeakerPresenceMask", "t",
                             Dap::property_get_speakerpresencemask,
                             Dap::property_set_speakerpresencemask, 0,
                             SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_VTABLE_END};

void Dap::AddListeners() {
  effect_controller_->GetAudioManger().AddMessageListener(
      AdkMessage::kAudioPlayerStatusUpdate,
      std::bind(&Dap::HandleAudioPlayerStatusUpdate, this, _1));
}

void Dap::HandleAudioPlayerStatusUpdate(const AdkMessage &command) {
  std::string status = command.audio_player_status_update().status();
  if (strcmp(status.c_str(), "Playing") == 0) {
    is_playing_ = true;
  } else {
    is_playing_ = false;
  }
}
/** Dap Constructor*/

Dap::Dap(EffectsController *effect_controller)
    : effect_controller_{effect_controller} {
  ADK_LOG_DEBUG("%s", __func__);
  bus_dp_ = nullptr;
  upmixenable_ = true;
  vlampen_ = false;
  virtualizationenable_ = false;
  virtualizerfrontspeakeranglerange_.min = 0;
  virtualizerfrontspeakeranglerange_.max = 30;
  virtualizerfrontspeakerangle_ = 0;
  virtualizersurroundspeakeranglerange_.min = 0;
  virtualizersurroundspeakeranglerange_.max = 30;
  virtualizersurroundspeakerangle_ = 0;
  virtualizerheightspeakeranglerange_.min = 0;
  virtualizerheightspeakeranglerange_.max = 30;
  virtualizerheightspeakerangle_ = 0;
  virtualizerrearsurroundspeakerrange_.min = 0;
  virtualizerrearsurroundspeakerrange_.max = 30;
  virtualizerrearsurroundspeaker_ = 0;
  post_ = false;
  moderange_.min = 0;
  moderange_.max = 2;
  mode_ = 0;
  vmcalrange_.min = -20;
  vmcalrange_.max = 0;
  vmcal_ = 0;
  heightfilteren_ = false;
  speakerpresencemaskrange_.min = 0;
  speakerpresencemaskrange_.max = std::numeric_limits<uint64_t>::max();
  speakerpresencemask_ = 0;
  is_playing_ = false;
}

int Dap::GetUpmixEnable() {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  sd_bus_message *m = nullptr;
  bool upmixenable;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Get", NULL, &m, "ss", BE_DAP_DBUS_IF_NAME,
                         "upmix_enable");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d %s : call failed error %d %s\n", __LINE__, __func__,
                  r, strerror(-r));
  } else {
    r = sd_bus_message_read(m, "v", "b", &upmixenable);
    if (r < 0) {
      ADK_LOG_ERROR("DAP :: %s sd_bus_message_read failed error %d - %s\n",
                    __func__, r, strerror(-r));
    } else {
      upmixenable_ = static_cast<bool>(upmixenable);
    }
  }
  if (r < 0) {
    bool temp_upmixenable;
    if (effect_controller_->GetAudioManger().Load(kdp_upmixenable,
                                                  &temp_upmixenable)) {
      ADK_LOG_INFO("'upmixenable' read from database %d\n", upmixenable);

      upmixenable_ = static_cast<bool>(temp_upmixenable);

    } else {
      ADK_LOG_ERROR("Unable to read 'upmixenable' from database\n");
    }
  }
  sd_bus_message_unref(m);
  return r;
}

int Dap::SetUpmixEnable(bool upmixenable) {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  sd_bus_message *m = nullptr;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Set", NULL, &m, "ssv", BE_DAP_DBUS_IF_NAME,
                         "upmix_enable", "b", upmixenable);
  if (r < 0) {
    ADK_LOG_ERROR("DAP :: %s sd_bus_set_property failed error %d - %s\n",
                  __func__, r, strerror(-r));
  } else {
    if (effect_controller_->GetAudioManger().Save(
            kdp_upmixenable, static_cast<bool>(upmixenable_))) {
      ADK_LOG_INFO("'upmixenable' save to database %d\n", upmixenable);
    } else {
      ADK_LOG_ERROR("Line %d Unable to save 'upmixenable' to database\n",
                    __LINE__);
    }
  }
  if (nullptr != m) sd_bus_message_unref(m);
  return r;
}
int Dap::GetVlampEn() {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  sd_bus_message *m = nullptr;
  bool vlampen;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Get", NULL, &m, "ss", BE_DAP_DBUS_IF_NAME,
                         "vlamp_en");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d %s : call failed error %d %s\n", __LINE__, __func__,
                  r, strerror(-r));
  } else {
    r = sd_bus_message_read(m, "v", "b", &vlampen);
    if (r < 0) {
      ADK_LOG_ERROR("DAP :: %s sd_bus_message_read failed error %d - %s\n",
                    __func__, r, strerror(-r));
    } else {
      vlampen_ = static_cast<bool>(vlampen);
    }
  }
  if (r < 0) {
    bool temp_vlampen;
    if (effect_controller_->GetAudioManger().Load(kdp_vlampen, &temp_vlampen)) {
      ADK_LOG_INFO("'vlampen' read from database %d\n", vlampen);

      vlampen_ = static_cast<bool>(temp_vlampen);

    } else {
      ADK_LOG_ERROR("Unable to read 'vlampen' from database\n");
    }
  }
  sd_bus_message_unref(m);
  return r;
}

int Dap::SetVlampEn(bool vlampen) {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  sd_bus_message *m = nullptr;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Set", NULL, &m, "ssv", BE_DAP_DBUS_IF_NAME,
                         "vlamp_en", "b", vlampen);
  if (r < 0) {
    ADK_LOG_ERROR("DAP :: %s sd_bus_set_property failed error %d - %s\n",
                  __func__, r, strerror(-r));
  } else {
    if (effect_controller_->GetAudioManger().Save(
            kdp_vlampen, static_cast<bool>(vlampen_))) {
      ADK_LOG_INFO("'vlampen' save to database %d\n", vlampen);
    } else {
      ADK_LOG_ERROR("Line %d Unable to save 'vlampen' to database\n", __LINE__);
    }
  }
  if (nullptr != m) sd_bus_message_unref(m);
  return r;
}
int Dap::GetVirtualizationEnable() {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  sd_bus_message *m = nullptr;
  bool virtualizationenable;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Get", NULL, &m, "ss", BE_DAP_DBUS_IF_NAME,
                         "virtualization_enable");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d %s : call failed error %d %s\n", __LINE__, __func__,
                  r, strerror(-r));
  } else {
    r = sd_bus_message_read(m, "v", "b", &virtualizationenable);
    if (r < 0) {
      ADK_LOG_ERROR("DAP :: %s sd_bus_message_read failed error %d - %s\n",
                    __func__, r, strerror(-r));
    } else {
      virtualizationenable_ = static_cast<bool>(virtualizationenable);
    }
  }
  if (r < 0) {
    bool temp_virtualizationenable;
    if (effect_controller_->GetAudioManger().Load(kdp_virtualizationenable,
                                                  &temp_virtualizationenable)) {
      ADK_LOG_INFO("'virtualizationenable' read from database %d\n",
                   virtualizationenable);

      virtualizationenable_ = static_cast<bool>(temp_virtualizationenable);

    } else {
      ADK_LOG_ERROR("Unable to read 'virtualizationenable' from database\n");
    }
  }
  sd_bus_message_unref(m);
  return r;
}

int Dap::SetVirtualizationEnable(bool virtualizationenable) {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  sd_bus_message *m = nullptr;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Set", NULL, &m, "ssv", BE_DAP_DBUS_IF_NAME,
                         "virtualization_enable", "b", virtualizationenable);
  if (r < 0) {
    ADK_LOG_ERROR("DAP :: %s sd_bus_set_property failed error %d - %s\n",
                  __func__, r, strerror(-r));
  } else {
    if (effect_controller_->GetAudioManger().Save(
            kdp_virtualizationenable,
            static_cast<bool>(virtualizationenable_))) {
      ADK_LOG_INFO("'virtualizationenable' save to database %d\n",
                   virtualizationenable);
    } else {
      ADK_LOG_ERROR(
          "Line %d Unable to save 'virtualizationenable' to database\n",
          __LINE__);
    }
  }
  if (nullptr != m) sd_bus_message_unref(m);
  return r;
}
int Dap::GetVirtualizerFrontSpeakerAngle() {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  sd_bus_message *m = nullptr;
  uint8_t virtualizerfrontspeakerangle;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Get", NULL, &m, "ss", BE_DAP_DBUS_IF_NAME,
                         "Virtualizer_front_speaker_angle");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d %s : call failed error %d %s\n", __LINE__, __func__,
                  r, strerror(-r));
  } else {
    r = sd_bus_message_read(m, "v", "y", &virtualizerfrontspeakerangle);
    if (r < 0) {
      ADK_LOG_ERROR("DAP :: %s sd_bus_message_read failed error %d - %s\n",
                    __func__, r, strerror(-r));
    } else {
      virtualizerfrontspeakerangle_ =
          static_cast<uint8_t>(virtualizerfrontspeakerangle);
    }
  }
  if (r < 0) {
    int temp_virtualizerfrontspeakerangle;
    if (effect_controller_->GetAudioManger().Load(
            kdp_virtualizerfrontspeakerangle,
            &temp_virtualizerfrontspeakerangle)) {
      ADK_LOG_INFO("'virtualizerfrontspeakerangle' read from database %d\n",
                   virtualizerfrontspeakerangle);
      if (virtualizerfrontspeakerangle <
              virtualizerfrontspeakeranglerange_.min ||
          virtualizerfrontspeakeranglerange_.max <
              virtualizerfrontspeakerangle) {
        ADK_LOG_ERROR(
            "DAP :: %s %u out of range , accepted values are [%u,%u]\n",
            __func__, virtualizerfrontspeakerangle,
            virtualizerfrontspeakeranglerange_.min,
            virtualizerfrontspeakeranglerange_.max);
      } else {
        virtualizerfrontspeakerangle_ =
            static_cast<uint8_t>(temp_virtualizerfrontspeakerangle);
      }
    } else {
      ADK_LOG_ERROR(
          "Unable to read 'virtualizerfrontspeakerangle' from database\n");
    }
  }
  sd_bus_message_unref(m);
  return r;
}

int Dap::SetVirtualizerFrontSpeakerAngle(uint8_t virtualizerfrontspeakerangle) {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  if (virtualizerfrontspeakerangle < virtualizerfrontspeakeranglerange_.min ||
      virtualizerfrontspeakeranglerange_.max < virtualizerfrontspeakerangle) {
    ADK_LOG_ERROR("DAP :: %s %u out of range , accepted values are [%u,%u]\n",
                  __func__, virtualizerfrontspeakerangle,
                  virtualizerfrontspeakeranglerange_.min,
                  virtualizerfrontspeakeranglerange_.max);
    return r;
  }
  sd_bus_message *m = nullptr;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Set", NULL, &m, "ssv", BE_DAP_DBUS_IF_NAME,
                         "Virtualizer_front_speaker_angle", "y",
                         virtualizerfrontspeakerangle);
  if (r < 0) {
    ADK_LOG_ERROR("DAP :: %s sd_bus_set_property failed error %d - %s\n",
                  __func__, r, strerror(-r));
  } else {
    if (effect_controller_->GetAudioManger().Save(
            kdp_virtualizerfrontspeakerangle,
            static_cast<int>(virtualizerfrontspeakerangle_))) {
      ADK_LOG_INFO("'virtualizerfrontspeakerangle' save to database %d\n",
                   virtualizerfrontspeakerangle);
    } else {
      ADK_LOG_ERROR(
          "Line %d Unable to save 'virtualizerfrontspeakerangle' to database\n",
          __LINE__);
    }
  }
  if (nullptr != m) sd_bus_message_unref(m);
  return r;
}
int Dap::GetVirtualizerSurroundSpeakerAngle() {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  sd_bus_message *m = nullptr;
  uint8_t virtualizersurroundspeakerangle;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Get", NULL, &m, "ss", BE_DAP_DBUS_IF_NAME,
                         "Virtualizer_surround_speaker_angle");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d %s : call failed error %d %s\n", __LINE__, __func__,
                  r, strerror(-r));
  } else {
    r = sd_bus_message_read(m, "v", "y", &virtualizersurroundspeakerangle);
    if (r < 0) {
      ADK_LOG_ERROR("DAP :: %s sd_bus_message_read failed error %d - %s\n",
                    __func__, r, strerror(-r));
    } else {
      virtualizersurroundspeakerangle_ =
          static_cast<uint8_t>(virtualizersurroundspeakerangle);
    }
  }
  if (r < 0) {
    int temp_virtualizersurroundspeakerangle;
    if (effect_controller_->GetAudioManger().Load(
            kdp_virtualizersurroundspeakerangle,
            &temp_virtualizersurroundspeakerangle)) {
      ADK_LOG_INFO("'virtualizersurroundspeakerangle' read from database %d\n",
                   virtualizersurroundspeakerangle);
      if (virtualizersurroundspeakerangle <
              virtualizersurroundspeakeranglerange_.min ||
          virtualizersurroundspeakeranglerange_.max <
              virtualizersurroundspeakerangle) {
        ADK_LOG_ERROR(
            "DAP :: %s %u out of range , accepted values are [%u,%u]\n",
            __func__, virtualizersurroundspeakerangle,
            virtualizersurroundspeakeranglerange_.min,
            virtualizersurroundspeakeranglerange_.max);
      } else {
        virtualizersurroundspeakerangle_ =
            static_cast<uint8_t>(temp_virtualizersurroundspeakerangle);
      }
    } else {
      ADK_LOG_ERROR(
          "Unable to read 'virtualizersurroundspeakerangle' from database\n");
    }
  }
  sd_bus_message_unref(m);
  return r;
}

int Dap::SetVirtualizerSurroundSpeakerAngle(
    uint8_t virtualizersurroundspeakerangle) {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  if (virtualizersurroundspeakerangle <
          virtualizersurroundspeakeranglerange_.min ||
      virtualizersurroundspeakeranglerange_.max <
          virtualizersurroundspeakerangle) {
    ADK_LOG_ERROR("DAP :: %s %u out of range , accepted values are [%u,%u]\n",
                  __func__, virtualizersurroundspeakerangle,
                  virtualizersurroundspeakeranglerange_.min,
                  virtualizersurroundspeakeranglerange_.max);
    return r;
  }
  sd_bus_message *m = nullptr;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Set", NULL, &m, "ssv", BE_DAP_DBUS_IF_NAME,
                         "Virtualizer_surround_speaker_angle", "y",
                         virtualizersurroundspeakerangle);
  if (r < 0) {
    ADK_LOG_ERROR("DAP :: %s sd_bus_set_property failed error %d - %s\n",
                  __func__, r, strerror(-r));
  } else {
    if (effect_controller_->GetAudioManger().Save(
            kdp_virtualizersurroundspeakerangle,
            static_cast<int>(virtualizersurroundspeakerangle_))) {
      ADK_LOG_INFO("'virtualizersurroundspeakerangle' save to database %d\n",
                   virtualizersurroundspeakerangle);
    } else {
      ADK_LOG_ERROR(
          "Line %d Unable to save 'virtualizersurroundspeakerangle' to "
          "database\n",
          __LINE__);
    }
  }
  if (nullptr != m) sd_bus_message_unref(m);
  return r;
}
int Dap::GetVirtualizerHeightSpeakerAngle() {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  sd_bus_message *m = nullptr;
  uint8_t virtualizerheightspeakerangle;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Get", NULL, &m, "ss", BE_DAP_DBUS_IF_NAME,
                         "Virtualizer_height_speaker_angle");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d %s : call failed error %d %s\n", __LINE__, __func__,
                  r, strerror(-r));
  } else {
    r = sd_bus_message_read(m, "v", "y", &virtualizerheightspeakerangle);
    if (r < 0) {
      ADK_LOG_ERROR("DAP :: %s sd_bus_message_read failed error %d - %s\n",
                    __func__, r, strerror(-r));
    } else {
      virtualizerheightspeakerangle_ =
          static_cast<uint8_t>(virtualizerheightspeakerangle);
    }
  }
  if (r < 0) {
    int temp_virtualizerheightspeakerangle;
    if (effect_controller_->GetAudioManger().Load(
            kdp_virtualizerheightspeakerangle,
            &temp_virtualizerheightspeakerangle)) {
      ADK_LOG_INFO("'virtualizerheightspeakerangle' read from database %d\n",
                   virtualizerheightspeakerangle);
      if (virtualizerheightspeakerangle <
              virtualizerheightspeakeranglerange_.min ||
          virtualizerheightspeakeranglerange_.max <
              virtualizerheightspeakerangle) {
        ADK_LOG_ERROR(
            "DAP :: %s %u out of range , accepted values are [%u,%u]\n",
            __func__, virtualizerheightspeakerangle,
            virtualizerheightspeakeranglerange_.min,
            virtualizerheightspeakeranglerange_.max);
      } else {
        virtualizerheightspeakerangle_ =
            static_cast<uint8_t>(temp_virtualizerheightspeakerangle);
      }
    } else {
      ADK_LOG_ERROR(
          "Unable to read 'virtualizerheightspeakerangle' from database\n");
    }
  }
  sd_bus_message_unref(m);
  return r;
}

int Dap::SetVirtualizerHeightSpeakerAngle(
    uint8_t virtualizerheightspeakerangle) {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  if (virtualizerheightspeakerangle < virtualizerheightspeakeranglerange_.min ||
      virtualizerheightspeakeranglerange_.max < virtualizerheightspeakerangle) {
    ADK_LOG_ERROR("DAP :: %s %u out of range , accepted values are [%u,%u]\n",
                  __func__, virtualizerheightspeakerangle,
                  virtualizerheightspeakeranglerange_.min,
                  virtualizerheightspeakeranglerange_.max);
    return r;
  }
  sd_bus_message *m = nullptr;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Set", NULL, &m, "ssv", BE_DAP_DBUS_IF_NAME,
                         "Virtualizer_height_speaker_angle", "y",
                         virtualizerheightspeakerangle);
  if (r < 0) {
    ADK_LOG_ERROR("DAP :: %s sd_bus_set_property failed error %d - %s\n",
                  __func__, r, strerror(-r));
  } else {
    if (effect_controller_->GetAudioManger().Save(
            kdp_virtualizerheightspeakerangle,
            static_cast<int>(virtualizerheightspeakerangle_))) {
      ADK_LOG_INFO("'virtualizerheightspeakerangle' save to database %d\n",
                   virtualizerheightspeakerangle);
    } else {
      ADK_LOG_ERROR(
          "Line %d Unable to save 'virtualizerheightspeakerangle' to "
          "database\n",
          __LINE__);
    }
  }
  if (nullptr != m) sd_bus_message_unref(m);
  return r;
}
int Dap::GetVirtualizerRearSurroundSpeaker() {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  sd_bus_message *m = nullptr;
  uint8_t virtualizerrearsurroundspeaker;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Get", NULL, &m, "ss", BE_DAP_DBUS_IF_NAME,
                         "Virtualizer_rear_surround_speaker_angle");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d %s : call failed error %d %s\n", __LINE__, __func__,
                  r, strerror(-r));
  } else {
    r = sd_bus_message_read(m, "v", "y", &virtualizerrearsurroundspeaker);
    if (r < 0) {
      ADK_LOG_ERROR("DAP :: %s sd_bus_message_read failed error %d - %s\n",
                    __func__, r, strerror(-r));
    } else {
      virtualizerrearsurroundspeaker_ =
          static_cast<uint8_t>(virtualizerrearsurroundspeaker);
    }
  }
  if (r < 0) {
    int temp_virtualizerrearsurroundspeaker;
    if (effect_controller_->GetAudioManger().Load(
            kdp_virtualizerrearsurroundspeaker,
            &temp_virtualizerrearsurroundspeaker)) {
      ADK_LOG_INFO("'virtualizerrearsurroundspeaker' read from database %d\n",
                   virtualizerrearsurroundspeaker);
      if (virtualizerrearsurroundspeaker <
              virtualizerrearsurroundspeakerrange_.min ||
          virtualizerrearsurroundspeakerrange_.max <
              virtualizerrearsurroundspeaker) {
        ADK_LOG_ERROR(
            "DAP :: %s %u out of range , accepted values are [%u,%u]\n",
            __func__, virtualizerrearsurroundspeaker,
            virtualizerrearsurroundspeakerrange_.min,
            virtualizerrearsurroundspeakerrange_.max);
      } else {
        virtualizerrearsurroundspeaker_ =
            static_cast<uint8_t>(temp_virtualizerrearsurroundspeaker);
      }
    } else {
      ADK_LOG_ERROR(
          "Unable to read 'virtualizerrearsurroundspeaker' from database\n");
    }
  }
  sd_bus_message_unref(m);
  return r;
}

int Dap::SetVirtualizerRearSurroundSpeaker(
    uint8_t virtualizerrearsurroundspeaker) {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  if (virtualizerrearsurroundspeaker <
          virtualizerrearsurroundspeakerrange_.min ||
      virtualizerrearsurroundspeakerrange_.max <
          virtualizerrearsurroundspeaker) {
    ADK_LOG_ERROR("DAP :: %s %u out of range , accepted values are [%u,%u]\n",
                  __func__, virtualizerrearsurroundspeaker,
                  virtualizerrearsurroundspeakerrange_.min,
                  virtualizerrearsurroundspeakerrange_.max);
    return r;
  }
  sd_bus_message *m = nullptr;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Set", NULL, &m, "ssv", BE_DAP_DBUS_IF_NAME,
                         "Virtualizer_rear_surround_speaker_angle", "y",
                         virtualizerrearsurroundspeaker);
  if (r < 0) {
    ADK_LOG_ERROR("DAP :: %s sd_bus_set_property failed error %d - %s\n",
                  __func__, r, strerror(-r));
  } else {
    if (effect_controller_->GetAudioManger().Save(
            kdp_virtualizerrearsurroundspeaker,
            static_cast<int>(virtualizerrearsurroundspeaker_))) {
      ADK_LOG_INFO("'virtualizerrearsurroundspeaker' save to database %d\n",
                   virtualizerrearsurroundspeaker);
    } else {
      ADK_LOG_ERROR(
          "Line %d Unable to save 'virtualizerrearsurroundspeaker' to "
          "database\n",
          __LINE__);
    }
  }
  if (nullptr != m) sd_bus_message_unref(m);
  return r;
}
int Dap::GetPost() {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  sd_bus_message *m = nullptr;
  bool post;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Get", NULL, &m, "ss", BE_DAP_DBUS_IF_NAME, "post");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d %s : call failed error %d %s\n", __LINE__, __func__,
                  r, strerror(-r));
  } else {
    r = sd_bus_message_read(m, "v", "b", &post);
    if (r < 0) {
      ADK_LOG_ERROR("DAP :: %s sd_bus_message_read failed error %d - %s\n",
                    __func__, r, strerror(-r));
    } else {
      post_ = static_cast<bool>(post);
    }
  }
  if (r < 0) {
    bool temp_post;
    if (effect_controller_->GetAudioManger().Load(kdp_post, &temp_post)) {
      ADK_LOG_INFO("'post' read from database %d\n", post);

      post_ = static_cast<bool>(temp_post);

    } else {
      ADK_LOG_ERROR("Unable to read 'post' from database\n");
    }
  }
  sd_bus_message_unref(m);
  return r;
}

int Dap::SetPost(bool post) {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  sd_bus_message *m = nullptr;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Set", NULL, &m, "ssv", BE_DAP_DBUS_IF_NAME, "post",
                         "b", post);
  if (r < 0) {
    ADK_LOG_ERROR("DAP :: %s sd_bus_set_property failed error %d - %s\n",
                  __func__, r, strerror(-r));
  } else {
    if (effect_controller_->GetAudioManger().Save(kdp_post,
                                                  static_cast<bool>(post_))) {
      ADK_LOG_INFO("'post' save to database %d\n", post);
    } else {
      ADK_LOG_ERROR("Line %d Unable to save 'post' to database\n", __LINE__);
    }
  }
  if (nullptr != m) sd_bus_message_unref(m);
  return r;
}
int Dap::GetMode() {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  sd_bus_message *m = nullptr;
  uint8_t mode;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Get", NULL, &m, "ss", BE_DAP_DBUS_IF_NAME, "mode");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d %s : call failed error %d %s\n", __LINE__, __func__,
                  r, strerror(-r));
  } else {
    r = sd_bus_message_read(m, "v", "y", &mode);
    if (r < 0) {
      ADK_LOG_ERROR("DAP :: %s sd_bus_message_read failed error %d - %s\n",
                    __func__, r, strerror(-r));
    } else {
      mode_ = static_cast<uint8_t>(mode);
    }
  }
  if (r < 0) {
    int temp_mode;
    if (effect_controller_->GetAudioManger().Load(kdp_mode, &temp_mode)) {
      ADK_LOG_INFO("'mode' read from database %d\n", mode);
      if (mode < moderange_.min || moderange_.max < mode) {
        ADK_LOG_ERROR(
            "DAP :: %s %u out of range , accepted values are [%u,%u]\n",
            __func__, mode, moderange_.min, moderange_.max);
      } else {
        mode_ = static_cast<uint8_t>(temp_mode);
      }
    } else {
      ADK_LOG_ERROR("Unable to read 'mode' from database\n");
    }
  }
  sd_bus_message_unref(m);
  return r;
}

int Dap::SetMode(uint8_t mode) {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  if (mode < moderange_.min || moderange_.max < mode) {
    ADK_LOG_ERROR("DAP :: %s %u out of range , accepted values are [%u,%u]\n",
                  __func__, mode, moderange_.min, moderange_.max);
    return r;
  }
  sd_bus_message *m = nullptr;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Set", NULL, &m, "ssv", BE_DAP_DBUS_IF_NAME, "mode",
                         "y", mode);
  if (r < 0) {
    ADK_LOG_ERROR("DAP :: %s sd_bus_set_property failed error %d - %s\n",
                  __func__, r, strerror(-r));
  } else {
    if (effect_controller_->GetAudioManger().Save(kdp_mode,
                                                  static_cast<int>(mode_))) {
      ADK_LOG_INFO("'mode' save to database %d\n", mode);
    } else {
      ADK_LOG_ERROR("Line %d Unable to save 'mode' to database\n", __LINE__);
    }
  }
  if (nullptr != m) sd_bus_message_unref(m);
  return r;
}
int Dap::GetVmcal() {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  sd_bus_message *m = nullptr;
  double vmcal;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Get", NULL, &m, "ss", BE_DAP_DBUS_IF_NAME, "vmcal");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d %s : call failed error %d %s\n", __LINE__, __func__,
                  r, strerror(-r));
  } else {
    r = sd_bus_message_read(m, "v", "d", &vmcal);
    if (r < 0) {
      ADK_LOG_ERROR("DAP :: %s sd_bus_message_read failed error %d - %s\n",
                    __func__, r, strerror(-r));
    } else {
      vmcal_ = static_cast<double>(vmcal);
    }
  }
  if (r < 0) {
    double temp_vmcal;
    if (effect_controller_->GetAudioManger().Load(kdp_vmcal, &temp_vmcal)) {
      ADK_LOG_INFO("'vmcal' read from database %d\n", vmcal);
      if (vmcal < vmcalrange_.min || vmcalrange_.max < vmcal) {
        ADK_LOG_ERROR(
            "DAP :: %s %f out of range , accepted values are [%f,%f]\n",
            __func__, vmcal, vmcalrange_.min, vmcalrange_.max);
      } else {
        vmcal_ = static_cast<double>(temp_vmcal);
      }
    } else {
      ADK_LOG_ERROR("Unable to read 'vmcal' from database\n");
    }
  }
  sd_bus_message_unref(m);
  return r;
}

int Dap::SetVmcal(double vmcal) {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  if (vmcal < vmcalrange_.min || vmcalrange_.max < vmcal) {
    ADK_LOG_ERROR("DAP :: %s %f out of range , accepted values are [%f,%f]\n",
                  __func__, vmcal, vmcalrange_.min, vmcalrange_.max);
    return r;
  }
  sd_bus_message *m = nullptr;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Set", NULL, &m, "ssv", BE_DAP_DBUS_IF_NAME, "vmcal",
                         "d", vmcal);
  if (r < 0) {
    ADK_LOG_ERROR("DAP :: %s sd_bus_set_property failed error %d - %s\n",
                  __func__, r, strerror(-r));
  } else {
    if (effect_controller_->GetAudioManger().Save(
            kdp_vmcal, static_cast<double>(vmcal_))) {
      ADK_LOG_INFO("'vmcal' save to database %d\n", vmcal);
    } else {
      ADK_LOG_ERROR("Line %d Unable to save 'vmcal' to database\n", __LINE__);
    }
  }
  if (nullptr != m) sd_bus_message_unref(m);
  return r;
}
int Dap::GetHeightFilterEn() {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  sd_bus_message *m = nullptr;
  bool heightfilteren;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Get", NULL, &m, "ss", BE_DAP_DBUS_IF_NAME,
                         "height_filter_en");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d %s : call failed error %d %s\n", __LINE__, __func__,
                  r, strerror(-r));
  } else {
    r = sd_bus_message_read(m, "v", "b", &heightfilteren);
    if (r < 0) {
      ADK_LOG_ERROR("DAP :: %s sd_bus_message_read failed error %d - %s\n",
                    __func__, r, strerror(-r));
    } else {
      heightfilteren_ = static_cast<bool>(heightfilteren);
    }
  }
  if (r < 0) {
    bool temp_heightfilteren;
    if (effect_controller_->GetAudioManger().Load(kdp_heightfilteren,
                                                  &temp_heightfilteren)) {
      ADK_LOG_INFO("'heightfilteren' read from database %d\n", heightfilteren);

      heightfilteren_ = static_cast<bool>(temp_heightfilteren);

    } else {
      ADK_LOG_ERROR("Unable to read 'heightfilteren' from database\n");
    }
  }
  sd_bus_message_unref(m);
  return r;
}

int Dap::SetHeightFilterEn(bool heightfilteren) {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  sd_bus_message *m = nullptr;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Set", NULL, &m, "ssv", BE_DAP_DBUS_IF_NAME,
                         "height_filter_en", "b", heightfilteren);
  if (r < 0) {
    ADK_LOG_ERROR("DAP :: %s sd_bus_set_property failed error %d - %s\n",
                  __func__, r, strerror(-r));
  } else {
    if (effect_controller_->GetAudioManger().Save(
            kdp_heightfilteren, static_cast<bool>(heightfilteren_))) {
      ADK_LOG_INFO("'heightfilteren' save to database %d\n", heightfilteren);
    } else {
      ADK_LOG_ERROR("Line %d Unable to save 'heightfilteren' to database\n",
                    __LINE__);
    }
  }
  if (nullptr != m) sd_bus_message_unref(m);
  return r;
}
int Dap::GetSpeakerPresenceMask() {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  sd_bus_message *m = nullptr;
  uint64_t speakerpresencemask;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Get", NULL, &m, "ss", BE_DAP_DBUS_IF_NAME,
                         "speaker_presence_mask");
  if (r < 0) {
    ADK_LOG_ERROR("Line %d %s : call failed error %d %s\n", __LINE__, __func__,
                  r, strerror(-r));
  } else {
    r = sd_bus_message_read(m, "v", "t", &speakerpresencemask);
    if (r < 0) {
      ADK_LOG_ERROR("DAP :: %s sd_bus_message_read failed error %d - %s\n",
                    __func__, r, strerror(-r));
    } else {
      speakerpresencemask_ = static_cast<uint64_t>(speakerpresencemask);
    }
  }
  if (r < 0) {
    int temp_speakerpresencemask;
    if (effect_controller_->GetAudioManger().Load(kdp_speakerpresencemask,
                                                  &temp_speakerpresencemask)) {
      ADK_LOG_INFO("'speakerpresencemask' read from database %d\n",
                   speakerpresencemask);
      if (speakerpresencemask < speakerpresencemaskrange_.min ||
          speakerpresencemaskrange_.max < speakerpresencemask) {
        ADK_LOG_ERROR(
            "DAP :: %s %llu out of range , accepted values are [%llu,%llu]\n",
            __func__, speakerpresencemask, speakerpresencemaskrange_.min,
            speakerpresencemaskrange_.max);
      } else {
        speakerpresencemask_ = static_cast<uint64_t>(temp_speakerpresencemask);
      }
    } else {
      ADK_LOG_ERROR("Unable to read 'speakerpresencemask' from database\n");
    }
  }
  sd_bus_message_unref(m);
  return r;
}

int Dap::SetSpeakerPresenceMask(uint64_t speakerpresencemask) {
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  if (speakerpresencemask < speakerpresencemaskrange_.min ||
      speakerpresencemaskrange_.max < speakerpresencemask) {
    ADK_LOG_ERROR(
        "DAP :: %s %llu out of range , accepted values are [%llu,%llu]\n",
        __func__, speakerpresencemask, speakerpresencemaskrange_.min,
        speakerpresencemaskrange_.max);
    return r;
  }
  sd_bus_message *m = nullptr;
  std::string object_path =
      BE_DAP_DBUS_OBJ_PATH + effect_controller_->get_dap_sink();
  r = sd_bus_call_method(bus_dp_, BE_DAP_SERVICE_NAME, object_path.c_str(), BE_DAP_IF_NAME,
                         "Set", NULL, &m, "ssv", BE_DAP_DBUS_IF_NAME,
                         "speaker_presence_mask", "t", speakerpresencemask);
  if (r < 0) {
    ADK_LOG_ERROR("DAP :: %s sd_bus_set_property failed error %d - %s\n",
                  __func__, r, strerror(-r));
  } else {
    if (effect_controller_->GetAudioManger().Save(
            kdp_speakerpresencemask, static_cast<int>(speakerpresencemask_))) {
      ADK_LOG_INFO("'speakerpresencemask' save to database %d\n",
                   speakerpresencemask);
    } else {
      ADK_LOG_ERROR(
          "Line %d Unable to save 'speakerpresencemask' to database\n",
          __LINE__);
    }
  }
  if (nullptr != m) sd_bus_message_unref(m);
  return r;
}

int Dap::Init() {
  int r = -1;
  // registering vtable with bus
  if (effect_controller_->GetDbusConn()) {
    r = sd_bus_add_object_vtable(effect_controller_->GetDbusConn(), NULL,
                                 DAP_DBUS_OBJ_PATH,  // object path
                                 DAP_DBUS_IF_NAME,   // interface name
                                 dap_dbus_vtable, this);

    if (r < 0) {
      ADK_LOG_ERROR("Line %d Dap::%s ", __LINE__, __func__);
      ADK_LOG_ERROR("VTable creation failed\n ");
    } else {
      ADK_LOG_DEBUG("Dap::%s VTable creation success \n", __func__);
    }
  }
  // initializing the backend bus
  //r = sd_bus_new(&bus_dp_);
  //if (r < 0) {
  //  ADK_LOG_ERROR("Failed create new bus: %d - %s", r, strerror(-r));
 // }
 // r = sd_bus_set_address(bus_dp_, "unix:path=/var/run/pulse/dbus-socket");
 // if (r < 0) {
 //   ADK_LOG_ERROR("Failed to set bus address: %d - %s", r, strerror(-r));
  //}
  //r = sd_bus_set_anonymous(bus_dp_, TRUE);
  //if (r < 0) {
  //  ADK_LOG_ERROR("Failed to set bus to anonymous: %d - %s", r, strerror(-r));
  //  return {};
 // }
  //if (sd_bus_start(bus_dp_) < 0) {
  //  ADK_LOG_ERROR("D-Bus is not Initialised for DAP\n");
  //}
   r = sd_bus_open_user(&bus_dp_);
  if (r < 0) {
    fprintf(stderr, "Failed to connect to system bus: %s\n", strerror(-r));
  }
  SetPropertiesFromDB();
}

int Dap::SetPropertiesFromDB() {
  bool temp_upmixenable;
  if (effect_controller_->GetAudioManger().Load(kdp_upmixenable,
                                                &temp_upmixenable)) {
    ADK_LOG_INFO("'upmixenable' read from database %d\n", temp_upmixenable);
    SetUpmixEnable(static_cast<bool>(temp_upmixenable));
  }

  bool temp_vlampen;
  if (effect_controller_->GetAudioManger().Load(kdp_vlampen, &temp_vlampen)) {
    ADK_LOG_INFO("'vlampen' read from database %d\n", temp_vlampen);
    SetVlampEn(static_cast<bool>(temp_vlampen));
  }

  bool temp_virtualizationenable;
  if (effect_controller_->GetAudioManger().Load(kdp_virtualizationenable,
                                                &temp_virtualizationenable)) {
    ADK_LOG_INFO("'virtualizationenable' read from database %d\n",
                 temp_virtualizationenable);
    SetVirtualizationEnable(static_cast<bool>(temp_virtualizationenable));
  }

  int temp_virtualizerfrontspeakerangle;
  if (effect_controller_->GetAudioManger().Load(
          kdp_virtualizerfrontspeakerangle,
          &temp_virtualizerfrontspeakerangle)) {
    ADK_LOG_INFO("'virtualizerfrontspeakerangle' read from database %d\n",
                 temp_virtualizerfrontspeakerangle);
    if (temp_virtualizerfrontspeakerangle <
            virtualizerfrontspeakeranglerange_.min ||
        virtualizerfrontspeakeranglerange_.max <
            temp_virtualizerfrontspeakerangle) {
      ADK_LOG_ERROR("DAP :: %s  out of range , accepted values are [,]\n",
                    __func__, temp_virtualizerfrontspeakerangle,
                    virtualizerfrontspeakeranglerange_.min,
                    virtualizerfrontspeakeranglerange_.max);
    } else {
      SetVirtualizerFrontSpeakerAngle(
          static_cast<uint8_t>(temp_virtualizerfrontspeakerangle));
    }
  }

  int temp_virtualizersurroundspeakerangle;
  if (effect_controller_->GetAudioManger().Load(
          kdp_virtualizersurroundspeakerangle,
          &temp_virtualizersurroundspeakerangle)) {
    ADK_LOG_INFO("'virtualizersurroundspeakerangle' read from database %d\n",
                 temp_virtualizersurroundspeakerangle);
    if (temp_virtualizersurroundspeakerangle <
            virtualizersurroundspeakeranglerange_.min ||
        virtualizersurroundspeakeranglerange_.max <
            temp_virtualizersurroundspeakerangle) {
      ADK_LOG_ERROR("DAP :: %s  out of range , accepted values are [,]\n",
                    __func__, temp_virtualizersurroundspeakerangle,
                    virtualizersurroundspeakeranglerange_.min,
                    virtualizersurroundspeakeranglerange_.max);
    } else {
      SetVirtualizerSurroundSpeakerAngle(
          static_cast<uint8_t>(temp_virtualizersurroundspeakerangle));
    }
  }

  int temp_virtualizerheightspeakerangle;
  if (effect_controller_->GetAudioManger().Load(
          kdp_virtualizerheightspeakerangle,
          &temp_virtualizerheightspeakerangle)) {
    ADK_LOG_INFO("'virtualizerheightspeakerangle' read from database %d\n",
                 temp_virtualizerheightspeakerangle);
    if (temp_virtualizerheightspeakerangle <
            virtualizerheightspeakeranglerange_.min ||
        virtualizerheightspeakeranglerange_.max <
            temp_virtualizerheightspeakerangle) {
      ADK_LOG_ERROR("DAP :: %s  out of range , accepted values are [,]\n",
                    __func__, temp_virtualizerheightspeakerangle,
                    virtualizerheightspeakeranglerange_.min,
                    virtualizerheightspeakeranglerange_.max);
    } else {
      SetVirtualizerHeightSpeakerAngle(
          static_cast<uint8_t>(temp_virtualizerheightspeakerangle));
    }
  }

  int temp_virtualizerrearsurroundspeaker;
  if (effect_controller_->GetAudioManger().Load(
          kdp_virtualizerrearsurroundspeaker,
          &temp_virtualizerrearsurroundspeaker)) {
    ADK_LOG_INFO("'virtualizerrearsurroundspeaker' read from database %d\n",
                 temp_virtualizerrearsurroundspeaker);
    if (temp_virtualizerrearsurroundspeaker <
            virtualizerrearsurroundspeakerrange_.min ||
        virtualizerrearsurroundspeakerrange_.max <
            temp_virtualizerrearsurroundspeaker) {
      ADK_LOG_ERROR("DAP :: %s  out of range , accepted values are [,]\n",
                    __func__, temp_virtualizerrearsurroundspeaker,
                    virtualizerrearsurroundspeakerrange_.min,
                    virtualizerrearsurroundspeakerrange_.max);
    } else {
      SetVirtualizerRearSurroundSpeaker(
          static_cast<uint8_t>(temp_virtualizerrearsurroundspeaker));
    }
  }

  bool temp_post;
  if (effect_controller_->GetAudioManger().Load(kdp_post, &temp_post)) {
    ADK_LOG_INFO("'post' read from database %d\n", temp_post);
    SetPost(static_cast<bool>(temp_post));
  }

  int temp_mode;
  if (effect_controller_->GetAudioManger().Load(kdp_mode, &temp_mode)) {
    ADK_LOG_INFO("'mode' read from database %d\n", temp_mode);
    if (temp_mode < moderange_.min || moderange_.max < temp_mode) {
      ADK_LOG_ERROR("DAP :: %s  out of range , accepted values are [,]\n",
                    __func__, temp_mode, moderange_.min, moderange_.max);
    } else {
      SetMode(static_cast<uint8_t>(temp_mode));
    }
  }

  double temp_vmcal;
  if (effect_controller_->GetAudioManger().Load(kdp_vmcal, &temp_vmcal)) {
    ADK_LOG_INFO("'vmcal' read from database %d\n", temp_vmcal);
    if (temp_vmcal < vmcalrange_.min || vmcalrange_.max < temp_vmcal) {
      ADK_LOG_ERROR("DAP :: %s  out of range , accepted values are [,]\n",
                    __func__, temp_vmcal, vmcalrange_.min, vmcalrange_.max);
    } else {
      SetVmcal(static_cast<double>(temp_vmcal));
    }
  }

  bool temp_heightfilteren;
  if (effect_controller_->GetAudioManger().Load(kdp_heightfilteren,
                                                &temp_heightfilteren)) {
    ADK_LOG_INFO("'heightfilteren' read from database %d\n",
                 temp_heightfilteren);
    SetHeightFilterEn(static_cast<bool>(temp_heightfilteren));
  }

  int temp_speakerpresencemask;
  if (effect_controller_->GetAudioManger().Load(kdp_speakerpresencemask,
                                                &temp_speakerpresencemask)) {
    ADK_LOG_INFO("'speakerpresencemask' read from database %d\n",
                 temp_speakerpresencemask);
    if (temp_speakerpresencemask < speakerpresencemaskrange_.min ||
        speakerpresencemaskrange_.max < temp_speakerpresencemask) {
      ADK_LOG_ERROR("DAP :: %s  out of range , accepted values are [,]\n",
                    __func__, temp_speakerpresencemask,
                    speakerpresencemaskrange_.min,
                    speakerpresencemaskrange_.max);
    } else {
      SetSpeakerPresenceMask(static_cast<uint64_t>(temp_speakerpresencemask));
    }
  }
}

int Dap::property_get_upmixenable(sd_bus *bus, const char *path,
                                  const char *interface, const char *property,
                                  sd_bus_message *reply, void *userdata,
                                  sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  dp->GetUpmixEnable();
  return sd_bus_message_append(reply, "b", dp->upmixenable_);
}

int Dap::property_set_upmixenable(sd_bus *bus, const char *path,
                                  const char *interface, const char *property,
                                  sd_bus_message *reply, void *userdata,
                                  sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  int upmixenable;
  r = sd_bus_message_read(reply, "b", &upmixenable);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d %s : failed to read bus messsage\n", __LINE__,
                  __func__);
    return sd_bus_reply_method_return(reply, NULL);
  }
  dp->SetUpmixEnable(upmixenable);

  if (dp->effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(dp->effect_controller_->GetDbusConn(),
                                   DAP_DBUS_OBJ_PATH, DAP_DBUS_IF_NAME,
                                   "UpmixEnable", NULL);
  }
  return sd_bus_reply_method_return(reply, NULL);
}

int Dap::property_get_vlampen(sd_bus *bus, const char *path,
                              const char *interface, const char *property,
                              sd_bus_message *reply, void *userdata,
                              sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  dp->GetVlampEn();
  return sd_bus_message_append(reply, "b", dp->vlampen_);
}

int Dap::property_set_vlampen(sd_bus *bus, const char *path,
                              const char *interface, const char *property,
                              sd_bus_message *reply, void *userdata,
                              sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  int vlampen;
  r = sd_bus_message_read(reply, "b", &vlampen);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d %s : failed to read bus messsage\n", __LINE__,
                  __func__);
    return sd_bus_reply_method_return(reply, NULL);
  }
  dp->SetVlampEn(vlampen);

  if (dp->effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(dp->effect_controller_->GetDbusConn(),
                                   DAP_DBUS_OBJ_PATH, DAP_DBUS_IF_NAME,
                                   "VlampEn", NULL);
  }
  return sd_bus_reply_method_return(reply, NULL);
}

int Dap::property_get_virtualizationenable(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  dp->GetVirtualizationEnable();
  return sd_bus_message_append(reply, "b", dp->virtualizationenable_);
}

int Dap::property_set_virtualizationenable(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  if (false == dp->is_playing_) {
    int virtualizationenable;
    r = sd_bus_message_read(reply, "b", &virtualizationenable);
    if (r < 0) {
      ADK_LOG_ERROR("Line %d %s : failed to read bus messsage\n", __LINE__,
                    __func__);
      return sd_bus_reply_method_return(reply, NULL);
    }
    dp->SetVirtualizationEnable(virtualizationenable);

  } else {
    ADK_LOG_INFO(
        "Line %d Property VirtualizationEnable is Static, can't changed when "
        "playing : %d - %s\n",
        __LINE__, r, strerror(-r));
  }
  if (dp->effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(dp->effect_controller_->GetDbusConn(),
                                   DAP_DBUS_OBJ_PATH, DAP_DBUS_IF_NAME,
                                   "VirtualizationEnable", NULL);
  }
  return sd_bus_reply_method_return(reply, NULL);
}

int Dap::property_get_virtualizerfrontspeakeranglerange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);

  return sd_bus_message_append(
      reply, "a{sv}", 2, "Min", "y", dp->virtualizerfrontspeakeranglerange_.min,
      "Max", "y", dp->virtualizerfrontspeakeranglerange_.max);
}
int Dap::property_get_virtualizerfrontspeakerangle(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  dp->GetVirtualizerFrontSpeakerAngle();
  return sd_bus_message_append(reply, "y", dp->virtualizerfrontspeakerangle_);
}

int Dap::property_set_virtualizerfrontspeakerangle(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  if (false == dp->is_playing_) {
    uint8_t virtualizerfrontspeakerangle;
    r = sd_bus_message_read(reply, "y", &virtualizerfrontspeakerangle);
    if (r < 0) {
      ADK_LOG_ERROR("Line %d %s : failed to read bus messsage\n", __LINE__,
                    __func__);
      return sd_bus_reply_method_return(reply, NULL);
    }
    dp->SetVirtualizerFrontSpeakerAngle(virtualizerfrontspeakerangle);

  } else {
    ADK_LOG_INFO(
        "Line %d Property VirtualizerFrontSpeakerAngle is Static, can't "
        "changed when playing : %d - %s\n",
        __LINE__, r, strerror(-r));
  }
  if (dp->effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(dp->effect_controller_->GetDbusConn(),
                                   DAP_DBUS_OBJ_PATH, DAP_DBUS_IF_NAME,
                                   "VirtualizerFrontSpeakerAngle", NULL);
  }
  return sd_bus_reply_method_return(reply, NULL);
}

int Dap::property_get_virtualizersurroundspeakeranglerange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);

  return sd_bus_message_append(reply, "a{sv}", 2, "Min", "y",
                               dp->virtualizersurroundspeakeranglerange_.min,
                               "Max", "y",
                               dp->virtualizersurroundspeakeranglerange_.max);
}
int Dap::property_get_virtualizersurroundspeakerangle(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  dp->GetVirtualizerSurroundSpeakerAngle();
  return sd_bus_message_append(reply, "y",
                               dp->virtualizersurroundspeakerangle_);
}

int Dap::property_set_virtualizersurroundspeakerangle(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  if (false == dp->is_playing_) {
    uint8_t virtualizersurroundspeakerangle;
    r = sd_bus_message_read(reply, "y", &virtualizersurroundspeakerangle);
    if (r < 0) {
      ADK_LOG_ERROR("Line %d %s : failed to read bus messsage\n", __LINE__,
                    __func__);
      return sd_bus_reply_method_return(reply, NULL);
    }
    dp->SetVirtualizerSurroundSpeakerAngle(virtualizersurroundspeakerangle);

  } else {
    ADK_LOG_INFO(
        "Line %d Property VirtualizerSurroundSpeakerAngle is Static, can't "
        "changed when playing : %d - %s\n",
        __LINE__, r, strerror(-r));
  }
  if (dp->effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(dp->effect_controller_->GetDbusConn(),
                                   DAP_DBUS_OBJ_PATH, DAP_DBUS_IF_NAME,
                                   "VirtualizerSurroundSpeakerAngle", NULL);
  }
  return sd_bus_reply_method_return(reply, NULL);
}

int Dap::property_get_virtualizerheightspeakeranglerange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);

  return sd_bus_message_append(reply, "a{sv}", 2, "Min", "y",
                               dp->virtualizerheightspeakeranglerange_.min,
                               "Max", "y",
                               dp->virtualizerheightspeakeranglerange_.max);
}
int Dap::property_get_virtualizerheightspeakerangle(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  dp->GetVirtualizerHeightSpeakerAngle();
  return sd_bus_message_append(reply, "y", dp->virtualizerheightspeakerangle_);
}

int Dap::property_set_virtualizerheightspeakerangle(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  if (false == dp->is_playing_) {
    uint8_t virtualizerheightspeakerangle;
    r = sd_bus_message_read(reply, "y", &virtualizerheightspeakerangle);
    if (r < 0) {
      ADK_LOG_ERROR("Line %d %s : failed to read bus messsage\n", __LINE__,
                    __func__);
      return sd_bus_reply_method_return(reply, NULL);
    }
    dp->SetVirtualizerHeightSpeakerAngle(virtualizerheightspeakerangle);

  } else {
    ADK_LOG_INFO(
        "Line %d Property VirtualizerHeightSpeakerAngle is Static, can't "
        "changed when playing : %d - %s\n",
        __LINE__, r, strerror(-r));
  }
  if (dp->effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(dp->effect_controller_->GetDbusConn(),
                                   DAP_DBUS_OBJ_PATH, DAP_DBUS_IF_NAME,
                                   "VirtualizerHeightSpeakerAngle", NULL);
  }
  return sd_bus_reply_method_return(reply, NULL);
}

int Dap::property_get_virtualizerrearsurroundspeakerrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);

  return sd_bus_message_append(reply, "a{sv}", 2, "Min", "y",
                               dp->virtualizerrearsurroundspeakerrange_.min,
                               "Max", "y",
                               dp->virtualizerrearsurroundspeakerrange_.max);
}
int Dap::property_get_virtualizerrearsurroundspeaker(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  dp->GetVirtualizerRearSurroundSpeaker();
  return sd_bus_message_append(reply, "y", dp->virtualizerrearsurroundspeaker_);
}

int Dap::property_set_virtualizerrearsurroundspeaker(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  if (false == dp->is_playing_) {
    uint8_t virtualizerrearsurroundspeaker;
    r = sd_bus_message_read(reply, "y", &virtualizerrearsurroundspeaker);
    if (r < 0) {
      ADK_LOG_ERROR("Line %d %s : failed to read bus messsage\n", __LINE__,
                    __func__);
      return sd_bus_reply_method_return(reply, NULL);
    }
    dp->SetVirtualizerRearSurroundSpeaker(virtualizerrearsurroundspeaker);

  } else {
    ADK_LOG_INFO(
        "Line %d Property VirtualizerRearSurroundSpeaker is Static, can't "
        "changed when playing : %d - %s\n",
        __LINE__, r, strerror(-r));
  }
  if (dp->effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(dp->effect_controller_->GetDbusConn(),
                                   DAP_DBUS_OBJ_PATH, DAP_DBUS_IF_NAME,
                                   "VirtualizerRearSurroundSpeaker", NULL);
  }
  return sd_bus_reply_method_return(reply, NULL);
}

int Dap::property_get_post(sd_bus *bus, const char *path, const char *interface,
                           const char *property, sd_bus_message *reply,
                           void *userdata, sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  dp->GetPost();
  return sd_bus_message_append(reply, "b", dp->post_);
}

int Dap::property_set_post(sd_bus *bus, const char *path, const char *interface,
                           const char *property, sd_bus_message *reply,
                           void *userdata, sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  int post;
  r = sd_bus_message_read(reply, "b", &post);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d %s : failed to read bus messsage\n", __LINE__,
                  __func__);
    return sd_bus_reply_method_return(reply, NULL);
  }
  dp->SetPost(post);

  if (dp->effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(dp->effect_controller_->GetDbusConn(),
                                   DAP_DBUS_OBJ_PATH, DAP_DBUS_IF_NAME, "Post",
                                   NULL);
  }
  return sd_bus_reply_method_return(reply, NULL);
}

int Dap::property_get_moderange(sd_bus *bus, const char *path,
                                const char *interface, const char *property,
                                sd_bus_message *reply, void *userdata,
                                sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);

  return sd_bus_message_append(reply, "a{sv}", 2, "Min", "y",
                               dp->moderange_.min, "Max", "y",
                               dp->moderange_.max);
}
int Dap::property_get_mode(sd_bus *bus, const char *path, const char *interface,
                           const char *property, sd_bus_message *reply,
                           void *userdata, sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  dp->GetMode();
  return sd_bus_message_append(reply, "y", dp->mode_);
}

int Dap::property_set_mode(sd_bus *bus, const char *path, const char *interface,
                           const char *property, sd_bus_message *reply,
                           void *userdata, sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  uint8_t mode;
  r = sd_bus_message_read(reply, "y", &mode);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d %s : failed to read bus messsage\n", __LINE__,
                  __func__);
    return sd_bus_reply_method_return(reply, NULL);
  }
  dp->SetMode(mode);

  if (dp->effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(dp->effect_controller_->GetDbusConn(),
                                   DAP_DBUS_OBJ_PATH, DAP_DBUS_IF_NAME, "Mode",
                                   NULL);
  }
  return sd_bus_reply_method_return(reply, NULL);
}

int Dap::property_get_vmcalrange(sd_bus *bus, const char *path,
                                 const char *interface, const char *property,
                                 sd_bus_message *reply, void *userdata,
                                 sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);

  return sd_bus_message_append(reply, "a{sv}", 2, "Min", "d",
                               dp->vmcalrange_.min, "Max", "d",
                               dp->vmcalrange_.max);
}
int Dap::property_get_vmcal(sd_bus *bus, const char *path,
                            const char *interface, const char *property,
                            sd_bus_message *reply, void *userdata,
                            sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  dp->GetVmcal();
  return sd_bus_message_append(reply, "d", dp->vmcal_);
}

int Dap::property_set_vmcal(sd_bus *bus, const char *path,
                            const char *interface, const char *property,
                            sd_bus_message *reply, void *userdata,
                            sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  double vmcal;
  r = sd_bus_message_read(reply, "d", &vmcal);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d %s : failed to read bus messsage\n", __LINE__,
                  __func__);
    return sd_bus_reply_method_return(reply, NULL);
  }
  dp->SetVmcal(vmcal);

  if (dp->effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(dp->effect_controller_->GetDbusConn(),
                                   DAP_DBUS_OBJ_PATH, DAP_DBUS_IF_NAME, "Vmcal",
                                   NULL);
  }
  return sd_bus_reply_method_return(reply, NULL);
}

int Dap::property_get_heightfilteren(sd_bus *bus, const char *path,
                                     const char *interface,
                                     const char *property,
                                     sd_bus_message *reply, void *userdata,
                                     sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  dp->GetHeightFilterEn();
  return sd_bus_message_append(reply, "b", dp->heightfilteren_);
}

int Dap::property_set_heightfilteren(sd_bus *bus, const char *path,
                                     const char *interface,
                                     const char *property,
                                     sd_bus_message *reply, void *userdata,
                                     sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  int heightfilteren;
  r = sd_bus_message_read(reply, "b", &heightfilteren);
  if (r < 0) {
    ADK_LOG_ERROR("Line %d %s : failed to read bus messsage\n", __LINE__,
                  __func__);
    return sd_bus_reply_method_return(reply, NULL);
  }
  dp->SetHeightFilterEn(heightfilteren);

  if (dp->effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(dp->effect_controller_->GetDbusConn(),
                                   DAP_DBUS_OBJ_PATH, DAP_DBUS_IF_NAME,
                                   "HeightFilterEn", NULL);
  }
  return sd_bus_reply_method_return(reply, NULL);
}

int Dap::property_get_speakerpresencemaskrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);

  return sd_bus_message_append(reply, "a{sv}", 2, "Min", "t",
                               dp->speakerpresencemaskrange_.min, "Max", "t",
                               dp->speakerpresencemaskrange_.max);
}
int Dap::property_get_speakerpresencemask(sd_bus *bus, const char *path,
                                          const char *interface,
                                          const char *property,
                                          sd_bus_message *reply, void *userdata,
                                          sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  dp->GetSpeakerPresenceMask();
  return sd_bus_message_append(reply, "t", dp->speakerpresencemask_);
}

int Dap::property_set_speakerpresencemask(sd_bus *bus, const char *path,
                                          const char *interface,
                                          const char *property,
                                          sd_bus_message *reply, void *userdata,
                                          sd_bus_error *error) {
  Dap *dp = static_cast<Dap *>(userdata);
  ADK_LOG_DEBUG("Dap::%s\n", __func__);
  int r = 0;
  if (false == dp->is_playing_) {
    uint64_t speakerpresencemask;
    r = sd_bus_message_read(reply, "t", &speakerpresencemask);
    if (r < 0) {
      ADK_LOG_ERROR("Line %d %s : failed to read bus messsage\n", __LINE__,
                    __func__);
      return sd_bus_reply_method_return(reply, NULL);
    }
    dp->SetSpeakerPresenceMask(speakerpresencemask);

  } else {
    ADK_LOG_INFO(
        "Line %d Property SpeakerPresenceMask is Static, can't changed when "
        "playing : %d - %s\n",
        __LINE__, r, strerror(-r));
  }
  if (dp->effect_controller_->GetDbusConn()) {
    sd_bus_emit_properties_changed(dp->effect_controller_->GetDbusConn(),
                                   DAP_DBUS_OBJ_PATH, DAP_DBUS_IF_NAME,
                                   "SpeakerPresenceMask", NULL);
  }
  return sd_bus_reply_method_return(reply, NULL);
}
