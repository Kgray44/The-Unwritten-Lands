# O04 / O05 · Creek rain rings

Optimization owns `Tools/Performance/Ocean/Rings/` and this return on `codex/optimization-creek-rings` from Core 055 `98bedba4`. Campaign register in [#9](https://github.com/Kgray44/The-Unwritten-Lands/pull/9). Core retains all native assets, shared authoring tools, integration, renderer admission and packaging.

Hypothesis for B07 Windward 1166 v4 Tempest. Reject a layer only when its computed lifetime is zero or all three contributions are outside support. Vary the bound by age to let entire nearby groups skip shading. Divergence and extra arithmetic could outweigh any savings. Compare both with the exact promoted Facets code. No changes to water queries, contact, displacement, weather, wakes, shared paths or live assets.

## Result on the 055 reference

**PASS** for detached support tests. **NOT RUN** for authoring, platform shader compilation, actual GPU time, visual parity, co-op or packaged play. Keep the production material. First test the age bound in an admitted Core comparison. No reason yet to promote either variant.

* At `aeb15e4` the generated surface and displacement each match one complete NUL-terminated string in the hydrated 42,272 byte Facets package, SHA-256 `134516bad9265934563ada610cb23eb284e987b2f8645eda4fdd4d5b279f9047`. Public tooling works from source or checks a local hydrated asset explicitly.
* Control uses all three rotated grids inside the existing rain branch. For finite FP32, saturated age a, the outer crest ends by .093+.242a, echo by .059+.17a and crater by .071, in cell widths. Test raw squared distance after signed drift against .34² or (.094+.242a)². Both leave slack. The original positive regularizer increases the radius further. If lifetime is zero, both weighted contributions are zero. Leave grid rotation unconditional. No other approximation. No gradient operation moves across the branch. Review signed zero and compiler precision in UE.
* At `678b949`, four checks passed including adjacent FP32 values, a young crater beyond the narrow crest, scope and pin checks, and rejection of a deliberately undersized .08 radius. An independent NumPy 2.4.4 model found 215,262 potentially contributing layer samples among 2,211,840. Neither gate dropped any. This checks support, excluding rasterization, output rounding, shader translation, branch retention and driver behavior.

### Spatial sensitivity

Fixed-camera 055 BaseCost and TrialCost have identical logged aim, projected pre-weather current, 24 half-second rain readings and constant camera counters. Sample 64 synthetic wet patches near that aim, eight clock offsets, eight signed velocities including the projection-only estimate, three layers, 32 points per group. The material's outer gate passes throughout. Absolute phases, velocity vectors, derivatives, wet coverage and lane arrangement were not recorded. No assumption of actual wave layout or execution savings. Counts below use 8 by 4 square-spaced samples, 4,608 groups per spacing. The control executes all groups.

| Spacing m | Fixed empty | Age empty | Age mixed | Age full | Age points skipped |
|---:|---:|---:|---:|---:|---:|
| .002 | 3,081 | 3,965 | 65 | 578 | 86.7% |
| .008 | 2,872 | 3,817 | 325 | 466 | 86.7% |
| .030 | 2,023 | 3,212 | 1,242 | 154 | 86.3% |
| .060 | 1,082 | 2,257 | 2,330 | 21 | 85.8% |
| .100 | 443 | 1,243 | 3,365 | 0 | 85.9% |

At .002 m the age gate skips 884 additional complete groups over fixed (+19.2 percentage points). At .100 m the age gate skips 27.0% of groups. Rotating the layout to 4 by 8 gives 26.7% there, compressing the 8 by 4 vertical spacing fourfold gives 50.4%. Mixed groups can still pay for shading plus extra control flow. The hash, clock, carry and projection remain. The original 055 median SingleLayerWater change of +.00225 ms compared Drift and Facets only. It cannot measure this proposal.

## Reproduce and hand off

From the tested source root, `Groups` alone requires NumPy 2. Set BLAS and OpenMP threads to one. The last three commands only check or print.

```text
python -B -m unittest Tools.Performance.Ocean.Rings.TestRings
python -B -m Tools.Performance.Ocean.Rings.Groups
python -B -m Tools.Performance.Ocean.Rings.Trial --check-asset
python -B -m Tools.Performance.Ocean.Rings.Trial --review
python -B -m Tools.Performance.Ocean.Rings.Trial --authoring age
```

Core can review the two-hunk selector diff and printed duplicate-only authoring code with Tools on the editor Python path. Check the source and package against current work, especially any new drainage views or player checks. Changed review source needs a fresh review. No unattended asset write in this return. Use a clean exclusive authoring session after resource admission. Never replace, resave or redirect the original. Check the compiled duplicate and all pins before testing.

Compare `-FacetSaved` to `-RingAgeTrial` (or separately `-RingFixedTrial`) on the identical 055 regular return route with `-CreekRainProfile`, deterministic 30-step simulation, matching native resolution, cap, quality, hardware and clocks. Run three or more alternating pairs. Validate IDs, 360 rows, 24 rain samples and constant view. Separate overhead and regular motion review, screenshot sequences and timing. Check young craters, fading echoes, negative flow, grid crossings, silhouettes, wakes, grazing reflections, rushes and adjacent frames. Inspect emitted GPU branches, registers and precision. Report whole water, depth, total GPU and frame tails independently, accounting for between-run variability. Reject on mismatch or unresolved cost. Omit the trial or revert only its selector patch for rollback. No runtime system or package depends on it.

## Compiler and outlet follow-up

At `20694d1`, **PASS** for six offline tests and the standalone SDK DXC 1.8.2502.11 optimized pixel shader with HLSL 2021, SM 6.6, O3 and warnings as errors. Run `python -B -m Tools.Performance.Ocean.Rings.Dxil --dxc $dxc`. The wrapper feeds the exact color calculation with runtime inputs and consumes all outputs. The SDK graph retained three rain decisions and all four wake age and distance tests. It has 162 acyclic paths for control and 729 per trial. The shortest path with dry or fully faded rain is 634 IR statements in all three.

| Standalone DXIL | Static IR | Wet with no layers shaded | All three shaded |
|---|---:|---:|---:|
| Original | 1,606 | unavailable | 1,309 |
| Fixed limit | 1,626 | 1,018 (−291, −22.2%) | 1,329 (+20, +1.5%) |
| Age limit | 1,632 | 1,027 (−282, −21.5%) | 1,335 (+26, +2.0%) |

Path columns hold all four wakes outside their age windows. Percentages use the original wet path. Counts include merge and control-flow statements. They do not measure ISA instructions, hardware scheduling, driver precision, cycles or GPU time. The age test rejects more whole modeled groups but costs more when all three layers run. Compare both bounds if the renderer result is ambiguous.

At `1889af2`, the local 056 outlet candidate contained the same full surface and a distinct offset graph. Verified the old and new hydrated packages and unique strings separately. The 43,121-byte outlet has SHA-256 `0305fb1987d9ecbcc69504523e562192cff0211f4dacc853bd4d5fb949f89514`. The reviewed, still uncommitted Core script has normalized SHA-256 `ee82728738bd5d2e87c8a603b271114b9c314e7f1b7251879166522f9c2486dd`. This is local compatibility evidence, with no new release claim.

For that script the CLI selects M_RiverOutlet and preserves its RiverJet displacement, pins and saved control. Generate both suggestions before applying a review diff. Check the exact material in an exclusive Core window. Never bring an earlier duplicate along. Use OutletSaved as the v5 control and review the outlet separately. The v4 RainProfile reader intentionally excludes v5. An older control would change geometry and displacement together. The fake authoring tests cover 11 cases per base including redirected paths, pre-existing trials, stale outlet availability and shared nodes. **NOT RUN** for real duplication, UE shader output, visual equivalence or frame savings. No editor import or asset writes by these commands.

## Core 056

**PASS** for the committed [056 source](https://github.com/Kgray44/The-Unwritten-Lands/commit/1f650b7a6e75494f7644f4d4b9af0fe107b8a244). The final script added flux validation after the first local review. Its normalized SHA-256 `b500e6cb26e237e32329f6178d719542ca66420c0ec98b05e1ee7fbbb20b52cd` supersedes the earlier outlet pin. The earlier local script now fails closed. The two-hunk proposal retains FluxAudit, DrainageViews, OutletSaved and the early player deferral. Both hydrated reference packages still match their distinct offset and shared surface graphs. Use M_RiverOutlet for 056. Retain RiverMouth, RiverJet and the ocean surf instance. Review the tidal and inland poses and repeat the separate outlet, flux and camera tests. No UE execution of these trials.

## 058 · Trough and toe checks

At `78e590a` the updated CreekReview changes toe selection and offshore probes. The trial edits only the diagnostic selectors and expected material allowlist. Removing both changes reproduces the reviewed script byte for byte after newline normalization. New SwellClearance remains outside the material text blocks. **PASS** for six offline tests, three temporary dry applications across the branch, 057 and 058, and the hydrated outlet with both 058 shader expressions. **NOT RUN** for actual rendering, wet toe quality or timings. Leave the authored asset untouched.

## 059 · Keep the ocean discharge control separate

At `d1d6960` CompareJet requires OutletSaved. The saved water and trial selectors are mutually exclusive. Preserve the held wave phase, restoration of the transient RiverJet value, upstream footstep margin and current material pins. **PASS** for four Rings tests, dry compilation and exact undo on 057–059, and the hydrated outlet shader check. **NOT RUN** for GPU changes. Continue to isolate the ocean comparison from rain profiling. No production edit.

## 060 · Fixed outlet timing and five-face controls

Core `42e1187` requires OutletSaved for either diagnostic and separates photography from timing. Both paths exclude the ring trial through the existing saved/trial count check. **PASS** for four Rings tests, dry compilation and exact undo on 058–060, and the stored 060 Git LFS object against both shader bodies from that revision. **FAIL** for applying the 060 asset check to the later modified local material, as intended. Preserve that work and review its graph separately. **NOT RUN** for UE duplication, live visual comparisons and timings. Leave controls off.

## 061 · Preserve the graded reflection

Core `2090685` added OutletGradeBlend .93 and OutletGlossBlend .90. The fixed-camera cost and photo modes still require OutletSaved. The ring selector diff leaves that exclusion in place. Generate all proposals on the unmodified reviewed Core source. The optional authoring snippet checks both scalar defaults on the loaded base and duplicate and checks the two code nodes before editing the duplicate. If any check fails, stop and leave the assets intact for Core review.

**PASS** for both stored reference packages and their respective surface and displacement code. The 45,115-byte 061 material and 43,121-byte 060 material each fail the other's check. On 061, applying lighting before or after the control, fixed or age rain transform produced byte-identical text per arm. The displacement and rain source outside the trial change remain intact. Fake-object tests include stale base and stale duplicate lighting controls. **NOT RUN** for UE authoring, compiled material permutations, equivalence in motion or engine savings. This proposal changes no live material.

The 061-Grade capture had four frozen settings on each of Golden Coast and Passing Squall. In the 1628 × 1062 stills, compare the magnitude of the difference in mean luma between [710,880) × [517,523) and [710,880) × [534,540). For Squall, average the absolute change three pixels right and three pixels down from each pixel of [705,916) × [613,706). Use stored RGB with coefficients .2126, .7152 and .0722. These local indicators include reflections and do not isolate ring visibility.

| Grade / gloss | Golden Coast seam | Squall spatial contrast |
|---|---:|---:|
| 0 / 0 | 20.84 | 6.11 |
| .93 / 0 | 4.50 | 4.50 |
| 0 / .90 | 20.34 | 6.05 |
| .93 / .90 | 4.51 | 4.50 |

The visual review found a softer seam and less definition in the Squall region. Keep the same controls for both arms in motion and examine approaching rain, drawdown and the transition to the sea. Review an intermediate grade in a separate art trial. Neither the old 061-Blend settings nor the unlabelled Storm timing establishes the cost of these controls. Roll back by omitting the trial and keeping the saved material.

## 062 · Keep the wet-current graph

At `4be7f60`, normalized CreekReview identifies a distinct 46,687-byte package. The surface consumes AreaUV.xy and its displacement includes the new runoff spread. **PASS** for the 061 and 062 package and both expression checks, seven tests on the 062 combined source, and dry compilation of the proposed authoring snippets. The lighting and runoff transformation still commutes with both rain arms. Preserve the UV1 input, the two lighting controls, creek and ocean rates and the complete wet-flow checks. The old graph fails on the 062 sources. **NOT RUN** for editor wiring, rendered appearance, updated shader timing or real speed differences. The older standalone Facets compiler numbers do not measure this version. No production changes.

## 063 and 064 · Preserve independent outlet controls

**PASS** against the exact 063 (`24200f9`) and 064 (`ec337fb`) CreekReview sources. Both select the established 062 runoff outlet graph. The local hydrated package passed whole-file and expression checks on both revisions. The patch compiles as Python and preserves the lace and blend exclusion, plus the 064 spray and hidden controls and 24-shot count. The new surf material belongs to the adjacent sheet. It is outside this rain trial. Do not mix these screenshot routes with timing runs. **NOT RUN** for a modified Unreal material or in-motion comparison. Core can omit the optional hunks for rollback.

## 065 · Hard foam control

**PASS** on `b0f7d54` for five tests and the whole outlet package and graph checks. The reviewed CreekReview preserves the mutually exclusive hard-foam and hidden-spray switches. The changed adjacent surf color graph leaves the creek profile and rainfall selector untouched. **NOT RUN** for ring appearance on a moving overtopping edge. Do not use the screenshot control in cost runs. Omit the optional selector to roll back.
