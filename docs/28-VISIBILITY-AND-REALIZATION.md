# Visibility, culling and realization strategy catalog
[Living Lens](27-LIVING-LENS.md) · [Qualification](29-LIVING-LENS-QUALIFICATION.md). Evaluate every strategy, select compatible measured ones; do not force all into production. UE 5.9, procedural worlds, Nanite fir, HISM, Lumen, VSM, versioned terrain and water. Verify installed engine, APIs, actual flags and platform. No custom renderer rewrite.

> **Canopy culling check.** Follow [one overhead gap](80-FOREST-QUALIFICATION.md) through approach, retreat, a fast turn and an offscreen caster. Compare visible, shadow and active ray representation and wind bounds before reducing instance range. Keep physical anchors available.

| Strategy | Intended avoided work | Constraint / investigation |
|---|---|---|
| Frustum culling | Out-of-view submission and optional preparation | Native renderer already does much; actual matrices, conservative AABB/sphere, FOV cuts, split views, deformed bounds; no physical culling |
| Distance, size and screen-space culling | Subpixel detail, lights, decals, particles | Actual render scale/FOV, fades, hysteresis, indirect dependencies |
| Occlusion culling | Hidden draws and optional work | Native hardware queries/HZB/Nanite where supported; asynchronous delayed conservative history, no blocking readback |
| Hierarchical culling | Whole region decisions | Quadtree for terrain, octree/BVH for 3D, spatial hash/grid for near queries; measure rebuild/query cost |
| Terrain horizon, portals, authored visibility | Hidden valleys, interiors and caves | Coarse conservative elevation hierarchy, portals/rooms where appropriate; precomputed visibility only suitable authored/static areas |
| Mesh LOD, Nanite clusters, HLOD | Geometry and submission | Preserve silhouette and near detail; runtime procedural proxies may need own generation; verify Nanite fallback and WPO |
| Instancing and batching | Draw calls, components, registration | ISM/HISM, shared assets/MIDs, stable transforms; spatial groups, not giant batches or one actor per plant |
| GPU-driven instance/cluster culling | CPU submission and fine visibility | Prefer supported GPU Scene/Nanite paths; measure indirect work before duplicating |
| Early depth/backface/overdraw | Fragment, masked and translucent shading | Inspect native depth pass, foliage, water and particles; renderer optimization not gameplay filter |
| Shadow caster/light influence culling | Shadow pages and light passes | Separate caster/receiver relevance; VSM, moving light/WPO, distant proxies; never camera-only |
| Reflection/GI/ray-tracing relevance | Offscreen lighting/geometry | Lumen scene, distance fields, ray tracing where supported; preserve emissives, reflection, sky occlusion and temporal recovery |
| Texture, mesh, virtual resource streaming | RAM/VRAM/I/O | Native texture streaming, virtual textures as suitable, Nanite streaming, bounded authorized mips, async loads, shared lifetime accounting |
| World Partition, level/procedural streaming | Resident components and generation | Authored cells/streaming sources/HLOD as compatible; O02 runtime scheduler; partition does not automatically cover arbitrary runtime components |
| Predictive prefetch and recent cache | Latency and repeated generation | Swept frustum/path, terrain topology, deadline, bounded bytes, TTL, fallback |
| Tick, significance and animation LOD | CPU updates and skeletal work | Significance Manager, Animation Budget Allocator, visibility-based pose updates, interpolation, IK/cloth tiers; preserve gameplay |
| Physics relevance and sleep | Collision/physics cost | Authority interaction union, 360° safety, native sleeping and wake before causal contact |
| Particle/weather scalability | CPU/GPU sim, uploads, overdraw | Niagara/GPU if supported, local cosmetic budgets, shared field/contact semantics |
| Audio spatial relevance | Voice/processing/loading cost | Attenuation, priority, virtualization, occlusion and phase continuity; offscreen audible sources persist |
| Network relevancy, dormancy and replication LOD | Traffic/server work | Per-connection native relevancy/priority, replication graph or supported Iris path if justified; wake/late join/authority |
| Simulation abstraction/event catch-up | Distant tick and active state | Analytic fields, aggregates and schedules, event/RNG persistence, validated reconciliation |
| Adaptive quality/dynamic resolution | Discretionary rendering | O08 optional bounded policy; TSR/upscalers/frame generation separate from same-quality savings |
| Component/asset pooling, batch scheduling | Allocation, GC, registration spikes | Reset pooled references, budget additions and retirement, safe render fences, actual high-water/release |

## Shared realization scheduler
One O02/O11 contract: canonical key/version → independent channel demand/dependency closure → priority/deadline → admitted immutable payload work → validate token/world → async asset/mesh/collision preparation → bounded game-thread submission → verify channel readiness → publish → grace/retire/pool. Keep old safe representation until replacement ready, stable seams and safe swaps. Task finished is not render-ready. Reject stale work after camera cut, teleport, generation changes, save load, disconnect or teardown. Bound jobs, outstanding bytes, addition and removal time including worst single job; backpressure. No synchronous GPU result/fence in ordinary view decisions. Use supported UE tasks, immutable snapshots, no unsafe UObject access. Separate CPU data, render resources, asset lifetime, authority collision; dependency ownership and fence-aware release, no dangling references. Budget by bytes/recency/relevance, not count. Stable integer coordinates, dirty-bound hierarchy updates, broad phase before narrow. No per-tree visibility raycasts or per-object tick to decide tick. Conservative wind/water/animation bounds. On delayed/invalid evidence or cut assume potential visibility; occlusion prioritizes optional work, never sole correctness source.

## Subsystems

| Subsystem | Dormant/coarse | Active/visible |
|---|---|---|
| Terrain/obstacles | Recipe, coarse height/horizon, saved edits, stable IDs | Canonical safety collision and detailed independent visual chunks; seams |
| Forest | Deterministic transforms, biome, shared assets, distant canopy/caster proxies | Trunks/obstacles by safety; visible detail/WPO and indirect lighting |
| Grass/debris | Seed and deterministic tile data | Local cosmetic tiles, preserve rock clearance, motion phase and turn buffer |
| Ocean/river | Analytic wave clock, discharge, canonical terrain/query | Multi-resolution visual surface, foam, reflection, local impacts; no camera-dependent WaterAt/FloorAt |
| Weather/sky | Shared clock/field, integrated travel, moisture history | Local rain/spray/atmosphere/audio, necessary light/shadows; reconstruct phase |
| Characters/wildlife | Stable authoritative state and validated coarse schedules | Native movement/contacts full where required, cosmetic animation/cloth/IK tiers |
| Settlements/items | Persistent edits/events/inventory | Realize without reset/duplication; future contract |

Start native read-only inventory, deterministic region model, conservative relevance math/replay and dry-run observability. Then one opt-in local cosmetic meadow preparation/retention trial with O02, physical authority unchanged. Adopt only with measured savings after relevance/churn cost and visual parity. Extend to forest spatial batches and far proxies only after proof. Indirect gates precede aggressive eviction. Simulation abstraction and network interest require Core-approved contracts. Integrate measured demand with O08 policy later. Independent rollback by layer.

## Official Unreal references
- Visibility settings: https://dev.epicgames.com/documentation/en-us/unreal-engine/visibility-and-occlusion-culling-reference-in-unreal-engine
- Precomputed visibility: https://dev.epicgames.com/documentation/en-us/unreal-engine/precomputed-visibility-volumes-in-unreal-engine
- World Partition/HLOD: https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-hierarchical-level-of-detail-in-unreal-engine
- Lumen scene/reflection: https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine
- Animation budget: https://dev.epicgames.com/documentation/en-us/unreal-engine/animation-budget-allocator-in-unreal-engine

These establish engine concepts, not enabled project features. Inspect installed UE and actual profiler behavior.

## 2026-12-18 · Tangible playable progress

For each selected strategy, specify which expensive pre-render/prepare/simulate/stream work can be avoided and what must remain active. Compare to native culling and conservative fallback with turn/reversal, re-entry, occluder, weather, indirect contributors, capture and pair routes. Record incomplete/late arrivals, visible popping, churn, continuity, resource costs and actual observed gameplay. Reject or retain opt-in strategies that do not improve the end-to-end envelope; never prune physical truth by viewport alone. No mandate to ship every tactic. See [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · The First Expedition expansion (current scope)

Assess strategies against richer scene, forest floor, animals, character modular meshes, indoor/outdoor lighting, constructions, machines and watercraft. Prepare only useful representation while maintaining canonical geometry/authority, population/network history, mass/energy and collision. Query indirect/audio/relevance across multiple views; no offscreen entity deletion or unloaded machine simulation fiction. Measure pop/churn, tails, memory, state continuity, evidence and rollback per [guide 43](43-EXPANSION-INTEGRATION.md).

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Engineering uses spatial candidate indexes, incremental topology/realization, instanced geometry, occlusion/LOD of visuals and authoritative readiness for loaded/connected physical objects. Flexible belt/chain/rope visual paths interpolate solved state; analytical constraints where validated, no camera-only physics truth.

## 2026-12-18 · Project Verdant (current owner priority)

Verdant extends the existing catalog to terrain tiles, botanical parts and clustered/instanced vegetation, geology/rock detail, texture residency, material/animation tiers, indirect lighting/shadow and predictive coverage. Evaluate native GPU culling, HLOD, impostors and Nanite where supported with evidence/fallback; no view-dependent canonical placement or new duplicate scheduler. [51](51-VERDANT-QUALIFICATION.md) defines comparative checks.
