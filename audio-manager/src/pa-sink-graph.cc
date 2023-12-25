/*
 * Copyright (c) 2019-2021, The Linux Foundation. All rights reserved.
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

#include "pa-sink-graph.h"

#include <chrono>
#include <sstream>
#include <string>

#include "adk/log.h"
#include "device-controller.h"

#define LOGTAG "PA_SINK_GRAPH "

enum PASinkModule {
    OFFLOAD0 = 0,
    OFFLOAD0_DOWNMIX,
    OFFLOAD0_DOWNMIX_TTP,
    OFFLOAD1,
    OFFLOAD_LOW_LATENCY,
    OFFLOAD_LOW_LATENCY_TTP,
    LOW_LATENCY0,
    ULTRA_LOW_LATENCY0,
    REMAP_SINK,
    COMBINE_SINK,
    NULL_SINK,
    BT_SINK,
    ALLPLAY_GROUP_MANAGER,
    ALLPLAY_TS_RENDERER,
    ALLPLAY_MULTICHANNEL,
    ALLPLAY_MULTIROOM,
    MOD_COUNT
};

static constexpr char kUserLatency[] = "audio.manager.ttp.delayfwk.user.latency";

static constexpr char kRoleCount[] = "audio.manager.ttp.delayfwk.role.count";
static constexpr char kRoleMappingPrefix[] = "audio.manager.ttp.delayfwk.role";
static constexpr char kRoleName[] = "name";
static constexpr char kRoleSinkList[] = "sinklist";
static constexpr char kRoleFlag[] = "flag";

static constexpr char kNetworkSinkCount[] = "audio.manager.ttp.delayfwk.network.sink.count";
static constexpr char kNetworkSinkPrefix[] = "audio.manager.ttp.delayfwk.network.sink";
static constexpr char kNetworkSinkName[] = "name";
static constexpr char kNetworkSinkLatency[] = "latency";

const std::string kOffloadBta2dpSink = "offload-bta2dp";
const std::string kBluezSink = "bluez_sink";

static constexpr auto kPABuffering = std::chrono::milliseconds{100};

static const uint64_t pa_sink_module_delay[PASinkModule::MOD_COUNT] = {
    [PASinkModule::OFFLOAD0] = 20000,
    [PASinkModule::OFFLOAD0_DOWNMIX] = 20000,
    [PASinkModule::OFFLOAD0_DOWNMIX_TTP] = 20000,
    [PASinkModule::OFFLOAD1] = 20000,
    [PASinkModule::OFFLOAD_LOW_LATENCY] = 10000,
    [PASinkModule::OFFLOAD_LOW_LATENCY_TTP] = 10000,
    [PASinkModule::LOW_LATENCY0] = 10000,
    [PASinkModule::ULTRA_LOW_LATENCY0] = 5000,
    [PASinkModule::REMAP_SINK] = 0,
    [PASinkModule::COMBINE_SINK] = 0,
    [PASinkModule::NULL_SINK] = 0,
    [PASinkModule::BT_SINK] = 0,
    [PASinkModule::ALLPLAY_GROUP_MANAGER] = 0,
    [PASinkModule::ALLPLAY_TS_RENDERER] = 0,
    [PASinkModule::ALLPLAY_MULTICHANNEL] = 75000,
    [PASinkModule::ALLPLAY_MULTIROOM] = 0};

static uint64_t GetPAModuleFixedDelay(std::string m_name, std::string snk_name) {
    ADK_LOG_INFO(LOGTAG "%s %s %s", __func__, m_name.c_str(), snk_name.c_str());

    if (m_name.compare("module-qahw-card") == 0) {
        if (snk_name.compare("offload0") == 0)
            return pa_sink_module_delay[PASinkModule::OFFLOAD0];
        else if (snk_name.compare("offload0-downmix") == 0)
            return pa_sink_module_delay[PASinkModule::OFFLOAD0_DOWNMIX];
        else if (snk_name.compare("offload0-downmix-ttp") == 0)
            return pa_sink_module_delay[PASinkModule::OFFLOAD0_DOWNMIX_TTP];
        else if (snk_name.compare("offload1") == 0)
            return pa_sink_module_delay[PASinkModule::OFFLOAD1];
        else if (snk_name.compare("offload-low-latency") == 0)
            return pa_sink_module_delay[PASinkModule::OFFLOAD_LOW_LATENCY];
        else if (snk_name.compare("offload-low-latency-ttp") == 0)
            return pa_sink_module_delay[PASinkModule::OFFLOAD_LOW_LATENCY_TTP];
        else if (snk_name.compare("low-latency0") == 0)
            return pa_sink_module_delay[PASinkModule::LOW_LATENCY0];
        else if (snk_name.compare("ultra-low-latency0") == 0)
            return pa_sink_module_delay[PASinkModule::ULTRA_LOW_LATENCY0];
        else if (snk_name.compare("offload-bta2dp") == 0)
            return pa_sink_module_delay[PASinkModule::BT_SINK];

        else
            return 20;  // Sink exists but doesn't match any of above type than default offload sink delay is 20ms
    } else if (m_name.compare("module-remap-sink") == 0)
        return pa_sink_module_delay[PASinkModule::REMAP_SINK];
    else if (m_name.compare("module-combine-sink") == 0)
        return pa_sink_module_delay[PASinkModule::COMBINE_SINK];
    else if (m_name.compare("module-null-sink") == 0)
        return pa_sink_module_delay[PASinkModule::NULL_SINK];
    else if (snk_name.find("bluez_sink") != std::string::npos)
        return pa_sink_module_delay[PASinkModule::BT_SINK];
    else if (snk_name.compare("group_manager") == 0)
        return pa_sink_module_delay[PASinkModule::ALLPLAY_GROUP_MANAGER];
    else if (snk_name.compare("user_config_remap.ts_renderer") == 0)
        return pa_sink_module_delay[PASinkModule::ALLPLAY_TS_RENDERER];
    else if (snk_name.compare("multichannel") == 0)
        return pa_sink_module_delay[PASinkModule::ALLPLAY_MULTICHANNEL];
    else if (snk_name.compare("multiroom") == 0)
        return pa_sink_module_delay[PASinkModule::ALLPLAY_MULTIROOM];
    else
        return 5;  // Sink exists but doesn't match any of above type than default delay is 5ms
}

SinkGraph::SinkGraph(DeviceController *dc, adk::audiomanager::IAudioManager &audio_manager)
    : device_controller_(dc)
    , audio_manager_(audio_manager) {
}

void SinkGraph::Init(std::mutex *mtx) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    latency_mtx_ = mtx;
    LoadDBSettings();
}

void SinkGraph::Deinit() {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    if (device_controller_)
        device_controller_ = NULL;

    if (latency_mtx_)
        latency_mtx_ = NULL;

    default_sink_.clear();
    sink_nodes_.clear();
}

void SinkGraph::LoadDBSettings() {
    ADK_LOG_INFO(LOGTAG "SinkGraph::LoadDBSettings");
    int tmp;
    std::string role_name, role_sinks;
    bool role_flag;

    if (audio_manager_.Load(kUserLatency, &tmp)) {
        user_latency_ = tmp*1000;
        ADK_LOG_INFO(LOGTAG "User latency : %d\n", user_latency_);
    }

    if (audio_manager_.Load(kRoleCount, &tmp)) {
        role_count_ = tmp;
        ADK_LOG_INFO(LOGTAG "Number of roles : %d\n", role_count_);
        bool participation = false;
        for (int i = 0; i < role_count_; i++) {
            audio_manager_.Load(kRoleMappingPrefix, i, kRoleName, &role_name);
            audio_manager_.Load(kRoleMappingPrefix, i, kRoleSinkList, &role_sinks);
            audio_manager_.Load(kRoleMappingPrefix, i, kRoleFlag, &role_flag);
            RoleInfo role_info;
            role_info.participating_ = role_flag;
            participation |= role_flag;
            role_info.db_index_ = i;
            std::string sink_name;
            std::istringstream sink_list(role_sinks);
            while(std::getline(sink_list, sink_name, ',')) {
                role_info.sinks_.insert(sink_name);
            }
            role_nodes_[role_name] = role_info;
            ADK_LOG_INFO(LOGTAG "Role Info : %s %s %d\n", role_name.c_str(), role_sinks.c_str(), role_flag);
        }
        if (!participation) {
            ADK_LOG_ERROR(LOGTAG "No role is participating");
        }
        assert(participation);
    }

    std::string network_sink_name;
    int latency;
    if (audio_manager_.Load(kNetworkSinkCount, &tmp)) {
        network_sink_count_ = tmp;
        ADK_LOG_INFO(LOGTAG "Number of network sinks : %d\n", network_sink_count_);
        for (int i = 0; i < network_sink_count_; i++) {
            NetworkSinkInfo nw_sink_info;
            audio_manager_.Load(kNetworkSinkPrefix, i, kNetworkSinkName, &network_sink_name);
            audio_manager_.Load(kNetworkSinkPrefix, i, kNetworkSinkLatency, &latency);
            latency = latency * 1000;
            nw_sink_info.db_index_ = i;
            nw_sink_info.latency_ = latency;
            nw_sink_nodes_[network_sink_name] = nw_sink_info;
            ADK_LOG_INFO(LOGTAG "Network sinks Info : %s %d\n", network_sink_name.c_str(), latency);
        }
    }
}

std::shared_ptr<SinkNode> SinkGraph::FindParentSinkNode(std::string snk_name) {
    ADK_LOG_INFO(LOGTAG "%s %s", __func__, snk_name.c_str());
    for (auto i = sink_nodes_.begin(); i != sink_nodes_.end(); i++) {
        if (i->second) {
            ADK_LOG_INFO(LOGTAG "%s check slaves of %s", __func__,i->second->name_.c_str() );
            auto j = std::find(i->second->slaves_.begin(), i->second->slaves_.end(), snk_name);
            if (j != i->second->slaves_.end()) {
                return i->second;
            }
        }
    }
    return NULL;
}

std::shared_ptr<SinkNode> SinkGraph::GetSinkNodeByName(std::string snk_name) {
    ADK_LOG_INFO(LOGTAG "%s %s", __func__, snk_name.c_str());
    auto it = sink_nodes_.find(snk_name);
    if (it != sink_nodes_.end()) {
        return it->second;
    }
    return NULL;
}

uint32_t SinkGraph::GetSinkModuleIndex(std::string snk_name) {
    ADK_LOG_INFO(LOGTAG "%s %s", __func__, snk_name.c_str());
    auto it = sink_nodes_.find(snk_name);
    if (it != sink_nodes_.end()) {
        return (it->second)->module_index_;
    }
    return PA_INVALID_INDEX;
}

uint32_t SinkGraph::GetSinkIndex(std::string snk_name) {
    ADK_LOG_INFO(LOGTAG "%s %s", __func__, snk_name.c_str());
    auto it = sink_nodes_.find(snk_name);
    if (it != sink_nodes_.end()) {
        return (it->second)->index_;
    }
    return PA_INVALID_INDEX;
}

std::shared_ptr<SinkNode> SinkGraph::GetSinkNodeByIndex(uint32_t snk_index) {
    ADK_LOG_INFO(LOGTAG "%s %" PRIu32, __func__, snk_index);
    for (auto it = sink_nodes_.begin(); it != sink_nodes_.end(); it++) {
        if (it->second) {
            if (it->second->index_ == snk_index) {
                return it->second;
            }
        }
    }
    return NULL;
}

std::shared_ptr<SinkNode> SinkGraph::GetSinkNodeBySinkInputIndex(uint32_t si_index) {
    ADK_LOG_INFO(LOGTAG "%s %" PRIu32, __func__, si_index);
    for (auto it = sink_nodes_.begin(); it != sink_nodes_.end(); it++) {
        if (it->second) {
            if (it->second->si_index_ == si_index) {
                return it->second;
            }
        }
    }
    return NULL;
}

/*void SinkGraph::PrintSinkInputList() {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    for (auto it = sink_nodes_.begin(); it != sink_nodes_.end(); it++) {
        if (it->second) {
            ADK_LOG_INFO(LOGTAG "%s snk_name:%s si_id:%d snk_id:%d", __func__, it->first.c_str(), it->second->si_index_, it->second->index_);
        }
    }
}*/

bool SinkGraph::IsSinkInAnyRole(std::string sink_name) {
    // bluez_sink is a dynamic sink with sink name dependent on bd address of device
    // sink name format is bluez_sink.<bd address>.a2dp_sink
    // we will use "bluez_sink" to refer these dynamic sinks
    if(sink_name.find(kBluezSink) != std::string::npos) {
        sink_name = kBluezSink;
    }
    for(const auto& r:role_nodes_) {
        auto it = r.second.sinks_.find(sink_name);
        if(it != r.second.sinks_.end()) {
            return true;
        }
    }
    return false;
}

bool SinkGraph::IsNetworkSink(std::string sink_name) {
    return (nw_sink_nodes_.find(sink_name) != nw_sink_nodes_.end());
}

bool SinkGraph::IsSinkParticipating(std::string sink_name) {
    // bluez_sink is a dynamic sink with sink name dependent on bd address of device
    // sink name format is bluez_sink.<bd address>.a2dp_sink
    // we will use "bluez_sink" to refer these dynamic sinks
    if(sink_name.find(kBluezSink) != std::string::npos) {
        sink_name = kBluezSink;
    }
    for(const auto& r:role_nodes_) {
        auto it = r.second.sinks_.find(sink_name);
        if(it != r.second.sinks_.end()) {
                return r.second.participating_;
        }
    }
    return false;
}

void SinkGraph::CreateSinkNode(std::string name, uint32_t index, std::string m_name, uint32_t m_index, std::list<std::string> slaves) {
    ADK_LOG_INFO(LOGTAG "%s %s %d %s %d", __func__, name.c_str(), index, m_name.c_str(), m_index);
    std::lock_guard<std::mutex> compute_delay_lock(*latency_mtx_);

    uint64_t max_delay = 0;
    m_name.erase(m_name.end() - 2, m_name.end());  //To remove '.c' from the driver name
    std::shared_ptr<SinkNode> pa_snode(new SinkNode());
    pa_snode->name_ = name;
    pa_snode->index_ = index;
    pa_snode->module_name_ = m_name;
    pa_snode->module_index_ = m_index;
    pa_snode->si_index_ = PA_INVALID_INDEX;
    pa_snode->path_delay_ = 0;
    pa_snode->allocated_latency_ = 0;
    pa_snode->root_node_ = false;
    pa_snode->slaves_ = slaves;

    pa_snode->delay_ = GetPAModuleFixedDelay(pa_snode->module_name_, pa_snode->name_);
    // TODO: memleak??, if we are tyring adding the same sink multiple times
    // what happens to old allocation
    sink_nodes_.emplace(pa_snode->name_, pa_snode);

    if(slaves.empty()) {
        pa_snode->root_node_ = true;
        pa_snode->participating_ = IsSinkParticipating(name);

        if (IsNetworkSink(name)) {
            DBusSetNetworkLatency(index, nw_sink_nodes_[name].latency_);
        }

        if(IsSinkInAnyRole(name)) {
            root_nodes_.push_back(pa_snode);
            device_controller_->StartListenforMinimumLatenyUpdateSignal(index);
            uint64_t min_delay;
            // bluez_sink and offload-bta2dp sinks are not supported by DBusGetMinimumLatency().
            // bt_sink_delay_ is update when UpdateSinkDelay receives delay value for bt before
            // CreateSinkNode is triggered for dynamic sinks offload-bta2dp/bluez_sink.
            if (name.compare(kOffloadBta2dpSink) == 0 || name.find(kBluezSink) != std::string::npos) {
                min_delay = bt_sink_delay_;
            } else {
                min_delay = DBusGetMinimumLatency(name, index);
            }
            if (min_delay != (uint64_t)-1) {
                pa_snode->delay_ = min_delay;
            }
        }
    } else {
        for (auto it = slaves.begin(); it != slaves.end(); it++) {
            if (sink_nodes_.find(*it) == sink_nodes_.end()) {
                continue;
            }

            auto p = sink_nodes_[*it];
            if (p) {
                p->parent_ = pa_snode->name_;
            }
        }
    }

    if (fwk_running_) {
        RecomputeDelays();
    }
}

void SinkGraph::RemoveSinkNode(uint32_t id) {
    ADK_LOG_INFO(LOGTAG "%s %" PRIu32, __func__, id);
    std::lock_guard<std::mutex> compute_delay_lock(*latency_mtx_);

    std::string snk_name, parent_name;
    std::list<std::string> s_list;
    for (auto it = sink_nodes_.begin(); it != sink_nodes_.end(); it++) {
        if (it->second) {
            if (it->second->index_ == id) {
                snk_name = it->first;
                parent_name = it->second->parent_;
                s_list = it->second->slaves_;
                break;
            }
        }
    }

    for (auto it = s_list.begin(); it != s_list.end(); it++) {
        auto q = GetSinkNodeByName(*it);
        if (q) {
            q->parent_.clear();
        }
    }

    ADK_LOG_INFO(LOGTAG "%s %s", __func__, snk_name.c_str());
    auto node = GetSinkNodeByName(snk_name);
    if (node && node->root_node_) {
        root_nodes_.erase(std::remove_if(root_nodes_.begin(), root_nodes_.end(),
                [node](std::shared_ptr<SinkNode> rnode) -> bool {
                    return rnode->index_ == node->index_;
                }
            ),root_nodes_.end());
    }
    sink_nodes_.erase(snk_name);

    // bt_sink_delay_ need to be reset to 0 so that we dont use old delay value to sink which doesn't
    // report delay value.
    if (snk_name.compare(kOffloadBta2dpSink) == 0 || snk_name.find(kBluezSink) != std::string::npos) {
        bt_sink_delay_ = 0;
    }
    if(IsSinkInAnyRole(snk_name)) {
        device_controller_->StopListenforMinimumLatenyUpdateSignal(id);
    }
    if (!parent_name.empty()) {
        RecomputeDelays();
    }
}

void SinkGraph::UpdateSinkNodeDelay(std::string snk_name, uint64_t delay) {
    ADK_LOG_INFO(LOGTAG "%s %s delay:%" PRIu64, __func__, snk_name.c_str(), delay);
    std::lock_guard<std::mutex> compute_delay_lock(*latency_mtx_);
    auto p = GetSinkNodeByName(snk_name);
    if (p) {
        p->delay_ = delay;
        //p->Ddelay_ = delay;
        if ((!p->parent_.empty()) || (!p->slaves_.empty())) {
            RecomputeDelays();
        }
    } else {
        // UpdateSinkNodeDelay for sink offload-bta2dp/bluez_sink is called before a SinkNode
        // is Created for these sinks. bt_sink_delay_ is used during CreateSinkNode to initialize delay
        if(snk_name.compare(kOffloadBta2dpSink) == 0 || snk_name.find(kBluezSink) != std::string::npos) {
            bt_sink_delay_ = delay;
        }
    }
}

void SinkGraph::UpdateSinkNodeOnSinkInputNew(uint32_t si_index, uint32_t snk_index) {
    ADK_LOG_INFO(LOGTAG "%s sink_input:%" PRIu32 " sink:%" PRIu32, __func__, si_index, snk_index);
    std::lock_guard<std::mutex> compute_delay_lock(*latency_mtx_);
    auto p = GetSinkNodeByIndex(snk_index);
    if (p) {
        p->si_index_ = si_index;
    }
    //    PrintSinkInputList();
}

void SinkGraph::UpdateSinkNodeOnSinkInputChange(uint32_t si_index, uint32_t snk_index) {
    ADK_LOG_INFO(LOGTAG "%s sink_input:%" PRIu32 " sink:%" PRIu32, __func__, si_index, snk_index);
    std::lock_guard<std::mutex> compute_delay_lock(*latency_mtx_);
    std::string parent, old_child, new_child;
    auto it = sink_nodes_.begin();
    for (; it != sink_nodes_.end(); it++) {
        if (it->second) {
            if (it->second->si_index_ == si_index) {
                if (it->second->index_ == snk_index) {
                    return;
                } else {
                    break;
                }
            }
        }
    }

    if (it == sink_nodes_.end()) {
        return;
    }

    auto p = GetSinkNodeBySinkInputIndex(si_index);
    if (p) {
        p->si_index_ = PA_INVALID_INDEX;
        parent = p->parent_;
        p->parent_.clear();
        old_child = p->name_;
    }

    auto q = GetSinkNodeByIndex(snk_index);
    if (q) {
        q->si_index_ = si_index;
        q->parent_ = parent;
        new_child = q->name_;
    }

    auto r = GetSinkNodeByName(parent);
    if (r) {
        auto i = std::find(r->slaves_.begin(), r->slaves_.end(), old_child);
        if (i != r->slaves_.end()) {
            r->slaves_.erase(i);
        }
        r->slaves_.push_back(new_child);
        RecomputeDelays();
    }
    //    PrintSinkInputList();
}

void SinkGraph::UpdateSinkNodeOnSinkInputRemoval(uint32_t si_index) {
    ADK_LOG_INFO(LOGTAG "%s sink_input:%" PRIu32, __func__, si_index);
    std::lock_guard<std::mutex> compute_delay_lock(*latency_mtx_);
    auto p = GetSinkNodeBySinkInputIndex(si_index);
    if (p) {
        p->si_index_ = PA_INVALID_INDEX;
    }
    //    PrintSinkInputList();
}

void SinkGraph::SetDefaultSink(std::string snk_name) {
    ADK_LOG_INFO(LOGTAG "%s %s", __func__, snk_name.c_str());
    default_sink_ = snk_name;
}

uint64_t SinkGraph::GetSinkNodeDelay(std::string snk_name) {
    ADK_LOG_INFO(LOGTAG "%s %s", __func__, snk_name.c_str());
    auto p = GetSinkNodeByName(snk_name);
    if (p) {
        return p->delay_;
    }
    return 0;
}

void SinkGraph::RecomputeDelays() {
    graph_latency_ = ComputeSinkGraphLatency(default_sink_);
    device_controller_->SinkGraphDelayUpdate(graph_latency_);
}

uint64_t SinkGraph::ComputeSinkGraphLatency(std::string s_name) {
    ADK_LOG_INFO(LOGTAG "%s %s", __func__, s_name.c_str());
    auto node = GetSinkNodeByName(s_name);
    if(!node) {
        return 0;
    }
    auto parent = GetSinkNodeByName(node->parent_);
    if(parent) {
        node->path_delay_ = parent->path_delay_ + parent->delay_;
    }

    uint64_t node_delay = node->delay_;
    /** Root node */
    if (node->slaves_.empty()) {
        if (!node->participating_) {
            ADK_LOG_INFO(LOGTAG "%s %s not participating",__func__, s_name.c_str());
            node_delay = 0;
        }
        ADK_LOG_INFO(LOGTAG "%s %s root node delay:%" PRIu64 " path_delay:%" PRIu64,
            __func__, s_name.c_str(), node_delay, node->path_delay_);
        return node_delay;
    }

    uint64_t max_slave_delay = 0;
    node->participating_ = false;
    for (auto it = node->slaves_.begin(); it != node->slaves_.end(); it++) {
        if (sink_nodes_.find(*it) == sink_nodes_.end()) {
            continue;
        }

        auto r = sink_nodes_[*it];
        if (r) {
            max_slave_delay = std::max(max_slave_delay, ComputeSinkGraphLatency(r->name_));
            node->participating_ |= r->participating_;
        }
    }
    if (!node->participating_) {
        node_delay = 0;
        ADK_LOG_INFO(LOGTAG "%s %s not participating",__func__, s_name.c_str());
    }
    else {
        node_delay += max_slave_delay;
    }
    ADK_LOG_INFO(LOGTAG "%s %s Node delay:%" PRIu64 " path_delay:%" PRIu64,
        __func__, s_name.c_str(), node_delay, node->path_delay_);
    return node_delay;
}

void SinkGraph::SetPipelineDelay(uint64_t pipeline_delay) {
    ADK_LOG_DEBUG(LOGTAG "%s : %" PRIu64, __func__, pipeline_delay);
    pipeline_latency_ = pipeline_delay;
}

void SinkGraph::SetTTPOffset(uint64_t ttp_offset) {
    ADK_LOG_INFO(LOGTAG "%s ", __func__);
    if(ttp_offset != ttp_offset_) {
        ADK_LOG_DEBUG(LOGTAG "%s : %" PRIu64, __func__, ttp_offset);
        ttp_offset_ = ttp_offset;
        UpdateAllocatedLatency();
    }
}

uint64_t SinkGraph::GetTTPOffset() {
    return ttp_offset_;
}

void SinkGraph::UpdateAllocatedLatency() {
    for(auto node : root_nodes_) {
        // Root sinks use the allocated latency to know when to get a packet
        // from upstream, which means it must account for the cost of the
        // whole PA pipeline.
        // Add a fix value to try to read the packet early in case it's already
        // available (better to buffer the packets in the root sinks than in
        // GST/protocol-native).
        uint64_t allocated_latency = ttp_offset_ - pipeline_latency_ + std::chrono::duration_cast<std::chrono::microseconds>(kPABuffering).count();
        ADK_LOG_INFO(LOGTAG "%s %s allocated latency is %" PRIu64 " (root)",
            __func__, node->name_.c_str(), allocated_latency);
        DBusSetAllocatedLatency(node->index_, allocated_latency);
    }

    // In constract, the default sink will use the allocated latency to compute
    // the timestamps if needed. So it shouldn't account for any upstream
    // cost (protocol-native). And since it doesn't read the packets on its
    // own (it reads one because a root sink requested one), it doesn't need
    // any "buffering"
    auto d = GetSinkNodeByName(default_sink_);
    if (d) {
        uint64_t allocated_latency = ttp_offset_ - pipeline_latency_;
        ADK_LOG_INFO(LOGTAG "%s %s allocated latency is %" PRIu64 " (default)",
            __func__, d->name_.c_str(), allocated_latency);
        DBusSetAllocatedLatency(d->index_, ttp_offset_ - pipeline_latency_);
    } else {
        ADK_LOG_INFO(LOGTAG "%s No sink Node for default sink (%s)", __func__,
            default_sink_.c_str());
    }
}

uint64_t SinkGraph::GetSinkGraphDelay() {
    ADK_LOG_INFO(LOGTAG "%s %s", __func__, default_sink_.c_str());
    graph_latency_ = ComputeSinkGraphLatency(default_sink_);
    return graph_latency_;
}

uint32_t SinkGraph::GetSinkInputIndex(std::string snk_name) {
    ADK_LOG_INFO(LOGTAG "%s %s", __func__, snk_name.c_str());
    auto p = GetSinkNodeByName(snk_name);
    if (p) {
        return p->si_index_;
    }
    return PA_INVALID_INDEX;
}

uint64_t SinkGraph::GetUserLatency() {
    return user_latency_;
}

bool SinkGraph::SetUserLatency(uint64_t user_latency) {
    int tmp = (user_latency + 500)/1000; //round off and convert to millisec
    user_latency = tmp * 1000; //use the rounded off value
    if (user_latency_ == user_latency) {
        return true;
    }
    if (!audio_manager_.Save(kUserLatency, tmp)) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to save user latency as %d (ms)", __func__, tmp);
        return false;
    }
    user_latency_ = user_latency;
    device_controller_->UserLatencyUpdate(user_latency_);
    return true;
}

bool SinkGraph::GetRoleParticipation(const std::string &role) {
    auto it = role_nodes_.find(role);
    if(it == role_nodes_.end()){
        ADK_LOG_ERROR(LOGTAG "%s can't find the role name %s in the current role list", role.c_str());
        return false;
    }
    return it->second.participating_;
}

bool SinkGraph::SetRoleParticipation(const std::string &role, bool participate) {
    auto it = role_nodes_.find(role);
    if(it == role_nodes_.end()) {
        ADK_LOG_ERROR(LOGTAG "%s can't find the role name %s in the current role list", __func__, role.c_str());
        return false;
    }
    if(it->second.participating_ == participate) {
        return true;
    }
    /** Iterate through the role to ensure minimum one role will be participating after this set */
    if (!participate) {
        bool other_participant = std::any_of(role_nodes_.begin(), role_nodes_.end(),
                                [&role](auto &&r) { return (r.first != role) && r.second.participating_;});
        if (!other_participant) {
            ADK_LOG_ERROR(LOGTAG "%s No other roles participating. Cannot set %s role participation to %u",
            __func__, role.c_str(), participate);
            return false;
        }
    }

    std::string key = kRoleMappingPrefix + std::string(".") + std::to_string(it->second.db_index_) + std::string(".") + kRoleFlag;
    ADK_LOG_DEBUG(LOGTAG "%s : key %s", __func__, key.c_str());
    if (!audio_manager_.Save(key , participate)) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to set role flag for %s", __func__, role.c_str());
        return false;
    }
    it->second.participating_ = participate;
    if (SetSinksParticipation(role, participate)) {
        /** Note: Unlike the latency, the participation flag is handled entirely in audio-manager
         * so there is no external event to trigger a recomputation of the delays
         * explicitly recompute them now */
        RecomputeDelays();
    }
    device_controller_->RoleParticipationUpdated();
    return true;
}

bool SinkGraph::SetSinksParticipation(const std::string &role, bool participating) {
    bool ret = false;
    auto it = role_nodes_.find(role);
    if(it != role_nodes_.end()) {
        for (auto s: it->second.sinks_) {
            auto node = GetSinkNodeByName(s);
            if(node) {
                node->participating_ = participating;
                ret = true;
            }
        }
    }
    return ret;
}

std::list<std::string> SinkGraph::GetRoles() {
    std::list<std::string> r_list;
    for(const auto& r:role_nodes_) {
        r_list.push_back(r.first);
    }
    return r_list;
}

std::set<std::string> SinkGraph::GetRoleSinks(const std::string &role) {
    std::set<std::string> sinks;
    auto it = role_nodes_.find(role);
    if(it != role_nodes_.end()) {
        sinks = it->second.sinks_;
    }
    return sinks;
}

bool SinkGraph::GetNetworkLatency(const std::string &sink_name, uint64_t* latency) {
    if(IsNetworkSink(sink_name)) {
        *latency = nw_sink_nodes_[sink_name].latency_;
        return true;
    }
    return false;
}

bool SinkGraph::SetNetworkLatency(const std::string &sink_name, uint64_t latency) {
    int tmp = (latency + 500)/1000; //round off and convert to millisec
    latency = tmp * 1000; //use the rounded off value
    auto it = nw_sink_nodes_.find(sink_name);
    if(it == nw_sink_nodes_.end()) {
        ADK_LOG_ERROR(LOGTAG "%s can't find the sink name %s in the current network sink list", __func__, sink_name.c_str());
        return false;
    }
    if(it->second.latency_ == latency) {
        return true;
    }
    std::string key = kNetworkSinkPrefix + std::string(".") + std::to_string(it->second.db_index_) + std::string(".") + kNetworkSinkLatency;
    ADK_LOG_DEBUG(LOGTAG "%s : key %s", __func__, key.c_str());
    if (!audio_manager_.Save(key , tmp)) {
        ADK_LOG_ERROR(LOGTAG "%s Failed to set network latency for", __func__, sink_name.c_str());
        return false;
    }
    it->second.latency_ = latency;
    auto d = GetSinkNodeByName(sink_name);
    if(d) {
        /** Note: We only set the network latency value to sink and
         * let sink notify if there is a change in its minimum latency accordingly.
         * Sink graph latency latency will be recomputed once there is a change in sink minimum delay
         */
        DBusSetNetworkLatency(d->index_, latency);
    }
    return true;
}

uint64_t SinkGraph::GetRoleMinimumLatency(const std::string &role) {
    uint64_t min_latency = 0;
    auto it = role_nodes_.find(role);
    if (it != role_nodes_.end()) {
        for (auto s:it->second.sinks_) {
            auto node = GetSinkNodeByName(s);
            if (node) {
                min_latency = std::max(min_latency, node->path_delay_);
            }
        }
    }
    return min_latency;
}

void SinkGraph::UpdateSinkLatency(std::string snk_name, uint64_t latency) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    auto snode = GetSinkNodeByName(snk_name);
    //update delay_ of this sink_name with new latency
    snode->delay_ = latency;
    //ADK_LOG_INFO(LOGTAG "%s Delay for %s update to %"PRIu64, __func__, snk_name, snode->delay_);
    RecomputeDelays();
}

uint64_t SinkGraph::DBusGetMinimumLatency(std::string snk_name, int index) {
    ADK_LOG_INFO(LOGTAG "%s %s", __func__, snk_name.c_str());

    std::mutex* pa_addr_mutex = static_cast<std::mutex*>(audio_manager_.GetDBusProcessThreadMutex(
        adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));
    sd_bus *pa_add_bus = static_cast<sd_bus *>(audio_manager_.GetDBusConnection(
        adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));
    if (!pa_add_bus) {
        ADK_LOG_ERROR(LOGTAG " PA Address Bus connection is not available\n");
        return -1;
    }

    std::lock_guard<std::mutex> bus_lock(*pa_addr_mutex);
    sd_bus_message *msg = NULL;
    sd_bus_message *reply = NULL;
    std::string obj_path = "/org/pulseaudio/ext/latency/sink" + std::to_string(index);
    int r = sd_bus_message_new_method_call(pa_add_bus, &msg,
        "org.pulseaudio.Server", obj_path.c_str(),
        "org.PulseAudio.Ext.Latency.Sink", "GetMinimumLatency");

    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG
            "Failed to dbus message for GetMinimumLatency error %d - %s\n",
            r, strerror(-r));
        return -1;
    }

    r = sd_bus_call(pa_add_bus, msg, 0, NULL, &reply);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG
            "%s sd_bus_call_async failed error %d - %s\n",__func__, r, strerror(-r));
        return -1;
    }

    uint64_t latency;
    const char *sink_name;
    sd_bus_message_read_basic(reply, SD_BUS_TYPE_UINT64, &latency);
    sd_bus_message_read_basic(reply, SD_BUS_TYPE_STRING, &sink_name);
    ADK_LOG_INFO(LOGTAG "%s: sink_name:%s latency:%" PRIu64, __func__, sink_name, latency);

    sd_bus_message_unref(msg);
    return latency;
}

void SinkGraph::DBusSetAllocatedLatency(int index, uint64_t latency) {
    std::mutex* pa_addr_mutex = static_cast<std::mutex*>(audio_manager_.GetDBusProcessThreadMutex(
        adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));
    sd_bus *pa_add_bus = static_cast<sd_bus *>(audio_manager_.GetDBusConnection(
        adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));
    if (!pa_add_bus) {
        ADK_LOG_ERROR(LOGTAG " PA Address Bus connection is not available\n");
        return;
    }

    std::lock_guard<std::mutex> bus_lock(*pa_addr_mutex);
    sd_bus_message *msg = NULL;
    std::string obj_path = "/org/pulseaudio/ext/latency/sink" + std::to_string(index);
    int r = sd_bus_message_new_method_call(pa_add_bus, &msg,
        "org.pulseaudio.Server", obj_path.c_str(),
        "org.PulseAudio.Ext.Latency.Sink", "SetAllocatedLatency");
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG
            "Failed to dbus message for SetAllocatedLatency error %d - %s\n",
            r, strerror(-r));
        return;
    }

    r = sd_bus_message_append_basic(msg, SD_BUS_TYPE_UINT64, &latency);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG "Failed to append delay %d - %s", r, strerror(-r));
        return;
    }
    r = sd_bus_call(pa_add_bus, msg, 0, nullptr, nullptr);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG
            "%s sd_bus_call_async failed error %d - %s\n",__func__, r, strerror(-r));
        return;
    }
    sd_bus_message_unref(msg);
    return;
}

void SinkGraph::DBusSetNetworkLatency(int index, uint64_t latency) {
    std::mutex* pa_addr_mutex = static_cast<std::mutex*>(audio_manager_.GetDBusProcessThreadMutex(
        adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));
    sd_bus *pa_add_bus = static_cast<sd_bus *>(audio_manager_.GetDBusConnection(
        adk::audiomanager::DBusConnectionType::PA_ADDRESS_BUS));
    if (!pa_add_bus) {
        ADK_LOG_ERROR(LOGTAG " PA Address Bus connection is not available\n");
        return;
    }

    std::lock_guard<std::mutex> bus_lock(*pa_addr_mutex);
    std::string obj_path = "/org/pulseaudio/ext/latency/sink" + std::to_string(index);
    int r = sd_bus_set_property(pa_add_bus, "org.pulseaudio.Server", obj_path.c_str(),
        "org.PulseAudio.Ext.Latency.Sink", "NetworkLatency", nullptr, "t", latency);
    if (r < 0) {
        ADK_LOG_ERROR(LOGTAG
            "Failed to dbus set property for NetworkLatency error %d - %s\n",
            r, strerror(-r));
        return;
    }
    return;
}
