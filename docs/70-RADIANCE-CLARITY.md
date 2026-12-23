# 70 · Clarity in motion

[Radiance](69-RADIANCE.md) · [Tests](74-RADIANCE-QUALIFICATION.md) · [Handoff](73-RADIANCE-INTEGRATION.md)

> **Residual blur.** [The corrected 168Walk capture](77-RADIANCE-III.md#motion-stays-in-scope) narrows one fault. Recheck the actual play, movie and photography paths independently. Compare rigid movement, wind deformation and camera motion with effective resolution, velocities and stop recovery. Retain user blur choices.

## Locate the fault before tuning

Recheck these entry points by symbol on the admitted UE 5.9 revision. Record differences from the [initial review](69-RADIANCE.md).

| Path or symbol | Observation to validate | Control |
| --- | --- | --- |
| Horizon.cpp, Horizon.h, WayfinderLens.cpp, WayfinderOptions.cpp | The pawn camera sets 0.12 blur with a max of 2. The explicit preference is inside a pawn-target condition. | Read the final blended view at defaults and explicit zero. A quality level describes the pass, not the final blur amount. |
| WindwardWorkshop.cpp | The board uses a separate camera actor and a 66° field of view. | Repeat on entry, Undo, camera cut, exit, re-entry and cancellation. |
| ExplorerWardrobe.cpp, cloth move and mesh upload | A transient procedural cloak updates its positions with the simulation. | Hold the torso and camera still. Alternate a frozen shape, wind and a wind reversal. |
| Forge.h, WorkshopArt.h, StrandMesh.h, LineView.h | WireDetail radius is 0.39 cm. A span publishes ring positions. The bench can omit the optional perspective hint. | Fixed board, rigid translation, flex only, return to sleep and wake. Capture actual world positions. |
| Installed ProceduralMeshComponent.cpp | Standard updates overwrite vertex positions. Rigid velocity relevance alone cannot prove deformation history. | Compare projected movement of a tracked vertex to the decoded velocity buffer. Check adjacent background and a rigid reference. |

Check motion blur, temporal reuse, low coverage, depth of field, specular aliasing, LOD, shadows and any oscillation in the simulation separately. Look for a duplicate in the geometry or the shadow before attributing the trail to TSR. Photographing and cinematic views have their own artistic controls.

## Smallest useful experiment

1. Record a fixed-camera lead swing after restoring a removed switch. Record cape wind with the player stationary, then sprint, turn and abruptly stop. Preserve contiguous native frames and a common timebase. Include a settled interval and the first frames after the cut.
2. Keep the same temporal method and compare ordinary defaults with final motion blur zero. In an isolated development run test r.MotionBlurQuality 0 if supported. Read back the value and restore the previous state. Compare the player preference separately. Inspect actual depth of field if softness remains.
3. Lock the output mode and compare the observed input size to a verified 100% primary reference with dynamic scaling off. Keep secondary scaling, DPI, exposure, weather, lens, frame cadence and quality constant. Inspect the view rectangles. Repeat the original 720p case as a stress test.
4. Compare temporal reconstruction to an available non-temporal reference such as FXAA at equal input and output. Expect aliasing. A disappearing trail implicates temporal reuse but does not locate the bad input. Inspect Temporal Upscaler, motion vectors, previous-frame reprojection, TSR rejection, clamp and disocclusion. Record the installed names and commands actually used.
5. If trails survive with both effects disabled, isolate shadowing, mesh duplication, simulation and materials. If only a thin strand fails at low resolution, test coverage alone. If only highlights sparkle, test roughness and normal filtering. If stutter dominates, inspect frame pacing. Repeat the winning change with shipping-intent quality restored.

## Repair the demonstrated cause

**Camera.** Default ordinary walking, sprinting and workshop blur to zero. Preserve explicit opt-in values and reduced-motion precedence. Resolve after the correct camera is selected. Do not remove the pawn guard from unrelated FOV, arm or input changes. Preserve intentional Field Camera optics. Check defaults, migration, Apply, Cancel, restart, view switching, leaving the bench and returning from a photograph.

**Deformation.** If the vectors miss local motion, prototype an isolated project-side render path on one affected mesh. Track stable vertex correspondence across consecutive rendered samples. Retain the last submitted positions alongside the current ones per section, with both transforms and correct coordinate spaces. Several simulation substeps may share one render. Never substitute the previous solver substep for the previous rendered sample. Inspect actual buffer binding and vertex factory support before choosing a custom path. A material Previous Frame Switch helps only when the deformation is available to the shader.

- Account for camera movement once. Test rigid translation, pure flex, both together and a stationary object. Use matching jitter conventions, depth, signs, units and visibility. Ignore newly exposed background when evaluating a vertex.
- Initialize safely on topology changes, resets, teleport, Undo, first appearance, cull return and LOD switches. Handle camera cuts per view. Preserve valid motion elsewhere. Avoid resetting global history each frame.
- Use bounded buffers and render-thread-safe ownership. Check scene teardown, multiple views, hidden first-person shadows, upload bytes, draw calls and GPU memory. Preserve normals, tangents, bounds, cloth fit, wetness, collisions, sleep and contacts.
- Transfer a proven technique selectively to hair, foliage wind, rotating assemblies, Tether, water, spray and rain. Each material and representation needs its own motion check. Do not change the installed engine.

**Fine geometry.** For a face-on cylindrical lead at depth z, estimated diameter in pixels is d × W / (2 × z × tan(horizontal FOV / 2)). A 0.78 cm lead at 590 cm and 66° covers roughly 1.30 px at 1280 wide, 1.95 at 1920, 2.61 at 2560 and 3.91 at 3840. Use actual camera-space depth and the real projection for angled views, aspect constraints and scaling.

Try a smooth, bounded 2–3 output-pixel minimum on the bench only where needed. Compare against physical width and a filtered coverage alternative. LineView's existing rule scales from a 1 mm reference. Reusing it unmodified can greatly inflate these leads. Keep attachments seated, preserve depth occlusion and relative gauges, cap inflation, avoid pumping and reconsider width on camera or resolution changes even for sleeping spans. Verify crossing wires, terminal gaps, selection and shadows. Never feed this radius into picking, contacts, load, resistance, mass, saves or the shared rope solver.

**Exit.** Keep the smallest successful change. Report cape and cable outcomes separately. No blanket sharpening, broad history disable, hidden resolution cut or global AA downgrade qualifies as a repair.

### Engine references

[Epic · Temporal Super Resolution](https://dev.epicgames.com/documentation/unreal-engine/temporal-super-resolution-in-unreal-engine) · [Temporal Upscalers](https://dev.epicgames.com/documentation/unreal-engine/temporal-upscalers-in-unreal-engine) · [Previous Frame Switch](https://dev.epicgames.com/documentation/en-us/unreal-engine/utility-material-expressions-in-unreal-engine). Confirm behavior in the installed engine.
