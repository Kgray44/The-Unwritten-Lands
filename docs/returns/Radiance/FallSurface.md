# Facing the fall

Private review against d3b38d3ca76bc5edfd7cfcaaa48958f5e548aa29. Portable and archive checks PASS. Authoring, compiler, live binding, visual outcome, timing and human acceptance NOT RUN. No asset included.

## First trial for Core

The lower sheet has a bright, nearly horizontal band even between white strands. Test the existing slope frames as the basis for the water normal. Change only Tangent Space Normal on an isolated copy of the existing Single Layer Water master. No replacement lighting, extra film, camera adjustment, global exposure, flow change or edit to the stock ocean.

1. Take this change in the four Radiance leaves. With the existing private UE 5.9 author lease, run `Tools/Radiance/AuthorFall.py` in a fresh isolated editor using `-unattended -NoSourceControl -RenderOffscreen -AllowCommandletRendering -RadianceFallOutput=/Game/UnwrittenLands/Radiance/M_FallSurface`. Keep the output flag unquoted. The required second output is `MI_FallSurface` beside it. Both destinations must be new. The script checks both original files and graph identity, duplicates the pair, changes only the master switch and reparents the new instance. Reject compile errors, missing authored receipt, changed overrides, unexpected packages or partial output. Do not overwrite an earlier result.
2. Core only, in UI/WayfinderII/SurveyWalk.h include `../../Radiance/FallSurface.h`. At the existing Pool MID creation in FSurveyWalk, use this local parent. Leave the scalar writes and section assignments intact.

```cpp
UMaterialInterface* PoolParent = Island.OceanMaterial.Get();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
PoolParent = Radiance::FallSurface(*Camera->GetWorld(), PoolParent, Shape.Grid.Fall.has_value());
#endif
Pool.Reset(UMaterialInstanceDynamic::Create(PoolParent, Camera));
```

3. Use the private Valley161W BookRoute with unchanged profile, standalone Development editor, -game -unattended -RenderOffscreen -WaymarkTest -BookRoute -SaveToUserDir, absolute private -UserDir covering Saved and UNWRITTEN_REVIEW_ROOT. Add only `-RadianceFallNormal` in B. Require `RAD_FALL_SURFACE original=1 admitted=1`, matching PROVINCE_SLOPE/FOAM/CLIFF and actual shader readiness before B counts. A successful load alone cannot prove drawn pixels. The parent covers the survey Pool including level neighbours. The static ocean is untouched. Control without the switch uses the existing MID parent. Missing, redirected or unexpected assets fall back. No flag for an arbitrary runtime path.
4. Repeat the ordinary walk and photograph on each seed at matched pose, lens, weather, exposure policy, motion phase, actual raster and output. Include a short side drift and a settled lip. Check the world normal pass in a separate diagnostic if available. Reject a new seam, dark holes, sparkle, changed pool reflection, missing strands or coarser shadow. In W52 and W81 seek a smaller gap-to-above jump at comparable wall and pool levels. Keep W23 as a weaker-band control. Verify details in motion. If the stripe persists, isolate the overlaid spray with `-NoProvinceFoam` in both arms. `-NoProvinceWaterSlope` should erase any geometric distinction between the two parents on front-facing level frames. Neither ablation is an acceptance picture. Preserve normal photo rendering.
5. Compare clean frame and GPU times with matched, warmed, uninstrumented routes. Budget one additional parent shader permutation and duplicate material/instance load, one guarded selection per survey Pool creation and a per-pixel tangent transform on that Pool. No new mesh, draw pass, texture, readback, per-frame query or proposed global setting. Compiler and GPU cost unknown. Revert by dropping the flag, then the caller and optional assets before the header.

## Why this one switch

In the pinned L_Windward the serialized OceanMaterial resolves to MI_RiverSurf, whose parent is M_RiverSurf. Its bTangentSpaceNormal flag is clear. The normal expression returns a ripple about +Z without a face basis. SurveyWalk.h already splits fully submerged triangles steeper than a 0.25 grade, sums area normals across patches and sets T = normalize(Nz,0,-Nx). Level neighbours use independent +Z and +X. The survey places the component with no rotation. UE 5.9 MaterialTemplate.ush applies the tangent basis only when requested. [Epic's material reference](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-material-properties) explains the switch. [Epic's water pass](https://dev.epicgames.com/documentation/en-us/unreal-engine/single-layer-water-shading-model-in-unreal-engine) includes other contributions such as sky, captures, screen reflections and light through the water. The PNG cannot identify a ray hit or prove the cause of the band.

The test uses unit direction I into the surface and R = I − 2(I·N)N. With no ripple the trial follows N. On level front faces the basis is identity even with ripple. As a scale check only, a hypothetical 4 m run at the three logged heads and a front ray pitched down 6° changes the smooth air/water [Fresnel reference](https://pbr-book.org/4ed/Reflection_Models/Specular_Reflection_and_Transmission) from 52.53% at grazing incidence to 2.04–2.05%. The reflected direction turns from +6° to 138–143° in the XZ plane. The runs and exact photo incidence are unknown. These numbers are neither shader brightness nor an exposure target.

For 960 oblique combinations across five grades, four bearings, four camera offsets, three pitches and four ripple vectors, median unsigned reflected-ray deviation from the smooth geometric reference was 58.43° stock and 9.54° trial. Maxima were 145.87° and 16.30°. Trial closer on 931. All 29 exceptions were grade 0.251 where a ripple can incidentally cancel the missing tilt. The direction test counts 115 back-facing stock micro normals and zero trial, so it deliberately avoids extrapolating radiance there. Another 72 held-out cases covered 0.2–12 m assumed runs and axis-aligned through oblique drops. These tests exclude interpolation, packing, SSR, refraction, foam and adaptation.

## Valley161W originals

W22 is a nearby walk with HUD. W23, W52 and W81 are different photos, not a before/after pair. Pinned 1280×720 PNG rectangles in FallOptics.py measure display codes Y′ = .2126R + .7152G + .0722B. Mixed windows include boundaries. No channel reached 255 in the sampled windows. The display does not establish pre-tonemap clipping.

| Screen | Seed | Steep faces | Foam median / p99 | Foam ≥235 | Band / above | Pool | Wall p10–90 |
|---|---:|---:|---:|---:|---:|---:|---:|
| 22 | 232 | 53 | 227 / 237 | 5.96% | 176 / 167 | 201 | 185–193 |
| 23 | 232 | 53 | 223 / 233 | 0.04% | 167 / 156 | 196 | 176–188 |
| 52 | 204 | 54 | 232 / 246 | 41.55% | 204 / 119 | 198 | 98–138 |
| 81 | 17437 | 61 | 230 / 243 | 32.74% | 232 / 128 | 212 | 97–128 |

- **Strands.** SurveyFoam.h sends one climate-light tint across all tracks. The pinned SprayMaterial is M_Spindrift, with unlit brightness and translucent coverage. Repeated layers can flatten contrast without 255. This switch leaves that overlay and any local illumination work separate. [Waterfall field guidance](https://capitalphotographycenter.com/blog/article/tips-for-photographing-waterfalls/) highlights the exposure conflict between white water and shaded surroundings. Check both ends before considering any metering change.
- **Walls.** W23 streak mean absolute horizontal/vertical differences are 4.01/1.31 codes, W52 edge 8.01/3.48. W81's main wall is 2.28/5.02. Orientation and local variation differ. TerrainMaterial resolves to MI_Afterwash. The optional Bedrock path needs fully permitted dry rings in FallRock.h. Only 18/5/19 near faces were reported moved. These counts cannot locate a specific pixel. Smooth silhouettes and stretched surfaces warrant a geometry and mapping check independently.
- **Bounce.** [This Zion cascade photograph](https://www.morninglight.us/photo/out-of-the-narrows/) documents reflected wall light. [Helbig et al.](https://journals.ametsoc.org/view/journals/atsc/66/9/2009jas2940.1.xml) distinguish visible sky and terrain-reflected shortwave flux in complex relief. Neither supplies a universal fill colour. Check sky openings and the opposite sunlit wall independently. If Lumen is active, inspect [scene and surface cache coverage](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine) of procedural walls before assuming a missing diffuse bounce. Do not bake a warm wash into the photo route.

## Reproduce without Unreal

```
python -B Tests/Radiance/TestFallOptics.py --content <project/Content>
python -B Tools/Radiance/FallOptics.py --originals <Valley161W/WindowsEditor>
```

The first command checks six cases including the exact serialized references on these assets only. The second verifies the four image digests. Optional `--candidate <directory>` prints a second table with the same filenames and windows. Confirm registration independently and discard mismatched poses.
