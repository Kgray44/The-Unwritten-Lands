# Performance qualification and observatory
[Performance policy](14-PERFORMANCE.md) · [Campaign](24-OPTIMIZATION-CAMPAIGN.md) · [Architecture](25-PERFORMANCE-ARCHITECTURE.md). Extend existing FrameAudit.py, FaceAudit.py, VisitTiming.py, ShadowWalk.py, review scripts and tests; do not discard valid historical evidence. This document is the proposed O00/O10 implementation contract.

> **Forest extension.** Use [80](80-FOREST-QUALIFICATION.md#performance-and-release) to pair clean walking timings with a separate visual sequence. Log actual primary size, output, render path, position, cache state and view count. A stationary median cannot establish native moving cost.

## Benchmark matrix
Each route has versioned parameters and expected gameplay assertions. Prefer deterministic synthetic input, exact location/orientation, fixed world/version/time and weather timeline, equal asset/configuration. Include both native 2560×1600 output at 100% internal scale and a separately identified normal player preset. Record actual viewport/render size; no inference from system display metadata. Record uncapped rendered throughput with frame generation/dynamic resolution/VSync off where appropriate, and capped frame pacing separately. Offscreen, PIE, separate editor-game, packaged Development and Shipping are distinct modes. Never infer network or physical input behavior from offscreen synthetic tests.
 
| ID | Test | Primary measures |
|---|---|---|
| B01 | cold startup | process to first safe control, readiness phases, PSO misses |
| B02 | warm startup | same phases, cache state |
| B03 | dense forest traversal | GPU/CPU, VSM, foliage, fidelity |
| B04 | forest turn and shadow stress | page pressure, warnings, camera-cut stalls, multiple affected seeds |
| B05 | meadow sprint | tile adds/removals, pool, queue, hitches |
| B06 | coast traversal/wade | water and land, queries, safe return, foam/seams |
| B07 | tempest | wind, rain, spray, clouds, wetness |
| B08 | moonlit forest | two-light overlap, shadow/lighting transitions |
| B09 | sunrise/sunset | moving-light invalidation and temporal continuity |
| B10 | rapid view/camera switches | streaming and responsiveness |
| B11 | new island generation | pure math, collision, component submit, control readiness |
| B12 | repeated visit/new/menu | allocations, residency trend, cleanup, old waymarks |
| B13 | independent host/client | each process separately, traffic/corrections, clocks; local PIE stress separately |
| B14 | Wayfinder & Developer | alternating menu/field windows, opens, input/focus, shutter, UI cost |
| B15 | 30-minute sustained play | thermals, drift, VSM warning, VRAM, hitches; interruptible |
| B16 | photography | still quality, capture latency, restoration; excluded from ordinary timing |
 
Map existing Five Faces and crosswind/shore routes into fixtures and record actual scene/camera names (shore, meadow/clearing, dense forest, forest edge, exposed coast/crosswind as supported). Cover all five authored weather/lighting profiles as separate cases, not just the average. Test both perspectives, turn, sprint, walk, repeat arrival, water, day/night and rain. Use 60-second warm loops, three matched alternating runs per revision where feasible, longer soaks for stability. Never require all routes before the next world slice. Start O00 with B03/B04/B06/B07/B11 plus B14 if the shared UI owner agrees; O06 supplies safe admission.
 
## Perception-driven extension
O11 adds [P01–P16](29-LIVING-LENS-QUALIFICATION.md), including turn, ridge, occlusion, indirect effects, prediction misses, residency churn, dormant simulation and multiplayer union qualification. Retain B01–B16; use one O10 schema, no duplicate benchmark infrastructure. Measure incremental work relative to native culling, including decision and streaming costs. Never translate angular FOV into claimed FPS gain.

## Measurements and evidence contract
Version the result schema. Required metadata: benchmark ID/version, baseline/candidate SHA, asset manifest or digest, map/recipe/seed, engine build/config, hardware and driver, viewport/output and measured internal render size, all relevant settings, upscaler, frame-gen state, cap/VSync, trace method/overhead, run mode, scene phases, timestamp and duration, power/thermal and workload state, admission result. Strip usernames, absolute paths, commands/secrets and raw private logs from public commits.
 
Record median/p95/p99/max frame time and raw count; mean rendered FPS = frames / elapsed seconds; 1% low = 1000 / mean of slowest ceil(n/100) frame times in ms; count >33.3 and >50 ms and record worst event. Also report > target budget, per-segment distributions, warm-up/trim policy, generated/presented frames separately, CPU game/render/RHI and GPU time (overlap, never sum), pass costs and named scopes, RAM/VRAM peaks and budgets, shared memory, geometry/draw calls/overdraw, shader/PSO stalls, queue/streaming/collision/load timing, network corrections/traffic if available. Report counter coverage/sample counts and unavailable values explicitly; preserve valid zeros vs absent samples, reject invalid negatives/NaN, incomplete headers and timing captures with screenshots. Check trace/parser synthetic fixtures and actual UE version semantics. Record thermal drift and contamination rather than cherry-pick. Compare absolute ms delta, relative change with denominator, variability and fidelity. Treat inside-noise differences as inconclusive.
 
Frame budgets: 165 Hz 6.06 ms; 144 6.94; 120 8.33; 90 11.11; 60 16.67; 45 22.22; 30 33.33. Planning targets on development laptop: Performance 120, Balanced aim 90 with ordinary 60 goal, High 60, Cinematic 30–60, Photography uncapped by policy. Native-output results remain unverified until measured; report upscaled/FG separately. Propose per-subsystem budgets only after baseline; distinguish bottleneck from total work.
 
## Native observatory (O00 with Wayfinder)
Typed, optional lightweight collector in new performance root; separate instrumentation backend from presentation, avoid polling heavyweight tools each frame. Aggregate asynchronously where safe, use fixed-capacity ring buffers, event-triggered trace markers, bounded local exports. UI samples snapshots at a modest rate; benchmark with collector disabled vs enabled and overlay hidden vs shown. Display actual source, cadence and missing/unavailable counters. Keep instrumentation off or appropriately limited in Shipping; developer actions compiled out or explicitly authorized. Use existing F10 menu and clean view; no new undeclared keys.
 
| Panel | Metrics |
|---|---|
| Frame pacing | rendered/presented FPS, frame graph, p95/p99, 1% low, hitch event |
| CPU/GPU | game/render/RHI, GPU, named passes, critical path with uncertainty |
| Memory | RAM, commit, local GPU usage/budget, shared, texture/Nanite/VSM/RT where exposed |
| World | active/queued chunks or current tile counts, generation, collision readiness, submit/retire |
| Vegetation | visible or submitted counts labeled accurately, LOD/cluster/WPO where available |
| Shadows | VSM warnings, page/cache/invalidations/overlap diagnostics where supported |
| Ocean/environment | mesh detail, query counts, rain/spray, cloud/light scopes |
| Network | role, traffic, corrections, measured latency (not synthetic endpoint assumptions) |
| Hardware | temperature, power, clocks, utilization if supported, units and sensor identity |
 
Allow a local session capture, event timeline, worst-frame drilldown, per-scene comparison, export sanitized aggregates for Git and raw CSV/Insights only in bounded private Evidence. Proposed Settings → Developer → Performance: live graphs, overlay, capture start/stop, capture settings, compare/report, reset. Wayfinder owns integration and focus; no competing dashboard. No claimed per-subsystem attribution from unavailable GPU counters. Avoid hardware vendor dependencies unless validated and optional.
 
## Qualification gates
PASS means actual relevant assertion and evidence. FAIL means observed failure. NOT RUN means absent or blocked. OWNER ACCEPTED LIMITATION is explicit, not inferred. Evidence is per route/mode. Require baseline/candidate visual review by Fidelity for same-quality claims, no new gameplay/collision/recipe regressions and compatible rollback. Detect reproducible frame-time or memory regressions, recurring warning or unsafe behavior; prioritize them, preserve verified release and keep experimental features opt-in. Record initial O01 shadow stress, O06 contention tests and O00 baseline separately. A successful packaged smoke verifies launch/movement only, not FPS. No new package owner. Do not interrupt owner play to satisfy benchmark completeness.

## 2026-12-18 · Tangible playable progress

Extend representative route runs with cold/warm time to safe control, 360° turn/return, dense meadow/forest, creek-to-coast, both cameras/photography and repeated travel/reloads. Use 093/current reproducible same-quality baseline, native 2560×1600 and separately labeled normal preset, uncapped/high refresh when feasible; retain raw startup, steady and excluded ranges separately. Report P50/P95/P99/P99.9, defined 1%/0.1% lows where samples suffice, worst intervals/threshold counts, CPU/GPU and memory, missing counters and competing load. Pair actual readiness/quality evidence and repeatable visible routes with clean timings; not all tests must block unrelated releases. See [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · The First Expedition expansion (current scope)

Expand route qualification for every integrated new feature per [guide 43](43-EXPANSION-INTEGRATION.md): ordinary exploration/map/instruments, species/animal activity and wake, appearance previews/outfit changes, structure placement/save/show, indoor lighting, device chain/load and hidden operation, craft float/paddle/boarding. Profile clean matched cold/warm, steady travel/tails, repeated reload/reentry, VRAM/RAM, CPU/GPU and resource windows, solo/pair evidence. Preserve previous B01–B16 gates and report actual scope only.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Add actual matched machine-scale tests: construction/preview latency, network rebuild, solver time/iterations/residual, CPU/GPU/memory/frame tails, moving machinery, offscreen loads, two observers and save/reload. Reuse applicable previous evidence; record uncovered cases, never repeated tests just to stay active.

## 2026-12-18 · Project Verdant

[51](51-VERDANT-QUALIFICATION.md) specifies Verdant fixed views and traversal, matched baseline/setting/environment/recipe, actual CPU/GPU percentiles and worst stalls, memory/VRAM/streaming/generation/shader/foliage/geometry costs, visual acceptance and save/multiplayer consistency. Reuse O00–11 measurement interfaces; only repeat tests when input/required coverage warrants. Label absent measurements and non-comparable recipes.

## 2026-12-19 · The Living Wilderness

Apply [59](59-VERDANT-II-QUALIFICATION.md) to V06–V15. Record time to first and complete floor, understory, canopy and effects, worst entry hitch and matched traversal tails. Include return and quick turns with two settings. Separate internal raster and display, capture and timing, cold and warm, editor and Windows.

Use the [December baseline](VERDANT-PROGRESS.md) for regression triage. Keep total frame p95 and GPU p95 separate. Compare fresh arrival, restored visits and canceled preparation with shared timing markers from [guide 59](59-VERDANT-II-QUALIFICATION.md#entry-and-return). Report total elapsed and remaining visible delay. A shorter game-thread pass cannot establish faster travel.

## Long-duration comparisons · 22 December 2026

[Evermore](Evermore/README.md) adds disposable multi-year worlds, persistence stress, streaming reversals and actual real-time operation. Keep the same route, hardware, environment, sample window and attempted workload for performance comparisons. Report simulated duration separately. An analytically advanced century cannot qualify a continuous real-time session.
