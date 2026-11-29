#pragma once

#include <GEngine.h>
#include <GEngine/Renderer/RenderGraph.h>
#include <array>
#include <cstdlib>
#include <stdexcept>
#include <vector>

namespace GEngine
{
    class ExampleColorCoherence final
    {
        struct Archive
        {
            Ref<Texture2DArray> Pixels;
            uint32_t Width = 0, Height = 0, Count = 0;
        };
    public:
        static Ref<ExampleColorCoherence> CreateIfEnabled()
        {
            return std::getenv("GENGINE_EXAMPLE_COLOR_COHERENCE_CHECK")
                ? CreateRef<ExampleColorCoherence>() : nullptr;
        }

        void Attach(RenderGraph& graph, RenderGraph::TargetHandle target, uint32_t width, uint32_t height)
        {
            auto archive = CreateRef<Archive>();
            archive->Width = width;
            archive->Height = height;
            archive->Pixels = Graphics::GetRenderDevice().CreateTexture2DArray(
                width, height, 64, RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM);
            m_Archives.push_back(archive);
            const auto source = graph.GetColorAttachment(target);
            const auto destination = graph.ImportTexture("CoherenceArchive", archive->Pixels,
                RenderGraph::ResourceState::ShaderRead);
            auto* graphOwner = &graph;
            const auto copy = graph.BuildGraphicsCopyPass("ArchiveTriangleColor",
                [archive, graphOwner, source](const Ref<CommandBuffer>& command)
                {
                    if (archive->Count >= 64) return;
                    Graphics::GetRenderDevice().CopyTexture2DToArrayLayer(command,
                        graphOwner->GetTexture2D(source), archive->Pixels, archive->Count++);
                    if (archive->Count == 1 || archive->Count % 16 == 0)
                    {
                        GE_INFO("Color coherence archive recorded {} frames ({}x{}).", archive->Count, archive->Width, archive->Height);
                        Log::GetClientLogger()->flush();
                    }
                }).GetHandle();
            graph.Read(copy, source, RenderGraph::ResourceState::CopySource, GraphicsPipelineStage::Transfer);
            graph.Write(copy, destination, RenderGraph::ResourceState::CopyDestination, GraphicsPipelineStage::Transfer);
            const auto readable = graph.BuildGraphicsCopyPass("ArchiveTriangleReadable",
                [](const Ref<CommandBuffer>&) {}).GetHandle();
            graph.Read(readable, source, RenderGraph::ResourceState::ShaderRead, GraphicsPipelineStage::FragmentShader);
            graph.Read(readable, destination, RenderGraph::ResourceState::ShaderRead, GraphicsPipelineStage::FragmentShader);
        }

        void Verify()
        {
            if (m_Verified) return;
            GE_INFO("Color coherence archive readback begins.");
            Log::GetClientLogger()->flush();
            try { VerifyArchives(); }
            catch (const std::exception& error)
            {
                GE_ERROR("Triangle color coherence failed: {}", error.what());
                Log::GetClientLogger()->flush();
                throw;
            }
        }
    private:
        void VerifyArchives()
        {
            uint32_t frames = 0;
            uint64_t checkedPixels = 0;
            for (const auto& archive : m_Archives)
            {
                std::vector<uint8_t> pixels(archive->Width * archive->Height * 4);
                for (uint32_t layer = 0; layer < archive->Count; ++layer)
                {
                    archive->Pixels->ReadLayerData(layer, static_cast<uint32_t>(pixels.size()), pixels.data());
                    const size_t center = ((archive->Height / 2) * archive->Width + archive->Width / 2) * 4;
                    const std::array<uint8_t, 4> reference{pixels[center], pixels[center+1], pixels[center+2], pixels[center+3]};
                    if (reference[1] < 50 || reference[2] < 5)
                        throw std::runtime_error("Color coherence probe missed the triangle.");
                    uint64_t colored = 0;
                    for (size_t pixel = 0; pixel < pixels.size(); pixel += 4)
                    {
                        bool background = true;
                        for (size_t channel = 0; channel < 4; ++channel)
                            background &= std::abs(int(pixels[pixel+channel]) - int(pixels[channel])) <= 1;
                        if (background) continue;
                        ++colored;
                        bool matches = true;
                        for (size_t channel = 0; channel < 4; ++channel)
                            matches &= std::abs(int(pixels[pixel+channel]) - int(reference[channel])) <= 1;
                        if (!matches)
                            throw std::runtime_error("Triangle color split: archive=" + std::to_string(frames) +
                                " pixel=" + std::to_string(pixel / 4) + " red=" + std::to_string(pixels[pixel]) +
                                " reference=" + std::to_string(reference[0]));
                    }
                    if (colored < archive->Width * archive->Height / 10)
                        throw std::runtime_error("Color coherence probe captured insufficient triangle coverage.");
                    checkedPixels += colored;
                    ++frames;
                }
            }
            if (frames < 32) throw std::runtime_error("Color coherence probe requires at least 32 captured frames.");
            GE_INFO("Triangle color coherence passed: {} archived frames, {} colored pixels; no per-frame CPU readback.", frames, checkedPixels);
            m_Verified = true;
        }
        std::vector<Ref<Archive>> m_Archives;
        bool m_Verified = false;
    };
}
