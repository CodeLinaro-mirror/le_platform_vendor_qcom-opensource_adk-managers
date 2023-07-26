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
 *  @file    Effect-Controller.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_H_
#define AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_H_

#include <pulse/pulseaudio.h>

#include <cstdint>
#include <list>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "adk/log.h"
#include "audio-manager.h"
#include "effect-controller-bassboost.h"
#ifdef CONTROLLER_MELOD_EFFECTS
#include "effect-controller-dap.h"
#include "effect-controller-dtsx-imax.h"
#include "effect-controller-meloD.h"
#include "effect-controller-virtualx-mcdynamics.h"
#include "effect-controller-virtualx-soundx.h"
#include "effect-controller-neuralx.h"
#endif  // CONTROLLER_MELOD_EFFECTS
#include "effect-controller-equalizer.h"
#include "effect-controller-presetreverb.h"
#include "effect-controller-trumpet.h"
#include "effect-controller-audiosphere.h"

#define CONTEXT "EffectsController"
#include <systemd/sd-bus.h>

//Declaring UNUSED for warning free compilation for unused variables in callbacks
#ifdef __GNUC__
#define UNUSED(x) UNUSED_##x __attribute__((__unused__))
#else
#define UNUSED(x) UNUSED_##x
#endif

#define TRUE 1

// effects controller dbus constants
const char kEffectsDbusObjPath[] = "/com/qualcomm/qti/adk/audiomanager/effects";
const char kEffectsDbusIface[] = "com.qualcomm.qti.adk.audiomanager.effects";

// Effects Enable keys
const char kBbEnabled[] = "audio.manager.bb_enabled";
#ifdef CONTROLLER_MELOD_EFFECTS
const char kDpEnabled[] = "audio.manager.dp_enabled";
const char kDiEnabled[] = "audio.manager.di_enabled";
const char kMdEnabled[] = "audio.manager.md_enabled";
const char kVmEnabled[] = "audio.manager.vm_enabled";
const char kVsEnabled[] = "audio.manager.vs_enabled";
const char kNxEnabled[] = "audio.manager.nx_enabled";
#endif //CONTROLLER_MELOD_EFFECTS
const char kEqEnabled[] = "audio.manager.eq_enabled";
const char kTpEnabled[] = "audio.manager.tp_enabled";
const char kPrEnabled[] = "audio.manager.pr_enabled";
const char kAsEnabled[] = "audio.manager.as_enabled"; /* Audio Sphere */

class EffectsController : public adk::audiomanager::IController {
 private:
    struct EffectInfo {
        std::string name;
        std::string db_key;
        std::function<bool(bool)> update_effect_status;
    };

    adk::audiomanager::IAudioManager &audio_manager_;
    /// Pulse audio specific members
    pa_sink_info sink_;
    pa_sink_info port_;
    pa_threaded_mainloop *mainloop_ = NULL;
    pa_mainloop_api *mainloop_api_ = NULL;
    pa_context *context_ = NULL;

    sd_bus *dbus_conn_;
    std::mutex *session_bus_mtx_ = NULL;

    std::unordered_map<std::string, std::tuple<EffectInfo, bool>> supported_effects_;
    std::shared_ptr<Bassboost> bassboost_;
    std::shared_ptr<Trumpet> trumpet_;
    std::shared_ptr<Equalizer> equalizer_;
    std::shared_ptr<PresetReverb> presetreverb_;
#ifdef CONTROLLER_MELOD_EFFECTS
    std::shared_ptr<Dap> dap_;
    std::shared_ptr<VirtualXSoundX> virtualx_soundx_;
    std::shared_ptr<VirtualXMCDynamics> virtualx_mcdynamics_;
    std::shared_ptr<NeuralX> neuralx_;
    std::shared_ptr<MeloD> meloD_;
    std::shared_ptr<DtsXimax> dtsximax_;
#endif
    std::shared_ptr<AudioSphere> audiosphere_;

    struct range_double {
        double min;
        double max;
    };

    double gst_volume_;
    range_double gst_volume_range_;
    void EmitChange(const char property_name[], int &r);

 public:
    explicit EffectsController(adk::audiomanager::IAudioManager &audio_manager);
    ~EffectsController() = default;

    virtual void AddListeners();
    virtual void AddSender();
    virtual void Init();
    virtual void Deinit();
    sd_bus *GetDbusConn();
    uint32_t GetSinkId();
    uint32_t GetPortId();
    adk::audiomanager::IAudioManager &GetAudioManger();

    template <typename T>
    bool SaveToDB(const char key[], T value) {
        if (audio_manager_.Save(key, value)) {
            ADK_LOG_INFO("Key %s saved to database ", key);
            return true;
        }
        ADK_LOG_ERROR("Key %s failed to save to database ", key);
        return false;
    }

    template <typename T>
    bool LoadFromDB(const char key[], T &value) {
        if (audio_manager_.Load(key, &value)) {
            ADK_LOG_INFO("key %s is read from database ", key);
            return true;
        }
        ADK_LOG_ERROR("Key %s failed to read from database ", key);
        return false;
    }

    template <typename T1, typename T2>
    int InRange(T1 range, T2 value) {
        if (value < range.min || range.max < value) {
            ADK_LOG_ERROR("%lu out of range", value);
            ADK_LOG_ERROR("Accepted values are in range [%lu, %lu] ", range.min, range.max);
            return -1;
        }
        return 0;
    }

 private:
    std::unordered_map<std::string, std::string> ListPAEffects();
    std::string desc_uuid_to_string(pa_qti_effect_descriptor_t desc[],
        int index);
    bool PAInit();
    void PAQuit(int r = 0);
    int PARun();
    static void context_state_callback(pa_context *c, void *userdata);
    static void get_sink_info_callback(pa_context *c, const pa_sink_info *i,
        int eol, void *userdata);

    void InitSupportedEffects();

    void EmitPropertyChange(const std::string &property_name, int &r);
    bool UpdateEffectStatus(const std::string &uuid, bool status);

    // dbus handlers
    static int PropertyGetSupportedEffects(
        sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int MethodEnableEffect(
        sd_bus_message *m,
        void *userdata,
        sd_bus_error *ret_error);
    static int MethodDisableEffect(
        sd_bus_message *m,
        void *userdata,
        sd_bus_error *ret_error);
    static int MethodListEffects(
        sd_bus_message *m,
        void *userdata,
        sd_bus_error *ret_error);
    static int PropertyGetGstVolume(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetGstVolume(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
};

#endif  // AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_H_
