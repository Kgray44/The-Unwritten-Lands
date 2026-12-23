# Windward view through the fir

The [published camera](091.md) keeps its movement. At the end of a sprint, a low branch sometimes covered the head when the player turned to look down. Compressing the boom or moving vertically still left branches across the body. This trial clears the nearest needles in the local shoulder view. It preserves the camera path and keeps woody stems visible.

Base edeab51f7059bf50a73ea77139198fdc04283c1d on codex/free-gaze-canopy. Codex branch codex/free-gaze-sightline owns the camera changes under Source/UnwrittenLands/Camera, the three separate materials under Content/UnwrittenLands/Camera, Tests/FreeGaze, Tools/FreeGaze and this return. No movement, save, UI, map or original material edits. Genesis Core owns activation, cooking, integration and packaging. The 092 receipt bb1d6b021dc0c384053c4c34af210358b28787b3 retains the 091 camera. Neither contains this trial.

## Integration and reversal

For an isolated trial in Unreal 5.9, use the existing Island → Grove → Spruce Override with MI_FirSightline on the Windward level that uses SM_FirNanite and MI_NaniteNeedles. Only Core can make that assignment persistent. Confirm the original parent material still matches before adopting the fork. The committed master duplicates M_NeedleSprays, so future art changes require reconciliation. Keep the original instance for other trees and levels. The saved reference must reach the cook. An ordinary launch flag alone does not bind the asset.

Use -FreeGaze -GazeSightline in the editor with that assignment. Remove -GazeSightline for zero clearing and restore the previous override to remove the extra shader work. Keep the stock map on main until a cooked trial and a visual review of the exposed twigs. No script belongs in a shipping path.

- 6ea6da00febca4b91931d773f075259bf214df70 and 2ba2772131500074c3b54347f70c9188a36f09eb publish the final swept eye and a posture-adjusted point 48 cm above the pawn centre. A weak per-player binding uses an already loaded material collection on the active world. The modifier never loads assets or adds collision queries. A second local player, controller or pawn change, shutdown, clean view, shutter, equipment and full first person clear the effect. This is a local render choice with no replicated variables.
- 2408cb8287383158afc3fbbbb09e3652ee81e7cf authors the graph with Tools/FreeGaze/FirSightline.py. b733ed9c55d17f2d543529c404be41035d6baf3c supplies the three new LFS assets. The 5–46 cm feathered cone affects near needle coverage only. The graph tests the rendered eye against the published eye, gates reflection capture and retains ordinary shadow coverage. Trunks and woody branch tips keep the original code. Shadow and reflection parity have no independent instrumented verification.
- a8c824f755371ed6fb78cb5e850a84b60dedc04f selects the variant on a disposable offscreen world before PIE. The editor value is restored as soon as the live material is verified. Windward owns the animated material. f8cbefec6c87020d43775a434fe305b300fd9a9e requires the saved material, island wind and a complete set of sightline samples. Earlier FG-FirCrownA and FG-FirFilmA copied wind values and are excluded from this result.

## Verification

PASS Win64 Development Editor on 2ba2772, UE 5.9, FG-SightBuildC. UBT SHA256 c8c263a5cf73c05170712df86f74b1da8170e72e3e830f3a9cfff00354d444c6, module d0023a9f07328e7048c54795db5765a31e0f01a1748509ab7a11b903791abfd0. Original map, M_NeedleSprays and MI_NaniteNeedles byte hashes unchanged. Shared freegaze lease with owner gameplay priority and per-job reserve checks. C budget 24 GiB for build or 12 GiB per offscreen run, D 2 MiB for receipts.

PASS FG-FirSaveA. The isolated authoring run used -GazeWriteFir only when no assets existed. After relaunch use -GazeReadFir. Run Tests/FreeGaze/Steps.py with -unattended -RenderOffscreen -WaymarkTest -FreeGaze -GazeProbe -GazeSteps -Deterministic -benchmark -fps=60 -GazeTrail -GazeFirTest -GazeSightline. Add exactly one of -GazeGates, -GazeCrown or -GazeFilm. Gate checks include first person, third person, clean view, 36° override, release and one cleared frame during an O photo. This checks the collection on shutter, not a new photographic pixel comparison.

PASS FG-FirReadA and FG-FirOffA. Each repeated 108 captures at 1014×550 on 84a44bd3. Six orbit legs at 325, 270, 225, 190, 150 and 325 cm. Same world, exposed fir transforms, body and camera path as FG-CrownA. Maximum position error 0.000133 cm in the enabled trial. Omitting -GazeSightline produced zero active samples.

PASS FG-FirMotionA. 720 samples and 600 consecutive captures match FG-TrailFilm1 in logged movement, pose, control angles, field of view and camera path. Maximum published position error 0.000132 cm. Reviewed the sprint, brake, sideways movement and overhead turn. The player remains visible through the needles. A thin woody tip crosses the hair in samples around 692–696. There is no independent artifact-free verdict. The 10 second side-by-side recording at 60 fps is Local/FreeGaze-Sightline.mp4, SHA256 88697e7c2cd5e84748a39d957e3470a90b72606f7a658bd47d106ba977330562. Fixed-step footage cannot measure throughput.

```text
python -B Tools/FreeGaze/SightReport.py crown Local/FG-FirReadA.log Local/FG-CrownA.log
python -B Tools/FreeGaze/SightReport.py crown Local/FG-FirOffA.log Local/FG-CrownA.log --disabled
python -B Tools/FreeGaze/SightReport.py film Local/FG-FirMotionA.log Local/FG-TrailFilm1.log
```

## Screenshot-free performance

PASS FG-FirCostBase and FG-FirCostTrial in solo offscreen PIE. Use Tests/FreeGaze/Tempo.py with -FreeGaze -WaymarkTest -GazeTempo -GazeSettle -GazeFirCost -csvGpuStats -csvCategories=GPUMem -unattended -RenderOffscreen. Add -GazeSightline only for the second material. Run Tools/FreeGaze/FirCost.py with the original and trial log paths. Both profiles covered eight switches, four close views, walking, sprinting at 760 cm/s, braking and strafing at 1014×550. End positions differed by 0.2 cm. Both arms had 602 measured frames and one coordinator resolve and sweep per frame after the standard five-frame trim at either end. No frame exceeded 33.3 ms.

| Fir | Mean fps | 1% low | p95 / p99 / worst ms | Median game / render / GPU ms | Peak physical / local GPU MB |
| --- | ---: | ---: | --- | --- | --- |
| Original | 60.00 | 59.85 | 16.677 / 16.684 / 16.781 | 7.798 / 7.218 / 7.889 | 4122 / 4789 |
| Sightline | 59.99 | 59.48 | 16.676 / 16.687 / 17.098 | 7.746 / 7.137 / 8.021 | 4153 / 4827 |

Mean camera resolve 0.03117 vs 0.03171 ms, including sweeps 0.01129 vs 0.01031 ms. Mean WandererPose 0.02155 vs 0.02045 ms. The new publisher averaged 0.00168 ms across the entire measured window with 416 nonzero samples. This scope excludes deferred uniform buffer and shader work. No causal attribution for differences in overall GPU or memory readings.

FAIL reversed timing comparison FG-FirCostTrialB then FG-FirCostBaseB. Both movement routes finished. The original material profile lacked game-thread scopes in two rows starting at measured index 134. Rejected the entire second comparison. No claim of order independence.

NOT RUN cooked material, rendered split-screen and internet co-op with the trial. Core retains release authority. No standing build request.
