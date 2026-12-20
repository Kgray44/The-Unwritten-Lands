# Valley159Q waterfall cliffs

**Portable candidate for Core at `6b16133d`.** Take only [FallRock.h](../../../../Source/UnwrittenLands/Verdant/Aesthetica/FallRock.h) for the worker. C++20, no Unreal includes. [FallRockReplay.h](../../../../Tests/Verdant/Aesthetica/FallRockReplay.h) is an optional test on those same arrays. The original walk and all assets are unchanged.

## Diagnosis

`FSurveyWalk::Open` assigns `Island.TerrainMaterial` to slot 0. The actual `L_Windward` property resolves to import −52, `MI_Afterwash → M_Afterwash`. Import −56 is the separate bank material. The installed terrain master has **zero mesh texture-coordinate inputs**. Its four triangular noise layers, grain, loose details and surface derivatives share `uv = p.xy + p.z * (.14, −.19)` in world metres. Neither rewriting the survey's quarter-scale UV0 nor moving the signed height in UV1 can reorient that plane. Its area on a unit surface is proportional to `abs(Nz − .14 Nx + .19 Ny)`, which can reach zero. Changing a tangent would alter illumination without curing the colour field.

The 1280 × 720 Q route opened the falls and returned on all three seeds. Image gradient ratios are the square root of the eigenvalue ratio of the clipped two-axis luminance gradient tensor in two fixed rectangles. They measure directional structure, including perspective and shading. They do not measure texel stretch directly.

| Q shot | Seed | Ground | Drop m | Wall / nearby rock |
|---|---:|---|---:|---:|
| 16 | 232 | `99a651677a7bd471` | 10.145 | 6.028 / 1.672 |
| 34 | 204 | `0a58ac216a7ca09f` | 9.332 | 3.686 / 1.518 |
| 53 | 17437 | `53b7023109ae0839` | 8.975 | 1.659 / 1.216 |

## One reversible trial

Use the existing `/Game/UnwrittenLands/Verdant/Aesthetica/F4B/MI_Bedrock.MI_Bedrock` on a disjoint third visual section. Its parent `F4B/M_Bedrock` already uses smooth normal weights and explicit gradients for two 1.28 m rock projections. Retain the F1 `T_Gneiss` and `T_Duff` Base, Normal and ORH dependencies. Verify the exact pinned parents on the game thread. Skip the trial on missing, modified or unavailable assets. No changes to the map, island property, water material, shader, scene lighting, render settings or tree generation. Rock albedo, local AO, roughness and mapped normal deliberately change.

1. In `UI/WayfinderII/SurveyWalk.h` use a default-off Core switch captured before dispatch. At the end of `FSurveyRelief::Prepare`, after the water indices, before the final `Current()` check, borrow the original buffers. Keep the plan and the new noncolliding section with that relief only. No UObject on the worker.

```cpp
// Namespace scope
namespace FR = Verdant::Aesthetica::FallRock;
// FSurveyRelief members
std::optional<FR::Partition> Projection;
FProcMeshSection Wall;

// Inside the opted-in worker path
const auto Read = [&](uint32 i) {
    const auto& p=Rock.ProcVertexBuffer[i];
    return FR::Sample{p.Position.X,p.Position.Y,p.Position.Z,p.Normal.Z,
                      p.Color.G,p.Color.B,p.Color.A,Flooded[i]!=0};
};
const std::span<const uint32> order(Index.GetData(),size_t(Index.Num()));
Projection=FR::Build(Rock.ProcVertexBuffer.Num(),order,Read,Current);
if (Projection)
{
    const auto& plan=*Projection;
    Wall.ProcVertexBuffer.Reserve(int32(plan.Vertices.size()));
    for (const auto copy:plan.Vertices)
    {
        auto v=Rock.ProcVertexBuffer[copy.Original];
        v.UV1=FVector2D(0.,copy.BankY);
        Wall.SectionLocalBox+=v.Position;
        Wall.ProcVertexBuffer.Add(v);
    }
    Wall.ProcIndexBuffer.Append(plan.Cliff.data(),int32(plan.Cliff.size()));
    Wall.bEnableCollision=false;
}
```

2. On a successful plan and material match, in `Open`, after setting the original sections and **before registration**, set material 2 and `SetProcMeshSection(2,Shape.Wall)`. Reacquire `Mesh->GetProcMeshSection(0)` after that call. UE 5.9 copies the structure in `SetProcMeshSection` and adding sections can invalidate earlier pointers. On this unregistered, collision-disabled copy only, `ProcIndexBuffer.Reset()` and `Append(plan.Plain.data(),int32(plan.Plain.size()))`. Keep its entire vertex buffer and containing bounds. Never modify `Shape.Rock`. No overlaid triangles. If preflight fails, install the stock two sections. On a partial installation failure discard the transient visit. Do not continue with two copies of any face.
3. Pass `const FR::Partition* Projected` as the last member of `FContact` for **both** Approach and Dry, pointing into the retained shape only on a successful split. Null otherwise. Require registered section 2 in `Current` when projected. In `Read`, keep `I=Map.Grid.Offset(X,Y,Step)`. Replace only the rendered section and index lookup.

```cpp
if (I<0) return {};
FR::Address draw{0,uint32(I)};
if (Projected)
{
    const auto where=Projected->Locate(I);
    if (!where) return {};
    draw=*where;
}
const auto* Rock=Mesh.GetProcMeshSection(draw.Section);
if (!Rock || !Rock->ProcIndexBuffer.IsValidIndex(draw.First+2)) return {};
// In the existing J loop use Rock->ProcIndexBuffer[draw.First+J].
```

Keep the original position, ordinal, local piece, hit and clearance checks. `FBed::Register`, `FContact::Bound`, `Grid.Base`, `Stage`, `Shape.Water`, slot 1 depth and host UV1 still use the unmodified original arrays. The lookup does not authorize a new walkable face. Withdraw by closing the transient visit and preparing without the switch.

## Edge and cost checks

Only a complete six-face ring of dry 1 m rock above 7.1 m can activate. The active centre fades between smooth normal Z .50 and .75. A fan, sand, flood, open edge or packed G−B above 4 vetoes the affected centre. A face moves if any corner is active, so every vertex common to both sections has zero effect on the rock side. Packed 4/255 is below the .017 turf threshold. The six shared appearance overrides match. On the extra render copies only, BankUV.x is zero. Negative elevation there would create false gravel under the original nonlinear warp. Rim BankUV.y is exactly 21/8192, above the .0025 cliff cutoff and below .01 soak. No duff, gravel or cliff contribution survives at the seam. Check this analytic continuity in motion before adoption.

One extra visual section, no extra rendered triangles. Up to 24,576 copied vertices and 49,152 moved triangles, otherwise stock. Additional plan index payload is four bytes per original index, plus four bytes per moved triangle and eight per copy. The Q largest mesh has 441,736 faces, giving 5,300,832 bytes of indices before vector capacity, temporary node storage and Unreal copies. Binary search only on registered face lookup. At full detail one or two active projections cost three or six additional logical texture reads on cliff pixels. Existing distance fade may soften the wall. Thin or mixed strips may remain stock.

## Evidence and limits

Run `python -B Tests/Verdant/Aesthetica/FallRockProof.py <6b16133d checkout with LFS> <archive root>` with Pillow. The archive root contains `Evidence/Valley159Q.log` and `Tests/BookRoute-Valley159Q`.

**PASS** for the pinned map, graph, defaults, UV channel and image checks. Across 2,700 synthetic tangent planes (60–88° slope, every 2° heading), stretch above 3:1 occurred on 1,677 Afterwash planes and 36 F4B planes. The 95th percentiles were 38.374 and 2.523. F4B takes the worst nonzero chart across four bend derivative extremes. This sweep assumes matching smooth and geometric normals. Independent Python topology reference passed 16,896 source-to-draw lookups with four exclusion masks, shuffled face order and adjacent coarse fan.

**NOT RUN** for C++ compilation, actual Q face eligibility, installation, GPU cost and after imagery. No per-face Q export was available. On the next Core run verify `FR::Test::Replay(plan,count,order,Read,Current)` in the opted-in worker before publication. Log coverage at `Grid.Fall->Wall`, section counts and registered positions. Compare identical `SurveyWalk.py 232 204 17437` on approach, across the lip, at both banks and back in the grove, matching eyes, sun and shadows. Require the same ground digests, grove stamps, water, depths, raised view, contacts and restored exits. Retain Q53 and narrow rejected faces even if Q16 improves. No claim of correcting water-sheet geometry.
