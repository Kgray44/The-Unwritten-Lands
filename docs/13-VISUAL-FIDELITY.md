# Visual fidelity and environmental art

[Environment direction](05-ENVIRONMENT.md) · [Shared environmental state](15-ENVIRONMENTAL-SIMULATION.md) · [Performance protocol](14-PERFORMANCE.md)

**First test of beauty:** would someone stop halfway down the path to look at the water? Then keep walking. The view must hold together from the ground, around a turn, through a camera switch and in motion.

> **Forest review.** Use [the matched walk](80-FOREST-QUALIFICATION.md). Inspect bark, shaded grass and blue sky on approach, broken shafts during the turn and closure overhead. Reject broad luminous haze, crushed shade, missing crown mass and visible trails at normal speed. Compare off-route before recommending promotion.

## Radiance review in motion

Review [RQ01–RQ10](74-RADIANCE-QUALIFICATION.md) on the ordinary camera as relevant to the change. Compare a tracked hem and lead through acceleration, reversal and rest. For lighting, follow the same cloud opening from sky to ground and cross a forest shaft into shade. Review motion at normal speed before crops. Judge highlight texture, shadow separation, skin, UI and airborne density against matched controls. Separate SDR, physical HDR and owner judgments. See [Radiance](69-RADIANCE.md).

## Environmental fidelity initiative

The target is grounded cinematic natural realism in normal play. Look for the largest visible break in that illusion on each delivery. Give Fidelity room to propose and test one independent improvement while Core builds the next feature. Keep a working comparison material or actor, protect saved geography and author edits, and let Optimization measure the same camera path. Keep the evidence and any rejected approach in the [project record](STATUS.md). Carry the unresolved issue to the next assignment.

| Pass | Question to answer in Unreal |
|---|---|
| Coastal water | Can you see your legs and the slope of the seabed through moving water? Compare wave queries, the shore’s advancing and retreating foam, clipping and the cost of the water pass. |
| Forest structure | Do different ages, curved limbs, bark, needles, understory and bare patches hold up close? Check root anchoring, wind response, trunk collision and canopy light. |
| Ground and geology | Can players distinguish litter, moss, scree, wet sand and rock at walking distance? Separate material trials from changes that would need a new world version. |
| Air and weather | Does changing wind move grass, trees, clouds and swell at believable rates? Compare cloud shadows, distance haze, sunset, night and exposure from a clearing and a sheltered slope. |
| Accumulation and sound | Can the player hear shelter and see storm effects build up and recede over time? Review recorded sound separately from mixer state. |
| Discovery | Repeat across different seeds, weather and lenses. Test forest openings and naturally framed vistas. Preserve room for a later HUD-free photography mode. |

For Windward, add `-BalancedRoute` to the sunset shore test. Use `-CoastShots` for route stills or `-FrameAudit -csvGpuStats -csvCategories=GPUMem` for separate sprint timings. Never combine them. `-OriginalGrid` temporarily restores the coarse water mesh for comparison. The editor exits without saving the test overrides. Keep CSV files private. Review motion separately before making claims about shimmer, pop or exposure stability.

## The coastal walk

Choose one repeatable development seed with a sheltered clearing, exposed ridge and shore. Record the map, start transform, waypoints, heading, sun angle and weather profile. If the generator lacks one feature, use the available segment and mark the missing test. Keep the development route distinct from a player's undiscovered world.

| Stop | Inspect while moving | Failure to look for |
|---|---|---|
| Forest floor | Crouch near a trunk, then walk through a patch of grass | Floating roots, repeating color tiles, grass in boulders, foot sliding, black shadows |
| Canopy gap | Walk from shade into direct light, then turn back | Exposure pumping, white sky, flat foliage, leaf shimmer and shadow flicker |
| Ridge | Pan slowly across near branches and the horizon | Missing mid-distance detail, repeating mountain shapes, abrupt foliage changes, horizon seam |
| Cove | Descend diagonally toward the water and trace the edge | Foam painted across dry land, moving geometry without normal response, detached reflections |
| Return path | Face into the wind, turn away, switch views beside a rock | Camera penetration, sudden sound cuts, synchronized tree motion, weather resetting on view switch |

## Minimum visual acceptance

Use the [Lantern Hollow inspection table](135-LANTERN-HOLLOW.md#decisions-at-player-height) across the entire game. Pair the reference walk with matched control and candidate motion from the actual destination. Inspect boots, eye level, canopy and horizon in both cameras. Record gaps in off-route views, substitutions, material failures and owner judgment independently from functional success.

## Art direction by scale

- **Kilometers.** Compose broad ridges, valley openings and a legible coastline. Separate near silhouettes, middle ground and distant layers using atmospheric depth. Keep enough contrast to identify a destination across the water.
- **Tens of meters.** Cluster related species with clearings, canopy gaps and recognizable transitions from sheltered soil to exposed rock. Let moisture and slope affect material blending. Keep a traversable route through the vegetation.
- **Arm's reach.** Check real-world scale, surface roughness, contact shadows, rock edges, sand and soil transitions. Blend broad color variation with finer normals. Look down in first person before approving a ground surface.
- **Over time.** Vary branch stiffness and gust timing. Anchor roots, fade high-frequency movement with distance, and keep the broad motion visible. Wet surfaces should change roughness and color plausibly without turning every rock into a mirror.

## Lighting and motion pass

1. Establish an exposure reference in shade, open sunlight and facing the sun. Tune directional and sky contribution before grading. Check clouds and fog against the light direction. Keep the sky readable when leaving the forest.
2. Compare direct light, ambient fill, contact shadows and reflections independently. Move the sun to a low angle. Check for light leaks, missing contact and elongated shadow instability.
3. Drive wind, water, vegetation, mist and sound from the [same weather sample](15-ENVIRONMENTAL-SIMULATION.md). Check a sheltered and exposed location during the same gust. Preserve different response times.
4. Walk and sprint in both perspectives. Inspect motion at normal speed, then review a short recorded pan frame by frame for ghosting, crawling edges, popping and animation discontinuities. Record actual unsupported cases.
5. Review Balanced first. Inspect Performance for lost navigation cues and High or Cinematic for added detail. A core visual cue, such as where the ground meets water, must survive scalability changes.

## Native controls

Prefer material instances, light actors, editable curves, biome profiles, Niagara and MetaSounds parameters. Group controls by purpose with units, ranges, useful defaults and a reset path. Expose wind strength, gust response, canopy shelter, material wetness, foam reach, fog density and exposure where implemented. Document actual Content Browser paths. Keep shared parameter writes under one owner. Preserve hand-placed exceptions across preview regeneration.

## Return to Core

Supply a short before/after sequence from identical settings and camera positions, plus a second seed or weather state to catch tuning that only works in one scene. Include a change summary, exposed controls, changed paths, performance delta or **unmeasured**, visible tradeoffs, known issues and rollback. Preserve original captures without external color grading. Use screenshots for composition and moving footage for temporal claims. Never substitute a concept render for gameplay evidence.

When quality costs too much, first localize the cost. Try simplifying distant motion, reusing samples or narrowing expensive effects to the area where a player can see them. Compare again with Optimization on the integrated revision. Preserve the last good look until the tradeoff is understood.

## 2026-12-18 · Tangible playable progress

Select the largest visible break in immersion each iteration: terrain and vegetation distribution, shoreline/coast continuity, lighting/cloud/shadow transitions, atmospheric depth, coherent wind/rain and believable local audio. Review the same Five Faces and normal ridge-to-coast route using matched camera, recipe, preset and exposure; pair motion clips with stills for wind/water/weather. Fix the boot-area green reflection defect if reproduced; document the actual cause and matched before/after, not cosmetic concealment. Deliver small integrated improvements via Core rather than leaving them on a dedicated art map. See [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · The First Expedition expansion (current scope)

Living Landscape ([guide 36](36-LIVING-LANDSCAPE.md)) is the major scoped content expansion, while Fidelity remains Core's bounded visual review of immutable checkpoints. Review natural composition/reveal, region diversity, forest-floor richness, actual waterfalls, geology, spatial audio, wildlife, character/wardrobe, homestead and craft in motion; consult asset owner rather than competing writes. Visual quality and same-quality cost must improve in ordinary gameplay.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Engineering visual direction: original timber/stone/metal modules, realistic gears/shafts/belts/chains/rope, fitting proportions, visible water discharge, real lights, weathering and machine audio; all motion/active state from solved output. Fidelity can review a matched workshop route; no gratuitous rereviews of unchanged visuals.

## 2026-12-18 · Project Verdant

[Verdant](46-VERDANT.md) upgrades the actual environment assets and procedural pipeline, not just rendering. [Arbor](48-VERDANT-ARBOR.md) owns botanical creation, [Aesthetica](50-VERDANT-AESTHETICA.md) owns scoped material/rock/appearance work, [Terra](47-VERDANT-TERRA.md) terrain proposals and [Biosphere](49-VERDANT-BIOSPHERE.md) population proposals. Existing Fidelity remains bounded refinement on the same immutable slice; Living Landscape retains composition. Use [51](51-VERDANT-QUALIFICATION.md) matched five views, motion, Five Faces and neutral illumination. No cosmetic screenshot-only success or duplicate asset ownership.

## 2026-12-19 · The Living Wilderness

Use [V06–V15](59-VERDANT-II-QUALIFICATION.md) on the same revision as Optimization. Preserve off-route ground, upward views and blind biome comparisons. Inspect full silhouettes in gusts and the first seconds after return. Distinguish an artistic defect from a correctness failure and name the smallest useful comparison.
