# Willowbend specialist replay

This branch adds proposals, an optional native Homestead repair path and portable tests. The Build entry requires a Core provider. A passing fixture gives no native, network, weather, packaged or player acceptance.

## Portable route

Use an x64 VS 2022 Developer PowerShell at the clean branch root, with Python 3.11 or later and Git. Set `$work` to an existing empty private directory outside the repository on a volume supporting hard links. Check local storage admission before running. Use a disposable shell because the commands set its temp directory.

[owners.py](owners.py) exports committed headers and selected fixtures for this revision and six local owner commits. All seven revisions must be present. It fails on a missing object. Keep the pinned inputs together for comparison. A newer owner commit needs a separate compatibility run.

```powershell
$ErrorActionPreference = 'Stop'
$work = (Resolve-Path -LiteralPath $work).Path
if (Get-ChildItem -Force -LiteralPath $work) { throw 'Use empty scratch' }
$env:TMP = $env:TEMP = $work
$u = Join-Path $work 'owners'
python -B Tests/Architect/owners.py $u
if ($LASTEXITCODE) { throw 'Missing owner projection' }

$flags = @('/nologo','/std:c++20','/EHsc','/permissive-','/W4','/WX','/utf-8')
foreach ($test in 'Beam','Formwork','Services') {
    cl.exe @flags /ISource/UnwrittenLands /ISource/UnwrittenLands/Engineering /ISource/UnwrittenLands/Verdant "/Fo$work\$test.obj" "/Fe$work\$test.exe" "Tests/Architect/$test.cpp" /link /INCREMENTAL:NO
    if ($LASTEXITCODE) { throw "Compile $test" }
    & "$work\$test.exe"
    if ($LASTEXITCODE) { throw "Run $test" }
}
$src = "$u/Source/UnwrittenLands"
$inc = @("/I$src","/I$src/Verdant","/I$src/Engineering","/I$u/Tests/Continuum","/I$u/Tests/Keystone")
cl.exe @flags @inc /DARTISAN_TEST_NEIGHBORS "/Fo$work\Cut.obj" "/Fe$work\Cut.exe" "$u/Tests/Artisan/Willowbend.cpp" /link /INCREMENTAL:NO
if ($LASTEXITCODE) { throw 'Compile Artisan writer' }
& "$work\Cut.exe" write "$work\cut.bin"
if ($LASTEXITCODE) { throw 'Write cut' }
cl.exe @flags @inc "/Fo$work\Return.obj" "/Fe$work\Return.exe" Tests/Architect/Return.cpp /link /INCREMENTAL:NO
if ($LASTEXITCODE) { throw 'Compile return' }
python -B Tests/Architect/cold.py "$work\Return.exe" "$work\cut.bin" "$u/Tests/Continuum" $work
if ($LASTEXITCODE) { throw 'Cold return' }
```

### What to check

- **Beam** tests camera rays from both sides of the bearing plane in 24 orientations, 120 mm per seat, rejected turns, short stock, manual placement, undo, cancel, stale references and a blocked exit. The standalone fixture uses level ledges at post height. The combined replay reads the two solid oak pads from the Echoes room. Post faces alone cannot supply this contact. With an obstruction on the outer edge, the fieldbook offers a checked 40 mm inward shift. Add a second obstruction and the offer disappears. A successful automatic fit runs one clearance query and the blocked center tests at most two additional offsets.
- **Formwork** checks one cut across two layers, a zero-volume repeat, exact refill, pinned resize, joinery, a ring, arch, stair, roof seam and spans. **Services** asks Ingenuity to prepare a stand on that deck and checks clearance in a surveyed cellar fixture. These are local drawing coordinates. Earthworks, water, movement, load and installation checks remain with their owners.
- **Cut** writes the Artisan specimen. **Return** carries its delivery, Echoes history, Quartermaster holds and physical graph through Continuum with fresh Fellowship visits. Expect 54 child processes across both role assignments. Each retry must return operation 780, member 100, piece 43 and event 1004 with bay 12 open, stock 101 and 102 loose, and spare 103 on the rack. Reverse uses a 10 mm transverse offset. A 1 mm change in the confirmation must fail.
- **Fitted geometry** checks all 24 turns at each of four sockets. The cold reader rebuilds the measured view from the accepted fixture and its v1 poses. Changing the beam depth, curb or any post height by 1 mm must fail the same geometry check used before a fitted save.
- **Cold controls** start with synthetic legacy data. Each role tests exit before promotion, exit after promotion, damaged staged read and two writers racing one operation. Expect one winner in the race. A different operation competes for a reserved member separately. The roof case reports a blocked full gable because two original timbers cross its clearance box. It checks the sloped patch against all 362 Echoes modules including the approach and adds two posts and a roof in a third fixture generation. Check patch cover at +120 and −100 cm with no patch cover at +210 and −145 cm. The old boards can still shield the last point. The fixture does not measure rain, debit roof stock or connect the rain simulation.
- **Approach** checks a level sweep at 42 cm radius and 196 cm height through the west entrance. From the doorway the original lean-to timber hides the right seat. Follow the corridor north of the gear for the second inspection. Both the first-person eye and the trailing camera must have a clear line to the near lip at their respective stations. The lintel and a blocked aisle are negative controls. This is a box-geometry test with no movement component or rendered images.
- **Recovery** restores Echoes reference reach 17 with 21 approach points, a 37-point path and the accepted offset. No new survey occurs on restart. A different terrain digest, a truncated site or a 1 mm displacement must fail. After a dropped reply, Fellowship's read-only recovery path must produce the same receipt for both roles. A changed history or revoked observation right must fail. Artisan must still find the entire 486 mm offcut and refuse 487 mm.
- `cold.py` creates and retires only its own temporary trials. Hard links model exclusive publication. The optional Camp bytes are a fixture envelope for the rack, claims, pack, measured offset and Echoes site. No live profile, power-loss durability, real peers or new save format are exercised.

## Native integration contract

1. Core supplies one island-scoped [IHomeRepair](../../Source/UnwrittenLands/Homestead/HomeRepair.h) on `UHomestead::Repair`. Bind it only with the matching delivery, save and recovery routes enabled together. Resolve the site, two real seat surfaces, physical member, current rights, equipment and walkable exit on the host. For the Echoes kit call [ReadSeats](../../Source/UnwrittenLands/Architect/MillSeats.h) on the aligned live room and reject a failed read. Check `RoomClearance` and `PatchClearance` along with actual world collision. The reference ledges rise 2,560 mm, 40 mm below the post tops. The 80 mm section needs a 40 mm curb. Reinspect the same selection without reserving or generating a new operation. Reject free, studio and unknown stock. A short scribe needs a new Artisan cut.
2. At confirmation revalidate the full operation including transverse offset, both Homestead byte images, current site and ownership. Use [ValidateFit](../../Source/UnwrittenLands/Architect/Willowbend.h) with the owner headers and an actual Homestead result. Stage the Quartermaster installation and fitted load once. Publish the new ledger, stock, history, claims, graph and receipt in one Core generation. Never run a second repair debit. Resolve a lost acknowledgement from that generation.
3. Keep the HomeSave v1 layout. Route fitted homes through `StoreWithRepair` and `RestoreWithRepair` with a verified receipt, measured dimensions and offset plus the identical measured seat tops for that generation. For subsequent saves, `CurrentBinding` must return the accepted operation and its original survey from the current admitted world, even if the ledger serial has advanced. Homestead compares the live member, anchor poses and any roof patch against that binding. On restore, `MatchesReceipt` must verify the incoming bytes against their own generation before reconstructing the geometry. A bare store refuses fitted data. Never strip its companion record or let a legacy writer overwrite it. Leave the provider unset when the paired reader or writer is missing.
4. Use an admitted private reference fixture or separately qualified site. Echoes rejected mapped candidate 1041 and has no matching mapped acceptance for 1053 at the pinned revision. In an isolated Windward Development profile try ordinary Build → Structure → Tie beam. Select the delivered piece by aim. Check the left contact from the entrance, walk north of the gear for the right one, rotate to a refusal, cycle Align to Free and aim at the right end, then Socket to recover a checked fit. Cancel and compare custody before reselecting and confirming. Verify the exit, both cameras, real collision, restart, unchanged adjacent bay and cover under actual weather with four authorized posts. Align the shed with the beam socket. Check that the low edge overlaps the old boards, both rails clear the lean-to and the shortened side has no patch cover. The ordinary camp catalog does not supply the extra posts.
5. Native admission is currently standalone. Wayfinder owns controller bindings, remaps and routing of `AdjustBeam` for held free placement, dimension steps and undo or redo. Core and Fellowship own peer admission, simultaneous builders, disconnect recovery and role reversal. Run these as separate native cases. The portable results do not clear them.
