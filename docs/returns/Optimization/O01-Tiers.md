# O01 · Fir silhouette and transition experiment

Optimization, independent fidelity pass | `codex/optimization-meadow` | Windward 034 at `33f2cfb37a1935202a13b0688bb2b5bab5ca6d25` | [campaign register](https://github.com/Kgray44/The-Unwritten-Lands/blob/codex/optimization-trials/docs/returns/Optimization/README.md). Offline only. No default change.

**Recommendation to Core and Fidelity** — retain the Nanite fir. The authored 440-triangle horizon shape moved the outer branch profile too far in this experiment. The 2,738-triangle variant warrants a separate conventional fallback trial, with a protected near field and different entry and restoration thresholds. Nanite cluster selection, fallback and conventional mesh LODs need independent verification.

## Evidence

**PASS** for the MSVC placement replay and five Python tests. [Firs.cpp](../../../Tools/Performance/Canopy/Tiers/Firs.cpp) mirrors the tree branch of `AIsland::Populate` using project header math. Windward version 3, seed 1166, radius 512 m, relief 84 m, TreeCover .64f yielded 152 creek nodes, 7,381 candidates and 39 bank exclusions. The remaining 7,342 match the archived 034-Smoke log's SM_FirNanite count. That log confirms MI_NaniteNeedles with WPO enabled. Individual transforms have no independent engine readback. Origin XY annuli 0–20, 20–60, 60–150, 150–350 and 350–800 m held 27, 267, 742, 4,571 and 1,735 trees respectively.

[Route.py](../../../Tools/Performance/Canopy/Tiers/Route.py) samples the B05 path at 10 Hz for 60 seconds. Each six-second outbound leg starts at the origin moving +X at 7.2 m/s. At 43.2 m the heading reverses instantly for the six-second return. Five cycles yield nine heading changes between the 600 samples. The level camera follows the original interpolated height lattice plus 1.7 m. The carved floor, pawn acceleration, view offsets and actual rendering are outside this replay.

For 2560×1600 use projected height in pixels at the horizontal field edge, `1280 * height / (XY distance * sin(horizontal FOV / 2))`. This keeps selection independent of heading. Count transitions after initialization only for trees within 350 m, including ones behind the camera. In-view samples use the trunk axis and vertical extent against the frustum, with no occlusion, tilt, cull fade or partial crown test. Keep state even outside the range. Every method preserves all identities, scales, near trees through 150 m, collision and the original wind path. The authored NeedleSprays fade spans 85–135 m. This replay adds no WPO cutoff.

- Distance alone selects the far shape beyond 150 m. At 90° it produced 2,174 changes and admitted trees as tall as 205.48 projected pixels at the field edge.
- Projected adds a 76.8 px ceiling, an experimental 4.8% of the output height. Sticky selection requires 162 m and at most 61.44 px to enter, restoring immediately inside 150 m or above 76.8 px.
- Guarded also requires projected profile movement and translational bearing speed of at most 1.6 px and 1.6°/s to enter. It restores above 2 px or 2°/s. Bearing speed is `7.2 * abs(Y) / distance²` radians/s. Instant turns are counted separately. The ±2° case is synthetic 1 Hz FOV variation.

| Horizontal FOV | Projected changes | Sticky changes | Guarded changes | Guarded in-view changes | Peak guarded changes per tick | Mean guarded firs in view |
|---|---:|---:|---:|---:|---:|---:|
| 45° inspection | 1,802 | 75 | 27 | 0 | 2 | 11.33 |
| 65° | 3,586 | 235 | 129 | 1 | 7 | 64.34 |
| 90° | 3,747 | 439 | 342 | 52 | 8 | 279.86 |
| 110° | 4,189 | 562 | 461 | 82 | 11 | 534.46 |
| 90° ±2° | 15,383 | 509 | 392 | 60 | 35 | 285.57 |

At 90°, 9,817 trunk axes entered the frustum across turns, counting repeated entries. Only nine guarded changes occurred on those ticks. Sticky selection alone reached peak bearing speeds of 0.623, 1.456, 1.686 and 2.238°/s at the four fixed FOVs. The guard retains additional detail at a cost. At 90° mean distant in-view eligibility falls from 541.82 projected to 411.64 sticky and 279.86 guarded. Animated FOV still caused bursts of 35 changes in a tenth of a second.

## Outer branch check

**FAIL** for the 440-triangle option against the experimental two-pixel criterion. Intersect the unmasked `Tools/Fir.py` geometry with 20 horizontal planes from 0.25 to 9.75 m, then compare left and right extremes at 12 yaw angles 15° apart. Across 480 samples relative to 21,108-triangle LOD0, LOD2 (2,738 faces) has p95 / max absolute movement 0.123 / 0.292 m. LOD3 (440 faces) has 0.567 / 1.761 m. The shift proxy projects that sampled maximum using each tree's larger horizontal scale and field-edge depth. At 90° sticky selection the peak estimates are 2.92 and 17.58 px respectively. Mean eligible in-view counts within 2 px were 354.42 and zero before the extra rate and entry guards. LOD3 qualified zero in all five cases. These are sampled geometry estimates. Masked coverage, internal gaps, exact yaw, roll, materials, lighting and temporal blending could change the result.

## Repeat and handoff

Use an admitted x64 MSVC developer shell at the source root, Python 3.12 and NumPy 2.4.4. Keep outputs private in a fresh ignored directory. The TU returns nonzero for recipe mismatch.

```powershell
$dir = New-Item -ItemType Directory -Path Local/Meadow/TierReplay
cl /nologo /std:c++17 /O2 /EHsc /W4 /WX /permissive- /fp:precise /Fo"$dir/Firs.obj" /Fe"$dir/Firs.exe" Tools/Performance/Canopy/Tiers/Firs.cpp
if ($LASTEXITCODE) { throw "Compile failed" }
& "$dir/Firs.exe" | Set-Content -Encoding ascii "$dir/Firs.txt"
if ($LASTEXITCODE) { throw "Check recipe" }
$env:OPENBLAS_NUM_THREADS = '1'
python -B -m unittest Tools.Performance.Canopy.Tiers.TestRoute
python -B -m Tools.Performance.Canopy.Tiers.Route "$dir/Firs.txt"
```

**NOT RUN** for live B05, B04, cooked fallback, imagery, speed, visibility, GPU cost and memory. Core should first compare moving silhouettes on the same route at fixed and changing FOV with the existing actor and a separately granted conventional fallback experiment. Check mist, gusts, moon and grazing light, VSM warnings, transition budgets and placement stability. Preserve collision, material phase, per-instance randomness and bounds. Avoid reordering or rebuilding HISM batches on turns. Rollback is to omit the offline experiment.
