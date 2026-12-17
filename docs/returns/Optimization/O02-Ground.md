# O02 · Assemble the refined ground index buffer once

Optimization lead, `codex/optimization-ground`, source [Core 042](https://github.com/Kgray44/The-Unwritten-Lands/commit/c8b3ec9349bd6abc8b123ef0566e8577a3235665). The [B11 observations](O10-Ground.md) include creek creation inside sampling. This trial builds on the integrated 041 node walk. It does not target the later collision cook, water submission or shader work.

## Change

The current walk produces an intermediate buffer for every ground triangle. It then traverses it, looks up each coarse triangle's neighbours and copies every fine and ordinary triangle into a second buffer. Only the uncut triangles that share an edge with a refined patch need special handling.

[BedLayout](../../../Source/UnwrittenLands/Performance/Ground/BedLayout.h) uses a zeroed byte per coarse vertex to mark patches, incident edges and distinct corners while collecting the existing regions. It counts shared edges and vertices and reserves final array capacities. The original coarse traversal writes final indices in order. When a coarse triangle needs a centroid fan, it reserves exactly that many index slots. After the fine vertices exist the original interpolation and edge code fills those slots in order. Two split edges on the same triangle share one centroid. The original order of node creation, terrain normals, tangent accumulation, water maps, UVs, bank colours, face IDs, shingle and collision keys remains intact.

Only the generated development proposal enables this path, via `-GroundLayout`. Absent flag, empty plan, grid perimeter, bad extent, unsupported subdivisions, more than 1,048,576 nodes or more than 8,388,608 indices select the original path. No live dependencies, world data, maps or editor property changes. Disable the flag and rebuild the transient world to roll back. Remove only the reviewed Creek.cpp edits and helper to revert the proposal.

## Windward v3 results

| Measurement | 042 | Layout |
|---|---:|---:|
| Region Find and Contains calls in the assembly and stitching walks | 326,628 | 263 |
| Fine node lookups / keys | 16,832 / 9,290 | 16,832 / 9,290 |
| Checked shared edge accesses | 2,130 | 2,130 |
| Final ground indices | 802,788 | 802,788 |
| Extra intermediate index payload | 3,182,424 B | 0 |
| Grid and 132 deferred fan records | 0 | 68,689 B |
| Water points / triangles | 68,465 / 21,505 | 68,465 / 21,505 |

The removed payload less the new scratch is 3,113,735 bytes (2.97 MiB). The 99.92% reduction in region probes excludes map population. These are logical counts. Allocator slack, TMap rehashes, UObject storage, peak commit, GPU use and cook costs are unmeasured. Earlier reservations can shift the peak. No reduction in authoritative data or on-screen density.

**PASS** for x64 MSVC C++20 /O2 /W4 /WX. [LayoutTest](../../../Tools/Performance/Ground/LayoutTest.cpp) checked 75 layouts at D=8–32, plus rejection limits. [GroundReplay](../../../Tools/Performance/Ground/GroundReplay.py) compared the actual extracted loops on 25 recipes, 13 with a course. All 156 comparisons matched across both tide and render states, including disabled and partial-plan fallback. One rendered tidal case per course matched 3,411,792 ground triangles, 735,792 ordered water corners, 855,789 water vertices, 16,564 accepted stone fit inputs and both water maps. Windward accounted for 1,507 stone fits. These tests use standard-library stand-ins and sentinel coarse attributes. They stop before UE component creation. A separate MSVC /Zs check passed against local UE 5.9 Development Editor headers.

A CPU pilot before the extra synthetic fallback condition used a prebuilt Windward field, one warm-up per condition and ten alternating pairs. The same input assertions ran outside each timed region. Median 50.033 → 38.601 ms (−11.432 ms, −22.85%). Ranges 41.777–58.305 and 31.848–47.018 ms. All ten pairs favoured the proposal, with median paired saving 13.020 ms and spread 1.135–18.813 ms. Times fell over the series. A resident editor was present at both ends and power and clocks were uncontrolled. The harness includes temporary container destruction. Do not project this delta onto GENESIS_CREEK, loading or FPS.

## Reproduce and qualify

From this checkout in an x64 developer shell with a fresh private scratch directory, both checks use a single process per step. The replay reuses two test fixture blobs from [PR 13](https://github.com/Kgray44/The-Unwritten-Lands/pull/13) at `1f70082e6325f54dd55fb41ef66f0647dfe4b2b2`. Keep that Git history available locally. No automatic fetching or shared source writes.

```powershell
python -B -m unittest Tools.Performance.Ground.TestGroundPatch Tools.Performance.Ground.Archive.TestGround
python -B -m Tools.Performance.Ground.GroundPatch
python -B -m Tools.Performance.Ground.GroundReplay | Set-Content "$scratch/GroundReplay.cpp" -Encoding utf8
cl.exe /nologo /std:c++20 /O2 /Ob2 /fp:precise /W4 /WX /EHsc /permissive- /utf-8 /ISource/UnwrittenLands "/Fo$scratch/LayoutTest.obj" "/Fe$scratch/LayoutTest.exe" Tools/Performance/Ground/LayoutTest.cpp
& "$scratch/LayoutTest.exe"
cl.exe /nologo /std:c++20 /O2 /Ob2 /fp:precise /W4 /WX /EHsc /permissive- /utf-8 /ISource/UnwrittenLands "/Fo$scratch/GroundReplay.obj" "/Fe$scratch/GroundReplay.exe" "$scratch/GroundReplay.cpp"
& "$scratch/GroundReplay.exe"
& "$scratch/GroundReplay.exe" --time
```

**NOT RUN** for a linked candidate or an in-engine comparison. Core should review the print-only patch, keep the existing shingle version fixed and check the actual physics geometry, full section attributes, wet ford, upstream and mouth, plus both movement bases and Five Faces fallback. Run three or more alternating B11 builds per role, isolate cold and warm states and record peak memory. Keep the first control and late frame measurements separate. No visual, network or startup acceptance inferred.
