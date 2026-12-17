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
