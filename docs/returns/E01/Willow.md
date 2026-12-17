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
* PASS the local comparison, 13 tabs and 128 frame references. Checked video, captions, comparisons, edit controls and all images on both layouts. The clothing and jump tabs use the labeled earlier Hazel route, the high five is the initial fitting. Film, portraits, first-person views and companions use the new material.

* PASS Willow-view. The source receipt says 980b5c3. The session used the Willow-native DLL from 1c43a3d, before the thumb refinement. EmbodimentView.py with the fitting flags plus `-ExplorerShots -CheckExplorerMantle`. 01921–01936. Eleven samples with first-person sleeves, hands, sprint, jump, landing and camera return. The measured shoe span was 142.3 cm. Both wetness readings were .000, .000, .183, .514 and .585 across the five weather samples. The shoulder check logged 147 comparisons. This route does not evaluate a shared high five in first person.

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

### Consent and reach verification

Use EmbodimentExpression.py with `-Embodiment -ExplorerStride -ExplorerOutfit -ExplorerExpression -ExplorerBriar -ExplorerWillow -ExpectBalanced -CompanionTest -ExplorerShots -ArrivalFitting -SharedPortrait -SharedHighFive` and one intact loopback argument `'-MULTIHOME=127.0.0.1'`. The test stages the host near the peer in a disposable world, turns the host 10° off axis and frames the view before the request. The gameplay component never performs that setup. Both local controller actions go through the server functions. No remote human or actual client invitation transport was tested.

* PASS Willow-hands at abd0b28 for loopback bind, both driver shutdowns, separate Willow instances on all four copies, pre-join choices, restore, gestures, ticket guards, matched gaze, portrait, voluntary agreement, release, cancellation and walking out. The test checked M_WillowFace on all copies. One line still used the older Hazel log label, corrected in 980b5c3. At 100 cm horizontal and 5.50 cm height difference, palm center gaps in the two worlds were 28.96 and 29.61 cm on approach, both 3.76 cm during contact and 38.58 and 38.65 cm during release. Stills 01914–01920.
* FAIL initial thumb clearance in that run. The last thumb joint projected past the opposite one by 5.56 and 5.61 cm along the meeting direction. This measures depth, not proof of a visible intersection. 980b5c3 opens the thumbs and checks the signed depth of four digit pairs. It also rejects acceptance after a turn away. The new route can repeat at 106 cm with `-FarHighFive` and can capture the approach before contact with `-FullHandShots`. A screenshot stall can move the next sample outside the short contact interval.

## Remaining test coverage

PASS the local play routes above. NOT RUN at this checkpoint for the post-correction hand depth, 106 cm endpoint, moving obstruction, standalone game startup and new matched timings. The first Willow-cost request deferred at shared admission. The complete editor test still needs the corrected hand run. The footage and photos show the Willow-native game module.

For the close-up and two-world routes use the [Hazel timing procedure](Hazel.md#timing-and-repeatability), changing only the portrait finish from `-ExplorerHazel` to `-ExplorerWillow` across a pair. EmbodimentBench.py and EmbodimentFacialCost.py check the assigned material. Use `EmbodimentAudit.py prior.csv candidate.csv --willow --logs prior.log candidate.log` to require corresponding profiles and finishes. Reject contended windows. Earlier timings do not establish the cost of the Willow shader.

## Integration and reversal

Keep the [Briar contract](Briar.md#integration-and-reversal). Core needs a native asset reference for the optional finish if selected for cooking. All peers should use the same build and appearance options. Keep the privately bound SK_Hill assets outside Git. No new shared file, transport, menu or package. No online or two-human test. Use a common version when evolving replicated enum values. Existing gesture values are unchanged.

To undo the finish, select the previous trial, then remove the new material reference in ExplorerPresence.cpp before retiring M_WillowFace. Withhold the two controller actions to keep the high five unavailable. To remove its implementation, revert the thumb, plane and initial gesture commits in reverse chronological order together with their specific tests. Leave subsequent fixes and unrelated character work intact. The cadence default is unchanged. Reverting fca2954 also prevents the live cadence sweep. No save migration.
