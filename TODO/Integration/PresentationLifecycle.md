## Presentation and lifecycle follow-up (2026-10-11)

### Remote synchronization and next-item analysis (2026-11-29)

### Rendering closeout accepted by user (2026-11-29)

- [x] Close the rendering-logic color-tearing investigation for the tested scope.
  User accepts the software rendering results, attributes the remaining visible
  symptom to the screen as a working hypothesis, and requests marking this clear
  and continuing tests. Evidence: Debug/Release backend build/readback matrices,
  coherent offscreen/final-image samples, literal-color output/parity, injected
  split detection, normal digital screen recording, and post-driver-update
  pacing measurements recorded below. This is user-accepted software closeout,
  not proof that every future frame/backend is defect-free or that a particular
  display fault/temporary recovery has been established. Keep physical residual
  history and its unverified recovery separate; do not reopen GPU synchronization
  work merely from that unresolved display report.
- [x] Continue with bounded low-frequency regression controls using the existing
  SLOW_COLOR=1 one-second gate, NO_MOVEMENT=1 and normal resource replacement.
  Run Debug/Release on OpenGL, Vulkan shared/dedicated and D3D12 for four seconds
  each in isolated directories, preserve project/driver settings, check original
  three readbacks, timed updates, native diagnostics and normal exit. No new
  persistent/rapid flashing window or source change is needed. These controls
  change compute cadence and do not replace the previous per-frame evidence.
  Verification: all eight four-second cases pass, each with three frame-119
  readbacks, four color updates at >=1000 ms, stationary replacement markers
  through frame 120 and exit 0. No captured Vulkan validation/D3D12 warning or
  error/GL_INVALID messages; intentional cycle negatives and known GL performance
  messages remain separate. Evidence: build/accepted-rendering/<configuration>-
  <backend>/{stdout.log,stderr.log,Logs/GEngine.log}; bounded runner check.py.
  All test processes have exited. No source changes/rebuild or new memory/resize
  acceptance is claimed by these runtime-only checks. Physical residual recovery
  is still unverified and is not required to reopen the accepted software issue.

### Earlier observations and diagnostic history

The software closeout above supersedes earlier requests to keep the rendering
bug open. Physical residual recovery and explicitly unverified diagnostic edge
cases remain separate; their open boxes do not revoke the user's software acceptance.

- [ ] Investigate newly reported faint red triangle outside the test window
  (2026-11-29). User supplies a dark ChatGPT-logo PNG and reports a faint red
  triangle on the physical screen. Suspend rapid-color testing; the recorded
  test PID 48872 is already absent, and no FrameGraphTriangle process is found.
  Do not restart flashing or assume temporary/permanent panel damage. Inspect
  attachment pixels and distinguish screenshot content from physical retention.
  The 1248x716 PNG background samples differ by only ~1..2 RGB code values
  around 32; no clear saturated triangle is established by those samples alone.
  Possible image retention is a hypothesis, not a diagnosis. Ask whether the
  shape stays fixed in screen coordinates across other windows/backgrounds and
  whether this same attachment shows it on a different display. Rest the display
  per manufacturer guidance and reassess before further rendering controls.
  No engine, driver or display setting is changed, and no new runtime test or
  repair is claimed. Preserve the source image and existing modifications.
  User confirms the faint triangle persists at the same physical-screen
  position after switching to other applications. This increases suspicion of
  image retention in the display path but does not establish permanent panel
  damage or exclude a driver/compositor overlay. Keep flashing tests stopped,
  rest the display, and obtain screen type/model before recommending model-
  specific recovery or maintenance. Escalate to manufacturer support if the
  residual persists after the specified rest/recovery procedure. No hardware
  setting or new engine change is performed by this follow-up.

- [x] User-requested restart after configuration update (2026-11-29).
  Close the existing constant-color-pair window normally and restart the same
  Release executable/control so updated driver settings take effect. Preserve
  repository/example configuration, use the isolated run configuration, retain
  dedicated Vulkan/FIFO and constant-pair/no-replacement flags, and verify a
  visible window plus readbacks. The user's changed setting is not independently
  identified here; do not claim a specific driver override was found or fixed.
  User clarifies the update was NVIDIA driver configuration, not Config.ini.
  Restart completed as PID 48872, same binary/control and isolated app settings
  under build/window-lifecycle/user-visible-20261129-constant-pair-restart.
  Old window closed normally; foreground capture confirms the new triangle.
  Readbacks, variant counts and final-image coherence pass; selected mode remains
  FIFO. Driver value itself was not inspected/changed by the agent. Physical-
  display comparison after this driver-setting restart remains pending.
  User reports colors no longer visibly switch after restart. The saved 32-sample
  final-image CSV contains both low/high colors in exact parity order (108 vs
  249 red, green=179, blue=97), proving alternation in that sampled interval,
  not necessarily during the later report. Measure sample 1..962 timing before
  inferring a frozen shader or declaring physical-display acceptance. No new
  source/runtime control or driver-setting change is included in this inspection.
  Measured from archive log timestamps: sample 1..962 spans 1.015 s before the
  NVIDIA-setting restart (~946.8 presentations/s) and 5.803 s afterward (~165.6/s).
  This is consistent with changed presentation pacing, not independent proof of
  a particular driver setting or physical refresh rate. At the later measured
  pace, literal colors still alternate once per presentation (~6 ms/color).
  Lack of consciously distinct color switches is not evidence that rendering
  stopped, and is not acceptance of the original spatial split. Planned next
  visual control should gate only literal presentation color at a one-second
  interval while retaining per-frame compute work, to decouple visible timing
  from compute dispatch frequency; no such new control is implemented here.

- [x] Review supplied desktop recording alongside naked-eye tearing (2026-11-29).
  User reports digital screen recording looks normal while the physical screen
  still shows the internal color split. Inspect representative recorded frames
  and, where feasible, triangle RGB consistency across the clip; keep capture
  compression, coverage and downstream display-path limitations explicit.
  Preserve original media and existing changes. No rendering/system-setting
  change is authorized by this evidence review.
  Reviewed: supplied Desktop 2026.11.29 - 17.53.13.01.mp4 decodes to 91 frames,
  1920x1080 at ~30.0033 fps, duration 3.033 s. Nine representative frames under
  build/desktop-video-review show uniform triangle colors. Across all 91 frames,
  an interior 60x100 ROI (x=540..599,y=450..549, avoiding cursor/edges) classifies
  as >99% orange in 46 frames and >99% green in 45; no ROI contains both colors
  above 1%. CSV: interior-colors.csv. This is a compressed-video ROI check,
  not a complete pixel proof for all physical refreshes. The user's naked-eye
  split remains independently reported; it is not dismissed as camera-only.
  Combined with coherent GPU samples and the literal pair, this prioritizes
  downstream presentation/driver/display-path checks without excluding unsampled
  GPU/recording frames. NVIDIA documents that forcing global VSync Off can cause
  tearing even in windowed content (support article 5159); inspect global and
  per-program Vertical sync/VRR settings and actual monitor refresh before
  changing synchronization code. That is a hypothesis to check, not a discovered
  host configuration. No driver setting, source media or engine code was changed.

- [x] Review the user-supplied MP4 of the physical screen (2026-11-29).
  Scope: inspect video metadata and representative frames, describe spatial/
  temporal color boundaries and compare with existing coherent GPU/window
  samples. Acceptance: record observable evidence and camera/scanout limits;
  do not infer a driver, compositor or GPU synchronization defect solely from
  phone footage. Preserve the supplied file and existing working changes.
  No engine implementation or system-setting change is authorized by this review.
  Reviewed: the supplied MP4 decodes to 61 frames, 720x1280 at 30 fps, duration
  2.033 seconds. Twelve representative frames under build/color-video-review
  show multiple orange/green horizontal bands inside the stationary triangle;
  their positions and widths vary. This records the reported spatial pattern,
  not merely a whole-triangle color change. GPU final-image/window samples were
  uniform, including the literal-color-pair control without ColorData reads.
  Interpretation remains open: line-by-line camera exposure can record different
  phases of rapid temporal screen colors and produce bands, as explained in
  Sony's shutter/flicker support article 00122281 and Basler's electronic-shutter
  documentation. That mechanism does not establish this host's cause or dismiss
  the user's separate naked-eye report. Next useful evidence is contemporaneous
  digital screen recording and read-only refresh/driver-VSync inspection; no
  driver/OS setting or engine synchronization changes follow from the clip alone.
  Source video is unchanged. This is video/source review, not a new runtime test.

- [x] Visible spatial split persists with literal-color presentation (2026-11-29).
  User confirms tearing in the constant-color-pair window, then explicitly
  identifies simultaneous two-color regions with a boundary/band inside the
  same triangle, rather than whole-triangle flicker alone. Final ColorData
  reads are not a necessary condition for this reported reproduction; do not
  claim all GPU or presentation synchronization is excluded. The 32 final GPU
  samples remain coherent and mode logs are FIFO. Three additional foreground
  window captures show a uniform orange triangle, not the reported band. These
  sparse digital samples do not invalidate the physical-display observation,
  and capture/composition may follow different timing from scanout. Keep the
  current window open for direct observation; the next evidence needed is a
  short phone recording of the screen showing the spatial split. Camera capture
  timing can itself introduce bands, so treat it alongside the user's direct
  observation and digital samples, not as standalone proof of GPU corruption.
  No new code, backend fix or additional runtime control is introduced here.

- [x] Follow up visible tearing despite coherent final-image samples (2026-11-29).
  User confirms tearing still appears in the current visible final-present
  diagnostic, with stationary geometry, no replacement, per-frame colors and
  Vulkan dedicated/FIFO. Its 32 final-image samples were coherent; they cover
  presentations 1..962 at stride 31, not every frame or the later observation
  interval. Do not equate that evidence with a proven compositor/display cause.
  Planned next bounded control: preload two immutable constant-color shader/
  material/pipeline variants and alternate them each frame for final presentation.
  Retain the original compute/offscreen workload, geometry, cadence and FIFO,
  but do not read ColorData in the final draw. This separates presentation color
  alternation from compute-buffer data consumption without mutable uniform writes.
  Acceptance: original pixel colors/cadence are preserved, both variants use
  stable resources, Debug/Release builds and per-backend readbacks pass, final
  Vulkan samples remain coherent, and user feedback is recorded separately.
  This changes final resource dependencies and can affect timing, so it cannot
  by itself certify an optical/compositor cause. No new implementation or fix is
  included in this feedback update; current visible window remains open.
  User approved implementation. Add GENGINE_EXAMPLE_CONSTANT_COLOR_PAIR=1,
  requiring NO_REPLACEMENT=1 and rejecting SLOW_COLOR/MOTION_ONLY so cadence,
  geometry and resource identities stay fixed. Preload two literal-color shaders
  and stable material/pipeline objects sharing the original vertex buffer;
  select by actual color-update parity only in OnPresent. Keep the original
  graph/compute/readbacks untouched. Verify Debug/Release four-backend bounded
  smoke checks and Vulkan final-image RGB/parity; log variant counts/identity
  checks and launch a visible dedicated/FIFO control. This is a diagnostic,
  not a synchronization repair; all existing changes remain preserved.
  Implemented: CONSTANT_COLOR_PAIR preloads PresentConstantHigh/Low literal
  shaders and two material/pipeline objects sharing the original vertex buffer.
  Only OnPresent selects the variant; shaders declare no resources or uniforms.
  Selection follows actual compute-update parity, retaining original RGB values,
  geometry and per-frame cadence. Every draw checks stable material/vertex-buffer
  ownership. Original graph, shader assets, compute dispatches and readbacks are
  unchanged. Invalid combinations throw explicitly. No backend/public API change.
  Verification: native-only CMake VS2022 engine/example Debug/Release builds pass;
  logs copied to build/constant-pair/build-{Debug,Release}.log. Eight four-backend
  120-frame pair smoke cells pass three original readbacks, high=60/low=60 with
  120 compute updates and exit 0 (smoke-{Debug,Release}). Four Vulkan shared/
  dedicated final-image controls pass 32 coherent samples each with exact
  alternating RGB/parity within one code value, including sRGB conversion
  (final-{Debug,Release}); host format 50 yields low=(108,179,97),
  high=(249,179,97), with zero mismatches. Tests/VulkanTrianglePresent.py now
  validates the pair's actual output rather than coherence alone. GL/D3D12
  smoke readbacks validate retained compute/array work, not final-window RGB.
  Eight default-mode regressions pass separately (default-{Debug,Release}).
  No captured Vulkan validation/D3D12 error/warning/GL_INVALID diagnostics;
  intentional cycle negatives and known GL performance messages are separate.
  Both build processes have exited. No Premake/config/discovery changes were
  needed for these runtime assets and existing source globs.
  Visible Release dedicated/FIFO pair control launched as PID 49308 under
  build/window-lifecycle/user-visible-20261129-constant-pair. Foreground capture
  confirms the centered triangle; frame-120 variant counts, original readbacks
  and 32-sample final coherence pass. Previous diagnostic window closed normally.
  User-visible tearing feedback and current-window shutdown remain pending.
  No new long-run memory or resize acceptance is claimed for this example-only
  control; final dependencies/timing differ from ColorData presentation.

- [ ] Implement approved final-swapchain triangle diagnostic (2026-11-29).
  Scope: backend-private opt-in GENGINE_VULKAN_TRIANGLE_PRESENT_CHECK=1,
  queried transfer-source swapchain usage and supported RGBA/BGRA8 formats,
  explicit selected-present-mode logging, 32 final images sampled every 31
  presentations after the real render pass, and completion-safe host checks.
  Keep original shaders, queue order and per-frame colors; no per-frame CPU/GPU
  waits. Capture memory is bounded to 256 MiB and reclaimed after verification.
  Save representative/failing PPM files and pixel statistics under Logs.
  Acceptance: Debug/Release engine/example builds, shared/dedicated Vulkan
  stationary per-frame runs with 1200-frame bounds, injected split detection,
  incomplete early-exit reporting, default all-backend regressions, and a visible
  dedicated/FIFO diagnostic run. Check native diagnostics, resize/shutdown and
  bounded memory; report remaining limitations. Non-Vulkan example requests
  must explicitly reject the Vulkan-only control. No portable capture API or
  synchronization fix is included. CMake/Premake backend globs cover new files;
  regenerate Premake to verify discovery without editing generated projects.
  Resize blocker found by actual maximize: the initial extent preflight checks
  a hypothetical fresh 32-frame archive even after the real archive completed,
  causing an unnecessary diagnostic exit at the larger desktop size. Remove
  that swapchain-wide budget check; enforce the actual retained-byte budget only
  while sampling. If a partial archive cannot fit a resized sample, report
  unsupported/incomplete, retire it after its submitted callbacks complete, and
  continue presentation without claiming coherence acceptance. Rerun affected
  checks and actual maximize/restore before the visible handoff.
  Implemented: backend-private final-image archive and Tests/VulkanTrianglePresent.py
  (normal/split/early cases). Copies follow the real render pass, restore PRESENT
  layout, and add transfer-to-host visibility; sample owners survive recording,
  successful submission and all-queue serial completion. RGB checks ignore
  swapchain alpha, permit one code value, require >=5% foreground and write
  per-sample CSV plus representative/failing PPMs. No per-frame wait or producer
  ordering repair is introduced. Budget exhaustion explicitly stops acceptance
  and retires existing samples after completion; normal rendering continues.
  Verification: CMake native-only VS2022 engine/example Debug/Release builds
  pass; Premake --without-mono generation passes and its Vulkan project includes
  the new source/header (no full Premake rebuild). Build logs: build/final-present.
  Four 12-second normal cells (both builds x shared/dedicated) each pass 32 final
  image samples, three readbacks, FIFO creation logs and normal exit. Each checks
  5,750,784 foreground pixels with zero mismatches at 1280x720, BGRA8 sRGB
  (format 50), usage 17. The archive owns 117,964,800 readback bytes before
  reclamation; that is allocated buffer size, not a total GPU memory census.
  Logs/CSV: normal-{Debug,Release}/{shared,dedicated}. At 8..11 seconds Release
  shared private bytes are flat at 496119808, dedicated at 503296000; handle
  ranges 769..785 / 807..821. Debug ranges 532553728..667033600 shared and
  538509312..672985088 dedicated decrease during this window, with handles
  772..780 / 817..823; they do not establish a plateau or indefinite leak freedom.
  Initial runner summaries included shutdown counters; use the raw CSV and
  stated 8..11-second windows for memory evidence.
  Four split negatives pass: build/final-present/negative-verified-Debug and
  negative-Release. They detect 17,088 intentionally mismatched pixels per run,
  save image evidence, and reap their own failed processes. The initial Debug
  shared attempt detected the split but timed out waiting on debug termination;
  runner handling was corrected and that attempt is excluded. Four early-exit
  cells report incomplete capture and exit 0 (early-{Debug,Release}). No native
  Vulkan validation messages are captured. Representative normal and injected
  PPMs were visually inspected via lossless PNG conversion. Eight default-mode
  all-backend Debug/Release regressions also pass (default-{Debug,Release}).
  After the budget/resize correction, rebuilt Debug/Release shared/dedicated
  normal controls pass again (resize-fix-{Debug,Release}); the pixel checker,
  default-mode behavior and normal-size allocation/retirement paths did not change.
  The first visible diagnostic passed its archive but exited at maximize under
  the superseded extent check (user-visible-20261129-final-present); excluded
  from resize acceptance. Final visible PID 67640 uses the corrected binary:
  build/window-lifecycle/user-visible-20261129-final-present-verified. It passes
  32 samples and three readbacks, real maximize to 2560x1351 and restore to
  1280x720, retaining FIFO and a live upright triangle. It remains open for user
  comparison. Current-window shutdown and user-visible artifact feedback remain
  pending. Mid-capture resize/budget exhaustion, unsupported hardware formats/
  usage, non-Vulkan rejection runtime and long-duration memory are source-
  inspected or untested, not runtime acceptance. GPU copies/one-time host checks
  can perturb reproduction; finite coherent samples do not certify all frames
  or OS/compositor/physical scanout. No new color-tearing fix is established.

- [x] User-approved stationary per-frame color control (2026-11-29): close the
  combined 100 ms window; launch existing Release Vulkan dedicated/VSync=1 with
  NO_REPLACEMENT=1 and no SLOW_COLOR, interval, motion-only or time/frame limits.
  This disables movement and replacement together while restoring per-frame
  compute colors. Acceptance: visible foreground triangle, three readbacks,
  isolated configuration and user comparison. No source/API/backend change.
  Launched PID 46868 under build/window-lifecycle/user-visible-20261129-
  stationary-per-frame. Foreground capture confirms a centered upright triangle;
  all three frame-119 readbacks pass, dedicated families are 0/2/5. The combined
  100 ms window was closed normally. This window remains open; user observation
  and eventual shutdown are pending. No new build or backend fix is claimed.
  User feedback: color tearing appears again with per-frame colors despite
  stationary geometry and no replacement. Movement and resource replacement
  are therefore not necessary reproduction conditions in this reported case.
  Keep the overall bug open. Source inspection: EngineRuntime applies config
  VSync; VulkanContext::SetVSync recreates the swapchain and the selector chooses
  FIFO for true. This is source-path evidence, not a measured native-mode log
  or a physical scanout guarantee. Current swapchain usage is COLOR_ATTACHMENT
  only, so any final-image GPU archive must first query supported transfer-source
  usage and explicitly request it; do not copy these images with current flags.
  Next diagnostic milestone (planned, not implemented): bounded final-swapchain
  image consistency capture before presentation, native present-mode logging,
  and a per-frame stationary reproduction. Retain captures until submission
  completion, check at the end without per-frame CPU waits, and distinguish
  offscreen/final-image checks from user display feedback. Report unsupported
  capture capability explicitly. No backend synchronization repair is justified
  until a concrete failing stage is identified.

- [x] Color cadence comparison after visible reproduction (2026-11-29).
  User reports color tearing in the original-behavior Release Vulkan dedicated/
  VSync=1 window with movement, replacement and per-frame colors together.
  This is user-visible evidence, separate from passing numeric readbacks.
  Next control changes only color compute cadence to 100 ms, keeping default
  movement/replacement, geometry, backend and VSync. Acceptance: visible window,
  timed-update/readback logs and user comparison; do not attribute cause to
  synchronization, scanout or replacement from this observation alone. No new
  code, public API or backend fix is included. Slow colors gate compute work as
  well as visible colors, so even this comparison cannot isolate perception
  from GPU scheduling by itself.
  Launched PID 78780 in build/window-lifecycle/user-visible-20261129-combined-100ms.
  Desktop inventory and foreground capture confirm the normal-width triangle;
  all three readbacks pass and 100 ms updates continue. User comparison and
  eventual shutdown remain pending. The original per-frame window was closed
  normally before this launch; no project configuration was changed.
  User feedback: apparently no tearing in the combined 100 ms control. Matched
  default geometry/movement/replacement and backend/VSync reproduce the report
  with per-frame colors but not with the 100 ms gate. This implicates cadence
  as a reproduction condition; it does not distinguish compute synchronization
  from final presentation/perception because the gate changes both compute work
  and visible color alternation. Keep the overall bug open. Next useful bounded
  control is original per-frame colors with both movement and replacement
  disabled (NO_REPLACEMENT=1, no SLOW_COLOR), preserving backend/VSync. Do not
  claim a backend cause or fixed bug from the current visible observations.

- [x] User-approved original-behavior comparison (2026-11-29): close the
  motion-only window and launch existing Release FrameGraphTriangle with
  Vulkan dedicated queues and VSync=1, no example diagnostic switches or time/
  frame limit. Default per-frame compute colors, position jumps and resource
  replacement are all enabled. Acceptance: visible foreground triangle,
  three frame-119 numeric readbacks and user comparison against both 100 ms
  controls. Preserve project configuration in an isolated run directory.
  No source rebuild, new rendering fix or public API change is involved.
  Launched PID 12624 from the previously verified Release binary under
  build/window-lifecycle/user-visible-20261129-original-colors. All example
  environment switches and exclusive-sharing opt-ins were removed; dedicated
  queues remain enabled. Desktop inventory and foreground capture confirm the
  normal-width triangle. Three frame-119 readbacks pass; user visual feedback
  and eventual shutdown remain pending. The previous motion-only window was
  closed through its normal close shortcut and disappears from desktop inventory.
  User subsequently confirms color tearing reappears in this original-behavior
  control. It was closed before launching the matched combined 100 ms control.

- [x] Implement the user-approved motion-only comparison (2026-11-29).
  User reports no color tearing in the visible stationary-replacement control.
  Add GENGINE_EXAMPLE_MOTION_ONLY=1: skip all every-30-frame replacements and
  shift a narrower viewport every 30 frames using existing command APIs. Keep
  shader, vertex buffer, material and pipeline identities stable; restore the
  viewport after each draw. This avoids introducing per-frame uniform writes.
  Acceptance: Debug/Release engine/example builds, both configurations on GL,
  Vulkan shared/dedicated and D3D12 with timed colors/readbacks/coherence checks,
  motion/zero-replacement markers and normal bounded exit; then launch a visible
  Release dedicated/VSync=1/100 ms control. Record viewport scaling as a control
  difference and user observation separately. No public API changes.
  Discovered blocker: OpenGL presenter binds the default framebuffer directly,
  leaving its command without an active framebuffer/viewport. MOTION_ONLY's
  first final-window SetViewport throws (normal-desktop Debug exit 3); the
  restricted-desktop attempt instead stalls at the first present and times out.
  Repair scope: backend-private default-framebuffer command begin/end state so
  existing SetViewport works during presentation and Render preserves it.
  Keep outside-pass validation and other backends unchanged. Rerun the matrix.
  Implemented: MOTION_ONLY uses command viewport state, restores it after each
  primary draw and verifies stable pipeline/material/vertex-buffer identities
  every frame. It rejects NO_MOVEMENT and logs frames 30/60/90/120 with zero
  replacements. OpenGL now tracks default-framebuffer dimensions privately
  between presenter Begin/End; SetViewport validates them and Render preserves
  selected viewport/scissor. No GPU allocation, host buffer mutation or wait is
  added by motion; common signatures and Vulkan/D3D12 code are unchanged.
  Verification: CMake VS2022 GE_WITH_MONO=OFF engine/FrameGraphTriangle builds
  pass Debug/Release. Logs: build/motion-only/build-{Debug,Release}.log; Debug
  retains third-party FBX missing-PDB and existing conversion warnings.
  Eight four-second normal-desktop motion controls pass separately: both builds
  x OpenGL/Vulkan shared/Vulkan dedicated/D3D12. Each has 64 coherent archived
  frames, three frame-119 numeric readbacks, four motion/zero-replacement
  markers, 34..40 timed updates at >=100 ms and exit 0. All stderr files empty;
  no Vulkan validation, D3D12 warning/error or GL_INVALID diagnostics captured.
  Known GL buffer-migration performance messages and intentional cycle-test
  errors are distinguished. D3D12 logs SDK=619, debug=true and synchronized
  queue validation; dedicated Vulkan uses graphics=0, compute=2, transfer=5.
  Evidence: build/motion-only/verified/<configuration>-<backend>. The initial
  checker incorrectly treated known GL performance messages as failures; the
  already successful GL run was revalidated after correcting that filter.
  Eight default-mode 120-frame regressions also pass three readbacks and normal
  exit: build/motion-only/default-{Debug,Release}. Restricted-desktop timeout
  and pre-fix OpenGL exit-3 attempts are excluded from acceptance and preserved.
  Visible Release Vulkan dedicated/VSync=1/100 ms motion control launched as
  PID 23752 under build/window-lifecycle/user-visible-20261129-motion-only.
  Desktop inventory and a foreground window capture confirm the narrower,
  displaced upright triangle; its readbacks and four identity markers pass.
  User feedback (2026-11-29): appears to show no color tearing in this visible
  motion-only control. Together with stationary replacement, neither isolated
  case reproduces the symptom at 100 ms colors. This does not exclude an
  interaction or the original per-frame color cadence; narrower geometry is
  also a control difference. The window's eventual shutdown remains pending.
  No long-run memory, resize/DPI stress, or final-swapchain pixel
  validation is claimed; this diagnostic does not establish a new tearing fix.

- [x] User-requested visible relaunch (2026-11-29): run the existing Release
  FrameGraphTriangle binary with Vulkan dedicated queues, FIFO/VSync=1,
  100 ms slow colors and NO_MOVEMENT=1, leaving replacement enabled.
  Use an isolated run directory and no automatic frame/time limit. Acceptance:
  confirm a live window, replacement markers and three frame-119 readbacks;
  user-visible color feedback and eventual normal shutdown remain separate.
  No source rebuild or rendering API/architecture change is included.
  User feedback: the relaunched visible stationary-replacement window shows no
  color tearing. This covers that control only; shutdown is now complete after
  closing that window before rebuilding the next diagnostic.
  Launched PID 12020 from dist/pipeline-lifecycle/windows-x86_64/Release/
  FrameGraphTriangle/FrameGraphTriangle.exe. The process has a responding
  GEngine Frame Graph Triangle window; 100 ms updates continue. Evidence is
  build/window-lifecycle/user-visible-20261129-stationary-replacement.
  The window is intentionally left running for user observation.
  Correction: PID 12020 ran on a non-user-visible desktop; its live handle did
  not prove desktop visibility. User reported no window. Relaunched outside
  that context as PID 64344; desktop inventory now returns the triangle window
  and a direct window capture shows the upright green triangle on black.
  This establishes visible launch only, not tear-free physical display output.

- [x] Fetch and merge origin/master, preserve the existing dirty worktree, and
  analyze the next lifecycle TODO without implementing another rendering fix.
  Acceptance: verify local/remote commit identity, inspect the current diagnostic
  controls and documentation, and record a bounded next milestone with honest
  verification limits. Fetch succeeded; fast-forward-only merge reports already
  up to date at da0c669d. Existing source, configuration and untracked files were
  preserved. This entry records analysis, not a new build/runtime result.
- [ ] Next proposed milestone: close the stationary-replacement comparison,
  then isolate motion with stable GPU resource identities if still needed.
  Existing NO_REPLACEMENT disables both movement and replacement; NO_MOVEMENT
  preserves replacement but fixes positions. Consequently no current control
  demonstrates moving geometry without replacement. The latest recorded
  stationary-replacement run passed numeric/timing checks, but user-visible
  feedback is still pending. Obtain that observation before attributing cause.
  Any future motion-only control must retain vertex-buffer/material/pipeline
  identities, use a backend-neutral per-draw transform, keep FIFO and the same
  100 ms color cadence, and log actual motion/replacement/update counts.
  Acceptance: compare baseline, stationary replacement, stationary stable
  resources and moving stable resources under matched settings; Debug/Release
  builds and available-backend readbacks/diagnostics must pass separately.
  Use the existing offscreen archive where applicable, but report final-window
  or physical-display observations separately. Fix backend synchronization only
  after reproducing a concrete failing path. No implementation/runtime work is
  authorized by this analysis; extended resize/DPI stress and pooling remain
  separate follow-ups. Public graphics/presentation APIs are unaffected.
  Superseded scope note: the user subsequently approved implementation of the
  motion-only comparison above. It uses per-draw viewport state rather than
  mutable transform constants to avoid an additional GPU buffer-write variable.

### Interactive closeout (2026-11-07, user authorized)

- [x] Investigate user-reported triangle color tearing (2026-11-07).
  Closeout (2026-11-29): user accepts the tested software rendering results and
  requests this issue be marked clear. Remaining physical-screen artifacts are
  tracked separately above; exact diagnostic evidence and limitations remain
  preserved below. No new synchronization repair is claimed by this closure.
  User-visible follow-up (2026-11-08): repaired Release Vulkan dedicated-queue
  window still appears to tear at high speed; holding/dragging the window pauses
  rendering and shows a uniformly colored triangle. This does not close the
  report or distinguish scanout from rapid per-frame color alternation. A fresh
  isolated VSync=1 (FIFO selection) control is opened for user comparison under
  build/window-lifecycle/user-visible-20261108-vsync. User reports the artifact
  persists with VSync=1. Next bounded control: isolated shader assets fix RGB
  while retaining ColorData alpha reads, compute work, replacement and FIFO.
  Acceptance: successful launch/readbacks and user comparison; this isolates
  rapid RGB alternation, not all buffer access or final swapchain correctness.
  Fixed-RGB control launched as PID 23972; all three frame-119 numeric checks
  pass in its GEngine.log. User confirms no artifact with fixed RGB. This run
  changes only isolated assets/configuration, not compiled engine source.
  No new rendering fix or source rebuild is claimed by this control.
  Authorized next control: opt-in GENGINE_EXAMPLE_SLOW_COLOR=1 uses a monotonic
  one-second color-update gate in both compute callbacks while rendering and
  presentation continue normally. Keep default per-frame behavior unchanged.
  Adapt frame-119 color expectations to actual toggles; log update times/frame
  counts. Acceptance: Debug/Release builds, bounded backend checks and an
  unlimited visible Vulkan dedicated/FIFO run for user observation. It changes
  compute dispatch frequency, so cannot alone identify a synchronization cause.
  Implemented: both callbacks share the per-frame steady-clock gate; frame-119
  readbacks use actual toggle parity. Debug/Release engine/example builds pass.
  Eight four-second slow-color runs (each configuration x OpenGL, Vulkan shared,
  Vulkan dedicated, D3D12) exit 0 with three readbacks and at least three updates
  at intervals >=1000 ms, while hundreds/thousands of frames continue between
  updates. Logs: build/window-lifecycle/slow-color-<configuration>-<api>-<dedicated>.
  Default 120-frame four-backend matrices also pass for both configurations:
  build/slow-color-default-Debug and build/slow-color-default-Release.
  No new backend synchronization change; user observation of the unlimited
  Release Vulkan dedicated/FIFO one-second control shows no tearing, per user.
  User requests faster switching: add an optional positive millisecond interval
  (GENGINE_EXAMPLE_COLOR_INTERVAL_MS, default 1000) to the slow-color control;
  open a 100 ms run with otherwise identical configuration. Acceptance:
  Debug/Release builds and bounded 100 ms readback/timing checks, then visible
  user comparison. Keep default per-frame mode and backend APIs unchanged.
  Implemented and built Debug/Release. Four-second 100 ms Vulkan dedicated
  runs in each configuration exit 0, pass three numeric readbacks and record
  40+ updates with intervals >=100 ms while rendering continues. Evidence:
  build/window-lifecycle/slow-color-<configuration>-2-1-100ms/Logs/GEngine.log.
  Unlimited visible Release 100 ms control opened; visual feedback pending.
  Other backends were verified for the preceding one-second control, not rerun
  for this interval-only change. git diff --check passes.
  User now reports the artifact only during high-speed motion and suspects
  resource replacement. Bounded next control: same Release Vulkan dedicated,
  FIFO and 100 ms colors with existing GENGINE_EXAMPLE_NO_REPLACEMENT=1.
  This disables the every-30-frame pipeline/material/vertex-buffer replacement
  AND the accompanying position jumps; it does not stop color-buffer writes.
  Acceptance: numeric readbacks and timed updates pass, visible comparison;
  no replacement-vs-motion causal conclusion from this combined control alone.
  Release Vulkan dedicated/FIFO 100 ms no-replacement bounded run exits 0,
  passes three numeric readbacks and records 40 timed color updates. Evidence:
  build/window-lifecycle/slow-color-Release-2-1-100ms-no-replacement/Logs/GEngine.log.
  Unlimited visible control opened; user confirms no abnormality. No source change
  or rebuild is needed for this existing switch; API/architecture docs updated.
  Next bounded isolation: add GENGINE_EXAMPLE_NO_MOVEMENT=1 to preserve every
  30-frame vertex-buffer/material/pipeline and render-pass replacement while
  generating unchanged vertex positions. Keep 100 ms colors and FIFO. Default
  replacement/movement behavior stays unchanged. Acceptance: Debug/Release
  builds, timed/readback checks with replacement markers, visible comparison.
  This tests stationary replacement only; it does not yet validate motion with
  stable resources or establish old-frame persistence.
  Implemented; Debug/Release builds pass. Four-second Vulkan dedicated/FIFO
  stationary-replacement checks in both configurations exit 0, pass three
  numeric readbacks and 100 ms timing checks, and confirm all four replacement
  markers at frames 30/60/90/120. Logs: build/window-lifecycle/slow-color-
  <configuration>-2-1-100ms-no-movement/Logs/GEngine.log. Unlimited visible
  Release control opened; visual feedback pending. Other backends not rerun
  for this example-only position flag. No new backend/lifetime fix is claimed.
  User clarification: it appears continuously, including stationary windows.
  Do not dismiss it as maximize animation. Next bounded diagnostic: verify
  whole-triangle color consistency rather than only the 16-byte compute result,
  compare frame-overlap/queue controls, and audit the final presentation reader
  against subsequent color writes. Fix only a demonstrated failing path and
  rerun Debug/Release and per-backend regressions; no per-frame device-idle fix.
  Diagnostic implementation scope: an opt-in example-only archive copies the
  first 64 rendered frames per graph generation into distinct array layers,
  retains archives across rebuilds and checks all captured triangle pixels only
  at the end. Share the checker between FrameGraphTriangle and RenderPipeline.
  It uses existing graphics-copy/readback APIs, adds no engine interface, and
  must not add per-frame CPU waits. Keep ordinary example behavior unchanged.
  Reproduced by the archive diagnostic: Release FrameGraphTriangle, Vulkan
  dedicated queues, archive layer 29 pixel 46374 has red=242 while the same
  frame's reference is 38 (build/window-lifecycle/Release-FrameGraphTriangle-
  VulkanDedicated-CoherenceFinal). The run exits 0xC0000409 after the explicit
  diagnostic failure. Other initial cells pass; this is a real rendered-image
  inconsistency, not proof of which backend the user observed.
  Fix scope: backend-owned Vulkan storage-buffer submission generations must
  serialize cross-queue binding uses across graph executions, including final
  presentation readers; publish only after submission and retain/reclaim native
  completion semaphores safely. Preserve queue ordering, compute-first coverage
  and public APIs; OpenGL/D3D12 retain their existing paths. Test repeated-frame
  allocation behavior and Debug/Release with dedicated queues.
  Prior maximize-animation captures showed mixed-color/displaced silhouettes;
  the previous window checks did not establish tear-free stationary output.
  Compare stationary OpenGL/Vulkan/D3D12 output with isolated VSync off/on
  configurations, inspect compute-to-presentation ordering and distinguish
  screenshot/window animation from mixed rendered frames. Preserve existing
  configuration. Acceptance: identify affected backend/scenario with evidence,
  do not attribute it to scanout or GPU synchronization without a control.
  Evidence: six current-binary Debug FrameGraphTriangle controls (OpenGL,
  Vulkan shared, D3D12 x VSync 0/1) exit 0, each passes three numeric readbacks,
  has empty stderr and no Vulkan/D3D12 native diagnostics. Three foreground
  stationary snapshots per control show uniformly colored triangles; no
  internal color split was reproduced in these samples. Occluded captures that
  showed another application were excluded and recaptured in the foreground.
  Logs/config/memory: build/window-lifecycle/Debug-FrameGraphTriangle-<backend>
  -TearOff and -TearOn. Those initial controls preceded the archive diagnostic
  and backend repair; they did not change compiled source.
  The clearest earlier mixed/displaced silhouettes were Vulkan shared/dedicated
  maximize-animation captures. This identifies those captures, not the user's
  physical display symptom. Shader inspection confirms per-frame red toggling;
  the default configuration is VSync 0. D3D12 explicitly allows tearing when
  disabled; Vulkan selects MAILBOX if available, otherwise FIFO, so VSync 0
  alone cannot establish a Vulkan tearing cause. Graph color dependencies are
  declared, but this inspection is not proof of correct final-present ordering.
  Implemented/verified GPU repair: Vulkan material bindings retain the exact
  storage buffers used by a recording. Native submission creates a generation,
  waits once per prior producer generation/consumer physical queue, and publishes
  it only after successful submission. Presentation uses the same path. Binary
  signals are owned by the generation and retired through the existing
  all-queue serial watermark, including unconsumed signals. Shared queue handles
  are deduplicated; dropped recordings publish no generation. No per-frame CPU
  wait or device-idle workaround, public API change, or OpenGL/D3D12 rewrite.
  Storage images, raw native commands and CPU buffer mutation remain separate.
  The opt-in shared example archive and injected split fixture now have a
  reproducible runner in Tests/RenderingFoundation.py (--color-coherence and
  --color-split-control); Premake includes the shared example header.

  Verification after repair:
  - CMake VS2022 GE_WITH_MONO=OFF Debug/Release engine and both example builds
    pass; Premake VS2022 generation passes (full Premake build not repeated).
  - All 16 Debug/Release x two examples x four backend variants pass archive
    consistency plus existing readbacks and normal exit. FrameGraphTriangle
    checks 64 frames / 3,665,035 non-background pixels; RenderPipeline checks
    120 frames / 4,807,980 pixels across three retained target generations.
    Final logs: build/color-coherence/final-{Debug,Release} and
    build/window-lifecycle/<config>-RenderPipeline-<backend>-CoherenceFixedFinal.
    Final source review removed redundant duplicate includes/conditions; both
    configurations were rebuilt and the eight foundation cells passed again
    in review-{Debug,Release}. Both Vulkan variants of RenderPipeline passed
    again in -CoherenceReview. No behavior changes followed those checks.
  - The previously failing Release dedicated scenario passes 20 independent
    120-frame repetitions (CoherenceRepeat1..20). The final Debug negative
    runner detects the deliberately split shader on all four variants and
    reaps only its own failing processes: build/color-coherence/final-negative.
  - Vulkan dedicated Debug/Release 6000-frame runs pass, normal exit and no
    native diagnostics. Debug lasts 81.0 s: handles 844->835, private bytes
    720334848->720949248. Release lasts 6.6 s: handles 834->833, private bytes
    681123840->681017344. These are bounded process measurements, not a GPU
    allocation census or indefinite leak proof. Logs/CSV: stress-{Debug,Release}
    under build/color-coherence. Debug stress preceded the final checker-only
    expansion from red-channel comparison to all RGBA channels; the final
    short matrix exercises that expansion. Backend synchronization is identical.
  - Eight P1 asset-switch/rollback regressions pass: seven switches and nine
    pixel probes each. Vulkan dedicated Debug MSAA regression also passes.
    Logs: build/color-coherence/pipeline-assets-{Debug,Release}, msaa-Debug.
  - Final native output has no Vulkan validation or D3D12 error/warning;
    known GL performance warnings and intentional P1 compile-failure controls
    remain distinguished. The new checks add no per-frame CPU readback.
  Early diagnostic retries captured the target after an unrelated empty graphics
  pass had cleared it and were stopped; the archive now runs immediately after
  the actual triangle draws. These aborted retries are not acceptance evidence.
  The CoherenceFixed directory also predates completion of the rebuilt engine;
  use CoherenceVerifiedFix/repeats and the final matrix for repaired-source proof.
  Remaining: the user is not currently watching the window, so confirmation
  that this fixes their continuously visible symptom remains open. Screenshot
  samples do not measure physical scanout; final swapchain pixels and display
  tearing are not certified by the offscreen archive. Earlier visual acceptance
  is limited to orientation/recovery.

- [x] Verify current-source FrameGraphTriangle and RenderPipeline in Debug and
  Release on OpenGL, Vulkan shared/dedicated queues and D3D12. Inspect visible
  output, real window resizing, minimize/restore and normal close; capture
  numerical readbacks, native diagnostics and bounded process memory samples.
  Preserve tracked Config.ini files through isolated run directories. The
  current authorization supersedes the historical no-desktop-control limitation
  for these example windows only. No pooling/aliasing or new API is in scope.
  Verification: current-source CMake VS2022 GE_WITH_MONO=OFF engine/example
  Debug/Release builds pass. All 16 normal-desktop runs pass visible upright
  output, OS maximize resize, minimize/restore, continuing color/motion and
  title-bar close (exit 0). Early Debug triangle runs also restore normal size.
  Each triangle run passes three frame-119 GPU readbacks; each default pipeline
  run passes three compute readbacks and configuration/rebuild guards.
  Evidence: build/pipeline-lifecycle/{configure,build-*}-{Debug,Release}.log
  and build/window-lifecycle/<configuration>-<example>-<backend>/{stdout.log,
  stderr.log,memory.csv}. Use Debug-FrameGraphTriangle-OpenGL-Final for that
  cell: the first restricted-desktop process had no targetable window, was
  explicitly killed (exit -1), and overwrote the original directory. It is
  excluded from acceptance. All example processes have now exited.
  Vulkan Debug enables the available Khronos validation layer (no unavailable
  fallback or validation messages); dedicated families are graphics=0, compute=2,
  transfer=5. Vulkan Release has no automatic validation-layer coverage.
  D3D12 in both builds logs SDK=619, debug=true and synchronizedQueueValidation=true;
  no native errors/warnings. OpenGL Debug retains known readback-buffer migration
  performance warnings. All final stderr files are empty.

- [x] Fix sampled presentation orientation discovered during this closeout.
  Reproduction: default RenderPipeline on Vulkan shows a downward-pointing
  triangle before and after maximize; OpenGL shows the intended upward triangle.
  Both the default and P1 presentation quads hardcode bottom-origin UVs, ignoring
  existing GraphicsCapabilities::AttachmentUvStartsAtTop. Use that capability
  for attachment sampling, as PostProcessStackPass already does. No backend/API
  change. Acceptance: rebuild Debug/Release; inspect upright final-window output
  and resize/minimize/restore on each backend; retain existing numeric checks
  and run P1 asset-switch regressions for the second affected quad.
  Implemented in both example quad builders using the existing capability.
  Final default-mode window inspections pass on all four backend variants in
  Debug/Release. Eight P1 120-frame runs also exit 0, each with seven switches,
  nine pixel probes and expected rollback after deliberate MissingPipelineColor
  shader compilation failure. Evidence: the same run root with -P1 suffix.

Bounded memory observations (MiB private bytes / total process handles, first
sample after 5 s -> last live sample; includes resizing and driver allocations):

| Backend | Triangle Debug | Triangle Release | Pipeline Debug | Pipeline Release |
| --- | --- | --- | --- | --- |
| OpenGL | 97.8->126.7 / 473->482 | 97.0->91.4 / 473->407 | 122.0->148.6 / 473->475 | 101.5->129.1 / 473->480 |
| Vulkan shared | 447.6->433.3 / 816->842 | 409.2->473.3 / 839->837 | 447.0->510.6 / 837->841 | 409.4->473.3 / 836->840 |
| Vulkan dedicated | 451.2->436.9 / 881->886 | 415.2->479.1 / 879->888 | 452.0->519.7 / 880->883 | 415.8->483.8 / 873->879 |
| D3D12 | 165.3->167.0 / 691->704 | 162.6->165.2 / 691->562 | 164.8->184.1 / 687->701 | 162.5->181.8 / 685->697 |

Final runs last approximately 31-65 seconds; exact times are in CSV samples.
These measurements do not establish a memory plateau or allocation ownership.
The increases across larger swapchains are not attributed to a leak.

- [ ] Extended coverage remains separate: repeated arbitrary edge-drag resizing,
  DPI/multi-monitor transitions and many-cycle resize/minimize stress with
  matched-size memory baselines. Acceptance: demonstrate stable retirement/
  memory after returning to the original size on each backend. P2/P3 final-window
  rendering and display encoding are not validated by this default-mode batch.

- [x] Resolve the Vulkan validation diagnostics exposed by SDK 1.4.363.0.
  Scope: request only debug-messenger message types supported by the enabled
  instance extensions, stop enabling deprecated Vulkan device layers, and fix
  presentation semaphore reuse (per-swapchain-image semaphores or the
  documented swapchain-maintenance path). Acceptance: a Debug
  FrameGraphTriangle Vulkan run with validation enabled completes 120 frames,
  passes all three frame-119 readbacks, exits normally, and logs no validation
  errors or warnings. Resize/minimize behavior remains covered by the separate
  interactive lifecycle item. Reproduction: the installed validation layer
  reports the unsupported `VK_EXT_device_address_binding_report` messenger
  type, nonzero `VkDeviceCreateInfo.enabledLayerCount`, and signal semaphores
  still in use by the swapchain.
  Implemented (2026-10-29, user authorized): removed the unsupported
  messenger message type, stopped enabling layers in `VkDeviceCreateInfo`, and
  moved presentation synchronization out of the context-wide rotating pool. The
  presenter owns one acquire semaphore per in-flight frame and one present
  semaphore per swap-chain image; swap-chain recreation recreates them after
  device idle.
  Verification: Vulkan Debug shared and dedicated runs with the SDK validation
  layer each completed 120 frames, passed all three frame-119 readbacks,
  exited 0, and logged zero validation messages. Release shared and dedicated
  runs also completed 120 frames with all three readbacks. This does not add
  manual resize/minimize coverage; the separate interactive lifecycle item
  remains open.
- [x] Verify FrameGraphTriangle's visible triangle and color/motion changes on
  each available backend, then resize and minimize/restore the live window and
  close it normally. Acceptance: no crash or validation/debug error; rendering
  resumes at the new size and after restoration; the frame-119 compute and
  array-layer pixel readbacks pass. Record each backend and any UI limitation
  separately. Preserve the user's local Config.ini selection. The former
  no-desktop-control limitation is superseded by the authorized 2026-11-07
  closeout above, which records the exact bounded coverage and remaining cases.
- [x] Run a bounded multi-minute replacement workload on each available
  backend, sample private bytes after warm-up, and compare with replacement
  disabled where useful. Acceptance: report sample times, backend/debug mode,
  normal exit and numerical readbacks, and any sustained growth without
  claiming indefinite leak freedom. Keep unrun backend cases open.
  On 2026-10-11, the existing VS2022 Debug executable ran each case for 120
  seconds without desktop input. Each exited 0 and passed both frame-119
  readbacks; stderr was empty. OpenGL used the user's selected API, while
  D3D12 and Vulkan used isolated configuration copies. Replacement was on
  except in the stated control. An earlier direct launch outside the example
  working directory aborted during startup; all measured runs used the
  documented working directory. Samples are private bytes, not GPU allocations:

  | Backend / mode | Frames | 10 s | 60 s | 120 s |
  | --- | ---: | ---: | ---: | ---: |
  | OpenGL 4.6 | 396350 | 173027328 | 172883968 | 172888064 |
  | D3D12 12.2, debug layer on | 60272 | 192450560 | 200187904 | 210235392 |
  | D3D12 12.2, debug layer off | 125314 | 170655744 | 170479616 | 171003904 |
  | D3D12 12.2, debug layer on, replacement off | 62511 | 192475136 | 202747904 | 211525632 |
  | Vulkan 1.4.312, dedicated queues | 76092 | 414896128 | 414720000 | 419622912 |

  Vulkan selected graphics=0, compute=2, transfer=5; no validation messages
  appeared. D3D12's debug layer logged one existing warning that an initial
  buffer UAV state is ignored in favor of COMMON, but no error. The Vulkan
  late increase and D3D12 debug-layer growth need more diagnosis; these
  bounded samples do not prove leak freedom or identify memory ownership.
  A normal shutdown is covered, but visible output, real resize, minimize,
  and restore are not. Release and Vulkan shared-queue long runs were not
  repeated in this milestone.
