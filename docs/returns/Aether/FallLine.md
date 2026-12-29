# Fall Line · bring the sound of the creek home

Stand by the fractured brass. Trace the water downhill. Walk along the dry edge, take a second reading, and come back to the workshop. You can run the lantern briefly or spend part of the charge ringing the bell. Leave the loose stone where it is.

## Play on Linux

Use Python 3 and a C++20 compiler in this private checkout. For a quick start, the [input card](../../../Tests/Aether/FallLine.txt) walks both banks and fits the wheel. It stops before the water moves.

```sh
D=$(mktemp -d)
cat Tests/Aether/FallLine.txt - | python3 Tools/Aether.py --shore --play "$D/book"
```

Enter `prove wheel`, `falls`, `save`, `quit`. Start the next process in the same shell.

```sh
python3 Tools/Aether.py --shore --play "$D/book"
```

Enter `resume`, then `falls`. Pick a load.

* **Lantern.** Enter `lay pair`, `advance 1`, `falls`. Save and quit here if you like. After another two seconds the lamp goes dark. Enter `unplug line` to recover the cable.
* **Bell.** With no lead attached, enter `advance 1`, `bell`, `falls`. Check the remaining vibration with `works`. The strike costs 10 J and leaves 11.6 J in the cell. Try `damp bell` to end the vibration.

The notebook records one commissioning stroke. A second `prove wheel` cannot pay it again. Ordinary `run stream` still uses its original direct route and requires fresh flow. Enter `natural` at the brass, then `save` to leave the exercise.

### Take both readings yourself

Run the second command above with a new journal and omit `resume`. Each movement takes one metre. Use `map` for footing and `falls` for the notebook. The headings are east and north in centimetres relative to the brass.

1. Enter `cascade`, `falls`. Try `sight lip` here. The water is too far away. Go `north` once and `sight lip` again. Stow any equipped staff. The notebook now points to the tail.
2. Go `south` once, `east` nine times, then `north` six times. Read `falls`. At 900,600 enter `sight tail`. A new process can resume at either measured stance. Try `prove wheel` here to see why you have to walk back.
3. Go `south` six times and `west` nine times. Enter `inspect`, `sketch`, `fit wheel`. The existing practice kit moves wheel #52 to installation #53. The route does not take a branch or recover crystal #41.
4. Try `brake`, `prove wheel`, `release brake`. Try `disconnect probe`, `prove wheel`, `attach probe`. Disconnect any lamp lead with `unplug line`. Check `falls` before a successful proof. Neither refusal may supply energy or advance the journal.

## Scout a workshop ledge

Use the manual start above. Try these commands one line at a time.

```text
cascade
north
sight lip
scout left
south
west
west
scout right
save
quit
```

Restart with the same journal. Enter `resume` and `scout right`. You are standing two metres west of the brass. Walk `east` eleven times and `north` six times to rejoin the original walk at `sight tail`. Return to the practice wheel as above. After fitting it, revisit the service side. Look for the overlap warning. After commissioning, the note distinguishes the practice wheel’s actual downstream receipt from the proposed site, which gets no water.

### Why one bank looks promising

Left and right face downstream from the measured lip toward the measured tail. The terminal scans a 25 cm grid along and across this bearing. It checks offsets of 1 to 3.5 m on each side within 3.5 m of the intake. On Coast v7 seed 1166 the same original channel yields the following results.

| Bank | Beds scanned | Wet | Excess relief | Best relief |
|---|---:|---:|---:|---:|
| Left | 189 | 52 | 137 | 26 cm |
| Right | 189 | 55 | 109 | 7 cm |

Each proposed frame is 72 × 144 × 240 cm, enclosing the existing wheel, spar and mast. The ground screen tests a 12 cm grid including all nine Homestead contact positions. It rejects water, unknown ground, a height spread over 12 cm, an overlong or buried intake and the absence of a dry service strip. The right candidate is at −70,−4 cm relative to the brass. The proposed feed is 296 cm from the lip. You can reach its service side on foot. Installing the practice wheel blocks this footprint.

**No generated workshop admission.** Coast supplies one bed height per sample. That cannot establish a roof or the curtain of a waterfall. The terminal has no construction permission, placement or extra generator at either site. Scouting recomputes the evidence from the saved lip and current terrain without a new journal field, item, charge, withdrawal or claim. A previous Fall Line executable read the new service stance, and the new scout read a prior live lamp at 9.9871 J. Both round trips preserved journal bytes.

### Native qualification · NOT RUN

In the Grimoire after sketching and sighting the lip, select Scout left or Scout right. Close the page, aim down at the intended ground while facing downstream and confirm. Native source checks one aimed bed per confirmation. It never sweeps hundreds of sites on a game tick. Walk to the service side, sight the downstream tail and confirm again. Test wet, obstructed, occupied and changed ground. Record the rejection reason even if no suitable site exists.

The adapter calls Homestead `HomeField::Query` with the full frame, checks handle access and the intake sweep, and asks `AIsland::ReadRunner` to match the original span from the proposed support. It looks for a roof and back on the same island boulder instance and repeats the placement query. Even a matching shelter is only a candidate. Independent water curtain geometry, verified workshop ownership, support acquisition and material settlement remain held. No existing mill, scenery or ordinary save is moved.

## What the water paid

Coast v7 seed 1166 supplies the terrain, catchment and channel. The portable cursor follows the existing foot checks. Reaches 1 through 8 are wet, with 14–23 cm sampled depth and 4,041 mm drop. The four tray corners are dry, 0–4 cm above the fitting's ground. The terminal supplies the workshop, wheel kit and lamp. It does not prove a generated cave, collapsed workshop, physical table, player collision or a Willowbend art placement. No standing cherry or ordinary stock rights are issued.

The Confluence owner limits the take to the lesser of 10% of spring flow and 15 L in a second. This sample uses 1,073 mL at 9.80665 m/s² and returns all 1,073 mL downstream in that interval. The header stays empty. The fitted surface does not deform.

| Observation | Joules |
|---|---:|
| Gravitational input | 42.52157 |
| Hydraulic loss | 8.52157 |
| Accepted shaft work | 34 |
| Generator heat | 12.4 |
| Added to cell | 21.6 |
| Cell after one second on the 260 cm lead | 9.9871 |
| Lamp work after three seconds | 20.9032 |
| Combined generator and lead heat at depletion | 13.0968 |

These are successive balances. At depletion the lamp work plus total electrical heat equals shaft input within 1e-7 J before display rounding. The observation itself never supplies energy. Only a committed Confluence turn can publish the staged Ingenuity transfer. The notebook and the working cell have separate roles. Discharging the cell never changes the historical measurement.

## Evidence and handoff

* `python3 Tools/Aether.py`, `python3 Tools/Aether.py --sanitize` and `python3 Tests/Aether/Candidate.py` include the two-process survey and refusal cases. Candidate uses the exact optional owner pins in that script. Tests exercise owner and socket isolation, wrong endpoints, a failed receiver, same-interval competition, custody, retry, restored site matching and depletion.
* `python3 Tests/Aether/FallLineReturn.py --sanitize` uses separate terminal processes. The journal must remain byte-identical across rejected commands. The bell and lantern use separate continuations of the same saved stroke. A five-process interactive walk retained receipt #43 through a live lamp return. Receipt numbers depend on earlier actions.
* Independent checks cover Confluence ReachFields (8,250 fitted rates), Quartermaster PackGraph, IndividualHistory, InstallationReceipt, TransformationHistory and Artisan BenchOffer. The independent unchanged ExplorerDrapeTest still fails at line 388.
* **Native source only.** Run `Unwritten.Aether.Grimoire.MillSurvey` on an eligible host. This uses a fixture and a Waymark round trip in memory. Then use an isolated standalone Windward world, opt in beside an unlit built lamp, inspect and sketch the fitting. Open Journal → Grimoire → Cascade. Close the page and confirm the direction reading. Select each sight in turn and confirm facing the water within 2.25 m. Test an occluded view and wet feet. The island must provide a connected current channel with a qualifying drop. Record the actual span and measured values independently of seed 1166.
* Fit the supplied practice wheel. Provide a clear host-built Homestead worktable within 4 m of the fitting and stand within 3 m of its working edge. Select Prove practice wheel. Face the brass, hold confirm for one second, release. Repeat after cancellation, missing table and a disconnected sensor. Use Read mill and garden to inspect the receipt. Proposed defaults are backslash to confirm, apostrophe to cancel and semicolon to cycle. Save a Waymark, exit completely, reload and reconcile remaining charge. Restore Natural and remove only the isolated trial saves.
* **NOT RUN** for UHT, Unreal compile, native controls, geometry, cold native load, rendering, peers, optional pack and packaging. Native survey requires standalone host authority. No live Foundry submission. Revert the Fall Line commits as a unit and preserve newer journals before trying an older reader.
