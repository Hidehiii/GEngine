#include "GEpch.h"
#include "Platform/Vulkan/VulkanCommandBuffer.h"
#include "Platform/Vulkan/VulkanUtils.h"
#include "Platform/Vulkan/VulkanContext.h"
#include "Platform/Vulkan/VulkanGraphicsPipeline.h"
#include "Platform/Vulkan/VulkanComputePipeline.h"
#include "GEngine/Graphics/Graphics.h"
#include "Platform/Vulkan/VulkanStorageBuffer.h"

namespace GEngine
{
	void VulkanCommandBuffer::TrackStorageBuffer(const Ref<StorageBuffer>& buffer)
	{
		const auto native = std::dynamic_pointer_cast<VulkanStorageBuffer>(buffer);
		if (!native) throw std::invalid_argument("Vulkan storage binding requires a Vulkan buffer.");
		if (std::find(m_StorageBuffers.begin(), m_StorageBuffers.end(), native) == m_StorageBuffers.end())
			m_StorageBuffers.push_back(native);
	}

	void VulkanCommandBuffer::BeginRenderPass(Ref<FrameBuffer>& buffer)
	{
		BeginRenderPass(buffer, buffer ? buffer->GetRenderPass() : nullptr);
	}
	void VulkanCommandBuffer::BeginRenderPass(Ref<FrameBuffer>& buffer, const Ref<RenderPass>& renderPass)
	{
		if (!buffer || m_Type != COMMAND_BUFFER_TYPE_GRAPHICS || m_FrameBuffer)
			throw std::invalid_argument("Invalid render-pass begin.");
		buffer->ValidateRenderPass(renderPass);
		m_FrameBuffer = std::static_pointer_cast<VulkanFrameBuffer>(buffer);
		Retain(renderPass);
		Retain(buffer);
		m_FrameBuffer->Begin(this, renderPass);
		m_Viewport = { 0, 0, buffer->GetSpecification().Width, buffer->GetSpecification().Height };
	}
	void VulkanCommandBuffer::EndRenderPass()
	{
		if (m_FrameBuffer) m_FrameBuffer->End(this);
		m_FrameBuffer.reset();
	}
	void VulkanCommandBuffer::SetViewport(const GraphicsViewport& viewport)
	{
		CheckViewport(viewport, m_FrameBuffer);
		m_Viewport = viewport;
	}
	VulkanCommandBufferPool::VulkanCommandBufferPool(QueueFamilyIndices queueFamilyIndices, int count)
	{
		CreateCommandPool(queueFamilyIndices);
		m_GraphicsCommandBuffers.resize(count);
		m_ComputeCommandBuffers.resize(count);
		m_TransferCommandBuffers.resize(count);
		m_SecondaryCommandBuffers.resize(count);

		VkCommandBufferAllocateInfo		allocInfo{};
		allocInfo.sType					= VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		allocInfo.commandPool			= m_GraphicsCommandPool;
		allocInfo.level					= VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		allocInfo.commandBufferCount	= count;

		VK_CHECK_RESULT(vkAllocateCommandBuffers(VulkanContext::Get()->GetDevice(), &allocInfo, m_GraphicsCommandBuffers.data()));

		allocInfo.commandPool			= m_ComputeCommandPool;

		VK_CHECK_RESULT(vkAllocateCommandBuffers(VulkanContext::Get()->GetDevice(), &allocInfo, m_ComputeCommandBuffers.data()));

		allocInfo.commandPool			= m_TransferCommandPool;

		VK_CHECK_RESULT(vkAllocateCommandBuffers(VulkanContext::Get()->GetDevice(), &allocInfo, m_TransferCommandBuffers.data()));

		allocInfo.level					= VK_COMMAND_BUFFER_LEVEL_SECONDARY;
		VK_CHECK_RESULT(vkAllocateCommandBuffers(VulkanContext::Get()->GetDevice(), &allocInfo, m_SecondaryCommandBuffers.data()));
	}
	VulkanCommandBufferPool::~VulkanCommandBufferPool()
	{
		
	}
	void VulkanCommandBufferPool::Release()
	{
		if (VulkanContext::Get()->GetDevice())
		{
			if (m_GraphicsCommandPool != VK_NULL_HANDLE)
			{
				vkDestroyCommandPool(VulkanContext::Get()->GetDevice(), m_GraphicsCommandPool, nullptr);
			}
			if (m_ComputeCommandPool != VK_NULL_HANDLE)
			{
				vkDestroyCommandPool(VulkanContext::Get()->GetDevice(), m_ComputeCommandPool, nullptr);
			}
			if (m_TransferCommandPool != VK_NULL_HANDLE)
			{
				vkDestroyCommandPool(VulkanContext::Get()->GetDevice(), m_TransferCommandPool, nullptr);
			}
		}
		
			
	}
	VkCommandBuffer VulkanCommandBufferPool::BeginSingleTimeGraphicsCommand()
	{
		VkCommandBufferAllocateInfo			allocInfo{};
		allocInfo.sType						= VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		allocInfo.commandPool				= m_GraphicsCommandPool;
		allocInfo.level						= VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		allocInfo.commandBufferCount		= 1;

		VkCommandBuffer commandBuffer;
		VK_CHECK_RESULT(vkAllocateCommandBuffers(VulkanContext::Get()->GetDevice(), &allocInfo, &commandBuffer));

		VkCommandBufferBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

		vkBeginCommandBuffer(commandBuffer, &beginInfo);

		return commandBuffer;
	}
	void VulkanCommandBufferPool::EndSingleTimeGraphicsCommand(VkCommandBuffer commandBuffer)
	{
		vkEndCommandBuffer(commandBuffer);
		// 用fence 而不是wait
		VkFenceCreateInfo fenceCreateInfo{};
		fenceCreateInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;

		VkFence fence;
		VK_CHECK_RESULT(vkCreateFence(VulkanContext::Get()->GetDevice(), &fenceCreateInfo, nullptr, &fence));

		VkSubmitInfo					submitInfo{};
		submitInfo.sType				= VK_STRUCTURE_TYPE_SUBMIT_INFO;
		submitInfo.commandBufferCount	= 1;
		submitInfo.pCommandBuffers		= &commandBuffer;

		vkQueueSubmit(VulkanContext::Get()->GetGraphicsQueue(), 1, &submitInfo, fence);
		vkWaitForFences(VulkanContext::Get()->GetDevice(), 1, &fence, VK_TRUE, UINT64_MAX);

		vkFreeCommandBuffers(VulkanContext::Get()->GetDevice(), m_GraphicsCommandPool, 1, &commandBuffer);
		vkDestroyFence(VulkanContext::Get()->GetDevice(), fence, nullptr);
	}
	VkCommandBuffer VulkanCommandBufferPool::BeginSingleTimeComputeCommand()
	{
		VkCommandBufferAllocateInfo			allocInfo{};
		allocInfo.sType						= VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		allocInfo.commandPool				= m_ComputeCommandPool;
		allocInfo.level						= VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		allocInfo.commandBufferCount		= 1;

		VkCommandBuffer commandBuffer;
		VK_CHECK_RESULT(vkAllocateCommandBuffers(VulkanContext::Get()->GetDevice(), &allocInfo, &commandBuffer));

		VkCommandBufferBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

		vkBeginCommandBuffer(commandBuffer, &beginInfo);

		return commandBuffer;
	}
	void VulkanCommandBufferPool::EndSingleTimeComputeCommand(VkCommandBuffer commandBuffer)
	{
		vkEndCommandBuffer(commandBuffer);
		// 用fence 而不是wait
		VkFenceCreateInfo fenceCreateInfo{};
		fenceCreateInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;

		VkFence fence;
		VK_CHECK_RESULT(vkCreateFence(VulkanContext::Get()->GetDevice(), &fenceCreateInfo, nullptr, &fence));

		VkSubmitInfo					submitInfo{};
		submitInfo.sType				= VK_STRUCTURE_TYPE_SUBMIT_INFO;
		submitInfo.commandBufferCount	= 1;
		submitInfo.pCommandBuffers		= &commandBuffer;

		vkQueueSubmit(VulkanContext::Get()->GetComputeQueue(), 1, &submitInfo, fence);
		vkWaitForFences(VulkanContext::Get()->GetDevice(), 1, &fence, VK_TRUE, UINT64_MAX);

		vkFreeCommandBuffers(VulkanContext::Get()->GetDevice(), m_ComputeCommandPool, 1, &commandBuffer);
		vkDestroyFence(VulkanContext::Get()->GetDevice(), fence, nullptr);
	}
	VkCommandBuffer VulkanCommandBufferPool::BeginSingleTimeTransferCommand()
	{
		VkCommandBufferAllocateInfo			allocInfo{};
		allocInfo.sType						= VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		allocInfo.commandPool				= m_TransferCommandPool;
		allocInfo.level						= VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		allocInfo.commandBufferCount		= 1;

		VkCommandBuffer commandBuffer;
		VK_CHECK_RESULT(vkAllocateCommandBuffers(VulkanContext::Get()->GetDevice(), &allocInfo, &commandBuffer));

		VkCommandBufferBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

		vkBeginCommandBuffer(commandBuffer, &beginInfo);

		return commandBuffer;
	}
	void VulkanCommandBufferPool::EndSingleTimeTransferCommand(VkCommandBuffer commandBuffer)
	{
		vkEndCommandBuffer(commandBuffer);
		// 用fence 而不是wait
		VkFenceCreateInfo fenceCreateInfo{};
		fenceCreateInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;

		VkFence fence;
		VK_CHECK_RESULT(vkCreateFence(VulkanContext::Get()->GetDevice(), &fenceCreateInfo, nullptr, &fence));

		VkSubmitInfo					submitInfo{};
		submitInfo.sType				= VK_STRUCTURE_TYPE_SUBMIT_INFO;
		submitInfo.commandBufferCount	= 1;
		submitInfo.pCommandBuffers		= &commandBuffer;

		vkQueueSubmit(VulkanContext::Get()->GetTransferQueue(), 1, &submitInfo, fence);
		vkWaitForFences(VulkanContext::Get()->GetDevice(), 1, &fence, VK_TRUE, UINT64_MAX);

		vkFreeCommandBuffers(VulkanContext::Get()->GetDevice(), m_TransferCommandPool, 1, &commandBuffer);
		vkDestroyFence(VulkanContext::Get()->GetDevice(), fence, nullptr);
	}
	void VulkanCommandBufferPool::CreateCommandPool(QueueFamilyIndices queueFamilyIndices)
	{
		VkCommandPoolCreateInfo		poolInfo{};
		poolInfo.sType				= VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		poolInfo.flags				= VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
		poolInfo.queueFamilyIndex	= queueFamilyIndices.GraphicsFamily.value();

		VK_CHECK_RESULT(vkCreateCommandPool(VulkanContext::Get()->GetDevice(), &poolInfo, nullptr, &m_GraphicsCommandPool));

		poolInfo.queueFamilyIndex	= queueFamilyIndices.ComputeFamily.value();

		VK_CHECK_RESULT(vkCreateCommandPool(VulkanContext::Get()->GetDevice(), &poolInfo, nullptr, &m_ComputeCommandPool));

		poolInfo.queueFamilyIndex	= queueFamilyIndices.TransferFamily.value();

		VK_CHECK_RESULT(vkCreateCommandPool(VulkanContext::Get()->GetDevice(), &poolInfo, nullptr, &m_TransferCommandPool));
	}

	VulkanCommandBuffer::VulkanCommandBuffer(VkCommandBuffer buffer, CommandBufferType type)
	{
		m_CommandBuffer = buffer;
		m_Type			= type;
	}
	VulkanCommandBuffer::~VulkanCommandBuffer()
	{
	}
	void VulkanCommandBuffer::Begin(Ref<FrameBuffer>& buffer)
	{
		Begin();
		BeginRenderPass(buffer);
	}
	void VulkanCommandBuffer::BeginPresentRender(Ref<FrameBuffer>& buffer)
	{
		VkCommandBufferBeginInfo    beginInfo{};
		beginInfo.sType				= VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		beginInfo.flags				= 0; // Optional
		beginInfo.pInheritanceInfo	= nullptr; // Optional

		vkResetCommandBuffer(m_CommandBuffer, 0);
		m_RetainedOwners.clear();
		m_StorageBuffers.clear();
		VK_CHECK_RESULT(vkBeginCommandBuffer(m_CommandBuffer, &beginInfo));


		if (m_Type == COMMAND_BUFFER_TYPE_GRAPHICS)
		{
			GE_CORE_ASSERT(buffer != nullptr, "graphics cmd must have frame buffer");
			m_FrameBuffer = std::static_pointer_cast<VulkanFrameBuffer>(buffer);
			m_FrameBuffer->BeginPresentRender(this);
			m_Viewport = { 0, 0, buffer->GetSpecification().Width, buffer->GetSpecification().Height };
		}
	}
	void VulkanCommandBuffer::EndPresentRender()
	{
		EndPresentRender({});
	}
	void VulkanCommandBuffer::EndPresentRender(const std::function<void(VkCommandBuffer)>& afterRenderPass)
	{
		if (m_Type == COMMAND_BUFFER_TYPE_GRAPHICS && m_FrameBuffer != nullptr)
		{
			m_FrameBuffer->EndPresentRender(this);
		}
		if (afterRenderPass) afterRenderPass(m_CommandBuffer);
		VK_CHECK_RESULT(vkEndCommandBuffer(m_CommandBuffer));
	}
	void VulkanCommandBuffer::Begin()
	{
		m_FrameBuffer.reset();

		VkCommandBufferBeginInfo    beginInfo{};
		beginInfo.sType				= VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		beginInfo.flags				= 0; // Optional
		beginInfo.pInheritanceInfo	= nullptr; // Optional

		vkResetCommandBuffer(m_CommandBuffer, 0);
		m_RetainedOwners.clear();
		m_StorageBuffers.clear();
		VK_CHECK_RESULT(vkBeginCommandBuffer(m_CommandBuffer, &beginInfo));
	}
	Ref<VulkanCommandBuffer> VulkanCommandBuffer::Create(VkCommandBuffer buffer, CommandBufferType type)
	{
		return CreateRef<VulkanCommandBuffer>(buffer, type);
	}
	void VulkanCommandBuffer::End()
	{
		EndRenderPass();
		VK_CHECK_RESULT(vkEndCommandBuffer(m_CommandBuffer));
	}
	void VulkanCommandBuffer::Render(Ref<GraphicsPipeline>& pipeline, uint32_t pass, uint32_t instanceCount, uint32_t indexCount)
	{
		Retain(pipeline);
		std::static_pointer_cast<VulkanGraphicsPipeline>(pipeline)->Render(this, m_FrameBuffer, pass, instanceCount, indexCount);
	}
	void VulkanCommandBuffer::SwitchToNextSubpass()
	{
		GE_CORE_ASSERT(m_Type == COMMAND_BUFFER_TYPE_GRAPHICS, "SwitchToNextSubpass is only for graphics command buffer");
		vkCmdNextSubpass(m_CommandBuffer, VK_SUBPASS_CONTENTS_INLINE);
	}
	void VulkanCommandBuffer::Compute(Ref<ComputePipeline>& pipeline, uint32_t pass, uint32_t x, uint32_t y, uint32_t z)
	{
		Retain(pipeline);
		std::static_pointer_cast<VulkanComputePipeline>(pipeline)->Compute(this, pass, x, y, z);
	}
}
