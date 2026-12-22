# Quartermaster implementation: First Delivery and shared rules

Base: `ce02ae5592b303178172d13d325e3f020dd7ea56` (main at checkout). Design: [#100](https://github.com/Kgray44/The-Unwritten-Lands/pull/100), `5854b20839ad9215f4c0a7ea215bae2bced5673c`. This return does not change the live launcher, world, player profile, or installed equipment. It does not merge the design proposal or claim an Unreal build.

| Phase | This return | Next evidence needed |
|---|---|---|
| Q01 Possessions | Native C++ fixture changes crate, bench, rail, belt and drawer custody atomically. Bounded saved replay and malformed-record rejection. Opt-in, non-ticking, standalone Unreal component and editor automation source. | Core-admitted bank scene, existing interaction route, physical moves and actual journey save/reload; editor compile/test not run. |
| Q02 Traveler | Integer mass, volume and orthogonal aperture/bay fit; smooth load comfort curve. | Gear assembly, viable orientation preview, mount binding and actual player movement behavior. |
| Q03 Ledger | Continuous-stock query plus world-scoped reserve, stage, consume and release records. Overlap, stale revisions and cross-project commands are rejected. | Bind the revisioned claim records to Core saves, actual custody and local store UI. The query itself grants nothing. |
| Q04 Craftsman | Explicit kerf and offcut conservation, without a cut for a whole-piece use. | Authorized cut and lineage transaction, timber harvesting and physical workshop. |
| Q05 Carrier | Unique-load mass and signed longitudinal moment input. No force or buoyancy replacement. | Support handover, cargo secure/recovery and existing Driftwood solver integration. |
| Q06 Supply Network | Bounded resupply proposal based on confirmed inbound, local surplus and receiver capacity. | Atomic allocation, retries and route custody/machine integration. |

## Core handoff: the first player-visible return

Use a standalone optional scene; do not add stock to an existing save on load. Bind one component to the scene fixture identity. Resolve the actor and target using the existing action routing. The component accepts **server/host-resolved** facts only: current reach, authority, and destination clearance. No RPC, replicated inventory, independent publisher, or writes to shared code. Assign strictly increasing fixture command IDs on the host and pass the revision captured when the interaction was requested. Reuse the receipt only for that exact command. Do not accept an interaction from a different fixture or an old save generation. Application-side replay must still check the active player's rights.

1. Author the dry pad, bench cradle, rail bay and fitting drawer in the admitted native slot; place the simple crate and reusable tool. Keep the fixture's seeded coil separate from existing Reel ownership, not a migration or a new copy of a live line. Keep other stock unavailable in this demo.
2. Make focus resolve the offered action and destination before commitment. Apply the change once, then update visual custody from the resulting manifest; no actor attachment can mint stock. On failed clearance/permission retain previous attachment. Verify empty pad, sealed delivery, consumed board and pegs, hung coil and single drawer fitting. UI, pose, attachment and collision have not been authored here.
3. Use the existing world save path, which currently stores Reel and Home data in `UWaymark`. Bind the exported fixed 570-byte record to the fixture identity and save generation; store it atomically with the rest of the journey. For absent legacy data do not grant stock as a migration. Reject unsupported versions or malformed record while protecting the previous save. Do not open a separate save slot or edit `UWaymark` without Core admission.
4. Use `Unwritten.Quartermaster.FirstDelivery` in the admitted editor build, then run QM01 denial/restore cases, save externally to a fresh test profile, reload and retrieve/re-hang. Only then call the bank loop playable. Two-player and packaged validation remain separate. No forced tutorial, gear penalty or survival requirement.

## Local evidence

Run `Tests/Quartermaster/Run.ps1 -OutputDirectory <absolute-scratch-directory>` from a Visual Studio Developer PowerShell (MSVC C++20, warnings as errors). Five focused suites and the existing ReelKit and GrappleTransfer smoke regressions are the scope of this pass. The aged-out receipt test failed first and passed after adding a monotonic watermark check. The Unreal automation source is separate evidence and has not run. Frame time, authored asset appearance, real save/load, networking and owner acceptance are unmeasured.

Proposed project overview row: **Quartermaster | Q01–Q06 (6 phases) | Implementation started, not playable | Portable Q01 bank fixture and selected Q02–Q06 rules tested | Next: Core-admitted bank scene and real save/revisit.** Keep the design percentage uncredited until there is a playable receipt; do not use file counts as completion.

The component is inert unless created explicitly. No existing release or character route depends on it. If the slice is parked after admission, retain any stored record and skip new commands; do not silently delete the fixture state.

## Q03 follow-up: image and command bounds

The QMC1 byte image is an optional world-owned record, not a new save file. The stand-alone module accepts one trusted stock view and a host-approved project action. The fixture supports 32 records, one recent exact receipt, and a monotonic sequence; older attempts are stale, never re-applied. Test with independently changing stock, denied access, competing projects, corrupt/reloaded records and a full ledger. The host must mint unique claim IDs, authenticate the actor against the chosen project, and bind the snapshot to the existing save generation. Staged/consumed ranges keep exclusive occupancy. Release does not return moved physical goods by itself. Consume does not cut or mint items; integrate it in the same world transaction as stock transformation. Compaction of consumed receipts and general inventory ownership are not included. No defaults change for the player.

## Q02 follow-up: nested packing and expedition plans

`PackGraph.h` validates a bounded projection (64 records, eight parent levels) of the existing authority's custody graph. A packed pouch contributes its own exterior volume plus its gross mass to the parent, with no double-counting. Moves preserve every identity and descendant edge, refuse invalid/cyclic/full/sealed destinations, respect pins and host-resolved access and support, and reject stale revisions. Removing a pack moves its entire subtree while the pinned belt camera stays equipped. Geometry is coarse orthogonal fit, not spatial collision packing; the caller must resolve clearance, slots, mounts and real support. This module is a proposal, not a new authoritative inventory or save.

`ExpeditionPack.h` plans at most eight already-resolved roles with four host-authorized destinations each. It tries preferred placements, then bounded alternate placements without publishing intermediate changes. Missing required roles preserve the old arrangement unless partial packing was explicitly requested. Missing optional roles are counted; search exhaustion with unresolved required roles is distinguishable from a definitive no-fit. A successful batch advances one revision, not one revision per item. The caller must resolve actual local stock, report specific missing IDs and revalidate permission/clearance under the shared transaction.

Dec 22 independent Linux GCC C++20 strict-warning run: all seven Quartermaster portable suites and two existing equipment regressions passed (nine executables). New tests cover nested mass/volume, moving a full pack without moving belt gear, denied and stale moves, cycles and seals; expedition tests cover alternate placement, pinned gear, missing roles and explicit partial packing. Windows runner includes both new tests, but Windows/MSVC and Unreal were not available for this follow-up. No native gameplay or live world save has been changed.
