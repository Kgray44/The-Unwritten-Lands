# Fellowship · Willowbend recovery

**FS01–02, W01-12/13 · portable only.** A dropped acknowledgement can be answered from the committed repair. Neither peer sends the other a save. Nothing in this return enables hosting, alters solo play or binds a new input. The native two-player outing remains **NOT RUN**.

## Reproduce

Run from this checkout with VS 2022 x64 developer PowerShell and Python 3.12. Set `$out` to a new empty private directory outside Git and the queue. Check both volume reserves first. Allow 64 MiB on C and 128 MiB on D for this small build with scratch on D. The first executable needs only main and Fellowship. The joined fixture needs the local owner commits pinned in [prepare.py](prepare.py). That script reads their Git objects without switching anyone's checkout. Keep the projection outside the game and use the header order shown.

```powershell
$env:TEMP = $out
$env:TMP = $out
function Build-FellowshipTest([string]$unit, [string]$target) {
    cl.exe /nologo /std:c++20 /EHsc /permissive- /W4 /WX /utf-8 "/I$out\Union\Source\UnwrittenLands" /ISource\UnwrittenLands "/I$out\Union\Source\UnwrittenLands\Verdant" "/I$out\Union\Source\UnwrittenLands\Engineering" "/I$out\Union\Tests\Continuum" "/Fo$out\$target.obj" "/Fe$out\$target.exe" $unit /link /INCREMENTAL:NO
    if ($LASTEXITCODE) { throw "Compile failed" }
}
Build-FellowshipTest Tests/Fellowship/Admission.cpp Admission
& "$out\Admission.exe"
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
| Before acceptance | Item 100 with history 1001 remains on rack 89. Ending the visit cancels the exact offer and Touchstone ticket. |
| Transfer 779 | Staging stack 90 reaches revision 8. Item 100 has history 1003. A dropped guest fitter releases the hold. A remaining host fitter can cancel independently. |
| First cold open | Generation 2 retains one loose member and no install. A rival, revoked right, expired hold and failed staged readback spend nothing. |
| Fit 780 | One installation of piece 43 in bay 11 takes stack 90 to revision 9 and assembly 501 from 4 to 5. Members 101 and 102 remain loose. Opening 12 remains broken. |
| Second cold open | Generation 3 retains source 95, history 1000 → 1001 → 1003 → 1004, offcut 103 and 200 g loss. Both endpoints read the same result even on a late retry of 779. |

The trace's `view` fields are generation, site, bay, untouched opening, transfer, fit, item, source item, shaped history, delivered history, installed history, stock revision, assembly revision and the fixture piece alias. A ready read requires Continuum validation, matching Homestead anchors and Quartermaster custody. Unrelated stock, private questions, albums, personal settings and hidden chart data have no fields in this projection.

## Core integration request

1. **Admission.** Keep standalone independent. In [Horizon.cpp](../../Source/UnwrittenLands/Horizon.cpp) the local controller bypasses the guest wait. The guest's PlayerTick calls ServerReady after local readiness. The server checks world GUID, authored revision and terrain digest. AHorizonMode::Admit requires a safe landing. [Island.cpp](../../Source/UnwrittenLands/Island.cpp) replicates the recipe and WorldId. Bind a host-resolved permanent actor and fresh connection to one Visit before enabling guest spawn. Supply the actual protocol, content, rules and saved generation. Finish only after the First Companion checks and fresh grants. Keep cancellation and mismatch outside the ready path.
2. **Execution.** Resolve the current controller and policy again with AtController. UHomeBuilder currently creates a fresh guest Author. Core must resolve the persistent builder identity. Offer and accept over distinct authenticated endpoints. Quartermaster stages move and hold. Inspect a retry before reserving. Validate both reach and current rights again at confirmation. Use Architect's survey and Homestead's collision, occupancy and placement checks. Publish the actual HomeData, stock, consumed claim and original operation binding through Core's single Continuum barrier. Confirm collision readiness before showing success.
3. **Recovery.** Call Visit::End on disconnect, cancellation or travel. Clear the actual paired expression and Touchstone ticket, cancel offers, release departing claims through Quartermaster and drop the display cursor. Preserve unresolved releases for reconciliation. On restart use a new host incarnation. Open the committed generation before re-admission and send only the authorized projection. There is no shared pose, invitation, forced follow or movement lock to restore.
4. **Native specialist run.** Main's UHomeBuilder::Submit_Implementation and the pinned Homestead repair check require standalone. Core and Homestead must supply the network admission path and real site. The fixture stands in for Core, collision clearance, profiles, controller binding and Waymark publication. No registered default Foundry case covers these peers.

Use a private Windward listen host and a separate guest with disposable profiles and loopback-only binding. Join before discovery, walk from the bend, deliver one prepared beam and fit it through Build. Use separate copies for losses, contention and the reversed grants. Close both processes, cold-start the same paused world, rejoin, walk back and compare each player's observations. Then travel apart and check both views and local preferences. Capture real process identities, deployment revision, receipt and opening state. Keep the linked packaged outing and player acceptance separate. No tracked launcher, pawn, UI, save or build changes are needed to run these portable tests.
