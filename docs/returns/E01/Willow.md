# Willow · Portrait, gait and shared movement

Character trial on Core 034 at 33f2cfb37a1935202a13b0688bb2b5bab5ca6d25, continuing [Hazel](Hazel.md) at 425eeac363c0d077a351c78289e0b13ef3d17ba2. No map, input, shared controller, save, packaging or world edits.

## See the character

Use UE 5.9 and the existing [local garment bindings](Wanderer.md). In the editor game, add `-WaymarkTest -FaceControls -Embodiment -ExplorerStride -ExplorerOutfit -ExplorerBody -ExplorerExpression -ExplorerBriar -ExplorerWillow`. Use the regular V perspective key. In stationary third person, enter `Wanderer portrait` in the console and hold the inspection control for the close-up. The [Briar controls](Briar.md#try-it-in-unreal) apply. `Wanderer follow` restores the camera. The preview uses separate test saves. Substituting `-ExplorerHazel` for `-ExplorerWillow` selects the previous look.

### Portrait changes

1c43a3d and bc8c5ee add the Willow finish to ExplorerPresence.cpp and the native portrait authoring path in Tests/EmbodimentPortrait.py. EmbodimentWillow.py layers additional detail over the earlier skin and brow definitions, with finer iris structure, lash shadow, slight color at the lip and cheek, and different roughness for the nose, lips, skin, eyes and hair. The front sweep moves up .43 cm more when dry and .60 cm more under full clumping. These are maximum changes. Individual vertices use their existing fringe weight. Hair color, tip length and wind and rain response are still independent. The existing eye, skin and hair tints remain individually editable.

Same CC0 [cropped head source and atlas](Portrait.md), same Briar mesh and motion groups. No new external inputs. Optional test tools include Python, NumPy and Pillow. Only author the new native material with `-AuthorWanderer -AuthorWillow` when its slot is empty. Preserve editor-authored changes. The tunic and boot bindings remain private.

### Paired high five

9a7ff35 and 16e3c75 extend ExplorerExpression.h/.cpp and ExplorerWardrobe.cpp. Query CanOfferHighFive only for a selected nearby companion. On the server call OfferHighFive on the requesting player's component and AcceptHighFive on the invited player's component with the exact ticket. Call CancelExpression from either owner to decline, withdraw or stop. A greeting or a portrait does not authorize contact. No solo gesture, actor snap, movement lock or camera adjustment. These functions do not provide a player-facing input binding. Core owns the controller relay and Wayfinder owns the invitation and cancel controls.

With the fitted adult skeleton, two resting players need 94–106 cm of horizontal separation, at most 7 cm of height difference and a forward dot product of at least .978 toward one another. A capsule sweep checks the space between them before offering, again before acceptance and once per pair on active server ticks. The gesture shares a focus point and an absolute start time .22 seconds ahead. Two independent arm solves bring open hands toward a common plane and release them. Contact occupies .71–.92 seconds within the 1.68 second gesture. Preserve the original lower body pose, capsule, movement authority and local view. Mid-palm distances are evaluated from wrist and middle knuckle positions. They cannot prove surface clearance across the whole glove.

### Sprint route

fca2954 changes MaxRate in ExplorerMotion.h from defaults-only to per-instance editing for the transient PIE character. 6f925e4 separates the EmbodimentStrideSweep.py foot measurements by lap and side. See [measurement definition](Hazel.md#sprint-measurement). Use the fixed step only for geometry. The run is unsuited to measuring real-time frame cost.

## Checks on December 17, 2026

* PASS Willow-native. Win64 Development Editor, 1c43a3dd2a632cf06de743d680a1dec8a1dde124. Editor module SHA-256 `cf81b700d22d4b8618d0610b8ce58728ee1823844fb477efe16edfa1011cec9a`. Subsequent Python changes are independent of that DLL.
* PASS Willow-author at bc8c5ee. New M_WillowFace.uasset at abd0b28, 43,411 bytes in Git LFS. EmbodimentPortraitProbe inspected all nine portrait assets for embedded paths. EmbodimentWindwardCutProbe compared four combinations of gust, clumping, gaze and cut. 293 fringe vertices and 126 masked brow vertices. The Willow estimates matched Hazel, 429–435 visible eye samples per eye open, 333–338 at .19 narrowing, zero fully closed.
* PASS Willow-face. EmbodimentWardrobe.py at 2989eae with the local material before its LFS commit. Add `-ExplorerShots -FittingMirror -PortraitStudy -PortraitPose` to the fitting. Stills 01892–01913. Confirmed the active material parent, dynamic palette, cut limits, rain and wind edits, invalid arguments, reset, return to follow, V switch and timed smile. Hair wetness .761 at peak and .557 on clearing. Simulated lock displacement 1.723 cm at the first tempest sample. Lid narrowing .114 returning to zero.
* Compared 01517, 01521 and 01525 with 01901, 01905 and 01909. Counts of pixels with mean RGB below 78 in a 62 × 34 region at (458,138) went from 3, 47 and 136 to 0, 0 and 28. This fixed rectangle covers part of the fringe. It does not isolate lighting and pose. The strand is higher, with a faint dotted trace still visible in the storm. Sun-facing temple highlights, broad locks and angular tips remain visible. The face is still fitted to the template body.
* PASS the four-tab local portrait comparison, including original still references, previous finish, swatches, hair controls, camera command and keyboard comparison. Checked desktop 1440 × 900 and phone 390 × 844 layouts. The color picker provides commands for the local game and does not save changes.

* PASS Willow-reel. The shared window was requested at 980b5c3. The Python route was 4aab4b0 at launch, using the Willow-native DLL. EmbodimentReel.py with the fitting switches minus ExplorerBody and FaceControls, plus `-ExplorerShots -benchmark -fps=24`. The script calls the solo authority's AIsland.SelectFace directly. It still asserts the return value, fixed step, active finish, wetness and total frame count. The FaceControls switch is only needed for manual weather shortcuts.
* PASS 01937–02248, 1014 × 550, 312 consecutive frames. Inspection camera at 45°. Peak hair moisture .708. The 13.000 s silent local H.264 take decoded all 312 frames, zero duplicates or drops. At 6 s the measured moisture was .400 and displacement 2.086 cm. Large near-camera drops can obscure the view and the strongest rim light still flares on wet locks. The film is a fixed-clock visual route. Do not infer frame rate from its playback.
* PASS the local comparison, 13 tabs and 129 frame references. Checked video, captions, comparisons, edit controls and all images on both layouts. The clothing and jump tabs use the labeled earlier Hazel route, the high five shows the corrected thumb position in Willow-gloves. Film, portraits, first-person views and companions use the new material.

* PASS Willow-view. The source receipt says 980b5c3. The session used the Willow-native DLL from 1c43a3d, before the thumb refinement. EmbodimentView.py with the fitting flags plus `-ExplorerShots -CheckExplorerMantle`. 01921–01936. Eleven samples with first-person sleeves, hands, sprint, jump, landing and camera return. The measured shoe span was 142.3 cm. Both wetness readings were .000, .000, .183, .514 and .585 across the five weather samples. The shoulder check logged 147 comparisons. This route does not evaluate a shared high five in first person.

* PASS WillowCheck20261217-060414. Eight-second offscreen editor game with the same appearance and controls. The startup check reported the active wardrobe and movement components on the possessed body and the loaded Willow material and Briar mesh. No material warning or process error in that run. The source receipt is 0156832. The module was Willow-native, before the thumb and contact timing changes. This was a separate editor game. No packaged or interactive owner acceptance.

* PASS Willow-release at 015683296800f04308677b748bd7133ac9ee8e8f. Development Editor SHA-256 `1cf83d736fd34d2050b29a4201d48fbf06606a5166178eb8aa966df416743518`. The name identifies the local build window. No package or public release. This module includes the revised thumb pose and cosmetic sprint cue.

### Light in motion

Compared the Willow reel with the Hazel film at identical frame offsets. Used the [Briar warm-pixel definition](Briar.md#rebuilt-trial). Median / peak warm near-white coverage in the same temple rectangle at offsets 251–263 changed from 1.69 / 2.36% to 2.15 / 2.63%. In the 73 × 58 crown rectangle starting at (491,65) at offsets 226–234, the same metric moved from 3.68 / 4.16% to 3.87 / 4.25%. Those two areas still lose detail in the sun. These are two takes, not an isolated measure of material response. Prefer matching the turn and exposure again before adjusting the wet specular response.

### Cadence results

* FAIL Hazel-sweep at 425eeac. Unreal rejected changing MaxRate on a live instance. No sprint values were collected in the failed run.
* PASS Hazel-laps at abd0b28 on the Willow-native DLL with the Hazel outfit. EmbodimentStrideSweep.py with `-Embodiment -ExplorerCourse -ExplorerStride -ExplorerOutfit -ExplorerBody -ExplorerExpression -ExplorerBriar -ExplorerHazel -benchmark -fps=60`. Twelve laps at 760 cm/s, 138 frames per lap at steady speed. The reverse order reproduced all 36 per-foot rows at logged precision. This is deterministic repeatability, not a larger independent sample.

| Rate cap | Low-band median / max cm over 50 ms | Low-band p90 horizontal speed cm/s | Signed median cm/s | 5 cm band median cm |
|---|---|---:|---:|---:|
| 1.18 | 2.05 / 7.80 | 150.01 | +37.48 | 1.71 |
| 1.21 | 2.34 / 6.77 | 134.30 | +21.64 | 2.19 |
| 1.24 | 2.15 / 5.95 | 118.96 | +2.19 | 2.74 |
| 1.27 | 2.80 / 5.22 | 110.19 | −13.94 | 2.98 |
| 1.30 | 3.31 / 6.36 | 136.65 | −32.35 | 3.82 |
| 1.33 | 3.82 / 6.68 | 156.97 | −35.03 | 4.36 |

The low band ends 3.15 cm above the course. Keep 1.18. At 1.24 net drift is smaller, yet median travel increases for both feet, from .98 to 2.12 cm on the left and 2.79 to 3.19 cm on the right. Left-foot tracks at 1.18 included one short track each lap. The 9 cm band includes descent and favors faster rates. Do not extrapolate those readings to a planted sole. Further work needs a test of the actual support interval and a side view of acceleration, heel lift and braking.

### Support timing

39e6c30 adds an editor-adjustable SprintContactCm to ExplorerMotion and a height function in ExplorerDynamics.h. The previous signal could arrive during a fast downward swing. Blend from 7 cm to 3.15 cm between 600 and 760 cm/s on flat ground. Blend back to the earlier clearance when the floor normal falls from .999 to .99 on the vertical axis. The foot must still lift at least 13 cm and pass its individual trace. The new limit only applies to the supported sprint graph. It changes the cosmetic OnFootPlant delegate. No new sound, movement input, root motion, warping, second IK solver or alteration to the actual foot trajectory.

* PASS standalone MSVC C++17 ExplorerDynamicsTest.cpp with EXPLORER_TEST_MAIN. Synthetic sprint clips at 24, 30, 60 and 120 Hz produced eight cues each. Covered walking, slopes, invalid inputs, a descending toe, repeated low samples and reset, as well as the existing wetness, hair and posture tests.
* 0e49aed adds EmbodimentTouchdown.py. Run EmbodimentStrideView.py twice with the Willow fitting minus FaceControls plus `-ExplorerCourse -benchmark -fps=60 -SoleTrace`. Add `-EarlierPlant` only on the first pass. Compare logs in that order. 0156832 extends both traces by .09 s because the original third-person sample ended in mid-strike with the right ball at 3.77 cm. The comparison requires equal stage counts, speeds, cadence, ordering and trajectories within .05 cm, plus independent confirmation of the ray hits. PASS synthetic 72-frame comparison with two-frame cue shift and nine intentionally rejected cases. A later cue can shorten post-event travel while the boot animation remains identical.
* PASS Willow-early on the rebuilt editor module. 141 steady sole samples, 3 / 5 / 4 confirmed events across the three whole intervals, ten events in the measured sections. Full capture matched 760 cm/s, 1.18, 138 transition samples, zero skipped intervals and zero unresolved tracks. The left foot in the first interval had a short track. The initial host comparison incorrectly discarded a confirmed right-foot hit at the first measured frame after the camera change. b3450b1 associates the ray and socket on that frame and requires the count to advance. Rechecked the control and synthetic cases.
* Replayed all ten observed early cue positions against a 3.15 cm threshold on that same static trace. Four would shift by one frame, six by two frames. Horizontal displacement between the two cue positions ranged from .18 to 19.20 cm. This prediction cannot validate new ground traces in the game.

### Consent and reach verification

Use EmbodimentExpression.py with `-Embodiment -ExplorerStride -ExplorerOutfit -ExplorerExpression -ExplorerBriar -ExplorerWillow -ExpectBalanced -CompanionTest -ExplorerShots -ArrivalFitting -SharedPortrait -SharedHighFive` and one intact loopback argument `'-MULTIHOME=127.0.0.1'`. The test stages the host near the peer in a disposable world, turns the host 10° off axis and frames the view before the request. The gameplay component never performs that setup. Both local controller actions go through the server functions. No remote human or actual client invitation transport was tested.

* PASS Willow-hands at abd0b28 for loopback bind, both driver shutdowns, separate Willow instances on all four copies, pre-join choices, restore, gestures, ticket guards, matched gaze, portrait, voluntary agreement, release, cancellation and walking out. The test checked M_WillowFace on all copies. One line still used the older Hazel log label, corrected in 980b5c3. At 100 cm horizontal and 5.50 cm height difference, palm center gaps in the two worlds were 28.96 and 29.61 cm on approach, both 3.76 cm during contact and 38.58 and 38.65 cm during release. Stills 01914–01920.
* FAIL initial thumb clearance in that run. The last thumb joint projected past the opposite one by 5.56 and 5.61 cm along the meeting direction. This measures depth, not proof of a visible intersection. 980b5c3 opens the thumbs and checks the signed depth of four digit pairs. It also rejects acceptance after a turn away. 0e49aed also verifies the signed margin from each thumb joint to the meeting plane. The new route can repeat at 106 cm with `-FarHighFive` and can capture the approach before contact with `-FullHandShots`. A screenshot stall can move the next sample outside the short contact interval.

* PASS Willow-gloves at 0156832 on the rebuilt module with `-FullHandShots`. 02249–02256. The two worlds matched at 3.76 cm between palm centers. Thumb joint separation changed to +3.76 cm. All four thumb margins were +1.88 cm. The index, middle and pinky joint depths were positive as well. Recovered stale and turned-away cases, confirmed separate cosmetics and both network teardowns. The arm lift still exposes a small artifact at the side of the tunic under the sleeve in 02255.

## Remaining test coverage

PASS the local play routes above. NOT RUN at this checkpoint for the 106 cm endpoint, moving obstruction, candidate half of the in-game cue comparison and new matched timings. The first Willow-cost request deferred at shared admission. The film and solo portraits show the Willow-native game module.

For the close-up and two-world routes use the [Hazel timing procedure](Hazel.md#timing-and-repeatability), changing only the portrait finish from `-ExplorerHazel` to `-ExplorerWillow` across a pair. EmbodimentBench.py and EmbodimentFacialCost.py check the assigned material. Use `EmbodimentAudit.py prior.csv candidate.csv --willow --logs prior.log candidate.log` to require corresponding profiles and finishes. Reject contended windows. Earlier timings do not establish the cost of the Willow shader.

## Integration and reversal

Keep the [Briar contract](Briar.md#integration-and-reversal). Core needs a native asset reference for the optional finish if selected for cooking. All peers should use the same build and appearance options. Keep the privately bound SK_Hill assets outside Git. No new shared file, transport, menu or package. No online or two-human test. Use a common version when evolving replicated enum values. Existing gesture values are unchanged.

To undo the finish, select the previous trial, then remove the new material reference in ExplorerPresence.cpp before retiring M_WillowFace. Withhold the two controller actions to keep the high five unavailable. To remove its implementation, revert the thumb, plane and initial gesture commits in reverse chronological order together with their specific tests. Leave subsequent fixes and unrelated character work intact. The cadence default is unchanged. Set SprintContactCm to 7 on the motion component to restore the earlier cosmetic cue. Reverting fca2954 also prevents the live cadence sweep. No save migration.
