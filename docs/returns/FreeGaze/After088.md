# Free Gaze after 088

Build 088 included Free Gaze and Field Camera. The player still found both perspectives rigid, even with walking, breathing and landing at 100%. 089 carried those camera settings forward.

Base ed4b310a645d267494c8929413fc9f565eb0a41f on codex/free-gaze-orbit. Camera source d2a97ce8ff75d5e27b926264dfbd66792bceb9d5. Offline and PIE comparison harness 42872080acb16642c4fea9d283977c3439bfe9e9. Free Gaze owns Source/UnwrittenLands/Camera, Tests/FreeGaze, Tools/FreeGaze and this return. No binary, world, controller, movement, player-facing settings or photographic implementation edits. Core integrates and publishes.

## What to try

At the Windward overlook, stand still at 90°, walk toward the horizon, glance down, sprint, jump, stop, strafe and turn. Compare the saved maximums with the defaults of 75%, 50%, 75% and with all three at zero. Check an RMB inspection, a turn while sprinting, a wide Alt look followed by V and the same look followed by raising the camera. The first-person controls affect body motion. Third person responds to the horizontal follow setting. Reduced Motion disables the extra movement. The existing stock switch bypasses Free Gaze.

The eye uses the last evaluated pelvis and feet. Changes in foot support, forward momentum and landing compression also move the line of sight. Breathing deepens and recovers with exertion. The angular response is bounded to −2.4° through +1.25° with no added yaw or roll. It fades toward the boots, under inspection and into the raised lens. Third person opens the frame with speed and moves the shoulder through turns. Both changes precede the existing collision sweeps. A released wide orbit aligns with the first-person or equipment handoff and leaves new look input immediate.

## Evidence

- PASS Win64 Development Editor with installed Unreal 5.9, FG-FeelD-UBT.txt SHA256 9f9296ff86616759d6a358b832ddf42ec9494f80bff593ffd2d482e4b888eda7. Module SHA256 93e6c9dba4f92f07508d80bf3dd64a597ed66acac07ccaf273eb8bf06595c403. Each job uses the shared freegaze lease. C estimates 24 GiB compile or 12 GiB editor, D receipts 2 MiB, both volumes above 30 GiB.
- PASS MSVC C++20 Motion.cpp, 19,392 contact cases, 8,400 orbit handoffs and a sprint stop under fixed and variable intervals. Full-strength simulated hard landing 5.47–5.53 cm. At 325 cm the sustained sprint added 34.125 cm with 29.639 cm left 100 ms after stopping. PASS 31 Python checks.
- Diagnostic 100% comparison of both C++ eye solvers on the same 720 recorded 60 Hz pose and movement samples from FG-Landing1. Started each at frame zero, no additional warmup. Frames 202–334 gave 2.89 → 5.92 cm lateral range and 2.02 → 4.73 cm vertical range. Old solver taken from dacd8ea, new from d2a97ce. This offline replay excludes the sweep, pose scheduling, render and player input. The old rendered capture below uses the 088 defaults.
- PASS solo Play In Editor on 84a44bd3. FG-Still3, FG-Default1, FG-FullFilm1, FG-Rigid1 and FG-TrailFilm1 against archived FG-Landing1, 720 samples each. Matched coordinates, velocity, grounding, heading, input angles, final yaw, roll and 90° field of view to logged precision. The natural first-person default also retains ankle correlation 0.986. No inference about physical input latency.
- PASS third person relative to the fixed-shoulder reference on the same path. 10.70 cm additional rear travel walking and 33.53 cm sprinting. At sample 505 after braking, 14.10 cm separation remained. Shoulder follow reached 5.75 cm on the gradual turn. The three unblocked six-frame predictions at 644, 650 and 656 were within 0.001 cm. The reference still includes 088 pivot damping and collision.
- Visual review of both 600-frame, 1014×550 runs at fixed 60 Hz. First-person hand and leg swing remained visible on the downward look. A pine bough briefly obscures the avatar in the final overhead turn at approximately 9.4 seconds. No change to world collision, foliage materials, lighting or culling. This visibility gap needs a joint investigation with Core. No claim of a foliage fix.
- The first capture at 100% held its lower pitch limit for frames 478–481. f488531b701f77453cc6e47b1fc938a48410bb3a eases into both pitch limits. PASS repeat MSVC and Editor build FG-FeelEase-UBT.txt SHA256 99a82fd86b29a51e4e03f50a982817590cac4ebc55e5e75ad14e9e934a762700. Module SHA256 a6959f9daa92ae1f752784b37ceb03acc7298ae507ad4ee61400f255e32f0f00.
- PASS FG-FullFilm2 and FeelReport.py after easing. Only pitch changed across eight samples (476–483). The peak now occurs once, 2.337° on sample 479. No other logged column changed. Reproduce with the six local logs as positional arguments in this order.

```text
python -B Tools/FreeGaze/FeelReport.py Local/FG-Landing1.log Local/FG-Still3.log Local/FG-Default1.log Local/FG-FullFilm2.log Local/FG-Rigid1.log Local/FG-TrailFilm1.log
```

Use -FreeGaze -GazeProbe -GazeSteps -WaymarkTest -Deterministic -benchmark -fps=60 with the offscreen editor and Steps.py. Add -GazeStill, no extra switch, -GazeFull -GazeFilm, -GazeRigid or -GazeTrail -GazeFilm respectively for the five trial runs. The only post-capture runtime change was pitch easing above +1° and below −2°. The earlier default, steady and third-person runs never reached those limits.

| Sample statistic | 088 default | New default | All three at 100% |
|---|---:|---:|---:|
| Idle vertical range in cm | 0.29 | 0.72 | 1.97 |
| Walking vertical range in cm | 1.52 | 2.81 | 4.60 |
| Walking lateral range in cm | 2.17 | 3.83 | 5.92 |
| Sprint vertical range in cm | 1.21 | 2.85 | 4.64 |
| Lowest landing offset from steady in cm | −3.76 | −6.15 | −9.61 |
| Landing pitch down in degrees | 0 | 1.53 | 2.34 |

The landing offset combines gait, compression and a reduction in the height lag from falling. The separate nine-second side-by-side uses 540 matching frames starting at sample 120 of a deferred 088 recording. All displayed samples match FG-Landing1 except absolute world time. The deferred recording is not counted as a completed trial.

PASS Orbit.py FG-Turn1. Both 175° entries aligned at frame 37 (617 ms), with 43° still to turn at 400 ms. At both early samples the lens was pending. Ready at the later samples, aligned at 36°. Both six-frame previews matched at logged precision. New input during centering and the diagonal reversal passed. This is a local test instrument.

PASS Comfort.py FG-FeelComfort through frame 913. A 76° first-person lens held its requested value. Reduced Motion kept relative position constant to five decimals in 81 samples including 66 airborne. The 110° trial with 4° optional sprint response peaked at 113.713° and settled at 110.001°. The test instrument reached 42° from sprint. This does not measure input-to-display latency.

Both scoped reviewers returned before and after the native trial. Inspection zoom, sprint flicks, the shoulder preview and the separation of control and rendered pitch were addressed. The sprint flick check is still an offline motion test. The steep-turn foliage overlap begins while the rigid and trial cameras are less than 0.3 cm apart at sample 682. That comparison alone cannot establish which leaves would cover the avatar in a reference render.

## Checks on the final player code

PASS FG-Optics8, all 35 native override probes and restoration through frame 432. PASS FG-Menu2, private finder, draft and default restoration through frame 190. This run did not involve a packaged settings restart.

PASS FG-Pair, two players in one editor on the local machine. The host held 36° while the peer kept 71°. After lowering, the host restored 82° and the peer was in 90° third person. At frame 200 both shoulders were correct at +22 and −22 cm, and the editor session settings restored. This is not an internet co-op test.

PASS FG-Inspect4 with f27ab7a66c5151305b1f6478262a1df8fc709a3b. Append Local/FG-Inspect4.log as the seventh argument to FeelReport.py. The same touchdown at 45.001° inspection produced −0.584° pitch. The angular scaling error stayed below 0.00001° and movement matched exactly over 720 frames. FG-Inspect1 failed when removing forced W also flushed RMB. FG-Inspect2 and 3 held inspection but shifted braking or subsequent travel. Releasing both at frame 484 preserved the full touchdown and original route. No change to shipping input handling.

FAIL FG-Loop1, separate -game processes on loopback with NullRHI. Both logged six views and restoration, but the server closed ahead of the peer, the peer logged connection errors, and the wrapper waited to its deadline. The verifier correctly rejected the run. Test-only 33be742376d0f86e5dd49dc378b22e75a5d911eb refreshes both process states every check and keeps the host alive until the peer exits successfully. The verifier continues to reject network errors. PASS 34 offline Python tests including shutdown order.

PASS Motion.cpp at d99b40b5f1717785cf6b9fa1894da159cff65335. Each control was exercised at 0, 25, 50, 75 and 100% with the other two off, at 30/60/90/120/165 Hz. Each response increased strictly. The effort envelope persisted through the stop and returned to within 0.005 of rest after 16 simulated seconds.

PASS on [the subsequent integration retest](091.md). The original attempts FG-LoopClose and FG-LoopDrain both returned 75 before compilation. The rebuilt harness completed both processes in FG-NewPair under the shared lease. No change to the player runtime after f488531.

## Limits and rollback

NOT RUN on this revision are the packaged launch and shutter, matched CPU/GPU costs, full weather and water matrix, hardware latency and human comfort acceptance. Fixed-step recording timing cannot establish frame rate. No physical body pose or animation work, full-field photographic interaction change, or fix to vegetation visibility is claimed.

Core should exercise V during a wide orbit, inspection and the real Field Camera on the combined head before publication. Retain the existing settings, capture and latency paths. Omit or revert this camera change to restore 088 motion. Use -StockCamera for full camera rollback. The new settings ranges use existing v7 values and require no profile migration.
