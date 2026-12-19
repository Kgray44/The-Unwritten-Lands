# Original Uplands openings on Windows

Core c2755d84, revision 1, 96 tiles each. **Portable precise PASS. Fast arithmetic FAIL for exact physical identity. Windows menu, package, save I/O and native sweeps NOT RUN.** No runtime, selection or shared file changed. The separate 205 continuation and Ravines are excluded.

## Measurements

Local Development UnwrittenLands.Shared.rsp files selected by LivingLandscape.cpp.obj.rsp have /fp:precise for UnrealEditor and /fp:fast for UnrealGame. Both optimize. The x64 MSVC 194435228 replay used the same optimization flags for both. These are isolated results. Measure the actual packaged receipts before enabling any entry.

|Seed / terrain|Trees / bodies / herbs|Stable ordered IDs|Precise trunks / full|Fast trunks / full|
|---|---|---|---|---|
|205 / 1d843395|55 / 48 / 1010|a9003f56c38e9b49|a013381e8894b023 / 01d4c212a12331f8|7bd800770757c866 / 7821fbcd0b891dc2|
|207 / bf9257ba|45 / 31 / 700|dc5f0f852d7265f8|867af61d24268f53 / a8b6ce1995114ac7|ae4a1ede7ca8c0c4 / ff9caa6c028448cc|
|222 / 88e632a1|70 / 62 / 934|3769caf02939f0a5|531aeebca7c613aa / d47448c031f37e0e|c0f4245d0464d9bd / e31201ab0e7660ed|

The physical receipt includes position, yaw, scale, capsule radius and height. All ordered IDs, forms, counts and mask memberships matched. The worst pivot drift was 2.93 × 10⁻¹⁴ m and the worst physical radius and height deltas were 5.55 × 10⁻¹⁷ and 1.78 × 10⁻¹⁵ m. Independently forcing precise arithmetic across the entire optimized replay, including terrain and retained stock, reproduced the precise CSV byte for byte. No tolerance or second accepted stamp was used.

|Seed|Firs / boulders / shingle|Changed indexed disks / held|Changed physical poses / moved pivots|Changed herb poses|Minimum gap, plant / rock / shingle / fir / bank in m|
|---|---|---|---|---:|---|
|205|5953 / 1286 / 1073|752 / 1715|35 / 34|721|.002820 / .026113 / 1.941921 / .005962 / .522735|
|207|3476 / 1250 / 1338|628 / 1376|21 / 21|479|.005870 / .102085 / 1.484203 / .043759 / .004837|
|222|5915 / 1436 / 1578|869 / 2034|38 / 37|638|.004838 / .007756 / .957452 / .012690 / .058259|

The largest indexed disk centre drift was 1.48 × 10⁻¹³ m. Indexed radii matched. The brute-force check includes stock outside the index, both stone groups and the tidal tail. Correcting the test fixture to visit flow obstacles upstream first, as Creek.cpp does, passed Uplands::Inspect for all three rivers including the three rocks on 207. Placement CSVs before and after that correction were identical. The 31 measured slot counts are in [OpeningPermit.h](../../../../Tests/Verdant/Biosphere/OpeningPermit.h).

## Reusing one stamp for creation, load and return

1. Use one immutable lookup for an ordinary standalone authority on L_Windward with authored revision 1. New menu selection supplies the signed entry once. On return derive the entry from the saved schema, world GUID, v8 field (512, 84, seed) and nonzero terrain digest. Preserve the existing schema and reject unknown combinations before releasing the old world. A seed alone cannot distinguish 205 Ravines. Current Island.cpp FreshValley falls through to GenerateCove outside the editor trial. Make the ordinary generator choice explicit for Build, RecipeDigest, Visit and rollback. Verify ReadyValley, producer 54530104, full grid, supported stones and Uplands::Inspect before admitting the reconstructed stand.
2. [OpeningPermit.h](../../../../Tests/Verdant/Biosphere/OpeningPermit.h) is a test-only example binding the original PilotProof and ArrivalStamp to the held counts. Take the ticket from the actual opening owner. Require the same independent live GUID, stock, build token and footprint revision on every continuation and immediately before registration. The synchronous ticket keeps its original epoch and serial of 1. A separate monotone lifetime token must change even on same-GUID reconstruction. No mesh loading outcome, selected menu entry, graphics preset or command line can authorize a saved world.
3. At c2755d84 the ordinary gates in AIsland::Build, FWindwardStand creation, FPilot::Borrow and the StrandPass load guard still require a Cove or an editor trial. Use the same explicit approved identity at those points. Keep Cove-only content checks separate. Preserve the original PilotBatch, three-argument TrunkCandidate and Arbor Stage. Never add revision 2, West or extra bodies to these stamps. Recheck stock and proof before append. Hold the verified stamp and ownership token alongside VerifiedBodies until Clear or ReleaseIsland, including after Job.Reset. Compare all 48 / 31 / 62 registered proxies by ID, pose and blocking body before final landing.
4. Share that permission in Waymark.cpp through SoloIsland, Visit, ReadWaymark, AwaitCove and FinishCove. Retain the existing protected-origin staging, movement suspension, pending-body check, second dry sweep, timeout and fallback. Reuse requires a current verified stand. ULivingLandscape::CoveBodies currently accepts only Cove digests. CheckArrival at this pin explicitly rejects all seeds except 1166. The test verifies this and independently checks ArrivalDetail body gaps of 7.298 / 15.317 / 12.974 m at the origin with a 44 cm radius. Existing stock, terrain, water and actual pawn overlap remain Core checks.
5. The test rebuilt 205 → 207 → 222 → 207 → 222 → 205 with new generation tokens and reversed returning work. Precise accepted 6/6. Fast rejected 6/6 as expected. Controls cover changed world, token, footprint, stock, authority, recipe, digest, producer, edit revision, job identity, empty batch and swapped stone groups. Keep existing published recipes unchanged. For the new entries choose a consistent arithmetic boundary including upstream inputs and verify editor and packaged transforms, masks, K/N/B travel, restart and cost. A late include pragma can miss inlines already compiled elsewhere. See [111 FP](111-FP.md).

## Reproduce offline

Use scratch Source/UnwrittenLands headers at c2755d84 and the Biosphere tests from this return. Run WalkReplay.py with the scratch test path and --passage as in [Passage](Passage.md). From scratch in the x64 MSVC shell with assertions on, use the following. The last command should confirm rejection of the changed receipts.

```bat
set OPT=/nologo /EHsc /W4 /WX /std:c++20 /GR- /MD /Ob2 /Ox /Ot /Oi /Gw /Gy /I Source\UnwrittenLands /I Source\UnwrittenLands\Landscape
set TEST=Tests\Verdant\Biosphere
cl %OPT% /fp:precise %TEST%\OpeningModes.cpp /Fe:precise.exe && precise.exe > precise.csv
cl %OPT% /fp:fast %TEST%\OpeningModes.cpp /Fe:fast.exe && fast.exe > fast.csv
cl %OPT% /fp:fast /DPRECISE_INPUTS %TEST%\OpeningModes.cpp /Fe:fixed.exe && fixed.exe > fixed.csv
python -B %TEST%\OpeningModes.py .
cl %OPT% /fp:precise %TEST%\OpeningReturn.cpp /Fe:load.exe && load.exe
cl %OPT% /fp:fast /DEXPECT_DRIFT %TEST%\OpeningReturn.cpp /Fe:veto.exe && veto.exe
```
