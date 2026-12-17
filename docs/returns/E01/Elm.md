# Elm · Temple lighting study

Follows [Ash and Welt](Ash.md) at f1cc43409ad6b09ee85d037632403516f8357a3e on the independent character branch. Shared target remains Core 034 at 33f2cfb37a1935202a13b0688bb2b5bab5ca6d25. Same CC0 source, fitted portrait, Iris material, Geometry Script and private clothing bindings as Ash. No new third-party assets, shared gameplay changes or packaging. Keep Ash for comparison and for rollback.

The Ash film at 03732 shows alternating gold and black streaks as the character turns. The earlier test using nearly white pixels missed them. The follow-up isolates the upper locks on both sides. Their shading normals turn partway towards the curved surface of the head. The blend fades at the brow, ear, rear, crown and sharply turned curls.

## Source and host checks

* 78cf36699f93da8242a8577c46f825b92b2f5419. Tests/EmbodimentTresses.py and EmbodimentPortrait.py implement an optional head with the same atlas, UVs, faces, positions and motion weights. The blend is applied when building the asset. There is no additional live spring or shader input. ExplorerPresence.cpp selects the optional mesh only in the trial. EmbodimentFinish.py, EmbodimentAudit.py and EmbodimentGlare.py recognize its name. In the [Ash commands](Ash.md#play) substitute `-ExplorerElm` for `-ExplorerAsh` only after building and authoring. Restore `-ExplorerAsh` to roll back. Core owns any default change.
* PASS Tests/EmbodimentWindwardCutProbe.py across the six cuts. Both Ash and Elm have 22,589 source vertices and 32,444 source triangles. The median angle between 1,257 nearby vertex pairs in the temple band fell from 25.48° to 15.80°. 4,352 normals changed by more than .01 in vector length. Under-ear coverage was identical across all five samples. The probe checked winding, unit normals, eye clearance through gusts and eyelid closure. This says nothing about actual highlights until rendered.
* 3e10e1218915540d14531e102cb469d04777a433. Tests/EmbodimentRenderNormals.py compares the built mesh normals by position, discarding split seams. The matching routine on source data found 2,273 shared locations and 1,419 changed by over 2°. It rejected missing and unchanged samples. The editor test requires `-CheckTempleNormals` after authoring in an empty destination with `-AuthorWanderer -AuthorElm`.
* Tests/EmbodimentGlare.py now measures differences between pixels four columns apart. The 90th percentile for each frame captures sharp light-to-dark transitions. The median of these readings over the sunlit frames 251–263 was 159.27 for Rowan and 158.74 for Ash. On storm frames 151–159 a second rectangle on the moving temple gave 11.63 and 11.42. These are luma differences on a 0–255 scale. The separate mean reading helps distinguish a change in contrast from overall dimming.

## Editor progress

PASS Elm-author on 3e10e12. Asset revision bbd581e75471129d0cebf7584e7eb74fe64803dc. Native asset `Characters/Portrait/SM_ElmFace`, 1,694,858 bytes, SHA-256 `a33497add285d2fc7c281a3569a882f937ed996c0c65fc1d8da108ed6010cb76`. LOD0 and LOD1 source models contain 32,444 and 9,500 triangles respectively. Uses M_LindenFace with the Iris override in the trial. Its only game references in the package strings are the mesh itself and the earlier material. Retain the earlier mesh and local outfit bindings.

PASS Elm-render on 3e10e12. Geometry Script copied the actual static-mesh render data for both LOD indices. At each index both meshes had the same number of rendered triangles. Triangle counts in the built meshes differ from the authoring buffers, especially at distance. Use the measured render counts when estimating cost. This check does not verify when the game switches LOD.

| Render data | Triangles per mesh | Matching temple positions | Changed over 2° | Ash median from scalp | Elm median from scalp |
|---|---:|---:|---:|---:|---:|
| LOD0 | 32,423 | 2,273 | 1,418 | 25.03° | 14.38° |
| LOD1 | 16,222 | 1,265 | 826 | 30.78° | 15.71° |

Normals were measured against the same local ellipsoid on both meshes. The reduced LOD preserved the change. Any future LOD or build settings adjustment should repeat this readback.

PASS Elm-build at 3e10e1218915540d14531e102cb469d04777a433. UE 5.9 Development Editor, module SHA-256 `3d500f5aa5caec7916adb08f2de50b440dd619523e7d17157576bad8f35dd479`.

## In-game comparison

PASS Elm-film on 3e10e12. Run [the same Ash route](Ash.md#recorded-play-in-motion) with ExplorerElm substituted. Both films are 312 raw frames, 24 Hz, 13 s at 1014 × 550. The Elm take is 03785–04096. The earlier Ash film used the b9989f3 module. Both used Iris, 45° FOV and the same weather changes. All 13 logged wetness and drift samples matched. Both peaked at .708 hair wetness. All four Elm jobs above released the shared host uncontended.

| Rendered patch | Ash | Elm |
|---|---:|---:|
| Median storm contrast | 11.42 | 10.70 |
| Median storm luma | 15.32 | 15.66 |
| Median sun contrast | 158.74 | 154.30 |
| Highest sun contrast | 165.65 | 169.24 |
| Median sun luma | 100.29 | 108.85 |
| Median near-white area on crown | .638% | .685% |

The exact in-game comparison is 03732 versus 04044 at frame 259. The median sun contrast decreased about 2.8% and the brightest bands are still obvious. The peak contrast increased. The temple also got brighter overall. The change to surface normals alone does not solve the issue. Keep Ash in the main preview. Elm remains a separate opt-in test. Next isolate the opaque base hair and the thin outer locks under the same directional light before further changes.

PASS seven pairs of matching raw frames in the Temple view of the local Ash gallery. The magnifier, press-and-hold, movie playback and all 224 frame references across 23 tabs passed on desktop and mobile-width layouts. The opening view, motion comparisons and film still use Ash.

## Real-time cost

PASS Elm-cost (090401) followed by Elm-prior (090435), December 17 CSV times, bbd581e on the same 3e10e12 editor module. Both use the stationary [84 cm route](Ash.md#real-time-cost), Iris finish, Hill outfit, 45° lens and no screenshots. Tests/EmbodimentAudit.py with `--elm --logs` takes Ash and Elm in that order. Both windows released uncontended. 171 frames each at the 60 Hz cap. Neither take exceeded 33.3 ms. Medians and p95 in milliseconds except where marked.

| Measurement | Ash | Elm |
|---|---:|---:|
| Frame | 16.667 / 16.980 | 16.667 / 16.679 |
| Whole-scene GPU | 8.515 / 9.369 | 8.283 / 9.122 |
| Game thread | 8.430 / 11.580 | 7.737 / 8.636 |
| Animation, exclusive game thread | .2646 / .3840 | .2362 / .2960 |
| Hair scope | .0181 / .0272 | .0155 / .0221 |
| Cloth scope | .3990 / .6410 | .3840 / .4944 |
| Physical used, MB | 4092.27 / 4096.43 | 4053.41 / 4057.29 |
| Local GPU memory, MB | 4755.92 / 4756.17 | 4755.61 / 4756.36 |
| Draw calls | 295 / 299 | 295 / 299 |
| Primitives | 1,260,098 / 1,260,104 | 1,260,098 / 1,260,104 |

Ash averaged 59.73 Hz over 2.86 s, Elm 60.00 Hz over 2.85 s. The Ash take had more variability even in unrelated cloth work. Local GPU memory coverage was 167 and 171 samples. The two passes submitted identical median primitive counts and draw calls. No inference of a speedup from one short run in each configuration. No packaged validation, human acceptance or internet play on this fitting. Keep the experimental head opt-in, the licensed local clothing private and the integration decision with Core.
