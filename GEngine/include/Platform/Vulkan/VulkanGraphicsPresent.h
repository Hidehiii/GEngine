#pragma once
#include "GEngine/Graphics/GraphicsPresent.h"
#include <vulkan/vulkan.h>

namespace GEngine
{

	class VulkanCommandBuffer;
	class VulkanTrianglePresentCheck;

	class GENGINE_API VulkanGraphicsPresent : public GraphicsPresent
	{
	public:
		VulkanGraphicsPresent();
		~VulkanGraphicsPresent() override;
		virtual bool AquireImage() override;
		virtual void Begin() override;
		virtual void End() override;
		virtual uint64_t Submit() override;
		virtual bool AcquireFrame(FrameContext& frameContext) override;
		virtual Ref<GraphicsResource> GetPresentationResource() const override;

	private:
		Ref<VulkanTrianglePresentCheck> m_TrianglePresentCheck;
		void CreatePresentationSemaphores();
		void DestroyPresentationSemaphores();

		uint32_t							m_SwapChainImageIndex = 0;
		bool								m_RecreateSwapChain = false;
		VkSemaphore							m_AcquireSemaphore = VK_NULL_HANDLE;
		std::vector<VkSemaphore>			m_AcquireSemaphores;
		std::vector<VkSemaphore>			m_PresentSemaphores;
		std::vector<VkFence>				m_Fences;
	};
}


