#pragma once
#include "GEngine/Core/Core.h"
#include <vulkan/vulkan.h>
#include <vector>

namespace GEngine
{
    // Opt-in diagnostic for a single flat-colored triangle, not a capture API.
    class VulkanTrianglePresentCheck
    {
    public:
        void Record(VkCommandBuffer command, VkImage image, VkExtent2D extent, VkFormat format);
        void Submitted();
        void Poll();
        void FinishAfterIdle() noexcept;
    private:
        struct Frame;
        bool Verify();
        std::vector<Ref<Frame>> m_Frames;
        Ref<Frame> m_Pending;
        uint64_t m_Presentations = 0;
        uint64_t m_Bytes = 0;
        bool m_Done = false;
        bool m_Unsupported = false;
    };
}
