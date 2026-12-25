# Bermuda native-scale blade assembly feasibility (actual raw source, no native render)

An exact small isolated test combines only the authorized CC0 grass_bermuda_01 FBX source meshes, source UVs, source split normals and separate linear 16-bit alpha atlas. No source blade stretching, no new grass geometry, no imported game asset, no current runtime edits. All 21 independent source nodes parsed, exact FBX source SHA75ed3a1e1cfa981f587bf781f1b98025bf5d6ee8db4c92150210313c53d261a1 and exact alpha SHA2750b808598d2c4116e494c20065a2dbf7fba5a098c3ed445772ff6d02ec3d3c. Selected healthy medium B (55% expected), medium E (20%), medium A (15%) and small D (10%); other variants remain separate source options, no dead/dry variants forced in lush patch.

The source FBX is 7400 binary, global unit centimeters, model scale100 and rotation Rx−90 to Y-up. Authored local vertices are meters, Z-up. No lineup offsets survive into the patch. Each individual blade's minimum local Z seats at planar root level; yaw takes sixteen deterministic discrete rotations. Signed root positions are coherent jittered grids with low frequency density variations and natural small gaps; exact roots are quantized at the alpha-raster 0.5mm pixel grid. Source triangle cost is counted before admission; the bound is 10,000 source triangles per candidate, not measured GPU work. Each source mesh triangle and UV/normals are retained (source quads fan-triangulated). Native actual terrain/normal fit, material binding, per-blade wind/root behavior and LOD must be separately native-qualified before use.

## Actual measured raw projected union

Each source triangle is rasterized with the exact bilinear linear alpha atlas at 0.333 clip; rotated and positioned source masks are unioned, not summed. Measured horizontal alpha-projected core area is a geometric diagnostic, not light/camera/actual material mip/screen coverage. Core root-domain 0.5x0.5m, measured guard beyond edges.

Three independent seeds at each pitch:

| Pitch | roots | actual source triangles | actual core masked union |
| --- | ---: | ---: | ---: |
| 25mm | 336–343 | 4218–4514 | 20.47–21.54% |
| 18mm | 609–624 | 8049–8151 | 35.15–35.94% |
| 14mm | 747–770 | 9995–9999 | 39.87–40.30% |

Best seed318505603 at14mm:762 roots (405 medium B,163 medium E,129 medium A,65 small D),9995 triangles, summed projected masked area .1315505 m2, true measured union .10294775 m2 before patch core crop, core union .10074925 m2 =40.2997%, overlap fraction21.7428%. Private generated OBJ uses real native-scale source triangles, 10336 positions,9995 faces,29985 UV entries and29985 split normals, actual bounding envelope .548239155m × .556844735m × .097750023m. Minimum Z=0 exactly. Report SHAfe07326e0b115009d01d1c51b21bd947cee8dd7b01f1f8563608a460fb395b56; candidate OBJ SHAae7ed63d565b91bccc06815d5b4115e5b3182477ce4ca476cada48e8b70bcb69. Private report includes all per-root stable IDs, source names, orientations and measured union results. OBJ is a candidate only; it deliberately has no texture/material import claims.

The 18mm tier costs ~32k source triangles/m2 at full patch coverage; best tier ~40k/m2. This cannot be stamped unbounded across every visible tile. Use a bounded near ring with separately measured lower-cost far representation and same habitat patch identity. Existing 11–23m cull transition is not evidence of actual optical fade. This actual assembly is materially denser than sparse individual clumps, but even best 40% geometric cover is not a guaranteed lush meadow; far imagery and underlying coherent substrate remain important. Native source author/import must prove expected bounds/triangle counts/UV/normal preservation, actual masked two-sided source material, per-root wind/contact and physical terrain fit (planar patch can float across bumpy terrain if falsely accepted). Hold slope/uneven sites unless actual per-root surface residual verified; no arbitrary ground flattening. No new visible default, save or terrain effects.

## Reproduction
Run Tests/WildwoodStudio/TestBermudaPatchAssembly.py (portable synthetic algorithm tests) and BermudaPatchAssembly.py with the exact authorization-sealed local FBX/alpha paths and fresh D-only --out. Optional --export-candidate writes the private OBJ only. Both synthetic tests passed, and actual raw 9-arm source audit completed; no C++ compile, UE editor/game, shader/native render or package.
