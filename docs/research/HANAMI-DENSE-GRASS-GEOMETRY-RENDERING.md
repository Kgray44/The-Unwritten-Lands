# Hanami dense meadow geometry, wind and rendering

**Engineering research and acceptance plan | 26 December 2026**

## Objective and evidence boundary

The player should encounter a genuinely living meadow, with tall grass moving in gusts, irregular dense stands, gradual transition into thinning canopy, and physically rooted foliage. Shaded woodland should retain its distinct fern, shrub, moss, petal and litter roles. Do not turn steep rock, wet banks or densely shaded ground into a uniform lawn. A count of roots, a green substrate alone, or a few showcase clumps cannot demonstrate this goal. The existing playable world remains a separate release boundary.

This note combines published primary engineering guidance, actual source geometry measurements from the owned assets, and a future qualification plan. Source triangle counts and projected areas are not GPU performance, visible ground cover, native motion, or owner visual acceptance. The new lower-cost tall-grass candidates are not approved for placement until their actual native geometry, alpha, wind and physical seating have passed.

## 1. Why the existing meadow is visibly sparse

Six authentic opaque modeled blade-clump sources were measured at their authored scale. Their connected bottom roots, original source triangles, actual native fallback triangle counts and geometric top projection were read independently. The original meshes are untouched.

| Source form | Native height (m) | Native roots | Original triangles | Fallback triangles | Source top projection (m├âΓÇÜ├é┬▓) |
|---|---:|---:|---:|---:|---:|
| Mid-tall 1 | .413 | 19 | 4,940 | 490 | .02951 |
| Mid-tall 2 | .361 | 25 | 6,500 | 564 | .04106 |
| Mid-tall 3 | .366 | 41 | 10,660 | 767 | .07084 |
| Tall 1 | .630 | 22 | 5,720 | 563 | .04178 |
| Tall 2 | .644 | 27 | 7,020 | 634 | .05407 |
| Tall 3 | .518 | 35 | 9,100 | 789 | .07669 |

The strongest projection per root is .00219105 m├âΓÇÜ├é┬▓/root (last source). Let P be the sum of original geometric projections for placed sources. The bounds are:

- Near tile area 16 ├â╞Æ├óΓé¼ΓÇ¥ 16 = 256 m├âΓÇÜ├é┬▓; 96 clumps, 2,000 roots, 850,000 original triangles, 95,000 fallback triangles. Roots alone give P ├â┬ó├óΓé¼┬░├é┬ñ 4.3821 m├âΓÇÜ├é┬▓ or 1.712% of the tile. The naive count-only bound, 96 ├â╞Æ├óΓé¼ΓÇ¥ .07669 = 7.36 m├âΓÇÜ├é┬▓, ignores the root cap.
- Medium tile: 24 clumps and 850 roots. The clump-only bound is P ├â┬ó├óΓé¼┬░├é┬ñ 1.8405 m├âΓÇÜ├é┬▓ or .719% of the tile.
- The stationary 5 ├â╞Æ├óΓé¼ΓÇ¥ 5 resident territory is 6,400 m├âΓÇÜ├é┬▓. The total 32,000-root cap yields P ├â┬ó├óΓé¼┬░├é┬ñ 70.1136 m├âΓÇÜ├é┬▓, or 1.096%. This is an upper bound for source projection SUM; overlapping silhouettes reduce the actual union. Eligible meadow may be much smaller than the entire square, and the oblique visible grass canopy is a different measurement.
- Original geometry and render fallback are different representations. Neither source-count nor fallback-count arithmetic estimates actual Nanite raster triangles, hardware-ray-tracing geometry work, masked overdraw or shadow cost.

This explains why adding thousands of roots can still leave bare ground visible. A 10% local projected-source sum on a small physically suitable 1.1m-radius stand is an interim engineering target, not proof of a lush continuous field. No plausible asset-activation claim should be based on this number alone.

## 2. Better geometric stock, not stretched grass

The current original tall meshes remain useful for detailed close stems and naturally varied silhouette. They are poor candidates for complete low-cost meadow fill: even the strongest source uses about 118,665 original triangles per m├âΓÇÜ├é┬▓ of projected source area. The previously assessed short opaque clumps are even less efficient per projected area; the dense sod-like alternatives were visually held.

Two existing owned authored Project Nature grass forms are promising for a materially different coverage layer:

| Candidate | Native height | Native measured width/depth | Actual LOD triangle roster |
|---|---:|---:|---|
| Tall economy 05 | .847m | .505 ├â╞Æ├óΓé¼ΓÇ¥ .433m | 274 / 137 / 69 / 64 |
| Tall economy 09 | .779m | .327 ├â╞Æ├óΓé¼ΓÇ¥ .455m | 155 / 78 / 64 / 64 |

The grouped native source audit completed exit 0 in 80.86 seconds. It independently read original source geometry (274 and 155 triangles respectively) and all eight native render LODs, verified original masked two-sided foliage, 0.3333 opacity clip, respective own PivotPainter position/extent bindings, and exported five original source images. The selected dependency bytes and original staged mount metadata were unchanged. The 8,192 ├ù 8,192 opacity export and 4 ├ù 2 (05) / 3 ├ù 2 (09) position and vector exports were confirmed from their file headers. Commandlet texture object size reports were 32 ├ù 32, so these original export dimensions are not a runtime GPU-resolution claim. Exact source evidence status: native source/LOD/textures verified, root/alpha decode and wind pending. This is not yet proof of physical roots, rendered opacity or actual wind. The earlier low-cost short form (18.3cm high; 68/64/64/64 triangles) had measured alpha source projection near .007m├âΓÇÜ├é┬▓, but its full visible directional root/tip qualification was held. Do not activate it as a fallback merely because it is cheap.

For a 10% source projection sum over 6,400 m├âΓÇÜ├é┬▓ under a hypothetical triangle-only 1.2M budget, the required efficiency is 640/1,200,000 = .0005333 m├âΓÇÜ├é┬▓ per triangle. The 155-triangle form would need ├â┬ó├óΓé¼┬░├é┬Ñ.0827m├âΓÇÜ├é┬▓ projected alpha area at its first LOD; at a 64-triangle LOD, ├â┬ó├óΓé¼┬░├é┬Ñ.0341m├âΓÇÜ├é┬▓. The 274-triangle form would need ├â┬ó├óΓé¼┬░├é┬Ñ.1461m├âΓÇÜ├é┬▓ at its first LOD. A rectangular mesh bound is not foliage coverage; actual UV-masked projection must be measured. The existing instance and root caps cannot be silently reused or inflated to assert larger coverage. A new low-cost layer needs its own measured shared residual budget and an explicit per-distance residency and source-root accounting model.

## 3. Authentic source qualification

Read both original owned donors in one native source audit. Verify package dependency closure, native scale, source and all authored LOD corner geometry, UV0 alpha source, UV1 PivotPainter cell membership and the actual bound position and vector textures. Keep the original packages and material graph unchanged. Compute per-LOD projected alpha union using actual source texture samples and the actual clip threshold, not a rectangular bounding box or opaque plane. Report projection per source triangle, candidate root groups and physical bottom points separately.

Root identity is physical, not just a pivot texture index. For each authored group:

1. Read the original undeformed lower geometry and the native render LOD lower vertices. Verify that the root group and physical heel survive LOD transitions at the authored scale.
2. Decode actual PivotPainter texels and parent hierarchy; confirm frame and units against real mesh coordinates, rather than fitting a convenient axis conversion. Keep source root candidates distinguishable from shader-bound pivots.
3. Seat the actual physical roots against the accepted terrain triangles. Reject wet/unsupported terrain, excessive burial, hovering roots, or overlap with trunks, rocks, route clearance and other rooted plants. No arbitrary scale or blade stretching.
4. Use the real original material response and the already authoritative Living Air gust velocity once. A shared world clock and sampled local breeze are useful; weather reapplication or camera-relative artificial gust is not. Verify visible root stability, independently visible tip motion, directional response and actual calm recovery across the same fixed sources and LODs. Registration and logical ID evidence alone are insufficient.

A botanical role must be admitted only after its source, root geometry, material and visible wind qualification. If the cheap source fails any of these, retain the held evidence and choose another real source; do not repurpose the dark lawn sod or invent successful roots. A native source audit is not a world/render trial.

## 4. Rendering and streaming architecture

**Primary candidate: ordinary CPU-batched ISM/HISM with GPU material motion.** Existing terrain is a custom procedural mesh, not an automatically available Unreal Landscape grass map or height RVT. Use the authoritative physical triangle sampler, stable world IDs and existing ecological placement. Compute immutable tile plans off the game thread, bind native-scale instances in bounded batches, and keep real near contact ownership. Retain authentic mapped grass PBR at long distance as continuous ground substrate, while distinct geometry provides real silhouettes from near and medium distance. Do not cover excluded rock/water/shadow habitat.

- Epic's [Instanced Static Mesh guidance](https://dev.epicgames.com/documentation/unreal-engine/instanced-static-mesh-component-in-unreal-engine) describes shared material/mesh instancing, per-instance LOD in current ISM, and the tradeoff between hierarchical culling of many stationary non-Nanite instances and ordinary ISM. Use actual measured choice for the non-Nanite tall economy sources. WPO moves the blades without changing each root transform or rebuilding a hierarchy every frame. Do not assume registration equals actual pixels.
- [Runtime hierarchical generation](https://dev.epicgames.com/documentation/unreal-engine/runtime-hierarchical-generation) supports multi-resolution grid cells around real generation sources. For this terrain, retain a world-fixed stable candidate key, deterministic medium/near prefix and generation-safe retirement. The optional settled prefix/stationary prewarm design keeps the existing budget and completes its registered medium ring before first reveal. Moving-window travel, material and GPU residency still require native proof. Prefer forward prefetch and gradual source complement, not a visible circular carpet under the camera.
- Epic's [Nanite geometry overview](https://dev.epicgames.com/documentation/unreal-engine/nanite-virtualized-geometry-in-unreal-engine) describes cluster streaming and adaptive visible detail; WPO displacement affects cluster bounds, and the fallback mesh is commonly used for ray tracing. Preserve authored foliage representation and measure actual raster, shadow, and RT cost. Do not interpret fallback triangle metadata as a second automatically qualified mesh or disable Nanite to get extra rooted blades.
- Epic's [GPU PCG guide](https://dev.epicgames.com/documentation/unreal-engine/using-pcg-with-gpu-processing-in-unreal-engine) supports GPU point processing and static mesh spawning, but its experimental GPU-only procedural component omits ray tracing, distance-field lighting, navigation, collision/physics and persistence. That is an unacceptable default for our HWGI/real contact requirement. It could be a distant decorative study only after independently verifying equivalent lighting and silhouette. The guide also distinguishes collision-height upload and virtual texture sampling; no current PMC ownership or RVT warm-up has been established.
- Epic's [Lumen Performance Guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-performance-guide-in-unreal-engine) and [Ray Tracing Performance Guide](https://dev.epicgames.com/documentation/unreal-engine/ray-tracing-performance-guide-in-unreal-engine) explain that large overlapping instances increase HWRT cost, and evaluating WPO in ray tracing can require more acceleration-structure memory and dynamic geometry updates. Standard ISM/HISM is not automatically a guarantee that moving grass shadows/reflections are correct. Inspect actual RT participation, masked overdraw, ray tracing WPO and VSM cache cost. Do not quietly turn off RT, alter exposure or sacrifice contact to meet timing.

## 5. Shared wind, motion and contact

Sucker Punch's [GDC procedural grass session](https://gdcvault.com/play/1027214/) describes an individual GPU blade renderer for large fields. Their lead VFX artist's [PlayStation developer article](https://blog.playstation.com/2021/01/12/how-stunning-visual-effects-bring-ghost-of-tsushima-to-life/) explains coordinated coarse/fine gust patterns, terrain-aware particles and damped return after player contact. Those concepts motivate a consistent wind authority and GPU micro-motion; they do not establish that this project has their renderer or that a decorative material can replace physical world data.

Use the existing Living Air owner for sampled terrain/canopy/weather/gust. Original grass WPO can use actual velocity as the low-frequency control, with authentic per-blade detail. Keep planted roots stable; local character contact should be an actual grounded-world event. A finite damped response is a future material study, not an invented bend force or a new actor collision. Petal advection should use the same real atmosphere with its own aerodynamic/settling model, no camera cloud or fabricated branch shedding.

Epic's [Dynamic Wind for Nanite Foliage](https://dev.epicgames.com/documentation/unreal-engine/dynamic-wind-for-nanite-foliage-in-unreal-engine) documents GPU skeletal force simulation, push capsules and promotion/demotion. The current shared parametric skeletal wind path is not force mode. Mode1 requires separately measured promotion-pool budgets, actual skeletal wind mass data and independent visual root/contact proof. Existing static grass meshes are not skeletal Dynamic Wind recipients. External velocity volumes add independent aerodynamic effects in the installed implementation: do not register full local wind on top of global wind and imply a single physical gust.

## 6. Actual gameplay acceptance

Qualification is a small number of efficient, matched native visits with independent evidence rather than repeated disconnected showcase images.

| Gate | Actual evidence |
|---|---|
| Source and terrain | Exact source identity, native scale and per-LOD root/UV/material closure; real terrain triangle seats and canopy/light/moisture/rock eligibility; no duplicate root IDs or changed other botanical roles. |
| Coverage | Predeclared mapped meadow strip/near patch, same fixed camera and terrain; distinguish intentionally bare wet/rock/shade from eligible bare ground. Report actual registered projection and actual raster grass-color/silhouette coverage separately, including longest unexplained eligible bare stretch. Visually require rich tall contiguous-looking stands and natural transitional gaps, not dark plugs or even rows. Near closeup, eye-level travel, medium and raised wide images. |
| Streaming | Actual arrival reveal only after required resident tiles, no stationary gradual fill or repeated scene mutation during camera hold; native Nanite/LOD readiness when visible. Stable world IDs and no abrupt ring-shaped disappearance while walking. Measure first-load and moving-window cadence separately. |
| Wind/contact | Same real calm/breeze/gust states, actual root/tip features across at least two locations and native source LODs, no root glide, genuine visible differential bending and settling after passage; confirm sample time lag. No claim of physical contact from WPO alone. |
| Rendering | Same HWGI, hardware RT, VSM, calibrated eye adaptation, resolution and zero motion blur; actual Lit/BaseColor, shadow/RT contribution and temporal velocity evidence. Distinguish genuine dark pigment, foliage shading and ground exposure rather than global saturation fixes. |
| Performance | Repeated actual moving and stationary legs, no capture/trace in timed leg; report CPU/game/render/GPU frame distributions, p95/p99, 1% low, stream-job and game-thread admission time, memory vs GPU budget, actual instance and ray-tracing cost. Target smooth 60 rendered FPS, not average alone or hidden quality reductions. |

Only a successful matched native visual, physical, temporal and performance result plus owner review permits promotion. Current source bounds are diagnostic evidence. The completed low-cost donor source audit is an admission prerequisite; its actual independent alpha/root result, native wind and physical test and matched terrain visual assessment remain separate. It is not a completed meadow transformation.

## Actual post-gaming source mask readback (December 26, 2026)

Both Project Nature donor sources completed the native asset readback (80.86 seconds; all original packages and mounted metadata unchanged). The subsequent offline measurement of the actual exported authored opacity textures and render LOD meshes found:

| Asset | LOD0 triangles / masked projected union | LOD1 | LOD2 | LOD3 |
|---|---:|---:|---:|---:|
| Grass 05 | 274 / 0.012008 m² | 137 / 0.010308 m² | 69 / 0.007088 m² | 64 / 0.006956 m² |
| Grass 09 | 155 / 0.007396 m² | 78 / 0.005444 m² | 64 / 0.004856 m² | 64 / 0.004856 m² |

These are sampled source-mask top-down projected unions, not actual screen coverage, GPU alpha, or wind response. Both candidates failed to establish a verified PivotPainter coordinate mapping; the LOD root-cell roster and 0.8 cm heel-delta checks were not satisfied. They remain **held** for qualification, not admitted to the primary field layer. Vertical grass can look fuller at eye level than its top-down footprint indicates, but that requires actual matched rendered evidence. The source measurement also does not support a claim of continuous geometric coverage at the existing fallback-triangle budget. No default activation, no shader/material replacement and no transfer of original packages occurred.

## Follow-up: the actual root coordinate basis and a genuine low-cost derivative

The native source material graph was inspected against the actual installed PivotPainter implementation. Position decode is the raw RGB position transformed from instance to world space; it does **not** contain a guessed axis permutation. The vendor wind graph applies rotation using the decoded pivot and the pre-WPO world position. The observed original pivots sit up to 8.241 cm (Grass 05) and 6.690 cm (Grass 09) from the physical heels. Under an illustrative 10-degree rigid rotation, the maximum possible heel displacements are approximately 1.44 cm and 1.17 cm. This is a geometric upper bound, not a measured animation.

Topology inspection of the real source connected triangles identified eight authentic blade strips in Grass 05 and six in Grass 09. All 429 triangles are accounted for exactly once; each strip has two actual lower endpoints and a connected mesh-edge emergence. The lower LODs alter the true heel geometry and are therefore held. The planned private derivative uses only original LOD0 triangles and retains their coordinates, UVs, normals, tangents and colors. Correcting the corresponding stored pivot RGB to the measured physical heel midpoint in the verified instance-space frame conserves the original parent-index bits and authored vector texture. The two endpoint radii from the proposed pivot are no more than 0.395 cm and 0.306 cm for the two families, giving illustrative 10-degree bounds of 0.069 cm and 0.053 cm. Quantization of the proposed half-float midpoint is at most 0.002583 cm.

This is not a claim that the new asset already exists or has been validated in UE. An isolated author/fresh-reopen driver is prepared, with strict exact source triangle and material readback. After that, actual physical terrain rays, GPU root/wind motion, actual eye-level grass density, frame pacing and hardware ray-traced lighting must pass. The genuine blade geometry can offer more useful local density without a second fictional lawn layer; whole-meadow coverage must be measured instead of extrapolated from individual blade counts.

The strict connected-source portable seating fixture subsequently compiled and passed on both an actual test flat surface and a 0.15-grade synthetic slope. It retained all fourteen source strips, 28 physical heel endpoints and exactly 429 triangles in both cases. This verifies the explicit seating and residual-budget mathematics for the extracted source topology. It does not verify Unreal asset authoring, actual terrain collision, GPU-root motion, or rendered coverage.

### Actual source-mesh and placement qualification

Private native authoring and independent reopening qualified 14 blade meshes extracted from actual licensed grass assets. All 429 original triangles remain represented once across the selected blades. Independent native mesh-description and rendered-LOD attributes preserve the original material UV channels, vertex colors, normals, tangents and bitangents. The generated lightmap remains separately valid and is not confused with the vendor wind/material UVs. A separate geometry conversion API returned empty rows for sparse source triangle IDs, but direct native triangle topology and actual render geometry independently confirmed the retained source. The original source assets are untouched.

The combined standalone placement fixture also passed with near/medium budgets of 400/260 lower-complexity blade units in eligible sixteen-meter tiles. The added blades use the existing terrain-root trace, stable shared root identity and global root/triangle budgets; they do not create a second competing grass system. These are source and placement proofs. Genuine native wind deformation, rooted visibility, rich visual continuity with tall grasses, and frame pacing still require the combined rendered world.

### Gust boundary: shared atmosphere versus bounded plant response

The first integrated build loaded all 14 authentic blade types but stopped at the initial native grass update because the actual common wind was (6, 2) m/s, magnitude 6.3246 m/s, above the adapter's six-meter-per-second visual qualification range. The corrected source preserves this real vector for every consumer and publishes the same current sample through the existing wind owner before the grass reads it. Only the vendor artistic strength is saturated continuously at its qualified range; direction remains the true heading. A strict standalone test passed the exact realized wind, reversed heading, ordinary breeze, calm, and nonfinite inputs. Native rendered root movement and tip displacement remain separate from this numerical test.

This distinction follows the useful principle in [Crytek's original Crysis vegetation chapter](https://developer.nvidia.com/gpugems/gpugems3/part-iii-rendering/chapter-16-vegetation-procedural-animation-and-shading-crysis): wind can drive a bounded vegetation excursion without limiting the entire atmospheric field. [Epic's Nanite guide](https://dev.epicgames.com/documentation/unreal-engine/working-with-naniteenabled-content#using-max-world-position-offset-displacement-with-nanite) additionally describes the spatial world-position-offset displacement bounds that may be relevant if a specific native material uses that path. Neither is evidence that our imported meshes are visually accepted, and neither justifies clipping the physical wind reaching sails, water, petals or trees.

### Actual rendered coverage is not the same as actual root count

In the corrected combined scene all nine near tiles were resident: 7,544 grass units with 27,083 physically seated root endpoints in the loaded area. The first actual forest shots nevertheless show widely separated blades and a bare forest floor. Analysis of real blade geometry and tall clump projection gives an optimistic maximum 31.76 square meters of projected grass geometry across the 2,304-square-meter near ring, about 1.38%, before transparent alpha and overlap. The new individual PN blades are thin and upright by design; 400 per sixteen-meter tile is only 1.56 blades per square meter. Increased grass everywhere would violate habitat intent and cannot deliver a rich forest. A targeted open-meadow source-area allocator, distinct shade-tolerant floor vegetation, and visually coherent source materials under real canopy are different problems and must be verified independently in one grouped world.

### Exact source motion and botanical stock refinement

Two original broad-leaf ground plants completed a genuine calibrated 56-capture GPU vertex-displacement diagnostic. The independent readback passed their original three-dimensional root and leaf-tip pairs, retaining a root tolerance of 0.20 cm and calm return of 0.10 cm. This separates measured native material deformation from occlusion-prone raster silhouette tracking; actual gameplay wind ownership remains a separate gate. A fine native grass source experiment also retained the original 48-blade prefix and added 152 real blade units to appropriate open-edge patches within the same shared root and triangle budgets. Its measured source alpha projection sum increased from 0.06166 to 0.267952 m² in the fixture; this is not a visible-area union or world raster coverage measure.

A subsequent native inventory read all 39 previously underused owned Cloviren models. Finer geometric source triangle unions show full original tall grass near 0.262 m², mid-tall 0.208 m² and short-mid 0.161 m², versus 0.077 m² for the prior optimized tall form; selected genuinely blade-like bush forms span broader physical coverage. Their native proportions differ, so large tussocks must not become uniform meadow stock. Some high-coverage models have wider root-height spans and cannot meet a flat root seat without a terrain-aware solution. The vendor bush instance also disables its parameter collection, so a real Living Air-owned material binding and native differential motion are mandatory before production admission.
