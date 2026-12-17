# Ash and Welt · Hair ends and a wet step

Character branch after [Iris](Iris.md) at 4499d5a558b3c85153d1f06b993011e765dcf2e9, through 897dfae779e772e5618331b8832258e06b5d0546, targeting Core 034 at 33f2cfb37a1935202a13b0688bb2b5bab5ca6d25. Same [CC0 portrait sources](Portrait.md), existing atlas, [local clothing binding](Wanderer.md) and UE Geometry Script. Three native assets added in Git LFS. No personal source paths or local rig references found in the new files. No new third-party dependencies, world, input, save, packaging or common controller changes.

## Play

Use a Development Editor checkout with the local fitted clothing and the [Linden setup](Linden.md#play). For the coordinated editor game, use the existing host window with `-game -WaymarkTest -FaceControls -Embodiment -ExplorerStride -ExplorerBody -ExplorerExpression -ExplorerOutfit -ExplorerBriar -ExplorerLinden -ExplorerIris -ExplorerAsh -ExplorerRidge -ExplorerWelt`. Stand still in third person, use `Wanderer detail`, close the console and hold right mouse. Try `Wanderer cut 1.80 0.63 1.42`, then `Wanderer reset`. Use `Wanderer follow` to return. V switches perspective. This is a trial on a separate character checkout. Core still owns any release, default fitting and packaging.

Restore the earlier hair with `-ExplorerRowan` in place of `-ExplorerAsh`. Remove `-ExplorerWelt` for the legacy material or substitute `-ExplorerTrack` for the independent shafts without a height mask. Disable bWetBootsOnPlant to suppress the contact contribution while preserving ongoing immersion. All original meshes and materials remain usable. Do not auto-replace a person's edited asset.

## Changes and local checks

* 329d199 and 295475e. ExplorerPresence.cpp selects the fitted head. Tests/EmbodimentTresses.py and EmbodimentPortrait.py build a separate head from the local prepared buffers with `-AuthorWanderer -AuthorAsh`. Short, narrower forks follow 25 loose clumps. The original cover stays wide under the ear. The normals follow the new guide tangents. No additional spring, material slot or texture. EmbodimentFinish.py, EmbodimentAudit.py and EmbodimentGlare.py distinguish the heads and the Iris surface.
* PASS host Tests/EmbodimentWindwardCutProbe.py. A first pass left 101 and 102 under-ear samples exposed in the two gusts. Preserving the support above the last 4.15 cm below the local origin reduced these to 69 and 76. The earlier Rowan fitting measured 65 and 69. The other three Ash samples were 3, 14 and 0. These are orthographic geometry checks, not frame captures. The final probe checked winding, unit normals, changed normals, pinned points, rising motion weights, eye clearance and blinks. Fifty forks add 900 vertices and 800 LOD0 triangles, with the smallest tip width about .059 mm. These fine ends may disappear under temporal filtering.
* ff569f7 and b9989f3. ExplorerDynamics.h, ExplorerGear.h/.cpp and ExplorerWardrobe.h/.cpp track a maximum footprint and two drying heights. Independent wetness channels feed the optional leather, while the maximum still feeds existing materials. Sustained body water and rain still affect both boots. Existing contact and exposure data supply the heights. No new ray or network channel. The two scalar controls and the height vector update with the existing exposure tick. The shader blends the edge over 4.2 cm centered about 1.3 cm above the measured line, with up to .5 cm of unevenness and a .45 cm reference sole offset. This extra dampness above the water is an artistic allowance for splashing.
* Tests/EmbodimentTailor.py and EmbodimentBootFinish.py create M_TrackLeather and M_WeltLeather in empty material slots using `-AuthorTrackLeather` and `-AuthorWeltLeather` respectively. Both native passes checked all 6,148 vertices per boot at LOD0 and 1,993 per boot at LOD1. Left binds to positive X, right to negative X with 5.79 cm minimum center clearance. No change to SK_HillBoots. To opt in on a Blueprint assign BootFinish and set Use Boot Waterline for the Welt finish.
* PASS MSVC Tests/ExplorerDynamicsTest.cpp, EXPLORER_TEST_MAIN. Per-side contacts, stale samples, disabled pickup, cap, drying and 240 comparisons against the original aggregate. Hair, balance, eyes, contact rates and wetness checks also passed.

## Editor build and assets

All on December 17. Track-build at ff569f7, module SHA-256 `d9fa6f86a00c728be4c05f959f0aae934c0b528670708cd0df3f53c6940d937c`. Welt-build at b9989f302fb31595343dda59782dc9771b0d7a39 includes the corrected Ash normals through the authoring input and the selector. Editor module SHA-256 `9d8ac8458c76bcd0aaa21b59642f6db2fd54b010455dc7c43eac2b2665693238`. The actual normals live in the mesh. Both builds passed under the shared host window.

| Native asset under Characters | Author job | Asset revision | Bytes | SHA-256 |
|---|---|---|---:|---|
| Tailor/M_TrackLeather | Track-author | 997be3f | 27,910 | `349836ea30bae96e815fd0c806b0646ce80fe09a49313b8773750638393ab327` |
| Portrait/SM_AshFace | Ash-author | 4eb9582 | 1,692,993 | `51ce793da25e9964a064445e636394933c66c418005de3d3f2b2d37323d37061` |
| Tailor/M_WeltLeather | Welt-author | 97ce6ea | 28,879 | `a9ffda065d640418730d4f7ddcff361831b3f06f3fc4de137b036db9bcd108e5` |

## In-game inspection

PASS Ash-face at b9989f3. Tests/EmbodimentWardrobe.py with the [Rowan inspection options](Rowan.md#play-status), substituting ExplorerAsh for ExplorerRowan and adding ExplorerIris. 03436–03464. 32,444 and 9,499 source triangles. SM_AshFace checked at runtime, the active Iris material and the 69 cm and 99 cm commands passed. Peak hair wetness .761 and .557 after clearing. PASS Tests/EmbodimentIris.py on all fourteen open eyes, including both iris tints and original look restored. The daylight and storm views show finer strands around the jaw. In profile, the exposed front curls still have angular turns. The 1.80 cm setting extends the tips towards the collar. Bright sun can still overwhelm the parting.

## Creek crossing

PASS Track-control and Track-wet at 997be3f, 03116–03123. The earlier material wets most of the shaft together, even on the first shallow contact. The help text also overlaps the sole in that take. The Welt pass changes the height mask and the clean camera framing.

PASS Welt-wet and Welt-control at 97ce6ea with the b9989f3 module, 03465–03468 and 03469–03472. Run Tests/EmbodimentCrossing.py with `-Embodiment -ExplorerStride -ExplorerOutfit -ExplorerExpression -ExplorerBriar -ExplorerLinden -ExplorerRidge -ExplorerBody -CreekReview -benchmark -fps=60 -ExplorerAsh -ExplorerIris -ExplorerWelt -CreekLens -ExplorerShots`. Repeat with `-NoPlantPickup`. Compare the control and candidate logs in that order with Tests/EmbodimentPickup.py. Both runs crossed from 525 cm back with seven plants, three in water, and stopped at 495.04 cm past the reference. Peak response rose from .7688 to .8079.

| Time in seconds | Left | Right | Control, both | Left / right height in cm |
|---:|---:|---:|---:|---:|
| 0.8000 | 0 | 0 | 0 | 0 / 0 |
| 1.0167 | 0 | .1800 | 0 | 0 / 6.440 |
| 1.4500 | .6927 | .7457 | .6927 | 24.123 / 24.123 |
| 2.6500 | .7238 | .7606 | .7238 | 23.342 / 23.342 |

The first right plant at .9667 s preceded body immersion. The shader input changed at .9833 s. The bank hides most of the heel. In the 1.0167 s capture, the median difference across mean RGB values in the right boot patch x 502–516, y 371–381 was −1.33 on an 8-bit scale, compared with +.33 on the upper shaft at x 517–545, y 265–281. The first splash is visually faint. Small lighting and temporal changes between takes limit this comparison. The recorded per-boot values are stronger evidence of timing than the pixels. The height uses the rest mesh, so deep ankle bends can tilt the boundary.

## Recorded play in motion

PASS Ash-film at 97ce6ea, raw shots 03473–03784. Use Tests/EmbodimentReel.py with the same Hill outfit flags as Iris-movie, `-Embodiment -ExplorerStride -ExplorerOutfit -ExplorerExpression -ExplorerBriar -ExplorerLinden -ExplorerShots -benchmark -fps=24 -ExplorerAsh -ExplorerIris`. The earlier take at 997be3f uses ExplorerRowan and the ff569f7 module. The new take uses the b9989f3 module. These are separate play sessions, with the same Iris finish, 45° lens, 1 → 3 → 1 weather changes and matching drift and hair moisture at all thirteen one-second samples. The peak was .708. The local H.264 replay decoded to 312 frames and 13.000 s, no duplication or drops. No synthesized frames. Fixed-step playback does not measure live rendering speed.

PASS Tests/EmbodimentFringe.py at 897dfae on Iris-movie and Ash-film. Passing the same reel twice was rejected. Fixed rectangles over frames 151–159 (storm) and 251–263 (returning light) include moving background and raindrops. The columns below give median area below 52/255 luma and the median frame-to-frame change in luma averaged across each patch. The lighter silhouette is visible at the tips. Temporal changes went in both directions.

| Region | Rowan dark area | Ash dark area | Rowan change | Ash change |
|---|---:|---:|---:|---:|
| Left in rain | 38.22% | 33.64% | 21.40 | 21.68 |
| Right in rain | 40.77% | 36.06% | 15.78 | 14.21 |
| Returning sun | 43.80% | 40.68% | 30.96 | 28.80 |

PASS Tests/EmbodimentGlare.py. The median near-white fraction on the crown was .685% and .638%. It was 0% in the temple window on both cuts. The warm gold patches and black bands around the sunlit temple in 03732 remain obvious well below the near-white threshold. Inspect that frame when adjusting the normals along neighboring cards.

## Real-time cost

PASS Tests/EmbodimentAudit.py with `--ash --logs`. Same 97ce6ea tree, module and Iris finish. Iris-cost used Rowan (084257), Ash-cost used Ash (084333), local December 17 CSV times. Run Tests/EmbodimentFacialCost.py with `-Embodiment -ExplorerStride -ExplorerOutfit -ExplorerExpression -ExplorerBriar -ExplorerLinden -FaceControls -PortraitCost -csvGpuStats -csvCategories=GPUMem -ExplorerAsh -ExplorerIris` or substitute ExplorerRowan for the control. One stationary subject at 84 cm, 45° FOV, Hill tunic, legacy boots, no screenshots or benchmark clock. The shared window released uncontended on both runs. 171 measured frames per run, 2.85 s, 60 Hz cap. No measured frame over 33.3 ms. Values in ms except where marked.

| Whole editor scene | Rowan median / p95 | Ash median / p95 |
|---|---:|---:|
| Frame | 16.667 / 16.677 | 16.667 / 16.677 |
| GPU | 8.410 / 9.199 | 8.405 / 9.289 |
| Game thread | 7.518 / 8.747 | 7.716 / 8.775 |
| Render thread | 7.528 / 8.855 | 7.734 / 8.629 |
| Hair scope | .0152 / .0211 | .0157 / .0218 |
| Cloth scope | .3829 / .4620 | .3850 / .4462 |
| Animation, exclusive game thread | .2316 / .3013 | .2323 / .2812 |
| Physical used, MB | 4082.19 / 4085.68 | 4076.14 / 4079.58 |
| Local GPU memory, MB | 4755.36 / 4755.36 | 4755.61 / 4755.61 |
| Draw calls | 295 / 299 | 295 / 299 |
| Primitives drawn | 1,258,498 / 1,258,504 | 1,260,098 / 1,260,104 |

The GPU medians differ by .005 ms, while the candidate p95 is .090 ms higher. Neither delta establishes a speed change. Local GPU memory has 169 samples per run. The profile omits the new leather and does not isolate a shader or the cost of the additional hair triangles. Repeat in reverse order, record actual render dimensions and include movement and several characters before drawing wider conclusions.

## Combined outfit on the trail

PASS Ash-road on bbd581e with the [Elm editor module](Elm.md), released uncontended. Use Tests/EmbodimentWardrobe.py with `-Embodiment -ExplorerStride -ExplorerOutfit -ExplorerExpression -ExplorerBriar -ExplorerLinden -ExplorerShots -FaceControls -benchmark -fps=24 -CheckExplorerMantle -ExplorerRidge -ExplorerAsh -ExplorerIris -ExplorerWelt`. 04097–04146. The script checked the Ridge tunic, active Ash mesh, Iris material, boot socket alignment and clothing motion. The separate creek test above covers the Welt parameters. The full outfit at 04111 shows the chestnut hair, layered tunic, belted waist, cape, high boots and gloves. Alternating bands on the sun-facing hair and stiffness at the top of the mantle are still visible.

The route selected all five weather presets in order. It recorded 50 frames, 3,929 cloth steps, 69 checks and 69 contacts, maximum pitch 4.52° and roll 3.53°. The cloak hem wetness peaked at .499 and ended at .465. This test switches profiles quickly, so it does not show a full drying cycle.

## Local preview

PASS the local comparison at desktop and mobile widths, 23 tabs, 224 frame references. Playback, seek, press-and-hold comparisons, moisture and pupil displays, magnification, color commands, hair controls and reset passed. The opening detail frames, Ends, Squall, Clothing, On the trail and the film use Ash. [Temple](Elm.md) compares the two lighting treatments. The other studies include earlier fittings as labeled. The comparison generates commands for the solo game. It does not write character settings. Keep captures, the gallery and the preview launcher local.

PASS AshCheck20261217-090229 at bbd581e, 24.2 s shared window, released normally with no contention. The local launcher used `-game -RenderOffscreen -unattended -NoSound -seconds=8` with the Ash, Ridge, Iris and Welt trial. The engine reported the four assets loaded and both ExplorerMotion and ExplorerWardrobe on the live third-person pawn. Interactive use omits the unattended switches. This smoke test checks startup. The camera commands were exercised in the separate PIE inspection above.

NOT RUN the fixed-cut Linden versus Iris real-time baseline. The host deferred that additional comparison before startup. NOT RUN remote co-op, human review, packaged smoke or release integration for this fitting. Preserve the earlier launcher and working build. Core can wire the validated component selections and arrange any private binding or packaging work. Wayfinder retains interface ownership.
