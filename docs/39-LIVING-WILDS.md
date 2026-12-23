# 39 · The Living Wilds

Owner authorization, 18 December 2026. Active assignment under [The First Expedition](35-FIRST-EXPEDITION.md). See [the delivery log](STATUS.md) for actual availability.

> **Cover and movement.** Compare refuge, exposure and actual travel beneath [the new layers](78-LIVING-CANOPY.md). Check young stands and fallen wood against movement and escape. Preserve stable population identity and separate foliage concealment from collision.

## First playable route

Observe a small group of animals along the creek or cove. Let the player hear or see an animal before approaching. A startled animal should move to credible cover and return when it is safe.

## Integration

Own `Source/UnwrittenLands/Wildlife/`, corresponding isolated tests and original assets. Request a shared hook through Core. Use the `wildlife` role on the existing Unreal lease.

Derive habitat from actual ground, vegetation and water. Authority owns stable group identity and state. Update distant populations at bounded rates while preserving travel, time and threats. Keep calls, reflections and shadows relevant even while a flock is behind the camera. Expose target motion to Field Camera without granting a hidden map reveal.

## Evidence and follow-through

Observe the same group through morning, rain and moonlight. Approach, turn away, return and join a second observer. Record continuity, terrain and water contact, active counts, audio distance and the largest realization burst.

Progress from ambient groups to larger individual wildlife and aquatic habitat. Use Confluence depth and signed current for fish. Preserve a quiet exploration experience.

Return the exact revision, dependencies and activation, ordinary gameplay evidence, measured cost and rollback under [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md). Core publishes the combined build.

## Detailed design and milestone requirements

Owner-authorized, 2026-12-18. [35](35-FIRST-EXPEDITION.md) · [Landscape](36-LIVING-LANDSCAPE.md) · [Living Lens](27-LIVING-LENS.md) · [Confluence](33-CONFLUENCE.md) · [43](43-EXPANSION-INTEGRATION.md). Objective: the world feels inhabited, from a bird heard beyond the trees to truly behaving animals. No mandatory hunting, combat, taming or complete ecosystem gate.

### Species and habitat

Versioned species definitions: stable type ID, anatomy/rig and dimensions, movement modes, habitat suitability, time/weather activity, perception, behavioral state graph, social tendency, collision/interaction authority, audio, animation, original/licensed asset identities and LOD/approximation. Distinguish species ecology parameters from cosmetic random seeds. Living Landscape provides soil/vegetation/canopy, water/coastal exposure, terrain and habitat descriptor; Core provides weather, time, water and canonical collision. Activity depends on shelter, food availability if modeled, moisture/water, terrain, time of day, wind/rain and temperature/season where supported. Human presence and disturbance affects behavior where validated. Artificial habitats or missing inputs stay labeled. Stable spawn and population decisions from recipe and persistent history, not unrelated per-client random spawn waves.

### First visible ambient life

Start with seabirds over ocean and cliffs, woodland birds, butterflies in suitable meadows, fireflies near sheltered areas at dusk, fish in clear shallow pools/streams, other appropriate small creatures. Provide convincing flight, gliding, perching, swimming, coherent flocking/spacing, idle activity, weather/activity response and spatial sound. Use local lightweight decorative populations for noninteractive background only; distinguish them from authoritative animals that can be discovered, followed or physically encountered. Stable spatial/time seeds and bounded effects prevent conspicuous popping. Do not claim a true animal population or ecosystem from a cosmetic particle/flock loop. Audio follows real supported location/events; no universal birdsong in storms or underwater.

### Grounded animals and locomotion

Begin larger actual animals in parallel with ambient work: squirrels, rabbits, raccoons, deer and horses; other regional species may follow. Original or legal realistic meshes, anatomy and species-specific gait/pose/rig, terrain-aware feet, speed/inertia, balance, slope and jumping/climbing/swimming where anatomically meaningful. Avoid human movement logic simply disguised by a quadruped mesh. Develop behavior as bounded state machine/utility approach: idle/rest, forage/graze, investigate/curiosity, avoid/hide/flee, travel, social group, appropriate weather shelter. Vision/hearing or other species-specific perception queries with occlusion/distance and limited update frequency. No constant fleeing or unnatural repetitive motion. Test realistic approach/retreat, behavior recovery, ground contact, transition between habitat and activity, group spacing and obstruction.

Visuals include head/gaze, fur/feather silhouette/material, native animation, species-specific sounds, body/wind/wetness response as supported. Fish must remain in valid water, respect depth, obstacles and supported current velocity; surface/wave and visual flow may be approximated. Coordinate with Confluence for valid water and future physical interactions; no new water clock. Flight and fish motion are not a global high-resolution rigid-body simulation.

### Population and ecology

Begin regional population state/IDs and habitat sampling now; progressively implement resource availability, reproduction/succession, migration, population variation, predator/prey and food relationships when meaningful. Use explicit rules, bounds, event history and time; avoid instantaneous arbitrary population changes or pretending plausible spawn distributions equal full ecology. Predator/prey is ecological simulation, not authorization for mandatory player combat. Consider slow regional updates and stable population accounting; distinguish aggregate individuals from persistent interacting IDs, preserve transitions and correction, no duplicating animals after wake or save/reload.

### Living Lens and canonical truth

Separate S0 recipe/species definitions, S1 regional population/abstract state, S2 prepared representations, S3 resident assets, S4 active physical/behavior state, S5 rendered/animated/audio presentation. These are independent channels, not a strict linear visibility sequence. Player or server authority, collision, AI relevance, audio/shadow/reflection and ongoing external interactions can require activity behind camera. For abstract transitions preserve stable IDs, time/location bounds, behavior and RNG/event history; test continuous vs dormant, no sudden teleport near players, no duplicated animals, stable transition hysteresis. Authority can use union of player/relevant regions, not one viewport or per-client quality. Incidental tiny noninteractive ambience may be local but never impersonates shared gameplay wildlife. Bound ticks, pathfinding, animation, sound, mesh/texture residency and spawn churn. Measure cost at different player separations, density, camera/telephoto and memory pressure.

### Peaceful player integration

Observe, photograph, use binoculars, record genuine discoveries in Natural History, hear sounds or inspect tracks/signs when actual trail events exist. Coordinate Explorer's Journey and Wayfinder on species records, Field Camera on tracking autofocus and telephoto, Free Gaze on optical observation, Embodiment on appropriate voluntary interaction and pose. Do not force a dangerous or romantic encounter. Horses: begin body/gait/habitat and bounded riding feasibility (seat, safe mount/dismount, actual movement authority, player input/collision/camera and fallback) after basic candidate stable; no production-riding claim until verified. Later appropriate domesticated animal interactions, no mandatory taming systems.

### Milestones

Proposed Wildlife source/content roots, isolated native trials, stable species/habitat schemas under agreed contract; Core owns shared world/time/admission/save and package, Optimization relevance. Actual resource/test admission required.

| Slice | Visible proof |
|---|---|
| LW01 | Birds and small ambience along coast/woodland, audio/day/weather response |
| LW02 | Fish in valid water, butterflies/fireflies and local habitat coherence |
| LW03 | One grounded animal with realistic locomotion, rest/flee and collision |
| LW04 | Multiple species/gaits (squirrels, rabbits, raccoons, deer, horses) and habitat placement |
| LW05 | Persistent IDs, abstract-to-active transition, quiet-state/population model |
| LW06 | Group/food/shelter behavior and ecological events, honest limitations |
| LW07 | Journal/photography, tracking and bounded horse-riding feasibility |
| LW08 | Integrated matched sustained exploration, save and pair relevance |

Begin LW01/LW03 concurrently and integrate actual wildlife immediately when eligible. Show ordinary gameplay motion across regions, different times/weather and approach, stable unseen/return and pair; verify persistence, relevant physical behavior, cost/LOD and known limitations separately. Do not disguise synthetic animal model as a live ecosystem.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Wildlife and engineered structures share actual habitat/world overlays, clearance and authority. No camera-based loss of canonical animals or machines; future habitat interaction only where supported, no speculative work while blocked.

## 2026-12-18 · Project Verdant

[Biosphere](49-VERDANT-BIOSPHERE.md) and [Terra](47-VERDANT-TERRA.md) may provide versioned stable habitat/geography fields through Core. Wildlife retains species/behavior/identity, population/authority and existing tests. Do not create a competing vegetation ecology or duplicate geography; no off-camera population loss. Verdant dependencies defer only dependent tasks.

## 2026-12-19 · The Living Wilderness

[Relics](56-VERDANT-II-RELICS.md) proposes a socket. Wilds verifies approach, entrance, interior, blocked exit and retreat before enabling occupancy. Test a real rabbit refuge, climbing cavity or sheltered log with [V10](59-VERDANT-II-QUALIFICATION.md). Extend to nests, dens, worn crossings, bedding, grazed plants, feeding debris and future water habitats where supported. Preserve stable identity on return and distant observers. Cosmetic insects cannot duplicate interactive wildlife.

Keep the initial V10 demonstration tied to a single actual resident and its admitted entrance. Match habitat, body, route and visit IDs through retreat, shelter, emergence and return. An unrelated nearby refuge cannot establish use of a particular hollow. Retain a blocked exit and an unoccupied shelter as controls. Show appropriate signs of use such as worn earth or feeding debris. Continue above-ground escape safely while occupancy is unverified.

## Habitat over time · 22 December 2026

[Succession](Succession/README.md) links habitat changes to trails, nests, dispersal, dams and deadwood. [Silverfin](Silverfin/README.md) adds fish cohorts, observation and optional fishing. Promote a tracked animal once, reconcile its source population and preserve migration across a region change. A visual school of fish or a distant dam proxy cannot create harvestable animals or water.

## 22 December 2026 · Design · Repeated encounters and companionship

[Menagerie](Menagerie/README.md) extends a supported individual with temperament, learned associations, per-person relationships, household roles and optional training. A returning wild visitor can stay wild. Adoption preserves one identity across habitat and household ownership. Named companions never disappear with an ambient population budget. Preserve peaceful observation and test blocked access, retreat, unattended rest, mistaken recall and regional transfer using the [behavior protocol](Menagerie/Behavior.md).

## Birds over the outcrop

Eligible birds may search, circle with drifting air, flap or abandon a dying core. Compare a warming outcrop with the same place at dusk. Preserve species, energy and habitat decisions. A bird is a possible clue, never a compulsory marker for a pilot.

[Living Air · world responses](Weatherglass/Living-Air/Consumers.md)
