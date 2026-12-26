# Professional environment overhaul — Dec 26

Status: research-informed source work; native and creative acceptance pending. No engine or benchmark run during actual BF6 gaming mode. Preserve ordinary Wildwood and existing private preview; next candidate is isolated and no-save. No vendor binary content or private images are to be published.

## Art direction and observable differences

Hanami is an ecological region, not a tree substitution. The player should see overlapping pink crowns, visible detached petals carried by real wind, soft pink drifts beneath blossom trees, green long grass in sunlit openings, organically dark broken soil beneath roots, comparatively few ferns except damp sheltered places, genuine pebbles and sculpted banks, and non-grid moving ripples. It must work in arbitrary off-trail locations and motion, not just selected stills.

Old reference reported by owner: pale featureless floor, coarse repeated ferns, dark isolated turf islands, visible grass filling after arrival, no visible petal drift, flat water edge, flat reflection grid. Count-only tests do not satisfy art acceptance.

## Primary professional practices and how we use them

| Production source | Observable practice | Adaptation to our actual pipeline |
| --- | --- | --- |
| [Epic Electric Dreams PCG](https://dev.epicgames.com/documentation/en-us/unreal-engine/procedural-content-generation-in-electric-dreams) | Hierarchical authored groups and support-aware placement | Ground assemblies anchored to real registered trunks, deadwood and rock surfaces; use actual source plants/debris and physical seats. |
| [Massive Snowdrop / Avatar](https://www.massive.se/article/crafting-pandoras-breathtaking-landscape-with-snowdrop/) | Parent-child ecology across terrain, rivers, cliffs, plants | Distinct light/moisture/slope species laws; stream substrate, stone, riparian flowers and shrubs connected to one field. |
| [Unity Book of Dead](https://unity.com/blog/industry/book-of-the-dead-quixel-wind-scene-building-and-content-optimization-tricks) | Photogrammetry, height-layer blending, authored root/soil clutter, hierarchical wind | Physical macro/meso terrain plus authentic height/normal/roughness and genuine 3D loose leaf/twig/root details. Reuse vendor wind pivots or verified skeletal deformation; no whole-tree rubber movement. |
| [Unity HDRP outdoor terrain](https://unity.com/blog/games/experience-the-new-unity-terrain-demo-scenes-for-hdrp-and-urp) | Calibrated sunlight, terrain-derived palette, GPU-instanced varied grass | Actual photoscan colors, root-only blending to optional verified ground sample, calibrated light. No global tint or dark sod islands. |
| [DICE Frostbite terrain](https://media.contentapi.ea.com/content/dam/eacom/frostbite/files/chapter5-andersson-terrain-rendering-in-frostbite.pdf) | Material classification also drives undergrowth | One terrain semantic field anchors substrate and growth, not unrelated artist masks; keep separate species biology. |
| [Guerrilla Horizon](https://www.guerrilla-games.com/read/gpu-based-procedural-placement-in-horizon-zero-dawn) | Terrain-driven streaming of world elements as player moves | Deterministic IDs, near admission before reveal, medium/forward prewarm and stable progressive visual coverage. |
| [Ghost of Tsushima studio VFX](https://blog.playstation.com/2021/01/12/how-stunning-visual-effects-bring-ghost-of-tsushima-to-life/) | Multi-scale shared wind, responsive grass motion, particles | Shared Living Air physical field once; independent small-scale foliage motion, fixed-world contact recovery; real detached petal advection. |
| [Epic Nanite Foliage 5.9](https://dev.epicgames.com/documentation/unreal-engine/nanite-foliage) / [Dynamic Wind](https://dev.epicgames.com/documentation/unreal-engine/dynamic-wind-for-nanite-foliage-in-unreal-engine) | GPU skeletal vegetation, micro-instanced branches and distance voxel representation | Native force/contact mode only on proven compatible skeletal assets with explicit promotion budget. Static grass stays root-pinned WPO; no double wind torque. Experimental; not blanket enabled. |
| [Epic Mesh Terrain 5.9](https://dev.epicgames.com/documentation/unreal-engine/mesh-terrain-in-unreal-engine) / [Nanite Content](https://dev.epicgames.com/documentation/en-us/unreal-engine/working-with-naniteenabled-content) | Localized high detail, layered terrain; true displacement on supported Nanite geometry | Use exact generated physical surfaces now; stronger soil mantle relief in isolated candidate. No assertion that existing runtime procedural mesh magically gains Nanite displacement. |
| [Unity HDRP real water](https://unity.com/blog/engine-platform/new-hdrp-water-system-in-2022-lts-and-2023-1) | Current maps, depth, ripples, geometric waves, object-driven interactions | Actual wet topology and depth attenuate shallow bands, actual rocks and physical bank geometry. No global fake foam, fake current, or texture grid. Later true local wind and flow response must respect measured wet topology. |
| [Robert Berg procedural forest](https://pixelgoat.artstation.com/projects/4bBad4) and [wind study](https://pixelgoat.artstation.com/projects/L2nmaA) | Real scans, collision-aware large scatter, small nonblocking grass layer, Pivot Painter response | Preserve authoritative gameplay colliders/IDs; use dense lightweight visual understory with actual supports; qualify branch motion and ground wind independently. |

## KappaPT-inspired renderer: not a Minecraft copied shader

The target reference is RRe36's KappaPT: [project](https://rre36.com/kappapt), [2023 rework](https://rre36.com/projects/kappapt/supporter-updates-2023-09-kappapt-rework), [2026 updates](https://rre36.com/supporter-area/supporter-updates-2026-02). Transfer the visual and transport principles rather than reproduce proprietary source: accurate visibility and indirect lighting, real colored bounce, stable reflection, volumetric path length, preserving crisp moving detail.

UE5 equivalents:
 - [Lumen GI and reflection](https://dev.epicgames.com/documentation/unreal-engine/lumen-global-illumination-and-reflections-in-unreal-engine); two-sided foliage gathers backface light attenuated by subsurface color, and indirect color derives from source material.
 - [Hardware RT](https://dev.epicgames.com/documentation/unreal-engine/hardware-ray-tracing-in-unreal-engine) and [Lumen technical specifics](https://dev.epicgames.com/documentation/unreal-engine/lumen-technical-details-in-unreal-engine); surface cache and triangle/hit evaluation tradeoff, check actual renderer path rather than a settings label.
 - [Epic Path Tracer](https://dev.epicgames.com/documentation/unreal-engine/path-tracer-in-unreal-engine), static matched-pose ground-truth reference only when practical; not real-time gameplay promise.
 - [Remedy Alan Wake 2 Northlight](https://www.remedygames.com/article/how-northlight-makes-alan-wake-2-shine) supports combined atmosphere, scattering/material interactions, HDR and rigged foliage, not just saturated exposure.

Existing actual material receipts indicate genuine masked two-sided blossoms/leaves and authored subsurface transmission channels, so no blind graph rewiring. Actual native previous shading-model readback is not proof of transmission magnitude. New optional hardware short-range contact function should improve rooted geometry, never artificially boost general occlusion. Current art calibrated sunlight and true HWGI, actual sky and atmosphere are awaiting full native review.

## Evidence and known blockers

- Combined art repair: complete source integration and prior portable tests, but full native compile not passed; it yielded to gaming mode. New native syntax fixes captured in exact repair branch.
- Six genuine tall grass models, physically seated pink carpet/debris source, authentic dark organic soil, environmentally specific fern suppression, actual detached petal source and three owned river gravel forms are integrated in current experimental art. No actual rendered acceptance yet.
- Source audit: existing tall-clump limit of 96 per 256 m² and measured mesh projected area 0.02951–0.07669 m² yields at most 2.88% projected flat coverage; count is not a dense meadow. Near and medium reveal sequencing must be updated before claiming no stationary fill.
- Detached new art is not old playable preview. Separate legitimate no-save Owner05 source pending actual visual proof.
- Isolated successors: real ground parent assembly, shared terrain/grass classification, bounded skeletal contact, stronger 10–30 cm physical forest mantle, actual dry bank morphology and shallow ripple attenuation. Do not silently activate until exact lightweight/source/native proof is adequate; combine compatible findings before one native run if feasible.
- Large purchased river stones need real support/complex collision and private content closure; no claims of use before registration and rendered checks.

## Actual combined review gate

One compatible native phase should collect near ground, protected forest, opening/field, water bank, canopy, transition and distant examples, plus locomotion/arrival/return, real environmental motion, source/physical proof, lighting readback and performance. Separate startup/UI or incompatible frame modes can use same compiled DLL without repeated compile. Directly inspect all rendered evidence before preparing owner entry; technical pass alone is not a visual pass. Matched comparison requires actual camera, time, weather, graphics and exposure checks. A single beautiful still cannot prove motion or whole-world coverage.

The owner ended gaming mode at 10:41 AM ET on December 26, 2026. Actual engineering validation resumed. Four of five portable cases passed immediately; a corrected terrain fixture confirmed the stronger soil mantle on both seeds, while the optional combined shoreline morphology still failed the final route/connectivity gate on one seed. It remains held; the original shoreline geometry, actual gravel placement and water are retained. Full native visual validation is pending.

## Actual integrated physical world evidence — later December 26

The native CompleteMantle study successfully entered the actual experimental world with the real graphics owner, hardware GI, ray-traced sun and volumetric injection. The physical terrain admitted 3,848 mantle features and 137 meadow features. It reported 109,598 raised and 20,531 lowered vertices; 42,879 were raised by more than 10 cm. Maximum rise was 0.32 m and maximum cut 0.164749 m, with 1,015,402 protected faces, unchanged water stage, signed topology and shared collision. Measured final maximum slope was 0.550199. These are actual native world-generation observations, not just a texture effect. They do not prove a full ground-cover or artistic result.

At the first settled location, nine near grass tiles were complete: 442 near units, 562 total units and 12,808 native roots; mesh-source triangle count was 3,330,080 and fallback-triangle count 316,038. The ring diagnostic expressly did not claim GPU visibility. The fuller airborne-petal simulation reported hundreds of active particles and real camera-relative projection diagnostics; actual raster visibility remains unverified. An actual spring-carpet tile seated 299 of 320 planned source groups and 9,641 actual support components, with measured maximum support gap/burial about 0.196 cm. Such counts describe geometry and placement, not beauty.

The native combined test then stopped at a wide-substrate dry-pose/material guard before its required screenshots. This is an explicit **HOLD**, not a passed visual qualification. The next action is to reconcile the actual physical surface and authentic dark material with the exact test contract and obtain actual rendered evidence before any private playable promotion.
