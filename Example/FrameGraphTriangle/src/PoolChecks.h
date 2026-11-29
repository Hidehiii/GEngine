#pragma once
#include <GEngine.h>
#include <GEngine/Renderer/RenderGraph.h>
#include <stdexcept>

namespace GEngine
{
    inline void CheckResourcePoolContracts()
    {
        auto& device=Graphics::GetRenderDevice();
        auto pool=CreateRef<RenderGraphResourcePool>(device,2,4096);
        auto compile=[&](RenderGraph& graph,uint32_t size=4,uint32_t mips=1,RenderImage2DFormat format=RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM)
        {
            graph.SetResourcePool(pool);
            auto texture=graph.CreateTransientTexture2D("PoolTexture",{size,size,mips,1,format});
            auto writer=graph.AddPass("PoolDeclaredWriter",[]{});
            graph.Write(writer,texture,GraphicsResourceState::CopyDestination);
            if (!graph.Compile() || !graph.Compile()) throw std::runtime_error("Pool contract compile failed.");
            return graph.GetTexture2D(texture);
        };
        auto drain=[&]()
        {
            pool->Poll();
            device.GetQueue(COMMAND_BUFFER_TYPE_GRAPHICS).WaitForIdle();
            pool->Poll();
        };
        RenderGraph first;
        auto held=compile(first);
        const auto* heldAddress=held.get();
        std::weak_ptr<Texture2D> weak=held;
        first.Reset();
        RenderGraph second;
        auto other=compile(second);
        if (other.get()==heldAddress) throw std::runtime_error("Pool reused an externally held resource.");
        other.reset(); second.Reset();
        held.reset();
        if (!weak.expired()) throw std::runtime_error("Pool retained the old lease control block.");
        drain();
        RenderGraph reused;
        auto texture=compile(reused);
        if (!pool->Poll().ReusesByKind[0]) throw std::runtime_error("Pool failed to reuse a completed texture.");
        RenderGraph imported;
        imported.ImportTexture("EscapedPoolTexture",texture,GraphicsResourceState::Undefined);
        texture.reset(); reused.Reset(); imported.Reset();
        drain();
        if (!pool->Poll().Evictions) throw std::runtime_error("Pool did not invalidate an imported lease.");
        for (uint32_t size:{8u,9u,10u,32u})
        {
            RenderGraph graph;
            auto value=compile(graph,size);
            if (value->GetWidth()!=size || value->GetHeight()!=size)
                throw std::runtime_error("Pool reused incompatible dimensions.");
            graph.Reset();
        }
        drain();
        auto stats=pool->Poll();
        if (stats.Cached>2 || stats.EstimatedBytes>4096 || !stats.Evictions)
            throw std::runtime_error("Pool cache exceeded its limits.");
        RenderGraph active;
        auto activeTexture=compile(active);
        pool->Clear();
        active.Reset(); activeTexture.reset();
        drain();
        stats=pool->Poll();
        if (stats.Cached || stats.Active || stats.Retiring || stats.EstimatedBytes)
            throw std::runtime_error("Pool Clear did not invalidate outstanding generations.");
        RenderGraph invalid;
        invalid.SetResourcePool(pool);
        auto array=invalid.CreateTransientTexture2DArray("UninitializedLayer",{4,4,2});
        auto writer=invalid.AddPass("WriteOnlyLayerZero",[]{});
        invalid.Write(writer,array,GraphicsResourceState::CopyDestination,GraphicsPipelineStage::Transfer,{0,1,0,1});
        auto reader=invalid.AddPass("ReadUnwrittenLayer",[]{});
        invalid.Read(reader,array,GraphicsResourceState::ShaderRead,GraphicsPipelineStage::FragmentShader,{0,1,1,1});
        bool rejected=false;
        try { invalid.Compile(); } catch (const std::invalid_argument&) { rejected=true; }
        if (!rejected) throw std::runtime_error("Pool exposed unwritten subresource contents.");
        invalid.Reset();
        auto mipTexture=invalid.CreateTransientTexture2D("UninitializedMip",{4,4,2});
        writer=invalid.AddPass("WriteOnlyMipZero",[]{});
        invalid.Write(writer,mipTexture,GraphicsResourceState::CopyDestination,GraphicsPipelineStage::Transfer,{0,1,0,1});
        reader=invalid.AddPass("ReadUnwrittenMip",[]{});
        invalid.Read(reader,mipTexture,GraphicsResourceState::ShaderRead,GraphicsPipelineStage::FragmentShader,{1,1,0,1});
        rejected=false;
        try { invalid.Compile(); } catch (const std::invalid_argument&) { rejected=true; }
        if (!rejected) throw std::runtime_error("Pool exposed unwritten mip contents.");
        for (auto format:{RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM,RENDER_IMAGE_2D_FORMAT_RGBA8_SNORM})
            for (uint32_t mips:{1u,2u})
            {
                RenderGraph graph;
                auto value=compile(graph,4,mips,format);
                if (value->GetFormat()!=format || value->GetMipLevels()!=mips)
                    throw std::runtime_error("Pool reused incompatible format/mip descriptors.");
                graph.Reset(); value.reset(); drain();
            }
        RenderGraph load;
        load.SetResourcePool(pool);
        RenderGraph::AttachmentSpecification attachment;
        attachment.ColorFormats={FRAME_BUFFER_TEXTURE_FORMAT_RGBA8};
        attachment.Operation.ColorBegin=RENDER_PASS_BEGINE_OP_LOAD;
        auto target=load.CreateRenderTarget("UndefinedLoad",attachment,4,4);
        load.BuildGraphicsPass("LoadOldContents",target,[](const Ref<CommandBuffer>&){});
        rejected=false;
        try { load.Compile(); } catch (const std::invalid_argument&) { rejected=true; }
        if (!rejected) throw std::runtime_error("Pool allowed first-use LOAD of previous-generation contents.");
        const auto previousEvictions=pool->Poll().Evictions;
        {
            RenderGraph graph;
            auto value=compile(graph);
            value->InvalidateTransientReuse();
            auto command=Graphics::GetGraphicsCommandBuffer();
            command->Begin();
            Graphics::TransitionResource(command,value,GraphicsResourceState::Undefined,GraphicsResourceState::CopyDestination);
            command->End();
            graph.Reset(); value.reset();
            command->Begin(); command->End();
        }
        drain();
        if (pool->Poll().Evictions<=previousEvictions) throw std::runtime_error("Pool reused an invalidated discarded recording.");
        pool->Clear(); drain();
        auto targetView=[&](RenderGraph& graph)
        {
            graph.SetResourcePool(pool);
            RenderGraph::AttachmentSpecification spec;
            spec.ColorFormats={FRAME_BUFFER_TEXTURE_FORMAT_RGBA8};
            auto handle=graph.CreateRenderTarget("NativeRetainedView",spec,4,4);
            graph.BuildGraphicsPass("DeclaredTargetWrite",handle,[](const Ref<CommandBuffer>&){});
            if (!graph.Compile()) throw std::runtime_error("Pool target view compile failed.");
            return graph.GetFrameBuffer(handle)->GetRenderTarget(0);
        };
        RenderGraph heldTarget;
        auto heldView=targetView(heldTarget);
        heldTarget.Reset();
        drain();
        RenderGraph replacementTarget;
        auto replacementView=targetView(replacementTarget);
        if (heldView.get()==replacementView.get()) throw std::runtime_error("Pool reused a framebuffer with an external native-owner view.");
        replacementTarget.Reset(); replacementView.reset(); heldView.reset();
        pool->Clear(); drain();
        GE_INFO("Pool contracts passed: held lease/view lifetime, weak expiry, dimensions/formats/mips, reuse, import/discard invalidation, limits, Clear, unwritten ranges and first-use LOAD rejection.");
    }
}
