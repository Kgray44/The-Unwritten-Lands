# O00 · Optional game, render, RHI and GPU samples

Optimization · `codex/optimization-units` · Core 034 `33f2cfb` · candidate `0a44b35`. [Campaign register](https://github.com/Kgray44/The-Unwritten-Lands/blob/codex/optimization-trials/docs/returns/Optimization/README.md). Core owns the module, shared session and actual integration. I01 owns presentation.

## Evidence and purpose

Core adopted the session and bounded replay from [PR 8](https://github.com/Kgray44/The-Unwritten-Lands/pull/8). Its closed 034 offscreen Wayfinder review reported 512 retained engine intervals at teardown. The session currently supplies no live unit times. The 034 review exercises the earlier adapter only. No claim about overhead or rendering speed.

This proposal reuses the same snapshot, ring, optional scopes and export. The two new headers are inactive without the separately emitted Core diff. The review requires both an explicit session and `-ObservatoryUnits`. No UI, configuration, capture file, quality change, second collector loop or launch command. Stopping the session removes the draw and performance subscriptions. Rebinding after a world or viewport change starts empty.

- UE 5.9.0 CL 61469031 calls `TickPerformanceMonitoring` before game tick and `OnEndFrame` near the end of the tick. `ChartCreation.cpp` supplies the latest game, render, RHI and GPU readings through `IPerformanceDataConsumer`. This build obtains GPU time from `RHIGetGPUFrameCycles`. Revalidate on other engine versions and backends. The public interface also permits estimates.
- Collect on the game thread at engine end frame. Require exactly one game viewport draw on the preceding tick and one current sample. Ignore zero or invalid times, RHI without a separate thread, PIE, editor, null RHI, multiple explicit GPUs, dedicated servers, missing worlds and missing viewports. The draw event is a guard against stale inputs. It cannot prove a rendered or presented frame.
- Times indicate when the engine **reported** a reading. The GPU can lag, repeat a prior value or have no result. Producer frame IDs are unavailable. No attribution to the engine interval beside a sample. Never sum the four clocks. Never fill gaps from the newest UI refresh. Suppress stale readings and preserve photo exclusions.
- The first attached UE consumer starts shared performance tracking. That work can allocate, evaluate dynamic resolution, detect hitches and broadcast the engine's hitch delegate. The last removal stops that tracking. The adapter creates no FPS chart output. Keep this a separate opt-in diagnostic until overhead, other consumers and lifecycle are tested.

## Verification

**PASS** for the portable MSVC C++20 test with assertions. Covers missing, duplicate and stale callbacks, no separate RHI, zero or invalid counters, no overwrite, resets, consumption and eviction. A synthetic 600-interval run retained 512 with 341 observed samples per scope, one slow interval, and unavailable rendered FPS.

**PASS** for the patch check on 034 and MSVC `/Zs` syntax of a private copy of the proposed full module with installed UE 5.9 headers, Development Editor definitions and the candidate session. No source or asset writes in the primary checkout. No object link, UnrealBuildTool or runtime test of these additions.

From an admitted x64 developer shell in the source root with an existing ignored Local/Observatory directory, use

```powershell
cl.exe /nologo /std:c++20 /Od /EHsc /W4 /WX /permissive- /fp:precise /FoLocal/Observatory/UnitReplay.obj /FeLocal/Observatory/UnitReplay.exe Tools/Performance/Observatory/UnitReplay.cpp
.\Local\Observatory\UnitReplay.exe
python -B Tools/Performance/Observatory/UnitsPatch.py | git apply --check -
```

**NOT RUN** for the proposed adapter in a game, multi-consumer interaction, actual scope coverage, overhead, background rendering, world travel, shutdown robustness, static module linkage or player acceptance. No subtraction of synthetic costs from live frame times.

## Next Core step and rollback

Review the emitted three-file diff including the private RHI dependency. Use a separate 034-style offscreen diagnostic under the primary lease. Check sample counts against retained intervals, no subscription on a normal launch or PIE, stop and restart, travel and exit. Verify the actual RHI timer on the target laptop. Compare separate matched runs with no capture, ordinary hidden capture, hidden capture with units, then visible I01 sampling when ready. Exclude photographs and handoffs. Keep aggregate trend and coverage comparisons separate from exact interval alignment. Roll back by omitting the switch or removing the three integration hunks together and detaching before module unload.
