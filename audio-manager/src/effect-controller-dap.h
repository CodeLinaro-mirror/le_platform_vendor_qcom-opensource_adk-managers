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
 *  @file    Effect-Controller-dap.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    This code provide sdbus interface for audio-manager.
 *    Audio-manager can call dap dbus method/properties using
 *    these wrappers.
 ***************************************************************/
#ifndef AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_DAP_H_
#define AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_DAP_H_

#include <cstdint>
#include "audio-manager.h"

#define CONTEXT "EffectsControllerDap"
#include <systemdq/sd-bus.h>

#define DAP_UUID "109ddea4d91c4969a2346fbe2ad0ef3a"
#define DAP_DBUS_OBJ_PATH EFFECTS_DBUS_OBJ_PATH "/" DAP_UUID
#define DAP_DBUS_IF_NAME AUDIOMANAGER_DBUS_IF_NAME ".dap"

#define BE_DAP_IF_NAME "com.qcom.dolby.harmonious.properties.DAP"
#define BE_DAP_SERVICE_NAME "com.qcom.dolby.harmonious.properties.DAP"
#define BE_DAP_DBUS_OBJ_PATH "/com/qcom/dolby/harmonious/properties/DAP"
#define BE_DAP_DBUS_IF_NAME "com.qcom.dolby.harmonious.properties"

const char dap_sink_name[] = "offload0.virtualxsink";
const char kdp_upmixenable[] = "audio.manager.dp_upmixenable";
const char kdp_vlampen[] = "audio.manager.dp_vlampen";
const char kdp_virtualizationenable[] = "audio.manager.dp_virtualizationenable";
const char kdp_virtualizerfrontspeakerangle[] =
    "audio.manager.dp_virtualizerfrontspeakerangle";
const char kdp_virtualizersurroundspeakerangle[] =
    "audio.manager.dp_virtualizersurroundspeakerangle";
const char kdp_virtualizerheightspeakerangle[] =
    "audio.manager.dp_virtualizerheightspeakerangle";
const char kdp_virtualizerrearsurroundspeaker[] =
    "audio.manager.dp_virtualizerrearsurroundspeaker";
const char kdp_post[] = "audio.manager.dp_post";
const char kdp_mode[] = "audio.manager.dp_mode";
const char kdp_vmcal[] = "audio.manager.dp_vmcal";
const char kdp_heightfilteren[] = "audio.manager.dp_heightfilteren";
const char kdp_speakerpresencemask[] = "audio.manager.dp_speakerpresencemask";

class EffectsController;

class Dap {
 private:
  EffectsController *effect_controller_;
  struct range_double {
    double min;
    double max;
  };
  struct range_uint8 {
    uint8_t min;
    uint8_t max;
  };
  struct range_uint64 {
    uint64_t min;
    uint64_t max;
  };
  sd_bus *bus_dp_;
  bool upmixenable_;
  bool vlampen_;
  bool virtualizationenable_;
  range_uint8 virtualizerfrontspeakeranglerange_;
  uint8_t virtualizerfrontspeakerangle_;
  range_uint8 virtualizersurroundspeakeranglerange_;
  uint8_t virtualizersurroundspeakerangle_;
  range_uint8 virtualizerheightspeakeranglerange_;
  uint8_t virtualizerheightspeakerangle_;
  range_uint8 virtualizerrearsurroundspeakerrange_;
  uint8_t virtualizerrearsurroundspeaker_;
  bool post_;
  range_uint8 moderange_;
  uint8_t mode_;
  range_double vmcalrange_;
  double vmcal_;
  bool heightfilteren_;
  range_uint64 speakerpresencemaskrange_;
  uint64_t speakerpresencemask_;
  bool is_playing_;

 public:
  static const sd_bus_vtable dap_dbus_vtable[];
  Dap(EffectsController *effect_controller);
  /** Create is called from Init and creates Bassboost effect
   *   and stores effect handle in sink_effect_handle_ before
   */
  int Init();
  int SetPropertiesFromDB();
  int GetUpmixEnable();
  int SetUpmixEnable(bool upmixenable);
  int GetVlampEn();
  int SetVlampEn(bool vlampen);
  int GetVirtualizationEnable();
  int SetVirtualizationEnable(bool virtualizationenable);
  int GetVirtualizerFrontSpeakerAngle();
  int SetVirtualizerFrontSpeakerAngle(uint8_t virtualizerfrontspeakerangle);
  int GetVirtualizerSurroundSpeakerAngle();
  int SetVirtualizerSurroundSpeakerAngle(
      uint8_t virtualizersurroundspeakerangle);
  int GetVirtualizerHeightSpeakerAngle();
  int SetVirtualizerHeightSpeakerAngle(uint8_t virtualizerheightspeakerangle);
  int GetVirtualizerRearSurroundSpeaker();
  int SetVirtualizerRearSurroundSpeaker(uint8_t virtualizerrearsurroundspeaker);
  int GetPost();
  int SetPost(bool post);
  int GetMode();
  int SetMode(uint8_t mode);
  int GetVmcal();
  int SetVmcal(double vmcal);
  int GetHeightFilterEn();
  int SetHeightFilterEn(bool heightfilteren);
  int GetSpeakerPresenceMask();
  int SetSpeakerPresenceMask(uint64_t speakerpresencemask);

  void AddListeners();
  void HandleAudioPlayerStatusUpdate(const AdkMessage &command);
#ifdef HAVE_SYSTEMD

  static int property_get_virtualizerfrontspeakeranglerange(
      sd_bus *bus, const char *path, const char *interface,
      const char *property, sd_bus_message *reply, void *userdata,
      sd_bus_error *error);
  static int property_get_virtualizersurroundspeakeranglerange(
      sd_bus *bus, const char *path, const char *interface,
      const char *property, sd_bus_message *reply, void *userdata,
      sd_bus_error *error);
  static int property_get_virtualizerheightspeakeranglerange(
      sd_bus *bus, const char *path, const char *interface,
      const char *property, sd_bus_message *reply, void *userdata,
      sd_bus_error *error);
  static int property_get_virtualizerrearsurroundspeakerrange(
      sd_bus *bus, const char *path, const char *interface,
      const char *property, sd_bus_message *reply, void *userdata,
      sd_bus_error *error);
  static int property_get_moderange(sd_bus *bus, const char *path,
                                    const char *interface, const char *property,
                                    sd_bus_message *reply, void *userdata,
                                    sd_bus_error *error);
  static int property_get_vmcalrange(sd_bus *bus, const char *path,
                                     const char *interface,
                                     const char *property,
                                     sd_bus_message *reply, void *userdata,
                                     sd_bus_error *error);
  static int property_get_speakerpresencemaskrange(
      sd_bus *bus, const char *path, const char *interface,
      const char *property, sd_bus_message *reply, void *userdata,
      sd_bus_error *error);

  static int property_get_upmixenable(sd_bus *bus, const char *path,
                                      const char *interface,
                                      const char *property,
                                      sd_bus_message *reply, void *userdata,
                                      sd_bus_error *error);
  static int property_set_upmixenable(sd_bus *bus, const char *path,
                                      const char *interface,
                                      const char *property,
                                      sd_bus_message *reply, void *userdata,
                                      sd_bus_error *error);
  static int property_get_vlampen(sd_bus *bus, const char *path,
                                  const char *interface, const char *property,
                                  sd_bus_message *reply, void *userdata,
                                  sd_bus_error *error);
  static int property_set_vlampen(sd_bus *bus, const char *path,
                                  const char *interface, const char *property,
                                  sd_bus_message *reply, void *userdata,
                                  sd_bus_error *error);
  static int property_get_virtualizationenable(sd_bus *bus, const char *path,
                                               const char *interface,
                                               const char *property,
                                               sd_bus_message *reply,
                                               void *userdata,
                                               sd_bus_error *error);
  static int property_set_virtualizationenable(sd_bus *bus, const char *path,
                                               const char *interface,
                                               const char *property,
                                               sd_bus_message *reply,
                                               void *userdata,
                                               sd_bus_error *error);
  static int property_get_virtualizerfrontspeakerangle(
      sd_bus *bus, const char *path, const char *interface,
      const char *property, sd_bus_message *reply, void *userdata,
      sd_bus_error *error);
  static int property_set_virtualizerfrontspeakerangle(
      sd_bus *bus, const char *path, const char *interface,
      const char *property, sd_bus_message *reply, void *userdata,
      sd_bus_error *error);
  static int property_get_virtualizersurroundspeakerangle(
      sd_bus *bus, const char *path, const char *interface,
      const char *property, sd_bus_message *reply, void *userdata,
      sd_bus_error *error);
  static int property_set_virtualizersurroundspeakerangle(
      sd_bus *bus, const char *path, const char *interface,
      const char *property, sd_bus_message *reply, void *userdata,
      sd_bus_error *error);
  static int property_get_virtualizerheightspeakerangle(
      sd_bus *bus, const char *path, const char *interface,
      const char *property, sd_bus_message *reply, void *userdata,
      sd_bus_error *error);
  static int property_set_virtualizerheightspeakerangle(
      sd_bus *bus, const char *path, const char *interface,
      const char *property, sd_bus_message *reply, void *userdata,
      sd_bus_error *error);
  static int property_get_virtualizerrearsurroundspeaker(
      sd_bus *bus, const char *path, const char *interface,
      const char *property, sd_bus_message *reply, void *userdata,
      sd_bus_error *error);
  static int property_set_virtualizerrearsurroundspeaker(
      sd_bus *bus, const char *path, const char *interface,
      const char *property, sd_bus_message *reply, void *userdata,
      sd_bus_error *error);
  static int property_get_post(sd_bus *bus, const char *path,
                               const char *interface, const char *property,
                               sd_bus_message *reply, void *userdata,
                               sd_bus_error *error);
  static int property_set_post(sd_bus *bus, const char *path,
                               const char *interface, const char *property,
                               sd_bus_message *reply, void *userdata,
                               sd_bus_error *error);
  static int property_get_mode(sd_bus *bus, const char *path,
                               const char *interface, const char *property,
                               sd_bus_message *reply, void *userdata,
                               sd_bus_error *error);
  static int property_set_mode(sd_bus *bus, const char *path,
                               const char *interface, const char *property,
                               sd_bus_message *reply, void *userdata,
                               sd_bus_error *error);
  static int property_get_vmcal(sd_bus *bus, const char *path,
                                const char *interface, const char *property,
                                sd_bus_message *reply, void *userdata,
                                sd_bus_error *error);
  static int property_set_vmcal(sd_bus *bus, const char *path,
                                const char *interface, const char *property,
                                sd_bus_message *reply, void *userdata,
                                sd_bus_error *error);
  static int property_get_heightfilteren(sd_bus *bus, const char *path,
                                         const char *interface,
                                         const char *property,
                                         sd_bus_message *reply, void *userdata,
                                         sd_bus_error *error);
  static int property_set_heightfilteren(sd_bus *bus, const char *path,
                                         const char *interface,
                                         const char *property,
                                         sd_bus_message *reply, void *userdata,
                                         sd_bus_error *error);
  static int property_get_speakerpresencemask(sd_bus *bus, const char *path,
                                              const char *interface,
                                              const char *property,
                                              sd_bus_message *reply,
                                              void *userdata,
                                              sd_bus_error *error);
  static int property_set_speakerpresencemask(sd_bus *bus, const char *path,
                                              const char *interface,
                                              const char *property,
                                              sd_bus_message *reply,
                                              void *userdata,
                                              sd_bus_error *error);

#endif
};

#endif  // AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_DAP_H_
