#include "GEpch.h"
#include "Platform/Vulkan/VulkanTexture2D.h"
#include "Platform/Vulkan/VulkanUtils.h"
#include "Platform/Vulkan/VulkanContext.h"
#include "Platform/Vulkan/VulkanUniformBuffer.h"
#include "Platform/Vulkan/VulkanCommandBuffer.h"
#include "stb_image.h"
#include "GEngine/Tools/ResourceImage.h"

namespace GEngine
{
    VulkanTexture2D::VulkanTexture2D(const std::string& path)
    {
        m_Path = path;
        int			width, height, channels;
        stbi_uc* data;
        stbi_set_flip_vertically_on_load(1);
        {
            data = LoadResourceImage(path.c_str(), &width, &height, &channels, STBI_rgb_alpha);
            channels = 4;
        }
        GE_CORE_ASSERT(data, "Failed to load image!");
        m_ExclusiveSharing = Utils::UseExclusiveTransferImageSharing();
        m_Width         = width;
        m_Height        = height;
        if (channels == 4)
        {
            m_Format = RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM;
        }
        else
        {
            m_Format = RENDER_IMAGE_2D_FORMAT_RGB8_UNORM; // 大多数显卡vulkan 不支持这个格式
        }
        if (m_GenerateMipmap)
        {
            m_MipLevels = static_cast<uint32_t>(std::floor(std::log2(std::max(m_Width, m_Height)))) + 1;
        }
		Utils::CreateImages(VulkanContext::Get()->GetPhysicalDevice(),
			                    VulkanContext::Get()->GetDevice(),
			                m_Width,
			                m_Height,
                            Utils::RenderImage2DFormatToVulkanFormat(m_Format),
			                VK_IMAGE_TILING_OPTIMAL,
			                VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
			                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                            VK_SAMPLE_COUNT_1_BIT,
                            1,
                            0,
                            m_MipLevels,
			                m_Image,
		                m_ImageAllocation, m_ExclusiveSharing);
        Utils::CreateImageViews(VulkanContext::Get()->GetDevice(), m_Image, Utils::RenderImage2DFormatToVulkanFormat(m_Format), VK_IMAGE_VIEW_TYPE_2D, 1, VK_IMAGE_ASPECT_COLOR_BIT, m_MipLevels, m_ImageView);
        SetData(data, m_Width * m_Height * channels);

        stbi_image_free(data);
        
    }
    VulkanTexture2D::VulkanTexture2D(uint32_t width, uint32_t height, RenderImage2DFormat format)
        : VulkanTexture2D(width, height, format, 0)
    {
    }
    VulkanTexture2D::VulkanTexture2D(uint32_t width, uint32_t height, RenderImage2DFormat format, uint32_t mipLevelCount)
    {
		m_ExclusiveSharing = Utils::UseExclusiveTransferImageSharing();
        m_Height    = height;
        m_Width     = width;
        m_Format = format;

        if (mipLevelCount != 0)
        {
            m_GenerateMipmap = false;
            m_MipLevels = mipLevelCount;
        }
        else if (m_GenerateMipmap)
		{
			m_MipLevels = static_cast<uint32_t>(std::floor(std::log2(std::max(m_Width, m_Height)))) + 1;
		}
		Utils::CreateImages(VulkanContext::Get()->GetPhysicalDevice(),
			                VulkanContext::Get()->GetDevice(),
			                m_Width,
			                m_Height,
                            Utils::RenderImage2DFormatToVulkanFormat(m_Format),
			                VK_IMAGE_TILING_OPTIMAL,
                            VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
			                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                            VK_SAMPLE_COUNT_1_BIT,
                            1,
                            0,
                            m_MipLevels,
			                m_Image,
		                m_ImageAllocation, m_ExclusiveSharing);
		Utils::CreateImageViews(VulkanContext::Get()->GetDevice(), m_Image, Utils::RenderImage2DFormatToVulkanFormat(m_Format), VK_IMAGE_VIEW_TYPE_2D, 1, VK_IMAGE_ASPECT_COLOR_BIT, m_MipLevels, m_ImageView);

    }
    VulkanTexture2D::VulkanTexture2D(uint32_t width, uint32_t height, void* data, uint32_t size, RenderImage2DFormat format)
    {
		m_ExclusiveSharing = Utils::UseExclusiveTransferImageSharing();
		m_Height = height;
		m_Width = width;
        m_Format = format;

		if (m_GenerateMipmap)
		{
			m_MipLevels = static_cast<uint32_t>(std::floor(std::log2(std::max(m_Width, m_Height)))) + 1;
		}
		Utils::CreateImages(VulkanContext::Get()->GetPhysicalDevice(),
			VulkanContext::Get()->GetDevice(),
			m_Width,
			m_Height,
            Utils::RenderImage2DFormatToVulkanFormat(m_Format),
			VK_IMAGE_TILING_OPTIMAL,
            VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
			VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            VK_SAMPLE_COUNT_1_BIT,
            1,
            0,
            m_MipLevels,
			m_Image,
			m_ImageAllocation, m_ExclusiveSharing);
		Utils::CreateImageViews(VulkanContext::Get()->GetDevice(), m_Image, Utils::RenderImage2DFormatToVulkanFormat(m_Format), VK_IMAGE_VIEW_TYPE_2D, 1, VK_IMAGE_ASPECT_COLOR_BIT, m_MipLevels, m_ImageView);

        SetData(data, size);
    }
    VulkanTexture2D::VulkanTexture2D(VkFormat format, VkImage image, VkImageView imageView, VmaAllocation imageAllocation, VkImageLayout layout, VkFlags aspectFlag,
        uint32_t width, uint32_t height)
    {
		// Borrowed framebuffer attachments keep metadata independently of ownership.
        m_Width = width;
        m_Height = height;
        m_OwnsImage = false;
        m_GenerateMipmap = false;
        m_Format = Utils::VulkanFormatToRenderImage2DFormat(format);
        m_Image         = image;
        m_ImageView     = imageView;
        m_ImageLayout   = layout;
        m_ImageAllocation = imageAllocation;
        m_AspectFlag    = aspectFlag;
    }
    VulkanTexture2D::~VulkanTexture2D()
    {
		// Framebuffer-created wrapper textures do not own their native image.
		auto* context = VulkanContext::Get();
		if (m_OwnsImage && context != nullptr && context->GetDevice() != VK_NULL_HANDLE)
		{
			const VkImageView imageView = m_ImageView;
			const VkImage image = m_Image;
			const VmaAllocation imageAllocation = m_ImageAllocation;
			const VmaAllocator allocator = context->GetVmaAllocator();
			context->RetireResource([imageView, image, imageAllocation, allocator](VkDevice device)
			{
				if (imageView != VK_NULL_HANDLE)
					vkDestroyImageView(device, imageView, nullptr);
				if (image != VK_NULL_HANDLE)
					vmaDestroyImage(allocator, image, imageAllocation);
			});
		}
		m_ImageView = VK_NULL_HANDLE;
		m_Image = VK_NULL_HANDLE;
		m_ImageAllocation = nullptr;
    }

    void VulkanTexture2D::SetData(const void* data, uint32_t size)
    {
		if (IsMemoryAliased()) throw std::invalid_argument("Alias attachment CPU uploads are unsupported.");

        VkBuffer    buffer;
        VmaAllocation allocation = nullptr;

		Utils::CreateBuffer(VulkanContext::Get()->GetPhysicalDevice(),
			                VulkanContext::Get()->GetDevice(),
			                static_cast<uint32_t>(size),
			                VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
			                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                            buffer,
                            allocation);
		

        void* tempData = nullptr;
        vmaMapMemory(VulkanContext::Get()->GetVmaAllocator(), allocation, &tempData);
        memcpy(tempData, data, static_cast<uint32_t>(size));
        vmaUnmapMemory(VulkanContext::Get()->GetVmaAllocator(), allocation);

        SetImageLayout(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        Utils::CopyBufferToImage(buffer, m_Image, m_Width, m_Height, 0, 0, m_AspectFlag);
        if (m_GenerateMipmap)
        {
            Utils::GenerateMipmap(m_Image, m_Width, m_Height, m_MipLevels, VK_IMAGE_ASPECT_COLOR_BIT, 0, 1);
			SetAllSubresourceLayouts(VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		}
		else
		{
			SetImageLayout(VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		}
        
        vmaDestroyBuffer(VulkanContext::Get()->GetVmaAllocator(), buffer, allocation);
    }
    void VulkanTexture2D::SetData(const Ref<Texture2D>& texture, uint32_t width, uint32_t height)
    {
		if (IsMemoryAliased() || (texture && texture->IsMemoryAliased())) throw std::invalid_argument("Alias attachment copies require their GPU graph.");
		SetImageLayout(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
		std::dynamic_pointer_cast<VulkanTexture2D>(texture)->SetImageLayout(VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
		Utils::CopyImageToImage(width, height, std::dynamic_pointer_cast<VulkanTexture2D>(texture)->GetImage(),
			std::dynamic_pointer_cast<VulkanTexture2D>(texture)->GetImageLayout(),
			std::dynamic_pointer_cast<VulkanTexture2D>(texture)->GetAspectFlag(),
			0, 0,
			m_Image, m_ImageLayout, m_AspectFlag,
			0, 0);

		if (m_GenerateMipmap)
		{
			Utils::GenerateMipmap(m_Image, m_Width, m_Height, m_MipLevels, m_AspectFlag, 0, 1);
			SetAllSubresourceLayouts(VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		}
		else
		{
			SetImageLayout(VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		}
    }
    void VulkanTexture2D::Bind(CommandBuffer* cmdBuffer, const uint32_t slot)
    {
        SetImageLayout(((VulkanCommandBuffer*)cmdBuffer)->GetCommandBuffer(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		m_ImageInfo.imageLayout       = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		m_ImageInfo.imageView         = m_ImageView;
    }

    void VulkanTexture2D::SetImageLayout(VkImageLayout newLayout)
    {
		VkCommandBuffer commandBuffer = VulkanContext::Get()->BeginSingleTimeGraphicsCommand();
		SetImageLayout(commandBuffer, newLayout);
		VulkanContext::Get()->EndSingleTimeGraphicsCommand(commandBuffer);
    }
    void VulkanTexture2D::SetImageLayout(VkCommandBuffer cmdBuffer, VkImageLayout newLayout)
    {
		for (uint32_t mipLevel = 0; mipLevel < m_MipLevels; ++mipLevel)
		{
			const auto oldLayout = GetSubresourceLayout(mipLevel);
			if (oldLayout == newLayout) continue;
			Utils::TransitionImageLayout(cmdBuffer, m_Image, Utils::RenderImage2DFormatToVulkanFormat(m_Format),
				oldLayout, newLayout, 1, m_AspectFlag, 1, mipLevel, 0);
			SetSubresourceLayout(mipLevel, newLayout);
		}
    }

	VkImageLayout VulkanTexture2D::GetSubresourceLayout(uint32_t mipLevel) const
	{
		if (mipLevel >= m_MipLevels) throw std::out_of_range("Vulkan texture mip level is out of bounds.");
		return m_SubresourceLayouts.empty() ? m_ImageLayout : m_SubresourceLayouts[mipLevel];
	}

	void VulkanTexture2D::SetSubresourceLayout(uint32_t mipLevel, VkImageLayout layout)
	{
		if (mipLevel >= m_MipLevels) throw std::out_of_range("Vulkan texture mip level is out of bounds.");
		if (m_SubresourceLayouts.empty()) m_SubresourceLayouts.assign(m_MipLevels, m_ImageLayout);
		m_SubresourceLayouts[mipLevel] = layout;
		m_ImageLayout = std::all_of(m_SubresourceLayouts.begin(), m_SubresourceLayouts.end(),
			[layout](VkImageLayout current) { return current == layout; }) ? layout : VK_IMAGE_LAYOUT_UNDEFINED;
	}

	void VulkanTexture2D::SetAllSubresourceLayouts(VkImageLayout layout)
	{
		m_SubresourceLayouts.assign(m_MipLevels, layout);
		m_ImageLayout = layout;
	}

	uint8_t VulkanTexture2D::GetQueueOwnership(uint32_t mipLevel) const
	{
		if (mipLevel >= m_MipLevels) throw std::out_of_range("Vulkan texture mip level is out of bounds.");
		return m_QueueOwnership.empty() ? 0 : m_QueueOwnership[mipLevel];
	}

	void VulkanTexture2D::SetQueueOwnership(uint32_t mipLevel, uint8_t ownership)
	{
		if (mipLevel >= m_MipLevels) throw std::out_of_range("Vulkan texture mip level is out of bounds.");
		if (m_QueueOwnership.empty()) m_QueueOwnership.assign(m_MipLevels, 0);
		m_QueueOwnership[mipLevel] = ownership;
	}
    
}
