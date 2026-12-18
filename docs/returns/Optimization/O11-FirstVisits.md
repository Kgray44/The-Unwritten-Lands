# O11.9 and O11.11 · Windward first visits

Optimization · `codex/optimization-windward-placement` · `70d3568` and `0ab61c3` over [#58](https://github.com/Kgray44/The-Unwritten-Lands/pull/58). Core owns the Development Editor placement recorder, the production meadow and all launches. No packaged timers or gameplay changes here.

## What remains after reuse?

**PASS** · Core's released 092 Cold standalone PIE proof on `f6a6c34` recorded 84 cache snapshots at addition time. Replaying the 11-second policy matched all of them. All 108 populated returns reused their original 8,532 ordered transforms exactly. With no regenerated populated returns, the remaining work came from opening the world, entering new grass and checking bare ground.

| Phase | Uncached batches | Candidate positions | Habitat evaluations | Fits | Seated plants | Fit ms | Seat ms | Other placement ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Before or at tick zero | 48 | 9,756 | 7,783 | 4,244 | 3,952 | 1.366 | 11.514 | 5.817 |
| New populated arrivals | 52 | 9,639 | 6,664 | 3,708 | 3,512 | 1.017 | 8.197 | 4.664 |
| Measured bare ground | 4 | 576 | 4 | 0 | 0 | 0 | 0 | 0.595 |
| Regenerated populated returns and release | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |

The three timing columns partition the placement timer. Fit includes any recursive refit. Seat aligns roots with terrain. Other includes all remaining placement work and observer overhead. Component registration, submission and rendering are outside placement. Durations are accumulated instrumented work, never FPS or per-frame savings. The unrounded partition totals agree with Core's combined reader across all 104 uncached additions.

**59.1%** of placement time on new populated arrivals went to root seating. The five costliest such batches accounted for **48.5%** of that seating time. The enclosing update can include more than one batch. Do not sum overlapping timers.

| Review tick | Plants | Seating ms | Placement ms | Entire meadow update ms |
| --- | ---: | ---: | ---: | ---: |
| 668 | 69 | 1.044 | 1.264 | 2.102 |
| 80 | 141 | 0.836 | 1.085 | 1.703 |
| 704 | 91 | 0.767 | 0.929 | 1.466 |
| 566 | 56 | 0.755 | 0.958 | 1.554 |
| 176 | 79 | 0.574 | 0.696 | 1.147 |

Tick 668 also appeared in the [earlier arrival review](O11-Residency.md). Camera and code changed. The tick alone cannot tie these observations to the same tile or to a rendered event.

## Reproduction and next experiment

Run `python -B -m Tools.Performance.Perception.TurnResidency proof LOG LEASE --revision FULL_CORE_SHA` with the complete source history. Inspect `retention.placement`. The reader checks the five reviewed native inputs, frame, update, key order, cache replay, proof coverage, count constraints and timing partition. A missing counter is legal only for an actual replayed hit. Earlier proofs remain readable without inventing zero costs. The public report omits coordinates and raw logs.

**NOT RUN** · Optimization of creek lookup, quiet timing, packaged placement instrumentation, motion equivalence, multiplayer and owner acceptance. A slow batch does not identify which lookup is expensive. Count repeated fine-grid node requests in the same seating operation first. The existing previous-face path in `BedAt` updates after the height-only return, so passing a previous face alone cannot populate that cache. Preserve triangle choice, float depth subtraction, exact hull crossings, boundary misses and the coarse fallback. Require equal ordered transforms on first visits as well as returns before measuring an alternative.

Core can integrate the readers independently of the HUD. Roll back by omitting this return. No change to physical terrain, density, residency budget, player settings, replication or world identity.

**PASS** · The combined source rehearsal `8aa2659` included Core `f4bdd63`, first-visit analysis `0ab61c3`, #51 `29d6fb7`, #50 `4e84ed2` and #43 `9f2fef9`. It passed 545 current checks across 90 modules, 157 historical checks and five budget simulations. The real 092 proof matched the combined reader. The earlier four-run replay preserved the drift verdict and rejected reversed and duplicate windows.
