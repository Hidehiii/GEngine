#pragma once
#include "GEngine/Compute/StorageBuffer.h"
#include <vma/vk_mem_alloc.h>
#include <vulkan/vulkan.h>
#include <array>

namespace GEngine
{
	struct VulkanStorageAliasAllocation
	{
		VmaAllocator Allocator=VK_NULL_HANDLE;
		VmaAllocation Allocation=nullptr;
		uint64_t Bytes=0;
		~VulkanStorageAliasAllocation();
	};
	struct VulkanStorageSubmission
	{
		~VulkanStorageSubmission();
		VkQueue Queue = VK_NULL_HANDLE;
		std::array<VkSemaphore, 3> Signals{ VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE };
		std::array<bool, 3> Consumed{ false, false, false };
	};

	class GENGINE_API VulkanStorageBuffer : public StorageBuffer
	{
	public:
		VulkanStorageBuffer(uint32_t size);
		VulkanStorageBuffer(uint32_t size, VkBuffer buffer, const Ref<VulkanStorageAliasAllocation>& allocation);
		bool IsMemoryAliased() const override { return bool(m_AliasAllocation); }
		const Ref<VulkanStorageAliasAllocation>& GetAliasAllocation() const { return m_AliasAllocation; }
		void ActivateAlias();
		virtual ~VulkanStorageBuffer();
		virtual void SetData(uint32_t size, const void* data, uint32_t offset = 0) override;
		virtual void ReadData(uint32_t size, void* destination, uint32_t offset = 0) override;
		virtual void Bind(uint32_t slot) override;

		VkDescriptorBufferInfo* GetDescriptorBufferInfo() { return &m_BufferInfo; }
		virtual void* GetNativeResource() const override { return reinterpret_cast<void*>(m_StorageBuffer); }
		bool UsesExclusiveSharing() const { return m_ExclusiveSharing; }
		uint8_t GetQueueOwnership() const { return m_QueueOwnership; }
		void SetQueueOwnership(uint8_t ownership) { m_QueueOwnership = ownership; }
		Ref<VulkanStorageSubmission>& GetSubmittedUsage() { return m_SubmittedUsage; }

		bool operator==(const VulkanStorageBuffer& other) const
		{
			return m_StorageBuffer == other.m_StorageBuffer && m_StorageBufferAllocation == other.m_StorageBufferAllocation;
		}
	private:
		uint32_t m_Size = 0;
		Ref<VulkanStorageAliasAllocation> m_AliasAllocation;
		bool m_AliasActivated=false;
		VkBuffer					m_StorageBuffer = VK_NULL_HANDLE;
		VmaAllocation				m_StorageBufferAllocation = nullptr;
		uint32_t					m_Offset = 0;
		VkDescriptorBufferInfo		m_BufferInfo{};
		bool m_ExclusiveSharing = false;
		uint8_t m_QueueOwnership = 0;
		Ref<VulkanStorageSubmission> m_SubmittedUsage;
	};
}


