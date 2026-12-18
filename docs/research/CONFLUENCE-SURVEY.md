# C2 · Windward section survey

## Measured waterline · Windward 1166, version 7

The earlier five-seed surveys below omit placed meshes. The 086-Edge UE run recorded one channel rock. To add its plan ellipse, orientation and top height, run the assertion-enabled Survey executable with these arguments in metres from GENESIS_CHANNEL_ROCK.

```text
--windward-rock 1.357278255339 -18.702580890617 -0.983179303915 0.182642975101 0.737718562239 0.647363395809 8.888827049704
```

The dry reconstruction applies the signed discharge fit before sampling triangle velocities along the exposed waterline. Across 720 angles just outside the ellipse, 426 interpolated velocities pointed inward by more than 0.01 cm/s. The peak absolute normal component fell from 12.659150 to 0.000000125 cm/s after tracer correction. Maximum change along the tangent was below 1e−9 cm/s. The correction fades out over half a cell or 40% of the minor radius, whichever is smaller. Overtopped rock does not clip the tracer.

This corrects the surface foam only. The 685 station midpoints with the obstacle returned 0.2300 m³/s supply, maximum relative flow error 0.21359 and peak speed 1.9750 m/s. Investigate the local fit before changing its sampling density or promoting the experimental history model. The ellipse approximates the rendered stone. Rain, player motion, tides and exact mesh collision are outside this reconstruction.

### Where the fitted flow diverges

Run the same `--windward-rock` command for the offline section and grid controls. Section 64 at 94.256 m along the channel measured a signed flow deficit of 21.359%. Its neighbouring fit stations at 94.110 and 94.402 m matched the prescribed supply to the displayed precision. Using 192 strips instead of 48 at the midpoint produced a 21.345% deficit. No speed cap was binding there. Keeping the same supply but removing the rock reduced the 192-strip deficit to 1.750%. Fitting again with the rock at the midpoint using 48 strips gave a 0.018% excess when checked with 192. That identifies gain interpolation as a significant error source for the continuous profile.

The player samples triangular faces. Check 56 separate quarter stations within four metres of the rock with 192 strips per section. Fit controls use 48 strips. The grid reconstruction rounds depth and velocity at each vertex through single-precision centimetres, then interpolates depth and velocity separately. These are absolute relative errors in signed cross-sectional flux.

| Experiment | Mean | Maximum |
| --- | ---: | ---: |
| Continuous, current fit | 1.97% | 14.21% |
| Continuous, extra midpoints | 0.67% | 5.82% |
| Triangles, current fit | 3.08% | 19.50% |
| Triangles, extra midpoints | 3.23% | 16.37% |
| Triangles, 28 projected sections | 1.55% | 13.36% |
| Triangles, 56 projected sections | 0.90% | 9.63% |

The extra midpoint method raises average mesh error. The alternative in GridFit.h integrates each triangle vertex's contribution to signed discharge and adjusts local speed with four alternating relaxed sweeps. It holds direction fixed and bounds each multiplier to 0.75–1.35 and the existing speed ceiling. The denser pass touched 303 vertices. Both alternatives live only in Tests. The solver still needs other channel geometries, interacting stones, runoff, visual comparisons, cost and deterministic replay. This checks numerical consistency with the game's prescribed flow, without external river measurements.

### Exposed water and runoff · 087

The preceding triangle totals include interpolation inside the ellipse. Use the `open` lines from the same command for the physically accessible section. Fit 0 uses the current triangle velocity. Fit 1 applies the denser dry correction above. Fit 2 projects the original velocity along the rock rim with the tracer operator. Fit 3 also accounts for the projection and solid boundary when fitting the velocity multipliers. Applying the symmetric projection to the section axis gives the same signed flux as projecting the velocity. Check this identity against the 720-angle probe.

For each case the dry fit stays fixed. Test wetness 0 and 1 using the per-vertex quantized rise, interpolated area ratio and wet supply used on the inland stream. Each near sample uses 192 strips at each of 56 independent cross sections within 4 m. Another 14 sections between 4 and 5 m check for regressions just outside the fit. Values below are percentages of the corresponding target discharge. Only the first shape comes from Unreal. The remaining cases change one part of the same fixture, keeping the Windward terrain.

| Shape | Dry mean 0 → 3 | Dry peak 0 → 3 | Wet mean 0 → 3 | Wet peak 0 → 3 | Dry interior peak 0 → 3 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Recorded | 3.55 → 1.22 | 20.97 → 9.56 | 3.64 → 1.24 | 21.08 → 9.64 | 9.41 → 9.82 |
| Radii 0.39, 0.31 m | 3.21 → 0.49 | 20.16 → 3.14 | 3.31 → 0.53 | 20.22 → 3.01 | 6.23 → 5.91 |
| Radii 0.90, 0.56 m | 3.87 → 1.07 | 20.92 → 7.78 | 3.96 → 1.09 | 21.07 → 7.64 | 13.93 → 13.71 |
| Centre 1.61, −18.65 m | 4.00 → 0.86 | 20.56 → 4.35 | 4.10 → 0.87 | 20.68 → 4.28 | 8.70 → 10.04 |
| Axis (V, −U) | 3.09 → 1.21 | 20.37 → 10.48 | 3.18 → 1.21 | 20.49 → 10.61 | 16.24 → 16.82 |

Interior peak measures the largest absolute signed section contribution discarded by the solid mask. The unmasked velocity field still carries that contribution. Do not apply the speed correction alone to production. Three of five shapes would increase that error. The recorded wet fringe mean fell from 1.59% to 1.34% with the same 3.78% maximum. A repeat of the recorded case gave identical printed results on the same MSVC executable. Multiple rocks, submergence transitions, renderer agreement and cross-platform replay remain open.

## What changed

In recipe 6 the velocity uses the tangent and grade of both reaches at a join. The submerged depth term still used only the winning segment's grade. This makes the water cross an abrupt change in section even along an almost straight stretch. On seed 31 the first sample after join 23 transported 17.75% too much water. Join 40 transported 15.99% too little at the same fractional position.

Recipe 7 uses the same eased grade for velocity and submerged incision. It reuses the existing join computation. The extra depth correction goes to zero at the waterline. No new per-frame work or extra terrain reads. Windward now uses recipe 7 for new islands, starting in build 082. Existing waymarks retain their version. To roll back new generation, set **Grove → New World Version** to 5 in the map and retain v7 support for created saves.

## Reproduction

From an x64 developer shell with an existing Local directory run

```
cl /nologo /std:c++20 /O2 /EHsc /W4 /WX /FoLocal\Compare081.obj /FeLocal\Compare081.exe Tests\Confluence\Survey.cpp
Local\Compare081.exe
```

Add `/DSURVEY_DETAIL` for station positions with absolute relative error above 5%. The comparison uses 512 m radius, 84 m relief, open channels, actual terrain triangles, generated reaches, and the game's signed fitted velocity. It excludes actor boulders, runoff, tidal overlap and the rendered mesh. Sample 48 strips across each transect at five and ten interleaved midpoints per reach. Across the two samplings there are 8,160 transects per recipe. The two sets sample different positions. They are not independent river realizations.

| Seed | v6 worst error | v7 worst error | Largest absolute bed change |
|---|---:|---:|---:|
| 1166 | 8.95% | 7.30% | 1.20 cm |
| 109 | 7.50% | 7.34% | 1.48 cm |
| 31 | 17.75% | 8.19% | 1.87 cm |
| 456 | 6.87% | 6.87% | 1.21 cm |
| 3328 | 7.98% | 6.40% | 1.12 cm |

The largest absolute relative error in integrated signed flow fell from 0.177549 to 0.081851. All 32,890 sampled dry points retained the same bed and signed depth. All wet samples preserved surface elevation within 1e−10 m. The test checks gravel and wet masks, wet/dry classification, the terrain lattice and the 1.975 m/s vector ceiling. Seed 3328's fitted supply changed from 0.2914 to 0.2910 m³/s. This is a reduction in sampled error, not exact conservation between stations.

## Incoming flow experiment

Hold the measured signed velocities and geometry in common, with a uniform roughness assumption of 0.035. Compare the lab depth weighting to that weighting plus incoming momentum. Rotate the incoming vector by the actual difference between station frames once per join. Refit signed discharge under the game ceiling in both cases. Feed only the final positive downstream momentum centroid and heading into the next section. Report the fastest downstream strip separately from the centroid.

On v7, 169 of 8,160 pairs switched the fastest strip to the opposite side with both peaks over 8 cm from centre. The largest continuous centroid difference was 8.6 cm. Before refitting, the history trial exceeded the velocity limit at 1,478 sections with a maximum of 2.6626 m/s. All fitted sections met the limit and the relative flux tolerance of 0.0001. An intentionally obstructed artificial section failed the fit as expected.

This demonstrates sensitivity to entering flow. It cannot establish which bank should carry the maximum. Keep the weighting out of gameplay. Compare moving surface tracers, surveyed velocities through bars and real rock deflections, and convergence against a finer reference before promotion. The editor route uses CreekReview with BankVersion=7 and ReachAudit. Keep legacy Windward as the control.

## Station spacing on regenerated Windward

Run the C++20 Survey executable with assertions enabled and `--spacing`. The lab carries incoming momentum through 5, 15 and 45 midpoint samples per path segment. These odd ratios put the original five centres on all three grids. At each common point the independent local fit must reproduce its centroid to within 1e−9 m and the stream distance must agree to the same precision. Any rejected fit fails this comparison. No additional smoothing or time evolution is applied.

| Seed | Shared sections | Mean centroid difference in cm, 5→15 | 15→45 | Largest 15→45 in cm | Fastest strip changed sides, 5→15 / 15→45 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1166 | 685 | 0.499 | 0.300 | 2.918 | 4 / 8 |
| 109 | 540 | 0.336 | 0.198 | 1.565 | 4 / 10 |
| 31 | 650 | 0.387 | 0.235 | 1.453 | 8 / 8 |
| 456 | 590 | 0.478 | 0.306 | 2.423 | 6 / 4 |
| 3328 | 255 | 0.343 | 0.188 | 1.155 | 15 / 6 |

The mean absolute difference in the centre of downstream momentum decreased on all five islands. Across 2,720 matched positions, fastest-strip side changes only dropped from 37 to 36. Both peaks must be more than 8 cm off centre. Windward's count doubled.

At all 36 switches between 15 and 45 samples, the leading downstream speed on each bank differed by less than 0.01 m/s on both grids. The largest margin printed as 0.0015 m/s for seed 109. On Windward the largest printed margin was 0.0009 m/s at 4.808 m along the course. The fastest strip alone is a poor stability measure when several strips have nearly equal speed. These are comparisons of sensitivity to sampling. They cannot validate actual river velocity or the response to rock wakes.

## Interpolation at a boulder

The fitted grid turns the current around the rock. Mixing three grid velocities can restore flow across a curved edge. The water query now applies the waterline constraint after interpolation and runoff scaling. At an exposed rock, stop flow inside the ellipse and remove the normal component at its edge. Fade that correction out within half a cell. Retain stage, floor and depth. Above the rock top, pass the current through. Foam starts from the interpolated grid and applies its boundary once after foot deflection.

Reproduce with the standalone Survey executable and `--windward-rock 1.357278255339 -18.702580890617 -0.983179303915 0.182642975101 0.737718562239 0.647363395809 8.888827049704`. The base and full runoff cases each sampled 781 submerged positions inside the exposed stone. Originally 276 had measurable speed, peaking at 0.576097 and 0.714614 m/s respectively. All returned zero after correction. At 720 positions just beyond the rim, peak absolute normal velocity fell from 12.65915 to 0.000000125 cm/s. Tangential change stayed below 1e-12 cm/s.

Repeated with smaller and wider radii, an offset centre and rotated axes. All five shapes returned zero interior speed at both runoff levels. Original inputs replayed identically. The MSVC obstacle suite also checked 360 angles and overtopping. These are standalone CPU checks. The editor's `-CreekFlowAudit` compares vertex packing against the interpolated grid separately from the final water query. The material still reads the grid. The ellipse approximates the visible mesh and the offline discharge refit remains experimental.
