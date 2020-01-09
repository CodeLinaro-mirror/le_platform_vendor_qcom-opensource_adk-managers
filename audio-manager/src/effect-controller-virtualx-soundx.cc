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
/*************************************************************
*  @file    effect-controller-virtualx-soundx.cc
*  @brief   brief description
*
*  DESCRIPTION
*    This code provide sdbus interface for audio-manager.
*    Audio-manager can call VirtualX SoundX dbus method/properties using
*    these wrappers.
***************************************************************/

#include <iostream>
#include <mutex>
#include <tuple>

#include "adk/log.h"
#include "effect-controller.h"  // SOUNDX HEADER FILE

const sd_bus_vtable VirtualXSoundX::virtualx_soundx_dbus_vtable_[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_WRITABLE_PROPERTY("Discard", "b",
        VirtualXSoundX::PropertyGetDiscard,
        VirtualXSoundX::PropertySetDiscard, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("HeightDiscard", "b",
        VirtualXSoundX::PropertyGetHeightDiscard,
        VirtualXSoundX::PropertySetHeightDiscard, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("InModeRange", "a{sv}",
        VirtualXSoundX::PropertyGetInModeRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("InMode", "u",
        VirtualXSoundX::PropertyGetInMode,
        VirtualXSoundX::PropertySetInMode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("OutModeRange", "a{sv}",
        VirtualXSoundX::PropertyGetOutModeRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("OutMode", "u",
        VirtualXSoundX::PropertyGetOutMode,
        VirtualXSoundX::PropertySetOutMode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("InGainRange", "a{sv}",
        VirtualXSoundX::PropertyGetInGainRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("InGain", "d",
        VirtualXSoundX::PropertyGetInGain,
        VirtualXSoundX::PropertySetInGain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("OutGainRange", "a{sv}",
        VirtualXSoundX::PropertyGetOutGainRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("OutGain", "d",
        VirtualXSoundX::PropertyGetOutGain,
        VirtualXSoundX::PropertySetOutGain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("DownMixCoEffRange", "a{sv}",
        VirtualXSoundX::PropertyGetDownMixCoEffRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("DownMixCoEff", "d",
        VirtualXSoundX::PropertyGetDownMixCoEff,
        VirtualXSoundX::PropertySetDownMixCoEff, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VirtualHeightEnable", "b",
        VirtualXSoundX::PropertyGetVirtualHeightEnable,
        VirtualXSoundX::PropertySetVirtualHeightEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VirtualHeightDecorrEnable", "b",
        VirtualXSoundX::PropertyGetVirtualHeightDecorrEnable,
        VirtualXSoundX::PropertySetVirtualHeightDecorrEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VirtualHeightElevfltEnable", "b",
        VirtualXSoundX::PropertyGetVirtualHeightElevfltEnable,
        VirtualXSoundX::PropertySetVirtualHeightElevfltEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VirtualHeightSurroundEnable", "b",
        VirtualXSoundX::PropertyGetVirtualHeightSurroundEnable,
        VirtualXSoundX::PropertySetVirtualHeightSurroundEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VirtualHeightToneAdjust", "b",
        VirtualXSoundX::PropertyGetVirtualHeightToneAdjust,
        VirtualXSoundX::PropertySetVirtualHeightToneAdjust, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("VirtualHeightUpmixEnable", "b",
        VirtualXSoundX::PropertyGetVirtualHeightUpmixEnable,
        VirtualXSoundX::PropertySetVirtualHeightUpmixEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("HeightUpmixDelayRange", "a{sv}",
        VirtualXSoundX::PropertyGetHeightUpmixDelayRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("HeightUpmixDelay", "u",
        VirtualXSoundX::PropertyGetHeightUpmixDelay,
        VirtualXSoundX::PropertySetHeightUpmixDelay, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("HeightUpmixHpbEnable", "b",
        VirtualXSoundX::PropertyGetHeightUpmixHpbEnable,
        VirtualXSoundX::PropertySetHeightUpmixHpbEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("HeightUpmixHpbPanRange", "a{sv}",
        VirtualXSoundX::PropertyGetHeightUpmixHpbPanRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("HeightUpmixHpbPan", "d",
        VirtualXSoundX::PropertyGetHeightUpmixHpbPan,
        VirtualXSoundX::PropertySetHeightUpmixHpbPan, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("HeightUpmixQclsCutGainRange", "a{sv}",
        VirtualXSoundX::PropertyGetHeightUpmixQclsCutGainRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("HeightUpmixQclsCutGain", "d",
        VirtualXSoundX::PropertyGetHeightUpmixQclsCutGain,
        VirtualXSoundX::PropertySetHeightUpmixQclsCutGain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("HeightUpmixQclsBoostGainRange", "a{sv}",
        VirtualXSoundX::PropertyGetHeightUpmixQclsBoostGainRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("HeightUpmixQclsBoostGain", "d",
        VirtualXSoundX::PropertyGetHeightUpmixQclsBoostGain,
        VirtualXSoundX::PropertySetHeightUpmixQclsBoostGain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizEnable", "b",
        VirtualXSoundX::PropertyGetTshd2HorizEnable,
        VirtualXSoundX::PropertySetTshd2HorizEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizCentFrntMixRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizCentFrntMixRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizCentFrntMix", "d",
        VirtualXSoundX::PropertyGetTshd2HorizCentFrntMix,
        VirtualXSoundX::PropertySetTshd2HorizCentFrntMix, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizSurEnable", "b",
        VirtualXSoundX::PropertyGetTshd2HorizSurEnable,
        VirtualXSoundX::PropertySetTshd2HorizSurEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizSurLevelRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizSurLevelRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizSurLevel", "d",
        VirtualXSoundX::PropertyGetTshd2HorizSurLevel,
        VirtualXSoundX::PropertySetTshd2HorizSurLevel, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizPercurSelEnable", "b",
        VirtualXSoundX::PropertyGetTshd2HorizPercurSelEnable,
        VirtualXSoundX::PropertySetTshd2HorizPercurSelEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizFtrTbhdxEnable", "b",
        VirtualXSoundX::PropertyGetTshd2HorizFtrTbhdxEnable,
        VirtualXSoundX::PropertySetTshd2HorizFtrTbhdxEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizFtrTbhdxProcMode", "b",
        VirtualXSoundX::PropertyGetTshd2HorizFtrTbhdxProcMode,
        VirtualXSoundX::PropertySetTshd2HorizFtrTbhdxProcMode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizFrtTbhdxSpkSzRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxSpkSzRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizFrtTbhdxSpkSz", "u",
        VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxSpkSz,
        VirtualXSoundX::PropertySetTshd2HorizFrtTbhdxSpkSz, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizFrtTbhdxDynmsRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxDynmsRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizFrtTbhdxDynms", "d",
        VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxDynms,
        VirtualXSoundX::PropertySetTshd2HorizFrtTbhdxDynms, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizFrtTbhdxHpEnable", "b",
        VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxHpEnable,
        VirtualXSoundX::PropertySetTshd2HorizFrtTbhdxHpEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizFrtTbhdxHpOrderRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxHpOrderRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizFrtTbhdxHpOrder", "u",
        VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxHpOrder,
        VirtualXSoundX::PropertySetTshd2HorizFrtTbhdxHpOrder, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizFrtTbhdxBassRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxBassRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizFrtTbhdxBass", "d",
        VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxBass,
        VirtualXSoundX::PropertySetTshd2HorizFrtTbhdxBass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizFrtTbhdxExtraBassRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxExtraBassRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizFrtTbhdxExtraBass", "d",
        VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxExtraBass,
        VirtualXSoundX::PropertySetTshd2HorizFrtTbhdxExtraBass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizCtrTbhdxEnable", "b",
        VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxEnable,
        VirtualXSoundX::PropertySetTshd2HorizCtrTbhdxEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizCtrTbhdxSpkSzRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxSpkSzRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizCtrTbhdxSpkSz", "u",
        VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxSpkSz,
        VirtualXSoundX::PropertySetTshd2HorizCtrTbhdxSpkSz, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizCtrTbhdxDynmsRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxDynmsRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizCtrTbhdxDynms", "d",
        VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxDynms,
        VirtualXSoundX::PropertySetTshd2HorizCtrTbhdxDynms, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizCtrTbhdxHpEnable", "b",
        VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxHpEnable,
        VirtualXSoundX::PropertySetTshd2HorizCtrTbhdxHpEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizCtrTbhdxHpOrderRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxHpOrderRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizCtrTbhdxHpOrder", "u",
        VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxHpOrder,
        VirtualXSoundX::PropertySetTshd2HorizCtrTbhdxHpOrder, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizCtrTbhdxBassRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxBassRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizCtrTbhdxBass", "d",
        VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxBass,
        VirtualXSoundX::PropertySetTshd2HorizCtrTbhdxBass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizCtrTbhdxExtraBassRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxExtraBassRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizCtrTbhdxExtraBass", "d",
        VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxExtraBass,
        VirtualXSoundX::PropertySetTshd2HorizCtrTbhdxExtraBass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizSurTbhdxEnable", "b",
        VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxEnable,
        VirtualXSoundX::PropertySetTshd2HorizSurTbhdxEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizSurTbhdxProcMode", "b",
        VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxProcMode,
        VirtualXSoundX::PropertySetTshd2HorizSurTbhdxProcMode, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizSurTbhdxSpkSzRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxSpkSzRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizSurTbhdxSpkSz", "u",
        VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxSpkSz,
        VirtualXSoundX::PropertySetTshd2HorizSurTbhdxSpkSz, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizSurTbhdxDynmsRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxDynmsRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizSurTbhdxDynms", "d",
        VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxDynms,
        VirtualXSoundX::PropertySetTshd2HorizSurTbhdxDynms, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizSurTbhdxHpEnable", "b",
        VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxHpEnable,
        VirtualXSoundX::PropertySetTshd2HorizSurTbhdxHpEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizSurTbhdxHpOrderRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxHpOrderRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizSurTbhdxHpOrder", "u",
        VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxHpOrder,
        VirtualXSoundX::PropertySetTshd2HorizSurTbhdxHpOrder, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizSurTbhdxBassRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxBassRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizSurTbhdxBass", "d",
        VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxBass,
        VirtualXSoundX::PropertySetTshd2HorizSurTbhdxBass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizSurTbhdxExtraBassRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxExtraBassRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizSurTbhdxExtraBass", "d",
        VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxExtraBass,
        VirtualXSoundX::PropertySetTshd2HorizSurTbhdxExtraBass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorixLfeTbhdxEnable", "b",
        VirtualXSoundX::PropertyGetTshd2HorixLfeTbhdxEnable,
        VirtualXSoundX::PropertySetTshd2HorixLfeTbhdxEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizLfeTbhdxSpkSzRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizLfeTbhdxSpkSzRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizLfeTbhdxSpkSz", "u",
        VirtualXSoundX::PropertyGetTshd2HorizLfeTbhdxSpkSz,
        VirtualXSoundX::PropertySetTshd2HorizLfeTbhdxSpkSz, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizLfeTbhdxBassRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizLfeTbhdxBassRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizLfeTbhdxBass", "d",
        VirtualXSoundX::PropertyGetTshd2HorizLfeTbhdxBass,
        VirtualXSoundX::PropertySetTshd2HorizLfeTbhdxBass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizLfeTbhdxGainRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizLfeTbhdxGainRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizLfeTbhdxGain", "d",
        VirtualXSoundX::PropertyGetTshd2HorizLfeTbhdxGain,
        VirtualXSoundX::PropertySetTshd2HorizLfeTbhdxGain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizFrtDefEnable", "b",
        VirtualXSoundX::PropertyGetTshd2HorizFrtDefEnable,
        VirtualXSoundX::PropertySetTshd2HorizFrtDefEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizFrtDefRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizFrtDefRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizFrtDef", "d",
        VirtualXSoundX::PropertyGetTshd2HorizFrtDef,
        VirtualXSoundX::PropertySetTshd2HorizFrtDef, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizSurDefEnable", "b",
        VirtualXSoundX::PropertyGetTshd2HorizSurDefEnable,
        VirtualXSoundX::PropertySetTshd2HorizSurDefEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizSurDefRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizSurDefRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizSurDef", "d",
        VirtualXSoundX::PropertyGetTshd2HorizSurDef,
        VirtualXSoundX::PropertySetTshd2HorizSurDef, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizCtrDefEnable", "b",
        VirtualXSoundX::PropertyGetTshd2HorizCtrDefEnable,
        VirtualXSoundX::PropertySetTshd2HorizCtrDefEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizCtrDefRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizCtrDefRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizCtrDef", "d",
        VirtualXSoundX::PropertyGetTshd2HorizCtrDef,
        VirtualXSoundX::PropertySetTshd2HorizCtrDef, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizDialogCEnable", "b",
        VirtualXSoundX::PropertyGetTshd2HorizDialogCEnable,
        VirtualXSoundX::PropertySetTshd2HorizDialogCEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizDialogCRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizDialogCRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizDialogC", "d",
        VirtualXSoundX::PropertyGetTshd2HorizDialogC,
        VirtualXSoundX::PropertySetTshd2HorizDialogC, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizFrtShpfEnable", "b",
        VirtualXSoundX::PropertyGetTshd2HorizFrtShpfEnable,
        VirtualXSoundX::PropertySetTshd2HorizFrtShpfEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizFrtShpfFreqRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizFrtShpfFreqRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizFrtShpfFreq", "u",
        VirtualXSoundX::PropertyGetTshd2HorizFrtShpfFreq,
        VirtualXSoundX::PropertySetTshd2HorizFrtShpfFreq, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizSurShpfEnable", "b",
        VirtualXSoundX::PropertyGetTshd2HorizSurShpfEnable,
        VirtualXSoundX::PropertySetTshd2HorizSurShpfEnable, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Tshd2HorizSurShpfFreqRange", "a{sv}",
        VirtualXSoundX::PropertyGetTshd2HorizSurShpfFreqRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("Tshd2HorizSurShpfFreq", "u",
        VirtualXSoundX::PropertyGetTshd2HorizSurShpfFreq,
        VirtualXSoundX::PropertySetTshd2HorizSurShpfFreq, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppFrtSpacehpfFreqRange", "a{sv}",
        VirtualXSoundX::PropertyGetAppFrtSpacehpfFreqRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AppFrtSpacehpfFreq", "d",
        VirtualXSoundX::PropertyGetAppFrtSpacehpfFreq,
        VirtualXSoundX::PropertySetAppFrtSpacehpfFreq, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppSurSpacehpfFreqRange", "a{sv}",
        VirtualXSoundX::PropertyGetAppSurSpacehpfFreqRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AppSurSpacehpfFreq", "d",
        VirtualXSoundX::PropertyGetAppSurSpacehpfFreq,
        VirtualXSoundX::PropertySetAppSurSpacehpfFreq, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppFrtTbhdxSpkSizeRange", "a{sv}",
        VirtualXSoundX::PropertyGetAppFrtTbhdxSpkSizeRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AppFrtTbhdxSpkSize", "u",
        VirtualXSoundX::PropertyGetAppFrtTbhdxSpkSize,
        VirtualXSoundX::PropertySetAppFrtTbhdxSpkSize, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppFrtTbhdxGainRange", "a{sv}",
        VirtualXSoundX::PropertyGetAppFrtTbhdxGainRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AppFrtTbhdxGain", "d",
        VirtualXSoundX::PropertyGetAppFrtTbhdxGain,
        VirtualXSoundX::PropertySetAppFrtTbhdxGain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppFrtTbhdxHprRange", "a{sv}",
        VirtualXSoundX::PropertyGetAppFrtTbhdxHprRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AppFrtTbhdxHpr", "d",
        VirtualXSoundX::PropertyGetAppFrtTbhdxHpr,
        VirtualXSoundX::PropertySetAppFrtTbhdxHpr, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppFrtTbhdxExtBassRange", "a{sv}",
        VirtualXSoundX::PropertyGetAppFrtTbhdxExtBassRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AppFrtTbhdxExtBass", "d",
        VirtualXSoundX::PropertyGetAppFrtTbhdxExtBass,
        VirtualXSoundX::PropertySetAppFrtTbhdxExtBass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppCtrTbhdxSpkSizeRange", "a{sv}",
        VirtualXSoundX::PropertyGetAppCtrTbhdxSpkSizeRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AppCtrTbhdxSpkSize", "u",
        VirtualXSoundX::PropertyGetAppCtrTbhdxSpkSize,
        VirtualXSoundX::PropertySetAppCtrTbhdxSpkSize, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppCtrTbhdxGainRange", "a{sv}",
        VirtualXSoundX::PropertyGetAppCtrTbhdxGainRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AppCtrTbhdxGain", "d",
        VirtualXSoundX::PropertyGetAppCtrTbhdxGain,
        VirtualXSoundX::PropertySetAppCtrTbhdxGain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppCtrTbhdxHprRange", "a{sv}",
        VirtualXSoundX::PropertyGetAppCtrTbhdxHprRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AppCtrTbhdxHpr", "d",
        VirtualXSoundX::PropertyGetAppCtrTbhdxHpr,
        VirtualXSoundX::PropertySetAppCtrTbhdxHpr, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppCtrTbhdxExtBassRange", "a{sv}",
        VirtualXSoundX::PropertyGetAppCtrTbhdxExtBassRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AppCtrTbhdxExtBass", "d",
        VirtualXSoundX::PropertyGetAppCtrTbhdxExtBass,
        VirtualXSoundX::PropertySetAppCtrTbhdxExtBass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppSurTbhdxSpkSizeRange", "a{sv}",
        VirtualXSoundX::PropertyGetAppSurTbhdxSpkSizeRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AppSurTbhdxSpkSize", "u",
        VirtualXSoundX::PropertyGetAppSurTbhdxSpkSize,
        VirtualXSoundX::PropertySetAppSurTbhdxSpkSize, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppSurTbhdxGainRange", "a{sv}",
        VirtualXSoundX::PropertyGetAppSurTbhdxGainRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AppSurTbhdxGain", "d",
        VirtualXSoundX::PropertyGetAppSurTbhdxGain,
        VirtualXSoundX::PropertySetAppSurTbhdxGain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppSurTbhdxHprRange", "a{sv}",
        VirtualXSoundX::PropertyGetAppSurTbhdxHprRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AppSurTbhdxHpr", "d",
        VirtualXSoundX::PropertyGetAppSurTbhdxHpr,
        VirtualXSoundX::PropertySetAppSurTbhdxHpr, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppSurTbhdxExtBassRange", "a{sv}",
        VirtualXSoundX::PropertyGetAppSurTbhdxExtBassRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AppSurTbhdxExtBass", "d",
        VirtualXSoundX::PropertyGetAppSurTbhdxExtBass,
        VirtualXSoundX::PropertySetAppSurTbhdxExtBass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppSubTbhdxSpkSizeRange", "a{sv}",
        VirtualXSoundX::PropertyGetAppSubTbhdxSpkSizeRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AppSubTbhdxSpkSize", "u",
        VirtualXSoundX::PropertyGetAppSubTbhdxSpkSize,
        VirtualXSoundX::PropertySetAppSubTbhdxSpkSize, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppSubTbhdxGainRange", "a{sv}",
        VirtualXSoundX::PropertyGetAppSubTbhdxGainRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AppSubTbhdxGain", "d",
        VirtualXSoundX::PropertyGetAppSubTbhdxGain,
        VirtualXSoundX::PropertySetAppSubTbhdxGain, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppSubTbhdxHprRange", "a{sv}",
        VirtualXSoundX::PropertyGetAppSubTbhdxHprRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AppSubTbhdxHpr", "d",
        VirtualXSoundX::PropertyGetAppSubTbhdxHpr,
        VirtualXSoundX::PropertySetAppSubTbhdxHpr, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("AppSubTbhdxExtBassRange", "a{sv}",
        VirtualXSoundX::PropertyGetAppSubTbhdxExtBassRange, 0,
        SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_WRITABLE_PROPERTY("AppSubTbhdxExtBass", "d",
        VirtualXSoundX::PropertyGetAppSubTbhdxExtBass,
        VirtualXSoundX::PropertySetAppSubTbhdxExtBass, 0,
        SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_VTABLE_END};

void VirtualXSoundX::EmitChange(const char property_name[], int &r) {
    if (effect_controller_->GetDbusConn()) {
        r = sd_bus_emit_properties_changed(effect_controller_->GetDbusConn(),
            kVirtualXSoundXDbusObjPath,
            kVirtualXSoundXDbusIfName, property_name,
            NULL);
        if (r < 0) {
            ADK_LOG_ERROR("VirtualXSoundX::%s, Failed to emit for property %s, error %d - %s",
                __func__, property_name, r, strerror(-r));
        }
    }
}

/** VirtualXSoundX Constructor*/
VirtualXSoundX::VirtualXSoundX(EffectsController *effect_controller)
    : effect_controller_{effect_controller} {
    ADK_LOG_DEBUG("%s", __func__);

    // Set default values for all dbus properties
    discard_ = 0;
    height_discard_ = 0;
    in_mode_range_.min = 0;
    in_mode_range_.max = 5;
    in_mode_ = 5;
    out_mode_range_.min = 0;
    out_mode_range_.max = 4;
    out_mode_ = 0;
    in_gain_range_.min = 0.00390625;
    in_gain_range_.max = 4;
    in_gain_ = 0.5;
    out_gain_range_.min = 0.0625;
    out_gain_range_.max = 4;
    out_gain_ = 1;
    down_mix_co_eff_range_.min = 0.0625;
    down_mix_co_eff_range_.max = 2;
    down_mix_co_eff_ = 1.414;
    virtual_height_enable_ = 1;
    virtual_height_decorr_enable_ = 1;
    virtual_height_elevflt_enable_ = 1;
    virtual_height_surround_enable_ = 1;
    virtual_height_tone_adjust_ = 0;
    virtual_height_upmix_enable_ = 1;
    height_upmix_delay_range_.min = 0;
    height_upmix_delay_range_.max = 1024;
    height_upmix_delay_ = 500;
    height_upmix_hpb_enable_ = 1;
    height_upmix_hpb_pan_range_.min = 0;
    height_upmix_hpb_pan_range_.max = 1;
    height_upmix_hpb_pan_ = 0.5;
    height_upmix_qcls_cut_gain_range_.min = 0;
    height_upmix_qcls_cut_gain_range_.max = 1;
    height_upmix_qcls_cut_gain_ = 0.1995262;
    height_upmix_qcls_boost_gain_range_.min = 1;
    height_upmix_qcls_boost_gain_range_.max = 4;
    height_upmix_qcls_boost_gain_ = 1.412538;
    tshd2_horiz_enable_ = 1;
    tshd2_horiz_cent_frnt_mix_range_.min = 0;
    tshd2_horiz_cent_frnt_mix_range_.max = 1;
    tshd2_horiz_cent_frnt_mix_ = 0.71;
    tshd2_horiz_sur_enable_ = 1;
    tshd2_horiz_sur_level_range_.min = 0;
    tshd2_horiz_sur_level_range_.max = 1;
    tshd2_horiz_sur_level_ = 0.8;
    tshd2_horiz_percur_sel_enable_ = 1;
    tshd2_horiz_ftr_tbhdx_enable_ = 0;
    tshd2_horiz_ftr_tbhdx_proc_mode_ = 1;
    tshd2_horiz_frt_tbhdx_spk_sz_range_.min = 0;
    tshd2_horiz_frt_tbhdx_spk_sz_range_.max = 12;
    tshd2_horiz_frt_tbhdx_spk_sz_ = 2;
    tshd2_horiz_frt_tbhdx_dynms_range_.min = 0;
    tshd2_horiz_frt_tbhdx_dynms_range_.max = 1;
    tshd2_horiz_frt_tbhdx_dynms_ = 0.3;
    tshd2_horiz_frt_tbhdx_hp_enable_ = 1;
    tshd2_horiz_frt_tbhdx_hp_order_range_.min = 1;
    tshd2_horiz_frt_tbhdx_hp_order_range_.max = 8;
    tshd2_horiz_frt_tbhdx_hp_order_ = 4;
    tshd2_horiz_frt_tbhdx_bass_range_.min = 0.001;
    tshd2_horiz_frt_tbhdx_bass_range_.max = 1;
    tshd2_horiz_frt_tbhdx_bass_ = 0.3335214;
    tshd2_horiz_frt_tbhdx_extra_bass_range_.min = 0;
    tshd2_horiz_frt_tbhdx_extra_bass_range_.max = 1;
    tshd2_horiz_frt_tbhdx_extra_bass_ = 0.8;
    tshd2_horiz_ctr_tbhdx_enable_ = 0;
    tshd2_horiz_ctr_tbhdx_spk_sz_range_.min = 0;
    tshd2_horiz_ctr_tbhdx_spk_sz_range_.max = 12;
    tshd2_horiz_ctr_tbhdx_spk_sz_ = 2;
    tshd2_horiz_ctr_tbhdx_dynms_range_.min = 0;
    tshd2_horiz_ctr_tbhdx_dynms_range_.max = 1;
    tshd2_horiz_ctr_tbhdx_dynms_ = 0.3;
    tshd2_horiz_ctr_tbhdx_hp_enable_ = 1;
    tshd2_horiz_ctr_tbhdx_hp_order_range_.min = 1;
    tshd2_horiz_ctr_tbhdx_hp_order_range_.max = 8;
    tshd2_horiz_ctr_tbhdx_hp_order_ = 4;
    tshd2_horiz_ctr_tbhdx_bass_range_.min = 0.001;
    tshd2_horiz_ctr_tbhdx_bass_range_.max = 1;
    tshd2_horiz_ctr_tbhdx_bass_ = 0.3335;
    tshd2_horiz_ctr_tbhdx_extra_bass_range_.min = 0;
    tshd2_horiz_ctr_tbhdx_extra_bass_range_.max = 1;
    tshd2_horiz_ctr_tbhdx_extra_bass_ = 0.8;
    tshd2_horiz_sur_tbhdx_enable_ = 0;
    tshd2_horiz_sur_tbhdx_proc_mode_ = 1;
    tshd2_horiz_sur_tbhdx_spk_sz_range_.min = 0;
    tshd2_horiz_sur_tbhdx_spk_sz_range_.max = 12;
    tshd2_horiz_sur_tbhdx_spk_sz_ = 2;
    tshd2_horiz_sur_tbhdx_dynms_range_.min = 0;
    tshd2_horiz_sur_tbhdx_dynms_range_.max = 1;
    tshd2_horiz_sur_tbhdx_dynms_ = 0.3;
    tshd2_horiz_sur_tbhdx_hp_enable_ = 1;
    tshd2_horiz_sur_tbhdx_hp_order_range_.min = 1;
    tshd2_horiz_sur_tbhdx_hp_order_range_.max = 8;
    tshd2_horiz_sur_tbhdx_hp_order_ = 4;
    tshd2_horiz_sur_tbhdx_bass_range_.min = 0.001;
    tshd2_horiz_sur_tbhdx_bass_range_.max = 1;
    tshd2_horiz_sur_tbhdx_bass_ = 0.3335;
    tshd2_horiz_sur_tbhdx_extra_bass_range_.min = 0;
    tshd2_horiz_sur_tbhdx_extra_bass_range_.max = 1;
    tshd2_horiz_sur_tbhdx_extra_bass_ = 0.8;
    tshd2_horix_lfe_tbhdx_enable_ = 0;
    tshd2_horiz_lfe_tbhdx_spk_sz_range_.min = 0;
    tshd2_horiz_lfe_tbhdx_spk_sz_range_.max = 12;
    tshd2_horiz_lfe_tbhdx_spk_sz_ = 1;
    tshd2_horiz_lfe_tbhdx_bass_range_.min = 0.001;
    tshd2_horiz_lfe_tbhdx_bass_range_.max = 1;
    tshd2_horiz_lfe_tbhdx_bass_ = 0.3335;
    tshd2_horiz_lfe_tbhdx_gain_range_.min = 0.25;
    tshd2_horiz_lfe_tbhdx_gain_range_.max = 4;
    tshd2_horiz_lfe_tbhdx_gain_ = 1;
    tshd2_horiz_frt_def_enable_ = 0;
    tshd2_horiz_frt_def_range_.min = 0;
    tshd2_horiz_frt_def_range_.max = 1;
    tshd2_horiz_frt_def_ = 0;
    tshd2_horiz_sur_def_enable_ = 0;
    tshd2_horiz_sur_def_range_.min = 0;
    tshd2_horiz_sur_def_range_.max = 1;
    tshd2_horiz_sur_def_ = 0;
    tshd2_horiz_ctr_def_enable_ = 0;
    tshd2_horiz_ctr_def_range_.min = 0;
    tshd2_horiz_ctr_def_range_.max = 1;
    tshd2_horiz_ctr_def_ = 0;
    tshd2_horiz_dialog_cenable_ = 0;
    tshd2_horiz_dialog_crange_.min = 0;
    tshd2_horiz_dialog_crange_.max = 1;
    tshd2_horiz_dialog_c_ = 0.3;
    tshd2_horiz_frt_shpf_enable_ = 0;
    tshd2_horiz_frt_shpf_freq_range_.min = 0;
    tshd2_horiz_frt_shpf_freq_range_.max = 10;
    tshd2_horiz_frt_shpf_freq_ = 2;
    tshd2_horiz_sur_shpf_enable_ = 0;
    tshd2_horiz_sur_shpf_freq_range_.min = 0;
    tshd2_horiz_sur_shpf_freq_range_.max = 10;
    tshd2_horiz_sur_shpf_freq_ = 2;
    app_frt_spacehpf_freq_range_.min = 80;
    app_frt_spacehpf_freq_range_.max = 1200;
    app_frt_spacehpf_freq_ = 120;
    app_sur_spacehpf_freq_range_.min = 80;
    app_sur_spacehpf_freq_range_.max = 1200;
    app_sur_spacehpf_freq_ = 120;
    app_frt_tbhdx_spk_size_range_.min = 40;
    app_frt_tbhdx_spk_size_range_.max = 600;
    app_frt_tbhdx_spk_size_ = 80;
    app_frt_tbhdx_gain_range_.min = 0.001;
    app_frt_tbhdx_gain_range_.max = 1;
    app_frt_tbhdx_gain_ = 0.333521;
    app_frt_tbhdx_hpr_range_.min = 0;
    app_frt_tbhdx_hpr_range_.max = 1;
    app_frt_tbhdx_hpr_ = 0.5;
    app_frt_tbhdx_ext_bass_range_.min = 0;
    app_frt_tbhdx_ext_bass_range_.max = 1;
    app_frt_tbhdx_ext_bass_ = 0.8;
    app_ctr_tbhdx_spk_size_range_.min = 40;
    app_ctr_tbhdx_spk_size_range_.max = 600;
    app_ctr_tbhdx_spk_size_ = 80;
    app_ctr_tbhdx_gain_range_.min = 0.001;
    app_ctr_tbhdx_gain_range_.max = 1;
    app_ctr_tbhdx_gain_ = 0.333521;
    app_ctr_tbhdx_hpr_range_.min = 0;
    app_ctr_tbhdx_hpr_range_.max = 1;
    app_ctr_tbhdx_hpr_ = 0.5;
    app_ctr_tbhdx_ext_bass_range_.min = 0;
    app_ctr_tbhdx_ext_bass_range_.max = 1;
    app_ctr_tbhdx_ext_bass_ = 0.8;
    app_sur_tbhdx_spk_size_range_.min = 40;
    app_sur_tbhdx_spk_size_range_.max = 600;
    app_sur_tbhdx_spk_size_ = 80;
    app_sur_tbhdx_gain_range_.min = 0.001;
    app_sur_tbhdx_gain_range_.max = 1;
    app_sur_tbhdx_gain_ = 0.333521;
    app_sur_tbhdx_hpr_range_.min = 0;
    app_sur_tbhdx_hpr_range_.max = 1;
    app_sur_tbhdx_hpr_ = 0.5;
    app_sur_tbhdx_ext_bass_range_.min = 0;
    app_sur_tbhdx_ext_bass_range_.max = 1;
    app_sur_tbhdx_ext_bass_ = 0.8;
    app_sub_tbhdx_spk_size_range_.min = 40;
    app_sub_tbhdx_spk_size_range_.max = 600;
    app_sub_tbhdx_spk_size_ = 80;
    app_sub_tbhdx_gain_range_.min = 0.001;
    app_sub_tbhdx_gain_range_.max = 1;
    app_sub_tbhdx_gain_ = 0.333521;
    app_sub_tbhdx_hpr_range_.min = 0;
    app_sub_tbhdx_hpr_range_.max = 1;
    app_sub_tbhdx_hpr_ = 0.5;
    app_sub_tbhdx_ext_bass_range_.min = 0;
    app_sub_tbhdx_ext_bass_range_.max = 1;
    app_sub_tbhdx_ext_bass_ = 0.8;
}

int VirtualXSoundX::Init() {
    ADK_LOG_DEBUG("Line %d %s", __LINE__, __func__);
    // registering vtable with bus
    int r = 0;

    if (effect_controller_->GetDbusConn()) {
        r = sd_bus_add_object_vtable(effect_controller_->GetDbusConn(), NULL,
            kVirtualXSoundXDbusObjPath,  // object path
            kVirtualXSoundXDbusIfName,   // interface name
            virtualx_soundx_dbus_vtable_, this);

        if (r < 0) {
            ADK_LOG_ERROR("Line %d VirtualXSoundX::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("VTable creation failed\n ");
            return r;
        }
        ADK_LOG_DEBUG("VirtualXSoundX::%s VTable creation success \n", __func__);
        InitPropertiesFromDB();
        r = sd_bus_emit_object_added(effect_controller_->GetDbusConn(), kVirtualXSoundXDbusObjPath);
        if (r < 0) {
            ADK_LOG_ERROR("Line %d VirtualXSoundX::%s ", __LINE__, __func__);
            ADK_LOG_ERROR("Object added emission failed\n ");
        }
    }
    return r;
}

void VirtualXSoundX::InitPropertiesFromDB() {
    int value_int;
    double value_double;
    bool value_bool;
    uint32_t value_uint32;

    if (effect_controller_->LoadFromDB(kVsDiscard, value_bool)) {
        discard_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsHeightDiscard, value_bool)) {
        height_discard_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsInMode, value_int)) {
        if (effect_controller_->InRange(in_mode_range_, value_int) == 0) {
            in_mode_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVsOutMode, value_int)) {
        if (effect_controller_->InRange(out_mode_range_, value_int) == 0) {
            out_mode_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVsInGain, value_double)) {
        if (effect_controller_->InRange(in_gain_range_, value_double) == 0) {
            in_gain_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsOutGain, value_double)) {
        if (effect_controller_->InRange(out_gain_range_, value_double) == 0) {
            out_gain_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsDownMixCoEff, value_double)) {
        if (effect_controller_->InRange(down_mix_co_eff_range_, value_double) == 0) {
            down_mix_co_eff_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsVirtualHeightEnable, value_bool)) {
        virtual_height_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsVirtualHeightDecorrEnable, value_bool)) {
        virtual_height_decorr_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsVirtualHeightElevfltEnable, value_bool)) {
        virtual_height_elevflt_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsVirtualHeightSurroundEnable, value_bool)) {
        virtual_height_surround_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsVirtualHeightToneAdjust, value_bool)) {
        virtual_height_tone_adjust_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsVirtualHeightUpmixEnable, value_bool)) {
        virtual_height_upmix_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsHeightUpmixDelay, value_int)) {
        if (effect_controller_->InRange(height_upmix_delay_range_, value_int) == 0) {
            height_upmix_delay_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVsHeightUpmixHpbEnable, value_bool)) {
        height_upmix_hpb_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsHeightUpmixHpbPan, value_double)) {
        if (effect_controller_->InRange(height_upmix_hpb_pan_range_, value_double) == 0) {
            height_upmix_hpb_pan_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsHeightUpmixQclsCutGain, value_double)) {
        if (effect_controller_->InRange(height_upmix_qcls_cut_gain_range_, value_double) == 0) {
            height_upmix_qcls_cut_gain_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsHeightUpmixQclsBoostGain, value_double)) {
        if (effect_controller_->InRange(height_upmix_qcls_boost_gain_range_, value_double) == 0) {
            height_upmix_qcls_boost_gain_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizEnable, value_bool)) {
        tshd2_horiz_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizCentFrntMix, value_double)) {
        if (effect_controller_->InRange(tshd2_horiz_cent_frnt_mix_range_, value_double) == 0) {
            tshd2_horiz_cent_frnt_mix_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizSurEnable, value_bool)) {
        tshd2_horiz_sur_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizSurLevel, value_double)) {
        if (effect_controller_->InRange(tshd2_horiz_sur_level_range_, value_double) == 0) {
            tshd2_horiz_sur_level_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizPercurSelEnable, value_bool)) {
        tshd2_horiz_percur_sel_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizFtrTbhdxEnable, value_bool)) {
        tshd2_horiz_ftr_tbhdx_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizFtrTbhdxProcMode, value_bool)) {
        tshd2_horiz_ftr_tbhdx_proc_mode_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizFrtTbhdxSpkSz, value_int)) {
        if (effect_controller_->InRange(tshd2_horiz_frt_tbhdx_spk_sz_range_, value_int) == 0) {
            tshd2_horiz_frt_tbhdx_spk_sz_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizFrtTbhdxDynms, value_double)) {
        if (effect_controller_->InRange(tshd2_horiz_frt_tbhdx_dynms_range_, value_double) == 0) {
            tshd2_horiz_frt_tbhdx_dynms_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizFrtTbhdxHpEnable, value_bool)) {
        tshd2_horiz_frt_tbhdx_hp_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizFrtTbhdxHpOrder, value_int)) {
        if (effect_controller_->InRange(tshd2_horiz_frt_tbhdx_hp_order_range_, value_int) == 0) {
            tshd2_horiz_frt_tbhdx_hp_order_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizFrtTbhdxBass, value_double)) {
        if (effect_controller_->InRange(tshd2_horiz_frt_tbhdx_bass_range_, value_double) == 0) {
            tshd2_horiz_frt_tbhdx_bass_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizFrtTbhdxExtraBass, value_double)) {
        if (effect_controller_->InRange(tshd2_horiz_frt_tbhdx_extra_bass_range_, value_double) == 0) {
            tshd2_horiz_frt_tbhdx_extra_bass_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizCtrTbhdxEnable, value_bool)) {
        tshd2_horiz_ctr_tbhdx_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizCtrTbhdxSpkSz, value_int)) {
        if (effect_controller_->InRange(tshd2_horiz_ctr_tbhdx_spk_sz_range_, value_int) == 0) {
            tshd2_horiz_ctr_tbhdx_spk_sz_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizCtrTbhdxDynms, value_double)) {
        if (effect_controller_->InRange(tshd2_horiz_ctr_tbhdx_dynms_range_, value_double) == 0) {
            tshd2_horiz_ctr_tbhdx_dynms_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizCtrTbhdxHpEnable, value_bool)) {
        tshd2_horiz_ctr_tbhdx_hp_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizCtrTbhdxHpOrder, value_int)) {
        if (effect_controller_->InRange(tshd2_horiz_ctr_tbhdx_hp_order_range_, value_int) == 0) {
            tshd2_horiz_ctr_tbhdx_hp_order_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizCtrTbhdxBass, value_double)) {
        if (effect_controller_->InRange(tshd2_horiz_ctr_tbhdx_bass_range_, value_double) == 0) {
            tshd2_horiz_ctr_tbhdx_bass_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizCtrTbhdxExtraBass, value_double)) {
        if (effect_controller_->InRange(tshd2_horiz_ctr_tbhdx_extra_bass_range_, value_double) == 0) {
            tshd2_horiz_ctr_tbhdx_extra_bass_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizSurTbhdxEnable, value_bool)) {
        tshd2_horiz_sur_tbhdx_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizSurTbhdxProcMode, value_bool)) {
        tshd2_horiz_sur_tbhdx_proc_mode_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizSurTbhdxSpkSz, value_int)) {
        if (effect_controller_->InRange(tshd2_horiz_sur_tbhdx_spk_sz_range_, value_int) == 0) {
            tshd2_horiz_sur_tbhdx_spk_sz_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizSurTbhdxDynms, value_double)) {
        if (effect_controller_->InRange(tshd2_horiz_sur_tbhdx_dynms_range_, value_double) == 0) {
            tshd2_horiz_sur_tbhdx_dynms_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizSurTbhdxHpEnable, value_bool)) {
        tshd2_horiz_sur_tbhdx_hp_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizSurTbhdxHpOrder, value_int)) {
        if (effect_controller_->InRange(tshd2_horiz_sur_tbhdx_hp_order_range_, value_int) == 0) {
            tshd2_horiz_sur_tbhdx_hp_order_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizSurTbhdxBass, value_double)) {
        if (effect_controller_->InRange(tshd2_horiz_sur_tbhdx_bass_range_, value_double) == 0) {
            tshd2_horiz_sur_tbhdx_bass_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizSurTbhdxExtraBass, value_double)) {
        if (effect_controller_->InRange(tshd2_horiz_sur_tbhdx_extra_bass_range_, value_double) == 0) {
            tshd2_horiz_sur_tbhdx_extra_bass_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorixLfeTbhdxEnable, value_bool)) {
        tshd2_horix_lfe_tbhdx_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizLfeTbhdxSpkSz, value_int)) {
        if (effect_controller_->InRange(tshd2_horiz_lfe_tbhdx_spk_sz_range_, value_int) == 0) {
            tshd2_horiz_lfe_tbhdx_spk_sz_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizLfeTbhdxBass, value_double)) {
        if (effect_controller_->InRange(tshd2_horiz_lfe_tbhdx_bass_range_, value_double) == 0) {
            tshd2_horiz_lfe_tbhdx_bass_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizLfeTbhdxGain, value_double)) {
        if (effect_controller_->InRange(tshd2_horiz_lfe_tbhdx_gain_range_, value_double) == 0) {
            tshd2_horiz_lfe_tbhdx_gain_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizFrtDefEnable, value_bool)) {
        tshd2_horiz_frt_def_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizFrtDef, value_double)) {
        if (effect_controller_->InRange(tshd2_horiz_frt_def_range_, value_double) == 0) {
            tshd2_horiz_frt_def_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizSurDefEnable, value_bool)) {
        tshd2_horiz_sur_def_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizSurDef, value_double)) {
        if (effect_controller_->InRange(tshd2_horiz_sur_def_range_, value_double) == 0) {
            tshd2_horiz_sur_def_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizCtrDefEnable, value_bool)) {
        tshd2_horiz_ctr_def_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizCtrDef, value_double)) {
        if (effect_controller_->InRange(tshd2_horiz_ctr_def_range_, value_double) == 0) {
            tshd2_horiz_ctr_def_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizDialogCEnable, value_bool)) {
        tshd2_horiz_dialog_cenable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizDialogC, value_double)) {
        if (effect_controller_->InRange(tshd2_horiz_dialog_crange_, value_double) == 0) {
            tshd2_horiz_dialog_c_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizFrtShpfEnable, value_bool)) {
        tshd2_horiz_frt_shpf_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizFrtShpfFreq, value_int)) {
        if (effect_controller_->InRange(tshd2_horiz_frt_shpf_freq_range_, value_int) == 0) {
            tshd2_horiz_frt_shpf_freq_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizSurShpfEnable, value_bool)) {
        tshd2_horiz_sur_shpf_enable_ = static_cast<uint32_t>(value_bool);
    }
    if (effect_controller_->LoadFromDB(kVsTshd2HorizSurShpfFreq, value_int)) {
        if (effect_controller_->InRange(tshd2_horiz_sur_shpf_freq_range_, value_int) == 0) {
            tshd2_horiz_sur_shpf_freq_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVsAppFrtSpacehpfFreq, value_double)) {
        if (effect_controller_->InRange(app_frt_spacehpf_freq_range_, value_double) == 0) {
            app_frt_spacehpf_freq_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsAppSurSpacehpfFreq, value_double)) {
        if (effect_controller_->InRange(app_sur_spacehpf_freq_range_, value_double) == 0) {
            app_sur_spacehpf_freq_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsAppFrtTbhdxSpkSize, value_int)) {
        if (effect_controller_->InRange(app_frt_tbhdx_spk_size_range_, value_int) == 0) {
            app_frt_tbhdx_spk_size_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVsAppFrtTbhdxGain, value_double)) {
        if (effect_controller_->InRange(app_frt_tbhdx_gain_range_, value_double) == 0) {
            app_frt_tbhdx_gain_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsAppFrtTbhdxHpr, value_double)) {
        if (effect_controller_->InRange(app_frt_tbhdx_hpr_range_, value_double) == 0) {
            app_frt_tbhdx_hpr_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsAppFrtTbhdxExtBass, value_double)) {
        if (effect_controller_->InRange(app_frt_tbhdx_ext_bass_range_, value_double) == 0) {
            app_frt_tbhdx_ext_bass_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsAppCtrTbhdxSpkSize, value_int)) {
        if (effect_controller_->InRange(app_ctr_tbhdx_spk_size_range_, value_int) == 0) {
            app_ctr_tbhdx_spk_size_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVsAppCtrTbhdxGain, value_double)) {
        if (effect_controller_->InRange(app_ctr_tbhdx_gain_range_, value_double) == 0) {
            app_ctr_tbhdx_gain_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsAppCtrTbhdxHpr, value_double)) {
        if (effect_controller_->InRange(app_ctr_tbhdx_hpr_range_, value_double) == 0) {
            app_ctr_tbhdx_hpr_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsAppCtrTbhdxExtBass, value_double)) {
        if (effect_controller_->InRange(app_ctr_tbhdx_ext_bass_range_, value_double) == 0) {
            app_ctr_tbhdx_ext_bass_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsAppSurTbhdxSpkSize, value_int)) {
        if (effect_controller_->InRange(app_sur_tbhdx_spk_size_range_, value_int) == 0) {
            app_sur_tbhdx_spk_size_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVsAppSurTbhdxGain, value_double)) {
        if (effect_controller_->InRange(app_sur_tbhdx_gain_range_, value_double) == 0) {
            app_sur_tbhdx_gain_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsAppSurTbhdxHpr, value_double)) {
        if (effect_controller_->InRange(app_sur_tbhdx_hpr_range_, value_double) == 0) {
            app_sur_tbhdx_hpr_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsAppSurTbhdxExtBass, value_double)) {
        if (effect_controller_->InRange(app_sur_tbhdx_ext_bass_range_, value_double) == 0) {
            app_sur_tbhdx_ext_bass_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsAppSubTbhdxSpkSize, value_int)) {
        if (effect_controller_->InRange(app_sub_tbhdx_spk_size_range_, value_int) == 0) {
            app_sub_tbhdx_spk_size_ = static_cast<uint32_t>(value_int);
        }
    }
    if (effect_controller_->LoadFromDB(kVsAppSubTbhdxGain, value_double)) {
        if (effect_controller_->InRange(app_sub_tbhdx_gain_range_, value_double) == 0) {
            app_sub_tbhdx_gain_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsAppSubTbhdxHpr, value_double)) {
        if (effect_controller_->InRange(app_sub_tbhdx_hpr_range_, value_double) == 0) {
            app_sub_tbhdx_hpr_ = value_double;
        }
    }
    if (effect_controller_->LoadFromDB(kVsAppSubTbhdxExtBass, value_double)) {
        if (effect_controller_->InRange(app_sub_tbhdx_ext_bass_range_, value_double) == 0) {
            app_sub_tbhdx_ext_bass_ = value_double;
        }
    }
}

int VirtualXSoundX::PropertyGetDiscard(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->discard_);
}

int VirtualXSoundX::PropertySetDiscard(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t discard;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &discard);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsDiscard, static_cast<bool>(discard));
    vs->discard_ = discard;
    vs->EmitChange("Discard", r);
    return r;
}
int VirtualXSoundX::PropertyGetHeightDiscard(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->height_discard_);
}

int VirtualXSoundX::PropertySetHeightDiscard(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t height_discard;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &height_discard);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsHeightDiscard, static_cast<bool>(height_discard));
    vs->height_discard_ = height_discard;
    vs->EmitChange("HeightDiscard", r);
    return r;
}
int VirtualXSoundX::PropertyGetInModeRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->in_mode_range_.min,
        "Max", "u", vs->in_mode_range_.max);
}

int VirtualXSoundX::PropertyGetInMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "u", vs->in_mode_);
}

int VirtualXSoundX::PropertySetInMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t in_mode;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &in_mode);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->in_mode_range_, in_mode) == 0) {
        vs->effect_controller_->SaveToDB(kVsInMode, static_cast<int>(in_mode));
        vs->in_mode_ = in_mode;
        vs->EmitChange("InMode", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetOutModeRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->out_mode_range_.min,
        "Max", "u", vs->out_mode_range_.max);
}

int VirtualXSoundX::PropertyGetOutMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "u", vs->out_mode_);
}

int VirtualXSoundX::PropertySetOutMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t out_mode;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &out_mode);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->out_mode_range_, out_mode) == 0) {
        vs->effect_controller_->SaveToDB(kVsOutMode, static_cast<int>(out_mode));
        vs->out_mode_ = out_mode;
        vs->EmitChange("OutMode", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetInGainRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->in_gain_range_.min,
        "Max", "d", vs->in_gain_range_.max);
}

int VirtualXSoundX::PropertyGetInGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->in_gain_);
}

int VirtualXSoundX::PropertySetInGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double in_gain;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &in_gain);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->in_gain_range_, in_gain) == 0) {
        vs->effect_controller_->SaveToDB(kVsInGain, static_cast<double>(in_gain));
        vs->in_gain_ = in_gain;
        vs->EmitChange("InGain", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetOutGainRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->out_gain_range_.min,
        "Max", "d", vs->out_gain_range_.max);
}

int VirtualXSoundX::PropertyGetOutGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->out_gain_);
}

int VirtualXSoundX::PropertySetOutGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double out_gain;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &out_gain);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->out_gain_range_, out_gain) == 0) {
        vs->effect_controller_->SaveToDB(kVsOutGain, static_cast<double>(out_gain));
        vs->out_gain_ = out_gain;
        vs->EmitChange("OutGain", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetDownMixCoEffRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->down_mix_co_eff_range_.min,
        "Max", "d", vs->down_mix_co_eff_range_.max);
}

int VirtualXSoundX::PropertyGetDownMixCoEff(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->down_mix_co_eff_);
}

int VirtualXSoundX::PropertySetDownMixCoEff(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double down_mix_co_eff;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &down_mix_co_eff);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->down_mix_co_eff_range_, down_mix_co_eff) == 0) {
        vs->effect_controller_->SaveToDB(kVsDownMixCoEff, static_cast<double>(down_mix_co_eff));
        vs->down_mix_co_eff_ = down_mix_co_eff;
        vs->EmitChange("DownMixCoEff", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetVirtualHeightEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->virtual_height_enable_);
}

int VirtualXSoundX::PropertySetVirtualHeightEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t virtual_height_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &virtual_height_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsVirtualHeightEnable, static_cast<bool>(virtual_height_enable));
    vs->virtual_height_enable_ = virtual_height_enable;
    vs->EmitChange("VirtualHeightEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetVirtualHeightDecorrEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->virtual_height_decorr_enable_);
}

int VirtualXSoundX::PropertySetVirtualHeightDecorrEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t virtual_height_decorr_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &virtual_height_decorr_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsVirtualHeightDecorrEnable, static_cast<bool>(virtual_height_decorr_enable));
    vs->virtual_height_decorr_enable_ = virtual_height_decorr_enable;
    vs->EmitChange("VirtualHeightDecorrEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetVirtualHeightElevfltEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->virtual_height_elevflt_enable_);
}

int VirtualXSoundX::PropertySetVirtualHeightElevfltEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t virtual_height_elevflt_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &virtual_height_elevflt_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsVirtualHeightElevfltEnable, static_cast<bool>(virtual_height_elevflt_enable));
    vs->virtual_height_elevflt_enable_ = virtual_height_elevflt_enable;
    vs->EmitChange("VirtualHeightElevfltEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetVirtualHeightSurroundEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->virtual_height_surround_enable_);
}

int VirtualXSoundX::PropertySetVirtualHeightSurroundEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t virtual_height_surround_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &virtual_height_surround_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsVirtualHeightSurroundEnable, static_cast<bool>(virtual_height_surround_enable));
    vs->virtual_height_surround_enable_ = virtual_height_surround_enable;
    vs->EmitChange("VirtualHeightSurroundEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetVirtualHeightToneAdjust(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->virtual_height_tone_adjust_);
}

int VirtualXSoundX::PropertySetVirtualHeightToneAdjust(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t virtual_height_tone_adjust;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &virtual_height_tone_adjust);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsVirtualHeightToneAdjust, static_cast<bool>(virtual_height_tone_adjust));
    vs->virtual_height_tone_adjust_ = virtual_height_tone_adjust;
    vs->EmitChange("VirtualHeightToneAdjust", r);
    return r;
}
int VirtualXSoundX::PropertyGetVirtualHeightUpmixEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->virtual_height_upmix_enable_);
}

int VirtualXSoundX::PropertySetVirtualHeightUpmixEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t virtual_height_upmix_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &virtual_height_upmix_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsVirtualHeightUpmixEnable, static_cast<bool>(virtual_height_upmix_enable));
    vs->virtual_height_upmix_enable_ = virtual_height_upmix_enable;
    vs->EmitChange("VirtualHeightUpmixEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetHeightUpmixDelayRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->height_upmix_delay_range_.min,
        "Max", "u", vs->height_upmix_delay_range_.max);
}

int VirtualXSoundX::PropertyGetHeightUpmixDelay(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "u", vs->height_upmix_delay_);
}

int VirtualXSoundX::PropertySetHeightUpmixDelay(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t height_upmix_delay;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &height_upmix_delay);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->height_upmix_delay_range_, height_upmix_delay) == 0) {
        vs->effect_controller_->SaveToDB(kVsHeightUpmixDelay, static_cast<int>(height_upmix_delay));
        vs->height_upmix_delay_ = height_upmix_delay;
        vs->EmitChange("HeightUpmixDelay", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetHeightUpmixHpbEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->height_upmix_hpb_enable_);
}

int VirtualXSoundX::PropertySetHeightUpmixHpbEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t height_upmix_hpb_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &height_upmix_hpb_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsHeightUpmixHpbEnable, static_cast<bool>(height_upmix_hpb_enable));
    vs->height_upmix_hpb_enable_ = height_upmix_hpb_enable;
    vs->EmitChange("HeightUpmixHpbEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetHeightUpmixHpbPanRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->height_upmix_hpb_pan_range_.min,
        "Max", "d", vs->height_upmix_hpb_pan_range_.max);
}

int VirtualXSoundX::PropertyGetHeightUpmixHpbPan(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->height_upmix_hpb_pan_);
}

int VirtualXSoundX::PropertySetHeightUpmixHpbPan(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double height_upmix_hpb_pan;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &height_upmix_hpb_pan);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->height_upmix_hpb_pan_range_, height_upmix_hpb_pan) == 0) {
        vs->effect_controller_->SaveToDB(kVsHeightUpmixHpbPan, static_cast<double>(height_upmix_hpb_pan));
        vs->height_upmix_hpb_pan_ = height_upmix_hpb_pan;
        vs->EmitChange("HeightUpmixHpbPan", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetHeightUpmixQclsCutGainRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->height_upmix_qcls_cut_gain_range_.min,
        "Max", "d", vs->height_upmix_qcls_cut_gain_range_.max);
}

int VirtualXSoundX::PropertyGetHeightUpmixQclsCutGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->height_upmix_qcls_cut_gain_);
}

int VirtualXSoundX::PropertySetHeightUpmixQclsCutGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double height_upmix_qcls_cut_gain;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &height_upmix_qcls_cut_gain);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->height_upmix_qcls_cut_gain_range_, height_upmix_qcls_cut_gain) == 0) {
        vs->effect_controller_->SaveToDB(kVsHeightUpmixQclsCutGain, static_cast<double>(height_upmix_qcls_cut_gain));
        vs->height_upmix_qcls_cut_gain_ = height_upmix_qcls_cut_gain;
        vs->EmitChange("HeightUpmixQclsCutGain", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetHeightUpmixQclsBoostGainRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->height_upmix_qcls_boost_gain_range_.min,
        "Max", "d", vs->height_upmix_qcls_boost_gain_range_.max);
}

int VirtualXSoundX::PropertyGetHeightUpmixQclsBoostGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->height_upmix_qcls_boost_gain_);
}

int VirtualXSoundX::PropertySetHeightUpmixQclsBoostGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double height_upmix_qcls_boost_gain;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &height_upmix_qcls_boost_gain);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->height_upmix_qcls_boost_gain_range_, height_upmix_qcls_boost_gain) == 0) {
        vs->effect_controller_->SaveToDB(kVsHeightUpmixQclsBoostGain, static_cast<double>(height_upmix_qcls_boost_gain));
        vs->height_upmix_qcls_boost_gain_ = height_upmix_qcls_boost_gain;
        vs->EmitChange("HeightUpmixQclsBoostGain", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->tshd2_horiz_enable_);
}

int VirtualXSoundX::PropertySetTshd2HorizEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &tshd2_horiz_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsTshd2HorizEnable, static_cast<bool>(tshd2_horiz_enable));
    vs->tshd2_horiz_enable_ = tshd2_horiz_enable;
    vs->EmitChange("Tshd2HorizEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizCentFrntMixRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2_horiz_cent_frnt_mix_range_.min,
        "Max", "d", vs->tshd2_horiz_cent_frnt_mix_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizCentFrntMix(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->tshd2_horiz_cent_frnt_mix_);
}

int VirtualXSoundX::PropertySetTshd2HorizCentFrntMix(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double tshd2_horiz_cent_frnt_mix;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &tshd2_horiz_cent_frnt_mix);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_cent_frnt_mix_range_, tshd2_horiz_cent_frnt_mix) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizCentFrntMix, static_cast<double>(tshd2_horiz_cent_frnt_mix));
        vs->tshd2_horiz_cent_frnt_mix_ = tshd2_horiz_cent_frnt_mix;
        vs->EmitChange("Tshd2HorizCentFrntMix", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizSurEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->tshd2_horiz_sur_enable_);
}

int VirtualXSoundX::PropertySetTshd2HorizSurEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_sur_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &tshd2_horiz_sur_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsTshd2HorizSurEnable, static_cast<bool>(tshd2_horiz_sur_enable));
    vs->tshd2_horiz_sur_enable_ = tshd2_horiz_sur_enable;
    vs->EmitChange("Tshd2HorizSurEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizSurLevelRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2_horiz_sur_level_range_.min,
        "Max", "d", vs->tshd2_horiz_sur_level_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizSurLevel(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->tshd2_horiz_sur_level_);
}

int VirtualXSoundX::PropertySetTshd2HorizSurLevel(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double tshd2_horiz_sur_level;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &tshd2_horiz_sur_level);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_sur_level_range_, tshd2_horiz_sur_level) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizSurLevel, static_cast<double>(tshd2_horiz_sur_level));
        vs->tshd2_horiz_sur_level_ = tshd2_horiz_sur_level;
        vs->EmitChange("Tshd2HorizSurLevel", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizPercurSelEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->tshd2_horiz_percur_sel_enable_);
}

int VirtualXSoundX::PropertySetTshd2HorizPercurSelEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_percur_sel_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &tshd2_horiz_percur_sel_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsTshd2HorizPercurSelEnable, static_cast<bool>(tshd2_horiz_percur_sel_enable));
    vs->tshd2_horiz_percur_sel_enable_ = tshd2_horiz_percur_sel_enable;
    vs->EmitChange("Tshd2HorizPercurSelEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizFtrTbhdxEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->tshd2_horiz_ftr_tbhdx_enable_);
}

int VirtualXSoundX::PropertySetTshd2HorizFtrTbhdxEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_ftr_tbhdx_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &tshd2_horiz_ftr_tbhdx_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsTshd2HorizFtrTbhdxEnable, static_cast<bool>(tshd2_horiz_ftr_tbhdx_enable));
    vs->tshd2_horiz_ftr_tbhdx_enable_ = tshd2_horiz_ftr_tbhdx_enable;
    vs->EmitChange("Tshd2HorizFtrTbhdxEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizFtrTbhdxProcMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->tshd2_horiz_ftr_tbhdx_proc_mode_);
}

int VirtualXSoundX::PropertySetTshd2HorizFtrTbhdxProcMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_ftr_tbhdx_proc_mode;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &tshd2_horiz_ftr_tbhdx_proc_mode);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsTshd2HorizFtrTbhdxProcMode, static_cast<bool>(tshd2_horiz_ftr_tbhdx_proc_mode));
    vs->tshd2_horiz_ftr_tbhdx_proc_mode_ = tshd2_horiz_ftr_tbhdx_proc_mode;
    vs->EmitChange("Tshd2HorizFtrTbhdxProcMode", r);
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxSpkSzRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->tshd2_horiz_frt_tbhdx_spk_sz_range_.min,
        "Max", "u", vs->tshd2_horiz_frt_tbhdx_spk_sz_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxSpkSz(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "u", vs->tshd2_horiz_frt_tbhdx_spk_sz_);
}

int VirtualXSoundX::PropertySetTshd2HorizFrtTbhdxSpkSz(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_frt_tbhdx_spk_sz;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &tshd2_horiz_frt_tbhdx_spk_sz);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_frt_tbhdx_spk_sz_range_, tshd2_horiz_frt_tbhdx_spk_sz) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizFrtTbhdxSpkSz, static_cast<int>(tshd2_horiz_frt_tbhdx_spk_sz));
        vs->tshd2_horiz_frt_tbhdx_spk_sz_ = tshd2_horiz_frt_tbhdx_spk_sz;
        vs->EmitChange("Tshd2HorizFrtTbhdxSpkSz", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxDynmsRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2_horiz_frt_tbhdx_dynms_range_.min,
        "Max", "d", vs->tshd2_horiz_frt_tbhdx_dynms_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxDynms(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->tshd2_horiz_frt_tbhdx_dynms_);
}

int VirtualXSoundX::PropertySetTshd2HorizFrtTbhdxDynms(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double tshd2_horiz_frt_tbhdx_dynms;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &tshd2_horiz_frt_tbhdx_dynms);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_frt_tbhdx_dynms_range_, tshd2_horiz_frt_tbhdx_dynms) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizFrtTbhdxDynms, static_cast<double>(tshd2_horiz_frt_tbhdx_dynms));
        vs->tshd2_horiz_frt_tbhdx_dynms_ = tshd2_horiz_frt_tbhdx_dynms;
        vs->EmitChange("Tshd2HorizFrtTbhdxDynms", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxHpEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->tshd2_horiz_frt_tbhdx_hp_enable_);
}

int VirtualXSoundX::PropertySetTshd2HorizFrtTbhdxHpEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_frt_tbhdx_hp_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &tshd2_horiz_frt_tbhdx_hp_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsTshd2HorizFrtTbhdxHpEnable, static_cast<bool>(tshd2_horiz_frt_tbhdx_hp_enable));
    vs->tshd2_horiz_frt_tbhdx_hp_enable_ = tshd2_horiz_frt_tbhdx_hp_enable;
    vs->EmitChange("Tshd2HorizFrtTbhdxHpEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxHpOrderRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->tshd2_horiz_frt_tbhdx_hp_order_range_.min,
        "Max", "u", vs->tshd2_horiz_frt_tbhdx_hp_order_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxHpOrder(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "u", vs->tshd2_horiz_frt_tbhdx_hp_order_);
}

int VirtualXSoundX::PropertySetTshd2HorizFrtTbhdxHpOrder(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_frt_tbhdx_hp_order;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &tshd2_horiz_frt_tbhdx_hp_order);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_frt_tbhdx_hp_order_range_, tshd2_horiz_frt_tbhdx_hp_order) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizFrtTbhdxHpOrder, static_cast<int>(tshd2_horiz_frt_tbhdx_hp_order));
        vs->tshd2_horiz_frt_tbhdx_hp_order_ = tshd2_horiz_frt_tbhdx_hp_order;
        vs->EmitChange("Tshd2HorizFrtTbhdxHpOrder", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxBassRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2_horiz_frt_tbhdx_bass_range_.min,
        "Max", "d", vs->tshd2_horiz_frt_tbhdx_bass_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->tshd2_horiz_frt_tbhdx_bass_);
}

int VirtualXSoundX::PropertySetTshd2HorizFrtTbhdxBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double tshd2_horiz_frt_tbhdx_bass;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &tshd2_horiz_frt_tbhdx_bass);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_frt_tbhdx_bass_range_, tshd2_horiz_frt_tbhdx_bass) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizFrtTbhdxBass, static_cast<double>(tshd2_horiz_frt_tbhdx_bass));
        vs->tshd2_horiz_frt_tbhdx_bass_ = tshd2_horiz_frt_tbhdx_bass;
        vs->EmitChange("Tshd2HorizFrtTbhdxBass", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxExtraBassRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2_horiz_frt_tbhdx_extra_bass_range_.min,
        "Max", "d", vs->tshd2_horiz_frt_tbhdx_extra_bass_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizFrtTbhdxExtraBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->tshd2_horiz_frt_tbhdx_extra_bass_);
}

int VirtualXSoundX::PropertySetTshd2HorizFrtTbhdxExtraBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double tshd2_horiz_frt_tbhdx_extra_bass;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &tshd2_horiz_frt_tbhdx_extra_bass);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_frt_tbhdx_extra_bass_range_, tshd2_horiz_frt_tbhdx_extra_bass) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizFrtTbhdxExtraBass, static_cast<double>(tshd2_horiz_frt_tbhdx_extra_bass));
        vs->tshd2_horiz_frt_tbhdx_extra_bass_ = tshd2_horiz_frt_tbhdx_extra_bass;
        vs->EmitChange("Tshd2HorizFrtTbhdxExtraBass", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->tshd2_horiz_ctr_tbhdx_enable_);
}

int VirtualXSoundX::PropertySetTshd2HorizCtrTbhdxEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_ctr_tbhdx_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &tshd2_horiz_ctr_tbhdx_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsTshd2HorizCtrTbhdxEnable, static_cast<bool>(tshd2_horiz_ctr_tbhdx_enable));
    vs->tshd2_horiz_ctr_tbhdx_enable_ = tshd2_horiz_ctr_tbhdx_enable;
    vs->EmitChange("Tshd2HorizCtrTbhdxEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxSpkSzRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->tshd2_horiz_ctr_tbhdx_spk_sz_range_.min,
        "Max", "u", vs->tshd2_horiz_ctr_tbhdx_spk_sz_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxSpkSz(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "u", vs->tshd2_horiz_ctr_tbhdx_spk_sz_);
}

int VirtualXSoundX::PropertySetTshd2HorizCtrTbhdxSpkSz(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_ctr_tbhdx_spk_sz;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &tshd2_horiz_ctr_tbhdx_spk_sz);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_ctr_tbhdx_spk_sz_range_, tshd2_horiz_ctr_tbhdx_spk_sz) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizCtrTbhdxSpkSz, static_cast<int>(tshd2_horiz_ctr_tbhdx_spk_sz));
        vs->tshd2_horiz_ctr_tbhdx_spk_sz_ = tshd2_horiz_ctr_tbhdx_spk_sz;
        vs->EmitChange("Tshd2HorizCtrTbhdxSpkSz", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxDynmsRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2_horiz_ctr_tbhdx_dynms_range_.min,
        "Max", "d", vs->tshd2_horiz_ctr_tbhdx_dynms_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxDynms(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->tshd2_horiz_ctr_tbhdx_dynms_);
}

int VirtualXSoundX::PropertySetTshd2HorizCtrTbhdxDynms(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double tshd2_horiz_ctr_tbhdx_dynms;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &tshd2_horiz_ctr_tbhdx_dynms);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_ctr_tbhdx_dynms_range_, tshd2_horiz_ctr_tbhdx_dynms) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizCtrTbhdxDynms, static_cast<double>(tshd2_horiz_ctr_tbhdx_dynms));
        vs->tshd2_horiz_ctr_tbhdx_dynms_ = tshd2_horiz_ctr_tbhdx_dynms;
        vs->EmitChange("Tshd2HorizCtrTbhdxDynms", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxHpEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->tshd2_horiz_ctr_tbhdx_hp_enable_);
}

int VirtualXSoundX::PropertySetTshd2HorizCtrTbhdxHpEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_ctr_tbhdx_hp_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &tshd2_horiz_ctr_tbhdx_hp_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsTshd2HorizCtrTbhdxHpEnable, static_cast<bool>(tshd2_horiz_ctr_tbhdx_hp_enable));
    vs->tshd2_horiz_ctr_tbhdx_hp_enable_ = tshd2_horiz_ctr_tbhdx_hp_enable;
    vs->EmitChange("Tshd2HorizCtrTbhdxHpEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxHpOrderRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->tshd2_horiz_ctr_tbhdx_hp_order_range_.min,
        "Max", "u", vs->tshd2_horiz_ctr_tbhdx_hp_order_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxHpOrder(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "u", vs->tshd2_horiz_ctr_tbhdx_hp_order_);
}

int VirtualXSoundX::PropertySetTshd2HorizCtrTbhdxHpOrder(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_ctr_tbhdx_hp_order;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &tshd2_horiz_ctr_tbhdx_hp_order);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_ctr_tbhdx_hp_order_range_, tshd2_horiz_ctr_tbhdx_hp_order) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizCtrTbhdxHpOrder, static_cast<int>(tshd2_horiz_ctr_tbhdx_hp_order));
        vs->tshd2_horiz_ctr_tbhdx_hp_order_ = tshd2_horiz_ctr_tbhdx_hp_order;
        vs->EmitChange("Tshd2HorizCtrTbhdxHpOrder", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxBassRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2_horiz_ctr_tbhdx_bass_range_.min,
        "Max", "d", vs->tshd2_horiz_ctr_tbhdx_bass_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->tshd2_horiz_ctr_tbhdx_bass_);
}

int VirtualXSoundX::PropertySetTshd2HorizCtrTbhdxBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double tshd2_horiz_ctr_tbhdx_bass;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &tshd2_horiz_ctr_tbhdx_bass);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_ctr_tbhdx_bass_range_, tshd2_horiz_ctr_tbhdx_bass) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizCtrTbhdxBass, static_cast<double>(tshd2_horiz_ctr_tbhdx_bass));
        vs->tshd2_horiz_ctr_tbhdx_bass_ = tshd2_horiz_ctr_tbhdx_bass;
        vs->EmitChange("Tshd2HorizCtrTbhdxBass", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxExtraBassRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2_horiz_ctr_tbhdx_extra_bass_range_.min,
        "Max", "d", vs->tshd2_horiz_ctr_tbhdx_extra_bass_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizCtrTbhdxExtraBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->tshd2_horiz_ctr_tbhdx_extra_bass_);
}

int VirtualXSoundX::PropertySetTshd2HorizCtrTbhdxExtraBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double tshd2_horiz_ctr_tbhdx_extra_bass;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &tshd2_horiz_ctr_tbhdx_extra_bass);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_ctr_tbhdx_extra_bass_range_, tshd2_horiz_ctr_tbhdx_extra_bass) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizCtrTbhdxExtraBass, static_cast<double>(tshd2_horiz_ctr_tbhdx_extra_bass));
        vs->tshd2_horiz_ctr_tbhdx_extra_bass_ = tshd2_horiz_ctr_tbhdx_extra_bass;
        vs->EmitChange("Tshd2HorizCtrTbhdxExtraBass", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->tshd2_horiz_sur_tbhdx_enable_);
}

int VirtualXSoundX::PropertySetTshd2HorizSurTbhdxEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_sur_tbhdx_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &tshd2_horiz_sur_tbhdx_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsTshd2HorizSurTbhdxEnable, static_cast<bool>(tshd2_horiz_sur_tbhdx_enable));
    vs->tshd2_horiz_sur_tbhdx_enable_ = tshd2_horiz_sur_tbhdx_enable;
    vs->EmitChange("Tshd2HorizSurTbhdxEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxProcMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->tshd2_horiz_sur_tbhdx_proc_mode_);
}

int VirtualXSoundX::PropertySetTshd2HorizSurTbhdxProcMode(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_sur_tbhdx_proc_mode;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &tshd2_horiz_sur_tbhdx_proc_mode);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsTshd2HorizSurTbhdxProcMode, static_cast<bool>(tshd2_horiz_sur_tbhdx_proc_mode));
    vs->tshd2_horiz_sur_tbhdx_proc_mode_ = tshd2_horiz_sur_tbhdx_proc_mode;
    vs->EmitChange("Tshd2HorizSurTbhdxProcMode", r);
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxSpkSzRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->tshd2_horiz_sur_tbhdx_spk_sz_range_.min,
        "Max", "u", vs->tshd2_horiz_sur_tbhdx_spk_sz_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxSpkSz(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "u", vs->tshd2_horiz_sur_tbhdx_spk_sz_);
}

int VirtualXSoundX::PropertySetTshd2HorizSurTbhdxSpkSz(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_sur_tbhdx_spk_sz;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &tshd2_horiz_sur_tbhdx_spk_sz);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_sur_tbhdx_spk_sz_range_, tshd2_horiz_sur_tbhdx_spk_sz) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizSurTbhdxSpkSz, static_cast<int>(tshd2_horiz_sur_tbhdx_spk_sz));
        vs->tshd2_horiz_sur_tbhdx_spk_sz_ = tshd2_horiz_sur_tbhdx_spk_sz;
        vs->EmitChange("Tshd2HorizSurTbhdxSpkSz", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxDynmsRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2_horiz_sur_tbhdx_dynms_range_.min,
        "Max", "d", vs->tshd2_horiz_sur_tbhdx_dynms_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxDynms(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->tshd2_horiz_sur_tbhdx_dynms_);
}

int VirtualXSoundX::PropertySetTshd2HorizSurTbhdxDynms(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double tshd2_horiz_sur_tbhdx_dynms;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &tshd2_horiz_sur_tbhdx_dynms);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_sur_tbhdx_dynms_range_, tshd2_horiz_sur_tbhdx_dynms) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizSurTbhdxDynms, static_cast<double>(tshd2_horiz_sur_tbhdx_dynms));
        vs->tshd2_horiz_sur_tbhdx_dynms_ = tshd2_horiz_sur_tbhdx_dynms;
        vs->EmitChange("Tshd2HorizSurTbhdxDynms", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxHpEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->tshd2_horiz_sur_tbhdx_hp_enable_);
}

int VirtualXSoundX::PropertySetTshd2HorizSurTbhdxHpEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_sur_tbhdx_hp_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &tshd2_horiz_sur_tbhdx_hp_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsTshd2HorizSurTbhdxHpEnable, static_cast<bool>(tshd2_horiz_sur_tbhdx_hp_enable));
    vs->tshd2_horiz_sur_tbhdx_hp_enable_ = tshd2_horiz_sur_tbhdx_hp_enable;
    vs->EmitChange("Tshd2HorizSurTbhdxHpEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxHpOrderRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->tshd2_horiz_sur_tbhdx_hp_order_range_.min,
        "Max", "u", vs->tshd2_horiz_sur_tbhdx_hp_order_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxHpOrder(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "u", vs->tshd2_horiz_sur_tbhdx_hp_order_);
}

int VirtualXSoundX::PropertySetTshd2HorizSurTbhdxHpOrder(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_sur_tbhdx_hp_order;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &tshd2_horiz_sur_tbhdx_hp_order);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_sur_tbhdx_hp_order_range_, tshd2_horiz_sur_tbhdx_hp_order) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizSurTbhdxHpOrder, static_cast<int>(tshd2_horiz_sur_tbhdx_hp_order));
        vs->tshd2_horiz_sur_tbhdx_hp_order_ = tshd2_horiz_sur_tbhdx_hp_order;
        vs->EmitChange("Tshd2HorizSurTbhdxHpOrder", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxBassRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2_horiz_sur_tbhdx_bass_range_.min,
        "Max", "d", vs->tshd2_horiz_sur_tbhdx_bass_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->tshd2_horiz_sur_tbhdx_bass_);
}

int VirtualXSoundX::PropertySetTshd2HorizSurTbhdxBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double tshd2_horiz_sur_tbhdx_bass;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &tshd2_horiz_sur_tbhdx_bass);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_sur_tbhdx_bass_range_, tshd2_horiz_sur_tbhdx_bass) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizSurTbhdxBass, static_cast<double>(tshd2_horiz_sur_tbhdx_bass));
        vs->tshd2_horiz_sur_tbhdx_bass_ = tshd2_horiz_sur_tbhdx_bass;
        vs->EmitChange("Tshd2HorizSurTbhdxBass", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxExtraBassRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2_horiz_sur_tbhdx_extra_bass_range_.min,
        "Max", "d", vs->tshd2_horiz_sur_tbhdx_extra_bass_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizSurTbhdxExtraBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->tshd2_horiz_sur_tbhdx_extra_bass_);
}

int VirtualXSoundX::PropertySetTshd2HorizSurTbhdxExtraBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double tshd2_horiz_sur_tbhdx_extra_bass;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &tshd2_horiz_sur_tbhdx_extra_bass);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_sur_tbhdx_extra_bass_range_, tshd2_horiz_sur_tbhdx_extra_bass) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizSurTbhdxExtraBass, static_cast<double>(tshd2_horiz_sur_tbhdx_extra_bass));
        vs->tshd2_horiz_sur_tbhdx_extra_bass_ = tshd2_horiz_sur_tbhdx_extra_bass;
        vs->EmitChange("Tshd2HorizSurTbhdxExtraBass", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorixLfeTbhdxEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->tshd2_horix_lfe_tbhdx_enable_);
}

int VirtualXSoundX::PropertySetTshd2HorixLfeTbhdxEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horix_lfe_tbhdx_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &tshd2_horix_lfe_tbhdx_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsTshd2HorixLfeTbhdxEnable, static_cast<bool>(tshd2_horix_lfe_tbhdx_enable));
    vs->tshd2_horix_lfe_tbhdx_enable_ = tshd2_horix_lfe_tbhdx_enable;
    vs->EmitChange("Tshd2HorixLfeTbhdxEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizLfeTbhdxSpkSzRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->tshd2_horiz_lfe_tbhdx_spk_sz_range_.min,
        "Max", "u", vs->tshd2_horiz_lfe_tbhdx_spk_sz_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizLfeTbhdxSpkSz(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "u", vs->tshd2_horiz_lfe_tbhdx_spk_sz_);
}

int VirtualXSoundX::PropertySetTshd2HorizLfeTbhdxSpkSz(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_lfe_tbhdx_spk_sz;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &tshd2_horiz_lfe_tbhdx_spk_sz);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_lfe_tbhdx_spk_sz_range_, tshd2_horiz_lfe_tbhdx_spk_sz) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizLfeTbhdxSpkSz, static_cast<int>(tshd2_horiz_lfe_tbhdx_spk_sz));
        vs->tshd2_horiz_lfe_tbhdx_spk_sz_ = tshd2_horiz_lfe_tbhdx_spk_sz;
        vs->EmitChange("Tshd2HorizLfeTbhdxSpkSz", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizLfeTbhdxBassRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2_horiz_lfe_tbhdx_bass_range_.min,
        "Max", "d", vs->tshd2_horiz_lfe_tbhdx_bass_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizLfeTbhdxBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->tshd2_horiz_lfe_tbhdx_bass_);
}

int VirtualXSoundX::PropertySetTshd2HorizLfeTbhdxBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double tshd2_horiz_lfe_tbhdx_bass;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &tshd2_horiz_lfe_tbhdx_bass);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_lfe_tbhdx_bass_range_, tshd2_horiz_lfe_tbhdx_bass) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizLfeTbhdxBass, static_cast<double>(tshd2_horiz_lfe_tbhdx_bass));
        vs->tshd2_horiz_lfe_tbhdx_bass_ = tshd2_horiz_lfe_tbhdx_bass;
        vs->EmitChange("Tshd2HorizLfeTbhdxBass", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizLfeTbhdxGainRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2_horiz_lfe_tbhdx_gain_range_.min,
        "Max", "d", vs->tshd2_horiz_lfe_tbhdx_gain_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizLfeTbhdxGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->tshd2_horiz_lfe_tbhdx_gain_);
}

int VirtualXSoundX::PropertySetTshd2HorizLfeTbhdxGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double tshd2_horiz_lfe_tbhdx_gain;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &tshd2_horiz_lfe_tbhdx_gain);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_lfe_tbhdx_gain_range_, tshd2_horiz_lfe_tbhdx_gain) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizLfeTbhdxGain, static_cast<double>(tshd2_horiz_lfe_tbhdx_gain));
        vs->tshd2_horiz_lfe_tbhdx_gain_ = tshd2_horiz_lfe_tbhdx_gain;
        vs->EmitChange("Tshd2HorizLfeTbhdxGain", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizFrtDefEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->tshd2_horiz_frt_def_enable_);
}

int VirtualXSoundX::PropertySetTshd2HorizFrtDefEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_frt_def_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &tshd2_horiz_frt_def_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsTshd2HorizFrtDefEnable, static_cast<bool>(tshd2_horiz_frt_def_enable));
    vs->tshd2_horiz_frt_def_enable_ = tshd2_horiz_frt_def_enable;
    vs->EmitChange("Tshd2HorizFrtDefEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizFrtDefRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2_horiz_frt_def_range_.min,
        "Max", "d", vs->tshd2_horiz_frt_def_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizFrtDef(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->tshd2_horiz_frt_def_);
}

int VirtualXSoundX::PropertySetTshd2HorizFrtDef(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double tshd2_horiz_frt_def;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &tshd2_horiz_frt_def);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_frt_def_range_, tshd2_horiz_frt_def) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizFrtDef, static_cast<double>(tshd2_horiz_frt_def));
        vs->tshd2_horiz_frt_def_ = tshd2_horiz_frt_def;
        vs->EmitChange("Tshd2HorizFrtDef", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizSurDefEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->tshd2_horiz_sur_def_enable_);
}

int VirtualXSoundX::PropertySetTshd2HorizSurDefEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_sur_def_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &tshd2_horiz_sur_def_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsTshd2HorizSurDefEnable, static_cast<bool>(tshd2_horiz_sur_def_enable));
    vs->tshd2_horiz_sur_def_enable_ = tshd2_horiz_sur_def_enable;
    vs->EmitChange("Tshd2HorizSurDefEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizSurDefRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2_horiz_sur_def_range_.min,
        "Max", "d", vs->tshd2_horiz_sur_def_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizSurDef(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->tshd2_horiz_sur_def_);
}

int VirtualXSoundX::PropertySetTshd2HorizSurDef(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double tshd2_horiz_sur_def;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &tshd2_horiz_sur_def);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_sur_def_range_, tshd2_horiz_sur_def) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizSurDef, static_cast<double>(tshd2_horiz_sur_def));
        vs->tshd2_horiz_sur_def_ = tshd2_horiz_sur_def;
        vs->EmitChange("Tshd2HorizSurDef", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizCtrDefEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->tshd2_horiz_ctr_def_enable_);
}

int VirtualXSoundX::PropertySetTshd2HorizCtrDefEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_ctr_def_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &tshd2_horiz_ctr_def_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsTshd2HorizCtrDefEnable, static_cast<bool>(tshd2_horiz_ctr_def_enable));
    vs->tshd2_horiz_ctr_def_enable_ = tshd2_horiz_ctr_def_enable;
    vs->EmitChange("Tshd2HorizCtrDefEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizCtrDefRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2_horiz_ctr_def_range_.min,
        "Max", "d", vs->tshd2_horiz_ctr_def_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizCtrDef(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->tshd2_horiz_ctr_def_);
}

int VirtualXSoundX::PropertySetTshd2HorizCtrDef(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double tshd2_horiz_ctr_def;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &tshd2_horiz_ctr_def);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_ctr_def_range_, tshd2_horiz_ctr_def) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizCtrDef, static_cast<double>(tshd2_horiz_ctr_def));
        vs->tshd2_horiz_ctr_def_ = tshd2_horiz_ctr_def;
        vs->EmitChange("Tshd2HorizCtrDef", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizDialogCEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->tshd2_horiz_dialog_cenable_);
}

int VirtualXSoundX::PropertySetTshd2HorizDialogCEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_dialog_cenable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &tshd2_horiz_dialog_cenable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsTshd2HorizDialogCEnable, static_cast<bool>(tshd2_horiz_dialog_cenable));
    vs->tshd2_horiz_dialog_cenable_ = tshd2_horiz_dialog_cenable;
    vs->EmitChange("Tshd2HorizDialogCEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizDialogCRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->tshd2_horiz_dialog_crange_.min,
        "Max", "d", vs->tshd2_horiz_dialog_crange_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizDialogC(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->tshd2_horiz_dialog_c_);
}

int VirtualXSoundX::PropertySetTshd2HorizDialogC(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double tshd2_horiz_dialog_c;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &tshd2_horiz_dialog_c);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_dialog_crange_, tshd2_horiz_dialog_c) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizDialogC, static_cast<double>(tshd2_horiz_dialog_c));
        vs->tshd2_horiz_dialog_c_ = tshd2_horiz_dialog_c;
        vs->EmitChange("Tshd2HorizDialogC", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizFrtShpfEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->tshd2_horiz_frt_shpf_enable_);
}

int VirtualXSoundX::PropertySetTshd2HorizFrtShpfEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_frt_shpf_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &tshd2_horiz_frt_shpf_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsTshd2HorizFrtShpfEnable, static_cast<bool>(tshd2_horiz_frt_shpf_enable));
    vs->tshd2_horiz_frt_shpf_enable_ = tshd2_horiz_frt_shpf_enable;
    vs->EmitChange("Tshd2HorizFrtShpfEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizFrtShpfFreqRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->tshd2_horiz_frt_shpf_freq_range_.min,
        "Max", "u", vs->tshd2_horiz_frt_shpf_freq_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizFrtShpfFreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "u", vs->tshd2_horiz_frt_shpf_freq_);
}

int VirtualXSoundX::PropertySetTshd2HorizFrtShpfFreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_frt_shpf_freq;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &tshd2_horiz_frt_shpf_freq);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_frt_shpf_freq_range_, tshd2_horiz_frt_shpf_freq) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizFrtShpfFreq, static_cast<int>(tshd2_horiz_frt_shpf_freq));
        vs->tshd2_horiz_frt_shpf_freq_ = tshd2_horiz_frt_shpf_freq;
        vs->EmitChange("Tshd2HorizFrtShpfFreq", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizSurShpfEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "b", vs->tshd2_horiz_sur_shpf_enable_);
}

int VirtualXSoundX::PropertySetTshd2HorizSurShpfEnable(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_sur_shpf_enable;
    int r = 0;
    r = sd_bus_message_read(reply, "b", &tshd2_horiz_sur_shpf_enable);
    if (r < 0) {
        return r;
    }
    vs->effect_controller_->SaveToDB(kVsTshd2HorizSurShpfEnable, static_cast<bool>(tshd2_horiz_sur_shpf_enable));
    vs->tshd2_horiz_sur_shpf_enable_ = tshd2_horiz_sur_shpf_enable;
    vs->EmitChange("Tshd2HorizSurShpfEnable", r);
    return r;
}
int VirtualXSoundX::PropertyGetTshd2HorizSurShpfFreqRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->tshd2_horiz_sur_shpf_freq_range_.min,
        "Max", "u", vs->tshd2_horiz_sur_shpf_freq_range_.max);
}

int VirtualXSoundX::PropertyGetTshd2HorizSurShpfFreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "u", vs->tshd2_horiz_sur_shpf_freq_);
}

int VirtualXSoundX::PropertySetTshd2HorizSurShpfFreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t tshd2_horiz_sur_shpf_freq;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &tshd2_horiz_sur_shpf_freq);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->tshd2_horiz_sur_shpf_freq_range_, tshd2_horiz_sur_shpf_freq) == 0) {
        vs->effect_controller_->SaveToDB(kVsTshd2HorizSurShpfFreq, static_cast<int>(tshd2_horiz_sur_shpf_freq));
        vs->tshd2_horiz_sur_shpf_freq_ = tshd2_horiz_sur_shpf_freq;
        vs->EmitChange("Tshd2HorizSurShpfFreq", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetAppFrtSpacehpfFreqRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->app_frt_spacehpf_freq_range_.min,
        "Max", "d", vs->app_frt_spacehpf_freq_range_.max);
}

int VirtualXSoundX::PropertyGetAppFrtSpacehpfFreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->app_frt_spacehpf_freq_);
}

int VirtualXSoundX::PropertySetAppFrtSpacehpfFreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double app_frt_spacehpf_freq;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &app_frt_spacehpf_freq);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->app_frt_spacehpf_freq_range_, app_frt_spacehpf_freq) == 0) {
        vs->effect_controller_->SaveToDB(kVsAppFrtSpacehpfFreq, static_cast<double>(app_frt_spacehpf_freq));
        vs->app_frt_spacehpf_freq_ = app_frt_spacehpf_freq;
        vs->EmitChange("AppFrtSpacehpfFreq", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetAppSurSpacehpfFreqRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->app_sur_spacehpf_freq_range_.min,
        "Max", "d", vs->app_sur_spacehpf_freq_range_.max);
}

int VirtualXSoundX::PropertyGetAppSurSpacehpfFreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->app_sur_spacehpf_freq_);
}

int VirtualXSoundX::PropertySetAppSurSpacehpfFreq(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double app_sur_spacehpf_freq;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &app_sur_spacehpf_freq);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->app_sur_spacehpf_freq_range_, app_sur_spacehpf_freq) == 0) {
        vs->effect_controller_->SaveToDB(kVsAppSurSpacehpfFreq, static_cast<double>(app_sur_spacehpf_freq));
        vs->app_sur_spacehpf_freq_ = app_sur_spacehpf_freq;
        vs->EmitChange("AppSurSpacehpfFreq", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetAppFrtTbhdxSpkSizeRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->app_frt_tbhdx_spk_size_range_.min,
        "Max", "u", vs->app_frt_tbhdx_spk_size_range_.max);
}

int VirtualXSoundX::PropertyGetAppFrtTbhdxSpkSize(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "u", vs->app_frt_tbhdx_spk_size_);
}

int VirtualXSoundX::PropertySetAppFrtTbhdxSpkSize(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t app_frt_tbhdx_spk_size;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &app_frt_tbhdx_spk_size);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->app_frt_tbhdx_spk_size_range_, app_frt_tbhdx_spk_size) == 0) {
        vs->effect_controller_->SaveToDB(kVsAppFrtTbhdxSpkSize, static_cast<int>(app_frt_tbhdx_spk_size));
        vs->app_frt_tbhdx_spk_size_ = app_frt_tbhdx_spk_size;
        vs->EmitChange("AppFrtTbhdxSpkSize", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetAppFrtTbhdxGainRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->app_frt_tbhdx_gain_range_.min,
        "Max", "d", vs->app_frt_tbhdx_gain_range_.max);
}

int VirtualXSoundX::PropertyGetAppFrtTbhdxGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->app_frt_tbhdx_gain_);
}

int VirtualXSoundX::PropertySetAppFrtTbhdxGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double app_frt_tbhdx_gain;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &app_frt_tbhdx_gain);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->app_frt_tbhdx_gain_range_, app_frt_tbhdx_gain) == 0) {
        vs->effect_controller_->SaveToDB(kVsAppFrtTbhdxGain, static_cast<double>(app_frt_tbhdx_gain));
        vs->app_frt_tbhdx_gain_ = app_frt_tbhdx_gain;
        vs->EmitChange("AppFrtTbhdxGain", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetAppFrtTbhdxHprRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->app_frt_tbhdx_hpr_range_.min,
        "Max", "d", vs->app_frt_tbhdx_hpr_range_.max);
}

int VirtualXSoundX::PropertyGetAppFrtTbhdxHpr(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->app_frt_tbhdx_hpr_);
}

int VirtualXSoundX::PropertySetAppFrtTbhdxHpr(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double app_frt_tbhdx_hpr;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &app_frt_tbhdx_hpr);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->app_frt_tbhdx_hpr_range_, app_frt_tbhdx_hpr) == 0) {
        vs->effect_controller_->SaveToDB(kVsAppFrtTbhdxHpr, static_cast<double>(app_frt_tbhdx_hpr));
        vs->app_frt_tbhdx_hpr_ = app_frt_tbhdx_hpr;
        vs->EmitChange("AppFrtTbhdxHpr", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetAppFrtTbhdxExtBassRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->app_frt_tbhdx_ext_bass_range_.min,
        "Max", "d", vs->app_frt_tbhdx_ext_bass_range_.max);
}

int VirtualXSoundX::PropertyGetAppFrtTbhdxExtBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->app_frt_tbhdx_ext_bass_);
}

int VirtualXSoundX::PropertySetAppFrtTbhdxExtBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double app_frt_tbhdx_ext_bass;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &app_frt_tbhdx_ext_bass);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->app_frt_tbhdx_ext_bass_range_, app_frt_tbhdx_ext_bass) == 0) {
        vs->effect_controller_->SaveToDB(kVsAppFrtTbhdxExtBass, static_cast<double>(app_frt_tbhdx_ext_bass));
        vs->app_frt_tbhdx_ext_bass_ = app_frt_tbhdx_ext_bass;
        vs->EmitChange("AppFrtTbhdxExtBass", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetAppCtrTbhdxSpkSizeRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->app_ctr_tbhdx_spk_size_range_.min,
        "Max", "u", vs->app_ctr_tbhdx_spk_size_range_.max);
}

int VirtualXSoundX::PropertyGetAppCtrTbhdxSpkSize(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "u", vs->app_ctr_tbhdx_spk_size_);
}

int VirtualXSoundX::PropertySetAppCtrTbhdxSpkSize(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t app_ctr_tbhdx_spk_size;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &app_ctr_tbhdx_spk_size);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->app_ctr_tbhdx_spk_size_range_, app_ctr_tbhdx_spk_size) == 0) {
        vs->effect_controller_->SaveToDB(kVsAppCtrTbhdxSpkSize, static_cast<int>(app_ctr_tbhdx_spk_size));
        vs->app_ctr_tbhdx_spk_size_ = app_ctr_tbhdx_spk_size;
        vs->EmitChange("AppCtrTbhdxSpkSize", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetAppCtrTbhdxGainRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->app_ctr_tbhdx_gain_range_.min,
        "Max", "d", vs->app_ctr_tbhdx_gain_range_.max);
}

int VirtualXSoundX::PropertyGetAppCtrTbhdxGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->app_ctr_tbhdx_gain_);
}

int VirtualXSoundX::PropertySetAppCtrTbhdxGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double app_ctr_tbhdx_gain;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &app_ctr_tbhdx_gain);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->app_ctr_tbhdx_gain_range_, app_ctr_tbhdx_gain) == 0) {
        vs->effect_controller_->SaveToDB(kVsAppCtrTbhdxGain, static_cast<double>(app_ctr_tbhdx_gain));
        vs->app_ctr_tbhdx_gain_ = app_ctr_tbhdx_gain;
        vs->EmitChange("AppCtrTbhdxGain", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetAppCtrTbhdxHprRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->app_ctr_tbhdx_hpr_range_.min,
        "Max", "d", vs->app_ctr_tbhdx_hpr_range_.max);
}

int VirtualXSoundX::PropertyGetAppCtrTbhdxHpr(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->app_ctr_tbhdx_hpr_);
}

int VirtualXSoundX::PropertySetAppCtrTbhdxHpr(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double app_ctr_tbhdx_hpr;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &app_ctr_tbhdx_hpr);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->app_ctr_tbhdx_hpr_range_, app_ctr_tbhdx_hpr) == 0) {
        vs->effect_controller_->SaveToDB(kVsAppCtrTbhdxHpr, static_cast<double>(app_ctr_tbhdx_hpr));
        vs->app_ctr_tbhdx_hpr_ = app_ctr_tbhdx_hpr;
        vs->EmitChange("AppCtrTbhdxHpr", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetAppCtrTbhdxExtBassRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->app_ctr_tbhdx_ext_bass_range_.min,
        "Max", "d", vs->app_ctr_tbhdx_ext_bass_range_.max);
}

int VirtualXSoundX::PropertyGetAppCtrTbhdxExtBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->app_ctr_tbhdx_ext_bass_);
}

int VirtualXSoundX::PropertySetAppCtrTbhdxExtBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double app_ctr_tbhdx_ext_bass;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &app_ctr_tbhdx_ext_bass);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->app_ctr_tbhdx_ext_bass_range_, app_ctr_tbhdx_ext_bass) == 0) {
        vs->effect_controller_->SaveToDB(kVsAppCtrTbhdxExtBass, static_cast<double>(app_ctr_tbhdx_ext_bass));
        vs->app_ctr_tbhdx_ext_bass_ = app_ctr_tbhdx_ext_bass;
        vs->EmitChange("AppCtrTbhdxExtBass", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetAppSurTbhdxSpkSizeRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->app_sur_tbhdx_spk_size_range_.min,
        "Max", "u", vs->app_sur_tbhdx_spk_size_range_.max);
}

int VirtualXSoundX::PropertyGetAppSurTbhdxSpkSize(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "u", vs->app_sur_tbhdx_spk_size_);
}

int VirtualXSoundX::PropertySetAppSurTbhdxSpkSize(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t app_sur_tbhdx_spk_size;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &app_sur_tbhdx_spk_size);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->app_sur_tbhdx_spk_size_range_, app_sur_tbhdx_spk_size) == 0) {
        vs->effect_controller_->SaveToDB(kVsAppSurTbhdxSpkSize, static_cast<int>(app_sur_tbhdx_spk_size));
        vs->app_sur_tbhdx_spk_size_ = app_sur_tbhdx_spk_size;
        vs->EmitChange("AppSurTbhdxSpkSize", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetAppSurTbhdxGainRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->app_sur_tbhdx_gain_range_.min,
        "Max", "d", vs->app_sur_tbhdx_gain_range_.max);
}

int VirtualXSoundX::PropertyGetAppSurTbhdxGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->app_sur_tbhdx_gain_);
}

int VirtualXSoundX::PropertySetAppSurTbhdxGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double app_sur_tbhdx_gain;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &app_sur_tbhdx_gain);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->app_sur_tbhdx_gain_range_, app_sur_tbhdx_gain) == 0) {
        vs->effect_controller_->SaveToDB(kVsAppSurTbhdxGain, static_cast<double>(app_sur_tbhdx_gain));
        vs->app_sur_tbhdx_gain_ = app_sur_tbhdx_gain;
        vs->EmitChange("AppSurTbhdxGain", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetAppSurTbhdxHprRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->app_sur_tbhdx_hpr_range_.min,
        "Max", "d", vs->app_sur_tbhdx_hpr_range_.max);
}

int VirtualXSoundX::PropertyGetAppSurTbhdxHpr(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->app_sur_tbhdx_hpr_);
}

int VirtualXSoundX::PropertySetAppSurTbhdxHpr(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double app_sur_tbhdx_hpr;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &app_sur_tbhdx_hpr);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->app_sur_tbhdx_hpr_range_, app_sur_tbhdx_hpr) == 0) {
        vs->effect_controller_->SaveToDB(kVsAppSurTbhdxHpr, static_cast<double>(app_sur_tbhdx_hpr));
        vs->app_sur_tbhdx_hpr_ = app_sur_tbhdx_hpr;
        vs->EmitChange("AppSurTbhdxHpr", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetAppSurTbhdxExtBassRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->app_sur_tbhdx_ext_bass_range_.min,
        "Max", "d", vs->app_sur_tbhdx_ext_bass_range_.max);
}

int VirtualXSoundX::PropertyGetAppSurTbhdxExtBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->app_sur_tbhdx_ext_bass_);
}

int VirtualXSoundX::PropertySetAppSurTbhdxExtBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double app_sur_tbhdx_ext_bass;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &app_sur_tbhdx_ext_bass);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->app_sur_tbhdx_ext_bass_range_, app_sur_tbhdx_ext_bass) == 0) {
        vs->effect_controller_->SaveToDB(kVsAppSurTbhdxExtBass, static_cast<double>(app_sur_tbhdx_ext_bass));
        vs->app_sur_tbhdx_ext_bass_ = app_sur_tbhdx_ext_bass;
        vs->EmitChange("AppSurTbhdxExtBass", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetAppSubTbhdxSpkSizeRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "u", vs->app_sub_tbhdx_spk_size_range_.min,
        "Max", "u", vs->app_sub_tbhdx_spk_size_range_.max);
}

int VirtualXSoundX::PropertyGetAppSubTbhdxSpkSize(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "u", vs->app_sub_tbhdx_spk_size_);
}

int VirtualXSoundX::PropertySetAppSubTbhdxSpkSize(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    uint32_t app_sub_tbhdx_spk_size;
    int r = 0;
    r = sd_bus_message_read(reply, "u", &app_sub_tbhdx_spk_size);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->app_sub_tbhdx_spk_size_range_, app_sub_tbhdx_spk_size) == 0) {
        vs->effect_controller_->SaveToDB(kVsAppSubTbhdxSpkSize, static_cast<int>(app_sub_tbhdx_spk_size));
        vs->app_sub_tbhdx_spk_size_ = app_sub_tbhdx_spk_size;
        vs->EmitChange("AppSubTbhdxSpkSize", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetAppSubTbhdxGainRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->app_sub_tbhdx_gain_range_.min,
        "Max", "d", vs->app_sub_tbhdx_gain_range_.max);
}

int VirtualXSoundX::PropertyGetAppSubTbhdxGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->app_sub_tbhdx_gain_);
}

int VirtualXSoundX::PropertySetAppSubTbhdxGain(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double app_sub_tbhdx_gain;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &app_sub_tbhdx_gain);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->app_sub_tbhdx_gain_range_, app_sub_tbhdx_gain) == 0) {
        vs->effect_controller_->SaveToDB(kVsAppSubTbhdxGain, static_cast<double>(app_sub_tbhdx_gain));
        vs->app_sub_tbhdx_gain_ = app_sub_tbhdx_gain;
        vs->EmitChange("AppSubTbhdxGain", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetAppSubTbhdxHprRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->app_sub_tbhdx_hpr_range_.min,
        "Max", "d", vs->app_sub_tbhdx_hpr_range_.max);
}

int VirtualXSoundX::PropertyGetAppSubTbhdxHpr(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->app_sub_tbhdx_hpr_);
}

int VirtualXSoundX::PropertySetAppSubTbhdxHpr(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double app_sub_tbhdx_hpr;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &app_sub_tbhdx_hpr);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->app_sub_tbhdx_hpr_range_, app_sub_tbhdx_hpr) == 0) {
        vs->effect_controller_->SaveToDB(kVsAppSubTbhdxHpr, static_cast<double>(app_sub_tbhdx_hpr));
        vs->app_sub_tbhdx_hpr_ = app_sub_tbhdx_hpr;
        vs->EmitChange("AppSubTbhdxHpr", r);
    }
    return r;
}
int VirtualXSoundX::PropertyGetAppSubTbhdxExtBassRange(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "a{sv}", 2,
        "Min", "d", vs->app_sub_tbhdx_ext_bass_range_.min,
        "Max", "d", vs->app_sub_tbhdx_ext_bass_range_.max);
}

int VirtualXSoundX::PropertyGetAppSubTbhdxExtBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    return sd_bus_message_append(reply, "d", vs->app_sub_tbhdx_ext_bass_);
}

int VirtualXSoundX::PropertySetAppSubTbhdxExtBass(
    sd_bus *UNUSED(bus), const char *UNUSED(path),
    const char *UNUSED(interface), const char *UNUSED(property),
    sd_bus_message *reply, void *userdata,
    sd_bus_error *error) {
    ADK_LOG_DEBUG("VirtualXSoundX::%s\n", __func__);
    VirtualXSoundX *vs = static_cast<VirtualXSoundX *>(userdata);

    double app_sub_tbhdx_ext_bass;
    int r = 0;
    r = sd_bus_message_read(reply, "d", &app_sub_tbhdx_ext_bass);
    if (r < 0) {
        return r;
    }
    if (vs->effect_controller_->InRange(vs->app_sub_tbhdx_ext_bass_range_, app_sub_tbhdx_ext_bass) == 0) {
        vs->effect_controller_->SaveToDB(kVsAppSubTbhdxExtBass, static_cast<double>(app_sub_tbhdx_ext_bass));
        vs->app_sub_tbhdx_ext_bass_ = app_sub_tbhdx_ext_bass;
        vs->EmitChange("AppSubTbhdxExtBass", r);
    }
    return r;
}
