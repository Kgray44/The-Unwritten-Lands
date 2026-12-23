# 46 · Project Verdant — environmental realism overhaul

Owner authorization · 18 December 2026. High-priority immediate expansion of The Unwritten Lands. Target design, not an implemented feature or release claim. The owner wants natural, exceptionally beautiful, nearly photographic playable landscapes, not stylized low-detail proxies improved only by lighting. Fantasy comes from the world's geography and discoveries, not cartoonish nature. Preserve peaceful exploration, real seeded geography, Unreal-native authorability, existing gameplay and one canonical world. Reference scenes are original, inspired by natural temperate mountains, not reproductions of commercial game scenes.

[Verdant II](54-VERDANT-II.md) expands the four tracks to seven and adds [V06–V15](59-VERDANT-II-QUALIFICATION.md).

> **Living Canopy.** [78](78-LIVING-CANOPY.md) sets [height and maturity](78-LIVING-CANOPY.md#tree-height-and-maturity) for a connected forest. Walk beneath a dominant crown, lose the ridge behind several layers, then find it again at a clearing. Retain young trees under the taller stand. Diagnose visible coverage before population changes. Use [79](79-FOREST-INTEGRATION.md) for current owners and first return.

## Visual baseline · 21 December 2026

[Lantern Hollow](135-LANTERN-HOLLOW.md) is Verdant's minimum quality across all biomes. Begin with installed and authorized professional art. Procedural systems choose, fit and connect it across the world. Prioritize uncovered ecological roles over rebuilding available assets. Apply the existing dependency and distribution checks per asset.

## Governing map

| Guide | Responsibility |
|---|---|
| [47 · Terra](47-VERDANT-TERRA.md) | Geological landforms, terrain resolution and environmental fields |
| [48 · Arbor](48-VERDANT-ARBOR.md) | Botanical asset creation, vegetation library and movement |
| [49 · Biosphere](49-VERDANT-BIOSPHERE.md) | Ecological procedural content generation and stable placement |
| [50 · Aesthetica](50-VERDANT-AESTHETICA.md) | Photoreal environmental asset pipeline, materials and appearance |
| [51 · Qualification](51-VERDANT-QUALIFICATION.md) | Reference valley, comparative evidence, budgets and incremental release |
| [52 · Launch playbook](52-VERDANT-LAUNCH.md) | Copy-ready assignments and addenda |

Read AGENTS, guides 03, 05, 06, 13, 15, 17, 24–29, 34, 36, 43–45 and this family according to role. Native UE 5.9 remains mandatory. Snapshot inspected at 38d60c69: Windward 104 editor evidence, 103 stated ordinary Windows Development package; existing Island/Horizon/Meadow, CoastLandform/Drainage/Roots, Hydrology/WaterQuery and LivingLandscape path, active Optimization and wildlife work. The .uproject associates 5.9; PCG is not explicitly enabled there. This is orientation, not proof of latest runtime state, exact APIs or absence of installed PCG/PVE modules. Discover actual engine support and plugin maturity; no engine upgrade or wholesale rewrite.

## Seven scoped assignments with Genesis Core

| Assignment | Own independently (proposed distinct roots until Core reserves actual paths) | Never independently own |
|---|---|---|
| V1 Terra | Verdant/Terra source, tests, tile/field authoring and experimental native content | Island/Horizon canonical activation, hydrology authority, save recipes |
| V2 Arbor | Verdant/Arbor source, tests, botanical definitions, original/approved vegetation assets | Placement population, canonical vegetation identity, shared materials/settings |
| V3 Biosphere | Verdant/Biosphere source, tests, deterministic candidate/placement evaluation and ecological profiles | Existing Landscape/Meadow writer, authoritative edits or wildlife simulation |
| V4 Aesthetica | Verdant/Aesthetica source, tests, approved non-botanical visual assets and material/appearance proposals | Default map, weather/time authority, Arbor vegetation mesh authoring, shared renderer settings |
| [V5 Ecoregions](55-VERDANT-II-ECOREGIONS.md) | Regional influences, ecological profiles, transition surveys | Placement, live weather, world identity |
| [V6 Relics](56-VERDANT-II-RELICS.md) | Disturbance groups, deadwood, decay and shelter proposals | Terrain edits, animal behavior, collision publication |
| [V7 Zephyr](57-VERDANT-II-ZEPHYR.md) | Local leaf, seed, insect, droplet and drift effects | Wildlife identity, water physics, climate authority |
| Genesis Core (existing) | Actual path grants, versioned interface admission, shared world, integration, one publication path | No new master chat or duplicate publisher |
| Living Landscape (existing) | Scenic composition/landmarks, original scoped Landscape work, coastal/river/forest route artistry and integrating already-assigned overlays with Verdant outputs | No duplicate Terra geography algorithm, Arbor library, Biosphere scatter or Aesthetica material pipeline; transfer exact work only by Core decision |
| Optimization Campaign (existing) | O00–O11 contracts, budget/profiling/streaming/relevance and evidence | No new isolated performance system or blanket visibility-based authority changes |

Use [58](58-VERDANT-II-INTEGRATION.md) for all seven branch, source, content, tool, test and return scopes. Core retains exclusive shared code, binary, map, plugin and configuration ownership. Use [60](60-VERDANT-II-LAUNCH.md) and [61](61-VERDANT-II-ADDENDA.md) for current assignments. Guide 44 prevails: complete finite real increments and stop if no further meaningful independently actionable work. No integration polling, mirror builds, duplicate audits or worktrees, speculative churn. One primary checkout/editor, shared Unreal lease, bounded caches, 30 GiB minimum/stricter owner floor, four managed package slots, player desktop priority. No separate publisher or build farm.

## Pipeline and contracts (proposals; Core reconciles existing APIs)

World descriptor/seed/version + authored overrides → Terra canonical candidate topography and geographic fields → existing Core Hydrology drainage/water/physical queries → Arbor native vegetation library + Aesthetica native asset/material library → Biosphere ecological placement proposals → Core admitted world/overlays → current Horizon/Living Lens/Adaptive Fidelity realization → ordinary game. Living Landscape supplies artistic composition, safe landmark/route and continuity. Journey consumes stable undisclosed-until-discovered landmarks; Wilds consumes habitat; Homestead/Ingenuity/Driftwood consume canonical terrain, substrate, clearance and water queries. No parallel clocks, collision, persistence, physics or network authority.

Shared data semantics: world ID, canonical recipe/version/digest, integer tile/region coordinates and bounds, coordinate system and units, explicit validity, revision/source/quality, authored overlay and stable IDs; stage-scoped deterministic sub-seeds; shared boundary samples. Terrain sample includes height/normal/slope/aspect/substrate/drainage/moisture/exposure and optional proxies with provenance; water comes from existing Core query and ledger. Library asset descriptor includes species/type/variant/stage, bounds, root/anchor, material/LOD/fallback, collision intent, wind profile, source/license/version. Placement candidate includes stable key, transform, footprint, species/asset key, field suitability and exclusions, revision and realization intent. Visual settings local; shared physical footprints, landmarks, resource identity, player modifications remain canonical. Tiled native data, pure deterministic fixtures and versioned adapters first; no fabricated shared interfaces. Core grants changes.

## Phases and immediate delivery

V0: targeted actual repo/engine/asset/style audit once; Core assigns shared dependencies, material/asset ownership, baseline reference screenshots and measurements, requested quality target per hardware/preset. Each specialist identifies existing work to extend and cheapest visible next result. Do not wait for a full audit or all four contracts to begin independent work.
V1: reference valley, matched Windward improvement (a textured rooted tree, rich forest-floor patch, coherent meadow, credible landform or material change) and five evaluation scenes. Use fixtures/known adapters in parallel; ordinary game visible integration as soon as qualifying.
V2: scalable deterministic terrain/geology/biome libraries, vegetation and asset coverage, multiple original regional variations, compatible world recipe evolution; no silent old-save alteration.
V3: continuous optimization/qualification across tiers, streaming/culling/LOD/instancing and genuine player control; expand coast/ocean, mountain, gorge, woodland and meadows while protecting water realism and traversal.

Progress prioritized immediately, alongside existing gameplay where independently actionable. No global completion gate. Preserve current working build; Core alone queues newer verified playable revisions, records actual controls/route/build/activation/limits per guide 34. Documents are not proof. Return compact exact branch/base/head, changed paths, relevant tests, captures, measured costs and limitations, admission dependencies, rollback, next incremental deliverable or park trigger.

## Research/dependencies

Evaluate only when directly useful: Gaea/other terrain design tools or DEM processing; UE PCG graphs, World Partition and PVE; Blender/original authored vegetation, licensed photogrammetry libraries (e.g. Poly Haven, ambientCG), elevation datasets such as USGS. Verify exact version, licensing, source/attribution, redistributability of raw and derived assets, size and native workflow before adoption; no paid purchase/install, experimental engine upgrade, restrictive assets or giant generated commits without owner approval. PVE is an asset creation workflow distinct from PCG placement; neither guarantees photorealism or universally improves performance. Standard Nanite and experimental Nanite Foliage are distinct; establish actual hardware/engine support and comparative fallback before production adoption. Epic references: https://dev.epicgames.com/documentation/unreal-engine/procedural-content-generation-framework-in-unreal-engine ; https://dev.epicgames.com/documentation/unreal-engine/procedural-vegetation-editor-in-unreal-engine ; https://dev.epicgames.com/documentation/unreal-engine/landscape-technical-guide-in-unreal-engine ; https://dev.epicgames.com/documentation/unreal-engine/nanite-foliage .
