## Frame work and graph

2026-11-29 closeout: the user accepts rendering logic as clear for the tested
scope, supported by backend readbacks, coherent final GPU samples, literal-pair
parity and normal digital recording. Remaining physical-screen residuals are a
separate observation, with no established hardware diagnosis or recovery yet.
Continue bounded existing low-frequency controls; no architecture, resource
ownership or synchronization change is introduced by this acceptance.
Eight post-closeout four-second low-frequency controls pass separately in
Debug/Release on OpenGL, Vulkan shared/dedicated and D3D12, with three readbacks,
stationary replacement, timed updates and normal exit. They gate compute as
well as colors and supplement, rather than replace, earlier per-frame evidence.
No test process remains running; display residual recovery is still unverified.

2026-11-29 faint-red residual report outside the test window suspends further
rapid-color controls. The previous test process is already absent. Screenshot
content versus physical-panel retention remains unresolved in the lifecycle
TODO; no rendering architecture, lifetime or synchronization fix is inferred.
The user confirms the residual stays fixed across other applications. Display-
path retention is suspected, not proven permanent damage; tests remain stopped
pending display rest and model-specific guidance. Engine behavior is unchanged.

Post-NVIDIA-update inspection (2026-11-29): the literal-pair final archive still
contains alternating low/high colors. Sample timing changes from ~946.8 to
~165.6 presentations/s across restart, consistent with a pacing change without
proving the host's driver setting. User reports colors appear steady. This is
not yet spatial-tearing acceptance. A planned presentation-only one-second color
gate is tracked in the lifecycle TODO; compute frequency must remain independent.
No architecture/source or synchronization change is introduced by this inspection.

2026-11-29 NVIDIA-setting restart: the user changed driver configuration and
the same constant-pair application was restarted without editing Config.ini or
engine code. Its checks pass; physical-display feedback remains pending in the
lifecycle TODO. No architecture or synchronization change is introduced.

Desktop-recording review (2026-11-29): nine representative frames are uniform;
all 91 frames have a single low/high color in a checked triangle interior ROI.
This supports the user's distinction between normal digital recording and a
visible physical-screen split. It prioritizes downstream presentation/driver/
display inspection but does not certify every refresh or localize a defect.
No architecture or synchronization code changes follow from this review.

Phone-video review (2026-11-29): 61 frames at 30 fps show varying horizontal
orange/green bands in the triangle. This records the spatial pattern but does
not localize its pipeline stage; camera exposure can combine different phases
of rapid screen colors. Uniform digital samples and the user's naked-eye report
remain distinct evidence. Screen-recording/display-setting checks are tracked
in the lifecycle TODO; no architecture or synchronization change is introduced.

Latest visible result (2026-11-29): the user reports a simultaneous two-color
boundary/band inside the literal-color-pair triangle. Final ColorData reads are
therefore not necessary for the reported symptom. The 32 GPU samples and three
additional foreground window captures are uniform; they do not certify every
frame or physical scanout. Presentation/display-stage localization remains open
in the lifecycle TODO. This feedback changes no architecture or synchronization.

CONSTANT_COLOR_PAIR is an example-only opt-in: two preloaded literal-color
shaders/materials/pipelines share a stable vertex buffer and are selected only
for final presentation by compute-update parity. The original compute/offscreen
graph remains intact. No uniforms or color-buffer bindings exist in these final
shaders; no new GPU waits or backend interfaces are added. The mode requires
NO_REPLACEMENT and rejects slow colors/motion-only. This deliberately changes
final resource dependencies and may affect timing. Verification is tracked in
PresentationLifecycle; no rendering repair or display-stage cause is claimed.
Debug/Release four-backend pair/default smoke matrices pass; Vulkan shared/
dedicated final samples match original RGB and per-frame parity. GL/D3D12 final
RGB is not numerically read back by those smoke tests. The visible pair control
remains open for user feedback.

Latest user observation (2026-11-29): tearing remains visible in the final-image
diagnostic although its 32 captured GPU images are coherent. The sampled interval
does not cover all later frames, so the fault is not yet localized beyond GPU
rendering. The immutable constant-color-pair control planned in that feedback is
now implemented above; it keeps compute/offscreen work while removing final
ColorData reads. No producer/consumer synchronization repair is established.

Opt-in Vulkan final-triangle capture (2026-11-29) requests queried swapchain
TRANSFER_SRC usage, rejects unsupported RGBA/BGRA8 formats, and inserts
PRESENT -> TRANSFER_SRC -> PRESENT barriers/copies after the real presentation
render pass. Thirty-two independent host buffers sample every 31 presentations
within a 256 MiB budget. Successful submissions publish completion callbacks
only for recorded samples. If a resized sample exceeds the retained-byte budget,
the diagnostic explicitly reports unsupported/incomplete and retires completed
samples while normal presentation continues. A completed archive imposes no
new size-budget restriction on later swapchain recreation. Completion follows
the existing all-queue serial retirement watermark. Acquire polls those
callbacks without waiting; only after every sample completes does a one-time
CPU checker read/invalidate memory, write statistics/PPMs and reclaim buffers.
The existing shutdown idle covers incomplete archives, resize keeps each sample's
extent/storage independent, and ordinary frames allocate no capture buffers.
Selected native present mode is logged at swapchain creation. This changes no
portable API or producer/consumer synchronization policy. Debug/Release shared/
dedicated sample checks pass, including deliberate split detection and incomplete
early exit; default all-backend regressions pass. The corrected Release visible
window passes post-capture maximize/restore; mid-capture resize/budget exhaustion
remains untested. Exact evidence/limits live in the lifecycle TODO. The copied
images precede OS/display scanout and finite samples do not prove every frame.

2026-11-29 stationary per-frame comparison reuses NO_REPLACEMENT to disable
both movement and replacement while leaving color compute active each frame.
It uses existing Release Vulkan dedicated/VSync=1 and isolated configuration;
the visible window passes three readbacks, with user observation pending.
No architecture, resource lifetime or synchronization change is introduced.
The user reports tearing even in this stationary/no-replacement per-frame case;
movement/replacement are not necessary reproduction conditions. The earlier plan
for final-swapchain capture/present-mode logging is implemented above. Ordinary
Vulkan swapchain usage remains attachment-only; the opt-in adds queried transfer
source support and completion-safe retention. No synchronization fix is claimed.

2026-11-29 original-behavior visual comparison reuses the verified Release
binary with all example diagnostic switches removed: per-frame color updates,
position jumps and replacement together, Vulkan dedicated queues and VSync=1.
No architecture/synchronization change is introduced; visual acceptance is
pending in the lifecycle TODO after both 100 ms isolated controls appeared clean.
Update: user reports tearing in the original per-frame control. The next visible
comparison keeps movement/replacement together and changes only the color gate
to 100 ms; that gate also changes compute frequency. This is not yet a backend
causal diagnosis or a rendering repair.
The user reports apparently no tearing with combined movement/replacement at
100 ms colors. Relative to the per-frame reproduction, cadence affects the
observed condition; compute gating and visible alternation are still coupled.
No new synchronization fix or architecture change follows from this feedback.

The example's opt-in MOTION_ONLY control uses existing command viewport state
for horizontal movement, restoring it after each primary draw. Vertex buffer,
material and pipeline objects remain stable and replacements are suppressed.
Viewport width is 70% of the target; no mutable transform buffer or new GPU wait
is introduced. The compute-first offscreen draw remains fixed. Common graph,
ownership and backend scheduling interfaces are unaffected. Verification is
tracked by the 2026-11-29 motion-only entry in the lifecycle TODO.
OpenGL's presenter now establishes backend-private default-framebuffer command
dimensions at Begin and clears them at End. Draws preserve explicitly set
viewport/scissor during that interval; offscreen framebuffer ownership and
Vulkan/D3D12 command behavior are unchanged. No GPU resource is allocated.
Debug/Release builds, eight bounded motion/archive/readback controls and eight
default regressions pass. The user reports apparently no tearing in the visible
100 ms motion-only comparison, as in stationary replacement. This does not
isolate combined motion/replacement or original per-frame color cadence; no
new color-tearing repair is established by these observations.

2026-11-29 visible diagnostic relaunch uses the existing stationary-replacement
control and isolated configuration. It introduces no scheduling, ownership or
backend change; observation remains tracked in the lifecycle TODO.
The first process was not on the visible desktop; the replacement launch was
verified through desktop window inventory and a direct window capture.

2026-11-29 analysis: the existing example controls do not exercise moving
geometry with stable resource identities. A possible motion-only diagnostic is
planned in the [lifecycle TODO](../../../TODO/Integration/PresentationLifecycle.md#remote-synchronization-and-next-item-analysis-2026-11-29),
after the pending stationary-replacement observation. No graph scheduling,
resource ownership or backend synchronization behavior changes in this analysis.

Motion/replacement isolation: existing GENGINE_EXAMPLE_NO_REPLACEMENT=1 skips
the triangle's every-30-frame vertex-buffer/material/pipeline replacement and
its position jumps together. Color compute and presentation remain active.
This combined control cannot distinguish resource retirement from motion alone;
no backend lifetime change is introduced by the control.
GENGINE_EXAMPLE_NO_MOVEMENT=1 instead leaves replacement enabled but uses
unchanged vertex positions. It preserves the every-30-frame replacement path,
including render-pass replacement; default movement is unchanged.

Example-only slow-color control: GENGINE_EXAMPLE_SLOW_COLOR=1 gates both
color compute dispatches with a steady-clock one-second interval.
The interval can be overridden with GENGINE_EXAMPLE_COLOR_INTERVAL_MS (1..60000,
default 1000); the 100 ms user control retains the same rendering/submission path.
Rendering, replacement and presentation continue without sleeps or new GPU waits. Default
behavior still dispatches every frame. This changes compute frequency as well
as visible color frequency; it is a diagnostic, not a synchronization fix.

2026-11-08 user-visible follow-up remains open: dragging pauses rendering and
shows uniform color, while high-speed repaired Vulkan output still appears to
tear, including VSync=1. An isolated fixed-RGB shader control retains buffer
alpha reads and compute work to isolate rapid color alternation; this adds no
architecture/synchronization change and does not invalidate or replace the
separately verified GPU mixed-pixel repair below.

Color-tearing follow-up (2026-11-07): stationary backend/VSync controls are under
investigation in the lifecycle TODO. Six Debug backend/VSync controls show
uniform stationary screenshot samples and pass readbacks, but do not reproduce
or explain the reported tearing. A subsequent GPU archive reproduced mixed
red values in Release Vulkan dedicated queues. Backend storage-buffer submission
generations now prevent subsequent cross-queue writes from overtaking earlier
material-binding reads, including presentation. See Lifetime for ownership.
Both triangle examples now have an opt-in GPU archive diagnostic: existing
graphics-copy passes retain up to 64 distinct frame layers per graph generation,
with archives retained across pipeline rebuilds. Only end-of-run verification
reads pixels on the CPU; ordinary runs allocate no archive. This checks rendered
triangle color coherence, not OS scanout, and adds no public API. Verification
evidence and remaining physical-display confirmation are in the lifecycle TODO.

Interactive lifecycle closeout (2026-11-07) verifies real window
resize/minimize/restore and normal close in both examples.
Graph ownership, backend boundaries and submission behavior are unchanged.
Both examples pass CMake Debug/Release window checks on OpenGL, Vulkan shared/
dedicated and D3D12: OS maximize resizing, minimize/restore, continuing visible
output and normal close. Arbitrary edge-drag/DPI/many-cycle stress remains open.
Per-backend evidence and bounded memory observations are in the
[owning TODO](../../../TODO/Integration/PresentationLifecycle.md).

P3 adds RGBA16F to graph color attachment validation and native queried formats.
Post-process stages use existing graph-owned framebuffer targets and declare
separate sampled inputs/attachment outputs. Intermediate lifetimes/dependencies
are resolved through the existing graph, without new submission, pooling or
aliasing APIs. HDR attachment numeric verification is tracked in the P3 TODO;
the imported texture/readback format schema remains unchanged.

Foundation follow-up (2026-10-31) validates graph target structure through the
same path for portable and legacy input, then validates device dimensions,
color attachment counts and subpass support before any new transient or
framebuffer allocation. Invalid declarations do not append graph handles. Format/
sample support beyond structural validation still belongs to native creation;
full format-specific capability reporting remains open. Existing
GPU completion ownership and compatibility adapters remain unchanged; no
pooling or aliasing is enabled. Scope/evidence: [Phase 4](../../../TODO/Rendering/Phase4.md).

Current-source CMake Debug/Release FrameGraphTriangle runs passed the attachment
preflight regression and three GPU readbacks on OpenGL, Vulkan shared/dedicated
and D3D12. This closes the initial generic preflight milestone; the 2026-11-01
follow-up below implements format/MSAA queries and framebuffer bounds. Broader
resource variants and general queue ownership remain open.

Per-format/MSAA follow-up (2026-11-01) adds format/framebuffer dimensions and
sample/resolve capability checks to target preflight, before graph allocations.
Graph passes render into backend-owned multisample attachments and expose
resolved colors through ordinary graph resources. Aliasing attachment references
retain their framebuffer owner across graph reset and later queue submissions.
This updates attachment ownership but leaves queue submission interfaces,
dependency scheduling and pooling unchanged. Remaining explicit limitations
are described in [device capabilities](../../API/Graphics/Device.md).

The MSAA diagnostic closes its graphics/transfer copy with graphics ShaderRead
consumers. It deliberately reuses the graph before the frame's presentation
completion command is submitted, so this explicit queue join is required for
that diagnostic sequence. Normal presentation completion remains caller-owned;
this work does not add arbitrary cross-graph dependency inference.

`RenderSystem` owns the presentation graph and `FrameContext`. Per frame it
acquires the swap-chain image, records `LayerRender` (`Layer::OnRender`), an
optional ImGui pass, and `Present` (`Layer::OnPresent`), transitions the
presentation image to a render target and back, then submits. `RenderGraph`
expresses pass ordering, resource versions, resource states, and subresource
ranges. D3D12 records resource/UAV barriers, Vulkan records image/buffer/memory
barriers, and OpenGL emits memory barriers without tracking image layouts.
The graph validates state/read-write and state/stage compatibility when an
access is declared, then checks the declared stage against the pass queue
during compilation. Write-only attachment/copy/presentation states cannot be
declared as reads, read-only shader/copy-source states cannot be declared as
writes, and copy states require the transfer stage. Fine graphics declarations
can name vertex, fragment, color-output, or depth-attachment scope; Vulkan maps
them to native stage masks and preserves same-state stage-intent changes with a
memory dependency, D3D12 narrows shader-read resource states, and
OpenGL conservatively synchronizes the whole resource. Vulkan derives native
access masks only from compatible declaration intent and removes compute-shader
scope from graphics command barriers. Validation runs in both Debug and
Release before transient allocation or command recording.

Renderer features can use a persistent GPU graph with `BuildGraphicsPass`,
`BuildGraphicsCopyPass`, `BuildTransferCopyPass`, `BuildComputePass`, graph-owned
targets, and `ExecuteGpu`. The graph owns command Begin/End, attachment binding,
dependency submission, and the presentation join. Versioned resources order
producers, readers, and overwrites independently of declaration order. CPU-only
`BuildPass`/`Execute` remains a compatibility path, not cross-queue GPU
synchronization. Disjoint texture ranges are capability-gated: D3D12 and
Vulkan can omit false inferred dependencies when per-mip/per-layer state is
tracked, while OpenGL and resources without metadata remain conservative. See
[RenderGraph.md](../../API/RenderGraph.md) for the exact contract.
The composable `RenderPipeline` layer above this graph is described in
[Render pipeline framework](RenderPipeline.md).

A transfer pass validates transfer-stage CopySource/CopyDestination accesses.
The graph records state/layout preparation on a graphics command, submits it
before a D3D12 COPY or Vulkan transfer command, then joins the copy submission
to consumers and presentation. OpenGL uses a graphics command buffer on its
single context. D3D12 hands 2D textures and arrays to COPY in COMMON and
tracks COPY-queue decay back to COMMON, including untouched array layers.
Vulkan keeps transfer image layouts and uses concurrent sharing by default
when queue families differ; opt-in exclusive 2D/array images use explicit
graphics/transfer release-acquire barriers for this copy path. Accesses with unchanged logical copy states
still receive backend preparation/support checks. FrameGraphTriangle exercises
the real graphics -> transfer -> graphics texture-to-array copy. Debug and
Release runs on OpenGL, D3D12, Vulkan shared, and Vulkan dedicated queues
passed both GPU readbacks and normal shutdown; D3D12 Debug Layer emitted no
issues, and the dedicated Vulkan run selected graphics=0, compute=2,
transfer=5 with no captured validation messages. Other resource types and
long-run/interactive behavior remain unverified.
The 2026-10-31 current-source recheck rebuilt CMake Debug/Release and repeated
the backend matrix after the backend-module split. OpenGL, D3D12, Vulkan
shared, and Vulkan dedicated queues passed all three readbacks and normal
shutdown; D3D12 used its debug layer without reported issues, and dedicated
Vulkan selected graphics=0, compute=2, transfer=4.
Debug D3D12 and Vulkan dedicated also completed 10,000-frame reuse checks
without captured validation issues. A 30-second Vulkan dedicated run stayed
near 414.9 MB private bytes from 10 to 30 seconds; this is bounded evidence,
not a leak-freedom claim.

An opt-in Vulkan implementation creates `Texture2D` and `Texture2DArray`
images with exclusive sharing when `GENGINE_VULKAN_EXCLUSIVE_TRANSFER_IMAGES=1`.
The graph records graphics release after copy-layout preparation, transfer
acquire/copy/release, and graphics acquire before a later reader. Ownership is
tracked per mip/layer; the existing graph semaphore edges order submissions.
Debug/Release 120-frame dedicated-family runs and a 10,000-frame Debug reuse
run passed both readbacks with no captured validation issues. Concurrent
sharing remains default; exclusive buffers and arbitrary compute/graphics
handoffs were outside that image-only milestone.
In a 32-second Debug dedicated-family opt-in run, private bytes sampled at
10/20/30 seconds stayed near 387.4 MB; this is bounded, not a general leak
guarantee.

The new opt-in `GENGINE_VULKAN_EXCLUSIVE_COMPUTE_BUFFERS=1` path creates
Vulkan storage buffers with exclusive sharing. A compute pass that accesses
one receives a graphics preparation submission, then compute acquire/dispatch/
release; later graphics access acquires the buffer. The graph preflights
unsupported exclusive resource/queue combinations before submission. Buffer
upload/readback require graphics ownership. When graphics and compute share a
queue family, no ownership preparation or native handoff is needed. This path is implemented but not
yet general-purpose; exclusive compute images remain out of scope.
FrameGraphTriangle's opt-in startup regression attempts both unsupported
combinations and verifies the exact ownership rejection before command
recording/submission. Current Debug/Release dedicated-queue runs log both
rejections while preserving all three readbacks and normal shutdown.
FrameGraphTriangle exercises both graphics-first and compute-first buffer
handoffs with real draws and numeric readbacks. Debug/Release 120-frame runs
passed on OpenGL, D3D12, Vulkan shared, and dedicated queues, with no captured
validation errors. Debug dedicated Vulkan completed 10,000 frames with both
opt-ins. In 32-second Debug runs, private bytes rose with replacement both
with and without exclusive sharing, while no-replacement controls were near
flat. This points to replacement interaction, not a proven ownership leak;
its allocation origin and longer-term behavior remain open.

Transient `Texture2D`, texture-array, storage-buffer, and storage-image
descriptions are allocated at graph compilation, exposed during pass execution,
and released at reset. The graph does not yet pool or alias their memory before
resource lifetime analysis.

## MSAA depth and preserved LOAD follow-up (2026-11-01)

Depth resolve mode travels with target declarations and render-pass cache keys.
Backend-specific resolve and persistent MSAA backing remain framebuffer-owned;
the graph schedules the resolved texture and retains the framebuffer as before.
Vulkan backing receives attachment dependencies on the graphics queue before
each pass; no compute pass or per-frame device wait is introduced. Numeric
depth and retained-load acceptance checks passed on all four backend variants
in Debug/Release, including actual frames and recreation; Debug also passed
6000 frames per variant. Existing RenderPipeline rebuilt against the final
engine and passed its four-backend lifecycle/readback checks in both builds.
Phase 4 records evidence and remaining hardware/build/lifetime limitations.
