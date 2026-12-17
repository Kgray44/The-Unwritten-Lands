# O00 / O06 · Native Windows GPU memory observation

Optimization return on `codex/optimization-gpu-memory`. Baseline [045](https://github.com/Kgray44/The-Unwritten-Lands/commit/ba8e2d3756245c277e49ff6e4ed46d0c88309025), rechecked against [046](https://github.com/Kgray44/The-Unwritten-Lands/commit/7dd607ab63ff6020f0ba44e7d4e792d1b36c07c5). The three proposed source targets match on both revisions. No code has been inserted into the module. Core controls integration, quality settings, admission and testing. Wayfinder owns UI.

## Question and approach

On 045 the slow paired start had more reported local GPU headroom than the smooth run with the cloud observer. The installed UE 5.9 D3D12 implementation of RHIGetMemoryStats copies a cache updated at RHI end frame. The adapter can retain prior values after a DXGI failure. The cache provides no timestamp or success bit for the latest read. RHICore computes DemotedLocal from positive usage above budget. It cannot establish eviction. Texture pool sizing may also change on the RHI texture stats path. Do not invoke that path to populate a passive display.

The [proposed observer](../../../Source/UnwrittenLands/Performance/Memory/EngineBudget.h) uses Unreal's chosen D3D12 adapter descriptor and rejects ambiguous adapters, multiple nodes, unsupported RHIs and software adapters. Only an opaque identifier reaches the serialized worker. It is never exported. The worker uses [EnumAdapterByLuid](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_4/nf-dxgi1_4-idxgifactory4-enumadapterbyluid) and [QueryVideoMemoryInfo](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_4/nf-dxgi1_4-idxgiadapter3-queryvideomemoryinfo) for this process, node zero and the two segment groups. No rendering device, reservation change, GPU wait or new lock. The ordinary query loop does not wait for a task. Shutdown drains the sole outstanding task before module unload and could wait on a slow driver.

- A positive [segment budget](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_4/ns-dxgi1_4-dxgi_query_video_memory_info) validates usage from the same query. Usage zero is valid after a successful read. A failed segment carries no value. Separate local and nonlocal calls can observe slightly different instants. Never infer eviction, physically resident bytes, total adapter usage or spare capacity for another application.
- The game thread reads texture manager gauges at dispatch. Pool is the configured global size. Required is the estimated unconstrained demand. Cached mip bytes are approximate. Required, cached and over-budget gauges require STATS and positive demand. −1 denotes unavailable. Source age is unknown. The UE CSV StreamingPool calculation is different. Do not add either value to DXGI usage.
- Keep at most one request in flight. New attempts are at least one second apart within a capture. The latest 64 completed results include dispatch and collection IDs and acquisition bounds. A stale dispatch over three seconds, bad clock or invalid segment cannot replace missing data with a usable zero. A stopped or restarted recording cannot claim an old result. Adapter loss or change disables the observer.
- The pressure model is a per-capture diagnostic only. The 75% and 90% local bands use five percentage points of hysteresis, ten continuous seconds under the release threshold per step and reset the recovery dwell after invalid values or a gap over 1.5 seconds. It can miss short excursions. No automatic quality, streaming or process action follows.

## Reproduce offline

After resource admission, from the source root in an x64 MSVC shell with an existing private Local/Memory directory, run the commands below. The optional query is a separate read-only process test. It enumerates hardware adapters for itself only. Never use these readings as Unreal measurements.

```powershell
python -B -m unittest Tools.Performance.Memory.TestBudgetPatch
python -B -m Tools.Performance.Memory.BudgetPatch
cl.exe /nologo /std:c++20 /O2 /W4 /WX /EHsc /permissive- /utf-8 /ISource/UnwrittenLands /FoLocal/Memory/BudgetReplay.obj /FeLocal/Memory/BudgetReplay.exe Tools/Performance/Memory/BudgetReplay.cpp dxgi.lib
& ./Local/Memory/BudgetReplay.exe
& ./Local/Memory/BudgetReplay.exe --query
```

**PASS** for the standalone 10,000-write replay. The x64 window occupied 8,816 bytes, excluding the task and DXGI objects. Tests include time and frame errors, stale queued texture data, failing segments, early stop, late results, recovery interruptions and overflow. Three generator checks and a dry application passed. The generated rules share a single Win64 Development condition for code and dependencies. DebugGame shares the engine's development macro but does not enable this experiment.

**PASS** for Windows self-query. Both hardware adapters had local readings. Only one had a valid nonlocal budget. First connect plus read took 0.3652 and 0.3198 ms respectively after enumeration. For 65 immediate repeats per adapter, median 0.0011 ms, p95 0.0012 ms each and maximum 0.0016 / 0.0014 ms. These are consecutive warm API calls in a standalone process. They exclude session setup, Unreal dispatch, game thread cost and display work. They cannot establish a gameplay overhead or a hardware performance target.

## Core handoff

[BudgetPatch](../../../Tools/Performance/Memory/BudgetPatch.py) only prints a diff. In an isolated review build, keep the module and session changes together. Without `-BudgetProbe` no listener is registered. In a Development game, sampling follows explicit Observatory recording, beginning after the first interval. [BudgetAccess](../../../Source/UnwrittenLands/Performance/Memory/BudgetAccess.h) returns an optional value copy on the game thread. Check each segment independently. Never cache across sessions. The existing version 1 frame counters, supplied sources, overlay and Wayfinder controls are unchanged.

For a dedicated unattended editor with CompanionTest and PairAudit, the observer spans the process from first usable RHI through pre-exit. Both PIE worlds share one observer. Cap the trial at 120 dispatches. The CSV markers GenesisBudgetDispatch and GenesisBudgetCollect carry the same sequence as the corresponding bounded log record. Dispatch precedes the query and collection follows it. Neither marker guarantees the exact GPU frame. Use complete pairs inside the timing window and report unmatched edges. The build emits no adapter identifiers or raw commands. Compare at least three matched alternating observer-off and observer-on runs. Separate first starts, repeats and camera roles. Keep diagnostic switches, driver, power, resolution and weather comparable. Also measure no recording, recording hidden and visible overlay under Wayfinder.

**NOT RUN** for module linkage, runtime activation, timing overhead, actor travel, teardown, adapter loss, independent GPU accuracy or visual acceptance in Unreal. Omit the flag to disable observation. Revert the generated module, rules and session changes together to remove the trial dependencies. No asset, gameplay, packaging or lease changes.
