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
/*
 * Changes from Qualcomm Innovation Center are provided under the following license:
 *
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

/*************************************************************
 *  @file    Effect-Controller-virtualx-soundx.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    This code provide sdbus interface for audio-manager.
 *    Audio-manager can call virtualx soundx dbus method/properties using
 *    these wrappers.
 ***************************************************************/
#ifndef AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_VIRTUALX_SOUNDX_H_
#define AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_VIRTUALX_SOUNDX_H_

#include <systemd/sd-bus.h>

#include <cstdint>

const char kVirtualXSoundXUuid[] = "ba53503374c641d0b2b02545f17a3a3c";
const char kVirtualXSoundXDbusIfName[] = "com.qualcomm.qti.adk.audiomanager.virtualx.soundx";
const char kVirtualXSoundXDbusObjPath[] =
    "/com/qualcomm/qti/adk/audiomanager/effects/ba53503374c641d0b2b02545f17a3a3c";

// Data Base Keys
const char kVsDiscard[] =
    "audio.manager.vs_discard";
const char kVsHeightDiscard[] =
    "audio.manager.vs_heightdiscard";
const char kVsInMode[] =
    "audio.manager.vs_inmode";
const char kVsOutMode[] =
    "audio.manager.vs_outmode";
const char kVsInGain[] =
    "audio.manager.vs_ingain";
const char kVsOutGain[] =
    "audio.manager.vs_outgain";
const char kVsDownMixCoEff[] =
    "audio.manager.vs_downmixcoeff";
const char kVsVirtualHeightEnable[] =
    "audio.manager.vs_virtualheightenable";
const char kVsVirtualHeightDecorrEnable[] =
    "audio.manager.vs_virtualheightdecorrenable";
const char kVsVirtualHeightElevfltEnable[] =
    "audio.manager.vs_virtualheightelevfltenable";
const char kVsVirtualHeightSurroundEnable[] =
    "audio.manager.vs_virtualheightsurroundenable";
const char kVsVirtualHeightToneAdjust[] =
    "audio.manager.vs_virtualheighttoneadjust";
const char kVsVirtualHeightUpmixEnable[] =
    "audio.manager.vs_virtualheightupmixenable";
const char kVsHeightUpmixDelay[] =
    "audio.manager.vs_heightupmixdelay";
const char kVsHeightUpmixHpbEnable[] =
    "audio.manager.vs_heightupmixhpbenable";
const char kVsHeightUpmixHpbPan[] =
    "audio.manager.vs_heightupmixhpbpan";
const char kVsHeightUpmixQclsCutGain[] =
    "audio.manager.vs_heightupmixqclscutgain";
const char kVsHeightUpmixQclsBoostGain[] =
    "audio.manager.vs_heightupmixqclsboostgain";
const char kVsTshd2HorizEnable[] =
    "audio.manager.vs_tshd2horizenable";
const char kVsTshd2HorizCentFrntMix[] =
    "audio.manager.vs_tshd2horizcentfrntmix";
const char kVsTshd2HorizSurEnable[] =
    "audio.manager.vs_tshd2horizsurenable";
const char kVsTshd2HorizSurLevel[] =
    "audio.manager.vs_tshd2horizsurlevel";
const char kVsTshd2HorizPercurSelEnable[] =
    "audio.manager.vs_tshd2horizpercurselenable";
const char kVsTshd2HorizFtrTbhdxEnable[] =
    "audio.manager.vs_tshd2horizftrtbhdxenable";
const char kVsTshd2HorizFtrTbhdxProcMode[] =
    "audio.manager.vs_tshd2horizftrtbhdxprocmode";
const char kVsTshd2HorizFrtTbhdxSpkSz[] =
    "audio.manager.vs_tshd2horizfrttbhdxspksz";
const char kVsTshd2HorizFrtTbhdxDynms[] =
    "audio.manager.vs_tshd2horizfrttbhdxdynms";
const char kVsTshd2HorizFrtTbhdxHpEnable[] =
    "audio.manager.vs_tshd2horizfrttbhdxhpenable";
const char kVsTshd2HorizFrtTbhdxHpOrder[] =
    "audio.manager.vs_tshd2horizfrttbhdxhporder";
const char kVsTshd2HorizFrtTbhdxBass[] =
    "audio.manager.vs_tshd2horizfrttbhdxbass";
const char kVsTshd2HorizFrtTbhdxExtraBass[] =
    "audio.manager.vs_tshd2horizfrttbhdxextrabass";
const char kVsTshd2HorizCtrTbhdxEnable[] =
    "audio.manager.vs_tshd2horizctrtbhdxenable";
const char kVsTshd2HorizCtrTbhdxSpkSz[] =
    "audio.manager.vs_tshd2horizctrtbhdxspksz";
const char kVsTshd2HorizCtrTbhdxDynms[] =
    "audio.manager.vs_tshd2horizctrtbhdxdynms";
const char kVsTshd2HorizCtrTbhdxHpEnable[] =
    "audio.manager.vs_tshd2horizctrtbhdxhpenable";
const char kVsTshd2HorizCtrTbhdxHpOrder[] =
    "audio.manager.vs_tshd2horizctrtbhdxhporder";
const char kVsTshd2HorizCtrTbhdxBass[] =
    "audio.manager.vs_tshd2horizctrtbhdxbass";
const char kVsTshd2HorizCtrTbhdxExtraBass[] =
    "audio.manager.vs_tshd2horizctrtbhdxextrabass";
const char kVsTshd2HorizSurTbhdxEnable[] =
    "audio.manager.vs_tshd2horizsurtbhdxenable";
const char kVsTshd2HorizSurTbhdxProcMode[] =
    "audio.manager.vs_tshd2horizsurtbhdxprocmode";
const char kVsTshd2HorizSurTbhdxSpkSz[] =
    "audio.manager.vs_tshd2horizsurtbhdxspksz";
const char kVsTshd2HorizSurTbhdxDynms[] =
    "audio.manager.vs_tshd2horizsurtbhdxdynms";
const char kVsTshd2HorizSurTbhdxHpEnable[] =
    "audio.manager.vs_tshd2horizsurtbhdxhpenable";
const char kVsTshd2HorizSurTbhdxHpOrder[] =
    "audio.manager.vs_tshd2horizsurtbhdxhporder";
const char kVsTshd2HorizSurTbhdxBass[] =
    "audio.manager.vs_tshd2horizsurtbhdxbass";
const char kVsTshd2HorizSurTbhdxExtraBass[] =
    "audio.manager.vs_tshd2horizsurtbhdxextrabass";
const char kVsTshd2HorixLfeTbhdxEnable[] =
    "audio.manager.vs_tshd2horixlfetbhdxenable";
const char kVsTshd2HorizLfeTbhdxSpkSz[] =
    "audio.manager.vs_tshd2horizlfetbhdxspksz";
const char kVsTshd2HorizLfeTbhdxBass[] =
    "audio.manager.vs_tshd2horizlfetbhdxbass";
const char kVsTshd2HorizLfeTbhdxGain[] =
    "audio.manager.vs_tshd2horizlfetbhdxgain";
const char kVsTshd2HorizFrtDefEnable[] =
    "audio.manager.vs_tshd2horizfrtdefenable";
const char kVsTshd2HorizFrtDef[] =
    "audio.manager.vs_tshd2horizfrtdef";
const char kVsTshd2HorizSurDefEnable[] =
    "audio.manager.vs_tshd2horizsurdefenable";
const char kVsTshd2HorizSurDef[] =
    "audio.manager.vs_tshd2horizsurdef";
const char kVsTshd2HorizCtrDefEnable[] =
    "audio.manager.vs_tshd2horizctrdefenable";
const char kVsTshd2HorizCtrDef[] =
    "audio.manager.vs_tshd2horizctrdef";
const char kVsTshd2HorizDialogCEnable[] =
    "audio.manager.vs_tshd2horizdialogcenable";
const char kVsTshd2HorizDialogC[] =
    "audio.manager.vs_tshd2horizdialogc";
const char kVsTshd2HorizFrtShpfEnable[] =
    "audio.manager.vs_tshd2horizfrtshpfenable";
const char kVsTshd2HorizFrtShpfFreq[] =
    "audio.manager.vs_tshd2horizfrtshpffreq";
const char kVsTshd2HorizSurShpfEnable[] =
    "audio.manager.vs_tshd2horizsurshpfenable";
const char kVsTshd2HorizSurShpfFreq[] =
    "audio.manager.vs_tshd2horizsurshpffreq";
const char kVsAppFrtSpacehpfFreq[] =
    "audio.manager.vs_appfrtspacehpffreq";
const char kVsAppSurSpacehpfFreq[] =
    "audio.manager.vs_appsurspacehpffreq";
const char kVsAppFrtTbhdxSpkSize[] =
    "audio.manager.vs_appfrttbhdxspksize";
const char kVsAppFrtTbhdxGain[] =
    "audio.manager.vs_appfrttbhdxgain";
const char kVsAppFrtTbhdxHpr[] =
    "audio.manager.vs_appfrttbhdxhpr";
const char kVsAppFrtTbhdxExtBass[] =
    "audio.manager.vs_appfrttbhdxextbass";
const char kVsAppCtrTbhdxSpkSize[] =
    "audio.manager.vs_appctrtbhdxspksize";
const char kVsAppCtrTbhdxGain[] =
    "audio.manager.vs_appctrtbhdxgain";
const char kVsAppCtrTbhdxHpr[] =
    "audio.manager.vs_appctrtbhdxhpr";
const char kVsAppCtrTbhdxExtBass[] =
    "audio.manager.vs_appctrtbhdxextbass";
const char kVsAppSurTbhdxSpkSize[] =
    "audio.manager.vs_appsurtbhdxspksize";
const char kVsAppSurTbhdxGain[] =
    "audio.manager.vs_appsurtbhdxgain";
const char kVsAppSurTbhdxHpr[] =
    "audio.manager.vs_appsurtbhdxhpr";
const char kVsAppSurTbhdxExtBass[] =
    "audio.manager.vs_appsurtbhdxextbass";
const char kVsAppSubTbhdxSpkSize[] =
    "audio.manager.vs_appsubtbhdxspksize";
const char kVsAppSubTbhdxGain[] =
    "audio.manager.vs_appsubtbhdxgain";
const char kVsAppSubTbhdxHpr[] =
    "audio.manager.vs_appsubtbhdxhpr";
const char kVsAppSubTbhdxExtBass[] =
    "audio.manager.vs_appsubtbhdxextbass";

class EffectsController;

class VirtualXSoundX {
 private:
    EffectsController *effect_controller_;
    static const sd_bus_vtable virtualx_soundx_dbus_vtable_[];

    struct range_uint32 {
        uint32_t min;
        uint32_t max;
    };
    struct range_double {
        double min;
        double max;
    };

    // Local variables to store Soundx dbus properties
    uint32_t discard_;
    uint32_t height_discard_;
    range_uint32 in_mode_range_;
    uint32_t in_mode_;
    range_uint32 out_mode_range_;
    uint32_t out_mode_;
    range_double in_gain_range_;
    double in_gain_;
    range_double out_gain_range_;
    double out_gain_;
    range_double down_mix_co_eff_range_;
    double down_mix_co_eff_;
    uint32_t virtual_height_enable_;
    uint32_t virtual_height_decorr_enable_;
    uint32_t virtual_height_elevflt_enable_;
    uint32_t virtual_height_surround_enable_;
    uint32_t virtual_height_tone_adjust_;
    uint32_t virtual_height_upmix_enable_;
    range_uint32 height_upmix_delay_range_;
    uint32_t height_upmix_delay_;
    uint32_t height_upmix_hpb_enable_;
    range_double height_upmix_hpb_pan_range_;
    double height_upmix_hpb_pan_;
    range_double height_upmix_qcls_cut_gain_range_;
    double height_upmix_qcls_cut_gain_;
    range_double height_upmix_qcls_boost_gain_range_;
    double height_upmix_qcls_boost_gain_;
    uint32_t tshd2_horiz_enable_;
    range_double tshd2_horiz_cent_frnt_mix_range_;
    double tshd2_horiz_cent_frnt_mix_;
    uint32_t tshd2_horiz_sur_enable_;
    range_double tshd2_horiz_sur_level_range_;
    double tshd2_horiz_sur_level_;
    uint32_t tshd2_horiz_percur_sel_enable_;
    uint32_t tshd2_horiz_ftr_tbhdx_enable_;
    uint32_t tshd2_horiz_ftr_tbhdx_proc_mode_;
    range_uint32 tshd2_horiz_frt_tbhdx_spk_sz_range_;
    uint32_t tshd2_horiz_frt_tbhdx_spk_sz_;
    range_double tshd2_horiz_frt_tbhdx_dynms_range_;
    double tshd2_horiz_frt_tbhdx_dynms_;
    uint32_t tshd2_horiz_frt_tbhdx_hp_enable_;
    range_uint32 tshd2_horiz_frt_tbhdx_hp_order_range_;
    uint32_t tshd2_horiz_frt_tbhdx_hp_order_;
    range_double tshd2_horiz_frt_tbhdx_bass_range_;
    double tshd2_horiz_frt_tbhdx_bass_;
    range_double tshd2_horiz_frt_tbhdx_extra_bass_range_;
    double tshd2_horiz_frt_tbhdx_extra_bass_;
    uint32_t tshd2_horiz_ctr_tbhdx_enable_;
    range_uint32 tshd2_horiz_ctr_tbhdx_spk_sz_range_;
    uint32_t tshd2_horiz_ctr_tbhdx_spk_sz_;
    range_double tshd2_horiz_ctr_tbhdx_dynms_range_;
    double tshd2_horiz_ctr_tbhdx_dynms_;
    uint32_t tshd2_horiz_ctr_tbhdx_hp_enable_;
    range_uint32 tshd2_horiz_ctr_tbhdx_hp_order_range_;
    uint32_t tshd2_horiz_ctr_tbhdx_hp_order_;
    range_double tshd2_horiz_ctr_tbhdx_bass_range_;
    double tshd2_horiz_ctr_tbhdx_bass_;
    range_double tshd2_horiz_ctr_tbhdx_extra_bass_range_;
    double tshd2_horiz_ctr_tbhdx_extra_bass_;
    uint32_t tshd2_horiz_sur_tbhdx_enable_;
    uint32_t tshd2_horiz_sur_tbhdx_proc_mode_;
    range_uint32 tshd2_horiz_sur_tbhdx_spk_sz_range_;
    uint32_t tshd2_horiz_sur_tbhdx_spk_sz_;
    range_double tshd2_horiz_sur_tbhdx_dynms_range_;
    double tshd2_horiz_sur_tbhdx_dynms_;
    uint32_t tshd2_horiz_sur_tbhdx_hp_enable_;
    range_uint32 tshd2_horiz_sur_tbhdx_hp_order_range_;
    uint32_t tshd2_horiz_sur_tbhdx_hp_order_;
    range_double tshd2_horiz_sur_tbhdx_bass_range_;
    double tshd2_horiz_sur_tbhdx_bass_;
    range_double tshd2_horiz_sur_tbhdx_extra_bass_range_;
    double tshd2_horiz_sur_tbhdx_extra_bass_;
    uint32_t tshd2_horix_lfe_tbhdx_enable_;
    range_uint32 tshd2_horiz_lfe_tbhdx_spk_sz_range_;
    uint32_t tshd2_horiz_lfe_tbhdx_spk_sz_;
    range_double tshd2_horiz_lfe_tbhdx_bass_range_;
    double tshd2_horiz_lfe_tbhdx_bass_;
    range_double tshd2_horiz_lfe_tbhdx_gain_range_;
    double tshd2_horiz_lfe_tbhdx_gain_;
    uint32_t tshd2_horiz_frt_def_enable_;
    range_double tshd2_horiz_frt_def_range_;
    double tshd2_horiz_frt_def_;
    uint32_t tshd2_horiz_sur_def_enable_;
    range_double tshd2_horiz_sur_def_range_;
    double tshd2_horiz_sur_def_;
    uint32_t tshd2_horiz_ctr_def_enable_;
    range_double tshd2_horiz_ctr_def_range_;
    double tshd2_horiz_ctr_def_;
    uint32_t tshd2_horiz_dialog_cenable_;
    range_double tshd2_horiz_dialog_crange_;
    double tshd2_horiz_dialog_c_;
    uint32_t tshd2_horiz_frt_shpf_enable_;
    range_uint32 tshd2_horiz_frt_shpf_freq_range_;
    uint32_t tshd2_horiz_frt_shpf_freq_;
    uint32_t tshd2_horiz_sur_shpf_enable_;
    range_uint32 tshd2_horiz_sur_shpf_freq_range_;
    uint32_t tshd2_horiz_sur_shpf_freq_;
    range_double app_frt_spacehpf_freq_range_;
    double app_frt_spacehpf_freq_;
    range_double app_sur_spacehpf_freq_range_;
    double app_sur_spacehpf_freq_;
    range_uint32 app_frt_tbhdx_spk_size_range_;
    uint32_t app_frt_tbhdx_spk_size_;
    range_double app_frt_tbhdx_gain_range_;
    double app_frt_tbhdx_gain_;
    range_double app_frt_tbhdx_hpr_range_;
    double app_frt_tbhdx_hpr_;
    range_double app_frt_tbhdx_ext_bass_range_;
    double app_frt_tbhdx_ext_bass_;
    range_uint32 app_ctr_tbhdx_spk_size_range_;
    uint32_t app_ctr_tbhdx_spk_size_;
    range_double app_ctr_tbhdx_gain_range_;
    double app_ctr_tbhdx_gain_;
    range_double app_ctr_tbhdx_hpr_range_;
    double app_ctr_tbhdx_hpr_;
    range_double app_ctr_tbhdx_ext_bass_range_;
    double app_ctr_tbhdx_ext_bass_;
    range_uint32 app_sur_tbhdx_spk_size_range_;
    uint32_t app_sur_tbhdx_spk_size_;
    range_double app_sur_tbhdx_gain_range_;
    double app_sur_tbhdx_gain_;
    range_double app_sur_tbhdx_hpr_range_;
    double app_sur_tbhdx_hpr_;
    range_double app_sur_tbhdx_ext_bass_range_;
    double app_sur_tbhdx_ext_bass_;
    range_uint32 app_sub_tbhdx_spk_size_range_;
    uint32_t app_sub_tbhdx_spk_size_;
    range_double app_sub_tbhdx_gain_range_;
    double app_sub_tbhdx_gain_;
    range_double app_sub_tbhdx_hpr_range_;
    double app_sub_tbhdx_hpr_;
    range_double app_sub_tbhdx_ext_bass_range_;
    double app_sub_tbhdx_ext_bass_;

 public:
    explicit VirtualXSoundX(EffectsController *effect_controller);
    int Init();

 private:
    void InitPropertiesFromDB();
    void EmitChange(const char property_name[], int &r);

    static int PropertyGetDiscard(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetDiscard(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetHeightDiscard(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetHeightDiscard(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetInModeRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetInMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetInMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetOutModeRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetOutMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetOutMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetInGainRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetInGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetInGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetOutGainRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetOutGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetOutGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetDownMixCoEffRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetDownMixCoEff(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetDownMixCoEff(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVirtualHeightEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetVirtualHeightEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVirtualHeightDecorrEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetVirtualHeightDecorrEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVirtualHeightElevfltEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetVirtualHeightElevfltEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVirtualHeightSurroundEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetVirtualHeightSurroundEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVirtualHeightToneAdjust(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetVirtualHeightToneAdjust(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetVirtualHeightUpmixEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetVirtualHeightUpmixEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetHeightUpmixDelayRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetHeightUpmixDelay(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetHeightUpmixDelay(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetHeightUpmixHpbEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetHeightUpmixHpbEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetHeightUpmixHpbPanRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetHeightUpmixHpbPan(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetHeightUpmixHpbPan(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetHeightUpmixQclsCutGainRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetHeightUpmixQclsCutGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetHeightUpmixQclsCutGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetHeightUpmixQclsBoostGainRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetHeightUpmixQclsBoostGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetHeightUpmixQclsBoostGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizCentFrntMixRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizCentFrntMix(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizCentFrntMix(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizSurEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurLevelRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurLevel(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizSurLevel(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizPercurSelEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizPercurSelEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizFtrTbhdxEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizFtrTbhdxEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizFtrTbhdxProcMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizFtrTbhdxProcMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizFrtTbhdxSpkSzRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizFrtTbhdxSpkSz(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizFrtTbhdxSpkSz(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizFrtTbhdxDynmsRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizFrtTbhdxDynms(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizFrtTbhdxDynms(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizFrtTbhdxHpEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizFrtTbhdxHpEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizFrtTbhdxHpOrderRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizFrtTbhdxHpOrder(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizFrtTbhdxHpOrder(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizFrtTbhdxBassRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizFrtTbhdxBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizFrtTbhdxBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizFrtTbhdxExtraBassRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizFrtTbhdxExtraBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizFrtTbhdxExtraBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizCtrTbhdxEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizCtrTbhdxEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizCtrTbhdxSpkSzRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizCtrTbhdxSpkSz(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizCtrTbhdxSpkSz(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizCtrTbhdxDynmsRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizCtrTbhdxDynms(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizCtrTbhdxDynms(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizCtrTbhdxHpEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizCtrTbhdxHpEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizCtrTbhdxHpOrderRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizCtrTbhdxHpOrder(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizCtrTbhdxHpOrder(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizCtrTbhdxBassRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizCtrTbhdxBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizCtrTbhdxBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizCtrTbhdxExtraBassRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizCtrTbhdxExtraBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizCtrTbhdxExtraBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurTbhdxEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizSurTbhdxEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurTbhdxProcMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizSurTbhdxProcMode(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurTbhdxSpkSzRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurTbhdxSpkSz(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizSurTbhdxSpkSz(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurTbhdxDynmsRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurTbhdxDynms(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizSurTbhdxDynms(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurTbhdxHpEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizSurTbhdxHpEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurTbhdxHpOrderRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurTbhdxHpOrder(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizSurTbhdxHpOrder(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurTbhdxBassRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurTbhdxBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizSurTbhdxBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurTbhdxExtraBassRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurTbhdxExtraBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizSurTbhdxExtraBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorixLfeTbhdxEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorixLfeTbhdxEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizLfeTbhdxSpkSzRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizLfeTbhdxSpkSz(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizLfeTbhdxSpkSz(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizLfeTbhdxBassRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizLfeTbhdxBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizLfeTbhdxBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizLfeTbhdxGainRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizLfeTbhdxGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizLfeTbhdxGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizFrtDefEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizFrtDefEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizFrtDefRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizFrtDef(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizFrtDef(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurDefEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizSurDefEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurDefRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurDef(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizSurDef(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizCtrDefEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizCtrDefEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizCtrDefRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizCtrDef(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizCtrDef(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizDialogCEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizDialogCEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizDialogCRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizDialogC(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizDialogC(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizFrtShpfEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizFrtShpfEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizFrtShpfFreqRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizFrtShpfFreq(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizFrtShpfFreq(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurShpfEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizSurShpfEnable(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurShpfFreqRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetTshd2HorizSurShpfFreq(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetTshd2HorizSurShpfFreq(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppFrtSpacehpfFreqRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppFrtSpacehpfFreq(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAppFrtSpacehpfFreq(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppSurSpacehpfFreqRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppSurSpacehpfFreq(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAppSurSpacehpfFreq(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppFrtTbhdxSpkSizeRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppFrtTbhdxSpkSize(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAppFrtTbhdxSpkSize(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppFrtTbhdxGainRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppFrtTbhdxGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAppFrtTbhdxGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppFrtTbhdxHprRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppFrtTbhdxHpr(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAppFrtTbhdxHpr(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppFrtTbhdxExtBassRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppFrtTbhdxExtBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAppFrtTbhdxExtBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppCtrTbhdxSpkSizeRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppCtrTbhdxSpkSize(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAppCtrTbhdxSpkSize(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppCtrTbhdxGainRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppCtrTbhdxGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAppCtrTbhdxGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppCtrTbhdxHprRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppCtrTbhdxHpr(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAppCtrTbhdxHpr(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppCtrTbhdxExtBassRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppCtrTbhdxExtBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAppCtrTbhdxExtBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppSurTbhdxSpkSizeRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppSurTbhdxSpkSize(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAppSurTbhdxSpkSize(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppSurTbhdxGainRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppSurTbhdxGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAppSurTbhdxGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppSurTbhdxHprRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppSurTbhdxHpr(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAppSurTbhdxHpr(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppSurTbhdxExtBassRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppSurTbhdxExtBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAppSurTbhdxExtBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppSubTbhdxSpkSizeRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppSubTbhdxSpkSize(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAppSubTbhdxSpkSize(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppSubTbhdxGainRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppSubTbhdxGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAppSubTbhdxGain(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppSubTbhdxHprRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppSubTbhdxHpr(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAppSubTbhdxHpr(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppSubTbhdxExtBassRange(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertyGetAppSubTbhdxExtBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
    static int PropertySetAppSubTbhdxExtBass(sd_bus *bus,
        const char *path,
        const char *interface,
        const char *property,
        sd_bus_message *reply,
        void *userdata,
        sd_bus_error *error);
};

#endif  // AUDIO_MANAGER_SRC_EFFECT_CONTROLLER_VIRTUALX_SOUNDX_H_
