# Free Gaze • Stride and balance

## WHAT YOU WILL NOTICE IN THE GAME

Core published these controls in Windows Development 095 from [#65](https://github.com/Kgray44/The-Unwritten-Lands/pull/65). The new page identifies a game with these changes. A game with only Walking motion, Breathing and Landing motion still has the earlier camera.

1. Start **Play** at Windward on a new solo walk without loading a saved position. Use **V** to enter first person. Look toward the horizon, press **W**, then glance down at the fitted boots and back up. Each foot taking weight should move the view forward slightly. The horizon should settle as you inspect your feet.
2. Hold **Left Shift** while walking. Jump with **Space** on the descent, land, release the movement keys together and then sidestep with **D**. Look for the forward catch and settling of the knees on braking. Listen for the footfalls and watch where the camera transfers weight. Stand still after the sprint to see the breathing ease.
3. Press **V** again. Repeat the sprint and stop. The shoulder view should open and settle without bouncing through its resting distance. Hold **Left Alt** and move the mouse to look to the side. **W** keeps its original heading during the look. Release Alt and turn normally. Walk beside a rock or trunk and watch the camera pull in and recover. Fir needles can still cover the character at steep angles.
4. **C** equips the Field Camera. Tap the **right mouse button** to raise it, press **F** for autofocus, then click the **left mouse button** once. Wait for the saved photograph. Tap the **right mouse button** and press **C** again to return to travel. Use the bindings in **Settings → Keybinds** if you have remapped them.

### Tune the feel

Use **F10 → Settings → Camera → First person**. Select **Stride and balance** for the last four controls below. Select **Apply** to keep changes. A reset stays in the draft until applied. These are suggested combinations of actual controls. They do not add a preset selector.

| Control | Default | Stronger weight transfer | Steadier horizon |
| --- | ---: | ---: | ---: |
| Field of view | Match third person (90° on a fresh profile) | 90° | 90° |
| Walking motion | 75% | 100% | 25% |
| Breathing | 50% | 75% | 25% |
| Landing motion | 75% | 100% | 25% |
| Running motion | 75% | 100% | 25% |
| Side sway | 75% | 75% | 0% |
| Acceleration and braking | 75% | 100% | 25% |
| Head pitch | 100% | 100% | 0% |

Running blends with walking as speed changes from 430 to 760 cm/s. Shift controls sprinting. There is no new speed key. Head pitch scales automatic nods. Looking around still works at 0%. To remove both cyclic sway and lateral inertia set Side sway and Acceleration and braking to 0%. Breathing and landing have separate controls. Reduced motion takes priority. Required collision, posture and terrain correction remain.

For third person use **Camera → Camera movement**. Start at +22 cm shoulder, 400 ms transition, 38 cm pivot and +0° sprint field of view. Try **Camera response → Horizontal follow → Soft** for more positional separation. Change Shoulder to −22 cm to try the other side. The change uses the same collision path as normal travel.

## Implementation and custody

Base 3bee5cec279109eb5943fbe39254c03a4e7525ab (093). Draft code 16cc823cfbb161f29eb1dd5ffc586fe5f6b0e5a8. A three-way integration check with 2595697708aacde52b9610dcd184e2a9cda1009d (094) produced tree 7f67fd97c29c7b744d58a77e53000156b964c792 without conflicts. This is a source compatibility check. The following section records the subsequent Core integration.

- Camera owns Source/UnwrittenLands/Camera, Tests/FreeGaze, Tools/FreeGaze and this return. 3f5a648 adds pressure from the evaluated foot-height difference, pelvis lift, ground grade along travel, seat amount, wet contact, asymmetric recovery breathing, braking and a critically damped follow response. 7c6beb9a projects the push-off onto the forward viewing direction and tests the sideways stop. No new trace, asset reference, streaming request, replicated state, input mapping, character motion or skeletal evaluation.
- Wayfinder approved the separate UI adapters. 7f6cf60 covers WayfinderPreferences and WayfinderTests. b256bed covers WayfinderMenu, WayfinderOptions and the routed review. 16cc823c checks return focus and resets after capturing the open submenu. The new v8 file retains the 13 earlier camera fields and adds running, sway, acceleration and pitch. Reading v6/v7 copies walking to the first three new strengths including an explicit zero. Earlier files are retained. A malformed newest file cannot trigger a silent downgrade.
- Use Stock Camera.cmd for the existing stock comparison. To restore the earlier Free Gaze response Core can reverse this camera and adapter group together after preserving later menu changes. Retain both private profile versions. Only the new reader consumes v8.
- The experimental fir material in #63 is excluded. Windward's supplied environment has fir, spruce and marram. No broadleaf tree was located in the tracked environment meshes. A fir trial cannot qualify a different canopy. The unresolved woody tips and grass, multilayer, changing light, photographic and rendered multiplayer cases remain release gates for the foliage work alone.

## Validation

PASS portable MSVC motion tests at 24, 30, 60, 90, 120 and 165 Hz and 37 offline checks. The tests exercise independent channels, landing, wet movement, acceleration, release from free look, braking and reset. A separate local replay used the previously recorded solo gait and velocity with grade forced to zero. Its default side displacement averaged 0.891 cm at samples 566–600 and reached zero with sway and acceleration disabled. The pure model's sprint follow gap went from 78.42 to 53.86, 31.18 and 1.49 cm at 0, 6, 12 and 50 frames after release. These calculations exclude the world sweeps, final camera and rendering.

## Native and gameplay evidence

The primary source now includes the camera. Core combined #65 with the Field Camera changes at c6f4c4df7b68d8c1a415266569125b16e80c8e5c. The camera directory tree is fbb601f97e181c72278fdc6504ec5f81e7a4b08d in both builds. The combined editor route entry is 797e69b8252db791597f0df0d444d7b3f321b9db. Main 1d2b61d8556e839f1aaf5d87060765c15078163f adds only the status entry. Core controls the 095 release.

PASS native Win64 Development Editor UE 5.9.0 on the isolated branch and Core's combined build. FG-HumanBuildC UBT SHA256 e1c2cbaa803e5c2673d1909efba7a08a4480654e4f16ba97545e71475badbcc4. Module bfe17d0578b820ff4ae8d69429c84755a98d906f6ce8867b31e966b2b4cebdc3. Non-camera warnings included the Fab plugin dependency and Meadow.cpp C4701. The earlier BuildA/B requests were deferred by admission. The shared UnrealLease checks reserves on entry and during execution and releases for play. A reserve check does not enforce a system-wide quota.

PASS Core 095-Spin and 095-PhotoWalk at 797e69b8. The latter uses Content/Python/DiscoveryRoute.py with Tests/FreeGaze/WindwardWalk.py. There were no equipment test keys, teleports or camera option overrides. A 71.05° independent look left facing unchanged and returned to within 0.016°. V entered first person, W advanced, V returned. After C and RMB the Field Camera view measured 39.598°. Focus, one verified 2048 × 1280 print, lowering and stowing returned the view to 90°. The same explorer walked away. The individual print took 543.8 ms through verification, a screenshot workload. The test finished at sample 767. Log SHA256 96590990164dd89eee905a311ea5deb1ed6187ce5e7064e8a3103792e03367b9.

### Integrated recording

PASS the first seven markers of the 095 editor recording. The view turned independently, returned, changed perspective both ways, walked and equipped the Field Camera. These markers matched the rehearsal. FAIL at sample 452. The finder started closing before it reached a usable view. No shutter request was reached. The game exited normally after the Python assertion. The first 452 continuous frames are preserved in Windward095.mp4, SHA256 08aac68c9f5eafa48d454f00eaa7b0d13b4d26c980f8553294bcffcabab663c9. This clip includes the failed raise. FG-Windward095.log SHA256 d41376390b48981ca8b0038b78b7f040a21b54aeb9a0d5662f8ee026a32ab945. Integrated module SHA256 814dabe0c9bb558514f5e88f45373059362c5094a8fe8e50b63d321928fb5b73.

The fixed 60 Hz clock advanced about 7.53 game seconds in 37.69 seconds of wall time. At that average rate 24 ticks cost 2.00 seconds, longer than the 1.5 second acquisition deadline in FieldView.cpp. Timing is a hypothesis. The first film did not have release diagnostics. The full-rate unfilmed input script passed on the same game source.

The separate diagnostic adds -GazeFilm -GazeFilm20 -FieldLatency to the 60 Hz route. Leave the game clocks and safety checks unchanged. Record one image per three simulation ticks, with 164 before the shutter break and 72 after. The shutter keeps its own file. Tools/FreeGaze/PhotoWalkReport.py takes the dry log, sampled log and screenshot directory. It checks all 13 markers, the sequence around the shutter, equipment state, file headers, order and dimensions. The report requires the complete route before accepting a recording. Use a new profile and external log for each attempt. An offline rejection test and 38 other checks passed.

### Matched camera replay

PASS Windward solo PIE at fixed 60 Hz on digest 84a44bd3. The 10-second first-person clip compares the recorded earlier implementation f488531b701f77453cc6e47b1fc938a48410bb3a and 16cc823c, both at the maximum available strengths. The earlier branch has the same player camera code as 093 through 094. Only the loopback test source differs. World rendering and performance work continued between revisions. This is a matched motion comparison, not a pixel-identical render or a capture of packaged 093.

Run Tests/FreeGaze/Steps.py offscreen with -unattended -RenderOffscreen -WaymarkTest -FreeGaze -GazeProbe -GazeSteps -Deterministic -benchmark -fps=60 -GazeFull -GazeFilm. Repeat with -GazeTrail in place of -GazeFull for third person. Use a separate request without -GazeFull or -GazeFilm and with -GazeNoSway to isolate acceleration, sway and pitch at zero. Each check uses a separate standard lease with up to 12 GiB C and 2 MiB D. Fixed-step and photographed runs are excluded from frame-rate claims.

Both eye runs contain 720 samples and 600 consecutive frames at 1014 × 550. Their control rotations, FOV, travel, body orientation, pelvis, feet and touchdown matched to 0.001 or better. Baseline FG-FullFilm2 images 4525–5124, candidate FG-HumanFull images 7683–8282. Reproduce with `python -B Tools/FreeGaze/ObservationReport.py full Local/FG-FullFilm2.log Local/FG-HumanFull.log`. The local silent comparison FirstPerson.mp4 decoded all 600 frames. SHA256 67fb9d634a178c73fc2b311c10f7ca1af349d98440788f2e7e09eac33baf2370.

| Windward event | Earlier | Stride and balance |
| --- | ---: | ---: |
| Walk pitch excursion, 181–220 | 0.782° | 0.906° |
| Walk side excursion, 202–334 | 5.918 cm | 5.918 cm |
| Sprint fore-aft excursion, 368–397 | 0.856 cm | 1.105 cm |
| First grounded sample after jumping | 472 | 472 |
| Deepest touchdown nod, 472–485 | −2.337° | −2.343° |
| Strongest braking nod, 484–510 | −1.759° | −1.964° |
| Side offset median, 566–600 | −0.030 cm | +1.418 cm |
| Maximum added yaw, roll or nod during full downward inspection | 0° | 0° |

Look at 2.5 s for the hand and boot swing, 5.87 s for contact, 6.1 s for the brake and 7–8 s for the sideways weight transfer. The steady sprint and maximum landing look similar. Holding a constant view on foot remains deliberate. A separate follow-up is testing a sustained change in running posture.

### Third-person replay

PASS FG-HumanTrail, 720 matched frames, 600 image pairs, fixed 60 Hz. Previous recording 42872080acb16642c4fea9d283977c3439bfe9e9 predates an easing change for first-person pitch only. First-person weight is zero throughout these third-person runs. Original frames 3925–4524 and 8283–8882. Verify with `python -B Tools/FreeGaze/ObservationReport.py trail Local/FG-TrailFilm1.log Local/FG-HumanTrail.log`. Local Shoulder.mp4 decoded all 600 frames. SHA256 9d5a35ab33e2ef7ea5c5ba7ace9a362f75c3271d45b0f5dc916346abe281e3f5.

| Third-person result | Earlier | 095 camera |
| --- | ---: | ---: |
| Median radius in sprint | 401.71 cm | 411.27 cm |
| Sprint offset on release | 68.48 cm | 78.18 cm |
| Sprint offset 100 ms later | 47.21 cm | 53.64 cm |
| Sprint offset 200 ms later | 26.55 cm | 31.01 cm |
| Sprint offset after 50 frames | 1.56 cm | 1.48 cm |
| Lateral offset on release | 19.55 cm | 19.55 cm |
| Lateral offset 100 ms later | 8.95 cm | 7.59 cm |
| Lateral offset 200 ms later | 1.05 cm | 0.29 cm |
| Largest 100 ms prediction error across three turn checks | 0.00060 cm | 0.00013 cm |

Neither release overshot its resting axis on this route. The difference is clearest at the end of the sprint and on the sideways stop. The prediction samples check the path of the turning shoulder. They do not measure streaming, perceived latency or overall frame time.

### Playable status

PASS Core's published 095 receipt, verification, installed Windows Development slot and normal launcher pointer at 1d2b61d8556e839f1aaf5d87060765c15078163f. Its 095-Smoke.log records the same world, gaze active and field ready, without opt-in flags. The menu and movement tests are distinguished from that launch smoke. The ordinary route uses Play.cmd with a default local profile. Use the current in-game bindings if changed.

For performance context, two existing Optimization PlayLoop01 runs on 093 and 094 each had 1,100 rows. With the final full CSV header and first/last five rows removed, every remaining row showed one camera resolve and one sweep. Mean GazeResolve was 0.0641 and 0.0564 ms respectively (p95 0.0921 and 0.0812 ms). Mean GazeSweep was 0.0397 and 0.0343 ms, already included. Both are earlier-camera runs. No speed or equivalence claim for 095 follows from them.

### Reproducible foreground failure

FAIL the 094 creek crossing in third person. On the ordinary arrival view, hold S+A together for 2 seconds, release S and continue A for 2.625 seconds. The packaged 24 Hz walk uses frames 5, 53 and 116. Near X −584 and Y −1309 cm from the start, a low bough covers most of the upper body. Reference 094-WalkA ScreenShot00046.png, with identical floor samples in 093-WalkA. Keep the crossing, the trunk beside the avatar and the wind-driven branch movement visible when evaluating any material change. Preserve the 96 original screenshots. A second test stops under the tree, turns through both edges of the occlusion and returns.

For a solo editor comparison, use Tests/FreeGaze/Bank.py at -GazeBank -GazeTrail -FreeGaze -FieldCamera -GazeFilm -WaymarkTest -unattended -RenderOffscreen -Deterministic -benchmark -fps=24. First keep original Windward materials. Then on a separately qualified trial containing #63 add -GazeFirTest -GazeReadFir, then additionally -GazeSightline. Repeat each with -GazeBankHold for the stationary reversal. Use Tools/FreeGaze/BankReport.py with the three logs in that order and --hold for the extra leg. The tool rejects changed actor or camera paths, missing material checks and overlapping captures. A visual review remains necessary.

NOT RUN Bank.py on the new candidate or a cooked sightline material. Only the existing packaged failure, the separate earlier fir trial and the BankReport rejection checks are available. The tracked SM_FirNanite, M_NeedleSprays and MI_NaniteNeedles inputs are unchanged between afad69c and 1d2b61d8. No foliage or character asset is edited by this return.

### Windows capture harness

Tools/FreeGaze/WindwardFilm.ps1 is a private reproducibility tool for the current published Windows slot. Call it only through the primary shared lease with its exact -Slot, -Sha and a new alphanumeric -Run. Use -Shoulder for the third-person leg, -Stride to verify the four live values in 095 or later. No feature flags or existing player profile. Reserve up to 6 GiB C and 4 GiB D per run. At fixed 30 Hz the native movie output and delayed inputs show V, walking, sprinting, jumping, stopping and lateral travel. The third-person leg ends with a free look. Unedited frames and private logs stay outside source control. Script syntax, all four command lengths and the camera parser against 13 actual earlier packaged samples passed offline. The harness requires its own real run before any new packaged film claim.
