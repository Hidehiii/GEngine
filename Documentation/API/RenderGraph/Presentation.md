## Presentation integration

2026-11-29 user-accepted closeout marks the rendering-logic investigation clear
within the recorded test scope. Physical-screen residuals remain separate from
software acceptance. Existing SLOW_COLOR=1/NO_MOVEMENT=1 controls can continue
bounded regressions; public APIs and presentation guarantees are unchanged.
The bounded one-second controls now pass in Debug/Release on all four backend
variants, with original readbacks, replacement markers and normal shutdown.
They add no new flag/API and do not establish physical-display recovery.

Rapid-color testing is suspended after a newly reported faint triangle remains
visible outside the example (2026-11-29). The test process is no longer running;
physical-display retention versus screenshot content is unconfirmed. Public APIs
are unchanged, and this observation establishes neither a repair nor panel damage.
User confirms the faint shape remains fixed across applications. Keep rapid
testing suspended while the display is assessed; this adds no API guarantee or
hardware diagnosis.

After the user's NVIDIA-setting restart, saved literal-pair samples still
alternate low/high RGB. Measured sample pacing is ~165.6 presentations/s versus
~946.8 before restart; the user now reports no visible color switching. A slow
presentation-only comparison is planned in the lifecycle TODO, not an available
new flag. Current APIs and per-frame compute behavior are unchanged.

2026-11-29 restart after the user's NVIDIA configuration update preserves the
same example flags/application settings. FIFO logs and readbacks pass; driver
configuration itself was not inspected by the agent. Public APIs are unchanged;
the physical-display result after restart remains pending.

The user's 3.033-second desktop recording (2026-11-29) shows uniform triangle
colors in representative frames; a checked interior ROI is single-colored in
all 91 decoded frames. The user still sees a spatial split on the physical
display. Recording, submitted-image and scanout evidence remain distinct;
public API semantics and synchronization guarantees are unchanged.

The supplied phone video (2026-11-29) shows changing horizontal orange/green
bands. It does not establish mixed pixels in a submitted swapchain image:
camera exposure samples a changing physical screen. GPU/window/video/naked-eye
evidence remains separate in the lifecycle TODO. Public APIs are unchanged.

Latest user feedback (2026-11-29) identifies an internal two-color boundary/band
even with literal-color-pair presentation. Sparse final GPU/window samples are
uniform, but physical-display acceptance remains open. This does not establish
a GPU, compositor or display cause, and no API guarantee changes from the report.

Example-only `GENGINE_EXAMPLE_CONSTANT_COLOR_PAIR=1` requires
`GENGINE_EXAMPLE_NO_REPLACEMENT=1` and rejects SLOW_COLOR/MOTION_ONLY. Two literal
shaders alternate the existing low/high colors every frame in the final draw,
without color-buffer reads. Original compute/offscreen work and readbacks remain.
Expect a frame-120 marker with high=60, low=60 and color updates=120. No portable
API changes. Use the existing Vulkan final-image diagnostic for numerical final
color/parity checks; those samples do not prove physical display coherence.
Debug/Release four-backend pair/default smoke matrices pass. Vulkan shared/
dedicated final-image samples match original low/high RGB and actual per-frame
parity; GL/D3D12 final RGB has no numerical capture in this batch. The visible
pair window is open for user comparison; no physical-display fix is claimed.

Latest user feedback (2026-11-29) still reports tearing in the visible final-image
diagnostic. Its finite samples pass; later frames and physical scanout are not
certified. The immutable constant-color-pair control proposed in that feedback
is now implemented above, preserving alternation without final compute-buffer
reads. It adds no common public rendering API.

`GENGINE_VULKAN_TRIANGLE_PRESENT_CHECK=1` enables a backend-private, flat-triangle
diagnostic, not a general screenshot API. In FrameGraphTriangle use Vulkan and
NO_REPLACEMENT=1 without SLOW_COLOR for the stationary per-frame reproduction.
Expect selected present-mode logs, 32 final-image samples every 31 presentations
(sample 32 at presentation 962), then a coherence pass/failure and archive-release
marker. Run at least 1200 frames or leave the window open. `Logs/TrianglePresent`
contains RGB statistics and representative/failing PPM files. RGB tolerance is
one code value and minimum foreground coverage is 5%; alpha is excluded.
Unsupported transfer-source usage or non-RGBA/BGRA8 format fails explicitly.
If retained samples would exceed 256 MiB, capture reports unsupported/incomplete
and retires after completion while presentation continues. Other backends reject
this example control. An early exit reports incomplete capture and is not
acceptance. Default APIs and other
backend behavior are unchanged. GPU-final-image coherence does not certify
physical scanout; enabling copies can also perturb reproduction timing.
Debug/Release Vulkan shared/dedicated controls each pass 32 real final-image
samples and three readbacks with FIFO selected; deliberate split and early-exit
controls are checked separately. The current visible Release diagnostic passes
its archive and post-capture maximize/restore, and remains open for user feedback.
These results do not resolve the physical-display report or certify every frame.

Earlier visible diagnostic: NO_REPLACEMENT=1 without SLOW_COLOR or MOTION_ONLY
keeps the triangle stationary and resources stable while colors update every
frame. Vulkan dedicated/VSync=1 remains selected. Three readbacks pass; visual
comparison is pending in the lifecycle TODO. No API or new flag is added.
User now reports tearing in this stationary per-frame control. The passing
readbacks do not cover final swapchain pixels. A bounded final-image diagnostic
was planned in the lifecycle TODO and is now implemented as the opt-in above,
with explicit unsupported-capability handling. It adds no public capture API.

2026-11-29 original-behavior comparison removes all example diagnostic flags
and keeps Vulkan dedicated/VSync=1 in isolated configuration. Per-frame colors,
movement and replacement resume together. Public APIs are unchanged; the visible
window is open, with user feedback pending in the lifecycle TODO.
Update: the user reports tearing in that per-frame control. It has been closed
and replaced by a combined movement/replacement 100 ms color control, using
existing SLOW_COLOR/COLOR_INTERVAL_MS flags. Readbacks pass; user comparison
is pending. No public API or backend synchronization changes are introduced.
User feedback now reports apparently no tearing in the combined 100 ms control.
Per-frame reproduction remains open; changing color cadence also changes compute
dispatch cadence. This observation changes no public API or supported guarantee.

Example-only `GENGINE_EXAMPLE_MOTION_ONLY=1` suppresses resource replacement
and uses `CommandBuffer::SetViewport` for movement every 30 frames, restoring
the full prior viewport afterward. It rejects NO_MOVEMENT. Use slow colors and
100 ms interval for comparison. The 70%-width viewport narrows the triangle;
it is not identical geometry to the original replacement control. No public API,
shader format or presentation contract changes; runtime acceptance is tracked
in the lifecycle TODO.
OpenGL final-window commands now honor existing SetViewport during the active
presentation interval, using top-left in-bounds pixels like offscreen commands.
The viewport begins at the full window; outside-pass validation remains intact.
Debug/Release motion controls pass separately on OpenGL, Vulkan shared and
dedicated, and D3D12, including readbacks and normal bounded exit. The visible
motion-only window remains open. The user reports apparently no tearing at
100 ms colors; original per-frame colors and combined motion/replacement are
not closed by that observation. Public APIs are unaffected by this feedback.

2026-11-29 visible diagnostic relaunch reuses existing example controls; no
public API or new flag is added. The window remains open for user observation.
Desktop visibility was checked after relaunch; a live process handle alone was
insufficient. This changes no presentation contract.

2026-11-29 analysis adds no presentation API or implemented example flag.
The proposed stable-resource motion comparison and its acceptance criteria live
in the [lifecycle TODO](../../../TODO/Integration/PresentationLifecycle.md#remote-synchronization-and-next-item-analysis-2026-11-29).
Existing archive checks measure offscreen pixels; final-window and physical
display acceptance remain distinct.

For the example's motion/replacement comparison, set
GENGINE_EXAMPLE_NO_REPLACEMENT=1 with the existing 100 ms color control. It
disables both resource replacement and position jumps, not color-buffer writes.
Public API semantics are unchanged; physical-display feedback remains separate.
To isolate stationary replacement, use GENGINE_EXAMPLE_NO_MOVEMENT=1 and omit
NO_REPLACEMENT. Replacements continue every 30 frames, with diagnostic log
markers for frames 30/60/90/120, while triangle positions stay fixed.

FrameGraphTriangle accepts GENGINE_EXAMPLE_SLOW_COLOR=1 to toggle its existing
GPU color buffers once per second while rendering continues. It logs update
intervals and frame counts; frame-119 readback expects actual toggle parity.
This is an example control only; public presentation APIs are unchanged.
Set GENGINE_EXAMPLE_COLOR_INTERVAL_MS=100 alongside the slow-color flag for ten
switches per second. Valid intervals are 1..60000 ms; omitted means 1000 ms.

2026-11-08: the user still observes an artifact at high speed, but uniform color
while dragging pauses rendering, including with VSync=1. An isolated shader
control fixes RGB but retains buffer alpha reads; it does not bypass all shader
buffer access or capture the swapchain. Public API behavior is unchanged; the physical-display
report remains open separately from the verified GPU archive regression.

The user-reported triangle color tearing is under investigation (2026-11-07).
Earlier visible-output acceptance covers orientation/recovery, not tear-free
stationary presentation. Six Debug OpenGL/Vulkan/D3D12 VSync off/on controls
pass numeric checks and show uniform stationary screenshot samples; the report
remains open for physical-display confirmation. A later GPU archive reproduced
mixed pixels on Release Vulkan dedicated queues; storage-buffer binding
submissions now carry cross-queue completion generations, including presentation.
No API change; see the lifecycle TODO for controls and verification.
For the examples only, GENGINE_EXAMPLE_COLOR_COHERENCE_CHECK=1 enables archived
triangle-pixel checks. FrameGraphTriangle verifies at frame 119; RenderPipeline
verifies on a bounded normal exit (set GENGINE_RENDER_PIPELINE_FRAME_LIMIT=120).
The checker uses existing Texture2DArray readback and graph copy APIs. It does
not read final swapchain pixels and cannot certify physical tear-free scanout.

The 2026-11-07 interactive lifecycle closeout changes no public API. Real window
resize/minimize/restore checks are separate from synthetic target resizing;
Both default examples pass Debug/Release OS maximize resize, minimize/restore
and normal close on all four backend variants. This does not establish long-run
memory stability or arbitrary edge-drag/DPI coverage. Results are tracked in the
[lifecycle TODO](../../../TODO/Integration/PresentationLifecycle.md).

`RenderSystem` imports the selected swap-chain image as `PresentationBackBuffer` for every frame. It records a `Present -> RenderTarget` transition before layer presentation and a final `RenderTarget -> Present` transition before submission.

Layers normally should not manipulate that swap-chain state directly. Draw through `GraphicsPresent::Render` from `Layer::OnPresent`; the renderer owns target binding, clearing, transitions, command-list close and presentation.

For Vulkan, the legacy swap-chain render pass currently owns the native
`Present <-> ColorAttachment` image-layout transitions. The graph still tracks
the presentation resource for ordering, but does not emit a duplicate native
barrier for that image. This is an implementation boundary; layer code remains
backend-neutral.
Presentation synchronization is also backend-owned: Vulkan uses per-frame
acquire semaphores and per-swap-chain-image present semaphores. No public
presentation API or graph declaration changes.

## Rules

- Declare each resource read/write access in the graph instead of adding backend-only state transitions inside a layer.
- Make write-after-read and write-after-write operations explicit through `Read`/`Write`; the graph derives ordering dependencies from them.
- Reset the graph every frame before creating that frame's passes.
- Keep pass callbacks focused on recording commands. Long-lived ownership
  belongs outside the graph; use transient descriptors only for frame-local
  working resources.
