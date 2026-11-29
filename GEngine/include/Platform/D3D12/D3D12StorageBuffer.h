#pragma once

#include "GEngine/Compute/StorageBuffer.h"
#include <d3d12.h>
#include <wrl.h>
#include "D3D12ResourceUsage.h"

namespace GEngine
{
	struct D3D12StorageAliasAllocation
	{
		Microsoft::WRL::ComPtr<ID3D12Heap> Heap;
		uint64_t Bytes=0;
	};
	class GENGINE_API D3D12StorageBuffer : public StorageBuffer
	{
	public:
		explicit D3D12StorageBuffer(uint32_t size);
		D3D12StorageBuffer(uint32_t size,const Ref<D3D12StorageAliasAllocation>& allocation);
		virtual ~D3D12StorageBuffer() override;
		bool IsMemoryAliased() const override { return bool(m_AliasAllocation); }
		const Ref<D3D12StorageAliasAllocation>& GetAliasAllocation() const { return m_AliasAllocation; }
		void ActivateAlias(ID3D12GraphicsCommandList* command);

		virtual void SetData(uint32_t size, const void* data, uint32_t offset = 0) override;
		virtual void ReadData(uint32_t size, void* destination, uint32_t offset = 0) override;
		virtual void Bind(uint32_t slot) override {}

		ID3D12Resource* GetResource() const { return m_Resource.Get(); }
		D3D12ResourceUsage& GetQueueUsage() { return m_QueueUsage; }
		virtual void* GetNativeResource() const override { return m_Resource.Get(); }
		const D3D12_UNORDERED_ACCESS_VIEW_DESC& GetUnorderedAccessViewDesc() const { return m_UavDesc; }

	private:
		Ref<D3D12StorageAliasAllocation> m_AliasAllocation;
		bool m_AliasActivated=false;
		Microsoft::WRL::ComPtr<ID3D12Resource> m_Resource;
		D3D12_UNORDERED_ACCESS_VIEW_DESC m_UavDesc{};
		uint32_t m_Size = 0;
		D3D12ResourceUsage m_QueueUsage;
	};
}
