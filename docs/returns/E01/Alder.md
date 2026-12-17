# Alder · Foot contact and cloak recovery

Work on the independent character branch after [Linden](Linden.md) at 71361601bbc3e2856a1e6d542e7cc6ed9c63342d. Base Core 034 at 33f2cfb37a1935202a13b0688bb2b5bab5ca6d25. Use the opt-in editor game with the Linden flags and [Ridge](Ridge.md) tunic. No new required assets, licenses, plugins, map or input changes. The local fitted clothing remains private.

## Boots

* f5a0d70 changes ExplorerMotion.cpp, ExplorerGear.h/.cpp and ExplorerDynamics.h. The existing contact trace now requests the physical material when the character has gear. Before OnFootPlant, gear records LastFooting with the side, physical surface index, server time, ground wetness, creek flag and water height above the actual support. Physical surface 0 is the project default. No inferred terrain labels. An absent environment sample leaves bHasEnvironment false. Core water below a bridge or rock contributes zero. Only validated walkable contacts sample the island. No extra per-frame trace or independent weather clock.
* At the next exposure update the strongest brief touch sets a minimum on shared boot moisture, rising linearly to .18 at 6 cm depth. No additive impulse. A longer immersion already handled by body exposure takes precedence when wetter. Both boots currently share one shader parameter. A single foot entering water can darken both. Gaps over .25 s, clock reversal, invalid exposure and world changes discard the pending touch. The regular wetness model continues drying the boots.
* f57e509 adds a paired test. Run Tests/EmbodimentCrossing.py with the play flags plus `-CreekReview -benchmark -fps=60`, without FaceControls. Use `-NoPlantPickup` in the control only. Optional `-BankStart=525` sets the approach in cm, identical on both runs. The script finds the closest qualifying segment of the current creek, starts on the dry bank, walks across using W and comes to a stop on the other bank. It compares each contact to WaterAt at the recorded server time and checks live boot material wetness. Then run Tests/EmbodimentPickup.py with control and candidate logs, in order. Require matching poses along the path, contact times, surfaces, depths and body contact. Require a wet sole before body immersion and the expected wetness on the next update. The control must remain dry at that instant. Peak wetness alone is insufficient.
* PASS MSVC standalone Tests/ExplorerDynamicsTest.cpp with EXPLORER_TEST_MAIN. Wet and dry support, negative elevation, elevated support, expiry, invalid input and strongest single contact. Existing 60 wetness trials, four contact rates, balance and hair checks also passed. PASS host comparison with a synthetic valid pair and rejection of disabled pickup, a depth mismatch and early body immersion. The control keeps the same queries. It cannot measure their cost.

### Core sound integration

CoastSound.cpp on this base plays the local footsteps using distance and samples water at the pawn. Preserve it until Core adopts the following integration. Use OnFootPlant for the visible owner and read Gear.LastFooting synchronously with the event. Choose an existing tread or a configured surface-specific clip. Use Splash only with positive WaterDepthCm. Suppress the distance cue for that step, keep the existing cinematic, local owner and audio guards and retain the distance path when evaluated contacts are unavailable. Unbind on possession change. Check that walking across the creek plays one onset per contact and that turning away in first person never doubles an onset. There is no second audio player or shared controller change on this branch. Audio integration is NOT RUN.

## Cloak

fe3b967 in ExplorerDrape.h and ExplorerWardrobe.cpp changes the first 90 Hz physics step after initialization, a long frame, warp or large turn. The first collision solve pushes the cloth out of the body. Using that adjustment as velocity flung the hem backward. The solver now starts the next step with its previous positions set to the collision-corrected positions. No added solve, no change to ordinary step velocities, pinned positions or moisture.

* In a standalone dry, still-air trial with hips 9 cm back and one arm raised, peak initial speed from fitting reached 1,744 cm/s. Over the first 55 steps the center hem reached 93.6 cm behind the neck and 68.7 cm below it. With the change the initial speed was zero, with maxima of 31.0 cm behind and a highest point 115.0 cm below the neck. These are numerical fixture results.
* PASS MSVC standalone Tests/ExplorerDrapeTest.cpp with EXPLORER_TEST_MAIN. Twelve starts across two hip positions, three wind settings and dry or wet cloth. All 441 points retained moisture and started with zero velocity after fitting. The hem continued moving. Existing tests also passed for 21 pins, 25,620 sleeve contacts, 122 opposite-side checks, settling and response to water and wind.
* On the [Ridge cooperative route](Ridge.md#cooperative-route) substitute `-ExplorerLinden` for `-ExplorerWillow` and add `-CheckRestingCloak`. Tests/EmbodimentExpression.py checks the two host hems at approach, contact and release. At 5b92539 editor-only diagnostics also record the highest center and corner positions for 54 steps after each restart, or fewer if interrupted. The capture route can trigger long frames. Use separate no-shot trials for performance.

## Detail framing

5e12a84 and ce79669 extend the editor-only solo control in ExplorerPresence.h/.cpp and Tests/ExplorerPreview.cpp. Use `Wanderer detail` while stationary in third person, hold right mouse to inspect and use `Wanderer portrait` to see the whole head. The detail framing requests a 69 cm arm, a 58 cm socket height and a 183° yaw offset from the actor. Portrait uses 99 cm, 57 cm and 166°. The inspection lens and collision remain active. Switch back and forth without replacing the original return view. Use `Wanderer follow` or start walking to leave. It still yields to a perspective switch or a replacement camera. The updated Tests/EmbodimentWardrobe.py checks an external arm and aim change, ignores requests in first person, checks the actual horizontal camera distance at each close-up and returns to follow.

### In-game iris visibility

PASS host Tests/EmbodimentIris.py at 11ae38c on the actual 1014 × 550 Linden-face frames. It rejected the blink in 02280 and detected two visible pupils and the intended shade in all seven replacement frames. The test locates dark centers surrounded by lighter iris patches in the known inspection framing and samples displayed RGB on either side. It checks the hazel and green ordering of channels, not a match to the unlit tint. Small changes of pose and lighting are expected.

## Editor evidence

PASS Alder-build at 84ff5e877341a530bc4db95928d3a82202fb6b35. Win64 Development Editor on December 17, with [Rowan](Rowan.md) selectable. See that return for the module and asset hashes. No changes to the shipping path.

### Play status

PASS [two camera sessions](Rowan.md#play-status) at c19a683 on the 84ff5e8 editor module. 69 cm horizontal distance on all seven detail frames in both sessions. Live inspection zoom, 99 cm portrait to 69 cm detail and back, external arm ownership, the first-person guard, smile, camera return and clothing changes passed. Keep the older solo trial and Core's packages intact.

PASS [Iris-paired](Iris.md#paired-gaze-and-hands) low-detail tunic and cloak checks on the c19a683 module. All four sleeves selected LOD 1. At hand contact the two host hems were 110.25 and 114.44 cm below the neck. Peer values were 110.61 and 113.90 cm. All four centers stayed at least 109 cm below the neck at the approach, contact and release samples. The 54-step turn trace recorded 97.44 cm below for its highest sampled corner. No frame-rate or collision-free claim from these discrete readings.

PASS Alder-boot at 63314eb on the c19a683 module. 525 cm start, 60 Hz fixed-step PIE. Seven plants, three in the creek, dry contacts on both banks and a stop 495.04 cm past the center. The right sole hit 6.440 cm of water at 0.9667 s while the body sample was dry. Boot wetness rose from zero to .1800 at .9833 s, still with a dry body sample. At 1.0833 s the body reported water. Peak .8079. The hair stayed below .05. All seven physical material indices read 0. No surface-specific sound demonstrated.

PASS Alder-bank at 329d199 on the newer ff569f7 editor module. Matched the original Alder-boot contacts, first step depth, timings and earlier dry body phase with Tests/EmbodimentPickup.py. At .9833 s the disabled control was dry versus .1800 on the candidate. These two original runs span different module builds. The [new paired test](Ash.md) repeats the comparison with both runs on the same module and verifies the per-side material values separately.

NOT RUN the separate close-sleeve pose on this build.

## Rollback

Disable bWetBootsOnPlant to keep the contact information and original immersion response. To remove the new contact sampling entirely, revert f57e509 and f5a0d70 together in reverse order. Revert 5b92539 and fe3b967 together to restore the earlier cloak behavior. Keep the earlier appearance flags, test slots and private garment assets. Core owns shared testing and release.
