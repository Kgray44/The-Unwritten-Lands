# Biosphere · East cove woodland pilot

## What you will notice in the game

Core 91db2937, 109-WoodlandA, Unreal Editor standalone only. On the Windward trial hold W from arrival and tap V while moving east. A leafy broadleaf on the left, young stems and scattered fireweed on the right frame an open route down to the water. The live comparison keeps the original 5,395 trees. It adds eight red spruce, ten sugar maples, ten paper birches and 872 understory roots. Five saplings are decorative. The other 23 trees have Core's registered physical carriers.

Compare 109-WoodlandBaseA against 109-WoodlandA in the existing local Tests folders, Saved/Screenshots/WindowsEditor/ScreenShot00007.png, 00011 and 00012. The last frame shows the change most clearly. No evident path obstruction, floating roots or planting in open water in those views. Several new spruce look sparse and the broadleaf silhouettes repeat. The isolated cliff boulder exists in the control too. These are offscreen captures, with no owner acceptance or new package. Windows 108 remains separate.

## Integration

The six 48 m sections cover [0,144) × [−48,48) m. Each uses 16 signed 12 m tiles and a 17 m halo. Reuse the producer, ground, cover, 31 retained groups, rock index, fitted course and original Landscape writer. The first three sections along each side form one transaction. Reject unknown or edited inputs. Keep the worn path, closed bank buffer and actual vertex support. Existing stock competes for space and shade. Validate each new root against live water at its centre and eight rim points. Never seed placement with current rain or view state.

Core already integrated 0c95fba3 and 860e0ef9. Its 91db2937 includes the relative header paths mirrored in f5012244. Apply only 38faa94b then b36420d6 on top. The first checks occupied stock mesh paths before indexing and again at resolution. It cannot authenticate edits made in place under the same asset path. Keep the explicit unmodified-world grant. The second adds a comparison of sorted IDs, proposed physical poses and all placements. The digest covers herb suitability as well as pose. The physical digest covers candidate ID, pose, radius and height before registration. Neither supplies a persistent identifier.

Use the existing editor-only FStandTrial at completed StrandPass before DetailPass. Require a disposable standalone world, cleared footprint and halo, original palette and masks, game-thread ReadyValley, approved recipe, matching producer, world, epoch and terrain. A stale or incomplete job exposes no prefix. Resolve copies into the owner before the job is retired. Keep all registered proxies separate from Stock. Check the entire authorization map before appending herbs. Arbor stages the five groups, updates shared weather and swaps only the additional carriers' visual layer on readiness. Preserve collision and the stock fallback on failed art loads. Revision 1 habitat counts describe only the added layer per tile. A resolved zero mix is valid. No change to Journey discovery or saves.

Core's captured switches include -game -unattended -RenderOffscreen -VerdantGenesis -WaymarkTest -ValleySeed=1166 -ValleyCove -ValleyFooting -ValleyWatershed -ValleyEscarpment -ValleyPilot. Omit just -ValleyPilot for the control. No ordinary recipe switch. Before saved or network use require Core's canonical admission, persistent edit masks, protected structures, full lifecycle and proxy reconciliation independent of local art availability. See [Regional.md](Regional.md) for the multi-seed and island proofs.

## Native evidence before the two follow-ups

PASS for the tested forward walk. Core's Evidence/109-WoodlandBaseA.log and 109-WoodlandA.log show 871 matching ordered floor locations, 47.718 m traveled, one shared channel obstacle and 0.515194 m³/s outlet flow. Actor log frame stamps vary on some samples. Use Tests/Verdant/Genesis.py --woodland from Core 654fde74 with those logs in order. Each had 1,542 supported boulders and terrain 13780f7c. The trial indexed 1,222 retained masks, resolved 96 tiles in 2,929 quanta over 57 visits, 38.3302 ms cumulative, .9230 ms peak, 375,768 bytes of plan and buffer capacity. The commit step reported 1.621 ms including its last visit. Timing periods overlap.

Arbor staged all 28 at frame 184, skipped zero and reported ready at 206 after .321 s. All five groups remained visible at travel teardown. Landscape reported ready at 211 with 13,015 instances in 24 groups versus 12,143 in the control. Meadow's existing observer logs moved from 48 tiles near arrival up to 64 along the walk. This measures initial realization and traversal only. Per-herb visibility, observer-driven eviction, cold/warm residency, sprint reversal, save reload and multiplayer are NOT RUN.

UE 5.9.0-61469031, 1280 × 720, quality groups 3, D3D12 SM6, Ryzen AI 7 350, RTX 5070 Laptop 621.01. Saved/Profiling/CSV/Profile(20261218_212822).csv control and Profile(20261218_212743).csv pilot. Deterministic input frames 461–727, V at 512–513. Exclude each Shot and four subsequent frames for 212 moving samples per run.

|Moving, ms median / p95|Control|Pilot|
|---|---:|---:|
|Frame|12.70 / 29.23|11.79 / 14.20|
|GPU|11.08 / 13.25|11.39 / 13.49|
|Game thread|7.13 / 11.76|4.74 / 5.52|

Pilot added 36 median draws in motion. Control stalls near frames 540–593 preclude attributing a speedup. FAIL sustained 16.67 ms qualification. Core measured stationary frames 300–419 at 16.06 → 20.52 ms frame p95 with one 116.4 ms wait. Cause unresolved. Hold promotion.

## Isolated checks

PASS on the portable path with 91db2937 and the two follow-ups. In an isolated matching checkout use Tests/Verdant/Biosphere/WalkReplay.py SCRATCH --pilot for the actual five placement methods. Compile Pilot.cpp with MSVC C++20 /O2 /EHsc /fp:precise /W4 /WX and include SCRATCH, Source/UnwrittenLands and Source/UnwrittenLands/Landscape. Run with --footing for the stock SM_BoulderFit predicate and without for the unfiltered control. Stdout is the tree CSV. Stderr reports each order and a deliberate cut.

|Producer / terrain|Footing|Retained|Trees / physical / herbs|Ordered IDs|Physical|Full|
|---|---|---:|---:|---|---|---|
|54530101 / ed5ba057|off|1245|25 / 20 / 728|6cdb0b8fc609b2a5|0cf57aa6f19fd029|d99e88ce70c34927|
|54530101 / ed5ba057|on|1292|25 / 20 / 728|6cdb0b8fc609b2a5|0cf57aa6f19fd029|d99e88ce70c34927|
|54530103 / 13780f7c|off|1215|28 / 23 / 870|e131da1858276ad7|0f41108fc0a7ac08|f59ff043a8cd5603|
|54530103 / 13780f7c|on|1245|28 / 23 / 872|2a6aa01eb9609e6a|0f41108fc0a7ac08|b3740891b6d0247a|

Forward and reverse match exactly. With footing the cove sections in paired south/north order give trees/herbs 11/323, 3/159, 11/234, 3/108, 0/0, 0/48. 8,100 dry contact probes in the portable approximation. Test the whole-batch veto on swapped producer, wrong digest, incomplete halo, wet contact, stale grant and changed occupancy. A cut removes one physical tree with no fill. Replacement tests cover occupied and unused mesh slots. ValleyCoverage --proof retains the earlier v7 editor control of 296, IDs 8a792f54428d106e and full 1dc77b6e7bd2fd0d.

The bounded stock replay approximates native bounds, water and retained placement. It indexed 23 more objects in the cove. Matching totals alone cannot establish per-root equality. Compare VERDANT_PILOT_PROOF on the next authorized run. Native compilation and execution of the last two deltas remain NOT RUN. Resume on an actual discrepancy, new approved profiles or an assigned follow-up. No independent launch or rerun requested.

## ForestC · Native receipt after integration

PASS for the pilot on Core 052f991c with 010d432f, Evidence/109-ForestC.log. The same cove trial with -ValleyForest accepted the original palette and grant. Frame 171 logged all 96 tiles, 28 trees, 23 proxies and 872 herbs. Native ordered IDs 2a6aa01eb9609e6a, physical poses 0f41108fc0a7ac08 and full placement b3740891b6d0247a match the portable footing trial exactly. The 1,222 vs 1,245 retained count difference did not change these proposals. This comparison does not prove mask identity elsewhere.

Preparation used 55 visits, 37.4865 ms total, .9150 ms peak and .0107 ms for the proof. The commit step reported 1.506 ms. Arbor staged all 28 with zero skipped. All five pose hashes match WoodlandA. Ready at frame 210, visible at travel teardown. The 871 ordered floor locations match WoodlandA.

Separate island spruce presentation NOT VERIFIED. ForestC logged the wind material instance and no ARBOR V02 split or readiness. At this revision the stock art gate compares the wind instance with its parent asset directly. Core owns the parent check and a fresh visual trial. No change to Biosphere selection is indicated.

## Returning to the same cove

PASS for portable reconstruction against aba59382. Run Pilot.cpp as two processes with --revisit then --restart, using --pilot extraction as above. The first interrupts a partially prepared batch with a different world GUID, rejects stale reuse, generates a fresh cove, visits a second GUID with identical terrain, then reconstructs the first in reverse tile order. The second starts again with no live cache. Every complete build has the same 96 tiles, 28 trees, 23 proxies, 872 herbs and three ForestC digests. Both CSV outputs are identical. Arbor's CurrentGrant rejects the wrong world GUID, a different edits revision or recipe 7. Original controls still pass.

No FPilot selection change needed for an unmodified cove with a fresh job. Core must retire prior displays, carriers and jobs before rebuilding, bind the destination WorldId before constructing ValleyWorld, restore it on rollback and clear only the authorized, unedited return through StrandPass. The original LoadWaymark switch veto is outside FPilot. Epoch and serial 1 are per stand and agree with Arbor. Never reuse a pilot across stand lifetimes even for the same GUID.

The projected gap from the 43 cm Visit capsule to the nearest of these 23 bodies is 4.348720 m over the +X 0–47.71753 m centreline. This excludes stock collisions and covers no off-route arrivals. A waymark tested before deferred bodies exist requires a known safe landing or Core preflight against those bodies. Never alter placements around the returning pawn. Native K/N/B, serialized saves, live restart and arbitrary landings were not exercised by this test.

## Arbitrary return preflight · 6272b862

Header ace610e5, Verdant/Biosphere/Arrival.h, namespace Verdant::Biosphere::Regional. The requested point may be on either side of any tile or pilot boundary. CheckArrival reads every accepted physical trunk and skips decorative forms. Clear covers those additional trunks only. No terrain generation, placement, actor, cache, proxy registration or save write.

```cpp
const auto result = CheckArrival(batch, currentTicket, {x, y, z, radius, halfHeight}, CoveStamp);
```

Pass the island-local centre from Core's destination trace, including the 112 cm lift, converted to metres. HalfHeight includes the rounded ends. Use the scaled movement capsule, covering at least the existing 0.43 m radius and 0.99 m half-height Visit test. Stock proxy centres use scaled local offsets (0.04, −0.02, 1.99) m rotated by tree yaw. The vertical segment distance accounts for both end caps. GapM is signed in metres, negative on penetration. Tangency blocks. Nearest is the limiting stable ID and Tested counts all physical bodies. Unavailable supplies no clearance.

### Bounded owner proposal

1. Keep one pending destination per rebuild with the original world GUID, terrain digest, producer, edit revision and Core lifetime token. Hold movement at a safe point. Cancel on superseded travel or teardown. Continue the existing StandTrial job in its normal 64-quantum, .85 ms target visits. No duplicate placement, synchronous drain or loop in Visit. Bound the request by Core's travel timeout. Never broaden CoveLanding for saves or visits without this integration.
2. At StrandPass after successful FPilot::Resolve and before releasing the job, take the borrowed batch. Reconstruct the current origin ticket from the live authorized world and destination, checking the destination GUID against ReadyValley and the current lifetime. Use the original palette and footprint policy. Supply the independent ForestC CoveStamp. Never derive the expected receipt from the result under test. The query checks all 96 habitat revisions, group coverage, grant fields and ordered IDs, trunks and full placement digest. No retained pointers or allocations.
3. At most two candidate locations, requested first and origin on blockage. Core rechecks dry floor, slope, bounds, current collisions and each proposed centre. Only Clear passes. A stale job, failed proof, timeout or missing batch cannot authorize a landing. Restore or use the separately verified safe route under Core policy. Never suppress a tree to make room.
4. Register the same resolved bodies and verify all 23 before final movement. Recheck identity, environment and actual collision at handoff including any teleport adjustment. If the original carriers are already resident, use their real collision and the matching committed receipt. Never rebuild solely for a query. Keep terrain, controller and rollback ownership in Core.

### Evidence

PASS portable MSVC C++20 /W4 /WX against 6272b862. Use the same --pilot extraction and Pilot.cpp --footing, then omit --footing for the negative control. The unfiltered cove has identical trunks but a different full receipt and correctly returns Unavailable. The original producer, deleted tree, wrong grant, incomplete batch, missing tile, bad dimensions and each mismatched receipt field also reject. Tests cover all 23 bodies, five nonblocking decorations, radial and cap contacts, rotated offsets, two actual cross-tile hits at x=71.999 m and all four outer edges. No change to either placement manifest.

For the 43 × 99 cm Visit capsule, local centre (18.44, −4.94, 8.4504) m overlaps birch 4253047ffe800600 by .591087 m. At (18.44, −4.15, 8.4504) the same trunk clears by .198720 m. Re-trace Z on arrival. Over 481 centreline probes spaced 10 cm to x=48 m, minimum sampled gap was 4.348886 m. Two portable runs averaged 10.867 and 16.423 µs per query including receipt validation, excluding floor trace, stock checks, rendering and registration. Native arbitrary waymarks, collision parity and teleport adjustment remain NOT RUN.
