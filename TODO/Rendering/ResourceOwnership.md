2026-11-01 attachment retention follow-up is tracked in
[Phase4](Phase4.md#per-format-capabilities-and-msaa-2026-11-01). Returned color/
depth texture references now retain their framebuffer owner across graph Reset
and later queue use, preserving native views, backing allocations and descriptors.
The bounded MSAA matrix and 6000-frame runs passed; this does not enable pooling,
aliasing or general external-queue ownership.

- [x] Migrate engine-owned Vulkan buffer/image memory usage to VMA. Scope:
      replace direct `vkAllocateMemory`, memory binding, mapping/unmapping,
      and `vkFreeMemory` in backend resource, staging, upload, and readback
      paths with VMA allocations owned by the corresponding engine resource;
      preserve queue-sharing requirements, required memory properties, mapped
      pointer lifetime, and retirement through GPU completion. Command buffers,
      descriptor sets/pools, semaphores, fences, and swap-chain images remain
      native Vulkan objects because VMA allocates device memory, not those
      handles. Keep application-facing resource APIs backend-neutral unless a
      migration-required ownership change is explicitly designed.
      Acceptance: a source audit finds no engine-owned buffer/image
      `vkAllocateMemory` path outside VMA; partial initialization and shutdown
      destroy allocations before the allocator/device; Debug/Release builds
      pass; FrameGraphTriangle Vulkan shared and dedicated-queue runs complete
      120 frames, pass all three readbacks, exit normally, and report no
      validation errors. Exercise replacement and normal shutdown, and confirm
      OpenGL/D3D12 behavior is unchanged.
      Implemented (2026-10-29): `Utils::CreateBuffer` and
      `Utils::CreateImages` call `vmaCreateBuffer`/`vmaCreateImage` with the
      previous usage, sharing, and required memory properties. Host-visible
      allocations request random host access before VMA mapping. Storage
      buffers, storage images, textures, texture arrays, cube maps, frame
      buffers, uniform buffers, vertex/index buffers, upload staging, and
      readback staging now own `VmaAllocation` handles. Destruction uses
      deferred `vmaDestroyBuffer`/`vmaDestroyImage` retirement through the
      context allocator; mapped uniform memory is unmapped before retirement.
      The unused manual memory-type helper was removed.
      Verification: source audit found no remaining direct
      `vkAllocateMemory`, memory binding, `vkMapMemory`, or `vkFreeMemory`
      calls in the Vulkan backend. CMake Debug and Release
      FrameGraphTriangle builds passed. Vulkan shared and dedicated runs in
      both configurations completed 120 frames, passed all three readbacks,
      and exited 0. Debug runs still report the separately tracked
      messenger/device-layer/swapchain-semaphore validation diagnostics; none
      are VMA allocation diagnostics. D3D12 Debug Layer-on and OpenGL
      Debug/Release control runs also completed 120 frames, passed all three
      readbacks, and exited 0 with no captured diagnostics. The Vulkan
      validation diagnostics were resolved in
      [PresentationLifecycle.md](../Integration/PresentationLifecycle.md):
      Debug shared and dedicated runs now log zero validation messages, so this
      item's acceptance is complete.
- [ ] Add Vulkan exclusive-sharing queue-family ownership transfer as a
      separate feature. Current graph-created buffers/images use concurrent
      sharing when graphics/compute/transfer families differ, so the new
      dedicated transfer pass needs semaphores and layout transitions but
      not ownership release/acquire. Acceptance for a future exclusive mode:
      track family ownership per resource/range; record release and acquire
      barriers on the correct queues around graph dependencies; reject
      unsupported sharing modes explicitly; exercise graphics -> transfer ->
      graphics on separate families with validation and pixel readback.
      Current milestone (2026-10-19): implement an opt-in exclusive image
      path for graph transfer copies while preserving concurrent sharing by
      default. Acceptance: graphics-prepared copy ranges release to transfer,
      transfer acquires before copying and releases afterward, and the next
      graphics reader acquires them. Validate matching barriers and semaphores
      with the existing array-layer readback on distinct queue families.
      Buffers and general graphics/compute handoffs remain open until their
      own ownership and lifetime paths are covered.
      Implemented: `GENGINE_VULKAN_EXCLUSIVE_TRANSFER_IMAGES=1` creates
      Vulkan Texture2D/Texture2DArray images with exclusive sharing. The graph
      tracks each mip/layer's graphics -> transfer -> graphics ownership,
      records matching release/acquire barriers around existing semaphore
      dependencies, and rejects unsupported exclusive-image compute access.
      Normal Vulkan image sharing remains concurrent. Source uploads and
      array initialization are graphics-queue work before graph execution.
      Verification (2026-10-19): VS2022 Debug and Release engine/example
      builds passed. OpenGL, D3D12, Vulkan shared (normal and opt-in), and
      Vulkan dedicated (normal and opt-in) each completed 120 frames in both
      configurations; compute and array-layer readbacks passed, exit was 0,
      stderr empty, and no captured validation/Debug Layer issues appeared.
      Dedicated Vulkan selected graphics=0, compute=2, transfer=5. Final
      Debug dedicated opt-in run completed 10,000 frames with both readbacks,
      normal shutdown, and zero captured validation issues.
      A 32-second Debug dedicated opt-in run completed 19,603 frames; private
      bytes at 10/20/30 seconds were 387,371,008 / 387,371,008 / 387,330,048,
      with both readbacks, normal shutdown, and no captured validation issue.
      This bounded sample does not prove indefinite memory stability.
      These runs validate the example's texture-to-array ranges only, not
      arbitrary exclusive resources, external queue users, visible output,
      or indefinite memory
      stability. Keep the overall TODO open for exclusive buffers and general
      compute/graphics ownership, with further examples and validation.
      Next milestone (2026-10-19): add opt-in exclusive Vulkan storage buffers
      and graph-managed graphics -> compute -> graphics ownership handoff.
      Scope includes graphics-side preparation for an initial compute use,
      matching buffer release/acquire barriers and semaphore edges, repeated
      frames, readback, and explicit rejection of unsupported queue/resource
      combinations before submission. Acceptance: Debug/Release engine and
      FrameGraphTriangle builds; dedicated graphics/compute families pass the
      example's numeric compute readback with Vulkan validation enabled;
      default concurrent mode and OpenGL/D3D12 behavior remain unchanged.
      Check replacement, shutdown, and bounded repeated-frame memory behavior.
      Extend FrameGraphTriangle with a second buffer whose first graph access
      is compute, followed by a real graphics draw and numeric readback; keep
      the existing graphics-first buffer as the graphics -> compute regression.
      Exclusive compute images and arbitrary external queue users remain
      separate unless this milestone explicitly implements and tests them.
      Implemented: `GENGINE_VULKAN_EXCLUSIVE_COMPUTE_BUFFERS=1` selects
      exclusive sharing for Vulkan storage buffers only. Each compute graph
      pass that accesses one receives a graphics preparatory submission;
      graphics release, compute acquire/dispatch/release, and later graphics
      acquire are tracked per buffer. Transfers of exclusive compute buffers
      and compute use of exclusive transfer images fail in graph preflight.
      Buffer CPU upload/readback reject non-graphics ownership. The example
      now tests both graphics-first and compute-first buffers with real draws
      and separate numeric readbacks.
      Verification (2026-10-19): VS2022 Debug/Release engine and example
      builds passed. OpenGL, D3D12, Vulkan shared (normal and both opt-ins),
      and Vulkan dedicated (normal, buffer-only, and both opt-ins) each ran
      120 frames in both configurations. All three GPU readbacks passed,
      processes exited 0 with empty stderr, and no captured D3D12 Debug
      Layer/Vulkan validation issues. Dedicated Vulkan selected graphics=0,
      compute=2, transfer=5. Debug dedicated with both opt-ins ran 10,000
      frames, passed all readbacks, and shut down without captured issues.
      A 32-second Debug dedicated run with both opt-ins and replacement
      completed 20,244 frames; private bytes at 10/20/30 seconds were
      388,677,632 / 390,815,744 / 393,048,064. A concurrent-sharing control
      with replacement also rose (387,911,680 / 390,205,440 / 392,130,560),
      so this sample does not isolate ownership as the cause. With replacement
      disabled, concurrent control was 413,261,824 / 413,261,824 / 413,614,080
      and both-opt-in run was 412,418,048 / 412,418,048 / 412,385,280 at
      10/20/30 seconds; both shut down normally without validation messages.
      After the final shared-family preparation check, Debug/Release rebuilt
      successfully and dedicated-family Debug/Release plus shared-family
      Debug both-opt-in 120-frame regressions passed all three readbacks.
      Keep the replacement-linked growth under investigation; these bounded
      runs do not prove indefinite memory stability. Exclusive compute images
      and external queue users remain open beyond this milestone.
      - [x] Bounded follow-up (2026-10-31, user authorized): add focused negative
      runtime regressions for the already implemented ownership modes. Scope:
      with Vulkan dedicated queues and the existing transfer-image/compute-buffer
      opt-ins, prove that compute access to an exclusive transfer image and
      transfer access to an exclusive compute buffer are rejected before command
      recording/submission. Do not implement exclusive compute images or
      arbitrary external queue users. Acceptance: FrameGraphTriangle logs both
      expected rejections; default/shared and other-backend runs remain
      unchanged; Debug/Release Vulkan opt-in runs pass the existing readbacks
      and normal shutdown while non-Vulkan/default runs skip the opt-in checks;
      documentation and this TODO record the evidence.
      Implemented: FrameGraphTriangle gates the checks on Vulkan, dedicated
      queues, and the corresponding opt-in. It attempts compute access to an
      exclusive transfer image and transfer access to an exclusive compute
      buffer, matches the exact ownership rejection message, and logs that each
      combination was rejected before submission. Default/shared runs and other
      backends skip the opt-in-only checks.
      Verification: current-source CMake Debug/Release builds passed. The
      default OpenGL/Vulkan/D3D12 Debug/Release matrix passed all three
      readbacks and normal shutdown without executing the opt-in checks.
      Vulkan dedicated Debug/Release runs with both opt-ins logged both
      rejection messages, selected graphics=0, compute=2, transfer=4, passed all
      three readbacks, and exited normally. Config.ini was restored to
      GraphicsAPI 3. This closes only the negative-runtime-test gap; exclusive
      compute images and arbitrary external queue users remain open.
      Replacement-growth follow-up acceptance: repeat matched dedicated
      Debug runs with validation on/off and replacement on/off, compare live
      pipeline and retirement counts or an allocation trace, identify the
      allocation owner of the ~4 MB/20 s rise, then rerun the same sample
      after any fix. Do not attribute it to the ownership path from these
      measurements alone.
- [x] Next-item analysis after rendering closeout (2026-11-29).
      Scope: select a bounded rendering milestone from current TODOs without
      implementing it. Reviewed current lifetime API/Reset behavior, existing
      transient example checks and pooling prerequisites. Recommendation: finish
      fine-grained GPU lifetime regressions before allocation reuse. Existing
      FirstUse/LastUse/FinalState metadata is not a GPU completion token.
- [x] Bounded milestone: fine-grained resource lifetime/retirement regression.
      Exercise transient textures, storage buffers/images and retained attachment
      views across graph Reset/recompile, resource replacement and dropped
      recordings. Cover graphics/compute/transfer submissions where supported;
      verify owners survive pending GPU work and retire after the relevant
      submission generations complete. Check live/retired allocation and native
      handle counts for bounded repeated-frame reuse, alongside numerical GPU
      outputs. Build Debug/Release and run OpenGL, Vulkan shared/dedicated and
      D3D12 separately with available validation and normal shutdown. Unsupported
      queue/resource combinations must reject explicitly. Scope excludes pooling,
      aliasing and general external native users; any discovered defect must be
      separately reproduced before repair. User approved implementation on
      2026-11-29. Keep memory-growth attribution distinct from lifetime proof.
      Initial inspection: D3D12 transition recording retains the resource, while
      Vulkan transition paths do not visibly retain barrier-only owners. First
      add a backend-neutral record/drop/reset weak-owner regression and run it
      before repairing the suspected path; never submit a failed dangling recording.
      Add nonblocking device lifetime snapshots with explicit unsupported
      allocation-stat fields (GL/D3D12), Vulkan VMA allocation counts, queue
      serial/backlog/tracking-object counts, and example weak-owner censuses.
      Then exercise real GPU compute/image/draw/copy batches with immediate graph
      reset and retained attachment views, numeric output verification, reset-
      without-submit cases, repeated replacement/recompile and final diagnostic
      drain. Device idle is restricted to documented diagnostic batch endpoints,
      not a per-frame lifetime fix. Keep the visible triangle fixed-color during
      this workload and use isolated configuration. Any untested capability/
      resource combination must remain explicit rather than implied supported.
      Reproduction 1: direct Vulkan state-only TransitionResource(ShaderWrite,
      CopySource) exits 0xC00000FD (stack overflow), before any graph submission.
      Its braced enum arguments resolve back to the same overload. Existing
      graph usage-overload calls bypass this path. Preserve before-fix-verified
      logs; repair with explicit GraphicsResourceUsage forwarding, and include
      a direct-call regression. The initial shorter probe timed out while the
      same recursion stalled; it is not independent retention evidence.
      Reproduction 2: the explicit usage overload independently fails the
      weak-owner probe before submission (before-owner-fix). Barrier-only
      storage-buffer recording loses its owner; the failed recording is reset
      without ending/submitting. Repair both Vulkan transition overload paths
      by retaining referenced resources, preserving existing native barriers.
      New real-image workload: OpenGL Debug passes 96 generations/3 drains.
      Vulkan Debug fails VUID-vkCmdPipelineBarrier-None-07889 when binding an
      already-GENERAL storage image during a graphics render pass. Bind emits
      a redundant GENERAL-to-GENERAL barrier; graph-declared dependencies already
      execute outside the pass. Preserve initial-Debug/Vulkan evidence and skip
      only this redundant bind transition, keeping graph memory dependencies.
      D3D12 Debug independently rejects transient storage first use: logical
      Undefined was translated to COMMON although storage buffer/image factories
      establish UAV state. Preserve initial-Debug-d3d evidence. Map that logical
      initial state to the actual factory UAV state for storage resources, retaining
      required UAV memory dependencies and existing state transitions otherwise.
      Baseline correction: Vulkan's first drain reports 12 allocations versus
      the initial 14 (2048 fewer bytes), with all weak owners expired. Startup
      checks leave recorded owners in command slots; recycle the already-idle
      pool before taking the baseline, just as at each epoch endpoint. Keep
      strict equality after this symmetric setup; do not allow growth margins.
      Final evidence (2026-11-29): CMake Debug/Release engine, FrameGraphTriangle
      and RenderPipeline builds pass. ResourceLifetime.py passes all four backend
      variants separately in both builds: 640 generations/20 complete drains per
      run; dedicated Vulkan exclusive ownership also passes 640/20 in both.
      Logs: build/lifetime-regression/stress-{Debug,Release} and
      exclusive-{Debug,Release}. All endpoint weak probes expire; pending and
      retirement counts are zero; supported submission serials agree. Vulkan
      VMA baseline stays exactly 12 allocations. Maximum observed pending/
      retirements/tracking fences: Debug VK 6/8/6, dedicated 7/10/7, D3D12 8/1/3;
      Release VK 10/12/10, dedicated 7/10/7, D3D12 8/1/3; exclusive 4/4/4 Debug
      and 10/17/10 Release. GL reports unavailable native serial/allocation stats.
      Native diagnostics are clean except the intentional graph-cycle negative
      and known GL performance warning. Numerical seed/draw/late-view pixels,
      discard-without-submission serials and normal shutdown pass. Original
      triangle and asset-pipeline four-backend 120-frame matrices pass in both
      builds (default-*/pipeline-*). Project backend config remains unchanged.
      Limits: raw transient Texture2D is tested through discard/retention, actual
      GPU Texture2D pixels through framebuffer-owned attachments. GL/D3D12 native
      allocation census, all-native-object census, arbitrary external-native
      users and long-duration process/driver-memory attribution are unverified.
      Process handle/private-byte samples are preserved, not proof of GPU native
      allocation totals. Pooling and aliasing are not implemented or authorized.
      Final runner audit: allow only the named Producer/DisjointRangeWriter
      negative cycle diagnostics, preserve memory/exit evidence on failure, and
      pass the four-backend 96-generation matrix again (runner-final-verified).
      Failure-evidence cleanup was observed in runner-final/OpenGL. Final diff
      whitespace review passes; no agent-started build or test remains active.
- [x] Bounded whole-resource pooling after lifetime regression (2026-11-29).
      Authorized milestone: implement opt-in bounded whole-
      resource reuse, excluding memory aliasing. Pool keys include resource kind,
      extent, format, layers/mips, fixed usages and complete target specification.
      Device-bound leases keep external owners/views alive; only released leases
      with completed all-queue work are eligible. Preserve per-range final states;
      reject read-before-write independently of physical reuse. Imported or
      explicitly invalidated resources and incomplete recordings are not reused.
      Bound cached count/estimated payload bytes, defer pending eviction until
      completion, and document exceptional shutdown waits. Acceptance: real GPU
      compute/image/texture copies and target reuse, held-owner/view exclusions,
      size/key mismatches, capacity/clear/shutdown, fewer native creations after
      warmup, clean Debug/Release builds and four backend runs including Vulkan
      dedicated ownership. No per-frame idle or required work inside assertions.
      Pool contract probe reproduced a prerequisite range-analysis defect:
      writing array layer 0 then reading unwritten layer 1 was accepted
      (build/resource-pool/range-Debug/OpenGL). SubtractRange places trailing
      mip/layer remainders at the intersection start instead of its end. Repair
      both coordinates and retain independent layer/mip negative probes before
      accepting per-range state reuse. Initial/diagnostic runs are failed evidence.
      The all-range sentinel also used UINT64_MAX despite 32-bit count fields;
      subtraction manufactured zero-sized remainders for whole-buffer accesses.
      Keep its virtual end at UINT32_MAX, consistent with the public sentinel,
      and recheck existing same-state hazard and range-transition assertions.
      Shutdown inspection: command slots live in native contexts beyond the
      GraphicsAPI device object's destruction. Pool leases in dropped recordings
      must be released while the device is still alive. Drain/reset the already-
      idle command slots during runtime shutdown, before deleting GraphicsAPI;
      add an unsubmitted lease that outlives caller/pool references at final exit.
      State-reuse probe exposed D3D12 compute-list rejection of a previous pixel-
      shader read state (0x80), in state-shutdown-Debug/D3D12. A completed pooled
      buffer may still need a graphics-capable state transition before its first
      compute use. Record one bounded graphics preparation submission, normalize
      reused ranges to storage state, and connect it to graph queues with existing
      submission dependencies; no CPU wait. Preserve the failed diagnostic.
      Final verification: Debug/Release CMake engine, FrameGraphTriangle and
      RenderPipeline builds pass; Premake generation includes the new header/cpp
      through existing globs (build/resource-pool-premake.log). No build discovery
      rule change is needed. ResourceLifetime.py --pool --epochs 20 passes
      OpenGL, Vulkan shared, Vulkan dedicated and D3D12 separately in both
      configurations; dedicated exclusive Vulkan also passes 640 generations/20
      drains per build. Logs: build/resource-pool/final-{Debug,Release} and
      exclusive-{Debug,Release}. Each workload requests 2560 resources: GL creates
      355/reuses 2205; D3D12 373/2187; VK shared/dedicated 390/2170. Exclusive
      Release is 392/2168. These are pool-factory object counts, not all native
      allocations or measured speedups. All per-kind GPU paths reuse (array,
      storage buffer/image, target); raw Texture2D has compile/lease coverage.
      Cache endpoints stay below 96 objects and 1 MiB estimated payload; final
      Clear verifies zero active/cached/retiring entries, expired weak leases,
      zero native submission/retirement backlog and Vulkan's exact 12-allocation
      baseline. Generation-varying GPU pixels, independent layer/mip rejection,
      format/mip/dimension mismatches, oversized/count eviction, outstanding Clear
      generations, imported/discard invalidation, native-owner retained views and
      an unsubmitted shutdown lease all pass with normal exit. No native errors;
      intentional cycle negatives and GL performance notices remain allowed.
      Default 120-frame triangle, unpooled 96-generation lifetime and 120-frame
      pipeline-asset four-backend matrices pass in Debug/Release (default-*,
      unpooled-*, pipeline-*). Original project backend/VSync config is unchanged.
      Limits: cached payload excludes driver/granularity overhead, active leases
      and pending eviction. GL/D3D12 total native-allocation census, indefinite
      memory stability, arbitrary out-of-graph mutation without invalidation,
      external native users and memory aliasing are not verified/supported by
      this milestone. Device/context must outlive pools/leases on the render
      thread. New pooled targets reject LOAD, and pooled CPU Execute rejects
      explicitly. Existing graph factory/execution signatures remain compatible;
      the new device virtual and class layout require client rebuilds.
      Handoff review: changed-document links, new-file whitespace and git diff
      --check pass; unstaged review was requested. All owned builds/tests ended,
      no test application remains, and the preexisting tmp/ directory is untouched.
      2026-11-07 update: bounded default-example visible/maximize/minimize/restore/
      close checks now pass on all four backend variants in Debug/Release; see
      [PresentationLifecycle](../Integration/PresentationLifecycle.md). Those
      checks did not complete fine-grained lifetime regression or authorize pooling.
      Historical prerequisite: complete manual visible-output/resize/minimize checks
      recorded in [CrossComputerIntegration.md](../CrossComputerIntegration.md),
      then add regression coverage for fine-grained resource lifetimes (the bounded
      2026-11-29 milestone above now passes). This was the whole-resource pooling
      gate; passing it does not establish memory-alias ownership or capabilities.
- [x] Bounded storage-buffer memory-alias pair (2026-11-29).
      Authorized bounded implementation (2026-11-29): one pair of equal-size
      transient storage buffers in a single-use GPU graph. Prove every use of
      the predecessor happens before every successor use through actual explicit/
      inferred dependencies, not just topological positions; reject overlap,
      missing edges, CPU passes, transfer uses and pool combinations before
      allocation; reject exports/CPU operations before native access. Support Vulkan concurrent-sharing VMA alias buffers and
      D3D12 placed buffers in one heap; OpenGL and exclusive Vulkan buffers report
      unsupported explicitly. Keep backing allocations alive through every native
      resource's all-queue retirement, including partial creation/reset/shutdown.
      Insert activation/alias barriers before first use on graphics or a graph-
      ordered graphics preparation for compute. Aliased contents are undefined;
      CPU access/import and replay are rejected. No texture/view aliasing yet.
      Acceptance: real compute -> graphics -> compute -> graphics with different
      pixels archived before reuse, dependency/overlap/export negative probes,
      one native backing allocation with reported bytes below separate buffers,
      repeated reset/drop and bounded generation shutdown. Debug/Release builds,
      Vulkan shared/dedicated and D3D12 GPU checks, GL/exclusive rejection, original
      pool/unpooled/example regression matrices. Track untested variants honestly.
      Implemented: CreateAliasedStorageBuffer pairs with an uncompiled equal-size
      transient root; one pair per graph is enforced. AnalyzeAliasing computes
      transitive ancestry, proves every old-use/new-use ordering and registers
      activations before allocation. Native buffers share one VMA allocation or
      D3D12 buffer-only heap at offset zero; retirement destroys each buffer before
      dropping the shared backing owner. Graphics-preparation commands activate
      compute aliases through existing queue dependencies, without new frame idle.
      IsMemoryAliased identifies resources forbidden to import/CPU read/upload;
      successful or partial execution cannot be replayed. Contents are undefined
      on activation; declared writes must initialize every subsequently read byte.
      Verification: Debug/Release engine, FrameGraphTriangle and RenderPipeline
      builds pass. Premake discovers AliasChecks.h via existing globs
      (build/memory-aliasing-premake.log); no discovery rule change is needed.
      MemoryAliasing.py --epochs 20 passes Vulkan shared, Vulkan dedicated and
      D3D12 separately in both builds: 640 generations, 20 drains, per-generation
      A/B numeric GPU output and normal shutdown. OpenGL rejects before allocation;
      dedicated Vulkan exclusive-buffer controls also reject and exit normally
      in both builds. Evidence: build/memory-aliasing/final-{Debug,Release} and
      final-exclusive-{Debug,Release}. Initial/stress runs are earlier evidence.
      Final selected Vulkan families are 0/0/0 in normal mode and 0/2/5 in
      dedicated mode in both builds (use the Selected queue families log, not
      preliminary candidate messages). The runner checks actual dedicated
      family selection and rejects missing/fallback coverage.
      VMA census rises by one for two aliases versus two for two ordinary buffers.
      Buffer backing is 16/32 bytes versus 32/64 bytes separately on Vulkan;
      D3D12 reports 65536 versus 131072 bytes. These are buffer allocation
      requirements, not total allocator block/driver residency or a speedup claim.
      Three compile/recompile/discard generations pass without submission; overlap,
      missing edges, same-pass, CPU/transfer, pool, size, export, upload/read and
      replay negatives pass. At each drain one retained sibling keeps exactly one
      extra VMA allocation after its partner expires; releasing it returns to
      baseline 11, with expired weak owners and zero submission/retirement backlog.
      Peak snapshot VMA allocations are 116 in both Vulkan variants/builds;
      Debug pending/retired peaks are VK 4/9, dedicated 5/11, D3D12 9/3;
      Release peaks are VK 5/10, dedicated 7/20, D3D12 10/3. Native diagnostics
      are clean except named intentional cycles/known GL performance notices.
      Pool and unpooled 96-generation, default triangle and pipeline-asset
      120-frame four-backend matrices pass in both builds (pool-*, unpooled-*,
      default-*, pipeline-*). Project backend/VSync configuration is preserved.
      Limits: only one equal-size storage pair and whole-buffer ShaderWrite
      graphics/compute accesses per graph. GL/exclusive sharing, transfers,
      pooling, imports, CPU operations and replay explicitly reject. No texture/
      attachment/view aliases, multiple pairs, cross-graph retention of contents,
      allocator defragmentation, indefinite driver-memory claim or arbitrary
      external-native use. Partial native creation/retirement was source-reviewed;
      forced OOM/device-loss injection was not run. D3D12 has no total-allocation
      census. New device virtuals/capability/resource/graph layout require client
      rebuilds. The whole-resource pool itself remains unchanged.
      Final shutdown follow-up: add an explicit five-generation early-exit
      control before any diagnostic drain. Report incomplete GPU verification,
      then close normally with alias owners still retained by recording slots;
      check native diagnostics and runtime owner release in Debug/Release.
      Completed: MemoryAliasing.py --early passes on all three supported variants
      in both builds, plus explicit GL rejection (build/memory-aliasing/early-*).
      Five generation rows, zero drained epochs, honest incomplete marker, normal
      exit and runtime recorded-owner release are required; no native diagnostics.
      Example target sizes alternate 4/8 and buffer sizes 16/32, covering replacement;
      manual window/DPI stress is not claimed by this alias-specific workload.
      Final runner audit: actual dedicated families are enforced, fresh logs
      prevent stale evidence, and normal 96-generation matrices pass again in
      Debug/Release after the early-control addition (runner-final-*). Changed
      document links, Python syntax, new-file whitespace and git diff --check
      pass; unstaged review was requested. No owned build/test remains active;
      preexisting tmp/ is preserved. Work is not committed or pushed in this step.
- [x] Bounded RGBA8 render-target alias pair (2026-11-29).
      Scope: one same-extent, single-sample RGBA8 color pair per single-use
      graph, no depth/subpasses/pool/export. Every use of A must precede every
      use of B by dependency ancestry; first use of each must clear on graphics.
      Vulkan and D3D12 share native backing with completion-safe framebuffer,
      view and allocation retirement; OpenGL and unsupported sharing modes
      reject explicitly. Retained attachment views preserve ownership, not data.
      Acceptance: Debug/Release build, numeric GPU A/B archive checks, allocation
      evidence, discard/recompile/reset and retained-view retirement checks,
      unsupported and unsafe-declaration controls, existing buffer regressions.
      Implemented: CreateAliasedRenderTarget, separate target capability/device
      factory, graphics activation, immutable CLEAR/STORE operations, import/
      CPU upload/resize/replay guards and retained framebuffer-backed views.
      Verification: engine + FrameGraphTriangle + RenderPipeline Debug/Release
      builds pass. Vulkan normal/dedicated and D3D12 each pass 640 generations/
      20 drains per build with all-pixel A/B archives and B's undrawn half clear.
      GL and exclusive Vulkan image modes reject before allocation in both builds.
      One unsubmitted compile/recompile/Reset control, unsafe ancestry/same-pass/
      CPU/pool and LOAD/format/extent/MSAA/depth/subpass controls pass. Five-frame
      early shutdown controls pass, honestly reporting incomplete pixel checks.
      VMA census: one allocation for the pair versus two ordinary targets; held
      attachment view preserves baseline+1 after sibling expiry, final release
      restores baseline 11. Backing 512 vs 1024 bytes Vulkan; 64 vs 128 KiB D3D12
      (requirements, not driver-total memory). Buffer/pool/unpooled regressions
      pass 96 generations/3 drains per backend/build; default and pipeline asset
      matrices pass 120 frames per backend/build. Evidence: build/target-aliasing/
      {final,early,exclusive,buffer,pool,unpooled,default,pipeline}-{Debug,Release}.
      Corrections during verification: D3D12 device ComPtr type, normalized
      one-mip/layer ranges; discard-feature validation finding is tracked in
      ShaderGraph.md and avoided by geometry coverage in this fixture.
      Limitations: no arbitrary format/depth/MSAA/mip/array aliases, multiple
      groups, alias pooling, cross-graph exports, replay, native external access,
      OOM/device-loss injection or total VRAM/performance certification. This
      bounded workload verifies drawing/clear/copy, not an alias sampling shader.
      Final cleanup removed duplicate initialization/resize guards; Debug/Release
      rebuilds and fresh 96-generation target matrices pass (runner-final-*).
      Diff/link/content checks pass; unstaged review refreshed. No commit/push
      is included. Existing backend configuration and preexisting tmp/ preserved.
- [ ] Generalize memory aliasing beyond the bounded storage pair.
      Remaining work: broader texture formats/subresources/depth/MSAA and view
      initialization semantics, multiple groups, alias allocation pooling and any cross-graph
      ownership/export policy. Require separate lifetime/dependency evidence and
      backend capability reporting before each extension; none is implemented by
      the storage-pair milestone or authorized merely by tracking it here.
- [x] Expose pass builders to renderer features so off-screen work is declared
      instead of hidden in `Layer::OnRender`.
      GPU builders own offscreen attachment recording and submission. The example
      uses the graphics/compute builders, with numeric GPU result verification
      in Debug on all three backends; Release results are recorded above.

Acceptance: a graphics -> compute -> graphics chain can run without any
backend-specific barrier code in a layer or renderer feature.

- [x] Vulkan cross-submission storage-buffer color-coherence repair (2026-11-07).
      A real Release dedicated-queue frame contains both red=242 and red=38.
      Submission-generation signals/waits now cover material storage-buffer
      bindings and presentation without CPU waits; verification and bounded
      retirement/memory acceptance are owned by
      [PresentationLifecycle](../Integration/PresentationLifecycle.md).
      Debug/Release builds, 16 archive/readback cells, 20 Release dedicated
      repetitions, four injected-split negatives and dedicated 6000-frame
      Debug/Release runs pass. No new CPU waits; bounded memory and native
      validation evidence are recorded in the owning entry. User-visible
      confirmation, storage images, native external users and CPU mutations
      remain separate.
