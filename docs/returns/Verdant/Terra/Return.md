# Windward · jointed outcrop and terrain tiles

**READY FOR INTEGRATION** · [draft #82](https://github.com/Kgray44/The-Unwritten-Lands/pull/82) · `codex/verdant-terra` from `38d60c69edfccd4c151fb477e8567a3e01b79a58`. Core's [scope grant](../../../23-INTEGRATION.md) is at 98ea11f3. Authorization [#81](https://github.com/Kgray44/The-Unwritten-Lands/pull/81) merged at e8e896da. Code and tests end at `eb89c5f6fab1d64542b1533614f6c515a613ad13`. Only Terra leaves changed. Original code, no new binary assets or dependencies.

## WHAT YOU WILL NOTICE IN THE GAME

**No Terra release yet.** 104 is the unmodified comparison anchor. Core took the T1 code locally at 8178e98b and 2bedeedb. No new player controls. For the private comparison, approach the dry slope toward decreasing island Y from the ford side. Look for long bands of exposed stone broken into shorter joints, tapering into soil around the existing boulders. Collision, channel, supports and movement should stay unchanged. Visual acceptance and actual gameplay captures are pending Core.

- Compare Core's V01-slope from (56, −56) to (56, −62) and V05-strata from (56, −70) to (56, −80), both looking toward (56, −87) in island metres. Use the same camera poses and reverse motion from 3bae1ae0, 83° FOV, v7 84a44bd3, same time, weather, lighting, resolution, power and DX12/SM6 profile. Check the five primary stations, neutral light and Five Faces. Preserve the original placement and water inputs.
- T1 23bd4e4f + bbcc8fba. Core calls `Terra::InstallOutcrop(Island, WetRockMID, bCleared, Exclusions)` once after Ready on a standalone trial. Track the returned component in a single cleanup path. Supply the Landscape M_LittoralBeds wet instance. Include actual local (X,Y,radius) circles within 0.74 m of the entire [48,64] × [−92,−80] m rectangle. Keep bCleared false for unverified occupancy, Scarp conflicts, authored changes or installations. Two known boulder centres prevent treating this rectangle as empty. More than 64 circles, invalid radius, unknown floor, wet corner, changed base height or wrong recipe disables it. Roll back by skipping the call and removing only its transient component.
- PASS isolated geometry. 12.5 cm pitch over the stock 4 m split. Before exclusions, 12,513 vertices, 13,532 triangles, 100.516 m² of projected triangle centroids above ground, up to 49.513 mm vertical cosmetic lift. Minimum sampled fitted centreline distance 61.342 m. Five synthetic circles including the reported centres left 10,904 faces and at least 274 mm clearance to the circles. Vertex sink margin 180 mm exceeds the full cell diagonal. 895,536 B portable vector capacity. At c984fd09, unmasked CPU generation first 2.334 ms, 50 warm p50/p95/worst 2.219/3.289/3.700 ms. One masked pass at 502df650 took 2.043 ms. No live water query, UE staging, registration or GPU time in these measurements.
- Bounded visual and optimization reviews of 23bd4e4f flagged possible crossing between shader seams and modeled layers, dry material mismatch and duplicate installation. Inspect roots and overlaps edge-on, wetting, drying, shadows and distant aliasing before activation. The mesh deliberately adds no collision, navigation or shadow caster. Check paired frame tails separately against Core's 1 ms warm p95 review threshold.

## Independent terrain return

**T2** c258147c and **T4** acccfee6 are offline proposals. **T3** c984fd09 supplies the protected residual. Core alone can adopt a new opt-in recipe. Do not change v7, saves, authored overrides, watershed, signed discharge, ford, vessel depth or engineering support.

- Island builds a 257² lattice using CoastLandform. Water and Horizon sample the actual triangle and refined bed. The fixture reuses Coast::TraceCreek, Rill, CoastDrainage and Catchment. It omits the extended outlet, rock flow fit, tide and live ledger. Living Landscape keeps Scarp, ground cover, landmarks and all composition. The fixture's connected sea distance uses a coarse chamfer estimate. Unknown water distance stays missing.
- 126 m tiles, 127² double-precision samples, 1 m spacing, shared boundary vertices and 40 m working halo. A 2 m visual interior keeps the same 504 perimeter edges. Fine/coarse faces 31,752/8,686. Four downhill sediment transport steps and three thermal steps conserve transferred solids within each working window. Steepest descent uses the original diagonal and tie rules. Accumulation covers eight upstream edges in m². This is a local erosion proxy and has no live discharge. Raised shoulders, folded ridges, broad troughs, terrace lips, fracture zones and marine benches follow the existing seed and relief. No caves or overhangs are asserted.
- Local metres, +Z up, slope radians, optional downhill azimuth from +X toward +Y, curvature as the height Laplacian in inverse metres. Geology, substrate, long-term moisture, exposure and nominal temperature are artistic proxies. Scour, mobile sediment and talus are thicknesses in metres. No weather or wetness overrides. Use an immutable zero-strength bake for the original region. Match world, seed, terrain, radius, relief, recipe and author revision. `OriginalSite` still requires an exact dry node and matching observed floor.
- **T4 field lookup** eb89c5f6. Pass an actual Core 134db29f `Verdant::Sample` result to `Terra::EnrichDrySite(tile, site)`. For fractional dry locations it interpolates missing long-term moisture and exposure (0–1) and local contributing area (m²). Preserve the site's actual height, support normal, substrate, slope, water and any known values. Missing sediment stays unknown. Use Core's sample for anchoring. Treat any rejected enrichment as unavailable.
- **Bank and seam regression**. With synthetic region IDs and weather on the three fitted creeks, 4,176 dry contacts retained exact ground and 1,842 wet contacts were rejected. The metre preview missed 1,247 dry heights by over 1 cm, worst 106.383 mm. Two owners agreed on 756 fractional field probes. One of 1,134 Windward edge probes previously differed by rounding in preview height. Both owners now use the same ordered endpoints. All 17,010 fractional height and residual pairs passed across 15 edges. The 14 R16 files, six CSVs and manifest matched the earlier exports byte for byte.
- Native controls at 3e945ccc use UTerraBakeProfile. No default asset or automatic load. Snapshot a key on the game thread, then pass a frozen window of Core-supplied beds and permissions into RegionalTile outside play. A missing read rejects the tile. Unknown edit permission protects that sample. Preserve the whole footprint plus guard cells. RasterHash is a diagnostic checksum. Keep the complete key and source manifest.
- **Contact regression**. Among 14,514 quarter-metre samples on three fitted creeks, directly sampling the 1 m preview missed the bed by over 1 cm at 5,440 points. Worst error 259.619 mm, Windward 230.497 mm. Apply only `Tile::OffsetM` over Core's actual triangles if admitted. PASS zero change at all those samples and the fractional ford and support probes. A raw heightmap cannot replace the refined bed.

## Qualification and reproduction

PASS MSVC 14.44, C++20, /O2 /fp:precise /W4 /WX with assertions enabled. Windward, 31 and 109 had distinct digests 84a44bd3, 4cd81ce2 and 9ca87814. Full-field equality on 15 neighbour edges and reverse regeneration of the four central tiles per seed. Same perimeter at both levels. Protected sample retention, dry origin, positive-X arrival grades, downhill edges, triangle centres, invalid data, stale identity, flat and planar controls, corrupted raster and alluvium checks passed. The maximum absolute solid residual was 6.48 × 10⁻¹³ m³ including halo. No cross-machine claim.

| Isolated Windows CPU, acccfee6 | n | First ms | p50 | p95 | p99 | Worst |
|---|---:|---:|---:|---:|---:|---:|
| Fixture boundary sampling | 27 | 22.867 | 19.569 | 24.890 | 27.073 | 27.073 |
| Offline tile bake | 27 | 75.177 | 64.700 | 75.177 | 75.725 | 75.725 |
| R16 encode | 14 | 0.515 | 0.263 | 0.515 | 0.515 | 0.515 |
| Recently written file read | 112 | 0.336 | 0.103 | 0.228 | 0.247 | 0.336 |
| Verify and stage CPU preview | 112 | 0.334 | 0.234 | 0.334 | 0.413 | 0.418 |

Mixed background work. At eb89c5f6, median/p95 offline bake took 68.902/79.518 ms, cached read 0.084/0.273 ms and verification plus CPU staging 0.187/0.398 ms with the same sample counts. No OS cache flush, GPU upload, frame time or sustained target inference. One bake used 2,742,336 B of sampled inputs, 6,855,840 B of scratch vectors and 3,096,768 B per field tile. Two overlapping ready previews peaked at 510,056 B of vertex and index capacity plus one 32,258 B incoming raster and 32,258 B remap. These are scoped allocations, excluding the source survey, test harness, engine, allocator overhead and drivers. Keep erosion off the frame path.

From an MSVC developer shell at the project root, after storage admission, use a fresh results directory under Local. All generated files stay local.

```powershell
New-Item -ItemType Directory -Force Local | Out-Null
foreach ($name in 'Outcrop','Exclusions','Tile','Contacts','FieldSites','Regions') {
    cl.exe /nologo /std:c++20 /EHsc /W4 /WX /O2 /fp:precise "/FoLocal/$name.obj" "/FeLocal/$name.exe" "Tests/Verdant/Terra/$name.cpp" /link /INCREMENTAL:NO
    if ($LASTEXITCODE) { throw $name }
    if ($name -eq 'Regions') { & "Local/$name.exe" Local/TerraRun }
    elseif ($name -ne 'Exclusions') { & "Local/$name.exe" }
    if ($LASTEXITCODE) { throw $name }
}
& Local/Exclusions.exe survey | Set-Content -Encoding ascii Local/TerraRun/Exposure.txt
if ($LASTEXITCODE) { throw 'Exclusions' }
python -B Tools/Verdant/Terra/Compare.py Local/TerraRun
```

Comparison.html plots 95,887 unique ground samples and 12,513 surface samples. It is a numerical comparison. R16 is little-endian with 32768 at zero, scale (100,100,100), range −256 to 255.9921875 m, half-step 3.90625 mm, observed control error 3.904122 mm. Use the recorded origins. Export only to a disposable approved reference area. No import to a live world.

**NOT RUN** full UE build, UHT for the new profile, native import, matched screenshots and motion, physical collision readiness and capsule sweeps, waterline, old save/reload, multiplayer, GPU timing, native streaming, package and human acceptance on this branch. A mixed-checkout syntax attempt failed on stale generated Horizon declarations and duplicate includes. Isolated MSVC /Zs passed the masked hook with installed UE 5.9 headers and the 134db29f Region/Site declarations using the base water header. This does not validate the combined live build.

**PARKED** after handoff. Resume on Core's actual trial result, a defect, or an approved physical recipe and exact bed/occupancy window. Core keeps a single publisher and the existing lease. No extra UE run requested.

[UE Landscape import](https://dev.epicgames.com/documentation/unreal-engine/landscape-technical-guide-in-unreal-engine) informed the grid and vertical scale. [Gaea erosion](https://docs.gaea.app/reference/nodes/simulate/erosion2) and [thermal erosion](https://docs.gaea.app/using/using-gaea/understanding-erosion/thermal-erosion.html) informed the separation of transport and sliding. [USGS 3DEP](https://data.usgs.gov/datacatalog/data/USGS%3A77ae0551-c61e-4979-aedd-d797abdcde0e) could inform regional statistics after datum and coverage checks. No DEM, Gaea project, external art or plugin was imported.
