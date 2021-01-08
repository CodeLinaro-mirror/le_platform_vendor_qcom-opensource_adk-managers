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
#include <iostream>
#include <cstring>
#include <mutex>
#include "adk/log.h"
#include "effect-controller-meloD-multibandlimiter.h"

std::mutex pa8;

// Init effect handle for meloDmultibandlimiter effect
int meloDmultibandlimiter::Init() {
    pa8.lock();
    if (nullptr == port_effect_handle_) {
        port_effect_handle_ = pa_qti_port_effect_create(
            SL_IID_MELOD_MULTIBANDLIMITER_UUID,
            "speaker");  // now we harded the string, once we get
    }                    // the portID we will use it
    pa8.unlock();
    if (nullptr == port_effect_handle_) {
        ADK_LOG_ERROR("meloDmultibandlimiter pa_qti_effect_create failed\n");
        return -1;
    }
    ADK_LOG_DEBUG("meloDmultibandlimiter port_effect_handle_ %p \n", port_effect_handle_);

    /* default values */
    enable_params_.enable = 0;

    return 0;
}

// Deinit, release meloDmultibandlimiter effect handle
void meloDmultibandlimiter::Deinit() {
    if (nullptr == port_effect_handle_) {
        ADK_LOG_ERROR("meloDmultibandlimiter release port_effect_handle_ null\n");
        return;
    }
    pa8.lock();
    int r = pa_qti_port_effect_release(port_effect_handle_);
    pa8.unlock();
    if (r < 0) {
        ADK_LOG_ERROR("pa_qti_port_effect_release failed: %d and %s\n", r, strerror(-r));
    } else {
        port_effect_handle_ = nullptr;
    }
    return;
}

int meloDmultibandlimiter::GetEnableParams() {
    if (nullptr == port_effect_handle_) {
        ADK_LOG_ERROR("%s : port_effect_handle_ null\n", __func__);
        return -1;
    }

    int32_t rc = 0;
    pa_qti_effect_param_t *cmd_data, *reply_data;

    /* Fill-in command data */
    uint32_t cmd_size = sizeof(pa_qti_effect_param_t) + sizeof(int32_t);
    uint32_t arr3[cmd_size];
    cmd_data = (pa_qti_effect_param_t *)arr3;
    cmd_data->psize = sizeof(int32_t);
    cmd_data->vsize = sizeof(audproc_multibandlimiter_enable_param_t);
    *(int32_t *)cmd_data->data = MELODMULTIBANDLIMITER_PARAM_ENABLE;

    /* Reply details */
    uint32_t reply_size = cmd_size + sizeof(audproc_multibandlimiter_enable_param_t);
    uint32_t arr2[reply_size];
    reply_data = (pa_qti_effect_param_t *)arr2;

    pa8.lock();
    rc = pa_qti_effect_command(port_effect_handle_, PA_QTI_EFFECT_CMD_GET_PARAM,
        cmd_size, (void *)cmd_data, reply_size,
        (void *)reply_data);
    pa8.unlock();
    if (rc < 0) {
        ADK_LOG_ERROR("pa_qti_effect_command get param failed: %d %s\n ", rc, strerror(-rc));
        return rc;
    } else {
        memcpy(&enable_params_, reply_data->data, sizeof(audproc_multibandlimiter_enable_param_t));
        ADK_LOG_INFO("%s enable : %d\n", __func__, enable_params_.enable);
    }
    return rc;
}

int meloDmultibandlimiter::SetEnableParams(audproc_multibandlimiter_enable_param_t params) {
    if (nullptr == port_effect_handle_) {
        ADK_LOG_ERROR("%s : port_effect_handle_ null\n", __func__);
        return -1;
    }

    int32_t rc = 0;
    /* command data */
    uint32_t array_size = sizeof(pa_qti_effect_param_t) + sizeof(int32_t) + sizeof(audproc_multibandlimiter_enable_param_t);
    uint32_t buf32[array_size];
    pa_qti_effect_param_t *values;

    values = (pa_qti_effect_param_t *)buf32;
    values->psize = sizeof(int32_t);
    values->vsize = sizeof(audproc_multibandlimiter_enable_param_t);
    *(int32_t *)values->data = MELODMULTIBANDLIMITER_PARAM_ENABLE;
    memcpy((values->data + values->psize), &params, values->vsize);

    int32_t reply_data = 0;
    uint32_t reply_size = sizeof(int32_t);

    pa8.lock();
    rc = pa_qti_effect_command(port_effect_handle_, PA_QTI_EFFECT_CMD_SET_PARAM,
        array_size, (void *)values, reply_size,
        (void *)&reply_data);
    pa8.unlock();
    if (rc < 0) {
        ADK_LOG_ERROR("pa_qti_effect_command set param failed: %d %s\n ", rc, strerror(-rc));
    } else {
        rc = GetEnableParams();
    }
    return rc;
}

int meloDmultibandlimiter::SetEnable(bool enable) {
    audproc_multibandlimiter_enable_param_t enable_params;
    enable_params.enable = (enable) ? 1 : 0;
    if (enable_params.enable == enable_params_.enable) {
        ADK_LOG_ERROR("%s trying to set same setting %d\n", __func__, enable);
        return -1;
    }
    return SetEnableParams(enable_params);
}

bool meloDmultibandlimiter::GetEnable() {
    int rc = GetEnableParams();
    if (rc < 0) {
        ADK_LOG_ERROR("%s trying to get enable params failed %d\n", __func__, rc);
    }

    bool enabled = (enable_params_.enable == 0) ? false : true;
    ADK_LOG_DEBUG("%s return %s\n", __func__, (enabled) ? "true" : "false");
    return enabled;
}
