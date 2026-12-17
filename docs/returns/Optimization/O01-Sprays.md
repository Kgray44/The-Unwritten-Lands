# O01 · Filtered fir detail

Optimization lead on `codex/optimization-canopy-shading` from [Core 053](https://github.com/Kgray44/The-Unwritten-Lands/commit/44029faa03bd4a4e996c82a98852f9b9d278049d) owns Tools/Performance/Canopy/Sprays under the [campaign register](https://github.com/Kgray44/The-Unwritten-Lands/blob/b986ee3ab0823457305a513828a0f935cab4971f/docs/returns/Optimization/README.md). The lead owns the HLSL candidate, pinned source reconstruction, shader analysis and integration handoff. The Canopy assignment owns only SurfaceReplay.cpp in that directory. The Governor and Observatory reviews are read-only.

Core retains the production material, actor, assets, editor and builds. The experiment seeks to skip work only after the original material's detail weight reaches zero. No changes to geometry, placement, collision, light, shadow distance, weather inputs or the authored transitions.

## Candidate and evidence

579a5c2 supplies the candidate, scalar replay and compiler check. 5bb9950 adds isolated Core trial tooling. **PASS** for 162 offline tests with the [054 source](https://github.com/Kgray44/The-Unwritten-Lands/commit/c073d33867695e666d85eef62187226884fd5d64), #9 b986ee3, #18 5f699ca and #19 68c87bc. The 053 and 054 Companion differences affect creek materials. Both script versions accept the print-only diff. **NOT RUN** in Unreal, on the GPU, in a package or for owner acceptance.

Each of three 054-Pair builds recorded 7,342 SM_FirNanite instances. This counts placements. Surface pixels, shadow samples, visible clusters and invocations reaching the material are unknown. On 053-Pair the broad ShadowDepths median was 4.044 ms over 588 retained rows. There were no VSM-specific counters. Neither observation isolates fir cost. Historical overflow remains open.

The original derivative footprint stays above the palette branch. Only skip the spray when **both** existing fine and group weights are exactly zero. A narrow tall footprint can still carry fine detail after losing the group. Keep the tip and central axis, .19 edge limit, dye, transmission and tilted normal. Opaque bark skips its hash at the original zero sharpness. Motion uses the original per-invocation horizontal root fade, including the 85–135 m transition. The gust path, growth warp, deformation cap and final multiply remain in every nonzero case.

**PASS** for the two source expressions embedded in the hydrated 37,949-byte master, plus source instance and mesh hashes. In an x64 MSVC developer shell at project root run these modules after normal resource admission.

```powershell
python -B -m Tools.Performance.Canopy.Sprays.Source both --verify-asset .
python -B -m Tools.Performance.Canopy.Sprays.CheckSurface
python -B -m unittest Tools.Performance.Canopy.Sprays.TestSprays
python -B -m Tools.Performance.Canopy.Sprays.Dxil --dxc $dxc
python -B -m Tools.Performance.Canopy.Sprays.Trial
```

**PASS** for 66,508 synthetic samples per palette, ten finite FP32 channels and clip decisions. The generated expressions ran through CPU vector adapters with supplied derivatives and a shared unchanged bark hash. Needle skips included 12,796 kept and 18,153 clipped samples. The suite covered 21 clip ties, 163 fine-only and 12,636 group-only cases. All 41,160 bark skips stayed opaque. Signed zero differed in 15,441 needle and 20,435 bark channel comparisons with the specialized scalar reference. An early needle draft lost the dye. Restoring it resolved the mismatch and a deliberate omission failed the regression check. No claim of bit equality or frequency in a real forest.

### Compiler tradeoff

**PASS** for standalone optimized SM6.6 wrappers using Windows SDK 10.0.26100.0 x64 DXC 1.8.2502.11. Counts include branch, phi and return lines on each path. Each arm used the same inputs and flags. The last two columns use `both`. The mask wrapper asks only for clip at .5. The vertex wrapper supplies one transform. Real Nanite, depth, velocity, base pass and shadow permutations can compile differently.

| Path | Original | Detailed | Fully faded |
|---|---:|---:|---:|
| Needle surface | 221 | 229 (+3.62%) | 131 (−40.72%) |
| Bark surface | 260 | 267 (+2.69%) | 77 (−70.38%) |
| Needle mask | 137 | 140 (+2.19%) | 73 (−46.72%) |
| Bark mask | 32 | 34 (+6.25%) | No shortcut |
| Wind | 850 | 856 (+0.71%) | 68 (−92.00%) |

The full surface grew from 420 to 481 lines. Full bark retained 12 integer shifts and full wind 77. Their faded paths retained zero. The isolated `bark` arm costs two extra detailed lines and leaves needle and mask counts unchanged. Test that first. The isolated `spray` arm costs three detailed lines and removes 87 faded lines. Divergent waves can execute both paths. Counts cannot predict instruction latency, occupancy or frame time.

### Core integration and rollback

1. In a separate admitted authoring session with exclusive asset ownership, place the project root on Python's import path. Import `Trial` from `Tools.Performance.Canopy.Sprays` and `player_launched` from `GenesisPlayer`. Call `Trial.derive(unreal, "bark", player_launched)` only for the selected non-control arm. This explicit step duplicates two assets under `/Game/UnwrittenLands/Performance/Canopy`. Existing targets block the operation. Inspect overrides and shader compilation before opening the timed session. Leave partial candidates for Core review on failure. Do not save the map.
2. Review the printed Companion diff in a disposable unattended editor. Use 054's ordinary paired Tempest command without ReachAudit, CloudMips, CreekFlowPair or CreekLensPair. Keep the existing Companion invocation and GPUMem collection. Append exactly one `-SpraysArm=control` or `-SpraysArm=bark`. The latter changes only the temporary spruce override. Verify the active batch count, mesh, dynamic parent and authored distance in both worlds at join and after STOP. Existing yield and quit paths stay intact. A successful trial requires both receipts, a complete matched route and no fallback warnings. Treat the last row as an edge pending actual STOP timing.
3. Repeat at least three alternating warm pairs per selected arm. Inspect GPU, frame tails, Nanite visibility and material passes, shadows, shader readiness and budget independently. Keep visualization separate. Review backlight, silhouettes and coverage at fine/group fade boundaries, turns across 85 and 135 m, elevated views, wind reversals, previous-frame motion and shadows through storms and night. Drop any losing arm. To revert, omit the hook and switches, discard unsaved preview changes and retain the original MI_NaniteNeedles. No shared script, map, material or package changed in this return.

### Culling and shadow limits

The saved Windward motion distance was 145 m. Horizon.h defaults to zero and Island.cpp clamps the property, sets centimeters on the HISM and expands bounds by 1.55. UE 5.9 Nanite tests transformed 3D bounds against a view-dependent threshold. View distance scaling, always-evaluate behavior and VSM clipmaps matter. The material instead measures horizontal root distance. Do not assume a 10 m band of WPO execution or any reduction in cache invalidations. Inspect EvaluateWPO and Nanite Mask separately.

For a separate pressure diagnostic use one `-csvCategories=GPUMem,VSM` argument with `-csvGpuStats`. Review signed free pages, requested versus newly allocated pages, static/dynamic caches, invalidations and warning logs. The installed VirtualShadowMapPrintStats.usf writes extra hardware/software cluster totals without advancing its index while VirtualShadowMapCacheManager.cpp consumes a flat sequence. Exclude the sequence from NANITE_TRIANGLES onward pending independent validation, including WPO and overflow fields. Delayed scene-wide feedback cannot attribute pages to this grove.

## 055 · Facets compatibility

**PASS** for the print-only diff against [055](https://github.com/Kgray44/The-Unwritten-Lands/commit/98bedba4afa19b7c0a275a68fa1017dc2719ff72), the prior two source versions and the three original hydrated fir assets. The latest Companion adds the creek material assertion under the optional lens selector. The fir command rejects FacetSaved along with the lens and flow controls. Keep the default map material untouched. **NOT RUN** for a live trial or any material win.

## 056 · Require the correct population for both PIE worlds

Core 056 `1f650b7` changes the default geometry, count and grass handling. Select the expected recipe from the reviewed Companion source. V4 keeps 7,342 trees per world. V5 requires 7,357. The join and finish checks still require both actual parent materials and authored 145 m distance. Abort on map mismatch. Reject the outlet diagnostic, stone, classic coast, creek and lighting selectors in this isolated trial. Unmodified saved materials apply to each version's own control.

**PASS** for eight tests, both generated scripts and original hydrated assets. **NOT RUN** for actual 056 camera or canopy parameters, runtime trial, VSM or speed. Compare each arm within a single recipe. Never infer a shader gain across the map change. Remove the optional hook and selector to roll back.

## 057 · Isolate editor overrides

At `552d4c0`, Companion can set M_FieldGrass before fir preparation. Its clearance rule affects planting. Guard mixed grass or creek material requests before the first control and also reject meadow diagnostic switches at selector validation. The new source still requires 7,357 firs per world. **PASS** for eight offline tests, three temporary dry applications (branch, 056, 057), fifteen command guard simulations and the three original hydrated asset hashes. **NOT RUN** for editor execution, vertex motion, GPU timing or VSM pressure. No editor writes from this return.

## 058 · Keep grass visible during canopy trials

The paired script at `78e590a` toggles both worlds' grass visibility on a dedicated diagnostic. Reject mixed fir / meadow visibility flags before the editor can change scene state. **PASS** for eight tests, four script checks through 058, 28 command simulations and original asset hashes. **NOT RUN** for rendered or visible quality. Keep stock grass, camera, light and weather settings for each future fir arm.

## 059 · Two profile stops

Core `d1d6960` adds a separate steady meadow stop. The guard rejects all three meadow selectors before any island override. The finish check belongs immediately after the ordinary local controller stop. **PASS** for eight tests, pinned dry runs on 057–059 and the local source asset hashes. **NOT RUN** for material creation, UE performance or visual acceptance. Leave the print-only trial out of ordinary play.

## 065 · Companion foam check

**PASS** for eight isolated checks with Core `b0f7d54`. The only Companion delta adds the joined foam reading with each outlet lens. The optional v5 fir hook preserves the complete creek-lens function including runoff and material controls. No fir asset or camera change. **NOT RUN** for paired rendering and motion. Omit the trial hook to roll back.

## 069 · Preserve ordinary paired timing

**PASS** for eight checks each with `1a444b3` and the new Companion code on `5c04e32`. The v5 observer preserves the two-callback control and the original controller stop. It rejects both -SettlePair and -ClassicWalker ahead of any trial edits. This comparison still omits the bank sweep. It cannot stand in for the settled Host route. **NOT RUN** for native material derivation, GPU time or quality. Keep the optional hook out of production.
