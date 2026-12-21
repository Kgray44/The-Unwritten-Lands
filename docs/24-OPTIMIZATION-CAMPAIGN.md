# The Living Horizon · performance engineering campaign
Owner-directed expansion, 2026-12-16. This is an approved development direction, not a claim that the proposed features exist. Read [performance policy](14-PERFORMANCE.md), [technical architecture](25-PERFORMANCE-ARCHITECTURE.md), [qualification and observatory](26-PERFORMANCE-QUALIFICATION.md), [resource rules](17-RESOURCE-COORDINATION.md), [integration](23-INTEGRATION.md) and AGENTS.md.

> **Living Horizon.** Profile [the four Wildwood comparisons](80-FOREST-QUALIFICATION.md) with Fidelity on the same revision. Find the lowest-cost way to keep the ceiling connected, the ground legible and moving silhouettes stable. Measure vendor options separately from the ordinary path.

## Mission
Build an increasingly beautiful, responsive and scalable natural world. Optimize representation, work scheduling, memory residency and rendering without gratuitously degrading the world. Preserve native Unreal authoring, deterministic recipes and prior waymarks, authoritative collision, local perspectives, environmental continuity and the playable release cadence. The owner authorizes one additional persistent Optimization Campaign chat, alongside Core, Embodiment and Wayfinder. This does not replace Core's per-slice Optimization or Fidelity refinement roles. Core alone integrates into main, owns shared interfaces and publishes packages.

## Initial evidence and priority
Audit anchor 2dcded723766a0c18f6390d970828559114238b1 (030); documentation base 3ff8de637daa0b5d6be405aeb8d6c67054eacf55. Read current main and STATUS before action; do not reset active work to these historical revisions.

* Earlier Balanced editor solo traces at 013–021 showed GPU medians 4.43–6.11 ms, mostly capped at 60 Hz. Actual internal resolution and power state often unverified. Not evidence of native-output maximum FPS or current steady-state cost.
* Local two-world PIE GPU p95 grew from 11.815 ms (023) to 18.94 ms (025), after combined world changes; 026 distance trial 18.29 ms and 029 frame p95 20.34 ms. Different routes/settings/geometry, single runs. Neither proof of isolated foliage cost nor a forecast of separate-device co-op.
* 2,191 original firs, 7,992 in one v2 island, 7,381 firs and 3,128 rocks in measured v3. VSM marking overflow reproduced at directional bias -1.5 and -.5; bias 0 passed a short stress then overflow returned. Nanite fir is now integrated; 030 packaged smoke subsequently passed without prior material fallback. Long ordinary clearing shadow soak remains open. Do not suppress warnings.
* 030 review overlapped an owner launch and reported video memory exhaustion; excluded from acceptance. An owner game alone has not been shown to exhaust VRAM. 029 photo produced a handled text-layout error and a 642 ms stall; UI integration is already pursuing it. 031 isolated editor-game menu and field samples at requested 2048×1280 Epic averaged roughly 66–77 FPS in short windows; not packaged or input-latency evidence. Inspect current fixes before duplicating.
* Terrain grid 257², 131,072 base triangles, synchronous collision; early world generation/visit measurements roughly 176–243 ms. Grass now uses 12 m camera-local HISM tiles, bounded additions and a shared MID. Earlier full-island grass placement/registration rose 36.81→102.89 ms as patch count rose 33,961→73,535. Rain CPU mean .547→.440 ms on 024/025 routes. Earlier SingleLayerWater scopes ~.14–.16 ms exclude related costs. Early cloud resolution trial saved .35 ms total median with a quality tradeoff. These are historical diagnostics, not promises.
* E01 event-driven native movement and Wayfinder sampled instruments are healthy starting designs; capped single-run character comparisons do not prove a speedup.

Priority: (1) resource admission and shadow stability, (2) controlled native-output baseline and telemetry, (3) high-value forest/streaming improvements, then measured subsystem work. Do not hold Core's next world slice for this campaign.

## Mission series and ownership
Start O00, O01 and O06 immediately with lightweight work in parallel; O10 establishes benchmark contracts concurrently. Dispatch independent subagents for investigations and scoped source where available. Verify actual capacity rather than promising concurrency. Then schedule the other missions based on evidence and Core's shared-file grants. IDs are stable, not a required serial execution order.

| ID / name | Deliverable | Initial priority | Interfaces / ownership |
|---|---|---|---|
| O00 Performance Observatory | Reusable telemetry, trace attribution, local exports, budget-aware overlay API | Critical | New Source/UnwrittenLands/Performance, Tools/Performance, tests; Wayfinder owns menu and presentation |
| O01 Canopy | VSM/Nanite qualification; foliage representation and motion experiments | Critical | Isolated experimental assets and tools; Core owns production firs, map, Island/Meadow |
| O02 Living Horizon | Spatial chunk scheduling, pure async preparation, collision-ready activation and pooling | High | New isolated streaming module/prototype; Core owns world recipes, Island, collision, saves |
| O03 Atmosphere | Lumen/cloud/fog/sun/moon pass attribution, cache stability and light transitions | High | Isolated experiments; Core/Fidelity own production settings and assets |
| O04 Ocean | Multi-resolution visual ocean, shoreline/material cost and shared physical query preservation | High | Isolated prototype; Core owns water query contract and existing shaders/maps |
| O05 Environmental Motion | Shared environmental snapshot and CPU/GPU particle comparison | High | Experimental Niagara/assets if supported; Core owns weather authority and existing rain/spray |
| O06 Resource Governor | Safe GPU/CPU/memory/disk admission and cooperative yielding | Critical | Read existing lease/launcher/worker; propose focused changes to Core, never replace lock namespace |
| O07 Character & Interface | Animation, local UI and instrument cost; resolve actual bottlenecks | Medium | Embodiment/Wayfinder own their roots; supply evidence and request targeted grants |
| O08 Adaptive Fidelity | Optional context-sensitive quality, render scale, supported upscalers, stable controls | High | New performance policy code; Core/Wayfinder own settings and graphics application |
| O09 Seamless Arrival | PSO/shader readiness, loading and streaming hitch attribution | High | Core owns build, admission and packaged integration |
| O10 Qualification | Reproducible benchmark suite, regression ledger, packaged and soak evidence | Continuous | New Tools/Performance, docs/returns/Optimization, local raw traces |
| O11 The Living Lens | Perception-driven world realization, visibility, prediction, simulation LOD and local/authority relevance | High, parallel | New Perception roots; integrate O02/O08/O00/O06/O10, Core owns production |

The Optimization lead may initially write only new performance roots and its own returns; claim subpaths in its register before delegation. Use one focused branch/PR per mission or logical return, e.g. codex/optimization-o00. No independent publication, main edits, uncontrolled binary asset changes or parallel full asset clones. Shared edits are proposed as patches for Core or explicitly granted by Core, time-bounded and rebased against the actual head. Do not duplicate O00/O10 tools; establish schema/ownership once. Keep branch-only tests opt-in, no altered default gameplay until integration. Wayfinder receives the typed telemetry API and owns Settings → Developer → Performance. Fidelity reviews appearance and motion at equivalent camera/scene settings.

## O11 expansion
The owner authorizes [The Living Lens](27-LIVING-LENS.md) as an additional major mission in this same campaign. Read the [full culling strategy catalog](28-VISIBILITY-AND-REALIZATION.md) and [O11.0–O11.11 delivery and P01–P16 qualification](29-LIVING-LENS-QUALIFICATION.md). Start audit, state model, conservative relevance and qualification in parallel while continuing existing missions. Preserve offscreen indirect effects, omnidirectional safety, one canonical world and independent visual demand. No duplicate streaming/adaptive system or new packaging authority.

## Incremental acceptance
O00: capture a controlled baseline, identify actual unavailable counters, validate math and telemetry overhead; export redacted summary. O01: repeat the ordinary clearing and affected seeds in short and long stress, check warnings and fallback in cooked game, compare equivalent visual density and movement; no invented shadow fix. O06: demonstrate lease admission/yield under simulated contention and verify current owner-play behavior without terminating a player or human editor. O02: deterministic chunk and seam checks, stale-job cancellation, bounded queue, no unsafe collision activation, legacy visit compatibility, matched generation and worst-frame data. Other missions: isolate costs, report fidelity/latency/memory tradeoffs and demonstrate rollback. O10: validate schema and capture coverage, run baseline/candidate pairs under resource policy; distinguish partial qualification from completed gate.

## Delivery
Keep docs/returns/Optimization/README.md as the campaign register and individual Oxx records with base/candidate SHA, scope, actual test route, PASS/FAIL/NOT RUN/OWNER ACCEPTED LIMITATION, timings, uncertainty, resource receipts (local), dependencies, Core integration changes and rollback. Report the next concrete implementation step; continue independent work when heavy windows unavailable. A measured regression is a reason to investigate or keep the candidate opt-in, not a reason to stall all development. An unmeasured feature remains unmeasured. Protect latest verified build and the four-slot limit.

## 2026-12-18 · Tangible playable progress

Shift priority toward cold-start/first-control and recurring frame tails in actual traversal, rapid turns/return, grass arrival, shoreline and Five Faces. Use 093 if reproducible; identify the actual measured bottleneck (PSO/shader, generation/registration, synchronous load, streaming, allocation/GC, CPU/GPU pressure). Continue O00–O11 independently, promote bounded same-quality wins via Core, and pair subsystem results with normal packaged route proof where possible. Research without measured gain remains research, not a player-level speedup. See [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · The First Expedition expansion (current scope)

Living Horizon campaign adds scalable new content consumers: richer terrain/geology/vegetation/water features, species and habitat, modular clothing, construction/interiors, engineering networks, instruments/portable lighting and craft. Coordinate O00–O11 demand, native metrics, quality/adaptive opt-in and readiness with the new owners, no new scheduler or independent package. Compare ordinary First Expedition slices plus sustained travel, multiple active/dormant systems and pair. See [guide 43](43-EXPANSION-INTEGRATION.md).

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Optimize measured issues, not speculative busywork. Instrument physically assembled machine networks, candidate discovery and flexible transmission representations on real routes; avoid duplicate full builds/unchanged benchmark loops. Keep existing role and safe promotion, park after the concrete result.

## 2026-12-18 · Project Verdant

Support [Verdant](46-VERDANT.md) and [51](51-VERDANT-QUALIFICATION.md) through existing O00–11, no new optimization chat. Profile near vegetation geometry/shadow/overdraw, tile/texture/geometry streaming, far silhouettes, actual frame-time distributions and persistent canonical state. Compare native virtualization vs practical LOD/instancing on supported configurations; avoid experimental defaults without admission. Preserve target quality and explicit tradeoffs. Park under guide 44 when no real increment.

## 2026-12-19 · The Living Wilderness

Profile entry and restored visits separately for the [living wilderness](59-VERDANT-II-QUALIFICATION.md). Measure progressive registration, delayed young growth, moving canopy shadows, local particle budgets and shared observer costs. Preserve collision, habitats and offscreen continuity. Fix the largest measured bottleneck on the same snapshot.

For the [forest comparison](59-VERDANT-II-QUALIFICATION.md#forest-comparison), rank the actual bottleneck per destination. Test geometry, overdraw, wind, shadow, scheduling and streaming separately before committing to higher counts. Compare horizontal screening and crown coverage at matched cost. Preserve open terrain and physical objects.
