# Studio authentic rock projection and anti-repeat, source-only candidate

The already independently reopened 2K **Poly Haven mossy_rock** native PBR
triple is the only rock source. Actual corrected tileable trial solved the
old cliff mesh-UV atlas padding issue, but the exact 3 m XY repeat is visible
and steep projected faces stretch. No old atlas, source texture, ground
material or gameplay geometry is edited.

## Candidate

Use the existing actual world-position and vertex-normal projection graph
contract (the previously reopened V3 graph uses these exact types and the
actual terrain tangents). Continuous nonnegative projected-area weights
combine three world-aligned coordinate planes. On a flat face the XY plane
has full weight; steep faces increasingly use the side projections. The
mesh's physical slope, height and collision remain unchanged.

Within each world plane, sample three vertices of a signed triangular
lattice at the exact 3 m source repeat scale. Each stable integer vertex
selects a deterministic quarter-turn and translation. Barycentric weights
are squared and normalized; a disappearing vertex has zero weight at a
shared triangle/cell border. BaseColor, unpacked normal and the exact packed
AO/roughness/relative source height use the same texture transform and
weights. Sampler gradients are rotated from the continuous original UV
derivatives (not differentiated across random cell selection). Normal
gradients are inverse-rotated to their real plane and reconstructed in the
actual terrain tangent basis. There is no arbitrary tint, colour variation,
height multiplier, WPO/PDO or topology change. Non-rock PBR sampling and
all existing habitat, height blend, material wetness, roughness/AO and
normalized output code remain **byte-identical**.

This is our own narrow source implementation of world-aligned sampling and
texture variation principles, not a new plugin or an engine replacement.
Reference: Epic UE 5.9
[Texturing Material Functions](https://dev.epicgames.com/documentation/unreal-engine/texturing-material-functions-in-unreal-engine?application_version=5.9)
and [texture material expressions](https://dev.epicgames.com/documentation/unreal-engine/texture-material-expressions-in-unreal-engine);
[Material Input reference](https://dev.epicgames.com/documentation/unreal-engine/material-inputs-in-unreal-engine)
distinguishes normal detail from geometry displacement.

## Evidence, limits and next native gate

Test-first portable Python tests cover signed cell/triangle seams, bounded
normalized weights, flat/steep axes, inverse rotation, actual source sample
coherence, byte-identical non-rock shader and strict independent author/fresh
admission. No shader compiler or Unreal process was run.

Read-only arithmetic replay of actual 2048² source BaseColor (9216 bilinear
top-plane sample points, linear luminance, exact provider PNG SHA256
7a5cf7886fb46f71ff76d822939b0eb4169f7d29ef504918fe7526f948511302):
the periodic baseline has exact +3m and +6m correlation 1.0.
Candidate correlations +3m X/Y .094/.108; +6m X/Y .0015/.0029.
Source standard deviation .08328; blended .06810 (81.8% retention).
This is only mapped source arithmetic, not a rendered terrain or mip/normal
evaluation. Some contrast loss is a real risk; assess it visually, rather
than globally resaturating. Three projections of three samples × three
rock maps = 27 rock fetches, plus 12 unchanged other layer fetches, versus
the current 15 total. Actual GPU budget, sample anisotropy and mip appearance
remain mandatory native A/B gates; no performance claim.

Private author: independently owned
D:/UnwrittenLands/WildwoodStudioTileableRockProjectionAuthor, exact
StudioGroundInputs and five already fresh tileable source packages sealed
against original actual donor. Never reuse/modify the source donor or
current runtime. Only when root authorizes a separate native slot, run the
two actual author and fresh commandlet scripts with respective explicit
environment flags UNWRITTEN_STUDIO_ROCK_PROJECTION_AUTHOR=1 and
UNWRITTEN_STUDIO_ROCK_PROJECTION_FRESH=1. They create exactly two independent
materials under /Game/Foundry/StudioTerrain/TileableRockProjection; no texture
imports, no saves in fresh, no ordinary runtime flag or automatic promotion.
They require actual native graph, vertex-normal upstream, all 15 existing
texture bindings, exact corrected ORH provenance and no WPO/PDO/emissive.
Only after actual fresh proof, add a separately gated material route and
compare matching Lit, BaseColor, WorldNormal and Roughness close/distance
captures with baseline tileable material under the same real geometry and
exposure, including steep sides, repeated fissure reduction, mip behavior,
seams, wetness, frame/VRAM measurements and source texture fidelity. Retain
the current owner preview until actual visual and performance review.
