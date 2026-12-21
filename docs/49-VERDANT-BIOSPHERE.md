# 49 · Verdant V3 — Biosphere · Ecological procedural content generation

[46](46-VERDANT.md) · [03](03-WORLD.md) · [27](27-LIVING-LENS.md) · [36](36-LIVING-LANDSCAPE.md) · [39](39-LIVING-WILDS.md) · [43](43-EXPANSION-INTEGRATION.md) · [51](51-VERDANT-QUALIFICATION.md). Why a plant belongs in a location, not how its mesh is made. Reuse existing Habitat, Meadow/RootedPatch/Mosaic, drainage and placement contracts; do not rewrite those files or own wildlife simulation without Core's scoped grant.

> **First mature plot.** Under [78](78-LIVING-CANOPY.md), map the first rejection at vacant sites and compare crown predictions against actual visible gaps. Separate stem clearance from soft canopy competition. Trial clustered successors with a stable neighbor order while keeping an open-floor control. Run the [established-tree mixture](78-LIVING-CANOPY.md#tree-height-and-maturity) beside the frozen roster. Keep useful intermediate trees. Let soft crown competition permit interlock, with hard trunk, support and movement checks intact. Explain rejected candidates beside the largest measured gap and retain stable cross-cell ordering.

## Ecological placement rules

- Continental/region climate and biomes; intermediate forest/grassland/wetland/shore communities; local groves, gaps, glades, understory, mossy boulders, fallen logs and ground debris; individual plants/rocks. Climate, elevation, soil, slope/aspect, substrate, moisture/drainage, actual water/shore distance, exposure, light/canopy and existing vegetation are suitability inputs with explicit semantics; use labeled artistic proxies where fields don't yet exist.
- Continuous weighted suitability and ecotones, multi-scale stratified/clumped deterministic sampling, variable spacing/competition, canopy shading, fallen-tree openings, shade plants, ferns/moss/mushrooms with appropriate location and woodland litter, meadow height/flowers and patchy substrate. Coastal salt/exposure, alpine sparse cover, rocky scree and riparian change; natural sparse areas are as important as high density. No uniformly random grid or repetitive cloned forest.
- Stable candidate key (world/recipe/stage/cell/candidate), deterministic PRNG and ordering/tie breaks, exact bounds and border ownership/overlap arbitration, asset key/variant/root anchored to actual ground; respect exclusion masks, paths, authored edits, water, protected structures and safe player access. Stable physical identity, collision intent and persistence through streaming, view changes and save/reload. Don't make vegetation gameplay resources depend on graphics quality. Cosmetic details may vary locally only if not physically/visually misleading.
- Simulated long-term ecology is optional future bounded design. First synthesize the appearance of ecological history from a seed/profile; don't claim plant growth, death or dynamic succession unless implemented. Wilds owns animal behavior and consumes habitat data; Journey owns discovery; Homestead/Ingenuity use shared placement masks; Core authoritative modifications.
- Evaluate UE PCG native graph/points/attributes/spatial filters and partitioned/hierarchical generation as practical native workflows, using existing C++ runtime adapters where required. Generation grid size, spawn/collision separation, bounded async preparation and streaming source/radius, invalidation/revisions, deterministic data and shared world truth. No runtime per-actor ticker, global respawn, hidden offscreen authoritative deletion, mandatory experimental plugin or duplicate PCG engine. Offline/native baking plus procedural runtime where useful.

## Slices

B1 one visible layered forest/clearing or riverbank with existing assets or approved test library; compare root contact, species/variant diversity, gap patterns and real placement stability at fixed pose and walk.
B2 versioned field/library contracts, deterministic multi-tile boundary tests, shuffled job order, reentry, multiple seeds, clearance masks, stable identities and authored override tests; use synthetic fixtures if dependencies unready.
B3 consume Terra/Arbor/Aesthetica approved adapters, richer reference valley, biome transitions and coherent original rock/ground cover; compare near/far silhouettes and performance under identical traversal.
B4 expand regional palettes, habitability surfaces and stable discoverable descriptors, wildlife interaction only through existing contracts. No speculative ecology sim while blocked.

Return scoped changes, actual deterministic test digests and invalid cases, captures and performance metrics, example asset/placement manifests, exact Core integration requirements and rollback. Park per guide 44.

## 2026-12-19 · The Living Wilderness

Use [V5](55-VERDANT-II-ECOREGIONS.md) and the [event contract](58-VERDANT-II-INTEGRATION.md). Compose 0–5 cm deposits, 5–30 cm seedlings, 30–100 cm herbs, 1–3 m thickets, 3–10 m midstory, 10–25 m dominant trees and occasional taller specimens. Treat these as artistic layers. Preserve light wells, intentional sparse floors and wildlife routes. Report attempted, vetoed, admitted, registered and visible coverage after entry and return. Inspect empty pockets before increasing counts.

### Current comparison · Connected thickets

Keep [Sprays](https://github.com/Kgray44/The-Unwritten-Lands/blob/09339fda7be38d367436a5d22bac9437e615163b/docs/returns/Verdant/Biosphere/Sprays.md) experimental. Compare spreading foliage on existing roots against changed placement of the same assets, then evaluate a combined candidate. Favor connected patches at 0.5–3 m in suitable light gaps, forest edges, disturbed wood and regenerating stands. Keep walkable breaks, natural open understory, paths and habitat routes. Do not use the review camera to determine persistent placement.

Include grass, smaller plants, boulders, wind and lighting in the rendered review. Track displaced lower plants, early exclusions, native packed transforms and the full swept envelope. The offline Wildwood clearance surplus reached only 0.000000226 m. Recheck actual native clearance or decline that candidate. Inspect close occluders separately from useful screening at 5–20 m. Use [V5 regional identity](55-VERDANT-II-ECOREGIONS.md#regional-character) for a separately signed fresh Ridge trial. Verify old forests unchanged after travel.
