#include "GEpch.h"
#include "Platform/OpenGL/OpenGLTexture2DCombineSampler.h"
#include "Platform/OpenGL/OpenGLCubeMapCombineSampler.h"
#include "Platform/OpenGL/OpenGLCubeMap.h"
#include "Platform/OpenGL/OpenGLTexture2DArray.h"
#include "Platform/OpenGL/OpenGLShader.h"
#include "Platform/OpenGL/OpenGLMaterial.h"
#include "Platform/OpenGL/OpenGLGraphicsPipeline.h"
#include "Platform/OpenGL/OpenGLComputePipeline.h"
#include "Platform/OpenGL/OpenGLSampler.h"
#include "Platform/OpenGL/OpenGLStorageBuffer.h"
#include "Platform/OpenGL/OpenGLStorageImage2D.h"
#include "Platform/OpenGL/OpenGLGraphicsAPI.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "Platform/OpenGL/OpenGLUtils.h"
#include "Platform/OpenGL/OpenGLCommandBuffer.h"
#include "Platform/OpenGL/OpenGLContext.h"
#include "Platform/OpenGL/OpenGLRenderPass.h"
#include "Platform/OpenGL/OpenGLFrameBuffer.h"
#include "Platform/OpenGL/OpenGLTexture2D.h"
#include "Platform/OpenGL/OpenGLUniformBuffer.h"
#include "Platform/OpenGL/OpenGLVertexBuffer.h"
#include <unordered_set>

namespace
{
	GLbitfield OpenGLBarrierForState(GEngine::GraphicsResourceState state)
	{
		switch (state)
		{
		case GEngine::GraphicsResourceState::ShaderRead:
			return GL_TEXTURE_FETCH_BARRIER_BIT | GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_SHADER_STORAGE_BARRIER_BIT;
		case GEngine::GraphicsResourceState::ShaderWrite:
			return GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_SHADER_STORAGE_BARRIER_BIT;
		case GEngine::GraphicsResourceState::RenderTarget:
		case GEngine::GraphicsResourceState::Present:
			return GL_FRAMEBUFFER_BARRIER_BIT;
		case GEngine::GraphicsResourceState::CopySource:
		case GEngine::GraphicsResourceState::CopyDestination:
			return GL_TEXTURE_UPDATE_BARRIER_BIT | GL_BUFFER_UPDATE_BARRIER_BIT;
		case GEngine::GraphicsResourceState::DepthWrite:
		case GEngine::GraphicsResourceState::Undefined:
			break;
		}
		return 0;
	}
}

namespace GEngine
{
	Ref<Texture2DCombineSampler> OpenGLGraphicsAPI::CreateTexture2DCombineSampler(const Ref<Texture2D>& texture, const Ref<Sampler>& sampler)
	{
		return CreateRef<OpenGLTexture2DCombineSampler>(texture, sampler);
	}
	Ref<CubeMapCombineSampler> OpenGLGraphicsAPI::CreateCubeMapCombineSampler(const Ref<CubeMap>& cubemap, const Ref<Sampler>& sampler)
	{
		return CreateRef<OpenGLCubeMapCombineSampler>(cubemap, sampler);
	}
	Ref<CubeMap> OpenGLGraphicsAPI::CreateCubeMap(uint32_t width, uint32_t height, bool generateMipmap, RenderImage2DFormat format)
	{
		return CreateRef<OpenGLCubeMap>(width, height, generateMipmap, format);
	}
	Ref<CubeMap> OpenGLGraphicsAPI::CreateCubeMap(const std::string& rightPath, const std::string& leftPath, const std::string& topPath, const std::string& buttomPath, const std::string& backPath, const std::string& frontPath, bool generateMipmap)
	{
		return CreateRef<OpenGLCubeMap>(rightPath, leftPath, topPath, buttomPath, backPath, frontPath, generateMipmap);
	}
	Ref<Texture2DArray> OpenGLGraphicsAPI::CreateTexture2DArray(uint32_t width, uint32_t height, uint32_t layers, RenderImage2DFormat format)
	{
		return CreateRef<OpenGLTexture2DArray>(width, height, layers, format);
	}
	void OpenGLGraphicsAPI::CopyTexture2DToArrayLayer(const Ref<CommandBuffer>& commandBuffer,
		const Ref<Texture2D>& source, const Ref<Texture2DArray>& destination, uint32_t layer)
	{
		auto command = std::dynamic_pointer_cast<OpenGLCommandBuffer>(commandBuffer);
		auto nativeSource = std::dynamic_pointer_cast<OpenGLTexture2D>(source);
		auto nativeDestination = std::dynamic_pointer_cast<OpenGLTexture2DArray>(destination);
		if (!command || command->GetType() != COMMAND_BUFFER_TYPE_GRAPHICS || !nativeSource || !nativeDestination ||
			layer >= destination->GetArrayLayerCount() || source->GetWidth() != destination->GetWidth() ||
			source->GetHeight() != destination->GetHeight() || source->GetFormat() != destination->GetFormat())
			throw std::invalid_argument("OpenGL texture-array copy requires matching textures, a valid layer, and a graphics command buffer.");
		if (!glCopyImageSubData) throw std::runtime_error("OpenGL image copy is unavailable.");
		glCopyImageSubData(nativeSource->GetOpenGLID(), GL_TEXTURE_2D, 0, 0, 0, 0,
			nativeDestination->GetOpenGLID(), GL_TEXTURE_2D_ARRAY, 0, 0, 0, layer,
			source->GetWidth(), source->GetHeight(), 1);
	}
	Ref<Shader> OpenGLGraphicsAPI::CreateShader(const std::string& path)
	{
		return CreateRef<OpenGLShader>(path);
	}
	Ref<Material> OpenGLGraphicsAPI::CreateMaterial(const Ref<Shader>& shader, const std::string& name)
	{
		return CreateRef<OpenGLMaterial>(shader, name);
	}
	Ref<GraphicsPipeline> OpenGLGraphicsAPI::CreateGraphicsPipeline(const Ref<Material>& material, const Ref<VertexBuffer>& vertices)
	{
		return CreateRef<OpenGLGraphicsPipeline>(material, vertices);
	}
	Ref<ComputePipeline> OpenGLGraphicsAPI::CreateComputePipeline(const Ref<Material>& material)
	{
		return CreateRef<OpenGLComputePipeline>(material);
	}
	Ref<Sampler> OpenGLGraphicsAPI::CreateSampler(const SamplerSpecification& specification)
	{
		return CreateRef<OpenGLSampler>(specification);
	}
	Ref<StorageBuffer> OpenGLGraphicsAPI::CreateStorageBuffer(uint32_t size)
	{
		return CreateRef<OpenGLStorageBuffer>(size);
	}
	Ref<StorageImage2D> OpenGLGraphicsAPI::CreateStorageImage2D(uint32_t width, uint32_t height, ComputeImage2DFormat format)
	{
		return CreateRef<OpenGLStorageImage2D>(width, height, format);
	}
	OpenGLGraphicsAPI::OpenGLGraphicsAPI()
	{
		s_API = GRAPHICS_API_OPENGL;
	}
	OpenGLGraphicsAPI::~OpenGLGraphicsAPI()
	{
	}

	void OpenGLGraphicsAPI::Initialize()
	{
#ifdef GE_DEBUG
		glEnable(GL_DEBUG_OUTPUT);
		glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
		glDebugMessageCallback([](GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void* userParam)
			{
				switch (severity)
				{
				case GL_DEBUG_SEVERITY_HIGH:
					GE_CORE_CRITICAL(message);
					break;
				case GL_DEBUG_SEVERITY_MEDIUM:
					GE_CORE_ERROR(message);
					break;
				case GL_DEBUG_SEVERITY_LOW:
					GE_CORE_WARN(message);
					break;
				case GL_DEBUG_SEVERITY_NOTIFICATION:
					GE_CORE_TRACE(message);
					break;
				}
			}, nullptr);

		glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE);
#endif
		glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_CULL_FACE);
		glEnable(GL_MULTISAMPLE);
	}

	void OpenGLGraphicsAPI::WaitForIdle()
	{
		glFinish();
	}
	std::function<bool()> OpenGLGraphicsAPI::CaptureSubmittedWork()
	{
		const auto fence = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
		if (!fence) throw std::runtime_error("OpenGL completion fence creation failed.");
		auto owner = std::shared_ptr<void>(fence, [](void* value) { glDeleteSync(static_cast<GLsync>(value)); });
		glFlush();
		return [owner]()
		{
			const auto status = glClientWaitSync(static_cast<GLsync>(owner.get()), 0, 0);
			if (status == GL_WAIT_FAILED) throw std::runtime_error("OpenGL completion poll failed.");
			return status == GL_ALREADY_SIGNALED || status == GL_CONDITION_SATISFIED;
		};
	}
	RenderDevice::LifetimeDiagnostics OpenGLGraphicsAPI::PollLifetimeDiagnostics()
	{
		LifetimeDiagnostics result;
		result.ImmediateExecution = true;
		// Driver-managed pending deletion/allocation counts are not observable here.
		return result;
	}


	Ref<CommandBuffer> OpenGLGraphicsAPI::GetGraphicsCommandBuffer()
	{
		return OpenGLContext::Get()->GetCommandBuffer(COMMAND_BUFFER_TYPE_GRAPHICS);
	}
	Ref<CommandBuffer> OpenGLGraphicsAPI::GetComputeCommandBuffer()
	{
		return OpenGLContext::Get()->GetCommandBuffer(COMMAND_BUFFER_TYPE_COMPUTE);
	}
	Ref<CommandBuffer> OpenGLGraphicsAPI::GetTransferCommandBuffer()
	{
		// OpenGL records and executes copies on its single graphics context.
		return OpenGLContext::Get()->GetCommandBuffer(COMMAND_BUFFER_TYPE_GRAPHICS);
	}
	std::vector<std::string> OpenGLGraphicsAPI::GetExtensions()
	{
		std::vector<std::string> ext;
		GLint numExtensions;
		glGetIntegerv(GL_NUM_EXTENSIONS, &numExtensions);

		for (GLint i = 0; i < numExtensions; i++) {
			const char* currentExt = (const char*)glGetStringi(GL_EXTENSIONS, i);
			ext.push_back(currentExt);
		};
		return ext;
	}
	GraphicsCapabilities OpenGLGraphicsAPI::GetCapabilities() const
	{
		GraphicsCapabilities capabilities;
		capabilities.AttachmentUvStartsAtTop = false;
		GLint majorVersion = 0;
		GLint minorVersion = 0;
		glGetIntegerv(GL_MAJOR_VERSION, &majorVersion);
		glGetIntegerv(GL_MINOR_VERSION, &minorVersion);
		const GLint version = majorVersion * 100 + minorVersion;

		GLint extensionCount = 0;
		glGetIntegerv(GL_NUM_EXTENSIONS, &extensionCount);
		std::unordered_set<std::string> extensions;
		extensions.reserve(static_cast<size_t>(extensionCount));
		for (GLint index = 0; index < extensionCount; ++index)
		{
			const char* extension = reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS, index));
			if (extension != nullptr)
				extensions.insert(extension);
		}
		const auto hasExtension = [&extensions](const char* extension)
		{
			return extensions.find(extension) != extensions.end();
		};

		capabilities.Backend = "OpenGL";
		capabilities.Version = std::to_string(majorVersion) + "." + std::to_string(minorVersion);
		capabilities.QuerySources = {
			"GL_MAJOR_VERSION/GL_MINOR_VERSION=" + capabilities.Version,
			"GL_NUM_EXTENSIONS=" + std::to_string(extensionCount)
		};

		capabilities.RenderPass = version >= 300 || hasExtension("GL_ARB_framebuffer_object");
		capabilities.FrameBuffer = capabilities.RenderPass;
		capabilities.Texture2D = version >= 100;
		capabilities.Texture2DArray = version >= 300 || hasExtension("GL_EXT_texture_array");
		capabilities.CubeMap = version >= 100;
		capabilities.Sampler = version >= 330 || hasExtension("GL_ARB_sampler_objects");
		capabilities.UniformBuffer = version >= 310 || hasExtension("GL_ARB_uniform_buffer_object");
		capabilities.StorageBuffer = version >= 430 || hasExtension("GL_ARB_shader_storage_buffer_object");
		capabilities.StorageBufferMemoryAliasing=false;
		capabilities.RenderTargetMemoryAliasing=false;
		capabilities.QuerySources.push_back("RenderTargetMemoryAliasing=unsupported; OpenGL image allocation is driver-managed.");
		capabilities.QuerySources.push_back("StorageBufferMemoryAliasing=unsupported; OpenGL buffer allocation is driver-managed.");
		capabilities.StorageImage = version >= 420 || hasExtension("GL_ARB_shader_image_load_store");
		capabilities.Compute = version >= 430 || hasExtension("GL_ARB_compute_shader");
		capabilities.Subpasses = false;
		GLint maxColorAttachments = 0, maxDrawBuffers = 0;
		glGetIntegerv(GL_MAX_COLOR_ATTACHMENTS, &maxColorAttachments);
		glGetIntegerv(GL_MAX_DRAW_BUFFERS, &maxDrawBuffers);
		capabilities.MaxColorAttachments = static_cast<uint32_t>(std::max(0,
			std::min(maxColorAttachments, maxDrawBuffers)));
		capabilities.QuerySources.push_back("MaxColorAttachments=min(GL_MAX_COLOR_ATTACHMENTS,GL_MAX_DRAW_BUFFERS)=" +
			std::to_string(capabilities.MaxColorAttachments));
		capabilities.IndependentSubresourceScheduling = false;
		capabilities.QuerySources.push_back("Subpasses=OpenGL has no subpass contract");
		capabilities.QuerySources.push_back(
			"IndependentSubresourceScheduling=OpenGL uses whole-resource memory barriers");
		return capabilities;
	}
	RenderTargetFormatCapabilities OpenGLGraphicsAPI::QueryRenderTargetFormat(FrameBufferTextureFormat format) const
	{
		RenderTargetFormatCapabilities result;
		if (format < FRAME_BUFFER_TEXTURE_FORMAT_RGBA8 || format > FRAME_BUFFER_TEXTURE_FORMAT_RGBA16F) return result;
		const auto native = Utils::FrameBufferTextureFormatToGLInternalFormat(format);
		GLint supported = 0, renderable = 0, sampled = 0;
		glGetInternalformativ(GL_TEXTURE_2D, native, GL_INTERNALFORMAT_SUPPORTED, 1, &supported);
		glGetInternalformativ(GL_TEXTURE_2D, native, GL_FRAMEBUFFER_RENDERABLE, 1, &renderable);
		glGetInternalformativ(GL_TEXTURE_2D, native, GL_FRAGMENT_TEXTURE, 1, &sampled);
		if (!supported || renderable == GL_NONE) return result;
		const bool depth = format == FRAME_BUFFER_TEXTURE_FORMAT_DEPTH24_STENCIL8 || format == FRAME_BUFFER_TEXTURE_FORMAT_DEPTH;
		result.ColorAttachment = !depth;
		result.DepthStencilAttachment = depth;
		result.Sampled = sampled != GL_NONE;
		result.ColorResolve = !depth;
		result.DepthResolve = depth;
		if (depth) result.DepthResolveModes = static_cast<uint32_t>(DepthResolveMode::BackendDefault);
		result.MultisampleLoad = true;
		result.SampleCounts = 1;
		GLint count = 0;
		glGetInternalformativ(GL_TEXTURE_2D_MULTISAMPLE, native, GL_NUM_SAMPLE_COUNTS, 1, &count);
		std::vector<GLint> samples(static_cast<size_t>(std::max(0, count)));
		if (count) glGetInternalformativ(GL_TEXTURE_2D_MULTISAMPLE, native, GL_SAMPLES, count, samples.data());
		for (const auto sample : samples)
			if (sample > 1 && sample <= 64 && (sample & (sample - 1)) == 0) result.SampleCounts |= sample;
		GLint maxWidth = 0, maxHeight = 0, framebufferWidth = 0, framebufferHeight = 0;
		glGetInternalformativ(GL_TEXTURE_2D, native, GL_MAX_WIDTH, 1, &maxWidth);
		glGetInternalformativ(GL_TEXTURE_2D, native, GL_MAX_HEIGHT, 1, &maxHeight);
		if (result.SampleCounts > 1)
		{
			GLint multisampleWidth = 0, multisampleHeight = 0;
			glGetInternalformativ(GL_TEXTURE_2D_MULTISAMPLE, native, GL_MAX_WIDTH, 1, &multisampleWidth);
			glGetInternalformativ(GL_TEXTURE_2D_MULTISAMPLE, native, GL_MAX_HEIGHT, 1, &multisampleHeight);
			maxWidth = std::min(maxWidth, multisampleWidth);
			maxHeight = std::min(maxHeight, multisampleHeight);
		}
		glGetIntegerv(GL_MAX_FRAMEBUFFER_WIDTH, &framebufferWidth);
		glGetIntegerv(GL_MAX_FRAMEBUFFER_HEIGHT, &framebufferHeight);
		result.MaxWidth = static_cast<uint32_t>(std::max(0, std::min(maxWidth, framebufferWidth)));
		result.MaxHeight = static_cast<uint32_t>(std::max(0, std::min(maxHeight, framebufferHeight)));
		return result;
	}

	Ref<RenderPass> OpenGLGraphicsAPI::CreateRenderPass(const RenderPassSpecification& spec)
	{
		ValidateRenderTarget(spec, 1, 1);
		if (!spec.Subpasses.empty() || spec.RenderTargets.size() > GetCapabilities().MaxColorAttachments)
			throw std::invalid_argument("Unsupported OpenGL subpasses or color attachment count.");
		return CreateRef<OpenGLRenderPass>(spec);
	}
	Ref<FrameBuffer> OpenGLGraphicsAPI::CreateFrameBuffer(const Ref<RenderPass>& renderPass, uint32_t width, uint32_t height)
	{
		if (!renderPass) throw std::invalid_argument("A render pass is required.");
		ValidateRenderTarget(renderPass->GetSpecification(), width, height);
		return CreateRef<OpenGLFrameBuffer>(renderPass, width, height);
	}
	Ref<FrameBuffer> OpenGLGraphicsAPI::ResizeFrameBuffer(const Ref<FrameBuffer>& buffer, uint32_t width, uint32_t height)
	{
		if (!buffer) throw std::invalid_argument("A framebuffer is required.");
		return CreateFrameBuffer(buffer->GetRenderPass(), width, height);
	}
	Ref<Texture2D> OpenGLGraphicsAPI::CreateTexture2D(uint32_t width, uint32_t height, RenderImage2DFormat format)
	{
		return CreateRef<OpenGLTexture2D>(width, height, format);
	}
	Ref<Texture2D> OpenGLGraphicsAPI::CreateTexture2D(uint32_t width, uint32_t height, RenderImage2DFormat format, uint32_t mipLevelCount)
	{
		return CreateRef<OpenGLTexture2D>(width, height, format, mipLevelCount);
	}
	Ref<Texture2D> OpenGLGraphicsAPI::CreateTexture2D(const std::string& path)
	{
		return CreateRef<OpenGLTexture2D>(path);
	}
	Ref<Texture2D> OpenGLGraphicsAPI::CreateTexture2D(uint32_t width, uint32_t height, void* data, uint32_t size, RenderImage2DFormat format)
	{
		return CreateRef<OpenGLTexture2D>(width, height, data, size, format);
	}
	Ref<UniformBuffer> OpenGLGraphicsAPI::CreateUniformBuffer(uint32_t size, uint32_t count, bool autoSetDataDynamic)
	{
		return CreateRef<OpenGLUniformBuffer>(size, count, autoSetDataDynamic);
	}
	Ref<VertexBuffer> OpenGLGraphicsAPI::CreateVertexBuffer(uint32_t size, uint32_t sizeInstance, VertexTopology type)
	{
		return CreateRef<OpenGLVertexBuffer>(size, sizeInstance, type);
	}
	Ref<VertexBuffer> OpenGLGraphicsAPI::CreateVertexBuffer(const void* vertices, uint32_t size, uint32_t sizeInstance, VertexTopology type)
	{
		return CreateRef<OpenGLVertexBuffer>(vertices, size, sizeInstance, type);
	}
	Ref<IndexBuffer> OpenGLGraphicsAPI::CreateIndexBuffer(const uint32_t* indices, uint32_t count)
	{
		return CreateRef<OpenGLIndexBuffer>(indices, count);
	}
	uint32_t OpenGLGraphicsAPI::GetMaxTexture2DSize()
	{
		int size;
		glGetIntegerv(GL_MAX_TEXTURE_SIZE, &size);
		return size;
	}
	uint32_t OpenGLGraphicsAPI::GetMaxCombinedTextureCount()
	{
		int count;
		glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, &count);
		return count;
	}
	uint32_t OpenGLGraphicsAPI::GetMaxPerStageTextureCount()
	{
		int count;
		glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &count);
		return count;
	}
	uint32_t OpenGLGraphicsAPI::GetMaxTextureArrayLayers()
	{
		GLint maxArrayTextureLayers;
		glGetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS, &maxArrayTextureLayers);
		return maxArrayTextureLayers;
	}
	uint32_t OpenGLGraphicsAPI::GetMinUniformBufferOffsetAlignment()
	{
		GLint aligment;
		glGetIntegerv(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT, &aligment);
		return aligment;
	}
	uint32_t OpenGLGraphicsAPI::GetMaxUniformBufferSize()
	{
		GLint size;
		glGetIntegerv(GL_MAX_UNIFORM_BLOCK_SIZE, &size);
		return size;
	}
	Vector3 OpenGLGraphicsAPI::GetMaxComputeWorkGroupCount()
	{
		int x, y, z;
		glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 0, &x);
		glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 1, &y);
		glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 2, &z);
		return Vector3(x, y, z);
	}
	Vector3 OpenGLGraphicsAPI::GetMaxComputeWorkGroupSize()
	{
		int x, y, z;
		glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 0, &x);
		glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 1, &y);
		glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 2, &z);
		return Vector3(x, y, z);
	}
	uint32_t OpenGLGraphicsAPI::GetMaxComputeWorkGroupInvocations()
	{
		int x;
		glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_INVOCATIONS, 0, &x);
		return x;
	}
	void OpenGLGraphicsAPI::TransitionResource(const Ref<CommandBuffer>&, const Ref<GraphicsResource>&,
		GraphicsResourceState before, GraphicsResourceState after)
	{
		if (before != GraphicsResourceState::ShaderWrite && before != GraphicsResourceState::CopyDestination &&
			before != GraphicsResourceState::RenderTarget)
			return;

		const auto barriers = OpenGLBarrierForState(after);
		if (barriers != 0)
			glMemoryBarrier(barriers);
	}

	void OpenGLGraphicsAPI::TransitionResource(const Ref<CommandBuffer>& commandBuffer,
		const Ref<GraphicsResource>& resource, const GraphicsResourceUsage& before,
		const GraphicsResourceUsage& after, const GraphicsSubresourceRange& range)
	{
		ValidateSubresourceRange(resource, range);
		if (before.State == after.State && before.Stage != after.Stage)
		{
			const auto barriers = OpenGLBarrierForState(after.State);
			if (barriers != 0) glMemoryBarrier(barriers);
			return;
		}
		// OpenGL memory barriers are resource-global, so this conservatively
		// synchronizes the whole resource while graph dependencies stay ordered.
		TransitionResource(commandBuffer, resource, before.State, after.State);
	}

	void OpenGLGraphicsAPI::ValidateSubresourceRange(const Ref<GraphicsResource>& resource,
		const GraphicsSubresourceRange& range) const
	{
		if (!resource) throw std::invalid_argument("OpenGL subresource validation requires a resource.");
		const auto metadata = resource->GetSubresourceMetadata();
		if (metadata.MipLevelCount == 0 || metadata.ArrayLayerCount == 0)
		{
			if (!range.IsWholeResource()) throw std::invalid_argument("OpenGL buffers do not support subresource ranges.");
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
			throw std::invalid_argument("OpenGL subresource range is empty or out of bounds.");
	}
}
