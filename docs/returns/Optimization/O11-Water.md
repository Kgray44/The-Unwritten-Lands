# O11.5 and O11.7 · Lighting at the ford

Optimization · `codex/optimization-ford-protection` · follows [#41](https://github.com/Kgray44/The-Unwritten-Lands/pull/41) at `5da205b`. [Campaign register](README.md) · [camera replay](O11-083.md) · [budget model](O11-Budget.md). Fidelity reviewed the same closed 083 Windward route and the installed water composite as Optimization. Core reference `01fbc84`. The engineering change is offline only.

## Evidence from five archived Unreal runs

Do shadows and reflections need protection even if the scene is classed as meadow or shore? The earlier O08 prototype could advise lowering shadows over water and could ignore an explicit shadow reservation in the O11 budget. We measured the consequence of changing the composite at two water locations and checked the advisor under separate synthetic pressure.

[WaterControls](https://github.com/Kgray44/The-Unwritten-Lands/blob/4e84ed29ed8aac319f6c10fa3cf3b8f08ffc17ce/Tools/Performance/Perception/WaterControls.py) at `250bcee` matches all 14 camera records, times and screenshot receipts in each dry 60 Hz run. It checks the observed console commands, final values, startup sources, world, settlement and route. Settlement frames differ. Use the same simulation time across runs. [WaterReceivers](https://github.com/Kgray44/The-Unwritten-Lands/blob/4e84ed29ed8aac319f6c10fa3cf3b8f08ffc17ce/Tools/Performance/Perception/WaterReceivers.py) verifies the names and bytes of 70 local PNGs against digests taken during this review. No raw frames or player data are part of the return. The archive has no independent capture-time pixel signature.

Run `python -B -m Tools.Performance.Perception.WaterReceivers LOG_DIRECTORY SCREENSHOT_DIRECTORY` with NumPy and Pillow. To check only logs use `python -B -m Tools.Performance.Perception.WaterControls LOG_DIRECTORY`. **PASS** for both on these five archives.

Each water sample uses three matched 2048 × 1280 exposures at the existing [WaterEdges](https://github.com/Kgray44/The-Unwritten-Lands/blob/4e84ed29ed8aac319f6c10fa3cf3b8f08ffc17ce/Tools/WaterEdges.py) windows. Compare encoded RGB using weights 0.2126, 0.7152 and 0.0722. The mean absolute difference is relative to Native in 0–255 units. The last columns count positions where the signed difference exceeded eight units in the same direction on all three exposures. The threshold is diagnostic. It does not define perceptual acceptance.

| Run | Shader support / VSM filter / reflection | Mean difference rock / boots | Standard deviation rock / boots | Persistent change rock | Persistent change boots |
|---|---|---|---|---:|---:|
| Native | 1 / 1 / 1 | reference | 41.20 / 33.63 | — | — |
| SoftShadow | 1 / 1 / 1 | 0.39 / 0.56 | 41.20 / 33.67 | 0% | 0% |
| Filter | 0 / 0 / 1 | 3.01 / 7.64 | 42.37 / 35.36 | 7.04% | 0.73% |
| Sky | 0 / 0 / 2 | 3.20 / 9.68 | 42.31 / 36.03 | 7.04% | 1.57% |
| NoReflection | 0 / 0 / 0 | 38.26 / 27.26 | 25.45 / 18.38 | 58.34% | 18.31% |

The two windows contain 21,000 and 25,160 positions. Varying the threshold from 4 to 16 leaves the repeat at zero. For NoReflection the rock fraction falls from 63.64% to 56.60% and the boot fraction from 24.36% to 13.37%. Even comparing Sky to NoReflection with both shadow flags off gives mean differences of 36.75 and 25.61. Whole-frame samples at four-pixel spacing also cover both overhead groups and the individual turns. They mix terrain, water and the character. Single turns have no persistence score.

The installed UE 5.9 `SingleLayerWaterComposite.usf` combines reflection and directional lighting. NoReflection removes the composite. Filter requests additional reflection denoising and reconstruction whose execution depends on the chosen rendering path. The missing 1 / 0 / 1 arm prevents isolation of shader support from filtering. Neither a missing offscreen object nor an individual caster can be identified from these differences. P06 and P07 remain open. No estimate of GPU cost, memory, FPS, synchronization or visible equivalence follows.

## Offline advisor change

`0b73180` passes required lighting controls from [O11](https://github.com/Kgray44/The-Unwritten-Lands/blob/4e84ed29ed8aac319f6c10fa3cf3b8f08ffc17ce/Tools/Performance/Perception/Budget.py) to the existing [O08 advisor](https://github.com/Kgray44/The-Unwritten-Lands/blob/4e84ed29ed8aac319f6c10fa3cf3b8f08ffc17ce/Tools/Performance/Fidelity/Adaptive.py). A shadow or reflection reservation protects the corresponding control across views even if a generic environmental label misses it. Uncertain distance-field, ray-scene and light dependencies protect both and indirect lighting. Unknown channels suspend quality advice. Changed protection restarts dwell and preserves cooldown. Locked controls stay locked. Ocean, beach and ford contexts protect water detail, shadows and reflections. The extra protections are deliberately conservative assumptions. The image reader never drives the controller.

**PASS** for 34 targeted checks. Before the change the synthetic stressed two-control case could lower shadows with a required shadow path. The new tests protect both hard paths, preserve required charges and prioritize protected recovery after eight seconds. An isolated source combination with [#43](https://github.com/Kgray44/The-Unwritten-Lands/pull/43) `9f2fef9` and Core changes through `75239fd` passed 495 current and 124 historical checks. Five additional two-view simulations used a fixed 60 Hz target, 24 ms rendered time and 22.2 ms GPU charge. The unchanged meadow case advised lowering shadows at 2 and 7 seconds. No reduction occurred with required shadow and reflection, a second view at the ford, both together, or a locked peer. Replayed recommendations were never applied. This tests one device in a model.

**NOT RUN** for actual performance, live advice, motion acceptance, all-weather coverage, multiplayer parity or a packaged test. The shared profiling lease remained unavailable during editor and build activity. No production behavior, camera, asset, gameplay, simulation, authority, user tier or package changed. Rollback by omitting these commits. Core can test shader support with filtering off, then isolate a known offscreen contributor at fixed lighting and view. Keep the shutter, motion and collision tests separate from instrumentation cost and timings.
