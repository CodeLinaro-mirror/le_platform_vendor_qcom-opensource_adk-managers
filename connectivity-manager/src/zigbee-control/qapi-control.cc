/*
 * Copyright (c) 2018-2019, The Linux Foundation. All rights reserved.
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
#include "qapi-control.h"
extern "C" {
#include "qapi/qapi.h"
#include "qapi/qapi_zb.h"
#include "qapi/qapi_zb_aps.h"
#include "qapi/qapi_zb_bdb.h"
#include "qapi/qapi_zb_cl.h"
#include "qapi/qapi_zb_zdp.h"
}

#include <cstring>
#include <fstream>
#include <memory>
#include <random>

#include "adk/log.h"

#define DEV_ID_LIST_SIZE (8)
#define MSGQ_MSG_SIZE (2000)
#define MSGQ_MAX_NUM_MSG (10)

/* Channel mask used when forming a network. */
#define FORM_CHANNEL_MASK (0x07FFF800)

/* Capability falgs used for coordinators. */
#define COORDINATOR_CAPABILITIES (QAPI_MAC_CAPABILITY_FULL_FUNCTION | QAPI_MAC_CAPABILITY_MAINS_POWER | QAPI_MAC_CAPABILITY_RX_ON_IDLE | QAPI_MAC_CAPABILITY_ALLOCATE_ADDR)

/* Default ZigBee Link Key used during commissioning. */
#define DEFAULT_ZIGBEE_LINK_KEY \
    { 'Z', 'i', 'g', 'B', 'e', 'e', 'A', 'l', 'l', 'i', 'a', 'n', 'c', 'e', '0', '9' }

/* Duration for which permit joining needs to be on */
#define PERMIT_JOIN_DURATION (100)

/* Maximum attributes per cluster */
#define MAX_ATTRIBUTES_PER_CLUSTER (20)

/* Maximum attributes discovered per discovery */
#define MAXIMUM_DISCOVER_LENGTH (16)

/* Local endpoint address */
#define LOCAL_ENDPOINT_ADDR (0x01)

/* Local endpoint version */
#define LOCAL_ENDPOINT_VER (0x01)
static const uint16_t ZigbeeControlClusterList[] = {
    QAPI_ZB_CL_CLUSTER_ID_IDENTIFY,
    QAPI_ZB_CL_CLUSTER_ID_GROUPS,
    QAPI_ZB_CL_CLUSTER_ID_ONOFF,
    QAPI_ZB_CL_CLUSTER_ID_LEVEL_CONTROL,
    QAPI_ZB_CL_CLUSTER_ID_COLOR_CONTROL,
    QAPI_ZB_CL_CLUSTER_ID_THERMOSTAT};

static const uint16_t BaseServerClusterList[] = {
    QAPI_ZB_CL_CLUSTER_ID_BASIC,
    QAPI_ZB_CL_CLUSTER_ID_IDENTIFY};

static const uint16_t ColorDimmableLightSwitchClientClusterList[] = {
    QAPI_ZB_CL_CLUSTER_ID_BASIC,
    QAPI_ZB_CL_CLUSTER_ID_IDENTIFY,
    QAPI_ZB_CL_CLUSTER_ID_GROUPS,
    QAPI_ZB_CL_CLUSTER_ID_SCENES,
    QAPI_ZB_CL_CLUSTER_ID_ONOFF,
    QAPI_ZB_CL_CLUSTER_ID_LEVEL_CONTROL,
    QAPI_ZB_CL_CLUSTER_ID_COLOR_CONTROL};

/* Security information used by the demo when joining or forming a network. */
const static qapi_ZB_Security_t Default_ZB_Secuity =
    {
        QAPI_ZB_SECURITY_LEVEL_NONE_E, /* Security level 0.       */
        true,                          /* Use Insecure Rejoin.    */
        0,                             /* Trust center address.   */
        DEFAULT_ZIGBEE_LINK_KEY,       /* Preconfigured Link Key. */
        {0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7,
            0xD8, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF}, /* Distributed global key. */
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},    /* Network Key.            */
};

void QSServerEventCb(uint32_t eventId, void *UNUSED(param)) {
    switch (eventId) {
        case QAPI_QS_EVENT_TARGET_ASSERT:
            ADK_LOG_INFO("Warning: Target assert and Server exit.");
            break;
        case QAPI_QS_EVENT_SERVER_EXIT:
            ADK_LOG_INFO("Warning: Server exit.");
            break;
        default:
            break;
    }
}
static std::shared_ptr<QapiControl> qapi_control_context;
static WriteAttType last_attribute_write;
static std::string persist_file_path_;
static bool use_persist_;

std::shared_ptr<QapiControl> QapiControl::Create(bool use_persist, const std::string &persist_path) {
    std::shared_ptr<QapiControl> factory_qapi_control(new QapiControl());

    // If the initialisation failed then return a nullptr object.
    if (!factory_qapi_control->SetupIotdConnection()) {
        return {};
    }
    use_persist_ = use_persist;
    persist_file_path_ = persist_path;
    if (!factory_qapi_control->Initialise()) {
        return {};
    }
    qapi_control_context = factory_qapi_control;
    return factory_qapi_control;
}
static void ZB_CL_Event_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    const qapi_ZB_CL_Event_Data_t *pEvtData,
    uint32_t cbParam);
static void ZCL_Identify_Server_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    qapi_ZB_CL_Identify_Server_Event_Data_t *pEvtData,
    uint32_t cbParam);
static void ZCL_Identify_Client_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    qapi_ZB_CL_Identify_Client_Event_Data_t *pEvtData,
    uint32_t cbParam);
static void ZCL_Basic_Client_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    qapi_ZB_CL_Basic_Client_Event_Data_t *pEvtData,
    uint32_t cbParam);
static void ZCL_Groups_Client_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    qapi_ZB_CL_Groups_Client_Event_Data_t *pEvtData,
    uint32_t cbParam);
static void ZCL_Scenes_Client_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    qapi_ZB_CL_Scenes_Client_Event_Data_t *pEvtData,
    uint32_t cbParam);
static void ZCL_OnOff_Client_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    qapi_ZB_CL_OnOff_Client_Event_Data_t *pEvtData,
    uint32_t cbParam);
static void ZCL_LevelControl_Client_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    qapi_ZB_CL_LevelControl_Client_Event_Data_t *pEvtData,
    uint32_t cbParam);
static void ZCL_ColorControl_Client_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    qapi_ZB_CL_ColorControl_Client_Event_Data_t *pEvtData,
    uint32_t cbParam);
static void ZCL_Thermostat_Client_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    qapi_ZB_CL_Thermostat_Client_Event_Data_t *pEvtData,
    uint32_t cbParam);
static void ZB_CL_Event_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    const qapi_ZB_CL_Event_Data_t *pEvtData,
    uint32_t cbParam);

static void ZB_Persist_Notify_CB(qapi_ZB_Handle_t ZB_Handle, uint32_t CB_Param);

static void ZB_Event_CB(qapi_ZB_Handle_t , const qapi_ZB_Event_t *ZB_Event, uint32_t ) {
    switch (ZB_Event->Event_Type) {
        case QAPI_ZB_EVENT_TYPE_FORM_CONFIRM_E: {
            ADK_LOG_INFO("Form confirm:");
            ADK_LOG_INFO("  Status:  %d", ZB_Event->Event_Data.Form_Confirm.Status);
            ADK_LOG_INFO("  Channel: %d", ZB_Event->Event_Data.Form_Confirm.ActiveChannel);
            bool status = (ZB_Event->Event_Data.Form_Confirm.Status == 0) ? true : false;
            QapiFormedData formed_data(status, ZB_Event->Event_Data.Form_Confirm.ActiveChannel);
            formed_data.type = CallbackType::kQapiFormed;
            qapi_control_context->qapi_callback_(CallbackType::kQapiFormed, &formed_data);
            break;
        }
        case QAPI_ZB_EVENT_TYPE_JOIN_CONFIRM_E: {
            ADK_LOG_INFO("Join confirm:");
            ADK_LOG_INFO("  Status:  %d", ZB_Event->Event_Data.Join_Confirm.Status);
            ADK_LOG_INFO("  Channel: %d", ZB_Event->Event_Data.Join_Confirm.ActiveChannel);
            QapiJoinResponse join_data;
            join_data.type = CallbackType::kQapiJoinResponse;
            join_data.status_ = ZB_Event->Event_Data.Join_Confirm.Status;
            qapi_control_context->qapi_callback_(CallbackType::kQapiJoinResponse, &join_data);
            break;
        }
        case QAPI_ZB_EVENT_TYPE_RECONNECT_CONFIRM_E: {
            ADK_LOG_INFO("Reconnect confirm:");
            ADK_LOG_INFO("  Status:  %d", ZB_Event->Event_Data.Reconnect_Confirm.Status);
            ADK_LOG_INFO("  Channel: %d", ZB_Event->Event_Data.Reconnect_Confirm.NwkAddress);
            QapiJoinResponse join_data;
            join_data.type = CallbackType::kQapiJoinResponse;
            join_data.status_ = ZB_Event->Event_Data.Reconnect_Confirm.Status;
            qapi_control_context->qapi_callback_(CallbackType::kQapiJoinResponse, &join_data);
            break;
        }
        case QAPI_ZB_EVENT_TYPE_LEAVE_CONFIRM_E:

            break;

        case QAPI_ZB_EVENT_TYPE_LEAVE_IND_E:
            ADK_LOG_INFO("QAPI_ZB_EVENT_TYPE_LEAVE_IND_E");
            ADK_LOG_INFO("ExtendedAddress :%08X%08X", (uint32_t)(ZB_Event->Event_Data.Leave_Ind.ExtendedAddress >> 32), (uint32_t)(ZB_Event->Event_Data.Leave_Ind.ExtendedAddress));
            ADK_LOG_INFO("NwkAddress :0x%04X", ZB_Event->Event_Data.Leave_Ind.NwkAddress);
            ADK_LOG_INFO("Rejoin :0x%02X", ZB_Event->Event_Data.Leave_Ind.Rejoin);
            break;

        case QAPI_ZB_EVENT_TYPE_FACTORY_RESET_E:
            break;

        default:
            break;
    }
}
static void ZB_ZDP_Event_CB(qapi_ZB_Handle_t ZB_Handle, const qapi_ZB_ZDP_Event_t *pZbZDPEvent, uint32_t UNUSED(CB_Param)) {
    if ((ZB_Handle != NULL) && (pZbZDPEvent != NULL)) {
        switch (pZbZDPEvent->Event_Type) {
            case QAPI_ZB_ZDP_EVENT_TYPE_DEVICE_ANNCE_E: {
                ADK_LOG_INFO("Device Annce:\n");
                ADK_LOG_INFO("  ExtendedAddress: %08X%08X\n", (uint32_t)(pZbZDPEvent->Event_Data.Device_Annce.IEEEAddr >> 32), (uint32_t)(pZbZDPEvent->Event_Data.Device_Annce.IEEEAddr));
                ADK_LOG_INFO("  NetworkAddress:  0x%04X\n", pZbZDPEvent->Event_Data.Device_Annce.NwkAddr);
                ADK_LOG_INFO("  Capability:      0x%02X\n", pZbZDPEvent->Event_Data.Device_Annce.Capability);

                QapiDeviceAnnouncement device_announcement_data(pZbZDPEvent->Event_Data.Device_Annce.IEEEAddr, pZbZDPEvent->Event_Data.Device_Annce.NwkAddr, pZbZDPEvent->Event_Data.Device_Annce.Capability);
                device_announcement_data.type = CallbackType::kQapiDeviceAnnouncement;
                qapi_control_context->qapi_callback_(CallbackType::kQapiDeviceAnnouncement, &device_announcement_data);
                break;
            }
            case QAPI_ZB_ZDP_EVENT_TYPE_ACTIVE_EP_RSP_E: {
                uint8_t idx = 0;
                const qapi_ZB_ZDP_Active_EP_Rsp_t *pData = &(pZbZDPEvent->Event_Data.Active_EP_Rsp);

                ADK_LOG_INFO("ZB ZDP Active EP Rsp:");
                ADK_LOG_INFO("  Status: %d", pData->Status);
                if (pData->Status == QAPI_OK) {
                    QapiActiveEndpointResponse cb_data;
                    cb_data.ActiveEPCount = pData->ActiveEPCount;
                    cb_data.network_address_ = pData->NwkAddrOfInterest;
                    ADK_LOG_INFO("  Nwk Addr: 0x%04X", pData->NwkAddrOfInterest);
                    ADK_LOG_INFO("  Active EP Count: %d", pData->ActiveEPCount);
                    ADK_LOG_INFO("  Active EPs:");
                    for (idx = 0; idx < pData->ActiveEPCount; idx++) {
                        ADK_LOG_INFO("  %d", pData->ActiveEPList[idx]);
                        cb_data.ActiveEPList.push_back(pData->ActiveEPList[idx]);
                    }
                    cb_data.type = CallbackType::kQapiActiveEndpointResponse;
                    qapi_control_context->qapi_callback_(CallbackType::kQapiActiveEndpointResponse, &cb_data);
                }
                break;
            }
            case QAPI_ZB_ZDP_EVENT_TYPE_SIMPLE_DESC_RSP_E: {
                uint8_t idx = 0;
                const qapi_ZB_ZDP_Simple_Desc_Rsp_t *pData = &(pZbZDPEvent->Event_Data.Simple_Desc_Rsp);

                ADK_LOG_INFO("ZB ZDP Simple Desc Rsp:");
                ADK_LOG_INFO("  Status: %d", pData->Status);
                if (pData->Status == QAPI_OK) {
                    QapiSimpleDescriptorResponse response_data;

                    ADK_LOG_INFO("  Nwk Addr: 0x%04X", pData->NwkAddrOfInterest);
                    ADK_LOG_INFO("  EP Addr: %d", pData->SimpleDescriptor.Endpoint);
                    ADK_LOG_INFO("  Dev ID: %d", pData->SimpleDescriptor.DeviceIdentifier);
                    ADK_LOG_INFO("  Dev ver: %d", pData->SimpleDescriptor.DeviceVersion);
                    ADK_LOG_INFO("  Server Cluster Count: %d", pData->SimpleDescriptor.InputClusterCount);
                    for (idx = 0; idx < pData->SimpleDescriptor.InputClusterCount; idx++) {
                        ADK_LOG_INFO("    Cluster Id: 0x%04X", pData->SimpleDescriptor.InputClusterList[idx]);
                        response_data.InputClusterList.push_back(pData->SimpleDescriptor.InputClusterList[idx]);
                    }
                    ADK_LOG_INFO("  Client Cluster Count: %d", pData->SimpleDescriptor.OutputClusterCount);
                    for (idx = 0; idx < pData->SimpleDescriptor.OutputClusterCount; idx++) {
                        ADK_LOG_INFO("    Cluster Id: 0x%04X", pData->SimpleDescriptor.OutputClusterList[idx]);
                        response_data.OutputClusterList.push_back(pData->SimpleDescriptor.OutputClusterList[idx]);
                    }
                    response_data.network_address_ = pData->NwkAddrOfInterest;
                    response_data.Endpoint = pData->SimpleDescriptor.Endpoint;
                    response_data.DeviceIdentifier = pData->SimpleDescriptor.DeviceIdentifier;
                    response_data.DeviceVersion = pData->SimpleDescriptor.DeviceVersion;
                    response_data.InputClusterCount = pData->SimpleDescriptor.InputClusterCount;
                    response_data.OutputClusterCount = pData->SimpleDescriptor.OutputClusterCount;

                    response_data.type = CallbackType::kQapiSimpleDescriptorResponse;
                    qapi_control_context->qapi_callback_(CallbackType::kQapiSimpleDescriptorResponse, &response_data);
                }
                break;
            }

            default:
                ADK_LOG_INFO("ZB ZDP Event Unknown: %d", pZbZDPEvent->Event_Type);
                break;
        }
    }
}
bool QapiControl::SetupIotdConnection() {
    ADK_LOG_INFO("QapiControl::Initialise()");
    memset(&zigbee_handle_, 0, sizeof(qapi_ZB_Handle_t));
    char fname[] ="/iotdq";
    auto retval_init = qapi_Qs_Init(fname, MSGQ_MSG_SIZE, MSGQ_MAX_NUM_MSG);
    ADK_LOG_INFO("qapi_Qs_Init retval: %d", retval_init);
    if (retval_init != 0) {
        return false;
    }
    /* register server event callback to monitor server exception */
    auto retval_CB = qapi_Qs_Register_Cb(QSServerEventCb, 0);
    ADK_LOG_INFO("qapi_Qs_Register_Cb retval: %d", retval_CB);
    if (retval_init != 0) {
        return false;
    }
    qapi_FW_Ver_t info;
    if (qapi_Get_FW_Ver(&info) == QAPI_OK) {
        ADK_LOG_INFO("QAPI Ver: %d.%d.%d\n",
            (info.qapi_Version_Number & __QAPI_VERSION_MAJOR_MASK) >> __QAPI_VERSION_MAJOR_SHIFT,
            (info.qapi_Version_Number & __QAPI_VERSION_MINOR_MASK) >> __QAPI_VERSION_MINOR_SHIFT,
            (info.qapi_Version_Number & __QAPI_VERSION_NIT_MASK) >> __QAPI_VERSION_NIT_SHIFT);
        ADK_LOG_INFO("CRM  Num: %d\n", info.crm_Build_Number);
    } else {
        ADK_LOG_ERROR("Unable to qapi_Get_FW_Ver");
        return false;
    }
    return true;
}
bool QapiControl::Initialise() {
    auto status = qapi_ZB_Initialize(&zigbee_handle_, ZB_Event_CB, 0);
    ADK_LOG_INFO("status = %d", status);
    if (status != QAPI_OK) {
        ADK_LOG_ERROR("qapi_ZB_Initialize != QAPI_OK");
        return false;
    }

    uint64_t extended_address;
    if (qapi_ZB_Get_Extended_Address(zigbee_handle_, &extended_address) != QAPI_OK) {
        ADK_LOG_ERROR("Could not get Extended Address");
        return false;
    }
    // if the extended address is 0 set it to a value
    if (extended_address == 0) {
        ADK_LOG_INFO("ZB: Invalid extended address, generating one!");
        uint64_t new_extended_address;
        // Generate a 64 bit extended address
        std::random_device engine_seed;
        std::mt19937_64 random_number_engine(engine_seed());

        std::uniform_int_distribution<uint64_t> dist(1, UINT64_MAX);
        new_extended_address = dist(random_number_engine);
        ADK_LOG_INFO("new generated extended address: %08X%08X\n", (uint32_t)(new_extended_address >> 32), (uint32_t)new_extended_address);
        if (new_extended_address != 0) {
            if (qapi_ZB_Set_Extended_Address(zigbee_handle_, new_extended_address) != QAPI_OK) {
                ADK_LOG_ERROR("Could not Set Extended Address");
                return false;
            }
            if (qapi_ZB_Get_Extended_Address(zigbee_handle_, &extended_address) != QAPI_OK) {
                ADK_LOG_ERROR("Could not get Extended Address after setting it");
                return false;
            }
        } else {
            ADK_LOG_ERROR("Unable to generate extended address");
            return false;
        }
    }
    ADK_LOG_INFO("ZigBee stack initialized.\n");
    ADK_LOG_INFO("   Extended Address: %08X%08X\n", (uint32_t)(extended_address >> 32), (uint32_t)extended_address);

    ADK_LOG_INFO("Registering ZDP Callback");
    auto Result = qapi_ZB_ZDP_Register_Callback(zigbee_handle_, ZB_ZDP_Event_CB, 0);
    ADK_LOG_INFO("Result = %d", Result);
    if (Result != QAPI_OK) {
        ADK_LOG_ERROR("qapi_ZB_ZDP_Register_Callback != QAPI_OK");
        return false;
    }
    ADK_LOG_INFO("Setting Trust center key requirement disable.");
    uint8_t AttrIndex = 1;
    uint16_t AttrLength = 1;
    uint8_t AttrValue = 0;
    auto BDB_Set_Result = qapi_ZB_BDB_Set_Request(zigbee_handle_, QAPI_ZB_BDB_ATTRIBUTE_ID_BDB_TC_REQUIRE_KEY_EXCHANGE_E, AttrIndex, AttrLength, &AttrValue);
    if (BDB_Set_Result == QAPI_OK) {
        ADK_LOG_INFO("qapi_ZB_BDB_Set_Request");
    } else {
        ADK_LOG_INFO("qapi_ZB_BDB_Set_Request FAILED");
        return false;
    }
    if (SetupEndpoint() != QAPI_OK) {
        ADK_LOG_ERROR("Unable to setup Endpoints");
        return false;
    }
    if (use_persist_) {
        if (!RestorePersistentData()) {
            ADK_LOG_ERROR("Could not restore data");
        }
    }
    if (qapi_ZB_Register_Persist_Notify_CB(zigbee_handle_, ZB_Persist_Notify_CB, persist_handle_) != QAPI_OK) {
        ADK_LOG_ERROR("Unable to register persistent notify callback");
        return false;
    }

    return true;
}

qbool_t QapiControl::SetupEndpoint(void) {
    qapi_ZB_APS_Add_Endpoint_t epInfo;
    qapi_Status_t res;

    memset(&epInfo, 0, sizeof(qapi_ZB_APS_Add_Endpoint_t));
    epInfo.Endpoint = LOCAL_ENDPOINT_ADDR;
    epInfo.Version = LOCAL_ENDPOINT_VER;
    epInfo.DeviceId = QAPI_ZB_CL_DEVICE_ID_COLOR_DIMMER_SWITCH;
    epInfo.OutputClusterCount = sizeof(ColorDimmableLightSwitchClientClusterList) / sizeof(uint16_t);
    epInfo.OutputClusterList = ColorDimmableLightSwitchClientClusterList;
    epInfo.InputClusterCount = sizeof(BaseServerClusterList) / sizeof(uint16_t);
    epInfo.InputClusterList = BaseServerClusterList;
    epInfo.BDBCommissioningGroupId = QAPI_ZB_BDB_COMMISSIONING_DFAULT_GROUP_ID;
    epInfo.BDBCommissioningMode = QAPI_ZB_BDB_COMMISSIONING_MODE_DEFAULT;
    epInfo.ProfileId = QAPI_ZB_CL_PROFILE_ID_HOME_AUTOMATION;

    clientClusterHandles_[APP_ZB_Server_Cluster_Identify] =
        CreateServerClusterIdentify(epInfo.Endpoint);
    clientClusterHandles_[APP_ZB_Client_Cluster_Basic] =
        CreateClientClusterBasic(epInfo.Endpoint);
    clientClusterHandles_[APP_ZB_Client_Cluster_Identify] =
        CreateClientClusterIdentify(epInfo.Endpoint);
    clientClusterHandles_[APP_ZB_Client_Cluster_Groups] =
        CreateClientClusterGroups(epInfo.Endpoint);
    clientClusterHandles_[APP_ZB_Client_Cluster_Scenes] =
        CreateClientClusterScenes(epInfo.Endpoint);
    clientClusterHandles_[APP_ZB_Client_Cluster_OnOff] =
        CreateClientClusterOnOff(epInfo.Endpoint);
    clientClusterHandles_[APP_ZB_Client_Cluster_LevelControl] =
        CreateClientClusterLevelControl(epInfo.Endpoint);
    clientClusterHandles_[APP_ZB_Client_Cluster_ColorControl] =
        CreateClientClusterColorControl(epInfo.Endpoint);
    clientClusterHandles_[APP_ZB_Client_Cluster_Thermostat] =
        CreateClientClusterThermostat(epInfo.Endpoint);

    res = qapi_ZB_CL_Register_Callback(zigbee_handle_, ZB_CL_Event_CB, epInfo.Endpoint);
    if (res == QAPI_OK) {
        ADK_LOG_INFO("ZB: ZCL Event CB Registered successfully");
    } else {
        ADK_LOG_ERROR("ZB: qapi_ZB_CL_Register_Callback failed ");
    }

    /* Create the endpoint. */
    res = qapi_ZB_APS_Add_Endpoint(zigbee_handle_, &epInfo);
    if (res == QAPI_OK) {
        ADK_LOG_INFO("ZB: Endpoint created successfully");
    } else {
        ADK_LOG_ERROR("ZB: qapi_ZB_APS_Add_Endpoint failed ");
    }

    return res;
}

qapi_ZB_Cluster_t QapiControl::CreateServerClusterIdentify(uint8_t epAddr) {
    qapi_ZB_Cluster_t retVal = NULL;
    qapi_Status_t res;
    qapi_ZB_CL_Cluster_Info_t clusterInfo;
    qapi_ZB_CL_Attribute_t attrList[MAX_ATTRIBUTES_PER_CLUSTER];

    if (zigbee_handle_ != NULL) {
        memset(&clusterInfo, 0, sizeof(qapi_ZB_CL_Cluster_Info_t));
        clusterInfo.Endpoint = epAddr;
        clusterInfo.AttributeCount = MAX_ATTRIBUTES_PER_CLUSTER;
        clusterInfo.AttributeList = attrList;

        res = qapi_ZB_CL_Identify_Populate_Attributes(true, &(clusterInfo.AttributeCount), attrList);
        if (res == QAPI_OK) {
            res = qapi_ZB_CL_Identify_Create_Server(zigbee_handle_,
                &retVal,
                &clusterInfo,
                ZCL_Identify_Server_CB,
                epAddr);
            if (res != QAPI_OK) {
                ADK_LOG_ERROR("ZB: qapi_ZB_CL_Identify_Create_Server failed: %d", res);
                retVal = NULL;
            } else {
                ADK_LOG_INFO("ZB: Identify server cluster created");
            }
        } else {
            ADK_LOG_ERROR("ZB: qapi_ZB_CL_Identify_Populate_Attributes failed: %d", res);
        }
    } else {
        ADK_LOG_ERROR("ZB: stack was not initialised");
    }

    return retVal;
}

qapi_ZB_Cluster_t QapiControl::CreateClientClusterBasic(uint8_t epAddr) {
    qapi_ZB_Cluster_t retVal = NULL;
    qapi_Status_t res;
    qapi_ZB_CL_Cluster_Info_t clusterInfo;

    if (zigbee_handle_) {
        memset(&clusterInfo, 0, sizeof(qapi_ZB_CL_Cluster_Info_t));
        clusterInfo.Endpoint = epAddr;

        res = qapi_ZB_CL_Basic_Create_Client(zigbee_handle_, &retVal, &clusterInfo, ZCL_Basic_Client_CB, epAddr);
        if (res != QAPI_OK) {
            ADK_LOG_ERROR("ZB: qapi_ZB_CL_Basic_Create_Client failed %d", res);
            retVal = NULL;
        } else {
            ADK_LOG_INFO("ZB: Basic client cluster created");
        }
    } else {
        ADK_LOG_ERROR("ZB: stack was not initialised.");
    }

    return retVal;
}

qapi_ZB_Cluster_t QapiControl::CreateClientClusterIdentify(uint8_t epAddr) {
    qapi_ZB_Cluster_t retVal = NULL;
    qapi_Status_t res;
    qapi_ZB_CL_Cluster_Info_t clusterInfo;

    if (zigbee_handle_ != NULL) {
        memset(&clusterInfo, 0, sizeof(qapi_ZB_CL_Cluster_Info_t));
        clusterInfo.Endpoint = epAddr;

        res = qapi_ZB_CL_Identify_Create_Client(zigbee_handle_, &retVal, &clusterInfo, ZCL_Identify_Client_CB, epAddr);
        if (res != QAPI_OK) {
            ADK_LOG_ERROR("ZB: qapi_ZB_CL_Identify_Create_Client failed %d", res);
            retVal = NULL;
        } else {
            ADK_LOG_INFO("ZB: Identify client cluster created");
        }
    } else {
        ADK_LOG_ERROR("ZB: stack was not initialised.");
    }

    return retVal;
}

qapi_ZB_Cluster_t QapiControl::CreateClientClusterGroups(uint8_t epAddr) {
    qapi_ZB_Cluster_t retVal = NULL;
    qapi_Status_t res;
    qapi_ZB_CL_Cluster_Info_t clusterInfo;

    if (zigbee_handle_ != NULL) {
        memset(&clusterInfo, 0, sizeof(qapi_ZB_CL_Cluster_Info_t));
        clusterInfo.Endpoint = epAddr;

        res = qapi_ZB_CL_Groups_Create_Client(zigbee_handle_, &retVal, &clusterInfo, ZCL_Groups_Client_CB, epAddr);
        if (res != QAPI_OK) {
            ADK_LOG_ERROR("ZB: qapi_ZB_CL_Groups_Create_Client failed %d", res);
            retVal = NULL;
        } else {
            ADK_LOG_INFO("ZB: Groups client cluster created");
        }
    } else {
        ADK_LOG_ERROR("ZB: stack was not initialised.");
    }

    return retVal;
}

qapi_ZB_Cluster_t QapiControl::CreateClientClusterScenes(uint8_t epAddr) {
    qapi_ZB_Cluster_t retVal = NULL;
    qapi_Status_t res;
    qapi_ZB_CL_Cluster_Info_t clusterInfo;

    if (zigbee_handle_) {
        memset(&clusterInfo, 0, sizeof(qapi_ZB_CL_Cluster_Info_t));
        clusterInfo.Endpoint = epAddr;

        res = qapi_ZB_CL_Scenes_Create_Client(zigbee_handle_, &retVal, &clusterInfo, ZCL_Scenes_Client_CB, epAddr);
        if (res != QAPI_OK) {
            ADK_LOG_ERROR("ZB: qapi_ZB_CL_Scenes_Create_Client failed");
            retVal = NULL;
        } else {
            ADK_LOG_INFO("ZB: Scenes client cluster created");
        }
    } else {
        ADK_LOG_ERROR("ZB: stack was not initialised.");
    }

    return retVal;
}

qapi_ZB_Cluster_t QapiControl::CreateClientClusterOnOff(uint8_t epAddr) {
    qapi_ZB_Cluster_t retVal = NULL;
    qapi_Status_t res;
    qapi_ZB_CL_Cluster_Info_t clusterInfo;

    if (zigbee_handle_) {
        memset(&clusterInfo, 0, sizeof(qapi_ZB_CL_Cluster_Info_t));
        clusterInfo.Endpoint = epAddr;

        res = qapi_ZB_CL_OnOff_Create_Client(zigbee_handle_, &retVal, &clusterInfo, ZCL_OnOff_Client_CB, epAddr);
        if (res != QAPI_OK) {
            ADK_LOG_ERROR("ZB: qapi_ZB_CL_OnOff_Create_Client failed");
            retVal = NULL;
        } else {
            ADK_LOG_INFO("ZB: OnOff client cluster created");
        }
    } else {
        ADK_LOG_ERROR("ZB: stack was not initialised.");
    }

    return retVal;
}

qapi_ZB_Cluster_t QapiControl::CreateClientClusterLevelControl(uint8_t epAddr) {
    qapi_ZB_Cluster_t retVal = NULL;
    qapi_Status_t res;
    qapi_ZB_CL_Cluster_Info_t clusterInfo;

    if (zigbee_handle_) {
        memset(&clusterInfo, 0, sizeof(qapi_ZB_CL_Cluster_Info_t));
        clusterInfo.Endpoint = epAddr;

        res = qapi_ZB_CL_LevelControl_Create_Client(zigbee_handle_, &retVal, &clusterInfo, ZCL_LevelControl_Client_CB, epAddr);
        if (res != QAPI_OK) {
            ADK_LOG_ERROR("ZB: qapi_ZB_CL_LevelControl_Create_Client failed");
            retVal = NULL;
        } else {
            ADK_LOG_INFO("ZB: LevelControl client cluster created");
        }
    } else {
        ADK_LOG_ERROR("ZB: stack was not initialised.");
    }

    return retVal;
}

qapi_ZB_Cluster_t QapiControl::CreateClientClusterColorControl(uint8_t epAddr) {
    qapi_ZB_Cluster_t retVal = NULL;
    qapi_Status_t res;
    qapi_ZB_CL_Cluster_Info_t clusterInfo;

    if (zigbee_handle_) {
        memset(&clusterInfo, 0, sizeof(qapi_ZB_CL_Cluster_Info_t));
        clusterInfo.Endpoint = epAddr;

        res = qapi_ZB_CL_ColorControl_Create_Client(zigbee_handle_, &retVal, &clusterInfo, ZCL_ColorControl_Client_CB, epAddr);
        if (res != QAPI_OK) {
            ADK_LOG_ERROR("ZB: qapi_ZB_CL_ColorControl_Create_Client failed");
            retVal = NULL;
        } else {
            ADK_LOG_INFO("ZB: ColorControl client cluster created");
        }
    } else {
        ADK_LOG_ERROR("ZB: stack was not initialised.");
    }

    return retVal;
}

qapi_ZB_Cluster_t QapiControl::CreateClientClusterThermostat(uint8_t epAddr) {
    qapi_ZB_Cluster_t retVal = NULL;
    qapi_Status_t res;
    qapi_ZB_CL_Cluster_Info_t clusterInfo;

    if (zigbee_handle_) {
        memset(&clusterInfo, 0, sizeof(qapi_ZB_CL_Cluster_Info_t));
        clusterInfo.Endpoint = epAddr;

        res = qapi_ZB_CL_Thermostat_Create_Client(zigbee_handle_, &retVal, &clusterInfo, ZCL_Thermostat_Client_CB, epAddr);
        if (res != QAPI_OK) {
            ADK_LOG_ERROR("ZB: qapi_ZB_CL_Thermostat_Create_Client failed");
            retVal = NULL;
        } else {
            ADK_LOG_INFO("ZB: Thermostat client cluster created");
        }
    } else {
        ADK_LOG_ERROR("ZB: stack was not initialised.");
    }

    return retVal;
}

bool QapiControl::SetCallback(const QapiCallback &callback) {
    qapi_callback_ = callback;
    return true;
}

bool QapiControl::FormNetwork(uint32_t channel_mask) {
    qapi_ZB_NetworkConfig_t NetworkConfig;
    memset(&NetworkConfig, 0, sizeof(qapi_ZB_NetworkConfig_t));

    NetworkConfig.ExtendedPanId = 0ULL;
    NetworkConfig.StackProfile = QAPI_ZB_STACK_PROFILE_PRO_E;
    NetworkConfig.Page = 0;
    NetworkConfig.ChannelMask = channel_mask;
    NetworkConfig.ScanAttempts = 2;
    NetworkConfig.Capability = COORDINATOR_CAPABILITIES;
    QSOSAL_MemCopy_S(&(NetworkConfig.Security), sizeof(qapi_ZB_Security_t), &Default_ZB_Secuity, sizeof(qapi_ZB_Security_t));
    /* Overwrite the default security level and trust center address. */
    NetworkConfig.Security.Security_Level = QAPI_ZB_SECURITY_LEVEL_ENC_MIC32_E;
    NetworkConfig.Security.Trust_Center_Address = 0;

    auto status = qapi_ZB_Form(zigbee_handle_, &NetworkConfig);
    if (status != QAPI_OK) {
        QapiErrorData error_data(QapiErrorData::ErrorId::kGeneralError, "Form returned Error " + status);
        qapi_callback_(CallbackType::kQapiError, &error_data);
        return false;
    }
    return true;
}

bool QapiControl::RestorePersistentData() {
    std::ifstream file_size_check;
    uint32_t file_size;
    file_size_check.open(persist_file_path_, std::ios::binary | std::ios::ate);
    if (!file_size_check.is_open()) {
        ADK_LOG_ERROR("Could not get file size");
        return false;
    }

    file_size = file_size_check.tellg();
    if (file_size == 0) {
        ADK_LOG_ERROR("Persist data file size is zero");
        return false;
    }
    ADK_LOG_INFO("persist data file size %d", file_size);

    file_size_check.close();

    std::ifstream persist_data_in_file;
    persist_data_in_file.open(persist_file_path_, std::ios::in | std::ios::binary);
    if (!persist_data_in_file.is_open()) {
        ADK_LOG_ERROR("Could open persist data file for reading");
        return false;
    }
    ADK_LOG_INFO("persist data file is open");
    uint8_t *in_data;
    try {
        in_data = new uint8_t[file_size];
    } catch (const std::bad_alloc &) {
        ADK_LOG_ERROR("Could not allocate memory for persistent storage");
        persist_data_in_file.close();
        return false;
    }
    ADK_LOG_INFO("allocated persist data read memory");

    persist_data_in_file.read((char *)in_data, file_size);
    persist_data_in_file.close();
    if (in_data == nullptr) {
        ADK_LOG_ERROR("Fail in persist data file read ");
        return false;
    }
    auto res = qapi_ZB_Restore_Persistent_Data(zigbee_handle_, in_data, file_size);
    if (QAPI_OK != res) {
        ADK_LOG_ERROR("Unable to restore persistent data ERROR: %d", res);
        delete[] in_data;
        return false;
    }
    ADK_LOG_INFO("Restore persistent data success");
    delete[] in_data;
    return true;
}

bool QapiControl::SetPersistFilePath(const std::string &file_path) {
    if (file_path.length() == 0) {
        return false;
    }
    persist_file_path_ = file_path;
    return true;
}

bool QapiControl::AllowDeviceJoining(uint8_t duration) {
    auto Result = qapi_ZB_Permit_Join(zigbee_handle_, duration);
    if (Result == QAPI_OK) {
        ADK_LOG_INFO("qapi_ZB_Permit_Join():QAPI_OK");

        return true;
    } else {
        ADK_LOG_ERROR("qapi_ZB_Permit_Join(): FAILED ");
        return false;
    }
}
uint8_t QapiControl::GetNextSeqNum(void) {
    uint8_t retVal = zcl_sequence_number_;

    ++zcl_sequence_number_;
    return retVal;
}

qapi_Status_t QapiControl::SendActiveEpReq(uint16_t nwkAddr) {
    qapi_Status_t res = QAPI_ERR_NO_RESOURCE;

    /* Verify the ZigBee layer had been initialized. */
    if (zigbee_handle_ != NULL) {
        res = qapi_ZB_ZDP_Active_EP_Req(zigbee_handle_, nwkAddr, nwkAddr);
        if (res == QAPI_OK) {
            ADK_LOG_INFO("ZB: qapi_ZB_ZDP_Active_EP_Req success");
        } else {
            ADK_LOG_ERROR("ZB: qapi_ZB_ZDP_Active_EP_Req failed %d", res);
        }
    }
    return res;
}
qapi_Status_t QapiControl::SendSimpleDescReq(uint16_t nwkAddr, uint8_t epAddr) {
    qapi_Status_t res = QAPI_ERR_NO_RESOURCE;

    /* Verify the ZigBee layer had been initialized. */
    if (zigbee_handle_ != NULL) {
        res = qapi_ZB_ZDP_Simple_Desc_Req(zigbee_handle_, nwkAddr, nwkAddr, epAddr);
        if (res == QAPI_OK) {
            ADK_LOG_INFO("ZB: qapi_ZB_ZDP_Simple_Desc_Req success");
        } else {
            ADK_LOG_ERROR("ZB: qapi_ZB_ZDP_Simple_Desc_Req failed %d", res);
        }
    }
    return res;
}

qapi_Status_t QapiControl::AddToGroup(const ZigbeeDevice &zigbee_device, uint16_t group_id, std::string group_name, bool identifying) {
    qapi_Status_t result = QAPI_OK;
    qapi_ZB_CL_General_Send_Info_t sendInfo;
    sendInfo.DstAddrMode = QAPI_ZB_ADDRESS_MODE_SHORT_ADDRESS_E;
    sendInfo.DstAddress.ShortAddress = zigbee_device.address_.ShortAddress;
    sendInfo.DstEndpoint = zigbee_device.endpoint_info_[zigbee_device.group_endpoint_index].epAddr;
    sendInfo.SeqNum = GetNextSeqNum();
    result = qapi_ZB_CL_Groups_Send_Add_Group(clientClusterHandles_[APP_ZB_Client_Cluster_Groups], &sendInfo, group_id, group_name.c_str(), identifying);

    return result;
}

qapi_Status_t QapiControl::RemoveFromGroup(const ZigbeeDevice &zigbee_device, uint16_t group_id) {
    qapi_Status_t result = QAPI_OK;
    qapi_ZB_CL_General_Send_Info_t sendInfo;
    sendInfo.DstAddrMode = QAPI_ZB_ADDRESS_MODE_SHORT_ADDRESS_E;
    sendInfo.DstAddress.ShortAddress = zigbee_device.address_.ShortAddress;
    sendInfo.DstEndpoint = zigbee_device.endpoint_info_[zigbee_device.group_endpoint_index].epAddr;
    sendInfo.SeqNum = GetNextSeqNum();
    result = qapi_ZB_CL_Groups_Send_Remove_Group(clientClusterHandles_[APP_ZB_Client_Cluster_Groups], &sendInfo, group_id);

    return result;
}

bool QapiControl::SetDeviceOnOffState(const ZigbeeDevice &zigbee_device, bool state) {
    qapi_Status_t result;
    qapi_ZB_CL_General_Send_Info_t sendInfo;
    sendInfo.DstAddrMode = QAPI_ZB_ADDRESS_MODE_SHORT_ADDRESS_E;
    sendInfo.DstAddress.ShortAddress = zigbee_device.address_.ShortAddress;
    sendInfo.DstEndpoint = zigbee_device.endpoint_info_[zigbee_device.on_off_endpoint_index].epAddr;

    sendInfo.SeqNum = GetNextSeqNum();
    if (state) {
        result = qapi_ZB_CL_OnOff_Send_On(clientClusterHandles_[APP_ZB_Client_Cluster_OnOff], &sendInfo, false);
    } else {
        result = qapi_ZB_CL_OnOff_Send_Off(clientClusterHandles_[APP_ZB_Client_Cluster_OnOff], &sendInfo);
    }
    if (result != QAPI_OK) {
        ADK_LOG_ERROR("Unable to send command successfully");
        return false;
    }
    ADK_LOG_INFO("Command Sent SUCCESS");
    return true;
}

bool QapiControl::SetGroupOnOffState(const uint16_t &group_id, bool state) {
    qapi_Status_t result;
    qapi_ZB_CL_General_Send_Info_t sendInfo;
    sendInfo.DstAddrMode = QAPI_ZB_ADDRESS_MODE_GROUP_ADDRESS_E;
    sendInfo.DstAddress.ShortAddress = group_id;
    sendInfo.DstEndpoint = LOCAL_ENDPOINT_ADDR;
    sendInfo.SeqNum = GetNextSeqNum();

    if (state) {
        result = qapi_ZB_CL_OnOff_Send_On(clientClusterHandles_[APP_ZB_Client_Cluster_OnOff], &sendInfo, false);
    } else {
        result = qapi_ZB_CL_OnOff_Send_Off(clientClusterHandles_[APP_ZB_Client_Cluster_OnOff], &sendInfo);
    }
    if (result != QAPI_OK) {
        ADK_LOG_ERROR("Unable to send command successfully");
        return false;
    }
    ADK_LOG_INFO("Command Sent SUCCESS");
    return true;
}

bool QapiControl::SetDeviceTemperature(const ZigbeeDevice &zigbee_device, int16_t setpoint_change) {
    qapi_Status_t result;

    qapi_ZB_CL_Write_Attr_Record_t att_record_list[2];

    att_record_list[0].AttrId = QAPI_ZB_CL_THERMOSTAT_ATTR_ID_OCCUPIED_COOLING_SETPOINT;
    att_record_list[1].AttrId = QAPI_ZB_CL_THERMOSTAT_ATTR_ID_OCCUPIED_HEATING_SETPOINT;

    att_record_list[0].DataType = QAPI_ZB_CL_DATA_TYPE_SIGNED_16BIT_INTEGER_E;
    att_record_list[1].DataType = QAPI_ZB_CL_DATA_TYPE_SIGNED_16BIT_INTEGER_E;

    att_record_list[0].AttrLength = 0x02;
    att_record_list[1].AttrLength = 0x02;

    att_record_list[0].AttrValue = (uint8_t *)&setpoint_change;
    att_record_list[1].AttrValue = (uint8_t *)&setpoint_change;

    qapi_ZB_CL_General_Send_Info_t sendInfo;
    sendInfo.DstAddrMode = QAPI_ZB_ADDRESS_MODE_SHORT_ADDRESS_E;
    sendInfo.DstAddress.ShortAddress = zigbee_device.address_.ShortAddress;
    sendInfo.DstEndpoint = zigbee_device.endpoint_info_[zigbee_device.thermostat_control_endpoint_index].epAddr;

    sendInfo.SeqNum = GetNextSeqNum();
    result = qapi_ZB_CL_Write_Attributes(clientClusterHandles_[APP_ZB_Client_Cluster_Thermostat], &sendInfo, 2, att_record_list);
    if (result != QAPI_OK) {
        ADK_LOG_ERROR("Unable to send write attribute command successfully");
        return false;
    }
    last_attribute_write = WriteAttType::kSetTemperature;
    ADK_LOG_INFO("Command Sent SUCCESS");
    return true;
}

bool QapiControl::ChangeDeviceTemperature(const ZigbeeDevice &zigbee_device, int8_t setpoint_change) {
    qapi_Status_t result;
    qapi_ZB_CL_General_Send_Info_t sendInfo;
    sendInfo.DstAddrMode = QAPI_ZB_ADDRESS_MODE_SHORT_ADDRESS_E;
    sendInfo.DstAddress.ShortAddress = zigbee_device.address_.ShortAddress;
    sendInfo.DstEndpoint = zigbee_device.endpoint_info_[zigbee_device.thermostat_control_endpoint_index].epAddr;

    sendInfo.SeqNum = GetNextSeqNum();

    result = qapi_ZB_CL_Thermostat_Send_Change_Setpoint(clientClusterHandles_[APP_ZB_Client_Cluster_Thermostat], &sendInfo, QAPI_ZB_CL_THERMOSTAT_SETPOINT_MODE_BOTH_E, setpoint_change);
    if (result != QAPI_OK) {
        ADK_LOG_ERROR("Unable to send write attribute command successfully");
        return false;
    }
    return true;
}

bool QapiControl::Stop() {
    ADK_LOG_INFO("QapiControl::Stop()");

    if (zigbee_handle_ != nullptr) {
        /* Shutdown the ZigBee stack. */
        qapi_ZB_Shutdown(zigbee_handle_);
        zigbee_handle_ = nullptr;
    } else {
        ADK_LOG_ERROR("zigbee_handle_ == NULL: qapi_ZB_Shutdown FAILED ");
        return false;
    }
    return true;
}
static void ZB_CL_Event_CB(qapi_ZB_Handle_t UNUSED(zbHandle),
    qapi_ZB_Cluster_t UNUSED(pCluster),
    const qapi_ZB_CL_Event_Data_t *pEvtData,
    uint32_t UNUSED(cbParam)) {
    uint8_t idx;

    /* Verity the parameters. */
    if ((pEvtData != NULL)) {
        switch (pEvtData->Event_Type) {
            case QAPI_ZB_CL_EVENT_TYPE_READ_ATTR_RESPONSE_E: {
                ADK_LOG_INFO("ZB: Read Attributes Response:");
                ADK_LOG_INFO("  Status:        %d", pEvtData->Data.Read_Attr_Response.Status);
                ADK_LOG_INFO("  RecordCount:   %d", pEvtData->Data.Read_Attr_Response.RecordCount);
                for (idx = 0; idx < pEvtData->Data.Read_Attr_Response.RecordCount; ++idx) {
                    ADK_LOG_INFO("    Status:     %d", pEvtData->Data.Read_Attr_Response.RecordList[idx].Status);
                    ADK_LOG_INFO("    AttrID:    %d", pEvtData->Data.Read_Attr_Response.RecordList[idx].AttrId);
                    ADK_LOG_INFO("    AttrType:   %d,", pEvtData->Data.Read_Attr_Response.RecordList[idx].DataType);
                    ADK_LOG_INFO("    AttrLength: %d,", pEvtData->Data.Read_Attr_Response.RecordList[idx].AttrLength);
                    ADK_LOG_INFO("    AttrValue:  %d , %s", (uint8_t)(pEvtData->Data.Read_Attr_Response.RecordList[idx].AttrLength),
                        (pEvtData->Data.Read_Attr_Response.RecordList[idx].AttrValue));
                }
            } break;

            case QAPI_ZB_CL_EVENT_TYPE_WRITE_ATTR_RESPONSE_E: {
                ADK_LOG_INFO("ZB: Write Attributes Response:");
                ADK_LOG_INFO("  Status:        %d", pEvtData->Data.Write_Attr_Response.Status);
                ADK_LOG_INFO("  RecordCount:   %d", pEvtData->Data.Write_Attr_Response.RecordCount);
                for (idx = 0; idx < pEvtData->Data.Write_Attr_Response.RecordCount; ++idx) {
                    ADK_LOG_INFO("    Status:     %d", pEvtData->Data.Write_Attr_Response.RecordList[idx].Status);
                    ADK_LOG_INFO("    AttrID:     %d", pEvtData->Data.Write_Attr_Response.RecordList[idx].AttrId);
                }
                switch (last_attribute_write) {
                    case WriteAttType::kSetTemperature: {
                        QapiTemperatureSetResponse response_data;
                        response_data.type = CallbackType::kQapiTemperatureSetResponse;
                        response_data.status_ = (pEvtData->Data.Default_Response.Status == 0) ? true : false;
                        qapi_control_context->qapi_callback_(CallbackType::kQapiTemperatureSetResponse, &response_data);
                        break;
                    }
                    default:
                        break;
                }
            } break;

            default:
                break;
        }
    }
}

static void ZB_Persist_Notify_CB(qapi_ZB_Handle_t ZB_Handle, uint32_t UNUSED(CB_Param)) {
    ADK_LOG_INFO("ZB_Persist_Notify_CB");
    qapi_Status_t Result;
    uint32_t data_length_available;
    uint8_t *persist_data;

    if (ZB_Handle == nullptr) {
        ADK_LOG_ERROR("Persist notify zigbee handle was null");
        return;
    }
    data_length_available = 0;
    Result = qapi_ZB_Get_Persistent_Data(ZB_Handle, NULL, &data_length_available);
    ADK_LOG_INFO("data length available: %d", data_length_available);

    if ((data_length_available > 0)) {
        ADK_LOG_INFO("Result : %d", Result);
        persist_data = new uint8_t[data_length_available];
        if (persist_data != NULL) {
            uint32_t persist_length = data_length_available;
            auto Result_2 = qapi_ZB_Get_Persistent_Data(ZB_Handle, persist_data, &persist_length);
            if (Result_2 != QAPI_OK) {
                ADK_LOG_ERROR("Unable to get Persistent Data, Result: %d", Result_2);
            }
            ADK_LOG_INFO("qapi_ZB_Get_Persistent_Data Success");
            ADK_LOG_INFO("data length: %d", persist_length);
            std::ofstream persist_data_file;
            persist_data_file.open(persist_file_path_, std::ios::binary);
            if (persist_data_file.is_open()) {
                persist_data_file.write((char *)persist_data, persist_length);
                ADK_LOG_INFO("persist data write success");
                persist_data_file.close();
                QapiPersistentDataNotify notify_data;
                notify_data.type = CallbackType::kQapiPersistentDataNotify;
                notify_data.persist_data_available_ = true;
                qapi_control_context->qapi_callback_(CallbackType::kQapiPersistentDataNotify, &notify_data);
            } else {
                ADK_LOG_ERROR("Unable to open persistent data file for write");
            }

        } else {
            ADK_LOG_ERROR("Could not allocate persist data memory");
        }
        delete[] persist_data;
    }
}

static void ZCL_Identify_Server_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    qapi_ZB_CL_Identify_Server_Event_Data_t *pEvtData,
    uint32_t cbParam) {
    if ((zbHandle != NULL) && (pCluster != NULL) && (pEvtData != NULL)) {
        switch (pEvtData->Event_Type) {
            case QAPI_ZB_CL_IDENTIFY_SERVER_EVENT_TYPE_IDENTIFY_START_E: {
                ADK_LOG_INFO("ZB: Start Identifying on Endpoint %d", cbParam);
            } break;

            case QAPI_ZB_CL_IDENTIFY_SERVER_EVENT_TYPE_IDENTIFY_STOP_E: {
                ADK_LOG_INFO("ZB: Stop Identifying on Endpoint %d", cbParam);
            } break;

            default: {
                ADK_LOG_INFO("ZB: Unhandled Identify server event ,%d", pEvtData->Event_Type);
                ADK_LOG_INFO(" on Endpoint %d", cbParam);
            } break;
        }
    }
}
static void ZCL_Basic_Client_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    qapi_ZB_CL_Basic_Client_Event_Data_t *pEvtData,
    uint32_t cbParam) {
    if ((zbHandle != NULL) && (pCluster != NULL) && (pEvtData != NULL)) {
        switch (pEvtData->Event_Type) {
            case QAPI_ZB_CL_BASIC_CLIENT_EVENT_TYPE_DEFAULT_RESPONSE_E: {
                ADK_LOG_INFO("ZB: Basic Client Default Response:");
                ADK_LOG_INFO("  Status:        %d", pEvtData->Data.Default_Response.Status);
                ADK_LOG_INFO("  CommandID:     %d", pEvtData->Data.Default_Response.CommandId);
                ADK_LOG_INFO("  CommandStatus: %d", pEvtData->Data.Default_Response.CommandStatus);
            } break;

            default:
                ADK_LOG_INFO("ZB: Unhandled Basic client event %d", pEvtData->Event_Type);
                ADK_LOG_INFO(" on endpoint %d", cbParam);
                break;
        }
    }
}

/**
   @brief Handles callbacks for the Identify client cluster.

   @param zbHandle is the handle of the ZigBee instance.
   @param pEvtData is the information for the cluster event.
   @param cbParam  is the user specified parameter for the callback function.
 */
static void ZCL_Identify_Client_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    qapi_ZB_CL_Identify_Client_Event_Data_t *pEvtData,
    uint32_t cbParam) {
    if ((zbHandle != NULL) && (pCluster != NULL) && (pEvtData != NULL)) {
        switch (pEvtData->Event_Type) {
            case QAPI_ZB_CL_IDENTIFY_CLIENT_EVENT_TYPE_DEFAULT_RESPONSE_E: {
                ADK_LOG_INFO("ZB: Identify Client Default Response:");
                ADK_LOG_INFO("  Status:        %d", pEvtData->Data.Default_Response.Status);
                ADK_LOG_INFO("  CommandID:     %d", pEvtData->Data.Default_Response.CommandId);
                ADK_LOG_INFO("  CommandStatus: %d", pEvtData->Data.Default_Response.CommandStatus);
            } break;

            default:
                ADK_LOG_INFO("ZB: Unhandled Identify client event %d", pEvtData->Event_Type);
                ADK_LOG_INFO(" on endpoint %d", cbParam);
                break;
        }
    }
}

/**
   @brief Handles callbacks for the Groups client cluster.

   @param zbHandle is the handle of the ZigBee instance.
   @param pEvtData is the information for the cluster event.
   @param cbParam  is the user specified parameter for the callback function.
 */
static void ZCL_Groups_Client_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    qapi_ZB_CL_Groups_Client_Event_Data_t *pEvtData,
    uint32_t cbParam) {
    if ((zbHandle != NULL) && (pCluster != NULL) && (pEvtData != NULL)) {
        switch (pEvtData->Event_Type) {
            case QAPI_ZB_CL_GROUPS_CLIENT_EVENT_TYPE_DEFAULT_RESPONSE_E: {
                ADK_LOG_INFO("ZB: Groups Client Default Response:");
                ADK_LOG_INFO("  Status:        %d", pEvtData->Data.Default_Response.Status);
                ADK_LOG_INFO("  CommandID:     %d", pEvtData->Data.Default_Response.CommandId);
                ADK_LOG_INFO("  CommandStatus: %d", pEvtData->Data.Default_Response.CommandStatus);
            } break;

            case QAPI_ZB_CL_GROUPS_CLIENT_EVENT_TYPE_COMMAND_COMPLETE_E: {
                ADK_LOG_INFO("ZB: Groups Client Cmd Complete:");
                ADK_LOG_INFO("  Status:        %d", pEvtData->Data.Command_Complete.CommandStatus);
            } break;

            case QAPI_ZB_CL_GROUPS_CLIENT_EVENT_TYPE_ADD_GROUP_RESPONSE_E: {
                ADK_LOG_INFO("ZB: Groups Client Add Group Response:");
                ADK_LOG_INFO("  Status:        %d", pEvtData->Data.Add_Group_Response.Status);
                ADK_LOG_INFO("  Identifying:     %s", pEvtData->Data.Add_Group_Response.Identifying ? "Yes" : "No");
                ADK_LOG_INFO("  GroupID:     %d", pEvtData->Data.Add_Group_Response.GroupId);
            } break;

            case QAPI_ZB_CL_GROUPS_CLIENT_EVENT_TYPE_VIEW_GROUP_RESPONSE_E: {
                ADK_LOG_INFO("ZB: Groups Client View Group Response:");
                ADK_LOG_INFO("  Status:        %d", pEvtData->Data.View_Group_Response.Status);
                ADK_LOG_INFO("  GroupID:     %d", pEvtData->Data.View_Group_Response.GroupId);
                ADK_LOG_INFO("  Group Name:     %s", (const char *)pEvtData->Data.View_Group_Response.GroupName);
            } break;

            case QAPI_ZB_CL_GROUPS_CLIENT_EVENT_TYPE_GET_GROUP_MEMBERSHIP_RESPONSE_E: {
                int idx = 0;
                ADK_LOG_INFO("ZB: Groups Client Group Membership Response:");
                ADK_LOG_INFO("  Capacity:        %d", pEvtData->Data.Get_Group_Membership_Response.Capacity);
                ADK_LOG_INFO("  GroupCount:     %d", pEvtData->Data.Get_Group_Membership_Response.GroupCount);
                if (pEvtData->Data.Get_Group_Membership_Response.GroupCount != 0) {
                    ADK_LOG_INFO("  GroupList: %d", pEvtData->Data.Get_Group_Membership_Response.GroupList[0]);

                    for (idx = 1; idx < pEvtData->Data.Get_Group_Membership_Response.GroupCount; idx++) {
                        ADK_LOG_INFO(", %d", pEvtData->Data.Get_Group_Membership_Response.GroupList[idx]);
                    }
                }
            } break;

            case QAPI_ZB_CL_GROUPS_CLIENT_EVENT_TYPE_REMOVE_GROUP_RESPONSE_E: {
                ADK_LOG_INFO("ZB: Groups Client Remove Group Response:");
                ADK_LOG_INFO("  Status:        %d", pEvtData->Data.Remove_Group_Response.Status);
                ADK_LOG_INFO("  GroupID:     %d", pEvtData->Data.Remove_Group_Response.GroupId);
            } break;

            default:
                ADK_LOG_INFO(" on endpoint %d", cbParam);
                break;
        }
    }
}

/**
   @brief Handles callbacks for the Scenes client cluster.

   @param zbHandle is the handle of the ZigBee instance.
   @param pEvtData is the information for the cluster event.
   @param cbParam  is the user specified parameter for the callback function.
 */
static void ZCL_Scenes_Client_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    qapi_ZB_CL_Scenes_Client_Event_Data_t *pEvtData,
    uint32_t cbParam) {
    uint8_t idx = 0;

    if ((zbHandle != NULL) && (pCluster != NULL) && (pEvtData != NULL)) {
        switch (pEvtData->Event_Type) {
            case QAPI_ZB_CL_SCENES_CLIENT_EVENT_TYPE_DEFAULT_RESPONSE_E: {
                ADK_LOG_INFO("ZB: Scenes Client Default Response:");
                ADK_LOG_INFO("  Status:        %d", pEvtData->Data.Default_Response.Status);
                ADK_LOG_INFO("  CommandID:     %d", pEvtData->Data.Default_Response.CommandId);
                ADK_LOG_INFO("  CommandStatus: %d", pEvtData->Data.Default_Response.CommandStatus);
            } break;

            case QAPI_ZB_CL_SCENES_CLIENT_EVENT_TYPE_COMMAND_COMPLETE_E: {
                ADK_LOG_INFO("ZB: Scenes Client Command Complete:");
                ADK_LOG_INFO("  CmdStatus:        %d", pEvtData->Data.Command_Complete.CommandStatus);
            } break;

            case QAPI_ZB_CL_SCENES_CLIENT_EVENT_TYPE_ADD_SCENE_RESPONSE_E: {
                ADK_LOG_INFO("ZB: Scenes Client Add Scene Response:");
                ADK_LOG_INFO("  Status:       %d", pEvtData->Data.Add_Scene_Response.Status);
                ADK_LOG_INFO("  SceneID: %d", pEvtData->Data.Add_Scene_Response.SceneId);
                ADK_LOG_INFO("  IsEnhanced: %s", pEvtData->Data.Add_Scene_Response.IsEnhanced ? "Yes" : "No");
            } break;

            case QAPI_ZB_CL_SCENES_CLIENT_EVENT_TYPE_VIEW_SCENE_RESPONSE_E: {
                ADK_LOG_INFO("ZB: Scenes Client View Scene Response:");
                ADK_LOG_INFO("  Status:        %d", pEvtData->Data.View_Scene_Response.Status);
                ADK_LOG_INFO("  GroupID:     %d", pEvtData->Data.View_Scene_Response.GroupId);
                ADK_LOG_INFO("  SceneID: %d", pEvtData->Data.View_Scene_Response.SceneId);
                ADK_LOG_INFO("  IsEnhanced: %s", pEvtData->Data.View_Scene_Response.IsEnhanced ? "Yes" : "No");
                ADK_LOG_INFO("  SceneName: %s", (const char *)pEvtData->Data.View_Scene_Response.SceneName);
                ADK_LOG_INFO("  ExtFieldCount: %d", pEvtData->Data.View_Scene_Response.ExtensionFieldCount);

                if (pEvtData->Data.View_Scene_Response.ExtensionFieldCount != 0) {
                    ADK_LOG_INFO("    ExtFildSet:    %d", pEvtData->Data.View_Scene_Response.ExtensionFieldSets[0].ClusterId);

                    for (idx = 1; idx < pEvtData->Data.View_Scene_Response.ExtensionFieldCount; idx++) {
                        ADK_LOG_INFO(", %d", pEvtData->Data.View_Scene_Response.ExtensionFieldSets[idx].ClusterId);
                    }
                }
            } break;

            case QAPI_ZB_CL_SCENES_CLIENT_EVENT_TYPE_REMOVE_SCENE_RESPONSE_E: {
                ADK_LOG_INFO("ZB: Scenes Client Remove Scene Response:");
                ADK_LOG_INFO("  Status:        %d", pEvtData->Data.Remove_Scene_Response.Status);
                ADK_LOG_INFO("  GroupID:     %d", pEvtData->Data.Remove_Scene_Response.GroupId);
                ADK_LOG_INFO("  SceneID: %d", pEvtData->Data.Remove_Scene_Response.SceneId);
            } break;

            case QAPI_ZB_CL_SCENES_CLIENT_EVENT_TYPE_REMOVE_ALL_SCENES_RESPONSE_E: {
                ADK_LOG_INFO("ZB: Scenes Client Remove All Scenes Response:");
                ADK_LOG_INFO("  Status:        %d", pEvtData->Data.Remove_All_Scenes_Response.Status);
                ADK_LOG_INFO("  GroupID:     %d", pEvtData->Data.Remove_All_Scenes_Response.GroupId);
            } break;

            case QAPI_ZB_CL_SCENES_CLIENT_EVENT_TYPE_STORE_SCENE_RESPONSE_E: {
                ADK_LOG_INFO("ZB: Scenes Client Store Scene Response:");
                ADK_LOG_INFO("  Status:        %d", pEvtData->Data.Store_Scene_Response.Status);
                ADK_LOG_INFO("  GroupID:     %d", pEvtData->Data.Store_Scene_Response.GroupId);
                ADK_LOG_INFO("  SceneID: %d", pEvtData->Data.Store_Scene_Response.SceneId);
            } break;

            case QAPI_ZB_CL_SCENES_CLIENT_EVENT_TYPE_GET_SCENE_MEMBERSHIP_RESPONSE_E: {
                ADK_LOG_INFO("ZB: Scenes Client Get Scene Membership Response:");
                ADK_LOG_INFO("  Status:        %d", pEvtData->Data.Get_Scene_Membership_Response.Status);
                ADK_LOG_INFO("  Capacity:    %d", pEvtData->Data.Get_Scene_Membership_Response.Capacity);
                ADK_LOG_INFO("  GroupID:     %d", pEvtData->Data.Get_Scene_Membership_Response.GroupId);
                ADK_LOG_INFO("  SceneCount: %d", pEvtData->Data.Get_Scene_Membership_Response.SceneCount);
                if (pEvtData->Data.Get_Scene_Membership_Response.SceneCount != 0) {
                    ADK_LOG_INFO("  SceneList:  %d", pEvtData->Data.Get_Scene_Membership_Response.SceneList[0]);
                    for (idx = 1; idx < pEvtData->Data.Get_Scene_Membership_Response.SceneCount; idx++) {
                        ADK_LOG_INFO(", %d", pEvtData->Data.Get_Scene_Membership_Response.SceneList[idx]);
                    }
                }
            } break;

            case QAPI_ZB_CL_SCENES_CLIENT_EVENT_TYPE_COPY_SCENE_RESPONSE_E: {
                ADK_LOG_INFO("ZB: Scenes Client Copy Scene Response:");
                ADK_LOG_INFO("  Status:        %d", pEvtData->Data.Copy_Scene_Response.Status);
                ADK_LOG_INFO("  GroupIdFrom:     %d", pEvtData->Data.Copy_Scene_Response.GroupIdFrom);
                ADK_LOG_INFO("  SceneIdFrom:     %d", pEvtData->Data.Copy_Scene_Response.SceneIdFrom);
            } break;

            default:
                ADK_LOG_INFO("ZB: Unhandled Scenes client event %d", pEvtData->Event_Type);
                ADK_LOG_INFO(" on endpoint %d", cbParam);
                break;
        }
    }
}

/**
   @brief Handles callbacks for the OnOff client cluster.

   @param zbHandle is the handle of the ZigBee instance.
   @param pEvtData is the information for the cluster event.
   @param cbParam  is the user specified parameter for the callback function.
 */
static void ZCL_OnOff_Client_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    qapi_ZB_CL_OnOff_Client_Event_Data_t *pEvtData,
    uint32_t cbParam) {
    if ((zbHandle != NULL) && (pCluster != NULL) && (pEvtData != NULL)) {
        switch (pEvtData->Event_Type) {
            case QAPI_ZB_CL_ONOFF_CLIENT_EVENT_TYPE_DEFAULT_RESPONSE_E: {
                uint8_t status = (pEvtData->Data.Default_Response.Status == QAPI_OK) ? QAPI_OK : (QAPI_ZB_ERR(0) - pEvtData->Data.Default_Response.Status);

                ADK_LOG_INFO("ZB: OnOff Client Default Response:");
                ADK_LOG_INFO("  Status:        %d", status);
                ADK_LOG_INFO("  CommandID:     %d", pEvtData->Data.Default_Response.CommandId);
                ADK_LOG_INFO("  CommandStatus: %d", pEvtData->Data.Default_Response.CommandStatus);
                QapiOnOffResponse command_data;
                command_data.type = CallbackType::kQapiOnOffResponse;
                command_data.status_ = (pEvtData->Data.Default_Response.Status == 0);
                command_data.state_ = (pEvtData->Data.Default_Response.CommandId == 1);

                qapi_control_context->qapi_callback_(CallbackType::kQapiOnOffResponse, &command_data);
            } break;

            case QAPI_ZB_CL_ONOFF_CLIENT_EVENT_TYPE_COMMAND_COMPLETE_E: {
                uint8_t status = (pEvtData->Data.Command_Complete.CommandStatus == QAPI_OK) ? QAPI_OK : (QAPI_ZB_ERR(0) - pEvtData->Data.Command_Complete.CommandStatus);

                ADK_LOG_INFO("ZB: OnOff Client Command Complete:");
                ADK_LOG_INFO("  Cmd Status:        %d", pEvtData->Data.Command_Complete.CommandStatus);
                ADK_LOG_INFO("  Status:        %d", status);
                QapiOnOffResponse command_data;
                command_data.type = CallbackType::kQapiOnOffResponse;
                command_data.status_ = (status == 0);
                command_data.state_ = false;

                qapi_control_context->qapi_callback_(CallbackType::kQapiOnOffResponse, &command_data);
            } break;

            default:
                ADK_LOG_INFO("ZB: Unhandled OnOff client event %d", pEvtData->Event_Type);
                ADK_LOG_INFO(" on endpoint %d", cbParam);
                break;
        }
    }
}

/**
   @brief Handles callbacks for the LevelControl client cluster.

   @param zbHandle is the handle of the ZigBee instance.
   @param pEvtData is the information for the cluster event.
   @param cbParam  is the user specified parameter for the callback function.
 */
static void ZCL_LevelControl_Client_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    qapi_ZB_CL_LevelControl_Client_Event_Data_t *pEvtData,
    uint32_t cbParam) {
    if ((zbHandle != NULL) && (pCluster != NULL) && (pEvtData != NULL)) {
        switch (pEvtData->Event_Type) {
            case QAPI_ZB_CL_LEVELCONTROL_CLIENT_EVENT_TYPE_DEFAULT_RESPONSE_E: {
                uint8_t status = (pEvtData->Data.Default_Response.Status == QAPI_OK) ? QAPI_OK : (QAPI_ZB_ERR(0) - pEvtData->Data.Default_Response.Status);
                ADK_LOG_INFO("ZB: LevelControl Client Default Response:");
                ADK_LOG_INFO("  Status:        %d", status);
                ADK_LOG_INFO("  CommandID:     %d", pEvtData->Data.Default_Response.CommandId);
                ADK_LOG_INFO("  CommandStatus: %d", pEvtData->Data.Default_Response.CommandStatus);
            } break;

            case QAPI_ZB_CL_LEVELCONTROL_CLIENT_EVENT_TYPE_COMMAND_COMPLETE_E: {
                uint8_t status = (pEvtData->Data.Command_Complete.CommandStatus == QAPI_OK) ? QAPI_OK : (QAPI_ZB_ERR(0) - pEvtData->Data.Command_Complete.CommandStatus);

                ADK_LOG_INFO("ZB: Level Client Command Complete:");
                ADK_LOG_INFO("  Cmd Status:        %d", pEvtData->Data.Command_Complete.CommandStatus);
                ADK_LOG_INFO("  Status:        %d", status);
            } break;

            default:
                ADK_LOG_INFO("ZB: Unhandled LevelControl client event %d", pEvtData->Event_Type);
                ADK_LOG_INFO(" on endpoint %d", cbParam);
                break;
        }
    }
}

/**
   @brief Handles callbacks for the Color Control client cluster.

   @param ZB_Handle is the handle of the ZigBee instance.
   @param EventData is the information for the cluster event.
   @param CB_Param  is the user specified parameter for the callback function.
 */
static void ZCL_ColorControl_Client_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    qapi_ZB_CL_ColorControl_Client_Event_Data_t *pEvtData,
    uint32_t cbParam) {
    if ((zbHandle != NULL) && (pCluster != NULL) && (pEvtData != NULL)) {
        switch (pEvtData->Event_Type) {
            case QAPI_ZB_CL_COLORCONTROL_CLIENT_EVENT_TYPE_DEFAULT_RESPONSE_E: {

                ADK_LOG_INFO("ZB: ColorControl Client Default Response:");
                if (pEvtData->Data.Default_Response.Status == QAPI_ZB_ERR_ZCL_INVALID_VALUE) {
                    ADK_LOG_INFO("Invalid Parameter");
                } else {
                    ADK_LOG_INFO("  Status:        %d", pEvtData->Data.Default_Response.Status);
                }
                ADK_LOG_INFO("  CommandID:     %d", pEvtData->Data.Default_Response.CommandId);
                ADK_LOG_INFO("  CommandStatus: %d", pEvtData->Data.Default_Response.CommandStatus);
                break;
            }
            default:
                ADK_LOG_INFO("ZB: Unhandled ColorControl client event %d", cbParam);
                ADK_LOG_INFO(" on endpoint %d", cbParam);
                break;
        }
    }
}
static void ZCL_Thermostat_Client_CB(qapi_ZB_Handle_t zbHandle,
    qapi_ZB_Cluster_t pCluster,
    qapi_ZB_CL_Thermostat_Client_Event_Data_t *pEvtData,
    uint32_t UNUSED(cbParam)) {
    if ((zbHandle != NULL) && (pCluster != NULL) && (pEvtData != NULL)) {
        switch (pEvtData->Event_Type) {
            case QAPI_ZB_CL_THERMOSTAT_CLIENT_EVENT_TYPE_DEFAULT_RESPONSE_E: {
                ADK_LOG_INFO("Thermostat Client Default Response:");
                ADK_LOG_INFO("  Status:        %d\n", pEvtData->Data.Default_Response.Status);
                ADK_LOG_INFO("  CommandID:     0x%02X\n", pEvtData->Data.Default_Response.CommandId);
                ADK_LOG_INFO("  CommandStatus: %d\n", pEvtData->Data.Default_Response.CommandStatus);
                QapiTemperatureChangeResponse response_data;
                response_data.type = CallbackType::kQapiTemperatureChangeResponse;
                response_data.status_ = (pEvtData->Data.Default_Response.Status == 0);
                qapi_control_context->qapi_callback_(CallbackType::kQapiTemperatureChangeResponse, &response_data);
                break;
            }
            case QAPI_ZB_CL_THERMOSTAT_CLIENT_EVENT_TYPE_COMMAND_COMPLETE_E:
                ADK_LOG_INFO("Thermostat Client Command Complete:");
                ADK_LOG_INFO("  Command Status:        %d\n", pEvtData->Data.Command_Complete.CommandStatus);
                break;
            case QAPI_ZB_CL_THERMOSTAT_CLIENT_EVENT_TYPE_UNPARSED_RESPONSE_E:
                ADK_LOG_INFO("Thermostat Client Unparsed Response:");
                ADK_LOG_INFO("  Status:        %d\n", pEvtData->Data.Unparsed_Response.Status);
                break;
            default:
                ADK_LOG_INFO("Unhandled Thermostat client event %d.\n", pEvtData->Event_Type);
                break;
        }
    }
}
