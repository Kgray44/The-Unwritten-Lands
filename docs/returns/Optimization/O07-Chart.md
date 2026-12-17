# O07 · Which meter windows actually submit a chart?

Optimization owns the optional helper in `codex/optimization-chart-submission`. Wayfinder owns the HUD. Genesis Core decides integration. No shared files or runtime settings change in this branch. This audit addresses missing evidence in the 037-Cost archive. Requesting a chart cannot establish that drawing passed the menu, guide, clean-photo, canvas size, recording and plot checks.

## Proposed experiment

On Core `2090685` run `python -B -m Tools.Performance.Experience.Chart.Proposal` to print the proposed changes. Review the three exact source checks before adoption. The proposal stops on drift. In an admitted independent editor-game test, add `-WayfinderMeterAudit` to Wayfinder's dedicated offscreen `-WayfinderProfile -WayfinderMeterCost` route. Preserve the existing review, isolated user directory and standalone guards. Disable synthetic clock options. Keep screenshots and other profiles separate. Do not mix its measurements with the original ticker measurements.

1. Stamp completion of the final Canvas line in DrawPerformance on this HUD. No per-draw logging.
2. Observe after draw at the core ticker. The transition at index 0 follows that frame's draw. Exclude indices 0–44 from the timing samples. Measure 180 wall-clock intervals ending at indices 45–224. Check all 181 endpoints, including index 44. Require one stamp for each chart endpoint and zero for every hidden or off endpoint. Track stale stamps, duplicates, missing or repeated frames and invalid elapsed time.
3. Emit one `GENESIS_METER` receipt before each existing summary. Keep transitions outside the retained intervals. Every window uses the same audit. A failed check ends the review. The timing includes frame limiting, other game work and observer overhead. It does not attribute time to one HUD.
4. With the companion [#9](https://github.com/Kgray44/The-Unwritten-Lands/pull/9) reader at `ec6e61a` or later, run `python -B -m Tools.Performance.Experience.WayfinderProfile $log --require-audit`. It verifies the order 012, 120, 201, the 225-frame stride, totals, elapsed time against rounded Hz and clean exit. The old route still reports submission as NOT RUN. Validate actual visible pixels separately in a human display review.

## Verification and rollback

Run `python -B -m unittest Tools.Performance.Experience.Chart.TestChart`. The native `Replay.cpp` builds as one standalone C++17 translation unit. Keep all intermediates in a bounded scratch directory. Its normal path produces nine receipts for synthetic 60 Hz windows. It also injects hidden, duplicate, unexpected, stale, skipped, nonadvancing clock and first or last endpoint faults. No renderer or editor is required for that check.

Rollback by omitting the flag. To remove the hook, reverse only the three reviewed edits before dropping the helper. Preserve any newer Wayfinder edits. No settings, saves, assets or network changes.

**PASS** for source identity, precise reversal and `git apply --check` against the three 061 sources. MSVC x64 C++17 with /W4 /WX /O2 passed the native replay. The #9 reader accepted its nine real helper receipts interleaved with simulated timing summaries and counted 543 submitted endpoints. All eight fault simulations were detected. It rejected the genuine uninstrumented 037-Cost log in strict mode and retained that log's earlier measurements in ordinary mode. There were 232 passing offline tests across Core 061 and the combined performance sources. **NOT RUN** for Unreal compilation, editor-game execution, actual UI costs or visible output. The proposal cannot verify GPU execution or display.
