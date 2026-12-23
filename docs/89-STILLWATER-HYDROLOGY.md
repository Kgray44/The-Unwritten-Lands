# 89 · Stillwater · Basins, outlets and shared water

[Charter](88-STILLWATER.md) · **Hydrology** · [Living shores](90-STILLWATER-SHORES.md) · [Engineering](91-STILLWATER-ENGINEERING.md) · [Stillwater 01](92-STILLWATER-01.md) · [Field tests](93-STILLWATER-QUALIFICATION.md) · [Launch](94-STILLWATER-LAUNCH.md)

**Proposed extension to [world generation](03-WORLD.md), [Terra](47-VERDANT-TERRA.md) and [Confluence](33-CONFLUENCE.md).** Reuse the admitted terrain and water implementation. A basin description is a proposal until Core commits it with its terrain revision.

## What needs to change

At [the design baseline](https://github.com/Kgray44/The-Unwritten-Lands/blob/1a1d65ed33427559b848bd113c85c28e4ea806f9/Source/UnwrittenLands/Hydrology/WaterQuery.h), a valid wet sample maps to Channel or Coast through IsCreek. Adding an enum entry alone leaves an inland lake on the coastal path. Audit the producer, every conversion, serialization, old saves, downstream switches, contact, renderer, instruments and hull queries. Recheck the actual base before editing.

Propose a shared **standing freshwater** kind with persistent body identity and optional descriptive tags. Pond, lake and tarn can share mechanics. Keep saltwater, channel, standing water, dry ground and unavailable data distinct. Preserve previous serialized meanings. A reservoir is a controlled store with provenance. A lake with no known current has an unknown velocity field unless the model explicitly supplies still conditions.

## Find a basin before drawing a shore

1. **Read the terrain.** Start with the signed descriptor, elevation datum, sample spacing, collision triangles, protected edits and actual drainage boundary. Load enough neighboring catchment to resolve the lowest escape. An unloaded tile edge is unknown. Mark ocean, known exits and unresolved edges separately.
2. **Find depressions.** On a scratch copy, flood inward from known drainage boundaries in increasing escape elevation. Propagate the larger of the incoming escape elevation and each traversed saddle. Keep the lowest attainable escape for each cell, its predecessor and any ties. Use stable integer coordinates to order equal keys. Respect the actual triangle connectivity so diagonal corners cannot create a leak.
3. **Recover connected basins.** Compare escape heights with the untouched bed. Track the components that join at each saddle. Preserve child bowls and downstream links. A filled analysis grid must never overwrite the underwater terrain. Trace each candidate spill path to its next body or a known boundary. Flag ambiguous edges for more context.
4. **Check the water source.** Estimate contributing area, inlet elevations, supply class, leakage and exposure. Distinguish persistent, intermittent and closed storage. A depression alone gives capacity. A dry climate may leave it empty. Reject sinks with no defensible water source. Preserve plausible dry depressions.
5. **Refine against final ground.** Resolve the controlling lip, inlet, island crest, cove neck and shallow shelves at collision resolution. Re-evaluate after erosion, channel cuts or authored edits. Reject leaks, floating lips, conflicting protected footprints and a path that has to flow uphill. Report height error and sampling limits.
6. **Select the stage.** For the first static demonstration, specify a supported mean surface and explicitly label the assumed supply and outlet state. At a free crest with zero head, show no invented overflow. An active outlet needs a compatible positive head and receiving reach. Use the shared network for any measured discharge.
7. **Cut the shoreline.** Clip the connected wetted triangles at stage. Retain dry holes, peninsulas, islands and distinct components. Weld at canonical edges, use consistent winding and give adjacent tiles identical boundary samples. Preserve underwater collision and a supported dry approach. Supply distance to shore, slope, material and exposure to [shore consumers](90-STILLWATER-SHORES.md).

If a candidate fails, record the failing condition and test the next one. If all fail, return the missing terrain condition to Terra and Odyssey. Avoid fixed seed coordinates, visual dams, buried ocean sheets or automatic lowering of the entire valley.

## Data across the boundary

| Record | Minimum information | Lifetime |
|---|---|---|
| Basin identity | World ID, generator and terrain revision, stable basin and network IDs, parent and neighbor links, provenance | Authoritative descriptor. Independent of load order and visible mesh indices. |
| Bed and stage | Datum, bed source, stage limits, area and volume curves, connected shoreline rings, dry holes, confidence and bounds | Rebuild derived geometry from the approved recipe. Version material changes. |
| Hydraulic link | Stable link and endpoint IDs, sign convention, crest, active range, capacity model, tailwater and unresolved dependencies | Owned by Core. Store each exchange once. |
| Runtime state | Volume, effective stage, last integrated server time, boundary forcing, state version and accepted transaction cursor | Persist dynamic state and replay protection together. A static demonstration declares its fixed stage. |
| Point sample | Body ID and kind, validity, bed, mean and instantaneous surface, depth, normal, time, supported currents and field availability | Sample on one clock and revision. Keep visual detail outside gameplay. |

Use metres, seconds, cubic metres and cubic metres per second. Convert Unreal centimetres once at the boundary. At a valid wet point depth equals instantaneous surface minus bed. Exposed land is dry. An unavailable bed, stale identity or missing time stays unavailable. Resolve an exact seam with a deterministic owner. A falling sheet may overlap a pool in XY. Use contact height and domain, or explicitly decline the ambiguous sample. Never count two buoyancy contributions.

## Storage and changing levels

For a connected water surface at elevation h, tabulate wet area A(h) and volume V(h) above the bed. Integrate positive depth over the clipped triangles. Between topology events, dV/dh = A(h). Include bottom, shelves, saddles and outlet controls as knots. Check monotonicity, interpolation error and inverse lookup by volume. Handle dry cells and zero area explicitly. When bowls merge or separate, account for the water in each connected component once.

Core advances one signed budget per interval. With positive inflow and positive loss magnitudes, the rates are

```text
dV/dt = sum(Qin) - sum(Qout) + A(h) * (P - E) + Qground + Qdevices
```

P and E are water depths per second on the wetted area. Qground and Qdevices are signed into the body. Catchment runoff excludes direct rain already counted on open water. A gate booked as an outlet cannot appear again in devices. Use accepted transfers, known boundary terms and bounded steps. Split at drying, overflow, gate changes and saddle crossings. Recompute head and wet area. Reject or reduce an infeasible transfer before committing. Retain excess in storage or route it to a real spill path. Never erase residual volume with a final clamp.

For a closed basin, solve supply and losses below the lowest escape. Reclassify on spill. For channels, separate travel time, backwater and locally modeled flow from mean lake stage. A distant gust can move the surface without creating net river discharge.

## Simulation, saves and cost

- Bake expensive catchment discovery once per eligible recipe or edit. Index basin extents and shoreline segments spatially. Query only intersecting bodies. Cache immutable data by world and revision.
- Update quiet storage at a bounded low rate or by event. Substep rapid changes according to the solver's stability and error checks. Keep offscreen links advancing. Cameras control cosmetic detail only.
- The server owns topology, clock, transfers, correction and persistence. On join, send the descriptor and a consistent state checkpoint before deltas. Reject stale updates and rebuild dependent caches on revision changes.
- Respect existing world versions. Preserve the old recipe on existing saves unless a validated migration is available. Generate a new world for incompatible topology. A missing candidate cannot mutate an established homestead.
- On tile unload retain hydraulic dependencies. On reload compare identity, level, shore and outlet before enabling contact. Test reverse streaming order, server restart and old saves in [qualification](93-STILLWATER-QUALIFICATION.md).
