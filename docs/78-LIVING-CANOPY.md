# 78 · The Living Canopy

**High-priority Verdant and Radiance assignment · 20 December 2026**

[Physical Light](77-RADIANCE-III.md) · [Integration](79-FOREST-INTEGRATION.md) · [Acceptance](80-FOREST-QUALIFICATION.md) · [Addenda](81-FOREST-ADDENDA.md) · [Wilderness research](76-PROCEDURAL-WILDERNESS.md)

## What the player should experience

Cross a meadow, push past an irregular woodland edge, then look up. The crowns form a broken ceiling. A few shafts illuminate moss and young growth. The mountains disappear behind layers of foliage. For a stretch the player must navigate by a stream, a snag or the slope. A brighter gap opens ahead. Emerging into the clearing should feel like finding a place.

A dense roof can shelter a relatively open floor. A recent disturbance can leave the sky open over an almost impassable thicket. Preserve both conditions, the transition between them and regional differences. Never use blanket fog, extra collision or a universal crown scale to simulate enclosure.

## Diagnose before changing the population

Start with [guide 76's separation of causes](76-PROCEDURAL-WILDERNESS.md#separate-the-causes-of-a-sparse-forest). Freeze the adult roster, seed, weather, sun and camera. Record paired route and off-route locations before viewing results.

| Symptom | Isolate the cause | First independent change to test |
| --- | --- | --- |
| Plenty of mature stems, open sky | Compare crown width, live depth, internal holes, masked needle coverage and tier bounds | Change one crown family on the same adults |
| Crown estimates are high, rendered cover is low | Inspect leaf masks, mips, distance tiers, culling, bounds and shadow proxies | Repair the first tier where cover disappears |
| Empty eligible sites | Identify first rejection, spacing, terrain suitability, density cap, reserve and competition | Relax only the demonstrated excessive exclusion while preserving contacts |
| Path is open but nearby ground is dense | Compare route, spawn, interaction and camera exclusions with displaced samples | Narrow accidental clear corridors while preserving safe access |
| Sky is closed but distant landmarks dominate | Separate near brush from missing middle-distance stems, boughs and regeneration | Test clustered young cohorts and subcanopy independent of overstory |
| Good visible closure, washed-out ground | Compare sunlight visibility, shadow occupancy, skylight, air and exposure | Use [77](77-RADIANCE-III.md) before planting more trees |

## Grow a convincing crown

Arbor owns the geometry and tier contract. Begin with an existing dominant spruce and a broadleaf family. Vary trunk-to-crown proportion, spread by direction, live crown height and depth, branch age and density, primary limb reach, secondary and tertiary branching, tapered tips, sag, dead lower limbs, storm losses, needle sprays and leaf clusters. Retain visible mass inside silhouettes with believable holes and contact between neighboring foliage. Keep joints connected in motion.

Compare open-grown, edge, dominant, suppressed, old and damaged specimens on the same site controls. A hardwood can reach sideways over a clearing. A suppressed spruce may retain a narrow crown under an older one. Repeated uniform outlines or a round ball of leaves fail the test.

Biosphere supplies bounded neighborhood competition and establishment evidence. Trial light-seeking growth, apical dominance, gravity, prevailing wind, slope, soil moisture, snow loading and breakage as limited generation inputs. Compare directional light samples or bounded space colonization against a cheaper asymmetric crown. Conserve a species- and age-dependent growth budget. Allow asymmetry, crown displacement, self-pruning, interlocking foliage and species-appropriate crown shyness. Distinguish soft competition from hard trunk, root, support and gameplay clearances. Avoid an exclusion ring around every crown.

Use stable IDs, sorted neighbors, reproducible random streams, deterministic tie breaks and enough neighboring cells for seam agreement. Cache bounded results or reusable forms. Keep continuous per-tree biology out of the frame loop. Confirm forward, reverse and unloaded-neighbor generation. Preserve physical attachment points and signed recipe identity under [79](79-FOREST-INTEGRATION.md).

## Build the stand in layers

| Layer | What establishes it |
| --- | --- |
| Emergent | Rare surviving veterans above the surrounding cohort |
| Main canopy | Connected dominant crowns with gaps bounded by real branch structure |
| Subcanopy | Smaller mature trees and shade-tolerant successors filling selected gaps |
| Understory | Patchy saplings, low boughs and shrubs, including middle-distance screening |
| Herb and shrub cover | Ferns, grasses, flowers and seedlings responding to light, exposure and moisture |
| Forest floor | Moss, litter, needles, fungi, exposed soil, stones, roots, branches and decaying wood |

Give comparable slopes different histories. Compare old growth, second growth, former meadow, windthrow, competition deaths, gap recruitment, advancing edge, a wet riverbank and exposed cliff survivors. A break in the canopy changes light, soil conditions, establishment, deadwood and shelter as one event. The fallen adult cannot remain an intact overhead caster. Preserve refuges, movement corridors and useful openings. Keep visual stem density, actual collision and ecological occupancy separately inspectable.

## Creative targets and five deliveries

Carry forward [guide 59](59-VERDANT-II-QUALIFICATION.md). These are artistic hypotheses for sampled **foliage and branch closure**. They are neither universal ecological constants nor pass limits for every point.

| Stand | Initial range |
| --- | ---: |
| Open woodland | 25–45% |
| Mixed woodland | 50–75% |
| Mature forest | 70–90% |
| Dense evergreen | 80–95% |
| Dense regeneration | 70–95% |

A sapling patch may instead obstruct forward vision under an open gap. Report that result in the appropriate stratum. Do not relabel an open sample after seeing it. Retain clearings and outliers in the record.

1. **Dense mature evergreen.** Deliver the first connected interior under overlapping spruce, with shaded litter, moss, fallen limbs, varied ages and light through a few real openings. Preserve a route out.
2. **Mixed Golden Woodland.** Add spreading hardwoods and intermediate crowns. Pair the white-trunk approach with the angled sun view in [77](77-RADIANCE-III.md). Test transmission, cool shade and airborne material in motion.
3. **Regeneration.** Follow a disturbance into clustered young trees. Make the path harder to read without turning every leaf into a collision wall. Check camera, crouch and escape in both directions.
4. **Meadow to clearing.** Walk from open ground through the irregular edge, interior and a second opening without a jump. Demonstrate changing sky, sight distance, air, shelter, sound and adaptation.
5. **River valley.** Transfer the approach to an eligible generated bank, overlooking cliffs, river and falls. Keep spill paths, erosion, wet ground, habitat, mist and traversable access intact. Test the separately lit survey independently, then connect to the [continuous walk](76-PROCEDURAL-WILDERNESS.md#one-continuous-walk).

Record the smallest repeatable improvement and make it playable independently. Multiple forest types, generalization across seeds and a full continuous walk remain separate claims.

## Preserve the ceiling in motion and at distance

Measure rendered occupancy through LOD transitions, approaching and receding. Check cutout mips, branch width, silhouette-preserving simplification, bounded wind displacement, HISM cluster visibility, shadow caster distance, streaming, impostor coverage and any applicable Nanite or ray representation. Check the shadow of a tree just outside the view. Scale leaf detail, animation update cost, material complexity and distant representation before opening holes in the roof. Keep nearby solid wood, anchor positions, hydrology, habitat and co-op state independent of the observer.
