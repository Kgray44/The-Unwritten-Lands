# Exact mature spruce RT representation quality — bounded next author

The actual one-tree static comparison is not the animated instanced forest.
Its source had 906 exact assembly transforms, 18 unique parts, 34,705,751
expanded triangles (885,116 unique), and 3,072 fixed rays. Both actual
renderer fallback and mode-0 RT buffers aliased the same 2,403 triangles.
Union source hits 997 vs 911 RT, false 123 and missing 209, with up to
12.53 m paired first-hit depth error. Bark has 152 false/298 missing;
foliage has 137 false/204 missing. The previously tested single branch
had severe needle undercoverage. There is no evidence for blanket foliage
shrink or fabricated opacity. No new lighting result is implied.

This source prepares one fresh private duplicate of the exact C spruce static
assembly. Native UE's dedicated static RT proxy setting uses the actual
serialized Nanite input-triangle denominator, requesting 20,000 triangles
with a 40,000 measured LOD0 review cap, PercentTriangles and zero relative
error/foliage bias. Only the duplicate receives the dedicated RT setting.
Actual original source geometry, materials, UVs, assembly and Nanite settings
must agree; exact original raster-fallback geometry must match duplicate.
No original asset modified, no engine patch, no normal game build or public
binary. This is static representation, not a substitute for animated raster.

The native candidate audit reuses exact source parts and the same 3,072 rays,
adding 2,048 matched horizontal low-three-metre/root-stem sample rays.
The explicit gate checks all three whole union axes, bark/needle roles,
root-stem low rays, false and missing hits, paired first-hit depths, raster
and dedicated geometry ownership, observed CPU and serialized buffer/BVH
bytes and author time. It requests at least 25% union error and mean depth
improvement, no aggregate false/missing regression, no per-axis combined
regression, no worse stem or role depth. LOD0 must measure 2,404–40,000 tris.
This is a strict feasibility criterion, not a guarantee the engine meets it.
LOD1 can still be very coarse and requires separate real selected-LOD review.
No GPU VRAM claim follows from CPU/serialized size metadata.

Only if measured geometry gate passes does the author save its private
duplicate, after which a separate fresh editor must reopen and reproduce
same geometry hit/depth metrics without saving. Rejected candidate already
persisted by an editor duplicate path is quarantined, never deleted or
promoted automatically. No gameplay flag or normal release enabled.

Future actual rendering: use a private isolated one-specimen trial only,
same real game camera, sun, exposure, weather, time, grade, ground and
raster geometry, mode0 HW GI and VSM sun. Verify actual resident animated
instanced skeletal proxy path (dynamic or static fallback BLAS, actual native
LOD, geometry count, validity and flags) separately from the static
candidate. Observe hardware geometry normals/local hit positions (modes
6/14), cache coverage and direct/indirect modes (5/12/13), actual visible
dapple/gap alignment, stem/root geometry, off-screen temporal stability and
natural branch motion. Then compare real GPU frame time, 1% lows, GPU budget
and VRAM under equivalent fixed settings; target no more than 20% median
GPU-frame time regression and <=512 MiB incremental geometry residency,
with total budget margin. Actual RTX ray sunlight requires a separate
matched trial, because ray visibility changes affect both GI and direct
ray-traced shadows. Never claim static surrogate follows animated wind.
The dedicated static quality candidate is not automatically a correction
to the actual skeletal geometry or the earlier near-black hardware lighting.

Source-only; no native author, fresh readback, GPU run, or playable release
was started by preparing this source.
