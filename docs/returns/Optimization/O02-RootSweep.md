# O02 · Can we skip empty grid crossings under grass?

Optimization · `codex/optimization-root-crossings` · `86bc364` on Core 073 `35f0629`. The four checked inputs are identical on 074 `8c2d724`. [Register](README.md) · [Key census](https://github.com/Kgray44/The-Unwritten-Lands/pull/36).

**Keep the stock algorithm.** The filter reduces the number of edge tests on coarse ground. The timing spread includes losses in every group. The true cost of seating within an update is still unknown.

[CoastRoots](https://github.com/Kgray44/The-Unwritten-Lands/blob/007a4b266af27aef6a82deca4590250718fb5f7a/Source/UnwrittenLands/CoastRoots.h) samples each of eight hull corners, every crossing of X, Y and X+Y grid lines, and interior lattice nodes. A seated tuft may be tested again after narrowing. Restrict each coordinate family to a conservative interval about the base. With local axis components U and V, the hull cannot extend beyond 74 |U| + 75 |V| cm. Add 0.05 cm slack. Only skip when the nearest line is farther than this extent and the extent is below half a pitch. If either axial family misses, the interior cannot contain a grid node. Preserve all calls on refined creek pitches, unreviewed scales, distant positions and nonqualifying compilers.

## Independent checks

Run `python -B -m Tools.Performance.Meadow.RootSweep.Trial` with one mode from an admitted x64 MSVC environment. The trial creates short-lived files under Local. `patch` prints one unapplied diff. `control` checks two unmodified solvers. `verify` checks ordered XY sample bits, count and correction bits. `native-test` reuses the original Tests/Roots.cpp assertions. `pairs` excludes instrumentation and alternates order after warm-up. The separate `unguarded --fp fast` mode deliberately tests the rejected path and cannot produce a candidate patch.

**PASS** on MSVC C++20 `/O2 /W4 /WX /EHsc /permissive- /fp:precise`. Each group uses 12,000 synthetic footprints on piecewise linear beds, including tilts, narrow scales and negative coordinates. The final group includes near-tangent, diagonal, degenerate and outside-domain inputs. Each stock group runs 288,000 edge tests. Bounds are extra nearest-line calculations. The synthetic sampler does not call the island mesh, BedAt or material systems.

| Pitch in cm | Floor samples | Positive corrections | Remaining edge tests | Bounds |
|---|---:|---:|---:|---:|
| 400 | 118,952 | 10,052 | 110,656 | 35,228 |
| 200 and 800 | 125,415 | 10,102 | 119,000 | 29,870 |
| 25 and 50 | 480,499 | 11,351 | 288,000 | 0 |
| Boundary cases | 128,146 | 9,901 | 153,032 | 32,247 |

**FAIL** unguarded fast math at tangent case 49 in group four. A fast build skipped a terrain sample at Y = 736.86156272888184 cm. Conditional calls with constant flags also proved sensitive to instrumentation. The final generator leaves the original calls literally intact outside the tested compiler mode. **PASS** for fast control and fallback across 48,000 cases with no filters active, and for the original native assertions under both modes. Fast and precise differ even on the stock boundary set, 128,205 versus 128,146 samples. Do not pool these results. The local Development Editor shared response file specifies precise math.

## Kernel timing

One idle-priority synthetic run with a resident editor. Sampled process admission found no active game, second editor, compiler or shader work during measurement. The editor still consumed about 0.062 CPU seconds in the observed 0.766 wall seconds. Twelve alternating pairs per group. Times are milliseconds per 12,000 calls. Differences are within-pair trial minus stock. Independent medians do not have to subtract to this number.

| Pitch | Stock median | Trial median | Paired difference | Median % | Range % | Faster pairs |
|---|---:|---:|---:|---:|---:|---:|
| 400 | 2.9851 | 2.9614 | −0.0376 | −1.18 | −15.60 to +22.86 | 8 |
| 200 and 800 | 3.0858 | 3.0433 | −0.1765 | −5.25 | −35.02 to +41.27 | 8 |
| 25 and 50 | 12.6579 | 12.2624 | −0.1853 | −1.47 | −12.04 to +14.72 | 8 |
| Boundary cases | 3.1947 | 3.1111 | −0.1621 | −4.80 | −18.33 to +20.34 | 9 |

A repeat yielded to active play before measurement. Even the fine-grid fallback moved in time. Do not infer a whole-tile or frame-rate gain. No persistent storage is added by the proposal. Stack, allocations in the real sampler, GPU work and component residency remain unmeasured. **NOT RUN** for compiled gameplay, transform parity on real beds, wind and ground appearance in motion, physical performance, packaged play or multiplayer. Next measure stage costs, then pair original and trial on a captured transform stream only if placement is significant. Keep creek seams, blade roots and controlled camera reveals under review. Withhold the diff or restore the original header to roll back. No asset, world, save, simulation, collision or replication edits.
