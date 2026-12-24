# Wildwood Studio ground, independent PBR author

This is a custom procedural mesh, not Unreal Landscape. The first native
Studio route uses the actual original owned floor MI_wjvpaff, with exact
source PBR bindings and neutral color factor, UV0 world XY cm / 200 and
geometric normals/tangents. Never reuse stock Mulch or inherited GroundTint.
If required material is missing, the native API returns null rather than
silently substituting a lower-quality asset.

## Height-aware ground study
The optional private advanced material uses five actual PBR layers:
original Lantern soil and cliff scans, plus already-owned CC0 forest
floor textures forest_leaves_02 (damp moss/leaf duff), leaves_forest_ground
(leaf duff) and forrest_ground_03 (needle/soil duff). The source D receipt
and existing organic raw/ORH proof are pinned. Five height maps actually
exist: source soil/cliff H packages repacked R AO, G roughness, B height;
organic official displacement sources repacked B (some 16-bit sources
quantized to 8-bit). Height is relative, not physically calibrated
displacement, so it adjusts only material transition weights. All 15
texture inputs decode exactly once and native author verifies wrap,
color/data encoding and normal/mask compression. Original floor tile 2m;
companion calibrated tiles 3.001m, 1.260m, 2m and 5.5m.

The mesh supplies linear vertex Color R moisture, G canopy potential, B rock
potential, A exposure, all [0,1]. Sequential bounded habitat weights sum to
one; height-aware multiplicative transition preserves absent layers and
cannot yield an all-zero black blend. Same normalized weights blend actual
linear albedo, decoded tangent normals, roughness and AO. A modest bounded
dielectric wetting response darkens damp substrate and lowers roughness;
not lighting, saturation, emissive or a global color grade. Shared category
samplers bound the sampler count. Geometric terrain depth and collision
remain with the actual Studio mesh, not WPO/PDO or fake normal displacement.
This version does not claim microgeometry from height maps or weather-
dynamic moisture. It uses native geometric normals/tangents and actual
source micro-normal detail.

## Private author workflow (not executed)
Prepare only in a separate D private Studio project copy using
StudioGroundInputs.py --stage <private-stage>. It validates all 20
source files/provenance before any copy, refuses overwrite on mismatch,
copies only missing actual inputs, and preserves exact original source.
Then run AuthorStudioGround.py in editor commandlet (real native validation),
creating only /Game/Foundry/StudioTerrain/M_WildwoodStudioGround and
MI_WildwoodStudioGround. Fresh VerifyStudioGround.py checks native material,
exact wiring and texture identities independently, no source save.
Source receipt and authored package records remain private; packaging must
include authored StudioTerrain and its dependencies only after qualification.
No licensed binary publication. GroundMaterial() uses exact original reference
by default; explicit WildwoodStudioGroundTrial demands authored material and
fails closed if invalid. It is not an advertised production option yet.

Required actual proof after author: dedicated Studio geometry identity,
native shader compile and packaged dependencies; close ground from multiple
angles, GBuffer base color/normal/roughness/AO, dry/moist/exposed/canopy views,
geometry/shadow alignment, actual rendered software/hardware GI comparison
and CPU/GPU frame pacing. No release claim on source or shader-only proof.
