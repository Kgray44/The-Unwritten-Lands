# O01 and O03 · Shadow, lighting and canopy evidence

Optimization on `codex/optimization-trials`, reader based on `6ac9e54`, reference 036 `ddfbcc0`. The 037 logs represent working evidence without a verified source hash. [Candidate register](README.md). Core owns any runtime comparison. Omit the offline reader to roll back.

**PASS** for five tests and twelve matched archival captures. [Review.py](../../../Tools/Performance/Canopy/Passes/Review.py) binds the private log and CSV identifiers, requires the route completion marker, rejects screenshot runs and trims five rows from each end. It reuses Capture, FaceAudit's scope list, FrameAudit statistics and O10's Nanite pair verifier. Only positive timings enter medians and nearest-rank p95. Each available field reports positive, zero and blank counts, including late columns. Count and memory summaries retain logger zeros. Absent fields remain null. Overlapping scopes stay separate.

## Recent PIE observations

Median / p95 in ms. Both paired runs selected Tempest and reported 7,342 SM_FirNanite instances in the joined grove. Wake is a separate single-view route. No speedup or visual equivalence follows from these captures.

| Scope | 036-Pair 014818 | 037-Pair 020135 | 037-Wake 020948 |
|---|---:|---:|---:|
| Retained intervals | 564 | 651 | 633 |
| Frame | 19.614 / 28.467 | 17.841 / 21.397 | 16.667 / 16.681 |
| GPU | 15.779 / 17.191 | 16.250 / 18.083 | 8.320 / 9.413 |
| ShadowDepths | 4.023 / 4.683 | 4.005 / 5.067 | 1.430 / 1.799 |
| ShadowProjection | 0.593 / 0.802 | 0.590 / 0.843 | 0.342 / 0.411 |
| NaniteVisBuffer | 1.661 / 1.896 | 1.718 / 1.997 | 0.202 / 0.248 |
| NaniteBasePass | 0.760 / 0.942 | 0.771 / 1.006 | 0.091 / 0.099 |
| Lights | 0.076 / 0.084 | 0.069 / 0.082 | 0.041 / 0.058 |
| VolumetricCloud | 0.657 / 0.776 | 0.611 / 0.769 | 0.010 / 0.015 |
| VolumetricCloudShadow | 0.823 / 1.125 | 0.757 / 0.996 | 0.357 / 0.390 |

- ShadowDepths positive / zero / blank counts were 563/1/0, 649/2/0 and 633/0/0. ShadowCacheUsageMB and LightCount/UpdatedShadowMaps logged only zeros in all three runs. These cannot establish VSM occupancy or spare capacity. Dynamic Nanite scaling fields with negative values were excluded.
- In 037-Pair the game-thread AddInstancesInternal scope had 12 positive, 639 zero and no blank readings. Active p95 was 0.0545 ms. Wake had 20 positive, 613 zero and no blank readings, active p95 0.0220 ms. These are shared instancing scopes. SceneCulling additions peaked at 701 and 440 respectively. The CSV cannot isolate foliage, individual mesh cost or deferred registration.
- Reported local GPU use as a percentage of nonzero same-row budget had medians 86.86%, 86.10% and 87.40%, maxima 89.48%, 89.05% and 90.72%. The Wake ratio covers 625 of 633 rows. Eight budget readings were zero. A peak alone gives no duration or proof of spill.

## Historical camera checks

017-Timed 151649 had 6,694 retained rows and 40 camera confirmations. The reference route used conventional firs, with 2,053 in the last generated grove. The reader samples 0.8 to 0.2 seconds before each confirmed camera pose, using log offsets from capture start and cumulative raw CSV FrameTime. This approximates the latter part of each hold in FaceRoute. Clocks and GPU work may be offset. Each forest window had 35–36 rows. These medians are in ms.

| Face | Clearing GPU | Forest GPU | Forest ShadowDepths | Forest ShadowProjection | Forest cloud shadow |
|---|---:|---:|---:|---:|---:|
| Morning | 5.254 | 6.810 | 0.784 | 0.724 | 0.541 |
| Golden | 5.228 | 6.530 | 0.642 | 0.743 | 0.494 |
| Squall | 5.111 | 6.222 | 0.674 | 0.699 | 0.396 |
| Tempest | 4.813 | 6.029 | 0.607 | 0.692 | 0.361 |
| Moonlit | 4.868 | 6.221 | 0.890 | 0.760 | 0.433 |

017 predates the separate moon light. In 021-MoonPair 193535 the 567 rows reporting one light had GPU / ShadowDepths medians 12.020 / 1.716 ms. For 130 rows reporting two lights those medians were 15.708 / 3.541 ms. Different moments in one paired transition cannot isolate light cost.

Other matched Tempest WindMotion logs were 018-OldPerf 153405, 018-NewPerf 153506, 019-Cost 155335, 020-Cost 185344 and 021-Timed 191820. Between the second and ninth forest confirmations the ShadowDepths medians were 0.598, 0.632, 0.630, 1.232 and 0.635 ms. Keep the high 020 observation separate pending matched controls. The historical shore trials 014-CloudCost 140856 and 014-ShadowCost 141118 had cloud-shadow medians 0.801 and 0.499 ms. Neither 037-Faces nor 027-StressZero supplied a matching timing profile in its log.

## Repeat and follow up

From the repository root with private local path variables run

```powershell
python -B -m unittest Tools.Performance.Canopy.Passes.TestReview
python -B -m Tools.Performance.Canopy.Passes.Review $routeLog $profileCsv
```

**NOT RUN** for new rendering, native qualification, current dense-canopy night timing, visual acceptance or implementation changes. Core should measure the current forest, edge and clearing against the same poses at each settled face, separating transition and steady holds. Check VSM page diagnostics, Nanite eligibility, masked foliage and sun motion alongside pressure. Keep paired and single-view timing separate. Confirm internal resolution, power, contention and matched settings before comparisons.

## Core 038

**PASS** for another matched archive using the same reader at `4b8ee17`. 038-Pair 022823 retained 649 frames. For each of the following scopes 647 readings were positive and two zero. Positive median / p95 ms were ShadowDepths 4.097 / 4.856, ShadowProjection 0.610 / 0.873, NaniteVisBuffer 1.722 / 2.045, NaniteBasePass 0.782 / 1.027, VolumetricCloud 0.625 / 0.790 and VolumetricCloudShadow 0.773 / 1.041. All 649 shadow cache and updated-map values were zero. Neither statistic measures usable VSM headroom here. See [O10](O10.md#windward-037038-follow-up) for route coverage. No causal credit assigned to shingle placement.
