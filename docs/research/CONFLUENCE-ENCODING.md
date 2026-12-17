# Confluence C0–C1 | Signed river velocity

Baseline 077, `72427529a633a8fb0fea93744444bce1920ee41d`. Keep the fitted discharge, physical rates and existing material while evaluating **signed local XY in UV2** as an opt-in parallel stream. Moving to a wider representation is separable from changing the hydraulic model. This investigation changes neither the world recipe nor the save format.

## Three distinct limits

1. [ChannelFlow](../../Source/UnwrittenLands/CoastCurrent.h) bounds its local vector just below 1.98 m/s. [Rill](../../Source/UnwrittenLands/CoastRill.h) rotates it into island XY. Obstacle deflection can subsequently change its speed.
2. [Discharge](../../Source/UnwrittenLands/CoastDischarge.h) limits the fitted **magnitude** to 1.975 m/s before runoff. The limit also enters the signed section integrals, including negative lanes. `Build` takes the smaller of 0.85 m³/s and 84% of the minimum sampled `Flow(32)`, then fits gains. There are five stations per inland segment and 48 strips per station. Changing the cap can change supply throughout the reach. `Apply` interpolates gains and scales both components together. It skips dry nodes and unfitted courses. The budget stops before tidal overlap, with the final gain held downstream.
3. [Creek.cpp](../../Source/UnwrittenLands/Creek.cpp) stores float32 depth, local VX, VY and reference elevation in cm and cm/s for gameplay. Separately, linear vertex R and G each store `round(255 × clamp(0.5 + 0.25 × v, 0, 1))`. That gives ±2 m/s **per component**. Fitted wet nodes have at least 0.025 m/s headroom per axis. A true zero decodes to +2/255 m/s on each axis, or 1.10919 cm/s diagonally. A small motion apparent near stagnation can be pure encoding error.

[BedAt](../../Source/UnwrittenLands/Creek.cpp) and the [material recipe](../../Tools/RiverMouth.py) interpolate the base horizontal components and area gain separately. Decode the base, then multiply by [ChannelScale](../../Source/UnwrittenLands/CoastRunoff.h). For fitted nodes at wetness `w` the gain is `(1 + 0.2w)(1 + 0.125w)/(1 + w × areaGain)`, where the nodal `areaGain = 0.03/max(0.11, depth_m)`. Unfitted courses retain `1 + 0.2w`. At full wetness and 24 cm depth the fitted gain is 1.2. The unquantized fitted horizontal speed has a conservative upper bound of 2.66625 m/s. A component exceeding 2 **after** runoff is valid. Baking that result back into RG8 would clip it. The bound excludes vertical slope motion, surf, local wakes and tracer deflection.

## Evidence and reproduction

The 077 Bubbles and Tide editor logs both record `GENESIS_DISCHARGE rate_m3_s=0.22997 sections=685` and `GENESIS_FLOW_AUDIT wet=28563 reversed=0 peak_cm_s=1.10919`. The latter compares reconstructed mesh colors at triangle centers against CPU samples. It flags nonpositive XY dot products when the CPU horizontal speed exceeds 5 cm/s. This is CPU evidence at one audit time. It does not measure rendered displacement or infer velocity from foam.

[FlowEncoding.cpp](../../Tests/FlowEncoding.cpp) reuses the [Discharge.cpp](../../Tests/Discharge.cpp) v5 field, 512 m radius, 84 m relief, three independent stations per segment and 103 strips per station. In a developer shell with an existing local output directory and assertions enabled, run

```powershell
cl /nologo /std:c++20 /EHsc /O2 /W4 /WX /fp:precise /FoLocal\FlowEncoding.obj /FeLocal\FlowEncoding.exe Tests\FlowEncoding.cpp
if ($LASTEXITCODE -eq 0) { & .\Local\FlowEncoding.exe }
```

Each `FIELD` row counts wet strip centers. `limited` counts final radial clamps, `demand` is the peak before that last clamp using the **already fitted** gains. `dry_out` and `rain_out` count component overflows if encoding before or after full runoff respectively. `rain_fast` counts full-runoff magnitudes above 2 m/s. These unweighted sample counts do not measure the fraction of discharge lost. They cannot reconstruct an unrestricted supply.

Each `CODEC` row isolates base velocity quantization. `rain=1` scales both the reference and decoded velocities after encoding and includes the shared depth-dependent rise. Errors are Euclidean m/s. `sign` counts strict sign crossings of the downstream projection and `sign5` restricts the reference projection to magnitudes above 5 cm/s. This differs from the mesh dot-product test. The two Q percentages report the mean and maximum absolute incremental error relative to each station's signed flux, holding its sampled depth and width fixed. Compare [hydraulic fit errors](RIVER-PHYSICS.md) separately. The stations use analytic channel points as prospective vertices, without placed obstacle meshes, rasterization, wet-mask interpolation, tide or pixel shading.

### Five-seed results

**PASS** for the portable assertions in Core's MSVC run, `Local/FlowEncoding078.txt`, with the options above. Every field reached the dry cap. Across 1,632 stations and 146,839 wet points, the last radial clamp affected 2,538 points (1.73%). **Zero dry points exceeded the RG8 range.** At full runoff 4,799 speeds exceeded 2 m/s but only 1,653 points (1.13%) would overflow an axis if packed at that stage. The existing decode order avoids that loss.

| Seed | Wet points | Radial clamps | Peak requested before last clamp (m/s) | Full rain peak speed (m/s) | Full rain peak absolute axis (m/s) | Hypothetical rain overflows |
|---|---:|---:|---:|---:|---:|---:|
| 1166 | 37,210 | 585 | 4.20991 | 2.36012 | 2.14578 | 339 |
| 109 | 28,731 | 580 | 3.49388 | 2.31297 | 2.30918 | 728 |
| 31 | 35,328 | 299 | 3.87700 | 2.32238 | 1.70642 | 0 |
| 456 | 32,263 | 452 | 4.91306 | 2.32599 | 1.64472 | 0 |
| 3328 | 13,307 | 622 | 3.52766 | 2.38031 | 2.26601 | 586 |

RMS below pools squared errors by point count. Mean absolute Q error weights each station equally. Signs are counted once per point as both wetness states gave identical counts. No transport flipped a projection above 5 cm/s.

| Mode | Dry RMS (mm/s) | Rain RMS (mm/s) | Worst rain error (mm/s) | Sign flips | Dry mean / worst absolute Q error (%) |
|---|---:|---:|---:|---:|---:|
| RG8_2 | 6.634 | 7.638 | 13.880 | 110 | 0.1231 / 1.4686 |
| RG8_4 | 13.299 | 15.296 | 27.825 | 126 | 0.2709 / 3.8973 |
| SN16_8 | 0.099 | 0.115 | 0.216 | 7 | 0.00182 / 0.02034 |
| UV16 | 0.132 | 0.155 | 0.824 | 0 | 0.00203 / 0.01427 |
| UV32 | 0.0000163 | 0.0000190 | 0.000101 | 0 | 0.000000246 / 0.00000118 |

UV16 reduced dry RMS about 50-fold versus RG8_2. SN16_8 yielded lower RMS but had seven near-zero projection crossings. Widening RG8 alone roughly doubled RMS. These results qualify the **numerical candidate** for an engine trial. They do not establish a visible improvement or a frame cost.

## Candidate transports

Dry per-axis rounding bounds below assume the fitted range, finite inputs and nearest rounding. Multiply by at most 1.35 for the contribution from velocity quantization alone at full runoff. Area interpolation and shader arithmetic need separate checks.

| Diagnostic | Range per axis in m/s | Maximum rounding error in m/s | Logical XY payload | Read cost |
|---|---|---|---|---|
| RG8_2 | ±2 | 0.00784314 | 2 B | Existing vertex color and affine decode |
| RG8_4 | ±4 | 0.01568628 | 2 B | Same, double the zero bias |
| UV16 | binary16, finite ±65504 | 0.00048829 | 4 B | Two vertex interpolants, no texture lookup |
| UV32 | binary32 | 0.000000060 | 8 B | Full precision reference, requires a verified stream |
| SN16_8 | ±8, symmetric signed codes ±32767 | 0.00012208 | 4 B | Signed texture lookup and fixed scale |

Signed half and signed normalized formats represent zero exactly. The ±8 case is a range probe. No physical model range follows from it. Retain XY components in a common basis, including reverse current. Linear interpolation commutes with affine decoding. Interpolating direction angles across their wrap or independently normalizing vectors can erase recirculation.

- **Vertex trial.** UE 5.9 CL 61469031 `ProceduralMeshComponent.cpp` initializes four UV sets via `InitFromDynamicVertex` even when UV2 and UV3 are empty. `StaticMesh.cpp` forwards those sets through `SetVertexUV`. `StaticMeshVertexBuffer.cpp` defaults to half UVs and the header defaults legacy truncation off. This makes UV16 the first candidate. Confirm actual format and shader precision in a capture. Across 80,321 baseline vertices a new temporary `FVector2D` array would carry 1,285,136 bytes before allocator overhead. A separate half XY stream would carry 321,284 bytes. Existing UV2 slots may avoid extra persistent stream bytes. Measure vertex work, GPU interpolants and upload cost. Keep linear colors for old materials and explicitly pass `bSRGBConversion=false` if using the update API, whose default differs from creation.
- **Signed texture or packed tile.** RG16F and RG16_SNORM both need 256 KiB per 256² tile, RG32F needs 512 KiB, excluding masks, borders, mips and staging. One bilinear lookup blends four samples and can cross a dry bank. To reproduce the mesh use its three actual nodes, face selection, barycentric weights and validity mask, including seam fans. Prefer a fixed scale for adjacent signed tiles. Decode differing scales before filtering. Reserve dynamic tiles for active patches with measured benefit and bounded update traffic.
- **Procedural reconstruction.** Reusing a cached reach sample for sparse CPU queries avoids another map. Re-evaluating terrain, obstacle deflections and discharge per pixel or per bubble multiplies that cost and risks a second definition of flow. Derive visual inputs from the same fitted nodes and clock.

Keep UV0's existing tidal reference or legacy coordinates and UV1's area gain and fit/impact marker. Blue currently saturates at 11 cm and alpha combines eddy and impact. Neither carries full depth or an independent aeration measurement. For local patches, test RG16F depth and elevation relative to a shared datum in metres, R16F signed vertical vorticity in s⁻¹ and two independent UNORM8 turbulence and aeration proxies in [0,1]. This adds 8 B/sample, or 512 KiB per 256² tile, before any velocity or mask. At values around 1 m half precision resolves about 1 mm, while around 64 m it resolves 6.25 cm. Rebase and validate shallow margins against float32. Keep weather and time as shared parameters. Preserve separate definitions for hydraulic flow, estimated surface transport and cosmetic wave motion.

## Surface detail and persistent tracers

[Vlachos, Water Flow in Portal 2, SIGGRAPH 2010, slides 9–24](https://cdn.akamai.steamstatic.com/apps/valve/2010/siggraph2010_vlachos_waterflow.pdf) uses planar flow vectors to distort surface detail over short intervals. Two overlapping layers offset by half a cycle hide resets. For Confluence, feed those layers a projection of the hydraulic field in texture units per second. Backtrace the sampling coordinate so visible texture features travel downstream. Bound the phase interval by local strain, stagger the blend spatially, and wrap high-precision shared time before reducing to shader floats. Verify that local offsets do not reverse travel at seams. Compare motion over multiple cycles and after a long session. Keep coherent tracers integrated across resets so they retain identity around bends.

## Qualification before use

1. Retain RG8 and switch only a duplicate material explicitly to the new stream. An all-zero velocity can be genuine still water. Use a version or feature flag for presence. Keep current and legacy saves, replication and gameplay reads unchanged.
2. Compare mesh vertices, centers, random barycentrics, dry edges, seams, stone wakes and tidal joins against the same CPU samples at wetness 0, 0.5 and 1. Include exact zero, opposing signs and synthetic out-of-range sentinels. Count saturation, nonfinite values, projection flips, vector errors and signed section flux. Verify the actual decoded GPU value before optical effects independently from mesh storage.
3. Replay identical seed, clock, route and camera with and without the stream. Compare visible tracer **displacement** to integrated surface velocity, preserving distinct wave fronts and pressure crests. Record mesh construction, allocations, upload, water GPU time, frame p50/p95/p99 and worst frames. Roll back the selector and omit the extra stream if parity, direction or resource checks fail. Any change to the physical cap requires a separate supply, storage and discharge comparison.
