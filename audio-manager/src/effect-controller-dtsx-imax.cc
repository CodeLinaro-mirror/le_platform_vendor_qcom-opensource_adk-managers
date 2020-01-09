/*
 * Copyright (c) 2019-2020, The Linux Foundation. All rights reserved.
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
 *  @file    effect-controller-dts-imax.cc
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    This code provide sdbus interface for audio-manager.
 *    Audio-manager can call dts-imax dbus method/properties using
 *    these wrappers.
 ***************************************************************/

#include <iostream>
#include <mutex>
#include <tuple>

#include "adk/log.h"
#include "effect-controller.h"

const sd_bus_vtable DtsXimax::dtsximax_dbus_vtable_[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_WRITABLE_PROPERTY("T1CCMode", "i",
        DtsXimax::PropertyGetT1CCMode,
        DtsXimax::PropertySetT1CCMode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("T1CCModeRange", "a{sv}",
        DtsXimax::PropertyGetT1CCModeRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("GetInputLayout", "i",
        DtsXimax::PropertyGetGetInputLayout, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("GetT1CCState", "i",
        DtsXimax::PropertyGetGetT1CCState, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("ExtppChannelEnable", "i",
        DtsXimax::PropertyGetExtppChannelEnable,
        DtsXimax::PropertySetExtppChannelEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("ExtppChannelEnableRange", "a{sv}",
        DtsXimax::PropertyGetExtppChannelEnableRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("ExtppBasslevel", "d",
        DtsXimax::PropertyGetExtppBasslevel,
        DtsXimax::PropertySetExtppBasslevel, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("ExtppBasslevelRange", "a{sv}",
        DtsXimax::PropertyGetExtppBasslevelRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("ExtppDynamics", "d",
        DtsXimax::PropertyGetExtppDynamics,
        DtsXimax::PropertySetExtppDynamics, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("ExtppDynamicsRange", "a{sv}",
        DtsXimax::PropertyGetExtppDynamicsRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("ExtppSpeakersize", "i",
        DtsXimax::PropertyGetExtppSpeakersize,
        DtsXimax::PropertySetExtppSpeakersize, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("ExtppSpeakersizeRange", "a{sv}",
        DtsXimax::PropertyGetExtppSpeakersizeRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("SmallSpeakerMask", "i",
        DtsXimax::PropertyGetSmallSpeakerMask,
        DtsXimax::PropertySetSmallSpeakerMask, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("SmallSpeakerMaskRange", "a{sv}",
        DtsXimax::PropertyGetSmallSpeakerMaskRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_VTABLE_END};

// DtsXimax constructor
DtsXimax::DtsXimax(EffectsController *effect_controller)
    : effect_controller_{effect_controller} {
    ADK_LOG_DEBUG("constructor :  %s", __func__);

    // Set default values for all dbus properties
    t1_ccmode_ = 0;
    t1_ccmode_range_.min = 0;
    t1_ccmode_range_.max = 10;
    get_input_layout_ = 0;
    get_t1_ccstate_ = 0;
    extpp_channel_enable_ = 0;
    extpp_channel_enable_range_.min = 0;
    extpp_channel_enable_range_.max = 10;
    extpp_basslevel_ = 0;
    extpp_basslevel_range_.min = 0;
    extpp_basslevel_range_.max = 10;
    extpp_dynamics_ = 0;
    extpp_dynamics_range_.min = 0;
    extpp_dynamics_range_.max = 10;
    extpp_speakersize_ = 0;
    extpp_speakersize_range_.min = 0;
    extpp_speakersize_range_.max = 10;
    small_speaker_mask_ = 0;
    small_speaker_mask_range_.min = 0;
    small_speaker_mask_range_.max = 10;
}

void DtsXimax::EmitChange(const char property_name[], int &r) {
    if (effect_controller_->GetDbusConn()) {
        r = sd_bus_emit_properties_changed(effect_controller_->GetDbusConn(),
            kDtsXImaxDbusObjPath,
            kDtsXImaxDbusIfName, property_name,
            NULL);
        if (r < 0)
            ADK_LOG_ERROR("DtsXimax::%s, failed for property - %s, erorr %d - %s",
                __func__, property_name, r, strerror(-r));
    }
}

int DtsXimax::Init() {
    ADK_LOG_DEBUG("Line %d %s", __LINE__, __func__);
    // registering vtable with bus
    int r = 0;

    if (effect_controller_->GetDbusConn()) {
        r = sd_bus_add_object_vtable(effect_controller_->GetDbusConn(), NULL,
            kDtsXImaxDbusObjPath,  // object path
            kDtsXImaxDbusIfName,   // interface name
            dtsximax_dbus_vtable_, this);

        if (r < 0) {
            ADK_LOG_ERROR("Line %d DtsXimax::%s, VTable creation failed, error %d - %s",
                __LINE__, __func__, r, strerror(-r));
            return r;
        }
        ADK_LOG_DEBUG("DtsXimax::%s VTable creation success \n", __func__);
        InitPropertiesFromDB();
        r = sd_bus_emit_object_added(effect_controller_->GetDbusConn(), kDtsXImaxDbusObjPath);
        if (r < 0) {
            ADK_LOG_ERROR("Line %d DtsXimax::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("Object added emission failed \n");
        }
    }
    return r;
}

void DtsXimax::InitPropertiesFromDB() {
    int value_int;
    double value_double;
    int r;

    if (effect_controller_->LoadFromDB(kDiT1CCMode, value_int)) {
        if (effect_controller_->InRange(t1_ccmode_range_, value_int) == 0) {
            t1_ccmode_ = static_cast<int32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDiGetInputLayout, value_int)) {
        get_input_layout_ = static_cast<int32_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kDiGetT1CCState, value_int)) {
        get_t1_ccstate_ = static_cast<int32_t>(value_int);
    }
    if (effect_controller_->LoadFromDB(kDiExtppChannelEnable, value_int)) {
        if (effect_controller_->InRange(extpp_channel_enable_range_, value_int) == 0) {
            extpp_channel_enable_ = static_cast<int32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDiExtppBasslevel, value_double)) {
        if (effect_controller_->InRange(extpp_basslevel_range_, value_double) == 0) {
            extpp_basslevel_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kDiExtppDynamics, value_double)) {
        if (effect_controller_->InRange(extpp_dynamics_range_, value_double) == 0) {
            extpp_dynamics_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kDiExtppSpeakersize, value_int)) {
        if (effect_controller_->InRange(extpp_speakersize_range_, value_int) == 0) {
            extpp_speakersize_ = static_cast<int32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kDiSmallSpeakerMask, value_int)) {
        if (effect_controller_->InRange(small_speaker_mask_range_, value_int) == 0) {
            small_speaker_mask_ = static_cast<int32_t>(value_int);
        }
    }
}

int DtsXimax::PropertyGetT1CCMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    return sd_bus_message_append(reply, "i", di->t1_ccmode_);
}

int DtsXimax::PropertySetT1CCMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    int32_t t1_ccmode;
    int r = 0;
    r = sd_bus_message_read(reply, "i", &t1_ccmode);
    if (r < 0) {
        return r;
    }
    if (di->effect_controller_->InRange(di->t1_ccmode_range_, t1_ccmode) == 0) {
        di->effect_controller_->SaveToDB(kDiT1CCMode, static_cast<int>(t1_ccmode));
        di->t1_ccmode_ = t1_ccmode;
        di->EmitChange("T1CCMode", r);
    }
    return r;
}
int DtsXimax::PropertyGetT1CCModeRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", di->t1_ccmode_range_.min,
        "Max", "i", di->t1_ccmode_range_.max);
}

int DtsXimax::PropertyGetGetInputLayout(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    return sd_bus_message_append(reply, "i", di->get_input_layout_);
}

int DtsXimax::PropertyGetGetT1CCState(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    return sd_bus_message_append(reply, "i", di->get_t1_ccstate_);
}

int DtsXimax::PropertyGetExtppChannelEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    return sd_bus_message_append(reply, "i", di->extpp_channel_enable_);
}

int DtsXimax::PropertySetExtppChannelEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    int32_t extpp_channel_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "i", &extpp_channel_enable);
    if (r < 0) {
        return r;
    }
    if (di->effect_controller_->InRange(di->extpp_channel_enable_range_, extpp_channel_enable) == 0) {
        di->effect_controller_->SaveToDB(kDiExtppChannelEnable, static_cast<int>(extpp_channel_enable));
        di->extpp_channel_enable_ = extpp_channel_enable;
        di->EmitChange("ExtppChannelEnable", r);
    }
    return r;
}
int DtsXimax::PropertyGetExtppChannelEnableRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", di->extpp_channel_enable_range_.min,
        "Max", "i", di->extpp_channel_enable_range_.max);
}

int DtsXimax::PropertyGetExtppBasslevel(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    return sd_bus_message_append(reply, "d", di->extpp_basslevel_);
}

int DtsXimax::PropertySetExtppBasslevel(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    double extpp_basslevel;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &extpp_basslevel);
    if (r < 0) {
        return r;
    }
    if (di->effect_controller_->InRange(di->extpp_basslevel_range_, extpp_basslevel) == 0) {
        di->effect_controller_->SaveToDB(kDiExtppBasslevel, static_cast<double>(extpp_basslevel));
        di->extpp_basslevel_ = extpp_basslevel;
        di->EmitChange("ExtppBasslevel", r);
    }
    return r;
}
int DtsXimax::PropertyGetExtppBasslevelRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", di->extpp_basslevel_range_.min,
        "Max", "d", di->extpp_basslevel_range_.max);
}

int DtsXimax::PropertyGetExtppDynamics(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    return sd_bus_message_append(reply, "d", di->extpp_dynamics_);
}

int DtsXimax::PropertySetExtppDynamics(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    double extpp_dynamics;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &extpp_dynamics);
    if (r < 0) {
        return r;
    }
    if (di->effect_controller_->InRange(di->extpp_dynamics_range_, extpp_dynamics) == 0) {
        di->effect_controller_->SaveToDB(kDiExtppDynamics, static_cast<double>(extpp_dynamics));
        di->extpp_dynamics_ = extpp_dynamics;
        di->EmitChange("ExtppDynamics", r);
    }
    return r;
}
int DtsXimax::PropertyGetExtppDynamicsRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", di->extpp_dynamics_range_.min,
        "Max", "d", di->extpp_dynamics_range_.max);
}

int DtsXimax::PropertyGetExtppSpeakersize(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    return sd_bus_message_append(reply, "i", di->extpp_speakersize_);
}

int DtsXimax::PropertySetExtppSpeakersize(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    int32_t extpp_speakersize;
    int r = 0;
    r = sd_bus_message_read(reply, "i", &extpp_speakersize);
    if (r < 0) {
        return r;
    }
    if (di->effect_controller_->InRange(di->extpp_speakersize_range_, extpp_speakersize) == 0) {
        di->effect_controller_->SaveToDB(kDiExtppSpeakersize, static_cast<int>(extpp_speakersize));
        di->extpp_speakersize_ = extpp_speakersize;
        di->EmitChange("ExtppSpeakersize", r);
    }
    return r;
}
int DtsXimax::PropertyGetExtppSpeakersizeRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", di->extpp_speakersize_range_.min,
        "Max", "i", di->extpp_speakersize_range_.max);
}

int DtsXimax::PropertyGetSmallSpeakerMask(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    return sd_bus_message_append(reply, "i", di->small_speaker_mask_);
}

int DtsXimax::PropertySetSmallSpeakerMask(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    int32_t small_speaker_mask;
    int r = 0;
    r = sd_bus_message_read(reply, "i", &small_speaker_mask);
    if (r < 0) {
        return r;
    }
    if (di->effect_controller_->InRange(di->small_speaker_mask_range_, small_speaker_mask) == 0) {
        di->effect_controller_->SaveToDB(kDiSmallSpeakerMask, static_cast<int>(small_speaker_mask));
        di->small_speaker_mask_ = small_speaker_mask;
        di->EmitChange("SmallSpeakerMask", r);
    }
    return r;
}
int DtsXimax::PropertyGetSmallSpeakerMaskRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("DtsXimax::%s\n", __func__);
    DtsXimax *di = static_cast<DtsXimax *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "i", di->small_speaker_mask_range_.min,
        "Max", "i", di->small_speaker_mask_range_.max);
}
