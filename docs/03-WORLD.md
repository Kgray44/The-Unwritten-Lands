# Procedural world generation

[From seed to return visit](SYSTEMS.md#the-landscape-from-seed-to-return-visit) · [World Rules](World-Rules/README.md) · [Echoes](Echoes/History.md) · [Continuum](Continuum/README.md)
Design for surprise, reproducibility, geographic coherence and eventual scale. Genesis is finite, not infinite. All dimensions are proposed defaults; UE uses centimeters for world coordinates, while algorithm profiles may use meters with explicit conversion.

> **Canopy identity.** Generate neighborhood competition and [crown structure](78-LIVING-CANOPY.md) from stable regional inputs. Preserve outcomes across traversal order and local rendering tiers. Version any physical roster or support change under [79](79-FOREST-INTEGRATION.md).

## Descriptor and deterministic identity
WorldId (GUID), Seed (64-bit or documented stable equivalent), GeneratorVersion, ProfileId plus canonical parameter digest, authored revision/digest, extent and coordinate origin. Persist the descriptor before generation. Use explicit PRNG/hash algorithms with stable per-stage/per-cell sub-seeds derived from seed + version + stage + integer coordinates. Never use unordered iteration order, global random calls, machine time or unstable object hashes for authoritative generation. Random world seed can use OS randomness; the seed is then fixed. Keep normal UI seed hidden, show in developer tools only. Avoid leaking undiscovered POIs through UI; not a security boundary.

## Stable places through art changes

Apply the [Lantern Hollow standard](135-LANTERN-HOLLOW.md) to every generated region. Derive regional art choices from stable placement IDs and a versioned palette after world decisions. Never let an optional pack, mesh bounds, player camera or load order change terrain, occupancy, paths or physical contacts. Version any change to the actual world separately. Prove this first with the original Wildwood and its alternative art.

## Genesis pipeline
1. World-space normalized continental/coastal mask, with ocean reachable from spawn.
2. Low-frequency terrain base, ridge noise and bounded domain warp; combine with slope constraints/erosion-inspired shaping. Use coherent broad landforms rather than high-frequency bumps.
3. Sample height h(x,y) and derivatives consistently at shared boundaries. Sea level is one explicit datum. Ensure valid dry land and candidate spawn. Apply a finite world edge strategy (water or clear boundary).
4. Elevation/slope material weights (grass, soil, rock, sand) normalized; modest detail normals. Moisture proxy influences forest and grass clustering.
5. Chunked or single bounded mesh with real collision; start modest resolution, profile collision cooking. Use same world-space coordinates and border vertices between chunks; normals via shared samples; avoid cracks, holes and discontinuities. A 1–2 km region can start with ~4–8 m terrain samples plus material detail; increase where necessary after profiling. Collision must match gameplay surface; avoid relying on visual shader displacement for walkable geometry.
6. Deterministic foliage/rocks: hashed cell candidates with jitter, slope/elevation exclusions, spacing, species weighting; use instancing/HISM or PCG where appropriate. Only collision-relevant foliage needs authoritative consistency; cosmetics may differ if gameplay unaffected.
7. Safe spawning: deterministic candidate search on dry ground, slope and collision/capsule checks; wait for geometry/collision readiness; fallback spawn or regenerate invalid world with transparent error. No infinite search.
8. Ocean aligned to datum; atmospheric profile independent of terrain. Preserve user-authored placements outside generated ownership.

## Later pipeline

[Stillwater 01](92-STILLWATER-01.md) brings inland basins forward for the featured valley. Resolve the [lowest escape, connected storage and island geometry](89-STILLWATER-HYDROLOGY.md) on the final signed terrain. Retain negative cases and old world recipes. Coordinate the receiving lake with [Odyssey](85-ODYSSEY-01-FIRST-VALLEY.md).

Hydrology from coarse watershed/flow accumulation, channels and lakes; climate fields with altitude and rain shadow; biome transition blending; ecology; resource clusters; settlement candidate scoring by water, terrain and resources; roads through terrain-cost graph; landmark/ruin templates; optional erosion, caves and infrastructure. Build layers with clear inputs and dependencies. Avoid promising realistic hydrology from noise alone.

### Historical sites and routes

For [Echoes](Echoes/History.md), commit regional livelihoods, trade connections, boundary crossings and dated events before local dressing. Derive surviving buildings, debris, orchards and documents from those causes. Preserve an untouched profile. Keep the original site plan, the present physical state and each observer’s knowledge distinct through [streaming and recovery](Echoes/Integration.md). A changed art kit, discovered note or declined opportunity cannot relocate a ruin.

## Scaling path
Begin with one bounded world. Later tiled generation, priority queues near players, async data computation, bounded main-thread mesh/actor installation, collision readiness, cancellation, memory caps, chunk unload, LOD transitions, floating-origin/LWC strategy where needed. World Partition can stream authored content but does not automatically stream arbitrary runtime-generated terrain. PCG is useful for placement/graph authoring; evaluate runtime modes for installed UE version. Consider Landscape baking for authored worlds; keep height sampler independent so terrain backends can change. No mandatory plugin purchase or engine fork.

## Persistence and tests
World baseline reproducible, authored override layer explicit, gameplay deltas separate. Save stable region/entity IDs (not array index or transient actor name). Same descriptor and generation version yield matching canonical samples/digests; test 3 seeds minimum, repeat, check bounds, shared edges, spawn and traversability. Quantize canonical samples or transmit authoritative data if cross-machine floats differ. Version mismatch must fail clearly or use supported migration. Validate performance at cold generation and repeat; log mesh sizes, collision time, peak memory, frame hitches. No claim of deterministic cross-machine generation until compared.

## 2026-12-18 · Tangible playable progress

Prioritize visibly natural silhouettes, ridge/valley/coastal transitions, erosion-informed creek cuts, convincing geological outcrops and vegetation placement over merely increasing geometry or density. Walk the same versioned route at ground level before/after and inspect a second seed, seams, traversal, dry spawn and save/continue. Maintain prior recipe identities; no visible optimization may silently regenerate an existing world. Record cold and returning arrival/readiness as player experience, not just generation timings. See [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · The First Expedition expansion (current scope)

Living Landscape ([guide 36](36-LIVING-LANDSCAPE.md)) expands physically coherent biome suitability, geography, geology, landmark/reveal composition, new vegetation and waterfalls via Core-owned deterministic recipe. Explorer ([guide 37](37-EXPLORERS-JOURNEY.md)) receives stable read-only landmark/visited data, Wilds ([guide 39](39-LIVING-WILDS.md)) habitat, Homestead ([guide 40](40-HOMESTEAD.md)) authorized placement/deltas, Ingenuity ([guide 41](41-INGENUITY.md)) channels/structures and Driftwood ([guide 42](42-DRIFTWOOD.md)) shore/bed/water identities. Protect older recipes and homes: no camera-dependent identity or terrain edits; version new recipes, explicit persistent deltas, collider readiness, test same/different seeds and reentry.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Persistent engineered installations use stable world/recipe/entity identities, authored overlay/placement permissions, validated terrain/structure support and Core-controlled water edits. Do not modify canonical terrain or world recipe simply to fit machinery.

## 2026-12-18 · Project Verdant

[Terra](47-VERDANT-TERRA.md) extends seeded geological formation, multiresolution terrain, erosion and geographic fields; [Biosphere](49-VERDANT-BIOSPHERE.md) consumes those fields for deterministic ecological placement. Core owns world/recipe, physical terrain and hydrology; old worlds stay on their supported recipe unless explicitly migrated. No duplicate generator, hidden identity changes or forced new terrain under existing saves.

## 2026-12-19 · The Living Wilderness

[Ecoregions](55-VERDANT-II-ECOREGIONS.md) scopes stable climate, age and disturbance to the full world and terrain identity. Distinguish two terrain producers sharing a seed. Sample continuous influences across patch boundaries. Resolve [connected events](56-VERDANT-II-RELICS.md) against existing rights before committing a fresh population. Keep old visits reproducible. Prove a real V15 walk and disjoint holdout.

## 2026-12-22 · Earthworks design

[Project Earthworks](Earthworks/README.md) targets editable natural terrain throughout the playable world, including overhangs, caves and underwater beds. Preserve the original recipe and authored overrides. Compose [versioned player changes](Earthworks/Terrain.md) over them. A single surface height cannot select both a trail and a passage below. Validate the first through-cut, collision and useful recovered supplies before committing to a backend.

## Continuous geography · 22 December 2026

[Atlas](Atlas/README.md) keeps finite generation first and specifies the later expandable profile. Generate connected watersheds, far silhouettes and shared borders before local decoration. Reserve [Hollow](Hollow/README.md) volumes for stacked terrain and connected underground water. Preserve local edits, depletion and [Succession](Succession/README.md) through [Continuum](Continuum/README.md). Prove reversed tile order, fast travel and return after eviction before increasing extent.

## Aether sites

[Project Aether · design](Aether/Arcana.md) — In an opted-in recipe, derive field candidates from independent seed channels and stable site IDs. A seam, workshop and nearby waterfall can share a history. Persist depletion and repair separately from generated hints. Traversal order and render detail cannot respawn a crystal or alter the ordinary valley in Natural.
