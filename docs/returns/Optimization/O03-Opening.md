# O03 and O09 · Tempest opening stall

Optimization lead with Atmosphere, Governor and Observatory reviews on `codex/optimization-trials`. Reference [Core 039](https://github.com/Kgray44/The-Unwritten-Lands/commit/9b4275f84237667b078728dcb4fcc4a44738f4b8). Paired Windward PIE, host and peer in one editor process. These two 039 captures have matching reported Balanced quality, D3D12, GPU driver and route flags. The log and CSV share a private capture ID per pair. The executable identity, internal resolution, hardware clocks, heat, caches and competing jobs were not controlled. No native or packaged baseline.

**FAIL** for opening pacing on 039-Pair 024330. All 40 raw opening frames exceeded 50 ms. Five were removed by the ordinary trim. The other 35 comprised 4,095.273 ms and every retained slow interval. 039-PairRepeat 024508 had three retained frames above 33.3 ms and none above 50 ms. Keeping both avoids hiding the incident or treating it as typical.

## Use input events to compare the workload

Companion.py verifies possession, geometry, swash and creek agreement before setting the weather transition, pressing Four and Shift+W and requesting capture. The first measured event releases Four. There is no warm-up hold here. Timing starts after the ground and island builds. These records cannot measure process launch to safe control. The issue was already present before the first rain audit report. That alone cannot rule out rain work.

| Event in CSV | First raw row / seconds | Repeat raw row / seconds |
|---|---:|---:|
| Four released | 0 / 0.043 | 0 / 0.031 |
| Sprint released | 19 / 2.085 | 98 / 2.051 |
| First wind change | 60 / 4.886 | 232 / 4.928 |
| Wind restored | 222 / 7.908 | 376 / 7.942 |
| Stop | 454 / 12.126 | 610 / 12.149 |

Rows below are the retained sprint window, beginning at raw 5 and ending immediately before sprint release. Use the command offsets above. FrameTime and GPU counter latencies preclude exact alignment with input or visibility. Values are medians of reported rows in ms unless identified otherwise. A reported zero may be a placeholder.

| Metric | First (14 rows) | Repeat (93 rows) |
|---|---:|---:|
| Frame interval | 106.384 | 20.460 |
| GPU | 103.439 | 15.419 |
| VolumetricCloudShadow | 66.892 | 0.629 |
| VolumetricCloud | 20.935 | 0.563 |
| ShadowDepths | 3.834 | 3.871 |
| Game thread event wait | 86.604 | 3.930 |
| Render thread visibility wait | 79.612 | 0.000 |
| RHI draw calls | 514 | 515 |

The first run stayed slow beyond release. Cloud-shadow time was down to 0.585 ms by raw row 38, and the frame interval was 16.858 ms at row 40, before the first Y event. During the later wind change the cloud-shadow medians converged to 0.816 and 0.808 ms. These CPU waits and GPU scopes can overlap. Never add them. Exclude the paired RenderThreadTime aggregate. Full trimmed frame p95 was 107.188 versus 25.400 ms.

- O06 found at least 742 MiB between reported local usage and budget across 31 measurable rows of 5–39. Four readings were unavailable at rows 17, 26, 28 and 31, including the GPU peak. This cannot establish precise residency, page faults or external contention.
- The first retained run reported four graphics PSO misses and one compute miss, the repeat eight and one. No compute miss in the first 40 rows. Do not infer causality or assume a warm cache. The initial 036 sprint also had eight retained intervals above 33.3 ms, but its median cloud shadow was only 0.598 ms. Keep those investigations separate.

## Reproduce and isolate

[Opening.py](../../../Tools/Performance/Atmosphere/Opening.py) uses the existing capture and pair checks, verifies the trial flags and all twelve input and stop events against both records and splits by their actual rows. It reports original and trimmed leading runs and every input phase. Counter summaries include reported and positive-only readings, zeros and missing values. No raw commands or hardware identifiers are exported.

```powershell
python -B -m unittest Tools.Performance.Atmosphere.TestOpening
python -B -m Tools.Performance.Atmosphere.Opening $pairedLog $matchingProfile
```

**PASS** for four fixture tests and nine matched archives. Leading raw intervals over 33.3 ms were 1, 1, 1, 1, 1, 1, 2, 40 and 1 across 033, 034, 035, 035 repeat, 036, 037, 038, 039 and 039 repeat. Across the other eight captures, sprint cloud-shadow medians ranged from 0.598 to 0.717 ms. Omitting this reader rolls back the analysis. No lighting or visibility changes.

**NOT RUN** for causal attribution. The next controlled comparison should start a bounded GPU and render graph trace before the first draw of both PIE worlds, retaining the original commands through at least the first Y event. Use the same early capture with and without tracing to measure trace overhead. Inspect queue fences, visibility waits, cold pipeline work, world-specific cloud pass dimensions, history resets, GPU clocks and actual residency. Separate directional cloud shadows, sky occlusion and filtering. UE 5.9 VolumetricCloudRendering.cpp around 1982–2059 groups multiple operations under the cloud-shadow scope. VolumetricRenderTarget.cpp around 248–299 handles view size and history changes. A viewport change alone cannot explain directional map cost. In a separate diagnostic, Companion.py's existing `-NoCloudShadow` adjusts a directional light on the editor world. Check the actual sun and moon in both views before interpreting it. Keep stock quality and the first frames in every baseline.

## 040 follow-up

**PASS** for the tenth matched archive at [Core 040](https://github.com/Kgray44/The-Unwritten-Lands/commit/10c40719c39c91f851951c7f380f94e33bfdbaf3), 025959. One leading raw interval exceeded 33.3 ms. None of the 606 retained intervals exceeded it. Frame p95 was 23.602 ms and maximum 31.453 ms. GPU p95 was 17.423 ms. The sprint between raw rows 5 and 98 inclusive reported a cloud-shadow median of 0.618 ms and a cloud median of 0.558 ms. The original incident did not recur here. A separate rain appearance change landed in this revision, so the run is not an isolated intervention.

## 041 and 042 · After the sprint

**PASS** for seven reader tests and twelve matched archives through [042](https://github.com/Kgray44/The-Unwritten-Lands/commit/c8b3ec9349bd6abc8b123ef0566e8577a3235665) at reader `7b9dd0a`. **FAIL** for pacing on the 041 and 042 outliers. The [041 node reuse](https://github.com/Kgray44/The-Unwritten-Lands/commit/3ff46753f1df69c40dd4c4bdb8648bf02a8fd3d5) and 042 shingle generation completed before these observations. Nothing here identifies either as a cause.

Companion.py releases W and Shift and taps One on the peer on the same raw row. This tests the weather authority check. The peer requests Morning Stillness. ChooseFace rejects a non-authoritative controller and notifies it. Only the initial Tempest selection is logged. Both worlds retain rain. There is no camera switch or accepted weather change on this row.

The new `after_release` field starts with the next interval and ends at the first complete row reaching one second. It never borrows wind commands. The result is absent when there is no complete window. `worst_context` retains up to two adjacent rows either side of the worst retained frame. Only allowlisted counters are exported, with missing cells distinct from measured or filled zeros.

| Pair | First second after release, raw rows | Over 33.3 ms | Max ms | Median game thread / GPU ms |
|---|---|---:|---:|---:|
| 039 | 20–29 | 10 | 185.743 | 15.642 / 113.475 |
| 039 repeat | 99–142 | 2 | 33.494 | 17.822 / 14.844 |
| 040 | 100–147 | 0 | 31.453 | 16.270 / 15.125 |
| 041 | 106–149 | 6 | 52.007 | 15.147 / 14.773 |
| 042 | 101–156 | 0 | 22.503 | 13.724 / 16.155 |

**041** retained 631 intervals with p95 21.693 ms and GPU p95 18.008 ms. Rows 115, 116, 117, 119, 120 and 125 were the only intervals over 33.3 ms. They ended 224.514–564.189 ms into the release window. GPU readings were 13.051–14.184 ms. Row 114 reported 31.8 ms game-thread EventWait. GameThreadTime repeated 51.556 ms on 119 and 120. Exclusive game-thread UI on row 120 was 12.142 ms against a 4.925 ms window median. Graphics misses on rows 121 and 122 were too late to establish a cause for the initial slow frames.

**042** retained 633 intervals with p95 22.503 ms and GPU p95 18.061 ms. Both outliers were later in the release phase, before the first Y input on row 248. The peak at 243 was 56.853 ms, with 29.683 ms game thread, 15.434 ms GPU and 5.179 ms UI. The preceding row recorded 31.625 ms game-thread EventWait. The other hitch on row 245 was 39.246 ms. That timing differs from both the 041 cluster and the 039 opening.

The UE CPUUsage_Idle reading was below 0.25 on five of six 041 slow rows, and below 0.30 on both 042 slow rows. WindowsPlatformProcess.cpp around 1146–1237 derives it from changes in idle processor cycles and a frequency-based denominator. LaunchEngineLoop.cpp around 1470–1479 emits it when available. Use it as an investigation clue only. It cannot identify other processes, exact utilization, thread preemption or thermal state. Scope timings may be shifted or repeated across CSV rows and cannot be added to partition a frame.

**NOT RUN** for causal attribution. Match the same host and peer controls under a quiet resource lease. Trace task dependencies and CPU scheduling through at least the first wind change, alongside the existing GPU comparison. Check peer notification, UI, worker waits and render synchronization on their own timelines. Keep stock weather authority, movement and presentation intact.

## 043 · Loam and the paired stalls

**PASS** for reader `674552c` across 14 paired captures. [Core 043](https://github.com/Kgray44/The-Unwritten-Lands/commit/7f974b2564d25e4e562755d1a1bc71f5a7bfdd2f) changed the Windward bank material. Both 043 runs retained the same 1,507 stones and matched the same input sequence as 042. The new cohorts split the retained rows at 33.3 ms and preserve independent ordinary and Nanite base passes, UI, event wait and CPU usage. The 039 opening had two columns named DrawCall/Basepass. This supplemental counter is explicitly ambiguous and unavailable there. Do not select either column, sum them or infer a draw delta. Required timing duplicates still reject the capture.

| Paired PIE | Intervals | Frame p95 ms | Game thread p95 ms | GPU p95 ms | Basepass positive p50 / p95 ms | Above 33.3 ms |
|---|---:|---:|---:|---:|---:|---:|
| 042 | 633 | 22.503 | 17.228 | 18.061 | 0.526 / 0.781 | 2 |
| 043 | 520 | 31.525 | 24.407 | 16.750 | 0.539 / 0.613 | 19 |
| 043 repeat | 584 | 24.280 | 20.238 | 17.093 | 0.552 / 0.741 | 1 |

Each Basepass column had one zero. **FAIL** for pacing on the original 043 run. All 19 slow frames fell on raw rows 144–257, nine before the first Y event and ten after. The repeat had one at raw row 7. The initial 043 frame p95 was 9.022 ms higher than 042, the repeat 1.777 ms higher. Neither establishes a stable regression. The original's 19 slow rows versus the other 501 had median game thread 24.574 vs 17.259 ms, event wait 6.805 vs 3.946 ms, GPU 14.238 vs 15.121 ms, and CPUUsage_Idle 0.702 vs 4.103. Twelve of 19 vs 39 of 501 had positive idle readings below one. The repeat had no such readings. This identifies a useful scheduling trace window. It does not identify a competing process, exact utilization or a particular shader. The original 039 slow subset had a much higher 110.588 ms median GPU time.

The v3 island applies a single bank material to the ground section if the creek bed exists. Loam adds derivative arithmetic on the finest two bands and limits the blended slope. Its relief slider does not guarantee removal of the extra shader work. A candidate can skip only fully faded fine bands, retaining the coarse-slope limiter and gravel mask. The fidelity review found no case in 16,599 finite float32 footprint samples where the third band had faded out but the fourth remained. This is a mathematical observation. **NOT RUN** for a compiled branch, shader occupancy, equivalent motion or matched timings. Keep the current material. A future controlled comparison should use the actual two material references, alternating camera and weather matched runs with independent visual captures and CPU scheduling evidence. CreekReview's material selector is separate from the paired route. Do not compare a shot run with a timing run.
