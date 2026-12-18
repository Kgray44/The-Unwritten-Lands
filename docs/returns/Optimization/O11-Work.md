# O11 · What would a retired grass payload actually cost?

Optimization · `codex/optimization-sprint-work` · [campaign](README.md) · on [#41](https://github.com/Kgray44/The-Unwritten-Lands/pull/41) `8ed4ff0`. Reviewed with Core 088 `dacd8ea`. The [first sprint model](O11-Sprint.md) charged a fixed amount only after retirement. There is a problem with that assumption. Unreal consumes the ordered transforms during submission. Keeping that exact array available for a future return requires holding it while its tile is still active, or paying to reconstruct it later. The hierarchical instanced static mesh (HISM) readback cannot prove exact input equality.

## What the archives measured

[PlacementScope](../../../Tools/Performance/Perception/PlacementScope.py) at `de34af1` reads one closed run via `python -B -m Tools.Performance.Perception.PlacementScope LOG`. Add `--waterline` only on the last three rows. Each run recorded 81 populated arrivals, including 48 at spawn. Only the 55 tiles that reported removal, trimming or fringe fitting had a placement timestamp. Those tiles account for 4,877 of 6,920 plants. No time is imputed to the other 26.

| Closed PIE control | Sum over 55 timed additions, ms | Slowest reported addition, ms | Individual reports above 1.5 ms |
|---|---:|---:|---:|
| 082 Windward | 32.7695 | 1.9844 | 4 |
| 083 Native | 36.6721 | 3.0557 | 4 |
| 086 Edge | 25.5167 | 1.2158 | 0 |
| 086 Rim | 30.0592 | 1.8166 | 2 |
| 087 Wade | 33.2350 | 1.5175 | 1 |

These cumulative game-thread (GT) observations include the preceding root diagnostic and any preemption. The native limit applies to an entire update, including retirement and multiple additions. It is checked after each attempt. One expensive tile can therefore take longer than the limit. The runs differ in content and instrumentation. There is no timing comparison or inferred speedup between them.

At the high pose, the reconstructed 60 populated keys would require at least 830,304 bytes to retain the original arrays, assuming 96-byte transforms and the stock 144-element reservation. This excludes allocator growth, live HISM data and retired payloads. A 768 KiB pool cannot even hold that complete active set. The stock game discards the temporary arrays.

## One optional instrumented build

[TurnWorkPatch](../../../Tools/Performance/Perception/TurnWorkPatch.py) at `5897380` prints a single Meadow.cpp diff. Core reviews and applies the complete proposal in isolation on the verified source tuple. Use the same compiled Development Editor for off and on and alternate order. Do not combine this diff with the separate paired plant or cut trials.

1. Follow the [standalone sprint protocol](O11-Sprint.md). Use the primary optimization lease, one standalone PIE world, current v7, fixed 60 Hz, `-DiscoveryKeys -TurnLens -TurnTrack` and the matching script. Read its closed receipt with `--lens --track`. Record a separate uninstrumented stock control.
2. For the timing arm add `-TurnWork` and read with `python -B -m Tools.Performance.Perception.TurnReceipt LOG LEASE --revision SHA --lens --track --work`. Use the same reviewed script through verification. Require every early update through the opening inventory, then 1,440 ticks and released keys. Do not pool routes that changed key arrival order or coverage. TurnWork is a diagnostic flag on a proposed editor build. No such command is required for normal play.
3. Compare actual admission sequences, update duration, placement, setup, registration, submission and removal. Each stage is included in update time. Avoid summing overlapping scopes. Setup also includes the array probe. Retirement includes the stock removal calls and excludes later releases. The record is formatted after the budget check. Wall durations include scheduling and measurement overhead. Nanosecond units do not imply nanosecond accuracy.
4. Check every frame through all three turns in motion, including ground contact, wind and the waterline. Confirm original ordered transforms and seeds on returns using a native witness before using any stored array. The Python comparison covers observed HISM readback. The [separate paired recorder](O11-Plants.md) cannot prove equality on this sprint.

[TurnWork](../../../Tools/Performance/Perception/TurnWork.py) at `7e2125f` verifies native sequence, world clock, full frame, update chronology, costs, key inventory, per-tick transitions, population digest and actual destruction counts against the independent survey. Reject drift or missing intervals. This diagnostic expects a stationary, removal-free warmup and an uninterrupted standalone world. Each update contains at most four additions, including bare keys, and 176 removals. It holds no UObject or plant array across calls.

The trial reports capacity at submission for the local transform array and for the HISM instance data array. The latter is a partial CPU count at the original submission, summed across still-active batches. It excludes reorder tables, later array changes, tree work, upload buffers, GPU memory and deferred releases. TArray capacity includes element slack. It does not measure allocator overhead. Cumulative allocation volume differs from peak live memory.

## Retention under a shared cap

[RetiredWork](../../../Tools/Performance/Perception/RetiredWork.py) charges active and retired input arrays together. A missed preservation at generation remains a miss until a later generation. Expire after 6.5 seconds of wall time. Process true removal order before new arrivals. Evict retired records first. Keep at most 24 retired and 176 active keys. No bare payload is preserved. A key matching both population and reserved bytes is only a candidate. Even a candidate's full placement duration cannot be counted as savings.

The [synthetic fixture](../../../Tools/Performance/Perception/TestRetiredWork.py) assigns illustrative capacities, costs and bare tiles to the 10 Hz stock simulation. It has 240 measured updates, 151 populated arrivals and 101 populated returns. Preserving all active input arrays alone would need up to 1,096,704 bytes. This is a different fixture from the fixed-size, all-populated prediction replay.

| Payload budget | Peak combined bytes | Refused populated arrivals | Candidate returns |
|---|---:|---:|---:|
| 1.5 MiB | 1,529,856 | 0 | 39 |
| 768 KiB | 783,360 | 45 | 2 |
| 0 | 0 | 151 | 0 |

Keep retention and speculation disabled. Memory pressure, allocator overhead and the cost of preserving the arrays have not been qualified. The model never changes registration, retirement, collision, authoritative state, settings, saves or replication.


## Verification and rollback

**PASS** · MSVC x64 C++20 `/W4 /WX` compiled and ran CheckTurnWork.cpp. A single record occupies 1,032 bytes. All eight malformed paths were rejected, including excess adds and removals and an inconsistent allocation. The proposed Meadow.cpp alone passed MSVC `/Zs` against the installed UE 5.9 Development Editor headers with zero warnings and errors. The static assertions at `4ff70ea` confirm both 96-byte and 128-byte strides for this configuration.

**FAIL → PASS** · On Core 088 the initial combined rehearsal rejected two changed inputs. [#41](https://github.com/Kgray44/The-Unwritten-Lands/pull/41) `8ed4ff0` isolates the flat slope survey. [#51](https://github.com/Kgray44/The-Unwritten-Lands/pull/51) `94e840b` reviews the new camera and shutter path. Combined tree `34ae5e2` with these two, this return `4ff70ea`, [#50](https://github.com/Kgray44/The-Unwritten-Lands/pull/50) `4e84ed2` and [#43](https://github.com/Kgray44/The-Unwritten-Lands/pull/43) passed 529 current checks in 89 modules, 124 historical checks and five shared-budget simulations. The tests ran on a temporary source tree. No assets or live project files were changed.

**NOT RUN** · Fresh UHT, editor link, leased sprint, real timing overhead, equivalent placement and appearance, package, network, or long soak. The shared profiling window was occupied. There is no measured gain or owner acceptance. To withdraw, omit the trial diff and flag. Core's next test is one stock and one instrumented standalone PIE sprint on identical inputs, then repeat in reversed order. Stop the comparison on the first mismatched arrival. Keep simulation, saves, physics and authoritative state untouched.

## Ordered placement on every return

At `6a59e56` the same print-only proposal provides a separate correctness run. Add `-TurnProof` to the full `-TurnLens -TurnTrack -TurnWork` command and `--proof` to the corresponding reader invocation. Use a fresh process, a fresh lease and the matching script. Omit both proof switches for timings. The ordinary timing arm does not retain plant transforms.

[TurnProof](../../../Source/UnwrittenLands/Performance/Perception/TurnProof.h) checks the input immediately before AddInstances, after registration. Store the first count, instancing seed and ordered translation, quaternion and scale for each key. Compare all ten finite double components bit for bit on every return, including the sign of zero. Bare keys must stay bare. The same [component encoding](../../../Source/UnwrittenLands/Performance/Perception/PlantBits.h) is used by the paired journal. Neither comparison reads padding or interpolates transforms. Only key and comparison status leave the recorder. No original arrays are used to spawn plants.

Require the native key and first or exact status for every addition, in order, including warmup and post-walk records. The population digest, HISM readback and full walk checks remain required. The reader rejects missing comparisons, changed values, mixed flags and exhaustion. Only measured returns contribute to `pre_submission_equality`. This concerns the same key in one uninterrupted world. It cannot establish equivalence between different runs, another generator version, a cached implementation, or rendered frames. Never use the proof run for performance comparisons.

**PASS** · MSVC C++20 `/W4 /WX` ran CheckTurnProof, CheckPlants and CheckTurnWork. The isolated comparison holds at most 65,536 original plants across 10,201 possible keys. Its fixed object occupies 5,365,304 bytes while enabled, apart from allocator and output costs. The standalone fixture handles 1,440 plants per key, rejects a changed seed or order, a changed component in each position, nonfinite input and capacity overflow. The independent survey still limits its accepted batches to 256 plants. The timing record remains 1,032 bytes.

**PASS** · 41 focused checks and strict dry application. Combined tree `fd58ff1` with the same sibling revisions as above passed 533 current checks in 90 modules, 124 historical checks and five budget simulations. That includes malformed proof records and the full mocked callback. No live data was synthesized.

**NOT RUN** · The earlier installed-header check covers `4ff70ea` only. The new UE adapter still needs that check, Core compilation and a leased proof run. The game was active. Keep the proposal unapplied in production and stop on any mismatch.

## 089 · Timing coverage and proof check

**FAIL → PASS** · The parent comparison at `6a59e56` passed MSVC x64 C++20 `/Zs` against installed UE 5.9 after aligning the generated 088 Horizon declarations. An initial check against the newer declarations had failed on offsets 611 and 727. Both 088 source files matched the retained inputs byte for byte, and all twelve generated-body offsets matched. The final isolated Meadow.cpp check had zero diagnostics.

Use `--boundary` alone on the closed 089 Flow log. The [current audit](O11-Sprint.md#089--separate-the-waterline-velocity-correction) rejects it in both earlier modes. There were again 55 timed additions out of 81, covering 4,877 of 6,920 plants. Reported placement summed to 30.9795 ms with a peak of 2.5491 ms. Three individual durations exceeded 1.5 ms. High-pose retained input capacity would still require at least 830,304 bytes. **PASS** for ten focused portable placement, timing and proof checks. **NOT RUN** for actual in-engine work or ordered comparisons, total placement cost or savings.
