# Windward · Portraits in motion

This is the character track's next opt-in trial after [The Wanderer](Wanderer.md) at 6094767847e925909b9dc3a404d4e6af246cab43. Its isolated world and controller are still Core 034 at 33f2cfb37a1935202a13b0688bb2b5bab5ca6d25. The shared checkout, live maps, default appearance, input, UI, world and saves stay with Core and Wayfinder.

## Fitting

Follow the [original setup and binding instructions](Wanderer.md). Use the same installed High template and both local skinned bindings. For the editor trial enable `-Embodiment -ExplorerStride -ExplorerOutfit -ExplorerBody -ExplorerExpression`. Stand on the coast in third person. Try the following solo editor commands with the console.

| Command | Behavior |
|---|---|
| `Wanderer portrait` | Frame the face. Hold the right mouse button to inspect |
| `Wanderer eyes 44615b` | Change the iris tint to sea green |
| `Wanderer hair 824223` | Try auburn with matching brows |
| `Wanderer skin 845944` | Preview a deeper complexion |
| `Wanderer reset` | Return to the trial appearance |
| `Wanderer wave` | Raise one hand and smile |
| `Wanderer rest` | Settle both hands beside the belt |
| `Wanderer follow` | End the close-up |
| `Wanderer camera 395 27` | Ease to 395 cm with a right shoulder offset |
| `Wanderer camera 325 -27 steady` | Switch to the left and skip easing |
| `Wanderer camera reset` | Restore the original spring arm |

These previews stay local to this play session. V still switches perspective. The eye position stays independent of the head animation. The camera trial reads the existing arm, limits the distance to 150–600 cm and the lateral shift to ±55 cm. It uses the same player subsystem proposed to Wayfinder in [the camera handoff](Trail.md). Core should own the follow call on integration. Remove this editor adapter when adopting it.

## Assets, shared appearance and expressions

The new editable pair SM_WindwardFace and M_WindwardFace use the existing cropped T_WandererPortrait texture and local portrait data. [Source and rights](Portrait.md) are unchanged. Original tapered geometry and material code are in the character tests. No additional plugin or asset download. Preserve the original portrait for comparison with `-ExplorerClassicPortrait`. To author only into empty new slots, run EmbodimentPortrait.py under a single admitted editor with `-unattended -AuthorWanderer -AuthorWindwardFace` and the original bake present. Never rebuild the template or replace owner-edited assets automatically.

The cut covers the inside of the bob with 18 extra locks following the shorter hair behind the ears. The new material separates upper and lower lashes, tones down specular highlights inside the hair, and lifts the mouth corners and cheeks during a wave or an agreed greeting. Lid narrowing uses current rain, oncoming wind and sun in front of the face, independent of residual moisture. The motion code uses the same island and time as the gear. Look and point retain their target while the idle eyes make occasional small shifts. Rest uses the evaluated limb lengths to place each wrist beside the buckle.

For an authorized fitting, Core must resolve the caller's controller from the connection, validate game and menu state and rate-limit requests. Call UExplorerAttire::ChooseAppearance on the server with the owning controller and FExplorerAppearance. The six settings are SkinTone, IrisColor, HairColor, TipLengthCm, HairResponse and RainClumping. Invalid colors and dimensions are rejected. RestoreAppearance returns to the wardrobe's authored defaults. Changes replicate with the existing attire component. No per-frame hair, rain, smile or cloth messages. Each observer builds its own visual state. UExplorerWardrobe::SetAppearance remains available for local experimentation. Only the shared call carries choices to the peer. A profile store, menu and client request transport are outside this adapter.

## Observations and reproducible checks

* PASS Win64 Development Editor at 2075254954818299b79c8c44ae387880b170b45b (fitting, head motion and arms) and 7bb8e11d0a8c9a79e7a58ea2c0d33942992ce694 (local camera, cadence). Firth-build module SHA-256 starts bb1b632dd35e. Tests and native assets were committed separately. The two detail levels in Gale-face contain 27,580 and 9,500 triangles. M_WindwardFace SHA-256 starts be9d1dc216cb and SM_WindwardFace c23b65878e05. Character changes live under Source/UnwrittenLands/Character and Content/UnwrittenLands/Characters/Portrait. Test scripts below live in Character/Tests.
* PASS EmbodimentWindwardCutProbe.py on the local bake. Under-ear samples seeing the back of the base hair fell from 722 to 1 from the front. At ±18° they changed from 603 and 647 to 13 and 0. With the two synthetic lateral deflections they changed from 985 and 1,232 to 59 and 55. These are geometric occlusion samples. Shading, wind phase and movement require a separate in-engine review.
* PASS Gale-hair on fbc70e169f5fb7c4d8b9d19dac7f2c43d4629e04. Run EmbodimentWardrobe.py with the five trial switches plus `-FaceControls -ExplorerShots -PortraitStudy -FittingMirror`. Saved/Screenshots/WindowsEditor 00658–00678. Color, tip length, rain clumping and response edits, invalid swatches, reset, lens and V restore passed. In the second half hair wetness reached .761 and fell to .557. Lid narrowing peaked at .114 then relaxed to .000. The back of the hair is covered in the compared 00658, 00667 and 00672 views. Direct sunlight still produces bright streaks at the temples and lower lashes almost disappear. Ends can look angular on the wet side. Compare 00495, 00504 and 00509.
* PASS Gale-wave for the local actions. EmbodimentExpression.py with outfit, expression, stride, shots, companion and arrival fitting. Local logs in Local/Gale-wave.log. 00679–00682 show two separate appearances. The original choice reached the new peer's material after selection before peer possession. Both owners could change and restore their own six settings. Wrong owners and invalid values failed. All four copies started smiling after agreement. Point reach 52.54 cm. Resting wrist span 25.25 cm on host and peer, versus 16.1–16.3 earlier. The two gloves now sit on opposite sides of the belt in 00681. Bright direct sunlight still clips one face. The shared gaze retained both cameras. Expiry, withdrawal, movement and recovery passed with 354.3 cm travel.
* Visual Fidelity and Optimization reviewed 2075254 and fbc70e1 against the same two routes, then 7bb8e11 against the stride route. Their findings led to checks on first possession, the actual material, hand separation, camera clearance, the first frames after V and separate classic and new portrait timings.

### Local network scope

FAIL for listener isolation in E01-pair, Trail-pair-c, Pine-wave, Pine-pair, Pine-plain, Cedar-wave and Gale-wave. PowerShell split the unquoted dotted option and Unreal listened on all IPv4 interfaces. All seven logs record acceptances only from 127.0.0.1. No UDP listener remained on port 17777 at the check. The local behavior observations above do not demonstrate an isolated bind.

A direct PowerShell launch must pass `'-MULTIHOME=127.0.0.1'` as a single argument. In an argument array pass the intact option without literal quote characters. Tests at e1f180f stop before starting play if this option is missing, split, duplicated or incorrect. PASS for 15 parser cases across the three entry points. Check the log for the actual 127.0.0.1 bind, the peer connection and both driver shutdowns. Do not infer listener scope from the peer address.

### Remaining runs

The local test harness uses Windows Play In Editor via Core's shared admission mechanism. Do not launch a second editor or run the camera or film test during a cook. Receipts and logs are private to the development machine.

* NOT RUN for the guarded pair repeat, continuous film, separate editor game smoke and fitted camera sprint. For the sprint run EmbodimentStrideView.py with all five switches plus `-ExplorerCourse -FitCamera -ExplorerShots`, comparing the optional `-LegacyStride` control with the same active sprint through two view changes. Report minimum playback rate including transitions, ground contacts and actual camera offsets.
* NOT RUN for the matched editor cost. Use EmbodimentBench.py with `'-MULTIHOME=127.0.0.1' -ExpectBalanced -CompanionTest -PairAudit -csvGpuStats -csvCategories=GPUMem`. Run first without the character switches, then with all except ExplorerBody, with and without ExplorerClassicPortrait. Require the exact mesh on all four copies, a closed loopback session and a matching route. Compare CSV files with EmbodimentAudit.py and `--wardrobe` or `--portraits`. Keep captures off.

## Verification limits and rollback

These are native editor trials with simulated input in a local project. The mouth and lid changes deform selected head regions. Remaining limitations include broad angular hair sections, limited eyelash coverage, the installed body rig and no independent finger contact, speech or full expression rig. Strong light can wash out faces and clothing. No remote human acceptance, controller hardware, packaged build, separate-process or internet verification is implied. No shared controller code or packaging changes.

Core should check the look on the current island revision, add the new head and material references to cooked inputs alongside the private garment bindings, and use the authorized controller adapters. Test with new and existing worlds, a second owner, loss of possession, local camera changes and the previous playable fallback. Retain the single Core package worker.

For comparison, leave the trial flags off or pick the earlier portrait via `-ExplorerClassicPortrait`. The latter retains the newer expression and movement source. To restore the full prior behavior in an integrated build, restore the character-only changes to the 6094767 baseline, including recognition of the prior replicated structure on all participating builds. Keep edited assets and the private bindings. No save conversion or input rewrite.
