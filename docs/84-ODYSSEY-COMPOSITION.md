# 84 · How to evaluate a landscape on foot

[Charter](83-ODYSSEY.md) · [Composition](84-ODYSSEY-COMPOSITION.md) · [First Valley](85-ODYSSEY-01-FIRST-VALLEY.md) · [Field tests](86-ODYSSEY-QUALIFICATION.md) · [Launch prompts](87-ODYSSEY-LAUNCH.md)

**Proposed implementation for Odyssey 01.** Reuse the existing [descriptor](03-WORLD.md), [signed inputs](58-VERDANT-II-INTEGRATION.md) and [terrain pipeline](76-PROCEDURAL-WILDERNESS.md#generation). Names below describe data, not required new classes. Keep the first evaluator read-only and useful against an unchanged world.

## 1. Freeze the geography

Take an immutable snapshot with world identity, seed, generator version, profile digest, extent, origin, units, terrain and water revisions, forest realization, occupancy and edits. Record bounds and the neighbor region needed for sight lines, runoff and passage. Unknown neighboring terrain is unknown visibility, never clear sky. Convert UE centimeters to meters once at the boundary. Keep a cancellation token bound to this snapshot.

Distinguish three things in every record.

| Record | Carries | Lifetime |
|---|---|---|
| Physical feature | Existing stable ID or reproducible source locator, footprint, crest or bank, supports, upstream and downstream links | Owned by existing world systems |
| Evaluation | Source digest, rule version, observation point, direction, visible fraction, path cost, validity and rejection reason | Rebuildable, bounded, developer-facing |
| Player discovery | Confirmed encounter, player choice of name, photo or edit and permissions | Owned by existing save and discovery systems |

Invalidate dependent observations after an edit. Reject stale asynchronous results before publication. A camera, graphics preset or client never chooses a different physical world. A proposed new-world choice must use canonical, versioned inputs and stable tie-breaking across machines. Verify by changing traversal order and replaying with a cold cache.

## 2. Find places and walking connections

1. Extract ridge saddles, distinctive peak pairs, spurs, ravines, river bends, outlets, benches and shore breaks from accepted terrain and water. Group adjacent samples belonging to one feature. A peak needs enough apparent separation from its neighbors to be recognizable.
2. Build a sparse graph of plausible standing areas and crossings. Evaluate in both directions using the actual pawn's grade, step, clearance, footing and water rules. Keep directional edges where descent is possible but ascent fails. Validate shortlisted edges with the final capsule, branches, rocks, camera and support surfaces.
3. Retain alternative paths with meaningful divergence. Compute length from the traveled path, excluding repeated segments and backtracking for the outward distance. Distinguish branches that rejoin from true second approaches.
4. Link the same landmark to two separated viewing areas. Record azimuth, elevation, silhouette and occlusion. Check a plausible lookalike from a third bearing. A geographic ID match alone does not show that humans can recognize it.

## 3. Measure a reveal

For a first experiment, sample every 10 m of path, then every 2 m near a bend or sharp visibility change. Use a fixed forward cone following the path tangent and separate all-around observations. Use the actual eye transform and field of view for each camera. Check lateral offsets and ordinary head turns. Retain the unmodified path as a control.

| Signal | First measurable proxy | Trap to check |
|---|---|---|
| Enclosure | Upper-hemisphere sky fraction and near occluder distances | Sky through a narrow chimney can coexist with a fully blocked horizon. |
| Openness O | Fraction of valid, equally weighted forward directions clear to a fixed range, initially 80 m | Reject incomplete coverage. Use identical directions and distance in the pair. |
| Landmark L | Visible target samples divided by eligible samples on the same physical feature | One bright pixel or a billboard should not count as recognition. |
| Depth D | Spread of first-hit distances with a fixed far cap | A single pinhole through leaves can distort a maximum. Compare percentiles. |
| Composition C | Readable near frame, separation of middle and far silhouettes, unobstructed subject | Review pictures in motion. A centered subject is optional. |
| Anticipation A | Along-path separation of first sustained audible cue and first clear view, verified at the listener | A playing emitter behind an inaudible mix is insufficient. Confirm the cue leads to the same source. |

Use a short median window on either side of the candidate bend. For comparable coverage, ΔO = median(O after) − median(O before). A transition from 0.14 to 0.87 gives +0.73. Compare with a permanently open ridge, a dense hollow and a one-frame gap. Require a walkable place from which the view lasts through several ordinary steps.

For ranking only, try **R = w₁ max(0, ΔO) + w₂ L + w₃ D + w₄ C + w₅ A**. Normalize features with fixed documented ranges and weights summing to one. Preserve raw inputs and missing values. Compare only within a declared cue family using the same measurements. A silent ridge can have its own profile. Do not normalize an absent mandatory waterfall cue away. Never use a high R to override invalid support, failed return, false water continuity or an unpleasant human review.

## 4. Choose the smallest intervention

- First find a naturally good approach in the current terrain. Test an alternate path or eligible ordinary start before changing geography.
- If every route fails, retain the first blocking coordinate, source IDs and cause. Propose one bounded change to the responsible owner, such as preserving a dry shelf at a resistant layer or recognizing a genuine windthrow opening.
- For new recipes only, re-run the affected drainage, support, forest, collision and access checks including neighbors. Compare the old and new walk from the same points. Reject harm elsewhere. Do not cut a camera-shaped trench or place false terrain behind the horizon.
- Cap candidate count and refinement attempts per region. Use fixed work units and stable ordering for selection. Time limits may defer work but cannot decide which geography wins. If the budget is exhausted, retain valid ordinary geography and record what remains unknown.

## 5. Read a place as a builder

Find contiguous footprints and measure their usable dimensions, slope distribution, relief, soil or rock support, flood exposure, access with materials, nearby timber, shelter, sun, water and view. Test a finite footprint plus an access path. A single level point cannot carry a workshop. State the assumed footprint and flood model. If high-water data is unavailable, leave flood safety unknown.

Preserve competing options. A sheltered bench can be dry but remote, a mill site close to head but cramped, a shore site easy to reach but exposed. Collapse duplicate parcels. Keep alternatives where improving one property costs another. No universal winning score or visible building-zone overlay.

For water power, identify a connected intake, conveyance route, wheel or turbine site and return below it. Use the same water datum. Net head is the upstream to downstream surface drop less conveyance losses. Available flow excludes reserved, bypassed and already allocated flow. Never spend the same diverted flow twice. Rejoin downstream accounting at the actual return.

**Illustrative calculation.** At 0.35 m³/s available flow, 6 m net head, 1,000 kg/m³ density and 0.65 combined conversion efficiency, P = ρgQHη ≈ 13.39 kW. Halving available flow halves the estimate at fixed head and efficiency. Zero available flow or nonpositive head gives zero extractable power. Unknown flow gives an unknown result. This is a site estimate. Only an installed, measured machine can establish delivered power.

Trace a possible lake outlet downstream to the modeled boundary. Mark rapids, falls, clearance, depth and missing reaches. Never infer an ocean passage or a safe dock from hydrological connectivity alone.

## Ownership and cost

Odyssey supplies candidate evaluations, evidence and bounded proposals. Terra and Core's water owner retain terrain and flow. Relics, Arbor, Ecoregions, Biosphere and Living Landscape retain supports, crowns, populations and scenic continuity. Radiance, Zephyr and audio retain presentation. Ingenuity, Tether, watercraft and Wayfinder retain their interactions. Core alone admits shared changes and new-world selection.

Use coarse data first, refine the few best candidates and release temporary buffers. Avoid per-frame regional scans, synchronous GPU readbacks, new global schedulers and blocking loads. Report candidates examined, rays, sweeps, wall time, peak scratch memory, cache size, cancellation cost and the effect on ordinary traversal. Follow [performance qualification](26-PERFORMANCE-QUALIFICATION.md).
