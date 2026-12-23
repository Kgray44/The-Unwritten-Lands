# Performance and optimization

> **Forest cost.** Compare [conventional and ray-traced arms](77-RADIANCE-III.md#hardware-ray-tracing-trial) at the same measured resolution and real cadence. Attribute canopy overdraw, wind, shadow cache invalidation, volume and acceleration structure work. Preserve closure on the cheaper path under [80](80-FOREST-QUALIFICATION.md).

## Radiance · cost of a clearer frame

Use [guide 74](74-RADIANCE-QUALIFICATION.md) with existing targets. Record actual primary, secondary and output sizes alongside AA history and effective display mode. Compare deformation uploads, velocity, temporal reconstruction, cloud shadows, fog, particle overdraw, material and output costs independently. Repeat with capture disabled for timing. Reuse O03 findings and check two-view pressure. Document any reduced-cost alternative and its visible tradeoff. Preserve the ordinary frame budget.

## Confluence · water qualification

See [the water contracts](33-CONFLUENCE.md) and [evidence](STATUS.md). Compare the same revision, native resolution, preset, power, warmup, weather, view, trajectory and load. Separate dry ford, rain, tidal outlet, moving legs, foreground photography and startup. Do not mix audit logging and screenshots into timing. Record raw, steady, excluded frames with reasons, p50/p95/p99, maximum and threshold counts. Distinguish package from PIE.

For the current stationary pilot use CreekReview with -FleckCost and repeat with -MeasureOutlet. Use Tools/Confluence/FoamCost.py on each CSV. Investigate foam CPU above 0.21 ms p95 or 0.42 ms p99 on this route, rounded from the slower of the two 078 samples. These are provisional investigation thresholds. Source refresh, actual render submission and GPU work need separate budgets. StreamFoamSubmit is game-thread mesh work. Repeated face counts estimate opportunity only.

Living Horizon owns trace attribution and admission. Separate generation, hydraulic steps, active tiles and cells, query times/counts, verified hits, boundary exchange, mesh generation, upload, draw, water GPU, reflections/refraction, rain, spray, particle counts and allocations. Measure RAM/VRAM, per-peer bytes, migration and first-visible latency, plus long-session drift. Publish unavailable fields as missing. Keep stock conservative coverage until matched temporal, quality, multiplayer and resource checks pass.

[Delivery evidence](08-DELIVERY.md) · [Resource coordination](17-RESOURCE-COORDINATION.md) · [Visual review](13-VISUAL-FIDELITY.md)

The primary question is whether a player can turn, sprint and cross a region boundary smoothly while the scene keeps its intended appearance. Optimize from the first playable slice. Use editor and standalone development runs as available. A completed package is never required to begin a comparison.

## Dedicated campaign
The owner has authorized [The Living Horizon optimization campaign](24-OPTIMIZATION-CAMPAIGN.md), including [technical architecture](25-PERFORMANCE-ARCHITECTURE.md) and [benchmark/observatory qualification](26-PERFORMANCE-QUALIFICATION.md). These extend, not replace, the continuous slice-level optimization review. Core owns integration and packaging. Prioritize shadow stability, resource coordination and a controlled baseline. All numeric goals are planning targets, not measured claims.

The [Living Lens O11](27-LIVING-LENS.md) adds perception-driven realization, [visibility and culling strategies](28-VISIBILITY-AND-REALIZATION.md) and [P01–P16 qualification](29-LIVING-LENS-QUALIFICATION.md). Measure incremental cost beyond native culling; preserve physical state, indirect perceptual effects and continuous fallback coverage. Treat theoretical gains as hypotheses.

## Proposed targets

These are planning targets for the development laptop. Actual results remain unknown until measured. Start with Balanced at 2560 × 1600 output and record the actual internal rendering resolution. Record lower-resolution runs separately.

| Preset | Target rendered FPS | Approximate frame budget | Quality priority |
|---|---:|---:|---|
| Performance | 120 | 8.33 ms | Responsiveness and readable silhouettes |
| Balanced | 60–90 (aim 90; ordinary 60 goal) | 16.67–11.11 ms | Full coastal experience with stable traversal |
| High | 60 | 16.67 ms | More near detail, lighting and water quality |
| Cinematic | 30–60 | 33.33–16.67 ms | Extended distance and atmospheric detail |
| Photography | Uncapped by policy | Report actual cost | Still composition and capture |

Each budget covers the whole frame. CPU and GPU work can overlap. Compare frame, game thread, render thread and GPU timings individually. Report generated display frames separately. Use rendered frame times for targets. A fast average alone cannot establish smoothness.

## Cost of the Lantern Hollow standard

Use [the same walk](135-LANTERN-HOLLOW.md#acceptance-on-the-same-walk) with and without the candidate art. Break down first-load costs, visible instances, wind deformation, masked overdraw, shadow pressure, peak memory and frame-time tails. Match delivered image quality and disclose each reduced representation. Protect near-field contact and physical continuity across presets.

## Repeatable comparison

1. Identify baseline and candidate SHAs, assets, engine/build configuration and run mode. Pin map, synthetic seed, generation version, player path, camera, time, weather, input, resolution, render scale, upscaler, dynamic resolution, frame generation, VSync and caps. Record hardware, driver, power mode and other workloads. Change one suspected cause at a time.
2. Measure cold boot, generation, collision readiness and first control separately. For steady-state tests, let shaders finish and run one warm-up traversal. Do not clear shared caches just to manufacture a cold test.
3. Start with a 60-second loop. Spend 15 seconds under trees, 15 sprinting toward a ridge, 15 panning across the animated coast and 15 returning across a terrain or foliage boundary. Log the actual path. Add a gust or storm variant when supported.
4. Aim for three matched runs per revision, alternating order. Record sample counts and variation. Shorter preliminary traces are useful if labeled. Exclude interference from cook, shader compilation, thermal throttling or a second renderer by rescheduling or marking the sample contaminated. Continue other work.
5. Use available Unreal tools such as `stat unit`, `stat gpu`, GPU profiling and Unreal Insights. Record trace overhead, missing counters and collection method. Compare like modes. Recheck an already available playable package separately when helpful.
6. Compare equivalent visual settings with the [moving camera review](13-VISUAL-FIDELITY.md). Run the same route again on the integrated revision. Keep results inconclusive when improvement is inside run-to-run noise.

## What belongs in a report

| Measure | How to interpret it |
|---|---|
| Mean FPS, median, p95 and p99 frame time | Use total rendered frames divided by elapsed seconds for mean FPS. Report percentiles in ms. Inspect the actual slow frames. |
| 1% low and hitches | Use 1000 divided by the mean duration in ms of the slowest 1% of frames, rounding count up. Count frames above 33.3 and 50 ms separately. State alternate tool definitions. |
| Game, render and GPU time | Attribute the critical work to named scopes or passes. Compare the same event before and after. |
| RAM, VRAM and allocations | Record peaks and steady state, repeated generation and return-to-menu behavior. Flag sustained growth. |
| Draw calls, triangles, overdraw and shader cost | Explain their relationship to the measured bottleneck. Avoid optimizing counts in isolation. |
| Loading and streaming | Time boot to control, world generation, collision cooking, chunk arrival and worst traversal stall. |
| Network when available | Record player count, traffic, update rate and movement correction behavior. Separate solo, PIE and LAN results. |

## Diagnose before changing settings

| Symptom | First experiment | Preserve |
|---|---|---|
| Sprint stalls at region edge | Bound mesh uploads and collision work per frame, move pure sampling off the game thread | Spawn safety, seams and deterministic geometry |
| Forest GPU cost rises sharply | Inspect masked overdraw, shadow updates, culling, instancing and distant wind detail | Canopy silhouette, near density, stable motion |
| Ocean dominates GPU | Separate reflection, displacement and shading costs, test distance-scaled detail | Horizon, phase continuity and gameplay queries |
| CPU cost grows with every tree | Replace redundant ticks with shared parameters or spatial batches | Local variation and gust timing |
| Memory rises every reload | Trace retained assets, queued tasks and render targets through teardown | Reload, authored overrides and save integrity |

Return the hypothesis, change, paired measurements, absolute ms saved, relative change, variability, known tradeoffs and rollback. For time costs, percent saved equals 100 × (baseline − candidate) / baseline for positive baselines. Use **unmeasured** when telemetry is absent. A lower preset or lower internal resolution is a separate quality option. Do not present it as a same-quality speedup. Flag repeatable regressions and preserve a working alternative while Core continues the next slice.

## 2026-12-18 · Tangible playable progress

The primary owner outcome is fewer felt stalls and smoother responsiveness, alongside higher fidelity. Establish matched 093/current reproducible comparisons; include cold/warm first safe input, rapid turn/return, sprint through vegetation, creek/coast, repeated travel and Five Faces. Measure native 2560×1600 and normal presets separately as feasible, uncapped/high-refresh as well as any capped run. Report tails, worst intervals and threshold counts with sample counts and exclusion reasons; keep startup separately visible. Do not equate cumulative subsystem work with whole-game frame time/FPS; pair quantitative results with ordinary gameplay readiness evidence. See [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · The First Expedition expansion (current scope)

Extend clean matched baselines to dense new biomes, wildlife populations/gaits, modular clothing/preview, construction/interior lighting, connected physical devices/networks, vessel/occupant physics and multiple players plus offscreen continuity. Distinguish actual end-to-end frame pacing from synthetic fixture, subsystem timings and estimated cost. Track budgets, tail and sustained memory, resource admission; prioritize meaningful optimized play not visual reductions. See [guide 43](43-EXPANSION-INTEGRATION.md).

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Measure candidate search and network rebuild, graph solve/cost at realistic scale, frame tails, memory, visual interpolation and offscreen/multiplayer truth. No individual heavy Actor/tick requirement or per-tooth/link full physics by default. Preserve stored fluid/energy, topology and actual constraints. Distinguish model-usage conservation from runtime game performance.

## 2026-12-18 · Project Verdant (current owner priority)

[Verdant qualification](51-VERDANT-QUALIFICATION.md) adds matched mountain/forest/river/meadow/ground-detail routes, visual evaluation and CPU/GPU tail timing, streaming and asset/shader costs. Target 16.67 ms/60 Hz and explore 8.33 ms/120 Hz subject to actual hardware/preset and measured budgets, not promises. Continue existing O00–O11 and no duplicate optimizer; canonical geometry and interaction independent of local quality.
