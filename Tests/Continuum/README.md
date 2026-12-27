# Willowbend cold return · CT01–02 and W01-13

**Portable proof only.** The first observable change is one beam in bay 11 after the writer exits. Piece 43 still belongs to the same supports, items 101 and 102 are still loose and opening 12 is empty. No launcher, input, camera, player profile, practice save, shared writer or Unreal build changes. The ordinary route stops at the missing admitted Willowbend site and host installation command.

## Run from the repository root

Use a VS 2022 x64 developer PowerShell, Python 3.12 and a private scratch directory on a filesystem supporting hard links. On the AERO host run the current per-drive reserve check before compiling. The tested bounds were 64 MiB on C and 128 MiB on D with scratch on D. Set `$work` to an existing private directory outside Git.

```powershell
cl.exe /nologo /std:c++20 /EHsc /permissive- /W4 /WX /utf-8 /ISource\UnwrittenLands /ISource\UnwrittenLands\Verdant /ISource\UnwrittenLands\Engineering "/Fo$work\Return.obj" "/Fe$work\Return.exe" Tests\Continuum\Return.cpp /link /INCREMENTAL:NO
python -B Tests/Continuum/cold_return.py "$work\Return.exe" --scratch $work
python -B Tests/Continuum/cold_return.py "$work\Return.exe" --scratch $work --legacy "$work\legacy.sav"
```

The first run needs no player files. For the second use a **disposable copy** of an empty-construction, nonzero-digest Windward Waymark with UE 5.9 tagged properties. The test reader projects identity and HomeData only. It preserves the other property bytes, including the reel, in derived test images. It cannot adjudicate a native landing. Each action launches a new portable process in a temporary private profile. The runner removes only its own scratch profile. Never point a production slot browser at those outputs.

An optional `--foundry <trusted Beam executable>` runs the independent portable writer and reader from local revision `efc6338856dcd068269a64b63f8ab68c0ca3656d`, file `Tests/Foundry/Beam.cpp`. Build in that revision with its supplied CMake target or define `BEAM_REVISION` to the quoted SHA and compile it separately. All seven binary records must match, including the encoded installation receipt. The default suite exercises the same rack transfer without requiring that branch. This is separate from native queue dispatch.

## Before and after

All identifiers in this table are fixture aliases. The seed and real world GUID stay private.

| Observation | Before | Cold load and replay |
| --- | --- | --- |
| Core generation | 1, prepared | 2, repaired |
| Echoes and Homestead | Site 500, masonry 40, bearings 41 and 42, openings 11 and 12 empty | Same three anchors. Piece 43 at socket 0, turn 0 on bay 11. Opening 12 remains empty. |
| Material | Source 95, 14,000 g. Cut 620 made 100 at 12,000 g and offcut 103 at 1,800 g, with 200 g loss. | Same chain, definition 70 v3 and item 100. History 1000 → 1001 → 1003 → 1004. |
| Custody | Handoff 779, owner 7 on tile 14. Stack 90 revision 8 contains 100, 101, 102. | Operation 780. Owner 8 on tile 15. Stack revision 9 contains 101, 102. Assembly 501 revision 4 → 5 holds 100. |
| Camp and canoe | Gen 3, tent 44, fire 45, craft 60 at mooring 61, hold 303 contains sealed 304 with 305 | Gen 4, identical IDs, graph, manifest and last transfer. No second landing of the crate. |
| Machine | Ticket 601, one belt, six leads, 76.817804 J stored | Same pins, wire identities, cuts, belt endpoints and charge on a fresh scratch binding. |
| Absence | World time 600 s, logs 9, rack 1 of 7 | At 7,800 s, six processed, logs 3 and rack 7. Useful work 5,400 s. No work in the last 1,800 s. Event 900 once. |
| Separate prepared-stock probe | Rack 20 holds 100 and 101, stack 30 receives 101 | 100 remains on rack, 30 empty. Receipt 77 binds 101 to frame 900 slot 2, history 1001 → 1100. No inferred cut. |

The two-hour case uses a supplied 900-second work fixture and compares eight steps with one interval. The Ingenuity rig runs on a crank, stores energy, then stops for its idle-only capture. This does not simulate a waterwheel, a running machine save, a sailing canoe or actual currents. Driftwood supplies the future persistent craft, hold and mooring grants. Peers and elapsed production are boundary fixtures. The host response contains only operation, event, member, piece and remaining quantity. Shared history exposes only permitted site and milestone keys. Personal media and journals have no fields here.

On the 4,908-byte schema 3 copy, the installed image was 14,383 bytes and the extended image 31,986 bytes. Two opens and all retries retained identical source hashes. The synthetic schema 1 control produced 10,000 and 27,603 bytes. Each suite ran 48 Continuum processes. With the optional probe, two additional owner processes per suite produced matching records.

## Failure controls

- Exit 71 after flush and validated readback, before publication. Reopen the entire prior state. Exit 72 just after publication, before acknowledgement. Reopen the entire new state. Repeat for elapsed work. The store uses exclusive temporary files and a no-replace hard link. A later save must succeed even with an orphaned temp. These are process exits, not a power-loss test.
- A forced short write and a changed readback leave the old generation usable. Do not actually fill a disk. Corrupt the newest copy, explicitly preview the preceding complete image, then confirm a new generation 3 from 1. Reopen it and verify the damaged 2 and original 1 are unchanged. Two damaged copies give no world. A newer schema or different identity never silently falls back.
- Reject a stale transfer, a changed retry, denied permission, missing bearing, occupied neighbor, malformed or mixed snapshot, oversized save, missing craft or bad machine. A late read checks the current First Companion island and permission again. A replay returns a receipt without a writable proposal. A practice bank receipt cannot become a world grant.

## Core integration boundary

1. In `Horizon.h` and `Waymark.cpp`, Core's current UWaymark carries identity, recipe, player, reel and HomeData. `SoloIsland` and `AIsland::Visit` restrict access to standalone dry returns. `Store` writes a unique slot and compares bytes, but has no cross-region receipt or publication marker. `Homestead.cpp` validates up to 8,192 bytes of fixed v1 records and rebuilds its session serial. It does not persist stock or an Echoes site revision. Quartermaster practice has its own solo receipt namespace. `Horizon.cpp` checks the First Companion identity, authored revision and digest before admission. None of these owners currently publishes the combined generation.
2. Pin the full world and map from Core and the separate world key, rules, tile keys, site, material revision, stock and anchors from the admitted owners. Resolve legacy arrival marks without a digest via Core first. Keep the original save unchanged. Never derive the stock key by truncating a GUID. Have Homestead admit a one-piece append against the old snapshot. Pass both HomeSave projections to `StageRepair` with the host's current access, selection, event and sequence. It uses Quartermaster's actual selection, installation, receipt and trace. V1 carries a single stack. V2 preserves the separate remaining rack and delivered stack.
3. On the game thread use `NativeWaymark::Capture` on the staged UWaymark. Core supplies `Publish` with a private, exclusive store and a monotonic generation. Keep the whole envelope under 65,536 bytes. Flush and reread an unpublished image, check the current predecessor and expose a single immutable name atomically. Keep these envelopes outside legacy *.sav enumeration. Only after success make the staged custody and placement visible and acknowledge. Release temporary claims on failure. The Continuum headers perform no file or live-world writes.
4. Core supplies committed names only to `Recover`. Open the selected generation against independent world and site pins before changing the live island. Use `Explain` in the existing Journey result channel. Preserve unavailable or damaged images. Require an explicit restore with no active sessions and safety copies. A real restore needs owner ticket and branch reconciliation. Use `NativeWaymark::Decode`, retain the UObject through async work and preserve the normal reel, terrain, Homestead fit, collision and safe landing gates. For camp records supply an owner-approved `ValidateCamp` using `OpenCamp`. Resolve both ends and consume the real activation ticket only once at final admission.
5. Fellowship rechecks current inspection rights and calls `CompanionReceipt` on the host only after readiness. Do not distribute the generation itself. A shared observation must not grant build access. No peer RPC, live scheduling, new UI or save slot owner is installed here.

## Native route for Core

Use an isolated Windward Development profile, ordinary renderer, normal first and third person, no practice flags. Admit a real Echoes bay, stock mapping, accepted Homestead pose and single host save transaction. Guest delivers the selected prepared beam. Host confirms in Build. Record IDs and totals, close both processes, restart the host on the same world and rejoin from a new guest process. Walk back from the bend and inspect both openings, supports, stock and receipt. Reverse roles. On separate copies interrupt before publication and after commit before acknowledgement. Check safe footing, wire activation, cargo and denied media from the guest side. Keep personal captures local.

**Not run** · Unreal compilation of the native bridge, real placement, terrain/collision and host writer, peer transport, live rights, physical work, independent world forks, ordinary package W01-13 and player acceptance. Core owns the lease and publication. Omit this range and its dependents to roll back. Keep all generations and the original Waymark. Resume on owner hook admission, a matching specialist case or a concrete failed comparison.
