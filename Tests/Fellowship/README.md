# Fellowship · Willowbend recovery

**FS01–02, W01-12/13 · portable only.** A dropped acknowledgement can be answered from the committed repair. Neither peer sends the other a save. Nothing in this return enables hosting, alters solo play or binds a new input. The native two-player outing remains **NOT RUN**.

## Reproduce

Run from this checkout with VS 2022 x64 developer PowerShell and Python 3.12. Set `$out` to a new empty private directory outside Git and the queue. Check both volume reserves first. Allow 64 MiB on C and 128 MiB on D for this small build with scratch on D. Admission and Channel need only main and Fellowship. The joined fixture needs the local owner commits pinned in [prepare.py](prepare.py). That script reads their Git objects without switching anyone's checkout. Keep the projection outside the game and use the header order shown.

```powershell
$env:TEMP = $out
$env:TMP = $out
function Build-FellowshipTest([string]$unit, [string]$target) {
    cl.exe /nologo /std:c++20 /EHsc /permissive- /W4 /WX /utf-8 "/I$out\Union\Source\UnwrittenLands" /ISource\UnwrittenLands "/I$out\Union\Source\UnwrittenLands\Verdant" "/I$out\Union\Source\UnwrittenLands\Engineering" "/I$out\Union\Tests\Continuum" "/Fo$out\$target.obj" "/Fe$out\$target.exe" $unit /link /INCREMENTAL:NO
    if ($LASTEXITCODE) { throw "Compile failed" }
}
Build-FellowshipTest Tests/Fellowship/Admission.cpp Admission
& "$out\Admission.exe"
Build-FellowshipTest Tests/Fellowship/Channel.cpp Channel
& "$out\Channel.exe"
python -B Tests/Fellowship/prepare.py "$out"
Build-FellowshipTest "$out\Union\Tests\Artisan\Willowbend.cpp" Cut
& "$out\Cut.exe" write "$out\cut.bin"
& "$out\Cut.exe" read "$out\cut.bin"
Build-FellowshipTest Tests/Fellowship/Host.cpp Host
python -B Tests/Fellowship/peers.py "$out"
```

The Python driver connects separate scripted guest processes over private socket pairs to an endpoint bound by the driver. It forwards each command to a C++ host through pipes. Each direction uses its own synthetic Waymark, cut and disposable profile. The host exits after the interrupted reservation and again after the completed installation. The guest has no save reader. The third host and guest compare receipts and the driver checks every file for byte equality. Only synthetic aliases appear in the private JSONL trace. The elapsed time is driver round-trip time, unsuitable for game performance claims.

| Check | Expected observation |
| --- | --- |
| Join or leave | Cancel, content mismatch, stale link, changed rights, timeout and an interrupted rejoin cannot authorize a build. Host access survives. |
| Guest approach | On arrival and after each cold host, one exposed sample gives `hidden`. Two samples of the wheel give `visible` only on an authorized visit. No discovery event is written. |
| Before acceptance | Item 100 with history 1001 remains on rack 89. Ending the visit cancels the exact offer and Touchstone ticket. |
| Transfer 779 | Staging stack 90 reaches revision 8. Item 100 has history 1003. A dropped guest fitter releases the hold. A remaining host fitter can cancel independently. |
| First cold open | Generation 2 retains one loose member and no install. A rival, revoked right, expired hold and failed staged readback spend nothing. |
| Fit 780 | One installation of piece 43 in bay 11 takes stack 90 to revision 9 and assembly 501 from 4 to 5. Members 101 and 102 remain loose. Opening 12 remains broken. The oak supports are 2,560 mm above the datum with 120 mm bearing on each end. |
| Second cold open | Generation 3 retains source 95, history 1000 → 1001 → 1003 → 1004, offcut 103 and 200 g loss. Both endpoints read the same result even on a late retry of 779. |

Only a new world surveys Echoes’ reference bank and builds the approach from the bend. The fixture writes the complete pin into the same Continuum generation as the transfer and repair. Each restart reads the stored site at the saved terrain digest, checks the HomeData and runs Echoes’ `RestoredBay` against Architect's measured supports. A truncated approach or altered digest fails validation. The fitted member sits at 756 cm in the fixture. Reversing the roles also moves it 10 mm across the seat. The cold reader rejects the old 760 cm placement, even when it has the correct item, operation and piece. This fixture does not establish native collision or shelter.

The trace's `view` fields are generation, site, bay, untouched opening, transfer, fit, item, source item, shaped history, delivered history, installed history, stock revision, assembly revision and the fixture piece alias. A ready read requires Continuum validation, matching Homestead anchors and Quartermaster custody. Unrelated stock, private questions, albums, personal settings and hidden chart data have no fields in this projection.

## Controller channel

[UFellowshipChannel](../../Source/UnwrittenLands/Fellowship/FellowshipChannel.h) is an unattached, replicated controller component. It sends fixed fields only to the owning connection. No global registration or listener is installed. [ControllerVisit](../../Source/UnwrittenLands/Fellowship/ControllerVisit.h) uses the actual controller, network connection, island and paired expression. [Channel](../../Source/UnwrittenLands/Fellowship/Channel.h) is also exercised by the portable route. The local MSVC syntax check uses existing UE 5.9 generated project includes. The separate method-body check substitutes ordinary declarations for reflection. Neither generates this component's reflected code. Core must run UHT, build, link and qualify both peers.

- Core can create `UFellowshipChannel` as a default subobject in the existing controller constructor. Enable only for the private listen test. Supply `IVisitHost` on authority. Resolve the persistent builder and authenticated actor separately from the ephemeral network connection. Use unique host incarnations and non-recycled connection serials. Call `BindVisit` once per controller with the retained principal's Visit and a bounded deadline in the host clock.
- Gate guest spawn on `MaySpawn()` in the opt-in route. Keep the ordinary offline branch. After First Companion sends ServerReady and the local channel status is Waiting, present the locally checked descriptor. On success `IVisitHost::Admit` re-enters the existing safe landing path. If terrain is still pending, retry on actual readiness. End the pending visit on the host's timeout. A denied guest must leave via Core's connection cleanup.
- Call `Send` with an existing owner-issued operation reference. One command can be outstanding. The same intent resends with the original sequence. A later attempt after reconnect must use Recover. `IVisitHost::Read` can call `Fellowship::ReadMessage` with the matching sealed generation. `Execute` must resolve the exact host-bound intent and actor, compare live reach, rights and versions, and check for an existing receipt before any mutation. Never infer item ownership from a request. Use the accepted operation when notifying each participant.
- Call `CancelVisit` on local cancellation and `EndVisit` on the host before unpossessing, revoking or travelling. EndPlay provides a fallback. `Depart` releases the owner's exact temporary claims and consent. On rejoin discard pending presentation and ask again. Shared pawn, builder, profile, UI and build sources remain with their owners.

## First guest inspection

[GuestSightUE.h](../../Source/UnwrittenLands/Fellowship/GuestSightUE.h) is an optional adapter for Core and Echoes. Use only a separately admitted private mill or a newly qualified reach. Echoes’ mapped review rejected 1041 and did not qualify 1053. Keep the two protected walks and known terrain intact.

- Keep the existing local host on Echoes’ `ObserveFrom`. For the guest’s first inspection, check `FGuestSight::InView` against the locally mounted kit and constrained camera view before sending `Observe`. No pose, hit, pin, observer key or viewport crosses this channel.
- Inside `IVisitHost::Read`, supply the actual remote controller, retained principal, authenticated audience, live request and admitted pin to `FGuestSight::Inspect`. The host traces from its remote pawn’s eyes along the current facing hemisphere and checks the first blocking component for both samples. It checks connection, possession, island, policy and generation again. Reject an unsuccessful first inspection without revealing site data. A receipt retry for an already authorized repair is independent of discovery.
- The result is a draft. Keep it on the host. Core owns event identity, deduplication, commitment and delivery to the private observer after Echoes’ `MayDeliver`. Discard stale drafts. Never infer discovery from the partner's sighting. The host cannot certify the pixels on a remote display. Verify both perspectives and occlusion with two participants.

The portable route uses Echoes’ actual recognition and visit checks with a synthetic obstruction. It does not test UE projection or collision. [SightSyntax.cpp](SightSyntax.cpp) exercises the native adapter with the overlay include directories and the installed UE 5.9 headers. The pinned Echoes `MillFixtureUE.h` line 171 uses `auto* Walker=PC.GetPawn()` where UE returns `TObjectPtr<APawn>`. MSVC rejected this declaration. The syntax check passed with `APawn* Walker=PC.GetPawn()` in an isolated copy. Echoes and Core must resolve this before using the combined header. No Echoes checkout was edited.

## Core integration request

1. **Admission.** Keep standalone independent. In [Horizon.cpp](../../Source/UnwrittenLands/Horizon.cpp) the local controller bypasses the guest wait. The guest's PlayerTick calls ServerReady after local readiness. The server checks world GUID, authored revision and terrain digest. AHorizonMode::Admit requires a safe landing. [Island.cpp](../../Source/UnwrittenLands/Island.cpp) replicates the recipe and WorldId. Bind a host-resolved permanent actor and fresh connection to one Visit before enabling guest spawn. Supply the actual protocol, content, rules and saved generation. Finish only after the First Companion checks and fresh grants. Keep cancellation and mismatch outside the ready path.
2. **Execution.** Resolve the current controller and policy again with AtController. UHomeBuilder currently creates a fresh guest Author. Core must resolve the persistent builder identity. Offer and accept over distinct authenticated endpoints. Quartermaster stages move and hold. Inspect a retry before reserving. Validate both reach and current rights again at confirmation. Use Architect's survey and Homestead's collision, occupancy and placement checks. Publish the actual HomeData, stock, consumed claim and original operation binding through Core's single Continuum barrier. Confirm collision readiness before showing success.
3. **Recovery.** Call Visit::End on disconnect, cancellation or travel. Clear the actual paired expression and Touchstone ticket, cancel offers, release departing claims through Quartermaster and drop the display cursor. Preserve unresolved releases for reconciliation. On restart use a new host incarnation. Open the committed generation before re-admission and send only the authorized projection. There is no shared pose, invitation, forced follow or movement lock to restore.
4. **Native specialist run.** Main's UHomeBuilder::Submit_Implementation and the pinned Homestead repair check require standalone. Core and Homestead must supply the network admission path and real site. The fixture stands in for Core, collision clearance, profiles, controller binding and Waymark publication. No registered default Foundry case covers these peers.

Use a private Windward listen host and a separate guest with disposable profiles and loopback-only binding. Join before discovery, walk from the bend, deliver one prepared beam and fit it through Build. Use separate copies for losses, contention and the reversed grants. Close both processes, cold-start the same paused world, rejoin, walk back and compare each player's observations. Then travel apart and check both views and local preferences. Capture real process identities, deployment revision, receipt and opening state. Keep the linked packaged outing and player acceptance separate. No tracked launcher, pawn, UI, save or build changes are needed to run these portable tests.
