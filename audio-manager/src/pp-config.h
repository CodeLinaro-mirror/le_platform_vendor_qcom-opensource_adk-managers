/*
 * Copyright (c) 2020-2021, The Linux Foundation. All rights reserved.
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
 *  @file    pp-config.h
 *  @brief   Post processing configuration
 *
 *  DESCRIPTION
 *    Post processing configuration details
 ***************************************************************/
#ifndef ADK_MANAGERS_AUDIO_MANAGER_SRC_PP_CONFIG_H_
#define ADK_MANAGERS_AUDIO_MANAGER_SRC_PP_CONFIG_H_

#include "audio-manager.h"
#include <iostream>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#ifdef HAVE_SYSTEMD
#include <systemd/sd-bus.h>
#endif

#define DBUS_OBJ_PATH AUDIOMANAGER_DBUS_OBJ_PATH "/ppconfiguration"
#define DBUS_IF_NAME AUDIOMANAGER_DBUS_IF_NAME ".ppconfiguration"
#define DBUS_PROP_AVAILABLE_PP_ELEMENTS "AvailablePPElements"
#define DBUS_PROP_GET_PP_ELEMENT "PPElement"
#define DBUS_PROP_AVAILABLE_PP_TOPOLOGIES "AvailablePPTopologies"
#define DBUS_PROP_GET_PP_TOPOLOGY "PPTopology"

/* PP Element information keys in database */
const std::string kPPElementListCount = "audio.manager.pp.elem_list.count";
const std::string kPPElementInfoPrefix = "audio.manager.pp.elem_list.";
const std::string kPPElementInfoName = "name";
const std::string kPPElementInfoType = "type";
const std::string kPPElementInfoTopologyId = "topology_id";

/* PP Topology information keys in database */
const std::string kPPTopologyListCount = "audio.manager.pp.tp_list.count";
const std::string kPPTopologyInfoPrefix = "audio.manager.pp.tp_list.";
const std::string kPPTopologyInfoCodec = "codec";
const std::string kPPTopologyInfoElementList = "elem_list";

/** Post processing (PP) element representing its information */

enum class ProcessorType {
    ARM = 0,
    DSP,
};

typedef struct PPElement_ {
    /** Name */
    std::string name;
    /** Processor */
    ProcessorType type;
    /** module id */
    std::string topology_id;
} PPElement;

/** Topology representing PP elements with its codec type */
typedef struct PPTopology_ {
    /** Codec extension */
    std::string codec;
    /** PP elements list */
    std::list<PPElement> elements;
} PPTopology;

/** Class representing the Post processing configuration and required information */
class PPConfig {
 public:
    PPConfig(adk::audiomanager::IAudioManager &audio_manager);
    ~PPConfig();
    /** Initializes the resources */
    void Init();
    /** Relinquish the resources */
    void Deinit();

    /* TODO: revist this list for properly separating into public vs private */
    bool IsPPElementValid(PPElement info);
    bool IsPPElementSupported(std::string name);
    std::list<PPElement> GetPPElementsFromString(std::string element_list);
    bool IsPPTopologyValid(PPTopology info);
    void SetPropertiesFromDB();
    void DbusInit();

 private:
    /** Instance to communicate with parent */
    adk::audiomanager::IAudioManager &audio_manager_;
    /** Supported PP elements list */
    std::map<std::string, PPElement> pp_elements_;
    /** PP topology list */
    std::map<std::string, PPTopology> pp_topologies_;

    /** SDBUS */
    sd_bus *dbus_conn_ = NULL;
    std::mutex *session_bus_mtx_ = NULL;

    static int method_pp_elements_list(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int method_pp_element_info(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int method_pp_topology_list(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
    static int method_pp_topology_info(sd_bus_message *m, void *userdata,
        sd_bus_error *ret_error);
};

#endif /* ADK_MANAGERS_AUDIO_MANAGER_SRC_PP_CONFIG_H_ */
