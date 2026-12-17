# Windward · Portraits in motion

See [Briar](Briar.md) for the current portrait, hair controls, shared pose, view changes and test results.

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

### Controlled local repeats and film

The following sessions ran on 41de970f7ffc7a94b40c344ef5b204fbbfc5eecd on December 17, 2026. The Unreal receipts show code 0 and no reported contention. Checked for route completion separately.

* PASS Firth-wave and Firth-pair. Each log shows the server on 127.0.0.1 port 17777, the client on loopback and two driver shutdowns. No UDP endpoint on 17777 at the subsequent idle check. Run EmbodimentExpression.py as above with the intact loopback option, `-CompanionTest -ExpectBalanced -ArrivalFitting -ExplorerShots` and all trial flags except ExplorerBody. Run EmbodimentPair.py with all five trial switches, `-ExplorerPack -ExplorerLayers -CompanionTest -ExpectBalanced` and the same loopback option.
* Firth-wave images 00683–00686. The chosen look reached the material on arrival, including a choice made before peer possession. Verified the per-owner guards, independent overrides and reset, smile on the common cue, 52.54 cm point, 25.25 cm between resting wrists, shared aim with camera retained, expiry, cancellation and recovery after 356.9 cm. Firth-pair found all four gear and stride instances and client-only hiding. Server travel 1,482.9 cm, end sample discrepancy 0.0 cm, camera distances 325.1 and 78.5 cm.
* PASS Gale-movie. EmbodimentReel.py with `-Embodiment -ExplorerStride -ExplorerOutfit -ExplorerExpression -FaceControls -ExplorerShots -benchmark -fps=24`. Held the 45° inspection lens across Golden Coast, Ocean Tempest and clearing. One pawn. Hair saturation .000 at start, .708 peak and .623 at frame 288. A recorded 2.295 cm nape offset at frame 120 fell to .504 cm at frame 264. The 312 consecutive 1014 × 550 editor frames 00687–00998 span 13.000 s of simulated time. The capture took about 31 s of wall time. The silent H.264 film in Local/WindwardFace.mp4 decoded to 312 frames without reported drops or duplicates. SHA-256 starts 2a5aeff96812. Playback speed is independent of the frame-time trials.
* Visual limitation in the return to sun. In 00938–00950, the 38 × 87 pixel patch over the screen-right temple at (518,140) contained a median 9.59% very bright pixels and a maximum 14.19% (8-bit R ≥ 250, G ≥ 240, B ≥ 210 together). Earlier 00434–00446 had 10.47% median and 16.79% maximum at that position. These are observations on the original frames with differing motion and tree shadows. They do not isolate the material's contribution. The upper mantle still looks stiff near the neck.
* PASS revised EmbodimentWindwardCutProbe at c88936351d750f34a556a934b4270b83427d16a4. Four numerical fits include both directions of 2.5 cm lateral deflection, short dry and long clumped ends and gaze changes. The two projected eye openings had 429–435 visible samples each at rest, 366–371 at .114 lid tension, 333–338 at .19 and zero at full blink. No mip or rendering claims. EmbodimentPortraitProbe and EmbodimentTailorCheck also passed, including embedded path checks for all five portrait assets and both levels of the garment sources.

### Sprint and camera

* FAIL Firth-control attempted to write a defaults-only property on the running pawn. Firth-step passed wall collision, easing, malformed input, limits, portrait and V restore. The flat-runway position check failed after three captures in a variable-step session. The first capture alone added about half a second between samples. The log did not record which position bound failed. These runs are excluded from the comparison. At ba44088 the dedicated control editor sets the class default before play and restores it once the pawn exists. The test requires a fixed clock for screenshots.
* For the paired check use EmbodimentStrideView.py with the five trial switches and `-ExplorerCourse -FitCamera -benchmark -fps=60`. Add `-LegacyStride` only for the control. Hold sprint through third person, first person, an upward glance and a return to third person.
* FAIL Fir3-control. The newly created native component retained its constructor value despite the changed class default. At faf40d2 the comparison uses the transient component's own path in the isolated course. It checks the live value before moving. NOT RUN for the new comparison after shared admission deferred the next editor. The earlier first-person sample held 1.180 at 760 cm/s with six contacts. It cannot establish the minimum during both transitions.

### Viewing the results

PASS Local/WindwardFace.html in Chrome at 1440 and 390 CSS pixels wide, including all nine sections and 77 still references. Verified video playback, press-and-hold haircut and weather comparisons at matching camera cues, the three color command generators and sample presets, reset and shoulder switching. The last two sections identify the earlier Ash-eye and Fir-run references. Captures, launcher files and the gallery are local only. Local/PlayWanderer.cmd requests Core's shared Unreal window for the solo editor preview. It yields if another game or build has priority. Keep this separate from the packaged launcher.

PASS local game startup in WandererCheck20261217-030829 on 6113eb2. Used the local launcher with `--check`, `-game -RenderOffscreen -unattended -seconds=8` and the same five switches. Confirmed the live motion and wardrobe objects on BP_ThirdPersonCharacter, SM_WindwardFace loaded and normal exit. The optional editor MCP service failed to bind the occupied local port 8000. No project setting or existing process was changed. WandererCheck20261217-032353 at 5bce606 also loaded the head and both components. FAIL for the initial attempt to suppress the tooling listener. Unreal still tried the occupied port despite the plugin exclusion option. The local launcher now requests AutoStartServer off through a process-only configuration override. PASS seven launcher dry runs for argument forwarding and error handling. NOT RUN for the revised listener check in Unreal.

### Paired cost

Use EmbodimentBench.py with `'-MULTIHOME=127.0.0.1' -ExpectBalanced -CompanionTest -PairAudit -csvGpuStats -csvCategories=GPUMem`. Run first without the character switches, then with all except ExplorerBody, with and without ExplorerClassicPortrait. Require the exact mesh on all four copies, a closed loopback session and a matching route. Compare CSV files with EmbodimentAudit.py and `--classic`, `--wardrobe` and `--portraits`. Keep captures off.

Raw local profiles are under Saved/Profiling/CSV. Gale-base and Gale-classic ran on 6113eb20af41a109e8e484ff9fd40006122a9850. All scopes below belong to the same runtime and compiled module as the film. The comparator at c469d32 recognizes the emitted GameThread prefix and rejects ambiguous columns. Verified global and qualified names, omission, wrong thread, duplicates and three mismatched pairs. The capture probe confirms the requested portrait on all four copies before the route begins, then removes itself.

Development WindowsEditor 5.9.0-61469031, D3D12 SM6, RTX 5070 Laptop 621.01. The CSV system size was 640 × 480, which does not establish the two render sizes. The active plan was STAR_CITIZEN_CPU_BOOST_GAMING. Balanced [2,2,2,2,2] at possession, [3,3,3,3,3] restored, same island counts, peer in first person without the near-body trial. The existing editor chooser stayed open. Core ran its own reviews between sessions. Lease receipts were released with code 0 and contention false. No claim of complete external load isolation.

Read paired values as median / p95. Five frames trimmed at each end, about 2.85 s of real time per run. Positive sample counts are in parentheses for character timers. Costs span the whole editor process with two worlds. Cloth includes skin-joint sampling, solver and visible mesh update. Shade is included in exposure. Background animation work can overlap. No separate IK, hair rendering or garment GPU timings. The very low general render and RHI thread fields are omitted as unreliable indicators of active work here.

PASS all three comparisons. Gale-current ran at 5bce60604962ae3dabe97783c04a77ddfc10145f. The source difference from 6113eb2 is confined to the offline comparator and this record. The comparisons use a shared route, with other work between sessions. Avoid attributing differences between short runs to a single change.

### Paired capture results

| Metric | Core | Outfit with earlier head | Outfit with Windward head |
|---|---:|---:|---:|
| Measured frames | 170 | 165 | 170 |
| Mean Hz | 59.71 | 57.84 | 59.73 |
| Slowest 1% Hz | 51.77 | 44.18 | 54.17 |
| Frames over 33.3 ms | 0 | 0 | 0 |
| Frame ms | 16.668 / 17.007 | 16.673 / 19.777 | 16.667 / 17.102 |
| Game thread ms | 13.134 / 15.278 | 13.679 / 17.239 | 12.932 / 15.505 |
| GPU ms | 11.367 / 12.796 | 11.786 / 12.939 | 11.605 / 12.846 |
| Process MB | 4189.4 / 4198.1 | 4197.4 / 4208.0 | 4220.4 / 4227.5 |
| Local graphics use MB | 4531.8 / 4587.6 | 4531.2 / 4620.0 | 4499.3 / 4590.1 |
| Local graphics budget MB | 5711.7 / 5802.3 | 5746.9 / 5792.8 | 5750.2 / 5796.1 |
| Character movement ms | 0.3802 / 0.5708 | 0.4095 / 0.5430 | 0.3671 / 0.5029 |
| Animation ms | 0.4405 / 0.6056 | 0.5176 / 0.8763 | 0.4881 / 0.7408 |
| Parallel animation tasks ms | 1.3431 / 2.1893 | 1.1866 / 2.4724 | 1.2020 / 2.1637 |
| Skinning scene extension ms | 0.2063 / 0.6099 | 0.1988 / 0.3799 | 0.1908 / 0.2707 |
| WandererHair ms | absent | 0.0179 / 0.0334 (165) | 0.0153 / 0.0296 (170) |
| WandererPose ms | absent | 0.0337 / 0.0861 (165) | 0.0333 / 0.0692 (170) |
| WandererCloth ms | absent | 0.8658 / 1.4510 (165) | 0.7692 / 1.2868 (170) |
| WandererExposure ms | absent | 0.0820 / 0.1050 (40) | 0.0504 / 0.0835 (60) |
| WandererShade ms | absent | 0.0256 / 0.0708 (16) | 0.0266 / 0.0454 (22) |
| Ticks/SkeletalMeshComponent | 4 / 4 | 12 / 12 | 12 / 12 |
| RHI/DrawCalls | 519 / 526 | 550 / 555 | 550 / 556 |
| RHI/PrimitivesDrawn | 2,006,256 / 2,163,944 | 2,237,512 / 2,501,836 | 2,270,412 / 2,509,266 |

* Gale-base, Profile(20261217_031128).csv. Travel 1477.1 cm, discrepancy 0.0 cm, host camera 325.1 cm, client camera 72.5 cm.
* Gale-classic, Profile(20261217_031331).csv. Travel 1477.2 cm, discrepancy 0.0 cm, host camera 325.1 cm, client camera 72.5 cm.
* Gale-current, Profile(20261217_032339).csv. Travel 1481.4 cm, discrepancy 0.0 cm, host camera 325.1 cm, client camera 72.5 cm.

The first outfit adds 31 median draw calls and eight skeletal component ticks against Core. In that single sample the median game thread rose by .545 ms, while the frame p95 rose by 2.770 ms. The Windward outfit's median GPU time was .238 ms above Core and its frame p95 was .095 ms higher. The variation between the two outfit trials is larger than that. These samples cannot establish a speed gain, a sustained rate, a per-player cost or a difference in VRAM specifically attributable to the portrait. The cloak is the largest measured character-specific CPU scope. Its timer combines garment motion and mesh display.

A local math check (Local/YokeNormals.py) reproduced the present collar, turned edge and clasp over 129 shoulder tilts from −4 to +4 cm. Those 1,698 vertices and 3,008 triangles move by shear. For z′ = z + s y, applying (nx, ny − s nz, nz) to the rest area normals before normalization agreed with a full triangle rebuild to within 8.3e−14 per component in double precision. The tangent axis choice also matched. This is a candidate for a future display optimization. The running build still rebuilds the normals. No measured speedup or proposal to simplify the 800 simulated triangles.

## Verification limits and rollback

These are native editor trials with simulated input in a local project. The mouth and lid changes deform selected head regions. Remaining limitations include broad angular hair sections, limited eyelash coverage, the installed body rig and no independent finger contact, speech or full expression rig. Strong light can wash out faces and clothing. No remote human acceptance, controller hardware, packaged build, separate-process or internet verification is implied. No shared controller code or packaging changes.

Core should check the look on the current island revision, add the new head and material references to cooked inputs alongside the private garment bindings, and use the authorized controller adapters. Test with new and existing worlds, a second owner, loss of possession, local camera changes and the previous playable fallback. Retain the single Core package worker.

For comparison, leave the trial flags off or pick the earlier portrait via `-ExplorerClassicPortrait`. The latter retains the newer expression and movement source. To restore the full prior behavior in an integrated build, restore the character-only changes to the 6094767 baseline, including recognition of the prior replicated structure on all participating builds. Keep edited assets and the private bindings. No save conversion or input rewrite.
