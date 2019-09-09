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
#include <iostream>
#include <mutex>
#include <tuple>
#include "adk/ipc/servicefactory.h"
#include "adk/log.h"
#include "effect-controller.h"  // SOUNDX HEADER FILE
using namespace std::placeholders;
const sd_bus_vtable VirtualXSoundX::virtualx_soundx_dbus_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_WRITABLE_PROPERTY("Enabled", "b",
        VirtualXSoundX::property_get_enabled,
        VirtualXSoundX::property_set_enabled, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Discard", "b",
        VirtualXSoundX::property_get_discard,
        VirtualXSoundX::property_set_discard, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("HeightDiscard", "b",
        VirtualXSoundX::property_get_heightdiscard,
        VirtualXSoundX::property_set_heightdiscard, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("InModeRange", "a{sv}",
        VirtualXSoundX::property_get_inmoderange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("InMode", "u", VirtualXSoundX::property_get_inmode,
        VirtualXSoundX::property_set_inmode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("OutModeRange", "a{sv}",
        VirtualXSoundX::property_get_outmoderange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("OutMode", "u",
        VirtualXSoundX::property_get_outmode,
        VirtualXSoundX::property_set_outmode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("InGainRange", "a{sv}",
        VirtualXSoundX::property_get_ingainrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("InGain", "d", VirtualXSoundX::property_get_ingain,
        VirtualXSoundX::property_set_ingain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("OutGainRange", "a{sv}",
        VirtualXSoundX::property_get_outgainrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("OutGain", "d",
        VirtualXSoundX::property_get_outgain,
        VirtualXSoundX::property_set_outgain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("DownMixCoEffRange", "a{sv}",
        VirtualXSoundX::property_get_downmixcoeffrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("DownMixCoEff", "d",
        VirtualXSoundX::property_get_downmixcoeff,
        VirtualXSoundX::property_set_downmixcoeff, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VirtualHeightEnable", "b",
        VirtualXSoundX::property_get_virtualheightenable,
        VirtualXSoundX::property_set_virtualheightenable,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "VirtualHeightDecorrEnable", "b",
        VirtualXSoundX::property_get_virtualheightdecorrenable,
        VirtualXSoundX::property_set_virtualheightdecorrenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "VirtualHeightElevfltEnable", "b",
        VirtualXSoundX::property_get_virtualheightelevfltenable,
        VirtualXSoundX::property_set_virtualheightelevfltenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "VirtualHeightSurroundEnable", "b",
        VirtualXSoundX::property_get_virtualheightsurroundenable,
        VirtualXSoundX::property_set_virtualheightsurroundenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "VirtualHeightToneAdjust", "b",
        VirtualXSoundX::property_get_virtualheighttoneadjust,
        VirtualXSoundX::property_set_virtualheighttoneadjust, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "VirtualHeightUpmixEnable", "b",
        VirtualXSoundX::property_get_virtualheightupmixenable,
        VirtualXSoundX::property_set_virtualheightupmixenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("HeightUpmixDelayRange", "a{sv}",
        VirtualXSoundX::property_get_heightupmixdelayrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("HeightUpmixDelay", "u",
        VirtualXSoundX::property_get_heightupmixdelay,
        VirtualXSoundX::property_set_heightupmixdelay, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("HeightUpmixHpbEnable", "b",
        VirtualXSoundX::property_get_heightupmixhpbenable,
        VirtualXSoundX::property_set_heightupmixhpbenable,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("HeightUpmixHpbPanRange", "a{sv}",
        VirtualXSoundX::property_get_heightupmixhpbpanrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("HeightUpmixHpbPan", "d",
        VirtualXSoundX::property_get_heightupmixhpbpan,
        VirtualXSoundX::property_set_heightupmixhpbpan, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("HeightUpmixQclsCutGainRange", "a{sv}",
        VirtualXSoundX::property_get_heightupmixqclscutgainrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "HeightUpmixQclsCutGain", "d",
        VirtualXSoundX::property_get_heightupmixqclscutgain,
        VirtualXSoundX::property_set_heightupmixqclscutgain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("HeightUpmixQclsBoostGainRange", "a{sv}",
        VirtualXSoundX::property_get_heightupmixqclsboostgainrange,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "HeightUpmixQclsBoostGain", "d",
        VirtualXSoundX::property_get_heightupmixqclsboostgain,
        VirtualXSoundX::property_set_heightupmixqclsboostgain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizEnable", "b",
        VirtualXSoundX::property_get_tshd2horizenable,
        VirtualXSoundX::property_set_tshd2horizenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizCentFrntMixRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizcentfrntmixrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizCentFrntMix", "d",
        VirtualXSoundX::property_get_tshd2horizcentfrntmix,
        VirtualXSoundX::property_set_tshd2horizcentfrntmix,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizSurEnable", "b",
        VirtualXSoundX::property_get_tshd2horizsurenable,
        VirtualXSoundX::property_set_tshd2horizsurenable,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizSurLevelRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizsurlevelrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizSurLevel", "d",
        VirtualXSoundX::property_get_tshd2horizsurlevel,
        VirtualXSoundX::property_set_tshd2horizsurlevel, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizPercurSelEnable", "b",
        VirtualXSoundX::property_get_tshd2horizpercurselenable,
        VirtualXSoundX::property_set_tshd2horizpercurselenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizFtrTbhdxEnable", "b",
        VirtualXSoundX::property_get_tshd2horizftrtbhdxenable,
        VirtualXSoundX::property_set_tshd2horizftrtbhdxenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizFtrTbhdxProcMode", "b",
        VirtualXSoundX::property_get_tshd2horizftrtbhdxprocmode,
        VirtualXSoundX::property_set_tshd2horizftrtbhdxprocmode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizFrtTbhdxSpkSzRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizfrttbhdxspkszrange,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizFrtTbhdxSpkSz", "u",
        VirtualXSoundX::property_get_tshd2horizfrttbhdxspksz,
        VirtualXSoundX::property_set_tshd2horizfrttbhdxspksz, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizFrtTbhdxDynmsRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizfrttbhdxdynmsrange,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizFrtTbhdxDynms", "d",
        VirtualXSoundX::property_get_tshd2horizfrttbhdxdynms,
        VirtualXSoundX::property_set_tshd2horizfrttbhdxdynms, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizFrtTbhdxHpEnable", "b",
        VirtualXSoundX::property_get_tshd2horizfrttbhdxhpenable,
        VirtualXSoundX::property_set_tshd2horizfrttbhdxhpenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizFrtTbhdxHpOrderRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizfrttbhdxhporderrange,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizFrtTbhdxHpOrder", "u",
        VirtualXSoundX::property_get_tshd2horizfrttbhdxhporder,
        VirtualXSoundX::property_set_tshd2horizfrttbhdxhporder, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizFrtTbhdxBassRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizfrttbhdxbassrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizFrtTbhdxBass", "d",
        VirtualXSoundX::property_get_tshd2horizfrttbhdxbass,
        VirtualXSoundX::property_set_tshd2horizfrttbhdxbass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY(
        "Tshd2HorizFrtTbhdxExtraBassRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizfrttbhdxextrabassrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizFrtTbhdxExtraBass", "d",
        VirtualXSoundX::property_get_tshd2horizfrttbhdxextrabass,
        VirtualXSoundX::property_set_tshd2horizfrttbhdxextrabass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizCtrTbhdxEnable", "b",
        VirtualXSoundX::property_get_tshd2horizctrtbhdxenable,
        VirtualXSoundX::property_set_tshd2horizctrtbhdxenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizCtrTbhdxSpkSzRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizctrtbhdxspkszrange,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizCtrTbhdxSpkSz", "u",
        VirtualXSoundX::property_get_tshd2horizctrtbhdxspksz,
        VirtualXSoundX::property_set_tshd2horizctrtbhdxspksz, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizCtrTbhdxDynmsRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizctrtbhdxdynmsrange,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizCtrTbhdxDynms", "d",
        VirtualXSoundX::property_get_tshd2horizctrtbhdxdynms,
        VirtualXSoundX::property_set_tshd2horizctrtbhdxdynms, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizCtrTbhdxHpEnable", "b",
        VirtualXSoundX::property_get_tshd2horizctrtbhdxhpenable,
        VirtualXSoundX::property_set_tshd2horizctrtbhdxhpenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizCtrTbhdxHpOrderRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizctrtbhdxhporderrange,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizCtrTbhdxHpOrder", "u",
        VirtualXSoundX::property_get_tshd2horizctrtbhdxhporder,
        VirtualXSoundX::property_set_tshd2horizctrtbhdxhporder, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizCtrTbhdxBassRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizctrtbhdxbassrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizCtrTbhdxBass", "d",
        VirtualXSoundX::property_get_tshd2horizctrtbhdxbass,
        VirtualXSoundX::property_set_tshd2horizctrtbhdxbass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY(
        "Tshd2HorizCtrTbhdxExtraBassRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizctrtbhdxextrabassrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizCtrTbhdxExtraBass", "d",
        VirtualXSoundX::property_get_tshd2horizctrtbhdxextrabass,
        VirtualXSoundX::property_set_tshd2horizctrtbhdxextrabass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizSurTbhdxEnable", "b",
        VirtualXSoundX::property_get_tshd2horizsurtbhdxenable,
        VirtualXSoundX::property_set_tshd2horizsurtbhdxenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizSurTbhdxProcMode", "b",
        VirtualXSoundX::property_get_tshd2horizsurtbhdxprocmode,
        VirtualXSoundX::property_set_tshd2horizsurtbhdxprocmode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizSurTbhdxSpkSzRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizsurtbhdxspkszrange,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizSurTbhdxSpkSz", "u",
        VirtualXSoundX::property_get_tshd2horizsurtbhdxspksz,
        VirtualXSoundX::property_set_tshd2horizsurtbhdxspksz, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizSurTbhdxDynmsRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizsurtbhdxdynmsrange,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizSurTbhdxDynms", "d",
        VirtualXSoundX::property_get_tshd2horizsurtbhdxdynms,
        VirtualXSoundX::property_set_tshd2horizsurtbhdxdynms, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizSurTbhdxHpEnable", "b",
        VirtualXSoundX::property_get_tshd2horizsurtbhdxhpenable,
        VirtualXSoundX::property_set_tshd2horizsurtbhdxhpenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizSurTbhdxHpOrderRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizsurtbhdxhporderrange,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizSurTbhdxHpOrder", "u",
        VirtualXSoundX::property_get_tshd2horizsurtbhdxhporder,
        VirtualXSoundX::property_set_tshd2horizsurtbhdxhporder, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizSurTbhdxBassRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizsurtbhdxbassrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizSurTbhdxBass", "d",
        VirtualXSoundX::property_get_tshd2horizsurtbhdxbass,
        VirtualXSoundX::property_set_tshd2horizsurtbhdxbass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY(
        "Tshd2HorizSurTbhdxExtraBassRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizsurtbhdxextrabassrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizSurTbhdxExtraBass", "d",
        VirtualXSoundX::property_get_tshd2horizsurtbhdxextrabass,
        VirtualXSoundX::property_set_tshd2horizsurtbhdxextrabass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizLfeTbhdxProcMode", "b",
        VirtualXSoundX::property_get_tshd2horizlfetbhdxprocmode,
        VirtualXSoundX::property_set_tshd2horizlfetbhdxprocmode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizLfeTbhdxSpkSzRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizlfetbhdxspkszrange,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizLfeTbhdxSpkSz", "u",
        VirtualXSoundX::property_get_tshd2horizlfetbhdxspksz,
        VirtualXSoundX::property_set_tshd2horizlfetbhdxspksz, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizLfeTbhdxBassRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizlfetbhdxbassrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizLfeTbhdxBass", "d",
        VirtualXSoundX::property_get_tshd2horizlfetbhdxbass,
        VirtualXSoundX::property_set_tshd2horizlfetbhdxbass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizLfeTbhdxGainRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizlfetbhdxgainrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizLfeTbhdxGain", "d",
        VirtualXSoundX::property_get_tshd2horizlfetbhdxgain,
        VirtualXSoundX::property_set_tshd2horizlfetbhdxgain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizFrtDefEnable", "b",
        VirtualXSoundX::property_get_tshd2horizfrtdefenable,
        VirtualXSoundX::property_set_tshd2horizfrtdefenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizFrtDefRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizfrtdefrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizFrtDef", "d",
        VirtualXSoundX::property_get_tshd2horizfrtdef,
        VirtualXSoundX::property_set_tshd2horizfrtdef, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizSurDefEnable", "b",
        VirtualXSoundX::property_get_tshd2horizsurdefenable,
        VirtualXSoundX::property_set_tshd2horizsurdefenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizSurDefRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizsurdefrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizSurDef", "d",
        VirtualXSoundX::property_get_tshd2horizsurdef,
        VirtualXSoundX::property_set_tshd2horizsurdef, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizCtrDefEnable", "b",
        VirtualXSoundX::property_get_tshd2horizctrdefenable,
        VirtualXSoundX::property_set_tshd2horizctrdefenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizCtrDefRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizctrdefrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizCtrDef", "d",
        VirtualXSoundX::property_get_tshd2horizctrdef,
        VirtualXSoundX::property_set_tshd2horizctrdef, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizDialogCEnable", "b",
        VirtualXSoundX::property_get_tshd2horizdialogcenable,
        VirtualXSoundX::property_set_tshd2horizdialogcenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizDialogCRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizdialogcrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizDialogC", "d",
        VirtualXSoundX::property_get_tshd2horizdialogc,
        VirtualXSoundX::property_set_tshd2horizdialogc, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizFrtShpfEnable", "b",
        VirtualXSoundX::property_get_tshd2horizfrtshpfenable,
        VirtualXSoundX::property_set_tshd2horizfrtshpfenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizFrtShpfFreqRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizfrtshpffreqrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizFrtShpfFreq", "u",
        VirtualXSoundX::property_get_tshd2horizfrtshpffreq,
        VirtualXSoundX::property_set_tshd2horizfrtshpffreq,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY(
        "Tshd2HorizSurShpfEnable", "b",
        VirtualXSoundX::property_get_tshd2horizsurshpfenable,
        VirtualXSoundX::property_set_tshd2horizsurshpfenable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizSurShpfFreqRange", "a{sv}",
        VirtualXSoundX::property_get_tshd2horizsurshpffreqrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizSurShpfFreq", "u",
        VirtualXSoundX::property_get_tshd2horizsurshpffreq,
        VirtualXSoundX::property_set_tshd2horizsurshpffreq,
        0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppFrtSpacehpfFreqRange", "a{sv}",
        VirtualXSoundX::property_get_appfrtspacehpffreqrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AppFrtSpacehpfFreq", "d",
        VirtualXSoundX::property_get_appfrtspacehpffreq,
        VirtualXSoundX::property_set_appfrtspacehpffreq, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppSurSpacehpfFreqRange", "a{sv}",
        VirtualXSoundX::property_get_appsurspacehpffreqrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AppSurSpacehpfFreq", "d",
        VirtualXSoundX::property_get_appsurspacehpffreq,
        VirtualXSoundX::property_set_appsurspacehpffreq, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppFrtTbhdxSpkSizeRange", "a{sv}",
        VirtualXSoundX::property_get_appfrttbhdxspksizerange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AppFrtTbhdxSpkSize", "u",
        VirtualXSoundX::property_get_appfrttbhdxspksize,
        VirtualXSoundX::property_set_appfrttbhdxspksize, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppFrtTbhdxGainRange", "a{sv}",
        VirtualXSoundX::property_get_appfrttbhdxgainrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AppFrtTbhdxGain", "d",
        VirtualXSoundX::property_get_appfrttbhdxgain,
        VirtualXSoundX::property_set_appfrttbhdxgain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppFrtTbhdxHprRange", "a{sv}",
        VirtualXSoundX::property_get_appfrttbhdxhprrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AppFrtTbhdxHpr", "d",
        VirtualXSoundX::property_get_appfrttbhdxhpr,
        VirtualXSoundX::property_set_appfrttbhdxhpr, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppFrtTbhdxExtBassRange", "a{sv}",
        VirtualXSoundX::property_get_appfrttbhdxextbassrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AppFrtTbhdxExtBass", "d",
        VirtualXSoundX::property_get_appfrttbhdxextbass,
        VirtualXSoundX::property_set_appfrttbhdxextbass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppCtrTbhdxSpkSizeRange", "a{sv}",
        VirtualXSoundX::property_get_appctrtbhdxspksizerange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AppCtrTbhdxSpkSize", "u",
        VirtualXSoundX::property_get_appctrtbhdxspksize,
        VirtualXSoundX::property_set_appctrtbhdxspksize, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppCtrTbhdxGainRange", "a{sv}",
        VirtualXSoundX::property_get_appctrtbhdxgainrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AppCtrTbhdxGain", "d",
        VirtualXSoundX::property_get_appctrtbhdxgain,
        VirtualXSoundX::property_set_appctrtbhdxgain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppCtrTbhdxHprRange", "a{sv}",
        VirtualXSoundX::property_get_appctrtbhdxhprrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AppCtrTbhdxHpr", "d",
        VirtualXSoundX::property_get_appctrtbhdxhpr,
        VirtualXSoundX::property_set_appctrtbhdxhpr, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppCtrTbhdxExtBassRange", "a{sv}",
        VirtualXSoundX::property_get_appctrtbhdxextbassrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AppCtrTbhdxExtBass", "d",
        VirtualXSoundX::property_get_appctrtbhdxextbass,
        VirtualXSoundX::property_set_appctrtbhdxextbass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppSurTbhdxSpkSizeRange", "a{sv}",
        VirtualXSoundX::property_get_appsurtbhdxspksizerange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AppSurTbhdxSpkSize", "u",
        VirtualXSoundX::property_get_appsurtbhdxspksize,
        VirtualXSoundX::property_set_appsurtbhdxspksize, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppSurTbhdxGainRange", "a{sv}",
        VirtualXSoundX::property_get_appsurtbhdxgainrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AppSurTbhdxGain", "d",
        VirtualXSoundX::property_get_appsurtbhdxgain,
        VirtualXSoundX::property_set_appsurtbhdxgain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppSurTbhdxHprRange", "a{sv}",
        VirtualXSoundX::property_get_appsurtbhdxhprrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AppSurTbhdxHpr", "d",
        VirtualXSoundX::property_get_appsurtbhdxhpr,
        VirtualXSoundX::property_set_appsurtbhdxhpr, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppSurTbhdxExtBassRange", "a{sv}",
        VirtualXSoundX::property_get_appsurtbhdxextbassrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AppSurTbhdxExtBass", "d",
        VirtualXSoundX::property_get_appsurtbhdxextbass,
        VirtualXSoundX::property_set_appsurtbhdxextbass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppSubTbhdxSpkSizeRange", "a{sv}",
        VirtualXSoundX::property_get_appsubtbhdxspksizerange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AppSubTbhdxSpkSize", "u",
        VirtualXSoundX::property_get_appsubtbhdxspksize,
        VirtualXSoundX::property_set_appsubtbhdxspksize, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppSubTbhdxGainRange", "a{sv}",
        VirtualXSoundX::property_get_appsubtbhdxgainrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AppSubTbhdxGain", "d",
        VirtualXSoundX::property_get_appsubtbhdxgain,
        VirtualXSoundX::property_set_appsubtbhdxgain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppSubTbhdxHprRange", "a{sv}",
        VirtualXSoundX::property_get_appsubtbhdxhprrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AppSubTbhdxHpr", "d",
        VirtualXSoundX::property_get_appsubtbhdxhpr,
        VirtualXSoundX::property_set_appsubtbhdxhpr, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppSubTbhdxExtBassRange", "a{sv}",
        VirtualXSoundX::property_get_appsubtbhdxextbassrange, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("AppSubTbhdxExtBass", "d",
        VirtualXSoundX::property_get_appsubtbhdxextbass,
        VirtualXSoundX::property_set_appsubtbhdxextbass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_VTABLE_END};

bool VirtualXSoundX::InRange(range_uint32 range, uint32_t value) {
    if (value < range.min || range.max < value) {
        ADK_LOG_ERROR("VirtualXSoundX :: %lu out of range", value);
        ADK_LOG_ERROR("accepted values are in range [%lu, %lu] ", range.min, range.max);
        return false;
    }
    return true;
}

bool VirtualXSoundX::InRange(range_double range, double value) {
    if (value < range.min || range.max < value) {
        ADK_LOG_ERROR("VirtualXSoundX :: %f out of range", value);
        ADK_LOG_ERROR("accepted values are in range [%f, %f] ", range.min, range.max);
        return false;
    }
    return true;
}

template <typename T>
bool VirtualXSoundX::LoadFromDB(const char key[], T &value) {
    if (effect_controller_->GetAudioManger().Load(key, &value)) {
        ADK_LOG_INFO("key %s read from database ", key);
        return true;
    }
    ADK_LOG_ERROR("key %s failed to read from database", key);
    return false;
}

template <typename T>
void VirtualXSoundX::SaveToDB(const char key[], T value) {
    if (effect_controller_->GetAudioManger().Save(key, value)) {
        ADK_LOG_INFO("key %s saved to database ", key);
    } else {
        ADK_LOG_ERROR("key %s failed to save to database ", key);
    }
    std::cout << "value " << value << std::endl;
}

template <typename T>
bool VirtualXSoundX::ReadMsg(sd_bus_message *m, const char sig[], T &value) {
    int r = sd_bus_message_read(m, sig, &value);
    if (r < 0) {
        ADK_LOG_ERROR(
            "VirtualXSoundX :: %s sd_bus_message_read failed error %d - %s\n",
            __func__, r, strerror(-r));
        return false;
    }
    return true;
}

template <typename T>
bool VirtualXSoundX::ReadMsg(sd_bus_message *m, const char UNUSED(sigv[]), const char sig[], T &value) {
    int r = sd_bus_message_read(m, "v", sig, &value);
    if (r < 0) {
        ADK_LOG_ERROR(
            "VirtualXSoundX :: %s sd_bus_message_read failed error %d - %s\n",
            __func__, r, strerror(-r));
        return false;
    }
    return true;
}

template <typename T>
bool VirtualXSoundX::SetProperty(const char property_name[], const char sig[], T value) {
    ADK_LOG_INFO("VirtualXSoundX :: %s called for %s ", __func__, property_name);
    std::string object_path =
        BE_VIRTUALX_SOUNDX_DBUS_OBJ_PATH + effect_controller_->get_virtualx_sink();
    int r = -1;
    r = sd_bus_call_method(bus_vx_, nullptr, object_path.c_str(),
        BE_VIRTUALX_IF_NAME, "Set", nullptr, nullptr, "ssv",
        BE_VIRTUALX_SOUNDX_DBUS_IF_NAME,
        property_name, sig, value);
    if (r < 0) {
        ADK_LOG_ERROR(
            "VirtualXSoundX :: %s sd_bus_set_property failed error %d - %s\n",
            __func__, r, strerror(-r));
        return false;
    }
    return true;
}

bool VirtualXSoundX::GetProperty(const char property_name[], sd_bus_message *m) {
    ADK_LOG_INFO("VirtualXSoundX :: %s called for %s ", __func__, property_name);
    std::string object_path =
        BE_VIRTUALX_SOUNDX_DBUS_OBJ_PATH + effect_controller_->get_virtualx_sink();
    int r = sd_bus_call_method(bus_vx_, nullptr, object_path.c_str(),
        BE_VIRTUALX_IF_NAME, "Get", NULL, &m, "ss",
        BE_VIRTUALX_SOUNDX_DBUS_IF_NAME, property_name);
    if (r < 0) {
        ADK_LOG_ERROR(
            "VirtualXSoundX :: %s sd_bus_set_property failed error %d - %s\n",
            __func__, r, strerror(-r));
        return false;
    }
    return true;
}

void VirtualXSoundX::EmitChange(const char property_name[]) {
    if (effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed(effect_controller_->GetDbusConn(),
            VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
            VIRTUALX_SOUNDX_DBUS_IF_NAME, property_name,
            NULL);
    }
}

/** VirtualXSoundX Constructor*/

VirtualXSoundX::VirtualXSoundX(EffectsController *effect_controller)
    : effect_controller_{effect_controller} {
    ADK_LOG_DEBUG("%s", __func__);

    inmoderange_.min = 0;
    inmoderange_.max = 5;

    outmoderange_.min = 0;
    outmoderange_.max = 4;

    ingainrange_.min = 0.003906250;
    ingainrange_.max = 1.000000000;

    outgainrange_.min = 0.062500000;
    outgainrange_.max = 4.00000;

    downmixcoeffrange_.min = 0.062500000;
    downmixcoeffrange_.max = 2.00000;

    heightupmixdelayrange_.min = 0;
    heightupmixdelayrange_.max = 1024;

    heightupmixhpbpanrange_.min = 0.0000;
    heightupmixhpbpanrange_.max = 1.0000;

    heightupmixqclscutgainrange_.min = 0.0000;
    heightupmixqclscutgainrange_.max = 1.0000;

    heightupmixqclsboostgainrange_.min = 0.0000;
    heightupmixqclsboostgainrange_.max = 4.0000;

    tshd2horizcentfrntmixrange_.min = 0.0000;
    tshd2horizcentfrntmixrange_.max = 1.0000;

    tshd2horizsurlevelrange_.min = 0.0000;
    tshd2horizsurlevelrange_.max = 1.0000;

    tshd2horizfrttbhdxspkszrange_.min = 0.0000;
    tshd2horizfrttbhdxspkszrange_.max = 12;

    tshd2horizfrttbhdxdynmsrange_.min = 0.0000;
    tshd2horizfrttbhdxdynmsrange_.max = 1.0000;

    tshd2horizfrttbhdxhporderrange_.min = 1;
    tshd2horizfrttbhdxhporderrange_.max = 8;

    tshd2horizfrttbhdxbassrange_.min = 0.0010;
    tshd2horizfrttbhdxbassrange_.max = 1.0000;

    tshd2horizfrttbhdxextrabassrange_.min = 0.0000;
    tshd2horizfrttbhdxextrabassrange_.max = 1.0000;

    tshd2horizctrtbhdxspkszrange_.min = 0.0000;
    tshd2horizctrtbhdxspkszrange_.max = 12;

    tshd2horizctrtbhdxdynmsrange_.min = 0.0000;
    tshd2horizctrtbhdxdynmsrange_.max = 1.0000;

    tshd2horizctrtbhdxhporderrange_.min = 1;
    tshd2horizctrtbhdxhporderrange_.max = 8;

    tshd2horizctrtbhdxbassrange_.min = 0.0010;
    tshd2horizctrtbhdxbassrange_.max = 1.0000;

    tshd2horizctrtbhdxextrabassrange_.min = 0.0000;
    tshd2horizctrtbhdxextrabassrange_.max = 1.0000;

    tshd2horizsurtbhdxspkszrange_.min = 0;
    tshd2horizsurtbhdxspkszrange_.max = 12;

    tshd2horizsurtbhdxdynmsrange_.min = 0.0000;
    tshd2horizsurtbhdxdynmsrange_.max = 1.0000;

    tshd2horizsurtbhdxhporderrange_.min = 1;
    tshd2horizsurtbhdxhporderrange_.max = 8;

    tshd2horizsurtbhdxbassrange_.min = 0.0010;
    tshd2horizsurtbhdxbassrange_.max = 1.0000;

    tshd2horizsurtbhdxextrabassrange_.min = 0.0000;
    tshd2horizsurtbhdxextrabassrange_.max = 1.0000;

    tshd2horizlfetbhdxspkszrange_.min = 0;
    tshd2horizlfetbhdxspkszrange_.max = 12;

    tshd2horizlfetbhdxbassrange_.min = 0.0010;
    tshd2horizlfetbhdxbassrange_.max = 1.0000;

    tshd2horizlfetbhdxgainrange_.min = 0.250000;
    tshd2horizlfetbhdxgainrange_.max = 4.000000;

    tshd2horizfrtdefrange_.min = 0.0000;
    tshd2horizfrtdefrange_.max = 1.0000;

    tshd2horizsurdefrange_.min = 0.0000;
    tshd2horizsurdefrange_.max = 1.000000;

    tshd2horizctrdefrange_.min = 0.0000;
    tshd2horizctrdefrange_.max = 1.000000;

    tshd2horizdialogcrange_.min = 0.0000;
    tshd2horizdialogcrange_.max = 1.000000;

    tshd2horizfrtshpffreqrange_.min = 0;
    tshd2horizfrtshpffreqrange_.max = 10;

    tshd2horizsurshpffreqrange_.min = 0;
    tshd2horizsurshpffreqrange_.max = 10;

    appfrtspacehpffreqrange_.min = 80.0000;
    appfrtspacehpffreqrange_.max = 1200.000000;

    appsurspacehpffreqrange_.min = 80.0000;
    appsurspacehpffreqrange_.max = 1200.000000;

    appfrttbhdxspksizerange_.min = 40;
    appfrttbhdxspksizerange_.max = 600;

    appfrttbhdxgainrange_.min = 0.0010;
    appfrttbhdxgainrange_.max = 1.0000;

    appfrttbhdxhprrange_.min = 0.0000;
    appfrttbhdxhprrange_.max = 1.0000;

    appfrttbhdxextbassrange_.min = 0.0000;
    appfrttbhdxextbassrange_.max = 1.0000;

    appctrtbhdxspksizerange_.min = 40;
    appctrtbhdxspksizerange_.max = 600;

    appctrtbhdxgainrange_.min = 0.0010;
    appctrtbhdxgainrange_.max = 1.0000;

    appctrtbhdxhprrange_.min = 0.0000;
    appctrtbhdxhprrange_.max = 1.0000;

    appctrtbhdxextbassrange_.min = 0.0000;
    appctrtbhdxextbassrange_.max = 1.0000;

    appsurtbhdxspksizerange_.min = 40;
    appsurtbhdxspksizerange_.max = 600;

    appsurtbhdxgainrange_.min = 0.0010;
    appsurtbhdxgainrange_.max = 1.0000;

    appsurtbhdxhprrange_.min = 0.0000;
    appsurtbhdxhprrange_.max = 1.0000;

    appsurtbhdxextbassrange_.min = 0.0000;
    appsurtbhdxextbassrange_.max = 1.0000;

    appsubtbhdxspksizerange_.min = 40;
    appsubtbhdxspksizerange_.max = 600;

    appsubtbhdxgainrange_.min = 0.0010;
    appsubtbhdxgainrange_.max = 1.0000;

    appsubtbhdxhprrange_.min = 0.0000;
    appsubtbhdxhprrange_.max = 1.0000;

    appsubtbhdxextbassrange_.min = 0.0000;
    appsubtbhdxextbassrange_.max = 1.0000;
}

int VirtualXSoundX::Init() {
    bool enabled;
    if (effect_controller_->GetAudioManger().Load(kvs_enabled, &enabled)) {
        ADK_LOG_INFO("Initial enabled_: %d\n", enabled);
    } else {
        ADK_LOG_INFO("Unable to load initial enabled_ from database\n");
    }
    if (effect_controller_->GetDbusConn()) {
        int r = sd_bus_add_object_vtable(
            effect_controller_->GetDbusConn(), NULL,
            VIRTUALX_SOUNDX_DBUS_OBJ_PATH,  // object path
            VIRTUALX_SOUNDX_DBUS_IF_NAME,   // interface name
            virtualx_soundx_dbus_vtable, this);

        if (r < 0) {
            ADK_LOG_ERROR("Line %d VirtualXSoundX::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("VTable creation failed\n ");
        } else {
            ADK_LOG_DEBUG("VirtualXSoundX::%s VTable creation success \n", __func__);
        }
    }
    int r = sd_bus_new(&bus_vx_);
    if (r < 0) {
        ADK_LOG_ERROR("Failed create new bus: %d - %s", r, strerror(-r));
    }
    r = sd_bus_set_address(bus_vx_, "unix:path=/var/run/pulse/dbus-socket");
    if (r < 0) {
        ADK_LOG_ERROR("Failed to set bus address: %d - %s", r, strerror(-r));
    }
    r = sd_bus_set_anonymous(bus_vx_, TRUE);
    if (r < 0) {
        ADK_LOG_ERROR("Failed to set bus to anonymous: %d - %s", r, strerror(-r));
        return r;
    }
    if (sd_bus_start(bus_vx_) < 0) {
        ADK_LOG_ERROR("D-Bus is not Initialised for virtualx\n");
    }
    SetPropertiesFromDB();
    return r;
}

int VirtualXSoundX ::SetPropertiesFromDB() {
    int value_int;
    double value_double;
    uint32_t value_uint32;

    if(LoadFromDB(kvs_enabled, value_int)){
        SetProperty("soundx-en", "b", value_int);
    }

    if(LoadFromDB(kvs_discard, value_int)){
        SetProperty("soundx-discard", "b", value_int);
    }

    if(LoadFromDB(kvs_heightdiscard, value_int)){
        SetProperty("soundx-height-discard", "b", value_int);
    }

    if (LoadFromDB(kvs_inmode, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(inmoderange_, value_uint32)) {
            SetProperty("soundx-in-mode", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvs_outmode, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(outmoderange_, value_uint32)) {
            SetProperty("soundx-out-mode", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvs_ingain, value_double)) {
        if (InRange(ingainrange_, value_double)) {
            SetProperty("soundx-in-gain", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_outgain, value_double)) {
        if (InRange(outgainrange_, value_double)) {
            SetProperty("soundx-out-gain", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_downmixcoeff, value_double)) {
        if (InRange(downmixcoeffrange_, value_double)) {
            SetProperty("soundx-downmix-coeff", "d", value_double);
        }
    }

    if(LoadFromDB(kvs_virtualheightenable, value_int)){
        SetProperty("soundx-virtual-height-en", "b", value_int);
    }

    if(LoadFromDB(kvs_virtualheightdecorrenable, value_int)){
        SetProperty("soundx-virt-height-decorr-en", "b", value_int);
    }

    if(LoadFromDB(kvs_virtualheightelevfltenable, value_int)){
        SetProperty("soundx-virt-height-elevflt-en", "b", value_int);
    }

    if(LoadFromDB(kvs_virtualheightsurroundenable, value_int)){
        SetProperty("soundx-virt-height-sur-en", "b", value_int);
    }

    if(LoadFromDB(kvs_virtualheighttoneadjust, value_int)){
        SetProperty("soundx-virt-height-tone-adjust", "b", value_int);
    }

    if(LoadFromDB(kvs_virtualheightupmixenable, value_int)){
        SetProperty("soundx-height-upmix-en", "b", value_int);
    }

    if (LoadFromDB(kvs_heightupmixdelay, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(heightupmixdelayrange_, value_uint32)) {
            SetProperty("soundx-height-upmix-delay", "u", value_uint32);
        }
    }

    if(LoadFromDB(kvs_heightupmixhpbenable, value_int)){
        SetProperty("soundx-height-upmix-hpb-en", "b", value_int);
    }

    if (LoadFromDB(kvs_heightupmixhpbpan, value_double)) {
        if (InRange(heightupmixhpbpanrange_, value_double)) {
            SetProperty("soundx-height-upmix-hpb-pan", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_heightupmixqclscutgain, value_double)) {
        if (InRange(heightupmixqclscutgainrange_, value_double)) {
            SetProperty("soundx-height-upmix-qcls-cut-gain", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_heightupmixqclsboostgain, value_double)) {
        if (InRange(heightupmixqclsboostgainrange_, value_double)) {
            SetProperty("soundx-height-upmix-qcls-boost-gain", "d", value_double);
        }
    }

    if(LoadFromDB(kvs_tshd2horizenable, value_int)){
        SetProperty("soundx-tshd2-horiz-en", "b", value_int);
    }

    if (LoadFromDB(kvs_tshd2horizcentfrntmix, value_double)) {
        if (InRange(tshd2horizcentfrntmixrange_, value_double)) {
            SetProperty("soundx-tshd2-horiz-centfrnt-mix", "d", value_double);
        }
    }

    if(LoadFromDB(kvs_tshd2horizsurenable, value_int)){
        SetProperty("soundx-tshd2-horiz-sur-level", "b", value_int);
    }

    if (LoadFromDB(kvs_tshd2horizsurlevel, value_double)) {
        if (InRange(tshd2horizsurlevelrange_, value_double)) {
            SetProperty("soundx-tshd2-horiz-percursel-en", "d", value_double);
        }
    }

    if(LoadFromDB(kvs_tshd2horizpercurselenable, value_int)){
        SetProperty("soundx-tshd2-horiz-sur-en", "b", value_int);
    }

    if(LoadFromDB(kvs_tshd2horizftrtbhdxenable, value_int)){
        SetProperty("soundx-tshd2-horiz-frt-tbhdx-en", "b", value_int);
    }

    if(LoadFromDB(kvs_tshd2horizftrtbhdxprocmode, value_int)){
        SetProperty("soundx-tshd2-horiz-frt-tbhdx-proc-mode", "b", value_int);
    }

    if (LoadFromDB(kvs_tshd2horizfrttbhdxspksz, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(tshd2horizfrttbhdxspkszrange_, value_uint32)) {
            SetProperty("soundx-tshd2-horiz-frt-tbhdx-spk-sz", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvs_tshd2horizfrttbhdxdynms, value_double)) {
        if (InRange(tshd2horizfrttbhdxdynmsrange_, value_double)) {
            SetProperty("soundx-tshd2-horiz-frt-tbhdx-dynms", "d", value_double);
        }
    }

    if(LoadFromDB(kvs_tshd2horizfrttbhdxhpenable, value_int)){
        SetProperty("soundx-tshd2-horiz-frt-tbhdx-hp-en", "b", value_int);
    }

    if (LoadFromDB(kvs_tshd2horizfrttbhdxhporder, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(tshd2horizfrttbhdxhporderrange_, value_uint32)) {
            SetProperty("soundx-tshd2-horiz-frt-tbhdx-hp-order", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvs_tshd2horizfrttbhdxbass, value_double)) {
        if (InRange(tshd2horizfrttbhdxbassrange_, value_double)) {
            SetProperty("soundx-tshd2-horiz-frt-tbhdx-bass-lvl", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_tshd2horizfrttbhdxextrabass, value_double)) {
        if (InRange(tshd2horizfrttbhdxextrabassrange_, value_double)) {
            SetProperty("soundx-tshd2-horiz-frt-tbhdx-extbass", "d", value_double);
        }
    }

    if(LoadFromDB(kvs_tshd2horizctrtbhdxenable, value_int)){
        SetProperty("soundx-tshd2-horiz-ctr-tbhdx-en", "b", value_int);
    }

    if (LoadFromDB(kvs_tshd2horizctrtbhdxspksz, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(tshd2horizctrtbhdxspkszrange_, value_uint32)) {
            SetProperty("soundx-tshd2-horiz-ctr-tbhdx-spk-sz", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvs_tshd2horizctrtbhdxdynms, value_double)) {
        if (InRange(tshd2horizctrtbhdxdynmsrange_, value_double)) {
            SetProperty("soundx-tshd2-horiz-ctr-tbhdx-dynms", "d", value_double);
        }
    }

    if(LoadFromDB(kvs_tshd2horizctrtbhdxhpenable, value_int)){
        SetProperty("soundx-tshd2-horiz-ctr-tbhdx-hp-en", "b", value_int);
    }

    if (LoadFromDB(kvs_tshd2horizctrtbhdxhporder, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(tshd2horizctrtbhdxhporderrange_, value_uint32)) {
            SetProperty("soundx-tshd2-horiz-ctr-tbhdx-hp-order", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvs_tshd2horizctrtbhdxbass, value_double)) {
        if (InRange(tshd2horizctrtbhdxbassrange_, value_double)) {
            SetProperty("soundx-tshd2-horiz-ctr-tbhdx-bass-lvl", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_tshd2horizctrtbhdxextrabass, value_double)) {
        if (InRange(tshd2horizctrtbhdxextrabassrange_, value_double)) {
            SetProperty("soundx-tshd2-horiz-ctr-tbhdx-extbass", "d", value_double);
        }
    }

    if(LoadFromDB(kvs_tshd2horizsurtbhdxenable, value_int)){
        SetProperty("soundx-tshd2-horiz-sur-tbhdx-en", "b", value_int);
    }

    if(LoadFromDB(kvs_tshd2horizsurtbhdxprocmode, value_int)){
        SetProperty("soundx-tshd2-horiz-sur-tbhdx-proc-mode", "b", value_int);
    }

    if (LoadFromDB(kvs_tshd2horizsurtbhdxspksz, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(tshd2horizsurtbhdxspkszrange_, value_uint32)) {
            SetProperty("soundx-tshd2-horiz-sur-tbhdx-spk-sz", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvs_tshd2horizsurtbhdxdynms, value_double)) {
        if (InRange(tshd2horizsurtbhdxdynmsrange_, value_double)) {
            SetProperty("soundx-tshd2-horiz-sur-tbhdx-dynms", "d", value_double);
        }
    }

    if(LoadFromDB(kvs_tshd2horizsurtbhdxhpenable, value_int)){
        SetProperty("soundx-tshd2-horiz-sur-tbhdx-hp-en", "b", value_int);
    }

    if (LoadFromDB(kvs_tshd2horizsurtbhdxhporder, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(tshd2horizsurtbhdxhporderrange_, value_uint32)) {
            SetProperty("soundx-tshd2-horiz-sur-tbhdx-hp-order", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvs_tshd2horizsurtbhdxbass, value_double)) {
        if (InRange(tshd2horizsurtbhdxbassrange_, value_double)) {
            SetProperty("soundx-tshd2-horiz-sur-tbhdx-bass-lvl", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_tshd2horizsurtbhdxextrabass, value_double)) {
        if (InRange(tshd2horizsurtbhdxextrabassrange_, value_double)) {
            SetProperty("soundx-tshd2-horiz-sur-tbhdx-extbass", "d", value_double);
        }
    }

    if(LoadFromDB(kvs_tshd2horizlfetbhdxprocmode, value_int)){
        SetProperty("soundx-tshd2-horiz-lfe-tbhdx-en", "b", value_int);
    }

    if (LoadFromDB(kvs_tshd2horizlfetbhdxspksz, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(tshd2horizlfetbhdxspkszrange_, value_uint32)) {
            SetProperty("soundx-tshd2-horiz-lfe-tbhdx-bass-lvl", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvs_tshd2horizlfetbhdxbass, value_double)) {
        if (InRange(tshd2horizlfetbhdxbassrange_, value_double)) {
            SetProperty("soundx-tshd2-horiz-lfe-tbhdx-spk-sz", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_tshd2horizlfetbhdxgain, value_double)) {
        if (InRange(tshd2horizlfetbhdxgainrange_, value_double)) {
            SetProperty("soundx-tshd2-horiz-lfegain-level", "d", value_double);
        }
    }

    if(LoadFromDB(kvs_tshd2horizfrtdefenable, value_int)){
        SetProperty("soundx-tshd2-horiz-frt-def-en", "b", value_int);
    }

    if (LoadFromDB(kvs_tshd2horizfrtdef, value_double)) {
        if (InRange(tshd2horizfrtdefrange_, value_double)) {
            SetProperty("soundx-tshd2-horiz-frt-def-level", "d", value_double);
        }
    }

    if(LoadFromDB(kvs_tshd2horizsurdefenable, value_int)){
        SetProperty("soundx-tshd2-horiz-sur-def-en", "b", value_int);
    }

    if (LoadFromDB(kvs_tshd2horizsurdef, value_double)) {
        if (InRange(tshd2horizsurdefrange_, value_double)) {
            SetProperty("soundx-tshd2-horiz-sur-def-level", "d", value_double);
        }
    }

    if(LoadFromDB(kvs_tshd2horizctrdefenable, value_int)){
        SetProperty("soundx-tshd2-horiz-ctr-def-en", "b", value_int);
    }

    if (LoadFromDB(kvs_tshd2horizctrdef, value_double)) {
        if (InRange(tshd2horizctrdefrange_, value_double)) {
            SetProperty("soundx-tshd2-horiz-ctr-def-level", "d", value_double);
        }
    }

    if(LoadFromDB(kvs_tshd2horizdialogcenable, value_int)){
        SetProperty("soundx-tshd2-horiz-diagc-en", "b", value_int);
    }

    if (LoadFromDB(kvs_tshd2horizdialogc, value_double)) {
        if (InRange(tshd2horizdialogcrange_, value_double)) {
            SetProperty("soundx-tshd2-horiz-diagc-level", "d", value_double);
        }
    }

    if(LoadFromDB(kvs_tshd2horizfrtshpfenable, value_int)){
        SetProperty("soundx-tshd2-horiz-frt-shpf-en", "b", value_int);
    }

    if (LoadFromDB(kvs_tshd2horizfrtshpffreq, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(tshd2horizfrtshpffreqrange_, value_uint32)) {
            SetProperty("soundx-tshd2-horiz-frt-shpf-freq", "u", value_uint32);
        }
    }

    if(LoadFromDB(kvs_tshd2horizsurshpfenable, value_int)){
        SetProperty("soundx-tshd2-horiz-sur-shpf-en", "b", value_int);
    }

    if (LoadFromDB(kvs_tshd2horizsurshpffreq, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(tshd2horizsurshpffreqrange_, value_uint32)) {
            SetProperty("soundx-tshd2-horiz-sur-shpf-freq", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvs_appfrtspacehpffreq, value_double)) {
        if (InRange(appfrtspacehpffreqrange_, value_double)) {
            SetProperty("soundx-app-frt-spacehpf-freq", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_appsurspacehpffreq, value_double)) {
        if (InRange(appsurspacehpffreqrange_, value_double)) {
            SetProperty("soundx-app-sur-spacehpf-freq", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_appfrttbhdxspksize, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(appfrttbhdxspksizerange_, value_uint32)) {
            SetProperty("soundx-app-frt-tbhdx-spksize", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvs_appfrttbhdxgain, value_double)) {
        if (InRange(appfrttbhdxgainrange_, value_double)) {
            SetProperty("soundx-app-frt-tbhdx-tgain", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_appfrttbhdxhpr, value_double)) {
        if (InRange(appfrttbhdxhprrange_, value_double)) {
            SetProperty("soundx-app-frt-tbhdx-hpr", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_appfrttbhdxextbass, value_double)) {
        if (InRange(appfrttbhdxextbassrange_, value_double)) {
            SetProperty("soundx-app-frt-tbhdx-extbass", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_appctrtbhdxspksize, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(appctrtbhdxspksizerange_, value_uint32)) {
            SetProperty("soundx-app-ctr-tbhdx-spksize", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvs_appctrtbhdxgain, value_double)) {
        if (InRange(appctrtbhdxgainrange_, value_double)) {
            SetProperty("soundx-app-ctr-tbhdx-tgain", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_appctrtbhdxhpr, value_double)) {
        if (InRange(appctrtbhdxhprrange_, value_double)) {
            SetProperty("soundx-app-ctr-tbhdx-hpr", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_appctrtbhdxextbass, value_double)) {
        if (InRange(appctrtbhdxextbassrange_, value_double)) {
            SetProperty("soundx-app-ctr-tbhdx-extbass", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_appsurtbhdxspksize, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(appsurtbhdxspksizerange_, value_uint32)) {
            SetProperty("soundx-app-sur-tbhdx-spksize", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvs_appsurtbhdxgain, value_double)) {
        if (InRange(appsurtbhdxgainrange_, value_double)) {
            SetProperty("soundx-app-sur-tbhdx-tgain", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_appsurtbhdxhpr, value_double)) {
        if (InRange(appsurtbhdxhprrange_, value_double)) {
            SetProperty("soundx-app-sur-tbhdx-hpr", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_appsurtbhdxextbass, value_double)) {
        if (InRange(appsurtbhdxextbassrange_, value_double)) {
            SetProperty("soundx-app-sur-tbhdx-extbass", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_appsubtbhdxspksize, value_int)) {
        value_uint32 = static_cast<uint32_t>(value_int);
        if (InRange(appsubtbhdxspksizerange_, value_uint32)) {
            SetProperty("soundx-app-sub-tbhdx-spksize", "u", value_uint32);
        }
    }

    if (LoadFromDB(kvs_appsubtbhdxgain, value_double)) {
        if (InRange(appsubtbhdxgainrange_, value_double)) {
            SetProperty("soundx-app-sub-tbhdx-tgain", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_appsubtbhdxhpr, value_double)) {
        if (InRange(appsubtbhdxhprrange_, value_double)) {
            SetProperty("soundx-app-sub-tbhdx-hpr", "d", value_double);
        }
    }

    if (LoadFromDB(kvs_appsubtbhdxextbass, value_double)) {
        if (InRange(appsubtbhdxextbassrange_, value_double)) {
            SetProperty("soundx-app-sub-tbhdx-extbass", "d", value_double);
        }
    }

    if (effect_controller_->GetDbusConn()) {
        sd_bus_emit_properties_changed_strv(effect_controller_->GetDbusConn(),
            VIRTUALX_SOUNDX_DBUS_OBJ_PATH,
            VIRTUALX_SOUNDX_DBUS_IF_NAME, NULL);
    }

    return 0;
}

int VirtualXSoundX::property_get_enabled(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int enabled;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-en", m)) {
        if (vs->ReadMsg(m, "v", "b", enabled)) {
            vs->SaveToDB(kvs_enabled, enabled);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_enabled, enabled);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", enabled);
}

int VirtualXSoundX::property_set_enabled(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int enabled;
    if (vs->ReadMsg(reply, "b", enabled)) {
        if (vs->SetProperty("soundx-en", "b", enabled)) {
            vs->EmitChange("Enabled");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_discard(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int discard;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-discard", m)) {
        if (vs->ReadMsg(m, "v", "b", discard)) {
            vs->SaveToDB(kvs_discard, discard);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_discard, discard);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", discard);
}

int VirtualXSoundX::property_set_discard(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int discard;
    if (vs->ReadMsg(reply, "b", discard)) {
        if (vs->SetProperty("soundx-discard", "b", discard)) {
            vs->EmitChange("Discard");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_heightdiscard(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int heightdiscard;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-height-discard", m)) {
        if (vs->ReadMsg(m, "v", "b", heightdiscard)) {
            vs->SaveToDB(kvs_heightdiscard, heightdiscard);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_heightdiscard, heightdiscard);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", heightdiscard);
}

int VirtualXSoundX::property_set_heightdiscard(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int heightdiscard;
    if (vs->ReadMsg(reply, "b", heightdiscard)) {
        if (vs->SetProperty("soundx-height-discard", "b", heightdiscard)) {
            vs->EmitChange("HeightDiscard");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_inmoderange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->inmoderange_.min,
        "Max", "u", vs->inmoderange_.max);
}

int VirtualXSoundX::property_get_inmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t inmode_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-in-mode", m)) {
        if (vs->ReadMsg(m, "v", "u", inmode_uint32)) {
            vs->SaveToDB(kvs_inmode, static_cast<int>(inmode_uint32));
            success = true;
        }
    }
    if (!success) {
        int inmode_int;
        vs->LoadFromDB(kvs_inmode, inmode_int);
        inmode_uint32 = static_cast<uint32_t>(inmode_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", inmode_uint32);
}

int VirtualXSoundX::property_set_inmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t inmode;
    if (vs->ReadMsg(reply, "u", inmode)) {
        if (vs->InRange(vs->inmoderange_, inmode)) {
            if (vs->SetProperty("soundx-in-mode", "u", static_cast<int>(inmode))) {
                vs->EmitChange("InMode");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_outmoderange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->outmoderange_.min,
        "Max", "u", vs->outmoderange_.max);
}

int VirtualXSoundX::property_get_outmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t outmode_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-out-mode", m)) {
        if (vs->ReadMsg(m, "v", "u", outmode_uint32)) {
            vs->SaveToDB(kvs_outmode, static_cast<int>(outmode_uint32));
            success = true;
        }
    }
    if (!success) {
        int outmode_int;
        vs->LoadFromDB(kvs_outmode, outmode_int);
        outmode_uint32 = static_cast<uint32_t>(outmode_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", outmode_uint32);
}

int VirtualXSoundX::property_set_outmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t outmode;
    if (vs->ReadMsg(reply, "u", outmode)) {
        if (vs->InRange(vs->outmoderange_, outmode)) {
            if (vs->SetProperty("soundx-out-mode", "u", static_cast<int>(outmode))) {
                vs->EmitChange("OutMode");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_ingainrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->ingainrange_.min,
        "Max", "d", vs->ingainrange_.max);
}

int VirtualXSoundX::property_get_ingain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double ingain;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-in-gain", m)) {
        if (vs->ReadMsg(m, "v", "d", ingain)) {
            vs->SaveToDB(kvs_ingain, ingain);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_ingain, ingain);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", ingain);
}

int VirtualXSoundX::property_set_ingain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double ingain;
    if (vs->ReadMsg(reply, "d", ingain)) {
        if (vs->InRange(vs->ingainrange_, ingain)) {
            if (vs->SetProperty("soundx-in-gain", "d", ingain)) {
                vs->EmitChange("InGain");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_outgainrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->outgainrange_.min,
        "Max", "d", vs->outgainrange_.max);
}

int VirtualXSoundX::property_get_outgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double outgain;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-out-gain", m)) {
        if (vs->ReadMsg(m, "v", "d", outgain)) {
            vs->SaveToDB(kvs_outgain, outgain);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_outgain, outgain);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", outgain);
}

int VirtualXSoundX::property_set_outgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double outgain;
    if (vs->ReadMsg(reply, "d", outgain)) {
        if (vs->InRange(vs->outgainrange_, outgain)) {
            if (vs->SetProperty("soundx-out-gain", "d", outgain)) {
                vs->EmitChange("OutGain");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_downmixcoeffrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->downmixcoeffrange_.min,
        "Max", "d", vs->downmixcoeffrange_.max);
}

int VirtualXSoundX::property_get_downmixcoeff(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double downmixcoeff;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-downmix-coeff", m)) {
        if (vs->ReadMsg(m, "v", "d", downmixcoeff)) {
            vs->SaveToDB(kvs_downmixcoeff, downmixcoeff);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_downmixcoeff, downmixcoeff);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", downmixcoeff);
}

int VirtualXSoundX::property_set_downmixcoeff(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double downmixcoeff;
    if (vs->ReadMsg(reply, "d", downmixcoeff)) {
        if (vs->InRange(vs->downmixcoeffrange_, downmixcoeff)) {
            if (vs->SetProperty("soundx-downmix-coeff", "d", downmixcoeff)) {
                vs->EmitChange("DownMixCoEff");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_virtualheightenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int virtualheightenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-virtual-height-en", m)) {
        if (vs->ReadMsg(m, "v", "b", virtualheightenable)) {
            vs->SaveToDB(kvs_virtualheightenable, virtualheightenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_virtualheightenable, virtualheightenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", virtualheightenable);
}

int VirtualXSoundX::property_set_virtualheightenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int virtualheightenable;
    if (vs->ReadMsg(reply, "b", virtualheightenable)) {
        if (vs->SetProperty("soundx-virtual-height-en", "b", virtualheightenable)) {
            vs->EmitChange("VirtualHeightEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_virtualheightdecorrenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int virtualheightdecorrenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-virt-height-decorr-en", m)) {
        if (vs->ReadMsg(m, "v", "b", virtualheightdecorrenable)) {
            vs->SaveToDB(kvs_virtualheightdecorrenable, virtualheightdecorrenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_virtualheightdecorrenable, virtualheightdecorrenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", virtualheightdecorrenable);
}

int VirtualXSoundX::property_set_virtualheightdecorrenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int virtualheightdecorrenable;
    if (vs->ReadMsg(reply, "b", virtualheightdecorrenable)) {
        if (vs->SetProperty("soundx-virt-height-decorr-en", "b", virtualheightdecorrenable)) {
            vs->EmitChange("VirtualHeightDecorrEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_virtualheightelevfltenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int virtualheightelevfltenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-virt-height-elevflt-en", m)) {
        if (vs->ReadMsg(m, "v", "b", virtualheightelevfltenable)) {
            vs->SaveToDB(kvs_virtualheightelevfltenable, virtualheightelevfltenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_virtualheightelevfltenable, virtualheightelevfltenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", virtualheightelevfltenable);
}

int VirtualXSoundX::property_set_virtualheightelevfltenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int virtualheightelevfltenable;
    if (vs->ReadMsg(reply, "b", virtualheightelevfltenable)) {
        if (vs->SetProperty("soundx-virt-height-elevflt-en", "b", virtualheightelevfltenable)) {
            vs->EmitChange("VirtualHeightElevfltEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_virtualheightsurroundenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int virtualheightsurroundenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-virt-height-sur-en", m)) {
        if (vs->ReadMsg(m, "v", "b", virtualheightsurroundenable)) {
            vs->SaveToDB(kvs_virtualheightsurroundenable, virtualheightsurroundenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_virtualheightsurroundenable, virtualheightsurroundenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", virtualheightsurroundenable);
}

int VirtualXSoundX::property_set_virtualheightsurroundenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int virtualheightsurroundenable;
    if (vs->ReadMsg(reply, "b", virtualheightsurroundenable)) {
        if (vs->SetProperty("soundx-virt-height-sur-en", "b", virtualheightsurroundenable)) {
            vs->EmitChange("VirtualHeightSurroundEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_virtualheighttoneadjust(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int virtualheighttoneadjust;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-virt-height-tone-adjust", m)) {
        if (vs->ReadMsg(m, "v", "b", virtualheighttoneadjust)) {
            vs->SaveToDB(kvs_virtualheighttoneadjust, virtualheighttoneadjust);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_virtualheighttoneadjust, virtualheighttoneadjust);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", virtualheighttoneadjust);
}

int VirtualXSoundX::property_set_virtualheighttoneadjust(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int virtualheighttoneadjust;
    if (vs->ReadMsg(reply, "b", virtualheighttoneadjust)) {
        if (vs->SetProperty("soundx-virt-height-tone-adjust", "b", virtualheighttoneadjust)) {
            vs->EmitChange("VirtualHeightToneAdjust");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_virtualheightupmixenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int virtualheightupmixenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-height-upmix-en", m)) {
        if (vs->ReadMsg(m, "v", "b", virtualheightupmixenable)) {
            vs->SaveToDB(kvs_virtualheightupmixenable, virtualheightupmixenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_virtualheightupmixenable, virtualheightupmixenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", virtualheightupmixenable);
}

int VirtualXSoundX::property_set_virtualheightupmixenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int virtualheightupmixenable;
    if (vs->ReadMsg(reply, "b", virtualheightupmixenable)) {
        if (vs->SetProperty("soundx-height-upmix-en", "b", virtualheightupmixenable)) {
            vs->EmitChange("VirtualHeightUpmixEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_heightupmixdelayrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->heightupmixdelayrange_.min,
        "Max", "u", vs->heightupmixdelayrange_.max);
}

int VirtualXSoundX::property_get_heightupmixdelay(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t heightupmixdelay_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-height-upmix-delay", m)) {
        if (vs->ReadMsg(m, "v", "u", heightupmixdelay_uint32)) {
            vs->SaveToDB(kvs_heightupmixdelay, static_cast<int>(heightupmixdelay_uint32));
            success = true;
        }
    }
    if (!success) {
        int heightupmixdelay_int;
        vs->LoadFromDB(kvs_heightupmixdelay, heightupmixdelay_int);
        heightupmixdelay_uint32 = static_cast<uint32_t>(heightupmixdelay_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", heightupmixdelay_uint32);
}

int VirtualXSoundX::property_set_heightupmixdelay(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t heightupmixdelay;
    if (vs->ReadMsg(reply, "u", heightupmixdelay)) {
        if (vs->InRange(vs->heightupmixdelayrange_, heightupmixdelay)) {
            if (vs->SetProperty("soundx-height-upmix-delay", "u", static_cast<int>(heightupmixdelay))) {
                vs->EmitChange("HeightUpmixDelay");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_heightupmixhpbenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int heightupmixhpbenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-height-upmix-hpb-en", m)) {
        if (vs->ReadMsg(m, "v", "b", heightupmixhpbenable)) {
            vs->SaveToDB(kvs_heightupmixhpbenable, heightupmixhpbenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_heightupmixhpbenable, heightupmixhpbenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", heightupmixhpbenable);
}

int VirtualXSoundX::property_set_heightupmixhpbenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int heightupmixhpbenable;
    if (vs->ReadMsg(reply, "b", heightupmixhpbenable)) {
        if (vs->SetProperty("soundx-height-upmix-hpb-en", "b", heightupmixhpbenable)) {
            vs->EmitChange("HeightUpmixHpbEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_heightupmixhpbpanrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->heightupmixhpbpanrange_.min,
        "Max", "d", vs->heightupmixhpbpanrange_.max);
}

int VirtualXSoundX::property_get_heightupmixhpbpan(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double heightupmixhpbpan;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-height-upmix-hpb-pan", m)) {
        if (vs->ReadMsg(m, "v", "d", heightupmixhpbpan)) {
            vs->SaveToDB(kvs_heightupmixhpbpan, heightupmixhpbpan);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_heightupmixhpbpan, heightupmixhpbpan);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", heightupmixhpbpan);
}

int VirtualXSoundX::property_set_heightupmixhpbpan(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double heightupmixhpbpan;
    if (vs->ReadMsg(reply, "d", heightupmixhpbpan)) {
        if (vs->InRange(vs->heightupmixhpbpanrange_, heightupmixhpbpan)) {
            if (vs->SetProperty("soundx-height-upmix-hpb-pan", "d", heightupmixhpbpan)) {
                vs->EmitChange("HeightUpmixHpbPan");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_heightupmixqclscutgainrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->heightupmixqclscutgainrange_.min,
        "Max", "d", vs->heightupmixqclscutgainrange_.max);
}

int VirtualXSoundX::property_get_heightupmixqclscutgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double heightupmixqclscutgain;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-height-upmix-qcls-cut-gain", m)) {
        if (vs->ReadMsg(m, "v", "d", heightupmixqclscutgain)) {
            vs->SaveToDB(kvs_heightupmixqclscutgain, heightupmixqclscutgain);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_heightupmixqclscutgain, heightupmixqclscutgain);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", heightupmixqclscutgain);
}

int VirtualXSoundX::property_set_heightupmixqclscutgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double heightupmixqclscutgain;
    if (vs->ReadMsg(reply, "d", heightupmixqclscutgain)) {
        if (vs->InRange(vs->heightupmixqclscutgainrange_, heightupmixqclscutgain)) {
            if (vs->SetProperty("soundx-height-upmix-qcls-cut-gain", "d", heightupmixqclscutgain)) {
                vs->EmitChange("HeightUpmixQclsCutGain");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_heightupmixqclsboostgainrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->heightupmixqclsboostgainrange_.min,
        "Max", "d", vs->heightupmixqclsboostgainrange_.max);
}

int VirtualXSoundX::property_get_heightupmixqclsboostgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double heightupmixqclsboostgain;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-height-upmix-qcls-boost-gain", m)) {
        if (vs->ReadMsg(m, "v", "d", heightupmixqclsboostgain)) {
            vs->SaveToDB(kvs_heightupmixqclsboostgain, heightupmixqclsboostgain);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_heightupmixqclsboostgain, heightupmixqclsboostgain);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", heightupmixqclsboostgain);
}

int VirtualXSoundX::property_set_heightupmixqclsboostgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double heightupmixqclsboostgain;
    if (vs->ReadMsg(reply, "d", heightupmixqclsboostgain)) {
        if (vs->InRange(vs->heightupmixqclsboostgainrange_, heightupmixqclsboostgain)) {
            if (vs->SetProperty("soundx-height-upmix-qcls-boost-gain", "d", heightupmixqclsboostgain)) {
                vs->EmitChange("HeightUpmixQclsBoostGain");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-en", m)) {
        if (vs->ReadMsg(m, "v", "b", tshd2horizenable)) {
            vs->SaveToDB(kvs_tshd2horizenable, tshd2horizenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizenable, tshd2horizenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", tshd2horizenable);
}

int VirtualXSoundX::property_set_tshd2horizenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizenable;
    if (vs->ReadMsg(reply, "b", tshd2horizenable)) {
        if (vs->SetProperty("soundx-tshd2-horiz-en", "b", tshd2horizenable)) {
            vs->EmitChange("Tshd2HorizEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizcentfrntmixrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2horizcentfrntmixrange_.min,
        "Max", "d", vs->tshd2horizcentfrntmixrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizcentfrntmix(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizcentfrntmix;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-centfrnt-mix", m)) {
        if (vs->ReadMsg(m, "v", "d", tshd2horizcentfrntmix)) {
            vs->SaveToDB(kvs_tshd2horizcentfrntmix, tshd2horizcentfrntmix);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizcentfrntmix, tshd2horizcentfrntmix);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", tshd2horizcentfrntmix);
}

int VirtualXSoundX::property_set_tshd2horizcentfrntmix(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizcentfrntmix;
    if (vs->ReadMsg(reply, "d", tshd2horizcentfrntmix)) {
        if (vs->InRange(vs->tshd2horizcentfrntmixrange_, tshd2horizcentfrntmix)) {
            if (vs->SetProperty("soundx-tshd2-horiz-centfrnt-mix", "d", tshd2horizcentfrntmix)) {
                vs->EmitChange("Tshd2HorizCentFrntMix");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizsurenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizsurenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-sur-level", m)) {
        if (vs->ReadMsg(m, "v", "b", tshd2horizsurenable)) {
            vs->SaveToDB(kvs_tshd2horizsurenable, tshd2horizsurenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizsurenable, tshd2horizsurenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", tshd2horizsurenable);
}

int VirtualXSoundX::property_set_tshd2horizsurenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizsurenable;
    if (vs->ReadMsg(reply, "b", tshd2horizsurenable)) {
        if (vs->SetProperty("soundx-tshd2-horiz-sur-level", "b", tshd2horizsurenable)) {
            vs->EmitChange("Tshd2HorizSurEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizsurlevelrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2horizsurlevelrange_.min,
        "Max", "d", vs->tshd2horizsurlevelrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizsurlevel(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizsurlevel;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-percursel-en", m)) {
        if (vs->ReadMsg(m, "v", "d", tshd2horizsurlevel)) {
            vs->SaveToDB(kvs_tshd2horizsurlevel, tshd2horizsurlevel);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizsurlevel, tshd2horizsurlevel);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", tshd2horizsurlevel);
}

int VirtualXSoundX::property_set_tshd2horizsurlevel(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizsurlevel;
    if (vs->ReadMsg(reply, "d", tshd2horizsurlevel)) {
        if (vs->InRange(vs->tshd2horizsurlevelrange_, tshd2horizsurlevel)) {
            if (vs->SetProperty("soundx-tshd2-horiz-percursel-en", "d", tshd2horizsurlevel)) {
                vs->EmitChange("Tshd2HorizSurLevel");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizpercurselenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizpercurselenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-sur-en", m)) {
        if (vs->ReadMsg(m, "v", "b", tshd2horizpercurselenable)) {
            vs->SaveToDB(kvs_tshd2horizpercurselenable, tshd2horizpercurselenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizpercurselenable, tshd2horizpercurselenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", tshd2horizpercurselenable);
}

int VirtualXSoundX::property_set_tshd2horizpercurselenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizpercurselenable;
    if (vs->ReadMsg(reply, "b", tshd2horizpercurselenable)) {
        if (vs->SetProperty("soundx-tshd2-horiz-sur-en", "b", tshd2horizpercurselenable)) {
            vs->EmitChange("Tshd2HorizPercurSelEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizftrtbhdxenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizftrtbhdxenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-frt-tbhdx-en", m)) {
        if (vs->ReadMsg(m, "v", "b", tshd2horizftrtbhdxenable)) {
            vs->SaveToDB(kvs_tshd2horizftrtbhdxenable, tshd2horizftrtbhdxenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizftrtbhdxenable, tshd2horizftrtbhdxenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", tshd2horizftrtbhdxenable);
}

int VirtualXSoundX::property_set_tshd2horizftrtbhdxenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizftrtbhdxenable;
    if (vs->ReadMsg(reply, "b", tshd2horizftrtbhdxenable)) {
        if (vs->SetProperty("soundx-tshd2-horiz-frt-tbhdx-en", "b", tshd2horizftrtbhdxenable)) {
            vs->EmitChange("Tshd2HorizFtrTbhdxEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizftrtbhdxprocmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizftrtbhdxprocmode;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-frt-tbhdx-proc-mode", m)) {
        if (vs->ReadMsg(m, "v", "b", tshd2horizftrtbhdxprocmode)) {
            vs->SaveToDB(kvs_tshd2horizftrtbhdxprocmode, tshd2horizftrtbhdxprocmode);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizftrtbhdxprocmode, tshd2horizftrtbhdxprocmode);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", tshd2horizftrtbhdxprocmode);
}

int VirtualXSoundX::property_set_tshd2horizftrtbhdxprocmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizftrtbhdxprocmode;
    if (vs->ReadMsg(reply, "b", tshd2horizftrtbhdxprocmode)) {
        if (vs->SetProperty("soundx-tshd2-horiz-frt-tbhdx-proc-mode", "b", tshd2horizftrtbhdxprocmode)) {
            vs->EmitChange("Tshd2HorizFtrTbhdxProcMode");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizfrttbhdxspkszrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->tshd2horizfrttbhdxspkszrange_.min,
        "Max", "u", vs->tshd2horizfrttbhdxspkszrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizfrttbhdxspksz(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t tshd2horizfrttbhdxspksz_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-frt-tbhdx-spk-sz", m)) {
        if (vs->ReadMsg(m, "v", "u", tshd2horizfrttbhdxspksz_uint32)) {
            vs->SaveToDB(kvs_tshd2horizfrttbhdxspksz, static_cast<int>(tshd2horizfrttbhdxspksz_uint32));
            success = true;
        }
    }
    if (!success) {
        int tshd2horizfrttbhdxspksz_int;
        vs->LoadFromDB(kvs_tshd2horizfrttbhdxspksz, tshd2horizfrttbhdxspksz_int);
        tshd2horizfrttbhdxspksz_uint32 = static_cast<uint32_t>(tshd2horizfrttbhdxspksz_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", tshd2horizfrttbhdxspksz_uint32);
}

int VirtualXSoundX::property_set_tshd2horizfrttbhdxspksz(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t tshd2horizfrttbhdxspksz;
    if (vs->ReadMsg(reply, "u", tshd2horizfrttbhdxspksz)) {
        if (vs->InRange(vs->tshd2horizfrttbhdxspkszrange_, tshd2horizfrttbhdxspksz)) {
            if (vs->SetProperty("soundx-tshd2-horiz-frt-tbhdx-spk-sz", "u", static_cast<int>(tshd2horizfrttbhdxspksz))) {
                vs->EmitChange("Tshd2HorizFrtTbhdxSpkSz");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizfrttbhdxdynmsrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2horizfrttbhdxdynmsrange_.min,
        "Max", "d", vs->tshd2horizfrttbhdxdynmsrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizfrttbhdxdynms(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizfrttbhdxdynms;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-frt-tbhdx-dynms", m)) {
        if (vs->ReadMsg(m, "v", "d", tshd2horizfrttbhdxdynms)) {
            vs->SaveToDB(kvs_tshd2horizfrttbhdxdynms, tshd2horizfrttbhdxdynms);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizfrttbhdxdynms, tshd2horizfrttbhdxdynms);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", tshd2horizfrttbhdxdynms);
}

int VirtualXSoundX::property_set_tshd2horizfrttbhdxdynms(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizfrttbhdxdynms;
    if (vs->ReadMsg(reply, "d", tshd2horizfrttbhdxdynms)) {
        if (vs->InRange(vs->tshd2horizfrttbhdxdynmsrange_, tshd2horizfrttbhdxdynms)) {
            if (vs->SetProperty("soundx-tshd2-horiz-frt-tbhdx-dynms", "d", tshd2horizfrttbhdxdynms)) {
                vs->EmitChange("Tshd2HorizFrtTbhdxDynms");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizfrttbhdxhpenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizfrttbhdxhpenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-frt-tbhdx-hp-en", m)) {
        if (vs->ReadMsg(m, "v", "b", tshd2horizfrttbhdxhpenable)) {
            vs->SaveToDB(kvs_tshd2horizfrttbhdxhpenable, tshd2horizfrttbhdxhpenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizfrttbhdxhpenable, tshd2horizfrttbhdxhpenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", tshd2horizfrttbhdxhpenable);
}

int VirtualXSoundX::property_set_tshd2horizfrttbhdxhpenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizfrttbhdxhpenable;
    if (vs->ReadMsg(reply, "b", tshd2horizfrttbhdxhpenable)) {
        if (vs->SetProperty("soundx-tshd2-horiz-frt-tbhdx-hp-en", "b", tshd2horizfrttbhdxhpenable)) {
            vs->EmitChange("Tshd2HorizFrtTbhdxHpEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizfrttbhdxhporderrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->tshd2horizfrttbhdxhporderrange_.min,
        "Max", "u", vs->tshd2horizfrttbhdxhporderrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizfrttbhdxhporder(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t tshd2horizfrttbhdxhporder_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-frt-tbhdx-hp-order", m)) {
        if (vs->ReadMsg(m, "v", "u", tshd2horizfrttbhdxhporder_uint32)) {
            vs->SaveToDB(kvs_tshd2horizfrttbhdxhporder, static_cast<int>(tshd2horizfrttbhdxhporder_uint32));
            success = true;
        }
    }
    if (!success) {
        int tshd2horizfrttbhdxhporder_int;
        vs->LoadFromDB(kvs_tshd2horizfrttbhdxhporder, tshd2horizfrttbhdxhporder_int);
        tshd2horizfrttbhdxhporder_uint32 = static_cast<uint32_t>(tshd2horizfrttbhdxhporder_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", tshd2horizfrttbhdxhporder_uint32);
}

int VirtualXSoundX::property_set_tshd2horizfrttbhdxhporder(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t tshd2horizfrttbhdxhporder;
    if (vs->ReadMsg(reply, "u", tshd2horizfrttbhdxhporder)) {
        if (vs->InRange(vs->tshd2horizfrttbhdxhporderrange_, tshd2horizfrttbhdxhporder)) {
            if (vs->SetProperty("soundx-tshd2-horiz-frt-tbhdx-hp-order", "u", static_cast<int>(tshd2horizfrttbhdxhporder))) {
                vs->EmitChange("Tshd2HorizFrtTbhdxHpOrder");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizfrttbhdxbassrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2horizfrttbhdxbassrange_.min,
        "Max", "d", vs->tshd2horizfrttbhdxbassrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizfrttbhdxbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizfrttbhdxbass;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-frt-tbhdx-bass-lvl", m)) {
        if (vs->ReadMsg(m, "v", "d", tshd2horizfrttbhdxbass)) {
            vs->SaveToDB(kvs_tshd2horizfrttbhdxbass, tshd2horizfrttbhdxbass);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizfrttbhdxbass, tshd2horizfrttbhdxbass);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", tshd2horizfrttbhdxbass);
}

int VirtualXSoundX::property_set_tshd2horizfrttbhdxbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizfrttbhdxbass;
    if (vs->ReadMsg(reply, "d", tshd2horizfrttbhdxbass)) {
        if (vs->InRange(vs->tshd2horizfrttbhdxbassrange_, tshd2horizfrttbhdxbass)) {
            if (vs->SetProperty("soundx-tshd2-horiz-frt-tbhdx-bass-lvl", "d", tshd2horizfrttbhdxbass)) {
                vs->EmitChange("Tshd2HorizFrtTbhdxBass");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizfrttbhdxextrabassrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2horizfrttbhdxextrabassrange_.min,
        "Max", "d", vs->tshd2horizfrttbhdxextrabassrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizfrttbhdxextrabass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizfrttbhdxextrabass;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-frt-tbhdx-extbass", m)) {
        if (vs->ReadMsg(m, "v", "d", tshd2horizfrttbhdxextrabass)) {
            vs->SaveToDB(kvs_tshd2horizfrttbhdxextrabass, tshd2horizfrttbhdxextrabass);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizfrttbhdxextrabass, tshd2horizfrttbhdxextrabass);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", tshd2horizfrttbhdxextrabass);
}

int VirtualXSoundX::property_set_tshd2horizfrttbhdxextrabass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizfrttbhdxextrabass;
    if (vs->ReadMsg(reply, "d", tshd2horizfrttbhdxextrabass)) {
        if (vs->InRange(vs->tshd2horizfrttbhdxextrabassrange_, tshd2horizfrttbhdxextrabass)) {
            if (vs->SetProperty("soundx-tshd2-horiz-frt-tbhdx-extbass", "d", tshd2horizfrttbhdxextrabass)) {
                vs->EmitChange("Tshd2HorizFrtTbhdxExtraBass");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizctrtbhdxenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizctrtbhdxenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-ctr-tbhdx-en", m)) {
        if (vs->ReadMsg(m, "v", "b", tshd2horizctrtbhdxenable)) {
            vs->SaveToDB(kvs_tshd2horizctrtbhdxenable, tshd2horizctrtbhdxenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizctrtbhdxenable, tshd2horizctrtbhdxenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", tshd2horizctrtbhdxenable);
}

int VirtualXSoundX::property_set_tshd2horizctrtbhdxenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizctrtbhdxenable;
    if (vs->ReadMsg(reply, "b", tshd2horizctrtbhdxenable)) {
        if (vs->SetProperty("soundx-tshd2-horiz-ctr-tbhdx-en", "b", tshd2horizctrtbhdxenable)) {
            vs->EmitChange("Tshd2HorizCtrTbhdxEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizctrtbhdxspkszrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->tshd2horizctrtbhdxspkszrange_.min,
        "Max", "u", vs->tshd2horizctrtbhdxspkszrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizctrtbhdxspksz(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t tshd2horizctrtbhdxspksz_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-ctr-tbhdx-spk-sz", m)) {
        if (vs->ReadMsg(m, "v", "u", tshd2horizctrtbhdxspksz_uint32)) {
            vs->SaveToDB(kvs_tshd2horizctrtbhdxspksz, static_cast<int>(tshd2horizctrtbhdxspksz_uint32));
            success = true;
        }
    }
    if (!success) {
        int tshd2horizctrtbhdxspksz_int;
        vs->LoadFromDB(kvs_tshd2horizctrtbhdxspksz, tshd2horizctrtbhdxspksz_int);
        tshd2horizctrtbhdxspksz_uint32 = static_cast<uint32_t>(tshd2horizctrtbhdxspksz_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", tshd2horizctrtbhdxspksz_uint32);
}

int VirtualXSoundX::property_set_tshd2horizctrtbhdxspksz(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t tshd2horizctrtbhdxspksz;
    if (vs->ReadMsg(reply, "u", tshd2horizctrtbhdxspksz)) {
        if (vs->InRange(vs->tshd2horizctrtbhdxspkszrange_, tshd2horizctrtbhdxspksz)) {
            if (vs->SetProperty("soundx-tshd2-horiz-ctr-tbhdx-spk-sz", "u", static_cast<int>(tshd2horizctrtbhdxspksz))) {
                vs->EmitChange("Tshd2HorizCtrTbhdxSpkSz");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizctrtbhdxdynmsrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2horizctrtbhdxdynmsrange_.min,
        "Max", "d", vs->tshd2horizctrtbhdxdynmsrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizctrtbhdxdynms(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizctrtbhdxdynms;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-ctr-tbhdx-dynms", m)) {
        if (vs->ReadMsg(m, "v", "d", tshd2horizctrtbhdxdynms)) {
            vs->SaveToDB(kvs_tshd2horizctrtbhdxdynms, tshd2horizctrtbhdxdynms);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizctrtbhdxdynms, tshd2horizctrtbhdxdynms);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", tshd2horizctrtbhdxdynms);
}

int VirtualXSoundX::property_set_tshd2horizctrtbhdxdynms(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizctrtbhdxdynms;
    if (vs->ReadMsg(reply, "d", tshd2horizctrtbhdxdynms)) {
        if (vs->InRange(vs->tshd2horizctrtbhdxdynmsrange_, tshd2horizctrtbhdxdynms)) {
            if (vs->SetProperty("soundx-tshd2-horiz-ctr-tbhdx-dynms", "d", tshd2horizctrtbhdxdynms)) {
                vs->EmitChange("Tshd2HorizCtrTbhdxDynms");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizctrtbhdxhpenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizctrtbhdxhpenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-ctr-tbhdx-hp-en", m)) {
        if (vs->ReadMsg(m, "v", "b", tshd2horizctrtbhdxhpenable)) {
            vs->SaveToDB(kvs_tshd2horizctrtbhdxhpenable, tshd2horizctrtbhdxhpenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizctrtbhdxhpenable, tshd2horizctrtbhdxhpenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", tshd2horizctrtbhdxhpenable);
}

int VirtualXSoundX::property_set_tshd2horizctrtbhdxhpenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizctrtbhdxhpenable;
    if (vs->ReadMsg(reply, "b", tshd2horizctrtbhdxhpenable)) {
        if (vs->SetProperty("soundx-tshd2-horiz-ctr-tbhdx-hp-en", "b", tshd2horizctrtbhdxhpenable)) {
            vs->EmitChange("Tshd2HorizCtrTbhdxHpEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizctrtbhdxhporderrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->tshd2horizctrtbhdxhporderrange_.min,
        "Max", "u", vs->tshd2horizctrtbhdxhporderrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizctrtbhdxhporder(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t tshd2horizctrtbhdxhporder_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-ctr-tbhdx-hp-order", m)) {
        if (vs->ReadMsg(m, "v", "u", tshd2horizctrtbhdxhporder_uint32)) {
            vs->SaveToDB(kvs_tshd2horizctrtbhdxhporder, static_cast<int>(tshd2horizctrtbhdxhporder_uint32));
            success = true;
        }
    }
    if (!success) {
        int tshd2horizctrtbhdxhporder_int;
        vs->LoadFromDB(kvs_tshd2horizctrtbhdxhporder, tshd2horizctrtbhdxhporder_int);
        tshd2horizctrtbhdxhporder_uint32 = static_cast<uint32_t>(tshd2horizctrtbhdxhporder_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", tshd2horizctrtbhdxhporder_uint32);
}

int VirtualXSoundX::property_set_tshd2horizctrtbhdxhporder(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t tshd2horizctrtbhdxhporder;
    if (vs->ReadMsg(reply, "u", tshd2horizctrtbhdxhporder)) {
        if (vs->InRange(vs->tshd2horizctrtbhdxhporderrange_, tshd2horizctrtbhdxhporder)) {
            if (vs->SetProperty("soundx-tshd2-horiz-ctr-tbhdx-hp-order", "u", static_cast<int>(tshd2horizctrtbhdxhporder))) {
                vs->EmitChange("Tshd2HorizCtrTbhdxHpOrder");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizctrtbhdxbassrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2horizctrtbhdxbassrange_.min,
        "Max", "d", vs->tshd2horizctrtbhdxbassrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizctrtbhdxbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizctrtbhdxbass;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-ctr-tbhdx-bass-lvl", m)) {
        if (vs->ReadMsg(m, "v", "d", tshd2horizctrtbhdxbass)) {
            vs->SaveToDB(kvs_tshd2horizctrtbhdxbass, tshd2horizctrtbhdxbass);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizctrtbhdxbass, tshd2horizctrtbhdxbass);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", tshd2horizctrtbhdxbass);
}

int VirtualXSoundX::property_set_tshd2horizctrtbhdxbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizctrtbhdxbass;
    if (vs->ReadMsg(reply, "d", tshd2horizctrtbhdxbass)) {
        if (vs->InRange(vs->tshd2horizctrtbhdxbassrange_, tshd2horizctrtbhdxbass)) {
            if (vs->SetProperty("soundx-tshd2-horiz-ctr-tbhdx-bass-lvl", "d", tshd2horizctrtbhdxbass)) {
                vs->EmitChange("Tshd2HorizCtrTbhdxBass");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizctrtbhdxextrabassrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2horizctrtbhdxextrabassrange_.min,
        "Max", "d", vs->tshd2horizctrtbhdxextrabassrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizctrtbhdxextrabass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizctrtbhdxextrabass;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-ctr-tbhdx-extbass", m)) {
        if (vs->ReadMsg(m, "v", "d", tshd2horizctrtbhdxextrabass)) {
            vs->SaveToDB(kvs_tshd2horizctrtbhdxextrabass, tshd2horizctrtbhdxextrabass);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizctrtbhdxextrabass, tshd2horizctrtbhdxextrabass);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", tshd2horizctrtbhdxextrabass);
}

int VirtualXSoundX::property_set_tshd2horizctrtbhdxextrabass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizctrtbhdxextrabass;
    if (vs->ReadMsg(reply, "d", tshd2horizctrtbhdxextrabass)) {
        if (vs->InRange(vs->tshd2horizctrtbhdxextrabassrange_, tshd2horizctrtbhdxextrabass)) {
            if (vs->SetProperty("soundx-tshd2-horiz-ctr-tbhdx-extbass", "d", tshd2horizctrtbhdxextrabass)) {
                vs->EmitChange("Tshd2HorizCtrTbhdxExtraBass");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizsurtbhdxenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizsurtbhdxenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-sur-tbhdx-en", m)) {
        if (vs->ReadMsg(m, "v", "b", tshd2horizsurtbhdxenable)) {
            vs->SaveToDB(kvs_tshd2horizsurtbhdxenable, tshd2horizsurtbhdxenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizsurtbhdxenable, tshd2horizsurtbhdxenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", tshd2horizsurtbhdxenable);
}

int VirtualXSoundX::property_set_tshd2horizsurtbhdxenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizsurtbhdxenable;
    if (vs->ReadMsg(reply, "b", tshd2horizsurtbhdxenable)) {
        if (vs->SetProperty("soundx-tshd2-horiz-sur-tbhdx-en", "b", tshd2horizsurtbhdxenable)) {
            vs->EmitChange("Tshd2HorizSurTbhdxEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizsurtbhdxprocmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizsurtbhdxprocmode;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-sur-tbhdx-proc-mode", m)) {
        if (vs->ReadMsg(m, "v", "b", tshd2horizsurtbhdxprocmode)) {
            vs->SaveToDB(kvs_tshd2horizsurtbhdxprocmode, tshd2horizsurtbhdxprocmode);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizsurtbhdxprocmode, tshd2horizsurtbhdxprocmode);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", tshd2horizsurtbhdxprocmode);
}

int VirtualXSoundX::property_set_tshd2horizsurtbhdxprocmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizsurtbhdxprocmode;
    if (vs->ReadMsg(reply, "b", tshd2horizsurtbhdxprocmode)) {
        if (vs->SetProperty("soundx-tshd2-horiz-sur-tbhdx-proc-mode", "b", tshd2horizsurtbhdxprocmode)) {
            vs->EmitChange("Tshd2HorizSurTbhdxProcMode");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizsurtbhdxspkszrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->tshd2horizsurtbhdxspkszrange_.min,
        "Max", "u", vs->tshd2horizsurtbhdxspkszrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizsurtbhdxspksz(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t tshd2horizsurtbhdxspksz_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-sur-tbhdx-spk-sz", m)) {
        if (vs->ReadMsg(m, "v", "u", tshd2horizsurtbhdxspksz_uint32)) {
            vs->SaveToDB(kvs_tshd2horizsurtbhdxspksz, static_cast<int>(tshd2horizsurtbhdxspksz_uint32));
            success = true;
        }
    }
    if (!success) {
        int tshd2horizsurtbhdxspksz_int;
        vs->LoadFromDB(kvs_tshd2horizsurtbhdxspksz, tshd2horizsurtbhdxspksz_int);
        tshd2horizsurtbhdxspksz_uint32 = static_cast<uint32_t>(tshd2horizsurtbhdxspksz_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", tshd2horizsurtbhdxspksz_uint32);
}

int VirtualXSoundX::property_set_tshd2horizsurtbhdxspksz(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t tshd2horizsurtbhdxspksz;
    if (vs->ReadMsg(reply, "u", tshd2horizsurtbhdxspksz)) {
        if (vs->InRange(vs->tshd2horizsurtbhdxspkszrange_, tshd2horizsurtbhdxspksz)) {
            if (vs->SetProperty("soundx-tshd2-horiz-sur-tbhdx-spk-sz", "u", static_cast<int>(tshd2horizsurtbhdxspksz))) {
                vs->EmitChange("Tshd2HorizSurTbhdxSpkSz");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizsurtbhdxdynmsrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2horizsurtbhdxdynmsrange_.min,
        "Max", "d", vs->tshd2horizsurtbhdxdynmsrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizsurtbhdxdynms(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizsurtbhdxdynms;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-sur-tbhdx-dynms", m)) {
        if (vs->ReadMsg(m, "v", "d", tshd2horizsurtbhdxdynms)) {
            vs->SaveToDB(kvs_tshd2horizsurtbhdxdynms, tshd2horizsurtbhdxdynms);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizsurtbhdxdynms, tshd2horizsurtbhdxdynms);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", tshd2horizsurtbhdxdynms);
}

int VirtualXSoundX::property_set_tshd2horizsurtbhdxdynms(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizsurtbhdxdynms;
    if (vs->ReadMsg(reply, "d", tshd2horizsurtbhdxdynms)) {
        if (vs->InRange(vs->tshd2horizsurtbhdxdynmsrange_, tshd2horizsurtbhdxdynms)) {
            if (vs->SetProperty("soundx-tshd2-horiz-sur-tbhdx-dynms", "d", tshd2horizsurtbhdxdynms)) {
                vs->EmitChange("Tshd2HorizSurTbhdxDynms");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizsurtbhdxhpenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizsurtbhdxhpenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-sur-tbhdx-hp-en", m)) {
        if (vs->ReadMsg(m, "v", "b", tshd2horizsurtbhdxhpenable)) {
            vs->SaveToDB(kvs_tshd2horizsurtbhdxhpenable, tshd2horizsurtbhdxhpenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizsurtbhdxhpenable, tshd2horizsurtbhdxhpenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", tshd2horizsurtbhdxhpenable);
}

int VirtualXSoundX::property_set_tshd2horizsurtbhdxhpenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizsurtbhdxhpenable;
    if (vs->ReadMsg(reply, "b", tshd2horizsurtbhdxhpenable)) {
        if (vs->SetProperty("soundx-tshd2-horiz-sur-tbhdx-hp-en", "b", tshd2horizsurtbhdxhpenable)) {
            vs->EmitChange("Tshd2HorizSurTbhdxHpEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizsurtbhdxhporderrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->tshd2horizsurtbhdxhporderrange_.min,
        "Max", "u", vs->tshd2horizsurtbhdxhporderrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizsurtbhdxhporder(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t tshd2horizsurtbhdxhporder_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-sur-tbhdx-hp-order", m)) {
        if (vs->ReadMsg(m, "v", "u", tshd2horizsurtbhdxhporder_uint32)) {
            vs->SaveToDB(kvs_tshd2horizsurtbhdxhporder, static_cast<int>(tshd2horizsurtbhdxhporder_uint32));
            success = true;
        }
    }
    if (!success) {
        int tshd2horizsurtbhdxhporder_int;
        vs->LoadFromDB(kvs_tshd2horizsurtbhdxhporder, tshd2horizsurtbhdxhporder_int);
        tshd2horizsurtbhdxhporder_uint32 = static_cast<uint32_t>(tshd2horizsurtbhdxhporder_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", tshd2horizsurtbhdxhporder_uint32);
}

int VirtualXSoundX::property_set_tshd2horizsurtbhdxhporder(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t tshd2horizsurtbhdxhporder;
    if (vs->ReadMsg(reply, "u", tshd2horizsurtbhdxhporder)) {
        if (vs->InRange(vs->tshd2horizsurtbhdxhporderrange_, tshd2horizsurtbhdxhporder)) {
            if (vs->SetProperty("soundx-tshd2-horiz-sur-tbhdx-hp-order", "u", static_cast<int>(tshd2horizsurtbhdxhporder))) {
                vs->EmitChange("Tshd2HorizSurTbhdxHpOrder");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizsurtbhdxbassrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2horizsurtbhdxbassrange_.min,
        "Max", "d", vs->tshd2horizsurtbhdxbassrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizsurtbhdxbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizsurtbhdxbass;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-sur-tbhdx-bass-lvl", m)) {
        if (vs->ReadMsg(m, "v", "d", tshd2horizsurtbhdxbass)) {
            vs->SaveToDB(kvs_tshd2horizsurtbhdxbass, tshd2horizsurtbhdxbass);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizsurtbhdxbass, tshd2horizsurtbhdxbass);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", tshd2horizsurtbhdxbass);
}

int VirtualXSoundX::property_set_tshd2horizsurtbhdxbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizsurtbhdxbass;
    if (vs->ReadMsg(reply, "d", tshd2horizsurtbhdxbass)) {
        if (vs->InRange(vs->tshd2horizsurtbhdxbassrange_, tshd2horizsurtbhdxbass)) {
            if (vs->SetProperty("soundx-tshd2-horiz-sur-tbhdx-bass-lvl", "d", tshd2horizsurtbhdxbass)) {
                vs->EmitChange("Tshd2HorizSurTbhdxBass");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizsurtbhdxextrabassrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2horizsurtbhdxextrabassrange_.min,
        "Max", "d", vs->tshd2horizsurtbhdxextrabassrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizsurtbhdxextrabass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizsurtbhdxextrabass;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-sur-tbhdx-extbass", m)) {
        if (vs->ReadMsg(m, "v", "d", tshd2horizsurtbhdxextrabass)) {
            vs->SaveToDB(kvs_tshd2horizsurtbhdxextrabass, tshd2horizsurtbhdxextrabass);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizsurtbhdxextrabass, tshd2horizsurtbhdxextrabass);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", tshd2horizsurtbhdxextrabass);
}

int VirtualXSoundX::property_set_tshd2horizsurtbhdxextrabass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizsurtbhdxextrabass;
    if (vs->ReadMsg(reply, "d", tshd2horizsurtbhdxextrabass)) {
        if (vs->InRange(vs->tshd2horizsurtbhdxextrabassrange_, tshd2horizsurtbhdxextrabass)) {
            if (vs->SetProperty("soundx-tshd2-horiz-sur-tbhdx-extbass", "d", tshd2horizsurtbhdxextrabass)) {
                vs->EmitChange("Tshd2HorizSurTbhdxExtraBass");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizlfetbhdxprocmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizlfetbhdxprocmode;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-lfe-tbhdx-en", m)) {
        if (vs->ReadMsg(m, "v", "b", tshd2horizlfetbhdxprocmode)) {
            vs->SaveToDB(kvs_tshd2horizlfetbhdxprocmode, tshd2horizlfetbhdxprocmode);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizlfetbhdxprocmode, tshd2horizlfetbhdxprocmode);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", tshd2horizlfetbhdxprocmode);
}

int VirtualXSoundX::property_set_tshd2horizlfetbhdxprocmode(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizlfetbhdxprocmode;
    if (vs->ReadMsg(reply, "b", tshd2horizlfetbhdxprocmode)) {
        if (vs->SetProperty("soundx-tshd2-horiz-lfe-tbhdx-en", "b", tshd2horizlfetbhdxprocmode)) {
            vs->EmitChange("Tshd2HorizLfeTbhdxProcMode");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizlfetbhdxspkszrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->tshd2horizlfetbhdxspkszrange_.min,
        "Max", "u", vs->tshd2horizlfetbhdxspkszrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizlfetbhdxspksz(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t tshd2horizlfetbhdxspksz_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-lfe-tbhdx-bass-lvl", m)) {
        if (vs->ReadMsg(m, "v", "u", tshd2horizlfetbhdxspksz_uint32)) {
            vs->SaveToDB(kvs_tshd2horizlfetbhdxspksz, static_cast<int>(tshd2horizlfetbhdxspksz_uint32));
            success = true;
        }
    }
    if (!success) {
        int tshd2horizlfetbhdxspksz_int;
        vs->LoadFromDB(kvs_tshd2horizlfetbhdxspksz, tshd2horizlfetbhdxspksz_int);
        tshd2horizlfetbhdxspksz_uint32 = static_cast<uint32_t>(tshd2horizlfetbhdxspksz_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", tshd2horizlfetbhdxspksz_uint32);
}

int VirtualXSoundX::property_set_tshd2horizlfetbhdxspksz(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t tshd2horizlfetbhdxspksz;
    if (vs->ReadMsg(reply, "u", tshd2horizlfetbhdxspksz)) {
        if (vs->InRange(vs->tshd2horizlfetbhdxspkszrange_, tshd2horizlfetbhdxspksz)) {
            if (vs->SetProperty("soundx-tshd2-horiz-lfe-tbhdx-bass-lvl", "u", static_cast<int>(tshd2horizlfetbhdxspksz))) {
                vs->EmitChange("Tshd2HorizLfeTbhdxSpkSz");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizlfetbhdxbassrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2horizlfetbhdxbassrange_.min,
        "Max", "d", vs->tshd2horizlfetbhdxbassrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizlfetbhdxbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizlfetbhdxbass;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-lfe-tbhdx-spk-sz", m)) {
        if (vs->ReadMsg(m, "v", "d", tshd2horizlfetbhdxbass)) {
            vs->SaveToDB(kvs_tshd2horizlfetbhdxbass, tshd2horizlfetbhdxbass);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizlfetbhdxbass, tshd2horizlfetbhdxbass);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", tshd2horizlfetbhdxbass);
}

int VirtualXSoundX::property_set_tshd2horizlfetbhdxbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizlfetbhdxbass;
    if (vs->ReadMsg(reply, "d", tshd2horizlfetbhdxbass)) {
        if (vs->InRange(vs->tshd2horizlfetbhdxbassrange_, tshd2horizlfetbhdxbass)) {
            if (vs->SetProperty("soundx-tshd2-horiz-lfe-tbhdx-spk-sz", "d", tshd2horizlfetbhdxbass)) {
                vs->EmitChange("Tshd2HorizLfeTbhdxBass");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizlfetbhdxgainrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2horizlfetbhdxgainrange_.min,
        "Max", "d", vs->tshd2horizlfetbhdxgainrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizlfetbhdxgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizlfetbhdxgain;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-lfegain-level", m)) {
        if (vs->ReadMsg(m, "v", "d", tshd2horizlfetbhdxgain)) {
            vs->SaveToDB(kvs_tshd2horizlfetbhdxgain, tshd2horizlfetbhdxgain);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizlfetbhdxgain, tshd2horizlfetbhdxgain);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", tshd2horizlfetbhdxgain);
}

int VirtualXSoundX::property_set_tshd2horizlfetbhdxgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizlfetbhdxgain;
    if (vs->ReadMsg(reply, "d", tshd2horizlfetbhdxgain)) {
        if (vs->InRange(vs->tshd2horizlfetbhdxgainrange_, tshd2horizlfetbhdxgain)) {
            if (vs->SetProperty("soundx-tshd2-horiz-lfegain-level", "d", tshd2horizlfetbhdxgain)) {
                vs->EmitChange("Tshd2HorizLfeTbhdxGain");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizfrtdefenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizfrtdefenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-frt-def-en", m)) {
        if (vs->ReadMsg(m, "v", "b", tshd2horizfrtdefenable)) {
            vs->SaveToDB(kvs_tshd2horizfrtdefenable, tshd2horizfrtdefenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizfrtdefenable, tshd2horizfrtdefenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", tshd2horizfrtdefenable);
}

int VirtualXSoundX::property_set_tshd2horizfrtdefenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizfrtdefenable;
    if (vs->ReadMsg(reply, "b", tshd2horizfrtdefenable)) {
        if (vs->SetProperty("soundx-tshd2-horiz-frt-def-en", "b", tshd2horizfrtdefenable)) {
            vs->EmitChange("Tshd2HorizFrtDefEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizfrtdefrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2horizfrtdefrange_.min,
        "Max", "d", vs->tshd2horizfrtdefrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizfrtdef(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizfrtdef;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-frt-def-level", m)) {
        if (vs->ReadMsg(m, "v", "d", tshd2horizfrtdef)) {
            vs->SaveToDB(kvs_tshd2horizfrtdef, tshd2horizfrtdef);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizfrtdef, tshd2horizfrtdef);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", tshd2horizfrtdef);
}

int VirtualXSoundX::property_set_tshd2horizfrtdef(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizfrtdef;
    if (vs->ReadMsg(reply, "d", tshd2horizfrtdef)) {
        if (vs->InRange(vs->tshd2horizfrtdefrange_, tshd2horizfrtdef)) {
            if (vs->SetProperty("soundx-tshd2-horiz-frt-def-level", "d", tshd2horizfrtdef)) {
                vs->EmitChange("Tshd2HorizFrtDef");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizsurdefenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizsurdefenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-sur-def-en", m)) {
        if (vs->ReadMsg(m, "v", "b", tshd2horizsurdefenable)) {
            vs->SaveToDB(kvs_tshd2horizsurdefenable, tshd2horizsurdefenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizsurdefenable, tshd2horizsurdefenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", tshd2horizsurdefenable);
}

int VirtualXSoundX::property_set_tshd2horizsurdefenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizsurdefenable;
    if (vs->ReadMsg(reply, "b", tshd2horizsurdefenable)) {
        if (vs->SetProperty("soundx-tshd2-horiz-sur-def-en", "b", tshd2horizsurdefenable)) {
            vs->EmitChange("Tshd2HorizSurDefEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizsurdefrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2horizsurdefrange_.min,
        "Max", "d", vs->tshd2horizsurdefrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizsurdef(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizsurdef;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-sur-def-level", m)) {
        if (vs->ReadMsg(m, "v", "d", tshd2horizsurdef)) {
            vs->SaveToDB(kvs_tshd2horizsurdef, tshd2horizsurdef);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizsurdef, tshd2horizsurdef);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", tshd2horizsurdef);
}

int VirtualXSoundX::property_set_tshd2horizsurdef(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizsurdef;
    if (vs->ReadMsg(reply, "d", tshd2horizsurdef)) {
        if (vs->InRange(vs->tshd2horizsurdefrange_, tshd2horizsurdef)) {
            if (vs->SetProperty("soundx-tshd2-horiz-sur-def-level", "d", tshd2horizsurdef)) {
                vs->EmitChange("Tshd2HorizSurDef");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizctrdefenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizctrdefenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-ctr-def-en", m)) {
        if (vs->ReadMsg(m, "v", "b", tshd2horizctrdefenable)) {
            vs->SaveToDB(kvs_tshd2horizctrdefenable, tshd2horizctrdefenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizctrdefenable, tshd2horizctrdefenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", tshd2horizctrdefenable);
}

int VirtualXSoundX::property_set_tshd2horizctrdefenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizctrdefenable;
    if (vs->ReadMsg(reply, "b", tshd2horizctrdefenable)) {
        if (vs->SetProperty("soundx-tshd2-horiz-ctr-def-en", "b", tshd2horizctrdefenable)) {
            vs->EmitChange("Tshd2HorizCtrDefEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizctrdefrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2horizctrdefrange_.min,
        "Max", "d", vs->tshd2horizctrdefrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizctrdef(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizctrdef;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-ctr-def-level", m)) {
        if (vs->ReadMsg(m, "v", "d", tshd2horizctrdef)) {
            vs->SaveToDB(kvs_tshd2horizctrdef, tshd2horizctrdef);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizctrdef, tshd2horizctrdef);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", tshd2horizctrdef);
}

int VirtualXSoundX::property_set_tshd2horizctrdef(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizctrdef;
    if (vs->ReadMsg(reply, "d", tshd2horizctrdef)) {
        if (vs->InRange(vs->tshd2horizctrdefrange_, tshd2horizctrdef)) {
            if (vs->SetProperty("soundx-tshd2-horiz-ctr-def-level", "d", tshd2horizctrdef)) {
                vs->EmitChange("Tshd2HorizCtrDef");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizdialogcenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizdialogcenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-diagc-en", m)) {
        if (vs->ReadMsg(m, "v", "b", tshd2horizdialogcenable)) {
            vs->SaveToDB(kvs_tshd2horizdialogcenable, tshd2horizdialogcenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizdialogcenable, tshd2horizdialogcenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", tshd2horizdialogcenable);
}

int VirtualXSoundX::property_set_tshd2horizdialogcenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizdialogcenable;
    if (vs->ReadMsg(reply, "b", tshd2horizdialogcenable)) {
        if (vs->SetProperty("soundx-tshd2-horiz-diagc-en", "b", tshd2horizdialogcenable)) {
            vs->EmitChange("Tshd2HorizDialogCEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizdialogcrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2horizdialogcrange_.min,
        "Max", "d", vs->tshd2horizdialogcrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizdialogc(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizdialogc;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-diagc-level", m)) {
        if (vs->ReadMsg(m, "v", "d", tshd2horizdialogc)) {
            vs->SaveToDB(kvs_tshd2horizdialogc, tshd2horizdialogc);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizdialogc, tshd2horizdialogc);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", tshd2horizdialogc);
}

int VirtualXSoundX::property_set_tshd2horizdialogc(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double tshd2horizdialogc;
    if (vs->ReadMsg(reply, "d", tshd2horizdialogc)) {
        if (vs->InRange(vs->tshd2horizdialogcrange_, tshd2horizdialogc)) {
            if (vs->SetProperty("soundx-tshd2-horiz-diagc-level", "d", tshd2horizdialogc)) {
                vs->EmitChange("Tshd2HorizDialogC");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizfrtshpfenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizfrtshpfenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-frt-shpf-en", m)) {
        if (vs->ReadMsg(m, "v", "b", tshd2horizfrtshpfenable)) {
            vs->SaveToDB(kvs_tshd2horizfrtshpfenable, tshd2horizfrtshpfenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizfrtshpfenable, tshd2horizfrtshpfenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", tshd2horizfrtshpfenable);
}

int VirtualXSoundX::property_set_tshd2horizfrtshpfenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizfrtshpfenable;
    if (vs->ReadMsg(reply, "b", tshd2horizfrtshpfenable)) {
        if (vs->SetProperty("soundx-tshd2-horiz-frt-shpf-en", "b", tshd2horizfrtshpfenable)) {
            vs->EmitChange("Tshd2HorizFrtShpfEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizfrtshpffreqrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->tshd2horizfrtshpffreqrange_.min,
        "Max", "u", vs->tshd2horizfrtshpffreqrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizfrtshpffreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t tshd2horizfrtshpffreq_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-frt-shpf-freq", m)) {
        if (vs->ReadMsg(m, "v", "u", tshd2horizfrtshpffreq_uint32)) {
            vs->SaveToDB(kvs_tshd2horizfrtshpffreq, static_cast<int>(tshd2horizfrtshpffreq_uint32));
            success = true;
        }
    }
    if (!success) {
        int tshd2horizfrtshpffreq_int;
        vs->LoadFromDB(kvs_tshd2horizfrtshpffreq, tshd2horizfrtshpffreq_int);
        tshd2horizfrtshpffreq_uint32 = static_cast<uint32_t>(tshd2horizfrtshpffreq_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", tshd2horizfrtshpffreq_uint32);
}

int VirtualXSoundX::property_set_tshd2horizfrtshpffreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t tshd2horizfrtshpffreq;
    if (vs->ReadMsg(reply, "u", tshd2horizfrtshpffreq)) {
        if (vs->InRange(vs->tshd2horizfrtshpffreqrange_, tshd2horizfrtshpffreq)) {
            if (vs->SetProperty("soundx-tshd2-horiz-frt-shpf-freq", "u", static_cast<int>(tshd2horizfrtshpffreq))) {
                vs->EmitChange("Tshd2HorizFrtShpfFreq");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizsurshpfenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizsurshpfenable;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-sur-shpf-en", m)) {
        if (vs->ReadMsg(m, "v", "b", tshd2horizsurshpfenable)) {
            vs->SaveToDB(kvs_tshd2horizsurshpfenable, tshd2horizsurshpfenable);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_tshd2horizsurshpfenable, tshd2horizsurshpfenable);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "b", tshd2horizsurshpfenable);
}

int VirtualXSoundX::property_set_tshd2horizsurshpfenable(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    int tshd2horizsurshpfenable;
    if (vs->ReadMsg(reply, "b", tshd2horizsurshpfenable)) {
        if (vs->SetProperty("soundx-tshd2-horiz-sur-shpf-en", "b", tshd2horizsurshpfenable)) {
            vs->EmitChange("Tshd2HorizSurShpfEnable");
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_tshd2horizsurshpffreqrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->tshd2horizsurshpffreqrange_.min,
        "Max", "u", vs->tshd2horizsurshpffreqrange_.max);
}

int VirtualXSoundX::property_get_tshd2horizsurshpffreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t tshd2horizsurshpffreq_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-tshd2-horiz-sur-shpf-freq", m)) {
        if (vs->ReadMsg(m, "v", "u", tshd2horizsurshpffreq_uint32)) {
            vs->SaveToDB(kvs_tshd2horizsurshpffreq, static_cast<int>(tshd2horizsurshpffreq_uint32));
            success = true;
        }
    }
    if (!success) {
        int tshd2horizsurshpffreq_int;
        vs->LoadFromDB(kvs_tshd2horizsurshpffreq, tshd2horizsurshpffreq_int);
        tshd2horizsurshpffreq_uint32 = static_cast<uint32_t>(tshd2horizsurshpffreq_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", tshd2horizsurshpffreq_uint32);
}

int VirtualXSoundX::property_set_tshd2horizsurshpffreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t tshd2horizsurshpffreq;
    if (vs->ReadMsg(reply, "u", tshd2horizsurshpffreq)) {
        if (vs->InRange(vs->tshd2horizsurshpffreqrange_, tshd2horizsurshpffreq)) {
            if (vs->SetProperty("soundx-tshd2-horiz-sur-shpf-freq", "u", static_cast<int>(tshd2horizsurshpffreq))) {
                vs->EmitChange("Tshd2HorizSurShpfFreq");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_appfrtspacehpffreqrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->appfrtspacehpffreqrange_.min,
        "Max", "d", vs->appfrtspacehpffreqrange_.max);
}

int VirtualXSoundX::property_get_appfrtspacehpffreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appfrtspacehpffreq;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-app-frt-spacehpf-freq", m)) {
        if (vs->ReadMsg(m, "v", "d", appfrtspacehpffreq)) {
            vs->SaveToDB(kvs_appfrtspacehpffreq, appfrtspacehpffreq);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_appfrtspacehpffreq, appfrtspacehpffreq);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", appfrtspacehpffreq);
}

int VirtualXSoundX::property_set_appfrtspacehpffreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appfrtspacehpffreq;
    if (vs->ReadMsg(reply, "d", appfrtspacehpffreq)) {
        if (vs->InRange(vs->appfrtspacehpffreqrange_, appfrtspacehpffreq)) {
            if (vs->SetProperty("soundx-app-frt-spacehpf-freq", "d", appfrtspacehpffreq)) {
                vs->EmitChange("AppFrtSpacehpfFreq");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_appsurspacehpffreqrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->appsurspacehpffreqrange_.min,
        "Max", "d", vs->appsurspacehpffreqrange_.max);
}

int VirtualXSoundX::property_get_appsurspacehpffreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appsurspacehpffreq;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-app-sur-spacehpf-freq", m)) {
        if (vs->ReadMsg(m, "v", "d", appsurspacehpffreq)) {
            vs->SaveToDB(kvs_appsurspacehpffreq, appsurspacehpffreq);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_appsurspacehpffreq, appsurspacehpffreq);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", appsurspacehpffreq);
}

int VirtualXSoundX::property_set_appsurspacehpffreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appsurspacehpffreq;
    if (vs->ReadMsg(reply, "d", appsurspacehpffreq)) {
        if (vs->InRange(vs->appsurspacehpffreqrange_, appsurspacehpffreq)) {
            if (vs->SetProperty("soundx-app-sur-spacehpf-freq", "d", appsurspacehpffreq)) {
                vs->EmitChange("AppSurSpacehpfFreq");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_appfrttbhdxspksizerange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->appfrttbhdxspksizerange_.min,
        "Max", "u", vs->appfrttbhdxspksizerange_.max);
}

int VirtualXSoundX::property_get_appfrttbhdxspksize(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t appfrttbhdxspksize_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-app-frt-tbhdx-spksize", m)) {
        if (vs->ReadMsg(m, "v", "u", appfrttbhdxspksize_uint32)) {
            vs->SaveToDB(kvs_appfrttbhdxspksize, static_cast<int>(appfrttbhdxspksize_uint32));
            success = true;
        }
    }
    if (!success) {
        int appfrttbhdxspksize_int;
        vs->LoadFromDB(kvs_appfrttbhdxspksize, appfrttbhdxspksize_int);
        appfrttbhdxspksize_uint32 = static_cast<uint32_t>(appfrttbhdxspksize_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", appfrttbhdxspksize_uint32);
}

int VirtualXSoundX::property_set_appfrttbhdxspksize(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t appfrttbhdxspksize;
    if (vs->ReadMsg(reply, "u", appfrttbhdxspksize)) {
        if (vs->InRange(vs->appfrttbhdxspksizerange_, appfrttbhdxspksize)) {
            if (vs->SetProperty("soundx-app-frt-tbhdx-spksize", "u", static_cast<int>(appfrttbhdxspksize))) {
                vs->EmitChange("AppFrtTbhdxSpkSize");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_appfrttbhdxgainrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->appfrttbhdxgainrange_.min,
        "Max", "d", vs->appfrttbhdxgainrange_.max);
}

int VirtualXSoundX::property_get_appfrttbhdxgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appfrttbhdxgain;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-app-frt-tbhdx-tgain", m)) {
        if (vs->ReadMsg(m, "v", "d", appfrttbhdxgain)) {
            vs->SaveToDB(kvs_appfrttbhdxgain, appfrttbhdxgain);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_appfrttbhdxgain, appfrttbhdxgain);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", appfrttbhdxgain);
}

int VirtualXSoundX::property_set_appfrttbhdxgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appfrttbhdxgain;
    if (vs->ReadMsg(reply, "d", appfrttbhdxgain)) {
        if (vs->InRange(vs->appfrttbhdxgainrange_, appfrttbhdxgain)) {
            if (vs->SetProperty("soundx-app-frt-tbhdx-tgain", "d", appfrttbhdxgain)) {
                vs->EmitChange("AppFrtTbhdxGain");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_appfrttbhdxhprrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->appfrttbhdxhprrange_.min,
        "Max", "d", vs->appfrttbhdxhprrange_.max);
}

int VirtualXSoundX::property_get_appfrttbhdxhpr(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appfrttbhdxhpr;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-app-frt-tbhdx-hpr", m)) {
        if (vs->ReadMsg(m, "v", "d", appfrttbhdxhpr)) {
            vs->SaveToDB(kvs_appfrttbhdxhpr, appfrttbhdxhpr);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_appfrttbhdxhpr, appfrttbhdxhpr);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", appfrttbhdxhpr);
}

int VirtualXSoundX::property_set_appfrttbhdxhpr(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appfrttbhdxhpr;
    if (vs->ReadMsg(reply, "d", appfrttbhdxhpr)) {
        if (vs->InRange(vs->appfrttbhdxhprrange_, appfrttbhdxhpr)) {
            if (vs->SetProperty("soundx-app-frt-tbhdx-hpr", "d", appfrttbhdxhpr)) {
                vs->EmitChange("AppFrtTbhdxHpr");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_appfrttbhdxextbassrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->appfrttbhdxextbassrange_.min,
        "Max", "d", vs->appfrttbhdxextbassrange_.max);
}

int VirtualXSoundX::property_get_appfrttbhdxextbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appfrttbhdxextbass;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-app-frt-tbhdx-extbass", m)) {
        if (vs->ReadMsg(m, "v", "d", appfrttbhdxextbass)) {
            vs->SaveToDB(kvs_appfrttbhdxextbass, appfrttbhdxextbass);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_appfrttbhdxextbass, appfrttbhdxextbass);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", appfrttbhdxextbass);
}

int VirtualXSoundX::property_set_appfrttbhdxextbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appfrttbhdxextbass;
    if (vs->ReadMsg(reply, "d", appfrttbhdxextbass)) {
        if (vs->InRange(vs->appfrttbhdxextbassrange_, appfrttbhdxextbass)) {
            if (vs->SetProperty("soundx-app-frt-tbhdx-extbass", "d", appfrttbhdxextbass)) {
                vs->EmitChange("AppFrtTbhdxExtBass");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_appctrtbhdxspksizerange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->appctrtbhdxspksizerange_.min,
        "Max", "u", vs->appctrtbhdxspksizerange_.max);
}

int VirtualXSoundX::property_get_appctrtbhdxspksize(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t appctrtbhdxspksize_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-app-ctr-tbhdx-spksize", m)) {
        if (vs->ReadMsg(m, "v", "u", appctrtbhdxspksize_uint32)) {
            vs->SaveToDB(kvs_appctrtbhdxspksize, static_cast<int>(appctrtbhdxspksize_uint32));
            success = true;
        }
    }
    if (!success) {
        int appctrtbhdxspksize_int;
        vs->LoadFromDB(kvs_appctrtbhdxspksize, appctrtbhdxspksize_int);
        appctrtbhdxspksize_uint32 = static_cast<uint32_t>(appctrtbhdxspksize_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", appctrtbhdxspksize_uint32);
}

int VirtualXSoundX::property_set_appctrtbhdxspksize(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t appctrtbhdxspksize;
    if (vs->ReadMsg(reply, "u", appctrtbhdxspksize)) {
        if (vs->InRange(vs->appctrtbhdxspksizerange_, appctrtbhdxspksize)) {
            if (vs->SetProperty("soundx-app-ctr-tbhdx-spksize", "u", static_cast<int>(appctrtbhdxspksize))) {
                vs->EmitChange("AppCtrTbhdxSpkSize");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_appctrtbhdxgainrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->appctrtbhdxgainrange_.min,
        "Max", "d", vs->appctrtbhdxgainrange_.max);
}

int VirtualXSoundX::property_get_appctrtbhdxgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appctrtbhdxgain;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-app-ctr-tbhdx-tgain", m)) {
        if (vs->ReadMsg(m, "v", "d", appctrtbhdxgain)) {
            vs->SaveToDB(kvs_appctrtbhdxgain, appctrtbhdxgain);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_appctrtbhdxgain, appctrtbhdxgain);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", appctrtbhdxgain);
}

int VirtualXSoundX::property_set_appctrtbhdxgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appctrtbhdxgain;
    if (vs->ReadMsg(reply, "d", appctrtbhdxgain)) {
        if (vs->InRange(vs->appctrtbhdxgainrange_, appctrtbhdxgain)) {
            if (vs->SetProperty("soundx-app-ctr-tbhdx-tgain", "d", appctrtbhdxgain)) {
                vs->EmitChange("AppCtrTbhdxGain");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_appctrtbhdxhprrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->appctrtbhdxhprrange_.min,
        "Max", "d", vs->appctrtbhdxhprrange_.max);
}

int VirtualXSoundX::property_get_appctrtbhdxhpr(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appctrtbhdxhpr;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-app-ctr-tbhdx-hpr", m)) {
        if (vs->ReadMsg(m, "v", "d", appctrtbhdxhpr)) {
            vs->SaveToDB(kvs_appctrtbhdxhpr, appctrtbhdxhpr);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_appctrtbhdxhpr, appctrtbhdxhpr);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", appctrtbhdxhpr);
}

int VirtualXSoundX::property_set_appctrtbhdxhpr(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appctrtbhdxhpr;
    if (vs->ReadMsg(reply, "d", appctrtbhdxhpr)) {
        if (vs->InRange(vs->appctrtbhdxhprrange_, appctrtbhdxhpr)) {
            if (vs->SetProperty("soundx-app-ctr-tbhdx-hpr", "d", appctrtbhdxhpr)) {
                vs->EmitChange("AppCtrTbhdxHpr");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_appctrtbhdxextbassrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->appctrtbhdxextbassrange_.min,
        "Max", "d", vs->appctrtbhdxextbassrange_.max);
}

int VirtualXSoundX::property_get_appctrtbhdxextbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appctrtbhdxextbass;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-app-ctr-tbhdx-extbass", m)) {
        if (vs->ReadMsg(m, "v", "d", appctrtbhdxextbass)) {
            vs->SaveToDB(kvs_appctrtbhdxextbass, appctrtbhdxextbass);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_appctrtbhdxextbass, appctrtbhdxextbass);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", appctrtbhdxextbass);
}

int VirtualXSoundX::property_set_appctrtbhdxextbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appctrtbhdxextbass;
    if (vs->ReadMsg(reply, "d", appctrtbhdxextbass)) {
        if (vs->InRange(vs->appctrtbhdxextbassrange_, appctrtbhdxextbass)) {
            if (vs->SetProperty("soundx-app-ctr-tbhdx-extbass", "d", appctrtbhdxextbass)) {
                vs->EmitChange("AppCtrTbhdxExtBass");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_appsurtbhdxspksizerange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->appsurtbhdxspksizerange_.min,
        "Max", "u", vs->appsurtbhdxspksizerange_.max);
}

int VirtualXSoundX::property_get_appsurtbhdxspksize(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t appsurtbhdxspksize_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-app-sur-tbhdx-spksize", m)) {
        if (vs->ReadMsg(m, "v", "u", appsurtbhdxspksize_uint32)) {
            vs->SaveToDB(kvs_appsurtbhdxspksize, static_cast<int>(appsurtbhdxspksize_uint32));
            success = true;
        }
    }
    if (!success) {
        int appsurtbhdxspksize_int;
        vs->LoadFromDB(kvs_appsurtbhdxspksize, appsurtbhdxspksize_int);
        appsurtbhdxspksize_uint32 = static_cast<uint32_t>(appsurtbhdxspksize_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", appsurtbhdxspksize_uint32);
}

int VirtualXSoundX::property_set_appsurtbhdxspksize(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t appsurtbhdxspksize;
    if (vs->ReadMsg(reply, "u", appsurtbhdxspksize)) {
        if (vs->InRange(vs->appsurtbhdxspksizerange_, appsurtbhdxspksize)) {
            if (vs->SetProperty("soundx-app-sur-tbhdx-spksize", "u", static_cast<int>(appsurtbhdxspksize))) {
                vs->EmitChange("AppSurTbhdxSpkSize");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_appsurtbhdxgainrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->appsurtbhdxgainrange_.min,
        "Max", "d", vs->appsurtbhdxgainrange_.max);
}

int VirtualXSoundX::property_get_appsurtbhdxgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appsurtbhdxgain;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-app-sur-tbhdx-tgain", m)) {
        if (vs->ReadMsg(m, "v", "d", appsurtbhdxgain)) {
            vs->SaveToDB(kvs_appsurtbhdxgain, appsurtbhdxgain);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_appsurtbhdxgain, appsurtbhdxgain);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", appsurtbhdxgain);
}

int VirtualXSoundX::property_set_appsurtbhdxgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appsurtbhdxgain;
    if (vs->ReadMsg(reply, "d", appsurtbhdxgain)) {
        if (vs->InRange(vs->appsurtbhdxgainrange_, appsurtbhdxgain)) {
            if (vs->SetProperty("soundx-app-sur-tbhdx-tgain", "d", appsurtbhdxgain)) {
                vs->EmitChange("AppSurTbhdxGain");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_appsurtbhdxhprrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->appsurtbhdxhprrange_.min,
        "Max", "d", vs->appsurtbhdxhprrange_.max);
}

int VirtualXSoundX::property_get_appsurtbhdxhpr(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appsurtbhdxhpr;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-app-sur-tbhdx-hpr", m)) {
        if (vs->ReadMsg(m, "v", "d", appsurtbhdxhpr)) {
            vs->SaveToDB(kvs_appsurtbhdxhpr, appsurtbhdxhpr);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_appsurtbhdxhpr, appsurtbhdxhpr);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", appsurtbhdxhpr);
}

int VirtualXSoundX::property_set_appsurtbhdxhpr(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appsurtbhdxhpr;
    if (vs->ReadMsg(reply, "d", appsurtbhdxhpr)) {
        if (vs->InRange(vs->appsurtbhdxhprrange_, appsurtbhdxhpr)) {
            if (vs->SetProperty("soundx-app-sur-tbhdx-hpr", "d", appsurtbhdxhpr)) {
                vs->EmitChange("AppSurTbhdxHpr");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_appsurtbhdxextbassrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->appsurtbhdxextbassrange_.min,
        "Max", "d", vs->appsurtbhdxextbassrange_.max);
}

int VirtualXSoundX::property_get_appsurtbhdxextbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appsurtbhdxextbass;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-app-sur-tbhdx-extbass", m)) {
        if (vs->ReadMsg(m, "v", "d", appsurtbhdxextbass)) {
            vs->SaveToDB(kvs_appsurtbhdxextbass, appsurtbhdxextbass);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_appsurtbhdxextbass, appsurtbhdxextbass);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", appsurtbhdxextbass);
}

int VirtualXSoundX::property_set_appsurtbhdxextbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appsurtbhdxextbass;
    if (vs->ReadMsg(reply, "d", appsurtbhdxextbass)) {
        if (vs->InRange(vs->appsurtbhdxextbassrange_, appsurtbhdxextbass)) {
            if (vs->SetProperty("soundx-app-sur-tbhdx-extbass", "d", appsurtbhdxextbass)) {
                vs->EmitChange("AppSurTbhdxExtBass");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_appsubtbhdxspksizerange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->appsubtbhdxspksizerange_.min,
        "Max", "u", vs->appsubtbhdxspksizerange_.max);
}

int VirtualXSoundX::property_get_appsubtbhdxspksize(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t appsubtbhdxspksize_uint32;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-app-sub-tbhdx-spksize", m)) {
        if (vs->ReadMsg(m, "v", "u", appsubtbhdxspksize_uint32)) {
            vs->SaveToDB(kvs_appsubtbhdxspksize, static_cast<int>(appsubtbhdxspksize_uint32));
            success = true;
        }
    }
    if (!success) {
        int appsubtbhdxspksize_int;
        vs->LoadFromDB(kvs_appsubtbhdxspksize, appsubtbhdxspksize_int);
        appsubtbhdxspksize_uint32 = static_cast<uint32_t>(appsubtbhdxspksize_int);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "u", appsubtbhdxspksize_uint32);
}

int VirtualXSoundX::property_set_appsubtbhdxspksize(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    uint32_t appsubtbhdxspksize;
    if (vs->ReadMsg(reply, "u", appsubtbhdxspksize)) {
        if (vs->InRange(vs->appsubtbhdxspksizerange_, appsubtbhdxspksize)) {
            if (vs->SetProperty("soundx-app-sub-tbhdx-spksize", "u", static_cast<int>(appsubtbhdxspksize))) {
                vs->EmitChange("AppSubTbhdxSpkSize");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_appsubtbhdxgainrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->appsubtbhdxgainrange_.min,
        "Max", "d", vs->appsubtbhdxgainrange_.max);
}

int VirtualXSoundX::property_get_appsubtbhdxgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appsubtbhdxgain;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-app-sub-tbhdx-tgain", m)) {
        if (vs->ReadMsg(m, "v", "d", appsubtbhdxgain)) {
            vs->SaveToDB(kvs_appsubtbhdxgain, appsubtbhdxgain);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_appsubtbhdxgain, appsubtbhdxgain);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", appsubtbhdxgain);
}

int VirtualXSoundX::property_set_appsubtbhdxgain(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appsubtbhdxgain;
    if (vs->ReadMsg(reply, "d", appsubtbhdxgain)) {
        if (vs->InRange(vs->appsubtbhdxgainrange_, appsubtbhdxgain)) {
            if (vs->SetProperty("soundx-app-sub-tbhdx-tgain", "d", appsubtbhdxgain)) {
                vs->EmitChange("AppSubTbhdxGain");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_appsubtbhdxhprrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->appsubtbhdxhprrange_.min,
        "Max", "d", vs->appsubtbhdxhprrange_.max);
}

int VirtualXSoundX::property_get_appsubtbhdxhpr(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appsubtbhdxhpr;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-app-sub-tbhdx-hpr", m)) {
        if (vs->ReadMsg(m, "v", "d", appsubtbhdxhpr)) {
            vs->SaveToDB(kvs_appsubtbhdxhpr, appsubtbhdxhpr);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_appsubtbhdxhpr, appsubtbhdxhpr);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", appsubtbhdxhpr);
}

int VirtualXSoundX::property_set_appsubtbhdxhpr(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appsubtbhdxhpr;
    if (vs->ReadMsg(reply, "d", appsubtbhdxhpr)) {
        if (vs->InRange(vs->appsubtbhdxhprrange_, appsubtbhdxhpr)) {
            if (vs->SetProperty("soundx-app-sub-tbhdx-hpr", "d", appsubtbhdxhpr)) {
                vs->EmitChange("AppSubTbhdxHpr");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}

int VirtualXSoundX::property_get_appsubtbhdxextbassrange(
    sd_bus *bus, const char *path, const char *interface, const char *property,
    sd_bus_message *reply, void *userdata, sd_bus_error *error) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->appsubtbhdxextbassrange_.min,
        "Max", "d", vs->appsubtbhdxextbassrange_.max);
}

int VirtualXSoundX::property_get_appsubtbhdxextbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appsubtbhdxextbass;
    bool success = false;
    sd_bus_message *m = nullptr;
    if (vs->GetProperty("soundx-app-sub-tbhdx-extbass", m)) {
        if (vs->ReadMsg(m, "v", "d", appsubtbhdxextbass)) {
            vs->SaveToDB(kvs_appsubtbhdxextbass, appsubtbhdxextbass);
            success = true;
        }
    }
    if (!success) {
        vs->LoadFromDB(kvs_appsubtbhdxextbass, appsubtbhdxextbass);
    }
    sd_bus_message_unref(m);
    return sd_bus_message_append(reply, "d", appsubtbhdxextbass);
}

int VirtualXSoundX::property_set_appsubtbhdxextbass(
    sd_bus *UNUSED(bus), const char *UNUSED(path), const char *UNUSED(interface),
    const char *UNUSED(property), sd_bus_message *reply, void *userdata,
    sd_bus_error *UNUSED(error)) {
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    double appsubtbhdxextbass;
    if (vs->ReadMsg(reply, "d", appsubtbhdxextbass)) {
        if (vs->InRange(vs->appsubtbhdxextbassrange_, appsubtbhdxextbass)) {
            if (vs->SetProperty("soundx-app-sub-tbhdx-extbass", "d", appsubtbhdxextbass)) {
                vs->EmitChange("AppSubTbhdxExtBass");
            }
        }
    }
    return sd_bus_reply_method_return(reply, NULL);
}
