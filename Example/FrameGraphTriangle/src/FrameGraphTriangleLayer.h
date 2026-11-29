#pragma once

#include <GEngine.h>
#include <GEngine/Renderer/RenderGraph.h>
#include "MsaaChecks.h"
#include "LifetimeChecks.h"
#include "../../Common/ColorCoherenceChecks.h"
#include <chrono>
#include <array>
#include <cstdlib>

namespace GEngine
{
	class AliasChecks;
	// A small visual smoke test for the portable RenderSystem/RenderGraph path.
	// No backend header or native resource handle is used by this layer.
	class FrameGraphTriangleLayer final : public Layer
	{
	public:
		FrameGraphTriangleLayer();
		void OnAttach() override;
		void OnUpdate() override;
		void OnRender() override;
		void OnPresent() override;
		void OnImGuiRender() override;

	private:
		Ref<AliasChecks> m_AliasChecks;
		Ref<LifetimeChecks> m_LifetimeChecks;
		void RenderTriangle(const Ref<CommandBuffer>& command);
		bool m_MotionOnly = std::getenv("GENGINE_EXAMPLE_MOTION_ONLY") != nullptr;
		bool m_ConstantColorPair = std::getenv("GENGINE_EXAMPLE_CONSTANT_COLOR_PAIR") != nullptr;
		std::array<Ref<GraphicsPipeline>, 2> m_ConstantPipelines;
		std::array<Ref<Material>, 2> m_ConstantMaterials;
		Ref<VertexBuffer> m_ConstantVertexBuffer;
		std::array<uint64_t, 2> m_ConstantDrawCounts{};
		Ref<GraphicsPipeline> m_StablePipeline;
		Ref<Material> m_StableMaterial;
		Ref<VertexBuffer> m_StableVertexBuffer;
		uint64_t m_RenderCount = 0;
		bool m_SlowColor = std::getenv("GENGINE_EXAMPLE_SLOW_COLOR") != nullptr;
		bool m_UpdateColor = true;
		uint64_t m_ColorUpdates = 0;
		std::chrono::steady_clock::time_point m_LastColorUpdate = std::chrono::steady_clock::now();
		Ref<ExampleColorCoherence> m_ColorCoherence = ExampleColorCoherence::CreateIfEnabled();
		Ref<MsaaFrameChecks> m_MsaaFrameChecks;
		Ref<GraphicsPipeline> m_Pipeline;
		Ref<GraphicsPipeline> m_ComputeFirstPipeline;
		Ref<ComputePipeline> m_ComputePipeline;
		Ref<ComputePipeline> m_ComputeFirstComputePipeline;
		Ref<StorageBuffer> m_Color;
		Ref<StorageBuffer> m_ComputeFirstColor;
		Ref<Texture2DArray> m_RangeArray;
		RenderGraph m_Graph;
		RenderGraph::TargetHandle m_Target = RenderGraph::InvalidTarget;
	};
}
