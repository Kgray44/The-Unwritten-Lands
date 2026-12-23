# 36 · The Living Landscape

Owner authorization, 18 December 2026. Active assignment under [The First Expedition](35-FIRST-EXPEDITION.md). See [the delivery log](STATUS.md) for actual availability.

> **Connected shelter.** Deliver the [meadow to clearing walk](78-LIVING-CANOPY.md#creative-targets-and-five-deliveries). Keep a reference off the trail. Prove where a distant landmark disappears and returns. Check protected corridors, then transfer to a generated river valley without narrowing water access.

## First playable route

Create a distinct landmark on the walk from meadow to cove. Use changes in canopy age, undergrowth, exposed rock and silhouette to guide the eye from the clearing to the water. Compare the same standing view and approach before and after.

## Integration

Own `Source/UnwrittenLands/Landscape/`, corresponding isolated tests and original assets. Request a shared hook through Core. Use the `landscape` role on the existing Unreal lease.

Take floor, soil, slope, canopy, exposure and water from the existing island. Keep decorative details anchored to the actual triangles. Give Journey a stable feature key. Coordinate any new ridgeline, valley, cascade lip or bed with Core before changing relief, collision or runoff. The first overlay leaves authored edits and old recipes intact.

## Evidence and follow-through

Check edge-on rock contact, grass roots, seams and distant silhouette through a reverse walk and a rapid camera turn. Compare the Five Faces from a fixed pose. Report worst tile work, resident bytes, shadows and collision readiness.

Extend through old forest and sheltered glades into upland pasture, gorges and waterfalls. Give dunes, beaches, sea cliffs, stacks and pocket coves different geology, exposure and vegetation.

Return the exact revision, dependencies and activation, ordinary gameplay evidence, measured cost and rollback under [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md). Core publishes the combined build.

## Detailed design and milestone requirements

Owner-authorized dedicated expansion, 2026-12-18. [35](35-FIRST-EXPEDITION.md) · [world](03-WORLD.md) · [environment](05-ENVIRONMENT.md) · [fidelity](13-VISUAL-FIDELITY.md) · [Confluence](33-CONFLUENCE.md) · [43](43-EXPANSION-INTEGRATION.md). Target design, not proof of existing content. Deliver dramatically different places in the ordinary world, not merely increased polygon/plant count.

### Experience and landscape palette

| Region | Form and sensory character |
|---|---|
| Highland Meadows | Rolling hills, tall seed grass, wildflowers, exposed stone, wind and broad views |
| Ancient Woodland | Mature tall trees, layered canopy, filtered light, exposed roots, deadwood, shade, ferns and moss |
| River Gorge | Rock walls, sloping banks, rapids, cascades, waterfalls, plunge pools and crossings |
| Golden Shore | Sand coves, dunes, coastal grasses, pebbles, shells, driftwood and tide pools |
| Stormward Cliffs | Weathered headlands, sea stacks, wave impact, deep shadow and exposed wind |
| Hidden Glade | Sheltered ponds, dense vegetation and filtered sunlight |
| Mountain Crest | Ridges, bedrock, talus, mist, panoramas and distant islands where geography allows |

These are regional possibilities, not seven fixed hand-placed levels or guaranteed landmarks per seed. Temperate coastal realism and quiet regions between striking moments. Spatial fields for elevation, slope/aspect, geology/substrate, soil, drainage, moisture, temperature, exposure, salt/coastal distance and canopy/light drive continuous suitability rather than abrupt biome boxes. Represent units and validity; if temperature, soil or succession are artistic proxies, label them. Different seed → coherent variation; same descriptor/version → same physical identity. New generator versions must be opt-in for prior saves, not rewrite the player's existing world. Existing authored exceptions remain protected.

### Procedural composition and discovery

Combine geomorphology and art direction with deterministic candidate scoring. Generate ridge/valley/cove/gorge/forest-gap candidates from sampled terrain and drainage; evaluate silhouette, horizon layering, visibility/reveal, diversity, continuity, accessibility and plausible physical location. Prefer multiple candidate regions, subdued transitions and rare special features. Use a bounded visibility sample and accessibility graph against canonical terrain for design evaluation, not permanent viewport-dependent geography. No forced player path, cutscene, identical canned composition or artificial scoreboard. Walking from forest to a clearing should reveal a mountain; following a stream should plausibly reveal a waterfall; cresting a ridge should reveal a coast; a narrow ravine should open into a valley; a coastal bend should reveal a sheltered beach. Hand-authored overlays are valid when explicit and seed-compatible.

Provide stable landmark descriptors to Explorer's Journey: canonical region key, type, bounds, anchor/approach, discovery conditions, version, approximate safe map presentation; do not leak full geography into local revealed maps. Core owns final terrain, descriptor, map and collider activation.

### Vegetation and surface library

Use original or licensed compatible assets, native editable data, material instances, PCG/instancing where useful. Build species/profile library with life stage, silhouette, dimensions, allowable substrate, moisture, slope, salt and wind exposure, canopy tolerance, spacing, strata, materials, seasonal/phenology flags if supported, motion parameters, LOD and fallback. Include:
- Multiple pine/spruce/conifers, birch and broadleaf species; saplings, mature specimens, irregular trunks, exposed roots, dead standing trees, fallen trees and broken branches.
- Moss, ferns, mushrooms, shrubs, litter/leaves/needles, twigs, embedded rocks, woodland ground cover.
- Different meadow grasses (tall seed stems, shorter grasses), wildflowers, reeds, dunes/coastal grasses, driftwood, pebbles and shells.

Use deterministic multi-scale clustering, competition/spacing and canopy influence, moisture/light gradients, sheltered vs exposed placements; avoid uniform random carpets, floating plants, repeated silhouettes and unnecessary collision. Optional slow succession studies, not fabricated dynamic ecology. Share habitat suitability with Living Wilds. Ground plants with actual floor queries and respect water/rock masks; keep transforms stable on reentry, preserve local environmental motion and indirect shadow/reflection contributors. Native scalable representations, no per-leaf RPC or unnecessary per-frame plant logic.

### Geology and water landscape

Author coherent bedrock formations, fracture/layer patterns, sedimentary cliffs, boulder fields, rock shelters and shallow caves, talus slopes, striated/coastal formations, sea stacks and natural arches with valid geometry, collision and safe paths. Use appropriate local substrate, erosion, coast and drainage relationships rather than scattered identical meshes. Caves/shelters require stable geometry, lighting and traversal before advertising access. Geological evolution is optional; version terrain deltas if simulated.

Coordinate water features with Core: cascades, small/large waterfalls, stepped rocks, receiving/plunge pools, rapids, tributaries, crossings, ponds, tide pools, rocky ocean channels, damp cliffs, mist/spray, wet rock and water-associated growth. A falling sheet is not a shallow-water heightfield; Core owns mass/momentum transport, validity, water contact and shared time. A first cosmetic waterfall should be explicitly visual, with no fake discharge. Do not silently change wading limits or terrain under existing structures. Use local spatial audio to hear water before seeing it: quiet pools, creek speed/rapids, falls, breakers, shore wash, wind through different vegetation, rain on surfaces and shelter. Couple sound, wetness, mist and motion to supported conditions.

Use [Stillwater’s shore brief](90-STILLWATER-SHORES.md) for Hidden Glade ponds and the [First Waters](92-STILLWATER-01.md) lake. Carry the actual bed, island, sheltered shore and outlet through the same valley. Share one impact and contact source with Confluence.

### Lighting, atmosphere and motion

Five Faces cover one physical world:
- Morning Stillness: valley fog, soft daylight, dew-like wet surfaces where available, birdsong.
- Golden Coast: warm directional illumination, long shadows, lit grasses/cloud layers.
- Passing Squall: moving rain curtains, cloud shadows, wet rock and changing sunlight.
- Ocean Tempest: wind-driven spray, powerful sea, low cloud and coherent vegetation response.
- Moonlit Waters: moonlit wave crests, stars, forest silhouettes and restrained reflections.

Investigate fog lifting, sunlight breaking through overcast, moving illumination on mountains and physically appropriate rainbows. Use actual shared weather/time and native material/audio systems; label approximations, avoid cutscene-only spectacle. Preserve exposure, settings and photographic behavior; no separate climate or renderer. Review motion, not only staged photos.

### Work allocation and immediate promotion

Proposed isolated roots Landscape under Source/UnwrittenLands and Content/UnwrittenLands; test maps and uniquely named tools. Inspect actual paths, request grants before shared terrain/map/material writes; Core owns generator and water authority, existing Fidelity owns scoped reviews and approved art paths. Coordinate all shared asset changes (including binary/map) with one writer. Native meshes/materials/PCG/Data Assets editable, provenance manifests and fallback preserved. Optimize assets with Living Lens: chunk/cell placement, reuse, screen/indirect relevance, HLOD/instances where validated, readiness, memory and streaming, no new physical identity.

| Slice | First visible result | Qualification |
|---|---|---|
| LL01 | Multiple real vegetation/ground-cover species and forest-floor richness | Walk/turn/return, deterministic placement, density/quality and cost |
| LL02 | Distinct scenic terrain and region transitions | Two seeds, dry spawn/traversability, matched paths and old recipe |
| LL03 | Coherent geologic landmarks and coast | Near/far silhouettes, collision, shelter/cave entry where supported |
| LL04 | Creek cascade or waterfall, pool and appropriate local sounds | View/motion, actual queries/contact, physical limits honest |
| LL05 | Richer Five Faces, rain/mist/light transitions | Matched fixed views and moving routes with actual settings |
| LL06 | Integrated landmark discovery and wildlife habitat | Ordinary discovery/observation, no visibility leakage or identity change |

Start LL01–LL04 concurrently where ownership permits; deliver a visibly better ordinary Windward landscape immediately as verified, without waiting for every region. Compare before/after with identical seed/recipe, controls, weather and profile where possible; new recipe/region differences must be labeled. Check frame pacing, vegetation readiness, water, old save, ordinary photo, new/continue and pair when relevant. Return actual captures, matched metrics, activation, costs, risk and rollback; no concept art as gameplay evidence.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Provide accessible, beautiful workshop/mill site and original timber, stone, metal materials and landscape context for functioning installations; no competing machine, placement or water authority. Coordinate native assets with Core and avoid placeholder-only landscape.

## 2026-12-18 · Project Verdant

[Verdant](46-VERDANT.md) builds on this active assignment. Living Landscape remains responsible for original scenic composition, native authored and already-assigned Landscape overlays, discovery landmark/route and region continuity. Terra owns new geological candidate creation, Arbor botanical assets, Biosphere ecological PCG, Aesthetica scoped environmental materials/assets; no duplicate pipelines or automatic transfer of actual existing code/assets. Core negotiates precise paths, carries forward in-flight work and admits individual improvements. Living Landscape leads scenic reference valley/five views as part of ordinary gameplay in collaboration with Core; use [51](51-VERDANT-QUALIFICATION.md), continue authorized useful independent work, otherwise park.

## 2026-12-19 · The Living Wilderness

Preserve scenic routes, authored grants, vegetation response and the single population writer. Connect open grass, layered shade and a bank on an uninterrupted walk. [V5](55-VERDANT-II-ECOREGIONS.md) supplies gradients, [V6](56-VERDANT-II-RELICS.md) proposes history, and [V7](57-VERDANT-II-ZEPHYR.md) responds to shared motion. Feed sound and cosmetic effects once per contact. Check a return from the opposite direction.

Compare the same stretch in both directions after a return. Show a fern yielding and recovering, dry litter scattering and a temporary ground trace from one contact. Use a wet negative control and preserve quiet periods after the player stops. Keep these responses on actual body or foot events and the same contact identity as sound, wildlife and Zephyr. Verify no double trigger or permanent scarring.
