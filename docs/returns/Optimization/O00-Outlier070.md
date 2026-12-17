# O00 · Settled Tempest release outlier

**PASS for archive checks.** Core 070 `48bab626f31809b18927bc1703a9a422669d239c` and Core 069 `5c6419975e145423b77c79e0ecfc394964ea4315`. Closed 070-Host / 130949 and 069-Host / 124650, respectively. One capture each. Both pass the settled Wren `Opening.check` path with the 070 HiddenHair reader update, including matching private CSV IDs, commands, paired route and event order. Windward v5, Balanced, local paired PIE in one editor process. **NOT RUN** for a traced repeat, independent client, packaged comparison or visual acceptance.

## What changed around the hitch

070's worst retained interval was **180.9366 ms at raw row 97**. In the preceding two rows the engine reports large render-thread skinning and draw command delay values followed by a game-thread wait. The data identifies where to trace. It cannot attribute elapsed time to a particular pawn, hair, a GPU pass or a blocking dependency.

Both windows start with the first complete CSV row following the W / Shift release and One command group. Stop after the first row reaching one second, before the first wind change. Raw rows start at zero. The retained route excludes five rows at each end. Timings in ms.

| Observation | 069 | 070 |
| --- | ---: | ---: |
| Release marker row and seconds | 103 at 2.036012 | 78 at 2.034767 |
| First wind command row | 258 | 204 |
| Complete post-release rows and elapsed ms | 104–157, 1006.8726 | 79–115, 1008.7363 |
| Post-release median / p95 / max | 18.288 / 23.730 / 24.859 | 22.702 / 35.828 / 180.937 |
| Retained rows over 33.3 / over 50 / total | 0 / 0 / 655 | 4 / 1 / 518 |
| Retained median / p99 / max | 17.855 / 24.068 / 30.606 | 22.315 / 32.610 / 180.937 |

To compare neighborhoods independently of frame duration, find the unique row with the most zero-valued GPU pass columns in that first second. Return no such row if any pass data is blank, the maximum is tied, or there are no zeros. Both runs have exactly one row with 48 zeros among 52 passes. The table compares those rows and their neighbors. This post-hoc alignment is descriptive. It does not establish equivalent presented frames or the same simulation instant.

| Relative row | Measure | 069 | 070 |
| --- | --- | ---: | ---: |
| −2 | Raw row | 122 | 95 |
| −2 | Render thread STAT_SkinningSceneExtension | 0.1937 | 148.9851 |
| −2 | DrawSceneCommand_StartDelay | 15.4483 | 181.7848 |
| −1 | Game thread EventWait | 8.7954 | 159.8144 |
| −1 | Render thread EventWait | 7.8012 | 14.1933 |
| 0 | Raw row | 124 | 97 |
| 0 | FrameTime | 16.7548 | 180.9366 |
| 0 | GPUTime | 17.5912 | 15.6749 |
| 0 | RHI draw calls / PSO misses | 108 / 1 | 108 / 1 |
| +1 | RHI draw calls / PSO misses | 332 / 1 | 332 / 1 |
| +1 | TransientResourceCreateCount | 233 | 233 |
| +1 | GPUTime | 10.8186 | 0.4113 |
| +3 | FrameTime | 16.6594 | 35.8280 |

070 row 97 covers 412.2624–593.1990 ms of accumulated complete post-release intervals. The comparable sparse GPU row in 069 starts 368.9037 ms into its window and is well below 33.3 ms. Both show similar PSO and resource signals. Those signals alone do not distinguish the severe hitch. A separate compute miss appears at 070 row 91. The missing GC and CSV stall columns give no negative evidence. UE may zero-fill inactive stats. Render-thread RDG exceeds RenderThreadTime throughout both retained captures, so that total cannot bound these scopes.

Installed UE 5.9 `Runtime/Renderer/Private/Skinning/SkinningSceneExtension.cpp` uses one CSV label at lines 1049, 1157, 1273, 2062, 2148 and 2298 for pre/post scene work, mesh updates, view data, post GPU scene updates and scene uniform buffer updates. `SceneRendering.cpp` lines 5506–5510 record enqueue-to-command delay with Set semantics. Neither is a per-character measurement. Different CSV clocks, asynchronous work and waits can overlap. Do not sum these numbers or infer that a two-row offset is a fixed pipeline delay.

**Next check for Core.** On a separately admitted repeat, retain these same input markers and collect a short CPU task trace around release with thread scheduling if available. Inspect the render thread inside the skinning sites and the game thread's actual wait dependency. Distinguish running work, descheduling and blocked time. Keep an untraced repeat for overhead and recurrence. No quality change is justified by these two samples.

## Reproduce offline

**071 repeat at `906db1f`.** Closed 071-Host 132526 retained 654 rows. Mean 54.90 Hz, 1% low 38.23 Hz, p95 21.4266 ms, no intervals over 33.3 ms. **FAIL** 60 Hz. The first complete second after release peaked at raw 152, 30.1427 ms. The unique 48-zero landmark at 126 again had 108 draws and one PSO miss, followed by 332 draws, another miss and 233 transient creations. Its interval was 19.8503 ms. Two rows earlier skinning was .2284 ms with 24.0273 ms draw delay. Prior-row game-thread wait was 9.8134 ms. The long stall did not recur in this recording. Neither the two-row pattern nor a single repeat establishes causality or a fix.

**FAIL** for use of 071-Trace in this series. Its explicit `-PairTrace` selector fails the ordinary command gate. The log also contains an editor play-mode error during the stop callback at CSV row 36. No ordinary comparison or inference about the cause of the untraced 070 stall.

Run from the repository root, supplying each closed log and its CSV separately. The eight in-memory tests also participate in campaign discovery.

```text
python -B -m unittest Tools.Performance.Observatory.TestOutlier
python -B -m Tools.Performance.Observatory.Outlier <closed-host-log> <matching-csv>
```

The reader uses Opening's existing controls and release window, then reads the stable archive's late header through FrameAudit. It outputs only selected numeric samples, availability, positive-sample distributions and pacing. Context is capped at three rows either side of each selected row and never crosses the release window.

## O07 · Per-frame character scopes

Optimization, `codex/optimization-release-window`. **PASS** for the 067 Host, 068 Classic and Host, 069 and 070 settled Host reader checks. The paired route now verifies the 336-guide binding once per installation when this solver is present. On 070 both the ordinary Hair and HiddenHair scopes can include Guides in one process row. Mean Hair 0.1429 ms plus HiddenHair 0.0402 ms includes 0.1637 ms of guide work. The 1,304 solver advances describe successful updates across the process. There is no per-player split. Mean Cloth 1.7125 ms includes 0.2316 ms of Display. All selected top-level scopes averaged 1.9923 ms and read zero on row 97. A zero in that column does not rule out queued or parallel character work.

**FAIL** against 60 Hz on this one 070 process recording. Retained 518 rows averaged 43.08 Hz with 17.19 Hz 1% low and p95 30.5324 ms. Paired PIE engine intervals cannot establish presented FPS or isolate a code regression. Roll back by omitting these offline tools. No world, presentation, gameplay, runtime memory or package changes.
