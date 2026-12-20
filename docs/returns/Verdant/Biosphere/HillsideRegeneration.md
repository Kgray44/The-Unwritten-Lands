# Hillside regeneration and clear bearings

## Why this is a separate test

Moving Ridge trunks solved exact repetition. It left more open directions on the old survey lines and put trunks across both routes. See the [ordered control check](Ridge142.md). The 2 km Province experiment here is independent. Neither the Ridge positions nor survey rays are inputs to it. It has no native activation, grant, package or save path.

## What the existing Ridge fixtures show

Read the Canopy2e74 exports, Line144S, V15 and the `4b8ef94e` Arbor profiles with `node Tests/Verdant/Biosphere/RidgeOpenings.cjs <source-root> <control-folder> <RidgeLineage.csv> <Stations.csv>`. Use the matching CrownBands and YoungBands. The reference arithmetic ran in memory against the retained data. Parent signatures check the poses, and a second checksum pairs support class, exposure, maturity and radius with the 4 m pre-carve centimetre grid. Perturbing a maturity field rejected the pair.

Each probe samples 72 bearings at 5° intervals. Use the 18 approach vertices along 0 to 68 m and every fifth original Ridge primary and holdout vertex. Preserve the probes even though the old walks failed transfer. Ground intersections follow every affine segment of the signed pre-carve triangle grid. For each tree the radius is the maximum of all closed wind slabs meeting eye height, plus 2 mm in XY. Vertical outside means the probe lies outside every full crown disc. It does not measure sky brightness or hemispherical openness.

The table counts bearings with **no possible intersection** with either the ground or those adult envelopes through 20 m. Each entry is ordinary → fresh. There are 1,296 approach bearings, 1,872 primary and 2,088 holdout at each height.

| Height | Approach | Primary | Holdout |
| --- | ---: | ---: | ---: |
| 0.90 m | 106 → 136 | 149 → 216 | 209 → 210 |
| 1.58 m | 128 → 151 | 126 → 198 | 164 → 214 |
| 2.30 m | 180 → 187 | 116 → 202 | 139 → 195 |
| 3.00 m | 217 → 234 | 119 → 209 | 135 → 189 |

At 1.58 m the downhill subset loses cover. For terrain dropping more than 1.6 m over 8 m the counts are 62 → 110 of 510 on the primary and 77 → 108 of 510 on the holdout. Outside the full vertical footprints, counts are 16 → 17 of 18 approach stations, 7 → 8 of 26 primary and 7 → 8 of 29 holdout. For comparison Wildwood has 134 clear approach bearings and 15 of 18 vertical misses. The separate 5–20 m count ignores trees closer than 5 m, retains terrain throughout and gives 202 → 249 primary and 250 → 301 holdout misses.

These are lower bounds on empty space under the stated adult and ground assumptions. An intersected cylinder can contain nothing but air. Near rocks, undergrowth, live water, post-carve terrain and packed transforms are absent. No inference of actual blocked pixels, continuous movement or safe passage follows.

### How often can a taller successor help?

At 8 m along each clear bearing, consider the height needed to reach the horizon from the local surface. Use the existing unit-scale upper bounds. In fresh Ridge 63 of 198 primary and 63 of 214 holdout bearings need over 2.15 m but at most 4.23 m. Reserving a complete 1.19 m fir sweep plus 24 mm for each neighbour leaves 52 primary and 56 holdout. Checking the worst grade across all touched parent triangles, the lower branch screen and root relief cone leaves **16 primary and one holdout**. Some of the widest apparent openings look across ground far too steep for these roots.

At each integer distance from 5 through 20 m, apply the same screens to a short stem (up to 2.15 m), fir (over 2.15 through 4.23 m), and yellow birch (over 2.15 through 4.60 m). Count a bearing once per class if any sampled shelf passes. These are overlapping opportunities. They ignore lower foliage, minimum leaf height, soil, boulders, hydro and prior rights, and imply no real candidate.

| Fresh area | Short | Fir | Birch |
| --- | ---: | ---: | ---: |
| Approach | 99 | 86 | 86 |
| Primary | 13 | 51 | 56 |
| Holdout | 42 | 29 | 31 |

## New Province test

`Thickets::Key::Release` defaults off. Require Spread, Flank, immutable paired parents and separate lower and herb versions. Keep the same five positions at most, family rank, species, scale, yaw and all initial masks. A sheltered, disturbed soil pocket may release one existing companion offer. A compact balsam fir 113 can grow into 111. A yellow birch 314 can grow into 311. Pine, beech and the five-cane maple remain unchanged. No centre is replaced. A larger form may lose the whole group. No retry, capsule change or inherited smaller hold is allowed.

One additional read of the frozen terrain at most per family measures relief 8 m up the smooth gradient. Signed normal XY points downhill. An upper ledge of rock can strengthen the response at the foot, while rock under the plant suppresses it. Flat ground, exposed or depleted ground, steep faces and protected openings lose this bias. Missing terrain withholds the decision. Actual crown, root, upper water, event, registration and cross-tile checks remain mandatory. The maximum extra reads are 144 per 64 m owner including the halo. No new mesh classes or post-placement scans are needed.

As an arithmetic check, for grade .30, rock .15, soil .70, exposure .21, moisture .50, sunlight .57, opening .22, regrowth .57 and no nurse, effective rises 0, .60, 1.20 and 1.92 m produce probabilities 0, 0, .343 and .794 among eligible offers. The same 1.20 m example with a .8 grounded log signal gives .432. A natural rise alone cannot authorize a tree.

| Change at fixed stem | L0 triangle delta | L1 | L2 | L3 |
| --- | ---: | ---: | ---: | ---: |
| Compact 113 → Layered 111 | −4,232 | −275 | +383 | +117 |
| Compact 314 → Layered 311 | +1,084 | −966 | −887 | −273 |

These nominal changes apply only to the specified profiles. They exclude culling, masks, overdraw, shadow passes, collisions between families, substitutions and ground grants lost or gained. Preserve the original comparison if the effective tier mix costs more than the coverage gained.

### Integration and evidence boundary

Add `V3_RISE` to the [paired Flank survey](Flank.md) with `V3_SPREAD`. The fourth arm uses 6 and its own stamp. Reuse the same adult mesh capture. Add one ordinary lower solve over 36 brush owners and 16 herb owners plus the central verification. Check `extraSamples`, `offers` and `beforeContest` separately from accepted rows. Compare releaseAll against spreadAll and isolate A52 only on identical accepted positions. The optical CSV includes downhill open bearings, newly open, newly closed at 5–20 m and nearer than 5 m first plant hits. Measure losses of lower plants and actual L1 workload alongside waist-to-head coverage. Recheck both independent lines and [registered paths](ProvincePassage.md). No approval from missing occupants or from synthetic identity transforms.

**PASS** for the offline observation arithmetic and response examples only. **NOT RUN** for compiled Province tests, full wet and event masks, registered placement, live motion, gameplay, rendering cost or visual acceptance. The old exposed rock faces and route failures remain exclusions.
