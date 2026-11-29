#pragma once
#include "GEngine/Graphics/CommandBuffer.h"
#include "GEngine/Graphics/Graphics.h"
#include "Platform/Vulkan/VulkanFrameBuffer.h"
#include <vulkan/vulkan.h>
#include <optional>
#include <vector>
#include <functional>
namespace GEngine
{
	class VulkanStorageBuffer;
	class StorageBuffer;
	struct QueueFamilyIndices
	{
		std::optional<uint32_t> GraphicsFamily;
		std::optional<uint32_t> PresentFamily;
		std::optional<uint32_t>	ComputeFamily;
		std::optional<uint32_t>	TransferFamily;

		bool IsComplete()
		{
			return GraphicsFamily.has_value() && PresentFamily.has_value() && ComputeFamily.has_value() && TransferFamily.has_value();
		}

	};

	class GENGINE_API VulkanCommandBufferPool
	{
	public:
		VulkanCommandBufferPool() = default;
		VulkanCommandBufferPool(QueueFamilyIndices queueFamilyIndices, int count = 10);
		~VulkanCommandBufferPool();
		void Release();

		VkCommandBuffer GetGraphicsCommandBuffer(int index = 0) { return m_GraphicsCommandBuffers.at(index); }
		VkCommandBuffer GetComputeCommandBuffer(int index = 0) { return m_ComputeCommandBuffers.at(index); }
		VkCommandBuffer GetTransferCommandBuffer(int index = 0) { return m_TransferCommandBuffers.at(index); }
		VkCommandBuffer GetSecondaryCommandBuffer(int index = 0) { return m_SecondaryCommandBuffers.at(index); }
		uint32_t		GetGraphicsCommandBuffersSize() { return m_GraphicsCommandBuffers.size(); }
		uint32_t		GetSecondaryCommandBuffersSize() { return m_SecondaryCommandBuffers.size(); }

		VkCommandBuffer BeginSingleTimeGraphicsCommand();
		void			EndSingleTimeGraphicsCommand(VkCommandBuffer commandBuffer);
		VkCommandBuffer BeginSingleTimeComputeCommand();
		void			EndSingleTimeComputeCommand(VkCommandBuffer commandBuffer);
		VkCommandBuffer	BeginSingleTimeTransferCommand();
		void			EndSingleTimeTransferCommand(VkCommandBuffer commandBuffer);

		VkCommandPool	GetGraphicsCommandPool() { return m_GraphicsCommandPool; }
	private:
		void			CreateCommandPool(QueueFamilyIndices queueFamilyIndices);
	private:
		VkCommandPool					m_GraphicsCommandPool = VK_NULL_HANDLE;
		VkCommandPool					m_ComputeCommandPool = VK_NULL_HANDLE;
		VkCommandPool					m_TransferCommandPool = VK_NULL_HANDLE;
		std::vector<VkCommandBuffer>	m_GraphicsCommandBuffers;
		std::vector<VkCommandBuffer>	m_ComputeCommandBuffers;
		std::vector<VkCommandBuffer>	m_TransferCommandBuffers;
		std::vector<VkCommandBuffer>	m_SecondaryCommandBuffers;
	};


	class GENGINE_API VulkanCommandBuffer : public CommandBuffer
	{
	public:
		VulkanCommandBuffer(VkCommandBuffer buffer, CommandBufferType type);
		virtual ~VulkanCommandBuffer();

		virtual void Begin(Ref<FrameBuffer>& buffer) override;
		virtual void Begin() override;
		virtual void BeginRenderPass(Ref<FrameBuffer>& buffer) override;
		void BeginRenderPass(Ref<FrameBuffer>& buffer, const Ref<RenderPass>& renderPass) override;
		void SetViewport(const GraphicsViewport& viewport) override;
		virtual void EndRenderPass() override;
		virtual void End() override;

		virtual void Render(Ref<GraphicsPipeline>&pipeline, uint32_t pass, uint32_t instanceCount = 1, uint32_t indexCount = 0) override;

		virtual void SwitchToNextSubpass() override;

		virtual void Compute(Ref<ComputePipeline>&pipeline, uint32_t pass, uint32_t x, uint32_t y, uint32_t z) override;

		static Ref<VulkanCommandBuffer>	Create(VkCommandBuffer buffer, CommandBufferType type);

		VkCommandBuffer GetCommandBuffer() { return m_CommandBuffer; }
		void Retain(const Ref<void>& owner) { m_RetainedOwners.push_back(owner); }
		void TrackStorageBuffer(const Ref<StorageBuffer>& buffer);
		const std::vector<Ref<VulkanStorageBuffer>>& GetStorageBuffers() const { return m_StorageBuffers; }

		bool operator==(const VulkanCommandBuffer& other) const
		{
			return m_CommandBuffer == other.m_CommandBuffer;
		}
	protected:
		virtual void BeginPresentRender(Ref<FrameBuffer>& buffer) override;
		virtual void EndPresentRender() override;
	private:
		void EndPresentRender(const std::function<void(VkCommandBuffer)>& afterRenderPass);
		VkCommandBuffer				m_CommandBuffer;
		Ref<VulkanFrameBuffer>		m_FrameBuffer;
		std::vector<Ref<void>>		m_RetainedOwners;
		std::vector<Ref<VulkanStorageBuffer>> m_StorageBuffers;

		friend class VulkanGraphicsPresent;
	};
}


