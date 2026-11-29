#include "GEpch.h"
#include "Platform/D3D12/D3D12TextureCombineSampler.h"
#include "Platform/D3D12/D3D12CubeMap.h"
#include "Platform/D3D12/D3D12Texture2DArray.h"
#include "Platform/D3D12/D3D12Shader.h"
#include "Platform/D3D12/D3D12Material.h"
#include "Platform/D3D12/D3D12GraphicsPipeline.h"
#include "Platform/D3D12/D3D12ComputePipeline.h"
#include "Platform/D3D12/D3D12Sampler.h"
#include "Platform/D3D12/D3D12StorageBuffer.h"
#include "Platform/D3D12/D3D12StorageImage2D.h"
#include "Platform/D3D12/D3D12GraphicsAPI.h"
#include "Platform/D3D12/D3D12Utils.h"
#include "Platform/D3D12/D3D12Context.h"
#include "Platform/D3D12/D3D12RenderPass.h"
#include "Platform/D3D12/D3D12FrameBuffer.h"
#include "Platform/D3D12/D3D12Texture2D.h"
#include "Platform/D3D12/D3D12UniformBuffer.h"
#include "Platform/D3D12/D3D12VertexBuffer.h"
#include <string>
#include <stdexcept>

namespace
{
	std::string FeatureLevelToString(D3D_FEATURE_LEVEL featureLevel)
	{
		switch (featureLevel)
		{
		case D3D_FEATURE_LEVEL_11_0: return "11.0";
		case D3D_FEATURE_LEVEL_11_1: return "11.1";
		case D3D_FEATURE_LEVEL_12_0: return "12.0";
		case D3D_FEATURE_LEVEL_12_1: return "12.1";
		case D3D_FEATURE_LEVEL_12_2: return "12.2";
		default: return "unknown";
		}
	}

	std::string ShaderModelToString(D3D_SHADER_MODEL shaderModel)
	{
		switch (shaderModel)
		{
		case D3D_SHADER_MODEL_5_1: return "5.1";
		case D3D_SHADER_MODEL_6_0: return "6.0";
		case D3D_SHADER_MODEL_6_1: return "6.1";
		case D3D_SHADER_MODEL_6_2: return "6.2";
		case D3D_SHADER_MODEL_6_3: return "6.3";
		case D3D_SHADER_MODEL_6_4: return "6.4";
		case D3D_SHADER_MODEL_6_5: return "6.5";
		case D3D_SHADER_MODEL_6_6: return "6.6";
		case D3D_SHADER_MODEL_6_7: return "6.7";
		default: return "unknown";
		}
	}

	D3D12_RESOURCE_STATES ToD3D12ResourceState(GEngine::GraphicsResourceState state,
		GEngine::GraphicsPipelineStage stage = GEngine::GraphicsPipelineStage::All)
	{
		using State = GEngine::GraphicsResourceState;
		using Stage = GEngine::GraphicsPipelineStage;
		switch (state)
		{
		case State::RenderTarget: return D3D12_RESOURCE_STATE_RENDER_TARGET;
		case State::DepthWrite: return D3D12_RESOURCE_STATE_DEPTH_WRITE;
		case State::ShaderRead:
			switch (stage)
			{
			case Stage::All:
			case Stage::Graphics: return D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE;
			case Stage::VertexShader:
			case Stage::Compute: return D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
			case Stage::FragmentShader: return D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
			case Stage::ColorOutput:
			case Stage::DepthAttachment:
			case Stage::Transfer:
				throw std::invalid_argument("D3D12 shader-read state cannot use this pipeline stage.");
			}
			break;
		case State::ShaderWrite: return D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
		case State::CopySource: return D3D12_RESOURCE_STATE_COPY_SOURCE;
		case State::CopyDestination: return D3D12_RESOURCE_STATE_COPY_DEST;
		case State::Present: return D3D12_RESOURCE_STATE_PRESENT;
		case State::Undefined: return D3D12_RESOURCE_STATE_COMMON;
		}
		return D3D12_RESOURCE_STATE_COMMON;
	}
}

namespace GEngine
{
	Ref<Texture2DCombineSampler> D3D12GraphicsAPI::CreateTexture2DCombineSampler(const Ref<Texture2D>& texture, const Ref<Sampler>& sampler)
	{
		return CreateRef<D3D12Texture2DCombineSampler>(texture, sampler);
	}
	Ref<CubeMapCombineSampler> D3D12GraphicsAPI::CreateCubeMapCombineSampler(const Ref<CubeMap>& cubemap, const Ref<Sampler>& sampler)
	{
		return CreateRef<D3D12CubeMapCombineSampler>(cubemap, sampler);
	}
	Ref<CubeMap> D3D12GraphicsAPI::CreateCubeMap(uint32_t width, uint32_t height, bool generateMipmap, RenderImage2DFormat format)
	{
		return CreateRef<D3D12CubeMap>(width, height, generateMipmap, format);
	}
	Ref<CubeMap> D3D12GraphicsAPI::CreateCubeMap(const std::string& rightPath, const std::string& leftPath, const std::string& topPath, const std::string& buttomPath, const std::string& backPath, const std::string& frontPath, bool generateMipmap)
	{
		return CreateRef<D3D12CubeMap>(rightPath, leftPath, topPath, buttomPath, backPath, frontPath, generateMipmap);
	}
	Ref<Texture2DArray> D3D12GraphicsAPI::CreateTexture2DArray(uint32_t width, uint32_t height, uint32_t layers, RenderImage2DFormat format)
	{
		return CreateRef<D3D12Texture2DArray>(width, height, layers, format);
	}
	void D3D12GraphicsAPI::CopyTexture2DToArrayLayer(const Ref<CommandBuffer>& commandBuffer,
		const Ref<Texture2D>& source, const Ref<Texture2DArray>& destination, uint32_t layer)
	{
		auto command = std::dynamic_pointer_cast<D3D12CommandBuffer>(commandBuffer);
		auto nativeSource = std::dynamic_pointer_cast<D3D12Texture2D>(source);
		auto nativeDestination = std::dynamic_pointer_cast<D3D12Texture2DArray>(destination);
		if (!command || (command->GetType() != COMMAND_BUFFER_TYPE_GRAPHICS &&
			command->GetType() != COMMAND_BUFFER_TYPE_TRANSFER) || !nativeSource || !nativeDestination ||
			layer >= destination->GetArrayLayerCount() || source->GetWidth() != destination->GetWidth() ||
			source->GetHeight() != destination->GetHeight() || source->GetFormat() != destination->GetFormat())
			throw std::invalid_argument("D3D12 texture-array copy requires matching textures, a valid layer, and a graphics or transfer command buffer.");
		auto list = command->GetCommandList();
		D3D12_TEXTURE_COPY_LOCATION sourceLocation{};
		sourceLocation.pResource = nativeSource->GetResource().Get();
		sourceLocation.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
		sourceLocation.SubresourceIndex = 0;
		D3D12_TEXTURE_COPY_LOCATION destinationLocation{};
		destinationLocation.pResource = nativeDestination->GetResource();
		destinationLocation.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
		destinationLocation.SubresourceIndex = layer;
		list->CopyTextureRegion(&destinationLocation, 0, 0, 0, &sourceLocation, nullptr);
		command->Retain(source);
		command->Retain(destination);
		if (command->GetType() == COMMAND_BUFFER_TYPE_TRANSFER)
		{
			nativeSource->MarkCopyQueueDecay();
			nativeDestination->MarkCopyQueueDecay();
		}
	}
	Ref<Shader> D3D12GraphicsAPI::CreateShader(const std::string& path)
	{
		return CreateRef<D3D12Shader>(path);
	}
	Ref<Material> D3D12GraphicsAPI::CreateMaterial(const Ref<Shader>& shader, const std::string& name)
	{
		return CreateRef<D3D12Material>(shader, name);
	}
	Ref<GraphicsPipeline> D3D12GraphicsAPI::CreateGraphicsPipeline(const Ref<Material>& material, const Ref<VertexBuffer>& vertices)
	{
		return CreateRef<D3D12GraphicsPipeline>(material, vertices);
	}
	Ref<ComputePipeline> D3D12GraphicsAPI::CreateComputePipeline(const Ref<Material>& material)
	{
		return CreateRef<D3D12ComputePipeline>(material);
	}
	Ref<Sampler> D3D12GraphicsAPI::CreateSampler(const SamplerSpecification& specification)
	{
		return CreateRef<D3D12Sampler>(specification);
	}
	Ref<StorageBuffer> D3D12GraphicsAPI::CreateStorageBuffer(uint32_t size)
	{
		return CreateRef<D3D12StorageBuffer>(size);
	}
	RenderDevice::RenderTargetAliasPair D3D12GraphicsAPI::CreateRenderTargetAliasPair(
		const RenderPassSpecification& a,const RenderPassSpecification& b,uint32_t width,uint32_t height)
	{
		ValidateAliasedRenderTarget(a); ValidateAliasedRenderTarget(b);
		ValidateRenderTarget(a,width,height); ValidateRenderTarget(b,width,height);
		const auto device=D3D12Context::Get()->GetDevice();
		auto desc=CD3DX12_RESOURCE_DESC::Tex2D(DXGI_FORMAT_R8G8B8A8_UNORM,width,height,1,1);
		desc.Flags=D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
		const auto requirements=device->GetResourceAllocationInfo(0,1,&desc);
		if (!requirements.SizeInBytes || requirements.SizeInBytes==UINT64_MAX || !requirements.Alignment)
			throw std::runtime_error("Invalid target alias allocation requirements.");
		auto owner=CreateRef<D3D12TargetAliasAllocation>();
		D3D12_HEAP_DESC heap{};
		heap.SizeInBytes=requirements.SizeInBytes; heap.Alignment=requirements.Alignment;
		heap.Properties=CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
		heap.Flags=D3D12_HEAP_FLAG_ALLOW_ONLY_RT_DS_TEXTURES;
		D3D12_THROW_IF_FAILED(device->CreateHeap(&heap,IID_PPV_ARGS(&owner->Heap)));
		owner->Bytes=heap.SizeInBytes;
		return {CreateRef<D3D12FrameBuffer>(CreateRenderPass(a),width,height,owner),
			CreateRef<D3D12FrameBuffer>(CreateRenderPass(b),width,height,owner),owner->Bytes,owner->Bytes*2};
	}
	void D3D12GraphicsAPI::RecordRenderTargetAliasingBarrier(const Ref<CommandBuffer>& command,const Ref<FrameBuffer>& before,const Ref<FrameBuffer>& after)
	{
		const auto native=std::dynamic_pointer_cast<D3D12CommandBuffer>(command);
		const auto next=std::dynamic_pointer_cast<D3D12FrameBuffer>(after);
		const auto previous=std::dynamic_pointer_cast<D3D12FrameBuffer>(before);
		if (!native || native->GetType()!=COMMAND_BUFFER_TYPE_GRAPHICS || !next || !next->IsMemoryAliased() ||
			(before && (!previous || previous->GetAliasAllocation()!=next->GetAliasAllocation())))
			throw std::invalid_argument("Invalid D3D12 target alias activation.");
		next->ActivateAlias();
		native->Retain(after); if (before) native->Retain(before);
		auto barrier=CD3DX12_RESOURCE_BARRIER::Aliasing(previous ? previous->GetNativeRenderTarget(0) : nullptr,next->GetNativeRenderTarget(0));
		native->GetCommandList()->ResourceBarrier(1,&barrier);
	}
	RenderDevice::StorageBufferAliasPair D3D12GraphicsAPI::CreateStorageBufferAliasPair(uint32_t size)
	{
		if (!size || size%4) throw std::invalid_argument("D3D12 alias buffers require nonzero four-byte size.");
		const auto device=D3D12Context::Get()->GetDevice();
		const auto description=CD3DX12_RESOURCE_DESC::Buffer(size,D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
		const auto requirements=device->GetResourceAllocationInfo(0,1,&description);
		if (!requirements.SizeInBytes || requirements.SizeInBytes==UINT64_MAX || !requirements.Alignment)
			throw std::runtime_error("D3D12 alias-buffer allocation requirements are invalid.");
		auto owner=CreateRef<D3D12StorageAliasAllocation>();
		D3D12_HEAP_DESC heap{};
		heap.SizeInBytes=requirements.SizeInBytes;
		heap.Alignment=requirements.Alignment;
		heap.Properties=CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
		heap.Flags=D3D12_HEAP_FLAG_ALLOW_ONLY_BUFFERS;
		D3D12_THROW_IF_FAILED(device->CreateHeap(&heap,IID_PPV_ARGS(&owner->Heap)));
		owner->Bytes=heap.SizeInBytes;
		return {CreateRef<D3D12StorageBuffer>(size,owner),CreateRef<D3D12StorageBuffer>(size,owner),owner->Bytes,owner->Bytes*2};
	}
	void D3D12GraphicsAPI::RecordAliasingBarrier(const Ref<CommandBuffer>& command,const Ref<StorageBuffer>& before,const Ref<StorageBuffer>& after)
	{
		const auto native=std::dynamic_pointer_cast<D3D12CommandBuffer>(command);
		const auto next=std::dynamic_pointer_cast<D3D12StorageBuffer>(after);
		const auto previous=std::dynamic_pointer_cast<D3D12StorageBuffer>(before);
		if (!native || native->GetType()!=COMMAND_BUFFER_TYPE_GRAPHICS || !next || !next->IsMemoryAliased() ||
			(before && (!previous || previous->GetAliasAllocation()!=next->GetAliasAllocation())))
			throw std::invalid_argument("Invalid D3D12 alias activation or allocation owner.");
		native->Retain(after);
		if (before) native->Retain(before);
		auto barrier=CD3DX12_RESOURCE_BARRIER::Aliasing(previous ? previous->GetResource() : nullptr,next->GetResource());
		native->GetCommandList()->ResourceBarrier(1,&barrier);
		next->ActivateAlias(native->GetCommandList().Get());
	}
	Ref<StorageImage2D> D3D12GraphicsAPI::CreateStorageImage2D(uint32_t width, uint32_t height, ComputeImage2DFormat format)
	{
		return CreateRef<D3D12StorageImage2D>(width, height, format);
	}
    D3D12GraphicsAPI::D3D12GraphicsAPI()
    {
        s_API = GRAPHICS_API_DIRECT3DX12;
    }
    D3D12GraphicsAPI::~D3D12GraphicsAPI()
    {
    }
    Ref<CommandBuffer> D3D12GraphicsAPI::GetGraphicsCommandBuffer()
    {
        return D3D12Context::Get()->GetCommandBuffer(COMMAND_BUFFER_TYPE_GRAPHICS);
    }
    Ref<CommandBuffer> D3D12GraphicsAPI::GetComputeCommandBuffer()
    {
        return D3D12Context::Get()->GetCommandBuffer(COMMAND_BUFFER_TYPE_COMPUTE);
    }
	Ref<CommandBuffer> D3D12GraphicsAPI::GetTransferCommandBuffer()
	{
		return D3D12Context::Get()->GetCommandBuffer(COMMAND_BUFFER_TYPE_TRANSFER);
	}
    std::vector<std::string> D3D12GraphicsAPI::GetExtensions()
    {
		// incomplete, need to check for features and extensions
        std::vector<std::string> exts;
        D3D12_FEATURE_DATA_D3D12_OPTIONS opts{};
		D3D12Context::Get()->GetDevice()->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS, &opts, sizeof(opts));

        // base features
        exts.emplace_back("D3D12_BASE");
        exts.emplace_back("TEXTURE_2D_ARRAY");
        exts.emplace_back("TEXTURE_3D");
        exts.emplace_back("COMPUTE_SHADER");
        exts.emplace_back("ROOT_SIGNATURE");
        exts.emplace_back("CONSTANT_BUFFER_DYNAMIC_OFFSET");

        if(opts.TypedUAVLoadAdditionalFormats)
			exts.emplace_back("TYPED_UAV_LOAD_ADDITIONAL_FORMATS");
        return exts;
    }
    GraphicsCapabilities D3D12GraphicsAPI::GetCapabilities() const
    {
        GraphicsCapabilities capabilities;
        const auto device = D3D12Context::Get()->GetDevice();

        const D3D_FEATURE_LEVEL requestedFeatureLevels[] =
        {
            D3D_FEATURE_LEVEL_11_0,
            D3D_FEATURE_LEVEL_11_1,
            D3D_FEATURE_LEVEL_12_0,
            D3D_FEATURE_LEVEL_12_1,
            D3D_FEATURE_LEVEL_12_2
        };
        D3D12_FEATURE_DATA_FEATURE_LEVELS featureLevels{};
        featureLevels.NumFeatureLevels = _countof(requestedFeatureLevels);
        featureLevels.pFeatureLevelsRequested = requestedFeatureLevels;
        const bool featureLevelQueried = SUCCEEDED(device->CheckFeatureSupport(
            D3D12_FEATURE_FEATURE_LEVELS, &featureLevels, sizeof(featureLevels)));

        D3D12_FEATURE_DATA_D3D12_OPTIONS options{};
        const bool optionsQueried = SUCCEEDED(device->CheckFeatureSupport(
            D3D12_FEATURE_D3D12_OPTIONS, &options, sizeof(options)));

        D3D12_FEATURE_DATA_ROOT_SIGNATURE rootSignature{};
        rootSignature.HighestVersion = D3D_ROOT_SIGNATURE_VERSION_1_2;
        const bool rootSignatureQueried = SUCCEEDED(device->CheckFeatureSupport(
            D3D12_FEATURE_ROOT_SIGNATURE, &rootSignature, sizeof(rootSignature)));

        D3D12_FEATURE_DATA_SHADER_MODEL shaderModel{};
        shaderModel.HighestShaderModel = D3D_SHADER_MODEL_6_7;
        const bool shaderModelQueried = SUCCEEDED(device->CheckFeatureSupport(
            D3D12_FEATURE_SHADER_MODEL, &shaderModel, sizeof(shaderModel)));

        D3D12_FEATURE_DATA_FORMAT_SUPPORT colorFormatSupport{};
        colorFormatSupport.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        const bool colorFormatQueried = SUCCEEDED(device->CheckFeatureSupport(
            D3D12_FEATURE_FORMAT_SUPPORT, &colorFormatSupport, sizeof(colorFormatSupport)));

        D3D12_FEATURE_DATA_FORMAT_SUPPORT storageImageFormatSupport{};
        storageImageFormatSupport.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
        const bool storageImageFormatQueried = SUCCEEDED(device->CheckFeatureSupport(
            D3D12_FEATURE_FORMAT_SUPPORT, &storageImageFormatSupport, sizeof(storageImageFormatSupport)));

        const bool supportsColorTexture = colorFormatQueried &&
            (colorFormatSupport.Support1 & D3D12_FORMAT_SUPPORT1_TEXTURE2D) != 0 &&
            (colorFormatSupport.Support1 & D3D12_FORMAT_SUPPORT1_SHADER_SAMPLE) != 0;
        const bool supportsRenderTarget = colorFormatQueried &&
            (colorFormatSupport.Support1 & D3D12_FORMAT_SUPPORT1_RENDER_TARGET) != 0;
        const bool supportsCubeTexture = colorFormatQueried &&
            (colorFormatSupport.Support1 & D3D12_FORMAT_SUPPORT1_TEXTURECUBE) != 0;
        const bool supportsStorageImage = storageImageFormatQueried &&
            (storageImageFormatSupport.Support1 & D3D12_FORMAT_SUPPORT1_TYPED_UNORDERED_ACCESS_VIEW) != 0 &&
            (storageImageFormatSupport.Support2 & D3D12_FORMAT_SUPPORT2_UAV_TYPED_LOAD) != 0 &&
            (storageImageFormatSupport.Support2 & D3D12_FORMAT_SUPPORT2_UAV_TYPED_STORE) != 0;

        capabilities.Backend = "D3D12";
        capabilities.Version = FeatureLevelToString(featureLevels.MaxSupportedFeatureLevel);
        capabilities.QuerySources = {
            "D3D12_FEATURE_FEATURE_LEVELS=" + capabilities.Version,
            "D3D12_FEATURE_D3D12_OPTIONS=" + std::to_string(optionsQueried),
            "D3D12_FEATURE_ROOT_SIGNATURE=" + std::to_string(rootSignatureQueried),
            "D3D12_FEATURE_SHADER_MODEL=" + ShaderModelToString(shaderModel.HighestShaderModel),
            "DXGI_FORMAT_R8G8B8A8_UNORM TEXTURE2D/SHADER_SAMPLE=" + std::to_string(supportsColorTexture),
            "DXGI_FORMAT_R8G8B8A8_UNORM RENDER_TARGET=" + std::to_string(supportsRenderTarget),
            "DXGI_FORMAT_R32G32B32A32_FLOAT UAV typed load/store=" + std::to_string(supportsStorageImage)
        };

        const bool featureLevelSupported = featureLevelQueried &&
            featureLevels.MaxSupportedFeatureLevel >= D3D_FEATURE_LEVEL_11_0;
        const bool shaderModelSupported = shaderModelQueried &&
            shaderModel.HighestShaderModel >= D3D_SHADER_MODEL_5_1;
        const bool rootSignatureSupported = rootSignatureQueried &&
            rootSignature.HighestVersion >= D3D_ROOT_SIGNATURE_VERSION_1_0;

        capabilities.RenderPass = featureLevelSupported && supportsRenderTarget;
        capabilities.FrameBuffer = featureLevelSupported && supportsRenderTarget;
        capabilities.Texture2D = featureLevelSupported && supportsColorTexture;
        capabilities.Texture2DArray = capabilities.Texture2D;
        capabilities.CubeMap = featureLevelSupported && supportsCubeTexture;
        capabilities.Sampler = supportsColorTexture;
        capabilities.UniformBuffer = rootSignatureSupported;
        capabilities.StorageBuffer = rootSignatureSupported;
        capabilities.StorageBufferMemoryAliasing=featureLevelSupported && rootSignatureSupported;
		capabilities.RenderTargetMemoryAliasing=featureLevelSupported && rootSignatureSupported;
		capabilities.QuerySources.push_back("RenderTargetMemoryAliasing=D3D12 RGBA8 placed texture pair in one RT heap.");
        capabilities.QuerySources.push_back("StorageBufferMemoryAliasing=D3D12 placed buffer pair in one heap.");
        capabilities.StorageImage = supportsStorageImage;
        capabilities.Compute = featureLevelSupported && shaderModelSupported;
        capabilities.Subpasses = false;
        capabilities.MaxColorAttachments = D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT;
        capabilities.QuerySources.push_back("MaxColorAttachments=D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT=" +
            std::to_string(capabilities.MaxColorAttachments));
        capabilities.IndependentSubresourceScheduling = supportsColorTexture;
        capabilities.QuerySources.push_back(
            "IndependentSubresourceScheduling=per-mip/per-layer D3D12 resource barriers");
        return capabilities;
    }
	RenderTargetFormatCapabilities D3D12GraphicsAPI::QueryRenderTargetFormat(FrameBufferTextureFormat format) const
	{
		RenderTargetFormatCapabilities result;
		if (format < FRAME_BUFFER_TEXTURE_FORMAT_RGBA8 || format > FRAME_BUFFER_TEXTURE_FORMAT_RGBA16F) return result;
		const auto native = Utils::FrameBufferTextureFormatToDXGIFormat(format);
		const auto device = D3D12Context::Get()->GetDevice();
		D3D12_FEATURE_DATA_FORMAT_SUPPORT support{};
		support.Format = native;
		if (FAILED(device->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &support, sizeof(support))) ||
			!(support.Support1 & D3D12_FORMAT_SUPPORT1_TEXTURE2D)) return result;
		result.ColorAttachment = (support.Support1 & D3D12_FORMAT_SUPPORT1_RENDER_TARGET) != 0;
		result.DepthStencilAttachment = (support.Support1 & D3D12_FORMAT_SUPPORT1_DEPTH_STENCIL) != 0;
		result.Sampled = (support.Support1 & D3D12_FORMAT_SUPPORT1_SHADER_LOAD) != 0;
		result.ColorResolve = (support.Support1 & D3D12_FORMAT_SUPPORT1_MULTISAMPLE_RESOLVE) != 0;
		result.MultisampleLoad = true;
		if (result.DepthStencilAttachment)
		{
			D3D12_FEATURE_DATA_D3D12_OPTIONS2 options{};
			result.DepthResolve = SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS2, &options, sizeof(options))) &&
				options.ProgrammableSamplePositionsTier >= D3D12_PROGRAMMABLE_SAMPLE_POSITIONS_TIER_1;
			if (result.DepthResolve) result.DepthResolveModes = static_cast<uint32_t>(DepthResolveMode::BackendDefault) |
				static_cast<uint32_t>(DepthResolveMode::Minimum) | static_cast<uint32_t>(DepthResolveMode::Maximum);
			D3D12_FEATURE_DATA_FORMAT_SUPPORT sampled{};
			sampled.Format = format == FRAME_BUFFER_TEXTURE_FORMAT_DEPTH ? DXGI_FORMAT_R32_FLOAT : DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
			result.Sampled = SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &sampled, sizeof(sampled))) &&
				(sampled.Support1 & D3D12_FORMAT_SUPPORT1_SHADER_LOAD);
		}
		for (uint32_t samples = 1; samples <= 32; samples *= 2)
		{
			D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS quality{};
			quality.Format = native;
			quality.SampleCount = samples;
			if (SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS, &quality, sizeof(quality))) &&
				quality.NumQualityLevels) result.SampleCounts |= samples;
		}
		result.MaxWidth = result.MaxHeight = D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION;
		if (result.DepthStencilAttachment && !result.DepthResolve) result.SampleCounts &= 1;
		return result;
	}

    Ref<RenderPass> D3D12GraphicsAPI::CreateRenderPass(const RenderPassSpecification& spec)
    {
        ValidateRenderTarget(spec, 1, 1);
        if (!spec.Subpasses.empty() || spec.RenderTargets.size() > GetCapabilities().MaxColorAttachments)
            throw std::invalid_argument("Unsupported D3D12 subpasses or color attachment count.");
        return CreateRef<D3D12RenderPass>(spec);
    }
    Ref<FrameBuffer> D3D12GraphicsAPI::CreateFrameBuffer(const Ref<RenderPass>& renderPass, uint32_t width, uint32_t height)
    {
        if (!renderPass) throw std::invalid_argument("A render pass is required.");
        ValidateRenderTarget(renderPass->GetSpecification(), width, height);
        return CreateRef<D3D12FrameBuffer>(renderPass, width, height);
    }
    Ref<FrameBuffer> D3D12GraphicsAPI::ResizeFrameBuffer(const Ref<FrameBuffer>& buffer, uint32_t width, uint32_t height)
    {
		if (buffer && buffer->IsMemoryAliased()) throw std::invalid_argument("Reset and redeclare alias targets to resize.");
        if (!buffer) throw std::invalid_argument("A framebuffer is required.");
        return CreateFrameBuffer(buffer->GetRenderPass(), width, height);
    }
    Ref<Texture2D> D3D12GraphicsAPI::CreateTexture2D(uint32_t width, uint32_t height, RenderImage2DFormat format)
    {
        return CreateRef<D3D12Texture2D>(width, height, format);
    }
    Ref<Texture2D> D3D12GraphicsAPI::CreateTexture2D(uint32_t width, uint32_t height, RenderImage2DFormat format, uint32_t mipLevelCount)
    {
        return CreateRef<D3D12Texture2D>(width, height, format, mipLevelCount);
    }
    Ref<Texture2D> D3D12GraphicsAPI::CreateTexture2D(const std::string& path)
    {
        return CreateRef<D3D12Texture2D>(path);
    }
    Ref<Texture2D> D3D12GraphicsAPI::CreateTexture2D(uint32_t width, uint32_t height, void* data, uint32_t size, RenderImage2DFormat format)
    {
        return CreateRef<D3D12Texture2D>(width, height, data, size, format);
    }
    Ref<UniformBuffer> D3D12GraphicsAPI::CreateUniformBuffer(uint32_t size, uint32_t count, bool autoSetDataDynamic)
    {
        return CreateRef<D3D12UniformBuffer>(size, count, autoSetDataDynamic);
    }
    Ref<VertexBuffer> D3D12GraphicsAPI::CreateVertexBuffer(uint32_t size, uint32_t sizeInstance, VertexTopology type)
    {
        return CreateRef<D3D12VertexBuffer>(size, sizeInstance, type);
    }
    Ref<VertexBuffer> D3D12GraphicsAPI::CreateVertexBuffer(const void* vertices, uint32_t size, uint32_t sizeInstance, VertexTopology type)
    {
        return CreateRef<D3D12VertexBuffer>(vertices, size, sizeInstance, type);
    }
    Ref<IndexBuffer> D3D12GraphicsAPI::CreateIndexBuffer(const uint32_t* indices, uint32_t count)
    {
        return CreateRef<D3D12IndexBuffer>(indices, count);
    }
    uint32_t D3D12GraphicsAPI::GetMaxTexture2DSize()
    {
        // Direct3D12 doesn't expose a single query like Vulkan; use the common required constant.
        // D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION is the required maximum 2D texture dimension.
        // Use a conservative literal fallback if the constant is unavailable.
#ifdef D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION
		return static_cast<uint32_t>(D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION);
#else
        return 16384u;
#endif
    }
    uint32_t D3D12GraphicsAPI::GetMaxCombinedTextureCount()
    {
        // Use common shader register count as a conservative estimate.
#ifdef D3D12_COMMONSHADER_INPUT_RESOURCE_REGISTER_COUNT
		return static_cast<uint32_t>(D3D12_COMMONSHADER_INPUT_RESOURCE_REGISTER_COUNT);
#else
        return 128u;
#endif
    }
    uint32_t D3D12GraphicsAPI::GetMaxPerStageTextureCount()
    {
#ifdef D3D12_COMMONSHADER_INPUT_RESOURCE_REGISTER_COUNT
		return static_cast<uint32_t>(D3D12_COMMONSHADER_INPUT_RESOURCE_REGISTER_COUNT);
#else
		return 128u;
#endif
    }
    uint32_t D3D12GraphicsAPI::GetMaxTextureArrayLayers()
    {
#ifdef D3D12_REQ_TEXTURE2D_ARRAY_AXIS_DIMENSION
		return static_cast<uint32_t>(D3D12_REQ_TEXTURE2D_ARRAY_AXIS_DIMENSION);
#else
		return 2048u;
#endif
    }
    uint32_t D3D12GraphicsAPI::GetMinUniformBufferOffsetAlignment()
    {
        // CBV alignment is 256 bytes on D3D12.
#ifdef D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT
		return static_cast<uint32_t>(D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT);
#else
		return 256u;
#endif
    }
    uint32_t D3D12GraphicsAPI::GetMaxUniformBufferSize()
    {
        // Use the constant-buffer element count if available (elements are 16 bytes each).
#ifdef D3D12_REQ_CONSTANT_BUFFER_ELEMENT_COUNT
        return static_cast<uint32_t>(D3D12_REQ_CONSTANT_BUFFER_ELEMENT_COUNT) * 16u;
#else
		return 65536u; // 64KB
#endif
    }
    Vector3 D3D12GraphicsAPI::GetMaxComputeWorkGroupCount()
    {
        // Conservative common values: large dispatch counts per dimension.
        return Vector3(65535, 65535, 65535);
    }
    Vector3 D3D12GraphicsAPI::GetMaxComputeWorkGroupSize()
    {
        // Conservative per-dimension thread group size limits.
        // Many HLSL implementations allow up to 1024 threads per group (e.g., 1024x1x1),
        // but to be conservative across hardware choose typical limits.
        return Vector3(1024, 1024, 64);
    }
    uint32_t D3D12GraphicsAPI::GetMaxComputeWorkGroupInvocations()
    {
        // Conservative typical maximum threads per group.
        return 1024u;
    }
    void D3D12GraphicsAPI::SetCommandsBarrier(Ref<CommandBuffer>& first, Ref<CommandBuffer>& second)
    {
		GE_CORE_ASSERT(first && second, "Command barriers require two command buffers.");
		// Submissions to the same D3D12 queue are already ordered.  Adding a queue
		// wait here can deadlock if callers submit the two buffers in reverse order.
		if (first->GetType() == second->GetType())
			return;

		auto firstD3D = std::dynamic_pointer_cast<D3D12CommandBuffer>(first);
		auto secondD3D = std::dynamic_pointer_cast<D3D12CommandBuffer>(second);
		GE_CORE_ASSERT(firstD3D && secondD3D, "D3D12 barriers require D3D12 command buffers.");
		secondD3D->AddWaitFence(firstD3D->NextCompletion());
    }

	void D3D12GraphicsAPI::SubmitCommandBuffer(const Ref<CommandBuffer>& commandBuffer)
	{
		auto d3dCommandBuffer = std::dynamic_pointer_cast<D3D12CommandBuffer>(commandBuffer);
		GE_CORE_ASSERT(d3dCommandBuffer, "D3D12 submission requires a D3D12 command buffer.");

		Microsoft::WRL::ComPtr<ID3D12CommandQueue> queue;
		switch (d3dCommandBuffer->GetType())
		{
		case COMMAND_BUFFER_TYPE_GRAPHICS: queue = D3D12Context::Get()->GetGraphicsQueue(); break;
		case COMMAND_BUFFER_TYPE_COMPUTE: queue = D3D12Context::Get()->GetComputeQueue(); break;
		case COMMAND_BUFFER_TYPE_TRANSFER: queue = D3D12Context::Get()->GetTransferQueue(); break;
		default: GE_CORE_ASSERT(false, "D3D12 command buffer type is invalid."); return;
		}

		const uint64_t submission = D3D12Context::Get()->BeginTrackedSubmission(d3dCommandBuffer->GetType());
		for (const auto& wait : d3dCommandBuffer->GetWaitFences())
			D3D12_THROW_IF_FAILED(queue->Wait(wait.first.Get(), wait.second));
		auto commandList = d3dCommandBuffer->GetCommandList();
		d3dCommandBuffer->WaitForResourceUses(queue.Get());
		queue->ExecuteCommandLists(1, CommandListCast(commandList.GetAddressOf()));
		d3dCommandBuffer->MarkSubmitted(queue.Get());
		for (const auto& signal : d3dCommandBuffer->GetSignalFences())
			D3D12_THROW_IF_FAILED(queue->Signal(signal.first.Get(), signal.second));
		D3D12Context::Get()->EndTrackedSubmission(d3dCommandBuffer->GetType(), submission);
		d3dCommandBuffer->ClearWaitFences();
		d3dCommandBuffer->ClearSignalFences();
	}

	void D3D12GraphicsAPI::WaitForIdle()
	{
		D3D12Context::Get()->WaitForFence(COMMAND_BUFFER_TYPE_GRAPHICS);
		D3D12Context::Get()->WaitForFence(COMMAND_BUFFER_TYPE_COMPUTE);
		D3D12Context::Get()->WaitForFence(COMMAND_BUFFER_TYPE_TRANSFER);
		D3D12Context::Get()->WaitForTrackedSubmissions();
	}
	std::function<bool()> D3D12GraphicsAPI::CaptureSubmittedWork()
	{
		auto* context=D3D12Context::Get();
		const auto serial=context->m_LastSubmission;
		return [context, serial]() { context->CollectDeferredReleases(); return context->m_CompletedSubmission>=serial; };
	}
	RenderDevice::LifetimeDiagnostics D3D12GraphicsAPI::PollLifetimeDiagnostics()
	{
		auto* context = D3D12Context::Get();
		context->CollectDeferredReleases();
		LifetimeDiagnostics result;
		result.SubmissionSerialsAvailable = true;
		result.SubmittedSerial = context->m_LastSubmission;
		result.CompletedSerial = context->m_CompletedSubmission;
		result.PendingSubmissions = context->m_PendingSubmissions.size();
		result.PendingRetirements = context->m_DeferredReleases.size();
		result.TrackingFenceObjects = context->m_TrackedFences.size();
		return result;
	}

	void D3D12GraphicsAPI::TransitionResource(const Ref<CommandBuffer>& commandBuffer, const Ref<GraphicsResource>& resource,
		GraphicsResourceState before, GraphicsResourceState after)
	{
		const auto nativeResource = GetNativeResource(resource);
		if (!resource || nativeResource == nullptr)
			return;

		auto d3dCommandBuffer = std::dynamic_pointer_cast<D3D12CommandBuffer>(commandBuffer);
		GE_CORE_ASSERT(d3dCommandBuffer, "D3D12 resource transitions require a D3D12 command buffer.");
		d3dCommandBuffer->Retain(resource);
		d3dCommandBuffer->TrackStorageResource(resource);
		if (before == after)
		{
			if (before == GraphicsResourceState::ShaderWrite)
			{
				auto barrier = CD3DX12_RESOURCE_BARRIER::UAV(static_cast<ID3D12Resource*>(nativeResource));
				d3dCommandBuffer->GetCommandList()->ResourceBarrier(1, &barrier);
			}
			return;
		}
		if (auto texture = std::dynamic_pointer_cast<D3D12Texture2D>(resource))
		{
			texture->TransitionResourceState(d3dCommandBuffer->GetCommandList(), ToD3D12ResourceState(after));
			return;
		}
		auto nativeBefore=ToD3D12ResourceState(before);
		const auto nativeAfter=ToD3D12ResourceState(after);
		// Undefined describes graph contents, not the native factory's initial state.
		if (before==GraphicsResourceState::Undefined &&
			(std::dynamic_pointer_cast<D3D12StorageBuffer>(resource) || std::dynamic_pointer_cast<D3D12StorageImage2D>(resource)))
			nativeBefore=D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
		if (nativeBefore==nativeAfter)
		{
			if (nativeAfter==D3D12_RESOURCE_STATE_UNORDERED_ACCESS)
			{
				auto dependency=CD3DX12_RESOURCE_BARRIER::UAV(static_cast<ID3D12Resource*>(nativeResource));
				d3dCommandBuffer->GetCommandList()->ResourceBarrier(1,&dependency);
			}
			return;
		}
		auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(static_cast<ID3D12Resource*>(nativeResource),nativeBefore,nativeAfter);
		d3dCommandBuffer->GetCommandList()->ResourceBarrier(1, &barrier);
	}

	void D3D12GraphicsAPI::TransitionResource(const Ref<CommandBuffer>& commandBuffer,
		const Ref<GraphicsResource>& resource, const GraphicsResourceUsage& before,
		const GraphicsResourceUsage& after, const GraphicsSubresourceRange& range)
	{
		if (!resource) return;
		ValidateSubresourceRange(resource, range);
		auto d3dCommandBuffer = std::dynamic_pointer_cast<D3D12CommandBuffer>(commandBuffer);
		GE_CORE_ASSERT(d3dCommandBuffer, "D3D12 resource transitions require a D3D12 command buffer.");
		d3dCommandBuffer->Retain(resource);
		d3dCommandBuffer->TrackStorageResource(resource);
		if (before.State == after.State && before.State == GraphicsResourceState::ShaderWrite)
		{
			auto barrier = CD3DX12_RESOURCE_BARRIER::UAV(static_cast<ID3D12Resource*>(GetNativeResource(resource)));
			d3dCommandBuffer->GetCommandList()->ResourceBarrier(1, &barrier);
			return;
		}
		if (auto texture = std::dynamic_pointer_cast<D3D12Texture2D>(resource))
		{
			texture->TransitionResourceState(d3dCommandBuffer->GetCommandList(),
				ToD3D12ResourceState(after.State, after.Stage), range);
			return;
		}
		if (auto textureArray = std::dynamic_pointer_cast<D3D12Texture2DArray>(resource))
		{
			textureArray->TransitionResourceState(d3dCommandBuffer->GetCommandList(),
				ToD3D12ResourceState(after.State, after.Stage), range);
			return;
		}
		TransitionResource(commandBuffer, resource, before.State, after.State);
	}
	void D3D12GraphicsAPI::PrepareTransferResource(const Ref<CommandBuffer>& commandBuffer,
		const Ref<GraphicsResource>& resource, const GraphicsResourceUsage& before,
		const GraphicsResourceUsage& after, const GraphicsSubresourceRange& range)
	{
		if (!commandBuffer || commandBuffer->GetType() != COMMAND_BUFFER_TYPE_GRAPHICS)
			throw std::invalid_argument("D3D12 transfer preparation requires a graphics command buffer.");
		if (after.State != GraphicsResourceState::CopySource &&
			after.State != GraphicsResourceState::CopyDestination)
			throw std::invalid_argument("D3D12 transfer preparation requires a copy state.");
		if (!std::dynamic_pointer_cast<D3D12Texture2D>(resource) &&
			!std::dynamic_pointer_cast<D3D12Texture2DArray>(resource))
			throw std::invalid_argument("D3D12 transfer copy currently supports 2D textures and texture arrays.");
		// COPY command lists require a COMMON handoff from DIRECT. The copy
		// operation implicitly promotes and then decays this resource.
		auto common = after;
		common.State = GraphicsResourceState::Undefined;
		TransitionResource(commandBuffer, resource, before, common, range);
	}

	void D3D12GraphicsAPI::ValidateSubresourceRange(const Ref<GraphicsResource>& resource,
		const GraphicsSubresourceRange& range) const
	{
		if (!resource) throw std::invalid_argument("D3D12 subresource validation requires a resource.");
		const auto metadata = resource->GetSubresourceMetadata();
		if (metadata.MipLevelCount == 0 || metadata.ArrayLayerCount == 0)
		{
			if (!range.IsWholeResource()) throw std::invalid_argument("D3D12 buffers do not support subresource ranges.");
			return;
		}
		const auto mipCount = metadata.MipLevelCount;
		const auto layerCount = metadata.ArrayLayerCount;
		const auto selectedMips = range.MipLevelCount == GraphicsSubresourceRange::All
			? (range.BaseMipLevel < mipCount ? mipCount - range.BaseMipLevel : 0) : range.MipLevelCount;
		const auto selectedLayers = range.ArrayLayerCount == GraphicsSubresourceRange::All
			? (range.BaseArrayLayer < layerCount ? layerCount - range.BaseArrayLayer : 0) : range.ArrayLayerCount;
		if (range.BaseMipLevel >= mipCount || range.BaseArrayLayer >= layerCount || selectedMips == 0 || selectedLayers == 0 ||
			selectedMips > mipCount - range.BaseMipLevel || selectedLayers > layerCount - range.BaseArrayLayer)
			throw std::invalid_argument("D3D12 subresource range is empty or out of bounds.");
		if (range.IsWholeResource(mipCount, layerCount)) return;
		if (!std::dynamic_pointer_cast<D3D12Texture2D>(resource) &&
			!std::dynamic_pointer_cast<D3D12Texture2DArray>(resource))
			throw std::invalid_argument("This D3D12 resource type does not support subresource ranges.");
		if (std::dynamic_pointer_cast<D3D12Texture2D>(resource) &&
			(range.BaseArrayLayer != 0 || selectedLayers != 1))
			throw std::invalid_argument("D3D12 2D textures only support array layer zero.");
	}
}
