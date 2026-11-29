# FrameGraphTriangle

## Storage-buffer memory aliasing

Implemented and verified: GENGINE_EXAMPLE_ALIAS_CHECK=1 selects a fixed-
presentation GPU workload. GENGINE_ALIAS_EPOCHS=3..100 controls batches of 32;
set GENGINE_EXAMPLE_FRAME_LIMIT to epochs*32+8. Omit other diagnostic flags.
Two distinct transient storage buffers share one backing allocation, ordered by
compute A -> graphics A -> compute B -> graphics B dependencies. A/B outputs have
different generation-specific pixels archived into ordinary texture arrays.
Each batch checks output, drops/reset recordings, retains one sibling alone,
then verifies final owner/native allocation drain. Logs/Aliasing.csv records
backing versus separate allocation bytes; these exclude allocator block overhead.
Contract checks reject missing dependency paths, overlapping use, same-pass use,
CPU/transfer access, pool combinations, mismatched sizes, exports and graph replay.
OpenGL/exclusive Vulkan explicitly reject aliasing without allocation and exit
normally after a 24-frame fixed-color control. This does not add texture aliases.
Run Tests/MemoryAliasing.py with --logs and optional --epochs/--backend; use
--backend VulkanDedicated --exclusive-buffers for the rejection control.
Debug/Release --epochs 20 matrices pass: 640 generations/20 drains on Vulkan
shared/dedicated and D3D12; GL/exclusive controls reject and exit normally.
Evidence: build/memory-aliasing/final-* and final-exclusive-*. Three unsubmitted
discard/recompile generations and a retained sibling/backing-allocation probe
also pass. VMA returns to baseline 11 at every drain; D3D12 has no allocation
census. Buffer requirements halve per pair, without a total-VRAM/speedup claim.
Only one equal-size pair and whole-buffer graphics/compute storage accesses are
supported. General texture/view aliases, pooling and exceptional failure injection
remain outside this bounded check. Use a fresh log directory.
`--early` (GENGINE_ALIAS_EARLY_EXIT=1, frame limit 5) checks normal shutdown before
the first diagnostic drain; expect an explicit incomplete-verification marker,
never the full-pass marker. Debug/Release supported-backend controls pass in
build/memory-aliasing/early-*. Supplied CommandBufferCount=8 fits activation,
draw/copy/readback work. Shapes alternate 4/8 pixels and buffer sizes 16/32 bytes;
manual window/DPI stress is separate. Pixel mismatch, native diagnostics, missing
drains or failure to exit normally fail the runner.

## Resource lifetime regression

Pool mode (implemented and verified): add GENGINE_EXAMPLE_POOL_CHECK=1
to the lifetime flags below, or pass --pool to Tests/ResourceLifetime.py. The
contract probes check held owners, weak lease expiry, dimensions, cache limits,
Clear and imported-resource invalidation. GPU workload pools arrays, storage
buffers/images and targets; odd generations import retained views (eviction),
even ones permit target reuse. Each batch verifies pixels; final Clear must
restore the native allocation baseline. Expect Pool contracts/epoch/regression
markers. Raw Texture2D reuse has compile/lease coverage, not a new GPU copy API.
Debug/Release four-backend --pool --epochs 20 and dedicated Vulkan --exclusive
checks pass: 640 generations/20 drains each, with 355..392 creations for 2560
pooled requests. Logs: build/resource-pool/{final,exclusive}-{Debug,Release}.
Checks include native-owner attachment views, mip/format mismatches, first-use
LOAD rejection, dropped recording and shutdown. Intermediate drains keep the
cache; the last Clear restores the Vulkan allocation baseline. The internal GPU
reference color changes by generation to catch stale data; visible color stays
fixed. Cache bytes are conservative payload estimates, not total VRAM usage.

Set `GENGINE_EXAMPLE_LIFETIME_CHECK=1` and `GENGINE_EXAMPLE_FRAME_LIMIT=120`;
omit other example diagnostic flags. Default three epochs exercise 96 resource
generations. `GENGINE_LIFETIME_EPOCHS=3..200` extends the workload; choose a frame
limit at least epochs*32. The visible output is fixed-color, not rapid flashing.
Each generation runs compute buffer/image writes, graphics consumption, transfer
copies, repeated compilation, immediate graph reset and later use of retained
attachment views. Sizes alternate 4/8 pixels. At each 32-generation endpoint the
diagnostic waits/drains, checks all reference pixels and expired weak owners,
and checks zero submission/retirement backlog plus Vulkan allocation baseline
(pool mode compares the allocation baseline after final Clear).
Expect recording/discard, epoch-drained and `Lifetime regression passed` markers,
normal shutdown and `Logs/Lifetime.csv`. These endpoint waits are diagnostic,
not a rendering performance/lifetime workaround. GL native allocator/serial and
D3D12 allocator statistics are explicitly unavailable. Initial Texture2D barrier
probes cover discard ownership; actual GPU texture pixels use target attachments.
Startup recycles idle command slots before taking the allocation baseline.
Debug/Release each pass four separate 640-generation/20-drain runs and Vulkan
dedicated exclusive runs, with clean native diagnostics, numeric output and
normal shutdown. Evidence: build/lifetime-regression/stress-{Debug,Release}
and exclusive-{Debug,Release}. This is bounded coverage, not a census of all
native objects or proof of long-duration driver memory stability.

2026-11-29 status: user accepts the tested rendering logic as clear. The faint
shape remaining across applications is recorded separately as an unresolved
physical-display observation, not a confirmed hardware diagnosis or new engine
fault. Continue only bounded low-frequency controls for this closeout; do not
interpret earlier rapid-color launch recipes as a request to restart them.
Eight four-second Debug/Release controls with SLOW_COLOR=1, NO_MOVEMENT=1,
VSync=1 and normal resource replacement pass all three original readbacks,
four one-second updates and normal exit across OpenGL, Vulkan shared/dedicated
and D3D12. Evidence: `build/accepted-rendering`. No test window remains open.

## Literal-color presentation comparison

Set `GENGINE_EXAMPLE_CONSTANT_COLOR_PAIR=1` and
`GENGINE_EXAMPLE_NO_REPLACEMENT=1`. Omit SLOW_COLOR/MOTION_ONLY. The triangle
stays centered and alternates the original low/high colors each frame using two
preloaded literal shaders; the final draw binds no color buffer or uniform.
The original compute/offscreen workload and three readbacks continue. Expect
`Constant color-pair presentation verified: high=60, low=60` at frame 120.
Use GraphicsAPI 2, VSync 1 and dedicated queues for the current visual comparison.
Optionally enable GENGINE_VULKAN_TRIANGLE_PRESENT_CHECK and a 1200-frame limit
to verify final color/parity. Without the limit, observe color splitting/residual
silhouettes for 20 seconds, then close normally. This is an isolated diagnostic
whose changed final dependencies can affect timing, not a proven bug fix.
Debug/Release four-backend pair smoke and default matrices pass. Reproduce pair
smoke with `Tests/RenderingFoundation.py --constant-color-pair` and Vulkan final
RGB/parity checks with `Tests/VulkanTrianglePresent.py --constant-pair`, supplying
the executable and fresh `--logs` path as in Tests/README.md. Evidence lives in
`build/constant-pair`. The current visible pair's physical-display result remains
pending; numerical GL/D3D12 final RGB, extended resize and memory are not covered.
User feedback now confirms simultaneous two-color regions/bands in this literal
pair control. Final ColorData consumption is not necessary for the reported
symptom. Sparse GPU and foreground window samples remain uniform; the lifecycle
TODO keeps physical-display diagnosis open rather than claiming a fix.

## Final-window Vulkan triangle archive

Set `GENGINE_VULKAN_TRIANGLE_PRESENT_CHECK=1`,
`GENGINE_VULKAN_DEDICATED_QUEUES=1`, and `GENGINE_EXAMPLE_NO_REPLACEMENT=1`.
Select GraphicsAPI 2 and VSync 1; omit slow-color/motion-only flags.
Set `GENGINE_EXAMPLE_FRAME_LIMIT=1200` for a bounded check or omit it to observe.
The backend captures 32 final swapchain images at a 31-presentation stride,
then checks each triangle's RGB consistency after GPU completion. Expect
`Triangle present coherence passed`, an archive-release marker, the three
frame-119 readbacks and normal bounded shutdown. A color split fails with
statistics and PPM evidence under `Logs/TrianglePresent`; an exit before enough
samples reports incomplete capture. A single foreground color on black is
required; do not combine ImGui, MSAA or arbitrary test shaders with this checker.
Memory is bounded to 256 MiB; unsupported format/usage fails explicitly. If
samples exceed the budget, capture reports unsupported/incomplete and safely
retires samples while the window continues rendering. A completed archive does
not constrain subsequent resize dimensions.
Resize should preserve per-sample dimensions/storage and the selected mode is
logged on recreation. No per-frame CPU/GPU wait is added, but GPU copies and
one-time CPU checking can affect timing. Captures precede physical scanout.
Other backends explicitly reject the Vulkan-only example flag. Verification
for this diagnostic is recorded in the lifecycle TODO, separately from older
offscreen color-archive results.
Current Debug/Release shared/dedicated final-image controls pass, including
deliberately split output and incomplete early shutdown. See
`Tests/VulkanTrianglePresent.py` and `build/final-present` for reproducible
normal/split/early runs, CSV memory samples and saved images. After a diagnostic
budget correction, the visible Release window passes post-capture maximize and
restore. Mid-capture resize/budget exhaustion and unsupported hardware paths are
not runtime-verified; user physical-display feedback remains pending.

## Motion with stable resources

Set `GENGINE_EXAMPLE_MOTION_ONLY=1`, `GENGINE_EXAMPLE_SLOW_COLOR=1` and
`GENGINE_EXAMPLE_COLOR_INTERVAL_MS=100`; omit `GENGINE_EXAMPLE_NO_MOVEMENT`
(the combination is rejected). Select GraphicsAPI 2, VSync 1 and
`GENGINE_VULKAN_DEDICATED_QUEUES=1` for the current visual comparison.
All every-30-frame replacements are skipped. Existing per-draw viewport state
alternates horizontally every 30 frames; its width is 70% of the target, so
the triangle is narrower than the default. No shader/buffer update implements
motion. Offscreen and final-window primary draws use the same control, restoring
the viewport before other draws. The compute-first offscreen triangle stays fixed.
Expect four `Motion-only frame` markers at 30/60/90/120 with replacements=0
and stable pipeline/material/vertex-buffer identities, plus three readback passes.
For bounded checks set `GENGINE_EXAMPLE_SECONDS=4`; for observation omit limits.
Resize should retain in-bounds motion and normal close should exit cleanly.
Watch for internal color splits or residual silhouettes; offscreen coherence
does not certify final-window pixels or physical display behavior.
Current-source Debug/Release builds and four-second checks pass on OpenGL,
Vulkan shared/dedicated and D3D12: 64 archived frames, three numeric readbacks,
four identity/motion markers and normal exit per run. Eight default 120-frame
regressions also pass. Logs: `build/motion-only/verified` and
`build/motion-only/default-{Debug,Release}`. The user reports apparently no
tearing in the visible 100 ms motion-only control. Original per-frame colors,
combined motion/replacement, and extended resize/memory behavior remain open
in the lifecycle TODO.

For a stationary comparison with the 100 ms color control, add
`GENGINE_EXAMPLE_NO_REPLACEMENT=1`. This disables resource replacement and
position jumps together while preserving GPU color updates; it is not an
independent test of motion versus resource lifetime.

Use `GENGINE_EXAMPLE_NO_MOVEMENT=1` without NO_REPLACEMENT to keep the triangle
stationary while replacing resources every 30 frames. Expect replacement log
markers at frames 30/60/90/120; color updates and rendering continue normally.

Set `GENGINE_EXAMPLE_SLOW_COLOR=1` for a one-second color-toggle control with
normal rendering speed. Both compute updates are gated; no sleep or new GPU
wait is added. Expect an orange/dark-red change about once per second and
`Slow color update` log lines at intervals of at least 1000 ms. Observe whether
a single switch splits the triangle internally. Default behavior is unchanged.
Add `GENGINE_EXAMPLE_COLOR_INTERVAL_MS=100` for ten switches per second.
Intervals accept 1..60000 ms and default to 1000 ms; rendering is not throttled.

Interactive color isolation (2026-11-08): the isolated run assets under
`build/window-lifecycle/user-visible-20261108-fixed-rgb` fix fragment RGB to
orange but retain ColorData alpha reads, compute updates and resource replacement.
Vulkan dedicated queues and VSync=1 match the preceding user-visible control.
This diagnoses rapid color alternation only; it does not eliminate buffer reads
or prove final presentation correctness. Project shader assets remain unchanged.

## Optional color-coherence diagnostic

Set GENGINE_EXAMPLE_COLOR_COHERENCE_CHECK=1 and GENGINE_EXAMPLE_FRAME_LIMIT=120.
The example archives the first 64 rendered frames into distinct GPU array
layers before the later empty attachment-clear pass, then checks triangle pixel
colors at frame 119. Expect `Triangle color coherence passed: 64 archived frames`.
Mixed red values, insufficient triangle coverage or a missing marker fail the
diagnostic. Normal runs allocate no archive. See [regression commands](../../Tests/README.md#triangle-color-coherence).
This does not capture final swapchain pixels or certify physical scanout.

## Interactive lifecycle verification (2026-11-07)

Current-source CMake Debug/Release windows passed visible color/motion, OS
maximize resize, minimize/restore, three frame-119 GPU readbacks and normal
title-bar close on OpenGL, Vulkan shared/dedicated and D3D12. The local backend
configuration was preserved through isolated working directories. See
[lifecycle evidence](../../TODO/Integration/PresentationLifecycle.md) for logs,
known GL performance warnings, bounded memory and remaining edge-drag/DPI/stress
coverage. Historical unverified statements below describe their original batches.

## Required Agility SDK (2026-11-01)

CMake/Premake require the prepared Agility 1.619.5 runtime through
GE_AGILITY_SDK_ROOT or Premake --agility-sdk. Follow the
[setup guide](../../Documentation/Guides/BuildAndRun.md#changing-sdkruntime-versions).
Native CMake scripts validate/deploy D3D12/ beside this executable; copy it with
the application. Missing or mixed-version files fail before device creation.
Expected logs are SDK=619, debug=true and synchronizedQueueValidation=true when
GENGINE_D3D12_DEBUG_LAYER=1. No PowerShell build step or system DLL replacement.

For the concrete Event-handle regression, run Tests/D3D12HandleGrowth.py with this
native executable, --frames 30000 --layer 1 --max-event-growth 256
--required-sdk 619 --logs <fresh directory>. It requires three GPU readbacks,
normal shutdown, actual app-local Core/layer module paths, complete validation
flags and bounded native Event counts. Debug/Release 30000-frame runs pass with
Event ranges 293..308 / 301..315; private bytes 173297664->174170112 /
172359680->172478464. Logs: build/agility-required/handles-{Debug,Release}/.
All-backend Debug/Release MSAA/format/resize/LOAD tests pass separately; non-ASCII
executable paths and a packaged launch from an empty cwd also pass. Shutdown
live-object summaries occur while context-owned children still exist.

## Per-format and MSAA regression

Set `GENGINE_EXAMPLE_MSAA_CHECK=1` and `GENGINE_EXAMPLE_FRAME_LIMIT=120`, or use:

```bat
python -B Tests/RenderingFoundation.py dist/pipeline-lifecycle/windows-x86_64/Debug/FrameGraphTriangle/FrameGraphTriangle.exe --msaa --logs build/msaa/Debug
```

Run the command from the repository root with your actual executable path;
replace Debug with Release for that matrix. `--backend OpenGL`, `Vulkan`,
`D3D12` or `VulkanDedicated` restricts the runner to one backend. It copies
assets/config into isolated directories and records runtime.log/memory.csv.
CMake discovers MsaaChecks.cpp through its existing CONFIGURE_DEPENDS glob;
regenerate Premake projects to discover the added source through src/**.cpp.

At frames 0, 30 and 60 the example logs all existing attachment-format queries,
instantiates supported single-sample color formats, and rejects unsupported
sample counts before graph allocations or native factory creation. For supported
1x/2x/4x/8x counts it renders distinct red/green MRT outputs at 31x29 and 47x33,
with no depth, D24S8 or D32 depth, then copies resolved colors to two array
layers for numeric readback. A farther blue draw must remain occluded when
depth is enabled; multisampled edges must contain fractional coverage values.
Each case executes three times, checks explicit device resize/sample count,
and retains an attachment reference across graph Reset. All three backends switch
the second/third render to preserved MSAA LOAD where reported supported.
Unsupported explicit depth modes are checked for rejection before allocation.

Expected markers: `MSAA format`, `MSAA pixels passed`, and three
`MSAA matrix passed` records followed by the normal three frame-119 readbacks
and shutdown. Unsupported cases log a skip or rejection based on queried
capabilities; a pixel mismatch, missing fractional edge, native validation error,
or hanging run fails verification. These are offscreen numeric checks, not
manual final-window pixel inspection. Supported D3D12 depth resolve and Vulkan
preserved MSAA LOAD are included; no count is silently reduced.

Verification (2026-11-01): GE_WITH_MONO=OFF CMake Debug/Release builds and
120-frame GL, Vulkan shared, D3D12 layer-on and Vulkan dedicated runs passed.
Each logged three 24-case matrices (18 multisample cases each) plus normal
frame-119 readbacks/shutdown. Debug also passed 6000 frames per variant. Final
logs are build/msaa/verified-{Debug,Release}/ and stress-Debug/; GL's final
format-bound recheck is in final-limit-stress-Debug/ and final-limit-Release/.
No final D3D12 warnings/errors or Vulkan validation diagnostics were captured.
This does not establish numeric depth-sampling semantics, counts above 8,
Premake/script integration or long-term memory stability. Existing D3D12
debug-layer handle growth remains an independent open diagnosis.

Foundation startup regression (2026-10-31): prints color attachment count,
maximum texture dimension and uniform-buffer byte capacity. It rejects 13
malformed target descriptions through each portable/legacy overload and checks
that rejected declarations consume no graph handles. Device-limit and unsupported
subpass checks must leave both a sentinel transient buffer and an earlier valid
target unallocated. Expected marker: `Foundation attachment preflight passed:`.
These checks execute in Debug and Release before the normal rendering workload.
Run the isolated backend/lifetime matrix described in
[Tests/README](../../Tests/README.md#rendering-foundation-and-lifetime-controls).
Per-format multisample support and full removal of legacy render-pass contracts
remain open; structural sample validation is not a hardware support query.

Current verification: isolated GE_WITH_MONO=OFF CMake Debug/Release builds and
120-frame OpenGL/Vulkan shared/D3D12/Vulkan dedicated runs passed all foundation
checks, three readbacks and normal exit 0. Four matched 30,000-frame Release
D3D12 layer/replacement controls also passed. Native validation errors were
absent; validation-enabled memory/handle growth still requires attribution.
See build/foundation/ for local logs/CSV and
[the lifetime diagnosis](../../TODO/Integration/D3D12Memory.md). No visual or
actual window interaction checks are claimed.

Open FrameGraphTriangle.gproject in the Qt editor to load
Assets/Scenes/Default.gscene automatically: a red quad on the left and a cyan
quad above center on the right, rendered by the shared scene path. Project >
Project settings changes this editor default using a project-relative path.
This editor document does not replace the native frame-graph workload below;
the standalone/exported example still runs its existing graph and readbacks.

For the cross-frame D3D12 UAV regression, build/export this example and run:

```bat
python Tests/D3D12QueueRegression.py <packaged-root-exe> --logs build/d3d12-queue-check
```

The check explicitly enables the real D3D12 debug layer in Debug or Release and
runs 120-frame replacement and no-replacement cases, then discarded recording
with two synthetic target resizes, followed by a bounded 15-second stress run.
Expected: triangle/color behavior remains the same, three frame-119 readbacks,
exit 0 and no D3D12 warnings/errors. An active info-queue logger is required.
`GENGINE_EXAMPLE_DISCARD_RECORDING=1` records a graphics UAV barrier but never
submits it before the compute-first graph; hanging indicates an unsignaled token.
The resize case requests the existing 960x540/1280x720 sequence; it is not a manual
window/DPI/minimize test. Logs/CSV sample the actual Runtime process's handles
and private bytes. Existing layer-on handle growth remains a separate diagnosis;
normal shutdown/readbacks do not prove flat process memory.

The included `FrameGraphTriangle.gproject` can be opened in the Qt editor through
File > Open project. Project > Package project asks for output directory,
executable name and optional logo image,
then automatically compiles the project and engine and publishes a root
FrameGraphTriangle.exe with Runtime/, Data/, and Metadata/ folders. The descriptor has
only schemaVersion/name. No existing executable or packaging fields are needed.
Run the generated root EXE directly; it mounts the validated archive and reads
assets on demand. Config/Config.ini and Cache/Shaders/<API>/ live directly under
the game root, along with Logs/ and UserData/. Configuration is not in .gpak.
The output has no loose Assets directory or script launcher.

For current automatic packaging, see the [export guide](../../Documentation/Guides/GameExport.md).
The former directory-deployment smoke scripts were removed. The native
`.gproject` pipeline now compiles the project, creates the `.gpak`, publishes
the categorized output, and validates repeated builds through the editor's
`--packaging-self-test`.

For the custom-name/logo regression, run the built Qt Host with
`--packaging-self-test` (or CTest `EditorPackaging`). It builds `TriangleGame.exe`,
checks the embedded blue/white test logo pixels and matching runtime/pack/manifest,
then launches the root entry from an unrelated working directory for 120 frames.
Expected: normal exit and all three frame-119 readbacks. It also checks zero-copy
repeat, failure preservation, cancel/retry, renaming to `Renamed Game`, clearing
the logo and reopening preferences. Missing icons, old filenames, changed project
metadata or nonzero copies on an unchanged repeat fail the check. This packaging
test does not exercise manual resize; rendering resize/replacement/shutdown checks
remain separate below.

Set `GENGINE_EXAMPLE_RESOURCE_CHECK=1` with `GENGINE_EXAMPLE_FRAME_LIMIT=120` to
check owned background reads, 2x2 PPM decoding/upload, FBX memory-stream import and
scene YAML deserialization. ResourceProbe_texture.gasset and
ResourceProbe_mesh.gasset wrap the existing
GpuDriven cube fixture. The compute shader also reads its HLSL include through
the resource interface. All runtime resources use `.gasset`, and the scene uses
`.gscene`. Expected: the usual triangle and color changes, all three
GPU readbacks, resource-check messages and normal shutdown; a packaged run must
have no Assets directory even after shader compilation. Cache/Shaders/<API>/ and Logs
remain writable in the game root. This check uses the same logical paths in
development mode. It does not validate manual resize or full material restoration.

`python Tests/ResourcePackRuntime.py <package-root-exe> --logs <log-directory>`
temporarily selects each backend through external Config/Config.ini, runs cold and
warm launches, verifies unchanged nonempty cache files and include invalidation,
rejects corrupt/missing packs and missing external config, and restores config/pack.
It preserves source
Config.ini; run it on a test package with no concurrent users. Focused malformed
archive/concurrency regression commands are in [Tests](../../Tests/README.md).

Set `GENGINE_EXAMPLE_IMGUI=1` to enable the dependency-upgrade UI smoke window.
Expected: readable version text, a working click counter, and a window that can
be dragged outside the main viewport. Check resize and normal shutdown on each
backend; missing text, assertions, validation errors, or crashes indicate failure.
This checks fonts and backend UI submission, not editor image/gizmo behavior.

The main UI pass renders to an offscreen target; this example still presents its
triangle. A normal exit validates submission and teardown, not visible UI pixels.
Visual inspection, actual detached-window interaction, and long-run memory remain
separate manual checks. All twelve Debug/Release graph/UI backend runs exited 0
after 120 frames during the local 2026-10-22 upgrade validation.

Dependency upgrade validation: this example exercises SPIRV-Cross reflection and
the OpenGL SPIR-V-to-GLSL path. Run Debug and Release on each backend using the
bounded run instructions below. It does not validate editor docking, image
buttons, fonts, or gizmo manipulation; those require separate editor checks.

This is a GPU graph and presentation regression example. It renders a triangle
whose orange/green color is computed through public engine APIs; it does not include D3D12,
Vulkan, or OpenGL headers and it does not access native handles.

The graph records graphics -> compute -> graphics work, owns the offscreen
attachments and joins every submission before presentation. The
engine's `RenderSystem` builds the following per-frame graph around the layer
draw:

```text
LayerRender (graph: read color -> compute color -> read updated color)
    -> Present (visible triangle draw) -> ReleasePresentation
                                      Present -> RenderTarget -> Present
```

Run the project after selecting the desired `GraphicsAPI` in `Config.ini`.
The runtime keeps stdout logging and writes core/application records to
`Logs/GEngine.log` under this example's working directory. Set
`GENGINE_LOG_LEVEL=info` to suppress trace/debug records or
`GENGINE_LOG_FILE` to choose another path. File records contain timestamp,
level, logger name, and message; the default rotates at 5 MiB and retains
three old files. `GENGINE_LOG_MAX_BYTES` and `GENGINE_LOG_MAX_FILES` override
those limits. To turn off local saving at compile time, build **GEngine** with
`GE_ENABLE_LOCAL_LOG_SAVE=0`; this retains console messages and level filtering.
Setting the macro only in this example cannot change an already-built engine.
`GENGINE_EXAMPLE_LOG_STRESS=1` emits core records from two worker
threads at frame 30, bracketed by application records. With
`GENGINE_LOG_MAX_BYTES=1024`, a run of at least 31 frames exercises rotation;
inspect the active and `.1.log` files while the process runs and after normal
shutdown. This diagnostic is opt-in; ordinary frames do not generate it.
An invalid or unwritable log path should warn on stdout without stopping the
example. This check does not require Visual Studio or desktop interaction.
At frame 119 a one-time synchronous readback verifies the compute-written color
against an expected value different from the original CPU value. Success logs
`GPU graph compute readback passed after 119 frames.` A mismatch throws before
the next frame. Use a frame limit of at least 120 to include this check.
Close it after several seconds as a quick check that command buffers, presenter
fences/events, and cached render resources are released while the graphics
context is still alive.  It also exercises the record-then-submit frame path:
drawing ends command recording first, and the presenter submits it only after
swapchain synchronization is assembled. On Vulkan, this additionally verifies
that the presentation submit waits for the acquire semaphore and the off-screen
submission dependency without keeping synchronization state in a command
buffer.

For non-presentation work, submit a completed command buffer through the
portable device queue:

```cpp
auto& queue = Graphics::GetRenderDevice().GetQueue(COMMAND_BUFFER_TYPE_GRAPHICS);
queue.Submit(commandBuffer);
```

Startup also declares a graph attachment through
`RenderGraph::AttachmentSpecification`. On Vulkan it requests one explicit
subpass and executes it; on OpenGL and D3D12 it verifies that subpass
semantics are rejected through capability reporting before target allocation.
Startup logs one device-derived capability snapshot and every queried source
used to derive its feature booleans.

## Resource replacement check

The merged example replaces materials, vertex buffers and graphics pipelines
every 30 frames. It also calls `SetRenderPassOperation` on the graph-owned
offscreen framebuffer to preserve the remote Vulkan render-pass retirement
regression. This runs alongside the graphics/compute graph and frame-119
numeric readback. `GENGINE_EXAMPLE_NO_REPLACEMENT` disables all these replacements
for baseline comparisons. Merged-version results are tracked separately in
[cross-computer integration](../../TODO/CrossComputerIntegration.md).

The D3D12 presentation path now rebuilds back buffers after a nonzero window
resize; zero-size/minimized windows skip rendering until restored. The example
continues to draw the offscreen graphics/compute result and presentation
triangle, so a manual resize check should see the triangle and color/motion
resume at the new size. Check both frame-119 readbacks, D3D12 debug output,
repeated resize, minimize/restore, and normal shutdown. These interactive
checks were reported successful by the user on 2026-10-18; the agent did not
control the desktop or capture manual debug/memory measurements.
For a noninteractive D3D12 path check, set
`GENGINE_EXAMPLE_SYNTHETIC_RESIZE=1` with `GENGINE_EXAMPLE_FRAME_LIMIT=120`.
After frames 30 and 60 the example sends 960x540 then 1280x720 resize
events without resizing the native window. Expect two `D3D12 swap chain
resized` messages, both frame-119 GPU readbacks, and normal shutdown.
Unset the switch for ordinary runs; this does not cover actual OS resize or
minimize/restore.
The 2026-10-18 Debug/Release 120-frame D3D12 checks logged both recreations,
passed both GPU readbacks and exited normally. Debug logged only the existing
initial UAV-state warning. OpenGL and Vulkan short runs passed without
resize, so they provide regression evidence only.

A subsequent matched 60,000-frame D3D12 Debug diagnosis used
`GENGINE_D3D12_LIFETIME_TRACE=1` and compared the Debug Layer on/off, then
kept the layer on while setting `GENGINE_D3D12_INFO_QUEUE_LOGGER=0`. All three
runs passed both readbacks and normal shutdown. Private-byte growth persisted
without the polling logger, with sampled GPU process memory and live pipeline
count stable; see the TODO for measurements and remaining ownership work.
The Debug and Release engine/example builds passed; a 120-frame Release D3D12
smoke run also passed both readbacks and normal shutdown.

Merged-version verification (2026-09-19/20, VS2022): Debug and Release builds
passed; OpenGL, Vulkan (shared and dedicated queues), and D3D12 each completed
120 frames with successful compute readback and normal shutdown. A 65-second
Debug replacement stress run on each API showed no sustained sampled memory
growth. VS2026 Debug and Release verification completed on 2026-09-21: all four
of those 120-frame backend scenarios passed, and dedicated Vulkan selected
separate graphics, compute, and transfer families. Manual visible output,
resize, and minimize remain unverified. The same Debug and Release runs
exercised the portable attachment/subpass check; Vulkan validation layers were
unavailable on this host, so those Vulkan runs fell back to no validation layer.
The capability reporting follow-up was also verified in Debug and Release on
2026-09-21: OpenGL 4.6, Vulkan 1.4.341 with both queue-selection modes, and
D3D12 feature level 12.2 each logged their queried sources and passed the
120-frame readback/shutdown regression.

Set `GENGINE_EXAMPLE_FRAME_LIMIT` to a positive frame count to request normal
shutdown after that many rendered frames; omit it (or use zero) for interactive
testing. The run logs its completed-frame count before calling Application::Close.
Latest verification (2026-09-12): the final Debug and Release engine/example
builds passed. All three backends completed 120 frames in Release with exit code
0. With `GENGINE_EXAMPLE_SECONDS=20` and no frame limit, Debug completed 49,924
OpenGL frames, 18,780 Vulkan frames and 12,172 D3D12 frames, each through normal
application shutdown. D3D12 debug logging was enabled and joined at shutdown;
no Vulkan validation errors or D3D12 errors were logged. OpenGL logged the known
shader-recompilation performance warnings. These runs exercise startup graph
regressions and repeated replacement, but do not establish visual correctness,
interactive resize, long-run memory stability or GPU compute-chain correctness.
See `TODO/RenderingArchitecture.md` for memory samples and outstanding work.

The older verification entries below are historical; the latest runs supersede
their outstanding normal-shutdown and Release smoke checks only.

The current example additionally records a real graphics -> compute -> graphics
chain through `ExecuteGpu`. Both graphics passes use a graph-created 512x512
color/depth target and read a shared raw storage buffer. Between them a compute
shader changes the buffer's red color component. Presentation reads that result
after joining the graph. The triangle alternates orange/green rapidly and still
moves left/right during pipeline replacement. No layer-side Begin/End/Submit or
native synchronization calls are used for offscreen work.

Set `GENGINE_EXAMPLE_NO_REPLACEMENT=1` to disable the 30-frame pipeline/material/
vertex-buffer replacement while preserving the same rendering workload, for
memory-growth isolation. Unset it to restore replacement. Combined with the
seconds limit, both cases request normal shutdown.
For D3D12, `GENGINE_D3D12_LIFETIME_TRACE=1` logs total-created and currently-live
pipeline counts every 1,000 creations, plus pending submissions, deferred
releases, and info-queue counts every 10,000 tracked submissions. Compare
private bytes with
`GENGINE_D3D12_DEBUG_LAYER=1` and `0`; live object counts alone do not prove that
driver allocations are reclaimed.
For an opt-in Debug D3D12 shutdown count comparison, set both
`GENGINE_D3D12_DEBUG_LAYER=1` and `GENGINE_D3D12_LIVE_OBJECTS=1`. The engine
logs available live-device-object summary messages after this example and the
renderer release their objects; context-owned objects are still live. Compare
the same report after short and long bounded runs. This does not capture CPU
allocation stacks or establish that process private-byte growth is a leak.
In a Debug Layer-on comparison, the 120- and 60,000-frame shutdown summaries
had identical object-category counts, while the long run's private bytes rose.
The layer-off 60,000-frame and 80-second controls stayed near-flat. All runs
passed the two GPU readbacks and normal shutdown. Native CPU allocation
ownership remains unresolved.
An approved 60-second WPR heap trace later found more range-end outstanding
heap allocations with the D3D12 Debug Layer on. Identified growth paths pass
through `d3d12SDKLayers.dll` and the NVIDIA user-mode driver; one is reached
from `D3D12CommandBuffer::ResetRecording`. The 1,964.3-KiB group includes
NVIDIA driver frames; a smaller 525.4-KiB `ntdll`-only group remains
unattributed, so these traces do not establish a permanent leak. See
[D3D12 diagnostics](../../Documentation/Diagnostics/D3D12Diagnostics.md).
The D3D12 storage-buffer creation path now transitions COMMON to UAV before
the graph imports the buffer as ShaderWrite. A 120-frame Debug Layer-on run
must pass both frame-119 GPU readbacks, exit normally, and show no initial
UAV-state warning. The corrected 60-second layer-on/off checks passed, but
private-byte growth persisted only with validation on; this example does not
prove a runtime/driver leak or its fix.
In a 60,000-frame Debug Layer-on isolated run with this trace, both readbacks
and shutdown passed. Pending submissions stayed at 1-10, deferred releases
at zero, and sampled GPU memory flat while process private bytes grew; see
[D3D12 diagnostics](../../Documentation/Diagnostics/D3D12Diagnostics.md).
Set `GENGINE_VULKAN_DEDICATED_QUEUES=1` for independent-family testing. Check the
selected-family log: a shared family is a compatibility run, not proof of
cross-family synchronization. The same frame-119 readback must pass.
The array-layer pixel copy now uses `BuildTransferCopyPass`: D3D12 and Vulkan
record it on copy/transfer commands, while OpenGL executes it on the graphics
context. A graphics preparatory submission establishes copy states before
dedicated transfer work. On every backend, expect the same layer-0 changed
pixel, untouched layer-1 pixel, and normal shutdown; on D3D12/Vulkan also
check debug/validation output for queue and layout errors. Vulkan resources
remain concurrently shared by default across distinct queue families.
To exercise the new opt-in Vulkan image ownership path, also set
`GENGINE_VULKAN_EXCLUSIVE_TRANSFER_IMAGES=1` with dedicated queues. The graph
should release/acquire layer 0 and the source image around the transfer copy,
then reacquire them on graphics before the readback. Expect both frame-119
readbacks, normal shutdown, and no ownership/layout validation messages.
The 2026-10-19 Debug and Release 120-frame dedicated-family runs passed both
readbacks and exited normally with no captured validation issues; a final
Debug 10,000-frame opt-in run did the same. Do not treat this as a general
exclusive-sharing guarantee for buffers or compute image handoffs.
A 32-second Debug opt-in run completed 19,603 frames; private bytes at
10/20/30 seconds were 387,371,008 / 387,371,008 / 387,330,048. This bounded
sample does not prove indefinite memory stability.
For the new storage-buffer handoff path, set
`GENGINE_VULKAN_EXCLUSIVE_COMPUTE_BUFFERS=1` together with
`GENGINE_VULKAN_DEDICATED_QUEUES=1`. The existing ColorData graph buffer is
read on graphics, written on compute, then read on graphics. Expect the
frame-119 numeric compute readback, no queue-family validation errors, and
normal shutdown. A second buffer starts with compute as its first graph use,
then drives a graphics draw and separate numeric readback; expect the
`Compute-first GPU graph readback passed` message too.
When both exclusive opt-ins are enabled, startup also logs
`Exclusive transfer-image compute access was rejected before submission.` and
`Exclusive compute-buffer transfer access was rejected before submission.`;
these are expected negative ownership checks, not failures.
The 2026-10-19 VS2022 Debug/Release runs passed 120 frames and all three
readbacks on OpenGL, D3D12, Vulkan shared, and Vulkan dedicated queues. The
dedicated mode selected graphics=0, compute=2, transfer=5; buffer-only and
buffer-plus-image opt-ins passed without captured validation messages. A Debug
10,000-frame both-opt-in run also passed. For a bounded memory control, disable
replacements with `GENGINE_EXAMPLE_NO_REPLACEMENT=1`: the 32-second both-opt-in
run stayed near 412.4 MB private bytes at 10/20/30 seconds. With replacement
enabled, both opt-in and concurrent-sharing runs rose by about 4 MB over that
interval; investigate the replacement path separately.
The 2026-10-18 final VS2022 Debug and Release runs completed 120 frames on
OpenGL, D3D12, Vulkan shared, and Vulkan dedicated queues. Each passed the
compute and array-layer pixel readbacks and exited normally with empty stderr;
no D3D12 Debug Layer or captured Vulkan validation errors appeared. The
dedicated Vulkan run selected graphics=0, compute=2, transfer=5. D3D12
synthetic-resize runs in both configurations also logged 960x540 and
1280x720 recreations with no Debug Layer issues. This is a bounded
noninteractive check, not proof of long-run memory stability or visible
window behavior.
Debug D3D12 and Vulkan dedicated 10,000-frame follow-ups also passed both
readbacks and normal shutdown without captured validation issues. A 30-second
Vulkan dedicated run reached 21,139 frames; private bytes at 10/20/30 seconds
were 414,900,224 / 414,900,224 / 414,826,496. This bounded sample does not
close longer-term memory TODOs.

Startup additionally checks versioned producer/consumer ordering and stale-version
rejection after Reset, and creates the material/pipeline through RenderDevice.
Alternatively set `GENGINE_EXAMPLE_SECONDS` to a positive duration for a timed
replacement test that still exits normally. If both limits are set, the first
limit reached ends the run. Startup also checks overwrite-after-read ordering,
branching-write rejection and same-state shader-write dependency emission.
It also confirms a FragmentShader declaration reaches compiled transition
intent, and rejects ColorOutput with ShaderRead plus FragmentShader on a
compute pass. The live graph uses FragmentShader for graphics-side
storage-buffer and texture-array reads.

Startup also verifies subresource metadata and rejection paths: an empty range,
an overflowing range, an out-of-bounds transient texture range, and a non-whole
range on a resource without metadata must fail before allocation; a transient
two-mip texture must resolve `All`; a transient two-layer array, an imported
two-mip texture, and an imported two-layer texture array must accept valid
mip/layer ranges. It also checks untouched-mip state isolation and conservative
disjoint-range behavior on OpenGL.
The disjoint-range check is capability-aware: D3D12 and Vulkan compile the
opposite explicit edge without an inferred disjoint-range dependency and log
`Independent disjoint subresource scheduling is supported`; OpenGL keeps its
intentional conservative cycle. This is dependency pruning, not parallel
command execution.

The live GPU graph copies a red pixel from a 2D texture into layer 0 of a
two-layer RGBA8 texture array. A targetless graphics pass declares the source
as `CopySource` and only layer 0 as `CopyDestination`; a later pass returns both
layers to `ShaderRead`. At frame 119, `ReadLayerData` must report red for layer
0 and the original green for layer 1, logging
`GPU graph texture-array layer readback passed after 119 frames.` A mismatch
throws. Every copy pass also checks that an invalid layer, mismatched size,
and mismatched format are rejected before the valid copy. The triangle remains the expected alternating orange/green visible
result; the copied pixel is checked numerically, not shown on screen. Run each
backend with a frame limit of at least 120 and check this log, the compute
readback log, normal shutdown, and backend validation/debug output. Repeat
with resize, resource replacement enabled, and manual close for lifecycle
checks; interactive resize and long-run memory behavior are not established by
the bounded run. OpenGL uses whole-resource memory barriers and conservative
graph ordering even though the copy addresses one layer.

Texture-copy verification (2026-10-03, VS2022 x64): Debug and Release engine
and example builds passed. OpenGL, D3D12 with the debug layer, Vulkan shared
queues, and Vulkan dedicated queues each completed 120 frames, passed both
frame-119 numerical readbacks, and exited normally in both configurations.
The Vulkan dedicated run selected graphics=0, compute=2, transfer=5. No Vulkan
validation errors or D3D12 debug errors/warnings appeared in those logs.
Manual visible output, resize/minimize, and long-run memory stability were not
checked in this bounded verification.

Noninteractive lifecycle verification (2026-10-11, existing VS2022 Debug
binary): 120-second timed runs on OpenGL 4.6, D3D12 12.2 with and without its
debug layer, and Vulkan 1.4.312 with dedicated queues all passed the frame-119
compute and texture-array readbacks and exited normally. OpenGL private bytes
were about 173 MB at 10 and 120 seconds; dedicated Vulkan rose from about
415 MB to 420 MB near the end. D3D12 without the debug layer stayed near
171 MB, whereas debug-layer runs rose from about 192 MB to 210-212 MB even
with periodic resource replacement disabled. This is process memory, not
proof of an engine leak or its absence. The D3D12 debug layer emitted only
the known initial-UAV-state warning; no backend logged a validation error.
Isolated configuration copies preserved the user's `Config.ini`. No desktop
input was used, so visible output, real resize, and minimize/restore remain
untested. Detailed samples and the D3D12 diagnosis TODO are in
[cross-computer integration](../../TODO/CrossComputerIntegration.md).

Range verification (2026-09-29): VS2026 Debug and Release builds passed with
MSVC 14.50.35717. OpenGL 4.6 (NVIDIA driver 610.88) completed 120 frames,
passed frame-119 compute readback, and exited with code 0 in both Debug and
Release. D3D12 feature level 12.2 did the same in both configurations. Vulkan
1.4.341 did the same with shared queues and dedicated queues (graphics=0,
compute=2, transfer=4) in both configurations. An initial D3D12/Vulkan
pre-first-frame stop was traced to presentation wrappers lacking subresource
metadata; exposing their one-mip/one-layer swap-chain images fixed it. Vulkan
validation layers were unavailable on this host, so those runs had no
validation-layer coverage.
These runs include the exact-range transition, untouched-mip state, and
conservative disjoint-range dependency regressions.

Range GPU verification (2026-10-03): VS2022 Debug and Release x64 builds of
GEngine and FrameGraphTriangle passed. The two-layer GPU transition passes ran
for 120 frames on OpenGL 4.6, D3D12 12.2, and Vulkan 1.4.312 with shared and
dedicated queues; all runs passed frame-119 readback and exited normally.
Vulkan Debug validation initially reported an unsupported graphics source stage
on the dedicated compute queue. After constraining barrier stages to the
recording queue, Debug shared and dedicated runs reported zero validation
errors. The dedicated run selected graphics=0, compute=2, transfer=5.

OpenGL startup regression: select `GraphicsAPI: 1`; startup must reach the
OpenGL vendor/version logs and the triangle instead of crashing at the first
`glEnable`. Default GL state is initialized only after a current context and
successful GLAD loading. Then exercise the same replacement/resize/close checks.

OpenGL verification (2026-09-12): after fixing initialization, Vulkan-SPIR-V
translation to GLSL, VAO creation/deletion, attribute component counts and the
optional index-buffer bind, Debug built successfully. A 30-second OpenGL 4.6
run had no GL_INVALID errors, assertions or crashes; private bytes were
169664512 / 169664512 / 169684992. NVIDIA emitted shader-recompilation performance
warnings. The process was stopped at the time limit; visible output, resize,
normal shutdown, long-run memory and textured/complex shaders remain unverified.

Startup requests the same shader 64 times, alternating the original path with a
`./` alias, and checks object identity. Every 30-frame material replacement also
calls `Shader::Create` again. Check that shader loading/reflection messages occur
only for the initial load, not per request: identity alone would not detect the
old implementation constructing and discarding a duplicate before cache lookup.

Factory-cache verification (2026-09-12): Debug build passed; a 30-second Vulkan
run logged exactly one initial shader load and no validation errors. Private
bytes at 10/20/30 seconds were 401768448 / 401768448 / 401772544. The bounded
process was stopped, so normal shutdown, resize, cache-clear/reload, long-term
stability and other backend runs remain unverified.

Startup checks also cover reverse access declaration order, repeated graph
compilation, dependency-cycle detection, transient read-before-write, invalid
render-target usage, write-only state/read intent rejection, shader-state/
transfer-stage rejection, and compute-stage use on a graphics-pass queue. One
expected cycle diagnostic is printed by the negative test. Failure throws before
drawing; these checks do not validate every backend barrier. Run both Debug and
Release so declaration validation is exercised without assertions.

The triangle alternates left/right every 30 rendered frames while replacing its
pipeline, material, and vertex buffer. Each replacement allocates new Vulkan
descriptor sets; old sets must be reclaimed after submission completion. The
shader is shared through the shader cache, so this tests descriptor-set turnover
but not repeated shader-layout replacement. Run for several minutes, resize the window, then
close it. Check for stable memory and clean backend validation output. Test each
API independently. Startup also checks implicit RenderGraph compilation without
assertions, so run both Debug and Release. Build success alone is not a runtime
validation result.

The non-instanced replacement path also checks optional Vulkan allocation
lifetime: no instance buffer is allocated, and retiring the vertex buffer must
not free an uninitialized instance-memory handle. Check that repeated movement
and shutdown produce no `vkFreeMemory` validation errors.

On Vulkan, also watch for `vkFreeDescriptorSets` in-use errors, descriptor-pool
exhaustion, and leaked device children at shutdown. Shader layouts are released
when the cache is cleared during shutdown. Repeated shader-layout replacement
and independent compute/transfer stress remain separate, unverified scenarios.

On D3D12, launch with `GENGINE_D3D12_DEBUG_LAYER=1` in the process environment.
Repeated replacement must not log `ID3D12PipelineState::<final-release>` while
GPU work is in flight, allocator-reset errors, or fail at swapchain `Present`.
The expected Producer-cycle diagnostic is now preceded by an explicit negative
test message. It is unrelated to presentation or GPU lifetime errors.

D3D12 fix verification (2026-09-12): Debug build passed. With the debug layer
enabled, a 30-second replacement run produced no D3D12 errors or warnings;
the previously reproduced PSO final-release corruption did not recur. Private
bytes at 10/20/30 seconds: 184463360 / 185028608 / 185348096. The process was
stopped at the time limit. Normal shutdown, resize and long-run memory stability
are not established by this check.

Verification (2026-09-12): Debug engine/example build passed. A 30-second Vulkan
smoke run logged no validation errors; private bytes at 10/20/30 seconds were
404291584 / 404422656 / 404422656. The process was stopped after the bounded test,
so this does not verify normal shutdown, resize, visible output, or long-duration
stability. OpenGL, D3D12, and Release were not run in this check.

## Depth-resolve and preserved MSAA LOAD follow-up

The existing `--msaa` runner also exercises conventional and reversed depth,
queried explicit depth modes at 4x, and a depth-texture shader that converts
resolved depth to RGBA8 for numeric center/background readback. After the first
stored draw, LOAD executions omit the near geometry: only the farther geometry
is drawn against retained depth. Color-only LOAD draws nothing. This catches
discarded contents even when rendering the original triangle again would hide
the defect. Run both Debug and Release and Vulkan shared/dedicated separately.
Expected log: `MSAA numeric depth passed`, then three `MSAA matrix passed`.
The persistent fixture also renders only far geometry on later actual frames,
requires queried 4x D32 support and fails explicitly if it is unavailable,
checks stored color and depth at frames 1/59/61/119, and recreates the target at
60. Explicit min/max modes verify mixed-coverage edge pixels against clear and
geometry depths. A nearest sampler reads exact pixel centers through the
existing portable separate texture/sampler path. CMake GE_WITH_MONO=OFF
Debug/Release and all four 120-frame backend variants passed, with clean native
diagnostics. GL logs 48 cases/matrix, Vulkan shared/dedicated 72, D3D12 64,
each repeated three times. Final logs: build/msaa-depth/verified-{Debug,Release}.
See the owning Phase 4 TODO for stress and remaining verification limits.

## RGBA8 target memory alias regression

Run the built example through `Tests/MemoryAliasing.py` with `--targets` and a
fresh `--logs` directory (Debug and Release separately). The runner isolates
configuration/assets; it does not change this example's selected backend.
Vulkan normal/dedicated and D3D12 render two distinct 4x4/8x8 color targets over
one native backing allocation. A is archived before B activation; B leaves its
left half undrawn, whose readback must be clear black instead of A data.
The visible window stays a fixed orange; offscreen pixels vary per generation.
Every 32 generations the diagnostic checkpoint waits, reads every pixel, recycles
commands and verifies retained attachment-view ownership then final retirement.
These waits belong to the regression, not normal graph execution.
GL and `--targets --exclusive-buffers --backend VulkanDedicated` explicitly
reject unsupported aliasing (the legacy flag selects exclusive images in this mode).
`--early` closes with active owners for shutdown coverage; it reports incomplete
pixel/drain verification. LOAD/format/extent/MSAA/depth/subpass, unsafe ancestry,
pool/CPU/export/replay negatives must reject. Resizing uses Reset/redeclaration.
Failure indicators: mismatch/retirement exceptions, native diagnostics, nonzero
exit or missing completion markers. Debug/Release target runs pass 640 generations/
20 drains on Vulkan normal/dedicated and D3D12, with separate GL/exclusive-image
rejection and early-shutdown controls. Evidence: build/target-aliasing/.
