# Lantern transport: measured cause and bounded opacity geometry prototype

376 did not fix lighting. Matched manual exposure/no-fog images were 99-100%
black in HW cache. Captured sky SH DC (.331/.335/.327) is nonzero; full shadow
sampling did not help. Exact hidden 8,922 SW SDF carriers increased black
coverage from 5-7% to 85-92%. They are rejected, not a release alternative.

329 mature cohort isolation removed the black regression; young isolation
retained 98.53% clearing black. Exact native static assemblies (349)
reintroduced 98.62% clearing black. This isolates mature foliage ray
representation, not skeletal animation alone. Installed UE5.9
LumenHardwareRayTracingCommon.ush minimal any-hit decodes the alpha mask
flag without evaluating opacity; cutout card holes act solid. The SW SDF
coverage result is consistent with the geometry, not proof of an identical
renderer defect. RHI micromap infrastructure exists but Lumen mode-zero
lighting has no evidenced micromap material/geometry path; only short-range
AO explicitly enables micromaps. No engine patch or enabling setting
is claimed. Full material hit lighting previously removed the GPU device.

## Bounded actual experiment, not yet native-executed
One exact private 343 Norway spruce branch 04 derivative pinned by hash:
113,911 foliage triangles, 130,071 exact bark triangles. Editor-only helper
rejects world/vertex-dependent and non-UV0 opacity, requests real
MaterialBaking linear MP_OpacityMask at 512 and 1024 and emits actual clip
value and 511 representative original UV0/XYZ samples. Rejects uniform or
non-grayscale bake, mismatched slots, triangle counts and invalid UV.
Requires real RHI; nullRHI is not proof. No asset save and private data stay D:.

Portable witness clips original triangles against binary texel regions using
summed-area quadtree, preserves/interpolates original XYZ, rejects degenerate
UV and excessive fragmentation, and proves physical area does not increase.
Synthetic tests verify solid, clear, partial and bounded rejection.
This is sampled binary mask geometry, not continuous shader opacity, not
native authored geometry, and not a release fix.

After actual bake compare identical 512 and 1024 source triangles, retained
physical area, rejected samples and predicted fragment cost. If convergence
and budget are satisfactory, proceed to a single private authored branch
derivative with exact bark and true mask-shaped foliage geometry. Prove
actual shadows/lighting and performance before broad application; preserve
visible dynamic raster trees. Static transport remains a rest-pose
approximation and must be explicitly evaluated under gusts. No forced
global software mode, simplified canopy, or physically unqualified release.
