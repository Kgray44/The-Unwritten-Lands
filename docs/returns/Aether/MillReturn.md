# The miller's thread

**Playable on hosted Linux in the terminal.** Return to a lantern you powered with the crystal that crossed the wheel. The ground, stream and discharge come from Coast v7 seed 1166. The bank is an isolated exercise. The lamp, regulator, wheel fittings, work surface, two loose branches and broken brass with its crystal are test stock. The command does not publish them into an ordinary world.

## Play

From the private checkout with Python 3 and a C++20 compiler, start a clean journal outside the tree.

```sh
D=$(mktemp -d)
python3 Tools/Aether.py --shore --play "$D/mill.ae"
```

Enter each line. The first branch becomes the shaft. The second carries the crystal. Open the book at any stage to see its progress.

```text
millbank
inspect
sketch
recover
gather 101
assemble
fit wheel
equip
feed
advance 14
stow
gather 102
mount courier 102
detach core
sling core
cross span
advance 1
book
advance 2
dock core
run stream
advance 1
charge dock
sling core
cross span
advance 3
dock core
seat core
unlash
book
equip
light
aim
cast
steer
bind
stow
advance 20
save
quit
```

Relaunch the same command in that shell. Enter `resume`, `book`, `provenance`, `advance 39`, `advance 1`, `unbind`, `natural`, then `save` and `quit` if you want to keep the dormant state.

**Observed in an interactive hosted terminal.** Binding 36 came back with 200 J and 40 s left. The last second went from 5 J to 0 J. The core stayed at 108 J. Crystal #41 and shaft #101 were on staff #900. Branch #102 was back with maker #9. Operating the lamp used its own 300 J transfer. Elapsed game time, independent of time spent away, was 42 s on return and 82 s at depletion.

## Stop and recover

* During travel try `catch spar`, then `lower core`. The catch dissipates the paid packet. The core returns to its departure support. Lift again with `sling core`. After landing use `dock core`.
* Save after the first second in motion. Relaunch and enter `resume`. Measure again with `calm` before `advance 2` or leave the sky unknown and advance to trip the catch. Neither the turbine nor an installed workshop action can skip that check. A changed bank refuses restore without overwriting the original.
* If the cell is low, use the runner again or turn the hand crank with the crystal docked. Use `release brake` for a jam. Recharging from the cell needs headroom for all 8 J. Repeated confirmation in the same second cannot drain a second packet.

## What was measured

| Stage | Result |
|---|---|
| Generated terrain | Brass at −7908, −5022, 3425 cm. Water sample at −8000, −4800, 3393 cm. Twenty dry samples check the two pad approaches and full spar sweep within 5 cm of level. Dynamic actor clearance still needs Island collision. |
| Suspension | Quartermaster PrepareCargo and AdvanceCargo verify the manifest and move #41 from #9 through #53 to #48 and back. The graph remains the sole owner. The 720 g branch and 40 g crystal travel 60 cm with 40 cm lift. Each three-second stroke costs 11 J. The 200 J station finishes at 178 J or 167 J with one catch and retry. |
| Power | 13,501 mL returned across 321 mm of fall. The runner sent 34 J to generation. The cell received 21.6 J, with 12.4 J conversion loss. The dock spent 10 J, adding 8 J to the 400 J crystal and 2 J heat. Final cell 11.6 J, heat 14.4 J. |
| Persistence | Waymark-compatible Reach replay restores the suspended item, energy and log. The Grimoire derives travel and receipt marks from those records without advancing time. No transient guest ticket enters the save. |

## Independent guest exercise

Use another clean directory and two Linux terminals on the same hosted machine. In one, run `python3 Tools/Aether.py --shore --play "$D/crew.ae" --crew "$D/crew.sock"`. In the other, set D to that same private directory and run `python3 Tests/Aether/Passenger.py "$D/crew.sock"`. The crew host opens its own flat test shore. Start at `inspect` above and stop after `advance 2`, skipping the book. The pilot uses `offer core`. The passenger can `release` or `dock core`. A fresh invitation is required after declining. The pilot uses `crank` once instead of the stream and dock charge, then follows the return from `sling core` through `unlash`.

Pilot enters `enable jet`, then `offer stern`. Passenger enters `accept stern`. Only the pilot can enter `stern second`. Passenger can `release` or disconnect. After a refused water or gate trial use `wait` for the next offer. Pilot can `dismiss`, `save` and `quit`.

The two-seat **tow tank** uses Driftwood Hydrostatics with two 76 kg crew, a 42 kg hull and 120 steps over one paid second. In 2 m water the core went from 417 to 402 J, with 10 J jet work, 8.85337 N s impulse and 0.0230712 m travel. At 30 cm depth intake refused. A gate 1 cm ahead of the bow blocked the trial stroke before commitment. Neither refusal spent energy. A lost passenger, revoked permission or stale ticket prevented the next stroke. Only accepted energy and elapsed time persist. Hull pose, passengers and grants are local to this instrumented test. These are separate Unix processes. No Unreal peer was run.

## Evidence and admission

* **PASS** `python3 Tests/Aether/MillReturn.py` and `python3 Tests/Aether/MillReturn.py --sanitize`. Each transition starts another executable. Checks include five attempts to bypass the weather catch, unchanged save on duplicate docking and charge, the lamp on a subsequent cold start, recovery and altered-site rejection.
* **PASS** production CoreJourney and Linux Passengers tests, normal and ASan/UBSan. The guest cannot claim the core, control the pilot, reuse a ticket or change the destination. The test harness includes both in `python3 Tools/Aether.py`. Use `--sanitize` for instrumentation. Candidate.py stages pinned headers separately.
* **PASS** independent Quartermaster CargoJourney, PackGraph, InstalledMembers and IndividualHistory plus Artisan ForestToBench with GCC C++20 warnings as errors. ForestToBench starts with a supplied lot. Its billet receipt does not grant a second lot to a world or authorize a mobile passenger support.
* **FAIL** unchanged Character/Tests/ExplorerDrapeTest.cpp line 388 with GCC C++17 -O2 and EXPLORER_TEST_MAIN. Settlement difference (1.95, −0.60, 0.32) missed the squared threshold 4.
* **NOT RUN** UHT, UE build, real controls, rendering, display scaling, native restart, multiplayer, package, optional vendor assets and performance. The source adds Thread selections to Wayfinder, moves one existing stone with the support, checks Island ground plus the existing sweeps, and offers Unwritten.Aether.CoreJourney. On an eligible hosted-only machine build Editor and Development, check Shipping exclusions and run that case. In disposable solo Windward enable Awakening at the built unlit shore lantern. Use a clear Homestead table near the fitting. Open the Grimoire, select each Thread step, close and confirm in the world. Verify no dismissal cast, blocked tips, wet pads, interruption, save and two process restarts. Test separate peer endpoints only after seat ownership is admitted. Keep Foundry disabled.
* **Held** ordinary passenger deployment needs a retired long-stock delivery, independent component issue, durable mobile support with transform and occupancy owned by the world, and authenticated seat recovery. See [lift shop](LiftShop.md). Of 1,705 generated parent trees, zero were registered sweet cherries. A field twig and a surveyed berth confer no timber, hull or kit rights. No changes to owner registries or supplied ordinary-world stock.
