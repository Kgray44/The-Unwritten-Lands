# O02 · Detached meadow seed preparation

Optimization / Meadow on `codex/optimization-meadow` against 034 `33f2cfb37a1935202a13b0688bb2b5bab5ca6d25`. Core owns `Meadow.cpp` and all integration. The [sampler](../../../Source/UnwrittenLands/Performance/Meadow/SeedStage.h) and [portable comparison](../../../Tools/Performance/Meadow/SeedStage.cpp) are independent of the game-thread budget proposal. Neither is active in the game.

## Boundary

The 034 game thread visits 144 sites per 12 m tile before HISM registration. The hypothesis is that moving habitat, slope and plant sampling off-thread could reduce single-tile stalls after accounting for copy and dispatch costs.

1. On the game thread, capture a unique serial, world/mesh epoch, tile and recipe values. Read original positions from the first 257² grid entries in centimetres. At most 8 × 8 positions are copied. Use the original `BedAt` at the jittered local XY where creek influence is possible. Preserve misses as missing and real zero heights as zero. A disjoint tile can skip those probes. The actor, reader callbacks and mesh buffers stay on the game thread.
2. Give one detached snapshot to a bounded UE task with lifetime-safe atomic epoch and cancellation signals. Cancel on movement out of interest. Increment the epoch on terrain, recipe, asset, override, travel or teardown changes. Worker output preserves site order, original terrain normal even on the modified bed, local position, yaw and three scale parameters. A missing result discards the whole batch. A valid zero count represents a remembered bare tile.
3. On return recheck cancellation, world, current interest and `Matches` against the outstanding ticket, then consume that ticket once. Core keeps slope orientation, rotator construction, `FitGrass` rock and bank trimming, actual transforms, wind, registration and component lifetime on the game thread. Keep the original instancing seed and cull settings. Never use this cosmetic data as collision. Drain all work before freeing signals.

## Reproduction

After a separate storage preflight, use the repository root in an x64 developer shell with an ignored `Local` directory.

```powershell
cl.exe /nologo /std:c++20 /O2 /EHsc /W4 /WX /permissive- /fp:precise /FoLocal\SeedStage.obj /FeLocal\SeedStage.exe Tools\Performance\Meadow\SeedStage.cpp
.\Local\SeedStage.exe
```

B05 uses a 48 m range and 600 camera samples at 10 Hz. Each six-second eastbound sprint at 7.2 m/s reverses back to the origin, repeated five times. This test compares the union of requested tile keys once per recipe. It excludes scheduling and churn. Each worker job receives a copy while the driver computes the independent full-stride reference. Only one job is outstanding at any time. The driver verifies a different thread executed the worker. The creek fixture reconstructs the 1166 course from the production trace and Rill functions, preserving row-major ownership of shared nodes and float channel subtraction. This is a synthetic surface fixture.

## Evidence

PASS · The campaign lead compiled the standalone comparison with MSVC C++20 and the flags above. Exit 0. Across 233 asynchronous tile jobs the full-grid reference and worker agreed exactly for all 6,530 accepted seeds in order, including XYZ, normal, yaw and all three scales. Both terrain diagonals, wet rejection, the v3 sand gate, creek lowering, slope inputs, radial exclusions, bare tiles, bad inputs, cancellation before execution, serial replacement and epoch mismatch were exercised. The cancellation check within an active row loop was inspected only. No race timing is inferred.

| Recipe | B05 unique tiles | B05 seeds | All test tiles | All seeds | Bare tiles | Bed hits / lowered over 0.01 cm | Wet / sand skips | Sloped seeds |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| v3 · 1166 · radius 512 m · relief 84 m | 106 | 3,299 | 123 | 3,956 | 10 | 4,592 / 2,489 | 195 / 2,354 | 657 |
| v2 · 109 · radius 256 m · relief 84 m | 106 | 2,520 | 110 | 2,574 | 32 | 0 / 0 | 3,737 / 0 | 54 |

The B05 fixtures use the native class default cover 1.0. Supplemental fixtures use 1.7 with slope alignment requested, then zero for a bare tile. The earlier 3,709-patch observation covers **48 resident tiles** after fitting at one camera. These fixtures count **106 distinct candidate tiles** over the route before fitting. The actual authored map cover, active overrides, position and fit exclusions must be captured to compare counts. The temporary `-MarramTrial` sets 2.35 in `GroundTrial.py`. That setting does not establish the saved map value. Portable equality under `/fp:precise` covers the two implementations in this executable only. Native UE build flags, vector intrinsics, authored geometry, transforms and registration need a separate comparison.

The MSVC build measured 3,928 bytes per detached input and 11,576 bytes per output. Count temporary copies, task state, buffers, transformations and any later component memory separately before choosing a queue cap.

NOT RUN · Live game-thread copy, UE task submission, slope rotation, bank and stone clearance, HISM upload, camera continuity and total frame-time impact. Bed lookup and duplicate jitter computation can offset the worker saving. No speedup or equivalent visual quality is established. Next integrate under a Core-only opt-in trial and record copy, queue, worker, stale rejection and registration time separately on matched B05 runs. Revert by disabling the adapter and removing the isolated source and test. No asset or save changes.
