# O01 · Skip distant creek checks during fir placement

Optimization, `codex/optimization-observatory` on creek source `de7674e`. See the [register](README.md) for return revisions and [shadow record](O01.md) for B04. Scope is a portable CPU experiment and an unapplied opt-in patch. Core owns `Island.cpp`.

## Result

**PASS** for the standalone v3 replay. The candidate skipped **98.68%** of segment projections on Windward. All 7,381 candidate firs kept the same decision in the same order. The 39 exclusions leave 7,342 firs as observed in 032-Ford. The saved lattice digest alone cannot verify this result.

| Case | Full scan | Bounds check then full scan |
|---|---:|---:|
| Windward, 152 nodes, exact segment projections | 1,110,976 | 14,716 |
| Projections across 25 v3 recipes | 35,347,946 | 353,737 |
| Fir exclusions across 351,863 candidates | 311 | 311 |
| Windward bank check median, ms | 3.4463 | 0.05375 |
| Windward bank check min–max, ms | 2.3200–3.6146 | 0.0414–0.0695 |

**NOT RUN** for UE compilation, full placement time, runtime collision, multiplayer, visuals, packaged tests or FPS. Do not subtract this microbenchmark from a game frame. In 032-Ford the logged full fir placement was 13.89 ms and registration 97.01 ms. This experiment addresses just the channel test inside placement. It leaves registration and the renderer untouched.

## Why the test can skip work

In `AIsland::Populate`, every otherwise eligible fir may project its centre onto every creek segment. Build one local XY box from the channel nodes per population. Every projected point on a clamped segment is inside that box. An excluded fir has to be inside the box expanded by its own radius in both axes. A further centimetre of slack protects the broad phase near floating-point boundaries. All survivors take the original strict squared-distance test, including its denominator floor and endpoint clamping. No new per-fir storage, camera dependence, reseeding or changed exclusion radius. A winding creek spanning most of an island may give little benefit.

[BankReplay.cpp](../../../Tools/Performance/Canopy/Bank/BankReplay.cpp) calls production `TerrainHeight`, `HabitatAt`, `TraceCreek` and `Rill::Build`. It mirrors the v3 tree-only candidate loop at default 0.64f cover. It compares the full exclusion vector and checks endpoint, repeated point, exact tangency, inside, outside and distant cases. The test covered 13 channel and 12 dry recipes at radii 256, 512 and 1024 m with relief 84 m. It includes seed 1166 at 512 m. Do not extend the claim to edited scatter settings without rerunning.

## Reproduce

In an x64 Visual Studio developer shell from the source root after storage and workload checks, use an existing ignored output directory. Assertions must remain enabled.

```text
cl /std:c++17 /O2 /EHsc /W4 /WX /FoLocal\CanopyBank\BankReplay.obj /FeLocal\CanopyBank\BankReplay.exe Tools\Performance\Canopy\Bank\BankReplay.cpp
Local\CanopyBank\BankReplay.exe
git apply --check Tools/Performance/Canopy/Bank/FirBankBounds.patch
```

One MSVC 19.44.35228 x64 process, single thread on the development laptop, no engine launched. The timer includes one bounds build per candidate pass and writing decisions. It excludes terrain generation, candidate generation and result comparisons. One warm-up per variant followed by eight alternating AB/BA pairs, A full and B bounded. The median difference B−A is −3.39255 ms (−98.44% against the full median). Timings drifted during the run with other desktop work and an existing editor. Use projection counts and exact decisions as the stable evidence. Host power, temperature and clock were uncontrolled.

| Order | A ms | B ms |
|---|---:|---:|
| AB | 3.3932 | 0.0665 |
| BA | 3.5876 | 0.0638 |
| AB | 3.6142 | 0.0695 |
| BA | 3.4994 | 0.0614 |
| AB | 3.6146 | 0.0461 |
| BA | 2.3558 | 0.0424 |
| AB | 2.4237 | 0.0429 |
| BA | 2.3200 | 0.0414 |

## Core trial and rollback

**PASS** for `git apply --check` at `de7674e`. The installed UE 5.9 `FBox2D` exposes scalar `ExpandBy` and strict `IsInside`. [FirBankBounds.patch](../../../Tools/Performance/Canopy/Bank/FirBankBounds.patch) uses that engine API. The portable replay uses equivalent scalar math. The patch leaves the optimization disabled by default and excluded from Shipping.

Next, Core can review the patch and compare the same Development binary without and with `-FirBankBounds` on every role in separate admitted runs. Repeat B11 and B04 windward032 with the same assets, seed, recipe and camera. Record `GENESIS_GROVE SM_FirNanite` placement and registration separately plus island total and worst frame. Require identical ordered transforms, obstacle hits, 7,342 firs, creek collision and wetness, v3 visit and paired admission. Recheck dry, v1, v2 and Five Faces. Reject on any mismatch. Omit the flag for immediate rollback or reverse just the reviewed patch. No asset or save migration.
