#pragma once

#include "GEngine/Core/Core.h"
#include "GEngine/Math/Math.h"
#include "GEngine/Graphics/GraphicsCommon.h"
#include "RenderPass.h"
#include "GEngine/Graphics/Texture.h"
#include <stdexcept>

namespace GEngine
{

	

	class CommandBuffer;

	class GENGINE_API FrameBuffer : public std::enable_shared_from_this<FrameBuffer>
	{
	public:
		FrameBuffer() = default;
		virtual ~FrameBuffer() = default;
		virtual bool IsMemoryAliased() const { return false; }
		virtual const FrameBufferSpecification& GetSpecification() const = 0;

		virtual void Begin(CommandBuffer* cmdBuffer) = 0;
		virtual void Begin(CommandBuffer* cmdBuffer, const Ref<RenderPass>& renderPass) = 0;
		void ValidateRenderPass(const Ref<RenderPass>& renderPass)
		{
			if (!renderPass) throw std::invalid_argument("A render-pass override is required.");
			auto expected = GetRenderPass()->GetSpecification();
			const auto supplied = renderPass->GetSpecification();
			if (IsMemoryAliased() && supplied.Operation.ColorBegin!=RENDER_PASS_BEGINE_OP_CLEAR)
				throw std::invalid_argument("Aliased attachments require a full clear on every render pass.");
			expected.Operation = supplied.Operation;
			if (!(expected == supplied)) throw std::invalid_argument("Render-pass override changes attachment compatibility.");
		}
		virtual void End(CommandBuffer* cmdBuffer) = 0;

		virtual void SetRenderPassOperation(const RenderPassOperation& op) = 0;

		virtual Vector2							GetSize() const { return { (float)GetSpecification().Width, (float)GetSpecification().Height }; }
		virtual float							GetWidth() const { return (float)GetSpecification().Width; }
		virtual float							GetHeight() const { return (float)GetSpecification().Height; }
		virtual uint32_t						GetSamples() const { return GetSpecification().Samples; }
		virtual uint32_t						GetRenderTargetCount() = 0;
		virtual Ref<Texture2D>					GetRenderTarget(uint32_t index) = 0;
		virtual Ref<Texture2D>					GetDepthStencil() = 0;
		virtual Ref<RenderPass>					GetRenderPass() = 0;

		static Ref<FrameBuffer> Create(const Ref<RenderPass>& renderPass, const Vector2& size);
		static Ref<FrameBuffer> Create(const Ref<RenderPass>& renderPass, uint32_t width, uint32_t height);
		static Ref<FrameBuffer>	Create(const Ref<FrameBuffer>& buffer, uint32_t width, uint32_t height);
		static Ref<FrameBuffer>	Create(const Ref<FrameBuffer>& buffer, Vector2 size);
		operator bool() const { return this != nullptr; }
	protected:
		virtual void BeginPresentRender(CommandBuffer* cmdBuffer) = 0;
		virtual void EndPresentRender(CommandBuffer* cmdBuffer) = 0;
	protected:
		FrameBufferSpecification						m_Specification;
	};

	namespace Utils
	{
		static bool isDepthFormat(FrameBufferTextureFormat format)
		{
			switch (format)
			{
			case FRAME_BUFFER_TEXTURE_FORMAT_DEPTH24_STENCIL8:
				return true;
			case FRAME_BUFFER_TEXTURE_FORMAT_DEPTH:
				return true;
			default:
				return false;
			}
			return false;
		}
	}
}


