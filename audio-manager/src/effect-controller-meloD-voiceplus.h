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
 *  @file    effect-controller-meloD-voiceplus.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_MELOD_VOICEPLUS_H_
#define AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_MELOD_VOICEPLUS_H_

#include <cstdint>

#ifdef __cplusplus
extern "C" {
#endif

#include <mm-audio/pa_qti_effect/pa_qti_effect.h>
#include <mm-audio/pa_qti_effect/pa_qti_effect_meloD_voiceplus.h>

#ifdef __cplusplus
}
#endif

#define MELOD_VOICEPLUS_UUID "6313135692061697542672832868147185255"

class meloDvoiceplus{
 private:
    audproc_voiceplus_enable_param_t enable_params_;
    audproc_voiceplus_setup_param_t  setup_params_;
    pa_qti_effect_handle_t port_effect_handle_ = nullptr;

 public:
    int Init();
    void Deinit();
    int SetEnable(bool enable);
    bool GetEnable();
    int SetEffectStrength(uint16_t effectStrength);
    uint16_t GetEffectStrength();

 private:
    int GetEnableParams();
    int SetEnableParams(audproc_voiceplus_enable_param_t params);
    int GetSetupParams();
    int SetSetupParams(audproc_voiceplus_setup_param_t params);
};

#endif  // AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_MELOD_VOICEPLUS_H_
