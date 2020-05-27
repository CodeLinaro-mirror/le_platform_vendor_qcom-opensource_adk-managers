/*
 * Copyright (c) 2020, The Linux Foundation. All rights reserved.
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

static const uint64_t pa_sink_module_delay[PASinkModule::MOD_COUNT] = {
    [PASinkModule::OFFLOAD0] = 20,
    [PASinkModule::OFFLOAD0_DOWNMIX] = 20,
    [PASinkModule::OFFLOAD0_DOWNMIX_TTP] = 20,
    [PASinkModule::OFFLOAD1] = 20,
    [PASinkModule::OFFLOAD_LOW_LATENCY] = 10,
    [PASinkModule::OFFLOAD_LOW_LATENCY_TTP] = 10,
    [PASinkModule::LOW_LATENCY0] = 10,
    [PASinkModule::ULTRA_LOW_LATENCY0] = 5,
    [PASinkModule::REMAP_SINK] = 0,
    [PASinkModule::COMBINE_SINK] = 5,
    [PASinkModule::NULL_SINK] = 0,
    [PASinkModule::BT_SINK] = 0,
    [PASinkModule::ALLPLAY_GROUP_MANAGER] = 0,
    [PASinkModule::ALLPLAY_TS_RENDERER] = 0,
    [PASinkModule::ALLPLAY_MULTICHANNEL] = 75,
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

SinkGraph::SinkGraph(DeviceController *dc)
    : device_controller_(dc) {
}

void SinkGraph::Init(std::mutex *mtx) {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    latency_mtx_ = mtx;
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

std::shared_ptr<SinkNode> SinkGraph::FindParentSinkNode(std::string snk_name) {
    ADK_LOG_INFO(LOGTAG "%s %s", __func__, snk_name.c_str());
    for (auto i = sink_nodes_.begin(); i != sink_nodes_.end(); i++) {
        if (i->second) {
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

void SinkGraph::ComputeDownstreamDelay(std::string snk_name) {
    ADK_LOG_INFO(LOGTAG "%s %s", __func__, snk_name.c_str());

    if (snk_name.empty())
        return;

    uint64_t max_delay = 0;
    auto i = sink_nodes_.find(snk_name);

    if (i != sink_nodes_.end()) {
        if (i->second) {
            i->second->Ddelay_ = i->second->delay_;
            auto p = i->second->slaves_;
            for (auto j = p.begin(); j != p.end(); j++) {
                auto q = GetSinkNodeByName(*j);
                if (q) {
                    max_delay = std::max(max_delay, q->Ddelay_);
                }
            }
            i->second->Ddelay_ += max_delay;
            ComputeDownstreamDelay(i->second->parent_);
        }
    }
}

/*void SinkGraph::PrintSinkInputList() {
    ADK_LOG_INFO(LOGTAG "%s", __func__);
    for (auto it = sink_nodes_.begin(); it != sink_nodes_.end(); it++) {
        if (it->second) {
            ADK_LOG_INFO(LOGTAG "%s snk_name:%s si_id:%d snk_id:%d", __func__, it->first.c_str(), it->second->si_index_, it->second->index_);
        }
    }
}*/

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
    pa_snode->delay_ = pa_snode->Ddelay_ = GetPAModuleFixedDelay(pa_snode->module_name_, pa_snode->name_);
    ADK_LOG_INFO(LOGTAG "%s delay: %" PRIu64, __func__, pa_snode->Ddelay_);
    for (auto it = slaves.begin(); it != slaves.end(); it++) {
        ADK_LOG_INFO(LOGTAG "%s %s", __func__, (*it).c_str());

        if (sink_nodes_.find(*it) == sink_nodes_.end()) {
            continue;
        }

        auto p = sink_nodes_[*it];
        if (p) {
            ADK_LOG_INFO(LOGTAG "%s Slave %s", __func__, (*it).c_str());
            p->parent_ = pa_snode->name_;
            max_delay = std::max(max_delay, p->Ddelay_);
        }
    }

    pa_snode->Ddelay_ += max_delay;
    pa_snode->slaves_ = slaves;

    ADK_LOG_INFO(LOGTAG "%s Ddelay: %" PRIu64, __func__, pa_snode->Ddelay_);
    sink_nodes_.emplace(pa_snode->name_, pa_snode);

    auto q = FindParentSinkNode(pa_snode->name_);
    if (q) {
        ADK_LOG_INFO(LOGTAG "%s Parent %s", __func__, (q->name_).c_str());
        pa_snode->parent_ = q->name_;
        ComputeDownstreamDelay(pa_snode->parent_);
        device_controller_->SinkGraphDelayUpdate(GetSinkGraphDelay());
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
    sink_nodes_.erase(snk_name);

    if (!parent_name.empty()) {
        ComputeDownstreamDelay(parent_name);
        device_controller_->SinkGraphDelayUpdate(GetSinkGraphDelay());
    }
}

void SinkGraph::UpdateSinkNodeDelay(std::string snk_name, uint64_t delay) {
    ADK_LOG_INFO(LOGTAG "%s %s delay:%" PRIu64, __func__, snk_name.c_str(), delay);
    std::lock_guard<std::mutex> compute_delay_lock(*latency_mtx_);
    auto p = GetSinkNodeByName(snk_name);
    if (p) {
        p->delay_ = delay;
        p->Ddelay_ = delay;
        if ((!p->parent_.empty()) || (!p->slaves_.empty())) {
            ComputeDownstreamDelay(snk_name);
            device_controller_->SinkGraphDelayUpdate(GetSinkGraphDelay());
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
        ComputeDownstreamDelay(new_child);
        device_controller_->SinkGraphDelayUpdate(GetSinkGraphDelay());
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

uint64_t SinkGraph::GetSinkNodeDownstreamDelay(std::string snk_name) {
    ADK_LOG_INFO(LOGTAG "%s %s", __func__, snk_name.c_str());
    auto p = GetSinkNodeByName(snk_name);
    if (p) {
        return p->Ddelay_;
    }
    return 0;
}

uint64_t SinkGraph::GetSinkGraphDelay() {
    ADK_LOG_INFO(LOGTAG "%s %s", __func__, default_sink_.c_str());
    auto p = GetSinkNodeByName(default_sink_);
    if (p) {
        ADK_LOG_INFO(LOGTAG "Default Sink Found", __func__);
        return p->Ddelay_;
    }
    return 0;
}

uint32_t SinkGraph::GetSinkInputIndex(std::string snk_name) {
    ADK_LOG_INFO(LOGTAG "%s %s", __func__, snk_name.c_str());
    auto p = GetSinkNodeByName(snk_name);
    if (p) {
        return p->si_index_;
    }
    return PA_INVALID_INDEX;
}

SinkGraph::~SinkGraph() = default;
