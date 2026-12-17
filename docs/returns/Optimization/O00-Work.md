# O00 and O07 · Game-thread work on the settled Wren route

Optimization · `codex/optimization-host-pressure` · `cb5d0ad` from Core 072 `4b79855` · [Host slowdown](O00-Host072.md). Collection is off. Only Core applies the optional two-source proposal.

## Question

The 072 pair slowed across phases with little change in median GPU time. Does the game thread accumulate more CPU time per observed interval, or do longer elapsed intervals have similar CPU work? At the same time, does the cloth solver actually execute more steps, and how often does it submit its display?

## Procedure for Core

1. Keep one unmodified quiet 072 repeat. Inspect `python -B -m Tools.Performance.Observatory.WorkTrial` on pristine inputs. It prints a diff for the game module and ExplorerWardrobe. Coordinate with Embodiment and recheck the two source hashes if either changes. Preserve the existing Move call, visibility, cumulative steps, pose and Hem. Use a disposable Windows Development Editor build with the existing CSV profiler and default frame timings. No build rules, game assets or project settings change.
2. Under the shared lease use the same untraced two-view, settled v5 Wren Host route, runtime settings, cameras, input, build and power conditions. Yield on player activity. First run the patched control with the ordinary arguments. Add only `-WorkAudit` to collect. Alternate order across at least three repeats per arm. Keep the unmodified control for measuring the hook alone. Do not combine this trial with ViewAudit, Perception, trace, stills or a solver replacement.
3. Use the ordinary settled Wren reader for controls. For the trial run `python -B -m Tools.Performance.Observatory.WorkReceipt $log $profile`. Compare complete and trimmed pacing distributions and stall counts independently of CPU receipts. Discard mixed or incomplete pairs. Repeat controls if instrumentation moves the distribution appreciably.

[WorkCapture](../../../Source/UnwrittenLands/Performance/Observatory/WorkCapture.h) reuses O00's interval state machine. It samples the current game thread once per CSV end callback, primes at ordinal one, omits the writer catch-up and logs one bounded summary. [GetThreadTimes](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-getthreadtimes) returns cumulative kernel and user time in 100 ns units. [WorkSample](../../../Source/UnwrittenLands/Performance/Observatory/WorkSample.h) differences those counters and a separate elapsed clock. A clock regression, thread switch, failed read, missing callback or interval over 60 seconds invalidates the capture. There is no new ticker or unbounded buffer. The game-thread counter tracks Move calls, actual returned steps, zero-step calls and positive-step calls taking the Display branch.

[WorkReceipt](../../../Tools/Performance/Observatory/WorkReceipt.py) requires every ordinal, all eight counters, matching raw totals and complete phases. Use phase totals and the whole retained interval. A zero CPU delta can occur with coarse accounting. Callback boundaries differ from CSV FrameTime. Do not subtract these values from Unreal elapsed scopes, infer a particular scheduling interruption, assign time to individual pawns or divide the entire thread's time by cloth steps. Increased CPU time can motivate checking workload and clocks. Flat CPU time with rising wall time calls for a separate scheduling and wait investigation.

## Evidence

* **PASS** on the isolated MSVC x64 C++20 `WorkReplay.cpp` test with `/Od /W4 /WX /fp:precise /EHsc /permissive-`. It exercised two calls on its own Windows thread and synthetic clock, regression, thread, overflow and move cases. Clock state was 40 bytes, cloth counters 20 bytes. The engine hook, additional CSV columns, logging and probe overhead remain unmeasured.
* **PASS** for two-file patch applicability, 63 focused tests, the 069–072 stock archive readers, and a 451-retained-row in-memory overlay on the 072 Host layout. Mixed selectors and files failed as required. No altered files went into the archive.
* **PASS** for 422 current and 79 historical tests via `python -B -m Tools.Performance.Qualification.CampaignTests` on isolated source tree `9d19548`, combining `4e43151` with [#36](https://github.com/Kgray44/The-Unwritten-Lands/pull/36) `f8c5533`. No active checkout switch or game launch.
* **NOT RUN** for the editor build, live callback ordering and field availability, probe overhead, timing benefit, visual equivalence, independent multiplayer, packaged performance or owner acceptance. No scheduled CPU or cloth-step values are reported for the real 072 capture.

Drop the audit switch to disable collection. Omit the entire diff to restore the original call site, including its exact timing scope. No saves, physics, networking, shader or quality changes.
