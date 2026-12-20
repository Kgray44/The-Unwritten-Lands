# Ridge forest review for Core 142

**Experimental source only.** Base `cc4f9f3d`. The ordinary 142 forest remains the control. The two diffs are for Core review on a disposable target. No packages, world assets or save migrations accompany this return. Core subsequently compiled and ran the portable candidate. Native registration, visual comparisons and travel are NOT RUN for this candidate.

## Integration boundary

1. Take only `Lineage.h` and `RidgeReview.h` from this branch under `Source/UnwrittenLands/Verdant/Biosphere`. The base already contains Community, StandPressure and Terra Woodland. Keep one complete Source/UnwrittenLands include tree. Do not overlay the old LineageStudy substitutions.
2. `Tools/Verdant/Biosphere/Ridge142Generator.patch` adds a default-off template argument to the actual Grow, Belt, BeltMix and Canopy::Freeze. Both delayed hillside paths use the same domain, including recomputation beyond 12,288 cached rows. Ordinary callers retain their original guards, counts and draw order. The trial requires 204, 512 m, 84 m, original 4 m producer 54530116 and cdc194a5. Existing terrain is unchanged. Use the fresh world ID together with each cell ID. Local cell IDs alone intentionally repeat across worlds.
3. `Tools/Verdant/Biosphere/Ridge142Owner.patch` is a separate proposal for Horizon.h, Waymark.cpp and Wildwood.cpp. No owner files are edited by this branch. Keep the original physical carrier and display writer. Review before combining with any newer BankStand edits. No adult enters the 13 m exclusion in this comparison. Do not transfer prior events, the Ridge 206-part reservation, closed rights, lower layers, A36 count or V5 route approvals into the trial. Rebuild on the resulting canopy. Frozen routes and FirstGrowth use old fingerprints and cannot certify this stand.
4. The temporary world uses the existing mixed display pipeline. The only issuer is a new Ridge menu request on a standalone development editor review with `-RidgeLineage` and the existing unattended WaymarkTest, RenderOffscreen, SaveToUserDir and yield guards. Use the ordinary broad canopy, midstory and bank layers. No launch from a slot. The opt-in is consumed once per island actor. The negative schema belongs only to that new in-memory GUID. Store, K, auto-save and reads reject it. Visit keeps the same ticket for the second landing and rollback. A subsequent fresh selection gets the ordinary forest. The ticket stays inert for other worlds. A persistent edition would require a separately approved save schema, identity and migration policy.

## Results on retained 144 data

**PASS for independent addresses, FAIL for direct route transfer.** Core's Line144S run at `4b8ef94e` restored the precise ordinary canopy and display after the fresh run. I checked all three CSVs against the two scatter domains and recomputed both signatures. Display folds in ascending ID order. Woodland::Canopy::Freeze traverses that array backwards to populate the spatial index and sign each transform. The earlier ForestPassage reader used ascending order and rejected correct controls. The repaired reader includes an independent two-row example. The numbers below were calculated directly on the archived rows, with no native job or Python replay.

| Set | Trees | Physical | Display | Canopy |
| --- | ---: | ---: | --- | --- |
| Wildwood | 8,922 | 8,594 | `2f28620e5b94821d` | `7a44f0a524e30890` |
| Ridge | 8,094 | 7,701 | `0e1d287073a85e52` | `e9206c1404374d35` |
| Fresh Ridge | 7,374 | 7,092 | `01eb036bb5458616` | `e1910d687690a6b0` |

### How much repeated woodland remains

Compare Wildwood with ordinary → fresh Ridge in metres. Near counts Wildwood stems with any Ridge stem within 1 m. Occupancy is intersection over union of signed 8 m blocks. Dominance counts shared blocks with the same most numerous genus, breaking ties in ascending form family order. The south sample uses y ≤ −56 and has no overlap with the approach.

| Area | Shared XY | Same XY and form | Near | Shared blocks | Same dominant genus |
| --- | ---: | ---: | ---: | ---: | ---: |
| Island | 4,312 → 0 | 2,451 → 0 | 4,399 → 1,058 | 2571/3800 → 2368/3782 | 1,934 → 1,730 |
| Approach, 0 ≤ x < 144, abs(y) < 48 | 179 → 0 | 108 → 0 | 182 → 34 | 115/141 → 99/141 | 81 → 60 |
| Tread, 0 ≤ x < 68, abs(y) < 12 | 31 → 0 | 20 → 0 | 31 → 10 | 30/31 → 30/31 | 18 → 14 |
| Flank, 1 ≤ x < 63, −39 ≤ y < −10 | 43 → 0 | 24 → 0 | 44 → 11 | 28/29 → 28/30 | 14 → 13 |
| South | 1,779 → 0 | 911 → 0 | 1,815 → 457 | 1099/1552 → 1013/1546 | 800 → 721 |

The tread shifts from 30 spruce among 49 Ridge stems to 37 among 48. The same blocks still line the path. Actual eye-height closure and visual distinctness need matched geometry.

### Movement screen

The 128 and 141 original Ridge V15 vertices retain their signed order. Each segment was tested in both directions against the projected yaw-offset upright shaft centre with .16 × scale radius, .44 m nominal player sweep and .024 m reserve. Margins include the reserve. Distances are in metres. Closed contacts count on each touched segment and once per unique ID. The conservative XY screen ignores height. Ground, boulders, dynamic bodies and actual component readback remain unverified.

| Path | Control minimum | Fresh minimum | Segments touched | Unique trunks | Overlap length | Longest clear length |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Primary 508 | +.07883 | −.60154 | 17 | 15 | 13.139 | 122.663 |
| Holdout 560 | +.07004 | −.61432 | 25 | 23 | 24.055 | 97.065 |
| Start 68 | +1.56564 | +2.37212 | 0 | 0 | 0 | 68 |
| Resume 8.84 | +4.78880 | ≥5 | 0 | 0 | 0 | 8.84 |

First primary contact at 65.842 m is ID 876183814265 on segment 16. First holdout contact at 15.266 m is ID 876181913753 on segment 3. Keep the controls frozen. Generate new routes after the fresh adult freeze and recheck registered bodies before enabling travel. No planting rule reads those routes.

## Integration checks

* Compile `Tests/Verdant/Biosphere/Ridge142.cpp` with the adjacent Biosphere fixture headers and the generator diff in the extracted 142 tree, MSVC C++20 /O2 /EHsc /W4 /WX /fp:precise /DBIOSPHERE_RIDGE /DWITH_EDITOR=1 /DUE_BUILD_DEVELOPMENT=1, assertions enabled. The control is 1,446 originals, 8,094 total, 7,701 bodies, 5,634 slopes, display 0e1d287073a85e52, precise canopy e9206c1404374d35. Compare A → B → A and both wrong-domain rejections. A separate /fp:fast study may define BIOSPHERE_FAST_STUDY to report its own canopy bits. Never whitelist a near match.
* Use the fresh ordered RidgeLineage.csv with LineageTwins.py, ForestPassage.py --lineage and RidgeSight.py. Evaluate the two 204 approaches, disjoint holdouts, open access and repeated locations. Recheck traversal against new bodies. Salt changes XY and age, regional pressure favors lee regeneration and wind-shaped evergreens and protects open ground. This is a hypothesis until measured. No Sprays or extra draw groups are enabled.
* First native calibration must emit RIDGE_LINEAGE and refuse before registration. Qualified is empty. Compare all six fields against the portable result with real fitted stream and stone masks. Display folds the ID and four times form plus crown slot. Canopy signs all poses. Only Core may enter the reviewed exact receipt. A mismatch must restore the departure, never substitute a stock forest for the trial ID.
* With an approved receipt, omit `-RidgeLineageWalk` for post-registration readback and forced rollback. The review reads back registered visual and carrier transforms, checks ground, lane and stone/channel masks, and checks body poses. The 24 mm preflight allowance is independent of the 0.5 mm point-motion bound, 1 mm pivot residual and remaining 12 mm mask expansion. CPU readback cannot certify GPU motion, generated collision dimensions or a player sweep. Inspect actual collision and complete paths before any adoption.
* Only a separate Core walk with both switches may keep the measured stand. Check first and final landing, K refusal, unchanged slot bytes, B/L to a known normal waymark, N and the second ordinary Ridge entry, failure recovery and restart without flags. Compare representation, cost, shadows, near and far understory and bank continuity on held-out locations. No standalone player, multiplayer or persistent-world permission is implied.
