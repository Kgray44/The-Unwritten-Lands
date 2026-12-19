# West Cove woodland continuation

**READY FOR INTEGRATION** at 121e2ec0 against Core 3dda7175. This delta stands alone. No change to 110's default opening, terrain, saves, control input, renderer or registration owner. No UE launch.

## What to look for in the trial

From arrival turn west. Compare the birch and its young neighbour near (−14, 4) and (−14, 8) with the maple at (−14, −7). Look southwest toward the maple pair near (−21, −38) and (−26, −38), then along the southern stand past the seam at x = −48 to birches around (−61, −38) and (−73, −41). Compare the more open northern side on return. These are island-metre subject locations for a matched walk and reverse. Core should select dry viewing positions and check collisions. Native visibility, continuity in motion and traversal remain unmeasured.

|48 m patch|Stock trees / held plants|Extra trees|Extra understory|Sedge / reed|
|---|---:|---|---:|---:|
|−1, −1|55 / 148|4 maple, 2 spruce, 2 birch|227|22 / 17|
|−1, 0|12 / 83|1 mature birch, 1 young birch|62|0 / 0|
|−2, −1|47 / 75|1 maple, 3 spruce, 3 birch|219|15 / 11|
|−2, 0|40 / 69|None|97|0 / 0|

The southern tree sites average .564 and .677 Terra moisture compared with .396 at the two northern birch sites. The corresponding whole-patch samples are .449, .528 and .495. Forest cover, soil, bank constraints, competition and local moisture all contribute. The last patch has 25 bilberry, 19 litter and five fungi additions among its existing trunks. No forced species quota or per-patch density multiplier.

## One stand owner

- Include `Verdant/Biosphere/WestStandUE.h` in the separate Core trial. Use `Verdant::Biosphere::Regional`. Retain the original FPilot in FStandTrial. At the end of StrandPass after Ready and successful Resolve, before either Register, herb append or Job.Reset, create one heap-owned `FWestStand`. Keep the original arrays frozen. Each visit refreshes the live opening and permit.
- The original unmodified solo v8 world, fitted boulders and known complete occupancy are required. The west owns [−96, 0) × [−48, 48), including competitors and support across a closed 17 m halo down to x = −113, up to x = 17 and y = ±65. Core must attest full stock and absence of external exclusions, edits, altered bed or other population changes there. Revoke on any uncertainty. Never reuse BuildToken across reloads. Advance FootprintRevision before any same-count pose or coverage edit. Keep the independent 1 m detail trial separate.
- Reuse the existing stand step budget. On Pending work, return to the ordinary tick. Never synchronously drain. On Fallback or absent extension discard the extra proposal and complete the ordinary opening. Retain neither a borrowed span nor a terrain pointer across visits.

```cpp
const WestPermit Permit{Batch->Input, BuildToken, FootprintRevision, CompleteStock, Unmodified};
const auto PhaseNow = West->Advance(S, *Job, Cleared, Permit, Start);
if (PhaseNow != Phase::Ready && PhaseNow != Phase::Fallback) return true;
const auto* Extra = West->Resolve(S, *Job, Cleared, Permit);
```

- Only proceed if the original batch commits successfully. Before releasing either job, use the existing Core carrier registration for the separately grouped Extra rows, with exact poses for every ExistingProxy, and Arbor's coordinated StageExtension, Refresh and Retire. Keep separate rollback handles under the same owner. Add Extra herbs once via the original Landscape append only after admission. Discard the entire addition on a failed precommit check. Retire it with the opening on travel or replacement. Any arbitrary landing check must include both physical batches.
- `Extra->Input` is the signed opening ticket. `IsExtension()` is true. The first 64 habitat entries correspond to `ExtensionTile(Input, index)`, near south, near north, far south, far north with 16 tiles per section. Remaining entries are unavailable. Opening serials 1–96 stay unchanged. West uses 97–160. The same regional Plan, support, 31-slot masks and cache run across the edge with the original candidate IDs. A second seam check rejects a conflicting result without removing any existing root. No second spawner or terrain adjustment.

## Verification

**PASS** portable MSVC C++20 /W4 /WX /O2 /fp:precise. Apply the single code commit to a scratch Core header and test tree. Run `WalkReplay.py <scratch>/Tests/Verdant/Biosphere --pilot` with the original Git history. Compile Tests/Verdant/Biosphere/West.cpp with include directories Source/UnwrittenLands and Source/UnwrittenLands/Landscape. Redirect stdout as ASCII for the ordered Arbor manifest. Compile the existing Core Pilot.cpp and run with --footing for the unextended control.

- Original terrain 13780f7c, producer 54530103. Both 110-CoveMenuC.log and 110-CoveRestartC.log carry the same ordered IDs / physical / full receipts as the widened replay, `2a6aa01eb9609e6a / 0f41108fc0a7ac08 / b3740891b6d0247a`. The earlier two-producer control CSV matched byte for byte. Native opening indexed 1,222 against 1,245 retained in the bounded replay. This limits inference about new masks.
- West `6b8a90af0e069305 / 74d7b3b70f98e90d / eb20d869cb5c3874`. Both directions reproduce the exact 17 tree poses, 15 proxy intents, 605 herbs and species counts. All 622 roots passed nine fixture contacts each. Checks include uniqueness, signed tile ownership, competition against both batches, stock support and retained exclusions, unavailable grants, wet veto, changed footprint, changed world and reload. Arbor separately reported 3,150 terminal samples, minimum 4.386 cm burial and 337,120 / 97,234 / 38,542 / 8,411 triangles across tiers.
- 932 western retained masks, 1,970 quanta, 320,656 bytes of additional portable job storage. Forward 31.6812 ms cumulative and .3971 ms peak per quantum. Reversed 30.4328 and .2250 ms. The UE caller targets at most 64 quanta and .85 ms per visit, checking between quanta. This is cooperative. The separate original control reached 6.3261 ms for one quantum on this host. Timings exclude native preflight, component work, streaming and rendering.

**NOT RUN** native compilation, live Confluence samples, visibility, collision, travel, multiplayer and frame time for the addition. Resume on Core's integrated VERDANT_WEST and VERDANT_WEST_PROOF logs, an actual discrepancy or an assigned follow-up.
