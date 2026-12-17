# Windward field trial · Embodiment

See the [local listener correction and paired launch instructions](WindwardFace.md#local-network-scope) before repeating the older tests.

[Physical Presence](README.md) shipped to Core in [#2](https://github.com/Kgray44/The-Unwritten-Lands/pull/2) at 2735eed87a146fd87eff81ab7043207cd2f9e5e5. Core merged it in eeabf60 and installed it on template walkers in 4898afd172a28ce40ec24f17059dee55f6844678. That is the baseline for [#4](https://github.com/Kgray44/The-Unwritten-Lands/pull/4). Core now installs E01 even with no flags, except on the isolated course. Earlier E01 measurements and the old 58 cm water test are historical. For the new ordinary shoreline run, use the 145 cm limit from this base.

## Try the trail version

Build UnwrittenLandsEditor for the isolated branch with the normal UE 5.9.0 High template setup. Launch the editor with `-Embodiment -ExplorerStride -ExplorerPack -ExplorerLayers`, then play L_Windward. Walk with WASD, sprint with Shift, jump with Space, change views with V and hold right mouse to inspect. The four flags select an editor trial, never a packaged feature. Leave off the last flag to see the template materials. The pack, fabric and stride are individually optional under `-Embodiment`. The framing and first-person body trials also require a local Follow caller, supplied in the isolated tests below.

## What changed

All source is in `Source/UnwrittenLands/Character/`. UEmbodimentTrial in ExplorerPresence.cpp adds optional components to the existing BP_ThirdPersonCharacter after finding or installing E01. The game world, shared input, controller, save and network contracts remain under Core. No default replacement of user-edited assets.

- **Motion and footing, E02/E04.** ExplorerMotion.h/.cpp sample velocity in character space, acceleration, ground state and filtered slope from the movement floor. Post-physics ball joints lift at 13 cm and touch down at 7 cm over the local support plane. Skip contacts for hidden owners, unseen meshes, higher LODs, falls and stationary poses. `OnFootPlant(bool bLeft, FVector Position)` supplies candidate contacts. No new traces or second pelvis solver. The original ABP and Control Rig remain in charge of pose and IK. The floor plane is approximate near stair edges and cannot measure support under each sole. Above 500 cm/s the in-place unarmed graph can ease up to 1.18× playback, releasing on takeoff, crouch, root motion or montage. This changes whole-graph timing and remains experimental.
- **Perspective, E03.** ExplorerFraming.h/.cpp expose one transient profile per local player. Shoulder and follow-distance adjustments ease while normal input, collision, zoom and view switches stay immediate. Reduced motion snaps the preview. The optional first-person follower shares the existing skeleton pose, excludes the head and near-eye surface, and has no collision or independent animation graph. Its socket correction keeps the eye above the capsule when looking down. No automatic bob or replicated preference.
- **Outfit and gear, E05/E07.** ExplorerGear.h/.cpp fit a removable daypack at spine_03 using the reference pose. The pack has no overlaps, navigation or collision, and culls at 60 m. Waxed canvas, roll, pockets, webbing, leather trim and stitch details use original geometry and a vertex-color material. Static LODs contain 8,424 and 1,200 triangles. Storm blue, charcoal and chestnut layers use rest-pose coordinates on the High mannequin. The material defines fabric, boot and glove zones on existing geometry. Hard body panels and the featureless face remain visible. No physical garment layers, hair, skin or new human mesh.
- **Exposure, E06.** Gear samples Core's `AIsland::SampleEnvironment(Here)` about ten times per second while ready. That API checks FloorAt and obtains synchronized seconds, WindAt, GustAt, RainAt, WaterAt, GroundWetness and ClimateAt. It owns height and swell evaluation. No separate ElevationMetres or SwellAt reconstruction. Invalid samples suspend changes. Ground wetness initializes a new world's fabric. The exact constant-exposure solution in ExplorerDynamics.h uses local rain, default uptake .16/s and drying .02/s. Boot contact starts 3 cm above the sampled surface. Upper-body uptake ramps from 52 to 140 cm immersion. These use the instantaneous surface while Core still owns mean-depth recovery. Delayed GustAt at 180 ms drives loose webbing only, with a 4 cm cap. No cloth physics or gameplay penalty.
- **Shared presence, E08.** The same trial flags on both peers attach matching assets independently. Distant or unseen remote wearers can skip samples. Wetness history is local and can differ on late join. No replicated wardrobe, fake items, shared gestures, or forced interaction. No consent or paired-action protocol was added.

## Native assets and rights

`Content/UnwrittenLands/Characters/` contains the original SM_TrailPack, M_TrailCanvas, M_CoastalLayers and M_CoastalView assets. Use Git LFS. Tests/EmbodimentPack.py and EmbodimentLayers.py preserve existing assets and are optional authoring sources. Never rerun them over an owner's versions. The pack authoring pass used Geometry Script. Native materials and mesh are editable directly after checkout. No imported textures or extra runtime modules.

### Appearance choice

The installed High template supplies SKM_Quinn_Simple, ABP_Unarmed, the directional BS_Idle_Walk_Run, the jump/fall/land sequences and CR_Mannequin_FootIK. It provides an existing scale, capsule fit, contacts to inspect and a compatible in-place rig. It still reads as a mannequin. Keep the user's installed template local. TestPack.py checks both LODs numerically and the authoring tool refuses to overwrite either asset.

MetaHuman plugins are present in the engine. MetaHuman would enable more natural heads, hair and skin, with additional rig fitting and material work. For a future comparison use [UE Optimized assembly](https://dev.epicgames.com/documentation/en-us/metahuman/assembly) with card hair, matching pose and view. Epic's example assemblies average under 100 MB optimized versus 1–2 GB cinematic. Those are reference values only. [Epic's LOD guide](https://dev.epicgames.com/documentation/en-us/metahuman/platform-support-and-lod-specifications-for-metahumans) describes the additional facial and hair detail. [Epic's license page](https://www.metahuman.com/license) places use under Unreal licensing. No raw redistribution permission is assumed. No character was downloaded, retargeted or packaged. Memory, GPU cost and animation compatibility here remain unmeasured. No MetaHuman dependency introduced.

The installed AnimationWarping, PoseSearch and AnimationLocomotionLibrary directories alone do not establish project support or usable source data. A directional blend space and the existing foot rig are the least disruptive baseline. There is no dedicated unarmed sprint, crouch, walk-to-stop distance curve set, matching database or gesture pack in the installed template selection. Do not change the pawn's root motion, replace the animation graph or overlay a second pelvis solver solely to add experimental contacts.

## Evidence

UE 5.9.0 CL 61469031, Windows Development Editor, D3D12 SM6. Native editor builds PASS at 21a0b892c9775dcdfe979ff6d222346f1fd07d52 and ed0d3b5a1ce770dd60a4bfda18ed51aaa3edd6c4. Use Local/<job>.log and matching local window-embodiment receipts. All PIE runs used a separate unattended editor, offscreen rendering, isolated test saves, synthetic input and sound disabled. Reproduce using `-unattended -RenderOffscreen -NoSound -NoLiveCoding -WaymarkTest` and an ExecCmds Python call with the absolute script path in Character/Tests. Each script controls and closes its own editor.

- PASS native SM_TrailPack and M_TrailCanvas authoring in Trail-author. PASS M_CoastalLayers authoring in Trail-Layers. PASS TestPack.py for both LODs, including finite data and nondegenerate triangles. PASS MSVC math checks for the wetness solution and synthetic foot phases as in E01.
- PASS Trail-faces-a at 6e6dc6cafab77add67d42dc246f86d7f9853595d. EmbodimentFaces.py with `-Embodiment -ExplorerStride -ExplorerPack -FaceControls -ExplorerShots`. Six seconds per face, transition shortened to three seconds. Circular walk, sprint in Golden Coast, walk through the rain, then stand still at night. Native material on the pack, original bright mannequin. Five-frame bursts about 330 ms apart under Saved/Screenshots/WindowsEditor, ScreenShot00000–00024. These are sparse samples of motion. No continuous video or full-speed quality claim. Daylight reveals the roll, dark hem and sway relative to the torso. Direct sun blows out the pale mannequin. Needles obscure some views and the moonlit silhouette all but disappears behind a branch. The logged sub-centimeter offsets alone cannot prove that a loose strap reads on screen.
- Across that route 64 candidate contacts, wetness peak .689 and final .629. Samples near four seconds in each profile follow.

| Profile | Speed cm/s | Local rain | Pack wetness | Webbing offset cm |
|---|---:|---:|---:|---:|
| Morning Stillness | 430 | 0 | 0 | .10 |
| Golden Coast | 760 | 0 | 0 | .72 |
| Passing Squall | 430 | .580 | .184 | .64 |
| Ocean Tempest | 430 | 1 | .567 | 1.02 |
| Moonlit Waters | 0 | 0 | .654 | .18 |

### Earlier E01 counter breakdown

PASS EmbodimentAudit.py on Profile(20261216_212544) then Profile(20261216_212455), using Tools/FrameAudit.py, discarding five frames at each end. Scope medians in ms, 522 stock and 515 E01 samples. Whole-view draws include the world. The two runs cover the same inputs at slightly different positions because the pawn accelerates differently. Costs overlap and must not be summed.

| Scope | Stock | E01 |
|---|---:|---:|
| Character movement, game thread | .2128 | .1954 |
| Animation, game thread | .1638 | .1492 |
| Parallel animation evaluation, total task time | .5090 | .4599 |
| Skinning scene extension, render thread | .1096 | .1017 |
| Skeletal mesh component ticks | 1 | 1 |
| RHI draws | 240.5 | 239 |
| RHI primitives | 735027 | 735027 |

The E01 comparison excludes the optional gear, materials and follow camera. One run per condition, capped near 60 Hz. No performance gain inferred. No isolated foot IK, hair or cloth physics cost measured.

### New trial on Core's 145 cm base

PASS Trail-ViewMaterial on 68887228720753f5d881cf3411c6b57bc825e715, separate M_CoastalView saved by EmbodimentLayers.py with -AuthorTrailCloth -AuthorCoastalView. Asset commit 4800373c2b93d681d8b5969e6e50762b4a0f73c9. The compiled character code for these trials is ed0d3b5.

PASS Trail-faces-c on 6888722 with all four trial switches, the same time sequence, and a clearer side angle at night. The near-view material was present locally but unused. ScreenShot00025–00049 show the second pass. Each face checked FabricWetness on the dynamic body material and the relative pack transform. Wetness near four seconds was 0, 0, .184, .565, .654. Peak .689 and final .629 with 68 candidate foot contacts. Webbing offset reached 1.05 cm at the tempest sample. The blue jacket, dark legs, chestnut boots and green roll read well in the rain. Sunlight still clips highlights, branches cover part of the squall, and the dark side view shows the featureless head. These were third-person observations. Camera yaw, stride phase and exposure can differ by run.

- PASS Trail-stride-c at 4a0070a09a60d0005980318dc2f46c9bbc201ce2. On the flat course, four 3-second sprint lanes at 760 cm/s, sampling the last 2.3 s. Cadence off, on, on, off. Both 1.00× laps returned a low-toe median of 198.3 cm/s, both 1.18× laps 75.1 cm/s. Pooled p90 fell from 476.5 to 299.7 cm/s (191 and 184 observations). Both adjacent toe heights had to be below 9 cm. This is actual horizontal toe travel, including some swing. Sliding persists and frame samples within a stride are correlated. Enhanced Input Gamepad_LeftY injection at .10, .55 and 1 produced 0, 188.1 and 430 cm/s, with a full stop after release.
- PASS Trail-pair-c on the same test head. Two single-process PIE worlds on loopback. Both saw the same terrain and gear, one presence and stride component per copy and a dynamic layer material. Client-only hiding of normal body and pack was observed on four checks. Client movement on the server 1473.3 cm, final discrepancy 0.0 cm at log precision. Host and peer camera gaps 325.1 and 72.5 cm. All five graphics levels restored. This checks the stock local hiding path, excluding the optional first-person follower. It supplies no evidence of cross-process replication of an appearance choice.
- PASS Trail-water-c at 4a0070a. All four rock probes passed. Boots read .259 while the upper pack was still at 0 on entry. The course crossed 120 cm depth and Core recovered the pawn after a measured 149.5 cm at the recovery check. Peak X 7510.19 cm. At return boot wetness .981 matched the dynamic material, upper fabric .589. Final X 6694.12 cm, feet 36.84 cm above mean water. No movement response to clothing state.
- FAIL Trail-framing-c at 4800373. While previewing 390 cm, shoulder offset failed to persist and the first jump stayed in third person. The test issued editor property notifications against a live Blueprint component. Test-only setter change in 4a0070a suppresses those notifications and avoids retaining a reference to a changing vector.
- FAIL Trail-view-d at 4a0070a. Eye height and four switches passed individually. The shoe did not move across the required span with the source mesh hidden. ScreenShot00050–00060 also expose a hollow chest from the initial 12 cm forward offset. These frames are rejected.
- PASS Trail-framing-d using the compiled ed0d3b5 code and 4a0070a scripts. Corrected writes retained the shoulder preview and both V releases. Arm distance eased from 325 to 390 cm at +30 cm shoulder, reduced motion snapped to 425 cm and clamped −72 to −55 cm. Reset restored 325 and centered the view. Camera compressed to 128.28 cm at the rear wall. Walk and sprint stops were 24.08 and 42.17 cm. Both 127.53 cm jumps landed, first-person gap 72.5 cm and third-person gap 325.1 cm. Stairs, slope and blocking wall passed at X 3844.7 cm. This tests the Python application of the native return values, not a merged controller.

### Combined shore cost

PASS Trail-plain and Trail-cost at 4a0070a. Grounded at X 6585.5 cm and 6583.0 cm respectively. Both switched views at the coast and narrowed 90° → 45° → 90°. Matched standalone editor setup and Balanced route. Single run each, first E01 then all four trial switches. FrameAudit.py and EmbodimentAudit.py, five frames trimmed at both ends. The new first-person follower was disabled. The sprint profiler stops before the inspection sequence.

| Metric | E01 • 220927 | Trial • 221103 |
|---|---:|---:|
| Frames | 506 | 515 |
| Mean / 1% low Hz | 58.92 / 27.95 | 59.99 / 59.36 |
| Frame median / p95 / p99 ms | 16.667 / 16.697 / 26.795 | 16.667 / 16.677 / 16.716 |
| Over 33.3 / 50 ms | 2 / 1 | 0 / 0 |
| Median game / render / GPU ms | 8.63 / 6.76 / 5.52 | 8.17 / 6.70 / 5.84 |
| Median animation / parallel animation / skinning ms | .187 / .567 / .117 | .184 / .539 / .109 |
| Median RHI draws / primitives | 239 / 735027 | 255 / 802503 |
| Peak physical / local GPU MiB | 3919 / 2539 | 3941 / 2539 |

The whole view gained 16 median draws and roughly .32 ms median GPU time. E01 had a 62.68 ms outlier. The difference in 1% lows cannot be attributed to this character. Background load, heat, power and dynamic resolution were not independently controlled. Test the simpler LOD sooner at distance and repeat on integrated builds before choosing a default. None of these counts isolate the pack or character materials from the landscape.

### Visible owner body

PASS native build Trail-build-e at 8ca6e3ef84be60fee7c3b762a2ec99e772260867. When the local owner follows a hidden pose, the gear component requests AlwaysTickPoseAndRefreshBones until exit. Teardown restores the previous animation evaluation setting when the trial still owns it. The eye projects forward 30 cm along yaw, clamped 4 cm inside the template capsule. The original camera, collision profile, first-person controls and player body stay with the same character.

PASS Trail-view-e for the functional checks. Eleven samples, four toggles. The eye held 72.49 cm above the capsule center from +25° to −83° pitch. Walk, sprint and jump exposed posed hands, legs and boots. The left toe moved 142.3 cm relative to the capsule along the course axis and matched the source within 0.5 cm in the sampled walk and sprint frames. The proxy had owner-only rendering, no shadow and no collision. On return to third person the proxy was gone and the mesh evaluation option had its original value. ScreenShot00061–00071 include the two returns to third person. The broad hollow chest is gone, but there is still a thin clipped opening at the bottom edge during the steep −83° walking sample. Keep the body trial optional. This route does not cover every gait, turn, FOV, narrow wall or motion-sickness concern.

### Combined Core revision

Embodiment branch integration d1921540560823d462ee934242454b795c590d53 includes the published bb334cbdefd6bb83db82c64f3c99012eba464794 controls, field book and daylight grading. Core's main checkout was untouched. The diff from that base consists exclusively of the two assigned character roots and this return. The older camera and timing trials above retain their original revisions.

PASS Trail-build-f for Win64 Development Editor on d87dccf9b050290c6baafaac5fe310a3dfc11a47. PASS Trail-fit-a on that build. The only follow-up asset edit was to the opacity mask on our new M_CoastalView. Verified the exact original SHA-256 before writing, retained the prior version in Git and updated the matching optional authoring source. Near clearance went from 32 to 15 cm, and the rest-pose cutoff from 137 to 143 cm. The following trials use that result, 012afc62ab2f7f6b0b7cd398263088945df42c9f.

PASS Trail-view-f. The 11 samples again passed with the same 142.3 cm foot span, motion, stable eye, owner-only visibility, pose correspondence and restoration checks. ScreenShot00072–00082 show this pass with the field book daylight. Compare the same −83° walking view in 00064 versus 00075. The lower-edge opening is no longer visible in that sample. The sleeve, boot and jacket remain visible. The mask change has not been checked at every FOV or skeletal pose. This isolated preview supplies the local caller, so ordinary first person still hides the owner until Core adds the adapter.

The local Windward.html review under Local links original captures from Saved/Screenshots/WindowsEditor. Do not publish those private captures or raw logs to the source repository.

NOT RUN for a third Five Faces pass under the field book lighting. Shared resource admission deferred the additional editor run. The earlier two runs and the 11 newer camera frames are separate observations.

Core moved to 11f242ceafd8f5aff8ff2604b6e694d5c3d6e01d during testing. Character file ownership is disjoint and SampleEnvironment still has the same signature. NOT RUN on the subsequent beach runup and shared water changes. Core should repeat EmbodimentWade.py and the local pair on that combined revision. Retain the same validated server-time water query.

### Two-player cost

Use the standard Companion.py and `'-MULTIHOME=127.0.0.1' -ExpectBalanced -CompanionTest -PairAudit -csvGpuStats -csvCategories=GPUMem` on both runs, adding the four trial switches only for the second. The earlier gear presence check remains separate from performance captures.

NOT RUN for matched pair timings. The shared window was unavailable. The earlier functional pair check passed.

### Test recipes

Use the common unattended flags above plus the four trial switches, unless explicitly comparing the baseline. The scripts under Content/Python are inherited from Core.

| Procedure | Extra flags | Required evidence |
|---|---|---|
| EmbodimentFaces.py | -FaceControls -ExplorerShots | Five real material samples and motion captures |
| EmbodimentFraming.py | -ExplorerCourse | Local preview, shoulder reversal, reset and course completion |
| EmbodimentStride.py | -ExplorerCourse | Four timed sprint laps and simulated analog response |
| EmbodimentView.py | -ExplorerBody -ExplorerShots | Same pose, owner-only visibility, stable eye and return to third person |
| EmbodimentPair.py | -CompanionTest '-MULTIHOME=127.0.0.1' -ExpectBalanced | Both the character visibility and Core pair passes |
| EmbodimentWade.py | -WadeTest -RockProbe | Damp boots on dry return and Core recovery pass |
| PIE.py | -HorizonTest -ShoreWalk -BalancedRoute -InspectTest -FrameAudit -csvGpuStats -csvCategories=GPUMem | Compare E01 and trial without capture flags |

## Connection for Core and Wayfinder

1. Keep the existing installer on all roles in AIsland::AttachExplorer. Use the same world and template filters. If opting into presentation, register one UExplorerMotion and one UExplorerGear per walker outside dedicated servers. Follow the idempotent checks in UEmbodimentTrial::ObservePawn. For a shipping candidate, use explicit cooked references to the chosen assets through game-owned defaults or an appearance data asset. The editor flags and paths are insufficient for cook inclusion. Set PackMesh and LayerMaterial before registering. Leave NearMaterial unset unless approving the local body and its masked material. No package was created by this track.
2. In Horizon.cpp include Character/ExplorerFraming.h and Engine/LocalPlayer.h. In AHorizonController::PlayerTick, inside `Walker == Current.Get()`, before its existing return and after local input, use the following proposed adapter. Keep the original CameraOffset cached at possession, the controller's V toggle, owner hiding, lens and collision probe. Avoid writing this when viewing an unrelated photo target.

```cpp
if (IsLocalController() && Camera.IsValid() && Boom.IsValid() && GetViewTarget() == Walker)
{
    if (auto* View = ULocalPlayer::GetSubsystem<UExplorerFraming>(GetLocalPlayer()))
    {
        const auto Frame = View->Follow(Walker, FollowDistance, CameraOffset, FirstPerson, Delta);
        Boom->TargetArmLength = Frame.ArmLength;
        Boom->SocketOffset = Frame.SocketOffset;
    }
}
```

3. Wayfinder's camera page in WayfinderOptions.cpp at bb334cb already offers lens, blur and daylight exposure. Add labeled distance (150–600 cm, default supplied by Core) and shoulder (−55…55 cm, centered at 0) rows with current values. Use CurrentFraming, PreviewFraming and ResetFraming. Reuse the local ReducedMotion preference. Restore the prior values on cancel. Include the two fields in the local preferences codec with missing fields mapped to defaults only after versioning. No new shortcut or journey data. UWayfinderLens keeps FOV, depth of field, exposure and blur. Keep the remapping and key labels on Core's current bindings. Test left/center/right, reduction, reset, re-possession, close wall, inspection and return from photo mode on each player independently.
4. CoastSound.cpp already checks splash versus tread and varies pitch near the beach. Keep that path during the contact trial. If Core switches, use one validated contact source within Listen with distance fallback during hidden or skipped updates. Clear the distance accumulator when switching. Never play both for a step. Inspect audio at walk, sprint, wet sand and the wade boundary. Audio was disabled for these timed trials.
5. Keep interaction UI unavailable until authored actions, cancellation and Core-validated intent exist. No compatible dedicated gestures were found in the local unarmed set. A per-player action needs a valid grounded pose, an explicit start timestamp, exit on movement or loss of owner, and a valid completion or cancellation event. Any paired action also needs both players' affirmative consent and independent cancellation.

## Rollback and pending acceptance

Omit the trial switches and the proposed Follow caller. Leave the production E01 installer intact. If integrated using defaults, clear the optional references and remove the motion and gear installers together on all peers. Disable the camera adapter first. The material cleanup restores slots still owned by the trial. No save migration, key reset or map changes. Revert only the scoped changes if removing the source. Keep the known working build.

NOT RUN for Wayfinder menu navigation with the proposed camera adapter, physical controller, human comfort review, anatomical clothing or hair simulation, save travel with the trial enabled, standalone packaged smoke, separate processes, LAN or internet. Core owns combined regression, Fidelity/Optimization dispatch and single-worker publication. No owner acceptance inferred.
