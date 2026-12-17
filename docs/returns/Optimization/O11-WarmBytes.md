# O11.9 · Variable-size retired tiles

Optimization · `codex/optimization-region-hints` · `dcad092` from Core 072 `4b79855`. [Original forecast](O11-Meadow.md) · [Key census](https://github.com/Kgray44/The-Unwritten-Lands/pull/36).

## Does the fixed-size estimate survive a byte limit?

[WarmBytes](../../../Tools/Performance/Perception/WarmBytes.py) observes the original 48 m B05 switchback schedule after every stock decision. The simulated store takes only retired, nonempty metadata. Each record costs an illustrative 128 bytes. Paired synthetic keys have complementary variable sizes of 16–112 KiB so that each normal-pressure run admits 25.5 MiB cumulatively. A warm entry must match epoch, coordinate, dependency revisions and all ordered record IDs. A hit removes that entry before any same-frame retirement. Entries expire after 6.5 seconds. Earlier removal can result from the 24-entry FIFO limit, byte pressure or identity changes. Only a normal O06 input permits retention.

| Illustrative case | Peak KiB | Peak keys | Matching returns | Ordinary fallback | Evictions |
|---|---:|---:|---:|---:|---:|
| Fixed 64 KiB | 1,536 | 24 | 81 | 339 | 303 |
| Variable | 1,536 | 24 | 77 | 343 | 307 |
| Variable, half budget | 768 | 13 | 9 | 411 | 387 |
| Variable, continuous warning | 0 | 0 | 0 | 420 | 0 |

All four arms preserved the same sequence of 420 additions and 408 retirements, hash `5db2b7c3e3287e8283fd4c16646945a305824abcf85bb3560352511f376a8cb7`. Warning refused 408 retirements for reuse while leaving all stock work in place. The cap is sensitive to the size distribution. It covers only synthetic payload charges. Current stock memory, container overhead, outstanding frees, assets and render resources remain separate. These hits establish neither avoided placement nor a speedup.

**PASS** for 62 Perception tests on this branch, including nine new tests. Reproduce with `python -B -m unittest Tools.Performance.Perception.TestWarmBytes Tools.Performance.Perception.TestMeadowReplay` and `python -B -m Tools.Performance.Perception.WarmBytes`. Explicit unknown and critical pressure, world changes, revision or order mismatch, expiry, oversized payloads and stock identity have fixtures.

**NOT RUN** for actual byte counts, placement reuse, engine costs, fidelity, persistent edits, network and packaged acceptance. Keep reuse and prediction disabled. Next count populated returns in Core's read-only trial, then record ordered transform identity, actual charged bytes including allocator slack, and cost per return. Revert the two isolated Python files to withdraw.
