# Windward stone, forest floor and river deposits

Base `38d60c69` on `codex/verdant-aesthetica`. F1 source `52a9e043`, F2 extension and combined author `6134bf1f`. Core owns admission, playtest cameras and publication.

## Evidence

- PASS isolated. Four checks cover the two exact original graphs, footprint preservation, channel and rain inputs, wrapped gradients, directions and three source sets. All five offline shaders compiled with Windows SDK DXC 10.0.26100.0. The two constrained source reviews on `98b1a628` led to filtering only the fine relief by footprint and keeping the original materials for cost comparisons.
- FAIL private UE 5.9 authoring at `af7f8bb8`. In `V4AuthorB.log`, the BC7 build requested 1024² but the pre-save size check failed on `T_Gneiss_ORH`. The two saved textures also contained workstation-specific Interchange identifiers. Keep this project private alongside `window-aesthetica-1797640282004874000.json` (exit 1). No output from B is eligible for admission.
- PASS native authoring. `be2d4154` uses the TGA factory and checks 1024² after saving. V4AuthorC first yielded to a player before launch (75), then ran on `dc46e19c` in UE 5.9.0 CL 61469031. Private `V4AuthorC.log` records both success markers, nine texture checks, three graph digests and no shader errors. Lease `window-aesthetica-1797641691152522400.json` released with exit 0 and no contention. [Native.py](../../../../Tests/Verdant/Aesthetica/Native.py) checked project dependencies, exact shaders, source tags and absence of private paths. All 15 LFS pointers at `e2e9315f` match the checked packages, 13,518,477 bytes for F1 and 6,738,360 more for F2.
- PASS isolated binding logic with six synthetic dry, intermediate and wet examples across F1/F2. Rejected 18 synthetic defects covering inactive mix, invalid wetness and missing maps. No Unreal binding claim.
- NOT RUN on this return at native handoff. V05 and V03 matched play, weather and lighting, other seeds, photography, old saves, multiplayer, GPU and in-game streaming measurements, cook, package and human acceptance need Core integration. The private authoring project runs the engine Entry map.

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

## Origin and cost

V4 authored the fields from equations, seeded particle footprints and millimetre heights for The Unwritten Lands. No scan, photograph, external texture, extracted geometry, purchased pack or engine source was added. The derived graphs use the project's own StoneDetail and StreamDeposits masters and instances. The latter includes FootSoil. Project-owned work is for the project's authorized repository and builds. No separate third-party attribution or license is required for these procedural inputs. No new public license is granted here.

- [F1 digests](../../../../Tools/Verdant/Aesthetica/F1.json) and [F2 digests](../../../../Tools/Verdant/Aesthetica/F2.json) identify generation sources, seeds, raw bytes, SHA-256 and NumPy version. F2 also uses the F1 tile and packing code. Raw files stay local. Each set is 1.28 m square at 1024², 1.25 mm per texel. Base color is sRGB, without baked lights. Normal XY uses DirectX UV orientation. Linear ORH stores local horizon occlusion, roughness and height with 0–1 encoding −16 to +16 mm. Opaque dielectric, no artificial transmission, no geometry displacement. Heights drive slopes, deposition or absorption. No effect on collision.
- F1 pixel expression adds nine texture reads on stone, three on duff. F2's shingle ground has six total, including three explicit-gradient samples inside the bank/shore branch. This is from isolated DXC ps_6_0 output. A compiler can flatten branches. The material statistics panel can omit custom reads. No measured frame delta follows from these counts.
- With BC1 for base, BC5 for normal and BC7 for ORH, the estimated block payload at all eleven levels through 1×1 is 3,495,320 bytes per unique set, 6,990,640 bytes for F1 or 10,485,960 bytes for all three. This excludes headers, padding, transient allocations and streaming overhead. Native cook format, sampled residency, upload cost, overdraw, shader and shadow pass costs require measurement. Existing mesh, instancing, culling and fallbacks remain. The game's 104 walk logged D3D12 SM6, RTX 5070 Laptop driver 621.01, VSM, Lumen GI and reflection allowance, and a final 1000 MB streaming pool setting. This material change makes no request to convert the procedural ground to [Nanite](https://dev.epicgames.com/documentation/en-us/unreal-engine/nanite-virtualized-geometry-in-unreal-engine) or raise [Lumen](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine) settings. Check actual indirect response and residency on the shared route first.
- Investigated [Rock Face 03](https://polyhaven.com/a/rock_face_03) by Dario Barresi and Rico Cilliers at 2.7 m, and [Forest Ground 04](https://polyhaven.com/a/forest_ground_04) by Rob Tuytel at 3.2 m. [Poly Haven's license](https://polyhaven.com/license) permits CC0 asset reuse and redistribution. [ambientCG's license](https://docs.ambientcg.com/license/) also allows raw or modified CC0 assets. These are leads only. No third-party files were fetched into the project. Any future import needs a per-file version, digest, units, rights and editor review. Keep proprietary assets and raw scans out of public Git.

## Reproduction and acceptance

From the repository root under the storage guard, use a fresh output directory. Run `python -B Tools/Verdant/Aesthetica/Bake.py F1`, then `python -B Tools/Verdant/Aesthetica/Shingle.py` and `python -B Tests/Verdant/Aesthetica/Check.py --dxc <SDK-dxc.exe>`. The runs refuse to replace an existing bake. `Stage.py <resolved-asset-project> <fresh-job> --bars` copies four verified LFS sources and nine verified inputs into a private content-only Entry project under the ignored test directory. Under Core's single lease and handoff, run that project offscreen with `-ExecutePythonScript=<absolute Author.py> -AuthorVerdantV4 -AuthorBars -unattended -RenderOffscreen`. Use the exit code, lease outcome, clean shader logs, both VA markers and `Tests/Verdant/Aesthetica/Native.py <private-project-folder>` before admitting its new assets. Never overwrite an edited asset.

For V05, match the clearing boulder on the right, oblique approach, pause, close view, reverse and return to the meadow. Check the same ground before and after V, then photo focus. V03 should cross from exposed soil through wet gravel and back with rain and drying, including boot tracks. Keep route, world, camera, exposure, weather, preset, resolution, machine and warmup fixed. Include the Five Faces, neutral noon and overcast. Inspect the middle distance for repeated veining or a moving color boundary and the ford for specular crawl. Compare against F1 before enabling F2. Take clean timings separately using the existing observatory.
