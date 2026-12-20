# Which bone moves each patch of the coat?

An optional addition to [BrushPigment](BrushPigment.md) and the unapproved
draft check, on the registered 454 trial only. A good palette and bone
hierarchy still allow the ears or paws to be weighted to the wrong side.
Use the existing readable single LOD and section. No geometry writes,
extra animation evaluations, per-frame overhead, runtime load, package or
approval flag. No new Data Asset or derivative.

## Core check

* Add `-WarrenWeightAudit` to the admitted StageBrushWalk coat draft.
  The existing Genesis.CheckBrushDraft command checks the same 21 roles
  and calls Coat once on the unapproved study. Require WILDS_COAT and then
  WILDS_SKIN at generation zero, followed by WILDS_DRAFT resources=1.
* If a reviewed body is separately approved, use `-WarrenWeightAudit` with
  `-WarrenCoatAudit -WarrenRig` in both existing private G/H processes. The
  added CPU read is once before first submission per visit. Failure on the
  explicitly requested check leaves the original animal visible. Inspect
  the four paws, ears, crouch, interrupted pivot and tail while moving.
* Use the matching approved, unaltered BrushWalk-147.glb as GLB below.
  Run `python -B Tests/Wildlife/BrushWeights.py GLB --draft EDITOR_LOG`.
  Use `--logs FIRST_LOG RESTART_LOG` for a separately approved run. Both
  flags together require equal top-level metadata across all four receipts.
  Keep the original support, colour, pose, saved identity and withdrawal
  readers on the same actual logs. Neither this nor the original colour
  audit establishes a rendered result.

## Offline outcome

`python -B Tests/Wildlife/BrushWeights.py GLB` passed on the exact exported
source. There are 1500 rigid sites and 160 blended sites with five different
weight pairs. All are exact hundredths before floating-point packing.
The test permutes skeleton and section tables, adds seam duplicates,
reverses joint order and checks both 8-bit and 16-bit packing. Maximum
single-influence errors as fractions were 0.001569 and 0.00000687.
22 corruptions and 11 protocol changes failed as intended. These include
a two-paw swap with an unchanged histogram, reversed amounts, missing
vertices, an unrecognized bone and a conflicting seam.

[FSkinWeightVertexBuffer](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FSkinWeightVertexBuffer)
exposes offsets, influence counts, precision and lookup access. The local
5.9 implementation of GetBoneWeight expands a byte to 16 bits by repeating
it. Use the render section BoneMap then resolve reference bones by name.
Ignore padding slots only when zero. At each coat grid site, require one
or two distinct positive influences and a total of 65535, then match the
sorted source pair and its first amount in hundredths. Allow up to one
8-bit step or two 16-bit steps. Reject two copies of a single site with
different native amounts. The stamp matches the canonical assignments,
not exact floating-point payloads. This is a regression check, with
position resolution inherited from Coat. No C++ compilation, UE import,
loaded CPU buffer, playback or save result from this increment.
