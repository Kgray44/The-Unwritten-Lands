# O02 · Creek node lookup trial

Optimization on `codex/optimization-channel`, against 038 `8f5d1771762353aff6ad8fc33b6c2d6b95a82604`. Core owns integration. The [generator](../../../Tools/Performance/Channel/Nodes/NodePatch.py) prints a review diff for `Source/UnwrittenLands/Creek.cpp`. No change is active in the game. The target is B11 island generation followed by B06 coast traversal and wading on Windward 1166, recipe v3, radius 512 m and relief 84 m.

## Expected effect

`BuildCreek` currently looks up all four corners of every fine cell in its temporary `Index`. Only vertices on coarse boundaries can be shared with another patch or requested by the stitching fan. The trial keeps those vertices in the same map. It stores IDs for the current patch in one scratch array allocated once for the build. In Development, `-ChannelNodes` enables the trial for 8 through 32 divisions. Every other case takes the original loop.

The first cell visits A, B, C, E. Each additional cell visits B on the first row, C on the first column and E everywhere. The remaining corners were written earlier in the same patch. Every scratch slot is overwritten before reuse, including when the patch follows a gap. Shared keys retain the first patch's range and ID. Face order, normal accumulation, stitch lookups, persistent `CreekNodes`, terrain keys and shingle code are unchanged.

For Windward, `D = ceil((512 / 128) / 0.255) = 16`. Per active patch, the lookup count drops from `4D² = 1,024` to `4D = 64`. The temporary map omits `(D−1)² = 225` interior entries. Scratch payload is 1,156 bytes at D=16 and at most 4,356 bytes at D=32, excluding allocator overhead. These are operation and payload counts. Runtime savings depend on allocation cost, cache behavior and the rest of the generation work.

## Verification

Run from the repository root. The final command checks the proposed diff in memory without applying it.

```powershell
python -B Tools/Performance/Channel/Nodes/TestNodePatch.py
python -B Tools/Performance/Channel/Nodes/NodePatch.py
python -B -c "import subprocess as s; from Tools.Performance.Channel.Nodes import NodePatch as p; s.run(['git','apply','--check','-'], input=p.generate().encode(), check=True)"
```

- **PASS** · Four [offline tests](../../../Tools/Performance/Channel/Nodes/TestNodePatch.py) run directly and as a module. The Python model compared ordered creation events, owning patches, face IDs, every edge key and lookup counts for 11 synthetic patches at each D from 8 to 32. It covered negative coordinates, gaps, holes, shared corners, L joins and grid extremes.
- **PASS** · Diff checks on 038 and the current primary checkout. The transform pins the normalized source through `BedIndices=MoveTemp(Stitched);`, requires unique anchors and rejects repeat application. A simulated newer shingle suffix survived byte-for-byte. For a combined trial, run `NodePatch.transform(text)` first, then the separately reviewed render transform.
- **NOT RUN** · UE build, startup cost, peak memory, collision, control readiness, visuals and traversal. The Python model does not execute the C++ patch. Core should compare matched stock and opted-in Development runs, including bed and water geometry, edge normals, wading and current queries, and collision on both render and dedicated-server paths. Reject any changed ID, crack, missing query or movement regression. Omit `-ChannelNodes` to restore the original walk or drop the review diff entirely.
