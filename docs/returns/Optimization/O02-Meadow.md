# O02 · Meadow turn and removal budget

Optimization on `codex/optimization-meadow` against Windward 034 `33f2cfb37a1935202a13b0688bb2b5bab5ca6d25`. Genesis Core owns integration. [Campaign register](https://github.com/Kgray44/The-Unwritten-Lands/blob/codex/optimization-trials/docs/returns/Optimization/README.md) · [Detached seeds](O02-SeedStage.md) · [Audit](O10-Meadow.md) · [Fir checks](O01-Tiers.md)

## Why test this

`AIsland::UpdateMeadow` destroys every expired component before the first time check. It then starts at least one pending addition and checks the clock after each completed tile. The four-addition cap and 1.5 ms target leave the retirement burst and a single costly addition unbounded. A fast turn is a reproducible stress case.

[TileBudget.h](../../../Source/UnwrittenLands/Performance/Meadow/TileBudget.h) allows up to four additions and four removals per update. Count scan time. Prioritize the same pending keys, try removal first at capacity and recompute both sets on the next update. Use the most expensive operation of each type so far in this update as an estimate. Reserve half an addition for the first unknown removal. This last rule is a provisional heuristic. No prediction can preempt a costly tile. If scanning alone takes 1.5 ms persistently, this trial can stall. Reject it under persistent backlog.

At the maximum 62 m range, retained centres lie within 81 m. Disjoint squares with those centres fit within a circle of radius 81 + √72 m, fewer than 175 tile areas. A hard limit of 176 resident keys including bare ground bounds extras during motion. Deferred removal can keep additional HISMs, GPU resources and memory alive. It does not cap pending render-thread cleanup. No persistent queue or component references cross ticks. Tile geometry, fitting, placement, density, wind, materials, culling, collision and recipe remain untouched.

## Portable B05 replay

[BudgetReplay.cpp](../../../Tools/Performance/Meadow/BudgetReplay.cpp) uses 600 warm camera samples at 10 Hz, five out-and-back cycles with a 180° reversal every six seconds. Fixed cases use 7.2 m/s. Varying cases use the class sprint speed of 7.6 m/s with injected scan and tile spikes. Synthetic costs below are in µs. They are inputs to a deterministic model, never observed Unreal latency. Comparisons use the same poses and per-update costs with reproducible ties. UE map iteration and equal-priority order can differ.

| Range / scan, add, removal | Max removals | Peak keys | Over 1,500 µs | Worst µs | Updates with additions waiting | Missing far key observations |
|---|---:|---:|---:|---:|---:|---:|
| 20 m / 50, 700, 300 | 2 → 2 | 22 → 22 | 25 → 0 | 2,050 → 1,450 | 0 → 0 | 0 → 0 |
| 48 m / 50, 300, 120 | 14 → 4 | 64 → 70 | 9 → 0 | 2,030 → 1,490 | 32 → 23 | 69 → 38 |
| 62 m / 50, 300, 120 | 26 → 4 | 92 → 104 | 9 → 0 | 3,470 → 1,490 | 68 → 54 | 366 → 234 |
| 62 m / 50, 700, 300 | 26 → 4 | 92 → 126 | 214 → 0 | 8,550 → 1,450 | 155 → 182 | 534 → 668 |
| 48 m / varying | 12 → 4 | 64 → 74 | 38 → 5 | 20,740 → 2,870 | 36 → 39 | 63 → 35 |
| 62 m / varying | 26 → 4 | 92 → 113 | 87 → 6 | 44,400 → 2,870 | 95 → 105 | 381 → 342 |

**PASS** for count caps, recovery after 450 long jumps per range, re-evaluation, fixed-view convergence at five poses per range and no new starts at or past the time limit. Nine fixed-cost cases stayed within budget. At 62 m the removal peak fell by 22 operations (84.6%). Both methods had zero missing keys with centres within 27.5 m on all warm routes.

**FAIL** for a universal time guarantee or equivalent distant coverage. A burst with a cheap first addition and 1,900 µs second addition reached 2,075 µs. In the 62 m expensive fixed case, peak keys rose 37% and missing far observations increased 25%. Count an absent forward-half centre beyond 27.5 m and within range each time it occurs. This proxy cannot establish whether any grass is visible. Variable spikes apply to every operation of that type on a given update, exaggerating the worst burst. There is no run-to-run timing inference. Keep default off.

## Reproduce and return

Dry application also passed against 036 `ddfbcc0`. The [sector analysis](O01-MeadowCoverage.md) found coverage gaps missed by centre counts. Compare the [seed cache](O02-SeedReuse.md) separately before combining any scheduling changes. The [dedicated PIE route](O10-Route.md) is an offline-tested input driver. No live trial has been accepted.

From an x64 developer shell at the source root with a private ignored Local directory and a storage preflight, use

```powershell
cl.exe /nologo /std:c++20 /O2 /EHsc /W4 /WX /permissive- /fp:precise /FoLocal\BudgetReplay.obj /FeLocal\BudgetReplay.exe Tools\Performance\Meadow\BudgetReplay.cpp
if ($LASTEXITCODE) { throw "Compile failed" }
.\Local\BudgetReplay.exe
python -B Tools/Performance/Meadow/MeadowPatch.py | git apply --check --verbose -
```

**PASS** for MSVC portable replay and syntax-only compilation of the proposed 034 Meadow.cpp using local generated definitions and UE 5.9 includes. [MeadowPatch.py](../../../Tools/Performance/Meadow/MeadowPatch.py) generated a review diff that passed dry application on 034 and 035 `304497f`. The generator does not edit shared files. Core can review its output with the header, run UHT and build on current source. The only opt-in flags are for non-shipping standalone play outside preview. `-MeadowWork` records bounded diagnostics on either path. `-MeadowPace` enables the scheduler independently.

**NOT RUN** for a native linked trial, player-visible motion, actual CPU/GPU, registration, frame pacing, retained memory or multiplayer. First compare diagnostic streams and turn continuity separately. Then use three or more alternating pairs without work logging, with matching quality, clock, mode and instrumentation. Measure the logging overhead separately. Reject new gaps, drift, memory pressure or persistent queuing. Stop supplying both flags to restore stock scheduling, then omit the two-file proposal and isolated header for complete rollback. No world migration or package operation is necessary.
