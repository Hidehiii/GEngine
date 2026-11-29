#include "GEpch.h"
#include "Platform/Vulkan/VulkanStorageImage2D.h"
#include "Platform/Vulkan/VulkanContext.h"
#include "Platform/Vulkan/VulkanUtils.h"

namespace GEngine
{

	VulkanStorageImage2D::VulkanStorageImage2D(uint32_t width, uint32_t height, ComputeImage2DFormat format)
	{
		m_Height = height;
		m_Width = width;
		m_Format = format;
		Utils::CreateImages(VulkanContext::Get()->GetPhysicalDevice(),
			VulkanContext::Get()->GetDevice(),
			m_Width,
			m_Height,
			Utils::ComputeImage2DFormatToVulkanFormat(m_Format),
			VK_IMAGE_TILING_OPTIMAL,
			VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_STORAGE_BIT,
			VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
			VK_SAMPLE_COUNT_1_BIT,
			1,
			0,
			1,
			m_Image,
			m_ImageAllocation);
		Utils::CreateImageViews(VulkanContext::Get()->GetDevice(), m_Image, Utils::ComputeImage2DFormatToVulkanFormat(m_Format), VK_IMAGE_VIEW_TYPE_2D, 1, VK_IMAGE_ASPECT_COLOR_BIT, 1, m_ImageView);
	}

	VulkanStorageImage2D::~VulkanStorageImage2D()
	{
		auto* context = VulkanContext::Get();
		if (context != nullptr && context->GetDevice() != VK_NULL_HANDLE)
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

	void VulkanStorageImage2D::Bind(CommandBuffer* cmdBuffer, const uint32_t slot)
	{
		// Graph dependencies precede the render pass; do not insert a redundant
		// GENERAL-to-GENERAL barrier while binding an image inside that pass.
		if (m_ImageLayout != VK_IMAGE_LAYOUT_GENERAL)
			SetImageLayout(((VulkanCommandBuffer*)cmdBuffer)->GetCommandBuffer(), VK_IMAGE_LAYOUT_GENERAL);
		m_ImageInfo.imageLayout = VK_IMAGE_LAYOUT_GENERAL;
		m_ImageInfo.imageView	= m_ImageView;
	}

	void VulkanStorageImage2D::SetImageLayout(VkImageLayout newLayout)
	{
		Utils::TransitionImageLayout(m_Image, Utils::ComputeImage2DFormatToVulkanFormat(m_Format), m_ImageLayout, newLayout, 1, m_AspectFlag, 1);
		m_ImageLayout = newLayout;
	}

	void VulkanStorageImage2D::SetImageLayout(VkCommandBuffer cmdBuffer, VkImageLayout newLayout)
	{
		Utils::TransitionImageLayout(cmdBuffer, m_Image, Utils::ComputeImage2DFormatToVulkanFormat(m_Format), m_ImageLayout, newLayout, 1, m_AspectFlag, 1);
		m_ImageLayout = newLayout;
	}


}
