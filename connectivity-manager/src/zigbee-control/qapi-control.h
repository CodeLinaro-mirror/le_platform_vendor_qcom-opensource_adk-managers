/*
Copyright (c) 2018, The Linux Foundation. All rights reserved.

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
#ifndef CONNECTIVITY_MANAGER_SRC_ZIGBEE_CONTROL_QUARTZ_CONTROL_H_
#define CONNECTIVITY_MANAGER_SRC_ZIGBEE_CONTROL_QUARTZ_CONTROL_H_

#include <cstdint>
#include <functional>
#include <list>
#include <memory>
extern "C" {
#include "qapi/qapi.h"
#include "qapi/qapi_firmware_upgrade_ext.h"
#include "qapi/qapi_types.h"
#include "qapi/qapi_zb.h"
#include "qapi/qapi_zb_aps.h"
#include "qapi/qapi_zb_bdb.h"
#include "qapi/qapi_zb_cl.h"
#include "qapi/qapi_zb_cl_basic.h"
#include "qapi/qapi_zb_cl_color_control.h"
#include "qapi/qapi_zb_cl_groups.h"
#include "qapi/qapi_zb_cl_identify.h"
#include "qapi/qapi_zb_cl_level_control.h"
#include "qapi/qapi_zb_cl_onoff.h"
#include "qapi/qapi_zb_cl_scenes.h"
#include "qapi/qapi_zb_cl_thermostat.h"
#include "qapi/qapi_zb_zdp.h"
#include "quartz/serializer/framework/OSAL/include/qsOSAL.h"
#include "quartz/serializer/framework/host/qapi/qapi_qsHost.h"
}
#define DEV_EP_OUT_CLUSTER_LIST_SIZE (1)
#define DEV_EP_IN_CLUSTER_LIST_SIZE (10)
#define DEV_EP_LIST_SIZE (3)
typedef enum {
    APP_NODE_Attribute_None,
    APP_NODE_Attribute_SupportsOnOff = 0x1,
    APP_NODE_Attribute_SupportsLevel = 0x2,
    APP_NODE_Attribute_SupportsColor = 0x4,
    APP_NODE_Attribute_SupportsThermostat = 0x8,
    APP_NODE_Attribute_SupportsGroups = 0x10,

} APP_NODE_Attribute;
typedef enum {
    APP_ZB_EP_ServiceDiscoveryStatus_NotStarted,
    APP_ZB_EP_ServiceDiscoveryStatus_WaitingForSimpleDescRsp,
    APP_ZB_EP_ServiceDiscoveryStatus_SimpleDescRspReceived,
    APP_ZB_EP_ServiceDiscoveryStatus_Completed
} APP_ZB_EP_ServiceDiscoveryStatus;

typedef struct APP_ZB_Device_EpInfo_s {
    uint8_t epAddr;
    uint16_t deviceVer;
    uint16_t profileId;
    uint8_t inClusterCnt;
    uint16_t inClusterLst[DEV_EP_IN_CLUSTER_LIST_SIZE];
    uint8_t outClusterCnt;
    uint16_t outClusterLst[DEV_EP_OUT_CLUSTER_LIST_SIZE];

    /*< Service discovery status */
    APP_ZB_EP_ServiceDiscoveryStatus epSdStatus;
} APP_ZB_Device_EpInfo;
typedef enum {
    APP_ZB_ServiceDiscoveryStatus_NotStarted,
    APP_ZB_ServiceDiscoveryStatus_WaitingForActiveEPRsp,
    APP_ZB_ServiceDiscoveryStatus_ActiveEPRspReceived,
    APP_ZB_ServiceDiscoveryStatus_Completed
} APP_ZB_ServiceDiscoveryStatus;

struct ZigbeeDevice {
    ZigbeeDevice() {}
    qapi_ZB_Addr_Mode_t type_;
    qapi_ZB_Addr_t address_;
    std::string name_;
    uint64_t device_identifier;
    uint8_t endpoint_count_;
    /* Mask indicating node's attributes
     * See APP_NODE_Attribute enumeration */
    uint8_t nodeAttMask = 0;
    uint8_t on_off_endpoint_index;
    uint8_t level_control_endpoint_index;
    uint8_t color_control_endpoint_index;
    uint8_t group_endpoint_index;
    uint8_t thermostat_control_endpoint_index;

    APP_ZB_Device_EpInfo endpoint_info_[DEV_EP_LIST_SIZE];

    /*< Service discovery status */
    APP_ZB_ServiceDiscoveryStatus sdStatus;
    /*< Keeps track the next start attribute ID for the "DiscoverAttributes" command. */
    uint16_t discoverAttrNxtId;
    bool Supports_on_off() {
        return (nodeAttMask & APP_NODE_Attribute_SupportsOnOff);
    }
    bool Supports_level() {
        return (nodeAttMask & APP_NODE_Attribute_SupportsLevel);
    }
    bool Supports_color() {
        return (nodeAttMask & APP_NODE_Attribute_SupportsColor);
    }
    bool Supports_thermostat() {
        return (nodeAttMask & APP_NODE_Attribute_SupportsThermostat);
    }
    bool Supports_grouping() {
        return (nodeAttMask & APP_NODE_Attribute_SupportsGroups);
    }
};
enum CallbackType {
    kQapiError,
    kQapiFormed,
    kQapiDeviceAnnouncement,
    kQapiActiveEndpointResponse,
    kQapiSimpleDescriptorResponse,
    kQapiOnOffResponse,
    kQapiTemperatureSetResponse,
    kQapiTemperatureChangeResponse,
    kQapiPersistentDataNotify,
    kQapiJoinResponse
};

class QapiCallbackData {
 public:
    virtual ~QapiCallbackData() = default;

    CallbackType type;
};

class QapiErrorData : public QapiCallbackData {
 public:
    enum ErrorId {
        kGeneralError,
    };
    QapiErrorData(ErrorId er_id, std::string error_message)
        : error_id_(er_id), error_message_(error_message) {}
    ErrorId error_id_;
    std::string error_message_;
};

class QapiFormedData : public QapiCallbackData {
 public:
    QapiFormedData(int32_t status, uint8_t channel_number)
        : status_(status), channel_number_(channel_number) {}
    int32_t status_;
    uint8_t channel_number_;
};

class QapiDeviceAnnouncement : public QapiCallbackData {
 public:
    QapiDeviceAnnouncement(int64_t extended_address, int16_t network_address, uint8_t capability)
        : extended_address_(extended_address), network_address_(network_address), capability_(capability) {}
    uint64_t extended_address_;
    uint16_t network_address_;
    uint8_t capability_;
};
class QapiActiveEndpointResponse : public QapiCallbackData {
 public:
    uint16_t network_address_;
    uint8_t ActiveEPCount;
    std::list<uint8_t> ActiveEPList;
};

class QapiSimpleDescriptorResponse : public QapiCallbackData {
 public:
    uint16_t network_address_;
    std::list<uint8_t> ActiveEPList;
    uint8_t Endpoint;

    /** Application profile for the endpoint. */
    uint16_t ProfileIdentifier;

    /** Device ID for the endpoint. */
    uint16_t DeviceIdentifier;

    /** Device version for the endpoint. */
    uint8_t DeviceVersion;

    /** Number of input clusters associated to the endpoint. */
    uint8_t InputClusterCount;

    /** List of input cluster IDs associated to the endpoint. The size of the
        list is determined by InputClusterCount. */
    std::list<uint16_t> InputClusterList;

    /** Number of output clusters associated to the endpoint. */
    uint8_t OutputClusterCount;

    /** List of output cluster IDs associated to the endpoint. The size of the
        list is determined by OutputClusterCount. */
    std::list<uint16_t> OutputClusterList;
};

class QapiOnOffResponse : public QapiCallbackData {
 public:
    bool status_;
    bool state_;
};

class QapiTemperatureSetResponse : public QapiCallbackData {
 public:
    bool status_;
};

class QapiTemperatureChangeResponse : public QapiCallbackData {
 public:
    bool status_;
};

class QapiPersistentDataNotify : public QapiCallbackData {
 public:
    bool persist_data_available_;
};

class QapiJoinResponse : public QapiCallbackData {
 public:
    bool status_;
};

typedef enum {
    APP_ZB_Client_Cluster_Basic,
    APP_ZB_Client_Cluster_Identify,
    APP_ZB_Client_Cluster_Groups,
    APP_ZB_Client_Cluster_Scenes,
    APP_ZB_Client_Cluster_OnOff,
    APP_ZB_Client_Cluster_LevelControl,
    APP_ZB_Client_Cluster_ColorControl,
    APP_ZB_Client_Cluster_Thermostat,

    APP_ZB_Client_Cluster_Count
} APP_ZB_Client_Cluster;

typedef enum {
    kSetTemperature
} WriteAttType;

typedef enum {
    APP_ZB_Server_Cluster_Identify,

    APP_ZB_Server_Cluster_Count
} APP_ZB_Server_Cluster;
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

typedef std::function<void(CallbackType, QapiCallbackData *)> QapiCallback;

class QapiControl {
 public:
    static std::shared_ptr<QapiControl> Create(bool use_persist, const std::string &persist_path);
    bool Initialise();
    bool SetCallback(const QapiCallback &callback);
    bool FormNetwork(uint32_t channel_mask);
    bool RestorePersistentData();
    bool SetPersistFilePath(const std::string &file_path);

    bool AllowDeviceJoining(uint8_t duration);
    bool SetDeviceOnOffState(const ZigbeeDevice &zigbee_device, bool state);
    bool SetGroupOnOffState(const uint16_t &group_id, bool state);
    //    bool SetDeviceTemperatureChange(const ZigbeeDevice &zigbee_device, int8_t setpoint_change);

    bool Stop();
    qapi_Status_t SendActiveEpReq(uint16_t nwkAddr);
    qapi_Status_t SendSimpleDescReq(uint16_t nwkAddr, uint8_t epAddr);
    qapi_Status_t AddToGroup(const ZigbeeDevice &zigbee_device, uint16_t group_id, std::string group_name, bool identifying);

    QapiCallback qapi_callback_;

    bool SetDeviceTemperature(const ZigbeeDevice &zigbee_device, int16_t setpoint_change);
    bool ChangeDeviceTemperature(const ZigbeeDevice &zigbee_device, int8_t setpoint_change);

    qapi_Status_t RemoveFromGroup(const ZigbeeDevice &zigbee_device, uint16_t group_id);

 private:
    qapi_ZB_Handle_t zigbee_handle_;
    qapi_ZB_Cluster_t clientClusterHandles_[APP_ZB_Client_Cluster_Count]; /* Local client cluster handles */
    qapi_ZB_Cluster_t serverClusterHandles_[APP_ZB_Server_Cluster_Count]; /* Local server cluster handles */
    uint8_t zcl_sequence_number_ = 0;
    uint32_t persist_handle_;

    qbool_t SetupEndpoint(void);
    uint8_t GetNextSeqNum(void);

    qapi_ZB_Cluster_t CreateServerClusterIdentify(uint8_t epAddr);
    qapi_ZB_Cluster_t CreateClientClusterBasic(uint8_t epAddr);
    qapi_ZB_Cluster_t CreateClientClusterIdentify(uint8_t epAddr);
    qapi_ZB_Cluster_t CreateClientClusterGroups(uint8_t epAddr);
    qapi_ZB_Cluster_t CreateClientClusterScenes(uint8_t epAddr);
    qapi_ZB_Cluster_t CreateClientClusterOnOff(uint8_t epAddr);
    qapi_ZB_Cluster_t CreateClientClusterLevelControl(uint8_t epAddr);
    qapi_ZB_Cluster_t CreateClientClusterColorControl(uint8_t epAddr);
    qapi_ZB_Cluster_t CreateClientClusterThermostat(uint8_t epAddr);

    //  struct Private;
    //  std::unique_ptr<Private> self_;
    //    static void ZB_Event_CB(qapi_ZB_Handle_t ZB_Handle, const qapi_ZB_Event_t* ZB_Event, uint32_t CB_Param);
    bool SetupIotdConnection();
};

#endif  // CONNECTIVITY_MANAGER_SRC_ZIGBEE_CONTROL_QUARTZ_CONTROL_H_
