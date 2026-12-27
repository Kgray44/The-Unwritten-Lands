# Quartermaster · Field inventory and Willowbend

**Ready for Core integration.** Q01/Q04 and W01-04. Main base `0137dd5d`. Local source and portable tests only. No shared menu, authority, input, save or launcher changes. The first intended difference in Windward is one illustrated **Twigs ×100** card. Browse a single piece only when it matters.

## Custody ledger

These are fixture aliases in separate worlds. The basket never spends the beam offcut.

| World and operation | Before | After |
| --- | --- | --- |
| Field practice, recipe 50 | Stack 20 has 100 distinct twigs. Twig 100 is protected and twig 101 reserved. Stack 21 has 10 fibers. | Basket 800, event 900, consumes twig 142 and fibers 203 + 209. The Artisan control uses 103 from tree 4003 instead. Both independent runs retain 99 twigs and 8 fibers. No second grant from the preview. |
| Willowbend 91, cut 778, recipe 620 | Source 95, event 1000, tree 1020, 14,000 g | Beam 100 at event 1001 weighs 12,000 g and measures 3,240 mm. Offcut 103 at event 1002 remains on rack 89 at support 14, 1,800 g and 486 mm. Trim and kerf account for 200 g. Stone 96 stays put. |
| Delivery 779 | Giver 7 offers 100 from rack 89 revision 1. Stack 90 revision 7 holds 101 and 102. | After receiver 8 accepts, rack revision 2 retains 103. Stack 90 revision 8 holds 100 at event 1003 plus 101 and 102. The physical support moves from 14 to 15. |
| Fit 780 | Reserve the whole member for site 500 v6, assembly 501 revision 4, bay 11. Definition 70 v3. | Receipt 780 advances the assembly to 5 and stock to 9. Installed member 100 at event 1004, piece 43. Opening 12 stays empty. No 100 in loose packs. |

## Owner hooks

* **Wayfinder** — In `ComposeGameplayMaterials` mount one retained `SQuartermasterTwigCard` with the existing `SFieldMaterialIcon` as its illustration. Bind ReadingFont and ListHeight to current settings, Origin to permitted place names, OnEmptyFocus to the next pack control. Route remapped Back to Fold when inspecting, and directional actions to Step if the menu consumes navigation. Native scrolling is immediate. Keep fibers and baskets in their own sections. Preserve the folio and Living Air changes if admitting the separate FieldStacks branch.
* **Field** — Pass `InspectFieldStack` the visible live stack from `FieldAvailability`, its authorized event window and optional measured grain. Refresh on stock, claim, visibility or survey changes. No inferred grain. Keep the selected reference separate from inspection. In Pick submit the displayed group, revision, count, choice and exact reference. Resolve once with a host operation, actor and seed via `ResolveFieldPick`. Retain the resolution until acknowledgement. Recheck against current availability before using the selection in Artisan. A changed operation needs a new request. Mark and MayMark require the owner's explicit protection rights. Use `SetFieldFavorite` on staged ordinary stock only. Omit Mark for the fixed practice kit, whose journal replays recipes only.
* **Core and Fellowship** — Validate exact live world, role, site, support, consent, access, capacity, freshness and reach on the host. Before accepting 779 call `StageBeamDelivery` and `StageBeamLoad` against the same snapshots. Publish both or neither. Retain the accepted offer with the transferred event as `BeamArrival`. The stack is a membership view of physical support. Never count both. Resolve the measured StockPiece from Keystone and reserve against the live shared MaterialClaims with `ReserveBeam`. Keep the immutable hold per operation. Project it into all consumers. Recheck rights and expiry on confirm.
* **Architect, Homestead and Continuum** — Pass the accepted bay and approved order to `StageBeamInstall`. Require `StageFittedLoad` and the same installation receipt from the proposed HomeData edit. Core commits once with consumed claims, history, both stock locations and the placement. Discard staged writes and `ReleaseBeam` on failure, expiry or disconnection before acceptance. Preserve committed work after acknowledgement loss. Use `ReadBeamDelivery`, `ReadBeamInstall` and `LocateBeam` only on authorized durable snapshots. A mixed or missing location requires reconciliation, never a replacement. The current shaped-chain Continuum fixture stores offcut history separately and rejects offcut membership in its optional Rack field. Core still needs to carry the physical rack, operation bindings and claims together through recovery.

## Reproduce

In a VS 2022 x64 developer PowerShell at the repository root, use a fresh private directory outside Git for `$work`. Check ReserveGuard first with 64 MiB C and 256 MiB D when scratch and TEMP are on D.

```powershell
foreach ($case in 'FieldStack','BeamDelivery') {
    cl.exe /nologo /std:c++20 /EHsc /permissive- /utf-8 /W4 /WX /Od /ISource\UnwrittenLands "/Fo$work\$case.obj" "/Fe$work\$case.exe" "Tests\Quartermaster\$case.cpp"
    if ($LASTEXITCODE) { throw $case }
    & "$work\$case.exe"
    if ($LASTEXITCODE) { throw $case }
}
& "$work\BeamDelivery.exe" write "$work\beam.bin"
& "$work\BeamDelivery.exe" read "$work\beam.bin"
```

* Field exercised 1,024 seeded draws covering all 98 eligible IDs, a retained random retry with another seed, stale counts and consumed parents, reserved and protected exclusions, 97 + 3 split/rejoin, full and interrupted transfers, 8/2/1-row navigation and basket replay. Beam exercised refusal, simultaneous intents serialized by the host fixture, duplicate and out-of-order requests, redirect to bay 13, cancellation, failed fit, expiry, disconnect, separate-process decode, duplicate loose copies and authorized replay. The reader supplies pinned fixture identities independently. It does not load a production save.
* Optional combined checks use one source tree with the matching owner headers. With Gibbs `9594eeff` WorldGatherProposal and WorldGatherInventory use `/DQM_WORLD_GATHER` on FieldStack. The proposal test observed 100 distinct pieces. The existing empty journal committed 24, then returned Capacity without mutation. A larger admitted durable gather path is outstanding. With Continuum `ca305e8e` source and Fixture.h use `/DQM_CONTINUUM /ITests\Continuum` on BeamDelivery for StageRepair and Rejoin with synthetic HomeData. Run Artisan `ce143dbc` Tests/Artisan/Willowbend.cpp with `/DARTISAN_TEST_NEIGHBORS` and Keystone `d7f28cdb` for the actual cut and material checks. Keep assertions enabled.

## Native routes still open

* **Registered regression only** — Quartermaster in an isolated Win64 Development Editor Windward profile. The existing probe focuses crate, cradle, wall bay, rail and drawer. It checks immutable revisions 3/5/5, explicit older and newest restoration and resumed coil pickup at revision 6. The standalone bank writes sorted `.delivery` files under Saved/QuartermasterPractice and validates them through RecoverPractice and RestoreRecord. The basket journal separately replays its fixed training kit. Neither populates world stock.
* **Ordinary Field** — After Core admits a persistent source owner and Wayfinder mounts the card, gather 100 distinct twigs in Windward without practice grants. F10 → Field inventory. Keep one safe and reserve another. Check one card with 98 free, choose one, retry a random choice, inspect all 100 including protected ones, favorite and unmark an authorized piece, move three and return them. Repeat during stock changes, with a full pack and after restart. Test both cameras, pointer, keyboard and controller, large text, contrast, reduced motion and return from the last row to the pack. Check the selected ID again at a reachable weaving tray. Ordinary native play and visual acceptance are unverified.
* **Two peers and cold return** — In one admitted world have a guest deliver the cut and the host fit it, then reverse roles. Reject changed stock, wrong bay, failed fit and competing claims. Interrupt before handoff (giver rack), after handoff but before installation (receiver staging), and after durable fit before acknowledgement (installed only). Fully close both, reopen the same world and rejoin. Compare operation, stock, offcut, both bays and home from both views. No second debit or second beam. Networking, cold world restoration, package and owner acceptance remain open.

**Rollback** — Omit this range and dependent bindings from the candidate. Preserve source, previous compatible world and all receipts. Resume on owner integration, a matching specialist case or a concrete discrepancy.
