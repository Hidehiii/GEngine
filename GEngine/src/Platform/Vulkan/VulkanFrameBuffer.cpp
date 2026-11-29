#include "GEpch.h"
#include "Platform/Vulkan/VulkanFrameBuffer.h"
#include "Platform/Vulkan/VulkanUtils.h"
#include "Platform/Vulkan/VulkanContext.h"
#include "GEngine/Graphics/Graphics.h"
#include "Platform/Vulkan/VulkanTexture2D.h"

namespace GEngine
{
	namespace
	{
		void CreateAttachmentView(VkImage image, VmaAllocation allocation, VkFormat format,
			VkImageAspectFlags aspect, VkImageView& view)
		{
			try
			{
				Utils::CreateImageViews(VulkanContext::Get()->GetDevice(), image, format,
					VK_IMAGE_VIEW_TYPE_2D, 1, aspect, 1, view);
			}
			catch (...)
			{
				vmaDestroyImage(VulkanContext::Get()->GetVmaAllocator(), image, allocation);
				throw;
			}
		}
	}

	VulkanFrameBuffer::VulkanFrameBuffer(const Ref<RenderPass>& renderPass, uint32_t width, uint32_t height)
	{
		m_Specification.RenderTargets			= renderPass->GetSpecification().RenderTargets;
		m_Specification.DepthStencil			= renderPass->GetSpecification().DepthStencil;
		m_Specification.Samples					= renderPass->GetSpecification().Samples;
		m_Specification.Width					= width;
		m_Specification.Height					= height;

		m_RenderPass = std::dynamic_pointer_cast<VulkanRenderPass>(renderPass);

		try { CreateBuffer(); }
		catch (...) { ReleaseBuffer(); throw; }
	}
	VulkanFrameBuffer::VulkanFrameBuffer(const Ref<RenderPass>& pass,uint32_t width,uint32_t height,
		VkImage image,const Ref<VulkanTargetAliasAllocation>& owner) : m_AliasAllocation(owner)
	{
		m_Specification.RenderTargets=pass->GetSpecification().RenderTargets;
		m_Specification.DepthStencil=FRAME_BUFFER_TEXTURE_FORMAT_NONE;
		m_Specification.Samples=1;
		m_Specification.Width=width;
		m_Specification.Height=height;
		m_RenderPass=std::dynamic_pointer_cast<VulkanRenderPass>(pass);
		VkImageView view=VK_NULL_HANDLE;
		try
		{
			Utils::CreateImageViews(VulkanContext::Get()->GetDevice(),image,VK_FORMAT_R8G8B8A8_UNORM,VK_IMAGE_VIEW_TYPE_2D,1,VK_IMAGE_ASPECT_COLOR_BIT,1,view);
			m_RenderTargets.push_back(CreateRef<VulkanTexture2D>(VK_FORMAT_R8G8B8A8_UNORM,image,view,nullptr,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_ASPECT_COLOR_BIT,width,height));
			m_RenderTargets.front()->MarkMemoryAliased();
			m_Attachments.push_back(view);
			m_ColorImages.push_back(image);
			m_ColorImageAllocations.push_back(nullptr);
			VkFramebufferCreateInfo info{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
			info.renderPass=m_RenderPass->GetRenderPass();
			info.attachmentCount=1;
			info.pAttachments=&view;
			info.width=width; info.height=height; info.layers=1;
			if (vkCreateFramebuffer(VulkanContext::Get()->GetDevice(),&info,nullptr,&m_FrameBuffer)!=VK_SUCCESS)
				throw std::runtime_error("Failed to create alias framebuffer.");
		}
		catch (...)
		{
			if (view) vkDestroyImageView(VulkanContext::Get()->GetDevice(),view,nullptr);
			throw;
		}
	}
	void VulkanFrameBuffer::ActivateAlias()
	{
		if (!m_AliasAllocation || m_AliasActivated) throw std::invalid_argument("Alias targets are single-use.");
		m_AliasActivated=true;
	}
	VulkanFrameBuffer::VulkanFrameBuffer(const Ref<FrameBuffer>& buffer, uint32_t width, uint32_t height)
	{
		m_Specification			= buffer->GetSpecification();
		m_Specification.Width	= width;
		m_Specification.Height	= height;

		m_RenderPass = std::dynamic_pointer_cast<VulkanRenderPass>(buffer->GetRenderPass());

		try { CreateBuffer(); }
		catch (...) { ReleaseBuffer(); throw; }
	}
	VulkanFrameBuffer::VulkanFrameBuffer(const Ref<VulkanRenderPass>& renderPass, const FrameBufferSpecificationForVulkan spec, const RenderPassSpecificationForVulkan& renderpassSpec)
	{

		m_Specification.Width					= spec.Width;
		m_Specification.Height					= spec.Height;
		m_Specification.Samples					= renderpassSpec.Samples;
		if (m_Specification.Samples > 1)
			throw std::invalid_argument("Swap-chain MSAA is unsupported; resolve an offscreen target before presentation.");
		// restore the count of render targets to the specification, 
		// because the spec is only used to create the framebuffer, 
		// and the render targets are not used to create the framebuffer, 
		// so we need to restore the count of render targets to the specification.
		m_Specification.RenderTargets			= std::vector<FrameBufferTextureFormat>(renderpassSpec.ColorAttachmentsFormat.size(), FRAME_BUFFER_TEXTURE_FORMAT_NONE);

		m_RenderPass = std::dynamic_pointer_cast<VulkanRenderPass>(renderPass);

		std::vector<VkImageView>	attachments(spec.ColorAttachments);
		VkImage						image = VK_NULL_HANDLE;
		VkImageView					imageView = VK_NULL_HANDLE;
		VmaAllocation				imageAllocation = nullptr;
		VkFormat					imageFormat;
		VkFlags						depthAspectFlag = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;

		// create depth stencil image if needed
		if (renderpassSpec.EnableDepthStencilAttachment)
		{
			imageFormat = Utils::FindSupportedFormat({ VK_FORMAT_D24_UNORM_S8_UINT }, VK_IMAGE_TILING_OPTIMAL, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
			Utils::CreateImages(VulkanContext::Get()->GetPhysicalDevice(),
				VulkanContext::Get()->GetDevice(),
				m_Specification.Width,
				m_Specification.Height,
				imageFormat,
				VK_IMAGE_TILING_OPTIMAL,
				VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
				VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
				VK_SAMPLE_COUNT_1_BIT,
				1,
				0,
				1,
				image,
				imageAllocation);
			CreateAttachmentView(image, imageAllocation, imageFormat, depthAspectFlag, imageView);

			m_SwapChainAdditionalAttachments.push_back(imageView);

			m_DepthStencilImages.push_back(image);
			m_DepthStencilImageAllocations.push_back(imageAllocation);

			attachments.push_back(imageView);
		}
		// create multi sampled attachments if needed
		if (m_Specification.Samples > 1)
		{
			// create color attachments
			for (int i = 0; i < spec.ColorAttachments.size(); i++)
			{
				imageFormat = renderpassSpec.ColorAttachmentsFormat.at(i);
				Utils::CreateImages(VulkanContext::Get()->GetPhysicalDevice(),
					VulkanContext::Get()->GetDevice(),
					m_Specification.Width,
					m_Specification.Height,
					imageFormat,
					VK_IMAGE_TILING_OPTIMAL,
					VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
					VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT,
					Utils::SampleCountToVulkanFlag(m_Specification.Samples),
					1,
					0,
					1,
					image,
					imageAllocation);
				CreateAttachmentView(image, imageAllocation, imageFormat, VK_IMAGE_ASPECT_COLOR_BIT, imageView);

				m_SwapChainAdditionalAttachments.push_back(imageView);

				m_ColorImages.push_back(image);
				m_ColorImageAllocations.push_back(imageAllocation);

				attachments.push_back(imageView);
			}
			// create depth stencil attachments
			if (renderpassSpec.EnableDepthStencilAttachment)
			{
				imageFormat = Utils::FindSupportedFormat({ VK_FORMAT_D24_UNORM_S8_UINT }, VK_IMAGE_TILING_OPTIMAL, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
				Utils::CreateImages(VulkanContext::Get()->GetPhysicalDevice(),
					VulkanContext::Get()->GetDevice(),
					m_Specification.Width,
					m_Specification.Height,
					imageFormat,
					VK_IMAGE_TILING_OPTIMAL,
					VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
					VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT,
					Utils::SampleCountToVulkanFlag(m_Specification.Samples),
					1,
					0,
					1,
					image,
					imageAllocation);
				CreateAttachmentView(image, imageAllocation, imageFormat, depthAspectFlag, imageView);

				m_SwapChainAdditionalAttachments.push_back(imageView);

				m_DepthStencilImages.push_back(image);
				m_DepthStencilImageAllocations.push_back(imageAllocation);

				attachments.push_back(imageView);
			}
		}
	

		VkFramebufferCreateInfo         framebufferInfo{};
		framebufferInfo.sType			= VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
		framebufferInfo.renderPass		= m_RenderPass->GetRenderPass();
		framebufferInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
		framebufferInfo.pAttachments	= attachments.data();
		framebufferInfo.width			= spec.Width;
		framebufferInfo.height			= spec.Height;
		framebufferInfo.layers			= 1;

		VK_CHECK_RESULT(vkCreateFramebuffer(VulkanContext::Get()->GetDevice(), &framebufferInfo, nullptr, &m_FrameBuffer));
	}
	VulkanFrameBuffer::~VulkanFrameBuffer()
	{
		ReleaseBuffer();
	}
	void VulkanFrameBuffer::ReleaseBuffer()
	{
		auto* context = VulkanContext::Get();
		if (context != nullptr && context->GetDevice() != VK_NULL_HANDLE)
		{
			const VkFramebuffer frameBuffer = m_FrameBuffer;
			auto attachments = std::move(m_Attachments);
			auto additionalAttachments = std::move(m_SwapChainAdditionalAttachments);
			auto colorImages = std::move(m_ColorImages);
			auto colorAllocations = std::move(m_ColorImageAllocations);
			auto depthImages = std::move(m_DepthStencilImages);
			auto depthAllocations = std::move(m_DepthStencilImageAllocations);
			const VmaAllocator allocator = context->GetVmaAllocator();
			auto alias=std::move(m_AliasAllocation);

			context->RetireResource([frameBuffer, attachments = std::move(attachments), additionalAttachments = std::move(additionalAttachments),
				colorImages = std::move(colorImages), colorAllocations = std::move(colorAllocations),
				depthImages = std::move(depthImages), depthAllocations = std::move(depthAllocations), allocator, alias=std::move(alias)](VkDevice device) mutable
			{
				if (frameBuffer != VK_NULL_HANDLE)
					vkDestroyFramebuffer(device, frameBuffer, nullptr);
				for (VkImageView imageView : attachments)
					vkDestroyImageView(device, imageView, nullptr);
				for (VkImageView imageView : additionalAttachments)
					vkDestroyImageView(device, imageView, nullptr);
				for (size_t i = 0; i < colorImages.size(); ++i)
				{
					if (alias) vkDestroyImage(device,colorImages[i],nullptr);
					else vmaDestroyImage(allocator, colorImages[i], colorAllocations[i]);
				}
				for (size_t i = 0; i < depthImages.size(); ++i)
				{
					vmaDestroyImage(allocator, depthImages[i], depthAllocations[i]);
				}
				alias.reset();
			});
		}
		m_FrameBuffer = VK_NULL_HANDLE;
	}
	void VulkanFrameBuffer::SetRenderPassOperation(const RenderPassOperation& op)
	{
		if (IsMemoryAliased()) throw std::invalid_argument("Alias render-pass operations are immutable.");
		auto spec		= m_RenderPass->GetSpecification();
		spec.Operation	= op;
		m_RenderPass	= std::dynamic_pointer_cast<VulkanRenderPass>(Graphics::GetRenderDevice().CreateRenderPass(spec));
	}
	void VulkanFrameBuffer::Begin(CommandBuffer* cmdBuffer)
	{
		Begin(cmdBuffer, m_RenderPass);
	}
	void VulkanFrameBuffer::Begin(CommandBuffer* cmdBuffer, const Ref<RenderPass>& renderPass)
	{
		if (IsMemoryAliased() && !m_AliasActivated) throw std::invalid_argument("Alias target requires graph activation.");
		ValidateRenderPass(renderPass);
		const auto nativePass = std::dynamic_pointer_cast<VulkanRenderPass>(renderPass);
		if (!nativePass) throw std::invalid_argument("A Vulkan render-pass override is required.");
		VkCommandBuffer cmd = ((VulkanCommandBuffer*)cmdBuffer)->GetCommandBuffer();
		if (m_Specification.Samples > 1)
		{
			std::vector<VkImageMemoryBarrier> barriers;
			auto preserve = [&](VkImage image, bool depth)
			{
				VkImageMemoryBarrier barrier{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
				barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
				barrier.image = image;
				barrier.subresourceRange = { static_cast<VkImageAspectFlags>(depth ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT), 0, 1, 0, 1 };
				if (depth && m_Specification.DepthStencil == FRAME_BUFFER_TEXTURE_FORMAT_DEPTH24_STENCIL8)
					barrier.subresourceRange.aspectMask |= VK_IMAGE_ASPECT_STENCIL_BIT;
				barrier.newLayout = depth ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
				barrier.oldLayout = m_MultisampleInitialized ? barrier.newLayout : VK_IMAGE_LAYOUT_UNDEFINED;
				barrier.srcAccessMask = m_MultisampleInitialized ?
					(depth ? VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT : VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT) : 0;
				barrier.dstAccessMask = depth ? VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT :
					VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
				barriers.push_back(barrier);
			};
			for (size_t i = m_Specification.RenderTargets.size(); i < m_ColorImages.size(); ++i) preserve(m_ColorImages[i], false);
			if (m_DepthStencil) preserve(m_DepthStencilImages.back(), true);
			const auto stages = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT |
				VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
			vkCmdPipelineBarrier(cmd, m_MultisampleInitialized ? stages : VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, stages,
				0, 0, nullptr, 0, nullptr, static_cast<uint32_t>(barriers.size()), barriers.data());
			m_MultisampleInitialized = true;
		}
		for (int i = 0; i < m_RenderTargets.size(); i++)
		{
			m_RenderTargets.at(i)->SetImageLayout(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
		}
		if (m_DepthStencil)
		{
			m_DepthStencil->SetImageLayout(cmd, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
		}

		VkRenderPassBeginInfo					renderPassInfo{};
		renderPassInfo.sType					= VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		renderPassInfo.renderPass				= nativePass->GetRenderPass();
		renderPassInfo.framebuffer				= m_FrameBuffer;
		renderPassInfo.renderArea.offset		= { 0, 0 };
		renderPassInfo.renderArea.extent.width	= m_Specification.Width;
		renderPassInfo.renderArea.extent.height = m_Specification.Height;

		Vector4									setClearColor = VulkanContext::Get()->GetClearColor();
		VkClearValue							clearColor = {};
		clearColor.color						= { { setClearColor.r, setClearColor.g, setClearColor.b, setClearColor.a} };

		std::vector<VkClearValue>				clearValues(m_Attachments.size(), clearColor);
		if (m_DepthStencilImages.size() > 0)
		{
			clearValues.at(m_Specification.RenderTargets.size()).depthStencil = { Graphics::IsReverseDepth() ? 0 : 1.0f, 0 };
			if (m_Specification.Samples > 1)
				clearValues.back().depthStencil = { Graphics::IsReverseDepth() ? 0 : 1.0f, 0 };
		}
		renderPassInfo.clearValueCount			= static_cast<uint32_t>(clearValues.size());
		renderPassInfo.pClearValues				= clearValues.data();
		vkCmdBeginRenderPass(cmd, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
	}
	void VulkanFrameBuffer::BeginPresentRender(CommandBuffer* cmdBuffer)
	{
		VkCommandBuffer cmd = ((VulkanCommandBuffer*)cmdBuffer)->GetCommandBuffer();
		for (int i = 0; i < m_RenderTargets.size(); i++)
		{
			m_RenderTargets.at(i)->SetImageLayout(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
		}
		if (m_DepthStencil)
		{
			m_DepthStencil->SetImageLayout(cmd, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
		}

		VkRenderPassBeginInfo					renderPassInfo{};
		renderPassInfo.sType					= VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		renderPassInfo.renderPass				= m_RenderPass->GetRenderPass();
		renderPassInfo.framebuffer				= m_FrameBuffer;
		renderPassInfo.renderArea.offset		= { 0, 0 };
		renderPassInfo.renderArea.extent.width	= m_Specification.Width;
		renderPassInfo.renderArea.extent.height	= m_Specification.Height;

		Vector4									setClearColor = VulkanContext::Get()->GetClearColor();
		VkClearValue							clearColor = {};
		clearColor.color = { { setClearColor.r, setClearColor.g, setClearColor.b, setClearColor.a} };

		std::vector<VkClearValue>				clearValues(VulkanContext::Get()->GetSwapChainImageCount(), clearColor);
		if (m_DepthStencilImages.size() > 0)
		{
			clearValues.push_back({ Graphics::IsReverseDepth() ? 0 : 1.0f, 0 });
		}
		renderPassInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
		renderPassInfo.pClearValues = clearValues.data();
		vkCmdBeginRenderPass(cmd, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
	}
	void VulkanFrameBuffer::EndPresentRender(CommandBuffer* cmdBuffer)
	{
		VkCommandBuffer cmd = ((VulkanCommandBuffer*)cmdBuffer)->GetCommandBuffer();
		vkCmdEndRenderPass(cmd);

		for (int i = 0; i < m_RenderTargets.size(); i++)
		{
			m_RenderTargets.at(i)->SetImageLayout(cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		}
		if (m_DepthStencil)
		{
			m_DepthStencil->SetImageLayout(cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		}
	}
	void VulkanFrameBuffer::End(CommandBuffer* cmdBuffer)
	{
		VkCommandBuffer cmd = ((VulkanCommandBuffer*)cmdBuffer)->GetCommandBuffer();
		vkCmdEndRenderPass(cmd);

		for (int i = 0; i < m_RenderTargets.size(); i++)
		{
			m_RenderTargets.at(i)->SetImageLayout(cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		}
		if (m_DepthStencil)
		{
			m_DepthStencil->SetImageLayout(cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		}
	}
	Ref<Texture2D> VulkanFrameBuffer::GetRenderTarget(uint32_t index)
	{
		GE_CORE_ASSERT(index < m_RenderTargets.size(), "index out of range");
		return Ref<Texture2D>(shared_from_this(), m_RenderTargets.at(index).get());
	}
	Ref<Texture2D> VulkanFrameBuffer::GetDepthStencil()
	{
		GE_CORE_ASSERT(m_DepthStencilImages.size() > 0, "no depth frame buffer");
		return Ref<Texture2D>(shared_from_this(), m_DepthStencil.get());
	}
	Ref<VulkanFrameBuffer> VulkanFrameBuffer::CreateForSwapChain(const Ref<VulkanRenderPass>& renderPass, const FrameBufferSpecificationForVulkan spec, const RenderPassSpecificationForVulkan& renderpassSpec)
	{
		return CreateRef<VulkanFrameBuffer>(renderPass, spec, renderpassSpec);
	}
	void VulkanFrameBuffer::CreateBuffer()
	{
		// if multi samples, we need to create a temporary image for each color attachment and depth attachment
		// the original images will be placed in the end of the attachments vector
		// the resolved images will be placed in the beginning of the attachments vector
		// and get render target will return the resolved images
		m_RenderTargets.clear();

		m_Attachments.clear();

		m_ColorImages.clear();
		m_ColorImageAllocations.clear();

		m_DepthStencilImages.clear();
		m_DepthStencilImageAllocations.clear();

		VkImage						image = VK_NULL_HANDLE;
		VkImageView					imageView = VK_NULL_HANDLE;
		VmaAllocation				imageAllocation = nullptr;
		VkFormat 					imageFormat;
		VkFlags						depthAspectFlag;
		// create color attachments
		for (int i = 0; i < m_Specification.RenderTargets.size(); i++)
		{
			imageFormat = Utils::FrameBufferTextureFormatToVulkanFormat(m_Specification.RenderTargets.at(i));
			Utils::CreateImages(VulkanContext::Get()->GetPhysicalDevice(),
				VulkanContext::Get()->GetDevice(),
				m_Specification.Width,
				m_Specification.Height,
				imageFormat,
				VK_IMAGE_TILING_OPTIMAL,
				VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
				VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
				VK_SAMPLE_COUNT_1_BIT,
				1,
				0,
				1,
				image,
				imageAllocation);
			CreateAttachmentView(image, imageAllocation, imageFormat, VK_IMAGE_ASPECT_COLOR_BIT, imageView);

			m_Attachments.push_back(imageView);

			m_ColorImages.push_back(image);
			m_ColorImageAllocations.push_back(imageAllocation);

			Ref<VulkanTexture2D> texture = CreateRef<VulkanTexture2D>(imageFormat, image, imageView, imageAllocation, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_ASPECT_COLOR_BIT,
                m_Specification.Width, m_Specification.Height);
			m_RenderTargets.push_back(texture);
		}
		// create depth attachment
		if (m_Specification.DepthStencil != FRAME_BUFFER_TEXTURE_FORMAT_NONE)
		{
			switch (m_Specification.DepthStencil)
			{
			case FRAME_BUFFER_TEXTURE_FORMAT_DEPTH24_STENCIL8:
			{
				imageFormat = VK_FORMAT_D24_UNORM_S8_UINT;
				depthAspectFlag = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
				break;
			}
			case FRAME_BUFFER_TEXTURE_FORMAT_DEPTH:
			{
				imageFormat = VK_FORMAT_D32_SFLOAT;
				depthAspectFlag = VK_IMAGE_ASPECT_DEPTH_BIT;
				break;
			}
			default:
				GE_CORE_ASSERT(false, "Unknown format");
				break;
			}
			Utils::CreateImages(VulkanContext::Get()->GetPhysicalDevice(),
				VulkanContext::Get()->GetDevice(),
				m_Specification.Width,
				m_Specification.Height,
				imageFormat,
				VK_IMAGE_TILING_OPTIMAL,
				VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
				VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
				VK_SAMPLE_COUNT_1_BIT,
				1,
				0,
				1,
				image,
				imageAllocation);
			CreateAttachmentView(image, imageAllocation, imageFormat, depthAspectFlag, imageView);

			m_Attachments.push_back(imageView);

			m_DepthStencilImages.push_back(image);
			m_DepthStencilImageAllocations.push_back(imageAllocation);

			if (m_Specification.DepthStencil == FRAME_BUFFER_TEXTURE_FORMAT_DEPTH24_STENCIL8)
			{
				Utils::CreateImageViews(VulkanContext::Get()->GetDevice(), image, imageFormat,
					VK_IMAGE_VIEW_TYPE_2D, 1, VK_IMAGE_ASPECT_DEPTH_BIT, 1, imageView);
				m_SwapChainAdditionalAttachments.push_back(imageView);
			}
			m_DepthStencil = CreateRef<VulkanTexture2D>(imageFormat, image, imageView, imageAllocation, VK_IMAGE_LAYOUT_UNDEFINED, depthAspectFlag,
                m_Specification.Width, m_Specification.Height);
		}
		// multi samples
		// create multi sampled attachments
		if (m_Specification.Samples > 1)
		{
			// create multi sample color attachments
			for (int i = 0; i < m_Specification.RenderTargets.size(); i++)
			{
				imageFormat = Utils::FrameBufferTextureFormatToVulkanFormat(m_Specification.RenderTargets[i]);
				Utils::CreateImages(VulkanContext::Get()->GetPhysicalDevice(),
					VulkanContext::Get()->GetDevice(),
					m_Specification.Width,
					m_Specification.Height,
					imageFormat,
					VK_IMAGE_TILING_OPTIMAL,
					VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
					VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
					Utils::SampleCountToVulkanFlag(m_Specification.Samples),
					1,
					0,
					1,
					image,
					imageAllocation);
				CreateAttachmentView(image, imageAllocation, imageFormat, VK_IMAGE_ASPECT_COLOR_BIT, imageView);

				m_Attachments.push_back(imageView);

				m_ColorImages.push_back(image);
				m_ColorImageAllocations.push_back(imageAllocation);
			}
			// create multi sample depth attachment
			if (m_Specification.DepthStencil != FRAME_BUFFER_TEXTURE_FORMAT_NONE)
			{
				switch (m_Specification.DepthStencil)
				{
				case FRAME_BUFFER_TEXTURE_FORMAT_DEPTH24_STENCIL8:
				{
					imageFormat = VK_FORMAT_D24_UNORM_S8_UINT;
					depthAspectFlag = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
					break;
				}
				case FRAME_BUFFER_TEXTURE_FORMAT_DEPTH:
				{
					imageFormat = VK_FORMAT_D32_SFLOAT;
					depthAspectFlag = VK_IMAGE_ASPECT_DEPTH_BIT;
					break;
				}
				default:
					GE_CORE_ASSERT(false, "Unknown format");
					break;
				}
				Utils::CreateImages(VulkanContext::Get()->GetPhysicalDevice(),
					VulkanContext::Get()->GetDevice(),
					m_Specification.Width,
					m_Specification.Height,
					imageFormat,
					VK_IMAGE_TILING_OPTIMAL,
					VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
					VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
					Utils::SampleCountToVulkanFlag(m_Specification.Samples),
					1,
					0,
					1,
					image,
					imageAllocation);
				CreateAttachmentView(image, imageAllocation, imageFormat, depthAspectFlag, imageView);

				m_Attachments.push_back(imageView);

				m_DepthStencilImages.push_back(image);
				m_DepthStencilImageAllocations.push_back(imageAllocation);
			}
		}

		VkFramebufferCreateInfo			framebufferInfo{};
		framebufferInfo.sType			= VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
		framebufferInfo.renderPass		= m_RenderPass->GetRenderPass();
		framebufferInfo.attachmentCount = static_cast<uint32_t>(m_Attachments.size());
		framebufferInfo.pAttachments	= m_Attachments.data();
		framebufferInfo.width			= m_Specification.Width;
		framebufferInfo.height			= m_Specification.Height;
		framebufferInfo.layers			= 1;

		VK_CHECK_RESULT(vkCreateFramebuffer(VulkanContext::Get()->GetDevice(), &framebufferInfo, nullptr, &m_FrameBuffer));
	}
}
