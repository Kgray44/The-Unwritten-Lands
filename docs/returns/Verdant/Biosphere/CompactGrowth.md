# Compact fir and birch groups

## What you will notice in the game

**Bower shrub display passed in Core's editor route. Compact trees remain an offline experiment.** No new controls or changes to existing saves. In Ridge BrushWalk, the pale Bluehill just downslope from the marked trunk has a fuller fork and more distinct leaf pairs. Bright grass still obscures the lower canes. Compare frames 32 and 45 in the original 1280 × 720 captures from `118-RidgeWalkBower133A` and `118-RidgeWalkBower133B`. The squirrel changes position, so a whole-frame difference would overstate the foliage effect.

Core took [Bower](Bower.md) into `b37df4f8`. The two Ridge passes match on 400 accepted Copse and 18,437 Brakes placements, IDs `fa7070064d25df32` and `f4364d7e86970d67`. At step 32 both use class 1, wind (6, 2), dry ground and two legs. The recorded foot positions differ by about 1.4 cm. All three `118-<world>WalkBloom133A` logs show four Bower models twice, with paired placement counts and IDs equal on return. No Windows package, human visual acceptance or motion performance result follows from these editor tests.

## Fresh mixed preview

**Hold native A39.** The small trees improve particular groups, with little change in independently sampled stands. V3 `c769e603` uses Arbor `6092fe51` and the complete [Survey133B](Survey133.md) replay. Preserve every initial disc, signed event, original A35 mount and subsequent proposal including closed plants. No writer, root substitution, habitat change, fallback removal or proxy. All actual approvals remain with Core.

| World | A35 | Groups | Fir / birch | Outside approach | Min prior or sibling gap | Additional plan bytes | Ordered receipt |
|---|---:|---:|---:|---:|---:|---:|---|
| Wildwood | 473 | 97 | 180 / 55 | 225 | 1.45 mm | 149,432 | `6a00907682947076` |
| High Corrie | 378 | 80 | 146 / 40 | 182 | 1.49 mm | 125,980 | `68be82eb2ecc5bdc` |
| Ridge, vetoed control | 494 | 69 | 121 / 43 | 145 | 2.79 mm | 154,516 | `e799c76675bc6303` |

The approach is 0 ≤ X < 144 and −48 < Y < 48 m. Minimum padded distances to the measured walk segments were 14.73 / 39.07 / 14.09 m. Clearance beyond the 15 cm swept lane radius was 0.198 / 0.166 / 1.855 m across 15 / 17 / 21 offers. The smallest stone clearance beyond the padded crown in Corrie was only 0.28 mm. Recheck native masks before accepting any row.

**Ridge fails the original five-event recipe.** The native `118-RidgeWalkFirst133B` refusal at key 1103724533 matches the dry 4 m replay. The first station (−125.04169, 52.40019) m overlaps a stone at (−122.87016, 52.72256), radius 2.32218 m. Including the lane radius, station overlaps were 276.85, 173.47 and 68.04 mm at 0, 1 and 2. Keep the whole denial. The five-event mask stayed fixed for comparison. Core subsequently matched the four-event, 206-part V6 preview twice at `e6399029`, `Site134A`, `d83e805d757882c0`. It grants nothing. The [new downstream control](ReleaseGrowth.md) is separate.

## Camera evidence

`CompactEyes.py` casts 360 azimuths at 1.25, 1.58 and 1.90 m against original level 1 triangles at rest, clipped by the dry ground profile every 25 cm. It compares A31 plus A35 against the same geometry with the added A39 groups. Count a ray only when foliage or wood beats the terrain within 20 m. Static alpha and geometry omit lighting, wind, rocks, lower plants, actual LOD changes and first-person occlusion. Optical estimates cannot prove a safe camera or navigable station.

The 300 samples include 32 arbitrary terrain and 16 independent stand eyes per island. Mean full-circle coverage on the stand sample increased just 0.058 / 0.191 / 0.029 percentage points. Only 1 / 4 / 1 of the 16 stand views gained coverage. None of the three original Stand eyes had an added plant within 20 m.

For the other 62 / 52 / 42 eyes, choose one viable off-route station near a family, then measure a 90° sector aimed at its centre. The strongest station per island is ranked by previously unblocked rays intercepted at 5–20 m. These local gains are deliberately selective. Eye coordinates are island metres including height. Pitch is zero.

| Island | Parent | Eye XYZ | Yaw | Baseline → with A39 | New 5–20 m rays |
|---|---|---|---:|---:|---:|
| Wildwood | 879415282445 | −33.5, 143.5, 58.1 | 101.778° | 14.81 → 18.52% | 10 / 270 |
| High Corrie | 999673689939 | −362.5, 48.5, 7.475 | −112.995° | 18.15 → 23.33% | 14 / 270 |
| Ridge, vetoed | 879413879813 | −200.5, −69, 35.98625 | −7.668° | 35.19 → 40.37% | 14 / 270 |

Ranking all islands together with centre-height ray count as tiebreaker places a second provisional Ridge station third. Parent 879412716053, eye (−235.5, −245.5, 20.58125), yaw −49.121°, rises from 31.85 to 35.56%. Neither Ridge station qualifies the revised V6 recipe.

## Integration and verification

- Construct `Woodland::CompactGrowth` with the resolved fresh early plan. Keep that plan, the world, all immutable parents and the completed floor alive. Call `Begin(postRights, earlyToken, matchingFreshPrefix)` only for a matching approved version with A31, A35, V6 and the final floor bound to the new token. Supply `Step(postRights, contact, budget)` with full live authority and whole-disc wildlife, water, rock, support and edit checks. Reject unknowns and invalidation. `Resolve(postRights)` borrows proposals only. Use existing grouped owners for any future accepted display.
- Up to 4,096 anchors, 32 fixed offsets within one broken sector per eligible parent, groups of two or three. The seed, trial domain, immutable parent cell and two station ordinals determine identity. No render input. The owner must distinguish the recipe and world. Ecoregions, local soil, moisture, wind exposure, shade and parent composition guide selection. The 0.52 grade test covers the entire scaled crown. Keep full 0.60 m radius plus 75 mm separation, 0.34 m roots, 0.1768 m relief, upright uniform scale 0.90–1.06 and class 1 HerbWind. No ordinary birch or spruce substitution.
- MSVC C++20 precise with warnings as errors passed. Add `BIOSPHERE_COMPACT` to the Survey133B fixture and provide its original `Offers.csv`. The run verified exact transforms and ordered IDs at one and 37 anchors per batch, stale and unknown rejection, independent overlap checks and all prior receipts. Run `python -B CompactEyes.py <Arbor root>` in the private output directory with Arbor sources at `6092fe51`. Keep its `CompactEyes.csv` and three `*MixedCompact.csv` manifests local.
- A39 forced-all-visible level 1 triangle counts are 845,375 / 672,722 / 585,236. The single idle CPU solve was unbenchmarked. Native frame time, rendering and stream residency remain unmeasured. The next useful comparison would reserve distinct mid-height cohorts before small herbs in a separate fresh recipe, with a capped displacement budget and valid V6 lanes. Preserve the older editions.
