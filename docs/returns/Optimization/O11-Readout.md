# O11.10 · World perception on the existing Performance page

Optimization · `codex/optimization-perception-readout` · follows [#41](https://github.com/Kgray44/The-Unwritten-Lands/pull/41) at `5da205b`. [Campaign](README.md) · [paired observer](O11-Observer.md). The UI, timing route and module remain under Wayfinder and Core ownership. These patches are proposals. The feature is absent from production.

## Why the game needs a separate view source

O00's paired view journal admits unattended listen and peer PIE worlds. The Performance page admits a local Game world. Joining those sources would display someone else's camera. Fidelity and Optimization reviewed the same Windward graph, clean-view and shutter route at Core `75239fd`.

In installed UE 5.9, `GameViewportClient.cpp` 1856, 2066–2078 and 2162–2193 binds the player's primary scene view to the HUD canvas after submitting the world. `LocalPlayer.cpp` 875 sets its actor from the view target. `SceneRendering.cpp` 5477 stamps the family frame. O00 pushes the completed interval later. The new local reading uses the current frame and player view synchronously. It never writes into the previous interval, caches the view, moves a camera or requests a GPU readback.

[MeadowBounds](https://github.com/Kgray44/The-Unwritten-Lands/blob/601635c1a09995c412a6cfa1a0830a43b6992cd4/Source/UnwrittenLands/Performance/Perception/MeadowBounds.h) at `d734b0a` supplies the same game-thread test to both routes. [GameReadout](https://github.com/Kgray44/The-Unwritten-Lands/blob/601635c1a09995c412a6cfa1a0830a43b6992cd4/Source/UnwrittenLands/Performance/Perception/GameReadout.h) at `e0da667` accepts only one matching main mono game view, local pawn and one ready island. It rejects a cut, mismatched frame or view, screenshot request, detached camera, disabled rendering, hit proxies, secondary captures and more than 512 components. There is no per-plant walk. Bounds include the configured wind allowance. An invalid box or matrix counts as unknown.

The result is a [typed local reading](https://github.com/Kgray44/The-Unwritten-Lands/blob/601635c1a09995c412a6cfa1a0830a43b6992cd4/Source/UnwrittenLands/Performance/Perception/PerceptionReadout.h). Possible, outside and unknown count registered grass batches with instances. The timer covers the game-thread view check, island lookup and scan. The text timer covers the extra HUD commands through submission. Neither includes eventual rendering. Repeated counts in the stop summary are observations, never unique plants. Bare keys, true visibility, raster dimensions, memory, occlusion, lighting and submission of world primitives are unavailable. No scheduling decisions follow.

## Integration choices

Generate only one patch from the original source. If testing alongside the separate paired observer, generate both against pristine inputs before applying either. Recheck the pins on drift.

1. `python -B -m Tools.Performance.Perception.GameReadoutPatch` prints a one-file Development proposal. In Settings → Developer → Performance choose World perception before recording. The default is Off. Collect only scans without labels. On graph adds two lines below the plot when In-game graph is enabled. The mode is local to the visit and has no preference writes. All existing meter indices and the Frame report return at row six remain intact. The original graph size, menu, guide, clean frame and shutter guards remain in force. A pending screenshot suppresses the new labels even if the base HUD remains visible.
2. `python -B -m Tools.Performance.Perception.ReadoutTrial` prints the complete three-file alternative including the panel. In an admitted disposable editor Game review add `-WorldPerceptionCost` to the existing unattended `-WayfinderProfile -WayfinderMeterCost` route. Keep the Wayfinder test directory, WaymarkTest, offscreen and review guards. Do not combine with WayfinderMeterAudit, fixed timestep, photos or paired capture. All conditions now keep O00 and the same graph running. Three balanced triplets isolate off, collecting and displayed. O07's ChartWindow checks all 181 endpoints for each 180-interval window after settling. Read `python -B -m Tools.Performance.Perception.ReadoutProfile LOG`. Reject gaps or duplicates, chart loss, missing scans, unwanted or absent labels, mixed arm order and inconsistent elapsed time. These checks concern submission on the game thread. A passing profile cannot verify what appeared on screen.
3. Separately check graph fit, accessibility scaling, high contrast and return focus in motion. Exercise menu, quiet mode, ordinary photo and Field Camera together with the graph. Use an independent display observation for the labels because screenshot requests suppress them. Inspect actual photos for absence. Keep the same reference camera, island, route, power state, resolution and engine settings for cost comparisons. Measure held-out turns separately.

## Verification

**PASS** · MSVC x64 standalone C++20 /W4 /WX checked 108,000 synthetic ticks per mode and malformed samples. There were 2,854,557 assertions, 112 bytes for the meter and 368 bytes for one reading. This is a bounded contract test, not a real-time soak. Both UI patches passed strict dry application. The combined trial and the paired plants proposal applied together in temporary sources. Both HUD generated-body offsets and all twelve Horizon offsets matched installed generated declarations.

**PASS** · The first integrated test found two stale diagnostic diff hashes. The old and new key, stage and plant insertions and removals were identical. `ba551c3` refreshed the remaining context hashes. Nineteen targeted checks passed. With the reader, [#50](https://github.com/Kgray44/The-Unwritten-Lands/pull/50) water protection, [#43](https://github.com/Kgray44/The-Unwritten-Lands/pull/43) and Core through `75239fd`, 499 current tests and 124 historical tests passed in a source-only rehearsal. No assets were copied.

**NOT RUN** · Fresh UHT, linking, in-game data, cost, submitted HUD text, visible layout, clean-photo pixels, multiplayer equivalence and packaged trials. The shared profiling lease was occupied. No game setting, save, simulation, authoritative state or package changed. Omit the optional diffs to withdraw. Before promotion Core and Wayfinder must review the inputs and run the live conditions. No gain or owner acceptance is claimed.

## Camera and shutter review on Core 088

**FAIL → PASS** · The old review input set rejected the camera menu changes on `dacd8ea`. Both proposed patches now check the matching menu, review, camera, clean view and shutter files as a group. The single panel diff is unchanged. The three-file trial preserves nested gaze navigation and the separate preference check. Five focused tests passed, including strict dry application and rejection of camera, shutter and sprint controls in a cost log.

**NOT RUN** · Live 088 cost and image checks remain with Core and Wayfinder. Exercise the camera subpage, cancel and return focus, ordinary clean photos, shutter capture and cancellation with the graph displayed. The source checks cannot establish that labels were absent from the final photo. No UI is enabled by this return.

## 089 · Current boundary

**PASS** · The [river update](O11-Sprint.md#089--separate-the-waterline-velocity-correction) changed the island header. The panel and three-file trial retain their exact 088 diff hashes. Both now require a matching water and island input set. The integration merge retains the revised observer and both reviewed island headers. All 29 focused camera, placement, key, survey and water checks passed. **NOT RUN** for the live panel, image suppression or overhead.

## 090 · Solo grass and Free Gaze

The integrated solo cache at `dd995fc` changed Horizon, Island and Meadow together. The historical proposal group now exercises the observer at `275f5d3`. A first combined run rejected the live readout input and five historical proposal hashes. Keep the original and readout-enabled observer digests separate. Select the expected complete patch by the verified observer file. Neither a mixed source set nor a new output hash is sufficient.

At `5d7fe43` the proposal verifies the complete solo cache, roots, waterline and camera controls before emitting a UI change. At `88625df` the optional Free Gaze tracking control at `c22b2b3` also requires the matching motion and camera headers. Orbit alignment, extension and predicted views change. Treat the earlier Windward measurements as specific to their original camera inputs.

**PASS** · Both prior observer alternatives passed 33 trial checks against their own historical inputs. The 090 combined rehearsal `e24caad` passed 532 current and 157 historical checks and five budget simulations. Six focused readout tests on the reviewed solo set verified both original patch digests, strict dry application and rejection of individual input changes. The proposal remains unapplied. Live drawing cost, camera transitions, suppressed photographs and packaged presentation remain **NOT RUN** on these revisions. Omit the optional UI diffs to withdraw.

**PASS** · Rehearsal `c070be4` combined the same O11 comparison at `d406226`, [#51](https://github.com/Kgray44/The-Unwritten-Lands/pull/51) at `88625df`, [#50](https://github.com/Kgray44/The-Unwritten-Lands/pull/50) at `4e84ed2`, [#43](https://github.com/Kgray44/The-Unwritten-Lands/pull/43) at `9f2fef9` and the separate `c22b2b3` Free Gaze integration. All 532 current tests across 89 modules, 157 historical checks and five shared-budget simulations passed. This was a temporary text-only rehearsal. The camera changed after the four Windward runs. Repeat motion review on the intended camera revision.

## 091 · Sprint retention with the tracked camera

**FAIL → PASS** · The earlier print-only proposal rejected the updated retirement header. In `9774aff`, require the complete tracked camera and motion inputs for Core `07c51ed` with the 11-second cache. With the #51 bounds header present, the published 090 set, tracked camera control and full 091 set each emitted the same reviewed Wayfinder diff. Mixing the earlier camera with the new lifetime was rejected. Seven focused tests passed.

The temporary combined tree `7ebc79f` included #58 `7e9cff0`, #51 `9774aff`, #50 `4e84ed2`, #43 `9f2fef9` and Core `07c51ed`. **PASS** for 537 current checks across 89 modules, 157 archived checks and five budget simulations. **NOT RUN** for a live panel, capture suppression and collection overhead. Wayfinder and Core retain control of the optional panel and separate trial. Omit both generated patches to keep the current interface.

## 092 · First-visit counters

**FAIL → PASS** · At `29d6fb7` the optional readout requires the matching 092 Meadow implementation, native work record and emitter together. Eight focused tests passed. Combining the 092 placement code with the 091 emitter failed as expected. The original UI diff remains unchanged. Drawing, photographic suppression and live overhead remain **NOT RUN**.

**PASS** · The combined source rehearsal `8aa2659` included Core `f4bdd63`, first-visit analysis `0ab61c3`, #51 `29d6fb7`, #50 `4e84ed2` and #43 `9f2fef9`. It passed 545 current checks across 90 modules, 157 historical checks and five budget simulations. The real 092 proof matched the combined reader. The earlier four-run replay preserved the drift verdict and rejected reversed and duplicate windows.

## 092 · Signed creek triangles

**PASS** · Nine focused checks at `a673330`. Core `bb1d6b0` with the #51 bounds header produced the same UI diff as the 090, 091 and earlier 092 profiles. The reader rejected the new sampler with the earlier emitter. The combined source rehearsal `aabc369` with #61 `983b2d2`, #51 `a673330`, #50 `4e84ed2`, #43 `9f2fef9` and Core `bb1d6b0` passed 550 current tests, 157 historical tests and five budget simulations. Both real crossover series preserved the drift verdict. The patch remains unapplied. **NOT RUN** for an in-game readout, photographic suppression or overhead.
