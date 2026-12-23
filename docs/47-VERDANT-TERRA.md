# 47 · Verdant V1 — Terra · Geological terrain and landscape engineering

[46](46-VERDANT.md) · [03](03-WORLD.md) · [06](06-WATER.md) · [33](33-CONFLUENCE.md) · [36](36-LIVING-LANDSCAPE.md) · [51](51-VERDANT-QUALIFICATION.md). Target implementation, not authority transfer. Existing Island/Horizon and CoastLandform/CoastDrainage, Hydrology, authoring and Landscape paths are read-only without explicit Core grants. Extend instead of duplicating.

> **Sheltered sites.** For [the forest route](78-LIVING-CANOPY.md), expose actual slope, aspect, drainage and exclusion causes where the canopy breaks. Compare rootable cliff pockets and stable banks with deliberately open rock and spill paths. For a tall candidate report usable rooting depth where known, exposed slope, final ground elevation and the limiting side of the root flare. Probe uphill burial and downhill daylight after terrain edits. Keep rock, bank and water exclusions.

## Geometry and data

- Native editor-authored and seeded terrain: tiled high-precision elevations, explicit metric extent/sample spacing, vertical range and quantization error, shared edge samples/normals, interpolation and physical-vs-visual detail distinction. Evaluate 16-bit import with correct UE Landscape dimensions and Z scale or native mesh pipeline where appropriate. 4K alone does not imply true 1 m detail; resolution follows extent. No single monolithic high-res island allocation.
- Multiscale coherent forms: macro drainage basins, mountains, ridges, foothills, valleys, plateaus, coastal headlands; medium gullies, ravines, gullied slopes, terrace, glacially inspired valleys, exposed rock; close geological strata, fractured rock, talus, scree and sediment. Use appropriate geological stylization/proxies labeled as such, avoid uniform noise, octaves that create unnatural ripples and repetitive rounded cones.
- Hydraulic/thermal erosion and sediment deposition: offline/editor-precomputed or bounded deterministic generation where beneficial; validate strength, slopes, watershed continuity, shared boundary flows and time/edge behavior. No continuous global geological solver; no invented physical accuracy. Real terrain DEM option with provenance, permitted usage, coordinate reprojection, vertical datum and original setting transformation. Geological composition drives visual strata and substrate rather than generic texture.
- Heightfields cannot describe overhangs/caves/vertical geometry alone. Use native meshes/explicit geometry with sensible collision and entry checks; maintain visual/collider consistency and safe crossings.
- Return typed geographic field tiles: elevation/normal, slope/aspect, curvature, geology/substrate, sediment, drainage/flow accumulation, moisture/exposure/temperature proxy, distance to coast/water, validity and source revision. Explicit units and distinction between measured/derived/artist proxies. Core Hydrology owns actual waterbody/reach identity, signed flux and depth; terrain changes propose bed/bank updates through that system, not a competing physical model.

## Milestones

T1 terrain audit and one meaningful improvement: sample an existing valley/ridge or straight-edged terrain patch, propose enhanced relief or exposed rock with matched capture and safe fallback. Maintain original world recipe and current release.
T2 bounded multires tile/heightmap and erosion prototype: repeat seed/process, border seam, downhill drainage, plausible geomorphology, memory and time. Test slope/elevation probes/collider consistency and authored overlay exclusions.
T3 adopt candidate terrain via Core on reference valley/new opt-in recipe; test walk, cliff, ford, waterline, terrain collision, dry spawn, old save and at least three seeds; distinguish changed recipe from matched visual-only changes.
T4 extend coastal/ridge/river-gorge geology and regional field coverage with Living Landscape, ecological consumers, water and engineering. Avoid destructive edits under structures or changes to canoe navigability without Core verification.

Native property controls, seed/version manifests, reproducible bounded artifacts; no duplicate terrain tools or mandatory external dependency. Investigate Gaea/DEM only as useful bounded options with licensing and storage verified. Profile generation stages, collision registration, upload, cache and tail stalls. Return source, exact test revision, actual route and visible before/after, sample spacing/error and measured costs, integration risk/rollback. If blocked on shared authority, perform only a substantive isolated fixture within scope or park under guide 44.

## 2026-12-19 · The Living Wilderness

Supply signed final contacts for V6 plates, depressions, shelter approaches and spans. Compare sheltered benches, thin soil, drainage pockets and exposed slopes without flattening a mountain to fit trees. Keep both a supported example and a rejected unsafe footing. Check [V08, V13 and V14](59-VERDANT-II-QUALIFICATION.md) and preserve saved terrain.

### Current comparison · Support without smoothing

Return the final dry footing for one Wildwood windthrow and test the same rule on a second hillside. Identify which bare areas are plausible exposed stone and which come from a grade cutoff, missing soil pocket, coarse triangle or an overly broad veto. Compare one localized treatment to an untouched slope. Provide supported contact for roots, soil displacement, shelter lips and opposing banks. Preserve drainage, bed, treeline, vessel clearance and saves. Coordinate [regional character](55-VERDANT-II-ECOREGIONS.md#regional-character) with V5 before adding trees.

## 2026-12-22 · Earthworks design

Supply [Earthworks](Earthworks/README.md) with stable substrate, bedding, moisture, drainage, source revision and units across tile edges. Preserve original geological fields beneath versioned edits. Compare exposed layers at a riverbank, ridge and rooted forest. Reconcile [material yields](Earthworks/Materials.md) with the accepted cut and test the transition from unmodified terrain to the [first cross-boundary passage](Earthworks/Field-Tests.md#breaking-ground). Core retains the canonical terrain and water path.
