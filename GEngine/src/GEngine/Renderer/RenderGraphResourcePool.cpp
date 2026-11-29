#include "GEpch.h"
#include "GEngine/Renderer/RenderGraphResourcePool.h"
#include "GEngine/Graphics/RenderDevice.h"
#include "GEngine/Graphics/FrameBuffer.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace GEngine
{
    bool RenderGraphResourcePool::Key::operator==(const Key& other) const
    {
        return Kind==other.Kind && Width==other.Width && Height==other.Height &&
            Layers==other.Layers && Mips==other.Mips && Format==other.Format &&
            Bytes==other.Bytes && Target==other.Target;
    }

    uint64_t RenderGraphResourcePool::Estimate(const Key& key)
    {
        if (key.Kind==2) return key.Bytes;
        auto multiply=[](uint64_t a,uint64_t b)
        {
            if (b && a>std::numeric_limits<uint64_t>::max()/b)
                throw std::overflow_error("Transient pool payload estimate overflow.");
            return a*b;
        };
        // Conservative payload budget, excluding driver allocation/granularity overhead.
        auto bytes=multiply(multiply(key.Width,key.Height),multiply(key.Layers,16));
        bytes=multiply(bytes,key.Mips);
        if (key.Kind==4)
            bytes=multiply(bytes,multiply(key.Target.RenderTargets.size()+1, key.Target.Samples+1));
        return bytes;
    }

    RenderGraphResourcePool::RenderGraphResourcePool(RenderDevice& device,uint32_t maxResources,uint64_t maxEstimatedBytes)
        : m_Device(device),m_MaxResources(maxResources),m_MaxBytes(maxEstimatedBytes)
    {
        if (!maxResources || !maxEstimatedBytes) throw std::invalid_argument("Transient pool limits must be nonzero.");
    }

    RenderGraphResourcePool::~RenderGraphResourcePool()
    {
        // Exceptional pool shutdown only. Ordinary collection never waits.
        if (!m_Entries.empty()) m_Device.GetQueue(COMMAND_BUFFER_TYPE_GRAPHICS).WaitForIdle();
        m_Entries.clear();
    }

    RenderGraphResourcePool::Lease::~Lease()
    {
        Owner->Release(std::move(Data));
    }

    void RenderGraphResourcePool::Guard(Entry& entry)
    {
        entry.Reusable=CreateRef<bool>(true);
        if (entry.Resource) entry.Resource->m_TransientReuse=entry.Reusable;
        if (entry.Target)
        {
            for (uint32_t i=0;i<entry.Target->GetRenderTargetCount();++i)
                entry.Target->GetRenderTarget(i)->m_TransientReuse=entry.Reusable;
            if (entry.Description.Target.DepthStencil!=FRAME_BUFFER_TEXTURE_FORMAT_NONE)
                entry.Target->GetDepthStencil()->m_TransientReuse=entry.Reusable;
        }
    }

    void RenderGraphResourcePool::Evict(Entry& entry)
    {
        if (entry.Evicted) return;
        entry.Evicted=true;
        ++m_Stats.Evictions;
        --m_Stats.Cached;
        ++m_Stats.Retiring;
        m_Stats.EstimatedBytes-=Estimate(entry.Description);
    }

    void RenderGraphResourcePool::Collect()
    {
        for (auto& entry:m_Entries)
        {
            if (!*entry.Reusable || !entry.ValidRecording) Evict(entry);
            // Native framebuffer views can also retain the original control block.
            if ((entry.Resource && entry.Resource.use_count()!=1) ||
                (entry.Target && entry.Target.use_count()!=1))
            { entry.Complete={}; continue; }
            if (!entry.Complete) entry.Complete=m_Device.CaptureSubmittedWork();
        }
        m_Entries.erase(std::remove_if(m_Entries.begin(),m_Entries.end(),[this](Entry& entry)
        {
            if (!entry.Evicted || !entry.Complete || !entry.Complete()) return false;
            --m_Stats.Retiring;
            return true;
        }),m_Entries.end());
    }

    Ref<RenderGraphResourcePool::Lease> RenderGraphResourcePool::Acquire(const Key& key,const std::function<Entry()>& create)
    {
        const auto owner=shared_from_this();
        Estimate(key);
        Collect();
        Entry selected;
        const auto found=std::find_if(m_Entries.begin(),m_Entries.end(),[&](Entry& entry)
        {
            if (entry.Evicted || !(entry.Description==key) || !entry.Complete ||
                (entry.Resource && entry.Resource.use_count()!=1) ||
                (entry.Target && entry.Target.use_count()!=1) || !entry.Complete()) return false;
            if (entry.Target && (!(entry.Target->GetRenderPass()->GetSpecification()==key.Target) ||
                entry.Target->GetSpecification().Width!=key.Width || entry.Target->GetSpecification().Height!=key.Height))
            { Evict(entry); return false; }
            return true;
        });
        if (found!=m_Entries.end())
        {
            selected=std::move(*found);
            m_Entries.erase(found);
            --m_Stats.Cached;
            m_Stats.EstimatedBytes-=Estimate(key);
            ++m_Stats.Reuses;
            ++m_Stats.ReusesByKind.at(key.Kind);
        }
        else
        {
            selected=create();
            if (!selected.Resource && !selected.Target) throw std::runtime_error("Transient pool creation failed.");
            selected.Description=key;
            ++m_Stats.Creations;
        }
        selected.Complete={};
        selected.Generation=m_Generation;
        Guard(selected);
        auto lease=CreateRef<Lease>();
        lease->Owner=owner;
        lease->Data=std::move(selected);
        ++m_Stats.Active;
        return lease;
    }

    void RenderGraphResourcePool::Release(Entry entry)
    {
        const auto bytes=Estimate(entry.Description);
        --m_Stats.Active;
        if (entry.Generation!=m_Generation) *entry.Reusable=false;
        ++m_Stats.Cached;
        m_Stats.EstimatedBytes+=bytes;
        m_Entries.push_back(std::move(entry));
        for (auto& candidate:m_Entries)
        {
            if (m_Stats.Cached<=m_MaxResources && m_Stats.EstimatedBytes<=m_MaxBytes) break;
            Evict(candidate);
        }
        Collect();
    }

    RenderGraphResourcePool::Statistics RenderGraphResourcePool::Poll()
    {
        Collect();
        return m_Stats;
    }

    void RenderGraphResourcePool::Clear()
    {
        ++m_Generation;
        for (auto& entry:m_Entries) Evict(entry);
        Collect();
    }
}
