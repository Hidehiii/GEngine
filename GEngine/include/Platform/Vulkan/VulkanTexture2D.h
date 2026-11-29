#pragma once

#include "GEngine/Graphics/Texture.h"
#include <vma/vk_mem_alloc.h>
#include <vulkan/vulkan.h>
#include <vector>

namespace GEngine
{
	class GENGINE_API VulkanTexture2D : public Texture2D
	{
	public:
		VulkanTexture2D(const std::string& path);
		VulkanTexture2D(uint32_t width, uint32_t height, RenderImage2DFormat format = RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM);
		VulkanTexture2D(uint32_t width, uint32_t height, RenderImage2DFormat format, uint32_t mipLevelCount);
		VulkanTexture2D(uint32_t width, uint32_t height, void* data, uint32_t size, RenderImage2DFormat format = RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM);
		VulkanTexture2D(VkFormat format, VkImage image, VkImageView imageView, VmaAllocation imageAllocation, VkImageLayout layout, VkFlags aspectFlag,
			uint32_t width = 0, uint32_t height = 0);
		virtual ~VulkanTexture2D();

		virtual void Bind(CommandBuffer* cmdBuffer, const uint32_t slot = 0) override;

		virtual std::string GetPath() const override { return m_Path; };

		virtual void SetData(const void* data, uint32_t size) override;
		bool IsMemoryAliased() const override { return m_MemoryAliased; }
		void MarkMemoryAliased() { m_MemoryAliased=true; }
		virtual void SetData(const Ref<Texture2D>& texture, uint32_t width, uint32_t height) override;

		// VK的相等不是比较ID，而是比较是否是同一个对象
		virtual bool operator==(const Texture2D& other) const override { return m_Image == ((VulkanTexture2D&)other).m_Image; };

		const VkImage						GetImage() { return m_Image; }
		virtual void*						GetNativeResource() const override { return reinterpret_cast<void*>(m_Image); }
		const VkImageView					GetImageView() { return m_ImageView; }
		const VkDescriptorImageInfo*		GetDescriptorImageInfo() { return &m_ImageInfo; }
		const VkImageLayout					GetImageLayout() { return m_ImageLayout; }
		const VkImageAspectFlags			GetAspectFlag() { return m_AspectFlag; }
		VkImageLayout GetSubresourceLayout(uint32_t mipLevel) const;
		void SetSubresourceLayout(uint32_t mipLevel, VkImageLayout layout);
		void SetAllSubresourceLayouts(VkImageLayout layout);
		bool UsesExclusiveSharing() const { return m_ExclusiveSharing; }
		uint8_t GetQueueOwnership(uint32_t mipLevel) const;
		void SetQueueOwnership(uint32_t mipLevel, uint8_t ownership);

		void SetImageLayout(VkImageLayout newLayout);
		void SetImageLayout(VkCommandBuffer cmdBuffer,  VkImageLayout newLayout);
	private:
	private:
		std::string						m_Path;
		bool m_MemoryAliased=false;
		VkImage							m_Image = nullptr;
		VmaAllocation					m_ImageAllocation = nullptr;
		VkImageView						m_ImageView = nullptr;
		VkDescriptorImageInfo			m_ImageInfo{};
		VkImageLayout 					m_ImageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		VkFlags							m_AspectFlag = VK_IMAGE_ASPECT_COLOR_BIT;
		std::vector<VkImageLayout>		m_SubresourceLayouts;
		bool m_ExclusiveSharing = false;
		bool m_OwnsImage = true;
		std::vector<uint8_t> m_QueueOwnership;
	};
}


