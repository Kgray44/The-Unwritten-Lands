# Linden · The Wanderer in rain and sunlight

Opt-in character trial in UE 5.9. The character branch starts from Core 034 at 33f2cfb37a1935202a13b0688bb2b5bab5ca6d25. This fitting follows [Ridge](Ridge.md) at c4e8024e949ec363a2a786506c068a8abdaed5ad. It preserves the original [Briar](Briar.md) head, [Willow](Willow.md) skin and hazel irises.

## Play

Use the [Hill bindings](Wanderer.md) on the local installation. Add the following flags to the editor game. Use the same appearance flags for all peers.

```
-WaymarkTest -FaceControls -Embodiment -ExplorerStride -ExplorerOutfit -ExplorerBody -ExplorerExpression -ExplorerBriar -ExplorerLinden
```

Add `-ExplorerRidge` for the private refitted tunic. In stationary third person use `Wanderer portrait`, hold the right mouse button and use `Wanderer pose` for a short smile. Return with `Wanderer follow`. In the solo preview try `Wanderer skin 845944`, `Wanderer eyes 44615b` and `Wanderer hair 824223` for bronze, sea green and auburn. Use `Wanderer reset` between comparisons. [Ridge](Ridge.md#preview-edits) covers combined editing and changes to cut, wind and rain. The preview edits are temporary. For persistent art changes use the native settings on an authored copy. Core owns saves and any project default. Wayfinder owns player-facing menus.

## Material and checks

* 10e1256 adds the optional finish in ExplorerPresence.cpp and the authoring path in Tests/EmbodimentPortrait.py and EmbodimentLinden.py. Use the existing [CC0 portrait inputs](Portrait.md). No new external assets. The single M_LindenFace material in Content/UnwrittenLands/Characters/Portrait references the existing atlas. The local skeleton and bound garments stay private. To author into an empty slot, use `-AuthorWanderer -AuthorLinden` with the portrait script. Keep any existing artist edits.
* `TempleInsetCm` defaults to .52, limited to .64. An intermediate section of each upper temple lock eases closer to the head as clumping increases. Maximum movement from this adjustment is .437 cm dry or .52 cm fully clumped at the default. Roots and free ends keep their previous motion. `LockDiffusion` adjusts the roughness, reflections and normal tilt on hair. A value of 1 halves the tilt. A value of 0 restores the Willow surface with the same inset. The shared rain, sun and wind inputs still drive the existing springs and drying.
* 52493f7 adds finish validation to the play routes and a frontal clearance check to EmbodimentWindwardCutProbe. FAIL for the first 6.8 cm mask threshold under a maximum inward gust. The revised threshold of 7.4 cm checks the position after displacement, at the maximum .64 cm inset. PASS all four combinations of gaze, clumping, cut and gust. The nearest corrected temple sample stayed 6.035 cm from center against the 5.1 cm minimum. Open-eye coverage was 429–435 samples per eye, falling to 333–338 at maximum narrowing and zero at full blink. These are software checks on a frontal projection. The finish selector passed three valid and nine invalid cases.
* 4b0e9ff adds Tests/EmbodimentGlare.py. 0339d7e adds the isolated comparison in Tests/EmbodimentReel.py. The host checks use Python, NumPy and Pillow. Compare the fixed 24 Hz takes only when the weather route, lens, moisture and sampled movement agree.

## December 17 editor checks

* PASS Linden-author and Linden-build requested at 4b0e9ff. The new native material is 45,386 bytes in LFS at a2b9acf8e6dee947daa8ed7d68285b8468fda5df. SHA-256 `7608eb038b6abf1d7dff91d71be690d626aa37827ad7c83a630e4ae83a4f4c05`. The path probe passed on ten portrait assets. The Win64 Development Editor module with 10e1256 C++ has SHA-256 `949e59bfe21cf6e1b4ab74862c324379de5dd1f755fadb968f419eae21a8e998`.
* PASS Linden-face at 0339d7e with Hill. Add `-FittingMirror -PortraitStudy -PortraitPose -ExplorerShots -ExplorerDetail` to the fitting flags and run Tests/EmbodimentWardrobe.py in PIE. Verified active material, three tints, three hair settings, rejected malformed input, reset, perspective return, weather and a six-second smile. Sixteen weather samples. Simulated hair moisture went from zero to .761 and fell to .557 during clearing. The first tempest displacement was 1.723 cm. Lid tension reached .114 and returned to zero.
* Local captures 02286–02314. Compare daylight in 02291, first rain in 02295, storm in 02299 and smile in 02307. At 45° and 69 cm, 02308 is the default and 02309 changes the iris only. Both eyes are open on the retake after the Willow blink. 02310 changes skin only, 02311 hair only, 02312 the cut, 02313 all six controls and 02314 restores the active fitting. The pose moves slightly between frames. The rim light on the right temple is still bright. A raised arc at the part and sharp ends of several locks remain visible.

### Light on wet hair

PASS Linden-movie and Linden-sheen with the same Linden editor module. Requests at 7136160 and f57e509 respectively. The later source-only changes to boot exposure and tests were not in the module. Uncontended runs with no material warnings or logged errors. Run Tests/EmbodimentReel.py with the play flags minus ExplorerBody and FaceControls, adding `-ExplorerShots -benchmark -fps=24`. For the control add `-LindenSheenControl`. Compare both logs with Tests/EmbodimentGlare.py, control first.

* Local motion captures 02315–02626 and control 02643–02954. Both used a .52 cm inset, with LockDiffusion at 1 and 0 respectively. Thirteen matched readings for lens, simulated drift and moisture at one-second intervals. Hair moisture peaked at .708. The camera uses a 45° inspection lens. The silent H.264 copy of the first take decoded 312 frames at 1014 × 550 over 13 s, no drops or duplicates. Fixed-step capture does not measure real-time frame cost.
* Median and peak percentage of sampled pixels with R ≥ 250, G ≥ 240 and B ≥ 210. Crown samples are frames 226–234, 73 × 58 pixels at (491,65). Temple samples are frames 251–263, 38 × 87 at (518,140). Frame indices begin at zero.

| Finish | Crown median / peak | Temple median / peak |
| --- | --- | --- |
| Willow, previous cut | 3.873 / 4.251 | 2.148 / 2.632 |
| Linden, diffusion off | 3.991 / 4.346 | 2.329 / 3.690 |
| Linden, diffusion on | .756 / 2.598 | 0 / 0 |

The matched inset comparison also lowered the median 95th percentile luma in the crown sample from 240.979 to 231.500 and at the temple from 235.503 to 221.483. This measures those fixed rectangles in the final image only. The locks still flare gold outside the selected threshold. Compare 02574 against 02902 for the same camera instant and 02466 for the shadowed cheek and fringe. A few foreground raindrops obscure parts of the portrait. See [the proposed adjustment for Core](Inspection.md).

### Local viewing

PASS initial local gallery with 18 tabs and 170 original still references. Confirmed playback, per-second hair readings, two matching shine takes, the detailed swatches, pose, cut, camera and combined commands, reset, press-and-hold comparisons, deep link to Detail and all images at 1440 × 900 and 390 × 844. The film and portraits use Linden with the earlier Hill tunic. The paired trials and movement frames use Ridge with Willow. The older comparisons are labeled. The viewer generates console commands for the player and does not change the game or save a profile.

## Integration and rollback

The existing material slot and modular wardrobe stay in place. Carry the portrait and referenced texture in any Core-approved cook. Roll back the look by substituting `-ExplorerWillow` for `-ExplorerLinden`. Omit `-ExplorerRidge` to restore Hill. Remove the opt-in flags to use the original production path. No default map, shared controller, input, packaging or world changes here.

The face still uses the fitted mesh and material animation. Hair uses grouped springs and shaped mesh strips. The template body, collar seam and some lock silhouettes still need work. No remote co-op, packaged play or human acceptance claimed.
