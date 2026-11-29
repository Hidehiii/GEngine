#pragma once
#include <GEngine.h>
#include <GEngine/Renderer/RenderGraph.h>
#include <array>
#include <fstream>
#include <stdexcept>

namespace GEngine
{
    class AliasChecks
    {
        struct Programs { Ref<ComputePipeline> Compute; Ref<GraphicsPipeline> Draw; };
        struct Sample { Ref<Texture2DArray> Pixels; uint32_t Size; std::array<int,4> Expected; };
    public:
        AliasChecks()
        {
            auto& device=Graphics::GetRenderDevice();
            m_Supported=Graphics::GetCapabilities().StorageBufferMemoryAliasing;
            CheckContracts();
            const float vertices[]={-1,-1,0,3,-1,0,-1,3,0};
            m_Vertices=device.CreateVertexBuffer(vertices,sizeof(vertices),0,VERTEX_TOPOLOGY_TRIANGLE);
            m_Present=device.CreateGraphicsPipeline(device.CreateMaterial(Shader::Create("Assets/Shaders/PresentConstantHigh.gasset"),"AliasFixedDisplay"),m_Vertices);
            if (!m_Supported) return;
            m_ComputeShader=Shader::Create("Assets/Shaders/AliasWrite.gasset");
            m_DrawShader=Shader::Create("Assets/Shaders/FrameGraphTriangle.gasset");
            if (const auto* text=std::getenv("GENGINE_ALIAS_EPOCHS"))
            {
                char* end=nullptr;
                const auto count=std::strtoul(text,&end,10);
                if (!*text || *end || count<3 || count>100) throw std::invalid_argument("Alias epochs require 3..100.");
                m_EpochLimit=static_cast<uint32_t>(count);
            }
            m_Statistics.open("Logs/Aliasing.csv");
            if (!m_Statistics) throw std::runtime_error("Cannot open alias statistics.");
            m_Statistics<<"generation,pairs,resources,bytes,separate_bytes,allocations,pending,retired\n";
            device.GetQueue(COMMAND_BUFFER_TYPE_GRAPHICS).WaitForIdle();
            Recycle();
            device.GetQueue(COMMAND_BUFFER_TYPE_GRAPHICS).WaitForIdle();
            m_Baseline=device.PollLifetimeDiagnostics();
        }
        Ref<GraphicsPipeline>& PresentPipeline() { return m_Present; }
        void Tick(const Ref<CommandBuffer>& completion)
        {
            if (!m_Supported || m_Epoch==m_EpochLimit) return;
            auto& device=Graphics::GetRenderDevice();
            RenderGraph graph;
            const uint32_t size=m_Generation%2 ? 8 : 4;
            const auto a=graph.CreateTransientStorageBuffer("AliasA",{m_Generation%2 ? 32u : 16u});
            const auto b=graph.CreateAliasedStorageBuffer("AliasB",{m_Generation%2 ? 32u : 16u},a);
            RenderGraph::AttachmentSpecification spec;
            spec.ColorFormats={FRAME_BUFFER_TEXTURE_FORMAT_RGBA8};
            auto first=CreateRef<Programs>(),second=CreateRef<Programs>();
            std::array<Ref<Programs>,2> programs{first,second};
            std::array<RenderGraph::ResourceHandle,2> handles{a,b};
            std::array<Ref<Texture2DArray>,2> outputs;
            std::array<RenderGraph::ResourceHandle,2> outputHandles;
            RenderGraph::PassHandle firstDraw=RenderGraph::InvalidPass;
            for (size_t index=0;index<2;++index)
            {
                const auto target=graph.CreateRenderTarget("AliasTarget"+std::to_string(index),spec,size,size);
                const auto compute=graph.BuildComputePass("AliasWrite"+std::to_string(index),[program=programs[index]](const Ref<CommandBuffer>& command)
                    { command->Compute(program->Compute,0,1,1,1); }).GetHandle();
                graph.Write(compute,handles[index],GraphicsResourceState::ShaderWrite,GraphicsPipelineStage::Compute);
                if (index) graph.AddDependency(compute,firstDraw);
                const auto draw=graph.BuildGraphicsPass("AliasDraw"+std::to_string(index),target,[program=programs[index]](const Ref<CommandBuffer>& command)
                    { command->Render(program->Draw,0); }).GetHandle();
                graph.Read(draw,handles[index],GraphicsResourceState::ShaderWrite,GraphicsPipelineStage::FragmentShader);
                if (!index) firstDraw=draw;
                outputs[index]=device.CreateTexture2DArray(size,size,1,RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM);
                outputHandles[index]=graph.ImportTexture("AliasOutput"+std::to_string(index),outputs[index],GraphicsResourceState::ShaderRead);
                const auto color=graph.GetColorAttachment(target);
                const auto archive=graph.BuildTransferCopyPass("AliasArchive"+std::to_string(index),[&graph,color,output=outputs[index]](const Ref<CommandBuffer>& command)
                    { Graphics::GetRenderDevice().CopyTexture2DToArrayLayer(command,graph.GetTexture2D(color),output,0); }).GetHandle();
                graph.Read(archive,color,GraphicsResourceState::CopySource,GraphicsPipelineStage::Transfer);
                graph.Write(archive,outputHandles[index],GraphicsResourceState::CopyDestination,GraphicsPipelineStage::Transfer);
            }
            const auto readable=graph.BuildGraphicsCopyPass("AliasReadbackReady",[](const Ref<CommandBuffer>&){}).GetHandle();
            for (auto handle:outputHandles) graph.Read(readable,handle,GraphicsResourceState::ShaderRead,GraphicsPipelineStage::FragmentShader);
            if (!graph.Compile() || !graph.Compile()) throw std::runtime_error("Alias GPU graph compile failed.");
            auto root=graph.GetStorageBuffer(a),successor=graph.GetStorageBuffer(b);
            const auto stats=graph.GetAliasingStatistics();
            if (root==successor || !root->IsMemoryAliased() || !successor->IsMemoryAliased() ||
                stats.Pairs!=1 || stats.Resources!=2 || !stats.AllocationBytes || stats.SeparateAllocationBytes!=stats.AllocationBytes*2)
                throw std::runtime_error("Alias pair does not report distinct resources sharing reduced backing memory.");
            if (!m_Generation) CheckExports(root,graph);
            const float red=float(m_Generation%6+1)/8.0f;
            const std::array<Vector4,2> colors{Vector4{red,.25f,.75f,1},Vector4{1-red,.75f,.25f,1}};
            for (size_t index=0;index<2;++index)
            {
                auto storage=index ? successor : root;
                auto material=device.CreateMaterial(m_ComputeShader,"AliasWriteMaterial");
                material->SetConstant<Vector4>("OutputColor",colors[index]);
                material->SetResource("ColorData",storage);
                programs[index]->Compute=device.CreateComputePipeline(material);
                auto draw=device.CreateMaterial(m_DrawShader,"AliasDrawMaterial");
                draw->SetResource("ColorData",storage);
                programs[index]->Draw=device.CreateGraphicsPipeline(draw,m_Vertices);
                Track(material); Track(draw); Track(programs[index]->Compute); Track(programs[index]->Draw);
                std::array<int,4> expected{};
                for (size_t component=0;component<4;++component) expected[component]=static_cast<int>(std::round(colors[index][component]*255));
                m_Samples.push_back({outputs[index],size,expected});
            }
            Track(root); Track(successor);
            graph.ExecuteGpu(completion);
            if (!m_Generation)
            {
                bool rejected=false;
                try { graph.ExecuteGpu(completion); } catch (const std::invalid_argument&) { rejected=true; }
                if (!rejected) throw std::runtime_error("Alias graph replay was accepted.");
            }
            graph.Reset();
            m_Held=root;
            m_Other=successor;
            ++m_Generation;
            const auto native=device.PollLifetimeDiagnostics();
            m_Statistics<<m_Generation<<','<<stats.Pairs<<','<<stats.Resources<<','<<stats.AllocationBytes<<','<<stats.SeparateAllocationBytes
                <<','<<native.NativeAllocations<<','<<native.PendingSubmissions<<','<<native.PendingRetirements<<'\n';
            m_LastBytes=stats.AllocationBytes;
        }
        void AfterTick()
        {
            if (m_Supported && m_Generation && m_Generation%32==0 && m_Epoch<m_EpochLimit) Drain();
        }
        void Finish()
        {
            if (!m_Supported) { GE_INFO("Aliasing unsupported rejection passed; fixed presentation exited normally."); return; }
            if (std::getenv("GENGINE_ALIAS_EARLY_EXIT"))
            {
                GE_INFO("Aliasing early exit: {} generations, {} epochs; verification incomplete; pending owners retained for shutdown.",m_Generation,m_Epoch);
                return;
            }
            if (m_Epoch!=m_EpochLimit) throw std::runtime_error("Aliasing run ended before all epochs drained.");
            GE_INFO("Aliasing regression passed: {} generations, {} epochs, pairBytes={}, separateBytes={}; GPU colors, shared-owner retirement, reset, replay and export checks.",
                m_Generation,m_Epoch,m_LastBytes,m_LastBytes*2);
        }
    private:
        static void Recycle()
        {
            for (uint32_t i=0;i<Graphics::GetCommandBufferCount()*Graphics::GetFrameCount();++i)
                for (auto command:{Graphics::GetGraphicsCommandBuffer(),Graphics::GetComputeCommandBuffer(),Graphics::GetTransferCommandBuffer()})
                { command->Begin(); command->End(); }
        }
        template<class T> void Track(const Ref<T>& resource) { m_Weak.emplace_back(resource); }
        void Drain()
        {
            auto& device=Graphics::GetRenderDevice();
            device.GetQueue(COMMAND_BUFFER_TYPE_GRAPHICS).WaitForIdle();
            for (const auto& sample:m_Samples)
            {
                std::vector<uint8_t> bytes(sample.Size*sample.Size*4);
                sample.Pixels->ReadLayerData(0,static_cast<uint32_t>(bytes.size()),bytes.data());
                for (size_t index=0;index<bytes.size();++index)
                    if (std::abs(int(bytes[index])-sample.Expected[index%4])>1) throw std::runtime_error("Aliased GPU output mismatch.");
            }
            m_Samples.clear();
            Recycle();
            device.GetQueue(COMMAND_BUFFER_TYPE_GRAPHICS).WaitForIdle();
            if (!m_Held || !m_Other.expired()) throw std::runtime_error("Alias shared-owner lifetime did not isolate the retained sibling.");
            const auto held=device.PollLifetimeDiagnostics();
            if (held.AllocationStatsAvailable && held.NativeAllocations!=m_Baseline.NativeAllocations+1)
                throw std::runtime_error("Alias backing was freed early or retained extra allocations.");
            m_Held.reset();
            device.GetQueue(COMMAND_BUFFER_TYPE_GRAPHICS).WaitForIdle();
            const auto drained=device.PollLifetimeDiagnostics();
            for (const auto& weak:m_Weak) if (!weak.expired()) throw std::runtime_error("Alias resource owner survived final drain.");
            if (drained.PendingSubmissions || drained.PendingRetirements ||
                (drained.SubmissionSerialsAvailable && drained.SubmittedSerial!=drained.CompletedSerial) ||
                (drained.AllocationStatsAvailable && drained.NativeAllocations!=m_Baseline.NativeAllocations))
                throw std::runtime_error("Alias native memory/retirement did not return to baseline.");
            m_Weak.clear(); ++m_Epoch; m_Statistics.flush();
            if (!m_Statistics) throw std::runtime_error("Alias statistics write failed.");
            GE_INFO("Aliasing epoch {} drained: owners=0, pending=0, retired=0, allocationsAvailable={}, allocations={}.",m_Epoch,drained.AllocationStatsAvailable,drained.NativeAllocations);
        }
        void CheckContracts()
        {
            for (int scenario=0;scenario<(m_Supported ? 6 : 1);++scenario)
            {
                RenderGraph graph;
                if (scenario==4) graph.SetResourcePool(CreateRef<RenderGraphResourcePool>(Graphics::GetRenderDevice()));
                const auto a=graph.CreateTransientStorageBuffer("AliasContractA",{16});
                const auto b=graph.CreateAliasedStorageBuffer("AliasContractB",{16},a);
                auto first=graph.BuildComputePass("AliasContractFirst",[](const Ref<CommandBuffer>&){}).GetHandle();
                auto second=scenario==2 ? first : graph.BuildComputePass("AliasContractSecond",[](const Ref<CommandBuffer>&){}).GetHandle();
                graph.Write(first,a,GraphicsResourceState::ShaderWrite,GraphicsPipelineStage::Compute);
                graph.Write(second,b,GraphicsResourceState::ShaderWrite,GraphicsPipelineStage::Compute);
                if (scenario!=0 && scenario!=2) graph.AddDependency(second,first);
                if (!m_Supported) graph.AddDependency(second,first);
                if (scenario==1)
                {
                    auto late=graph.BuildGraphicsCopyPass("LateOldAliasRead",[](const Ref<CommandBuffer>&){}).GetHandle();
                    graph.Read(late,a,GraphicsResourceState::ShaderWrite,GraphicsPipelineStage::FragmentShader);
                    graph.AddDependency(late,second);
                }
                if (scenario==3)
                {
                    auto cpu=graph.AddPass("CpuAliasUse",[]{});
                    graph.Read(cpu,b,GraphicsResourceState::ShaderWrite);
                }
                if (scenario==5)
                {
                    auto transfer=graph.BuildTransferCopyPass("TransferAliasUse",[](const Ref<CommandBuffer>&){}).GetHandle();
                    graph.Write(transfer,b,GraphicsResourceState::CopyDestination,GraphicsPipelineStage::Transfer);
                }
                bool rejected=false;
                try { graph.Compile(); } catch (const std::invalid_argument&) { rejected=true; }
                if (!rejected || graph.GetStorageBuffer(a) || graph.GetStorageBuffer(b))
                    throw std::runtime_error("Unsafe/unsupported alias graph was accepted or allocated.");
            }
            if (m_Supported)
            {
                RenderGraph graph;
                auto a=graph.CreateTransientStorageBuffer("SizeContract",{16});
                bool rejected=false;
                try { graph.CreateAliasedStorageBuffer("WrongSize",{32},a); } catch (const std::invalid_argument&) { rejected=true; }
                if (!rejected) throw std::runtime_error("Mismatched alias buffer sizes were accepted.");
                auto& device=Graphics::GetRenderDevice();
                device.GetQueue(COMMAND_BUFFER_TYPE_GRAPHICS).WaitForIdle();
                const auto baseline=device.PollLifetimeDiagnostics();
                auto pair=device.CreateStorageBufferAliasPair(16);
                const auto shared=device.PollLifetimeDiagnostics();
                if (!pair.First || !pair.Second || pair.First==pair.Second || !pair.First->IsMemoryAliased() ||
                    !pair.Second->IsMemoryAliased() || !pair.AllocationBytes || pair.SeparateAllocationBytes!=pair.AllocationBytes*2)
                    throw std::runtime_error("Native alias allocation probe failed.");
                if (baseline.AllocationStatsAvailable)
                {
                    auto ordinaryA=device.CreateStorageBuffer(16),ordinaryB=device.CreateStorageBuffer(16);
                    const auto separate=device.PollLifetimeDiagnostics();
                    if (shared.NativeAllocations!=baseline.NativeAllocations+1 || separate.NativeAllocations!=baseline.NativeAllocations+3)
                        throw std::runtime_error("Two aliases did not use one allocation versus two ordinary buffer allocations.");
                }
                GE_INFO("Aliasing allocation probe passed: censusAvailable={}, pairBytes={}, separateBytes={}.",
                    baseline.AllocationStatsAvailable,pair.AllocationBytes,pair.SeparateAllocationBytes);
                for (int discard=0;discard<3;++discard)
                {
                    RenderGraph dropped;
                    auto a=dropped.CreateTransientStorageBuffer("DroppedAliasA",{16});
                    auto b=dropped.CreateAliasedStorageBuffer("DroppedAliasB",{16},a);
                    auto writeA=dropped.BuildComputePass("DroppedWriteA",[](const Ref<CommandBuffer>&){}).GetHandle();
                    auto writeB=dropped.BuildComputePass("DroppedWriteB",[](const Ref<CommandBuffer>&){}).GetHandle();
                    dropped.Write(writeA,a,GraphicsResourceState::ShaderWrite,GraphicsPipelineStage::Compute);
                    dropped.Write(writeB,b,GraphicsResourceState::ShaderWrite,GraphicsPipelineStage::Compute);
                    dropped.AddDependency(writeB,writeA);
                    if (!dropped.Compile()) throw std::runtime_error("Dropped alias graph compile failed.");
                    auto original=dropped.GetStorageBuffer(a);
                    std::weak_ptr<StorageBuffer> weak=original;
                    if (!dropped.Compile() || dropped.GetStorageBuffer(a)!=original || dropped.GetAliasingStatistics().Pairs!=1)
                        throw std::runtime_error("Alias recompile replaced the shared backing group.");
                    original.reset(); dropped.Reset();
                    if (!weak.expired() || dropped.GetAliasingStatistics().Pairs)
                        throw std::runtime_error("Dropped alias graph retained old owners/statistics.");
                }
                GE_INFO("Aliasing unsubmitted graph discard/recompile passed: 3 generations.");
                GE_INFO("Aliasing contracts passed: dependency reachability, overlap, same pass, CPU/transfer, pool and size rejection before allocation.");
            }
            else GE_INFO("Aliasing capability unsupported: {}; ordered pair rejected before allocation.",Graphics::GetCapabilities().Backend);
        }
        static void CheckExports(const Ref<StorageBuffer>& root,RenderGraph& graph)
        {
            for (int operation=0;operation<4;++operation)
            {
                bool rejected=false;
                try
                {
                    std::array<float,4> data{};
                    if (operation==0) root->ReadData(sizeof(data),data.data());
                    if (operation==1) root->SetData(sizeof(data),data.data());
                    if (operation==2) { RenderGraph other; other.ImportStorageBuffer("EscapedAlias",root); }
                    if (operation==3) graph.Execute();
                }
                catch (const std::invalid_argument&) { rejected=true; }
                if (!rejected) throw std::runtime_error("Alias export/CPU execution was accepted.");
            }
        }
        bool m_Supported=false;
        uint32_t m_Generation=0,m_Epoch=0,m_EpochLimit=3;
        uint64_t m_LastBytes=0;
        Ref<VertexBuffer> m_Vertices;
        Ref<GraphicsPipeline> m_Present;
        Ref<Shader> m_ComputeShader,m_DrawShader;
        Ref<StorageBuffer> m_Held;
        std::weak_ptr<StorageBuffer> m_Other;
        std::vector<std::weak_ptr<void>> m_Weak;
        std::vector<Sample> m_Samples;
        RenderDevice::LifetimeDiagnostics m_Baseline;
        std::ofstream m_Statistics;
    };
}
