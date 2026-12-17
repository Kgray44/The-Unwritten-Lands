# O05 · Rain section size

Optimization lead, motion source and history review, `codex/optimization-motion`, Core 037 `a7b1574`. [Compact.py](../../../Tools/Performance/Motion/Capacity/Compact.py) generates a review diff. Only a Development build with `-RainCompact` selects the smaller start. Preserve `-RainSmallMesh` for editor stress. This is independent of [coordinate reuse](O05-Rain.md).

## Cost and exposure

Rainfall.cpp builds four vertices and six indices for every quad. After emitting streaks and splashes, it pads the rest of section 1 at the eye with transparent color. The installed UE 5.9 ProceduralMeshComponent.cpp (556–638, 658–769 and 210–291) discards triangles with repeated indices during creation. Coincident positions still have distinct indices. Updates require the same vertex count, refresh bounds and copy the full vertex buffer for render-thread processing. Omitted UVs and topology persist.

The first tier removes 512 padding quads for the same live work. While below the threshold, each active section has 6,144 instead of 8,192 vertices (−2,048, **25%**), and 9,216 instead of 12,288 indices (−3,072). Index savings apply to topology, not a per-frame index upload. This leaves the same draw count and live translucent coverage by construction. No measured allocation, bandwidth or elapsed-time saving yet.

[History.py](../../../Tools/Performance/Motion/Capacity/History.py) examined 205 local 024–037 logs, with no size/type skips. Of 45 with cumulative rain reports, one failed and one used the small-mesh override. The other 43 had closed logs, recognized primary route passes and 2,048-quad reports.

| Reported demand | Logs | Maximum quads | Above 1,535 |
|---|---:|---:|---:|
| No screenshot marker | 18 | 1,278 | 0 |
| Screenshot marker | 25 | 1,438 | 0 |

One observed high-water mark per log. Paired views may interleave. The source reports on section creation, every 120 active calls and on transition to dry under audit. Demand after the last report is unknown. These are capacity observations only. The screenshot runs cannot establish timings. Historical peaks inform a trial size and cannot guarantee no growth.

## Correctness and tradeoff

- Keep all 7,200 simulated streaks and 448 beads, the same Quad call order, collision and water sampling, colors and random streams. No new network state.
- Before writing quad 1,536 grow explicitly to 2,048. Otherwise a full smaller section would lose the eye anchor while the control still has padding. The ordinary doubling branch at that point would allocate 3,070 quads. Retain the original limits at 2,048, 4,096 and 7,648 with no extra anchor at those exact sizes. No shrinking on dry return.
- **PASS** for 30,596 capacities covering 0 through 7,648 writes under stock, trial and both forced-small combinations. The portable C++20 probe compiles the same two growth blocks with array-size stubs and checks space for each write, synchronized array lengths and the presence of padding.
- **FAIL** for a guarantee of no additional rebuild. On a rising and falling sequence through both stock thresholds, the control required three creations and the trial four. A later crossing can recreate the whole component proxy, including spray, with collision refresh and possible ray tracing work. A first call already above the threshold still has just one section creation. The replay counts count-changing submissions, without modelling the allocator or renderer.

## Repeat and decision

From a private preflighted x64 Developer PowerShell at the project root, with `$scratch` and `$evidence` pointing to local directories, run

```powershell
python -B -m unittest Tools.Performance.Motion.Capacity.TestCompact Tools.Performance.Motion.Capacity.TestHistory
python -B -m Tools.Performance.Motion.Capacity.History $evidence
python -B -m Tools.Performance.Motion.Capacity.Compact | git apply --check -
python -B -m Tools.Performance.Motion.Capacity.Compact --trace | git apply --check -
python -B -m Tools.Performance.Motion.Capacity.Compact --replay | Set-Content "$scratch/CapacityTrial.h" -Encoding ascii
cl.exe /nologo /std:c++20 /O2 /EHsc /W4 /WX /permissive- "/I$scratch" "/Fo$scratch/Replay.obj" "/Fe$scratch/Replay.exe" Tools/Performance/Motion/Capacity/CapacityReplay.cpp
& "$scratch/Replay.exe"
```

Use the combined `--trace` diff once if instrumenting both files. All generators expect pristine inputs. **NOT RUN** for native frame or visual acceptance. Keep off by default. Core should alternate at least three B07 pairs at matched settings, separating creation spikes from steady submissions. Use the [motion scopes](O05-Trace.md) to verify counts. Inspect 0, 1,535 → 1,536 → 1,537, 2,048 → 2,049, 4,096 → 4,097, saturation, camera cuts, lens changes, dry return and concurrent spray. Confirm matching live vertices, UVs, colors, bounds, contact counts and hits. Reject an extra hitch or visible change even if steady submissions get cheaper. Omit the flag to restore stock size or revert just the three inserted blocks for full rollback.

## 038–040 demand check

**PASS** for a disjoint follow-up on the 038–040 logs available at review. Add `--follow-up` to the History command. Of 25 numbered logs, 15 had no reports. Ten qualified with no exclusions, five in each screenshot group. The highest reported value was 1,250 without a screenshot marker and 1,231 with one. None exceeded 1,535. The original 024–037 series remains the default.

The closed 040-Walk report had 979 active calls, 1,153 peak quads, capacity 2,048, mean calling-thread time 0.4632 ms including 0.1310 ms for submission, 5,570 ground and 193 character contacts. This was the stock section. No compact timing or equivalence claim.
