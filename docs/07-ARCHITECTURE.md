# Architecture, save model and subsystem boundaries

[How the systems work together](SYSTEMS.md) · [World Rules](World-Rules/README.md) · [Shared playtests](SHARED-PLAYTESTS.md) · [Progress and evidence](PROJECTS.md)

> [The First Expedition](35-FIRST-EXPEDITION.md) · 18 December 2026 · Use the world, entity, placement, port, private journal and realization boundaries in guide 35. Core approves shared dependencies and schema changes.

Use [Confluence](33-CONFLUENCE.md) for the SI water query, network boundary, local refinement and physical persistence contracts. Keep existing saves on their original recipe.

Design intent, not implemented API. Use smallest viable UE game module; split plugins/modules only when justified. Native template classes/Blueprints are valid initial implementations. No framework construction before first Play.

## Shared physical definitions

[Keystone](Keystone/README.md) separates versioned materials and forms from realized world instances. Pin the manifest with the world recipe. Preserve existing item, history, placement and graph identities through [versioned mappings](Keystone/Integration.md). Domain owners consume typed quantities and update state through Core transactions. Local units and rendered assets cannot change physical identity or simulation results.

## Proposed responsibilities
Core: GameMode, GameState, GameInstance/session orchestration, world lifecycle, version compatibility.
Player: ACharacter, controller, input, camera, local presentation.
World: descriptor, pure height sampler, deterministic stages, terrain backend, generation coordinator, biome/placement, spawn readiness.
Environment owns [shared environmental state](15-ENVIRONMENTAL-SIMULATION.md), local exposure and presentation adapters. Supply one time base and weather event to lighting, vegetation, water and audio. Keep the simulation independent of the active camera and graphics preset.
Water: profile, simulation/query interface and render adapter.
Persistence: save descriptor, version, per-player state and delta records.
Editor: native authoring and optional editor-only utilities; no editor module dependency in packaged runtime.
Dependencies: player and future gameplay consume world/water queries, not concrete render implementation. World is independent of player camera; render may use camera for LOD but not authoritative geometry. All subsystems consume shared descriptor/time as relevant. Separate data generation from game-thread UObject creation. Avoid global singletons that break PIE multiple worlds.

## Lifecycle
Boot -> load/create descriptor -> validate versions/profile -> prepare world -> collision/spawn readiness -> possess pawn -> active -> save/exit. Network client adds descriptor handshake/readiness. Cancel generation on teardown/travel; generation IDs avoid stale tasks attaching to new worlds. Game thread owns actors/assets; async work on plain data, bounded task queues. Fail visibly and preserve previous playable fallback when possible.

## Save schema proposal
SaveHeader: SchemaVersion, WorldId, Seed, GeneratorVersion, ProfileId/Digest, authoredRevision, lastSavedAt. Player: stable player ID, transform, optional view/preference state. RegionDelta: region key, stable object ID, action/version, payload; future construction and resource edits. Discovery record separate from authoritative terrain. Genesis only needs seed/identity and safe position. SaveGame or equivalent versioned storage, atomic or staged replace/backup where supported; validate read, bounded size, safe defaults; do not overwrite newer or incompatible saves. Store local saves outside tracked repo; multiplayer host writes world, local client preferences separate. Preserve existing saves or explicitly offer migration/new world. No silent regeneration using new algorithms.

## Authored overlays
Base deterministic sampler + authored override layer + gameplay delta layer; define precedence (authored protected region can prohibit regeneration, gameplay only changes valid world state). Stable IDs use canonical keys, no transient actor names. For future manual terrain edits persist masks/height overrides or baked assets with versioned identity. Human-made authored source assets are authoritative inputs, not disposable caches.

## Engineering architecture (initial concept; active expansion)
Energy networks modeled as graph of typed ports (mechanical torque/speed, electrical voltage/current, fluid pressure/flow). Component parameters in Data Assets; simulation timestep and units explicit; server authority; visual animations derive from solved state. Mechanical power P=torque*angular velocity, electrical P=V*I, hydraulic P=pressure difference*flow, losses and limits approximate but internally consistent. Start with simple power source/load, shafts and gear ratios before complex solving; premade assemblies for casual players. Construction uses stable replicated entity IDs, snap rules, ownership/permissions and saves; optional social actions require mutual acceptance. This was excluded from the original Genesis first-session scope; implementation is now authorized under guides 40–42.

## 2026-12-18 · Tangible playable progress

Prefer the smallest Core-approved adapter that lets a verified subsystem become usable through ordinary controls. Keep shared environment, canonical world, local presentation, equipment tokens, persistence, UI and realization roles separate; no duplicate state systems to accelerate a demo. Durable dependencies and asset rights must be reproducible. Implement typed hydraulic/mechanical/electrical networks and buoyant tools through the newly authorized scoped tracks; prove bounded interfaces and SI/authority semantics without imposing their completion as a global gate. See [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · The First Expedition expansion (current scope)

The active expansion requires explicit Core-approved schemas and shared contracts in [guide 43](43-EXPANSION-INTEGRATION.md): descriptor/landmark/habitat, environment/water and signed ledger, equipment/camera, appearance/outfits, discovery/private journal, construction/ports, animal/vessel state and relevance. Preserve one authoritative versioned region-delta path, migration and local profiles, stable IDs and bounded simulation. Implement typed engineering and building/boat foundations now in scoped workstreams, not as mandatory gates or a new framework. Keep remote approval and shared write ownership explicit.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Add stable engineering instance/route identity, geometric candidate evaluator, validated mount/constraint/connection topology, versioned network/transaction state, conserved cross-domain transfer and native authoring. Core owns common save/rollback/replication; Homestead mounts and Ingenuity solves, no snap-only graph or camera-derived authority.

## Shared lines and lifetime

[Ingenuity](63-TETHER-ROPE.md) supplies reusable mechanical response and span presentation to [Tether](65-TETHER-INTEGRATION.md), craft and assemblies. Core resolves stable world identities and accepts transfers once through each body owner. Keep line shape, authoritative mechanics and device commands separate. Live handheld line connections are transient. The [equipped machine](63-TETHER-ROPE.md#first-refit) persists with actual part identities and versioned definitions. Retain device revision and energy across refits and recompute derived response on load. Recover a safe position on reload. Persist a mounted rig only through the existing versioned assembly transaction, with one device identity across inventory and structure.

## 2026-12-22 · Earthworks design

The [Earthworks design](Earthworks/Terrain.md) extends regional changes to three-dimensional solids, support and material custody. Make local contact queries depth-aware. Commit a cut and its [supply transfer](Earthworks/Materials.md) together across all affected regions. Stage matching collision and surface data before admitting movement. Preserve the old save on failed recovery. The [first comparison](Earthworks/Field-Tests.md#breaking-ground) leaves the production backend open.

## Committed world generations · 22 December 2026

[Continuum](Continuum/README.md) extends the checkpoint proposal with versioned manifest generations, regional changes, durable relationships and explicit rollback. Resolve identities, references, support and permission before activation. Move a passenger, vessel, cargo and cross-region attachments in one recoverable transaction. [Atlas](Atlas/README.md) separates a region's logical lifetime from rendering and collision readiness. [Fellowship](Fellowship/README.md) reconciles one host sequence against the admitted generation. Use [the shared test](Living-World/First-Week.md) to compare cold return and uninterrupted progress.

## 22 December 2026 · Design · Continuity across people, objects and machines

Keep the identities of **definition, design revision, built instance, historical event and private presentation** distinct. A repaired sail retains its item identity. A second sail from the pattern has its own history. A framed drawing pins the signed revision. A page can refer to a private image without copying the image into world replication. Rejoining must resolve references and permissions before rendering or mutating either side.

[Equilibrium](Equilibrium/README.md) specifies shared transfer records and balance checks at committed simulation boundaries. [Daedalus](Daedalus/README.md) snapshots allowed component definitions into inert designs. [Tailor](Tailor/README.md) contributes panel recipes, [Menagerie](Menagerie/Behavior.md) contributes relationships on existing animals, [Expedition](Expedition/README.md) contributes events to the existing journey and [Keepsake](Keepsake/README.md) links meaningful objects and pages. Use the existing world authority and private stores. A single accepted operation can emit several references without spending the same item twice.
