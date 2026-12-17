# O05 · Moving the rain volume

Optimization lead, `codex/optimization-motion`, Core 037 `a7b1574`. [RainWrap.py](../../../Tools/Performance/Motion/RainWrap.py) emits an independent one-header proposal. The [motion trace](O05-Trace.md) and [capacity experiment](O05-Capacity.md) are separate trials. No gameplay or packaged change here.

## Measured work

The two 480-sample cumulative rain reports in 037-Pair recorded 0.4742 and 0.4624 ms mean calling-thread work. They do not time the coordinate step alone. Rainfall.cpp advances 7,200 drops and calls NearEye on three axes before any rejection, for 21,600 evaluations per active call. On the synthetic 60 Hz route 5,162,849 of 5,184,000 axes (99.59%) were already inside. The extreme camera route still had 4,820,833 (92.99%) inside.

The proposal keeps the coordinate when the original floor quotient would round down to zero. It requires the 1,080 cm radius and the MSVC precise floating-point mode. It leaves the floor expression in place for wraps, other radii and other modes. Keep the original if the compiler or arithmetic policy changes. There is no lower drop count, local-space camera following, animation shortcut or change to the impact random stream.

**PASS** for 8,910 edge probes including adjacent doubles, signed zero and multiple spans. **PASS** for 72,835,200 bitwise axis comparisons on ten synthetic replays, with matching ordered cone and flat-ground crossing decisions within each pair. Each lasts four seconds at 30, 60, 120, 165 Hz or variable steps, with or without a 340 m camera cut and reversal every quarter second. The harness uses deterministic starting particles and a synthetic gust path. It checks trial versus control at the same cadence. Counts need not match between rates. The flat plane does not exercise native terrain, moving water, skeletal sockets or rendering.

**FAIL** for an earlier unguarded /fp:fast boundary assertion. The failure did not reproduce when recording mismatches changed code generation. The precise cause is unresolved. **PASS** for the final /fp:fast build with the shortcut statically verified off. Do not enable the shortcut for that mode.

## CPU pilot

MSVC x64, C++20, /O2 /Ox /Ot /Ob2 /Oi /fp:precise. One warm-up pair followed by eight alternating pairs per camera condition. Each observation is mean microseconds per simulated frame across 240 updates. Brackets show min and max. A resident editor and a compiler were present at both checks, and this process ran at idle priority. The pilot is sensitive to scheduling and CPU clocks.

| 60 Hz CPU route | Control median µs | Trial median µs | Difference of medians | Paired wins |
|---|---:|---:|---:|---:|
| Continuous | 32.407 [25.438–38.281] | 23.484 [22.874–24.540] | 8.923 µs (27.5%) | 8/8 |
| Cuts | 34.356 [26.160–38.160] | 25.108 [24.201–26.523] | 9.247 µs (26.9%) | 8/8 |

The smallest paired saving was 0.353 µs on cuts. This is about 0.009 ms median for **just the coordinate update**. No conclusion about UE frame time. Actual code generation inside the full loop may differ. **NOT RUN** for native cost, visuals and multiplayer. Keep the proposal separate until three or more matched alternating B07 runs show a useful signal.

## Replay

Use a private, preflighted scratch directory in an x64 Developer PowerShell. Run at the root, with no player competing for resources. Omit timing when conditions are unsuitable.

```powershell
python -B -m unittest Tools.Performance.Motion.TestRainWrap
python -B Tools/Performance/Motion/RainWrap.py | git apply --check -
python -B Tools/Performance/Motion/RainWrap.py --probe | Set-Content "$scratch/RainTrial.h" -Encoding ascii
cl.exe /nologo /std:c++20 /O2 /Ox /Ot /Ob2 /Oi /fp:precise /DRAIN_EXPECT_ACTIVE=1 /EHsc /W4 /WX /permissive- "/I$scratch" "/Fo$scratch/Rain.obj" "/Fe$scratch/Rain.exe" Tools/Performance/Motion/RainReplay.cpp
& "$scratch/Rain.exe" --time
```

Repeat with /fp:fast and /DRAIN_EXPECT_ACTIVE=0, omitting `--time`. For Core integration compare equal clocks, drop positions, soil and character hits, shore and shoulder splashes, camera cuts and lens changes in motion. Roll back only the insertion inside NearEye.
