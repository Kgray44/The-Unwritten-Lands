# O11.4 and O11.5 · Conservative hints and indirect contributors

Optimization · `codex/optimization-region-hints` · `ccfd663` on Core 072 `4b79855`. [Perception](O11.md) · [Rendering audit](O11-Rendering.md) · [O00 Host comparison](https://github.com/Kgray44/The-Unwritten-Lands/pull/37).

The 072 Bow and Shadow controls matched all 608 releases on 175 frames, but disabling several pawn casters also removed a seabed shadow. A caster can matter outside a camera. Test visibility ordering independently of shadow, reflection, lighting, audio, collision or authority decisions.

## Evidence behind one solid

[RidgeHint](../../../Source/UnwrittenLands/Performance/Perception/RidgeHint.h) accepts one opaque, complete, stationary, depth-writing rectangular face for a single perspective view. All eight corners of the motion-expanded region must lie inside the frustum behind the solid. Every line from the eye through those corners must hit the strict interior of that face. On a plane in front of all corners the projected point of any convex combination is a weighted combination of their projected intersections, with positive weights proportional to the axial depths. This covers the whole box under the stated assumptions.

A terrain bounding box cannot certify its interior. Do not provide a face for a porous forest, masked geometry, a doorway, a displaced surface or a sampled height estimate. Camera cuts, different view or camera mode, invalid inputs, an old frame or generation, incomplete coverage, near clipping or exhausted budget give no hint. Construct a fresh budget for each view and tick. Up to 64 region tests, 512 analytic corner projections, no collision traces or GPU readback. The only positive result is an optional ordering hint. [Channel](../../../Source/UnwrittenLands/Performance/Perception/Channels.h) demands remain intact.

**PASS** for [CheckRidge](../../../Tools/Performance/Perception/CheckRidge.cpp). The test evaluated 9,828 synthetic regions with an independent slab reference over 1,228,500 sample rays. There were 1,834 positive hints and zero sampled false hints. Sixty rapid reveals were immediate and 120 stale replays rejected. The multi-view case preserved demand including the other camera, player support, audio, lighting and replication. Counts are specific to these fixtures. There is no certified face on the live island.

## Contributors outside the camera

[IndirectReach](../../../Source/UnwrittenLands/Performance/Perception/IndirectReach.h) adds reasons to the existing decision. It bounds a shadow segment over the full path, a horizontal mirror image with a supplied displacement envelope, and a finite light radius. It preserves existing dependencies and keeps unknown channels required. Shadow inputs must include all receiving distances, angular change, penumbra and source motion. Realistic ocean reflection requires a bound covering waves, normal changes and roughness. With no such evidence, retain the contributor. The helper cannot independently certify indirect illumination, distance fields, sky or ray tracing.

**PASS** for [CheckIndirect](../../../Tools/Performance/Perception/CheckIndirect.cpp). Of the sampled objects, 4,380 boxes lay outside the direct view. The checks retained all 47,615 shadow and 2,815 reflected point witnesses. These are repeated mathematical samples, never draw, pixel or object savings. Opposite cameras, a light crossing an edge, changing shadow positions, invalid inputs, audio and a camera-free authority were checked.

Build and run each standalone fixture with x64 MSVC C++20 `/O2 /W4 /WX /fp:precise /EHsc /permissive-` in a bounded scratch directory. **NOT RUN** for production geometry, native HZB comparison, live lighting, motion, actual overhead, visual holes, multiplayer or packaged savings. No changes to Unreal, gameplay, terrain, assets, settings or networks. Omit the files to withdraw. Core should isolate the individual casters in the matched wading route and compare first-person and low-sun recovery before considering any proxy.
