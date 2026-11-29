#pragma once
#include "GEngine/Core/Core.h"
#include "GEngine/Graphics/FrameBuffer.h"
#include "Platform/Vulkan/VulkanTexture2D.h"
#include "VulkanRenderPass.h"

namespace GEngine
{
	struct VulkanTargetAliasAllocation
	{
		VmaAllocator Allocator=VK_NULL_HANDLE;
		VmaAllocation Allocation=nullptr;
		uint64_t Bytes=0;
		~VulkanTargetAliasAllocation() { if (Allocation) vmaFreeMemory(Allocator,Allocation); }
	};
	struct FrameBufferSpecificationForVulkan
	{
		std::vector<VkImageView>	ColorAttachments;
		std::vector<VkImage>		ColorImages;
		uint32_t					Width, Height;
	};

	class GENGINE_API VulkanFrameBuffer : public FrameBuffer
	{
	public:
		VulkanFrameBuffer(const Ref<RenderPass>& renderPass, uint32_t width, uint32_t height);
		VulkanFrameBuffer(const Ref<RenderPass>& renderPass,uint32_t width,uint32_t height,VkImage image,const Ref<VulkanTargetAliasAllocation>& owner);
		bool IsMemoryAliased() const override { return bool(m_AliasAllocation); }
		const Ref<VulkanTargetAliasAllocation>& GetAliasAllocation() const { return m_AliasAllocation; }
		void ActivateAlias();
		VulkanFrameBuffer(const Ref<FrameBuffer>& buffer, uint32_t width, uint32_t height);
		VulkanFrameBuffer(const Ref<VulkanRenderPass>& renderPass, const FrameBufferSpecificationForVulkan spec, const RenderPassSpecificationForVulkan& renderpassSpec);
		virtual ~VulkanFrameBuffer() override;

		virtual void Begin(CommandBuffer* cmdBuffer) override;
		void Begin(CommandBuffer* cmdBuffer, const Ref<RenderPass>& renderPass) override;
		virtual void End(CommandBuffer* cmdBuffer) override;

		virtual void SetRenderPassOperation(const RenderPassOperation& op) override;

		virtual uint32_t						GetRenderTargetCount() override { return m_Specification.RenderTargets.size(); }
		virtual Ref<Texture2D>					GetRenderTarget(uint32_t index) override;
		virtual Ref<Texture2D>					GetDepthStencil() override;
		virtual const FrameBufferSpecification& GetSpecification() const override { return m_Specification; }
		virtual	Ref<RenderPass>					GetRenderPass() override { return std::static_pointer_cast<RenderPass>(m_RenderPass); }

		VkFramebuffer	GetVulkanFrameBuffer() { return m_FrameBuffer; }
		VkRenderPass	GetVulkanRenderPass() { return m_RenderPass->GetRenderPass(); }

		bool operator==(const VulkanFrameBuffer& other) const
		{
			return m_FrameBuffer == other.m_FrameBuffer;
		}
	protected:
		// for present
		void BeginPresentRender(CommandBuffer* cmdBuffer) override;
		void EndPresentRender(CommandBuffer* cmdBuffer) override;
	public:
		//用于给交换链创建使用
		static Ref<VulkanFrameBuffer> CreateForSwapChain(const Ref<VulkanRenderPass>& renderPass, const FrameBufferSpecificationForVulkan spec, const RenderPassSpecificationForVulkan& renderpassSpec);
	private:
		void CreateBuffer();
		void ReleaseBuffer();
		bool m_MultisampleInitialized = false;
		Ref<VulkanTargetAliasAllocation> m_AliasAllocation;
		bool m_AliasActivated=false;
	private:
		VkFramebuffer				m_FrameBuffer = VK_NULL_HANDLE;
		Ref<VulkanRenderPass>		m_RenderPass = nullptr;
		std::vector<VkImageView>	m_Attachments;
		std::vector<VkImageView>	m_SwapChainAdditionalAttachments;
		std::vector<VkImage>		m_ColorImages;
		std::vector<VmaAllocation> m_ColorImageAllocations;
		std::vector<VkImage>		m_DepthStencilImages;
		std::vector<VmaAllocation> m_DepthStencilImageAllocations;

		std::vector<Ref<VulkanTexture2D>>	m_RenderTargets;
		Ref<VulkanTexture2D>				m_DepthStencil = nullptr;

		friend class VulkanCommandBuffer;
	};
}


