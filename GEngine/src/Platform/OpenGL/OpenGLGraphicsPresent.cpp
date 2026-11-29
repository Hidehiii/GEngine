#include "GEpch.h"
#include "Platform/OpenGL/OpenGLGraphicsPresent.h"
#include "Platform/OpenGL/OpenGLCommandBuffer.h"
#include "GEngine/Graphics/Graphics.h"
#include <glad/glad.h>

namespace GEngine
{
	OpenGLGraphicsPresent::OpenGLGraphicsPresent()
	{
		for (int i = 0; i < Graphics::GetFrameCount(); i++)
		{
			m_CommandBuffers.push_back(OpenGLCommandBuffer::Create(COMMAND_BUFFER_TYPE_GRAPHICS));
		}
	}
	void OpenGLGraphicsPresent::Begin()
	{
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glDisable(GL_SCISSOR_TEST);
		glEnable(GL_FRAMEBUFFER_SRGB);
		glDepthRange(Graphics::IsReverseDepth() ? 1 : 0, Graphics::IsReverseDepth() ? 0 : 1);
		glClearDepth(Graphics::IsReverseDepth() ? 0 : 1);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
		glViewport(0, 0, Graphics::GetViewportWidth(), Graphics::GetViewportHeight());
		std::static_pointer_cast<OpenGLCommandBuffer>(GetCommandBuffer())->BeginDefaultPresentation(
			Graphics::GetViewportWidth(), Graphics::GetViewportHeight());
	}
	void OpenGLGraphicsPresent::End()
	{
		std::static_pointer_cast<OpenGLCommandBuffer>(GetCommandBuffer())->EndDefaultPresentation();
		glDisable(GL_FRAMEBUFFER_SRGB);
	}
}
