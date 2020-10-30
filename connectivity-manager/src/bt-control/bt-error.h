/*
Copyright (c) 2020, The Linux Foundation. All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are
met:
    * Redistributions of source code must retain the above copyright
      notice, this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above
      copyright notice, this list of conditions and the following
      disclaimer in the documentation and/or other materials provided
      with the distribution.
    * Neither the name of The Linux Foundation nor the names of its
      contributors may be used to endorse or promote products derived
      from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#ifndef CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BT_ERROR_H_
#define CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BT_ERROR_H_


//Error messages lists
  typedef struct BtErrorMessasge {
    const char* kErrorBtBluezNoValidDevice = "bt_bluez_no_valid_device";
    const char* kErrorBtBluezNoRemoteProfile  = "bt_bluez_no_remote_profiles";
    const char* kErrorBtBluezNoMediaEndpointsRegistered = "bt_bluez_no_media_endpoints_registered";
    const char* kErrorBtBluezNoPreviousA2dpConnection = "bt_bluez_no_previous_a2dp_connection";
    const char* kErrorBtBluezNoRemoteA2dpRoles = "bt_bluez_no_remote_a2dp_roles";
    const char* kErrorBtBluezGetPoweredCallFailed =  "bt_bluez_GetPowered_call_failed";
    const char* kErrorBtBluezSetSplitModeCallFailed = "bt_bluez_SetSplitMode_call_failed";
    const char* kErrorBtBluezSetPoweredCallFailed = "bt_bluez_SetPowered_call_failed";
    const char* kErrorBtBluezGetDiscoverableCallFailed = "bt_bluez_GetDiscoverable_call_failed";
    const char* kErrorBtBluezGetDiscoveringCallFailed = "bt_bluez_GetDiscovering_call_failed";
    const char* kErrorBtBluezSetDiscoverableBtNotEnabled = "bt_bluez_set_discoverable_bt_not_enabled";
    const char* kErrorBtBluezMakeDiscoverableInvalid = "bt_bluez_parameter_make_discoverable_invalid parameter";
    const char* kErrorBtBluezExitDiscoverableBtNotEnabled = "bt_bluez_exit_discoverable_not_enabled";
    const char* kErrorBtBluezNotEnabled = "bt_bluez_not_enabled";
    const char* kErrorBtBluezInvalidAddress = "bt_bluez_invalid_address";
    const char* kErrorBtBluezDeviceNotInInterfaceList = "bt_bluez_device_not_in_interface_list";
    const char* kErrorBtBluezDeviceAlreadyPaired = "bt_bluez_device_already_paired";
    const char* kErrorBtBluezLastConnectedPeerDeviceEntryMissing = "bt_bluez_last_connected_peer_device_entry_missing";
    const char* kErrorBtBluezLastConnectedPeerDeviceEmpty = "bt_bluez_last_connected_peer_device_empty";
    const char* kErrorBtBluezDeviceAlreadyConnected = "bt_bluez_device_already_connected";
    const char* kErrorBtBluezDeviceObjectNotCreated = "bt_bluez_device_object_not_created";
    const char* kErrorBtBluezDeviceNotConnected  = "bt_bluez_device_not_connected";
    const char* kErrorBtBluezDeviceNotPaired = "bt_bluez_device_not_paired";
    const char* kErrorBtBluezNoBtNameInMessage  = "bt_bluez_no_name_in_message";
    const char* kErrorBtBluezGetRemoteNameCallFailed = "bt_bluez_GetRemoteName_call_failed";
    const char* kErrorBtBluezSetAliasCallFailed = "bt_bluez_SetAlias_call_failed";
    const char* kErrorBtBluezInvalidParameter = "bt_bluez_invalid_parameter";
    const char* kErrorBtBluezDeviceAlreadyConnecting = "bt_device_already_connecting";
    const char* kErrorBtBluezRegistered = "bt_bluez_service_registered";
    const char* kErrorBtBluezUnregistered = "bt_bluez_service_unregistered";
    const char* kErrorBtConnectionInProgress = "bt_connection_in_progress";
    const char* kErrorBtBluezLastA2DPConnectedUUIDNotReady = "bt_bluez_last_connected_a2dp_uuid_not_available";
    const char* kErrorBtBluzConnectionTimeout = "bt_bluez_connection_timeout";
    const char* kErrorBtBluezConnectionFailed = "bt_bluez_connection_failed";
    const char* kErrorBtOfonoDialVoiceCallFailed = "bt_ofono_dial_voice_call_failed";
    const char* kErrorBtOfonoNoNumberInMessage  = "bt_ofono_no_number_in_message";
    const char* kErrorBtOfonoVoiceCallHandlingFailed  = "bt_ofono_voicecall_handling_failed";
   } BtErrorMessasge;

#endif  // CONNECTIVITY_MANAGER_SRC_BT_CONTROL_BT_ERROR_H_
