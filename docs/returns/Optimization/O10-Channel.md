# O10 · B11 island builds and B06 creek checks

**PASS** for offline extraction of 18 distinct build occurrences from six closed local Companion PIE logs. The reference is Core 038 `8f5d177` on Windward, compared with 037 `a7b1574` and earlier observations. Each revision has one paired run. Preview, listen host and joining peer share an editor process. The largest measured 038 host phases include creek work at 64.69 ms, fir registration at 63.93 ms and ground mesh creation at 53.96 ms. These are useful targets for repeat measurements.

## Measured costs

All times are milliseconds. The build total includes every listed phase. **Creek is inside sampling** and includes shingle work. `collision_ms` covers the ground mesh interval, including section creation and material handling. Preview uses a different component and disables collision. Fir and rock columns give placement / registration, with instance submission in registration. The two rock batches at join are distinct. The smaller one comes from the creek, separate from the timed grove rock batch.

| Pair | Occurrence | Total | Sampling | Creek within sampling | Ground mesh | Sea | Fir | Rock |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| 037 | Preview | 168.02 | 106.35 | 81.48 | 9.23 | 10.01 | 12.34 / 12.81 | 5.78 / 2.42 |
| 037 | Host | 282.82 | 98.21 | 70.43 | 59.19 | 8.58 | 10.86 / 72.66 | 4.87 / 27.51 |
| 037 | Peer | 234.38 | 96.92 | 67.41 | 52.72 | 8.37 | 9.70 / 39.65 | 5.15 / 21.20 |
| 038 | Preview | 124.81 | 75.48 | 57.67 | 7.00 | 7.29 | 8.54 / 11.89 | 4.35 / 2.20 |
| 038 | Host | 259.19 | 89.98 | 64.69 | 53.96 | 7.53 | 11.57 / 63.93 | 4.80 / 26.71 |
| 038 | Peer | 200.12 | 71.97 | 51.41 | 42.95 | 5.85 | 8.08 / 41.17 | 4.88 / 24.56 |

Earlier paired logs had the same phase ordering and comparable counters. Each cell shows **inclusive total / nested creek** in ms.

| Pair | Preview | Host | Peer |
|---|---:|---:|---:|
| 033 | 163.41 / 83.93 | 265.12 / 66.99 | 261.32 / 73.97 |
| 034 | 137.75 / 67.12 | 253.00 / 67.07 | 201.08 / 52.99 |
| 035 | 174.49 / 85.71 | 260.57 / 69.67 | 219.44 / 56.28 |
| 036 | 170.30 / 88.44 | 267.33 / 71.88 | 268.24 / 63.62 |

Each occurrence reported 7,342 firs and 3,128 grove rocks. Shingle counts changed from 1,525 in 033–037 to 1,517 in 038. Each creek measured 219.20 m with 68,465 vertices, 21,505 triangles and a reverse count of 309. Each paired check passed with 152 nodes and 133 midpoints. The paired logs omit the full recipe. Separate 037 and 038 Ford logs reported seed 1166, v3, radius 512 m, relief 84 m with matching lattice digest and corresponding shingle counts. A lattice digest alone cannot identify the carved bed or verify shingle transforms.

## Recheck and limits

```powershell
python -B -m unittest Tools.Performance.Channel.Builds.TestBuildCosts
python -B -m Tools.Performance.Channel.Builds.BuildCosts $ClosedPairLog
```

Four fixture tests passed. All 18 occurrences matched `Tools/VisitTiming.py` for total, sampling, ground mesh and both grove batches. The 2 MiB reader requires one preview after map load, one build after host listen and one after client join, each with six ordered records in one frame. It checks geometry across builds, joined batches, nested intervals, water checks, local pair success, quality restoration, capture completion and clean exit. Each accepted log contained two warnings. 031 lacked the creek and 032 Pair used an earlier layout without this shingle phase. Neither was included.

The measurements precede CSV profiling and exclude setup and teardown outside the island timer. They cannot establish frame pacing, isolated shingle cost or causal improvement. **NOT RUN** for matched repeats, new launches, independent co-op or packaged qualification. Next, compare repeated host and peer builds under matched conditions with a separate shingle timer. Removing this reader and its tests has no runtime effect.

## 039 follow-up

Core 039 `9b4275f` passed the same reader on two closed runs, bringing coverage to eight logs and 24 builds. Both retained the 038 geometry counts and two warnings per log. Each cell gives inclusive total / nested creek in ms.

| Pair | Preview | Host | Peer |
|---|---:|---:|---:|
| 039 | 159.33 / 78.59 | 244.89 / 65.23 | 291.37 / 80.44 |
| 039 repeat | 173.26 / 87.96 | 271.50 / 72.54 | 253.33 / 70.19 |

These costs precede the CSV windows. Keep the initial 039 frame stalls and the shorter repeat separate from island generation. Neither log contains the new channel trial.

## Core 041 integration

**PASS** for [BuildCosts](../../../Tools/Performance/Channel/Builds/BuildCosts.py) on closed 040 and 041 paired PIE, ten logs and 30 builds overall. The 040 and 041 pairs retained 152 nodes, 133 midpoints, 27 wet and 21 dry observations, 1,517 shingle pieces, 7,342 firs, 3,128 boulders, the same geometry inventory and two warnings each. A separate manual log comparison covers Banks preview and solo PIE. Banks includes screenshots. Exclude it from frame pacing. All five comparisons had the same short ground key and 68,465 water points, 21,505 triangles and 309 reverse samples.

| Archive and world | Creek before → after, ms | Creek change | Island before → after, ms | Island change |
|---|---:|---:|---:|---:|
| 040 → 041 Pair preview | 76.05 → 48.07 | −27.98 (−36.8%) | 156.69 → 127.46 | −29.23 (−18.7%) |
| Pair host | 69.33 → 49.04 | −20.29 (−29.3%) | 263.32 → 237.55 | −25.77 (−9.8%) |
| Pair peer | 59.67 → 51.17 | −8.50 (−14.2%) | 220.70 → 221.99 | +1.29 (+0.6%) |
| 039 → 041 Banks preview | 72.63 → 48.89 | −23.74 (−32.7%) | 154.05 → 127.69 | −26.36 (−17.1%) |
| Banks solo | 60.78 → 50.53 | −10.25 (−16.9%) | 256.45 → 259.80 | +3.35 (+1.3%) |

Peer fir and rock registration went from 65.46 to 74.19 ms in aggregate. The additional 8.73 ms is comparable to the entire creek reduction. The host ground mesh interval changed 53.55 → 53.03 ms and the peer 50.08 → 50.44 ms. Logged Pair join changed 2.317 → 2.398 s. Nothing here establishes faster entry to the game. The creek timer is inside sampling and stops before local scratch and map destruction. The portable replay includes those destructors and uses different containers.

**NOT RUN** for controlled alternating editor runs, a separate-process client, direct allocator measurements or an isolated startup result. Single observations per role, shared process, uncontrolled caches and competing workloads, no independent executable hash. Pair and Banks differ in setup. Banks also spans the 040 lens change. Repeat all roles separately and capture component costs before attributing any change in the total. The first 041 gameplay hitch occurred after generation.
