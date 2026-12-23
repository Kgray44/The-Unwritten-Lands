# The Living Lens · O11 perception-driven world architecture
Owner authorization, 2026-12-17. Design, not a claim of runtime implementation or savings. [Campaign](24-OPTIMIZATION-CAMPAIGN.md) · [Strategy catalog](28-VISIBILITY-AND-REALIZATION.md) · [Delivery and qualification](29-LIVING-LENS-QUALIFICATION.md).

## Vision
The world exists independently of the camera, but its expensive representations need not. Keep a single deterministic world of truth and realize, render, simulate, stream and replicate only what is necessary for a convincing, consistent, interactive experience. Decouple world extent from active cost. Never eliminate physical objects or offscreen contributors indiscriminately, nor change canonical state to suit local graphics settings.

O02 Living Horizon determines where/when spatial payloads are prepared; O11 Living Lens determines channel-specific relevance; O08 Adaptive Fidelity ranks discretionary quality work under measured pressure; O00 observes actual costs; O06 governs resource pressure/admission; O10 qualifies. Existing O01/O03/O04/O05/O07/O09 retain rendering, weather, character and arrival ownership. One implementation of each contract. O11 is a major additional mission within the existing Optimization Campaign, not another persistent chat or integration authority. Core alone owns production integration, package publication, shared gameplay and saves.

## Starting point
Document base 1a444b30b9f3412d560dd6b2e3a6b49f6e15ff84. HISM vegetation, local 12 m meadow tiles, deterministic recipes, shared analytic environmental fields and native frame instruments already exist. O02 has isolated scheduling/preparation trials. O08 has an offline advisor with six synthetic tests: .75 s smoothing, 2 s overload, 8 s recovery, 5 s minimum spacing. These do not establish live adaptive quality or perception-driven residency. Inspect latest source, active branches and register; preserve newer world, water, character and UI. Measure incremental avoided work beyond existing UE renderer culling.

## Independent existence channels
Conceptual states, not a compulsory linear state machine:

| Level | Meaning |
|---|---|
| S0 Mathematical | Recipe, version, stable ID, persistent edits |
| S1 Abstract | Coarse geography, hydrology, biome, populations/event aggregates |
| S2 Prepared | Immutable generation payload, requested/validated asset work |
| S3 Resident | Necessary CPU/GPU assets and representations |
| S4 Active | Required collision, simulation and interactions |
| S5 Perceived | Detailed visual/audio representation as appropriate |

A region can have distant visible geometry without detailed collision, or active nearby collision behind the camera without detailed drawing. Independently track canonical state, prepared data, assets, visual LOD, shadow, reflection/GI, audio, collision, authoritative simulation, cosmetic simulation, replication and prediction. Each has requested/ready/active/retiring state, dependency closure, reason mask, generation token, lease/lifetime and estimated cost. Distinguish shared bytes, unique data, pooled bytes and actual released memory. Resident does not mean visible; submitted does not mean drawn. Keep conservative proxies and fallback.

## Overlapping relevance regions
- Current view: actual projection/view, aspect, horizontal/vertical FOV, near/far, camera origin, first/third person and zoom. Test conservative bounds, not center points.
- Predictive region: expanded/swept frusta and plausible path; prioritize likely newly exposed landscape. Keep coarse coverage and nearby warm-turn buffer for unpredictable cuts.
- 360° safety: pawn/vehicle swept collision, support, landing, nearby obstacles, physics, interactions and audible sources independent of facing. Authority decides readiness.
- Recently viewed cache: grace, hysteresis, TTL, minimum residence, recency and pressure-aware retirement, not immediate destroy/recreate.
- Indirect regions: offscreen casters, reflection geometry, Lumen/GI/distance fields, sky occluders, light reach, audio and causal gameplay.
- Distant horizon: low-cost terrain, forests, oceans and landmark proxies; never remove required silhouettes. Dormant beyond all necessary channels.

### Predictive visibility
Track timestamped camera position/orientation/velocity, shortest-arc quaternion rotation, angle wrap, noisy derivatives, variable dt and FOV. Initial angular margin >= abs(angular velocity)*t_ready + safety angle. Positional margin >= speed*t_ready + .5*max_acceleration*t_ready² + safety distance. t_ready includes queue, generation, I/O, asset and render/collision activation; measure conservative percentile per class, not worker time alone. Cap speculative time/bytes, invalidate prediction after abrupt turn/teleport/travel, prioritize actual missed deadlines. Use terrain horizon/topology to predict ridge/valley exposure; test motion and eventual vehicle speeds. Prediction cannot guarantee arbitrary camera cuts; always maintain coarse fallback and safe collision. Record defined-horizon prediction recall, precision, misses, wasted work, ready latency and proxy duration. Camera center is a heuristic, not measured gaze.

## Single canonical world, multiple perceptions
Stable IDs derive from recipe/version, integer region coordinates and stable local IDs. Preserve authored overrides and persistent changes. Tree positions from seed and transform; cosmetic wind from position and current shared time; waves from coefficients/time; river flow from geography/discharge; clouds from integrated travel; moisture from sufficient state and precipitation history. Avoid replaying every dormant cosmetic frame. Nonlinear or stochastic systems require validated state/RNG/event history; future wildlife, settlements, construction, damage, growth and inventory must not reset or duplicate on wake. Test continuous vs dormant outcomes; coarse approximations explicitly recorded.

Each local view owns visual demand; multiple views in one process union residency while sharing assets where safe. Listen host owns its view plus authority's union of gameplay regions for all players, not peers' render views. Dedicated server needs physical state without a camera/renderer. Per-connection relevancy, replication priority, update cadence, dormancy and delta snapshots are authority-controlled. Never cull players, causal actors, projectiles or audible sources merely behind a camera. Use authoritative positions, speed, interaction ranges and bounded untrusted client hints. Test wake/late join/reconnect/travel, persistent changes, moving platforms and network corrections. Different cosmetic LOD/density/settings may produce different pixels but identical world geography, physical transforms, water contacts, shared clock and persistent state. No camera-dependent saves, authoritative collision or physical density. Union pressure defers optional work, not safety.

## Perceptual importance and resource budgeting
Satisfy hard dependencies first (safety, authority, visible coverage, indirect contributions). Score discretionary work using current/predicted visibility, projected size, proximity, camera-center heuristic, motion, occlusion confidence, lighting/contrast, context, indirect and gameplay relevance. Use bounded weights, reasons, confidence and freshness; distinguish measured signals from estimates. Rank marginal benefit against the actually constrained resource vector (CPU game/render, GPU passes, VRAM, RAM, I/O, queue and network), not a universal ms/byte ratio. Account for shared assets, transition costs, dependencies and overlapping scopes. O08 keeps opt-in, individual locks, quality bounds, trusted data, fixed benchmark mode, smoothing, dwell and recovery. Forest protects canopy; ocean water; beach sand/foam; meadow grass; ridge vista; night and storm combine protections. Separate residency/simulation from optional quality controls. On stale data fail conservatively. On overload cancel speculation and preserve safe/coarse coverage. No silent exposure/world/persistent-setting changes or reaction to a lone hitch. First live quality trial: one authorized cosmetic control, measured and reviewed by Fidelity.

## World Perception observatory
Extend existing Wayfinder Settings → Developer → Performance, no duplicate UI. Typed local O00 snapshot and optional overhead-tested display: actual/predicted frusta, safety envelope, active/prepared/dormant chunks, hierarchy, occlusion, heatmap, shadow/reflection/GI/audio reasons, queues, simulation cadence, per-view and authority interest union, memory residency. Show defined/realized/resident/submitted/visible counts distinctly (only available), indirect reasons, ready latency, prediction coverage/misses, churn and budget. A diagnostic detached view must not change the observed reference camera unless explicitly selected. No extra renderer or blocking GPU readback for normal overlay. Off by default, local, suppressed in clean photography, no new binding without Core. Benchmark overhead separately.

## Art of Discovery consumer (2026-12-17)
[Field Camera](31-FIELD-CAMERA.md) and [Free Gaze](32-FREE-GAZE.md) consume the local per-view contract: effective projection, predicted orbit/raise/zoom, high-resolution capture request and bounded readiness/release. Wide and telephoto require different projected detail; include indirect contributors and no-camera authority. Provide conservative fallback before live O11 integration, avoid global pause, duplicate renderers, indefinite residency or camera-driven truth. Capture timings separate from clean movement and view transitions. Optimization owns implementation of relevance/readiness; Core approves adapters. See [guide 30](30-ART-OF-DISCOVERY.md).

## 2026-12-18 · Tangible playable progress

Extend the proven bounded reuse/preparation direction toward more of the ordinary world only with per-subsystem evidence. Keep S0–S5 independent existence channels, stable authoritative identity, predictive/direct/indirect relevance, omnidirectional collision safety, shared simulation time/history and independent views. Prioritize returning meadow readiness and turn/traversal hitches; inspect shadows, reflections, GI, sound and wetness continuity during fast reversals, telephoto and local pair. Bind caches to measured budgets, retain conservative fallback and opt-in experimental steps. Show matched in-game clips and frame/readiness traces; no claims of whole-world elimination or FPS improvement from synthetic coverage alone. See [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · The First Expedition expansion (current scope)

Living Lens now actively supports wildlife, buildings, machines, outfits, richer environment and transport. Keep independent S0–S5 channels and canonical existence. Separate abstract regional population and stable animals, durable structure IDs/ports/states, connected network volume/energy, persistent craft and occupants, resident appearance/rendering vs active authority. Unseen networks conserve and wildlife retain identity/history, safe collision and other observers; validated event/multi-rate/dormancy and resume with conservative fallback. Coordinate relevance contracts in [guide 43](43-EXPANSION-INTEGRATION.md) and retain O08 opt-in.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Physically assembled components retain stable topology, stores, controls, loads, forcing and time even without visibility. Independent realization channels optimize rendering/animation/contact readiness without breaking offscreen connected output or another player's state. Selectively increase visual/contact detail only when useful.

## 2026-12-18 · Project Verdant (current owner priority)

[Verdant](46-VERDANT.md) adds highly detailed terrain/vegetation/material representations. Use existing independent channels, local adaptive budgets, predictive and indirect relevance; stable ecological identities and physical geometry/clearance must remain consistent across viewers, old saves, return and other players. A tree's visual density or foliage animation tier is not a canonical deletion. Qualify via [51](51-VERDANT-QUALIFICATION.md).

## Physical coverage above the trees

Cache air and collision along the reachable flight envelope with a downward and turn-back margin. A sudden camera reversal may change shading work. It cannot evict an unseen landing surface or rotor influence still needed by either player.

[Living Air · runtime and rules](Weatherglass/Living-Air/Runtime.md)
