# O02 / O08 / O10 · Fully faded terrain detail

Optimization, `codex/optimization-terrain-shading`, source only. [043](https://github.com/Kgray44/The-Unwritten-Lands/commit/7f974b2564d25e4e562755d1a1bc71f5a7bfdd2f) uses Loam. [044](https://github.com/Kgray44/The-Unwritten-Lands/commit/7c983b09f7602075e8dc7fb80831eacb577ab03e) changed Windward to StreamDeposits. Compare each graph against its own alternate. The saved maps, selected assets, defaults, physics, weather, player code and worker are untouched.

**Decision — keep the stock material.** The compiler retains both skips, but the close view may cost more. The 044 opening cloud spike is a separate investigation. No paired capture isolates terrain shading.

## What changes

[FineBands.py](../../../Tools/Performance/Soil/FineBands.py) moves the existing visibility weight before each triangular noise field and breaks on an exact zero for the final two bands. For finite projected footprints the next frequency is 4.57 times higher. When the third band has fully faded, the last also contributes zero. The field, correction and bed tilt start at zero. Both derivatives remain outside the branch. This leaves the coarse relief limiters active, including where no fine slope remains. The sand ripple, gravel, wet film, rain and scatter logic is untouched. The transform checks the complete source digest and refuses a changed or already transformed graph. The source reconstruction includes Afterwash. Neither the reconstruction nor a matching asset name proves what an installed graph contains.

**PASS** for the MSVC x64 C++20 /O2 /fp:precise replay. Windward v3, 1166, 512 m radius and 84 m relief. 133 eligible reaches × 81 samples at 10 cm × 16 independent footprints gave 172,368 samples. Another 131,136 swept ±1,024 float32 steps around both edges of all four fades at eight positions. Of 303,504 pairs, 94,555 skipped neither band, 75,092 skipped one and 133,857 skipped both. No numeric differences. Signed zero changed in 318,698 components across 186,823 pairs. No sign-sensitive downstream use was found in the reviewed source. 85,496 cases exercised relief limiting with just the coarse bands. This checks a finite arithmetic model, including both normal corrections and bed tilt. It cannot check driver reassociation, helper lanes, full material equivalence or motion.

**PASS** for SDK DXC 1.8.2502.11, ps_6_6, HLSL 2021, O3 and warnings as errors. Two wrappers retain the exact band outputs and reconstructed color, normal and roughness outputs respectively. For both materials the first two emitted zero comparisons branch over three more cell hashes each to a common join. The full expression goes from 9 to 11 conditional branches.

| Source | Full static IR lines, stock → trial | Isolated stock path | Trial path with 2 / 3 / 4 bands |
|---|---:|---:|---:|
| Loam | 2,061 → 2,072 | 679 | 301 / 499 / 690 |
| StreamDeposits | 2,172 → 2,183 | 681 | 303 / 502 / 694 |

Lines count nonempty DXIL operations including branches, merge nodes and output stores. StreamDeposits changes by −378 (−55.5%), −179 (−26.3%) or +13 (+1.9%) on those isolated paths. Different operations have different costs. These deterministic counts exclude engine permutations, occupancy, cache effects and lane scheduling. No GPU time or FPS estimate follows.

## Where to test

Synthetic 2560 × 1600 planes. Six stratified columns, all 8-pixel rows, fine 2 × 2 derivatives, and contiguous 8 × 8 groups. A group takes its longest lane path. Exclude incomplete groups and report them. These are projections with assumed heights, slopes and course, without world occlusion or temporal jitter.

| View | Groups with 2 / 3 / 4 bands | Excluded | Mixed | Omitted band bodies |
|---|---:|---:|---:|---:|
| Turf | 78 / 114 / 564 | 444 | 6 | 8.929% |
| Shallows | 0 / 0 / 1200 | 0 | 0 | 0% |
| Beach | 71 / 101 / 467 | 561 | 7 | 9.507% |
| Wet ford | 63 / 104 / 891 | 142 | 11 | 5.435% |
| Upstream | 24 / 48 / 1109 | 19 | 5 | 2.032% |

The 32-lane wet ford result was 5.559%. At 64 lanes no groups with mean distance below 8 m skipped a band. Use the shallow close view as the regression case. Inspect moving wet specular highlights, grass banks and upstream relief crossing both fade boundaries. Preserve the same camera, clock, light, weather and resolution with uncropped normal, roughness and lit views. Keep visual captures separate from timing.

## Reproduce and roll back

After local resource admission, run from the repository root. Use an existing private scratch directory for MSVC output.

```powershell
python -B -m unittest discover -s Tools/Performance/Soil -t . -p 'Test*.py'
python -B -m Tools.Performance.Soil.Footprints --json
python -B -m Tools.Performance.Soil.ShaderTrial --lineage StreamDeposits
python -B -m Tools.Performance.Soil.Dxil --dxc $dxc --lineage Loam
python -B -m Tools.Performance.Soil.Dxil --dxc $dxc --lineage StreamDeposits
cl.exe /nologo /std:c++20 /O2 /fp:precise /W4 /WX /EHsc /permissive- /utf-8 /FoLocal/Soil/FadeReplay.obj /FeLocal/Soil/FadeReplay.exe Tools/Performance/Soil/FadeReplay.cpp
& ./Local/Soil/FadeReplay.exe
python -B -m Tools.Performance.Soil.TrialHook
```

**PASS** for 13 offline tests, generated diff dry-apply against the reviewed Island and Companion blobs, and MSVC /Zs syntax of the proposed Island translation unit against local Development Editor headers. **NOT RUN** for UBT, engine shader compilation, live branch binding, timing, motion or owner acceptance.

Core alone can review the emitted diff and compare the actual custom expression with the reviewed source. For an opt-in trial use a separate editable master and matching instance with suffix `Faded`, identical inputs and scalar settings. Keep the authored bank reference on its original instance. Reject existing unrelated targets. The diff preloads both same-lineage variants before PIE and selects a temporary override before the terrain creates its dynamic instance. It checks the dynamic instance, instance and master in both worlds at join and finish. Wetness still updates through the original path. No selection occurs without the trial flag.

Use the existing Balanced Companion Windward paired Tempest route with exactly one of `-SoilArm=StreamDeposits` and `-SoilArm=StreamDepositsFaded` on 044. Only the authored Loam map supports the corresponding Loam arms. Refuse shot switches, SlateStudy, alternate weather controls, shader fallback, stale receipts or mismatched ancestry. Configured CVars cannot prove actual view dimensions. Require independent per-world dimensions, matching controls, cold/warm separation and at least three alternating matched runs per arm before interpreting timings. Include separate B06 close and grazing views because paired play does not establish bank coverage. Reject a close-view regression, visible change, or result inside measurement noise. Omit the selector and remove the two test hunks to roll back. No map restore is needed.
