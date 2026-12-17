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

## 044 · Two distinct slow intervals

**FAIL** for sustained pacing in the first [044](https://github.com/Kgray44/The-Unwritten-Lands/commit/7c983b09f7602075e8dc7fb80831eacb577ab03e) paired Tempest run. **PASS** for identity and sequence checks on all 16 archived pairs from 033 through 044, including repeats. `aaf622a` adds [CloudEpisodes](../../../Tools/Performance/Atmosphere/CloudEpisodes.py) to the existing reader. The standard five-row edge trim stays in force. The leading run uses consecutive FrameTime readings above 50 ms from raw index 5. A second statistic finds the longest later run of reported cloud-shadow values above 2 ms. Blank, zero and at-threshold rows break continuity. Record the first 16 sky convolution rows above 5 ms plus the full count. These are diagnostic thresholds chosen after observing the captures. They do not define an acceptance test.

| Paired PIE | Retained | p95 frame / GPU ms | Frames >33.3 ms | Opening >50 ms | Later shadow >2 ms |
|---|---:|---:|---:|---:|---:|
| 039 first | 445 | 107.188 / 104.964 | 35 | 35 frames, 4.095 s | None |
| 039 repeat | 601 | 25.400 / 17.467 | 3 | None | None |
| 044 first | 334 | 112.493 / 111.600 | 70 | 34 frames, 4.020 s | 174 frames, 4.956 s |
| 044 repeat | 543 | 26.996 / 16.913 | 1 | None | None |

Only 039 first and 044 first had either a leading >50 ms run or sky convolution samples above 5 ms. Both peaked at raw frame 31 and both had the same nine convolution rows 14, 15, 17, 18, 29, 30, 31, 33 and 34. During the initial sprint, 044 first vs repeat showed median cloud shadow 66.982 vs 0.653 ms, cloud 21.111 vs 0.574 ms, ShadowDepths 4.045 vs 4.065 ms and 514 vs 514 RHI draws. The opening is selective. A general increase in submitted geometry is a poor explanation. CPU, GPU and pass ranges overlap.

| 044 first raw rows | Frame intervals >33.3 ms | Median GPU ms | Cloud shadow ms | Cloud ms | Reconstruction ms |
|---|---:|---:|---:|---:|---:|
| [5,39) | 34 | 111.241 | 67.118 | 24.998 | 0.035 |
| [39,213) | 34 | 25.917 | 11.831 | 1.414 | 0.034 |
| [213,339) | 2 | 15.422 | 0.825 | 0.712 | 0.036 |

98 of the 174 middle rows exceeded 10 ms of cloud shadow. That span continued through wind restoration at raw 162. The last two intervals shared median reported local/system GPU usage of 4,979.461 / 328.664 MB. Stable reported usage cannot rule out residency, a changing budget or another workload. No scope sum, arbitrary one-frame shift, thermal conclusion, attribution to StreamDeposits or causal warm-cache claim. The first and repeat results are too different for a material comparison.

### Next controlled discriminator

Use the same Windward v3 route, two PIE worlds and eight-second weather transition. First test passive instrumentation overhead. Keep the complete trace from first view through recovery after the second Y. Record both roles' frame IDs, actual sizes, view-state changes, camera cuts, server weather ages and per-light cloud work. The stock CSV View fields can share local player index zero across PIE worlds. They cannot prove the two cameras took the same path. The installed 5.9 cloud shadow path uses temporal filtering only under its specific view-state and weight conditions. A camera cut alone does not prove invalidation.

For a diagnostic only, shift the entire initial command sequence together by five seconds after readiness. Retain all prelude frames and the original command intervals. Compare onset against first draw and first input, with repeated stock and delayed starts in alternating order. Log any earlier exposure or weather drift. The existing HoldSun delay occurs after input and changes a different variable. A separate shadow-off ablation would change appearance and cannot qualify as a comparable improvement. Core owns any such run. **NOT RUN** for controlled reproduction, a fix, or packaged performance. Roll back the offline analysis by omitting the episode fields.

## 045 · Shadow depths and cloud residency

[Core 045](https://github.com/Kgray44/The-Unwritten-Lands/commit/ba8e2d3756245c277e49ff6e4ed46d0c88309025) uses the new creek layout and an optional editor-only cloud mip observer. Three more completed paired Tempest logs matched their CSVs. **FAIL** for opening pacing on 045-Pair. **PASS** for the gameplay probes in all three. `396b192` adds an independent statistic for the longest consecutive run of ShadowDepths above 7 ms. It can overlap both earlier windows.

| Shared PIE | Frames | Frame p95 ms | GPU p95 ms | Over 33.3 ms | Leading >50 ms | ShadowDepths >7 ms |
|---|---:|---:|---:|---:|---:|---:|
| 045-Pair | 343 | 120.427 | 119.620 | 37 | 33 rows, 4.184 s | 209 rows, 9.177 s |
| 045-Cloud with observer | 605 | 23.018 | 17.486 | 0 | None | None |
| 045-Repeat | 630 | 22.425 | 17.790 | 0 | None | None |

The initial sprint on 045-Pair had median cloud shadow 67.507 ms and cloud 21.578 ms. It also had ShadowDepths 9.898 ms, compared with 3.738 and 3.837 on the two smooth runs. ShadowDepths stayed above 7 ms throughout raw [5,214), median 9.881 ms, falling to 3.798 ms over [214,348). None of the other 18 archived captures crossed 7 ms in a retained row. These empirical thresholds distinguish episodes in this sample. They cannot establish cause. Across raw [45,212), cloud shadow median was 3.103 ms with only one value over 10 ms. Compare 044's 98 such values. The sky-convolution cluster recurred with ten rows and a different frame peak at 28. There is no basis here for simplifying the creek, changing shadow quality or forcing texture residency.

[CloudMips](../../../Tools/Performance/Atmosphere/CloudMips.py) requires `--cloud-mips` to read 045-Cloud. Both five-texture observers used the same world name. Their initial ticks were 1 and 7. Treat them as shared-process observations. CloudPattern, CloudMask and Profile_08 first showed 7/9, 7/11 and 7/9 levels respectively, first requested all levels at engine tick 187 and first showed all at tick 199. The 12-tick observation gap includes polling delay. It does not measure exact IO latency. No CSV tick offset or host/peer mapping is known. The observed run did have an opening spike in the excluded rows. It did not have a sustained stall in the retained window. The prolonged 045-Pair stall had no matching observer.

### Core experiment available

[Prelude](../../../Tools/Performance/Atmosphere/Prelude.py) prints a diff against the exact 044–045 Companion source. Supply `--root` pointing at that checkout. The two optional selectors are `-CloudPrelude=0` and `-CloudPrelude=5`. The five-second arm stays in Slate tick callbacks before any view or input change. It preserves timeout and player-yield handling, checks possession, movement and group drift, and reuses the entire original command sequence and CSV boundaries. Both arms issue the same two Trace.Bookmark commands, TempestReady and TempestInput. The generator starts no trace. Use a separately admitted bounded trace including GPU passes and bookmarks from first view, verify the markers are present, then inspect the pre-input frames. The CSV alone excludes the prelude.

**PASS** for generated Python syntax, dry-apply against Companion blob 53e1db5, mocked state transitions, receipt tests and archive checks. **NOT RUN** for live diagnostic arms or a slow run with cloud residency evidence. Keep observation switches the same across arms, use `--prelude 0` or `--prelude 5` in Opening, and keep material trials separate. Omit the diff and diagnostic flags for rollback.

## 046 and 047 · Excluded opening and closing frames

**PASS** for 22 distinct paired launch and CSV identities from 033–047. In `de73dd9` Opening keeps the five leading and five trailing rows as separate numeric observations. It preserves blank and zero cells and excludes event text and unrecognized columns. The scored window still uses the original five-row trim on each edge. This avoids both truncating a delayed peak at the first recovered frame and changing the historical timing series.

| Leading five rows | Launches with at least one crossing | Total crossings |
|---|---:|---:|
| FrameTime above 50 ms | 12 | 27 |
| GPUTime above 50 ms | 4 | 18 |
| VolumetricCloudShadow above 10 ms | 4 | 17 |

No trailing row crossed those thresholds. All five initial cloud-shadow readings exceeded 10 ms on 039-Pair, 044-Pair and 045-Pair. On 045-Cloud the first two were 68.162 and 69.049 ms before falling below 0.6 ms. The first three GPU readings exceeded 100 ms. Frame time peaked on raw row three at 107.806 ms, then fell to 72.458 on row four. **FAIL** for a smooth opening even though all 605 retained intervals were within 33.3 ms. There is no demonstrated offset between cloud ticks and CSV rows. Work on different threads and GPU timings can be staggered.

| Shared PIE run | Retained | Frame p95 ms | GPU p95 ms | Above 33.3 ms | First raw frame ms | Largest leading cloud shadow ms |
|---|---:|---:|---:|---:|---:|---:|
| 046-Pair | 652 | 20.943 | 17.769 | 0 | 52.380 | 0.898 |
| 047-Pair | 644 | 21.598 | 17.778 | 0 | 41.592 | 1.076 |
| 047-Margins | 645 | 21.101 | 17.724 | 0 | 151.102 | 0.869 |

A long opening frame can occur without the high cloud-shadow readings. Keep the pre-join bank diagnostic separate from ordinary runs. **NOT RUN** for causal isolation. `01c58fb` accepts only the two reviewed Companion blobs through 047 and excludes the bank diagnostic from the optional prelude. Both diffs passed generation and syntax checks. The 047 diff passed a dry application. No shared scripts were changed.

## 048 · Slower opening sprint

**PASS** for two stock Tempest routes at 047 and 048. The sprint window begins at raw row five and ends before the W release marker. The remainder includes that marker and stops five rows before the end. These are separate launches with different assets. They cannot isolate a change in performance.

| Observation | 047-Pair | 048-Pair |
|---|---:|---:|
| Retained rows | 644 | 611 |
| Sprint rows | 94 | 83 |
| Sprint frame p95 ms | 24.255 | 31.920 |
| Sprint game thread p95 ms | 19.133 | 25.777 |
| Sprint GPU p95 ms | 18.569 | 17.263 |
| Sprint exclusive game-thread UI p95 ms | 6.447 | 8.443 |
| Sprint Slate DrawWindows_Private p95 ms | 0.219 | 0.231 |
| From release frame p95 ms | 20.590 | 21.739 |
| From release GPU p95 ms | 17.585 | 17.586 |

On 048, the first two raw frames were 51.07 and 35.45 ms. Eight retained frame intervals exceeded 30 ms, all within raw rows 5–35. None exceeded 33.3 ms. The full retained frame/GPU p95 was 23.959/17.549 ms. Leading cloud-shadow maximum was 0.595 ms. There is no recurrence of the earlier prolonged cloud pattern in this sample. The UI scope includes shared editor work. It does not identify a Wayfinder widget or a cause. Do not sum percentiles across scopes. Compare matching repeats with a scheduler trace and explicit UI/input markers before changing presentation or pacing.

## 050 · Six slowdowns across two creek materials

On [050](https://github.com/Kgray44/The-Unwritten-Lands/commit/e53fe364d568e5af688b13b981af7f1f1f6536b8) four paired Tempest runs had seven retained frames above 33.3 ms each. [Opening](../../../Tools/Performance/Atmosphere/Opening.py) at 4a01b35 groups them by their preceding quiet period. After trimming five rows at each edge, mark an onset only when more than 250 ms of consecutive ordinary frames preceded a slow one. The control population uses the same quiet period before an ordinary successor. Compare the **preceding** CSV row for both populations. Consecutive slow frames can inflate an apparent relationship. The report also keeps the unfiltered split and counts predecessors that were slow themselves.

| Paired PIE capture | Retained | Frame / GPU p95 ms | Slow frames | Onsets | Preceding game-thread wait, onset / ordinary median ms | GPU max on slow rows ms |
|---|---:|---:|---:|---:|---:|---:|
| 049 Pair | 629 | 23.58 / 17.52 | 0 | 0 | — / 3.96 | — |
| 050 Pair | 585 | 25.25 / 17.33 | 7 | 2 | 19.80 / 4.21 | 14.99 |
| 050 Repeat | 576 | 26.93 / 17.65 | 7 | 1 | 13.91 / 4.27 | 15.56 |
| 050 Control | 596 | 24.40 / 17.22 | 7 | 2 | 35.03 / 4.10 | 14.70 |
| 050 Bracket | 600 | 24.19 / 17.59 | 7 | 1 | 19.45 / 4.16 | 14.25 |

**FAIL** for smooth pacing through 050. In Pair six slow rows followed the second wind toggle. Repeat clustered earlier. Control and Bracket had clusters in the opening sprint. Pair also had one slow row in the first five and 049 had two. The 050 stock sprint p95 through release was 24.95 ms against 27.10 in 049. A single whole-window comparison would obscure the change in where the slowdown appeared.

In the same four 050 rows of the table, the median preceding CPUUsage_Idle values at onset were 0.632, 0.786, 0.246 and 0.271. Ordinary controls were 5.366, 4.598, 5.100 and 5.912. UE 5.9 WindowsPlatformProcess.cpp uses deltas of idle and process cycle counters normalized by elapsed time, performance counter frequency and logical cores. Treat these as relative signals. Per-frame cycle readings cannot identify a competing process or establish thread scheduling delay. The CSV also cannot align queued GPU work exactly to input.

CSV processing time peaked at 4.45, 59.28, 52.60 and 15.08 ms. Only Repeat and Control had a CSV processing spike of this size. The maximum on the six onset predecessors was 1.76 ms. Installed CsvProfiler.cpp records writer elapsed time separately from age since the processing thread's last update. Its explicit game-thread catch-up path has a warning and stall scopes. No such warning was found and no stall counter was available. Missing counters cannot rule out contention.

**NOT RUN** for attribution. In a quiet Core trial retain the opening, sprint and both toggles. Compare one normal capture and one minimal-instrumentation run with an independent lightweight scheduler and TaskGraph trace. Inspect blocked versus ready time, RDG work, profiler workers and other processes around the onset. Keep movement, ambient settings and Storm fixed. A matched Glints comparison needs more than one control. Do not reduce the water shader or change scheduling on this evidence.

## 051 and 052 · Cloud stalls and low-GPU hitches

**FAIL** for reliable opening pacing. In a 31-capture archive through 052-Pair, four runs had rows with all five signals together. FrameTime exceeded 33.3 ms, GPUTime and the render thread's visibility wait exceeded 50 ms each, and cloud shadow and cloud volume each exceeded 10 ms. The retained counts were 31 each on 039-Pair, 044-Pair and 045-Pair, then 71 on 051-Pair. Across the full archive 164 of 296 slow rows met all five thresholds. Another 90 had positive GPUTime at most 20 ms. These descriptive groups do not establish causes or exhaust the slow rows.

| Paired PIE Tempest, Balanced | Retained | Frame / GPU p95 ms | Over 33.3 ms | Five signals together | Slow with GPU ≤20 ms |
|---|---:|---:|---:|---:|---:|
| 051-Pair | 221 | 142.11 / 134.46 | 73 | 71 | 1 |
| 051-Margins, extra pre-join checks | 619 | 23.06 / 17.23 | 0 | 0 | 0 |
| 051-Repeat, cloud mip observer | 647 | 21.64 / 17.59 | 0 | 0 | 0 |
| 052-Pair | 603 | 24.94 / 17.71 | 5 | 0 | 5 |
| 052-Lenses, separate camera diagnostic | 396 | 108.40 / 109.19 | 36 | 33 | 1 |

Raw indices start at zero. The first 76 rows of 051-Pair accounted for 9.385 seconds including the five normally discarded rows. At 75→76 shadow time fell from 80.00 to 3.64 ms and visibility wait from 127.90 to 0.79. At 76→77 GPUTime fell from 129.18 to 17.53. At 77→78 FrameTime fell from 142.73 to 21.21. The independent 052-Lenses run spent about 4.22 seconds in its 36 retained slow rows. Its shadow time fell near 38→39. Desired texture data was 8.43% at this recovery and 100% in 051. Neither observed recovery required an abrupt fall in aggregate local or nonlocal memory use. An aggregate percentage cannot identify the cloud texture's residency.

UE 5.9 SceneVisibility.cpp wraps a dynamic mesh pipe wait in the visibility scope. Tasks can run during the wait. SceneRendering.cpp measures DrawSceneCommand_StartDelay from enqueue to render callback start. These scopes overlap work on other threads and can cover different frames. Do not add them. The five 052-Pair hitches instead fell before sprint release, with 13.48–14.81 ms GPUTime. Trace the scheduler, tasks and CSV workload separately there. Route inputs match, but observed travel varied from 14.74 to 16.01 m.

**NOT RUN** for a controlled intervention. On the same v4 build, alternate the ordinary shadow path and the existing temporary NoCloudShadow control, with identical mip observers. Verify every directional light in each PIE world, keep cloud volume and quality fixed, and separate startup cache conditions. Capture an untreated slow start before drawing conclusions from a smooth control. Revert the diagnostic by omitting the flag and restarting the test editor. No reduced-shadow setting is recommended for play.

## 053 · Shadow pulse and a separate physics wait

**PASS** for the command, readback, restoration and CSV sequence. 053-Pair and 053-Pulse both used ReachAudit and CloudMips. Their retained p95 frame / GPU times were 24.45 / 17.36 ms across 588 rows and 27.23 / 17.33 across 573. Both had seven rows over 33.3 ms. Neither reproduced the severe cloud episode. The ordinary 052 reference omitted both observers.

| 053-Pulse raw rows | Requested shadow map | Median frame / GPU ms | Median shadow / cloud ms |
|---|---|---:|---:|
| 0–23 | On | 23.13 / 17.16 | 0.859 / 0.516 |
| 24–59 | Off | 24.87 / 13.53 | 0 / 0.516 |
| 60–81 | Restored | 24.08 / 14.93 | 0.608 / 0.585 |

The process-wide console variable changed at CSV times 0.596277 and 1.502272 s. World ages were 0.6061 and 1.5194 s. Shadow time was zero at raw rows 26–61. Positive cloud volume persisted in all 36 rows. The two-row offsets are measured here only. Rows 36 and 41 exceeded 33.3 ms despite zero reported cloud-shadow time. Time, weather and background activity change during this intervention. It cannot estimate an equivalent-quality saving. Leave the default shadows enabled.

In the independent 053-Pair run, five consecutive slow rows 337–341 fell between the wind toggles. GPU time stayed within 13.87–14.38 ms. At row 337 physics worker time reached 39.20 ms and the game thread's wait for physics reached 38.63 ms. GameThreadTime peaked locally at 80.05 ms there, while FrameTime reached 70.61 ms on row 338. The two physics counters both exceeded 5 ms on 337–339. Local memory stayed around 4,957 MiB with 626–713 MiB headroom. A separate row 167 coincided with a budget contraction to about 485 MiB headroom. No eviction was established.

Across the prior 31 captures and these two diagnostics, the physics counters were jointly reported on 18,964 retained rows. Both exceeded 5 ms together on 11. Seven of the 11 rows and nine of their successors exceeded 33.3 ms. The two sets can overlap. **NOT RUN** for causal attribution. Use a bounded CPU, scheduling and TaskGraph trace covering 6.5–7.6 s and identify both PIE worlds. Keep the untraced control. Avoid changing physics, material or shadow quality on these observations alone.

## 054 · The GPU recovered before the frame interval

**FAIL** for opening pacing on 054-Pair. Reader 5df5d29 matched twelve events in the CSV and log, the v4 reference, pre-join bank checks, two cloud observers and post-capture camera checks. After both five-row exclusions, 36 of 428 intervals exceeded 50 ms. The frame median, p95 and p99 were 19.105, 107.015 and 127.620 ms. GPU p95 was 106.010 ms. The 36 slow intervals spanned 4.226 s. Raw 40 was still slow after GPUTime fell below 20 ms.

| Retained raw rows | GPU ms | Cloud shadow ms | Cloud ms | Water ms | ShadowDepths ms |
|---|---:|---:|---:|---:|---:|
| 5–39, continuous GPU above 50 ms | 110.784 | 66.881 | 25.062 | 0.2126 | 4.141 |
| 283–432, final 150 | 15.744 | 0.840 | 0.712 | 0.2134 | 3.967 |

These are separate medians. The early GPU group had usable positive local budget and usage readings on 31 of 35 rows, with minimum reported headroom of 661 MiB. No conclusion about the four missing pairs, transient residency or causation. The 053 control also acquired all eleven cloud-mask levels and did not have this severe stall. The additional 054 observers and changed materials prevent a controlled revision comparison.

Next, measure the shadow switch during a reproduced slow start. Keep full shadows for the ordinary pass, use the existing diagnostic only for isolation and retain the volume, texture and render timing measurements. **NOT RUN** for a matched causal intervention or a packaged retest. No recommendation to lower shadows.

## Command timing and the separate 055 pulse

**PASS** at 52914f8 for five private capture replays. Each log has twelve command stamps that differ from their matched CSV event rows by a single constant within that capture. Project the first full T_CloudMask request and the first full residency observation through the **log prefix** only. Require a zero or one tick gap between each observer's stated frame and prefix. Reject a broken anchor, wrap or conflicting offsets. Report multiple projected positions when both worlds observe the same frame with different stamps. This is approximate log ordering. It cannot establish a GPU read or world attribution.

| Capture | Prefix minus CSV row | Request near raw row | Full observation near raw row | Retained frames above 50 ms |
|---|---:|---:|---:|---:|
| 051-Repeat | 13 | 163 | 178 | 0 / 647 |
| 053-Pair | 10 | 142 | 156–157 | 1 / 588 |
| 053-Pulse | 10 | 122 | 134 | 0 / 573 |
| 054-Pair | 10 | 44 | 59 | 36 / 428 |
| 055-Pulse | 10 | 123 | 135 | 0 / 627 |

The 054 high-GPU interval ended at raw 39, before either projected observation. That ordering weakens an explanation based solely on reaching full mask residency. The 055-Pulse label belongs to a closed diagnostic collected during development after 054. Its executable and map hash are unconfirmed. Keep the diagnostic outside release comparisons.

055-Pulse requested shadow off at raw 17 and restoration at 58. Shadow time read zero on 18–58 inclusive. Volume remained positive on all 41 rows. Both observed lags were one row compared with two on 053-Pulse. Median GPU was 18.122 ms before the first command, 22.949 ms during the off request and 22.591 ms from restoration until sprint release. Whole retained frame / GPU p95 was 24.858 / 23.098 ms. **NOT RUN** for a pulse during an actual severe episode. Keep the ordinary launch unchanged. Reuse the existing temporary diagnostic if the problem recurs during an admitted test.

## 055 · Keep the excluded first row

The 055-Pair capture on Facets kept 594 rows. Frame median / p95 / p99 were 19.249 / 26.617 / 33.444 ms. GPU median / p95 were 15.952 / 17.479 ms. **FAIL** for a uniformly smooth opening. Raw row zero was 229.472 ms. All six retained rows above 33.3 ms had GPUTime at or below 20 ms and no retained row exceeded 50 ms. The severe 054 cloud sequence did not recur. Keep the isolated 055-Pulse diagnostic on the earlier Drift material separate.

The first command stamp differed from its CSV index by 11. All eleven remaining stamps differed by 10. The reader correctly returned no projected positions for cloud mask changes. Reading the engine tick directly as a CSV row would silently misalign them. **NOT RUN** for the #21 ordinal check on this capture or for a controlled cause of raw row zero.

## 057 · Event waits and pacing

**FAIL** for steady 60 Hz on the two-world PIE Tempest route. The first visible timing difference persists after removing the first five profiler rows. The three 057 captures show 323 retained frames of 25 ms or longer out of 1,565. The selected 056-CoastPair control had 3 out of 643. The earlier 056-Pair observation had 10 out of 626. Wind toggles and movement come from the CSV input events verified against each log.

| Run | Sprint | Released | Wind changed | Restored | Game wait p95 ms | Render wait p95 ms |
|---|---:|---:|---:|---:|---:|---:|
| 056-CoastPair | 3/96 | 0/152 | 0/168 | 0/227 | 5.89 | .28 |
| 057-Pair | 17/84 | 49/116 | 18/134 | 33/183 | 11.69 | 6.59 |
| 057-Repeat | 41/73 | 10/131 | 17/133 | 63/170 | 12.06 | 6.41 |
| 057-Control | 46/70 | 15/128 | 10/142 | 4/201 | 12.00 | 6.49 |

Each fraction is rows at or above 25 ms / rows in that segment. The reader preserves exclusions, zero-fill and missing readings. Neighbor counts use the same eligible set for each alignment and never pair a retained row with an excluded edge. Per-phase analyses also exclude transitions across an input boundary. Whole-route counts below include transitions across those inputs.

| 057 run | Render wait ≥5 ms | Same row ≥25 ms | Following row ≥25 ms | Below 25 then ≥25 | Following ≥25 after positive wait <5 ms |
|---|---:|---:|---:|---:|---:|
| Pair | 42 | 18 | 34 | 17 | 64/410 |
| Repeat | 45 | 23 | 43 | 21 | 78/398 |
| Control | 38 | 21 | 36 | 17 | 31/438 |

An elevated render wait preceded a slow row 113/125 times (90.4%), against 173/1,246 (13.9%) for positive shorter waits. Of the 113, 55 began after a row below 25 ms. Only 113 of 323 slow rows had this precursor. Zero wait samples are distinct and may represent absent activity. These are exploratory thresholds on the same captures used to choose them. Consecutive frames are dependent and CPU and GPU measurements overlap. RenderThreadTime is smaller than its RDG scope on every retained row. No reliable subtraction, wall-clock alignment, wait cause or workload attribution follows.

Next compare matched alternating captures of 056 and 057 with fixed power, load, output and internal resolution, VSync, caps, role arrangement and input path. Capture a short Insights trace of thread scheduling, task prerequisites, frame synchronization and RHI/GPU work separately from the baseline. Inspect both long waits and slow frames with no long prior wait. Test the same thresholds on held-out captures. Core alone controls live admission and publication.

## 066 · Cloud pass comparison before sprint release

Reader `65f24a8` adds `first_14_sprint` to the verified Opening route. It spans raw [5,19), the longest common prefix after trim and before sprint release on these five runs. It is absent when release comes earlier. The separate `phases.sprint` window uses every retained row before release. The prefix length was selected after inspecting the two incidents. It is a diagnostic comparison, with no independent trigger threshold.

**PASS** for medians recalculated from raw columns on the closed captures. Timings are ms except for the elapsed column. Every reported scope below has 14 positive observations per prefix. All 70 rows had two cloud ticks each. Ticks do not count GPU dispatches or identify the view.

| Run | Elapsed s | Frame | GPU | Cloud shadow | Cloud | Shadow depths | Reconstruction | Compose | Water | Post |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 039-Pair | 1.4822 | 106.38 | 103.44 | 66.892 | 20.935 | 3.834 | .033 | .054 | .193 | .336 |
| 039-PairRepeat | .2966 | 20.56 | 15.72 | .607 | .476 | 3.594 | .035 | .060 | .191 | .367 |
| 065-Host | 1.4906 | 105.96 | 104.27 | 66.686 | 23.088 | 3.852 | .036 | .055 | .197 | .329 |
| 065-Repeat | .4350 | 31.15 | 15.21 | .576 | .471 | 3.734 | .032 | .057 | .180 | .341 |
| 066-Host | .4355 | 31.51 | 16.03 | .587 | .478 | 3.745 | .035 | .058 | .195 | .354 |

The 039 incident's median shadow and cloud times were 110.2× and 44.0× the corresponding repeat. On 065 they were 115.7× and 49.1×. Whole-sprint ratios were still 106.4× / 37.2× on 039 (14 vs 93 rows) and 110.8× / 44.1× on 065 (16 vs 74). In the common prefix median total RHI draws were 514 vs 505.5 and 529.5 vs 533. The much smaller changes in ordinary shadow depths, reconstruction, composition, water and post-processing point to inspecting the two cloud scopes first. Do not add overlapping scopes, align their peaks by force, assume matching thermal state or treat the 066 control as a fix.

On the installed UE 5.9 renderer, `VolumetricCloudRendering.cpp` around 1982 groups cloud tracing for shadow and sky AO with conditional filtering in the same GPU scope. The main cloud path around 2735 can use different view and compute paths. The CSV cannot distinguish the shader, view, light, history reset or filter responsible. For the next Core trace, start before the first world view, preserve the original controls and inspect CloudShadow, CloudSkyAO, temporal and spatial filtering, empty space skipping and CloudView by view and queue. Include actual render extents, material fallback, mask requests, residency and clocks. **NOT RUN** for attribution or any production change. Keep shadows enabled. To roll back the reader, revert the two scoped files in `65f24a8`.

## 058–066 · Test the earlier wait thresholds on later captures

The 057 observation used a render thread EventWait of at least 5 ms and an engine frame of at least 25 ms. Keep those thresholds unchanged. The later sample contains 058-Baseline, 060-Pair, 061-Pair and Host, 062-Pair, 063-Pair and Host, 064-Host, 065-Host and Repeat and 066-Host. It excludes pulse, steady-grass experiments and standalone routes. Builds differ. These are ordered samples within runs and the two-world process shares work.

Across 5,434 retained rows, 1,309 reached 25 ms. Whole-route following-row counts were 418/466 (89.7%) after a high wait and 781/4,302 (18.2%) after a shorter positive wait. To test new slowdowns, keep only adjacent rows in the same input phase where the first is below 25 ms. Sum `below_then_slow` and divide by the sum of `n - same` for each RenderThread group in `wait_neighbors.phases`. No wait samples were blank.

| Prior wait | New slow rows / eligible | Fraction |
|---|---:|---:|
| At least 5 ms | 159 / 196 | 81.1% |
| Positive below 5 ms | 371 / 3,378 | 11.0% |
| Reported zero | 56 / 516 | 10.9% |

All 11 runs had a higher observed fraction for elevated waits than for shorter positive waits. Yet just 159 of the 586 onsets (27.1%) followed an elevated wait. On the two bad cloud openings, frame time was already high at capture start. This test cannot detect that onset. UE 5.9 WindowsPlatformProcess.cpp around 2217 wraps an event wait, and CsvProfiler.h around 146 tracks eligible positive timeouts. The default EventWait name cannot resolve a prerequisite. Match an onset with a long wait to one without it in the next thread trace. Include scheduling, task completion and RHI queue work. **NOT RUN** for cause. Never use these counts to disable work automatically.
