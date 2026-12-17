# O05 · Rain, spray and footfall CPU attribution

Optimization / Motion on `codex/optimization-motion`, based on 037 `a7b1574`. Reference 036 `ddfbcc0a2e762ec279b8593a3abf0c78dfa636ac` and 037 use the same Spindrift.cpp and Rainfall.cpp input blobs. This [review generator](../../../Tools/Performance/Motion/Trace/MotionPatch.py) prints an insertion-only diff. No change takes effect until Core integrates and rebuilds it.

## Observed gap

Private 037-Wake contains three original `GENESIS_FOOTFALL` reports with 18, 22 and 17 emitted drops. Private 037-Pair contains ten cumulative `GENESIS_RAIN_COST` reports. Two 480-sample reports show mean total and submission times of 0.4742 / 0.1335 ms and 0.4624 / 0.1286 ms. Both carry the same world label. These paired editor reports cannot identify the renderer cost or independent hosts. Do not pool cumulative snapshots or subtract maxima. Neither log contains `GENESIS_SPRAY` counts. Absence does not establish zero activity.

## Core review

From the repository root after local storage preflight, run

```powershell
python -B Tools/Performance/Motion/Trace/TestMotionPatch.py
python -B Tools/Performance/Motion/Trace/MotionPatch.py | git apply --check --verbose -
```

Use `--root` for a different matching checkout. Use `--probe Spindrift.cpp` or `--probe Rainfall.cpp` for a single candidate translation unit on stdout. Both source files need to be present at integration. The generator refuses unexpected source hashes including a previously instrumented file.

In an approved Development session, `-MotionTrace` enables conditional CPU scopes. Capture the CPU channel with Insights. For full CsvProfiler also include `ULMotion` in `-csvCategories=GPUMem,ULMotion` and use the existing bounded CSV route. The category starts disabled. The flag does not start a recording. Test and Shipping have no probes. Existing `-RainAudit`, `-RainRoute`, `-WadeTest` and `-WindMotion` keep their own gates. No new log calls or per-particle scopes.

| Scope group | Interpretation |
|---|---|
| UL_SpindriftTick | Inclusive component tick, including early exits, shared sampling and any rainfall |
| UL_Footfall, UL_FootfallEmit | Contact call and in-range append loop. Later simulation and mesh submission use the shared spray section |
| UL_Spray, UL_SprayEmit | Post-rain work including idle return, crest search and emission when due |
| UL_SprayInitialize, UL_SprayCreate | One-time topology and its nested section 0 creation call |
| UL_SprayPrepare, UL_SprayUpdate | Drop simulation, packing and unused-quad collapse, then section 0 update |
| UL_Rainfall, UL_RainInitialize | Whole rain call including dry transition and existing audit, plus first population when needed |
| UL_RainPrepare | Shoulder sample, drops, splashes and padding. Setup and camera calculations are outside this child scope |
| UL_RainRebuild, UL_RainCreate, UL_RainUpdate | Rebuild including topology and its nested creation call, or section 1 update |

Timings are inclusive CPU scopes. Never sum parent and child, infer GPU execution or treat written quads as visible. Counters accumulate across all calls in the frame. `FootfallCalls`, `FootfallInRange` and `FootfallEmitted` distinguish rejection and exhausted capacity. `EmitterCalls` and `SprayBursts` count attempts and successful bursts. For spray, submitted quads count the padded update only, excluding initial zeroed creation. For rain, submitted quads count capacity on each create or update. Use corresponding call counts for activity. Missing categories and UE zero-fill require explicit coverage checks. Multiple PIE views share totals. Use a single-view capture for attribution.

**PASS** · Four portable tests check drift refusal, original code preservation, gating, name uniqueness and timing boundaries. Dry application succeeded on both matching source trees. **NOT RUN** · Linked UE game, real counter emission and alignment, probe overhead, visual and frame-time comparison. The CPU timers cover only the calling thread. No acceleration claimed.

Next compare matched Wake and B07 routes with probes off and on, then use separate timing runs without screenshot flags. Check emitted drops against the existing wading report and verify section creation versus updates. Omit `-MotionTrace` to disable collection. Fully restore the source by reverting only the two-file instrumentation diff.

## Offline verification

[ReadMotion.py](../../../Tools/Performance/Motion/Trace/ReadMotion.py) reuses FrameAudit for the final header and positive timing quantiles. The installed UE 5.9 CsvProfiler.cpp prefixes custom counts with the category and game-thread scopes with the category and thread. A short, completed capture is required. Keep the file private, under 8 MiB, 12,000 rows and two million commas. The parser rejects inconsistent counts, unknown ULMotion columns, missing opt-in with recorded columns, screenshot markers and truncated files. It does not certify the route, revision or workload.

```powershell
python -B -m unittest Tools.Performance.Motion.Trace.TestReadMotion
python -B -m Tools.Performance.Motion.Trace.ReadMotion $profile
```

**PASS** for six reader tests. Positive readings come from fixtures only. The uninstrumented 037-Wake profile correctly returned **NOT RUN** with 633 rows after edge trimming and no motion readings. A count summary gives the process total, frames with positive work and rows with the column present. Inclusive timings use only positive samples. Zero fill can mean no call or a duration rounded away. Missing columns remain unmeasured. `RainCreates` can include growth. `UL_RainInitialize` can occur only on first setup, so its samples need not equal creations. Keep captures with multiple views separate from single-view runs.

## Compatibility check

Core 038 `8f5d177` retained the 037 blobs. A later working tree added lens-scaled shoulder splashes. The original guard refused that source. After inspecting the change, the generators also accept the specific Rainfall.cpp `40a85b5` and CoastRain.h `61aef87` inputs. **PASS** for dry application to this working variant, preservation of all original Rainfall.cpp lines in order and byte-identical extracted coordinate and capacity probes. The new camera calculation, body flag and splash formula remain intact. No claim that the working tree was published. Further input changes still require review.

## 040 compatibility

The lens-scaled body variant shipped in source 039 `9b4275f`. [Core 040](https://github.com/Kgray44/The-Unwritten-Lands/commit/10c40719c39c91f851951c7f380f94e33bfdbaf3) additionally reshapes airborne streaks with distance and lens width. The reviewed Rainfall.cpp `f8dff73` and CoastRain.h `84f46ca` are now accepted. **PASS** for 21 tests, dry application of the tracer and compact diff together, the independent coordinate diff and ordered source preservation including both projection functions. The extracted coordinate and capacity probe headers match the 037 versions byte for byte. No rendering test is implied.
