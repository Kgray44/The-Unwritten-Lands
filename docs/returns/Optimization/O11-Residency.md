# O11.9 and O11.11 · Windward cache lifetime

Optimization · `codex/optimization-windward-residency` · analysis `e8f17f5` over #57 `5a17fd8`. Core owns native code and all launches. This return changes only offline analysis. See [the four-run trial](O11-Comparison.md) for measured costs and drift.

## Can the cache cover the full return leg?

The native store expires retired grass transforms by elapsed time. The course fixes the game tick at 1/60 s. A fast editor run can compress several seconds of travel into less wall time. An 11 s lifetime can therefore cover the recorded run and still miss on a paced route.

**PASS** · Core's closed 091 Long standalone PIE proof on `f000cb0` matched all 83 addition reports, including cumulative hits, plants, array capacity and retired count. The engine reused 108 of 108 populated returns. The ordered placement witness matched all 8,532 plants on return against their first local submission, including transform bits, seed and order. Two empty returns remained empty. The longest recorded retirement was 9.986499 s elapsed and 11.8 s by game ticks. This is one instrumented integration run. It cannot establish savings or equality with a separate render.

The reported peaks at additions were 1,382,400 bytes of arrays, 4,432 bytes for the map and 44 retired entries. Replay reached 48 between reports, with no capacity eviction or refused array. The caps stayed at 48 retired slots and 1.5 MiB of array capacity. These figures exclude other allocations, component, GPU and OS memory.

| Native schedule | Longest wall gap in seconds | Longest game gap in seconds | Recorded spacing 6.5 s | Recorded spacing 11 s | Fixed 60 Hz 6.5 s | Fixed 60 Hz 11 s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 090 A1 stock | 10.077273 | 11.9 | 78 | 108 | 72 | 100 |
| 090 B1 reuse | 10.526177 | 11.8 | **74** | 108 | 72 | 103 |
| 090 B2 reuse | 9.677371 | 11.8 | **82** | 108 | 72 | 101 |
| 090 A2 stock | 9.796473 | 11.8 | 82 | 108 | 72 | 103 |
| 091 Long proof | 9.986499 | 11.8 | 80 | **108** | 72 | 103 |

**Bold** counts also have matching native observations. Other entries are counterfactual hit counts out of 108. The first four schedules came from `68ec903`. The fixed-rate model keeps every recorded addition, removal and capacity in order and substitutes the game clock only. It cannot predict changes to scheduling or pressure. At 11 s, 5–8 batches covering 276–429 plants would need normal regeneration on those schedules. **FAIL** for guaranteed full reuse. A miss still runs ordinary placement. No proposal to extend retention or remove coverage follows.

## Reproduce and integrate

Use the four-arm command in [the comparison](O11-Comparison.md) or run the following for an independent single arm in a checkout containing the exact Core commit.

```text
python -B -m Tools.Performance.Perception.TurnResidency proof LOG LEASE --revision FULL_CORE_SHA
```

Only explicit stock or reuse runs with matching Core windows are eligible. Verify the reviewed Island, Meadow and residency header Git blobs as a set. Reject unknown pairs and missing objects. Never select a policy based on which replay fits. The separate 24-slot experiment in TurnWork remains a historical comparison. Unflagged old comparisons model the original policy only.

**PASS** · 24 focused tests including policy selection, mixed sources, exact expiry boundaries, clock separation, forged reports and the existing comparison privacy checks. During development a microsecond constant contained a numeric key used by the privacy fixture. The exported lifetime now uses seconds and the original test remains intact.

**NOT RUN** · Quiet frame times, continuous visual review of the delayed arrivals, a paced full route, memory pressure, network behavior and long exploration. Core should compare a paced return with a matching control, logging wall time and any cache invalidation. This change has no simulation, collision, renderer, network or deployment effect. Revert the analysis commit to withdraw it. Core retains `-MeadowStock` for runtime rollback.

## 090 · How close were the four late batches?

**PASS** · `7e9cff0` adds `--check-sites` to the [four-run command](O11-Comparison.md). For the exact `68ec903` group this verifies the v7 game-world rock and terrain records, individual visit times and the eye positions across all 18 delayed ticks per run. The crossover still exits 2 for schedule drift and rejects reversed or duplicate receipts. Both reuse arms scanned six ticks before each window and skipped the opening scan while both stock arms scanned. These observations locate a scheduling difference. They do not establish that cache lookup caused it.

Compile `Tools/Performance/Perception/CheckTurnSites.cpp` as a standalone C++20 program with the unchanged CoastField, CoastLandform and CoastObstacle headers from this trial. The replay matches the island digest and 3,000 accepted boulder centers. Every regular grass center is included. Fringe attempts require a rock within the observed maximum horizontal extent plus 152 cm of the one-metre cell center on **both** axes. The four cardinal support planes suffice for that necessary condition. Round the rock extent up to 490.2 cm and allow 0.01 cm for the recorded camera. Ignore all further terrain, density, edge fit and seating rejections. Every eye remains east of the candidate cells on the same Y line. The minimum eye X therefore bounds every sampled tick, including the extra six ticks before B2 arrived.

| Missing on a reuse arm | Conservative candidate centers | Lower bound on nearest center | Within 48 m | Within 48 m plus 43 cm |
| --- | ---: | ---: | ---: | ---: |
| 608–613 | 1,188 | 48.1923 m | 0 | 1 |
| 656–667 | 972 | 49.3124 m | 0 | 0 |

Before testing rock proximity, a hypothetical fringe root at 47.9775 m survived the first window. No accepted boulder could supply it. **NOT RUN** for actual pixel coverage. A center is only the transform origin. The 43 cm sensitivity uses the nominal wind allowance alone. It omits blade width, instance bounds, HISM and view-distance settings, projection and actual deformation. Keep 608–614 first for in-motion review and verify both windows on the intended camera. No culling change is justified.

## 090 · Independent packaged sprint review

**PASS** · Core's released Sprint trial used the published and verified 090 package `dd995fc`. The lease revision identifies later workspace source and must not be used as the package identity. Both closed runs shared all 268 frame-indexed floor samples and five logged meadow inventories. The normal arm first reported two reused batches and 212 plants at frame 123. The stock arm reported no reuse. The preceding short walk had zero hits and is excluded. This is a 30 Hz scripted reversal with a pose correction and immediate return to walking. It does not reproduce the two standalone PIE windows.

For the eight numbered 1280 × 720 PNG pairs in capture order, compare absolute differences of signed 16-bit RGB values in 8-bit code units. Keep the entire screen including the HUD. Mean differences over all pixels and channels were 0.623, 1.878, 1.431, 1.249, 1.165, 1.347, 0.450 and 0.402. The second pair had 6,766 pixels with a channel difference of at least 16 and 51 with one of at least 64. Its largest mean across nonoverlapping 40 × 40 blocks was 7.36. The second and fourth pairs showed similar ground cover on manual inspection, including the path edge and shaded grass. **FAIL** for literal pixel equality. No stock repeat isolates rendering variation. No visible-plant attribution, continuous motion judgment or timing qualification follows. Keep the private images and raw logs out of the repository.

## Matched placement cost

At `f9a00d0`, the four-arm reader pairs each key by visit number including opening visits, then compares only measured placements. Each native update admits up to four arrivals. Enumerate subsets of previously visited populated batches that match **both** cumulative counter increments. A key whose membership differs across valid subsets is ambiguous. Timing plays no part in identification. No ambiguous returns on these two instrumented comparisons.

| 090 pair and return group | Batches | Same arrival tick | Stock placement total ms | Reuse arm placement total ms | Lower in reuse arm |
| --- | ---: | ---: | ---: | ---: | ---: |
| A1 / B1 hit | 74 | 36 | 23.985 | 0.107 | 74 |
| A1 / B1 regenerated | 34 | 12 | 8.870 | 9.492 | 15 |
| A2 / B2 hit | 82 | 52 | 24.745 | 0.098 | 82 |
| A2 / B2 regenerated | 26 | 20 | 6.831 | 6.658 | 17 |

**PASS** · Lower recorded placement time for all 156 hits, including the 88 with identical arrival ticks. Mixed results for the other 60 returns. This timer ends before component setup, registration or submission. The measured groups exclude 52 first populated arrivals and four bare arrivals per run. Match by visit only within each pair. Do not add the placement deltas to the update deltas, pool the two samples as independent subjects, or infer an FPS gain.

**PASS** · Portable MSVC C++20 root fixture with warnings as errors and checked numeric bounds. The real crossover reproduced the timing groups, both late windows and the expected schedule drift. Eight focused crossover tests include ambiguous equal totals, repeated controls, nonmatching visit counts and malformed site evidence. The combined rehearsal at `7ebc79f` before this final timing addition passed 537 current tests, 157 archived checks and five budget simulations. Revert the comparator changes to withdraw the analysis.

## 091 · Published sprint

The separate released 091 Sprint run used package `07c51ed`, confirmed by the publication and verification receipts. The workspace had advanced to `f6a6c34`. Both stock and normal had all 268 matching floor samples. Normal first reported two hits with 212 plants at frame 123. The inventories on common frames 48, 96, 126 and 153 matched. The fifth reports are ineligible for direct comparison. Normal reported at 195 and stock at 198 with eyes 76 cm apart along the path. Neither inventory can be substituted for the missing same-frame observation. The camera also changed between 090 and 091.

The eight within-build mean absolute RGB differences were 0.643, 1.935, 1.562, 1.438, 1.265, 1.232, 0.430 and 0.425. This is **PASS** for a packaged reversal exercising reuse, **NOT RUN** for continuous visual equivalence, uninterrupted input-driven reversals or the full 108-return course in the package.
