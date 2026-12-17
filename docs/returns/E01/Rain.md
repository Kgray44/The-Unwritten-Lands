# Cloak and tunic contact, gusts and wet hair

Initially based on 4b79855364a9a9c9a4d6faa10a596e16d63b3d27 with #34 integrated. Character branch 49ca710, b4a80f7, 2bb4b23, f3c7a9c and 503bc65. Optional Finch fitting f6cdc12992744efe5f451bc88a49b83600f7111f. [Draft #38](https://github.com/Kgray44/The-Unwritten-Lands/pull/38). All paths below are under Source/UnwrittenLands/Character unless noted. No player controls, engine changes, shared game files, collision on the pawn, maps, save migrations or packaging changes.

## Why this changed

The owner saw the russet tunic cut through the cloak across the shoulders and back, around the throat and at the lower hem. A tailwind also appeared to fold the sheet into a loop. The prior sleeve clearance report covered two arm segments on each side and a simplified torso. It did not test garment triangles. The earlier Swing-road request 26 and Smile-road jump show the right shoulder to review. The exposed tunic below a lifting cape can also be legitimate. Check that the braid remains continuous and that the cape does not trap or double over on the back.

## Contact and wind

ExplorerTunic.h, ExplorerTunicPattern.h, ExplorerDrape.h and ExplorerWardrobe.cpp/.h fit a one-sided collision surface to the posed tunic. The tunic guides the cloak and remains driven by the skeleton. There is no rigid body or movement feedback. Cache sparse rest samples and skin influences locally from the Hill or Ridge follower. Update them in the shoulder frame. A rear depth field covers the flared hem and back. Swept upper outlines support the collar, capelet and shoulder seams. Seat the metal clasp as a single piece and recalculate normals after contact. Sample again on a render frame without a physics step without imparting extra velocity. Tune bTunicContact and TunicSeparationCm in the wardrobe.

When garment CPU buffers are unavailable, an independent pattern follows twelve bones including the upper arms, thighs, clavicles and neck. It approximates the actual cut. It cannot reproduce every stitch, fold, LOD transition or skin weight. The underlying arm and leg guards remain active. Angle limits and row ordering resist rollovers. Continuous triangle collision and a full simulation of both fabric layers remain open.

The 21 × 21 sheet still steps at 90 Hz. Compute local pressure from the changing surface normal and relative wind. A wake advances with the distance air passes the wearer, with strength controlled by FlutterResponse. It applies forces to the moving cloth. Lower shear and bending resistance at the hem, preserve sewn edge lengths, and damp the wet material. Resolve compression from the middle toward both sides. Remove inward contact velocity. World gusts, water motion, wetness and drying still come from the island.

## Hair and absorbency

ExplorerLocks.h and Tests/ExplorerLocksTest.cpp let the crown lift and outer locks trail the nape in gusts and on turns. Both layers use the same coupled 336 guides. Wet locks travel together more closely. Each group samples the local wind at its own location. The regular island continues to use the Wren mesh and Chestnut material. Every hair vertex samples the physics field. The solver interpolates between guides across the strands.

Scale diffuse absorption from each dry colour on the material, including the skinning follower's original dye parameters and per-vertex wool shading. Preserve the brooch and authored palette. The colour checks in Tests/Embodiment{Finish,Expression,Reel,Wardrobe}.py recover the dry swatch from the current wet material so wetness cannot silently replace a saved choice. The existing roughness and wet clumping still operate.

ExplorerPresence.cpp and Tests/Embodiment{Finch,Portrait,Locks,Glare,Turn,Glass,Audit,Finish,Reel}.py support a separate trial. Finch brings the Lark base closer to the skull while leaving the arch of each lock raised. Transport normals through the fit and constrain short triangle altitudes. Skin and jaw geometry stay in place. For a local native asset use an empty SM_FinchFace slot with the existing optional authoring process and `-AuthorWanderer -AuthorFinch`. For the comparison use `-ExplorerLark -ExplorerFinch` on the existing Lark route. The optional trial falls back to Lark then Wren if a mesh is absent. The real island selection is unchanged.

## Checks

- PASS previous Lark-face at 5792f8b, before the new motion and contact changes. UE 5.9 solo PIE, 16 rain and angle studies plus seven detailed fittings. Sienna, hazel, chestnut and the ability to change and reset swatches were visible. The local Lark.html viewer uses these portraits and the earlier 312-frame turns. Checked the controls, links and images at 1440 and 390 pixels. These captures do not show the new clothes response.
- PASS MSVC standalone Tests/ExplorerDrapeTest.cpp, Tests/ExplorerGustTest.cpp and Tests/ExplorerLocksTest.cpp with EXPLORER_TEST_MAIN and assertions enabled. Local runs Seam02, Gust04, GustHair01. Raised arm starts, both mirrored waves, 25,620 sleeve contacts, wide turns, drying, water, recovery and a synthetic obstacle covering the back and hem. No frame timing claim from these tests.
- In the dry fixed wind test the original centre hem travelled .003 cm after settling. The updated dry hem travelled 28.203 cm and the soaked one 8.956 cm. The range of midpoint bending relative to the two ends was below .001, 17.734 and 3.287 cm respectively. During wind reversal 2,094 original observations had adjacent edges in reverse order. Both new runs had zero. At 30 samples per second over the last nine seconds, the original had one nonadjacent triangle crossing pair. Each new run had zero in those 270 poses. This test covers proper intersections of the free sheet, excluding shared endpoints and coplanar overlap. It cannot establish contact against the animated shirt in a game.
- PASS 15–240 Hz hair tests. Dry outer nape lift over the base peaked at .3764 cm versus .0131 cm soaked on the test gust. PASS 62 fields on the Wren, Lark and Finch source geometry via Tests/EmbodimentLocks.py and `--solver`. Wren 17,112 moving vertices. Lark and Finch each 21,816. The Finch fit moved 10,624 rest points, minimum affected triangle normal dot with the original .854. No added jaw folds on this route. This used the source geometry. GPU positions were not read back.

3ded094 reserves more space for soaked tips above the temples. Six reshaped points on the first trial entered the scalp during the standalone sweep. PASS repeat on the revised fit. The radial test used the upper skin triangles, a 32-bit position and eight-bit weight approximation, 10,624 reshaped vertices and 12,385 triangle centres. The closest tested vertex and centre clearances were .827 and 1.431 mm across 62 dry and soaked cases. PASS offline replay of 14 earlier Lark-film fields. This excludes unchanged embedded roots and is a sampled radial estimate at the default length and clumping. A fresh rendered check is still needed.

## Native findings and fixes

5b1cac5 integrated Core 35f0629398b42372d86c2c3b30b354d4c1407bae, including Core's changes to keyboard steering, footsteps and water contact. The earlier runs below used Core 4b79855. Visual Fidelity and Optimization reviewed ae26c44, ce7210e, 4b02b15, eb81ab9 and 6dc1e10. They flagged the shared crown offset, the need to verify all scheduled surveys separately from capture, the washed-out braid and coupling between boots and tunic visibility.

- PASS Seam-build (ae26c44) and Yarn-build (b374d84) using UE 5.9 Win64 Development Editor. Solo Windward PIE at 24 Hz under the common resource lease. The earlier control used the same aerodynamic cloth, Lark head and route. With tunic contact disabled, Seam-control found 8,471 crossing triangle pairs in 47 of 48 poses. FAIL Seam-after found 106 pairs in three poses including the wave, raised palm and one sprint pose. The original test passed the outfit checks in both runs. It takes Tests/EmbodimentSeams.py to check the actual intersections.
- b374d84 includes the full wool turnback when the arm rises and lifts the outer corner instead of pushing it toward the elbow. PASS Yarn-after (4b02b15, 4,106–4,412 samples) and Yarn-pattern (508c7a6, 1,106–1,166 samples) had no tunic crossings at the 48 poses, including seven sprint and jump samples. This exercises the fallback in the editor. No packaged test.
- FAIL Seam-film stopped during an extra editor callback at the same game time. 5ed677e filters duplicates before issuing input and retains the fixed-clock check. PASS Yarn-film capture on 4b02b15, original screenshots 06862–07173, 312 frames. FAIL geometry review. At 760 cm/s the bent leg lifted nearly horizontal. The sheet and trousers had 33 crossing triangle pairs at sample 42. The boot also came through the cloth in the image. The wet tailwind interval had no sampled tunic crossings but the embroidered shoulder trim disappeared beneath the sewn edge of the cloak.
- eb81ab9 and cd7027a fit rear supports from the knee to the ankle and the ankle to the ball of each visible boot, independently of the tunic. The capelet conforms to the top of the sheet. PASS standalone Calf02 includes the raised foot with and without boots. The extra support does not affect player collision. The new Tests/EmbodimentRainCheck.py and Tests/ExplorerSeamSurvey.cpp can check both skinned layers on every capture. The analyser rejects survey errors, missing samples, stale poses and crossings. It does not certify every contact within the cape itself.
- PASS UE Crown-author at ce7210e, saved in 5ed677e. Tests/EmbodimentCrown.py only edits the verified original M_ChestnutFace vertex expression. The native asset SHA-256 is fd32786083b8af1f2e93deb814d56dd7f7cc19f65ea53553156c6674327061b8. This changes the interpolation for Wren's highest 68 base points without changing the asset name or swatches. PASS 24 DXC expression checks.
- PASS Rinse-daylight (508c7a6, Yarn module), five pairs of original screenshots 07224–07233. Same camera positions at FOV 45, Golden Coast before and after Ocean Tempest. All four measurements started dry. Hair, tunic, cloak hem and boot moisture on the first portrait after rain were 67.1%, 61.0%, 57.3% and 61.0%. The tunic darkened in shade. Direct sunlight still washed out the rear mantle. The poses, live background and exposure are not frozen.
- 6dc1e10 keeps the wind loading the nape even during a steady breeze. The alternating pressure advances with air travel. Wetness reduces this motion and joins both layers. Initial testing found 0.03008 cm of dry displacement variation between frame rates. Centering damping about the force sample restored the original 0.003 cm tolerance. PASS WindStrand02 at 15–240 Hz, 0.000503 cm difference at 60 versus 240 Hz. At a fixed 10 m/s, lateral nape travel over three seconds reached 1.7543 cm dry and 0.6590 cm at 40% moisture. PASS 62 fields on Wren, Lark and Finch. Wren's highest 68 points showed a peak spread of 1.016 mm. The minimum tested Finch clearance was .829 mm. These values are offline checks.

PASS Calf-build at 6dc1e10 on Core 35f0629. Standalone simulation checks and editor runs do not establish performance in a package or owner acceptance.

## Full regular island route

PASS Nap-author at 5298898 and native M_SaltWool saved in 614dd3b. Tests/EmbodimentCloak.py sets separate DryNap and SoakedNap inputs, with the previous specular value for the cast brass. SHA-256 91d0fb8bbdc5ffb04b1442a045432db0a257d4de2e8236a0fd45cb21fdbe3605. The upgraded material and Chestnut are tracked native assets with their original references. The one-time authoring scripts reject changed source packages. Do not rerun them to play.

PASS Calf-film at 614dd3b on Core 35f0629. Development Editor PIE on Windward with the default Wren, Chestnut, Ridge and Welt. No character overrides. The original screenshots 07234–07545 and the decoded 312-frame WindwardRain.mp4 are local. Tests/EmbodimentRainCheck.py passed, including 312 actual tunic and 312 boot surveys. The camera closes in for the tailwind and orbits as the storm clears. The test turns the idle wearer to face downwind. Real rain, wind, wetting and drying come from the island. A render may trail the survey by one game tick. This is a test of sampled poses and the submitted geometry. It does not exclude unsampled, coplanar or other garment combinations.

| Measurement | Result |
| --- | --- |
| Tunic, sleeve and trouser crossings | 0 of 312 poses |
| Boot crossings | 0 of 312 poses |
| Minimum vertical row drop and lateral column spacing | .517 and .403 cm |
| Mid-back bend range relative to the two edges | 19.79 cm |
| Peak wind into the back | 10.44 m/s |
| Tailwind hem excursion at frames 154–224 | 10.58 cm |
| Lateral nape travel relative to the crown at frames 168–224 | .796 cm between frames 217 and 177 |
| Peak hair moisture and ending hair moisture | 51.6% and 43.5% |

Compare the backlit sprint at 06904 and 07276. The heel now sits below the edge. The rear braid is also continuous in 07411 and 07451. Nape motion is easier to see in close-up than from the follow camera. Frame positions, colour and movement are from PIE. This 24 Hz fixed clock with diagnostic surveys and screenshots cannot establish performance.

## Daylight, hair and camera

PASS Nap-day on 614dd3b after the wool change. Tests/EmbodimentRinse.py ran five matching Golden Coast camera pairs with 11.25 seconds in Ocean Tempest between groups. The first portrait after rain had 67.1% hair moisture, 61.0% tunic and boots and 57.3% at the cloak hem. The comparison returns to daylight, with live idle pose, wind, background and exposure. Tests/EmbodimentWeatherGlass.py opens the original Unreal images and local footage in one offline viewer. The local AfterRain.html controls, image pairs, seeks and half speed playback passed at 1440 × 900 and 390 × 844.

Mean rendered luma from the recorded 1014 × 550 PNGs, .2126 R + .7152 G + .0722 B on 8-bit channels. Bounds start at zero and exclude the upper limit. Measurements describe these frames, including pose and exposure changes. They do not isolate the material or measure reflectance.

| Region | Frame pair | X | Y | Dry | After rain |
| --- | --- | --- | --- | --- | --- |
| Tunic in shade | 07547 / 07552 | 440–525 | 300–363 | 134.23 | 103.94 |
| Forest in the same shot | 07547 / 07552 | 140–215 | 111–166 | 94.66 | 98.51 |
| Hair at the back | 07548 / 07553 | 364–504 | 118–219 | 164.45 | 141.61 |
| Mantle in direct sun | 07549 / 07554 | 442–536 | 192–280 | 215.20 | 199.67 |
| Forest in the same shot | 07549 / 07554 | 146–219 | 225–305 | 60.19 | 66.28 |

PASS WrenWind-film on e72e036, two turns in 13 seconds at 24 Hz. Original captures 07556–07867, local WrenWind.mp4. Sienna, hazel and chestnut remained on the same avatar. Moisture peaked at 70.8% and ended at 58.6%. PASS Tests/EmbodimentLocks.py --reel on 14 fields. All 17,112 source hair vertices changed, including 2,657 without old tip influence. The top 68 now had up to 1.546 mm displacement spread. The minimum jaw estimates were 1.481 mm at vertices and 2.628 mm at triangle centres. This is a source replay, not a GPU readback. Both 312-frame videos decoded fully. The shoulder trim stays visible while the wearer runs. The hair still has a distinct lower edge at the back, isolated locks at the forehead and limited wet movement at follow distance. The cape can still look pale in direct sun.

PASS Calf-after on e72e036 and Calf-pattern on a31efb5. Each had zero sampled intersections in all 48 wardrobe poses using the updated raised-boot and braid support. PASS Veil-view on a31efb5. Regular island Wren, Ridge and Welt at 60 Hz, 11 camera samples across five weather profiles and three returns to third person. During 2,210 hidden frames, 1,102 updates kept motion history alive with zero texture submissions. Hair moisture peaked at 76.6%. The same local face and field resumed on each return.

PASS Tests/EmbodimentLocks.py --reel Local/WrenWind-film.log --control Local/Drape-film.log --check-pixels. Historical three-anchor control 1fd7927. Same head yaw, pitch and moisture to the tolerances of the test. At frames 139, 155, 156 and 172 the best matching crown texture was 8–9 pixels to the right of the control and the rear texture 6–7 pixels to the right. Eye and background patches registered zero horizontal and vertical offset. These are offsets between takes on separate revisions, not travel between frames. Local WindwardHair.mp4 shows both crops at half speed with all 312 pairs and no frame duplication or loss.

## Shared gestures and cost

PASS WrenWind-pair on af4c5bd. UE 5.9 listen server with its client in a second local PIE world. One loopback bind on 127.0.0.1 and both drivers shut down. Use the [Footing handshake route](Footing.md) with -ExplorerChestnut -ExplorerDrapeHair -ExplorerFullHair. Tests/EmbodimentExpression.py checks the two players in each world. Four separate 24 × 14 fields remained bound, guide updates and texture submissions continued between phases, and all four crowns and nape offsets changed through release. The eye material dipped on reach and returned toward the other face. Largest horizontal error to the other rendered eye midpoint at lift or dip was 1.166 degrees. Consent, expired offers, obstruction, movement and both cancellation paths passed. This does not verify two human participants, network conditions or the vertical accuracy of eye contact.

PASS Yarn-off and Yarn-on on af4c5bd. Each shared lease recorded no contention. Matched one-player PIE, PortraitCost, 84 cm from Wren, FOV 45, 171 measured frames after warm-up, common 60 Hz pacing. Capture at real time, no survey, screenshots or benchmark switch. Same clothing and guide simulation both runs, with -NoTunicContactStudy on the control only. Local CSV profiles 20261217_150139 and 20261217_150218. Tests/EmbodimentAudit.py with both profiles, --contact and --logs followed by both complete logs. Each cell gives median / p95 in ms.

| Scope | Control | With contact |
| --- | --- | --- |
| Whole frame | 16.667 / 16.706 | 16.667 / 16.688 |
| Game thread | 9.980 / 11.567 | 9.799 / 11.687 |
| GPU | 8.513 / 9.210 | 8.421 / 9.101 |
| Character movement | .1228 / .1555 | .1155 / .1358 |
| Animation, exclusive game thread | .2967 / .3824 | .2811 / .3825 |
| Hair guides | .0689 / .0782 | .0659 / .0757 |
| Cloth including collision and display | .6604 / .9191 | .9227 / 1.2840 |
| Tunic fit | .0002 / .0003 | .2234 / .3090 |
| Cloth display | .2121 / .3099 | .2337 / .4004 |

Median physical used 4074.8 / 4077.2 MB, local GPU used 4757.1 / 4754.7 MB (130 / 149 samples) and 305 draw calls in both. Tunic fit and display are nested in cloth. In this short paired observation, median inclusive cloth increased by .2623 ms. The small frame, GPU and memory changes cannot be attributed to the contact algorithm. No extrapolation to many characters, the normal follow view or cooked performance.

## Nape fitting

The 07548 / 07553 close-ups show a continuous curved edge above the collar. The centre back of the Lark underlayer reached -7.55 cm below the head pivot. The free tips above it ended at -4.30 cm. 3061624 refits the optional Finch cut on that source. The underlayer ends at -4.47 cm and the longest tips at -5.98 cm within 5 cm of the centreline, measured with local X below -4 cm. No additional geometry or runtime simulation beyond Lark. FAIL first trial moved the lower end of a double-rooted arch below the original limit. Leave the 96 arches on the moving base and extend only the free locks.

PASS revised Tests/EmbodimentLocks.py --finch --solver WindStrand02.exe, 62 fields. All 21,816 hair vertices moved, including both layers. Transported normals and triangle checks passed, 12,714 changed rest points. Minimum tested upper radial gap .829 mm. Tests/EmbodimentJaw.py now probes the actual Finch geometry. Minimum lateral estimates at the jaw 2.009 and 2.841 mm. A separate rear probe checks all triangles touching the reshaped nape. Test each vertex, unique edge midpoint and triangle centre against the outermost skin along a ray from inside the head. The smallest sampled radial gaps at 2,445 vertices, 5,268 edge midpoints and 2,868 centres were 4.569, 2.884 and 2.902 mm. Matched a brute force reference on 299 rest rays and detected all 299 synthetic inward shifts. This covers source geometry at nominal length and clumping, excluding the collar itself and trimmed LODs. The regular player remains Wren.

The new -FinchRinse option in 4106500 is for the separate -Embodiment fitting with -ExplorerFinch -ExplorerLark -ExplorerFullHair. Use the ordinary -IslandOutfit route without these flags to inspect the default. The first native authoring window for this variant and a separate tips-only control were deferred by the shared lease.

## Follow-up checks and native work still open

PASS offline projection of the 14 WrenWind-film guide fields on the fitted Finch source at 4106500. All 21,816 source vertices responded and the minimum tested radial gap against the neck was 4.747 mm. No native Finch render was produced. Its authoring attempt exited at admission with code 75 and left the asset slot empty. Do not select or cook a new default on the strength of these offline results. Use the original empty-slot authoring procedure once admitted, then run the optional daylight and TurnReel tests. Verify SM_FinchFace with M_LarkFace before considering any promotion by Core. Keep the near and distant material references paired, then verify cooked LOD transitions and view switching with the same outfit in the Core build.

87c8881 and 2abc13b add Tests/EmbodimentFolds.py. Add -CheckExplorerSheet to the instrumented regular route below with -CheckExplorerBoots, then use the same RainCheck command. It verifies the first 2,400 actual indices and sweeps the 800 triangles from the collar down, excluding shared edges. It tests both directions at each candidate pair and reports degenerate faces. PASS flat, rippling, self-crossing, degenerate and malformed fixtures. PASS RainCheck rejected seven modified marker fixtures involving missing, out-of-order, stale, duplicate, degenerate or intersecting poses. NOT RUN on the submitted cape in UE. The shared lease returned 75 before launch for Purl-film. Calf-film recorded spacing but did not retain the complete free sheet. Coplanar folds, between-frame contacts and the capelet against itself are outside this test.

Visual Fidelity and Optimization also reviewed a31efb5, af4c5bd and e178352 on the matched routes. Feedback informed the observer checks, nape geometry and tests for nonadjacent regions of the sheet. Inspection of frames 07388, 07407, 07432 and 07458 found no obvious fold back. The left bulge still changes little in that section and the framing crops the lowest edge. Preserve the regular island assets in Core while reviewing the changes in [draft #38](https://github.com/Kgray44/The-Unwritten-Lands/pull/38). The playable module and material commits are given above. All subsequent changes through 2abc13b are isolated tests, optional authoring and results.

## Follow-up on the Windward 075 integration

Base c7e26fc44aac04ac9d4366c37b3ebbd3d299f261 integrated at ef881be. Core had independently included the earlier garment treatment through e72e036. All changes here are scoped to the character source, the optional portrait asset and this return. The seated gesture has its own [route and limitations](Rest.md).

### Hair, colour and motion

PASS Finch-author in UE 5.9 at 6458593. Added Content/UnwrittenLands/Characters/Portrait/SM_FinchFace.uasset at f8d8786 via LFS, 1,896,775 bytes. Reuses the existing CC0 head, authored locks, textures and M_LarkFace override on the optional route. LOD0 has 37,564 triangles and LOD1 has 9,500. No new licensed dependency. No default outfit or head swap. The skin, eye, hair, tip length, rain grouping and motion choices remain editable.

FAIL Finch-day at f8d8786 after the ten shots. A local material name masked the finish callback. Stopped the noninteractive trial and corrected Tests/EmbodimentRinse.py in 86267d6. PASS Finch-light at 60e77d5 after the first change to absorption in 4509a88. Five matching views before and after an actual Ocean Tempest. Viewer Tests/EmbodimentWeatherGlass.py with local FinchDay.html passed 1440 and 390 pixel browser checks including the inspection slider, links, playback and half speed. No change to the engine screenshots.

Tests/EmbodimentDaylight.py reads the original inspection pixels with Pillow. It compares median luma in fixed 1014 by 550 inspection crops. These are display values with wind, motion and automatic exposure, not reflectance measurements. On Rinse-daylight the rear panel darkened just 2.12% and on Finch-light 9.05%, still short of the 10% review threshold. The new crown darkened 20.59%, tunic 24.36%, trim 16.67%. In 7562360 the surface of the wool takes up water sooner. The saturated limit and metallic brooch are unchanged. Keep an eye on shadowed fabric and the bright filament highlights.

PASS Finch-film at 60e77d5, frames 08342 to 08653. Local Finch.mp4 decoded 312 frames. Maximum hair wetness 70.8%. Tests/EmbodimentLocks.py --finch --reel on 14 captured fields passed. The shortest sampled rear gap was 4.747 mm. These measurements use the solver output and the source geometry. The underlayer still has a fairly straight nape in strong sun. The hairstyle uses guides to move the entire cut, without a separate dynamic particle chain per visible filament.

### Diagonal self-contact

FAIL Purl-film on 60e77d5. The new Tests/EmbodimentFolds.py found proper sheet intersections in 29 of the 312 submitted poses during running and jumping. Zero sampled intersections with the tunic, trousers and boots. Ordered rows and columns had been insufficient to protect a diagonal under lateral shear. Tests/ExplorerSeamSurvey.cpp also read all 441 colour samples on each frame. Tests/EmbodimentRainCheck.py checks the colour bytes against local moisture and the original weave, with quantisation allowance, and requires complete fold data when enabled.

Two discarded trials restricted the angles of all rows. One lost too much wind response and another retained a crossing in a synthetic gust. ExplorerDrape.h in 7562360 limits the row's lateral displacement only when the rear projection of either triangle would collapse. It keeps at least 16 percent of its projected area at zero relative shear. Depth stays free to ripple. The last rows keep a small fall on the ground. Retest contact in depth after correction. Tests/ExplorerGustTest.cpp includes an inverted diagonal fixture with positive edge spacings.

PASS MSVC C++17 ExplorerGustTest with 31.473 cm dry hem travel and 11.766 cm soaked. The corresponding midpoint bend ranges were 19.347 and 5.570 cm. No sampled crossing pairs or reversed edges. PASS the same solver in ExplorerDrapeTest including sleeve fit, water and recovery.

PASS Tests/ExplorerShearTest.cpp in aceafcd, 7,560 fixed steps over dry and soaked inputs at 24, 60 and 120 Hz. This counts inverted or collapsed projected cells, not actual crossings. With the header from 60e77d5, 542,283 such observations including flat ground contact. With the revision, zero. Smallest projected area .022900 square cm. Lowest height 2 cm. Four interleaved standalone runs of each with MSVC /O2 gave mean wall times per step of 162.73 to 167.14 microseconds before and 162.03 to 167.06 after. The ranges overlap. This excludes Unreal, rendering, garment skinning and networking. It does not establish a game frame rate.

Repeat the regular route below with -CheckExplorerSheet -CheckExplorerDye in addition to both seam and boot checks. The Python sweep and captures are expensive. Do not use these instrumented runs for timings.

### Native rerun on 881dab4

PASS UE 5.9 Win64 Development Editor build and Keel-film using the regular Wren outfit on Windward. Tests/EmbodimentRainCheck.py passed all 312 poses. Zero proper triangle crossings on the free sheet, against the tunic and trousers, or against the boots, including every previously failing frame. Minimum free triangle area .084891 square cm. Minimum row drop .5170 cm and column spacing .4025 cm. Peak tailwind 10.436 m/s, local hem excursion 13.348 cm in that window, relative lateral nape travel .7964 cm. The crest and folds remain subdued in a following wind. The earlier captures had actual diagonal folds. See frames 42 and 58 in both. Local Keel.mp4 decoded all 312 frames, 08654 to 08965. These are samples, excluding coplanar and decorative self-contact. They do not establish continuous collision.

The wettest centre hem green byte fell from 231 to 85, with peak absolute deviation 1.9121 bytes from the expected response on the 441-point grid. Keel-light captured all five Finch daylight pairs with the matched lens. FAIL the strict background stability check in Tests/EmbodimentDaylight.py. The grass brightened 9.47 percent, over the 8 percent limit. The crown, tunic and back crops darkened 18.65, 23.91 and 14.65 percent. Colour differences are visible in these actual images but the scene exposure also changed. No inference of exact material reflectance. Compare original 08967 with 08972 for the tunic and 08969 with 08974 for the back.

Local WindwardStudy.html joins the ten original Finch-lighting views from Keel-light to the Finch-film hair close-up, the earlier controlled Wren comparison, Keel-film, the Purl versus Keel half-speed comparison and Keel-seat. KeelCompare.mp4 decoded 312 pairs. Use Tests/EmbodimentWeatherGlass.py with the completed log and --hair, --wren, --weather, --folds and --seated. The optional --guides is for a matched control from the same fitting. The character names appear in the captions. The videos and captures stay outside Git.

### Free edge follow-up

ExplorerDrape.h in c71dec3 sheds pressure around both free edges during a tailwind. Force varies with the air passing the wearer, span, distance from the attachment, wetness and the existing wake. Keep the acceleration cap. At rest the additional force is zero. Tests/ExplorerGustTest.cpp measures the reach of each corner and the bend across its last six segments at 0, 5 and 10.4 m/s longitudinal input plus 12 percent crosswind. These inputs precede gust scaling. With full moisture and the high wind, the old left corner moved .014 cm over the last four seconds. In the revised synthetic run the left and right travelled 10.70 and 10.50 cm in depth, with bend ranges 6.03 and 5.56 cm. Dry motion in the same wind was 18.14 and 15.78 cm. No movement in still air. PASS the prior contact and recovery suite and all 7,560 synthetic steps. The mean solver time in the single candidate run was 174.23 microseconds per step. This observation is subject to other work on the host.

Tests/EmbodimentRain.py in db9afc5 records both corners at every instrumented frame. Tests/EmbodimentEdge.py measures screen motion of the left edge relative to the shoulder above the braid across frames 168 to 224. In Keel-film the 5th to 95th percentile span was 8.2 pixels with a 2 pixel peak step. This diagnostic is specific to the original 1014 by 550 follow camera and the current wool colour. It must be checked alongside the full triangle audit.

### Wind at the ears and crown

602bf55 follows 999824f. A steady wind running along the head barely changed the outline of the hair. In a standalone 10 m/s tailwind the right outer guide at ear level moved only .008 cm dry and .001 cm soaked. Its tangent pointed fore and aft. The layers were already simulated, but their movement was hard to see.

ExplorerLocks.h adds pressure over the part, down the sides and into the wet nape. It uses the existing local relative air and moisture signals. The broader flow advances more slowly than the wake at the tips. The shared part, jaw guard, response setting, clumping, displacement limits and zero wind rest are preserved. This is a guide simulation driving both visible hair layers. No separate groom or per-filament simulation. No new content, network traffic, material or project settings.

PASS MSVC C++17 Tests/ExplorerLocksTest.cpp. After two seconds of settling, four seconds of steady 10 m/s wind at 24 Hz gave the following peak-to-peak motion in cm. The crown is vertical travel, the other samples lateral. All six stayed within .0001 cm at rest.

| Moisture | Crown | Inner sides | Outer sides | Outer nape |
|---|---:|---:|---:|---:|
| Dry | .487 | .901 / .836 | 1.115 / 1.037 | 1.759 |
| 40% | .317 | .687 / .635 | .818 / .759 | .889 |
| Soaked | .129 | .324 / .295 | .365 / .333 | .254 |

PASS Tests/EmbodimentLocks.py --solver with and without --finch on the same force calculation. 62 fields on each fitted source, 17,112 Wren and 21,816 Finch hair vertices. No new adjacent cheek folds or reversed cheek triangles. The first two trials were discarded after one soaked guide exceeded its dry crosswind displacement beyond tolerance.

The two review passes requested a screen check for simultaneous widening, and separate coverage of both inner and outer sides. The new fixture samples 102, 114, 270 and 282. For native shots Tests/EmbodimentEdge.py reports width in addition to side travel relative to the shoulder. Ear-level pixels include head movement, lighting, antialiasing and rain. Check both the actual footage and the local guide samples. Do not interpret a single screen range as root-relative displacement.

### Native rerun on 602bf55

PASS Win64 Development Editor and UE 5.9 Windward PIE Twill-film on the regular Wren, Chestnut, Ridge and Welt fitting. The shared lease recorded an uncontended release. Tests/EmbodimentRainCheck.py verified all 312 poses, the actual 441 tint samples per pose and all three crossing checks. Zero proper intersections on the free sheet, with the tunic and trousers including shoulders, back, hem and collar, or with the boots. The minimum triangle area was .16036 square cm. Same limitations as Keel-film. The shoulder proxy capsules still overlap the capelet in places. The measured worn triangles are the contact check.

PASS Tests/EmbodimentEdge.py on Keel-film and Twill-film. The air, moisture and pace matched. At 10.436 m/s in the back the visible left edge range relative to the shoulder rose from 8.2 to 15.2 pixels, with the largest step changing from 2 to 4 pixels. From frame 168 through 224 the two corners moved 23.03 and 24.73 cm in depth. Bend ranges were 8.82 and 10.21 cm. The central hem moved slightly less over the full tailwind window, 12.87 versus 13.35 cm. Watch the outside of the cloth from seconds 14 to 18 of the half-speed comparison.

Crown travel in the same 71-frame wind window went from .075 to .369 cm. Relative lateral travel at the nape went from .796 to 1.010 cm in the steady rear view. The width span at ear level was 4 pixels versus 3.6 before. Its largest one-frame change fell from 2.5 to 2 pixels. Compared frame for frame, each outline changed at most one pixel and the top about two. Movement at this camera distance is still hard to see against the sky. This is a remaining visual limitation. No change to the default hairstyle in Core.

PASS Twill-hair on 602bf55, a separate close-up with the optional Finch fitting. Local TwillHair.mp4 decoded all 312 frames, 09600 through 09911. Peak hair wetness 70.8%. Tests/EmbodimentLocks.py --finch --reel verified motion on 21,816 of 21,816 hair vertices when projecting the 14 recorded fields onto the source geometry. Minimum sampled nape radial gap 4.812 mm. The matching frozen control was deferred at the owner pause. No claim of a measured pixel gain on this cut.

Local Twill.mp4 contains frames 09288–09599. TwillCompare.mp4 compares all 312 against Keel at half speed. WrenSides.mp4 shows only frames 168–224, the same captures enlarged four times with no intermediate poses. All three decoded fully. Retain WindwardStudy.html for previous daylight and seated references. The strict daylight background check remains unresolved.

MSVC /O2 diagnostic with 2,100 ticks per run, five solver steps and 336 surface reads per tick at 24 Hz input. Four interleaved observations per revision, 10.436 m/s and .4 moisture. 999824f took 42.41–44.36 microseconds per tick and 602bf55 took 44.04–46.78. The guide structure grew from 52,600 to 57,984 bytes. The diagnostic overlapped editor startup. Repeat in a quiet window for timing decisions. No GPU, frame rate or packaged claim.

Core can take the full character revision from draft #38, keep the current island fitting and test the regular route below. The Finch asset is optional. No shared bindings, configuration, packages or world changes here. Revert 602bf55 for only the additional crown and side force. Use 881dab4 for the tested diagonal correction without the later edge treatment. The shared two-owner seat trial remains NOT RUN at handoff.

## Repetition and remaining checks

Use the [same local dependencies and licences](IslandHair.md), including the original public head art, native authoring tools, and private locally bound Ridge and Welt outfit. No new third-party content. Do not upload bound skeletal assets or private samples. Only the original optional Finch fitting needs new head authoring. The regular player uses the tracked Wren assets.

1. Use the shared lease and normal Win64 Development Editor build. Run Tests/EmbodimentWardrobe.py on Windward at 24 Hz with the Lark fitting, -ExplorerRearEase -CheckExplorerMantle -CheckExplorerSeams -ExplorerShots -FaceControls. Run a control with only -NoTunicContactStudy added, and a separate fallback with -TunicPatternStudy. Use Tests/EmbodimentSeams.py with control then candidate logs, or just the candidate. The original route can be repeated with -OriginalCloakStudy to disable both contact and aerodynamic pressure. -StiffCloakStudy alone keeps contact.
2. Tests/ExplorerSeamSurvey.cpp compares the actual follower LOD and the procedural cloak, including metalwork, in 48 worn poses. Inspect wrist and shoulder detail at take 9 and rear sprint, jump and landing at 22–28. A sample precedes Shot and can be one frame before the screenshot. Any proper crossing should be investigated. A clear sample does not prove the intervening poses.
3. Run Tests/EmbodimentRain.py with -IslandOutfit -FaceControls -CheckExplorerSeams -CheckExplorerMantle -CheckExplorerBoots -WaymarkTest -unattended -RenderOffscreen -benchmark -fps=24. Expect 312 frames at 24 Hz with the regular outfit, its normal follow camera, sprint, jump, wet back, turn and drying. Check the raw footage for catching on the hem, blown-out gold highlights, dark braid or hair disappearing into the collar. Also repeat the first-person and volunteer co-op routes.
4. For timing use a quiet matched window without the fixed clock, screenshots or diagnostics. Check WandererTunic and WandererDisplay within WandererCloth and the existing WandererGuides. There is additional CPU cost for skinning, support planes and recomputing normals. The paired editor observations above exclude cooked LOD transitions and multi-character costs. Core owns all native package publication.

Rollback by retaining the Core revision or reverting just these character changes. Omit the Finch flags for the previous fitting. Shared settings and saves remain intact. The storage guard checks the planned allocations on each local volume. It cannot impose an OS quota or control unrelated applications, cloud activity or writers that do not use it.
