#include "GEpch.h"
#include "Platform/D3D12/D3D12StorageBuffer.h"
#include "Platform/D3D12/D3D12Context.h"
#include "Platform/D3D12/D3D12Utils.h"
#include "GEngine/Graphics/Graphics.h"
#include <atomic>

namespace GEngine
{
	D3D12StorageBuffer::D3D12StorageBuffer(uint32_t size,const Ref<D3D12StorageAliasAllocation>& allocation)
		: m_AliasAllocation(allocation),m_Size(size)
	{
		const auto description=CD3DX12_RESOURCE_DESC::Buffer(size,D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
		D3D12_THROW_IF_FAILED(D3D12Context::Get()->GetDevice()->CreatePlacedResource(allocation->Heap.Get(),0,
			&description,D3D12_RESOURCE_STATE_COMMON,nullptr,IID_PPV_ARGS(&m_Resource)));
		m_UavDesc.Format=DXGI_FORMAT_R32_TYPELESS;
		m_UavDesc.ViewDimension=D3D12_UAV_DIMENSION_BUFFER;
		m_UavDesc.Buffer.NumElements=size/sizeof(uint32_t);
		m_UavDesc.Buffer.Flags=D3D12_BUFFER_UAV_FLAG_RAW;
	}
	D3D12StorageBuffer::~D3D12StorageBuffer()
	{
		if (m_AliasAllocation)
		{
			auto resource=std::move(m_Resource);
			auto owner=std::move(m_AliasAllocation);
			D3D12Context::Get()->RetireResource([resource=std::move(resource),owner=std::move(owner)]() mutable
			{ resource.Reset(); owner.reset(); });
		}
	}
	void D3D12StorageBuffer::ActivateAlias(ID3D12GraphicsCommandList* command)
	{
		if (!m_AliasAllocation || m_AliasActivated) throw std::invalid_argument("Invalid or repeated D3D12 alias activation.");
		auto transition=CD3DX12_RESOURCE_BARRIER::Transition(m_Resource.Get(),D3D12_RESOURCE_STATE_COMMON,D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
		command->ResourceBarrier(1,&transition);
		m_AliasActivated=true;
	}
	void D3D12StorageBuffer::ReadData(uint32_t size, void* destination, uint32_t offset)
	{
		if (IsMemoryAliased()) throw std::invalid_argument("Aliased storage contents cannot be read outside their declaring GPU graph.");
		if (!destination || !size || offset > m_Size || size > m_Size - offset)
			throw std::invalid_argument("Storage readback exceeds buffer bounds.");
		Graphics::GetRenderDevice().GetQueue(COMMAND_BUFFER_TYPE_GRAPHICS).WaitForIdle();
        if (m_QueueUsage.Fence && m_QueueUsage.Queue != COMMAND_BUFFER_TYPE_GRAPHICS)
            D3D12_THROW_IF_FAILED(D3D12Context::Get()->GetGraphicsQueue()->Wait(m_QueueUsage.Fence.Get(), m_QueueUsage.Value));
		Microsoft::WRL::ComPtr<ID3D12Resource> staging;
		Utils::CreateBuffer(size, D3D12_HEAP_TYPE_READBACK, D3D12_HEAP_FLAG_NONE, D3D12_RESOURCE_STATE_COPY_DEST, staging);
		auto command = D3D12Context::Get()->BeginSingleTimeGraphicsCommand();
		auto list = command->GetCommandList();
		auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(m_Resource.Get(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
		list->ResourceBarrier(1, &barrier);
		list->CopyBufferRegion(staging.Get(), 0, m_Resource.Get(), offset, size);
		barrier = CD3DX12_RESOURCE_BARRIER::Transition(m_Resource.Get(), D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
		list->ResourceBarrier(1, &barrier);
		D3D12Context::Get()->EndSingleTimeGraphicsCommand(command);
		void* mapped = nullptr;
		D3D12_RANGE range{ 0, size };
		D3D12_THROW_IF_FAILED(staging->Map(0, &range, &mapped));
		memcpy(destination, mapped, size);
		D3D12_RANGE written{ 0, 0 };
		staging->Unmap(0, &written);
	}
	D3D12StorageBuffer::D3D12StorageBuffer(uint32_t size) : m_Size(size)
	{
		GE_CORE_ASSERT(size > 0, "Storage buffer size must be non-zero.");
		D3D12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
		D3D12_THROW_IF_FAILED(D3D12Context::Get()->GetDevice()->CreateCommittedResource(
			&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT), D3D12_HEAP_FLAG_NONE, &desc,
			D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&m_Resource)));
        static std::atomic<uint64_t> nextName{0};
        const auto name = L"StorageBuffer#" + std::to_wstring(++nextName);
        D3D12_THROW_IF_FAILED(m_Resource->SetName(name.c_str()));
		// Buffers are created in COMMON even when a different initial state is
		// requested. Establish the state used by uploads and graph imports.
		auto command = D3D12Context::Get()->BeginSingleTimeGraphicsCommand();
		auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(m_Resource.Get(),
			D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
		command->GetCommandList()->ResourceBarrier(1, &barrier);
		D3D12Context::Get()->EndSingleTimeGraphicsCommand(command);

		m_UavDesc.Format = DXGI_FORMAT_R32_TYPELESS;
		m_UavDesc.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
		m_UavDesc.Buffer.FirstElement = 0;
		m_UavDesc.Buffer.NumElements = size / sizeof(uint32_t);
		m_UavDesc.Buffer.StructureByteStride = 0;
		m_UavDesc.Buffer.CounterOffsetInBytes = 0;
		m_UavDesc.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_RAW;
	}

	void D3D12StorageBuffer::SetData(uint32_t size, const void* data, uint32_t offset)
	{
		if (IsMemoryAliased()) throw std::invalid_argument("Aliased storage contents cannot be uploaded outside their declaring GPU graph.");
        if (m_QueueUsage.Fence && m_QueueUsage.Queue != COMMAND_BUFFER_TYPE_GRAPHICS)
            D3D12_THROW_IF_FAILED(D3D12Context::Get()->GetGraphicsQueue()->Wait(m_QueueUsage.Fence.Get(), m_QueueUsage.Value));
		GE_CORE_ASSERT(data && size > 0 && offset + size <= m_Size, "Storage buffer write is outside its allocation.");
		Microsoft::WRL::ComPtr<ID3D12Resource> upload;
		Utils::CreateBuffer(size, D3D12_HEAP_TYPE_UPLOAD, D3D12_HEAP_FLAG_NONE, D3D12_RESOURCE_STATE_GENERIC_READ, upload);

		void* mapped = nullptr;
		D3D12_RANGE readRange{ 0, 0 };
		D3D12_THROW_IF_FAILED(upload->Map(0, &readRange, &mapped));
		memcpy(mapped, data, size);
		upload->Unmap(0, nullptr);

		auto command = D3D12Context::Get()->BeginSingleTimeGraphicsCommand();
		auto commandList = command->GetCommandList();
		CD3DX12_RESOURCE_BARRIER toCopy = CD3DX12_RESOURCE_BARRIER::Transition(m_Resource.Get(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_DEST);
		commandList->ResourceBarrier(1, &toCopy);
		commandList->CopyBufferRegion(m_Resource.Get(), offset, upload.Get(), 0, size);
		CD3DX12_RESOURCE_BARRIER toUav = CD3DX12_RESOURCE_BARRIER::Transition(m_Resource.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
		commandList->ResourceBarrier(1, &toUav);
		D3D12Context::Get()->EndSingleTimeGraphicsCommand(command);
	}
}
