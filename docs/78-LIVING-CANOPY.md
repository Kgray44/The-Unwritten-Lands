# 78 · The Living Canopy

**High-priority Verdant and Radiance assignment · 21 December 2026**

[Physical Light](77-RADIANCE-III.md) · [Integration](79-FOREST-INTEGRATION.md) · [Acceptance](80-FOREST-QUALIFICATION.md) · [Addenda](81-FOREST-ADDENDA.md) · [Wilderness research](76-PROCEDURAL-WILDERNESS.md)

## What the player should experience

Cross a meadow, push past an irregular woodland edge, then look up. The crowns form a broken ceiling. A few shafts illuminate moss and young growth. The mountains disappear behind layers of foliage. For a stretch the player must navigate by a stream, a snag or the slope. A brighter gap opens ahead. Emerging into the clearing should feel like finding a place.

A dense roof can shelter a relatively open floor. A recent disturbance can leave the sky open over an almost impassable thicket. Preserve both conditions, the transition between them and regional differences. Never use blanket fog, extra collision or a universal crown scale to simulate enclosure.

## What we measured

The [Wildwood placement rule](../Source/UnwrittenLands/Verdant/Wildwood.h) varies the original stem scale from 0.90 to 1.06. On the [recorded stand](STATUS.md), 5,502 of 8,922 trees used form 101, about 62%. [Arbor](../Source/UnwrittenLands/Verdant/Arbor/Stand.h) calls that form a young adult. The 4.67 m trunk proxy describes collision. Its top is well below the needles.

At revision `fd1b591ef`, the [authoring recipes](../Tools/Verdant/Arbor/StandTable.py) give these heights above the ground pivot. The last column uses a **1.80 m reference person**. The standing explorer still needs a native measurement.

| Species and base form | Code | Full-detail tip | Reference heights |
| --- | ---: | ---: | ---: |
| Red spruce · Spire | 101 | 11.15 m | 6.2× |
| Red spruce · Gale | 102 | 9.85 m | 5.5× |
| Red spruce · Break, damaged | 103 | 8.55 m | 4.8× |
| Sugar maple · Vault | 202 | 11.78 m | 6.5× |
| Sugar maple · Reach | 203 | 9.89 m | 5.5× |
| Paper birch · Lantern | 302 | 13.91 m | 7.7× |

To reproduce, run this Python from `Tools/Verdant/Arbor`. The pivot excludes buried roots. The calculation also excludes wind padding and instance scale.

```python
from StandTable import RECIPES

for code in (101, 102, 103, 202, 203, 302):
    recipe, form = RECIPES[code]
    mesh = recipe.model(form, 0)
    metres = max(point[2] for point in mesh.points) / 100
    print(code, form, f"{metres:.2f} m", f"{metres / 1.8:.1f}×")
```

These are base models. The [shipped maple selection](../Source/UnwrittenLands/Verdant/ForestAssets.h), slope variants and spruce replacements can differ. Measure the rendered trees in [guide 80](80-FOREST-QUALIFICATION.md#compare-tree-size-before-lighting) before drawing conclusions about an entire valley.

At [the Bend](STATUS.md#at-the-bend), the earlier editor trial measured 52.20%, 60.54%, 59.67% and 42.34% adult cover at the four mature stops. At stop four one connected opening still occupied 56.98% of the 25° cone. Preserve those observations as a historical comparison. Repeat on the current build with the same mask.

## Tree height and maturity

The player should have to tip their head back to find the tops of old trees. On a productive slope a younger spruce can stand entirely under a maple crown. A few tall survivors should be recognizable from the opposite hillside. On an exposed ridge the same species can stay short and wind-shaped.

| Growth stage or role | Proposed height above ground | Where to try it |
| --- | ---: | --- |
| Seedling | 0.1–1 m | Recent gaps and suitable seed beds |
| Sapling | 1–5 m | Patchy recruitment and edges |
| Young tree | 5–12 m | Developing cohorts and sheltered understory |
| Intermediate tree | 10–18 m | Below dominant neighbors, often using existing forms |
| Mature hardwood | 18–30 m | Productive mixed forest and sheltered valleys |
| Mature evergreen | 18–28 m | Connected spruce interiors on suitable sites |
| Exceptional old growth | 30–40 m | Long-lived survivors where roots and exposure permit |
| Rare monumental specimen | 40–50 m | Optional artistic landmark for a suitable species and site |

Start one mature trial with **25% young, 30% intermediate, 40% mature and 5% exceptional** among established standing trees. Count each tree once by cohort, even where heights overlap. Track seedlings, saplings and deadwood separately. Monumental landmarks have no required share. Height alone cannot establish age. Vary cohorts with species, soil depth, drainage, light, slope, exposure and disturbance history. Do not distribute the same mixture across the world.

**Why width matters.** For a horizontal crown disc of radius `r` centred a distance `h` above the eye, angular width is `2 × atan(r / h)`. Raising a fixed-width crown can expose more sky. Doubling its radius quadruples its projected area before overlap. Real crowns have holes, depth and neighbors. Test the visible gaps, the sheltered ground and the tree beside the player separately.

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

Give an older tree a wider buttress, believable taper, heavier primary limbs, subordinate forks and dead lower boughs. Grow branch networks and leaf clusters while retaining species-scale leaves, needles and bark grain. Compare a broad crown and a height-only control where useful. Test crown reach in the direction of the largest gap. Never bridge it with a floating layer, camera-facing roof or opaque backdrop.

## Build the stand in layers

| Layer | What establishes it |
| --- | --- |
| Emergent trees | Rare survivors that break the skyline and remain recognizable on return |
| Dominant canopy | Neighboring crowns intercept direct sunlight and leave irregular shafts |
| Intermediate canopy | Retained 8–15 m forms and other established trees occupy real openings at different heights |
| Subcanopy | Suppressed and shade-tolerant successors respond to local gaps |
| Understory | Patchy saplings, shrubs, ferns and young growth screen selected sightlines |
| Forest floor | Moss, litter, needles, fungi, soil, stone, exposed roots and fallen limbs respond to shade and moisture |

Give comparable slopes different histories. Compare old growth, second growth, former meadow, windthrow, competition deaths, gap recruitment, advancing edge, a wet riverbank and exposed cliff survivors. A break in the canopy changes light, soil conditions, establishment, deadwood and shelter as one event. The fallen adult cannot remain an intact overhead caster. Preserve refuges, movement corridors and useful openings. Keep visual stem density, actual collision and ecological occupancy separately inspectable.

## Creative targets and five deliveries

These **21 December creative targets** replace the earlier closure bands in the Verdant guides for new comparisons. Use [guide 80](80-FOREST-QUALIFICATION.md#measure-stand-sky-and-sight-independently) and [V06–V15](59-VERDANT-II-QUALIFICATION.md). Assign the intended experience before sampling. Use the 25° upward cone for this table and report full-hemisphere observations separately. Judge a stretch of walk, including outliers, rather than imposing the same threshold at every footstep.

| Intended setting | Overhead foliage and branch closure |
| --- | ---: |
| Open meadow | 0–10% |
| Forest edge | 30–55% |
| Open woodland | 45–65% |
| Ordinary forest interior | 70–85% |
| Mature dense forest | 85–95% |
| Exceptional evergreen pocket | 90–97% |

Mixed species and regeneration describe the stand independently of these settings. A dense thicket can grow below a large windthrow gap. Preserve intentional openings at streams, trails, cliffs and lookouts. Track the largest connected opening and the length of uninterrupted shelter alongside the distribution of cover.

1. **Dense mature evergreen.** Deliver the first connected interior under overlapping spruce, with shaded litter, moss, fallen limbs, varied ages and light through a few real openings. Preserve a route out.
2. **Mixed Golden Woodland.** Add spreading hardwoods and intermediate crowns. Pair the white-trunk approach with the angled sun view in [77](77-RADIANCE-III.md). Test transmission, cool shade and airborne material in motion.
3. **Regeneration.** Follow a disturbance into clustered young trees. Make the path harder to read without turning every leaf into a collision wall. Check camera, crouch and escape in both directions.
4. **Meadow to clearing.** Walk from open ground through the irregular edge, interior and a second opening without a jump. Demonstrate changing sky, sight distance, air, shelter, sound and adaptation.
5. **River valley.** Transfer the approach to an eligible generated bank, overlooking cliffs, river and falls. Keep spill paths, erosion, wet ground, habitat, mist and traversable access intact. Test the separately lit survey independently, then connect to the [continuous walk](76-PROCEDURAL-WILDERNESS.md#one-continuous-walk).

Record the smallest repeatable improvement and make it playable independently. Multiple forest types, generalization across seeds and a full continuous walk remain separate claims.

## Preserve the ceiling in motion and at distance

Measure rendered occupancy through LOD transitions, approaching and receding. Check cutout mips, branch width, silhouette-preserving simplification, bounded wind displacement, HISM cluster visibility, shadow caster distance, streaming, impostor coverage and any applicable Nanite or ray representation. Check the shadow of a tree just outside the view. Scale leaf detail, animation update cost, material complexity and distant representation before opening holes in the roof. Keep nearby solid wood, anchor positions, hydrology, habitat and co-op state independent of the observer.

## A quiet floor under moving crowns

Retain physical vertical structure independently of crown rendering and shadow quality. Measure above the crowns, beneath the same trees and at a gap at one instant. A bright patch from display adaptation cannot create a convective source.

[Living Air · local flow](Weatherglass/Living-Air/Flow.md)
