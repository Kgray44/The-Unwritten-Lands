# Young woodland thickets with flexible leaf contact

## What you will notice in the game

**Source trial only. Keep the current world unchanged.** At the saved Wildwood position in `118-WildwoodWalkSolo136C`, screenshot 18 shows open ground above the grass and below the crowns. The new groups helped elsewhere, but would leave the view straight up the path open. The return log places the character at (47.71753, 3.46336) m. Twenty proposed stems from seven pockets lie within 20 m. The nearest is 11.67 m away behind the character. Just one is in the forward half plane and none is within 45 degrees of +X. This is an address check, not a projection of the player's exact camera.

The most useful change was establishing groups rather than admitting isolated extra shoots. Allowing only flexible tips to touch contributed **0.153 percentage points** to tree obstruction within 20 m on the 96 dense controls. The new recipe still falls short of a visibly enclosed forest across the three landscapes. Do not replace or backfill current saves. The Core Nurse overlay and the tentative-herb experiment are separate.

## Placement and support

Use V3 `55822225` on the isolated [Early135A control](FirstShelter.md). Take Arbor `3b565c3d` for `Compact.h`, `Pocket.h` and `ShootBands.h`. Arbor reports separate native asset pins `a8dc4c15` and `f32d2606`. There is no live consumer in this change.

* The initial 49,053 survey discs stay fixed. So do all 17 V6 groups (477 / 292 / 206 parts), the original 473 / 378 / 494 A35 positions and real overstory. The caller checks fitted water, live ground, stones, the entire 53-lane set and any other active rights. The trial regenerates only the still uncommitted downstream flora after placing groups.
* Each physical parent has eight seeded alternatives of 16 stations on a broken ring. Three to six connected shoots must fit or the alternative leaves nothing. Seed, parent cell and intrinsic ordinal determine identity before thinning. The ticket, display model, quality, candidate count, observer, queue order and camera never pick the address. The owner consumes parents in canonical order.
* Ecoregions closure and density, disturbance, exposure, soil moisture, shelter and local canopy shape pockets. High open-habitat weights protect clearings. Fir, white pine, yellow birch and beech compete on their own terms. Explicit codes are 113 / 114 / 314 / 315. No new physical body or habitat writer.
* Preserve upright uniform scale .90–1.06 with the .34 m support, .60 m full radius and .1768 m relief scaled together. Use the worst triangle grade over the whole moving crown, maximum .52. Keep a 2 cm scaled uphill seam. Trunks, certified older crowns, other groups and downstream masks still see their original holds. Older crowns may overhang only when their swept bands clear the entire incoming shoot and the root check passes.
* Within a new group only, each touching pair of closed height bands must clear the larger of wood A plus full B and full A plus wood B, with 5 mm extra. Protect each root against the other full crown plus 75 mm. Arbor protects whole twigs and proximal blades at every tier under wind. Only distal needle or lamina margins can overlap. The firm control requires full against full at the same heights. Potential overlap of two bounding envelopes does not establish contact between actual leaves.

## Portable result

**PASS** on MSVC C++20 /W4 /WX /Ox /fp:precise, with assertions and UE macro guards. With `BIOSPHERE_SPRAYS` in place of `BIOSPHERE_PRIORITY`, use the Survey133B, Site134R, event preview and Release134 fixture switches. `SprayStudy.inl` verifies both complete alternatives and a second flexible solve with work budgets 7 and 29. Every repeated ID, species, parent, position, scale, yaw, root and crown matched. Changed event stamp, mismatched survey, missing art, non-fresh input and stale policy tests reject. The site test independently checks all measurements and touching height pairs.

| World | Firm → tips | Groups | Fir / pine / birch / beech | Potential tip pairs | Beyond 100 m | Ordered pose receipt |
|---|---:|---:|---|---:|---:|---|
| Wildwood | 4,873 → 5,392 | 1,493 | 1,706 / 1,278 / 841 / 1,567 | 639 | 4,787 | `88b0282808b06555` |
| High Corrie | 1,816 → 2,027 | 566 | 722 / 502 / 308 / 495 | 204 | 1,791 | `5770e71b15d5a718` |
| Wildwood Ridge | 2,561 → 2,876 | 820 | 1,047 / 754 / 479 / 596 | 315 | 2,560 | `3e53777e7ad93822` |

| World | Closest wood to full | Closest root to full | Path edge margin | Derived plants before → after | Final receipt |
|---|---:|---:|---:|---:|---|
| Wildwood | 5.024 mm | 75.141 mm | 3.926 m | 63,490 → 58,521 | `71f661c34172b821` |
| High Corrie | 5.075 mm | 82.760 mm | 3.614 m | 42,307 → 40,635 | `7cc5251384f8b855` |
| Wildwood Ridge | 5.053 mm | 76.857 mm | 3.613 m | 56,561 → 53,971 | `2065068bccb541a8` |

Zero downstream intersections in the double precision replay. The smallest remaining excess above the required downstream pads in Wildwood was **0.000000226 m**. Never infer that compact native transforms will preserve that. Require a fresh check of the packed poses or decline the whole candidate. A native registration, streaming run and real frame cost for this trial are **NOT RUN**.

## Static sightlines

`SprayEyes.py` reads the Sprays136 exports, Arbor models, Dense134 holdout, Compact133 control and corrected Site134R control. All 264 control sites reproduced the original overhead and 20 m fractions. Use 360 horizontal bearings at 1.25, 1.58 and 1.90 m with actual rest meshes at level 1, opacity tests and dry terrain. Compare first visible tree before terrain. Neither competing grass and small plants nor boulders, wind, lighting and atmospheric effects are rendered. The result measures placement effects only.

| Dense eyes | A31 + first A35 | Firm groups | Flexible tips | Previously open rays newly blocked at 5–20 m | Gains at any depth to 20 m |
|---|---:|---:|---:|---:|---:|
| Wildwood | 39.991% | 42.101% | 42.179% | 0.969% | 30 / 32 |
| High Corrie | 27.951% | 29.447% | 29.554% | 0.509% | 25 / 32 |
| Wildwood Ridge | 33.817% | 36.406% | 36.681% | 1.079% | 30 / 32 |

On the 96 dense eyes, mean overhead coverage was 46.035% → 46.246%. Mean 20 m obstruction increased 2.218 pp and the median increase was 1.250 pp. Isolating the tip rule, the proportion of rays with a first hit strictly in the 5–20 m band moved from 25.925% to 25.967%. Soft spacing can change which later groups survive. Of 96 stations, 36 gained total obstruction and ten lost compared with the firm control. Twenty eyes had a new centre closer than 1.4 m, including six inside the largest possible swept radius. Across the remaining 76 the mean gain versus reference was 1.429 pp. The 24 lower-closure controls per world changed by +0.536 / 0 / +0.181 pp. These strata do not estimate island-wide cover.

Useful pockets for a future matched visual, contingent on actual footing and full clearance, are Wildwood (−186.625, 138.125), High Corrie (−34.625, −233.875) and Ridge (169.375, 110.125). Their additional previously open 5–20 m fractions were 5.09%, 1.85% and 3.89%. These are the strongest qualifying examples. The table covers all 96 eyes.

## Integration limit

Only the existing owner can supply a `Sprays::Ticket` after its complete accepted prefix, matching mesh set, live masks and immutable event list are known. A changed policy, site, art, ground, permission or external mask requires a new ticket and recomputation. `Begin` borrows the existing early layer. `Step` checks 64 survey discs or one bounded parent per quantum. `Resolve` remains unavailable until complete. Insert each full radius plus 75 mm once into the existing subsequent mask index. No new batch owner, save change or proxy path.

The three runs exercised 105,167 / 62,777 / 82,127 candidate stations and used 1.20 / 1.40 / 1.34 MB of additional plan storage. Initial holds with these groups were 23,892 / 18,100 / 19,676 of 32,768. Peak bucket occupancy before regrowth was 54 / 53 / 50 of 128. If uniformly forced visible, additional level 1 triangles would be 15,217,531 / 5,824,186 / 8,296,064. Even the farthest tier adds 2,165,985 / 805,254 / 1,145,418. This is a substantial cost exposure for modest average enclosure, compounded by displacement of lower plants. Keep the population isolated pending a less costly way of placing more actual leaf area at eye height.
