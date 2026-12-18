# O11.2, O11.9 and O11.11 · Windward sprint comparison

Optimization on `codex/optimization-turn-comparison` at `8dfabac`, based on [#54](https://github.com/Kgray44/The-Unwritten-Lands/pull/54) at `f86c6c2`. Core owns Unreal and the integration reader. This return adds offline readers and tests only.

## Standalone PIE at Core 090

**FAIL** · At `10ee146` the initial placement log used two sequence counters. The idle and scanning lambdas instantiated different local statics. Keep the receipt rejected. Core moved the counter out of the template at `88b625b`.

**PASS** · Two separate released Core integration windows at `88b625b` completed the 60 Hz Windward course. Both ran the v7 recipe, native work, lens and track. One also recorded ordered placement proof. The original strict reader rejected editor frames that advanced without an equal increase in game time. The Core integration reader used here has Git blobs `45b38463f` for TurnSurvey, `077fb4917` for TurnReceipt and `c5ff0a698` for TurnWork. The latter two were local Core revisions during review. Preserve Core's separate admission checks. This branch alone has no permission to process a Core lease.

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
