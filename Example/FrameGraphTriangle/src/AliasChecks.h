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
        struct Sample { Ref<Texture2DArray> Pixels; uint32_t Size; std::array<int,4> Expected; uint32_t ClearColumns=0; };
    public:
        AliasChecks()
        {
            auto& device=Graphics::GetRenderDevice();
            m_Targets=std::getenv("GENGINE_ALIAS_TARGETS")!=nullptr;
            m_Supported=m_Targets ? Graphics::GetCapabilities().RenderTargetMemoryAliasing : Graphics::GetCapabilities().StorageBufferMemoryAliasing;
            if (m_Targets) CheckTargetContracts(); else CheckContracts();
            const float vertices[]={-1,-1,0,3,-1,0,-1,3,0};
            m_Vertices=device.CreateVertexBuffer(vertices,sizeof(vertices),0,VERTEX_TOPOLOGY_TRIANGLE);
            m_Present=device.CreateGraphicsPipeline(device.CreateMaterial(Shader::Create("Assets/Shaders/PresentConstantHigh.gasset"),"AliasFixedDisplay"),m_Vertices);
            if (!m_Supported) return;
            m_ComputeShader=Shader::Create("Assets/Shaders/AliasWrite.gasset");
            m_DrawShader=Shader::Create(m_Targets ? "Assets/Shaders/AliasTarget.gasset" : "Assets/Shaders/FrameGraphTriangle.gasset");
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
            if (m_Targets) { TickTargets(completion); return; }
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
        static RenderGraph::AttachmentSpecification TargetSpec()
        {
            RenderGraph::AttachmentSpecification spec;
            spec.ColorFormats={FRAME_BUFFER_TEXTURE_FORMAT_RGBA8};
            return spec;
        }
        void TickTargets(const Ref<CommandBuffer>& completion)
        {
            if (!m_Supported || m_Epoch==m_EpochLimit) return;
            auto& device=Graphics::GetRenderDevice();
            RenderGraph graph;
            const uint32_t size=m_Generation%2 ? 8 : 4;
            const auto a=graph.CreateRenderTarget("TargetAliasA",TargetSpec(),size,size);
            const auto b=graph.CreateAliasedRenderTarget("TargetAliasB",TargetSpec(),size,size,a);
            std::array<RenderGraph::ResourceHandle,2> archives;
            RenderGraph::PassHandle previous=RenderGraph::InvalidPass;
            const float red=float(m_Generation%6+1)/8.0f;
            const std::array<Vector4,2> colors{Vector4{red,.25f,.75f,1},Vector4{1-red,.75f,.25f,1}};
            for (uint32_t index=0;index<2;++index)
            {
                auto material=device.CreateMaterial(m_DrawShader,"TargetAliasDraw");
                material->SetConstant<Vector4>("OutputColor",colors[index]);
                material->SetConstant<Vector4>("Options",Vector4{index ? 1.0f : 0.0f,0,0,0});
                auto pipeline=device.CreateGraphicsPipeline(material,m_Vertices);
                Track(material); Track(pipeline);
                const auto draw=graph.BuildGraphicsPass("TargetAliasDraw",index ? b : a,[pipeline](const Ref<CommandBuffer>& command) mutable
                    { command->Render(pipeline,0); }).GetHandle();
                if (index) graph.AddDependency(draw,previous);
                const auto color=graph.GetColorAttachment(index ? b : a);
                auto output=device.CreateTexture2DArray(size,size,1,RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM);
                archives[index]=graph.ImportTexture("TargetArchive",output,GraphicsResourceState::ShaderRead);
                previous=graph.BuildTransferCopyPass("TargetAliasArchive",[&graph,color,output](const Ref<CommandBuffer>& command)
                    { Graphics::GetRenderDevice().CopyTexture2DToArrayLayer(command,graph.GetTexture2D(color),output,0); }).GetHandle();
                graph.Read(previous,color,GraphicsResourceState::CopySource,GraphicsPipelineStage::Transfer);
                graph.Write(previous,archives[index],GraphicsResourceState::CopyDestination,GraphicsPipelineStage::Transfer);
                std::array<int,4> expected{};
                for (size_t component=0;component<4;++component) expected[component]=static_cast<int>(std::round(colors[index][component]*255));
                m_Samples.push_back({output,size,expected,index ? size/2 : 0u});
            }
            const auto ready=graph.BuildGraphicsCopyPass("TargetAliasReady",[](const Ref<CommandBuffer>&){}).GetHandle();
            for (auto resource:archives) graph.Read(ready,resource,GraphicsResourceState::ShaderRead,GraphicsPipelineStage::FragmentShader);
            if (!graph.Compile()) throw std::runtime_error("Target alias graph compile failed.");
            auto root=graph.GetFrameBuffer(a),successor=graph.GetFrameBuffer(b);
            if (!graph.Compile() || graph.GetFrameBuffer(a)!=root) throw std::runtime_error("Target alias recompile changed identity.");
            const auto stats=graph.GetAliasingStatistics();
            if (!root->IsMemoryAliased() || !successor->IsMemoryAliased() || root==successor || stats.Pairs!=1 || stats.Resources!=2 ||
                !stats.AllocationBytes || stats.SeparateAllocationBytes!=stats.AllocationBytes*2)
                throw std::runtime_error("Invalid target alias backing statistics.");
            if (!m_Generation)
            {
                for (int operation=0;operation<5;++operation)
                {
                    bool rejected=false;
                    try
                    {
                        if (operation==0) { RenderGraph other; other.ImportTexture("EscapedTarget",root->GetRenderTarget(0),GraphicsResourceState::ShaderRead); }
                        if (operation==1) { uint8_t bytes[64]{}; static_cast<Texture&>(*root->GetRenderTarget(0)).SetData(bytes,sizeof(bytes)); }
                        if (operation==2) root->SetRenderPassOperation(root->GetRenderPass()->GetSpecification().Operation);
                        if (operation==3) device.ResizeFrameBuffer(root,8,8);
                        if (operation==4) graph.Execute();
                    }
                    catch (const std::invalid_argument&) { rejected=true; }
                    if (!rejected) throw std::runtime_error("Target alias export/mutation was accepted.");
                }
            }
            Track(root); Track(successor);
            graph.ExecuteGpu(completion);
            if (!m_Generation)
            {
                bool rejected=false;
                try { graph.ExecuteGpu(completion); } catch (const std::invalid_argument&) { rejected=true; }
                if (!rejected) throw std::runtime_error("Target alias replay accepted.");
            }
            m_HeldView=root->GetRenderTarget(0);
            if (!m_HeldView->IsMemoryAliased()) throw std::runtime_error("Alias attachment view lost alias metadata.");
            m_Other=successor;
            graph.Reset();
            ++m_Generation;
            const auto native=device.PollLifetimeDiagnostics();
            m_Statistics<<m_Generation<<','<<stats.Pairs<<','<<stats.Resources<<','<<stats.AllocationBytes<<','<<stats.SeparateAllocationBytes
                <<','<<native.NativeAllocations<<','<<native.PendingSubmissions<<','<<native.PendingRetirements<<'\n';
            m_LastBytes=stats.AllocationBytes;
        }
        void CheckTargetContracts()
        {
            for (int scenario=0;scenario<(m_Supported ? 5 : 1);++scenario)
            {
                RenderGraph graph;
                if (scenario==3) graph.SetResourcePool(CreateRef<RenderGraphResourcePool>(Graphics::GetRenderDevice()));
                const auto a=graph.CreateRenderTarget("ContractA",TargetSpec(),4,4);
                const auto b=graph.CreateAliasedRenderTarget("ContractB",TargetSpec(),4,4,a);
                const auto first=graph.BuildGraphicsPass("ContractFirst",a,[](const Ref<CommandBuffer>&){}).GetHandle();
                const auto second=graph.BuildGraphicsPass("ContractSecond",b,[](const Ref<CommandBuffer>&){}).GetHandle();
                if (scenario || !m_Supported) graph.AddDependency(second,first);
                if (scenario==1)
                {
                    const auto late=graph.BuildGraphicsCopyPass("LateOldTarget",[](const Ref<CommandBuffer>&){}).GetHandle();
                    graph.Read(late,graph.GetColorAttachment(a),GraphicsResourceState::ShaderRead);
                    graph.AddDependency(late,second);
                }
                if (scenario==2) graph.Read(second,graph.GetColorAttachment(a),GraphicsResourceState::ShaderRead);
                if (scenario==4)
                {
                    const auto cpu=graph.AddPass("CpuAlias",[]{});
                    graph.Read(cpu,graph.GetColorAttachment(b),GraphicsResourceState::ShaderRead);
                }
                bool rejected=false;
                try { graph.Compile(); } catch (const std::invalid_argument&) { rejected=true; }
                if (!rejected || graph.GetTexture2D(graph.GetColorAttachment(a)) || graph.GetTexture2D(graph.GetColorAttachment(b)))
                    throw std::runtime_error("Unsafe target alias accepted/allocated.");
            }
            for (int scenario=0;scenario<6;++scenario)
            {
                RenderGraph graph;
                auto a=graph.CreateRenderTarget("InvalidTargetA",TargetSpec(),4,4);
                auto spec=TargetSpec();
                if (scenario==0) spec.Operation.ColorBegin=RENDER_PASS_BEGINE_OP_LOAD;
                if (scenario==1) spec.ColorFormats={FRAME_BUFFER_TEXTURE_FORMAT_RGBA16F};
                if (scenario==2) spec.Samples=4;
                if (scenario==3) spec.DepthStencilFormat=FRAME_BUFFER_TEXTURE_FORMAT_DEPTH;
                if (scenario==4) spec.Subpasses.push_back({{0},{},false});
                bool rejected=false;
                try { graph.CreateAliasedRenderTarget("InvalidTargetB",spec,scenario==5 ? 8 : 4,4,a); }
                catch (const std::invalid_argument&) { rejected=true; }
                if (!rejected) throw std::runtime_error("Invalid alias target specification accepted.");
            }
            if (!m_Supported) { GE_INFO("Aliasing capability unsupported: {}; ordered target pair rejected before allocation.",Graphics::GetCapabilities().Backend); return; }
            auto& device=Graphics::GetRenderDevice();
            device.GetQueue(COMMAND_BUFFER_TYPE_GRAPHICS).WaitForIdle();
            const auto baseline=device.PollLifetimeDiagnostics();
            {
                RenderGraph probe;
                const auto a=probe.CreateRenderTarget("ProbeA",TargetSpec(),4,4);
                const auto b=probe.CreateAliasedRenderTarget("ProbeB",TargetSpec(),4,4,a);
                const auto first=probe.BuildGraphicsPass("ProbeFirst",a,[](const Ref<CommandBuffer>&){}).GetHandle();
                const auto second=probe.BuildGraphicsPass("ProbeSecond",b,[](const Ref<CommandBuffer>&){}).GetHandle();
                probe.AddDependency(second,first);
                if (!probe.Compile()) throw std::runtime_error("Target probe compile failed.");
                auto original=probe.GetFrameBuffer(a);
                const auto shared=device.PollLifetimeDiagnostics();
                auto pass=device.CreateRenderPass(original->GetRenderPass()->GetSpecification());
                auto ordinaryA=device.CreateFrameBuffer(pass,4,4),ordinaryB=device.CreateFrameBuffer(pass,4,4);
                const auto separate=device.PollLifetimeDiagnostics();
                if (baseline.AllocationStatsAvailable && (shared.NativeAllocations!=baseline.NativeAllocations+1 || separate.NativeAllocations!=baseline.NativeAllocations+3))
                    throw std::runtime_error("Target alias allocation census mismatch.");
                GE_INFO("Aliasing allocation probe passed: targets, censusAvailable={}, pairBytes={}.",baseline.AllocationStatsAvailable,probe.GetAliasingStatistics().AllocationBytes);
                std::weak_ptr<FrameBuffer> weak=original;
                if (!probe.Compile() || probe.GetFrameBuffer(a)!=original) throw std::runtime_error("Target probe identity changed.");
                original.reset(); probe.Reset();
                if (!weak.expired() || probe.GetAliasingStatistics().Pairs) throw std::runtime_error("Target discard retained owners/statistics.");
            }
            device.GetQueue(COMMAND_BUFFER_TYPE_GRAPHICS).WaitForIdle();
            GE_INFO("Aliasing target unsubmitted graph discard/recompile passed: 1 generation.");
            GE_INFO("Aliasing contracts passed: targets, dependency, overlap, same pass, CPU, pool, LOAD/format/MSAA/depth/subpass/extent negatives.");
        }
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
                    if (std::abs(int(bytes[index])-((index/4)%sample.Size<sample.ClearColumns ? 0 : sample.Expected[index%4]))>1)
                        throw std::runtime_error("Aliased GPU output mismatch.");
            }
            m_Samples.clear();
            Recycle();
            device.GetQueue(COMMAND_BUFFER_TYPE_GRAPHICS).WaitForIdle();
            if (!(m_Targets ? bool(m_HeldView) : bool(m_Held)) || !m_Other.expired()) throw std::runtime_error("Alias shared-owner lifetime did not isolate the retained sibling.");
            const auto held=device.PollLifetimeDiagnostics();
            if (held.AllocationStatsAvailable && held.NativeAllocations!=m_Baseline.NativeAllocations+1)
                throw std::runtime_error("Alias backing was freed early or retained extra allocations.");
            m_Held.reset();
            m_HeldView.reset();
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
        bool m_Targets=false;
        Ref<Texture2D> m_HeldView;
        uint32_t m_Generation=0,m_Epoch=0,m_EpochLimit=3;
        uint64_t m_LastBytes=0;
        Ref<VertexBuffer> m_Vertices;
        Ref<GraphicsPipeline> m_Present;
        Ref<Shader> m_ComputeShader,m_DrawShader;
        Ref<StorageBuffer> m_Held;
        std::weak_ptr<void> m_Other;
        std::vector<std::weak_ptr<void>> m_Weak;
        std::vector<Sample> m_Samples;
        RenderDevice::LifetimeDiagnostics m_Baseline;
        std::ofstream m_Statistics;
    };
}
