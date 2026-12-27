# Two dogs at Willowbend · MN01–02 / W01-08

**Portable C++ proxy.** The ordinary player route stops before the first dog appears. There is no dog entry in the admitted Wilds catalogue or palette, no live mill binding and no new launcher option. No packaged, visual or player acceptance is implied by these checks.

## Replay

From an x64 VS 2022 developer PowerShell in the repository root, set `$work` to an existing private scratch directory outside Git. Apply the current storage guard before compiling. The local test allowance was 64 MiB on C and 256 MiB on D with scratch on D. No UE build, private assets, network or real saves are needed.

```powershell
$flags = @('/nologo','/EHsc','/std:c++20','/utf-8','/W4','/WX','/permissive-')
foreach ($case in 'Controls','Doorway') {
    cl.exe @flags /ISource\UnwrittenLands "/Fo$work\$case.obj" "/Fe$work\$case.exe" "Tests\Menagerie\$case.cpp" /link /INCREMENTAL:NO
    if ($LASTEXITCODE) { throw "$case compile failed" }
}
python -B Tests/Menagerie/return_trip.py $work
```

For the optional linked test set `$ct` to a clean local Continuum checkout at `ca305e8e5f1656fce0706085f160aa54c80563b1`. This is a separate branch with the same shared sources. Put its include roots first to avoid two different copies of the same headers.

```powershell
$src = "$ct\Source\UnwrittenLands"
cl.exe @flags "/I$ct\Tests" "/I$src" "/I$src\Verdant" "/I$src\Engineering" /ISource\UnwrittenLands "/Fo$work\Willowbend.obj" "/Fe$work\Willowbend.exe" Tests\Menagerie\Willowbend.cpp /link /INCREMENTAL:NO
if ($LASTEXITCODE) { throw 'Willowbend compile failed' }
python -B Tests/Menagerie/return_trip.py $work --continuum $ct
```

The runner uses fresh writer and reader processes and checks that the reader leaves the bytes intact. It prints matched traces. Scores are rest, observation, approach and play. Retreat overrides those scores. Positions are local metres, gaze is in radians, chest is a signed breathing signal, and `ask` means willingness. Only a focused and authorized Touchstone action can turn willingness into a prompt.

| Same room, proxy clock | Dog A | Dog B |
| --- | --- | --- |
| Door, 0.50 s | Orients, no offer | Orients, no offer |
| Door, 2.00 s | Approaches, score 0.79 | Watches, approach score 0.50 |
| Door, 6.50 s | Offers after stopping | Still watches |
| Alone, 18.00 s | Settled on one side of the hearth | Settled on the other |
| Cold return after seven simulated days, same visitor | Approaches to about 1.07 m | Approaches to about 1.23 m |
| Re-enter with a stranger | Approaches | Waits again |

The visitor stands still at (2, 0). Fire and chair use HomeRules half extents. The reserved exit uses HomePhysics door width. Coordinates, room survey, visibility, flat support, visit keys, household rules and interaction tickets are fixtures. There is no offline care debt, forced adoption, ownership field or penalty for declining. Compare swapping sides against swapping traits at 10 and 20 Hz. Exercise two arrivals in reverse order, one departure and a rejoin, blocked sight, moving the chair, lost ground, interruption and opt-out. A held offer must not survive a changed room, a missing hand grant or a new session.

## Shared return

`Willowbend.cpp` borrows Continuum's synthetic tagged Waymark and actual StageRepair, Seal, Open and Rejoin. It places a proposed optional `MenagerieData` byte array beside the existing HomeData in the test image. Both residents reopen with the same site 500 and installed piece 43 in generation 2, two stock items remaining. Corruption of the enclosing generation or duplicated resident IDs must leave the prior output intact. This exercises one combined portable image. Native slot publication, real geometry and network transport remain open.

## Smallest host hooks

1. **Wilds** owns a single admitted domestic site, its two member slots and one `Meeting` per live site. Bind against the current island, census and exact site via [WildsBridge](../../Source/UnwrittenLands/Menagerie/WildsBridge.h). Remain disabled without a site and player opt-in. Use `FirstMeeting` only on explicit initial admission. Preserve anonymous wildlife unchanged. Never reinterpret an existing species index.
2. **Core and Continuum** supply the full world GUID, terrain digest, stable mill and site IDs and a validated, monotone visit per avatar that survives reconnects. Use a persistent, host-resolved profile GUID. A missing identity gets no credit. Encode the 850-byte extension in the existing integrity-checked transaction. Decode on a temporary before binding. Unknown records, missing content or failed validation require holding the original. No standalone slot, replacement animal or client writer. The fixture supports 16 remembered people per dog and never evicts one.
3. **Wilds and Hearth** combine viewer interest before Enter and Leave, increment the residency sequence on re-entry and invalidate earlier contacts. Reuse the existing Sense clock, navigation feet and Walker sight traces. Provide a same-revision supported sweep for the entire leg, the protected exit and stand-up lanes, at most 32 occupied envelopes and the current flat-floor anchors. Check CanFurnish before accepting a move. A suspended window needs fresh safe admission. Distant animals require no fine steps. The proxy turning radius and eye height need rig measurements.
4. **Touchstone and Embodiment** supply the currently focused voluntary offer, matched connection, hand fit and one-use ticket. Recheck every step and release on lost willingness, focus, support, visibility, disconnect or Leave. The owner must add a dog-specific action. Current human pair invitations and seat verbs do not provide it. Keep per-person memory and offers private. Wayfinder owns a small native Ink & Earth cue after visible assent, remapped Use and Cancel, keyboard/controller parity, tap alternative and reduced motion. Never turn the player's camera.
5. **Visible proof still required.** Admit a canine skeletal mesh and skeleton with four planted paw contacts, head/neck, ears, ribcage, muzzle, spine, tail and measured turning clearance. Fit rest, stand, weight transfer, walk, brake, watch, play bow, withdrawal and hand contact transitions. Review ordinary-speed, uncut and name-hidden in both views with sides swapped. Recheck the actual exit and moved chair, host and guest separation, full process shutdown and the same-world rejoin. Solo observation must work without touching either dog. A cue trace cannot establish a convincing performance.

Rollback by omitting this range and any dependent activation. Retain original saves and generation bytes. Core owns specialist admission, the Unreal lease and shared changes.
