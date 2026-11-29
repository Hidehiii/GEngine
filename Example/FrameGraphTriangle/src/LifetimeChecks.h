#pragma once
#include <GEngine.h>
#include <GEngine/Graphics/GraphicsAPI.h>
#include <stdexcept>
#include <GEngine/Renderer/RenderGraph.h>
#include <fstream>
#include <algorithm>

namespace GEngine
{
    inline void CheckLifetimeRecording()
    {
        auto& device = Graphics::GetRenderDevice();
        auto resource = device.CreateStorageBuffer(16);
        std::weak_ptr<StorageBuffer> weak = resource;
        const auto initialSerial=device.PollLifetimeDiagnostics().SubmittedSerial;
        auto command = Graphics::GetGraphicsCommandBuffer();
        command->Begin();
        const GraphicsResourceUsage before{ GraphicsResourceState::ShaderWrite };
        const GraphicsResourceUsage after{ GraphicsResourceState::CopySource };
        Graphics::TransitionResource(command, resource, before, after);
        resource.reset();
        const bool retained = !weak.expired();
        if (!retained && !device.PollLifetimeDiagnostics().ImmediateExecution)
        {
            GE_ERROR("Lifetime recording regression: barrier-only storage-buffer owner expired before submission.");
            Log::GetClientLogger()->flush();
            // Reset the invalidated recording without ending or submitting it.
            command->Begin();
            command->End();
            throw std::runtime_error("Barrier-only recording did not retain its resource owner.");
        }
        command->End();
        command->Begin();
        command->End();
        if (!weak.expired()) throw std::runtime_error("Discarded recording leaked its resource owner.");
        if (device.PollLifetimeDiagnostics().SubmittedSerial!=initialSerial)
            throw std::runtime_error("Discarded recording published a submission serial.");
        resource = device.CreateStorageBuffer(16);
        command->Begin();
        Graphics::TransitionResource(command, resource, GraphicsResourceState::ShaderWrite, GraphicsResourceState::CopySource);
        command->End();
        command->Begin();
        command->End();
        resource.reset();
        for (int kind=0;kind<4;++kind)
        {
            RenderGraph graph;
            RenderGraph::ResourceHandle handle;
            const auto destination=kind>=2 ? GraphicsResourceState::ShaderWrite : GraphicsResourceState::CopyDestination;
            if (kind==0) handle=graph.CreateTransientTexture2D("DiscardTexture",{4,4});
            else if (kind==1) handle=graph.CreateTransientTexture2DArray("DiscardArray",{4,4,2});
            else if (kind==2) handle=graph.CreateTransientStorageBuffer("DiscardBuffer",{16});
            else handle=graph.CreateTransientStorageImage("DiscardImage",{4,4});
            const auto writer=graph.AddPass("DeclaredWriter",[]{});
            graph.Write(writer,handle,destination);
            if (!graph.Compile() || !graph.Compile()) throw std::runtime_error("Transient discard compile failed.");
            auto object=graph.GetResource(handle);
            std::weak_ptr<GraphicsResource> probe=object;
            const auto serial=device.PollLifetimeDiagnostics().SubmittedSerial;
            command->Begin();
            const GraphicsResourceUsage initial{GraphicsResourceState::Undefined};
            const GraphicsResourceUsage final{destination};
            if (kind==2) Graphics::TransitionResource(command,object,initial,final);
            else Graphics::TransitionResource(command,object,initial,final,{0,1,0,1});
            graph.Reset();
            object.reset();
            if (probe.expired() && !device.PollLifetimeDiagnostics().ImmediateExecution)
                throw std::runtime_error("Transient recording lost owner after graph reset.");
            command->End();
            command->Begin();
            command->End();
            if (!probe.expired()) throw std::runtime_error("Transient discarded owner did not retire.");
            if (device.PollLifetimeDiagnostics().SubmittedSerial!=serial)
                throw std::runtime_error("Transient discard published a submission serial.");
        }
        GE_INFO("Lifetime recording/discard owner check passed.");
    }

    class LifetimeChecks
    {
        struct Recording
        {
            Ref<ComputePipeline> Compute;
            Ref<GraphicsPipeline> Draw;
        };
    public:
        LifetimeChecks()
        {
            auto& device = Graphics::GetRenderDevice();
            if (std::getenv("GENGINE_EXAMPLE_POOL_CHECK"))
                m_Pool=CreateRef<RenderGraphResourcePool>(device,96,1024*1024);
            m_ComputeShader = Shader::Create("Assets/Shaders/LifetimeCompute.gasset");
            m_DrawShader = Shader::Create("Assets/Shaders/LifetimeDraw.gasset");
            const float vertices[] = { -1,-1,0, 3,-1,0, -1,3,0 };
            m_Vertices = VertexBuffer::Create(vertices, sizeof(vertices));
            m_Present = device.CreateGraphicsPipeline(device.CreateMaterial(
                Shader::Create("Assets/Shaders/PresentConstantHigh.gasset"), "LifetimeFixedDisplay"), m_Vertices);
            std::array<uint8_t, 4*4*4> pixels{};
            for (size_t i=0; i<pixels.size(); i+=4)
            { pixels[i]=17; pixels[i+1]=83; pixels[i+2]=149; pixels[i+3]=255; }
            m_Source = device.CreateTexture2D(4,4,pixels.data(),static_cast<uint32_t>(pixels.size()),RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM);
            m_Stats.open("Logs/Lifetime.csv");
            if (!m_Stats) throw std::runtime_error("Cannot write lifetime statistics.");
            m_Stats << "generation,epoch,live_probes,submitted,completed,pending,retired,tracking_fences,allocation_stats,allocations,bytes\n";
            const auto* value = std::getenv("GENGINE_LIFETIME_EPOCHS");
            if (value)
            {
                char* end=nullptr;
                const auto count=std::strtoul(value,&end,10);
                if (!*value || *end || count<3 || count>200) throw std::invalid_argument("Lifetime epochs require 3..200.");
                m_EpochLimit=static_cast<uint32_t>(count);
            }
            // A bounded diagnostic checkpoint, not a normal-frame lifetime fix.
            device.GetQueue(COMMAND_BUFFER_TYPE_GRAPHICS).WaitForIdle();
            RecycleCommands();
            device.GetQueue(COMMAND_BUFFER_TYPE_GRAPHICS).WaitForIdle();
            m_Baseline=device.PollLifetimeDiagnostics();
            GE_INFO("Lifetime diagnostics: immediate={}, serials={}, allocationStats={}, baseline allocations={}.",
                m_Baseline.ImmediateExecution,m_Baseline.SubmissionSerialsAvailable,m_Baseline.AllocationStatsAvailable,m_Baseline.NativeAllocations);
        }

        Ref<GraphicsPipeline>& PresentPipeline() { return m_Present; }

        void Tick(const Ref<CommandBuffer>& completion)
        {
            m_RecordedThisTick=false;
            if (m_Epoch==m_EpochLimit) return;
            auto& device=Graphics::GetRenderDevice();
            RenderGraph graph;
            if (m_Pool) graph.SetResourcePool(m_Pool);
            const uint32_t size=m_Generation%2 ? 8 : 4;
            RenderGraph::AttachmentSpecification attachment{};
            attachment.ColorFormats={FRAME_BUFFER_TEXTURE_FORMAT_RGBA8};
            const auto target=graph.CreateRenderTarget("LifetimeTarget",attachment,size,size);
            const auto buffer=graph.CreateTransientStorageBuffer("LifetimeBuffer",{16});
            const auto image=graph.CreateTransientStorageImage("LifetimeImage",{4,4});
            const auto array=graph.CreateTransientTexture2DArray("LifetimeArray",{4,4,1});
            const auto source=graph.ImportTexture("LifetimeSource",m_Source,m_Generation ? GraphicsResourceState::CopySource : GraphicsResourceState::ShaderRead);
            auto state=CreateRef<Recording>();
            auto copy=graph.BuildTransferCopyPass("LifetimeSeedCopy",[&graph,source,array](const Ref<CommandBuffer>& command)
            {
                auto destination=std::dynamic_pointer_cast<Texture2DArray>(graph.GetResource(array));
                Graphics::GetRenderDevice().CopyTexture2DToArrayLayer(command,graph.GetTexture2D(source),destination,0);
            }).GetHandle();
            graph.Read(copy,source,GraphicsResourceState::CopySource,GraphicsPipelineStage::Transfer);
            graph.Write(copy,array,GraphicsResourceState::CopyDestination,GraphicsPipelineStage::Transfer);
            const auto compute=graph.BuildComputePass("LifetimeCompute",[state](const Ref<CommandBuffer>& command)
                { command->Compute(state->Compute,0,1,1,1); }).GetHandle();
            graph.Write(compute,buffer,GraphicsResourceState::ShaderWrite,GraphicsPipelineStage::Compute);
            graph.Write(compute,image,GraphicsResourceState::ShaderWrite,GraphicsPipelineStage::Compute);
            const auto draw=graph.BuildGraphicsPass("LifetimeDraw",target,[state](const Ref<CommandBuffer>& command)
                { command->Render(state->Draw,0); }).GetHandle();
            graph.Read(draw,buffer,GraphicsResourceState::ShaderWrite,GraphicsPipelineStage::FragmentShader);
            graph.Read(draw,image,GraphicsResourceState::ShaderWrite,GraphicsPipelineStage::FragmentShader);
            auto output=device.CreateTexture2DArray(size,size,1,RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM);
            const auto outputHandle=graph.ImportTexture("LifetimeReadback",output,GraphicsResourceState::ShaderRead);
            const auto color=graph.GetColorAttachment(target);
            const auto archive=graph.BuildTransferCopyPass("LifetimeArchive",[&graph,color,output](const Ref<CommandBuffer>& command)
                { Graphics::GetRenderDevice().CopyTexture2DToArrayLayer(command,graph.GetTexture2D(color),output,0); }).GetHandle();
            graph.Read(archive,color,GraphicsResourceState::CopySource,GraphicsPipelineStage::Transfer);
            graph.Write(archive,outputHandle,GraphicsResourceState::CopyDestination,GraphicsPipelineStage::Transfer);
            const auto readable=graph.BuildGraphicsCopyPass("LifetimeReadable",[](const Ref<CommandBuffer>&){}).GetHandle();
            graph.Read(readable,array,GraphicsResourceState::ShaderRead,GraphicsPipelineStage::FragmentShader);
            graph.Read(readable,outputHandle,GraphicsResourceState::ShaderRead,GraphicsPipelineStage::FragmentShader);
            if (!graph.Compile() || !graph.Compile()) throw std::runtime_error("Lifetime repeated compile failed.");
            const auto lifetime=graph.GetResourceLifetime(buffer);
            if (lifetime.FirstUse!=compute || lifetime.LastUse!=draw) throw std::runtime_error("Lifetime metadata mismatch.");
            auto storage=graph.GetStorageBuffer(buffer);
            auto storageImage=graph.GetStorageImage(image);
            auto computeMaterial=device.CreateMaterial(m_ComputeShader,"LifetimeCompute");
            const float red=float(m_Generation%6+1)/8.0f;
            const int expectedRed=static_cast<int>(std::round(red*255.0f));
            computeMaterial->SetConstant<Vector4>("GenerationColor",Vector4{red,.5f,.75f,1});
            computeMaterial->SetResource("ColorData",storage);
            computeMaterial->SetResource("ImageData",storageImage);
            state->Compute=device.CreateComputePipeline(computeMaterial);
            auto drawMaterial=device.CreateMaterial(m_DrawShader,"LifetimeDraw");
            drawMaterial->SetResource("ColorData",storage);
            drawMaterial->SetResource("ImageData",storageImage);
            state->Draw=device.CreateGraphicsPipeline(drawMaterial,m_Vertices);
            auto seed=std::dynamic_pointer_cast<Texture2DArray>(graph.GetResource(array));
            auto framebuffer=graph.GetFrameBuffer(target);
            auto view=graph.GetTexture2D(color);
            if (m_Pool && device.GetQueueOwnershipKind(storage)==RenderDevice::QueueOwnershipKind::None)
                graph.Read(readable,buffer,GraphicsResourceState::ShaderRead,GraphicsPipelineStage::FragmentShader);
            Track(storage); Track(storageImage); Track(seed); Track(framebuffer); Track(view);
            Track(computeMaterial); Track(drawMaterial); Track(state->Compute); Track(state->Draw); Track(output);
            const auto resourceBefore=graph.GetStorageBuffer(buffer);
            if (!graph.Compile() || graph.GetStorageBuffer(buffer)!=resourceBefore)
                throw std::runtime_error("Lifetime recompile unexpectedly replaced resources.");
            auto lateOutput=device.CreateTexture2DArray(size,size,1,RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM);
            if (!m_Generation) GE_INFO("Lifetime first generation: resources ready.");
            graph.ExecuteGpu(completion);
            if (!m_Generation) GE_INFO("Lifetime first generation: primary graph submitted.");
            graph.Reset();
            m_Readbacks.push_back({output,size,false,expectedRed});
            m_Readbacks.push_back({seed,4,true});
            // A borrowed view is deliberately carried into a later graph submission.
            m_HeldView=view;
            m_HeldFramebuffer=framebuffer;
            if (!m_Pool || m_Generation%2)
            {
            RenderGraph later;
            const auto borrowed=later.ImportTexture("RetainedAttachment",m_HeldView,GraphicsResourceState::CopySource);
            const auto lateDestination=later.ImportTexture("RetainedReadback",lateOutput,GraphicsResourceState::ShaderRead);
            const auto lateCopy=later.BuildTransferCopyPass("RetainedAttachmentCopy",[this,lateOutput](const Ref<CommandBuffer>& command)
                { Graphics::GetRenderDevice().CopyTexture2DToArrayLayer(command,m_HeldView,lateOutput,0); }).GetHandle();
            later.Read(lateCopy,borrowed,GraphicsResourceState::CopySource,GraphicsPipelineStage::Transfer);
            later.Write(lateCopy,lateDestination,GraphicsResourceState::CopyDestination,GraphicsPipelineStage::Transfer);
            const auto lateReadable=later.BuildGraphicsCopyPass("RetainedReadable",[](const Ref<CommandBuffer>&){}).GetHandle();
            later.Read(lateReadable,lateDestination,GraphicsResourceState::ShaderRead,GraphicsPipelineStage::FragmentShader);
            // Importing the view deliberately invalidates this target's reuse.
            later.ExecuteGpu(completion);
            if (!m_Generation) GE_INFO("Lifetime first generation: retained-view graph submitted.");
            later.Reset();
            Track(lateOutput);
            m_Readbacks.push_back({lateOutput,size,false,expectedRed});
            }
            m_LastBuffer=storage;
            m_LastImage=storageImage;
            m_RecordedThisTick=true;
            ++m_Generation;
            const auto stats=device.PollLifetimeDiagnostics();
            uint64_t live=0;
            for (const auto& weak:m_Weak) if (!weak.expired()) ++live;
            if (stats.PendingSubmissions>512 || stats.PendingRetirements>4096)
                throw std::runtime_error("Lifetime submission/retirement backlog exceeded diagnostic bound.");
            m_Stats << m_Generation << ',' << m_Epoch << ',' << live << ',' << stats.SubmittedSerial << ','
                << stats.CompletedSerial << ',' << stats.PendingSubmissions << ',' << stats.PendingRetirements << ','
                << stats.TrackingFenceObjects << ',' << stats.AllocationStatsAvailable << ',' << stats.NativeAllocations << ',' << stats.AllocationBytes << '\n';
            // Locals/callbacks must disappear before weak-owner drain assertions.
        }

        void AfterTick()
        {
            if (m_RecordedThisTick && !Graphics::GetRenderDevice().PollLifetimeDiagnostics().ImmediateExecution &&
                (m_LastBuffer.expired() || m_LastImage.expired()))
                throw std::runtime_error("Submitted generation lost storage resource owners before command reuse.");
            if (m_Generation && m_Generation%32==0 && m_Epoch<m_EpochLimit) Drain();
        }

        void Finish()
        {
            if (m_Epoch!=m_EpochLimit) throw std::runtime_error("Lifetime run ended before all epochs completed.");
            GE_INFO("Lifetime regression passed: {} generations, {} epochs, recording/discard, reset/recompile, compute/image, transfer copies and retained-view outputs verified.",m_Generation,m_Epoch);
            if (m_Pool)
            {
                const auto stats=m_Pool->Poll();
                if (stats.Reuses<m_Generation/2 || stats.Creations>=uint64_t(m_Generation)*4 ||
                    !stats.ReusesByKind[1] || !stats.ReusesByKind[2] || !stats.ReusesByKind[3] || !stats.ReusesByKind[4])
                    throw std::runtime_error("Pool workload did not demonstrate all expected reuse paths.");
                GE_INFO("Pool regression passed: creations={}, reuses={}, evictions={}, arrays={}, buffers={}, images={}, targets={}.",
                    stats.Creations,stats.Reuses,stats.Evictions,stats.ReusesByKind[1],stats.ReusesByKind[2],stats.ReusesByKind[3],stats.ReusesByKind[4]);
                std::weak_ptr<RenderGraphResourcePool> weak;
                {
                    auto& device=Graphics::GetRenderDevice();
                    auto pool=CreateRef<RenderGraphResourcePool>(device,2,4096);
                    weak=pool;
                    RenderGraph graph;
                    graph.SetResourcePool(pool);
                    auto handle=graph.CreateTransientStorageBuffer("ShutdownLease",{16});
                    graph.Write(graph.AddPass("DeclaredWriter",[]{}),handle,GraphicsResourceState::ShaderWrite);
                    if (!graph.Compile()) throw std::runtime_error("Pool shutdown probe compile failed.");
                    auto resource=graph.GetStorageBuffer(handle);
                    resource->InvalidateTransientReuse();
                    auto command=Graphics::GetGraphicsCommandBuffer();
                    command->Begin();
                    Graphics::TransitionResource(command,resource,GraphicsResourceState::ShaderWrite,GraphicsResourceState::ShaderWrite);
                    command->End();
                    graph.Reset();
                }
                if (Graphics::GetRenderDevice().PollLifetimeDiagnostics().ImmediateExecution ? !weak.expired() : weak.expired())
                    throw std::runtime_error("Pool shutdown probe has unexpected recording ownership.");
                GE_INFO("Pool shutdown lease probe armed; deferred recording outlives caller and pool references.");
            }
        }

    private:
        template<class T> void Track(const Ref<T>& object) { m_Weak.emplace_back(object); }
        static void RecycleCommands()
        {
            const auto count=Graphics::GetCommandBufferCount()*Graphics::GetFrameCount();
            for (uint32_t i=0;i<count;++i)
                for (auto command:{Graphics::GetGraphicsCommandBuffer(),Graphics::GetComputeCommandBuffer(),Graphics::GetTransferCommandBuffer()})
                { command->Begin(); command->End(); }
        }
        void Drain()
        {
            auto& device=Graphics::GetRenderDevice();
            device.GetQueue(COMMAND_BUFFER_TYPE_GRAPHICS).WaitForIdle();
            for (const auto& sample:m_Readbacks)
            {
                std::vector<uint8_t> bytes(sample.Size*sample.Size*4);
                sample.Pixels->ReadLayerData(0,static_cast<uint32_t>(bytes.size()),bytes.data());
                const std::array<int,4> expected=sample.Seed ? std::array<int,4>{17,83,149,255} : std::array<int,4>{sample.Red,128,191,255};
                for (size_t i=0;i<bytes.size();++i)
                    if (std::abs(int(bytes[i])-expected[i%4])>1) throw std::runtime_error("Lifetime GPU reference output mismatch.");
            }
            m_Readbacks.clear();
            RecycleCommands();
            if (m_HeldFramebuffer.expired()) throw std::runtime_error("Retained attachment view lost framebuffer ownership.");
            m_HeldView.reset();
            if (m_Pool)
            {
                const auto poolStats=m_Pool->Poll();
                if (poolStats.Cached>96 || poolStats.EstimatedBytes>1024*1024 || poolStats.Active)
                    throw std::runtime_error("Pool did not remain within the configured cache/lease limits.");
                GE_INFO("Pool epoch {}: creations={}, reuses={}, cached={}, retiring={}, bytes={}.",
                    m_Epoch+1,poolStats.Creations,poolStats.Reuses,poolStats.Cached,poolStats.Retiring,poolStats.EstimatedBytes);
                if (m_Epoch+1==m_EpochLimit) m_Pool->Clear();
            }
            device.GetQueue(COMMAND_BUFFER_TYPE_GRAPHICS).WaitForIdle();
            if (m_Pool && m_Epoch+1==m_EpochLimit)
            {
                const auto poolStats=m_Pool->Poll();
                if (poolStats.Cached || poolStats.Retiring || poolStats.Active)
                    throw std::runtime_error("Pool final eviction did not drain.");
            }
            const auto stats=device.PollLifetimeDiagnostics();
            for (const auto& weak:m_Weak) if (!weak.expired()) throw std::runtime_error("Lifetime owner remained after diagnostic drain.");
            if (stats.PendingSubmissions || stats.PendingRetirements ||
                (stats.SubmissionSerialsAvailable && stats.SubmittedSerial!=stats.CompletedSerial))
                throw std::runtime_error("Lifetime native retirement did not drain.");
            if (stats.AllocationStatsAvailable && (!m_Pool || m_Epoch+1==m_EpochLimit) && stats.NativeAllocations!=m_Baseline.NativeAllocations)
            {
                GE_ERROR("Lifetime allocation mismatch: baseline={} ({} bytes), drained={} ({} bytes).",
                    m_Baseline.NativeAllocations,m_Baseline.AllocationBytes,stats.NativeAllocations,stats.AllocationBytes);
                throw std::runtime_error("Lifetime native allocations failed to return to baseline.");
            }
            m_Weak.clear();
            ++m_Epoch;
            m_Stats.flush();
            if (!m_Stats) throw std::runtime_error("Lifetime statistics write failed.");
            GE_INFO("Lifetime epoch {} drained: probes=0, pending=0, retired=0, allocationsAvailable={}, allocations={}, trackingFences={}.",
                m_Epoch,stats.AllocationStatsAvailable,stats.NativeAllocations,stats.TrackingFenceObjects);
        }
        struct Readback { Ref<Texture2DArray> Pixels; uint32_t Size; bool Seed; int Red=0; };
        Ref<Shader> m_ComputeShader,m_DrawShader;
        Ref<RenderGraphResourcePool> m_Pool;
        Ref<VertexBuffer> m_Vertices;
        Ref<GraphicsPipeline> m_Present;
        Ref<Texture2D> m_Source,m_HeldView;
        std::weak_ptr<FrameBuffer> m_HeldFramebuffer;
        std::weak_ptr<StorageBuffer> m_LastBuffer;
        std::weak_ptr<StorageImage2D> m_LastImage;
        std::vector<Readback> m_Readbacks;
        std::vector<std::weak_ptr<void>> m_Weak;
        RenderDevice::LifetimeDiagnostics m_Baseline;
        std::ofstream m_Stats;
        uint32_t m_Generation=0,m_Epoch=0,m_EpochLimit=3;
        bool m_RecordedThisTick=false;
    };
}
