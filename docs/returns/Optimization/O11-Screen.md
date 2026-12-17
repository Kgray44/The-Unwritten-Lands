# O11.2 and O11.8 · View size and authority

Optimization · `codex/optimization-region-hints` · implementation `82c027b` on Core 075 `c7e26fc`. The lead implemented the sizing probe and ran both fixtures. The visibility reviewer checked current camera sources and the governor reviewer implemented the independent player test.

## How much space could a region occupy?

The [existing plane test](../../../Source/UnwrittenLands/Performance/Perception/Relevance.h) admits a region conservatively. [ScreenBounds](../../../Source/UnwrittenLands/Performance/Perception/ScreenBounds.h) can additionally describe its projected outer rectangle. Use only for selected regions after hierarchical traversal. Keep every existing demand and engine culling decision. No per-instance loop, GPU query, streaming action or O08 setting change.

* In the proposed O00 companion, take the original game-thread world-to-clip matrix at `MeadowObserver.h` before plane normalization. Scale rows 0–2 by 100 for metre inputs. The Windows UE 5.9 convention here uses positive clip W, depth in [0,W] and a vertical flip for pixels. See installed `RHIGlobals.h` 19–22 and `Matrix.inl` 771–790.
* Expand each box by a bounded motion margin. With strictly positive W the fractional coordinate of any convex combination is a weighted average of the corner projections. Include an arithmetic margin and intersect the result with the viewport. A boundary crossing in depth, unsafe division, missing identity or no overlap yields **unknown**. A box can cover the view even when every corner is outside.
* Match a complete, stable O00 interval and its immutable sample by role, full frame and view key. Require the same session and main mono game projection. Reject cuts, changed keys or layout, captures, unsupported passes, unknown deformation, late camera changes and unbounded jitter before using an estimate. The portable join cannot detect those producer changes by itself. Use the actual raster and constrained output rectangles separately, with explicit padding in each domain. `EngineViews.h` uses a real FViewInfo at render-thread pre-render. Installed `FXRenderingUtils.cpp` 56–59 and `SceneRendering.cpp` 3619–3652, 3694–3707, 4256, 4318, 4407–4408 describe the rects. The early projection precedes temporal jitter. See `DeferredShadingRenderer.cpp` 1785, 2031 and `SceneVisibility.cpp` 5506–5509, 5997.

**PASS** [CheckScreen](../../../Tools/Performance/Perception/CheckScreen.cpp) tested 16,632 synthetic boxes with zoom, aspect changes, translated and rotated views, off-axis offsets, finite and infinite reverse Z. Of these, 9,878 yielded estimates. All 1,085,800 in-view point samples landed inside both rectangles. Other cases covered invalid layouts, subpixel, cut, depth and full-viewport bounds. MSVC x64 measured 344 bytes per camera, 48 per retained normalized bound and 32 per resolved pair, excluding optional wrappers and producer storage. No live allocation or visible pixel count was measured. Overlapping rectangles cannot be summed as coverage.

## Can another player's camera remove support?

**PASS** [CheckInterest](../../../Tools/Performance/Perception/CheckInterest.cpp) compared the [channel evaluator](../../../Source/UnwrittenLands/Performance/Perception/Channels.h) against independent sphere-to-box clamps. The 49-step split and reunion runs each covered 81 regions and four camera conditions including no camera and cuts. Authority supplied the connection masks independently.

| Players | Decisions | Remote safety only with camera present and no direct view | Interest without physical demand | Player safety without interest |
|---:|---:|---:|---:|---:|
| 1 | 15,876 | 0 | 6,392 | 68 |
| 2 | 15,876 | 106 | 6,156 | 112 |
| 3 | 15,876 | 385 | 5,916 | 416 |
| 4 | 15,876 | 631 | 5,904 | 884 |

Disconnect, slot reuse and world travel rejected stale tickets under the precondition that authority advances the serial or epoch. This fixture does not derive interest or change replication, collision, simulation or saves.

Reproduce each standalone source in bounded scratch with MSVC x64 `/std:c++20 /W4 /WX /O2 /fp:precise /EHsc /permissive-` and run its executable. The combined Python replay on 075 with #36, #37 and the isolated #39 and #40 source fixtures passed 468 current and 79 historical tests.

**NOT RUN** for UE linkage, live sizing or overhead, motion equivalence, client interest, multiplayer scaling, memory savings and packaged qualification. Core can next compare disabled versus sampled overhead and actual jitter bounds on matched paired views, then verify authoritative slot generations on real reconnects. Preserve the stock route separately. Its visibility-order reversal does not establish player re-entry. For rollback omit the three isolated files. No default call sites or content changed.
