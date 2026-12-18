# O11.2, O11.9 and O11.11 · Windward sprint comparison

Optimization on `codex/optimization-turn-comparison` at `8dfabac`, based on [#54](https://github.com/Kgray44/The-Unwritten-Lands/pull/54) at `f86c6c2`. Core owns Unreal and the integration reader. This return adds offline readers and tests only.

## Standalone PIE at Core 090

**FAIL** · At `10ee146` the initial placement log used two sequence counters. The idle and scanning lambdas instantiated different local statics. Keep the receipt rejected. Core moved the counter out of the template at `88b625b`.

**PASS** · Two separate released Core integration windows at `88b625b` completed the 60 Hz Windward course. Both ran the v7 recipe, native work, lens and track. One also recorded ordered placement proof. The original strict reader rejected editor frames that advanced without an equal increase in game time. The Core integration reader used here has Git blobs `45b38463f` for TurnSurvey, `077fb4917` for TurnReceipt and `c5ff0a698` for TurnWork. The latter two were local Core revisions during review. Preserve Core's separate admission checks. The initial comparison branch had only the Optimization reader. Core's reader is included after the 090 merge below.

The new independent check matched every native frame against its printed suffix across wraparound, the start and all four leg boundaries. Both runs showed 261 serial updates, one additional global frame in warmup and two in leg one. The 1,441 samples join by game tick. No relabeling or interpolation. Both walks released both keys and stopped sprinting after one tick.

The placement run verified the first local submission against **108 populated returns, 8,532 plants and two bare returns**. Every ordered translation, rotation, scale and instancing seed matched within that walk. There were 160 populated additions, 146 populated removals and no replacements. The comparison has no transform witness across different processes.

**PASS** · Same recorded camera, movement, populations and populated tile membership on every tick. At the three turns, 14, 15 and 14 previously outside batches became potential contributors without waiting for new arrivals. Keep these conservative bounds separate from pixel visibility. There were 160 unknown bound observations in each run.

**FAIL** · Exact native schedule agreement. Fourteen warmup updates differed, starting at relative tick −112. During the sprint the only differences were removal order at ticks 248, 320, 344 and 356. No missing updates. A FIFO can select different victims even with identical visible batch counts. Preserve the order and keep the strict mismatch result.

## Stock observations

The work-only arm recorded 240 measured updates and 123 scans. The instrumented game-thread update summed to 79.237 ms across the walk. Placement accounted for 45.880 ms, including 32.643 ms on populated returns. Retirement summed to 11.411 ms, registration to 2.887 ms and submission to 4.265 ms. Fourteen updates exceeded 1.5 ms. The Python lens section alone recorded 0.3613 ms at p95. These are observations in one integration window, with no paired speedup or quiet performance verdict.

The largest original transform allocation was 13,824 bytes. Live instance-array capacity at submission peaked at 678,144 bytes. Under the existing 24-retired-entry model, 46 populated returns matched with the 1.5 MiB budget, 10 at half budget and zero with retention disabled. Active plus retired transform payload peaked at 1,216,512 bytes in the full model. This excludes allocator overhead, HISM tree completion, rendering, transient work and GPU allocations. No reuse was enabled in either run.

## Reproduction and limits

Use matching reader and survey sources. Supply two different released non-overlapping windows of the same role, job and primary revision. The arm names are `track`, `work`, `proof` and `demand`. A proof versus demand comparison changes two observer switches. It can localize disagreement only. Other comparisons allow at most one switch change.

```text
python -B -m Tools.Performance.Perception.TurnCompare --reference work STOCK_LOG STOCK_LEASE --candidate proof PROOF_LOG PROOF_LEASE --revision PRIMARY_SHA
```

Exit 0 indicates matching recorded observations, 2 indicates drift and 1 rejects evidence. Only aggregate diagnostics leave the reader. For this pair expect 2. Remove the two readers and their tests to withdraw. There is no change to rendering, simulation, authority, terrain, saves or multiplayer.

**PASS** · Combined source rehearsal `69466a2` with [#51](https://github.com/Kgray44/The-Unwritten-Lands/pull/51) at `604631e`, [#50](https://github.com/Kgray44/The-Unwritten-Lands/pull/50) at `4e84ed2` and [#43](https://github.com/Kgray44/The-Unwritten-Lands/pull/43) at `9f2fef9` passed 551 current tests in 93 modules, 124 historical tests and five budget simulations.

**NOT RUN** · Matched production timing, rendered equivalence during turns, packaged and network acceptance, long soak and owner acceptance. Next compare the exact retirement orders against the proposed store with the same recorded wall times. Keep stock as the fallback and keep all performance claims open.

## 090 · Standalone cache trial at `68ec903`

Core implemented an explicit `-MeadowReuse` trial and `-MeadowStock` control. Both use the same 48 m range, 4-add limit and 1.5 ms elapsed-time guard. The candidate keeps original populated transform arrays for at most 48 retired keys, with a 6.5 s wall-clock lifetime and 1.5 MiB shared active and retired payload cap. It releases the HISM components. No extra visibility rejection or predictive preparation is needed for a hit. These findings apply to this specific standalone trial revision.

Optimization added the [cache replay](../../../Tools/Performance/Perception/TurnResidency.py) at `4ff0edc`, the visit comparison at `e3f28f9` and the [four-run reader](../../../Tools/Performance/Perception/TurnCrossover.py) at `d7a2fd3`. Use all four released logs with their own leases, Core's survey and receipt sources from `68ec903` and these offline readers. A lease with the wrong role, revision or child, a missing report or a changed control prevents the comparison. The command writes aggregate results to standard output.

```text
python -B -m Tools.Performance.Perception.TurnCrossover --revision PRIMARY_SHA --a1 A1_LOG A1_LEASE --b1 B1_LOG B1_LEASE --b2 B2_LOG B2_LEASE --a2 A2_LOG A2_LEASE
```

### What the cache actually reused

**PASS** · The separate reuse and ordered-proof walk matched 108 populated returns, 8,532 plants and two bare returns against their first same-walk submissions. The cache supplied 82 batches containing 6,966 plants. This verifies repeatable inputs under reuse. It does not compare transform bits across processes.

**PASS** · All 83 cache reports in that proof walk and 82 and 85 reports in the two reuse walks below agreed with independent replay. The checker requires one correctly stamped report after each update with additions, including warmup. It checks cumulative hits, plants, charged capacity and retired count in observed order. The replay assumes stable inputs and continuous permission. A discrepancy can reflect real pressure or invalidation and must be investigated before comparing costs.

Peak reported array capacity was 1,382,400 bytes, plus 4,432 bytes reported for map storage. Neither value measures total process residency. The largest reported retired count at an addition was 44. The replay reached 48 between these reports. Changing the order of same-update retirements to ascending or descending key order changed no modeled decisions at 48 slots on the two earlier `88b625b` runs. At 24 slots the descending order dropped both from 46 to 44 matches. With a half budget the model matched 10 and with zero budget it matched none. These are offline sensitivities, with no change to native behavior.

### Work and motion

All four standalone PIE runs used the same script, camera path, 1,441 observations, 240 measured meadow updates, 48 opening populated keys, 160 populated additions, 146 populated removals, 108 populated returns, and equal counts per key. Each closed with input released. No ordered-proof observer ran in these four windows.

| Run in order | Reused batches | Reused plants | Update total ms | Placement total ms | Update p95 ms | Updates over 1.5 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| A1 stock | 0 | 0 | 83.473 | 47.969 | 1.536 | 16 |
| B1 reuse | 74 | 6,145 | 57.259 | 22.957 | 1.193 | 4 |
| B2 reuse | 82 | 6,966 | 51.298 | 20.108 | 0.997 | 2 |
| A2 stock | 0 | 0 | 76.148 | 44.270 | 1.497 | 12 |

Recorded update totals were 31.4% and 32.6% lower within the two pairs. This is a small integration sample of instrumented game-thread sections. The real-time cap changed how many tiles were processed per update. The measurements exclude rendering, async completion and diagnostic output after the update timer. They cannot establish frame-rate improvement, quiet timing or unchanged appearance.

**FAIL** · Identical per-tick membership. Inventory differed on 330 ticks in the forward pair and 204 in the reverse pair. The two stock runs differed on 324 and the two reuse runs differed on 90. At the first turn, tick 362, A1 removed ten tiles and added two while B1 removed ten and added four. Do not attribute each difference to reuse.

Pair only equal-length visit histories with overlapping intervals, separately for every populated key. All four histories paired without missing or ambiguous visits. Of 160 arrivals, both reuse observations came earlier than either stock observation for 11, both fell within the stock range for 138, both came later for four and seven were mixed. The two consistent delays deserve motion review.

| Inspect ticks | A1 and A2 | B1 / B2 | Plants across two batches | Nearest nominal XY cell just before first reuse arrival |
| --- | ---: | ---: | ---: | --- |
| 608–614 | 608 | 614 / 614 | 149 | 47.895 m at 613, center 32.30° off heading |
| 656–668 | 656 | 662 / 668 | 190 | 49.328 m at 661, center 72.17° off heading |

At 60 Hz these differences span 100–200 ms of simulation time. Distance to a tile rectangle does not locate a blade or establish that the player sees a change. The command returned 2 for real drift and 1 for both reversed chronology and repeated receipts.

**NOT RUN** · Rendered review at the delayed arrivals, quiet frame tails, sustained memory and pressure recovery, packaged and multiplayer qualification. Optimization recommended opt-in pending those checks. For this trial revision use `-MeadowStock` to bypass the trial. The comparison code can be withdrawn independently. No changes to authority, saves or simulation were made by the readers.

**PASS** · Final combined source rehearsal `613540a` with the same three sibling heads passed 563 current checks across 95 modules, 124 historical checks and five budget simulations. The standalone crossover used the actual Core readers as described above.

## Core 090 solo default and replay checks

Core subsequently enabled the cache by default for normal solo play at [`dd995fc`](https://github.com/Kgray44/The-Unwritten-Lands/commit/dd995fc69e98e7e0db780f242037f402fafeff41). The turn survey still requires the explicit reuse flag. Preserve `-MeadowStock` for rollback. Core's default Windward ford check saw no cache hits. Keep the delayed arrivals above open for rendered inspection. No packaged result, owner acceptance or multiplayer benefit follows from this change.

**PASS** · On the published Core sources with only this comparison's eight Python modules added, 503 current and 157 historical tests passed. The separate replay harness initially omitted a JSON import. The corrected harness reproduced the real drift result and rejected reversed and repeated inputs. No evidence or audited tool needed changing for that harness failure.

The [#41](https://github.com/Kgray44/The-Unwritten-Lands/pull/41) merge reconciles the prior 089 river check with Core's identical waterline hashes. [#53](https://github.com/Kgray44/The-Unwritten-Lands/pull/53) and [#54](https://github.com/Kgray44/The-Unwritten-Lands/pull/54) retain their scoped returns. No gameplay changes relative to Core are in this stack. The integrated head `d406226` passed 505 current checks across 84 modules and 157 historical checks. The four-run CLI again reproduced both delayed windows and correctly rejected reversed or repeated leases.

**PASS** · Rehearsal `c070be4` combined the same O11 comparison at `d406226`, [#51](https://github.com/Kgray44/The-Unwritten-Lands/pull/51) at `88625df`, [#50](https://github.com/Kgray44/The-Unwritten-Lands/pull/50) at `4e84ed2`, [#43](https://github.com/Kgray44/The-Unwritten-Lands/pull/43) at `9f2fef9` and the separate `c22b2b3` Free Gaze integration. All 532 current tests across 89 modules, 157 historical checks and five shared-budget simulations passed. This was a temporary text-only rehearsal. The camera changed after the four Windward runs. Repeat motion review on the intended camera revision.
