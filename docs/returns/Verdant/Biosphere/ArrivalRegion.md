# Connected arrivals on the three Uplands islands

**Offline PASS for the 4 × 4 arrival.** Keep the signed revision 1 opening. Stage the ten adjoining revision 2 patches as one additional proposal, only on a fresh authorized geography. **Whole-island submission FAIL.** No runtime, save, terrain, display or menu change. No game launch. Core owns activation.

## What you will notice in the game

This change adds no switch to build 116. The following are predictions for a matched trial. Compare the current opening with the same opening plus the outer patches. From the origin turn southwest without moving, then take the recorded east walk and look north and south at the turn. Keep the same camera height, weather and exposure.

* Glacier Shelf (205) gains 17 trees immediately southwest. Two mature maple crowns overlap in that view. The northeast patch (2,1) holds 19 trees including ten mature maples. The southern margin gains sedge and reed among openings in the wood.
* Tidal Sound (207) retains an open northern edge. Its four northern patches add no trees and only 67 herbs between them. Most new mature trees sit south of the trail. The southeast patch (2,−2) resolves empty.
* River Gorge (222) adds a 14-tree stand in (2,−2) and eight more trees northwest. Only three of the 40 additions are saplings.

[All 972 patch receipts](ArrivalRegion.csv) are sorted by seed, Y, X. Coordinates are signed 48 m cells with half-open ownership. The opening is X [0,3) × Y [−1,1). The arrival is X [−1,3) × Y [−2,2), or [−48,144) × [−96,96) m. Each patch contains 16 tiles of 12 m. The ten additions are the two full outer rows and (−1,−1), (−1,0). An empty patch still needs 16 known habitat results. A missing patch vetoes the whole continuation.

|Seed|Original trees / bodies / herbs|Added trees / bodies / herbs|Arrival total|Added maple / birch / spruce / saplings|Added sedge + reed|
|---|---|---|---|---|---:|
|205|55 / 48 / 1010|68 / 49 / 1866|123 / 97 / 2876|25 / 13 / 11 / 19|262|
|207|45 / 31 / 700|26 / 22 / 1179|71 / 53 / 1879|11 / 6 / 5 / 4|88|
|222|70 / 62 / 934|40 / 37 / 1511|110 / 99 / 2445|16 / 12 / 9 / 3|147|

## Frozen controls and integration

Portable headers at c2755d84, MSVC 19.44 x64 precise, producer 54530104, v8, radius 512 m and relief 84 m. The five retained methods, terrain, portable planner, placement inputs and Windward map blob are unchanged through Core 03dff7b8. Core's 116-ShelfWalkA, 116-SoundWalkA and 116-GorgeWalkA standalone editor logs at that revision confirm all three [opening receipts](OpeningModes.md) on entry and return. These logs only show the original six patches. No Windows, multiplayer, VRAM, GPU, frame-time or visual result for the additions. Fast arithmetic remains a separate qualification.

|Terrain|Ten added patches, ordered IDs|Added physical poses|Added full|Combined full, diagnostic|
|---|---|---|---|---|
|1d843395|384b37b821d9e54e|0e3a0b14b0a317d3|3dab8d86b454ddb7|01566fae9be8ac06|
|bf9257ba|2b657cfbb459d1be|1b29e484f1ece578|52ba0822b9513cf7|1a32b6fb3ed0105f|
|88e632a1|ae3bbaabf4a5f0e2|06697e157cf3ea4b|48ecaf2889c4abab|ee8926de65439780|

1. Freeze the original stand at StrandPass before any opening appends. Bind the actual FPilot ticket, ready world, authored revision, monotone build token and footprint revision. Require complete untouched stock, no extra layers, approved edits and full 17 m halo coverage. These tests model unedited clearance and use actual stock and fitted terrain. No generated receipt grants permission.
2. [RegionStock.h](../../../../Tests/Verdant/Biosphere/RegionStock.h) checks the early prefix against the retained rows by group and ordinal. The 114-Uplands logs give 1072 / 833 / 1396 early plants already included in 11948 / 10734 / 12703 retained plants. Count each once. Preserve separate coincident entries. The test compares reconstructed pivots and scales. Native admission must also check live groups, transforms and revisions. Freeze through release, including same-count replacements. Use the writer’s indexed fir and stone lookups, including supported boulders and cosmetic shingle. No second stock generator in play.
3. Advance one ConnectedPlan for the ten additions using a copy of the opening ticket with only Rules changed. Require each signed patch key, serial, both owner checks, actual Grade, BedAt, Confluence, live dry support, mesh and stock checks. Resolve, copy each complete patch and its 16 habitat mixes once, then Next. Use the original signed rows for boundary checks. The extra six-patch replay in the test is a control. Recheck held + opening + additions per species before append. Maximum occupied slots are 2867 / 3105 / 3440.
4. Group only the extra trees by Form then Id and herbs by Kind then Id. Recheck live opening, current permissions, exact extra proof and every authorized body. Require a distinct connected grant and Arbor handle. StageUpland is fixed to the 205 western trial and ExtensionPoint is west-only. Keep both intact. Register one extra carrier in a separate step, retain the original and hide the new display until both carriers, meshes, HISM trees, PSOs and the existing herb writer are ready. Build one family per shared Refresh. Reveal together before releasing movement. On any veto discard the entire continuation and keep the verified opening. Retire before edits, travel or teardown. Apply the same complete physical decision on return, regardless of observer or quality.
5. [ArrivalRegion.cpp](../../../../Tests/Verdant/Biosphere/ArrivalRegion.cpp) reverses work and tiles at 1 m presentation spacing and dry contacts against the 4 m wet replay. All 48 arrival patches matched, including exact original rows and habitat counts on all 288 original tiles. It rejects changed, duplicated, reordered and truncated early prefixes, duplicate and missing patches, stale footprint and build tokens, absent opening and changed pose. Every supported patch passed independent retained disk, fitted bank and adjacency checks. Two builds produced byte-identical patch and pose CSVs.

## Physical corridor

Minimum horizontal clearance in metres after subtracting a 44 cm movement radius. East along Y=0 through X=56.558, turn at X=47.718 to Y=3.463, then east 8.84 m. Stock uses conservative envelopes for rolled fir and boulders. Proposed bodies use the rotated stock capsule offset. Last column uses full 3D capsule separation between proposed bodies. Shingle masks planting only.

|Seed|Combined origin|East / turn / lateral, including stock|Added only, eight starts / east|24 m southwest, stock / added|Closest body pair|
|---|---:|---|---|---|---:|
|205|5.891|2.926 / 3.193 / 1.929|4.200 / 8.310|1.121 / 1.063|2.963|
|207|5.324|2.685 / 5.487 / 5.581|16.722 / 20.842|−3.543 / .646|2.682|
|222|10.229|2.777 / 6.341 / 5.938|8.787 / 13.115|1.009 / .458|2.713|

Keep the recorded turn. On 205 a broad Y=0…3.5 sweep intersects an original birch by .574 m. On 207 the southwest line intersects a retained envelope, and Terra excludes two fallback starts at X=−5. Do not infer a walkable surface or arbitrary landing from the horizontal test. Recheck actual ground, water, route movement and final pawn overlaps with both carriers in Core.

## Startup and display

Single idle-priority portable pass on Ryzen AI 7 350, optimized with assertions. Instrumented planning uses up to 64 quanta per visit and checks .85 ms before each. Stops are cooperative. One visit starts per patch even with time left. Visits exclude stock generation, HISM work, asset loads, live Unreal queries, registration and render latency. Prefix validation plus the two offline stock lookup builds cost .104 / .112 / .118 ms and 392732 / 393648 / 395352 additional bytes. ConnectedPlan includes the full plant index.

|Seed|Added steps / visits|Planning ms / largest visit ms|p99 quantum µs|Copy / sort and final checks ms|Job + staged bytes|116 opening entry prep / commit ms / display ready s|
|---|---|---|---:|---|---|---|
|205|5351 / 95|51.087 / .925|101.6|.052 / .213|986432 + 215496|40.055 / 1.809 / .701|
|207|4617 / 80|37.151 / .945|81.2|.077 / .095|947584 + 138000|49.093 / 2.198 / .933|
|222|4971 / 85|38.687 / .997|81.2|.064 / .105|1010592 + 174544|52.531 / 2.201 / .771|

At one visit per 60 Hz frame this would add 1.58 / 1.33 / 1.42 s before registration if serialized. Timing is load sensitive. An earlier pass before preallocating the staged vectors reached 115.57 ms and a 3.86 ms maximum visit on 205. Preserve the existing shared step start and measure complete cold and warm launch, turn, return and cancellation frames before promotion. Report accepted, submitted, registered, visible and pending separately.

Tree triangles if every extra tree is visible at the same tier, from StandMeshes.h and Broadleaf.h. These estimates exclude retained content, herbs and shadows. Group count does not measure draw calls.

|Seed|Per patch groups → merged / largest|Parent L0 / L1 / L2 / L3|A4 groups / largest|A4 L0 / L1 / L2 / L3|
|---|---|---|---|---|
|205|24 → 6 / 20|1344894 / 357467 / 141254 / 35159|11 / 13|1249708 / 341308 / 135278 / 34479|
|207|11 → 6 / 9|534123 / 149407 / 58084 / 13137|11 / 5|496831 / 143003 / 55544 / 12761|
|222|18 → 5 / 12|818436 / 233670 / 91313 / 19640|10 / 9|781410 / 228601 / 89253 / 19264|

Arbor recommends ≤62 proxies per registration, ≤32 trees per group and ≤16 groups per additional display pending measurement. Apply A4 only after canonical admission. The existing 116 opening has 10 / 10 / 11 displayed groups. Merging the two physical registrations would reach 97 and 99 bodies on 205 and 222.

## Survey boundary

All 324 face-connected complete patches on [−9,9)² passed individual placement per island. This includes known empty patches. The remaining 160 of 484 lack complete contact coverage including halo. The survey verifies every internal and adjacent pair including diagonals, 2704 directed checks per seed. CSV RoadMinM uses proposed bodies in that patch alone and is blank without bodies. Maple and Birch exclude saplings. Wet counts sedge and reed. Proofs use PilotProof in canonical order. Empty hashes are valid only for resolved empty rows.

|Seed|Wooded / fully empty|All trees / bodies / herbs|Largest parent group|Max held + proposed|308 outer patches ms|
|---|---|---|---:|---:|---:|
|205|70 / 109|584 / 453 / 19782|147|6482|709.01|
|207|62 / 126|368 / 310 / 15916|125|7493|619.56|
|222|63 / 110|374 / 318 / 20076|126|8574|646.33|

All exceed Arbor’s single registration range. **222 would exceed the writer’s 8192 fescue limit by 382.** The planner correctly stopped at (−2,4) in arrival-first survey order. Only the offline survey restarted there to measure the remaining patches independently against the same unmodified stock. No combined 222 append was accepted. Avoid thinning by arrival order or silently resetting capacity.

## Reproduce

Use scratch c2755d84 headers and the Biosphere tests from this return. Follow [the existing fixture extraction](Passage.md) with WalkReplay.py --passage. In the scratch root under the x64 MSVC shell run the following. The CSV combines patch files sorted numerically by Seed, Y and X. Each pose file is ordered by area (opening first), form and ID.

```bat
set TEST=Tests\Verdant\Biosphere
cl /nologo /EHsc /W4 /WX /std:c++20 /GR- /MD /Ob2 /Ox /Ot /Oi /Gw /Gy /fp:precise /I Source\UnwrittenLands /I Source\UnwrittenLands\Landscape %TEST%\ArrivalRegion.cpp /FeArrivalRegion.exe
for %s in (205 207 222) do ArrivalRegion.exe %s poses%s.csv >patch%s.csv 2>region%s.txt
```
