# Windward field trial · Embodiment

[Physical Presence](README.md) shipped to Core in [#2](https://github.com/Kgray44/The-Unwritten-Lands/pull/2) at 2735eed87a146fd87eff81ab7043207cd2f9e5e5. Core merged it in eeabf60 and installed it on template walkers in 4898afd172a28ce40ec24f17059dee55f6844678. That is the baseline for [#4](https://github.com/Kgray44/The-Unwritten-Lands/pull/4). Core now installs E01 even with no flags, except on the isolated course. Earlier E01 measurements and the old 58 cm water test are historical. For the new ordinary shoreline run, use the 145 cm limit from this base.

## Try the trail version

Build UnwrittenLandsEditor for the isolated branch with the normal UE 5.9.0 High template setup. Launch the editor with `-Embodiment -ExplorerStride -ExplorerPack -ExplorerLayers`, then play L_Windward. Walk with WASD, sprint with Shift, jump with Space, change views with V and hold right mouse to inspect. The four flags select an editor trial, never a packaged feature. Leave off the last flag to see the template materials. The pack, fabric and stride are individually optional under `-Embodiment`. The framing and first-person body trials also require a local Follow caller, supplied in the isolated tests below.

## What changed

All source is in `Source/UnwrittenLands/Character/`. UEmbodimentTrial in ExplorerPresence.cpp adds optional components to the existing BP_ThirdPersonCharacter after finding or installing E01. The game world, shared input, controller, save and network contracts remain under Core. No default replacement of user-edited assets.

- **Motion and footing, E02/E04.** ExplorerMotion.h/.cpp sample velocity in character space, acceleration, ground state and filtered slope from the movement floor. Post-physics ball joints lift at 13 cm and touch down at 7 cm over the local support plane. Skip hidden owners, stale poses, higher LODs, falls and stationary poses. `OnFootPlant(bool bLeft, FVector Position)` supplies candidate contacts. No new traces or second pelvis solver. The original ABP and Control Rig remain in charge of pose and IK. The floor plane is approximate near stair edges and cannot measure support under each sole. Above 500 cm/s the in-place unarmed graph can ease up to 1.18× playback, releasing on takeoff, crouch, root motion or montage. This changes whole-graph timing and remains experimental.
- **Perspective, E03.** ExplorerFraming.h/.cpp expose one transient profile per local player. Shoulder and follow-distance adjustments ease while normal input, collision, zoom and view switches stay immediate. Reduced motion snaps the preview. The optional first-person follower shares the existing skeleton pose, excludes the head and near-eye surface, and has no collision or independent animation graph. Its socket correction keeps the eye above the capsule when looking down. No automatic bob or replicated preference.
- **Outfit and gear, E05/E07.** ExplorerGear.h/.cpp fit a removable daypack at spine_03 using the reference pose. The pack has no overlaps, navigation or collision, and culls at 60 m. Waxed canvas, roll, pockets, webbing, leather trim and stitch details use original geometry and a vertex-color material. Static LODs contain 8,424 and 1,200 triangles. Storm blue, charcoal and chestnut layers use rest-pose coordinates on the High mannequin. These are fabric, boot and glove material zones on existing geometry. Hard body panels and the featureless face remain visible. No physical garment layers, hair, skin or new human mesh.
- **Exposure, E06.** Gear samples Core's `AIsland::SampleEnvironment(Here)` about ten times per second while ready. That API checks FloorAt and obtains synchronized seconds, WindAt, GustAt, RainAt, WaterAt, GroundWetness and ClimateAt. It owns height and swell evaluation. No separate ElevationMetres or SwellAt reconstruction. Invalid samples suspend changes. Ground wetness initializes a new world's fabric. The exact constant-exposure solution in ExplorerDynamics.h uses local rain, default uptake .16/s and drying .02/s. Boot contact starts 3 cm above the sampled surface. Upper-body uptake ramps from 52 to 140 cm immersion. These use the instantaneous surface while Core still owns mean-depth recovery. Delayed GustAt at 180 ms drives loose webbing only, with a 4 cm cap. No cloth physics or gameplay penalty.
- **Shared presence, E08.** The same trial flags on both peers attach matching assets independently. Distant or unseen remote wearers can skip samples. Wetness history is local and can differ on late join. No replicated wardrobe, fake items, shared gestures, or forced interaction. No consent or paired-action protocol was added.

## Native assets and rights

`Content/UnwrittenLands/Characters/` contains the original SM_TrailPack, M_TrailCanvas and M_CoastalLayers assets. Use Git LFS. Tests/EmbodimentPack.py and EmbodimentLayers.py preserve existing assets and are optional authoring sources. Never rerun them over an owner's versions. The pack authoring pass used Geometry Script. Native materials and mesh are editable directly after checkout. No imported textures or extra runtime modules.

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

### Combined trial pending

NOT RUN on the combined build while a player owns the game window. Preserve the prior E01 fallback. The masked near-view material is pending native authoring. Leave NearMaterial unset until the opt-in first-person test passes. The optional scripts and expected checks are:

| Procedure | Extra flags beyond the four trial switches | Required evidence |
|---|---|---|
| EmbodimentFaces.py | -FaceControls -ExplorerShots | Five real material samples and motion captures |
| EmbodimentFraming.py | -ExplorerCourse | Local preview, shoulder reversal, reset and course completion |
| EmbodimentStride.py | -ExplorerCourse | Four timed sprint laps and simulated analog response |
| EmbodimentView.py | -ExplorerBody -ExplorerShots | Same pose, owner-only visibility, stable eye and return to third person |
| EmbodimentPair.py | -CompanionTest -MULTIHOME=127.0.0.1 -ExpectBalanced | Both the character visibility and Core pair passes |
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

3. Wayfinder's camera page in WayfinderOptions.cpp at dc969ee already offers lens and blur. Add labeled distance (150–600 cm, default supplied by Core) and shoulder (−55…55 cm, centered at 0) rows with current values. Use CurrentFraming, PreviewFraming and ResetFraming. Reuse the local ReducedMotion preference. Restore the prior values on cancel. Include the two fields in the local preferences codec with missing fields mapped to defaults only after versioning. No new shortcut or journey data. UWayfinderLens keeps FOV, depth of field and blur. Test left/center/right, reduction, reset, re-possession, close wall, inspection and return from photo mode on each player independently.
4. CoastSound.cpp already checks splash versus tread and varies pitch near the beach. Keep that path during the contact trial. If Core switches, use one validated contact source within Listen with distance fallback during hidden or skipped updates. Clear the distance accumulator when switching. Never play both for a step. Inspect audio at walk, sprint, wet sand and the wade boundary. Audio was disabled for these timed trials.
5. Keep interaction UI unavailable until authored actions, cancellation and Core-validated intent exist. No compatible dedicated gestures were found in the local unarmed set. A per-player action needs a valid grounded pose, an explicit start timestamp, exit on movement or loss of owner, and a valid completion or cancellation event. Any paired action also needs both players' affirmative consent and independent cancellation.

## Rollback and pending acceptance

Omit the trial switches and the proposed Follow caller. Leave the production E01 installer intact. If integrated using defaults, clear the optional references and remove the motion and gear installers together on all peers. Disable the camera adapter first. The material cleanup restores slots still owned by the trial. No save migration, key reset or map changes. Revert only the scoped changes if removing the source. Keep the known working build.

NOT RUN for an integrated Wayfinder menu and Core camera adapter, physical controller, human comfort review, anatomical clothing or hair simulation, save travel with the trial enabled, standalone packaged smoke, separate processes, LAN or internet. Core owns combined regression, Fidelity/Optimization dispatch and single-worker publication. No owner acceptance inferred.
