# Physical Presence • E01

[Human Presence](HumanPresence.md) tracks the Windward gestures, seated support, idle gaze and moving boot placement returns.

[Free cape](FreeCape.md) covers the shoulder attachment, turned-up folds and matched wind and release runs.

See [Ground sitting](Rest.md) for the seated pose, local camera and separate co-op requests. See [Rain and cloth](Rain.md) for garment contact, cape motion, wet hair and the regular camera test. See [Island hair](IslandHair.md) for the regular camera route, first-person motion and fine locks. See [Hair gravity](HairGravity.md) for motion through the crown, fringe and underlayer. See [Footing](Footing.md) for the interactive portraits, standing boot measurements, eye movement and remaining editor tests. See [Tread](Tread.md) for the first Wren play session, hair finish, rear sleeve fit and boots in the surf. See [Wren](Wren.md) for the new hair fit, motion response, test routes and dependencies. See [Smile](Smile.md) for the eyelid comparison, cloak fittings and voluntary requests. See [Clasp and Sable](Clasp.md) for the voluntary handshake, standing boots and hair reflection trial. See [Ash and Welt](Ash.md) for the feathered cut and per-boot water marks, [Elm](Elm.md) for the temple lighting comparison, [Iris](Iris.md) for pupil response and close focus, [Rowan](Rowan.md) for the in-game haircut comparison and [Alder](Alder.md) for cloak recovery, boots and camera controls. [Linden](Linden.md) covers the updated hair and the in-game close-ups. [Ridge](Ridge.md) covers the local tunic refit, combined appearance command and follow-up tests. [Willow](Willow.md) covers the skin, eyes, hair, high five and sprint work. [Hazel](Hazel.md) and [Briar](Briar.md) cover the earlier portrait, sleeve, hair and view changes.

See the [local listener correction and paired launch instructions](WindwardFace.md#local-network-scope) before repeating the older tests.

Embodiment, December 16 • UE 5.9.0 CL 61469031 • Win64 Development Editor • L_Windward

Implementation base 39db314e12019185cb7d0e22db15450b918ea1b3 (Windward 026 plus design PR #1). Native build 9cd6c4803c714f125ecbfd4b5386a03aacb5f487, test script 99fedff92a5d6c89806fd5312c9cbc640287ea05. Draft [#2](https://github.com/Kgray44/The-Unwritten-Lands/pull/2). All source, tests and fixtures are in Source/UnwrittenLands/Character. No shared edits, asset writes, additional plugins, maps, packages or third-party files. The licensed local engine, Third Person BP, High Characters and Input packs remain dependencies. Preserve the upstream LFS assets and run the normal project setup on a fresh install.

## Try it

Build UnwrittenLandsEditor using the README. The editor-only switch `-Embodiment` installs UExplorerPresence once per BP_ThirdPersonCharacter in a game world. Omit the switch to retain the template. Use PIE on Windward with WASD, mouse, Shift, Space, V and right mouse inspection. No replacement character or mapping. Only use the opt-in trial with matching settings in every world. The course switch is independent, never required to play.

In a dedicated unattended editor, add `-RenderOffscreen -unattended -NoSound -NoLiveCoding -WaymarkTest -ExplorerCourse` and run `py <absolute-path-to-Source/UnwrittenLands/Character/Tests/EmbodimentCourse.py>` via ExecCmds. Use standalone PIE. The test script ends its editor session. It places the pawn above a disposable platform away from admission traces, tests camera obstruction and release, accelerates and stops with W and Shift, turns with D, jumps twice during V switches, climbs four 18 cm steps, descends a 72 cm drop over 3 m and meets a wall. Stock and trial share the fixture. The wall excludes 35 cm of capsule radius. Neither the course nor the test teleport is part of ordinary play.

## Results

- PASS native editor build. PASS tuned course in E01-tuned-c.log. Initial E01-stock-a.log FAIL on an erroneous test assumption at takeoff. The High template enables separate braking with zero drag. The corrected probe checks that aerial acceleration is 1500 cm/s² with zero separate drag and checks restored ground acceleration on both landings.
- Measured capsule radius 35 cm and half-height 90 cm. Mesh Z −89 cm and yaw 270°. ABP_Unarmed_C, orientation to movement, jump 500 cm/s, air control .35, step height 45 cm, analog minimum 20 cm/s. Camera probe 12 cm. No changes to those values.
- Trial max acceleration 1500 → 2850 cm/s², braking deceleration 2000 → 2400 cm/s², separate drag 0 → 7, steering friction 8 → 9, yaw rate 500 → 640°/s. Editable FExplorerResponse defaults. The movement-mode delegate restores the previous response off ground and at teardown. Walk and sprint caps remain 430 and 760 cm/s. Horizon retains predicted sprint, server RPCs, admission and camera handling.
- Times use game seconds since scripted input, sampled at Slate callbacks. The first moving sample is not a physical input-latency measurement. Toe travel below 9 cm is a short screening metric. A low toe may still be swinging. Do not infer a planted foot solely from this sample.
- PASS standalone MSVC C++17 dynamics test with EXPLORER_TEST_MAIN. 60 constant exposure comparisons at 15–240 Hz, worst absolute error 2.11e-15, dry and wet limits, invalid intervals, cadence limits and synthetic contacts at four rates. These checks cover math only.

### E01-stock-f.log and E01-tuned-c.log • PASS standalone PIE

| Observed, one run each | Stock | Trial |
|---|---:|---:|
| First moving walk sample | 34 ms | 33 ms |
| Time to walk cap | 317 ms | 183 ms |
| Walk release to stop | 233 ms / 49.83 cm | 133 ms / 24.08 cm |
| Time to sprint cap | 533 ms | 283 ms |
| Sprint release to stop | 383 ms / 138.11 cm | 167 ms / 42.17 cm |
| Stationary start to 90° facing | 200 ms | 167 ms |
| Jump rise twice | 127.53 cm | 127.53 cm |
| Eye gap against wall / clear / first person | 128 / 325 / 73 cm | 128 / 325 / 73 cm |
| Low toe median during sprint | 243 cm/s, 11 samples | 216 cm/s, 10 samples |

Both stopped at X 3845 cm, grounded within 2.15 cm on the flat. The shorter stop may feel abrupt. Verify with physical input. Low toe movement remains visible as a measurement concern, and the small sample and differing stride phases preclude an animation improvement claim. No animation or camera code was changed in this slice.

### Ordinary Windward • PASS

Two solo Balanced runs with the same viewport settings, `PIE.py -HorizonTest -ShoreWalk -BalancedRoute -InspectTest -FrameAudit -csvGpuStats -csvCategories=GPUMem`, sound off and no screenshots. One run per condition, trial first. Default authored island, midday, dry. Same release threshold 3 m inland. Stopped at X 6678.6 cm stock and 6582.3 cm trial, grounded. Both went from third person to first, narrowed the lens from 90° to 45° and restored 90°.

| FrameAudit, trim 5 at each end | E01-stockshore / 212544 | E01-shore / 212455 |
|---|---:|---:|
| Measured frames | 522 | 515 |
| Mean Hz / 1% low | 59.98 / 58.72 | 60.00 / 59.79 |
| Median / p95 / p99 frame ms | 16.667 / 16.676 / 16.830 | 16.667 / 16.672 / 16.687 |
| Over 33.3 / 50 ms | 0 / 0 | 0 / 0 |
| Median game / render / GPU ms | 7.82 / 6.03 / 6.01 | 7.09 / 5.34 / 5.65 |
| Peak physical / local GPU MiB | 3923 / 2542 | 3960 / 2539 |

These are short capped editor runs. The trajectory changed with acceleration and braking. Power, internal resolution, individual animation cost and thermals were not controlled. No speedup claim. Local evidence uses logs in Local, CSV names Profile(20261216_HHMMSS) in Saved/Profiling/CSV and the matching window-embodiment receipts under Evidence. Raw captures stay local.

### Shoreline and pair • PASS

- E01-wade.log with `Wade.py -WadeTest -RockProbe -Embodiment -WaymarkTest`. Four rock probes against two heights passed. Feet entered water at X 6873 cm, peak X 7117, automatic dry return to X 6688, grounded with feet 38 cm above mean sea level.
- E01-pair.log with `Companion.py -CompanionTest '-MULTIHOME=127.0.0.1' -ExpectBalanced -SwellTest -Embodiment`. Two PIE worlds in one editor. Terrain admission matched. Client sprint 1474.9 cm on server. Settled discrepancy 0.0 cm at log precision. Host third-person gap 325.1 cm, peer first-person 72.5 cm. All five quality groups restored. No claim about correction frequency, network impairment or physical human play.
- NOT RUN for packaged trial, cross-process clients, LAN, internet, human play or acceptance. The tests used offscreen rendering and synthetic input. Existing first person hides the owner mesh. Camera comfort, remapping, crouch and analog hardware remain open. The trial added no step audio. Core retains its original distance-based footsteps.

## Integration and rollback

Core can attach the component to a game-owned Blueprint child of the template pawn or call `UExplorerPresence::Install(Walker)` once on each copy when it begins play. Include `Character/ExplorerPresence.h`. For the latter, use the pawn begin-play delegate in the existing world scope with the same world and class filters as UEmbodimentTrial. A server-only call in Admit misses clients. Keep native controller caps, movement prediction and fallback pawn available. Test independent air control, movement corrections, both cameras, shoreline recovery and save travel on the combined revision before opting in permanently. Core owns activation, paired review, shared settings and packages. Remove the component from the child or the installer call and omit the trial switches to revert. No saved-world changes.
