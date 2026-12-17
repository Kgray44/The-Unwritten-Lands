# O11.10 · Where a tile spends game-thread time

Optimization · `codex/optimization-meadow-keys` · `acb30bb` on Core 073 `35f0629` and `03b517b` on Core 074 `8c2d724`. [Key census](O11-Keys.md) · [073 controls](O11-073.md) · [Register](README.md).

The settled Host records instance scopes for the whole process. Its late snapshots cannot explain a tile's lifetime. Stride's placement clock samples selected fits and ends before registration. The key census alone reports counts. Before spending memory on a payload cache, establish whether generation of returning keys can plausibly outweigh registration, instance insertion and retirement. This probe times **all** generated keys. It does not yet attribute a cost to a particular returning key.

## Core comparison

Print `python -B -m Tools.Performance.Perception.StagePatch` for an isolated Development Editor input. It emits a complete eight-file diff including the key and view experiments. Apply only this version for the comparison. It preserves generated declaration offsets, the original placement math, scan order, four-tile ceiling and 1.5 ms post-addition check. Extra clocks inside this budget may themselves change admission.

Use the same paired, settled Wren Host and retain the original A through D arms. E adds `-PerceptionStages` to D's `-ViewAudit -PerceptionAudit -PerceptionKeys`. Repeat D and E in both orders on the same build, and compare against the original control for inactive overhead. Keep screenshots, contact audits, trace and `-WorkAudit` separate. Use the shared lease and yield to play. Keep full and trimmed engine intervals. Run `python -B -m Tools.Performance.Perception.Receipt $log $profile --stages` only on closed E evidence. A rejected or missing stage is unavailable.

Each GT tick writes an island-local clock. The observer requires the same frame at the main view and consecutive observations with an actual predecessor before the retained window. The key ledger independently checks each post-initial tick's generated and removed counts, incoming plants and net bare change. Resizing an existing population invalidates this diagnostic. The last five frames and first five frames are excluded from both sets of role totals. Never add role averages to estimate presented FPS.

| Report | Interval and denominator |
|---|---|
| Update | Valid grid through the settled early return or settlement decision, before the optional settled log. One per retained role-frame. Includes scanning, sorting, destruction, additions and probe overhead. |
| Retirement | Removing the handle, including any synchronous component destruction. Divide by retired keys. The destruction count excludes bare keys. |
| Placement | Before AddMeadowTile through fitted plants, before the empty check. Divide by all additions including bare ones. |
| Setup | End of placement through component construction, settings and cull distances. Divide by populated batches. |
| Registration and submission | Separate synchronous RegisterComponent and AddInstances intervals per populated batch. They exclude deferred render work, GPU completion and later reclamation. |

All clocks are elapsed microseconds. Zero operations yield an unavailable rate. Compare nested costs separately from the inclusive update. Key self-time includes validation and the optional journal write. The first key observation may allocate a journal. No terrain, collision, save, network or simulation changes. No speculative preparation, retention, or general-purpose profiler runs in the game from this return.

## Evidence and limits

* **PASS** on standalone MSVC x64 C++20 `/Od /W4 /WX /fp:precise /EHsc /permissive-` for [CheckStages](../../../Tools/Performance/Perception/CheckStages.cpp). Includes reordered calls, skipped registration, stale and duplicate ticks, clock regression, counts, trim and no-scan frames. 112 bytes per island clock and 294,936 bytes per active stage journal in that fixture, in addition to D's storage. Allocator, engine and device memory remain unmeasured.
* **PASS** for 63 Perception tests, including applying the eight-file proposal in check-only mode. The unchanged closed 073 Host failed stage admission as required. In-memory synthetic role aggregates and ordinals exercised the 497-row archive layout with 487 retained per role. No measured stage values resulted.
* **PASS** for 455 current plus 79 historical executions on isolated source tree `9c2c20a` with #37 `17013c5`, #38 Character `ae26c44`, #39's six perception files `2f66645` and the root fixture `86bc364`. **FAIL** for four stale #37 checks when substituting #38 `e72e036` with changed boots and wardrobe. Refresh both the timed source and solver fixture before that combined trial.

* **PASS** on 074 for the stage-instrumented Meadow.cpp in MSVC C++20 `/Zs` with installed UE 5.9 Development Editor includes, definitions and generated headers. The 073 syntax attempt against 074 declarations failed because the wake include moved generated line numbers. The updated diff accepts only reviewed headers and verifies 074's wake and steering inputs. [The full 075 observer module](O11-075.md#development-editor-syntax) subsequently passed a separate syntax check.
* **PASS** for 460 current and 79 historical tests after adding the [limb history trial](O11-Limbs.md) and refreshing the shallow-water probe. Isolated source tree `546249a` combines 074 through `32cccb3` with #37 and the same three overlays above. Includes the earlier #38 character revision only.

**NOT RUN** for a new UHT pass, link, PIE callbacks, measured overhead, actual avoided work, pixel equivalence, packaged play or independent clients. Roll back by dropping the experiment and the optional flag. No promotion based on key counts. Before any reuse, compare ordered fitted transforms and seed at the point of placement, separate rebuild epochs, and keep live wind, wetness and footprint state outside any cache. Require a real retirement and return. A stationary turn alone cannot evict the walker's tile inside the 37 m retention buffer. Repeat in both views with active and expired marks on dry land.
