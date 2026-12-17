# C2 · Windward section survey

## What changed

In recipe 6 the velocity uses the tangent and grade of both reaches at a join. The submerged depth term still used only the winning segment's grade. This makes the water cross an abrupt change in section even along an almost straight stretch. On seed 31 the first sample after join 23 transported 17.75% too much water. Join 40 transported 15.99% too little at the same fractional position.

Recipe 7 uses the same eased grade for velocity and submerged incision. It reuses the existing join computation. The extra depth correction goes to zero at the waterline. No new per-frame work or extra terrain reads. Windward's authored default stays at 5. Existing waymarks retain their version. Select **Grove → New World Version → 7** in the editor for a new-world trial. To roll back new generation, restore the previous authored value. Retain support for created v7 saves.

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
