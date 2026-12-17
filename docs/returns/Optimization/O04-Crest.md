# O04 · Skip a crest with no local jet

Optimization branch `codex/optimization-crest-support` against Core `4be7f60`. No actual asset changes. The CPU already returns the wave when local jet is zero. In the generated vertex shader, the outer rate test still runs both crest sines across the entire active swash band whenever the river flows.

## Separate candidates

* **crest** leaves the original jet calculation and branches only around the two-sine crest at exact zero. Never threshold small positive values or test seam alone. At jet one the first sine still contributes.
* **extent** instead uses one padded rectangle in the same projected coordinates. Width is bounded by (2.1 + 1.8) × (1 + .45) = 5.655 m. Support ends at 1.35 widths, at most 7.63425 m across, and outside −8 to +20 m along. Use 7.65 m and −8.01 to +20.01 m. Keep the full calculation inside. A dry-width bound loses wet flow.

Both preserve outer depth and rate gates, swash, the independent tidal shift, the whole foam and rain paths and physical queries. The trial intentionally leaves pixel shading unchanged. Use finite project inputs only. A later change in support must be reviewed anew.

## Evidence

**PASS** for 062 package digests, both complete WPO expressions, exact undo and four offline tests. The deterministic NumPy float32 support model covered 2,054,277 cases, including adjacent boundary values, saturated runoff and three phase samples. Both arms preserved numerical displacement. 630,311 zero sign differences across both arms prevent a bitwise claim. The deliberately narrow 5.27 m control clipped a live jet. Of the selected inputs, 1,521,495 skipped the crest under the exact check and 994,356 fell outside the rectangle. This synthetic distribution does not represent submitted geometry.

Windows SDK 10.0.26100.0 DXC, standalone vs_6_6, HLSL 2021, O3. Counts below include branches and phi nodes. Use the longest active-rate path with tidal shift for outlet. The extent condition has two early exits.

| Expression | Control | Exact skip / active | Extent skip / active |
|---|---:|---:|---:|
| Surf | 390 | 368 / 392 | 310–316 / 396 |
| Outlet | 256 | 234 / 258 | 176–182 / 262 |

The skip paths removed two sine operations. Surf skipped 5.6% or 19.0–20.5% of these intermediate statements at the cost of 0.5% or 1.5% more on the full path. Divergence, compiler lowering and actual path frequency can erase or reverse the saving. **NOT RUN** for UE permutations, live visuals, actual frame or GPU savings.

## Reproduce

Use the two reviewed native packages already present in a Core checkout, with no reimport. Repeat the outlet commands using `surf` and M_RiverSurf. The first command group needs no engine, compiler or hydrated assets.

```powershell
python -B -m unittest Tools.Performance.Ocean.Crest.TestCrest
python -B -m Tools.Performance.Ocean.Crest.Support
python -B -m Tools.Performance.Ocean.Crest.Crest outlet $outlet crest
python -B -m Tools.Performance.Ocean.Crest.Crest outlet $outlet extent
python -B -m Tools.Performance.Ocean.Crest.Inspect $dxc outlet $outlet
```

## Core trial

If admitted, start with the exact arm on isolated duplicates of both materials. Record active graph hashes, rate and coefficients. Repeat enabled and zero controls in alternating order, including the 062 Jet phases 26.0, 28.1 and 30.2 s. The existing six paired stills change both ocean foam and displacement, preserve creek flow and always show enabled first. They cannot validate these trials. Compare moving wet boundaries, troughs, foot contact, glints and the independent tidal shift. Check silhouette with fixed view and history controls, then time the same fixed Tempest route without screenshots. Measure water and depth passes separately, retain whole-frame tails and add extent only as its own arm. Core owns asset authoring. Roll back by keeping the original saved materials and omitting the proposals.

## 063 and 064 · Foam revision

**PASS** for the 66,728-byte river surf package on `24200f9` and `ec337fb`. Its full SHA-256 is pinned separately. The normalized displacement expression is byte-identical to the 062 version. Both hydrated packages passed extraction and the new package was rejected in the outlet role. Five unit checks passed including refusal of a same-size replacement. The 064 mouth spray change does not modify this asset. The existing isolated displacement experiment still applies. **NOT RUN** for rendered comparison or cost on the new surface. Retain the original graph for rollback.

## 065 · Fitted foam edge

**PASS** on `b0f7d54` for six tests and the 67,664-byte hydrated river surf asset. The full digest, two OutletFoamJoin occurrences and one overRiver expression match. Its extracted displacement is identical to the 062 and 063/064 packages. Keep the .94 color control, BeachUV.y and RiverMouth.b unchanged. **NOT RUN** for the proposed displacement branches in the engine. Roll back by retaining stock displacement.
