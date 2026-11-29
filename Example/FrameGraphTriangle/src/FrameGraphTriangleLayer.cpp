#include "FrameGraphTriangleLayer.h"
#include "MsaaChecks.h"
#include "LifetimeChecks.h"
#include "PoolChecks.h"
#include "AliasChecks.h"
#include <GEngine/Graphics/Texture.h>
#include <GEngine/Renderer/RenderGraph.h>
#include <array>
#include <limits>
#include <stdexcept>
#include <cstdlib>
#include <chrono>
#include <thread>
#include <imgui.h>
#include <GEngine/Runtime/ResourcePack.h>
#include <GEngine/Tools/ModelImporter.h>
#include <GEngine/Tools/Serializer.h>
#include <GEngine/Object/Scene/Scene.h>
#include <future>

namespace GEngine
{
	FrameGraphTriangleLayer::FrameGraphTriangleLayer()
		: Layer("FrameGraphTriangle")
	{
	}

	void FrameGraphTriangleLayer::OnImGuiRender()
	{
		ImGui::SetCurrentContext(Application::Get().GetImGuiLayer()->GetContext());
		ImGui::Begin("Dependency upgrade smoke check");
		ImGui::Text("ImGui %s", ImGui::GetVersion());
		ImGui::TextUnformatted("Drag this window outside the main window to check viewports.");
		static int clicks = 0;
		if (ImGui::Button("Check input"))
			++clicks;
		ImGui::Text("Clicks: %d", clicks);
		ImGui::End();
	}

	void FrameGraphTriangleLayer::OnAttach() try
	{
		if (std::getenv("GENGINE_EXAMPLE_LIFETIME_CHECK")) CheckLifetimeRecording();
		if (std::getenv("GENGINE_EXAMPLE_POOL_CHECK"))
		{
			try { CheckResourcePoolContracts(); }
			catch (const std::exception& error)
			{
				GE_ERROR("Pool contract failed: {}",error.what());
				Log::GetClientLogger()->flush();
				throw;
			}
		}
		if (m_ConstantColorPair && (!std::getenv("GENGINE_EXAMPLE_NO_REPLACEMENT") || m_SlowColor || m_MotionOnly))
			throw std::invalid_argument("CONSTANT_COLOR_PAIR requires NO_REPLACEMENT and conflicts with SLOW_COLOR/MOTION_ONLY.");
		if (std::getenv("GENGINE_VULKAN_TRIANGLE_PRESENT_CHECK") && Graphics::GetGraphicsAPI() != GRAPHICS_API_VULKAN)
			throw std::invalid_argument("Triangle final presentation capture is supported only on Vulkan.");
        if (std::getenv("GENGINE_EXAMPLE_RESOURCE_CHECK"))
        {
            GE_INFO("GAsset resource check: reading envelope bytes.");
            const auto expected = ReadResource("Assets/ResourceProbe_texture.gasset");
            auto pending = std::async(std::launch::async, [] { return ReadResource("Assets/ResourceProbe_texture.gasset"); });
            const auto loaded = pending.get();
            if (loaded != expected) throw std::runtime_error("Background resource read differs.");
            GE_INFO("GAsset resource check: decoding texture payload.");
            auto texture = Graphics::GetRenderDevice().CreateTexture2D("Assets/ResourceProbe_texture.gasset");
            if (texture->GetWidth() != 2 || texture->GetHeight() != 2)
                throw std::runtime_error("Archive image decoding/upload failed.");
            ModelImporter model;
            GE_INFO("GAsset resource check: importing mesh payload.");
            const bool meshLoaded = model.LoadMesh("Assets/ResourceProbe_mesh.gasset");
            const auto probeMesh = meshLoaded ? model.GetMesh(0) : Mesh{};
            if (!meshLoaded || !probeMesh)
                throw std::runtime_error("Archive FBX stream import failed.");
            GE_INFO("GAsset resource check: mesh imported.");
            GE_INFO("GAsset resource check: loading scene.");
            auto scene = CreateRef<Scene>();
            Serializer::Deserialize("Assets/ResourceProbe.gscene", scene);
            if (scene->name != "ArchiveProbe") throw std::runtime_error("Archive scene YAML read failed.");
            if (HasResourcePack() && std::filesystem::exists("Assets"))
                throw std::runtime_error("Packaged assets were extracted to disk.");
            GE_INFO("Resource input check passed: owned background bytes, texture upload, archive={} cwd={}",
                HasResourcePack(), std::filesystem::current_path().string());
        }
		const auto capabilities = Graphics::GetCapabilities();
		GE_INFO("Graphics capability snapshot: {} {}.", capabilities.Backend, capabilities.Version);
		for (const auto& source : capabilities.QuerySources)
			GE_INFO("Graphics capability source: {}.", source);
		const auto maxTextureSize = Graphics::GetMaxTexture2DSize();
		const auto maxUniformBytes = Graphics::GetMaxUniformBufferSize();
		GE_INFO("Foundation limits: color attachments={}, texture dimension={}, uniform bytes={}.",
			capabilities.MaxColorAttachments, maxTextureSize, maxUniformBytes);
		if (!capabilities.MaxColorAttachments || !maxTextureSize ||
			(capabilities.UniformBuffer && maxUniformBytes < 16384))
			throw std::runtime_error("Invalid foundation limits or uniform-buffer capacity units.");

		for (int legacy = 0; legacy < 2; ++legacy)
		{
			for (int scenario = 0; scenario < 13; ++scenario)
			{
				RenderGraph invalid;
				RenderGraph::AttachmentSpecification attachment{};
				attachment.ColorFormats = { FRAME_BUFFER_TEXTURE_FORMAT_RGBA8 };
				uint32_t width = 16;
				switch (scenario)
				{
				case 0: attachment.ColorFormats = { FRAME_BUFFER_TEXTURE_FORMAT_DEPTH24_STENCIL8 }; break;
				case 1: attachment.ColorFormats = { static_cast<FrameBufferTextureFormat>(999) }; break;
				case 2: attachment.ColorFormats = { FRAME_BUFFER_TEXTURE_FORMAT_NONE }; break;
				case 3: attachment.DepthStencilFormat = FRAME_BUFFER_TEXTURE_FORMAT_RGBA8; break;
				case 4: attachment.Samples = 0; break;
				case 5: attachment.Samples = 3; break;
				case 6: attachment.Operation.ColorBegin = static_cast<RenderPassBeginOperation>(99); break;
				case 7: attachment.Operation.ColorEnd = static_cast<RenderPassEndOperation>(99); break;
				case 8: attachment.Subpasses.push_back({ { 1 }, {}, false }); break;
				case 9: attachment.Subpasses.push_back({ { 0 }, { 1 }, false }); break;
				case 10: attachment.Subpasses.push_back({ { 0 }, {}, true }); break;
				case 11: width = 0; break;
				case 12: attachment.DepthStencilFormat = static_cast<FrameBufferTextureFormat>(999); break;
				}
				bool rejected = false;
				try
				{
					if (legacy)
					{
						RenderPassSpecification specification{};
						specification.RenderTargets = attachment.ColorFormats;
						specification.DepthStencil = attachment.DepthStencilFormat;
						specification.Samples = attachment.Samples;
						specification.Operation = attachment.Operation;
						for (const auto& subpass : attachment.Subpasses)
							specification.Subpasses.push_back({ subpass.ColorAttachmentIndices,
								subpass.InputAttachmentIndices, subpass.EnableDepthStencil });
						invalid.CreateRenderTarget("InvalidLegacyAttachment", specification, width, 16);
					}
					else
						invalid.CreateRenderTarget("InvalidPortableAttachment", attachment, width, 16);
				}
				catch (const std::invalid_argument&) { rejected = true; }
				if (!rejected)
					throw std::runtime_error("Malformed graph attachment was accepted.");
				RenderGraph::AttachmentSpecification valid{};
				valid.ColorFormats = { FRAME_BUFFER_TEXTURE_FORMAT_RGBA8 };
				const auto target = invalid.CreateRenderTarget("AfterRejection", valid, 16, 16);
				if (target != 0 || invalid.GetColorAttachment(target) != 0)
					throw std::runtime_error("Rejected graph attachment modified graph declarations.");
			}
		}
		for (int scenario = 0; scenario < 3; ++scenario)
		{
			if (scenario == 2 && capabilities.Subpasses) continue;
			RenderGraph invalid;
			const auto transient = invalid.CreateTransientStorageBuffer("PreflightSentinel", { 16 });
			RenderGraph::AttachmentSpecification attachment{};
			attachment.ColorFormats = { FRAME_BUFFER_TEXTURE_FORMAT_RGBA8 };
			const auto valid = invalid.CreateRenderTarget("UnallocatedValidTarget", attachment, 16, 16);
			uint32_t width = 16;
			if (scenario == 0) width = maxTextureSize + 1;
			if (scenario == 1) attachment.ColorFormats.resize(capabilities.MaxColorAttachments + 1,
				FRAME_BUFFER_TEXTURE_FORMAT_RGBA8);
			if (scenario == 2) attachment.Subpasses.push_back({ { 0 }, {}, false });
			invalid.CreateRenderTarget("UnsupportedTarget", attachment, width, 16);
			const char* expected = scenario == 0 ? "Render-graph target dimensions exceed the device limit." :
				(scenario == 1 ? "Render-graph color attachment count exceeds the device limit." :
					"Render-graph subpasses are not supported by the active backend.");
			bool rejected = false;
			try { invalid.Compile(); }
			catch (const std::invalid_argument& error)
			{
				if (std::string(error.what()) != expected) throw;
				rejected = true;
				GE_INFO("Foundation preflight rejected: {}", error.what());
			}
			if (!rejected || invalid.GetStorageBuffer(transient) ||
				invalid.GetResource(invalid.GetColorAttachment(valid)))
				throw std::runtime_error("Graph target preflight allocated resources or accepted an unsupported target.");
		}
		GE_INFO("Foundation attachment preflight passed: portable/legacy declarations and allocation-free device rejection.");

		// This must execute even when assertions are disabled.
		RenderGraph graph;
		int executions = 0;
		graph.AddPass("ReleaseCompileCheck", [&executions]() { ++executions; });
		graph.Execute();
		if (executions != 1)
			throw std::runtime_error("RenderGraph implicit compilation failed.");

		// Declare accesses backwards: inferred ordering must still find the cycle.
		RenderGraph dependencyGraph;
		const auto producer = dependencyGraph.AddPass("Producer", []() {});
		const auto consumer = dependencyGraph.AddPass("Consumer", []() {});
		const auto logical = dependencyGraph.ImportResource("Ordering");
		dependencyGraph.Read(consumer, logical);
		dependencyGraph.Write(producer, logical, RenderGraph::ResourceState::ShaderWrite);
		if (!dependencyGraph.Compile() || !dependencyGraph.Compile())
			throw std::runtime_error("RenderGraph dependency compilation failed.");
		dependencyGraph.AddDependency(producer, consumer);
		GE_INFO("Expected negative test: the next Producer cycle diagnostic is intentional.");
		if (dependencyGraph.Compile())
			throw std::runtime_error("RenderGraph missed an inferred dependency cycle.");

		// Invalid transient graphs must fail before allocating GPU resources.
		for (int scenario = 0; scenario < 2; ++scenario)
		{
			RenderGraph invalid;
			const auto texture = invalid.CreateTransientTexture2D("InvalidTexture", { 16, 16 });
			const auto pass = invalid.AddPass("InvalidAccess", []() {});
			if (scenario == 0) invalid.Read(pass, texture);
			else invalid.Write(pass, texture, RenderGraph::ResourceState::RenderTarget);
			bool rejected = false;
			try { invalid.Compile(); }
			catch (const std::invalid_argument&) { rejected = true; }
			if (!rejected) throw std::runtime_error("RenderGraph accepted an invalid transient access.");
		}
		RenderGraph versions;
		std::vector<int> order;
		auto versionConsumer = versions.BuildPass("VersionConsumer", [&order](FrameContext&) { order.push_back(2); });
		auto versionProducer = versions.BuildPass("VersionProducer", [&order](FrameContext&) { order.push_back(1); });
		auto initial = versions.GetVersion(versions.ImportResource("Versioned"));
		auto written = versionProducer.Write(initial, RenderGraph::ResourceState::ShaderWrite);
		versionConsumer.Read(written);
		versions.Execute();
		if (order != std::vector<int>({ 1, 2 }))
			throw std::runtime_error("Versioned graph ordering failed.");
		versions.Reset();
		bool staleRejected = false;
		try { versions.ReadVersion(0, written); }
		catch (const std::invalid_argument&) { staleRejected = true; }
		if (!staleRejected) throw std::runtime_error("Stale graph version was accepted.");

		RenderGraph overwrite;
		order.clear();
		auto nextWriter = overwrite.BuildPass("Overwrite", [&order](FrameContext&) { order.push_back(3); });
		auto oldReader = overwrite.BuildPass("OldReader", [&order](FrameContext&) { order.push_back(2); });
		auto firstWriter = overwrite.BuildPass("FirstWriter", [&order](FrameContext&) { order.push_back(1); });
		auto base = overwrite.GetVersion(overwrite.ImportResource("SharedStorage"));
		auto firstVersion = firstWriter.Write(base, RenderGraph::ResourceState::ShaderWrite);
		nextWriter.Write(firstVersion, RenderGraph::ResourceState::ShaderWrite);
		oldReader.Read(firstVersion);
		overwrite.Execute();
		if (order != std::vector<int>({ 1, 2, 3 }))
			throw std::runtime_error("Resource overwrite did not wait for old readers.");
		bool branchRejected = false;
		try { firstWriter.Write(base, RenderGraph::ResourceState::ShaderWrite); }
		catch (const std::invalid_argument&) { branchRejected = true; }
		if (!branchRejected) throw std::runtime_error("Branching resource write was accepted.");

		RenderGraph hazards;
		int memoryDependencies = 0;
		hazards.SetTransitionCallback([&memoryDependencies](const FrameContext&, const Ref<GraphicsResource>&,
			RenderGraph::ResourceState before, RenderGraph::ResourceState after)
		{
			if (before == after && after == RenderGraph::ResourceState::ShaderWrite) ++memoryDependencies;
		});
		auto storage = hazards.ImportResource("WriteHazard", RenderGraph::ResourceState::ShaderWrite);
		hazards.Write(hazards.AddPass("WriteA", [] {}), storage, RenderGraph::ResourceState::ShaderWrite);
		hazards.Write(hazards.AddPass("WriteB", [] {}), storage, RenderGraph::ResourceState::ShaderWrite);
		hazards.Execute();
		if (memoryDependencies != 2) throw std::runtime_error("Same-state write dependency was omitted.");

		RenderGraph invalidRangeGraph;
		auto rangeResource = invalidRangeGraph.ImportResource("InvalidRange");
		bool invalidRangeRejected = false;
		try
		{
			invalidRangeGraph.Read(invalidRangeGraph.AddPass("InvalidRange", [] {}), rangeResource,
				RenderGraph::ResourceState::ShaderRead, GraphicsPipelineStage::All,
				{ 0, 0, 0, RenderGraph::SubresourceRange::All });
		}
		catch (const std::invalid_argument&) { invalidRangeRejected = true; }
		if (!invalidRangeRejected) throw std::runtime_error("RenderGraph accepted an empty subresource range.");

		RenderGraph overflowRangeGraph;
		auto overflowResource = overflowRangeGraph.ImportResource("OverflowRange");
		bool overflowRangeRejected = false;
		try
		{
			overflowRangeGraph.Read(overflowRangeGraph.AddPass("OverflowRange", [] {}),
				overflowResource, RenderGraph::ResourceState::ShaderRead, GraphicsPipelineStage::All,
				{ std::numeric_limits<uint32_t>::max(), 1, 0, 1 });
		}
		catch (const std::invalid_argument&) { overflowRangeRejected = true; }
		if (!overflowRangeRejected) throw std::runtime_error("RenderGraph accepted an overflowing subresource range.");

		RenderGraph outOfBoundsRangeGraph;
		auto outOfBoundsTexture = outOfBoundsRangeGraph.CreateTransientTexture2D(
			"OutOfBoundsRange", { 16, 16, 2, 1, RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM });
		outOfBoundsRangeGraph.Read(outOfBoundsRangeGraph.AddPass("OutOfBoundsRange", [] {}),
			outOfBoundsTexture, RenderGraph::ResourceState::ShaderRead, GraphicsPipelineStage::All,
			{ 2, 1, 0, 1 });
		bool outOfBoundsRejected = false;
		try { outOfBoundsRangeGraph.Compile(); }
		catch (const std::invalid_argument&) { outOfBoundsRejected = true; }
		if (!outOfBoundsRejected || outOfBoundsRangeGraph.GetResource(outOfBoundsTexture))
			throw std::runtime_error("RenderGraph allocated a resource before rejecting an out-of-bounds range.");

		RenderGraph unsupportedRangeGraph;
		auto unsupportedResource = unsupportedRangeGraph.ImportResource("UnsupportedRange");
		unsupportedRangeGraph.Read(unsupportedRangeGraph.AddPass("UnsupportedRange", [] {}),
			unsupportedResource, RenderGraph::ResourceState::ShaderRead, GraphicsPipelineStage::All,
			{ 0, 1, 0, 1 });
		bool unsupportedRangeRejected = false;
		try { unsupportedRangeGraph.Compile(); }
		catch (const std::invalid_argument&) { unsupportedRangeRejected = true; }
		if (!unsupportedRangeRejected) throw std::runtime_error("RenderGraph accepted a non-whole range without metadata.");

		RenderGraph allRangeGraph;
		auto allRangeTexture = allRangeGraph.CreateTransientTexture2D(
			"AllRange", { 16, 16, 2, 1, RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM });
		allRangeGraph.Write(allRangeGraph.AddPass("AllRangeWriter", [] {}),
			allRangeTexture, RenderGraph::ResourceState::CopyDestination);
		allRangeGraph.Read(allRangeGraph.AddPass("AllRangeReader", [] {}), allRangeTexture);
		if (!allRangeGraph.Compile())
			throw std::runtime_error("Render graph whole-resource range compilation failed.");
		const auto createdRangeTexture = allRangeGraph.GetTexture2D(allRangeTexture);
		if (!createdRangeTexture || createdRangeTexture->GetMipLevels() != 2)
			throw std::runtime_error("Transient texture mip metadata was not applied.");

		RenderGraph transientArrayGraph;
		const auto transientArray = transientArrayGraph.CreateTransientTexture2DArray(
			"TransientArray", { 16, 16, 2, 1, RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM });
		transientArrayGraph.Write(transientArrayGraph.AddPass("TransientArrayWriter", [] {}),
			transientArray, RenderGraph::ResourceState::CopyDestination);
		transientArrayGraph.Read(transientArrayGraph.AddPass("TransientArrayReader", [] {}),
			transientArray, RenderGraph::ResourceState::ShaderRead, GraphicsPipelineStage::All,
			{ 0, 1, 1, 1 });
		if (!transientArrayGraph.Compile() || !transientArrayGraph.GetResource(transientArray))
			throw std::runtime_error("Transient texture-array metadata was not applied.");

		RenderGraph importedRangeGraph;
		const Ref<Texture> importedTexture = Texture2D::Create(
			16, 16, RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM, 2);
		const auto importedRangeResource = importedRangeGraph.ImportTexture("ImportedRange", importedTexture);
		importedRangeGraph.Read(importedRangeGraph.AddPass("ImportedRange", [] {}),
			importedRangeResource, RenderGraph::ResourceState::ShaderRead, GraphicsPipelineStage::All,
			{ 0, 1, 0, 1 });
		if (!importedRangeGraph.Compile())
			throw std::runtime_error("Imported texture range compilation failed.");

		RenderGraph importedArrayGraph;
		const Ref<Texture> importedArray = Texture2DArray::Create(
			16, 16, 2, RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM);
		const auto importedArrayResource = importedArrayGraph.ImportTexture("ImportedArray", importedArray);
		importedArrayGraph.Read(importedArrayGraph.AddPass("ImportedArray", [] {}),
			importedArrayResource, RenderGraph::ResourceState::ShaderRead, GraphicsPipelineStage::All,
			{ 0, 1, 1, 1 });
		if (!importedArrayGraph.Compile())
			throw std::runtime_error("Imported texture-array layer range compilation failed.");

		RenderGraph rangeTransitionGraph;
		std::vector<std::array<uint32_t, 4>> transitionRanges;
		std::vector<int> rangeOrder;
		rangeTransitionGraph.SetTransitionUsageCallback([&transitionRanges](const FrameContext&,
			const Ref<GraphicsResource>&, const GraphicsResourceUsage&, const GraphicsResourceUsage&,
			const RenderGraph::SubresourceRange& range)
		{
			transitionRanges.push_back({ range.BaseMipLevel, range.MipLevelCount,
				range.BaseArrayLayer, range.ArrayLayerCount });
		});
		const Ref<Texture> rangeTransitionTexture = Texture2D::Create(
			16, 16, RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM, 2);
		const auto rangeTransitionResource = rangeTransitionGraph.ImportTexture(
			"RangeTransition", rangeTransitionTexture, RenderGraph::ResourceState::ShaderRead);
		const auto rangeWriter = rangeTransitionGraph.AddPass("RangeWriter", [&rangeOrder]() { rangeOrder.push_back(1); });
		rangeTransitionGraph.Write(rangeWriter, rangeTransitionResource,
			RenderGraph::ResourceState::CopyDestination, GraphicsPipelineStage::All, { 0, 1, 0, 1 });
		const auto untouchedReader = rangeTransitionGraph.AddPass(
			"UntouchedRangeReader", [&rangeOrder]() { rangeOrder.push_back(2); });
		rangeTransitionGraph.Read(untouchedReader, rangeTransitionResource,
			RenderGraph::ResourceState::ShaderRead, GraphicsPipelineStage::All, { 1, 1, 0, 1 });
		const auto touchedReader = rangeTransitionGraph.AddPass(
			"TouchedRangeReader", [&rangeOrder]() { rangeOrder.push_back(3); });
		rangeTransitionGraph.Read(touchedReader, rangeTransitionResource,
			RenderGraph::ResourceState::ShaderRead, GraphicsPipelineStage::All, { 0, 1, 0, 1 });
		rangeTransitionGraph.Execute();
		const std::vector<std::array<uint32_t, 4>> expectedTransitionRanges = {
			{ 0, 1, 0, 1 }, { 0, 1, 0, 1 }
		};
		if (rangeOrder != std::vector<int>({ 1, 2, 3 }) || transitionRanges != expectedTransitionRanges)
			throw std::runtime_error("RenderGraph did not preserve subresource transition ranges.");

		RenderGraph conservativeRangeGraph;
		const Ref<Texture> conservativeRangeTexture = Texture2D::Create(
			16, 16, RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM, 2);
		const auto conservativeRangeResource = conservativeRangeGraph.ImportTexture(
			"ConservativeRange", conservativeRangeTexture, RenderGraph::ResourceState::Undefined);
		const auto disjointWriter = conservativeRangeGraph.AddPass("DisjointRangeWriter", []() {});
		conservativeRangeGraph.Write(disjointWriter, conservativeRangeResource,
			RenderGraph::ResourceState::ShaderWrite, GraphicsPipelineStage::All, { 1, 1, 0, 1 });
		const auto disjointReader = conservativeRangeGraph.AddPass("DisjointRangeReader", []() {});
		conservativeRangeGraph.Read(disjointReader, conservativeRangeResource,
			RenderGraph::ResourceState::ShaderRead, GraphicsPipelineStage::All, { 0, 1, 0, 1 });
		conservativeRangeGraph.AddDependency(disjointWriter, disjointReader);
		if (capabilities.IndependentSubresourceScheduling)
		{
			if (!conservativeRangeGraph.Compile())
				throw std::runtime_error("RenderGraph kept an inferred dependency for supported disjoint subresources.");
			GE_INFO("Independent disjoint subresource scheduling is supported by {}.", capabilities.Backend);
		}
		else
		{
			GE_INFO("Expected negative test: the next disjoint range cycle diagnostic is intentional.");
			if (conservativeRangeGraph.Compile())
				throw std::runtime_error("RenderGraph allowed independent disjoint subresource scheduling before backend support.");
		}

		RenderGraph usageGraph;
		GraphicsPipelineStage observedStage = GraphicsPipelineStage::All;
		GraphicsResourceAccess observedAccess = GraphicsResourceAccess::ReadWrite;
		usageGraph.SetTransitionUsageCallback([&observedStage, &observedAccess](const FrameContext&,
			const Ref<GraphicsResource>&, const GraphicsResourceUsage&, const GraphicsResourceUsage& after,
			const RenderGraph::SubresourceRange&)
		{
			observedStage = after.Stage;
			observedAccess = after.Access;
		});
		auto usageStorage = usageGraph.ImportResource("UsageIntent", RenderGraph::ResourceState::Undefined);
		usageGraph.Write(usageGraph.AddPass("ComputeUsage", [] {}), usageStorage,
			RenderGraph::ResourceState::ShaderWrite, GraphicsPipelineStage::Compute);
		usageGraph.Read(usageGraph.AddPass("FragmentUsage", [] {}), usageStorage,
			RenderGraph::ResourceState::ShaderRead, GraphicsPipelineStage::FragmentShader);
		usageGraph.Execute();
		if (observedStage != GraphicsPipelineStage::FragmentShader || observedAccess != GraphicsResourceAccess::Read)
			throw std::runtime_error("RenderGraph stage/access intent did not reach transition compilation.");
		GE_INFO("Fragment pipeline-stage intent reached compiled transitions.");

		RenderGraph invalidUsageGraph;
		auto invalidUsageResource = invalidUsageGraph.ImportResource("InvalidUsage");
		auto invalidUsagePass = invalidUsageGraph.AddPass("InvalidUsage", []() {});
		bool invalidUsageRejected = false;
		try
		{
			invalidUsageGraph.Read(invalidUsagePass, invalidUsageResource,
				RenderGraph::ResourceState::RenderTarget);
		}
		catch (const std::invalid_argument&) { invalidUsageRejected = true; }
		if (!invalidUsageRejected)
			throw std::runtime_error("RenderGraph accepted a read-only declaration for a write-only state.");

		RenderGraph invalidStageGraph;
		auto invalidStageResource = invalidStageGraph.ImportResource("InvalidStage");
		auto invalidStagePass = invalidStageGraph.AddPass("InvalidStage", []() {});
		bool invalidStageRejected = false;
		try
		{
			invalidStageGraph.Read(invalidStagePass, invalidStageResource,
				RenderGraph::ResourceState::ShaderRead, GraphicsPipelineStage::Transfer);
		}
		catch (const std::invalid_argument&) { invalidStageRejected = true; }
		if (!invalidStageRejected)
			throw std::runtime_error("RenderGraph accepted a shader state with a transfer stage.");

		RenderGraph invalidFineStageGraph;
		auto invalidFineStageResource = invalidFineStageGraph.ImportResource("InvalidFineStage");
		auto invalidFineStagePass = invalidFineStageGraph.AddPass("InvalidFineStage", []() {});
		bool invalidFineStageRejected = false;
		try
		{
			invalidFineStageGraph.Read(invalidFineStagePass, invalidFineStageResource,
				RenderGraph::ResourceState::ShaderRead, GraphicsPipelineStage::ColorOutput);
		}
		catch (const std::invalid_argument&) { invalidFineStageRejected = true; }
		if (!invalidFineStageRejected)
			throw std::runtime_error("RenderGraph accepted an output stage with a shader-read state.");

		RenderGraph invalidQueueStageGraph;
		auto invalidQueueResource = invalidQueueStageGraph.ImportResource("InvalidQueueStage");
		auto invalidQueuePass = invalidQueueStageGraph.BuildGraphicsCopyPass(
			"InvalidQueueStage", [](const Ref<CommandBuffer>&) {});
		invalidQueueStageGraph.Read(invalidQueuePass.GetHandle(), invalidQueueResource,
			RenderGraph::ResourceState::ShaderRead, GraphicsPipelineStage::Compute);
		bool invalidQueueStageRejected = false;
		try { invalidQueueStageGraph.Compile(); }
		catch (const std::invalid_argument&) { invalidQueueStageRejected = true; }
		if (!invalidQueueStageRejected)
			throw std::runtime_error("RenderGraph accepted a compute stage on a graphics pass.");

		RenderGraph invalidComputeFineStageGraph;
		auto invalidComputeFineStageResource = invalidComputeFineStageGraph.ImportResource("InvalidComputeFineStage");
		auto invalidComputeFineStagePass = invalidComputeFineStageGraph.BuildComputePass(
			"InvalidComputeFineStage", [](const Ref<CommandBuffer>&) {});
		invalidComputeFineStageGraph.Read(invalidComputeFineStagePass.GetHandle(), invalidComputeFineStageResource,
			RenderGraph::ResourceState::ShaderWrite, GraphicsPipelineStage::FragmentShader);
		bool invalidComputeFineStageRejected = false;
		try { invalidComputeFineStageGraph.Compile(); }
		catch (const std::invalid_argument&) { invalidComputeFineStageRejected = true; }
		if (!invalidComputeFineStageRejected)
			throw std::runtime_error("RenderGraph accepted a fragment stage on a compute pass.");

		RenderGraph subpassGraph;
		RenderGraph::AttachmentSpecification subpassAttachment{};
		subpassAttachment.ColorFormats = { FRAME_BUFFER_TEXTURE_FORMAT_RGBA8 };
		subpassAttachment.DepthStencilFormat = FRAME_BUFFER_TEXTURE_FORMAT_DEPTH24_STENCIL8;
		subpassAttachment.Subpasses.push_back({ { 0 }, {}, true });
		const auto subpassTarget = subpassGraph.CreateRenderTarget(
			"SubpassCapability", subpassAttachment, 16, 16);
		subpassGraph.BuildGraphicsPass("SubpassCapability", subpassTarget,
			[](const Ref<CommandBuffer>&) {});
		const bool supportsSubpasses = capabilities.Subpasses;
		bool subpassRejected = false;
		try
		{
			if (!subpassGraph.Compile())
				throw std::runtime_error("Render graph subpass capability compilation failed.");
			if (supportsSubpasses)
				subpassGraph.ExecuteGpu(GraphicsPresent::GetCommandBuffer());
		}
		catch (const std::invalid_argument&)
		{
			if (supportsSubpasses)
				throw;
			subpassRejected = true;
		}
		if (!supportsSubpasses && !subpassRejected)
			throw std::runtime_error("A backend without graph subpass support accepted subpass semantics.");
		subpassGraph.Reset();

		const auto environmentFlag = [](const char* name)
		{
			const char* value = std::getenv(name);
			return value != nullptr && value[0] == '1' && value[1] == '\0';
		};
		if (capabilities.Backend == "Vulkan" && environmentFlag("GENGINE_VULKAN_DEDICATED_QUEUES"))
		{
			if (environmentFlag("GENGINE_VULKAN_EXCLUSIVE_TRANSFER_IMAGES"))
			{
				RenderGraph invalidExclusiveImageGraph;
				const Ref<Texture2D> exclusiveImage = Texture2D::Create(
					1, 1, RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM);
				const auto exclusiveImageResource = invalidExclusiveImageGraph.ImportTexture(
					"ExclusiveTransferImage", exclusiveImage, RenderGraph::ResourceState::ShaderRead);
				const auto invalidImagePass = invalidExclusiveImageGraph.BuildComputePass(
					"InvalidExclusiveImageCompute", [](const Ref<CommandBuffer>&) {});
				invalidExclusiveImageGraph.Write(invalidImagePass.GetHandle(), exclusiveImageResource,
					RenderGraph::ResourceState::ShaderWrite, GraphicsPipelineStage::Compute);
				bool rejectedExclusiveImageCompute = false;
				try { invalidExclusiveImageGraph.ExecuteGpu(GraphicsPresent::GetCommandBuffer()); }
				catch (const std::invalid_argument& error)
				{
					rejectedExclusiveImageCompute = std::string(error.what()).find(
						"Exclusive transfer images do not support compute graph access") != std::string::npos;
				}
				if (!rejectedExclusiveImageCompute)
					throw std::runtime_error("RenderGraph accepted compute access to an exclusive transfer image.");
				GE_INFO("Exclusive transfer-image compute access was rejected before submission.");
			}

			if (environmentFlag("GENGINE_VULKAN_EXCLUSIVE_COMPUTE_BUFFERS"))
			{
				RenderGraph invalidExclusiveBufferGraph;
				const Ref<StorageBuffer> exclusiveBuffer = Graphics::GetRenderDevice().CreateStorageBuffer(16);
				const auto exclusiveBufferResource = invalidExclusiveBufferGraph.ImportStorageBuffer(
					"ExclusiveComputeBuffer", exclusiveBuffer, RenderGraph::ResourceState::ShaderWrite);
				const auto invalidBufferPass = invalidExclusiveBufferGraph.BuildTransferCopyPass(
					"InvalidExclusiveBufferTransfer", [](const Ref<CommandBuffer>&) {});
				invalidExclusiveBufferGraph.Write(invalidBufferPass.GetHandle(), exclusiveBufferResource,
					RenderGraph::ResourceState::CopyDestination, GraphicsPipelineStage::Transfer);
				bool rejectedExclusiveBufferTransfer = false;
				try { invalidExclusiveBufferGraph.ExecuteGpu(GraphicsPresent::GetCommandBuffer()); }
				catch (const std::invalid_argument& error)
				{
					rejectedExclusiveBufferTransfer = std::string(error.what()).find(
						"Exclusive compute buffers do not support transfer graph access") != std::string::npos;
				}
				if (!rejectedExclusiveBufferTransfer)
					throw std::runtime_error("RenderGraph accepted transfer access to an exclusive compute buffer.");
				GE_INFO("Exclusive compute-buffer transfer access was rejected before submission.");
			}
		}

		const float vertices[] =
		{
			 0.0f,  0.65f, 0.0f,
			 0.65f, -0.55f, 0.0f,
			-0.65f, -0.55f, 0.0f
		};

		auto shader = Shader::Create("Assets/Shaders/FrameGraphTriangle.gasset");
		for (int request = 0; request < 64; ++request)
		{
			const auto cached = Shader::Create(request % 2
				? "Assets/Shaders/./FrameGraphTriangle.gasset"
				: "Assets/Shaders/FrameGraphTriangle.gasset");
			if (cached != shader)
				throw std::runtime_error("Shader factory cache identity check failed.");
		}
		auto& device = Graphics::GetRenderDevice();
		auto material = device.CreateMaterial(shader, "FrameGraphTriangleMaterial");
		m_Color = device.CreateStorageBuffer(16);
		const float initialColor[] = { 0.95f, 0.45f, 0.12f, 1.0f };
		m_Color->SetData(sizeof(initialColor), initialColor);
		material->SetResource("ColorData", m_Color);
		auto vertexBuffer = VertexBuffer::Create(vertices, sizeof(vertices));
		m_Pipeline = device.CreateGraphicsPipeline(material, vertexBuffer);
		if (m_ConstantColorPair)
		{
			m_ConstantVertexBuffer = vertexBuffer;
			const char* paths[] = { "Assets/Shaders/PresentConstantHigh.gasset", "Assets/Shaders/PresentConstantLow.gasset" };
			for (size_t index = 0; index < m_ConstantPipelines.size(); ++index)
			{
				m_ConstantMaterials[index] = device.CreateMaterial(Shader::Create(paths[index]),
					"ConstantPresent" + std::to_string(index));
				m_ConstantPipelines[index] = device.CreateGraphicsPipeline(m_ConstantMaterials[index], vertexBuffer);
			}
			GE_INFO("Constant color-pair presentation enabled: literal shaders, no presentation color-buffer binding; original compute/offscreen work retained.");
		}
		if (m_MotionOnly)
		{
			if (std::getenv("GENGINE_EXAMPLE_NO_MOVEMENT"))
				throw std::invalid_argument("MOTION_ONLY conflicts with NO_MOVEMENT.");
			m_StablePipeline = m_Pipeline;
			m_StableMaterial = material;
			m_StableVertexBuffer = vertexBuffer;
			GE_INFO("Motion-only control: viewport motion every 30 frames; resource replacements disabled.");
		}
		m_ComputeFirstColor = device.CreateStorageBuffer(16);
		m_ComputeFirstColor->SetData(sizeof(initialColor), initialColor);
		auto computeFirstMaterial = device.CreateMaterial(shader, "ComputeFirstGraphics");
		computeFirstMaterial->SetResource("ColorData", m_ComputeFirstColor);
		m_ComputeFirstPipeline = device.CreateGraphicsPipeline(computeFirstMaterial, vertexBuffer);

		RenderGraph::AttachmentSpecification offscreenAttachment{};
		offscreenAttachment.ColorFormats = { FRAME_BUFFER_TEXTURE_FORMAT_RGBA8 };
		offscreenAttachment.DepthStencilFormat = FRAME_BUFFER_TEXTURE_FORMAT_DEPTH24_STENCIL8;
		const auto target = m_Graph.CreateRenderTarget("GraphColor", offscreenAttachment, 512, 512);
		m_Target = target;
		auto computeMaterial = device.CreateMaterial(Shader::Create("Assets/Shaders/FrameGraphColor.gasset"), "GraphCompute");
		computeMaterial->SetResource("ColorData", m_Color);
		m_ComputePipeline = device.CreateComputePipeline(computeMaterial);
		auto computeFirstComputeMaterial = device.CreateMaterial(Shader::Create("Assets/Shaders/FrameGraphColor.gasset"), "ComputeFirstCompute");
		computeFirstComputeMaterial->SetResource("ColorData", m_ComputeFirstColor);
		m_ComputeFirstComputePipeline = device.CreateComputePipeline(computeFirstComputeMaterial);
		const auto computeFirstInitial = m_Graph.GetVersion(m_Graph.ImportStorageBuffer(
			"ComputeFirstColor", m_ComputeFirstColor, RenderGraph::ResourceState::ShaderWrite));
		auto computeFirst = m_Graph.BuildComputePass("ComputeFirstColor", [this](const Ref<CommandBuffer>& command)
			{ if (m_UpdateColor) command->Compute(m_ComputeFirstComputePipeline, 0, 1, 1, 1); });
		const auto computeFirstUpdated = computeFirst.Write(computeFirstInitial,
			RenderGraph::ResourceState::ShaderWrite, GraphicsPipelineStage::Compute);
        if (std::getenv("GENGINE_EXAMPLE_DISCARD_RECORDING"))
        {
            auto discarded = Graphics::GetGraphicsCommandBuffer();
            discarded->Begin();
            Graphics::TransitionResource(discarded, m_ComputeFirstColor,
                GraphicsResourceState::ShaderWrite, GraphicsResourceState::ShaderWrite);
            discarded->End();
            // Recording alone must not publish an unsignaled resource completion.
            GE_INFO("Discarded a graphics UAV recording before the compute-first graph.");
        }
		const auto initialVersion = m_Graph.GetVersion(m_Graph.ImportStorageBuffer("ColorData", m_Color, RenderGraph::ResourceState::ShaderWrite));
		auto first = m_Graph.BuildGraphicsPass("ReadPreviousColor", target, [this](const Ref<CommandBuffer>& command) { RenderTriangle(command); });
		first.Read(initialVersion, RenderGraph::ResourceState::ShaderWrite, GraphicsPipelineStage::FragmentShader);
		auto compute = m_Graph.BuildComputePass("UpdateColor", [this](const Ref<CommandBuffer>& command)
			{ if (m_UpdateColor) command->Compute(m_ComputePipeline, 0, 1, 1, 1); });
		auto updated = compute.Write(initialVersion, RenderGraph::ResourceState::ShaderWrite, GraphicsPipelineStage::Compute);
		auto final = m_Graph.BuildGraphicsPass("ReadUpdatedColor", target, [this](const Ref<CommandBuffer>& command)
			{ RenderTriangle(command); command->Render(m_ComputeFirstPipeline, 0); });
		final.Read(updated, RenderGraph::ResourceState::ShaderWrite, GraphicsPipelineStage::FragmentShader);
		final.Read(computeFirstUpdated, RenderGraph::ResourceState::ShaderWrite, GraphicsPipelineStage::FragmentShader);
		if (m_ColorCoherence) m_ColorCoherence->Attach(m_Graph, m_Target, 512, 512);

		std::array<uint8_t, 4> sourcePixel{ 255, 0, 0, 255 };
		const std::array<uint8_t, 4> initialPixel{ 0, 0, 0, 255 };
		const std::array<uint8_t, 4> untouchedPixel{ 0, 255, 0, 255 };
		const Ref<Texture2D> rangeSource = Texture2D::Create(1, 1, sourcePixel.data(),
			static_cast<uint32_t>(sourcePixel.size()), RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM);
		const Ref<Texture2D> wrongSizeSource = Texture2D::Create(2, 1, RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM);
		const Ref<Texture2D> wrongFormatSource = Texture2D::Create(1, 1, RENDER_IMAGE_2D_FORMAT_RGBA8_SNORM);
		m_RangeArray = Texture2DArray::Create(1, 1, 2, RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM);
		m_RangeArray->SetData(initialPixel.data(), static_cast<uint32_t>(initialPixel.size()), 0);
		m_RangeArray->SetData(untouchedPixel.data(), static_cast<uint32_t>(untouchedPixel.size()), 1);
		const auto sourceResource = m_Graph.ImportTexture("SubresourceRangeSource", rangeSource,
			RenderGraph::ResourceState::ShaderRead);
		const auto rangeArrayResource = m_Graph.ImportTexture("SubresourceRangeArray", m_RangeArray,
			RenderGraph::ResourceState::ShaderRead);
		const auto copyLayerZero = m_Graph.BuildTransferCopyPass("CopyArrayLayerZero",
			[rangeSource, wrongSizeSource, wrongFormatSource, rangeArray = m_RangeArray](const Ref<CommandBuffer>& command)
			{
				auto& device = Graphics::GetRenderDevice();
				for (const auto& invalid : std::array<std::pair<Ref<Texture2D>, uint32_t>, 3>{
					std::pair{ rangeSource, 2u }, { wrongSizeSource, 0u }, { wrongFormatSource, 0u } })
				{
					bool rejected = false;
					try { device.CopyTexture2DToArrayLayer(command, invalid.first, rangeArray, invalid.second); }
					catch (const std::invalid_argument&) { rejected = true; }
					if (!rejected) throw std::runtime_error("Invalid texture-array copy was accepted.");
				}
				device.CopyTexture2DToArrayLayer(command, rangeSource, rangeArray, 0);
			}).GetHandle();
		m_Graph.Read(copyLayerZero, sourceResource, RenderGraph::ResourceState::CopySource,
			GraphicsPipelineStage::Transfer);
		m_Graph.Write(copyLayerZero, rangeArrayResource, RenderGraph::ResourceState::CopyDestination,
			GraphicsPipelineStage::Transfer, { 0, 1, 0, 1 });
		const auto layerReaders = m_Graph.BuildGraphicsPass("ArrayLayerReads", target,
			[](const Ref<CommandBuffer>&) {}).GetHandle();
		m_Graph.Read(layerReaders, rangeArrayResource, RenderGraph::ResourceState::ShaderRead,
			GraphicsPipelineStage::FragmentShader, { 0, 1, 1, 1 });
		m_Graph.Read(layerReaders, rangeArrayResource, RenderGraph::ResourceState::ShaderRead,
			GraphicsPipelineStage::FragmentShader, { 0, 1, 0, 1 });
		m_Graph.Read(layerReaders, sourceResource, RenderGraph::ResourceState::ShaderRead,
			GraphicsPipelineStage::FragmentShader);
	}

	catch (const std::exception& error)
	{
		GE_ERROR("FrameGraphTriangle initialization failed: {}",error.what());
		Log::GetClientLogger()->flush();
		throw;
	}

	void FrameGraphTriangleLayer::OnUpdate()
	{
		static const bool logStress = []()
		{
			const char* value = std::getenv("GENGINE_EXAMPLE_LOG_STRESS");
			return value && value[0] == '1' && value[1] == '\0';
		}();
		if (logStress && m_RenderCount == 30)
		{
			GE_INFO("Runtime log stress begins after {} frames.", m_RenderCount);
			auto writeRecords = [](int worker)
			{
				for (int record = 0; record < 40; ++record)
					GE_CORE_INFO("Runtime log stress worker {} record {}.", worker, record);
			};
			std::thread first(writeRecords, 1);
			std::thread second(writeRecords, 2);
			first.join();
			second.join();
			GE_INFO("Runtime log stress finished.");
		}
		static const bool syntheticResize = []()
		{
			const char* value = std::getenv("GENGINE_EXAMPLE_SYNTHETIC_RESIZE");
			return value != nullptr && value[0] == '1' && value[1] == '\0';
		}();
		if (!syntheticResize || Graphics::GetGraphicsAPI() != GRAPHICS_API_DIRECT3DX12 ||
			(m_RenderCount != 30 && m_RenderCount != 60))
			return;

		const uint32_t width = m_RenderCount == 30 ? 960 : 1280;
		const uint32_t height = m_RenderCount == 30 ? 540 : 720;
		WindowResizeEvent resize(width, height);
		Application::Get().OnEvent(resize);
		GE_INFO("Synthetic D3D12 resize requested: {}x{} after {} frames.", width, height, m_RenderCount);
	}

	void FrameGraphTriangleLayer::OnRender()
	{
		if (std::getenv("GENGINE_EXAMPLE_ALIAS_CHECK"))
		{
			try
			{
				if (!m_AliasChecks) m_AliasChecks=CreateRef<AliasChecks>();
				++m_RenderCount;
				m_AliasChecks->Tick(GraphicsPresent::GetCommandBuffer());
				m_AliasChecks->AfterTick();
			}
			catch (const std::exception& error)
			{
				GE_ERROR("Aliasing regression failed: {}",error.what());
				Log::GetClientLogger()->flush();
				throw;
			}
			return;
		}
		if (std::getenv("GENGINE_EXAMPLE_LIFETIME_CHECK"))
		{
			try
			{
				if (!m_LifetimeChecks) m_LifetimeChecks=CreateRef<LifetimeChecks>();
				++m_RenderCount;
				m_LifetimeChecks->Tick(GraphicsPresent::GetCommandBuffer());
				m_LifetimeChecks->AfterTick();
			}
			catch (const std::exception& error)
			{
				GE_ERROR("Lifetime regression failed: {}", error.what());
				Log::GetClientLogger()->flush();
				throw;
			}
			return;
		}
		static const auto colorInterval = []()
		{
			const auto* value = std::getenv("GENGINE_EXAMPLE_COLOR_INTERVAL_MS");
			if (!value) return std::chrono::milliseconds(1000);
			char* end = nullptr;
			const auto interval = std::strtoul(value, &end, 10);
			if (value[0] < '0' || value[0] > '9' || *end != '\0' || interval < 1 || interval > 60000)
				throw std::invalid_argument("Color interval must be 1 through 60000 milliseconds.");
			return std::chrono::milliseconds(interval);
		}();
		const auto now = std::chrono::steady_clock::now();
		m_UpdateColor = !m_SlowColor || now - m_LastColorUpdate >= colorInterval;
		if (m_UpdateColor)
		{
			++m_ColorUpdates;
			if (m_SlowColor)
				GE_INFO("Slow color update {} at frame {}, interval {} ms.", m_ColorUpdates,
					m_RenderCount, std::chrono::duration_cast<std::chrono::milliseconds>(now - m_LastColorUpdate).count());
			m_LastColorUpdate = now;
		}
		if ((m_RenderCount == 0 || m_RenderCount == 30 || m_RenderCount == 60) &&
			std::getenv("GENGINE_EXAMPLE_MSAA_CHECK")) RunMsaaChecks();
		if (std::getenv("GENGINE_EXAMPLE_MSAA_CHECK") && m_RenderCount < 120)
		{
			if (!m_MsaaFrameChecks) m_MsaaFrameChecks = CreateMsaaFrameChecks();
			m_MsaaFrameChecks->Run(m_RenderCount);
			if (m_RenderCount == 119) m_MsaaFrameChecks.reset();
		}
		static const bool replaceResources = std::getenv("GENGINE_EXAMPLE_NO_REPLACEMENT") == nullptr;
		static const bool moveTriangle = std::getenv("GENGINE_EXAMPLE_NO_MOVEMENT") == nullptr;
		if (m_MotionOnly && (m_Pipeline != m_StablePipeline ||
			m_Pipeline->GetMaterial() != m_StableMaterial || m_Pipeline->GetVertexBuffer() != m_StableVertexBuffer))
			throw std::runtime_error("Motion-only resource identity changed.");
		++m_RenderCount;
		if (m_MotionOnly && m_RenderCount % 30 == 0 && m_RenderCount <= 120)
			GE_INFO("Motion-only frame {}: position={}, replacements=0, stable resource identities verified.",
				m_RenderCount, (m_RenderCount / 30) % 2);
		if (m_RenderCount % 30 == 0 && replaceResources && !m_MotionOnly)
		{
			const float offset = moveTriangle ? ((m_RenderCount / 30) % 2 ? 0.15f : -0.15f) : 0.0f;
			const float vertices[] = {
				offset, 0.65f, 0.0f,
				0.65f + offset, -0.55f, 0.0f,
				-0.65f + offset, -0.55f, 0.0f
			};
			auto buffer = VertexBuffer::Create(vertices, sizeof(vertices));
			auto shader = Shader::Create("Assets/Shaders/FrameGraphTriangle.gasset");
			auto material = Material::Create(shader, "ReplacementMaterial");
			material->SetResource("ColorData", m_Color);
			m_Pipeline = GraphicsPipeline::Create(material, buffer);
			// Preserve the render-pass replacement regression from the other branch.
			auto frameBuffer = m_Graph.GetFrameBuffer(m_Target);
			frameBuffer->SetRenderPassOperation(frameBuffer->GetRenderPass()->GetSpecification().Operation);
			if (!moveTriangle && m_RenderCount <= 120)
				GE_INFO("Stationary resource replacement at frame {}.", m_RenderCount);
		}
		m_Graph.ExecuteGpu(GraphicsPresent::GetCommandBuffer());
		if (m_RenderCount == 119)
		{
			if (m_ColorCoherence) m_ColorCoherence->Verify();
			float result[4]{};
			m_Color->ReadData(sizeof(result), result);
			const float expectedRed = m_ColorUpdates % 2 ? 0.15f : 0.95f;
			if (std::abs(result[0] - expectedRed) > 0.001f || std::abs(result[1] - 0.45f) > 0.001f ||
				std::abs(result[2] - 0.12f) > 0.001f || std::abs(result[3] - 1.0f) > 0.001f)
				throw std::runtime_error("GPU graph compute readback mismatch.");
			GE_INFO("GPU graph compute readback passed after 119 frames.");
			float computeFirstResult[4]{};
			m_ComputeFirstColor->ReadData(sizeof(computeFirstResult), computeFirstResult);
			if (std::abs(computeFirstResult[0] - expectedRed) > 0.001f ||
				std::abs(computeFirstResult[1] - 0.45f) > 0.001f ||
				std::abs(computeFirstResult[2] - 0.12f) > 0.001f ||
				std::abs(computeFirstResult[3] - 1.0f) > 0.001f)
				throw std::runtime_error("Compute-first GPU graph readback mismatch.");
			GE_INFO("Compute-first GPU graph readback passed after 119 frames.");
			std::array<uint8_t, 4> copiedPixel{};
			std::array<uint8_t, 4> preservedPixel{};
			m_RangeArray->ReadLayerData(0, static_cast<uint32_t>(copiedPixel.size()), copiedPixel.data());
			m_RangeArray->ReadLayerData(1, static_cast<uint32_t>(preservedPixel.size()), preservedPixel.data());
			if (copiedPixel != std::array<uint8_t, 4>{ 255, 0, 0, 255 } ||
				preservedPixel != std::array<uint8_t, 4>{ 0, 255, 0, 255 })
				throw std::runtime_error("GPU graph texture-array layer readback mismatch.");
			GE_INFO("GPU graph texture-array layer readback passed after 119 frames.");
		}
	}

	void FrameGraphTriangleLayer::RenderTriangle(const Ref<CommandBuffer>& command)
	{
		if (!m_MotionOnly)
		{
			command->Render(m_Pipeline, 0);
			return;
		}
		const auto original = command->GetViewport();
		auto moving = original;
		// Shift command state rather than mutate GPU-visible buffer contents.
		moving.Width = std::max(1u, original.Width * 7 / 10);
		if ((m_RenderCount / 30) % 2) moving.X += original.Width - moving.Width;
		command->SetViewport(moving);
		command->Render(m_Pipeline, 0);
		command->SetViewport(original);
	}

	void FrameGraphTriangleLayer::OnPresent()
	{
		// RenderSystem imports the presentation target, records the portable
		// Present -> RenderTarget -> Present state usage, then dispatches this draw.
		if (m_AliasChecks) GraphicsPresent::Render(m_AliasChecks->PresentPipeline(),0);
		else if (m_LifetimeChecks) GraphicsPresent::Render(m_LifetimeChecks->PresentPipeline(),0);
		else if (m_ConstantColorPair)
		{
			const auto index = m_ColorUpdates % 2;
			auto& pipeline = m_ConstantPipelines[index];
			if (pipeline->GetMaterial() != m_ConstantMaterials[index] || pipeline->GetVertexBuffer() != m_ConstantVertexBuffer)
				throw std::runtime_error("Constant presentation resource identity changed.");
			GraphicsPresent::Render(pipeline, 0);
			++m_ConstantDrawCounts[index];
			if (m_RenderCount == 120)
				GE_INFO("Constant color-pair presentation verified: high={}, low={}, stable resources; original color updates={}.",
					m_ConstantDrawCounts[0], m_ConstantDrawCounts[1], m_ColorUpdates);
		}
		else RenderTriangle(GraphicsPresent::GetCommandBuffer());
		static const uint64_t frameLimit = []()
		{
			const auto* value = std::getenv("GENGINE_EXAMPLE_FRAME_LIMIT");
			return value ? std::strtoull(value, nullptr, 10) : 0ull;
		}();
		static const double secondsLimit = []()
		{
			const auto* value = std::getenv("GENGINE_EXAMPLE_SECONDS");
			return value ? std::strtod(value, nullptr) : 0.0;
		}();
		static const auto firstFrameTime = std::chrono::steady_clock::now();
		const auto elapsedSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - firstFrameTime).count();
		if ((frameLimit && m_RenderCount >= frameLimit) ||
			(secondsLimit > 0.0 && elapsedSeconds >= secondsLimit))
		{
            if (std::getenv("GENGINE_EXAMPLE_RESOURCE_CHECK") && HasResourcePack())
            {
                if (std::filesystem::exists("Assets")) throw std::runtime_error("Asset extraction appeared during rendering.");
                GE_INFO("Resource archive check passed at shutdown: no extracted Assets; writable cache and logs remain separate.");
            }
			GE_INFO("FrameGraphTriangle completed {} frames; requesting normal shutdown.", m_RenderCount);
			if (m_LifetimeChecks) m_LifetimeChecks->Finish();
			if (m_AliasChecks) m_AliasChecks->Finish();
			Application::Get().Close();
		}
	}
}
