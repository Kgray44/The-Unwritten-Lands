# Studio parent-bound litter drifts (isolated optional quality increment)

**Status: source tests PASS, portable strict physical test prepared, native compile/render/contact NOT RUN.** Do not activate in ordinary V1 preview.

Epic's UE5.9 PCG Biome Core reference guide describes root/child point hierarchy, substrate subtypes and priority/physical overlap filtering; the Electric Dreams procedural sample demonstrates copying authored assemblies with maintained parent transforms. This source adapts those principles to the existing independent Studio C++ procedural owner, without requiring experimental plugins or changing normal geography:

- https://dev.epicgames.com/documentation/en-us/unreal-engine/procedural-content-generation-pcg-biome-core-and-sample-plugins-reference-guide-in-unreal-engine
- https://dev.epicgames.com/documentation/en-us/unreal-engine/procedural-content-generation-in-electric-dreams

Actual prior Studio loose leaf layer samples one candidate per metre-cell, modulated by habitat and a 5m potential field. It does not relate loose material to the accepted physical wood, roots or stone that trap it. Existing five actual Arbor source meshes and real loose foot-contact owner are preserved. The optional new child layer builds interrupted leaf/needle/twig/bark drifts along actual accepted shelter edges, favouring local concavity, slope direction and shade. It never changes the existing base material, terrain, old ground IDs, contact ownership or placement order. No source asset, global setting, wind state, topology or collision mutation.

The extra layer appends at most 30 existing source items and six clusters per 16m tile, only within the existing 96 loose-item total cap. Each child retains a stable actual parent and cluster key, exact measured source-relative fit, independent deterministic yaw/scale, wet/channel rejection, no duplicate ID or overlapping existing loose footprint. Native registration separately traces the real terrain center and four source footprint support probes, keeps the original nonblocking loose contact owner, and records exact actual parent/mesh/pose/approved count. Real movement and any visual improvement are NOT established by the planner or receipts.

Only the explicit private StudioLitterDrifts flag plus the existing private GroundLifeWitness owner enables this trial; it is rejected by the normal local V1 preview scope. The implementation and test paths are independent of current ground macro, material, lighting, and water experiments.

Next: run the strict portable test on the exact current seed/physical adaptive mesh with actual existing source bounds and accepted shelter definitions. Then use an isolated native matched normal/low camera in forest or a dry sheltered bank, with ordinary footsteps and actual contact events, not artificial movement. Require exact native drift receipt, stable reentry IDs, real source-asset visibility and no regression to existing forest/walking motion. No default until actual visual/interaction review.
