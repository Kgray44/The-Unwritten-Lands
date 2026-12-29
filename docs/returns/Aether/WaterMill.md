# From creek to staff to lantern

**Playable in a hosted terminal.** This is the production portable model with a supplied bank, lamp, fittings, test geometry, wire, loose cherry and accessible ingredient stock. Coast generates the course and flow. Ingenuity accepts or rejects each installation operation and computes its electrical work. No Unreal build, scenery, visual assessment or network connection is involved.

## Short walk

From the root of draft #203, with Python 3 and GCC 14 or a compatible C++20 compiler, run the following command with a fresh filename.

```sh
python3 Tools/Aether.py --shore --play /tmp/mill.ae
```

Enter one action per line.

```text
river
inspect
sketch
recover
gather 101
assemble
fit wheel
fill header
link mill
drive mill
water garden
works
isolate mill
save
quit
```

Relaunch the same command and enter `resume`, `link mill`, `drive mill`, `isolate mill`, `save`, `quit`. A third launch and `resume` restores 3,501 mL in the header, 9,600 in the basin, 300 in the garden reservoir and 100 at the roots. The first 321 mm drop paid 0.718142 J to the mechanism. It pumped water but did not reach charging speed. The plot grew from 10 to 12 cm³. Enter `natural` for ordinary rules. Start a new journal to change the installation site.

## Charge the staff at a higher fall

This is the tested Bash transcript. It uses an isolated journal and the same commands the interactive walk accepts. The repeated turns take time in the world model. The starter feed leaves 15 J of room in the crystal. Its 15 J stays in the separate bench buffer.

```bash
d=$(mktemp -d)
{
  printf 'river\ninspect\nsketch\nrecover\ngather 101\nassemble\nequip\nfit wheel\nfeed\nadvance 1\nstow\nlink mill\nfill high\n'
  for turn in 1 2 3 4 5 6; do
    for fill in 1 2 3 4 5 6; do echo 'fill high'; done
    echo 'drive mill'
  done
  printf 'stream survey\nisolate mill\nfit cradle\nhold post\nwater garden\nequip\nlight\naim\ncast\nsteer\nbind\nstow\nadvance 20\nsave\nquit\n'
} | python3 Tools/Aether.py --shore --play "$d/evening.ae"
python3 Tools/Aether.py --shore --play "$d/evening.ae"
```

Enter `resume`, `works`, `advance 39`, `advance 1`, `unbind`, `natural`, `quit`. PASS across two terminal processes. Selecting the higher reach on a new journal chooses a 5,207 mm fall between segments 4 and 12 on Coast v7 seed 1166. After the first withdrawal the inlet and tail are fixed.

| Observation | Hosted result |
|---|---|
| Header | 37 × 833 mL = 30,821 mL admitted over 37 seconds. After six 5 L turns, 821 mL remains. |
| Tail | 28,800 mL basin + 1,100 mL garden + 100 mL roots. No return added to the creek. |
| Workshop | 85.4244 J shaft input. Pack climbed from 0 to 11.076726 J. |
| Cradle | Removed generator leads. Fitted an open switch and lamp return. The post took 10 J, exported 8 J and dissipated 2 J. Core 41 reached 593 J. |
| Cold read | Installation 57, pack 1.07673 J, core 293 J, binding 107 at 200 J. At 104 s the lamp held 5 J. At 105 s it reached zero. Unbind and Natural succeeded. |

**Refusals and recovery.** An overfill or failed receiver leaves the second available for another load. A dry header, full tail, mismatched board, stale grant, queued wire, conflicting seat or applied brake cannot deliver work. A wired water generator loses its mechanical input when the valve closes. Ingenuity rejects saving this unresolved circuit. Use `isolate mill` before saving and `link mill` to reconnect. Saving after `fit cradle` works with its switch open. A failed save leaves the original intact. The basin is finite. There is no implicit drain or replenishment on restart.

## Authority and scope

* Confluence::RunOfRiver serializes the retained and returned routes against one per-island spring budget. At most 10% of spring baseflow and 15 L per second can be diverted. The displayed channel is a fitted surface. It does not deform, simulate downstream depletion or refill the stores. The supplied five-litre teaching race is independent.
* The shore record owns two 30 L vented tanks. The upper floor lies 30 mm below the fixed head. WaterWorkshop stages two 0.5 s PortV1 intervals against the current tank revision and the real Workbench. WorkshopWater seats the keyed wheel and takes first claim as load 10. Load 20 may spend 0.30 J to raise 100 mL by 20 cm per interval. Unallocated work and brake losses dissipate. No free-standing shaft receipt can supply another board. The terminal supplies the placement. In UE the current walking post, sight lines, installation and distance to the brass gate the action. Physical canal routing and the named Willowbend mill still need their owners.
* The retained water and pump deliveries use integer mL. Workshop energy stays in the owner's full precision ledger. The shore history rounds displayed shaft receipts down to microjoules. Test tolerance is 1e-6 J per stroke. The paired installation requires the same terrain and anchor on re-entry.
* The Verdant issue is upstream of staff fitting. Wildwood chooses spruce, maple and birch forms. Stand contains no registered sweet cherry. A generator study on seed 204 accepted 1,705 parents with scenery vetoes omitted. All matched their published IDs and species. None was sweet cherry. FirstLight::SettleCherry now checks the actual ReadyCanopy, ReadyValley, snapshot, parent and form with the live lease and Artisan evidence. A real registered cherry, signed measurement, physical settlement and atomic retirement writer are still required. No standing cherry harvest passed.
* The stern jet changes the actual Driftwood hull force and reports opposite water impulse. One prepaid second costs 15 J. A 4 kg/s stream has a 10 W work bound. At 24, 60 and 120 Hz input with 120 Hz mechanics the solo control measured 8.79627 N·s and travelled 0.0377259 m over a matched still-water second. Pose, hull and payment are separate. Restart restored 585 J and the enabled setting. A new press requires release and a new live seat. The two-seat portable contract requires a fresh epoch, current roster and passenger connection. Decline, expiry, disconnect, stale responses and revocation cannot grant another pulse. Native Windward admits only the solo helm. No passenger RPC or peer result.
* For the garden try a fresh `river` through `assemble`, then `equip`, `fit wheel`, `feed`, `advance 14`, `stow`, `ember`, `shield`, `arm garden`, `open flue`, `showers`, `advance 5`, `greenhouse`, `works`. The automatic ward spends 10 J at a rain reading of at least 25% and diverts one measured gram into the gutter. It disarms after one trip. The regulated flue moved 40 J to the room from 50 J of fire. The greenhouse can receive 20 J. An absent probe suspends both controllers. These are bounded tray loads.

## Proposed native controls and checks · NOT RUN

Start on the [ordinary Windward route](WorkingShore.md#proposed-native-controls--not-run). Use F10 → The Explorer’s Journal → Grimoire. Close the book and release keys before acting. The proposed defaults are Semicolon to cycle, Backslash to confirm and Apostrophe to cancel.

1. Fit the wheel at the brass. Hold Fill header for one second near a fitted stream. Read mill and garden shows the measured head, retained volumes and shaft input. Direct Stream runner still returns its water. Check stale terrain, near-coast refusal and a saturated header.
2. Fit the workshop on dry ground within 4 m and 40 cm elevation of the brass. Use the [fixture geometry](../../../Tests/Aether/WaterBench.h) as a starting point. Fit a single keyed flywheel, 40 and 20 tooth gear pair, generator and battery. Connect generator 1 to pack 0 and pack 1 to generator 0. Leave the editor. Stow, select Water drive and hold at battery post 0 for one second per 5 L. Recheck approach, interrupted holds, blocked post, stale installation and clearance. Remove the generator leads before saving. Wire the open lamp branch described above and select Workshop to charge the staff.
3. Enable stern assist at the brass, board alone, release then hold confirm in at least 55 cm water. Test a shallow reach, camera change, crew change, input loss and return to shore. Check the lock action at the brass. Driftwood retains boarding, clearance, helm, sail, rescue and disembarkation.
4. Choose Light → toggle following on the path. Equip, choose Light, aim and cast. Walk past unlit, unpacked Homestead lanterns. The one hand-paid mote tries visible positions by the nearest eligible fixture and alternate offsets by the walker. It grants no new binding. Test obstruction, an occupied lamp, reduced motion, stow and menu dismissal. The following effect and all UI remain visually unreviewed.
5. Run the proposed editor check `Unwritten.Aether.Cistern` on an eligible host. It checks native port order and stale store refusal in isolation. Require separate generated-site, actual cold restart and peer trials.

## Reproduction

Run `python3 Tools/Aether.py`, `python3 Tools/Aether.py --sanitize` and the [pinned overlay](FirstLight.md#reproduction-and-observations) with `python3 Tests/Aether/Candidate.py`. The standalone target uses a four-word store key and standard optional result in the same PortV1 code. Native builds retain FGuid and TOptional. No engine headers were imitated.

Additional hosted controls passed with GCC 14.2.

```bash
set -e
S=Source/UnwrittenLands
out=$(mktemp -d)
for t in TestWaterBank TestWaterDrive TestWaterLift TestMachineRecord TestWalkInstall TestWindward TestBank; do
  g++ -std=c++20 -DTUL_PORTABLE_HYDROLOGY=1 -Wall -Wextra -Werror -I"$S" -I"$S/Engineering" "Tests/Ingenuity/$t.cpp" -o "$out/$t"
  "$out/$t"
done
for t in Confluence/ReachFields Driftwood/TimberChannel; do
  g++ -std=c++20 -O2 -Wall -Wextra -Werror -I"$S" "Tests/$t.cpp" -o "$out/test"
  "$out/test"
done
```

The separate Ingenuity hoist control held 0.38301847 m, 15.02451224 J of lift work and 2.18e-11 J residual. Confluence passed 8,250 fitted rates. These controls do not establish a passenger lift or UE runtime. The [phase matrix](FirstLight.md#evidence-by-phase-and-owner) remains partial. No vendor assets, live dispatch, merge or owner acceptance.
