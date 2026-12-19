# Forest sightlines and the four-event Ridge preview

## What you will notice in the game

**Offline only. Hold both new population options.** [Bower](CompactGrowth.md) improves the readability of a close shrub in Core's editor. Neither the compact companion trial nor the separate midstory trial below produced broad woodland enclosure. No activation, new controls, change to older saves or native timing claim.

## Confirmed Ridge input

The prior five-event control is ineligible for use. Native Site134A at `e6399029` found the same four complete events on both visits. V6 `5c513f3c` supplies a separate fresh packet, one arch and three logs. Biosphere `6bd9e1b6` opens that packet, proves the obstructed entrance absent, checks the exact ordered 206 remaining parts, refuses crossed receipts and reruns every dependent pass. Never drop a part locally or apply a changed packet over a saved edition.

| Stage | Ridge receipt | Result |
|---|---|---|
| Original 16,100 discs | `217c4cba6137bbe3` | Exact Survey133B inputs |
| V6 event set | `d83e805d757882c0` | 4 groups, 206 parts |
| Bound prefix | `7323111f72b7c181` | Native proposal only |
| Original A35 | `8071c7f370cb864e` | 349 Steeple, 100 Curtain, 45 Gilded |
| Through A35 | `de86a95104492b8e` | No original midstory changes |
| Through all lower growth | `60d624dceee452e0` | 56,561 accepted. No crossings |

Brakes increased by two to 16,654 of 16,658, ordered receipt `55b8049021fae00a`. The other five lower receipts match the old comparison. This supersedes only the **Ridge baseline** used for future experiments. Wildwood and Corrie retain their [existing coupled controls](Survey133.md).

## Community trial

`908264f6` reserves extra A35 trees after the accepted canopy, original lower inventory, event claims and first growth. This occurs before regrowth, Copse, juveniles, dry shade and both Brakes layers. All earlier discs remain present. These results exclude A39 entirely.

The V5 revision 1 community density and closure targets gate colonization. Young stands, broken branches and storm damage favour regeneration. Correlated 37 m stands and 11 m gaps reduce establishment below mature crowns. The meadow, clearing, marsh, alpine, dune and rocky shore shares reduce the target. Local solar exposure, moisture, shelter and accepted parent composition bias fir, hemlock and birch. Slope, support, the full swept envelopes, physical root holds and earlier exclusions still have final veto.

| Map | Original A35 | Extra fir / hemlock / birch | Under crown bounds | Over 100 m from origin | Later plants, control → trial | Final trial receipt |
|---|---:|---:|---:|---:|---:|---|
| Wildwood | 473 | 199 / 83 / 22 | 244 | 280 | 63,490 → 63,040 | `1b8befc349292840` |
| High Corrie | 378 | 90 / 37 / 2 | 103 | 124 | 42,307 → 42,117 | `7cbb71883f25196b` |
| Ridge | 494 | 134 / 39 / 4 | 144 | 150 | 56,561 → 56,317 | `08a2d81582b228c8` |

The replay checked 1,430,011 stations, including 756,110 crown or root-space vetoes. It accepted 610 extra trees with zero prior or downstream crossings. The lower total declined by 884. Extra resident planner allocations were 1,496,168 / 1,086,332 / 1,360,360 bytes excluding the original plans. Forced level 1 totals for the **additional** trees were 968,924 / 422,102 / 587,812 triangles. These counts do not measure visible draws. The tests ran at idle priority alongside variable workloads. No FPS or frame-time conclusion.

## Held-out geometry

Select 32 sites per map with closure target ≥0.65, 32 with 0.38–0.65 and 24 below 0.38. The first two sets require at least three mature proxy neighbours in 10 m. Sample off-route dry sites over 100 m from arrival, at least 24 m apart, before scoring any new candidate. Never reselect a site to improve the result. Two dense eyes fall within 1.4 m of an added tree and remain in the sample.

Compare actual static level 1 triangles and masks on identical signed poses at three heights and 360 azimuths per eye. The top measure casts 1,600 vertical rays across 16 × 16 m, counting only geometry above local eye level. Horizontal cover counts a ray reaching a tree before the terrain and within 20 m. The last column counts newly intercepted rays with a first tree at 5–20 m as a fraction of **all** rays. Held-out geometry omits wind, live lighting, rocks, lower plant occlusion, dynamic detail changes and viewer motion.

| Dense stratum | Overhead cover | Horizontal cover ≤20 m | New 5–20 m intercepts |
|---|---:|---:|---:|
| Wildwood | 54.23 → 54.39% | 39.99 → 40.65% | 0.269 pp |
| High Corrie | 39.37 → 39.45% | 27.95 → 28.28% | 0.124 pp |
| Ridge | 44.50 → 44.61% | 33.82 → 34.38% | 0.307 pp |

Only 36 of 96 dense eyes gained a newly blocked ray in the 5–20 m interval. Two of the 96 reached 70% overhead cover. Actual cover and community target diverge even before the trial. Increasing attempts in the same residual space would spend preparation and geometry budget for a weak effect. Prefer more real foliage inside approved lower branch envelopes. A change in priority before the initial nonstructural herb inventory requires a separate fresh recipe with Core, V6 and explicit displacement limits.

## Reproduction and gates

Use the [Survey133B fixture](Survey133.md), MSVC C++20 precise with assertions, and add `BIOSPHERE_SITE134`. Supply the separate V6 `Ridge-FreshClaims.txt`. For the control add `BIOSPHERE_RIDGE134_ONLY`. For the isolated all-map variant instead add `BIOSPHERE_RELEASE134` and the full original 53-row `Offers.csv`. Do not combine with `BIOSPHERE_COMPACT`. Run `python -B ReleaseEyes.py <Arbor source> <Survey133B control> <Site134A control>` beside the new trial CSVs and height grids. The tested art source was Arbor `6092fe51`, using A31 and A35. Keep local `BeltFloor.txt`, `ReleaseCoverage.csv`, `*MixedDenseOnly.csv` and `*MixedPreviewBounds.csv`.

`Woodland::ReleaseGrowth(first)` borrows a completed early plan. Supply the original prefix token, a distinct immutable fresh token and count of retained discs through A35 to `Begin`. Each `Step` unit processes one parent with at most 64 immutable stations. Supply all external exclusions and current permissions. Reject unknown coverage, overflow or stale plans. Only after successful `Resolve` could a caller retain the extra discs and rebuild every downstream layer. No display, gameplay, save, network or live permission is issued by this study.
