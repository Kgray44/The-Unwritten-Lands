# Free cape below the shoulder seam

Base 7da91c2e272da64cd58c8c5f56cb0f8fe248c327 includes the character integration from #38. This return changes only cape motion and its checks. Runtime b686210d8fa8dfbeb455141d8fb285faa9a99d5e. UE 5.9 Win64 Development Editor, Windward.

## What changes

ExplorerDrape.h keeps all 21 shoulder samples sewn. Gravity and inertia act on the rest. The diagonal links resist less shear and the longer links resist less bending. Wind passing over the shoulders loads the pocket under the cloth separately from the faster rolling edge pressure. The broad pleat recovery fades in moving air and the fold at the shoulder retains its shape. There is no movement forced by an independent clock. It uses the existing island wind, gusts, body movement and local moisture. The existing lift and acceleration limits still apply.

The former solver made every row lower than the last, which ruled out a turned-up hem. The new solver separates overlapping rows along an inclined axis. It permits a fold to return upward when the fabric has depth to do so. Bias corrections protect both triangles in each cell. It remains a constrained drape, with the cloth kept behind the torso. It cannot tie itself in a knot or wrap all the way around the player. Contact is sampled, with no guarantee for coplanar faces or between-step tunnelling.

The initial trial 761e4b9 had 48 poses with upturned folds on the regular Windward profile, with no proper crossings. Visual review identified a possible stop on release. In b686210 the solver distinguishes the correction between layers from a strike against a moving sleeve. Optimization review led to storing the softer thread strengths at fit time and checking layers after boot and tunic adjustment in ExplorerWardrobe.cpp when a display frame falls between physics steps. Display-only projection leaves the physics history intact.

No assets, dependencies, input, weather, saves, networking or packaging changes. Keep the existing locally bound outfit and public asset policy. Core can integrate the branch unchanged and run the regular island outfit. To roll back, restore the two cape runtime files together from the base or revert the scoped branch. No content migration.

## Evidence

PASS standalone Tests/ExplorerGustTest.cpp, Tests/ExplorerShearTest.cpp and Tests/ExplorerDrapeTest.cpp with MSVC C++17 /O2 and EXPLORER_TEST_MAIN. The 120 Hz display fixture projected the sheet on 180 intervening frames without crossings. The solver took 7,560 steps across dry and soaked synthetic routes with input at 24, 60 and 120 Hz. Minimum signed area in the inclined plane was .018717 square cm. Floor clearance stayed at least 2 cm. Still wind settled. The 10.4 m/s following wind input with 12 percent crosswind moved the dry corners 26.87 and 32.03 cm in depth, soaked 16.77 and 20.31 cm. The triangle probe uses double precision like the Python check to avoid false intersections between nearly coplanar triangles.

PASS Weft-build and Weft-profile on b686210, following Loom-profile on aa22db4. At the same 24 Hz inputs, matching weather and unchanged shoulder seam, 52 of 312 submitted poses turned up by more than 2.5 mm at one or more segments. Some points rose 3.126 cm above the preceding point. Minimum inclined separation .55999 cm in the solver coordinate. Zero proper triangle intersections within the 800-triangle free sheet, against the tunic and trousers including collar and shoulders, or with the boots. The smallest free triangle measured .064145 square cm. Peak following wind 10.436 m/s. Centre hem excursion during frames 154–224 increased from 12.87 cm to 45.16 cm. The hem can still change direction sharply. Peak left and right corner second differences in depth across 230–297 were 10.11 and 8.40 cm per frame squared, up from 5.76 and 7.44. Inspect the changes of direction near 234 and 244.

| Interior bending range in cm | Original | Free cape |
|---|---:|---:|
| Sprint | 5.51 | 6.41 |
| Jump | 4.72 | 7.17 |
| Turn | 1.37 | 2.75 |
| Wind against the back | 1.08 | 3.32 |
| Release | 1.03 | 2.38 |

Local CapeFlow.mp4 contains 10536–10847 at normal speed. CapeFlowCompare.mp4 pairs 09912–10223 with the new capture at half speed. Both decoded all 312 frames. Inspect at 5.35 seconds during the jump and 14–18 seconds in the following wind. The old release held the centre much closer to a single surface. Both shots use the same regular Wren, Ridge and Welt outfit. No changes to the character outside the cape.

The first 104 capture frames use the regular follow camera including sprint and jump. For the weather section the profile flag keeps the hem in view. NOT RUN for the additional original close rear and orbit pass on this revision. Both shared admission attempts returned 75 before launch. Core should check the regular follow distance and the sharper release in its combined build.

Preliminary standalone MSVC /O2 measurements of the same 7,560-step driver. The sources of the two local executables were checked against 7da91c2 and b686210. In two interleaved runs each, mean wall time per solver step ranged from 167.25 to 169.03 microseconds before and 170.49 to 174.38 after. Another editor was present. Allow for host interference, repeat in a quiet window and account separately for rendering, between-step projection and garment skinning. No packaged frame-time claim.

## Repeat in Unreal

1. Use the shared Unreal lease. On the regular island outfit, run Tests/EmbodimentRain.py with `-WaymarkTest -unattended -RenderOffscreen -benchmark -fps=24 -IslandOutfit -FaceControls -CheckExplorerSeams -CheckExplorerMantle -CheckExplorerBoots -CheckExplorerSheet -CheckExplorerDye -CapeProfile`. Baseline aa22db4 adds just the measurement route to the original solver. Repeat with the integrated revision. Omit -CapeProfile for the original camera.
2. Run Tests/EmbodimentRainCheck.py on each log. Compare the two profiles using Tests/EmbodimentCape.py with the baseline then candidate log. NumPy is used offline. It checks matching movement, moisture and shoulder attachment. It measures the distance of an intermediate point from the chord joining two ends, independent of rigid rotation. The interior value averages the 5th to 95th percentile change across the three inner strips and four middle bands. Each changed sample must retain tilted clearance. A candidate with missing records or without an upturn fails. Four malformed or inactive fixtures were rejected.
3. Review frames 10–24 while accelerating, 54–87 in the jump, 168–224 with wind blowing into the back and 230–250 as it lets go. Repeat from normal follow distance with the cooked materials and LODs. These instrumented captures include a full sheet survey, garment skinning and screenshots and are unsuitable for timing. Packaged and owner play remain NOT RUN on this revision.
