# Photographic height-relief candidate — actual source, not a scan mesh

Native 9110 four-arm test proved actual five-source instancing but no meaningful new visible 3D layer and no new-source contact. Geometry-only actual 18,217 unique leaves over 459 unique tiles produced a generous summed profile-disk envelope of 423.13 m² / 117,504 m² = .360% footprint (not pixels). Combined 18,538, .362%. Forest tile .897%, Bank 1.074%, Offtrail .782%. The photographed PBR material arm produced a visible Offtrail patch, but dense Forest was already 99.2% fabric-alias Moss = actual forest_leaves_02 before height weights. No default adoption.

Owned/source inspection: private Reach and Foundry source catalogs, asset directories and current runtime contents do not prove the four proposed Fab leaf-litter assets are owned. No login or purchase. Actual existing pine_roots_a/b are real photographs and native geometry: 1.73936 × .82606 × .14437m and 1.62891 × .99281 × .14806m (raw glTF 81,625/81,068 triangles), with native original pine_roots_a/b materials. Actual existing medium dry branches A/B/C are 1.299/1.039/.777m long, .341/.142/.143m relief, 5933/5254/5616 triangles, real CC0 materials and exact native packages; they are structure, not a full forest floor. Existing root_cluster_01 4.123×2.683×1.509m, dead_tree_trunk_02 4.051×1.056×1.055m are structural, not walkable ground veneer. Existing moss clumps are 1–4cm; scanned moss boulders are metre-scale rock, not moss carpet. Official Poly Haven Single Root, 1.8m 114k tris, is another genuine CC0 root/soil contour model but not locally verified or necessary to duplicate. See https://polyhaven.com/a/pine_roots, https://polyhaven.com/a/dry_branches_medium_01, https://polyhaven.com/a/single_root, https://polyhaven.com/a/forest_leaves_02, and official UE PCG layered assemblies https://dev.epicgames.com/documentation/en-us/unreal-engine/procedural-content-generation-overview-for-unreal-engine.

Fallback uses actual existing provider's scanned relative height signal directly, not a made-up model. Original 16-bit 2048² forest_leaves_02 displacement SHA256 97a110abde191c2cf1dd30cf93c169c9e4395792568a4a7dd3757571f5a704bd; p1 11511, median27277, p99 49126. Provider tile width3.000976m; actual existing material uses3.001m. No measured absolute vertical amplitude in the source. Author deliberately bounded visual veneer 1.5–18mm, explicitly authored scale, not measured scan mesh. CPU exact raw row-major source bytes SHA256 a07e535e8dd845f574ab24abca1cdb96e2dc53adf1dbcb282802755d4921dd72 / SHA1 bc9dcd8268ce59af84a054e71f0a47dc63ca7735, 8,388,608 bytes; provenance only, no sidecar emitted or published. Actual native UV orientation/height sample agreement remains unqualified.

Separate portable planner selects up to32 near-only 1.2m coherent supported patches, maximum4/tile, within12m, using same genuine photo mask and habitat, optional already-accepted real root/deadwood/stump envelopes to favor nearby retention without overlapping them. Exact terrain samples at vertices, edges and midpoint reject water, steep rock and route/physical conflicts; 40×40 subdivisions, upper limit102,400 triangles, no canonical terrain/collision/nav/save/water changes, no scaling source meshes. Native candidate factory (not wired to a game route) creates transient visual-only procedural mesh, exact existing Duff material and UV, actual native physical support check, indexed O(N) normals, actual component/index readback. Need budgeted tile/near residency and per-frame support work before integrating into game. Root/wood and individual authored contact leaf layer remain separate; visual compacted duff is not a claim that player can move an entire soil mat. Actual new contact and tiny shadow optical proof still required.

Real raw feasibility on measured 9110 anchor habitats held fixed on ideal dry plane (not native terrain, render or actual accepted area): Forest ~27.93m²/62,063 tris; Bank ~28.59m²/63,536; Offtrail ~21.47m²/47,704; exact shrub habitat ~17.08m²/37,964; Raised/Slope zero. These predict ~3.8–6.3% envelope of near 12m disk, meaningfully larger than the individual-leaf trial, but no visual qualification. Source Python tests passed, dedicated portable C++ and native header compilation not run. No current runtime change or default. Next: native isolated source ownership, true CPU/GPU UV witness and incremental residency, matched actual ground macro with real source contact layer, actual performance and visual review. Do not broaden material or fallback if scope blocked.


## Runtime successor (private opt-in, native unrun)

The actual strict portable geometry fixture passed under root receipt
2677a9e909918531347192baa7d7134dc563563645dbb85cab42ed4dc35d0eb1.
This successor connects the isolated factory to the real Studio world owner:
Begin with exact existing DuffBeds material, cache only successfully native
registered ordinary physical trunk/obstacle placements from both near/canopy
tiles, plan from existing physical adaptive terrain, respect real 3x3 tile
halo, real spawn/travel lane and physical obstacle shapes, build at most one
new patch each .25-second slice, retain/retire exact IDs inside 12m, remove
before underlying tile retirement and at world teardown. No world/save/nav/
collision/terrain mutation and no local preview/default authority.

Trial and matched control both need exact existing DuffBeds material witness
flags and private profile prefix WayfinderTest-Studio-Coverage-DuffBeds-
PhotoRelief-. Both use StudioPhotographicReliefWitness; only trial sets
StudioPhotographicReliefTrial; neither enables StudioDuffBedsGeometry or
other competing trial features. Only the trial requires exact private
8MiB StudioPhotographicReliefHeight16.raw in its Saved folder, prepared
by owner-reviewed PreparePhotographicReliefHeight.py from original provider
height SHA. Never place it in normal saves, common content or runtime assets.

Real native factory validates exact support per submitted vertex using the
existing physical component's trace, uses actual local hit elevation plus
bounded authored scanned relative relief, verifies native buffer indices,
positions, UV0 and UV1, actual material, no collision/navigation/overlaps.
Actual capture stages log physical terrain geometry key and real camera
position, rotation, FOV. Additional strict independent evidence parser
requires actual registered live IDs, positive trial geometry at a captured
stage, exact per-vertex trace denominator and bounded error, correct real
retirement, matched physical geometry and camera; existing full8, exact
material bindings/residency, fixed exposure/weather, settled shader and
save isolation remain mandatory in the external comparison driver. Frame
and build costs must be reviewed against existing ordinary material-only
baseline; no performance assertion from source.

Scope is a disposable editor Development diagnostic, no release or default.
Actual native authoring, compile, runtime seating, optical acceptance and
performance still NOT_RUN. Native support can reject candidates; lack of
actual resident geometry is HOLD, not a positive visual receipt. The new
source/static and synthetic parser-negative fixtures passed 4 tests; the
portable geometry logic was not changed by owner integration.
