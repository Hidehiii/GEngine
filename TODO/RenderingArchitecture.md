# Rendering architecture refactor

2026-11-29 RGBA8 target alias extension is implemented: one equal-extent,
single-sample color pair per single-use graph. Dependency proof includes every
A consumer before any B use. First-use clear and completion-safe view/framebuffer
retirement are implemented on Vulkan/D3D12; GL/exclusive images reject.
Debug/Release Vulkan normal/dedicated and D3D12 pass 640 generations/20 drains;
GL/exclusive-image rejection, early shutdown and buffer/pool/unpooled/default/
pipeline regressions pass. [ResourceOwnership](Rendering/ResourceOwnership.md)
records evidence and bounded limitations.

2026-11-29 storage-buffer alias-pair milestone is implemented and verified.
Compile-time dependency reachability protects every predecessor/successor use;
Vulkan VMA buffer aliases and D3D12 placed buffers use shared backing owners and
graph-ordered activation barriers. GL/exclusive sharing and unsafe export/replay/
pool combinations reject explicitly. ResourceOwnership owns acceptance; general
texture/view aliasing remains open. Debug/Release Vulkan shared/dedicated and
D3D12 each pass 640 generations/20 drains; GL/exclusive rejection controls pass.
VMA proves one allocation for two alias buffers and returns to baseline 11 after
held-sibling release. Pool/unpooled/default/pipeline matrices pass. Requirements
halve per buffer pair, not total driver residency; detailed limits/evidence are
in ResourceOwnership. Multiple pairs, broader texture/view aliases and pool combinations
remain separate future work.

2026-11-29 authorized whole-resource reuse is implemented and verified.
Opt-in RenderGraphResourcePool leases, exact keys, per-range physical states,
all-queue completion capture, bounded cache/eviction and explicit invalidation
are owned by ResourceOwnership. Existing graphs stay unpooled; memory aliasing
is excluded. Debug/Release four-backend 640-generation/20-drain pool tests and
Vulkan dedicated exclusive tests pass. Each 2560-request workload needs only
355..392 pool-factory creations; final Clear restores Vulkan's allocation baseline.
Unpooled/default/pipeline regression matrices also pass. Detailed limits and
evidence are in ResourceOwnership; memory aliasing remains a separate open item.

2026-11-29 bounded lifetime regression is complete under ResourceOwnership.
Direct state-transition recursion and barrier-only recording owner loss were
reproduced independently in Vulkan; typed forwarding/recording retention repairs
are verified, together with Vulkan redundant storage-image bind barriers and
D3D12 storage initial-state repairs. Debug/Release four-backend 640-generation
tests and dedicated Vulkan exclusive tests pass, with 20 complete drains each.
Nonblocking snapshots explicitly report unavailable allocation stats. Original
triangle/pipeline matrices pass. No pooling/aliasing or external-native policy.

2026-11-29 next recommended rendering milestone after accepted color closeout:
fine-grained resource lifetime/retirement regressions, owned by
[ResourceOwnership](Rendering/ResourceOwnership.md). Verify reset/recompile,
replacement, dropped recordings, retained views and supported multi-queue GPU
completion with bounded live/retirement counts. Pooling/aliasing remains gated
behind that evidence. This recommendation was subsequently authorized and
implemented above; pooling itself remains a separate, unauthorized work item.

2026-11-29 user-accepted software closeout: color-tearing rendering investigation
is marked clear within its recorded backend/readback/final-image test scope.
Residual physical-screen behavior/recovery remains separate and unconfirmed.
Bounded one-second color controls continue regression checks in PresentationLifecycle;
no new rendering API or synchronization fix is introduced by the closeout.
All eight Debug/Release low-frequency backend controls pass readbacks, timed
updates, stationary replacement and normal shutdown (build/accepted-rendering).
All processes have exited. Physical-screen recovery remains a separate observation.

2026-11-29 user reports a faint red triangle outside the test window. Rapid-color
testing is suspended and no example process remains. Physical retention versus
software/screenshot content needs checking; no panel-damage or engine-cause
diagnosis is established. Evidence and next checks are in PresentationLifecycle.
The user confirms the shape remains fixed when switching applications; display
retention is suspected. Tests remain stopped pending rest and screen-model
identification; permanent damage and a specific display-path cause are unproven.

2026-11-29 restart inspection: literal-pair GPU samples still alternate, while
archive timing drops from ~946.8 to ~165.6 presentations/s after the user's
NVIDIA settings update. This supports changed pacing, not a proven driver value
or resolved spatial tearing. The planned one-second presentation-only color
control must keep compute active each frame; scope is in PresentationLifecycle.

2026-11-29 constant-pair app restarted after the user's NVIDIA driver settings
update, with unchanged app configuration and no source edits. The new visible
instance passes numeric checks; user-visible outcome is pending. The agent has
not independently identified a driver setting or established a fix.

2026-11-29 desktop recording appears normal in nine representative frames and
an interior ROI across all 91 decoded frames; naked-eye tearing remains reported.
Next checks prioritize driver/display presentation settings, including possible
VSync overrides; no such override has yet been established on this host. Exact
coverage/limits are in PresentationLifecycle. No engine or system setting change.

2026-11-29 phone-video review confirms recorded moving orange/green bands.
Camera temporal sampling can contribute; it does not prove GPU mixed pixels or
dismiss the direct naked-eye report. Digital screen-recording and read-only
display/driver-setting evidence remain open in PresentationLifecycle. No new fix.

2026-11-29 literal pair still shows a simultaneous internal two-color band per
user observation. Final compute-color-buffer reads are not necessary to reproduce
that report. GPU samples and three foreground window captures are uniform;
presentation/display-stage localization remains unresolved. Further physical
screen evidence is tracked in PresentationLifecycle; no new fix is claimed.

2026-11-29 approved literal color-pair presentation control is implemented with
verification in PresentationLifecycle. Final draws alternate two immutable shader/
material/pipeline variants without ColorData reads; original compute/offscreen
work stays active. Existing public APIs/backends are unchanged. Default behavior
is preserved; the diagnostic does not establish a new synchronization fix.
Debug/Release pair and default smoke matrices pass on all four variants; Vulkan
shared/dedicated final samples match original low/high RGB and frame parity.
GL/D3D12 final RGB is not numerically captured. The visible Release dedicated/
FIFO control is open; user observation and current-window shutdown remain pending.

2026-11-29 user still observes tearing with the final-image diagnostic. All
captured GPU images are coherent, but finite sampling does not prove a display-
stage cause. The next planned immutable color-pair presentation control, keeping
compute work but removing final color-buffer reads, is owned by PresentationLifecycle.
No new code/backend fix is introduced by this feedback update.

2026-11-29 approved final-swapchain triangle diagnostic is implemented, with
verification in PresentationLifecycle: opt-in Vulkan transfer-source capability/
format/budget preflight, native selected-present-mode logs, 32 final-image copies
and all-queue-serial completion polling before host checks/reclamation. Ordinary
capture-disabled backend behavior/public APIs are unchanged; no new tearing fix
or physical-display conclusion is established.
Debug/Release shared/dedicated 32-sample checks, split negatives and early-exit
controls pass; default all-backend regressions pass. Actual post-capture maximize/
restore exposed and then verified a diagnostic budget correction. The corrected
visible Release diagnostic remains open; all captured GPU samples are coherent,
but user-visible reproduction and current-window shutdown remain open. Unsupported
hardware/mid-capture budget paths and extended stress are explicitly unverified.

2026-11-29 stationary per-frame color control is open: NO_REPLACEMENT disables
movement/replacement, while compute colors continue each frame on Vulkan
dedicated/VSync=1. Three readbacks pass; user observation remains pending in
PresentationLifecycle. No source, API or backend synchronization changes.
User reports tearing again with stationary/no-replacement per-frame colors.
Movement/replacement are not necessary to reproduce the reported symptom.
Planned final-swapchain consistency capture and native present-mode logging are
owned by PresentationLifecycle; current attachment-only swapchain usage cannot
be copied without explicit queried transfer-source support. No new fix claimed.

2026-11-29 original-behavior comparison launched after both 100 ms isolated
controls appeared clean to the user. Default per-frame colors, movement and
replacement run together on Vulkan dedicated/VSync=1; no new code/API change.
Visual result and shutdown remain open in PresentationLifecycle.
User reports tearing in that original per-frame control. A matched visible
combined movement/replacement control at 100 ms colors is now open; readbacks
pass and visual comparison is pending. Color/compute cadence remains a variable,
not an established synchronization or scanout diagnosis.
User now reports apparently no tearing in the combined 100 ms control, while
the same default geometry/movement/replacement reproduces with per-frame colors.
Cadence affects reproduction, but compute versus presentation/perception is
unresolved. The next per-frame stationary/no-replacement control is tracked
in PresentationLifecycle; no new backend fix is established.

2026-11-29 user confirms no tearing in the stationary-replacement control.
The approved next diagnostic adds example-only MOTION_ONLY viewport movement
with stable resources, no replacement and no new GPU waits. Public/backends
interfaces are unchanged; builds, backend checks and visual feedback are tracked
in [PresentationLifecycle](Integration/PresentationLifecycle.md).
Debug/Release motion and default matrices now pass separately on GL, Vulkan
shared/dedicated and D3D12. OpenGL's default-framebuffer command viewport gap
was repaired without public API or allocation changes. The visible motion-only
window is open; user now reports apparently no tearing, matching stationary
replacement at 100 ms colors. Original per-frame colors, combined behavior and
extended stress remain unresolved; this is not evidence of a new backend fix.

2026-11-29 remote synchronization and next-TODO analysis: origin/master and
local HEAD match at da0c669d; fast-forward-only merge made no tracked changes.
The next bounded lifecycle task is to obtain stationary-replacement visual
feedback and, if needed, design a motion-only control with stable GPU resources.
Scope/acceptance are owned by
[PresentationLifecycle](Integration/PresentationLifecycle.md#remote-synchronization-and-next-item-analysis-2026-11-29).
This is analysis only; public APIs, backend ownership and synchronization are
unchanged. No new build/runtime verification or pooling readiness is claimed.

User reports no abnormality with both movement and replacement disabled.
GENGINE_EXAMPLE_NO_MOVEMENT now isolates stationary resource replacement;
default behavior and backend/public APIs remain unchanged. Verification and
physical-display feedback remain in PresentationLifecycle.

High-speed motion is now the user's reported trigger. The next visible control
uses the existing no-replacement flag at 100 ms colors, disabling replacement
and position jumps together; it cannot independently attribute the cause.

User reports no tearing at one-second switches and requests a faster control.
The example now supports GENGINE_EXAMPLE_COLOR_INTERVAL_MS (1..60000, default
1000) alongside its slow-color flag; a 100 ms control is under verification.

The user reports no artifact in the fixed-RGB control. The authorized next
example-only control gates color compute dispatches once per second while
rendering continues (GENGINE_EXAMPLE_SLOW_COLOR=1). Verification and physical
display feedback are tracked in PresentationLifecycle; no new backend fix.

2026-11-08: user still observes the artifact with FIFO/VSync enabled. A fixed-RGB
isolated shader control retains buffer alpha reads and normal compute work;
visual acceptance remains pending. No additional backend fix is established.

2026-11-07 triangle color-coherence repair is implemented under
[PresentationLifecycle](Integration/PresentationLifecycle.md). A deferred GPU
archive reproduced mixed red values on Release Vulkan dedicated queues.
Backend-owned storage-buffer submission generations now serialize cross-queue
binding uses across graph executions and presentation, with retirement through
the existing all-queue serial watermark and no CPU wait. Public APIs and
OpenGL/D3D12 behavior are unchanged. Debug/Release builds, 16 archive cells,
20 Release dedicated repeats, injected negatives, P1 regressions and dedicated
6000-frame Debug/Release runs pass. User-visible confirmation/physical scanout
remain open; storage images, native external users and CPU mutation are separate.

2026-11-07 interactive lifecycle closeout: current-source CMake Debug/Release
builds and 16 default-example window runs pass separately on OpenGL, Vulkan
shared/dedicated and D3D12. Real OS maximize resizing, minimize/restore, visible
output, numeric readbacks and normal close are covered. Inspection found and
fixed inverted Vulkan RenderPipeline presentation: default/P1 quads now use
existing AttachmentUvStartsAtTop. Eight P1 regressions pass. Public rendering
APIs, GPU ownership and backend synchronization are unchanged. Bounded memory,
known GL performance warnings, excluded hidden startup and remaining edge-drag,
DPI/many-cycle stress are recorded in
[PresentationLifecycle](Integration/PresentationLifecycle.md).

2026-11-01 shader-container parser rewrite is implemented under
[ShaderGraph](Rendering/ShaderGraph.md): a CPU-only scanner/parser validates full
structure/state/stages, preserves exact Program bytes and reports source/line/
column errors. Shader loading commits parse data transactionally before disk
cache/compilation; cache fingerprints include parser revision 2. DepthWrite On
is corrected. CPU Debug/Release/corpus checks, subsequent engine/example builds
and opt-in malformed-shader rollback/cache/output checks pass in Debug/Release
on OpenGL, Vulkan shared, Vulkan dedicated and D3D12. GPU/backend/public Shader::Create
semantics are unchanged; no visual graph or native scheduling work is included.

Current builds require verified Agility 1.619.5 / SDK 619 through
GE_AGILITY_SDK_ROOT (CMake/env) or Premake --agility-sdk. Preparation, validation
and deployment use native CMake scripts without .ps1 calls. Independent backend
factories select the paired app-local runtime with full validation; no queue
ordering or public rendering API change. Debug/Release 30000-frame native Event
ranges are 293..308 / 301..315; all-backend short MSAA/parser checks and D3D12
6000-frame P3 stress pass. Real exported cold launch from an empty cwd passes
with Runtime/D3D12/ and five pinned deployment hashes. See
[BuildAndRun](../Documentation/Guides/BuildAndRun.md#changing-sdkruntime-versions).

## Historical system-only version exclusion (superseded 2026-11-01)

The following records the previous policy and failed host servicing attempt;
the required Agility integration above is now the active build/runtime policy.

Host Graphics Tools reinstall completed through the official capability's local
source after normally cancelling a stalled online install: Installed, SDKLayers
10.0.26100.1, no further restart required, existing guard exits 0. See
[D3D12Memory](Integration/D3D12Memory.md) for evidence. Debug/Release builds and
short MSAA/format/parser backend runs pass, but long-run handle acceptance fails:
system Core remains 10.0.26100.4768; with validation on, 30000 native pending
waits retain +30001 handles, and engine native Events grow 10817 -> 144379.
Layer-off controls are flat. A separate 30000-frame foundation run exits normally
while total handles grow 9673 -> 165544. Checking only SDKLayers misses this
known failing combination; Core-aware exclusion is a proposed follow-up. No
rendering implementation or version-exclusion policy was changed.

User correction: the SDK pin/deployment approach below is superseded history. Current policy rejects Windows project builds when installed x64 system SDKLayers is exactly 10.0.26100.4768, with a console error and warning popup. CMake/Premake share the check; normal runtime creation/public APIs are unchanged. No pinned SDK or additional deployment dependency is required. See [D3D12Memory](Integration/D3D12Memory.md) for current verification and limits.

2026-11-01 D3D12 Event-handle growth has native API attribution under
[D3D12Memory](Integration/D3D12Memory.md): the system SDK layer retains Events
for pending cross-queue Wait calls, including after idle/device release. The
same probe is flat on Agility 1.619.5. The repair pins/prepares/deploys this
paired runtime and uses a backend-owned SDK 619 independent device factory,
with full synchronized queue validation. No queue ordering or public API
changes. Debug/Release 30,000-frame native Event ranges are 290..298 / 292..313;
the unfixed 6,000-frame regression fails with growth 21,149. Matched Release
layer/replacement controls, all-backend MSAA, D3D12 P1-P3 and true package/cold
launch pass with clean native output. P3 Debug stress keeps handles 748->748
across 6,000 frames. Exact logs, bootstrap/deployment negatives and remaining
OS/driver/build limits are in the owning TODO. The historical extra driver/heap
groups are not all attributed; the reproduced native Event leak is fixed.

2026-11-01 bounded P3 ordered HDR post-processing is implemented and verified,
under [RenderPipeline](Rendering/RenderPipeline.md). Payload v3 declares ordered
exposure/Reinhard settings over RGBA16F intermediates and an explicit linear/sRGB
RGBA8 output. A reusable graphics pass supports live enable/EV/order without
new GPU targets. RGBA16F has native three-backend mappings/queries and graph/asset
validation; existing enum values are preserved. The example composes two HDR
cameras before processing and checks reference pixels, rollback and resource
counts. Debug/Release four-backend 120-frame runs passed 18 invalid candidates,
four invalid live snapshots, two live markers, six replacements and 11 reference
probes each; Debug 6000-frame runs passed 349 replacements/403 probes per variant.
P1/P2/default/MSAA regressions passed all four variants in both builds with clean
native diagnostics. Logs and bounded memory: build/post-process, P3 TODO. Manual
display, packaged runtime, extended chains and HDR MSAA limits remain explicit.

2026-11-01 P2 camera stacks are implemented and programmatically verified under
[RenderPipeline](Rendering/RenderPipeline.md). Payload v2 adds stable camera IDs,
validated base/overlay trees, viewport/clear/load/target rules; a reusable stack
pass records serial per-camera graph work. v1 assets remain supported. Native
commands now support immutable compatible pass overrides and top-left viewport/
scissor state; Vulkan attachment layout metadata is initialized honestly. The
example checks real camera projections, depth, UI, disabled parents and switching.
Debug/Release four-backend 120-frame runs passed 16 invalid candidates, three
binding failures, two live activity changes, seven replacements and 11 paired
raw/sampled probes each; Debug 6000-frame runs passed 399 replacements/403 probes.
P1, original C++ and MSAA regressions passed both builds/all four variants with
clean native diagnostics. Logs: build/camera-stacks/final-*; limitations and
bounded memory observations are in the P2 TODO.
No scene-camera discovery, editor authoring or P3 effects are included.

2026-11-01 P1 asset selection is complete under
[RenderPipeline](Rendering/RenderPipeline.md). Versioned GAsset payloads,
runtime-owned pass validators/factories, target/dependency capability preflight,
Prepare and transactional frame-boundary selection are implemented. Debug/Release
four-backend 120-frame runs passed 18 failed candidates, seven switches and nine
pixel probes each; Debug 6000-frame runs passed 399 switches and 401 probes per
variant. Native diagnostics were clean and real HLSL compile failure recovered.
Vulkan command recording now retains framebuffer owners across replacement.
The opt-in RenderPipeline example switches two actual assets and verifies GPU
output/rollback/lifetime; existing C++ mode remains. P2 is described above;
P3 is described above.
Final logs: build/pipeline-assets/final-{Debug,Release} and final-stress-Debug.
Legacy shader-container parser hardening and broader archive/editor integration
remain separate; this milestone adds no camera stack or effects.

2026-11-01 per-format queries and MSAA are tracked in
[Phase 4](Rendering/Phase4.md#per-format-capabilities-and-msaa-2026-11-01).
Device queries expose attachment/sample/resolve support and format/framebuffer
dimensions; graph/native factories validate before allocation. Backend MSAA
color creation/views/resolves are repaired, and returned attachment references
retain their framebuffer through later queue submissions. FrameGraphTriangle
has opt-in repeated MRT/depth/fractional-edge readbacks and a D3D12 single-mip
array regression. CMake GE_WITH_MONO=OFF Debug/Release and all four 120-frame
backend variants passed three 24-case matrices; Debug 6000-frame runs also
passed. D3D12 debug-layer handle growth remains separately unresolved. D3D12 depth
resolve and Vulkan preserved multisample LOAD were unsupported in that baseline.
The authorized follow-up now implements queried native min/max D3D12 depth
resolve with sampled views and Vulkan stored MSAA attachments/LOAD dependencies.
DepthResolveMode is forwarded through graph declarations and render-pass cache
keys. Debug/Release four-backend 120-frame matrices passed 1536 color cases,
1184 numeric depth probes and 432 min/max edge checks, with actual-frame LOAD
and recreation. Debug 6000-frame runs passed separately; Vulkan handles stayed
near-flat, while the existing D3D12 debug-layer growth remains open. Native
diagnostics were clean. Final logs: build/msaa-depth/verified-{Debug,Release}
and stress-Debug; scope and untested hardware/build variants remain in Phase 4.

2026-10-31 foundation closeout is tracked in
[Phase 4](Rendering/Phase4.md#foundation-closeout-milestone-2026-10-31): consistent
portable/legacy attachment validation, allocation-free target-limit preflight,
backend color attachment limits and byte-correct D3D12 uniform capacity are
implemented. Debug/Release FrameGraphTriangle builds and all four backend
variants passed 120-frame regressions. Matched D3D12 lifetime controls completed;
allocation ownership, general queue ownership, per-format/sample capability
reporting and pooling/aliasing remain open. Historical foundation summaries now
point to current topic evidence.

2026-10-31 planned RenderPipeline extensions are tracked as P1-P3 in
[RenderPipeline](Rendering/RenderPipeline.md#planned-pipeline-extensions-2026-10-31):
pipeline assets/runtime switching, base/overlay camera stacking and ordered
post-processing (initially exposure/tone mapping). Each entry defines scope,
prerequisites and backend-specific acceptance. This is planning only; current
rendering APIs, backend synchronization and GPU ownership are unchanged.

2026-10-31 pipeline lifecycle follow-up is tracked in
[RenderPipeline](Rendering/RenderPipeline.md): centralized pass configuration,
paired frame phases and explicit graph rebuilds are implemented. Isolated
GE_WITH_MONO=OFF CMake Debug/Release builds and OpenGL/Vulkan shared/D3D12/
Vulkan dedicated 120-frame runs passed; Debug also passed 6,000 frames per
variant. Actual window/visible checks and long-run memory remain unverified.
Scene TODO
reconciliation preserves native script registration and standalone physics
ownership; no rendering backend API change is introduced by that audit.

2026-10-29 component consolidation is tracked in SceneAndPhysics.md: only
StaticMeshComponent, ImageComponent and CameraComponent remain attachable.
GameObject owns transform/identity/active base data. ImageComponent samples its
image asset and material; StaticMeshComponent owns its mesh asset and material.
Scene physics/scripts/lights are removed; backend APIs and submission lifetime
are unchanged. CameraComponent keeps the existing camera behavior.

2026-10-31 component verification follow-up: ModelImporter manager ownership is
RAII-only on failed FBX loads, OpenGL maps separate Texture2D/sampler reflection
to combined image samplers, and Vulkan accepts separate samplers during material
update. Debug/Release engine, SceneRenderHelpers and EngineWorker builds plus
six 120-frame OpenGL/Vulkan/D3D12 runs passed. Manual visible, real resize and
long-run memory checks remain open in their focused TODOs.

2026-10-31 backend module split is tracked in [Phase 4](Rendering/Phase4.md):
CMake and Premake now build OpenGL, Vulkan, and D3D12 as named static modules
and link all three into GEngine. Runtime selection and public rendering APIs are
unchanged; generator/backend verification is recorded in Phase 4.

2026-10-31 subresource scheduling is tracked in
[FrameGraphCore](Rendering/FrameGraphCore.md): `GraphicsCapabilities::
IndependentSubresourceScheduling` gates disjoint texture-range dependency
analysis. D3D12 and Vulkan can omit false inferred dependencies; OpenGL and
resources without metadata remain conservative. This is not parallel command
execution and does not enable pooling or aliasing.

2026-10-31 fine-grained pipeline stages are tracked in
[FrameGraphCore](Rendering/FrameGraphCore.md): GraphicsPipelineStage now
supports vertex, fragment, color-output, and depth-attachment declarations.
Vulkan maps them to native stage masks, D3D12 narrows shader-read resource
states, and OpenGL conservatively synchronizes the whole resource. This does
not imply parallel command execution.

Editor E1.9 imports source files through the native C++ tool into project GAssets.
The Host remains independent of the engine. Rendering APIs, GPU ownership and
Worker IPC are unchanged; acceptance is tracked in TODO/EditorArchitecture.md.

2026-10-29 GAsset tooling integration is tracked in ScriptingAndPackaging:
conversion/reference repair are implemented directly in the GEngineTools C++ CLI.
Rendering APIs, resource formats, backend synchronization and ownership are unchanged.

2026-10-29 graph access-declaration synchronization is tracked in
[FrameGraphCore](Rendering/FrameGraphCore.md). It validates state/read-write
and state/stage compatibility at declaration time, validates stage against the
pass queue during compilation, and removes illegal Vulkan access-mask fallback.
No public signature changes; OpenGL/D3D12 ordering remains conservative.
CMake Debug/Release builds and the FrameGraphTriangle 120-frame matrix passed on
OpenGL, D3D12 (Debug Layer active), Vulkan shared, and Vulkan dedicated queues.
Vulkan validation layers were unavailable on this host.

2026-10-28 D3D12 cross-execution UAV synchronization repair is tracked in
[FrameGraphCore](Rendering/FrameGraphCore.md). It adds resource-owned submitted
fence/value/queue tracking for UAV buffers/images, retaining owners through each
submission; no common rendering signature changes, CPU device-wide waits or
OpenGL/Vulkan behavior changes are introduced. Release supports explicit debug-
layer validation for this regression, and discarded recordings publish no token.

2026-10-28 planned engine-specific resource data types are owned by
[ScriptingAndPackaging](ScriptingAndPackaging.md#engine-specific-resource-data-types-planned-2026-10-28).
The plan separates CPU/file schemas from backend GPU objects and requires
available-backend upload/lifetime verification. Current rendering APIs, native
ownership and submission semantics are unaffected; no implementation is authorized.

2026-10-27 configuration/cache correction: Config/Config.ini is external to .gpak;
Cache/Shaders/<API>/ persists directly under the game root. Literal shader include
contents participate in cache identity. Publication preserves these state folders.
GPU interfaces and submission lifetime are unchanged; evidence is tracked in
ScriptingAndPackaging.

E1.6/S2.4/S5.1 supersedes the editor's earlier manual deployment: metadata-only
.gproject, output/name/optional-logo UI, automatic native Release compilation and .gpak output.
EntryPoint validates/mounts resources through a Windows runtime adapter before
Application construction. Renderer/GPU interfaces and ownership are unchanged.
Fresh engine/game source compilation and three-backend archive runs are tracked
in ScriptingAndPackaging; the older S2.1–S2.3 notes below remain history.

Custom executable/logo follow-up (2026-10-27): correct ICO serialization and
temporary-file ownership, keep icon build inputs stable for incremental export,
and clear cached icon selection when the user removes it. GPU APIs, backend
synchronization and rendering ownership are unaffected; current verification
is recorded in ScriptingAndPackaging.

S5.2 direct archive reads (2026-10-27) replace asset extraction with owned-memory
read adapters for shader/includes, YAML, images/cubemaps, fonts and FBX. Vulkan
file-image decode now normalizes RGB inputs to supported RGBA8. Existing upload
calls copy/consume CPU bytes before returning; queue lifetime and GPU interfaces
are unchanged. Resource probes and per-backend verification belong to S5.2.

E1.5/S2.3 adds `.gproject` descriptors and asynchronous Host packaging actions.
Output paths stay in per-machine editor preferences or an explicit CLI argument,
never the project file. GPU interfaces, frame protocol and backend ownership are
unchanged; no .pak renderer/asset reader or scene-format conversion is introduced.

S2.1 adds an explicit-manifest directory exporter only. Engine rendering APIs,
backend synchronization and GPU resource ownership are unaffected; no game/backend
runtime validation is claimed by the deployment regressions. Full game export
and asset format integration remain in TODO/ScriptingAndPackaging.md.

S2.2 migrates deployment to PowerShell and adds a FrameGraphTriangle adapter and
package-local launcher with writable session state. C++/GPU interfaces remain
unchanged. Existing CMake Release binaries passed packaged OpenGL/Vulkan/D3D12
120-frame readbacks; this is deployment evidence, not a rebuild of current source.

Editor Console color preservation changes only worker log transport and Host text
formatting. GPU APIs, backend behavior and binary frame protocol are unchanged.

Compact dock tab height is a Host styling change; renderer APIs and backends are unaffected.

Editor styles actual native dock group tabs as browser tabs, without a duplicate
global navigation strip. Native docking remains; document tabs live within Documents. This Host-only layout adjustment
does not change rendering APIs, backends or worker ownership.

Editor E1.2 adds independent .gedraft document tabs and per-tab history/close
confirmation in the Qt Host. It does not create additional engine workers,
viewports or Scene documents, and changes no renderer/IPC interfaces.

Editor E1.1 adds read-only project/asset browsing and metadata Inspector in the
Qt Host. Rendering APIs and IPC are unchanged; selecting project assets does not
replace the independent GPU triangle with a Scene renderer. New UI checks are
tracked in TODO/EditorArchitecture.md, with full scene rendering still pending.

2026-10-25 legacy editor removal: the ImGui editor application, private panels/
GizmoController, assets and build entries are removed. Qt Host/Worker is retained;
engine/game ImGui and EditorCamera are unchanged. ImGuizmo has no build consumers,
but its aggregate source pin remains pending separate dependency cleanup.

E0.2 engine preview integration is tracked in TODO/EditorArchitecture.md:
GEngine worker renders a 160x90 offscreen triangle through existing RenderGraph,
copies to a texture-array layer and synchronously reads it inside the child at
roughly 2 FPS. Qt receives RGBA8 frames and stderr logs; no engine public rendering
API change. High-resolution asynchronous readback and Scene editing remain open.

E0.1 now builds an independent Qt Host and protocol diagnostic child. Its
128x80 CPU image is NOT an engine/backend render test. No engine rendering API
changed in E0.1; full SceneRenderer/asynchronous worker readback and Qt gizmos
remain open in E0/E4. E0.2 adds the limited real preview described above.

Canonical Qt editor target design: [architecture](../Documentation/Architecture/QtEditor.md)
and [contracts](../Documentation/API/QtEditor.md). Editor E0–E6/E4-G owns the
implementation; old Editor.md is history, not the new frame/IPC specification.

Qt dependency storage is now the shared aggregate's qtbase submodule (6.10.3),
with editor-only consumption planned. No engine/backend rendering APIs or build
links changed; Qt SDK and Host viewport integration remain in editor E0–E6.

Planned ImGuizmo removal is tracked in editor E4-G: first verify Qt Host gizmo
rendering/input and undo transactions, then remove the old adapter and submodule.
No rendering interfaces or runtime dependencies change with this plan entry.

UI decision: Qt 6 Widgets owns the planned EditorHost panels and CPU-image
viewport; Dear ImGui stays in the game/Worker rendering path. Qt gizmo overlays
and input forwarding require migration under [editor E0–E6](EditorArchitecture.md).
Current ImGui editor rendering remains a transitional implementation.

ImGuizmo migration: editor-owned GizmoController now owns frame/context/viewport
integration; no Gizmo export remains in the engine. Backend rendering interfaces
are unchanged. Pin and verification are tracked in the dependency TODO.

Editor E0 adds process isolation: engine viewports render in EngineWorker and
send completed CPU images to an independent EditorHost UI; no cross-process
GPU handles in the first milestone. See [scope and checks](EditorArchitecture.md).

Editor flip repair: final presentation now uses GUIUtils attachment UV endpoints;
scene/camera coordinates and public rendering interfaces are unchanged. Evidence
and remaining visual checks are tracked in the editor compatibility TODO.

## Topic index

- [Editor architecture proposal and E1–E6 acceptance](EditorArchitecture.md):
  E1.8 supplies a project descriptor/default editor scene for every Example;
  this data-only addition changes no rendering API or native example workload.
  E1.7 adds per-project default-scene settings and automatic Worker selection on
  project open; renderer APIs/GPU ownership/IPC are unaffected.
  E4.1 now tracks shared SceneRenderer recording and continuous, sized image
  transport (implemented; OpenGL/Vulkan/D3D12 Debug/Release pixel/resize and Host
  recovery checks passed). Synchronous readback remains bounded to the Worker;
  full camera/material serialization, async readback and long-run memory remain open.
  E4 owns the editor viewport/render bridge migration; shared scene rendering
  must preserve backend-neutral interfaces and explicit GPU lifetime.

- [Editor compatibility repair](Build/ThirdPartyDependencies.md#editor-compatibility-repair-2026-10-23-in-progress)

- [In-progress dependency upgrade](Build/ThirdPartyDependencies.md#in-progress-imgui-box2d-and-spirv-cross-upgrade-2026-10-22)

- [Planned engine Gizmo forwarding interface](Build/ThirdPartyDependencies.md#planned-engine-owned-gizmo-forwarding-interface)

- [Component and helper rendering gaps](Rendering/ComponentRenderHelpers.md)
- [Integration status](Rendering/Integration.md)
- [Combined milestones](Rendering/Milestones.md)
- [Architecture phases](Rendering/ArchitecturePhases.md)
- [Smoke-test example](Rendering/SmokeTest.md)
- [Frame graph phase](Rendering/FrameGraph.md)
- [Resource ownership](Rendering/ResourceOwnership.md)
- [Phase 4 and verification](Rendering/Phase4.md)
- [Render pipeline framework](Rendering/RenderPipeline.md)
