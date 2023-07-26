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
 *  @file    pa-sink-graph.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef ADK_MANAGERS_AUDIO_MANAGER_SRC_PA_SINK_GRAPH_H_
#define ADK_MANAGERS_AUDIO_MANAGER_SRC_PA_SINK_GRAPH_H_

#include <iostream>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <systemd/sd-bus.h>

#include "audio-manager.h"

class DeviceController;

/** Node representing PulseAudio sink with its attributes */

typedef struct SinkNode_ {
    /** Sink name */
    std::string name_;
    /** Sink index */
    uint32_t index_;
    /** Sink module name */
    std::string module_name_;
    /** Sink module index */
    uint32_t module_index_;
    /** Sink's slaves or child sinks */
    std::list<std::string> slaves_;
    /** Sink's parent */
    std::string parent_;
    /** Sink's sink input index */
    uint32_t si_index_;
    /** root node or not*/
    bool root_node_;
    /** Sink's participating flag*/
    bool participating_;
    /** Sink's own delay */
    uint64_t delay_;
    /** Combined delay of all the parent nodes above*/
    uint64_t path_delay_;
    /** Sink's allocated latency*/
    uint64_t allocated_latency_;
} SinkNode;

/** Struct representing each role and its details*/
struct RoleInfo {
    /** index stored in the DB*/
    uint32_t db_index_;
    /** List of the sinks associated with this role*/
    std::set<std::string> sinks_;
    /** Whether or not sinks with this role are participating
     * in sink graph latency computation  */
    bool participating_;
};

/** Struct representing each network sink*/
struct NetworkSinkInfo {
    /** index stored in the DB*/
    uint32_t db_index_;
    /** Network latency of the sink*/
    uint64_t latency_;
} ;

/** Class representing the PulseAudio sink graph and address required PulseAudio events related to sink graph */

class SinkGraph {
 public:
    SinkGraph(DeviceController *dc, adk::audiomanager::IAudioManager &audio_manager);
    ~SinkGraph() = default;
    /** Initializes the resources */
    void Init(std::mutex *mtx);
    /** Relinquish the resources */
    void Deinit();
    /** Pause/Resume latency framework*/
    void PauseLatencyFramework() {
        fwk_running_ = false;
    }
    void ResumeLatencyFramework() {
        fwk_running_ = true;
    }
    /** Creates a node representing PulseAudio sink with required attributes.
     * Computes its downstream delay if child/slave nodes exists.
     * Computes the parents downstream delay till the default-sink/sink with no parent of sink graph.
     * Add the created node in the local cache */
    void CreateSinkNode(std::string name, uint32_t index, std::string m_name, uint32_t m_index, std::list<std::string> slaves);
    /** Relinquish links associated with its parent.
     * Computes the parents downstream delay till the default-sink/sink with no parent of sink graph.
     * Removes/deletes the node from local cache  */
    void RemoveSinkNode(uint32_t id);
    /** Update the sinks own delay.
     * Computes its downstream delay followed by parent till the default-sink/sink with no parent of sink graph */
    void UpdateSinkNodeDelay(std::string snk_name, uint64_t delay);
    /** Update the sink node with newly created sink input */
    void UpdateSinkNodeOnSinkInputNew(uint32_t si_index, uint32_t snk_index);
    /** Update the sink input to corresponding sink node and compute its downstream delay if,
     * Sink input is moved from old to any other node in sink graph */
    void UpdateSinkNodeOnSinkInputChange(uint32_t si_index, uint32_t snk_index);
    /** Reset the sink node's sink input  */
    void UpdateSinkNodeOnSinkInputRemoval(uint32_t si_index);
    /** Set the default sink of the sink graph which is splitter_music with no AllPlay and group_manager with AllPlay  */
    void SetDefaultSink(std::string snk_name);
    /** Get sink's own delay  */
    uint64_t GetSinkNodeDelay(std::string snk_name);
    /** Get sink graph delay  */
    uint64_t GetSinkGraphDelay();
    /** Get sink's sink-input index by sink's name */
    uint32_t GetSinkInputIndex(std::string snk_name);
    /** Get sink module index by its name */
    uint32_t GetSinkModuleIndex(std::string snk_name);
    /** Get sink index by its name */
    uint32_t GetSinkIndex(std::string snk_name);

    void UpdateSinkLatency(std::string snk_name, uint64_t latency);
    uint64_t GetUserLatency();
    bool SetUserLatency(uint64_t user_latency);
    void SetPipelineDelay(uint64_t pipeline_delay);
    void SetTTPOffset(uint64_t ttp_offset);
    uint64_t GetTTPOffset();
    bool GetRoleParticipation(const std::string &role);
    bool SetRoleParticipation(const std::string &role, bool flag);
    bool GetNetworkLatency(const std::string &sink_name, uint64_t* latency);
    bool SetNetworkLatency(const std::string &sink_name, uint64_t latency);
    uint64_t GetRoleMinimumLatency(const std::string &role);
    bool SetSinksParticipation(const std::string &role, bool part_flag);
    std::set<std::string> GetRoleSinks(const std::string &role);
    std::list<std::string> GetRoles();

 public:
    static int get_minimum_latency_cb(sd_bus_message *m, void *userdata,
        sd_bus_error *rerror);

 private:
    /** Instance to communicate delay to parent */
    DeviceController *device_controller_;
    /** IAudioManager for config access */
    adk::audiomanager::IAudioManager &audio_manager_;
    /** Name of default sink of sink graph */
    std::string default_sink_;
    /** Local cache of all nodes representing PulseAudio sinks */
    std::map<std::string, std::shared_ptr<SinkNode>> sink_nodes_;
    /** Mutex employed to synchronize delay computation */
    std::mutex *latency_mtx_;
    /**Local cache of just the root sinks and its the path latency*/
    std::vector<std::shared_ptr<SinkNode>> root_nodes_;

    bool fwk_running_ = false;
    uint64_t pipeline_latency_ = 0;
    uint64_t graph_latency_;
    uint64_t user_latency_ = 0;
    uint64_t ttp_offset_ = 0;
    uint role_count_ = 0;
    /** Role and its property mapping*/
    std::map<std::string, RoleInfo> role_nodes_;

    uint network_sink_count_ = 0;
    /** Network sink and its property mapping*/
    std::map<std::string, NetworkSinkInfo> nw_sink_nodes_;

    /** Prevent loss of bt delay value when UpdateSinkDelay called
     *  before sink node creation is complete*/
    uint64_t bt_sink_delay_ = 0;

    /** loads delay framework settings from DB */
    void LoadDBSettings();
    bool IsSinkParticipating(std::string snk_name);
    bool IsSinkInAnyRole(std::string snk_name);
    bool IsNetworkSink(std::string sink_name);

    uint64_t DBusGetMinimumLatency(std::string snk_name, int index);
    void DBusSetAllocatedLatency(int index, uint64_t latency);
    void DBusSetNetworkLatency(int index, uint64_t latency);

    void RecomputeDelays();
    uint64_t ComputeSinkGraphLatency(std::string s_name);
    void UpdateAllocatedLatency();

    /** Get sink node by its name */
    std::shared_ptr<SinkNode> GetSinkNodeByName(std::string snk_name);
    /** Get sink node by its index */
    std::shared_ptr<SinkNode> GetSinkNodeByIndex(uint32_t snk_index);
    /** Get sink node by its sink input index */
    std::shared_ptr<SinkNode> GetSinkNodeBySinkInputIndex(uint32_t si_index);
    /** Get parent node of given sink */
    std::shared_ptr<SinkNode> FindParentSinkNode(std::string snk_name);
    //    void PrintSinkInputList();
};

#endif /* ADK_MANAGERS_AUDIO_MANAGER_SRC_PA_SINK_GRAPH_H_ */
