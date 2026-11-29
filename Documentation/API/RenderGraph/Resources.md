## Resources and states

`CreateAliasedRenderTarget(name, AttachmentSpecification, width, height, predecessor)`
declares one equal-extent RGBA8 color pair. Both specifications require CLEAR/STORE,
single sample, no depth/subpasses. One pair (buffer or target) per single-use GPU
graph, no pool/export. Every A use, including copies/sampling, must be an ancestor
of every B use. Each first use must be its graphics target pass. Check
`GraphicsCapabilities::RenderTargetMemoryAliasing` (GL/exclusive Vulkan images reject).
Attachment views retain ownership only; old contents cannot survive activation
of the next alias. CPU uploads, imports into another graph, operation mutation,
resize and replay reject; Reset and redeclare for replacement. Direct native or
out-of-graph GPU access is unsupported. Debug/Release Vulkan normal/dedicated and
D3D12 pass 640 generations/20 drains; GL/exclusive-image modes reject explicitly.
Drawing/clear/copy and retained-view retirement are tested; an alias sampling
shader and broader formats are not certified. Acceptance is tracked in
[resource ownership](../../../TODO/Rendering/ResourceOwnership.md).

```cpp
RenderGraph graph;
RenderGraph::AttachmentSpecification spec;
spec.ColorFormats = { FRAME_BUFFER_TEXTURE_FORMAT_RGBA8 };
auto a = graph.CreateRenderTarget("A", spec, width, height);
auto b = graph.CreateAliasedRenderTarget("B", spec, width, height, a);
auto drawA = graph.BuildGraphicsPass("ClearA", a, [](const Ref<CommandBuffer>&) {}).GetHandle();
auto drawB = graph.BuildGraphicsPass("ClearB", b, [](const Ref<CommandBuffer>&) {}).GetHandle();
graph.AddDependency(drawB, drawA);
// Add every A reader/copy as a predecessor of B before Compile/ExecuteGpu.
```

Foundation preflight follow-up (2026-10-31): portable/legacy target
validation and device-limit rejection before allocation are tracked in
[Phase 4](../../../TODO/Rendering/Phase4.md). No new target creation overload is
planned by that work item; the legacy adapter remains supported.

Both target overloads reject missing/invalid color formats (including depth in
color slots), invalid depth formats, zero/non-power-of-two sample counts or
sample counts above 64, invalid load/store enums and invalid subpass indices at
declaration time. Samples passing this structural check still require native
format/sample support; it is not a device support guarantee. Input attachment
indices currently address colors only. A rejected declaration adds no target
or color-resource handles. During Compile, all targets are checked against
framebuffer/render-pass capability, texture dimensions, MaxColorAttachments
and subpass support before any new graph resource or target is allocated.
Compatibility callers retain their legacy native dependency descriptions.

These initial generic checks passed in FrameGraphTriangle on OpenGL, Vulkan
shared/dedicated and D3D12 in CMake Debug/Release, including 26 malformed
declarations and allocation-free device rejection. The 2026-11-01 implementation
below adds native format/MSAA and framebuffer bounds. The compatibility adapter
has not been removed; high-count/depth-sampling coverage remains limited.

Per-format MSAA validation (2026-11-01) now calls the device's
QueryRenderTargetFormat/ValidateRenderTarget path for every target before new
transient or target allocation. Color/depth sample counts must intersect for
the requested count; automatic color resolve must be supported. Dimensions
also obey format/framebuffer limits. Direct and legacy target creation follow
the same native capability checks. Structural counts alone do not imply
support; unsupported combinations throw without downgrade. Graph color
resources refer to resolved single-sample textures. Depth resolve and preserved
MSAA LOAD limitations are specified in [device capabilities](../Graphics/Device.md).

When reusing a graph before its external completion command is submitted,
declare the final graphics readers that join copy/transfer output back to the
next graphics use. The MSAA regression includes this explicit sampled-read join;
separate graphs do not infer dependencies from sharing CPU resource objects.

Import an external resource and declare every pass access:

```cpp
const auto color = graph.ImportTexture(
    "Color",
    colorTexture,
    RenderGraph::ResourceState::ShaderRead);

graph.Write(geometry, color, RenderGraph::ResourceState::RenderTarget);
graph.Read(postProcess, color, RenderGraph::ResourceState::ShaderRead);
```

The graph adds ordering dependencies for conflicting accesses and inserts a
transition whenever a resource's requested state differs from its previous
state. Read/write declarations must match the state: `ShaderRead` and
`CopySource` are read-only, while `RenderTarget`, `DepthWrite`,
`CopyDestination`, and `Present` are declared as writes. `ShaderWrite` is the
storage/UAV state and can be declared with either read or write intent. Stage
declarations must also match the state: shader states accept graphics or
compute, copy states require transfer, and attachment/presentation states
require graphics. Fine-grained graphics stages are available as
`VertexShader`, `FragmentShader`, `ColorOutput`, and `DepthAttachment`.
Shader states accept vertex or fragment; RenderTarget accepts ColorOutput;
DepthWrite accepts DepthAttachment. These values are legal only on graphics
passes. Vulkan maps them to native stage masks. D3D12 narrows ShaderRead to
NON_PIXEL_SHADER_RESOURCE for vertex/compute, PIXEL_SHADER_RESOURCE for
fragment, and ALL_SHADER_RESOURCE for Graphics/All. OpenGL accepts the
declarations but conservatively uses whole-resource memory barriers.
When only the declared stage changes while the logical state stays the same,
Vulkan records a memory dependency, D3D12 transitions between pixel/non-pixel
shader-resource states where applicable, and OpenGL conservatively emits its
state-appropriate memory barrier.

For a graphics-queue copy without a render target, use
`BuildGraphicsCopyPass(name, callback)`. The callback receives a graphics
command buffer but does not begin a render pass. Declare both sides of the
copy before `ExecuteGpu`; for example, a `Texture2D` source can be read in
`CopySource` and one `Texture2DArray` layer written in `CopyDestination` with
`GraphicsPipelineStage::Transfer`. Call
`Graphics::GetRenderDevice().CopyTexture2DToArrayLayer(command, source, array,
layer)` inside the callback. Source and destination must have matching
dimensions and format, and the layer must exist. Declare a later shader read
to restore the resources to `ShaderRead`. `Texture2DArray::ReadLayerData` is a
synchronous diagnostic readback for an exact-size RGBA8 layer, not a per-frame
streaming path. The FrameGraphTriangle example checks that the copied layer
changes while its neighboring layer remains intact.

## MSAA depth and preserved LOAD follow-up (2026-11-01)

AttachmentSpecification.DepthResolve forwards DepthResolveMode to the native
render pass, including through the legacy declaration adapter. Device preflight
rejects unavailable modes before graph allocation. Changing load operations on
the compiled framebuffer retains backing images; Vulkan now stores MSAA content
for subsequent LOAD. STORE must precede LOAD; recreated targets have no previous
content. Verification is tracked in Phase 4. The graph does not infer ordering
between independently created graphs; explicit graphics read joins remain needed
in diagnostics that repeat execution before external frame completion.
Debug/Release four-backend depth/LOAD matrices and Debug 6000-frame runs passed;
the example checks actual-frame retention and replacement as well as repeated
execution. Final evidence and untested variants are recorded in Phase 4.
## Lifetime regression and diagnostics (2026-11-29)

Implemented aliasing milestone: declare a same-size successor to a
transient storage buffer, order every predecessor use before every successor
use, then ExecuteGpu once. Missing dependency/overlap is rejected before native
allocation. Aliases cannot be imported, CPU-read/written, pooled or replayed;
ordinary references may retain native lifetime but do not preserve old contents.
Capability reporting distinguishes Vulkan concurrent/D3D12 support from GL and
exclusive-buffer rejection. Texture/attachment aliases remain outside this work.
CreateAliasedStorageBuffer(name, description,
predecessor) pairs with an uncompiled transient storage buffer of equal size
(nonzero multiple of four). One pair per graph is supported; additional pairs or
successors reject explicitly. First writes must initialize every byte later read;
alias activation does not preserve or clear old contents. The new
StorageBufferMemoryAliasing capability and RenderDevice alias-pair/activation
methods are backend-neutral; unsupported backends throw. GetAliasingStatistics
reports pairs/resources and backing bytes versus separate allocation bytes;
these are allocation requirements, not total driver/VMA block residency. References
keep storage alive but cannot preserve contents after the declared last use.
IsMemoryAliased identifies non-exportable resources; SetData/ReadData and imports
reject them. Existing unaliased graphs/pools retain their previous semantics.
The fixture checks distinct buffer objects, one VMA allocation where observable,
backing byte requirements and unactivated-pair cleanup before its GPU workload.
Use a fresh log directory with Tests/MemoryAliasing.py; stale evidence is rejected.
Compile-only/discard controls retain object identity across recompile and release
the generation's owners/statistics on Reset without activating or submitting it.
Debug/Release Vulkan shared/dedicated and D3D12 each pass 640 generations/20
drains and numeric outputs. GL/exclusive Vulkan reject explicitly in both builds;
pool/unpooled/default/pipeline matrices remain passing. Evidence and untested
variants are in ResourceOwnership. The Vulkan dedicated runner also requires
actual distinct selected queue families.
That storage workload does not certify the target extension described above,
multiple groups, CPU/export/replay, total driver memory or exceptional device
failure recovery. Device virtuals and public layouts changed: rebuild clients.
The example's --early control stops after five generations before any diagnostic
drain, reports incomplete verification and exercises normal pending-owner shutdown.
It does not count as a positive pixel/output verification run.
This early-shutdown control passes on Vulkan shared/dedicated and D3D12 in both
builds, without native diagnostics; GL remains an explicit unsupported control.
First compute uses consume graphics-preparation command slots; capacity preflight
accounts for them. The supplied eight-command example configuration fits.

Implemented pool milestone: shared opt-in pool attached to an empty
graph, bounded by resource count and estimated payload bytes. Exact compatible
descriptions may reuse only after all leases and submitted work complete.
Transient read-before-write validation remains; imported resources are never
pooled, and importing a pooled view invalidates its reuse. Direct external
mutation must explicitly invalidate reuse. Existing graphs remain unpooled by
default. Memory aliasing remains outside this milestone.
Create a shared RenderGraphResourcePool(device,
maxResources, maxEstimatedBytes), then SetResourcePool(pool) on each empty graph.
Reset preserves the pool selection. ExecuteGpu is required; CPU Execute rejects
pooled graphs. Poll reports Creations/Reuses/Evictions, Cached/Retiring/Active,
estimated payload bytes and per-kind reuse counts (texture, array, buffer, image,
target). Clear evicts cache and invalidates earlier outstanding leases; pending
evictions are retained until completion. Device/context must outlive pool/leases;
destroy on the render thread, with a possible exceptional shutdown idle wait.
GraphicsResource::InvalidateTransientReuse must precede out-of-graph mutation;
ImportExternalResource invokes it automatically. Callback operations must match
declared usages. Reused storage preserves physical range states; transient read
validation covers each mip/layer. New pooled targets cannot LOAD old contents.
Writing one mip/layer does not initialize its trailing neighbors. Range
subtraction now preserves their actual coordinates; separate negative probes
exercise unwritten mip and layer rejection.
Whole-range subtraction uses the 32-bit public sentinel rather than an unbounded
64-bit end. Normal runtime shutdown resets already-idle command slots before
deleting the device object, releasing recorded leases in time. The GPU fixture
changes its expected color by generation, including buffer state changes between
read-only and writable states on supported paths; final Clear and a dropped
shutdown recording exercise separate lifetime endpoints.
When reused storage first enters compute from a read-only/copy state, ExecuteGpu
may consume one extra graphics command slot to establish writable storage state,
then order consumers through queue dependencies. Capacity preflight includes
this slot. This is a GPU transition, not an idle wait.
Debug/Release four-backend 640-generation pool tests and dedicated exclusive
Vulkan tests pass, including retained native-owner views, format/mip mismatch,
capacity/Clear, generation-specific pixels and unsubmitted shutdown recording.
Each run makes 2560 requests with 355..392 pool-factory creations; this measures
reuse, not frame-time improvement or total GPU allocation. Limits cover cached
entries/estimated payload; active leases and completion-pending eviction remain
separately observable. Raw Texture2D reuse has lease/compile coverage; actual GPU
pixels exercise target-owned Texture2D, arrays and storage. Normal unpooled and
pipeline examples pass in both builds. Evidence: build/resource-pool/final-* and
exclusive-*; detailed limits live in ResourceOwnership.

The implemented opt-in `GENGINE_EXAMPLE_LIFETIME_CHECK` example checks existing
transient/imported resource and retained attachment APIs across Reset/recompile,
replacement and GPU completion. `GetResourceLifetime` metadata is not a native
completion token. Vulkan's state-only transition adapter uses typed forwarding;
transition recordings retain referenced owners until reset, including ranges.
Recording/discard probes never submit a failed dangling recording.
`RenderDevice::PollLifetimeDiagnostics()` is a render-thread, nonblocking poll
that may reclaim completed retirement entries. Check support flags before using
serial/allocation fields: Vulkan provides VMA allocation totals, D3D12 has no
allocation census, OpenGL has neither serial nor allocation census. Tracking
fence counts cover context submission tracking only, not all native handles.
The example's LIFETIME_CHECK mode performs graph reset/recompile, buffer/image
compute/draw, texture-array copies, retained-view use and endpoint drain checks.
The base lifetime diagnostic itself does not enable aliasing or external-native
ownership; optional whole-object pooling and restricted buffer aliases are above.
Logical Undefined does not force a COMMON native state for new D3D12 storage
resources: factories establish UAV state and first-use barriers honor that state.
Already-GENERAL Vulkan storage-image binding omits a redundant in-render-pass
transition; declared read/write memory dependencies are still required. No
storage descriptor capability is silently widened by these repairs.

The diagnostic recycles idle command slots before its initial baseline and each
32-generation endpoint, verifies numeric GPU output, then checks expired weak
owners, zero retirement backlog and supported allocation equality. Debug/Release
each pass four separate 640-generation backend runs plus Vulkan dedicated
exclusive ownership. Original triangle/pipeline asset matrices also pass.
See [ResourceOwnership](../../../TODO/Rendering/ResourceOwnership.md) for evidence
and limits: raw transient Texture2D has recording/discard coverage; actual GPU
Texture2D contents are exercised through target attachments and retained views.
General external-native ownership and a census of all native objects remain
outside this bounded regression. Existing graph declaration/execution signatures
remain valid; SetResourcePool and RenderDevice completion capture are new APIs.
Rebuild clients after the class-layout/virtual-interface additions.
