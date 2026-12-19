# Windward stone, forest floor and river deposits

Base `38d60c69` on `codex/verdant-aesthetica`. F1 source `52a9e043`, F2 extension and combined author `6134bf1f`. Core owns admission, playtest cameras and publication.

## Evidence

- PASS isolated. Four checks cover the two exact original graphs, footprint preservation, channel and rain inputs, wrapped gradients, directions and three source sets. All five offline shaders compiled with Windows SDK DXC 10.0.26100.0. The two constrained source reviews on `98b1a628` led to filtering only the fine relief by footprint and keeping the original materials for cost comparisons.
- FAIL private UE 5.9 authoring at `af7f8bb8`. In `V4AuthorB.log`, the BC7 build requested 1024² but the pre-save size check failed on `T_Gneiss_ORH`. The two saved textures also contained workstation-specific Interchange identifiers. Keep this project private alongside `window-aesthetica-1797640282004874000.json` (exit 1). No output from B is eligible for admission.
- PASS native authoring. `be2d4154` uses the TGA factory and checks 1024² after saving. V4AuthorC first yielded to a player before launch (75), then ran on `dc46e19c` in UE 5.9.0 CL 61469031. Private `V4AuthorC.log` records both success markers, nine texture checks, three graph digests and no shader errors. Lease `window-aesthetica-1797641691152522400.json` released with exit 0 and no contention. [Native.py](../../../../Tests/Verdant/Aesthetica/Native.py) checked project dependencies, exact shaders, source tags and absence of private paths. All 15 LFS pointers at `e2e9315f` match the checked packages, 13,518,477 bytes for F1 and 6,738,360 more for F2.
- PASS isolated binding logic with six synthetic dry, intermediate and wet examples across F1/F2. Rejected 18 synthetic defects covering inactive mix, invalid wetness and missing maps. No Unreal binding claim.
- PASS integrated F1 in the dry morning PIE route below. Core selected F1 with planting in its 106 build inputs at `1e49d944`. This return does not certify package publication or human acceptance.
- NOT RUN for this comparison. F2 in play, revised shelf or shoulder, neutral daylight, overcast, remaining Faces, rain and drying, photo and perspective changes, other seeds, saves, multiplayer and isolated GPU costs remain open.

### Matched Windward walk

Core captured the following UE 5.9.0 CL 61469031 Development WindowsEditor runs on D3D12 SM6, RTX 5070 Laptop driver 621.01 at 1280 × 720. Private receipts are `Evidence/<job>.log`, `Tests/<job>/Saved/Profiling/CSV/<trace>` and `Tests/<job>/Saved/Screenshots/WindowsEditor/Valley-<station>-<step>.png` under the shared evidence root.

| Job | Core pin | Material and companion changes | Raw trace |
|---|---|---|---|
| 106-ValleyBaseA | `7b30ca9c` | Original ground, rock and canopy | `Profile(20261218_195614).csv` |
| 106-ValleyFloorA | `24f2bdd7` | F1 + Terra T1 + grove, control canopy | `Profile(20261218_195848).csv` |
| 106-ValleyLiveA | `24f2bdd7` | Same changes plus Arbor trial | `Profile(20261218_195728).csv` |

Core's Compare.py validated all 104 samples per run, equal river sections, matching reported hardware and quality, and reverse poses. Maximum difference in logged frame fields across runs was zero. Each station covers 0–96 ticks, photographed every 8 at 24 Hz. This is sparse movement evidence from a scripted PIE camera. The trials share face 0 Morning Stillness, sun elevation 6.5°, no rain and a dry ground reservoir. No exposure setting was changed by V4. Auto-exposure history and continuous temporal stability are unmeasured.

- V05-000 → 048 → 096 looks from local (−5.64, 16.90) m toward (−9.74, 17.65) m. At closest approach the camera is 1.10 m above ground at 83° FOV. Gneiss replaces the dotted lime-grey boulder face with mineral sheets and small fracture edges. Duff breaks up the smooth green patch around the base. Vertical stretching remains near the lip. The angular highlights are also present on stock. In V05-048 the fraction with any 8-bit channel at 255 is 0.287% / 0.203% / 0.190% in table order. This is an output-image check only.
- V03-048 still has a soft transition into the creek below the finer bank. V05-strata-048 exposes a hard-edged blue shelf and a bare ring around the central boulder. That overlay still used the original LittoralBeds. Keep the canopy and geometry changes separate from material conclusions.
- VA_BOUND confirms the live F1 maps on soil, 3,000 fitted and 1,784 washed stones. The washed group retained 0.28 wetness. LiveA's post-walk snapshot reported all six distinct F1 maps at 1024² with 11 mips, 7,040 KB combined. There were no F2 maps. Screenshot readback disrupts both traces, so they cannot establish an F1 frame-time delta or 60 Hz.

For manual verification in an activated build use W and S toward and away from the boulder, V for perspective, P for a clean view and C for the field camera. Compare the bright top, shadowed side and ground contact, then the ford. These controls were not exercised by the scripted camera.

### Private editor measurements

UE material statistics on D3D12, RTX 5070 Laptop driver 621.01. Counts reflect the most expensive compiled shaders reported for these masters. Use the same bindings and usage permutations in a live comparison before inferring a performance delta.

| Original → candidate | Vertex instructions | Pixel instructions | Samplers | Additional reads in isolated DXC |
|---|---:|---:|---:|---:|
| StoneDetail → Gneiss | 139 → 139 | 808 → 937 | 3 → 6 | 9 |
| StreamDeposits → Duff | 147 → 147 | 1614 → 1706 | 3 → 6 | 3 |
| StreamDeposits → Shingle | 147 → 147 | 1614 → 1794 | 3 → 9 | 6 |

The editor pixel texture sample count stayed at 3 for both stone shaders and 0 for all three ground shaders. It misses the custom reads. `ListTextures -CSV` at 00:55:41 UTC on 19 December recorded three unique sets with PF_DXT1 / PF_BC5 / PF_BC7 at 1024², 11 mips, bias 0, streaming on, VT off. Reported maxima in KB were 704 / 1408 / 1408 per set, 7,040 KB for F1 and 10,560 KB for F1 + F2. All nine textures were unused on Entry and reported 64² at 8 KB each. That 72 KB snapshot cannot estimate in-game residency.

## What prompted the change

Windward 104 `b3d49544`, island digest `84a44bd3`. The private 104-SwimLivingA Unreal editor game ran offscreen at 1280 × 720, deterministic 24 Hz input. Frame files 00015, 00018, 00033, 00065 and 00082 show the rounded fitted boulder with large yellow-green patches, blotchy exposed soil beside fine grass, repeated triangular spruce branches, and a smooth cliff face left of the beach. 104-ReachA editor view 0085 shows pebble-sized stippling continuing almost uniformly across the bed. The bank has actual geometry and directional shadows. Some stones have almost no visible contact at this height. The sea and sky have little separation near the horizon. A few stills cannot diagnose light transport or motion.

The maximum fraction of pixels with any 8-bit channel at 255 among those five walk images was 0.012% rounded. There is no basis here for darkening the entire game. Keep the Five Faces, exposure, clouds, contact lighting and photo pipeline fixed for the material pair. Arbor owns the spruces, Terra the distant slope and Living Landscape the composition. No claim of a new silhouette, a denser population or changed lighting.

## Intended Core bindings

Only use these on the original Windward assignments. Preserve custom overrides. All paths below start at `/Game/UnwrittenLands/Verdant/Aesthetica/`.

| Slice | Target and rollback | Candidate | Change |
|---|---|---|---|
| F1 | `BoulderOverride` from `MI_StoneDetail` | `F1/MI_Gneiss` | World-projected mineral beds, broken seams, mineral flecks, more restrained lichen in recesses. Keep existing contact dirt, small-stone wear, rain and collision. |
| F1 | `BankMaterial` from `MI_StreamDeposits` | `F1/MI_Duff` | Windward turf over humus, irregular chips and decomposing needles. The terrain slopes, beach, stream and boot imprints still come from the game. |
| F2 | Same `BankMaterial`, after comparing against F1 duff | `F2/MI_Shingle` | Reuses the three duff textures. Adds size-sorted pebbles, slate and sand on the existing channel and in pockets on the beach. Revert to duff for F1 or the original for the baseline. |

`Island.cpp` chooses the bank material only on a carved bed. Leave the non-creek `TerrainMaterial` alone. `GroundWetness` comes through the existing dynamic materials. UV1 supplies `Gravel` and `Wet`. The wet sand line and the fading boot impressions stay in the inherited graph. Moisture and substrate detail within a tile are shading proxies. No new terrain or water query, independent clock, weather write, save change, placement or extra draw geometry.

The native material instances expose `TileCm` (128), `SurfaceMix` (1) and `ReliefGain` (0.92). F2 adds `ShingleCm` (128), `PebbleMix` (1), `ShoreMix` (0.47), `ShingleRelief` (0.89). Keep the neutral controls at default for the paired walk. Setting the mixes to zero is for visual diagnosis. Restore the original material bindings for the actual low-cost path.

For the default Windward candidate, Core can call [Bindings.verify](../../../../Tests/Verdant/Aesthetica/Bindings.py) with the PIE island and `"F1"` or `"F2"` after settling, outside the timed interval. This reads the active terrain, fitted stones and washed stones, checks their live parents and texture parameters, and compares shared wetness including the shingle floor. A template field alone is insufficient. `ListTextures -CSV` in the private author measures editor formats and current mips. For residency in the game, collect that command separately from clean timing on the matched route. Filter by the V4 package prefix and count each texture once per snapshot.

### Optional second rock pass

Source `2b0848eb` leaves all 15 F1/F2 packages in place. [RidgeSurface.h](../../../../Source/UnwrittenLands/Verdant/Aesthetica/RidgeSurface.h) supplies two independent choices. Core owns all activation.

- Use `BoulderPath(true)` only inside the existing paired Windward override. `F3/MI_Shoulder` keeps Gneiss weather, tint, recesses and three textures. It rotates the top texture and its normal together and delays top projection until the last tilted rings. The first draft weighted by face normals and could create seams. Use the continuous bedding height revision. The optional test flag is `-ValleyShoulder` alongside `-ValleyDuff` or `-ValleyPebbles`. Disable it for the F1 control.
- Use `F3/MI_Ledge` only on Terra's cleared, alpha-enabled dry shelf. Append it to the existing stand's async asset list before loading. Pass `Ridge.ForOutcrop(Rock.Get(), Owner.Get(), ClearSite)` to Terra. Forward existing Landscape `Wetness` through `Ridge.Weather`, then `Reset` when the stand clears. Missing assets and nonstock parents retain the original Rock material. No shadow, collision or terrain authority changes. Test with `-TerraTrial -ValleyLedge -ValleyDuff` on the approved review route. Disable Ledge on identical geometry for control.
- The shelf consumes LittoralBeds world position, RGB pigment and Wetness plus vertex alpha and normal. At buried contacts it preserves the warm dust and loses fine relief. The clear surface projects along the uphill section with a smooth phase shift. `TileCm=128`, `BedDetail=0.86`, `ReliefGain=0.81`. Both candidates reference the same F1 Gneiss maps. DXC reports three reads on Ledge and nine on Shoulder. No extra texture set or independent wetness history.
- [RidgeContact.cpp](../../../../Tests/Verdant/Aesthetica/RidgeContact.cpp), MSVC 14.44 C++20 with the Terra test include directory at `95088d92`, replayed three tree and four stone exclusions. All 9,401 triangles retained positive projected area. Projected to physical area ratio p05/50/95 was 0.826/0.946/1.099. Vertex alpha after 8-bit quantization retained 1,880 partial and 2,062 fully exposed samples, with all 8,529 buried samples at zero. In PIE check the boundary around the center stone as well as the bright crest and oblique approach. Use `Bindings.verify_ledge(land)` outside timing.
- Reproduce with `Stage.py <resolved-asset-project> <fresh-job> --ridge`, the same approved lease flags plus `-AuthorVerdantRidge` and `-ExecutePythonScript=<absolute AuthorRidge.py>` in place of the F1 author flags. Check `VA_RIDGE_AUTHORED`, both graph digests and `Native.py <private-project-folder> --ridge`. The stage verifies the original LittoralBeds package and five Gneiss packages against their LFS digests.

## Origin and cost

V4 authored the fields from equations, seeded particle footprints and millimetre heights for The Unwritten Lands. No scan, photograph, external texture, extracted geometry, purchased pack or engine source was added. The derived graphs use the project's own StoneDetail and StreamDeposits masters and instances. The latter includes FootSoil. Project-owned work is for the project's authorized repository and builds. No separate third-party attribution or license is required for these procedural inputs. No new public license is granted here.

- [F1 digests](../../../../Tools/Verdant/Aesthetica/F1.json) and [F2 digests](../../../../Tools/Verdant/Aesthetica/F2.json) identify generation sources, seeds, raw bytes, SHA-256 and NumPy version. F2 also uses the F1 tile and packing code. Raw files stay local. Each set is 1.28 m square at 1024², 1.25 mm per texel. Base color is sRGB, without baked lights. Normal XY uses DirectX UV orientation. Linear ORH stores local horizon occlusion, roughness and height with 0–1 encoding −16 to +16 mm. Opaque dielectric, no artificial transmission, no geometry displacement. Heights drive slopes, deposition or absorption. No effect on collision.
- F1 pixel expression adds nine texture reads on stone, three on duff. F2's shingle ground has six total, including three explicit-gradient samples inside the bank/shore branch. This is from isolated DXC ps_6_0 output. A compiler can flatten branches. The material statistics panel can omit custom reads. No measured frame delta follows from these counts.
- With BC1 for base, BC5 for normal and BC7 for ORH, the estimated block payload at all eleven levels through 1×1 is 3,495,320 bytes per unique set, 6,990,640 bytes for F1 or 10,485,960 bytes for all three. This excludes headers, padding, transient allocations and streaming overhead. Native cook format, sampled residency, upload cost, overdraw, shader and shadow pass costs require measurement. Existing mesh, instancing, culling and fallbacks remain. The game's 104 walk logged D3D12 SM6, RTX 5070 Laptop driver 621.01, VSM, Lumen GI and reflection allowance, and a final 1000 MB streaming pool setting. This material change makes no request to convert the procedural ground to [Nanite](https://dev.epicgames.com/documentation/en-us/unreal-engine/nanite-virtualized-geometry-in-unreal-engine) or raise [Lumen](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine) settings. Check actual indirect response and residency on the shared route first.
- Investigated [Rock Face 03](https://polyhaven.com/a/rock_face_03) by Dario Barresi and Rico Cilliers at 2.7 m, and [Forest Ground 04](https://polyhaven.com/a/forest_ground_04) by Rob Tuytel at 3.2 m. [Poly Haven's license](https://polyhaven.com/license) permits CC0 asset reuse and redistribution. [ambientCG's license](https://docs.ambientcg.com/license/) also allows raw or modified CC0 assets. These are leads only. No third-party files were fetched into the project. Any future import needs a per-file version, digest, units, rights and editor review. Keep proprietary assets and raw scans out of public Git.

## Reproduction and acceptance

From the repository root under the storage guard, use a fresh output directory. Run `python -B Tools/Verdant/Aesthetica/Bake.py F1`, then `python -B Tools/Verdant/Aesthetica/Shingle.py` and `python -B Tests/Verdant/Aesthetica/Check.py --dxc <SDK-dxc.exe>`. The runs refuse to replace an existing bake. `Stage.py <resolved-asset-project> <fresh-job> --bars` copies four verified LFS sources and nine verified inputs into a private content-only Entry project under the ignored test directory. Under Core's single lease and handoff, run that project offscreen with `-ExecutePythonScript=<absolute Author.py> -AuthorVerdantV4 -AuthorBars -unattended -RenderOffscreen`. Use the exit code, lease outcome, clean shader logs, both VA markers and `Tests/Verdant/Aesthetica/Native.py <private-project-folder>` before admitting its new assets. Never overwrite an edited asset.

For V05, match the clearing boulder on the right, oblique approach, pause, close view, reverse and return to the meadow. Check the same ground before and after V, then photo focus. V03 should cross from exposed soil through wet gravel and back with rain and drying, including boot tracks. Keep route, world, camera, exposure, weather, preset, resolution, machine and warmup fixed. Include the Five Faces, neutral noon and overcast. Inspect the middle distance for repeated veining or a moving color boundary and the ford for specular crawl. Compare against F1 before enabling F2. Take clean timings separately using the existing observatory.
