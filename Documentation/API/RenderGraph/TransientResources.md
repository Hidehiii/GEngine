## Transient resources

Frame-local working resources can be declared without creating a backend object
in feature code. The graph creates them when it compiles; `Reset()` releases its
owners while command recordings and external references may keep them alive:

```cpp
const auto lighting = graph.CreateTransientTexture2D(
    "Lighting",
    { viewportWidth, viewportHeight, 1, 1, RENDER_IMAGE_2D_FORMAT_RGBA8_UNORM });

graph.Write(uploadPass, lighting, RenderGraph::ResourceState::CopyDestination);
graph.Read(postProcess, lighting, RenderGraph::ResourceState::ShaderRead);

// Inside a pass callback after compilation:
auto texture = graph.GetTexture2D(lighting);
```

This texture path supports sampling and copies, not attachment rendering.
`Texture2DDesc` declares `MipLevelCount` and `ArrayLayerCount`; a 2D texture
currently requires one array layer. `Texture2DArrayDesc` declares its layer
count (with one mip level until backend support is expanded), and
`StorageImage2DDesc` declares its subresource counts (currently one mip and
one layer). Those counts are the compile-time source for resolving `All`.
The upload pass must actually initialize the texture contents. Use an imported
framebuffer attachment for render-target work. Usage-aware transient attachment
creation remains open in
[RenderingArchitecture.md](../../../TODO/RenderingArchitecture.md).
Transient resources start Undefined; compilation rejects unsupported states,
read-only states declared as writes, and reads before a declared first write.
Validation happens before transient GPU allocation.

For unversioned resources, pass creation order defines conflicting access order.
`Read`/`Write` declarations may be added in any order; inferred edges are rebuilt
on every compile separately from explicit dependencies. Contradictory explicit
ordering is a dependency cycle. This is CPU scheduling, not GPU queue completion.

`CreateTransientStorageBuffer` and `CreateTransientStorageImage` follow the
same pattern. Optional whole-resource reuse is available through a shared pool:

```cpp
auto pool = CreateRef<RenderGraphResourcePool>(device, 32, 64ull * 1024 * 1024);
RenderGraph graph;
graph.SetResourcePool(pool); // Before declarations; Reset keeps the selection.
```

Use `ExecuteGpu`; CPU callback execution rejects pooled graphs. Retained owners
and attachment views block reuse. Imports invalidate a pooled resource's future
reuse; call `InvalidateTransientReuse()` before direct out-of-graph mutation.
The device/context must outlive the pool and its leases on the render thread.
Imported resources remain the right choice for application-owned persistent
assets. See [pool contracts and diagnostics](Resources.md#lifetime-regression-and-diagnostics-2026-11-29).

After `Compile`, `GetResourceLifetime` reports each resource's first pass,
last pass, and final declared state. The graph uses these values as its stable
allocation-lifetime record, not a GPU completion token. Whole objects can be
reused after all leases and submitted work complete. One equal-size buffer alias
pair is also available through CreateAliasedStorageBuffer, with compile-time
dependency proof and single-use GPU execution; imports/CPU operations/pool
combinations reject. See [alias contracts](Resources.md#lifetime-regression-and-diagnostics-2026-11-29).
Texture and general aliasing remain in [RenderingArchitecture.md](../../../TODO/RenderingArchitecture.md).

Available states are:

| State | Typical usage |
| --- | --- |
| `RenderTarget` | Color attachment output. |
| `DepthWrite` | Depth/stencil attachment writing. |
| `ShaderRead` | Sampling or read-only shader access. |
| `ShaderWrite` | UAV/storage writes. |
| `CopySource`, `CopyDestination` | Transfer work. |
| `Present` | Swap-chain presentation. |

On D3D12, the renderer converts these states to `D3D12_RESOURCE_STATES` and records resource barriers before the pass callback. Other backends can use the same declarations for synchronization or ignore explicit barriers where their model differs.

## Bounded target memory aliases

`CreateAliasedRenderTarget` shares one native allocation between two equal-extent
RGBA8 CLEAR/STORE color targets. It requires a dependency path from every use of
the predecessor to every use of the successor. Both first uses are graphics
target passes. Views keep backing ownership alive, with no old-content guarantee.
The graph is single-use, cannot use the whole-resource pool, and cannot export
aliases by import. Reset/redeclare for another generation or size. See
[resources](Resources.md) for the full contract and current verification status.
