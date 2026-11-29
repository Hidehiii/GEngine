## GPU resource lifetime

Bounded extension (2026-11-29): a single RGBA8 render-target
alias pair uses dependency ancestry before allocation and mandatory first-use
graphics clear. Vulkan uses VMA CAN_ALIAS images; D3D12 uses placed RT textures.
Framebuffer/view retirement retains shared backing until both native images
are destroyed. The attachment view retains its framebuffer, not old contents.
GL and Vulkan exclusive-image mode reject; buffer aliases and whole-resource
pool behavior are unchanged. Tracking: TODO/Rendering/ResourceOwnership.md.
Debug/Release Vulkan shared/dedicated and D3D12 each pass 640 generations/20
drains with A archived before B activation and B's undrawn half cleared. VMA
reports one allocation for two targets (512 bytes versus 1024 separate); D3D12
reports 64 KiB versus 128 KiB backing requirements. Holding an attachment view
keeps baseline+1 allocation after sibling expiry; final release restores baseline
11. GL/exclusive-image rejection, five-frame shutdown and buffer/pool/unpooled/
default/pipeline regressions pass separately in both builds. Evidence is under
build/target-aliasing/. No alias sampling-shader, broader formats, device-loss/OOM
or total VRAM/performance certification is implied.

Implemented aliasing milestone (2026-11-29): equal-size transient storage-buffer
pair within one single-use GPU graph. A dependency reachability proof precedes
allocation; every predecessor use must happen before every successor use.
Vulkan VMA alias buffers and D3D12 placed buffers share one backing owner, kept
through all-queue native retirement. First-use activation/alias barriers run
before consumers, with graphics preparation for compute. GL/exclusive Vulkan,
pool combinations and exports/CPU access are unsupported. The target extension
above has a separate capability and acceptance record.
This does not change the existing whole-resource pool. Tracking and acceptance:
TODO/Rendering/ResourceOwnership.md.
Vulkan creates the first
buffer with VMA CAN_ALIAS and binds the second to the same allocation; D3D12 uses
two placed buffers at offset zero of a buffer-only heap. Resource retirement
callbacks destroy each native buffer before dropping the shared allocation owner.
Graph alias analysis computes transitive dependency ancestry before allocation,
rejects unsafe cases, and registers first-use activations. Compute activations
reuse existing graphics-preparation submissions and semaphore/fence edges.
The graph permits repeated compilation but only one execution per alias generation.
The example checks a real native allocation probe before GPU work: Vulkan's VMA
census must rise by one for two aliases, then by two more for ordinary buffers.
D3D12 exposes backing/placement requirements without claiming a total allocation
census. Unactivated pair destruction exercises dropped-owner cleanup separately.
The isolated runner requires fresh log directories, owns/reaps the child on
failure/timeout, and preserves exit/private-memory/handle samples.
Three unsubmitted compiled graph generations additionally check stable alias
objects on recompile, expired weak owners on Reset and cleared group statistics.
The first milestone explicitly restricts each graph to one pair. First writes
must initialize subsequently read bytes; the planner does not inspect shader
code or promise old-data inheritance/zero initialization.

Debug/Release builds and separate Vulkan shared/dedicated and D3D12 runs each
pass 640 generations/20 drains, numeric A/B outputs, ancestry/overlap/export/
replay negatives and three unsubmitted discard/recompile generations. Actual
selected Vulkan queue families are checked: 0/0/0 normal and 0/2/5
dedicated in both builds; preliminary candidate messages are not that evidence.
GL and exclusive Vulkan rejection controls pass separately in both builds. VMA proves
one allocation for two aliases; retaining one sibling keeps one allocation after
the other expires, and final release returns to baseline 11. Vulkan backing
requirements are 16/32 bytes versus 32/64 separately; D3D12 reports 64/128 KiB.
These exclude allocator block/driver overhead and do not measure performance.
Original pool/unpooled/default/pipeline matrices pass in both builds. Evidence:
build/memory-aliasing/{final,final-exclusive,pool,unpooled,default,pipeline}-*.
Broader texture formats/subresources, multi-group/pool/export extensions remain
unimplemented; the bounded target extension is described above.
A five-generation early-exit control passes in Debug/Release: it closes before any
diagnostic drain, reports incomplete output verification, and leaves submitted
alias owners to normal runtime shutdown rather than pre-clearing them in a batch.
OOM/device-loss injection and indefinite driver memory stability remain untested;
partial native creation/lifetime was source-reviewed. Source rules follow
[D3D12 aliasing](https://learn.microsoft.com/en-us/windows/win32/direct3d12/memory-aliasing-and-data-inheritance)
and [VMA aliasing](https://gpuopen-librariesandsdks.github.io/VulkanMemoryAllocator/html/resource_aliasing.html).

Implemented opt-in whole-resource pool (2026-11-29) with device-bound
leases, all-queue completion polling and bounded cached count/estimated payload.
Retained views extend leases. Per-range physical states survive reuse while
logical transient contents remain undefined. Imports/unknown external mutation
invalidate reuse; partial recordings are evicted. Pending eviction retains
owners through completion. Pool shutdown may wait exceptionally, never per frame.
Memory aliasing is separate from this pool; the buffer path is described above.
Tracking: TODO/Rendering/ResourceOwnership.md.
RenderGraphResourcePool uses
aliasing shared-owner leases around entire native resources, not memory aliases.
Exact keys include all factory parameters and render-pass specifications. Native
views retaining original framebuffer owners also block checkout. Graph imports
invalidate the shared reuse guard. Successful GPU recording commits per-range
physical states; incomplete recording is ineligible. Logical initialization is
validated per mip/layer independently of reused physical contents. New pooled
targets reject LOAD. Count/payload limits apply to cached entries; evicted owners
await completion separately and active leases remain application-owned. Clear
also invalidates outstanding generations. All methods/leases are render-thread
owned; the device/context must outlive them. CaptureSubmittedWork uses immutable
Vulkan/D3D12 all-queue serial watermarks and OpenGL GLsync with zero-time polling.
The new unwritten-layer probe exposed incorrect trailing coordinates in graph
range subtraction; both mip and layer remainders now begin after the removed
intersection. Independent negative probes protect logical initialization and
the same per-range bookkeeping used for physical state restoration.
Whole-range virtual ends use the 32-bit public sentinel so subtraction does not
manufacture zero-sized remainder ranges. Runtime shutdown resets already-idle
graphics/compute/transfer slots before destroying GraphicsAPI, releasing any pool
leases while their device remains valid. The example arms an unsubmitted recording
whose lease outlives both caller and pool references, exercising this order.
Reused storage with a non-storage previous state receives a graphics preparation
submission before first compute use; existing queue dependency edges order it
before consumers. This handles D3D12's graphics-only pixel-read state transitions
without CPU waits and preserves Vulkan/OpenGL semantics. The dedicated exclusive
buffer mode stays in its required storage state and needs no such normalization.

Verification: Debug/Release engine and both rendering examples build; Premake
generation discovers the new source/header using existing globs. Four separate
backend runs per build each pass 640 generations/20 drains. Dedicated Vulkan
exclusive ownership passes another 640/20 in each build. The 2560 pooled
requests create 355 objects on GL, 373 on D3D12, 390 on Vulkan shared/dedicated;
exclusive Release creates 392. Remaining requests reuse completed objects.
Cache endpoints remain within 96 entries/1 MiB estimated payload; final Clear
leaves zero active/cached/retiring entries and Vulkan returns to 12 allocations.
Generation-specific GPU pixels, raw lease/format/mip probes, retained native-owner
views, discard invalidation and shutdown recording all pass. Native diagnostics
are clean except named negative cycle checks and known GL performance notices.
Default triangle, unpooled lifetime and pipeline-asset matrices pass separately
on all four variants in both builds. Evidence: build/resource-pool/{final,
exclusive,default,unpooled,pipeline}-{Debug,Release}. No timing/speedup or total
VRAM reduction is claimed: counts describe pooled factory objects; driver memory
overhead, active leases and pending eviction are outside the cache payload cap.
GL/D3D12 total native allocation census and indefinite memory stability remain
unverified. The pool itself adds no native usages or memory aliases; restricted
buffer aliases use the separate path above.

Implemented bounded lifetime regression (2026-11-29), owned by
[ResourceOwnership](../../../TODO/Rendering/ResourceOwnership.md). Graph
first/last-use metadata describes graph usage, not native completion.
Vulkan resource transitions now retain recording-owned references, including
ranges; the state-only adapter forwards explicit usage objects instead of
self-recursing. The opt-in example records a barrier, drops caller/graph owners,
then discards the recording without submission. Deferred backends retain the
owner until reset; immediate OpenGL execution is treated separately. Failed
ownership probes discard invalid recording before reporting, never submitting it.
RenderDevice::PollLifetimeDiagnostics polls native completion without waiting.
Vulkan reports VMA counts and tracked submission fences; D3D12 reports context
queue serial/backlog/tracking-fence counts with allocation statistics explicitly
unavailable; OpenGL reports immediate recording execution and unavailable serial/
allocation statistics. It does not equate GL CPU execution with GPU completion.
The opt-in example records real compute storage-buffer/image work, graphics
consumption, transfer copies and late attachment-view use, resets the graphs
immediately, and checks weak owners/native baselines at 32-generation diagnostic
drains. Those explicit batch endpoint waits are not normal-frame lifetime fixes.
The actual image workload additionally reproduced Vulkan VUID 07889 from an
already-GENERAL storage image being rebound inside a render pass, and D3D12
COMMON/UAV mismatch on transient storage first use. Rebinding now avoids only
the redundant Vulkan transition; graph memory dependencies remain outside the
pass. D3D12 maps logical Undefined contents to storage factories' real UAV state,
preserving UAV memory dependencies.

Startup and epoch endpoints both recycle the already-idle command pool before
comparing allocation counts; startup probes otherwise contaminate the baseline.
All observed weak owners expire at each endpoint, submitted/completed serials
agree where supported, and pending submissions/retirements return to zero.
Debug/Release builds and separate OpenGL, Vulkan shared/dedicated and D3D12
640-generation/20-epoch runs pass, including numeric buffer/image/texture-array
outputs. Vulkan dedicated exclusive ownership also passes 640 generations in
both builds. VMA returns to 12 allocations each endpoint; tracking fences are
bounded (Vulkan at most 10, D3D12 3 in these runs). Existing triangle and pipeline
asset matrices pass separately. Evidence: build/lifetime-regression/{stress,
exclusive,default,pipeline}-{Debug,Release}. This bounded acceptance does not
certify arbitrary external native users, all native handle types, long-duration
driver/process memory stability, pooling or aliasing.
The isolated runner reaps its own child on error/timeout and preserves exit and
process-memory evidence even when a runtime diagnostic rejects the workload.

2026-11-07 color-coherence repair: Vulkan material
bindings retain storage-buffer owners in each recording. Submission creates a
generation with one independently consumable binary signal per other physical
queue, waits for each bound buffer's previous cross-queue use, and publishes
the generation only after submission. Presentation participates in the same
tracking. Shared generations deduplicate waits; repeated consumers on the same
queue inherit the already-established wait. Dropped recordings publish nothing.
Generation semaphores retire through the context's all-queue serial watermark,
including unused signals; no CPU/device-idle wait is added. Graph-declared
dependencies remain in place. This is storage-buffer binding coverage, not a
general solution for storage images, external native commands or CPU mutation.
OpenGL/D3D12 synchronization and public interfaces are unchanged. Evidence and
the concrete mixed-red pixel failure are in the lifecycle TODO.
Tracking is render-thread-owned, like the existing submission maps. Final
Debug/Release archive matrices, 20 Release dedicated repeats and dedicated
6000-frame Debug/Release runs pass with bounded observed process memory and
clean Vulkan diagnostics. This does not certify physical display scanout.

Vulkan replacement uses monotonic submission serials. Graphics, compute, and
transfer submissions have completion fences; presentation has an additional
completion marker. A contiguous completion watermark retires resources,
descriptor sets, shader modules/layouts, and render passes. The descriptor
pool is context-owned and destroyed only after device wait and retirement
flush. Short-lived uploads remain synchronous. Callers retain owners until
recorded commands are submitted; unsubmitted commands are not tracked.
VMA buffer/image allocations are retired together with their native handles;
context shutdown waits for queues, flushes deferred releases, and destroys the
VMA allocator only afterward.

D3D12 has separate mechanisms: context submission tracking retires replaced
native buffers/pipelines across queues, while each command buffer retains
recording owners and uses its own monotonic fence value before allocator reset.
Presentation reuses the same reset path and has one command buffer/fence value
per swap-chain frame slot. This protects whole-object replacement, not in-place
mutation of a retained resource. Native command-list users still retain their
resources. The D3D12 debug layer is opt-in with
`GENGINE_D3D12_DEBUG_LAYER=1`; see
[D3D12 diagnostics](../../Diagnostics/D3D12Diagnostics.md).

For memory isolation, the optional polling info-queue logger can be disabled
with `GENGINE_D3D12_INFO_QUEUE_LOGGER=0` while keeping the Debug Layer, bounded
message queue, and storage filter active. The default logger remains enabled.
This diagnostic switch does not change resource ownership or the public
rendering interface.
With `GENGINE_D3D12_LIFETIME_TRACE=1` in Debug, the context also samples
submission completion, pending submissions, deferred releases, and bounded
info-queue message counts every 10,000 tracked submissions. This is diagnostic
observation only; the queue/fence ownership and retirement rules are unchanged.

In a matched 60,000-frame comparison, process private bytes grew with the
Debug Layer regardless of whether this logger ran, while GPU process memory
and the example's live graphics-pipeline count stayed approximately constant.
The evidence excludes this polling thread as the main source but does not yet
identify the validation/runtime CPU allocation owner.
The later opt-in context trace likewise showed bounded pending submissions
and no deferred releases or retained info-queue messages over 60,000 frames;
private bytes still rose. Native allocation attribution remains open.
The opt-in `GENGINE_D3D12_LIVE_OBJECTS=1` shutdown comparison samples the D3D12
Debug Layer's live-device-object summary after application and renderer
teardown but before the context's own member objects are destroyed. The
polling logger is stopped before the report, and available info-queue messages
are copied to the engine log. It is diagnostic evidence about count growth
across frame counts, not a final zero-live-object assertion or CPU
allocation-stack attribution.
In the 2026-10-18 comparison, 120 and 60,000 Debug Layer-on frames yielded
identical live-object summary counts at shutdown, despite private bytes rising
from about 194 MB at 10 seconds to 209 MB at 70 seconds in the long run.
Layer-off frame- and time-based controls remained near-flat. This rules out
growth in the reported external D3D12 object categories at that point, not
unreported CPU allocations inside validation, driver, or engine code. The
known initial UAV-state warning remained; no new validation errors appeared.
The next diagnostic attempts a user-authorized, bounded WPR heap trace of the
existing D3D12 example. It changes only machine-level profiler configuration
for that process name while capturing and is not an engine memory-lifetime
mechanism. The tracing flag must be disabled after recording.
The attempted enable in the current non-administrator session returned
`0x80070005 Access is denied`; WPR remained idle and the process tracing flag
remained disabled. Therefore no native allocation-stack evidence was collected
and ownership is still unresolved.
The user has authorized one UAC-approved, bounded capture helper; it is
external profiling work and does not change renderer ownership or scheduling.
The approved 60-second layer-on/off WPR runs produced heap traces. During
10-60 s, the layer-on trace had about 3.39 MiB of heap allocations outstanding
at the window end versus 0.28 MiB off. Identified stacks pass through the
NVIDIA user-mode driver, D3D12Core, and d3d12SDKLayers; one repeated
small-allocation stack enters via `D3D12CommandBuffer::ResetRecording`.
An additional 525.4-KiB stack group contains only `ntdll` frames; the larger
1,964.3-KiB group includes NVIDIA driver frames. This narrows
the likely source to validation/driver-side CPU bookkeeping during command
recording, but does not prove every private byte's owner or an engine leak.
WPR was stopped and the per-process heap flag disabled after capture.
D3D12 storage buffers are created in COMMON and explicitly transitioned to
UAV, completing a one-time graphics submission before consumers or the render
graph treat them as ShaderWrite. This corrects the startup state contract;
the validation/driver heap growth is a separate, still-open investigation.
The corrected 60-second on/off runs after this state fix passed readbacks;
private bytes still grew with validation on and stayed near-flat with it off.
## Opt-in final-presentation triangle archive (2026-11-29)

Vulkan-only diagnostic buffers are independent host-visible VMA allocations,
initialized to null and owned by per-sample records. They do not own swapchain
images. Completion callbacks are registered only after native presentation
submission succeeds and follow the existing monotonic all-queue watermark.
CPU checking waits for all callback flags through polling, invalidates host
memory, then retires buffers. No recycled presentation fence is used as a
permanent token, and no new CPU/device wait is added. Resize never overwrites
captured storage; existing shutdown idle precedes archive cleanup. A partial
archive is reported as incomplete rather than passed. Bounded Debug/Release
shared/dedicated completion, normal/early shutdown and process memory evidence
are recorded in PresentationLifecycle; this adds no pooling or cross-queue policy.
Budget exhaustion during sampling reports unsupported/incomplete and retains
already submitted buffers until their completion callbacks, then retires them.
Completed archives impose no fresh archive-size budget on later window resizing.
