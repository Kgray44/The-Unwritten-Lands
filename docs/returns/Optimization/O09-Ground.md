# O09 · Ground readiness and temporary storage

Optimization lead on `codex/optimization-ground` at [Core 042](https://github.com/Kgray44/The-Unwritten-Lands/commit/c8b3ec9349bd6abc8b123ef0566e8577a3235665). Both generated source patches also match [Core 043](https://github.com/Kgray44/The-Unwritten-Lands/commit/7f974b2564d25e4e562755d1a1bc71f5a7bfdd2f), which changed the Windward material. Keep the selected map and material fixed within a trial.

The [closed archive study](O10-Ground.md) found 441.96 ms inside the combined ground mesh interval in 041 packaged Development. Hashing and component registration precede this clock. Section creation, physics and soil material setup are inside it. Reducing creek work does not establish any cook saving.

## Core trial

[StagePatch](../../../Tools/Performance/Ground/StagePatch.py) generates a separate Island.cpp diff. [GroundProbe](../../../Source/UnwrittenLands/Performance/Ground/GroundProbe.h) holds no references after the build. Keep the 257² coarse prefix, material selection on Bed, registration order, GeometryKey and synchronous collision in place. The rendered sections keep every stream on the existing procedural components. The optional [creek layout](O02-Ground.md) can be reviewed independently. No production files, callbacks, map, camera, launcher, package worker or settings are changed here.

- **No switches** uses existing storage lifetimes in the proposed file. Keep an unpatched control as well. The presence of checks and the extracted helper may still have a cost.
- **-GroundStage** fills WaterP and Depth after the ground section has copied the input and the soil material has been selected. Coarse position coordinates and the negative of SignedUV.X reproduce the original double inputs. Row order, horizon stretch and shoreline subdivision stay intact. The transient ground arrays are emptied before ocean work. Ocean inputs are emptied after the sea log. P survives Populate. Never release GroundPoints or GroundFaces through an alias, since these may refer to P or Triangles in earlier worlds and no-creek cases.
- **-GroundVerify** separately hashes post-conversion ground and sea streams, including every vertex in order, packed colours, normals, tangents, all UVs, bounds and every index. Collision flag and visibility must match the role. SHA-1 is a local equality diagnostic. Require the existing terrain key, floor and water results, actual movement and independent visual checks too. Do not infer equality of cooked shapes or pixels from these keys. Verification excludes timing.
- **-GroundAudit** separately reports elapsed hash, registration, section and material times. Section includes the synchronous PMC work and colour conversion. Three snapshots cover allocated array bytes owned by the caller at entry into ground and ocean section creation and before Populate. They exclude the component buffers, engine, creek locals, rendering, collision and allocator bookkeeping. Compare total island time as well as the phases. Stage moves ocean work across a timing boundary. The largest snapshot is not peak process memory.
- **-GroundLayout** requires the separate GroundPatch diff. In audit or verification, require the active record with 263 cells, 68,465 refined points, 132 deferred fans and 802,788 indices on this reference. Reject a missing or fallback record.

UE 5.9.0 CL 61469031 exposes the PMC UpdateCollision cycle scope inside CreateMeshSection. The call covers body preparation, invalidation, CreatePhysicsMeshes and RecreatePhysicsState. The latter two are separate activities. BodySetup.cpp around 422–461 can select stored data or a runtime cook. Use a separate Development trace with CPU, frame and bookmark channels and named stat events. Inspect GenesisGroundRegister and GenesisGroundSection, BodySetupDDCFetch, FChaosDerivedDataCooker::Build, UBodySetup::GetCookInfo and physics state creation when present. A fetch is not proof of a hit. Neither a missing scope nor an editor result establishes the packaged path. Exact Chaos cooking time remains unavailable here.

Body state encodes the created bit (1) and valid bit (2). The reader expects −1 for preview and 3 following game section creation. This diagnostic never changes Ready or admits a pawn. Retain the successful Landing surface trace, capsule fit, actual possession, walkable movement base, grounded travel and wet crossing as independent checks. Confirm B13 with separate endpoints. A valid physics body alone cannot qualify safe control.

## Checks and rollback

**PASS** for the [detached replay](../../../Tools/Performance/Ground/StageReplay.py). It extracts both original and proposed terrain and sea loops and uses the actual TerrainHeight and ShoreGrid helpers. Five fields include Windward, seed 109, radius and relief extremes and a fractional case. Versions 1–3, depths 0/5/12 m, off and on gave 90 exact comparisons. Across the 45 deferred cases 3,531,857 ocean vertices and 7,017,544 triangles matched including positions, UV streams, depth colours, indices, coarse positions and terrain digest. Windward retained 81,192 sea vertices and 161,358 triangles. Delaying two preallocated streams removes 2,641,960 bytes of element payload from the ground phase with Win64 double vectors. Actual memory high-water change and timing are unmeasured. This harness does not simulate the engine, collision or movement.

Use the same x64 shell and private scratch as the O02 replay.

```powershell
python -B -m Tools.Performance.Ground.StagePatch
python -B -m Tools.Performance.Ground.StageReplay | Set-Content "$scratch/StageReplay.cpp" -Encoding utf8
cl.exe /nologo /std:c++20 /O2 /Ob2 /fp:precise /W4 /WX /EHsc /permissive- /utf-8 /ISource/UnwrittenLands "/Fo$scratch/StageReplay.obj" "/Fe$scratch/StageReplay.exe" "$scratch/StageReplay.cpp"
& "$scratch/StageReplay.exe"
python -B -m unittest Tools.Performance.Ground.TestStage
python -B -m Tools.Performance.Ground.Archive.Ground --mode verify $baseLog $candidateLog
python -B -m Tools.Performance.Ground.Archive.Ground --mode audit $timingLog
```

**NOT RUN** for new native records, matched rendering, memory pressure or movement acceptance. The reader tests use synthetic records for new fields. Match roles, executable revision, resolution, settings, cache state and material on each side. Run baseline, layout only, staging only and combined. Verify first, time separately with at least three alternating pairs under quiet admission. Remove trial switches and rebuild the transient world for rollback. Removing the two review diffs and helper headers restores original source.
