#pragma once

#include "GEngine/Graphics/GraphicsAPI.h"

namespace GEngine
{
	class GENGINE_API D3D12GraphicsAPI : public GraphicsAPI
	{
	public:
		StorageBufferAliasPair CreateStorageBufferAliasPair(uint32_t size) override;
		RenderTargetAliasPair CreateRenderTargetAliasPair(const RenderPassSpecification&,const RenderPassSpecification&,uint32_t,uint32_t) override;
		void RecordRenderTargetAliasingBarrier(const Ref<CommandBuffer>&,const Ref<FrameBuffer>&,const Ref<FrameBuffer>&) override;
		void RecordAliasingBarrier(const Ref<CommandBuffer>& command, const Ref<StorageBuffer>& before, const Ref<StorageBuffer>& after) override;
		std::function<bool()> CaptureSubmittedWork() override;
		LifetimeDiagnostics PollLifetimeDiagnostics() override;
		Ref<Texture2DCombineSampler> CreateTexture2DCombineSampler(const Ref<Texture2D>& texture, const Ref<Sampler>& sampler) override;
		Ref<CubeMapCombineSampler> CreateCubeMapCombineSampler(const Ref<CubeMap>& cubemap, const Ref<Sampler>& sampler) override;
		Ref<CubeMap> CreateCubeMap(uint32_t width, uint32_t height, bool generateMipmap, RenderImage2DFormat format) override;
		Ref<CubeMap> CreateCubeMap(const std::string& rightPath, const std::string& leftPath, const std::string& topPath, const std::string& buttomPath, const std::string& backPath, const std::string& frontPath, bool generateMipmap) override;
		Ref<Texture2DArray> CreateTexture2DArray(uint32_t width, uint32_t height, uint32_t layers, RenderImage2DFormat format) override;
		void CopyTexture2DToArrayLayer(const Ref<CommandBuffer>& commandBuffer,
			const Ref<Texture2D>& source, const Ref<Texture2DArray>& destination, uint32_t layer) override;
		Ref<Shader> CreateShader(const std::string& path) override;
		Ref<Material> CreateMaterial(const Ref<Shader>& shader, const std::string& name) override;
		Ref<GraphicsPipeline> CreateGraphicsPipeline(const Ref<Material>& material, const Ref<VertexBuffer>& vertices) override;
		Ref<ComputePipeline> CreateComputePipeline(const Ref<Material>& material) override;
		Ref<Sampler> CreateSampler(const SamplerSpecification& specification) override;
		Ref<StorageBuffer> CreateStorageBuffer(uint32_t size) override;
		Ref<StorageImage2D> CreateStorageImage2D(uint32_t width, uint32_t height, ComputeImage2DFormat format) override;
		D3D12GraphicsAPI();
		virtual ~D3D12GraphicsAPI();

		virtual Ref<CommandBuffer> GetGraphicsCommandBuffer() override;
		virtual Ref<CommandBuffer> GetComputeCommandBuffer() override;
		virtual Ref<CommandBuffer> GetTransferCommandBuffer() override;

		virtual std::vector<std::string> GetExtensions() override;
		virtual GraphicsCapabilities GetCapabilities() const override;
		RenderTargetFormatCapabilities QueryRenderTargetFormat(FrameBufferTextureFormat format) const override;
		virtual Ref<RenderPass> CreateRenderPass(const RenderPassSpecification& spec) override;
		virtual Ref<FrameBuffer> CreateFrameBuffer(const Ref<RenderPass>& renderPass, uint32_t width, uint32_t height) override;
		virtual Ref<FrameBuffer> ResizeFrameBuffer(const Ref<FrameBuffer>& buffer, uint32_t width, uint32_t height) override;
		virtual Ref<Texture2D> CreateTexture2D(uint32_t width, uint32_t height, RenderImage2DFormat format) override;
		virtual Ref<Texture2D> CreateTexture2D(uint32_t width, uint32_t height, RenderImage2DFormat format, uint32_t mipLevelCount) override;
		virtual Ref<Texture2D> CreateTexture2D(const std::string& path) override;
		virtual Ref<Texture2D> CreateTexture2D(uint32_t width, uint32_t height, void* data, uint32_t size, RenderImage2DFormat format) override;
		virtual Ref<UniformBuffer> CreateUniformBuffer(uint32_t size, uint32_t count, bool autoSetDataDynamic) override;
		virtual Ref<VertexBuffer> CreateVertexBuffer(uint32_t size, uint32_t sizeInstance, VertexTopology type) override;
		virtual Ref<VertexBuffer> CreateVertexBuffer(const void* vertices, uint32_t size, uint32_t sizeInstance, VertexTopology type) override;
		virtual Ref<IndexBuffer> CreateIndexBuffer(const uint32_t* indices, uint32_t count) override;

		virtual uint32_t GetMaxTexture2DSize() override;
		virtual uint32_t GetMaxCombinedTextureCount() override;
		virtual uint32_t GetMaxPerStageTextureCount() override;
		virtual uint32_t GetMaxTextureArrayLayers() override;

		virtual uint32_t GetMinUniformBufferOffsetAlignment() override;
		virtual uint32_t GetMaxUniformBufferSize() override;

		// compute
		virtual Vector3 GetMaxComputeWorkGroupCount() override;
		virtual Vector3 GetMaxComputeWorkGroupSize() override;
		virtual uint32_t GetMaxComputeWorkGroupInvocations() override;

		virtual void SetCommandsBarrier(Ref<CommandBuffer>& first, Ref<CommandBuffer>& second) override;
		virtual void SubmitCommandBuffer(const Ref<CommandBuffer>& commandBuffer) override;
		virtual void WaitForIdle() override;
		virtual void TransitionResource(const Ref<CommandBuffer>& commandBuffer, const Ref<GraphicsResource>& resource,
			GraphicsResourceState before, GraphicsResourceState after) override;
		virtual void TransitionResource(const Ref<CommandBuffer>& commandBuffer, const Ref<GraphicsResource>& resource,
			const GraphicsResourceUsage& before, const GraphicsResourceUsage& after, const GraphicsSubresourceRange& range) override;
		virtual void PrepareTransferResource(const Ref<CommandBuffer>& commandBuffer, const Ref<GraphicsResource>& resource,
			const GraphicsResourceUsage& before, const GraphicsResourceUsage& after, const GraphicsSubresourceRange& range) override;
		virtual void ValidateSubresourceRange(const Ref<GraphicsResource>& resource,
			const GraphicsSubresourceRange& range) const override;
	};
}


