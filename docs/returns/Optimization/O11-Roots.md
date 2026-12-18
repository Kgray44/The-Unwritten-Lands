# O11.9 and O11.11 · Windward creek roots, 092

Optimization · `codex/optimization-windward-roots` at `30d2507` plus the authored hull check, over #60. Core owns UE integration, native changes and publication. The reader and fixtures add no packaged code or retained game memory.

## Does the new lookup help where it runs?

Core revision `c633a31ec1285e87223a91ab3f6625dbb38d03f5` uses a 16 × 16 table of signed grid keys and borrowed node pointers for a single synchronous solo tile placement. A matching slot also remembers an absent node. A collision returns to the map. This may reduce repeated lookups as neighboring blades cross the same triangles. Terrain, normals, water, authoritative simulation, density and the four-add / 1.5 ms scheduling limit stay unchanged.

**PASS** · Five independent closed editor receipts. UE 5.9, Windward v7, solo sprint and three reversals. The separate `092-Bed` proof enabled both transform and node reuse. Across 102 distinct keys, 33 exercised the fine path. 65,772 opening and 42,088 later first-visit queries agreed with the reference on hit status and on exact height bits when present. These 107,860 comparisons include bounds failures and misses. They do not count map hits. Replayed 84 cache reports. All 108 populated returns reused 8,532 ordered transforms equal to their own first submissions. Cross-process first-transform equivalence remains open.

All four timed runs used `-TurnSurvey -TurnLens -TurnTrack -TurnWork`. A1 and A2 added `-MeadowStock`. B1 and B2 used neither meadow switch, so only the node optimization ran. All four suppressed transform reuse. The proof contributed no durations. Matches require equal population, key, ordinal and route leg. All 164 measured additions matched in each comparison, including four bare additions. Opening and release excluded.

| Instrumented CPU cost, ms | A1 | B1 | B2 | A2 |
| --- | ---: | ---: | ---: | ---: |
| Placement on 52 visits to fine-path keys, 3,572 plants | 35.733 | 30.088 | 29.018 | 38.224 |
| Placement on 112 other visits, 8,472 plants | 13.610 | 15.454 | 13.768 | 13.578 |
| All placement | 49.343 | 45.542 | 42.786 | 51.803 |
| All 240 meadow updates | 88.317 | 83.104 | 80.072 | 90.099 |
| Update p95 | 1.5802 | 1.5807 | 1.4309 | 1.5858 |
| Update maximum | 2.0786 | 2.4215 | 1.9499 | 3.3412 |
| Updates above 1.5 ms | 18 | 17 | 9 | 21 |

Fine-path placement fell **15.8%** forward (41 of 52 cheaper) and **24.1%** in reverse (44 of 52 cheaper). Restricting to exactly the same tick retained 29 visits forward (20.597 → 18.318 ms) and 39 in reverse (28.799 → 22.432 ms). Control totals rose in both pairs. The first candidate peak was worse. Another editor was open, instrumentation adds cost and schedules moved. This is evidence for a local CPU effect only.

## Which frames need motion review?

**FAIL** · Identical schedules. The 1,441 recorded poses matched, yet populated membership differed on 354 forward and 180 reverse ticks. Even repeats differed on 36 stock and 198 candidate ticks. Of 160 paired populated arrivals, 22 were earlier than both controls, 83 within their range, 41 mixed and 14 later than both. In each interval below, both stock runs scanned and added the pair at the first tick. Both candidates had scanned six ticks before, skipped the opening scan and added the pair six ticks later (100 ms of route time). Only four of the fourteen keys exercised the fine path. This does not isolate a cause.

| Ticks absent on both candidates, inclusive | Plants | Closest possible root XY, cm | Within 4,800 cm | Within 4,843 cm |
| --- | ---: | ---: | ---: | ---: |
| 404–409 | 196 | 4,851.22 | 0 | 0 |
| 452–457 | 212 | 4,926.03 | 0 | 0 |
| **500–505** | **198** | **4,785.76** | **2** | **7** |
| 512–517 | 158 | 4,833.17 | 0 | 1 |
| 1310–1315 | 223 | 4,819.94 | 0 | 2 |
| 1358–1363 | 164 | 4,971.31 | 0 | 0 |
| 1382–1387 | 152 | 4,841.86 | 0 | 1 |

The [same conservative stone test](O11-Residency.md#090--how-close-were-the-four-late-batches) includes every regular center plus every plausible stone-fringe attempt. The two within 48 m are fringe attempts. With the C++ default GrassCover of one, the 0.965624 roll cannot pass even the generous 0.796380 density ceiling. The 0.106563 roll could pass that test. The survey checks stability of the setting without publishing its value.

The ideal convex hull from `GroveArt._boulder` excludes **both** attempts regardless of density. Applying the native 16 support planes after scale, roll and yaw to all 3,000 accepted stones gives minimum gaps of 115.113 and 117.175 cm. The attempts require ≤85.649 and ≤90.206 cm respectively. **Conditional model only** · `RockFit` checks shape counts without verifying the installed hull vertices. Keep both in the bound. The 43 cm sensitivity omits mesh width and cannot establish visibility, HISM culling, actual wind or a pop.

## Reproduce

- Run `python -B -m Tools.Performance.Perception.TurnCrossover --revision FULL_SHA --a1 LOG LEASE --b1 LOG LEASE --b2 LOG LEASE --a2 LOG LEASE --bed-proof LOG LEASE --check-sites` from a full checkout. Each pair uses its own released Core window. Exit 2 denotes drift. Duplicate and reversed windows return 1.
- Compile `Tools/Performance/Perception/CheckTurnSites.cpp` as C++20. Recheck the inputs with the reader before using the bounds.
- For the portable sampler test run `python -B -c "from Tools.Performance.Perception.BedFixture import source; from pathlib import Path; Path('RootBed.inl').write_bytes(source())"` in a disposable working directory with this checkout on PYTHONPATH. Compile `CheckRootBed.cpp` with that include directory, MSVC C++20, /fp:precise /O2 /EHsc /W4 /WX. The harness uses Core's reviewed sampler verbatim, simple stand-ins for engine types and the native triangle and root-hull algorithms.
- **PASS** · 44,602 synthetic sample pairs across dense and sparse grids, including outside faces, plus signed alias, repeated missing node, zero-weight corner, sloped hull and second narrow footprint checks. Backing reads versus stock were 5,425 / 62,883 and 4,871 / 57,041. The portable table occupied 4,096 bytes. These counts include early exits and depend on synthetic order. The actual UE stack, cache misses and timing require native measurement.

**NOT RUN** · Quiet frame pacing, continuous visual comparison, packaged node isolation, multiplayer and owner acceptance. Review the actual transforms and matching images at 499–506 first. Compare a bounded wake-up when a skipped tile becomes eligible, preserving the scheduling limit. Core can omit the diagnostic files independently. Disable both live optimizations with `-MeadowStock` or retain 091.

**PASS** · Combined tree `01af159` of `30d2507` and Core `bb1d6b0` passed 520 current checks and 157 historical checks, both receipt series and the cold proof. The separate portable C++ checks include the subsequent authored rock test.
