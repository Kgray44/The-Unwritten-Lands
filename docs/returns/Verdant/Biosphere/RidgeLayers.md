# Ridge at different eye heights

The private comparison uses **the adult lists only** for the change of edition. The separate existing midstory and short woody arms are diagnostics on the original Ridge. No grant, opening or walk was transferred. Neither a new edition nor Sprays is enabled.

## Reproduce

Run `python -B Tests/Verdant/Biosphere/RidgeLayers.py <Arbor-root> <Sprays136> <RidgeLineage.csv> <Stations.csv>` from the Biosphere checkout. Use the Arbor recipes at `9d7bf57a`, Line144S and V5's original V15 station tape. Despite the folder name the reader opens no Sprays candidates. It verifies all nine source files, independent ordered adult receipts, route continuity and terrain intersections. The CSV goes to stdout. Assertions must remain enabled.

The 903 data rows contain 31 old and fresh Ridge probe pairs, two separate lower vegetation arms and a Wildwood reference at five starter positions. The recorded CSV with LF endings has SHA256 `764fbb96d965435fdea051f1d6614e704474be1f1e219797470a0fb95d52a8e0`. The signed Ridge controls have 8,094 and 7,374 trees. All ordinary and fresh grants remain separate. The 276 A35 late stems and 1,654 tangent mounts are from the original island. The woody subset uses LowCrown at 441/443, Underspray at 442/444 and Bower at 521–524. Those layers are independent additions to the same adult baseline. No joint occupancy, ferns, loose litter, full herb census or ground displacement on the fresh island is inferred.

## What changed

The starting direction agreement with Wildwood fell from **37.51% to 3.30%** at the 1.58 m eye. This is the mean across five fixed +X samples at 16 m spacing. Count the intersection of bearings meeting a plant on both worlds within 1 m of the same depth, divided by their union. Both worlds keep their own terrain. Shared sky or ground earns no agreement.

These numbers compare ordinary → fresh at 1.58 m. Each survey uses 360 bearings per position. Far counts first visible plant hits from 5 to 20 m inclusive. The leaf-only column excludes opaque wood and credits no leaves behind wood. Open requires no terrain or plant through 20 m. Sky is the unblocked share of the 90° square zenith lens. Arc is the mean longest contiguous open angle around each eye. The last column charges the full level-one geometry in the local square enlarged by each crown, averaged across positions.

| Group | Positions | Far | Far leaves | Open | Sky | Arc | L1 triangles, thousands |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Start | 5 | 253 → 219 | 78 → 43 | 422 → 461 | 80.2 → 86.0% | 31.4 → 35.0° | 422 → 358 |
| Primary named | 5 | 428 → 378 | 282 → 240 | 621 → 684 | 57.2 → 70.5% | 45.6 → 57.2° | 504 → 471 |
| Holdout named | 5 | 294 → 316 | 199 → 215 | 619 → 613 | 50.6 → 55.0% | 73.8 → 72.4° | 373 → 325 |
| New holdout midpoints | 8 | 677 → 582 | 398 → 365 | 894 → 960 | 46.2 → 45.3% | 30.6 → 45.1° | 454 → 406 |
| Every fourth original dense station | 8 | 714 → 685 | 442 → 392 | 1,003 → 1,011 | 40.9 → 34.1% | 26.9 → 32.3° | 463 → 490 |

The named holdout improves on two measures, yet the unseen positions between the original vertices reveal a loss. The rule takes the midpoint after index 4 and every 18 segments thereafter on the southern tape. It never sees the trial trees. In these eight samples, downhill directions with more than 1.6 m drop over 8 m account for 664 bearings. Of these, **243 → 318** stayed open at 1.58 m. All eight terrain horizons are retained. No failed passage was removed. The same direction first meets leaves at .90, 1.25, 1.58 and 1.90 m within a 3 m depth interval between 5 and 20 m only **21 → 9 times out of 2,880**. No such leaf-only run spans two consecutive degrees in either arm.

| Eye height | Far | Far leaves | Open | Open downhill |
| --- | ---: | ---: | ---: | ---: |
| .55 m | 560 → 440 | 328 → 235 | 727 → 801 | 286 → 342 |
| .90 m | 623 → 494 | 376 → 282 | 852 → 909 | 265 → 334 |
| 1.25 m | 697 → 560 | 419 → 349 | 879 → 946 | 246 → 330 |
| 1.58 m | 677 → 582 | 398 → 365 | 894 → 960 | 243 → 318 |
| 1.90 m | 728 → 602 | 461 → 396 | 893 → 960 | 241 → 282 |
| 2.30 m | 761 → 686 | 515 → 478 | 873 → 914 | 218 → 253 |
| 3.00 m | 806 → 670 | 616 → 512 | 655 → 763 | 167 → 250 |

Vertical leaf area uses a 40 by 40 grid over the local 16 m square. At these eight midpoints the .3–1 m, 1–3 m and 3–10 m bands changed from .02 / 7.48 / 38.98% to .02 / 7.37 / 37.00%. Projected leaves above the 1.58 m ground offset went from 41.08 to 38.98%. None of the 31 points in either adult-only arm reached the young-forest 70–95% artistic interval. This mixed panel is not a census of young forest. Distinguish the direct upward view from projection over a neighbourhood.

## Lower vegetation and cost

On the same 31 original eyes, the independent A35 arm newly covered 15 previously unobstructed directions at 5–20 m and five inside 5 m at 1.58 m. The tangent woody arm gained four and zero. Respectively six and two eyes gained any distant coverage. Across 11,160 bearings and all 31 neighbourhoods, the extra L1 charges were 134,757 and 1,313,566 triangles. A35 returned 11.13 newly covered distant directions per 100,000 additional L1 triangles versus .30 in the woody subset. These are repeated neighbourhood charges, not unique island totals. Do not extrapolate them to GPU work. Young fir and hemlock can be valuable closer to the ground. At .90 m the woody subset gained ten distant directions, compared with four at 1.58 m.

Keep the efficient broad stool and occasional taller successor experiment separate. Prefer sheltered edges with actual lateral room, preserve open communities, and require a gain in leaf-only depth continuity alongside all vegetation, lower plant displacement and traversal. A low shrub that hides a nearby strip of terrain cannot repair downhill openness on its own. No diagnostic sample goes into the generator.

## Evidence limits

**PASS** on static source mesh and affine terrain diagnostics only. Each direction clips the dry pre-carve 4 m terrain at all X, Y and diagonal grid crossings. A narrow synthetic crest confirms a hit that quarter-metre stepping misses. Vegetation uses two-sided L1 triangles, original alpha at rest, resolved-width leaf masks, nominal .5 phase and separate leaf/wood depths. Live ground cuts, grass, stones, water, wind, native packing, derivative and mip selection, lighting, timing and render cost remain **NOT RUN**. The [two original paths still fail transfer](Ridge142.md). Keep the strong and weak positions in any later movement proof. No new version should be enabled from this observation.
