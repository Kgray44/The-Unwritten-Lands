# O02 and O04 · Creek generation and surface submission

**Update for [Core 041](https://github.com/Kgray44/The-Unwritten-Lands/commit/3ff46753f1df69c40dd4c4bdb8648bf02a8fd3d5)**. Core adopted its own version of node reuse on main. Do not apply the earlier node proposal again. Flow compaction remains off. Use the [integrated replay](#integrated-replay) and [editor observations](O10-Channel.md#core-041-integration). Earlier advice below refers to the original proposal.

Optimization lead on `codex/optimization-channel`, Core 038 `8f5d177`, also checked against [039](https://github.com/Kgray44/The-Unwritten-Lands/commit/9b4275f84237667b078728dcb4fcc4a44738f4b8). No production edits. [Build evidence](O10-Channel.md) at `a9652a6` puts the 038 host creek phase at 64.69 ms inside 89.98 ms of sampling. This includes more than mesh assembly. [Node lookup](O02-ChannelNodes.md) at `3dc6c06` and [water fidelity](O04-ChannelFidelity.md) cover independent decisions.

**Try the node walk first.** Keep the water change experimental. Core retains the shared implementation, review and publication.

## What changed

The original dry bank and creek bed still need every mathematical vertex. Only Flow, the noncolliding transient water section, can omit vertices unused by any water triangle. [PackFlow](../../../Source/UnwrittenLands/Performance/Channel/FlowLayout.h) retains every referenced point and up to six additional axis extremes, preserving the box used by the procedural component. Stable relocation moves positions, normal sums, UVs and colours together before the existing normalization and tangent code. It preserves face order and every original corner, including dry vertices in wet triangles. Original node count stays in GENESIS_CREEK.

The temporary mapping uses four bytes per original point up to 1,048,576 points (4 MiB of elements). The 038 Windward case uses 273,860 bytes. Other cases fall back on out-of-range counts, inconsistent stream sizes, invalid triangle references or nonfinite attributes. The scratch array dies before tangent generation. Shrinking does not reallocate the four staging arrays. Do not assume a corresponding reduction in peak process memory. No change to full bed arrays, geometry key, persistent maps or authoritative queries.

## Detached results

[ReplaySource](../../../Tools/Performance/Channel/ReplaySource.py) extracts both real mesh loops from Creek.cpp. [ChannelReplay](../../../Tools/Performance/Channel/ChannelReplay.cpp) runs them against identical v3 TerrainHeight, TraceCreek and Rill inputs. The test uses checked standard containers, independent vector operations and sentinel coarse colours, tangents and normals. It stops before component creation. This tests relative equivalence, with no claim of absolute UE bit identity.

**PASS** for 21 comparisons on 13 courses out of 25 recipes. Twelve had no course and were excluded from mesh totals. Across one tidal case per course, 855,789 original water positions became 133,530 (−84.4%). All 735,792 indexed corners matched in order with identical input attributes after remapping. All 3,411,792 ground triangles, points, stitches, bank and mouth data, normal and tangent streams, current samples and render bounds matched the control. Windward also exercised the disabled and individual options, a render-disabled branch, nontidal UV path, preview, custom material and client fallback. These are CPU simulations. The synthetic nontidal case checks the alternative UV math with the same test material name.

| Windward measure | Original | Combined |
|---|---:|---:|
| Temporary node lookups | 269,312 | 16,832 |
| Temporary map keys | 68,465 | 9,290 |
| Checked stitch lookups | 2,130 | 2,130 |
| Ground triangles | 267,596 | 267,596 |
| Water vertices passed toward section creation | 68,465 | 11,779 |
| Water triangles | 21,505 | 21,505 |

The 11,774 referenced points require five additional bound witnesses here. Vertex input falls 82.8%. Raster area, triangle count and expected draw count stay the same. No demonstrated FPS gain.

## CPU pilot

Measured the extracted mesh loops on prebuilt Windward terrain, excluding route tracing, coarse terrain initialization, comparison, UE registration, GPU work and collision cooking. MSVC x64 C++20 /O2 /Ob2 /fp:precise, idle process priority. One warm-up per condition, then ten interleaved rounds with rotated order and its reverse. Each condition occupies each position twice. A resident editor and a compiler were present at both endpoints. No matched power or thermal controls. All measured outputs were checked.

| Variant | Median ms | Min–max ms | Median paired saving vs original ms | Faster rounds |
|---|---:|---:|---:|---:|
| Original | 90.468 | 85.876–94.831 | — | — |
| Candidate, both off | 88.763 | 77.816–105.609 | −0.834 | 5/10 |
| Node walk | 60.643 | 52.670–65.277 | 30.959 | 10/10 |
| Water only | 94.208 | 87.772–109.135 | −2.896 | 1/10 |
| Both | 58.116 | 54.696–61.537 | 32.429 | 10/10 |

The node-only median was 29.825 ms lower (33.0%) than original in this harness. Hashing, allocation, assertion overhead and map implementation differ materially from UE. Do not project the percentage onto the game. **FAIL** for a reliable water-only CPU saving. Adding water compaction to the node walk was faster in 7/10 rounds, with paired changes from a 6.070 ms loss to a 4.359 ms saving. Keep it off unless measured submission and memory benefits justify it.

## Reproduce

Run at the project root using a private preflighted scratch directory in x64 Developer PowerShell.

```powershell
python -B -m unittest Tools.Performance.Channel.Builds.TestBuildCosts Tools.Performance.Channel.Nodes.TestNodePatch Tools.Performance.Channel.TestFlowPatch
python -B -m Tools.Performance.Channel.ReplaySource | Set-Content "$scratch/ChannelWork.inl" -Encoding ascii
cl.exe /nologo /std:c++20 /O2 /Ob2 /fp:precise /W4 /WX /EHsc /permissive- "/I$scratch" "/Fo$scratch/Channel.obj" "/Fe$scratch/Channel.exe" Tools/Performance/Channel/ChannelReplay.cpp
& "$scratch/Channel.exe"
& "$scratch/Channel.exe" --time
python -B -m Tools.Performance.Channel.FlowPatch --nodes --audit | git apply --check -
```

**PASS** for 12 Python tests and dry application of the independent and combined proposals to both versions. The two source revisions generate identical detached loops. The 039 shingle wear override remains intact.

## Core trial and rollback

The node-only patch is self-contained. For the combined trial, take both headers from Source/UnwrittenLands/Performance/Channel and review one generated Creek.cpp diff using `--nodes --audit`. Avoid stacking separate generators. The command above checks applicability only. For a different checkout use `--root`. No game behavior changes by checking out this return.

- Development `-ChannelNodes` enables the edge cache. `-ChannelFlow` independently enables compaction for a standalone game world at the reviewed M_CreekWake asset path. Check actual authored content with Fidelity before using it. The path guard cannot detect a local material edit. Never use the paired session as evidence of Flow activation.
- Use separate `-ChannelVerify` controls and candidates on the same recipe, build, platform and camera route. Match GENESIS_CHANNEL_CHECK ground and water digests, nodes and index count. The ground digest matches the input to the existing geometry key. Water hashes the actual procedural section's local box and ordered positions, normals, signed tangents, packed colours and four UV sets. Reject an invalid or missing digest. Require the expected map and submission counts for each arm. The hash is a local equality diagnostic, with no security purpose.
- Verification overrides timing. Measure separately with `-ChannelAudit` and no screenshots. Compare at least three matched alternating builds per condition. GENESIS_CHANNEL_COST separates the lattice walk, stitching, ground normal finish, remap, tangents, component setup and synchronous section creation. These intervals stop before material assignment and shingle work. Keep the inclusive creek and whole island clocks separate. Measure deferred rendering and collision readiness independently.
- **NOT RUN** for module linking, actual channel logs, cooked output, native timings, movement and visual acceptance. Follow the [fidelity checks](O04-ChannelFidelity.md) before considering a default. Disable flags and rebuild the transient island to roll back. Revert only the Creek.cpp changes and the two headers for source rollback, preserving newer shingle edits.

## Integrated replay

The Core change uses a shared helper and one scratch array per build. It always applies to the v3 creek, with no runtime flag. Bounds and first-visit checks found no missing perimeter keys. Windward uses D=16 and a scratch payload of 1,156 bytes. The D=32 maximum is 4,356 bytes. This is element payload. TMap allocator calls and resident memory remain unmeasured. The source uses int for the helper pointer and int32 for array elements on Win64. Verify the alias before a platform change.

**PASS** for 15 tests including a source-drift check and the two pinned commits. [ReplaySource](../../../Tools/Performance/Channel/ReplaySource.py) with `--core` reads local Git objects for 040 `10c4071` and 041 `3ff4675`, verifies the shared shingle code, isolates the only Rill header change and compiles both actual loops, including the new helper. In the earlier reproduction command add `--core` after the Python module name, use an empty scratch directory and compile with the same flags. A shallow checkout missing either revision must acquire those objects before this comparison. The historical proposal remains the default replay.

**PASS** for both x64 MSVC C++20 /O2 /W4 /WX replays. Core matched 52 comparisons across 13 courses and all render and tide combinations. Twelve other recipes had no creek. One tidal render per course matched all 855,789 water points, 735,792 ordered corners and 3,411,792 ground triangles, including the original attributes and bounds. The other replay still passes all 21 proposal comparisons. Each checked all 16,917 accepted shingle placement inputs in order, including 1,517 at Windward. Both versions use the same ScatterShingle dimensions and heading. Each original floor lookup produced the same acceptance, height and up vector. UE mesh bounds and quaternion application are outside the detached check.

Ten alternating warm CPU pairs with the integrated helper on Windward showed median 117.771 → 77.919 ms (−39.853 ms, −33.8%). The unrounded paired savings ranged from 28.419 to 108.375 ms with a median 41.018 ms and 10/10 positive. The ranges were 111.184–193.080 and 71.604–84.705 ms. This pilot used the first 15-comparison harness before expanding nontidal and nonrendered coverage to 52. The timed path was unchanged. The executable completed all 20 checked intervals with exit zero. A trailing process inventory returned a nonzero shell status for absent process names. A compiler and resident editor were present at both ends. Do not substitute these timings for [Core's logged intervals](O10-Channel.md#core-041-integration).

### Native follow-up

Use `python -B -m Tools.Performance.Channel.FlowPatch --observe-only --root $reviewedRoot` on each clean 040 and 041 source set. It only prints a diff. It requires the reviewed Creek.cpp, excludes both optional algorithms and rejects `--nodes` and `--audit`. Supply the reviewed FlowProbe.h during Core integration. Keep CoastShingle.h, the boulder mesh and material revisions matched. For verification, `-ChannelVerify` adds a separate GENESIS_CHANNEL_STONES digest of ordered translation, quaternion and scale before AddInstances. Compare the counts and all three digests, reject missing or invalid records, and require the expected temporary index counts and scratch lengths. For independent timings use `-ChannelAudit` alone. Remap stays zero. Do not interpret the verification pass as a timing run.

**NOT RUN** for new in-engine verification digests, controlled timing or visual acceptance by this track. Roll back the probes by discarding the generated diff and helper header. The original node trial, optional water trial and offline replay are separate. If a regression reaches main, Core can restore the pre-041 walk and remove the RillPatch helper and corresponding test while retaining newer unrelated work.
