# O02 and O04 · Creek generation and surface submission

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
