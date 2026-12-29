# A wheel on a generated creek

The [watermill walk](WaterMill.md) adds a separate retained intake and switched cradle. Play in a hosted terminal from the root of draft #203. Use a fresh file and Python 3 with a C++20 compiler. Start the same command for each column, entering one command per line down that column.

```sh
python3 Tools/Aether.py --shore --play /tmp/first-creek.ae
```

| First visit | Return | Return again |
|---|---|---|
| river | resume | resume |
| stream survey | stream survey | advance 39 |
| inspect | lay pair | advance 1 |
| sketch | advance 3 | unbind |
| recover | works | natural |
| gather 101 | unplug line | quit |
| assemble | equip | |
| fit wheel | light | |
| brake | aim | |
| run stream | cast | |
| release brake | steer | |
| run stream | bind | |
| save | stow | |
| quit | advance 20 | |
| | save | |
| | quit | |

PASS in three separately launched terminal processes. The brake refused the first attempt without charging the cell. The second returned 13,501 mL downstream and put 21.6 J in the cell. The paired line was 301 cm. Unplugging let the staff take over the same socket. Core 41 retained 300 J. On the third visit binding 21 had 200 J, then 5 J, then 0 J at 64 s on the journal clock. I released the socket and returned to Natural. Use a fresh path to start again. Save before quitting to keep changes.

**What was supplied**. The bank, lamp, loose branch 101, fittings, wheel kit and their positions are test fixtures. The player recovers the crystal, chooses the branch, assembles the staff and fits the wheel. The water comes from the production v7 terrain, drainage and discharge code. The terminal selects the first eligible drop on that course. It skips UE placement, wet contact and sight checks. This does not demonstrate a walk to Willowbend or a naturally occurring cherry.

## Confluence and Ingenuity

* Tests/Aether/Course.h generates seed 1166 at 257 by 257 samples with Coast::TerrainHeight, TraceCreek, Catchment::Gather, Rill, FocusRapids and Discharge. The catchment covers 5,424 m². Spring baseflow rounds down to 333,235 mL/s. The first 321 mm drop needs 13,501 mL. Each accepted second intercepts at most 10% of baseflow and at most 15,000 mL. There is no stored storm bonus or catch-up. The diverted water returns within the same step and cannot fill the separate five-litre race.
* 13.501 kg × 9.80665 m/s² × 0.321 m gives 42.5003 J gross. The 80% runner supplies a 34 J stroke. Excess and losses stay in the work and electrical ledgers. Storage gains 21.6 J. Tests/Aether/Run.cpp checks the combined residual within 1e-7 J for floating point arithmetic. A separate read powers the lamp for 20.9032 J of work. Repeated, early, reversed, padded, invalid and unauthorized strokes fail. A second terminal turn after resume reports 27,002 mL cumulative return.
* Native source only. Creek.cpp registers a single RunOfRiver for a connected fit without the obstacle fallback. AIsland::DriveRunner validates world, terrain, sight, current forward flow, depth and downstream contact within 12 m. The fitted telemetry remains read-only. The world ledger admits a single load per elapsed second. The accepted receipt persists with the cell. Neither a load nor unused flow accrues offline.
* On [Windward](WorkingShore.md#proposed-native-controls--not-run) choose a dry site by a fitted stream. Fit the wheel, release the brake and select Stream runner in Grimoire. Close the book, face the mount within 3.5 m and hold Backslash for one second. Compare the coast and a braked wheel. Check the lamp with Lay pair. The later watermill walk tests two ordered loads on retained water. Continuous operation, the named mill and actual UE channel contacts remain open.
* After the [workshop charge](WorkingShore.md), stop the mechanism, close the editor and save. Return to the location indicated in Grimoire and reopen the ordinary workshop from the front. One charged installation is paired with the same Waymark. A fresh survey must match its footing within 1 cm. Obstructed placement retains the pending image. No offline motor integration. Unpaired boards keep their original lifecycle.
* A failed restore exposed the distinction between an explorer and the registered installation anchor. Tests/Aether/Workshop.cpp now rejects the wrong anchor and checks the world, corrupted bytes, old binding and second admission. V3 preserves the 8 J export omitted by older machine formats. A cold read restored 66.81780369 J at the pack and 593 J at the staff. Existing V1 stayed 1,716 bytes. A paired record that cannot fit in the 32 KiB extension must refuse the save.

## Driftwood and Verdant

Choose Bow light with the staff stowed and board alone. Release confirm before holding it. The proposed native mount follows the heeling hull. Driftwood checks the sole attached driver, current craft, island and clear view. A second occupant, camera change, lost input, cancel or teardown ends the lease. Tests/Aether/Bow.cpp paid 5 J per started second, retained 590 J after two payments, recovered no lease on read and stopped at 30 s. These are grant tests. No passenger transport, peer authority or moving-cabin proof.

Verdant::Arbor::StandingCut is disabled by the admitted data. No registered standing form has species prunus_avium. Tests/Aether/Cherry.cpp rejected every registered form and an unknown form. The existing accepted marked-tree callback is an independent stock test. Verdant must supply the measured form, exclusive live lease, survey, current support evidence and retirement transaction. Publish the incremented nonharvestable source together with the Waymark bytes in FirstLight::SettleCherry or commit neither. Do not relabel the display trees.

## Evidence and remaining scope

Run the [three portable commands](ShoreWorks.md#reproduction) and [owner controls](WorkingShore.md#owner-decisions-and-verification). These exercise genuine portable headers. Candidate.py is a temporary header overlay. Keep [all twelve phases](FirstLight.md#evidence-by-phase-and-owner) partial. The remaining invention catalog includes full moving lifts, rail passengers, weather-controlled buildings, powered aircraft and a navigable airship. No UE 5.9 UHT, compilation, native restart, input, rendered walk, GPU trial, peer, packaged or optional asset result. No live Foundry request. Core retains integration.
