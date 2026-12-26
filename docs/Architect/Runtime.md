# Implementation and scale · What has to run while you walk

[Architect](README.md) · [Delivery phases](Roadmap.md) · [Field tests](Qualification.md) · **Design · NOT RUN**

**Technical proposals for native Unreal.** Compare candidate representations with measurements before choosing. Keep native maps, editable assets, Blueprints, materials, collision and editor workflows. No secondary engine or required external modeling tool.

## Geometry by job

| Representation to investigate | Use | Failure to measure |
| --- | --- | --- |
| Parametric profiles and procedural meshes | A wall with layered openings, swept trim, a roof or a stair | Self-intersections, thin slivers, unstable identifiers and UV drift |
| Sparse bricks with adaptive subdivision | Local sculpting, chipped edges, thick masonry and cavities | Memory after repeated cuts, boundary cracks and loss of small holes |
| Local constructive solid geometry | Precise recesses, intersecting roofs and joinery | Coincident faces, order sensitivity, invalid topology and cumulative error |
| Editable instances and native asset kits | Repeated windows, timbers, chairs and arches | Picking the correct element after batching, socket drift and hidden dependencies |
| Shared path and section parameters | Rails, fences, curved bridges and routed services | Kinks, flipped frames, overlapping endpoints and clearance loss |

A 100 × 100 × 30 m castle at a uniform 1 cm increment would occupy 300 billion cells, or 300 GB at just one byte each before metadata. An editing increment does not prescribe storage. Retain compact intent and local detail, with bounded caches and explicit error limits. Compare the same tower, covered bridge and window recess at several precisions. Measure build time, edit latency, memory, serialized bytes, material volume error, usable passage and surface quality.

## Edit and invalidate

- Work in stable local frames, document canonical units and convert to Unreal centimetres once at the boundary. Quantize only under an explicit versioned policy. Reject nonfinite inputs, degenerate profiles, excessive nesting and edits outside supported bounds.
- Index structure clusters by world and region. Keep stable identity through partition changes. A region owns each boundary, with adjacent readers agreeing on samples, cut order, tolerance, material and revision. A seam that cannot agree stays pending.
- Recompute changed geometry and dependent neighbors. Expand the invalidation region along support paths, connected rooms and services where the consequence reaches farther than the cut. A remote anchor cannot vanish because its draw cell unloaded.
- Schedule costly mesh work, collision preparation where supported and expensive analysis from immutable snapshots. Discard results when revisions change. Publish only through the appropriate engine thread and Core barrier. Retain the safe last state until collision, navigation and use agree. Never pause play to rebuild an entire village for a doorknob.
- Preserve one authoritative edit order. Avoid independently replaying floating-point cuts on peers as the only evidence of agreement. Compare tool version, boundary data, occupied volume, piece IDs and checksums. On divergence request the accepted region state.

## Near, far and returning

Instance repeated components. Merge static exterior geometry only when picking, materials, repair, shadows and identity remain recoverable. Use hierarchical detail, interior visibility, simplified distant collision and independent visual and simulation budgets. Preserve effects through windows and audible openings. Avoid view-dependent loss of support, light occlusion, weather cover or moving platforms.

Sleep inactive assemblies. Wake on relevant edits, load or condition changes, network events and player approach. Preserve elapsed effects through Continuum. Perform expensive frame analysis on demand or bounded change. A whole castle does not need every hinge integrated every frame. Prepare collision ahead of a fast glider, a boat or a returning player from any direction. A deferred operation leaves a usable prior state and gives a visible reason.

## Cost controls

Compare blank terrain, one cottage, a detailed interior, a multi-bay mill, a castle and a settlement on the same revision, hardware, profile, resolution and route. Include cold load, warm repeat, long editing, cancel storms, fast travel, unload and reentry. Record edit-to-ghost and confirm-to-use latency distributions, frame p50/p95/p99 and worst hitches, CPU thread and GPU times, peak and retained memory, geometry counts, queue depth, stale jobs, collision delay, save bytes and network traffic.

Set budgets with [performance owners](../14-PERFORMANCE.md) against measured controls before claiming success. Reduce distant detail or postpone optional analysis first. Preserve the selected joint, valid passage, responsive input and physical result. Record exact assets and fallback behavior without publishing restricted packs.
