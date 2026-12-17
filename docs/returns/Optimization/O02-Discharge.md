# O02 · Verify the two-pass discharge change

Optimization owns only `Tools/Performance/Ocean/Discharge/` and this return on `codex/optimization-discharge-parity`. [Campaign register](https://github.com/Kgray44/The-Unwritten-Lands/pull/9). Genesis Core owns both production inputs. The independent fit prototype was retired locally when the same optimization appeared in Core. This return compares the actual implementations and carries no replacement code or runtime switches.

## Result for Core

**PASS** at `b00a127` for exact arithmetic and standalone performance. Baseline [Core 056](https://github.com/Kgray44/The-Unwritten-Lands/commit/1f650b7a6e75494f7644f4d4b9af0fe107b8a244) has CoastDischarge.h blob `1de5b5ed454e863fb042f887521228b011cb27e7`. The updated Core workspace candidate had normalized Git blob `6f6c64738adaef2d2454b4ab786da82c36b87660`. It was uncommitted at test time. The utility validates all eight shared project headers and both discharge inputs, then changes only the candidate type name in a temporary directory. An unrecognized input stops the run.

On Windward 1166 at 512 m, 056-CoastPair had previously reported 19.7438 / 11.9264 ms of discharge fitting on the host and peer, before CSV capture. That historical PIE observation is separate from the test below.

| MSVC standalone Windward fit | Median ms | Range ms |
|---|---:|---:|
| 056 original | 13.2324 | 11.5611–14.1393 |
| Core candidate | 6.5853 | 5.1309–7.9449 |

**6.6471 ms lower median (50.23%)** across 12 alternating AB/BA pairs after two warm-up pairs. Median within-pair saving 6.7524 ms. All 12 favored the candidate. One process on the AERO X16, idle scheduling priority, x64 MSVC C++20 /O2 /fp:precise /W4 /WX. Timer includes Build, local profile allocation and release. It excludes terrain, route construction, full mesh generation, comparisons and process startup. One resident human editor, no game, second renderer, cl or shader worker observed at timing endpoints. Sampled host utilization 28.1%. Power, thermal state, clocks and intervening activity were uncontrolled. Repeat on matching UE builds before extrapolating. This is a startup calculation and yields no gameplay frame-rate claim.

| Seed | Radius m | Stations | Required full refit | Calls before / after | Reserved payload bytes | Velocity probes |
|---:|---:|---:|---:|---:|---:|---:|
| 1166 | 512 | 685 | 3 | 65,760 / 33,024 | 12,000 | 36,750 |
| 109 | 512 | 540 | 3 | 51,840 / 26,064 | 9,360 | 28,665 |
| 31 | 512 | 650 | 2 | 62,400 / 31,296 | 11,120 | 34,055 |
| 456 | 512 | 590 | 7 | 56,640 / 28,656 | 10,480 | 32,095 |
| 3328 | 512 | 255 | 9 | 24,480 / 12,672 | 4,480 | 13,720 |
| 1166 | 256 | 145 | 15 | 13,920 / 7,680 | 2,800 | 8,575 |
| 1166 | 1024 | 1,190 | 17 | 114,240 / 57,936 | 20,400 | 62,475 |

Of 4,055 stations, 56 needed a second full sample. Queries fell by 191,952 (49.31%) overall, including 32,736 (49.78%) on Windward. Each of the 2,560 gain slots, including the unused tail, and the rate were bit-identical. End matched. Velocity components, depth and bed compared bitwise on 216,335 probes across reach endpoints, intermediate stations and both banks, including 1,461 wet reverse-flow probes. The zero, one and dry two-point cases preserved the failure path. The private negative control multiplying the simple gain by 1.000001 failed at the gain comparison as intended. Three Python tests also passed. Running the five-seed Tests/Discharge.cpp suite against each header with only include and type adaptation gave identical output including target flux, mean and worst deviations and return counts.

The new implementation retains the first sweep's signed flux and peak speed and uses the original simple solution only when it meets the same cap predicate. It resamples capped stations and runs the same 19-step solve. Profile entries use two doubles per station. The reserve request is up to 40,880 bytes at 512 input path points, before the submerged extension. Allocator and capacity overhead are unmeasured. No samples are retained across builds. Reuse depends on the current pure sampler and immutable terrain throughout the call.

## Reproduce

Run in an admitted x64 MSVC environment. Once both blobs are local, omit the candidate root. Otherwise supply the exact reviewed Core directory. The utility reads the original blob from local Git without lazy fetching. It uses disposable compiler outputs under system temporary storage.

```powershell
python -B -m unittest Tools.Performance.Ocean.Discharge.TestDischarge
python -B -m Tools.Performance.Ocean.Discharge.Replay --candidate-root $core
python -B -m Tools.Performance.Ocean.Discharge.Replay --candidate-root $core --negative
python -B -m Tools.Performance.Ocean.Discharge.Replay --candidate-root $core --timing
```

**NOT RUN** for matched UE launches, end-to-end island savings, compiler equivalence under UE flags, memory peak, live contact or independent network agreement. Core can compare the two exact headers against identical surrounding source. Inspect three or more alternating v5 launches with ReachAudit and the existing FluxAudit, outlet, first/third person, save transition and host/client checks separately. Preserve contact, reversal and prior recipes. Reject on any mismatch. Omit the reader for rollback. Only Core may restore the original two-pass implementation if required. No game build, map, native script or asset changed here.
