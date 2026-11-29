#pragma once
#include "GEngine/Graphics/Texture.h"
#include <windows.h>
#include <wrl.h>
#include <dxgi1_6.h>
#include <directx/d3dx12.h>

namespace GEngine
{
	class GENGINE_API D3D12Texture2D : public Texture2D
	{
	public:
		D3D12Texture2D(const std::string& path);
		D3D12Texture2D(uint32_t width, uint32_t height, RenderImage2DFormat format = RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM);
		D3D12Texture2D(uint32_t width, uint32_t height, RenderImage2DFormat format, uint32_t mipLevelCount);
		D3D12Texture2D(uint32_t width, uint32_t height, void* data, uint32_t size, RenderImage2DFormat format = RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM);
		D3D12Texture2D(Microsoft::WRL::ComPtr<ID3D12Resource>& texture, D3D12_RESOURCE_STATES state);
		virtual ~D3D12Texture2D();

		virtual void Bind(CommandBuffer* cmdBuffer, const uint32_t slot = 0) override;

		virtual std::string GetPath() const override { return m_Path; };

		virtual void SetData(const void* data, uint32_t size) override;
		bool IsMemoryAliased() const override { return m_MemoryAliased; }
		void MarkMemoryAliased() { m_MemoryAliased=true; }
	private:
		bool m_MemoryAliased=false;
	public:
		virtual void SetData(const Ref<Texture2D>& texture, uint32_t width, uint32_t height) override;

		// DX的相等不是比较ID，而是比较是否是同一个对象
		virtual bool operator==(const Texture2D& other) const override { return m_Texture == ((D3D12Texture2D&)other).m_Texture; };

		void TransitionResourceState(Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList>& commandList, D3D12_RESOURCE_STATES dst);
		void TransitionResourceState(D3D12_RESOURCE_STATES dst);
		void TransitionResourceState(Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList>& commandList,
			D3D12_RESOURCE_STATES dst, const GraphicsSubresourceRange& range);
		void MarkCopyQueueDecay();

		D3D12_SHADER_RESOURCE_VIEW_DESC GetShaderResourceViewDesc() const { return m_SRVDesc; }
		Microsoft::WRL::ComPtr<ID3D12Resource> GetResource() const { return m_Texture; }
		virtual void* GetNativeResource() const override { return m_Texture.Get(); }
	private:
		void InitializeShaderResourceView();
		void EnsureSubresourceStates();
		Microsoft::WRL::ComPtr<ID3D12Resource>	m_Texture;
		D3D12_RESOURCE_STATES					m_State = D3D12_RESOURCE_STATE_COPY_DEST;
		std::vector<D3D12_RESOURCE_STATES>		m_SubresourceStates;
		DXGI_FORMAT								m_DxgiFormat = DXGI_FORMAT_UNKNOWN;
		D3D12_SHADER_RESOURCE_VIEW_DESC			m_SRVDesc{};
	};
}


