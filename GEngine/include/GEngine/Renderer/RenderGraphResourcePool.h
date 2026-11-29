#pragma once
#include "GEngine/Core/Core.h"
#include "GEngine/Graphics/GraphicsCommon.h"
#include <functional>
#include <vector>
#include <array>

namespace GEngine
{
    class RenderDevice;
    class GraphicsResource;
    class FrameBuffer;
    class RenderGraph;

    // Render-thread only. The device must outlive the pool and all its leases.
    class GENGINE_API RenderGraphResourcePool : public std::enable_shared_from_this<RenderGraphResourcePool>
    {
    public:
        struct Statistics
        {
            uint64_t Creations=0, Reuses=0, Evictions=0;
            uint64_t Cached=0, Retiring=0, Active=0, EstimatedBytes=0;
            std::array<uint64_t,5> ReusesByKind{};
        };
        explicit RenderGraphResourcePool(RenderDevice& device, uint32_t maxResources=32,
            uint64_t maxEstimatedBytes=64ull*1024*1024);
        ~RenderGraphResourcePool();
        Statistics Poll();
        // Marks cached entries for eviction; pending work is retained without waiting.
        void Clear();
        RenderGraphResourcePool(const RenderGraphResourcePool&)=delete;
        RenderGraphResourcePool& operator=(const RenderGraphResourcePool&)=delete;

    private:
        friend class RenderGraph;
        struct UsageRange { GraphicsResourceUsage Usage; GraphicsSubresourceRange Range; };
        struct Key
        {
            uint32_t Kind=0, Width=0, Height=0, Layers=1, Mips=1, Format=0;
            uint64_t Bytes=0;
            RenderPassSpecification Target{};
            bool operator==(const Key& other) const;
        };
        struct Entry
        {
            Key Description;
            Ref<GraphicsResource> Resource;
            Ref<FrameBuffer> Target;
            Ref<bool> Reusable;
            std::vector<std::vector<UsageRange>> States;
            std::function<bool()> Complete;
            bool Evicted=false;
            bool ValidRecording=true;
            uint64_t Generation=0;
        };
        struct Lease
        {
            Ref<RenderGraphResourcePool> Owner;
            Entry Data;
            ~Lease();
        };
        Ref<Lease> Acquire(const Key& key, const std::function<Entry()>& create);
        void Release(Entry entry);
        void Collect();
        void Evict(Entry& entry);
        void Guard(Entry& entry);
        static uint64_t Estimate(const Key& key);
        RenderDevice& m_Device;
        uint32_t m_MaxResources;
        uint64_t m_MaxBytes;
        Statistics m_Stats;
        std::vector<Entry> m_Entries;
        uint64_t m_Generation=1;
    };
}
