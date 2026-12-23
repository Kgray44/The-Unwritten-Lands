# O11 Living Lens · delivery, observatory and qualification
[Architecture](27-LIVING-LENS.md) · [Strategies](28-VISIBILITY-AND-REALIZATION.md) · [O00/O10](26-PERFORMANCE-QUALIFICATION.md). Owner-directed expansion, not a completion claim. Continue O00–O10. Core owns integration/publication, Wayfinder presentation, Embodiment character, Fidelity visual acceptance. Optimization owns new Source/UnwrittenLands/Performance/Perception, Tools/Performance/Perception and docs/returns/Optimization/O11*; coordinate existing Streaming/Fidelity/Observatory/Qualification/Governor contracts. Shared edits require Core grants or pinned patches. Existing primary lease, player priority, one packager, four slots and 30 GiB or stricter reserve apply.

| ID | Name | First return / gate |
|---|---|---|
| O11.0 | Perception Audit | Native enabled culling/streaming/tick/relevancy paths; baseline incremental opportunity and counter gaps |
| O11.1 | World Realization | Stable region keys and independent channels; deterministic state/dependency/lifetime replay |
| O11.2 | View Relevance | Frustum/screen-size/hierarchy math, multi-view, conservative bounds; oracle and overhead |
| O11.3 | Predictive Horizon | Swept camera/path, ready latency, ridge exposure, capped lookahead; misses and waste |
| O11.4 | Occlusion Intelligence | Terrain/hierarchy and available renderer evidence, delayed/invalid fallback; disocclusion |
| O11.5 | Indirect Perception | Shadow/reflection/GI/audio/gameplay dependencies and proxies; offscreen contributors |
| O11.6 | Simulation LOD | Significance, analytic/catch-up, native animation/particles; continuous/dormant parity |
| O11.7 | Perceptual Budgeting | O08 scoring, independent budgets, hard constraints, locks and one live cosmetic trial |
| O11.8 | Shared Reality | Per-view/per-connection interest, server union, identity, join/travel/wake and independent clients |
| O11.9 | Residency Management | O02 pool/retirement, bytes, dependencies, grace, cancellation, churn and safe fallback |
| O11.10 | Perception Observatory | O00 snapshots and Wayfinder visualizer/heatmap, overhead and reason codes |
| O11.11 | Qualification | O10 extensions; synthetic, engine, packaged, visual, soak, multiplayer and rollback |

Start .0/.1/.2/.11 lightweight in parallel as verified capacity allows. Prepare .3/.9 with O02 and .10 with O00. Indirect gates .5 precede aggressive eviction. .4/.6/.7/.8 can investigate in parallel; actual activation depends on safety/evidence. First integrated slice read-only diagnostic then a reversible local cosmetic meadow experiment, not a whole-world rewrite. Record real assignments and return focused changes. Continue source work when GPU unavailable. No new persistent chat or packaging owner.

> **Forest qualification.** Pair [closure and ground shadow observations](80-FOREST-QUALIFICATION.md) with cluster and tier transitions during travel and return. Check a second view where available. Count any roof that opens only because the observer moved as a realization fault to investigate.

## Benchmark extension
B01–B16 remain. P01–P16 use O10 schema; native current-engine baseline vs candidate, same recipe, path, weather, actual internal/output resolution and settings. Fixed adaptation off baseline, optional adaptive quality separate. Capped pacing and uncapped rendered throughput, distinguish engine/rendered/presented/generated frames. No screenshots during timing; three alternating matched runs where feasible; first-frame misses retained, warm/cold/soak separate. Observer disabled/hidden/visible overhead.

| ID | Scenario | Required behavior |
|---|---|---|
| P01 | Stationary views and all five faces | Native vs candidate work, no visible detail loss at same settings |
| P02 | Instant 180° cut and repeated 360° rotation | Continuous terrain/proxy coverage, bounded churn, measured readiness |
| P03 | Backward/sideways walk, sprint, jump | Identical collision/support, no unsafe unloaded crossing |
| P04 | Ridge and valley reveal | Coarse horizon present, prediction and transition costs |
| P05 | First/third person, FOV/zoom, obstruction | Correct view origin/matrices and independent safety |
| P06 | Reflective water, offscreen mountain/tree/emissive | Reflections, GI, sky occlusion intact |
| P07 | Moving sun/moon and storm wind | Offscreen shadows, WPO bounds, VSM warnings/cache, no popping |
| P08 | Occlusion/disocclusion behind terrain or interior | Conservative fallback on stale evidence, no visible holes |
| P09 | Teleport/new/continue/legacy waymark | Ready gate, cancellation, identity, edits retained |
| P10 | Two players back-to-back | Independent views, same physical world and shared clock; host union |
| P11 | Separate/rejoin, late join, disconnect, lag/loss | No state loss/duplication, relevancy wake, corrections and traffic |
| P12 | Dedicated server/no-camera authority | Physical readiness without renderer; NOT RUN if unavailable |
| P13 | GPU/RAM pressure, fast turns while streaming | Bounded jobs/bytes, defer optional, safe fallback |
| P14 | Weather transition, dormant wake, audible source | Phase/event parity, audio and contact continuity |
| P15 | 30-minute travel/turn soak and larger synthetic world | Bounded residency/GC/churn/thermals, active cost vs extent |
| P16 | World Perception debug and photo | Accurate reasons, overhead, reference view unaffected, clean photo |

Synthetic fixtures: negative coordinates, old world versions, extreme aspect/FOV, near-plane overlap, deformed bounds, quaternion wrap, zero/variable dt, stale feedback, cut/teleport, multi-view union, dependency ownership, cancellation, backpressure, deterministic worker order, missing data, pressure, interest and persistent wake. Verify exact output fields/transforms where appropriate; a terrain digest is not proof of obstacle or water parity. Motion review (separate captures) for silhouette, density, water, shadows/reflections, temporal popping and audio. Separate user-authorized quality trades.

## Telemetry
Per region/view/channel: demand, reason, confidence/age, actual state, representation, deadlines, request/prepare/submit/ready/retire timestamps, unique/shared/pool bytes, queues, cancellations, cache hits, residence and update cadence. Distinguish considered/culled/submitted/actually visible counters. Measure relevance/prediction/occlusion overhead, prep, registration/removal, GC, collision, GPU passes, network and overlay. Never sum overlapping times. Prediction recall = eligible newly needed regions ready by deadline / eligible newly needed regions; precision = useful speculative requests / eligible speculative requests. Define horizon and denominator; unavailable/zero denominator not a fabricated percentage. Separate coarse and detailed readiness. Track deadline misses, fallback duration, unsafe missing collision (zero tolerated), visible required terrain holes (zero tolerated), false occlusions, indirect contribution loss, transitions, reloaded/evicted bytes, peak memory, authority union and per-client traffic. Compare incremental savings beyond existing native engine including all churn/overhead.

## Promotion
1. Portable deterministic and state tests, source/asset identity; PASS/FAIL/NOT RUN/OWNER ACCEPTED LIMITATION separately.
2. Read-only native telemetry plus controlled baseline.
3. Opt-in cosmetic trial, equivalent visual quality and canonical/physical/persistence parity.
4. Measured gain or demonstrated scalability beyond noise, no unacceptable frame tails, popping, lost indirect effects, memory growth or unsafe behavior.
5. Independent clients and no-camera authority qualification before multiplayer scalability claims; local PIE, owner play and packaged tests distinct.
6. Core integrates bounded changes and rechecks combined route; verified release and rollback preserved. O08 live adaptation explicit user opt-in only. Failed trials stay disabled.

A 90° horizontal FOV covers 25% of directions, not 25% of resources. Hypothetical Amdahl example: reducing 40% of critical-path work to one quarter yields 1/(.6+.4/4)=1.429 throughput, not an actual forecast. Measure CPU/GPU/RAM/VRAM/I/O/network and scalability vs world extent with fixed active view/safety.

## 2026-12-18 · Tangible playable progress

Add an ordinary packaged route proof for each promoted player-relevant increment where available; label portable, editor, integrated opt-in and normal package separately. Include matched imagery/short motion evidence, grass/terrain readiness, visual/indirect parity, high-refresh tails, turn/return, first visit, camera/equipment and multiple views; record actual activation and constraints. Preserve all O11 qualification gates and explicit O08 opt-in, and never promote a synthetic-only pass as complete qualification. Core decides release with the [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md) handoff; independent work continues when other gates are pending.

## 2026-12-18 · The First Expedition expansion (current scope)

Extend O11 qualification to first-expedition populations, persistent buildings/ports, engineering energy/volume with no camera, moving vessels/occupants, optics and indoor/external indirect contributors. Compare continuous vs dormant state and conservative fallback, local view union, save/rejoin and actual native/published evidence; label missing qualifiers. Existing O11 gates and adaptive opt-in remain. See [guide 43](43-EXPANSION-INTEGRATION.md).

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Extend qualification with unseen connected installation, paired views, topology edits/rejoin, dormant vs continuous mass/energy/timestamp and actual visible rotating machinery; measure candidate overhead, graph costs and visual quality. Reuse matched evidence where valid; no unnecessary benchmark churn.

## Kestrel descent route

Extend O11.3, O11.8 and O11.11 with the [Kestrel flight card](100-KESTREL-QUALIFICATION.md). Turn away from the anticipated landing and dive toward a wooded shore while a second player remains upstream. Record time to ground against physical readiness, visible gaps, memory peaks and frame-time tails. Inspect the first trunk contact and water edge from both views. Preserve collision even with a reduced cosmetic budget.
