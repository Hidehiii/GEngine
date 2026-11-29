#include "GEpch.h"
#include "Platform/Vulkan/VulkanTrianglePresentCheck.h"
#include "Platform/Vulkan/VulkanContext.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace GEngine
{
    struct VulkanTrianglePresentCheck::Frame
    {
        VkBuffer Buffer = VK_NULL_HANDLE;
        VmaAllocation Allocation = nullptr;
        VmaAllocator Allocator = nullptr;
        VkExtent2D Extent{};
        bool Bgra = false;
        bool Complete = false;
        uint64_t Presentation = 0;
        ~Frame()
        {
            if (Buffer == VK_NULL_HANDLE) return;
            auto* context = VulkanContext::Get();
            const auto buffer = Buffer;
            const auto allocation = Allocation;
            const auto allocator = Allocator;
            context->RetireResource([allocator, buffer, allocation](VkDevice)
                { vmaDestroyBuffer(allocator, buffer, allocation); });
        }
    };

    void VulkanTrianglePresentCheck::Record(VkCommandBuffer command, VkImage image, VkExtent2D extent, VkFormat format)
    {
        ++m_Presentations;
        if (m_Done || m_Unsupported || m_Frames.size() == 32 || (m_Presentations - 1) % 31) return;
        if (m_Pending) throw std::logic_error("Unsubmitted triangle presentation capture.");
        const uint64_t bytes = uint64_t(extent.width) * extent.height * 4;
        if (!bytes || bytes > 256ull * 1024 * 1024 - m_Bytes)
        {
            m_Unsupported = true;
            GE_CORE_WARN("Triangle present archive unsupported: extent/budget limit at {}/32 samples; no coherence acceptance, presentation continues.", m_Frames.size());
            return;
        }
        auto frame = CreateRef<Frame>();
        frame->Allocator = VulkanContext::Get()->GetVmaAllocator();
        frame->Extent = extent;
        frame->Presentation = m_Presentations;
        frame->Bgra = format == VK_FORMAT_B8G8R8A8_UNORM || format == VK_FORMAT_B8G8R8A8_SRGB;
        VkBufferCreateInfo bufferInfo{};
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size = bytes;
        bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        VmaAllocationCreateInfo allocationInfo{};
        allocationInfo.usage = VMA_MEMORY_USAGE_GPU_TO_CPU;
        allocationInfo.requiredFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
        allocationInfo.preferredFlags = VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
        if (vmaCreateBuffer(frame->Allocator, &bufferInfo, &allocationInfo,
            &frame->Buffer, &frame->Allocation, nullptr) != VK_SUCCESS)
            throw std::runtime_error("Failed to allocate triangle presentation capture.");

        // The render pass ended in PRESENT_SRC. Its writes must precede the copy.
        VkImageMemoryBarrier before{};
        before.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        before.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        before.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        before.oldLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        before.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        before.srcQueueFamilyIndex = before.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        before.image = image;
        before.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        vkCmdPipelineBarrier(command, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &before);
        VkBufferImageCopy copy{};
        copy.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
        copy.imageExtent = { extent.width, extent.height, 1 };
        vkCmdCopyImageToBuffer(command, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, frame->Buffer, 1, &copy);
        auto after = before;
        after.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        after.dstAccessMask = 0;
        after.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        after.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        VkBufferMemoryBarrier host{};
        host.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
        host.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        host.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        host.srcQueueFamilyIndex = host.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        host.buffer = frame->Buffer;
        host.size = VK_WHOLE_SIZE;
        vkCmdPipelineBarrier(command, VK_PIPELINE_STAGE_TRANSFER_BIT,
            VK_PIPELINE_STAGE_HOST_BIT | VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
            0, 0, nullptr, 1, &host, 1, &after);
        m_Bytes += bytes;
        m_Pending = frame;
        m_Frames.push_back(frame);
        if (m_Frames.size() == 1 || m_Frames.size() == 32)
            GE_CORE_INFO("Triangle present archive recorded {}/32 samples, presentation={}, bytes={}.",
                m_Frames.size(), m_Presentations, m_Bytes);
    }

    void VulkanTrianglePresentCheck::Submitted()
    {
        if (!m_Pending) return;
        // A callback is attached only after successful submission. It observes
        // the context's all-queue serial watermark, never a recycled fence.
        const auto frame = std::move(m_Pending);
        VulkanContext::Get()->RetireResource([frame](VkDevice) { frame->Complete = true; });
    }

    bool VulkanTrianglePresentCheck::Verify()
    {
        const auto directory = std::filesystem::path("Logs") / "TrianglePresent";
        std::filesystem::create_directories(directory);
        std::ofstream statistics(directory / "pixels.csv");
        if (!statistics) throw std::runtime_error("Cannot write triangle presentation statistics.");
        statistics << "sample,presentation,width,height,red,green,blue,colored,mismatched\n";
        uint64_t coloredTotal = 0, mismatchedTotal = 0;
        for (size_t index = 0; index < m_Frames.size(); ++index)
        {
            const auto& frame = m_Frames[index];
            void* mapping = nullptr;
            if (vmaMapMemory(frame->Allocator, frame->Allocation, &mapping) != VK_SUCCESS)
                throw std::runtime_error("Cannot map triangle presentation capture.");
            struct Unmap
            {
                const Frame& Value;
                ~Unmap() { vmaUnmapMemory(Value.Allocator, Value.Allocation); }
            } unmap{ *frame };
            if (vmaInvalidateAllocation(frame->Allocator, frame->Allocation, 0, VK_WHOLE_SIZE) != VK_SUCCESS)
                throw std::runtime_error("Cannot invalidate triangle presentation capture.");
            const auto* data = static_cast<const uint8_t*>(mapping);
            const auto pixels = uint64_t(frame->Extent.width) * frame->Extent.height;
            const std::array<uint8_t, 3> background{ data[0], data[1], data[2] };
            std::array<uint8_t, 3> reference{};
            uint64_t colored = 0, mismatched = 0;
            for (uint64_t pixel = 0; pixel < pixels; ++pixel)
            {
                const auto* value = data + pixel * 4;
                bool isBackground = true;
                for (size_t c = 0; c < 3; ++c)
                    isBackground &= std::abs(int(value[c]) - int(background[c])) <= 1;
                if (isBackground) continue;
                if (!colored) reference = { value[0], value[1], value[2] };
                ++colored;
                bool matches = true;
                for (size_t c = 0; c < 3; ++c)
                    matches &= std::abs(int(value[c]) - int(reference[c])) <= 1;
                if (!matches) ++mismatched;
            }
            // RGB only: swapchain alpha is not a physical-display measurement.
            if (frame->Bgra) std::swap(reference[0], reference[2]);
            statistics << index << ',' << frame->Presentation << ',' << frame->Extent.width << ','
                << frame->Extent.height << ',' << int(reference[0]) << ',' << int(reference[1]) << ','
                << int(reference[2]) << ',' << colored << ',' << mismatched << '\n';
            if (colored < pixels / 20)
                throw std::runtime_error("Triangle presentation capture has insufficient foreground coverage.");
            if (index == 0 || index + 1 == m_Frames.size() || mismatched)
            {
                std::ofstream image(directory / ("sample-" + std::to_string(index) + ".ppm"), std::ios::binary);
                image << "P6\n" << frame->Extent.width << ' ' << frame->Extent.height << "\n255\n";
                for (uint64_t pixel = 0; pixel < pixels; ++pixel)
                {
                    const auto* value = data + pixel * 4;
                    const char rgb[] = { char(value[frame->Bgra ? 2 : 0]), char(value[1]), char(value[frame->Bgra ? 0 : 2]) };
                    image.write(rgb, 3);
                }
                if (!image) throw std::runtime_error("Cannot write triangle presentation image.");
            }
            coloredTotal += colored;
            mismatchedTotal += mismatched;
        }
        statistics.flush();
        if (!statistics) throw std::runtime_error("Cannot finish triangle presentation statistics.");
        if (mismatchedTotal)
        {
            GE_CORE_ERROR("Triangle present coherence failed: {} mismatched pixels in {} final-image samples. See Logs/TrianglePresent.",
                mismatchedTotal, m_Frames.size());
            return false;
        }
        GE_CORE_INFO("Triangle present coherence passed: {} final-image samples, {} colored pixels; no added CPU/GPU waits, bytes={}.",
            m_Frames.size(), coloredTotal, m_Bytes);
        return true;
    }

    void VulkanTrianglePresentCheck::Poll()
    {
        if (m_Done || (!m_Unsupported && m_Frames.size() != 32)) return;
        for (const auto& frame : m_Frames) if (!frame->Complete) return;
        m_Done = true;
        if (m_Unsupported)
        {
            m_Frames.clear();
            GE_CORE_INFO("Triangle present incomplete archive retired after submission completion.");
            return;
        }
        const bool valid = Verify();
        m_Frames.clear();
        GE_CORE_INFO("Triangle present archive released all readback buffers.");
        if (!valid) throw std::runtime_error("Triangle final-swapchain image contains mixed colors.");
    }

    void VulkanTrianglePresentCheck::FinishAfterIdle() noexcept
    {
        try
        {
            Poll();
            if (!m_Done)
                GE_CORE_WARN("Triangle present archive incomplete: {}/32 samples; no coherence acceptance.", m_Frames.size());
        }
        catch (const std::exception& error)
        {
            GE_CORE_ERROR("Triangle present archive shutdown check failed: {}", error.what());
        }
        m_Pending.reset();
        m_Frames.clear();
    }
}
