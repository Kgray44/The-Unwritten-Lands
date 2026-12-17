# The Field Camera · Windward trial

Base 8212cf43c98d524dbdc54c1f53f334d84fec686d on codex/field-camera. Design #42 at c5dc0b52f1fb87f381e0263702d0dccdf535c311.
Ownership is Source/UnwrittenLands/Equipment including tests, Content/UnwrittenLands/Equipment and this return. No default activation, package, world edits or profile migration. Use the primary UnrealLease.run with role fieldcamera and separate build and editor admissions. Allow 24 GiB C and 2 GiB D per phase, including receipts. Local High template, Core LFS assets, UE 5.9.0 CL 61469031, VS 2022 14.44, SDK 26100.

First route with -FieldCamera in the editor on L_Windward. Walk, C, raise with Inspect, compose, left click, verify the local PNG, lower, C, walk. Repeat from V. Test interrupted raise, conflicting remaps, menu, quick O, P and travel. Remove the flag for baseline. Core alone selects defaults and publishes.

## Integration requests

- Free Gaze FG08 now exposes a local lease keyed by pawn and generation. Accept, update and release an eye view, report ready and effective horizontal FOV. Apply photographic settings to the transient final view after everyday preferences. Preserve the latest V intent. No shared spring-arm writes. Until combined review use a mutually exclusive stock trial.
- Core, please install the replicated component only on admitted authority walkers. Route Inspect context before stock inspection, dispatch recovery before teleport and grant a scoped clean HUD frame through Photograph. Keep O and V. Register equipment actions in Keybinds with Wayfinder conflict handling before promotion.
- Embodiment, consume two world-space hand targets and equip/raise weights after locomotion. Retain sole skeleton, cloth and gesture ownership. Reject conflicting gestures. The trial has no mandate to edit the character assets.
- Wayfinder, retain ownership of settings, focus and the numeric ScreenShot PNG album. Request a release on menu open and a versioned optional capture record callback. No journal migration or separate directory.
- Living Lens, consume actual view, intended horizontal angle, output dimensions and bounded capture intent. No pinning or high-resolution admission in the stock trial.

## Editor trial controls

Launch the branch's UnwrittenLandsEditor with the project and `-FieldCamera`, then start PIE on L_Windward. Use `-WayfinderSkipFront` to skip the existing arrival menu. This flag is an experiment on the UE editor target only. Neither the map nor the packaged controls are changed.

| While walking or holding | Action |
|---|---|
| C or D-pad up | Equip or stow |
| Inspect (default RMB) or left trigger | Raise or lower, toggle by default |
| Backspace or gamepad face right | Lower |
| V | Stock experiment exits the finder to third person. With FG08 the coordinator retains the latest requested perspective until release |
| P, H, O, F10 | Ordinary clean view, help, quick photograph and menu |

| In the finder | Action |
|---|---|
| Left click or right trigger | Save an ordinary local PNG through Core |
| Wheel or D-pad horizontal | 5 mm focal steps, 24–200 mm |
| Right Shift or right shoulder with a step | ±⅓ stop exposure bias, capped at ±5 EV |
| Left Ctrl or left shoulder with a step | Aperture in third stops, f/1.8–16 |
| F or gamepad face left | Center visibility ray, retain previous distance on a miss |
| Z / X | Focus closer or farther |
| End | Scene white balance, 3200 K, 5600 K, 7000 K |
| Home | Reset optics |
| Tab or gamepad face top | Brackets, minimal, finder off |
| Insert | Thirds grid |
| M or D-pad down | Toggle local shutter sound for this possession |

Use the normal field menu's Photography album for optional review and field notes. Field actions yield to existing rebound physical keys. Right Shift avoids the default sprint key. The trial reads Wayfinder's reduced motion, scale, high contrast and initial grid. Tune field keys and grip defaults via UHandheldDefinition. The full Settings UI still requires the shared registration above.

The lens uses 36 mm horizontal sensor width, 2 atan(18 / focal length) and native viewport aspect. This is an optical angle, not a percentage. Positive bias is additive on the transient view. UE 5.9 desktop exposure multiplies by 2 raised to the bias in PostProcessEyeAdaptation.cpp. Depth of field depends on post-processing quality. No meter reading, simulated shutter duration or ISO is claimed.

The stock trial handles its temporary eye through ToggleView. When FreeGazeCamera.h is present at compile time and both flags are set, only the coordinator can grant the eye. The instrument never moves the player or writes spring-arm state. Grip fitting is an isolated editor test adapter for the current skeleton. The production pose must come from Embodiment. The instrument assets are original, editable static mesh and material assets under Equipment. FieldInstrument.py refuses replacement.

The shutter tags the owning HUD frame and waits for that exact game viewport before calling Photograph. The readback and file write remain Unreal's stock synchronous path. One bounded asynchronous check validates PNG structure, dimensions and decoding before success. Stowing or interruption invalidates feedback. Once committed, a photograph is never deleted on cancellation. The test rejects split-screen output and HDR. Ordinary O remains unchanged. High-resolution capture, temporal integration and automatic exposure programs are absent.

## Validation

Always use the primary Tools/UnrealLease.py under the fieldcamera role from this branch's worktree. Resolve the local project, installed engine and script to absolute paths. Tools/Setup.ps1 installs the template content. Tools.LocalOutfit.install verifies the existing local tunic and boots against Core's hashes before copying to the ignored Tailor folder. These bindings remain private. Use existing LFS objects. No changes to the map, player settings, default project or shared controller are needed.

1. Run the ordinary Development Editor build with the project, -MaxParallelActions=4 and -NoHotReloadFromIDE. For each dedicated offscreen editor phase use -unattended -RenderOffscreen -NoSound -NoP4 -NoLiveCoding -NoRestoreOpenAssets -WaymarkTest -WayfinderSkipFront, a distinct log, and a single quoted argument `-ExecCmds=py <absolute script path>`. Use the scripts under Source/UnwrittenLands/Equipment/Tests. Treat any deferral, traceback, assertion, missing PASS or contended receipt as unqualified. Exit code alone is insufficient.
2. FieldWalk.py with -FieldCamera. Add -FieldEvidence for diagnostic stills, -FieldOptics for six real lens outputs and menu recovery, -FieldFaces -FaceControls for all five profiles on transient Windward, or -FieldFailure for a missing asset, temporary equipment remap and double interrupt. Run -FieldShore separately on Windward to check ordinary Inspect, wading, deep water recovery and walking back inland. Require GENESIS_RETURN alongside FIELD_SHORE PASS. The test positions the PIE walker on dry sand before walking into the water. It does not exercise short-distance returns. Both extra routes are unverified. The diagnostic stills intentionally contain UI. Distinguish them from the FIELD_PRINT shutter frames using the log. Run `python -B Source/UnwrittenLands/Equipment/Tests/AuditFieldWalk.py <log> Saved/Screenshots/WindowsEditor` to match the field shutter receipts with Wayfinder PNG structure, dimensions and distinct hashes. Inspect those files for HUD leakage. The simulated audit tests pass and both failed editor logs are rejected. CheckFieldPrints.py accepts the six lens PNGs in route order. For a combined build repeat with -FreeGaze when Core enables it.
3. FieldPair.py with -FieldCamera -CompanionTest and the single intact argument `-MULTIHOME=127.0.0.1`. Requires two local PIE worlds. Test each direction, then verify both driver shutdowns. Shared-process PIE uses the same developer screenshots directory. It cannot prove separate private storage across installations.
4. FieldTiming.py with -FieldTiming -csvGpuStats -csvCategories=GPUMem, first without and then with -FieldCamera. Run only in a quiet matched window. No shots, fixed clock, package or competing renderer. The four candidate windows cover inactive, held, finder and restored still views. Use Tools.FrameAudit.capture and summary on the completed native CSVs. Keep raw command metadata private. The finder changes projection and scene content. No direct attribution of a frame-time difference to camera code.
5. Offline tests use MSVC C++20 for FieldMechanismTest.cpp and Python for TestFieldInstrument.py. These are source tests only.

## Integration status

Initial Core was 8212cf43c98d524dbdc54c1f53f334d84fec686d. Refreshed the trial with b99563c8dac09db41eb10beaaf9f188276d832f5 including Twill. Core accepted the handoff contract in 6950b58. For the local owner, OnFieldPrint delivers a versioned FFieldPrint only after verified decode. Its ID, filename, final projection and optional weather fields are available to Wayfinder. No sidecar or permanent metadata store is created here. OnFieldViewIntent carries current and requested projection, dimensions, view generation, raising, capture and release. Expiration is 350 ms. No residency lease or additional rendering is assumed.

Visual Fidelity and Optimization reviewed d7ba84f and f6f7345 on the same route. Applied eye-relative presentation, viewport-bound capture, prediction reconciliation, final optical ownership checks and draw-scoped HUD restoration. These reviews were source-only. The stock experiment still lets the existing inspection interpolation run under a held Inspect key. Core needs to consume both edges when integrating and explicitly call Interrupt before short-distance recovery. Ordinary controls remain available with the flag off.

- PASS native authoring in FCInstrument.log. The original mesh has 18,256 and 5,824 triangles, with separate editable finish. Geometry checks verify index range, clockwise winding, dimensions, normals and attribute counts.
- PASS standalone MSVC transition tests at 24, 30, 60, 90, 120 and 165 Hz including 300,000 repeated state samples. PASS projection checks for 24, 50 and 200 mm.
- FAIL first compile at 19d580e on the lifetime property macro. Corrected at 2343ef5b1846758ff2777f6d4ab6610b5e72cf0f, PASS FCBuild2.log.
- FAIL FCWalk1.log on 2343ef5, default template fallback. Walk 196 cm then both wrist distances 9.64 and 10.05 cm from prop center in Held. Still Held after simulated Inspect. Added held-edge filtering and installed the hash-checked local garment set for subsequent runs. The first run did not prove the shutter.
- PASS FCBuild16.log at ad69643da1a32ea8743a91342da2483842a1b6bc. FAIL FCWalk16.log with the fitted Wren Ridge Welt set. The route traveled 199.6 cm, started loading SM_FieldCamera and found Stowed when it expected Held. The log lacked key events. Duplicate final press is a hypothesis only.
- PASS FCBuild18.log at a182d24e7c9828db092fde6fb00eff49a24d2b37 on refreshed Core b99563c. Keep the key latched across simultaneous press/release until a neutral sample. FieldEvidence now logs the camera key transitions and phase. The independent idle/held/finder timing fixture, paired PIE fixture and Five Faces route are in Equipment/Tests. No claim of successful calls from their presence.
- NOT RUN on a182d24 for PIE so far. The shared window deferred for other work and then a live player. First next step is FieldWalk.py with -FieldCamera -FieldEvidence -FieldOptics -FieldFaces -FaceControls, a new local FCWalk log and the same primary lease. Check FIELD_STATE and FIELD_EDGE alongside the actual screenshots. Follow with -FieldFailure, paired, recovery and matched clean timing. Core 7da91c2 changes private creek helpers and leaves the consumed camera interfaces unchanged. Recheck in Core before any promotion.

## Shutter feedback

FieldShutter.py synthesizes an original lever, blade stop and spring catch with no sampled assets. PASS local 48 kHz mono PCM generation and replay of the same source, 9,120 samples, 190 ms, peak 20,500 of 32,767 and RMS −27.32 dBFS. The test WAV stays under ignored Local/Audio. An admitted dedicated editor with -AuthorFieldShutter and that script imports SW_FieldShutter once. Refuse replacement. The editor trial resolves the short wave on equip. A missing, looping or excessively long clip leaves the shutter silent. The sound marks a local request only. Verification still precedes saved feedback. Use -FieldSound to check mute on the first walk and re-enable on the second. The keyboard route cannot establish audible playback. This follow-up needs a fresh native build, asset import and playback review. The active game retained priority.

## Physical input and Core handoff

Use -FieldEdges with FieldWalk.py and FieldPair.py for single press and release events. The editor-only FieldCamera.TestKey command requires unattended PIE, WaymarkTest, FieldCamera, FieldEdges and a local controller with this component. It calls the existing controller InputKey path. UE forced-key removal flushes all pressed keys, including modifiers. Repeat without -FieldEdges to compare the forced route before diagnosing either prior failure. FieldEvidence logs FIELD_INPUT and FIELD_EDGE. Confirm shift=1 on exposure wheel presses and ctrl=1 on aperture wheel presses. Add -FieldPad in a separate solo run to exercise the simulated gamepad shutter from third person. This adds one print before any optical series. PASS offline parsing and name coverage of all 26 input keys against the installed engine. NOT RUN native execution.

Core can gate the normal Inspect zoom in both stock and SubmitBase with the local component's ConsumesInspect() while still routing both input edges. After registering C and LMB as the logical equipment actions, call UseCoreBindings(true) on the local component. This consumes the already translated logical events once. Until then the default isolated trial rejects conflicting logical or physical keys. Do not enable the transient definition remap test in shared mode. Call Interrupt() on recovery before teleport. Free Gaze b4703b5 retains the FG08 request, observation and release signatures. Actual shared input registration, camera integration and review stay with Core.

## First playable Windward return

Current editor opt-in milestone at **6ed6395444afbd70cb1f2f9dde6fcfb6f178b379** on the refreshed b99563c base. Changes stay in the two Equipment roots and this return. No changes to main, Core's switches or the launcher. Remove -FieldCamera to roll back. Use the editor trial controls above.

- PASS FCBuild19 at 7356751f478da9c61d5a9e2b5f07aca89665ba19. FCWalk19 reached both shutters and restored movement. FAIL visual review because the near-body hand blocked the scene, and FAIL Five Faces because the test sampled before the 1.8× sea transition ended. Corrected in the next build.
- PASS FCBuild20 and FCWalk20 at 6ed6395. FieldWalk.py with -FieldEdges -FieldEvidence -FieldOptics -FieldFaces -FaceControls on the fitted Windward walker. First walk 196.2 cm, then each perspective restored and another 196.2 cm walk after each stow. V while raised, rapid reversal, menu recovery, P and O passed. Focus miss retained manual distance, ground hit locked at 6.97 m. All five climate profiles settled. World time advanced.
- PASS AuditFieldWalk.py and visual inspection of numbered local PNGs. Finder 00015 and 00018, clean prints 00016 and 00019, optical series 00020–00025, weather 00027–00031, stock O 00032. No private images uploaded. CheckFieldPrints.py measured linear mean luminance 0.289 → 0.397 at +1 EV, red/blue 1.159 → 0.434 at 3200 K and gradient 0.0265 → 0.0055 with near focus and wider aperture at 75 mm. These are relative scene checks. Horizontal angles 39.60° and 26.99°. No absolute exposure calibration.
- 13 distinct verified 1014×550 field prints. Shutter through verification median 94.7 ms, range 90.6–117.9 ms. Includes synchronous engine capture, encoding and writing plus asynchronous validation. No clean walking or GPU cost inferred.
- PASS FCPair20 with FieldPair.py -FieldEdges -FieldEvidence -CompanionTest -MULTIHOME=127.0.0.1. Local listen server, two worlds in one editor. Both directions reached remote raised state with visible prop, 39.60° local against 90.00° observer, independent verification counts and successful stow. Separate prints 00033 and 00034 at 640×482 and 1009×544. Shared test directory. NOT RUN separate installs, LAN, internet and disconnect.
- PASS native one-shot import FCShutter20 with FieldShutter.py -AuthorFieldShutter. Authoring source is project-relative. This asset was added after FCWalk20 and FCPair20, which both used -NoSound.
- Visual Fidelity and Optimization reviewed 7356751 and 6ed6395 against the same route. Restrained translucent guides, corrected draw-only near mesh exclusion and closer first-person hold verified. Distant trees are soft at the existing 5 m reset. Right fingers still bridge the top plate. The paired test checks component flags, not the observer's visual judgment of hand pose. Owner review, physical controls, precise frame costs, persisted metadata, shared Free Gaze integration and release remain open.

## Combined trial preparation

Core main 426ed85ae5e8c1a86b0d2c2b023fbcd017ffc405 now includes its Free Gaze integration. Merged into the equipment branch at abb643034767a6a8152f156fcdbf515286286f9a. No Camera, shared controller or packaging edits by this branch. 6ed6395 remains the verified stock-only checkpoint pending these tests.

- FAIL FCRecovery20 on 018e8398d7d6f7ca4299143b3d549344820c623a after successful missing instrument, transient F remap and double interruption. Its UE Python FKey wrapper followed the edited property instead of preserving C. Copied the value before remapping at 9c9af3881b9d22ba70fd0b0addbcff052b490ce1. No persistent profile writes. Rerun FieldWalk.py with -FieldEdges -FieldFailure -FieldPad -FieldShore -FieldSound -FieldEvidence.
- bd17fa8a4aae3650589ef162b128110e1c0e8aaf starts and resets at 25 m to improve landscape focus. PASS standalone MSVC optics and transition checks. Add -FieldAperture to -FieldOptics for a 75 mm near-focus shot at f/4. Pass this extra image to CheckFieldPrints.py with --focus-only, keeping its other six inputs unchanged. Confirm actual FIELD_LENS values and compare tree detail against 00016 and 00027.
- Initial FCBuild23 lease deferred. Rebuild before trying the refreshed branch. Repeat the stock and -FreeGaze editor trials with identical inputs. For FieldTiming.py include -FieldEdges with the candidate so pressed modifiers and releases go through the same controller as the qualification walk. Keep shots out of the timing window.

## Verified photo details

Press I in the finder to inspect the last verified field print during this possession. The 64-bin graph measures encoded Rec.709 luma. The percentage counts pixels where at least one output color channel equals 255. This does not measure raw sensor clipping or the current live view. It uses the existing worker's decoded BGRA8 pixels and retains only counts. CheckFieldHistogram.py accepts a FieldWalk log and the album directory. Use -FieldEvidence -FieldEdges -FieldHistogram and inspect the second finder and print for restoration and overlay exclusion. PASS standalone MSVC vectors, malformed-size rejection and an independent NumPy comparison of totals, saturation counts and peak bin counts for all 15 previously verified solo and paired PNGs. The morning image had 6,512 of 557,700 pixels at channel maximum. Native overlay and the new worker path need an editor rerun.

19efcf949fdc212a276b5f6591e9e849aaf278d6 associates the latest local print with its exact BLAKE3 image digest. OnFieldPrint delivers the verified record. CaptionForPreview requires the current local pawn, matching numbered filename and matching bytes. The suggested single line omits world identity, coordinates and file paths. The optional Wayfinder.patch applies cleanly with git apply --check against Core 426ed85. Core and Wayfinder own applying and testing this small change to Write about this. A player may edit the caption before Wayfinder stores a note. No new note files or automatic writes, and no on-disk metadata index. Subsequent captures replace the suggestion. Possession changes clear it.
