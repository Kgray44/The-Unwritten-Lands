# Kingfisher · the bell above the basin

A brass cup hangs twenty centimetres above the basin. Can you make the bell tremble using only the fall of the water? Try the broad fan at the cascade, then look for the same shape in the slower reach at the mill.

## Play in the Linux terminal

From the private checkout with Python 3 and a C++20 compiler, use a fresh journal outside the repository.

```sh
D=$(mktemp -d)
python3 Tools/Aether.py --shore --play "$D/cup.ae"
```

Enter one line per action. If you already know [Dew Stitch](FallStudy.md) at this site, resume with a working staff and stored water. Equip and begin at `book`.

```text
cascade
inspect
sketch
recover
gather 101
assemble
fit wheel
fill header
advance 1
equip
pulse slow
advance 1
pulse even
advance 1
pulse quick
sketch slow
advance 1
book
fan spray
stow
advance 2
book
save
quit
```

Run `python3 Tools/Aether.py --shore --play "$D/cup.ae"` again in that shell.

```text
resume
book
stop spray
ring cup
equip
return spray
advance 1
return spray
advance 1
dew stitch
advance 1
spire spray
advance 1
light
aim
cast
steer
bind
stow
advance 4
book
save
```

The lamp and fountain can work together. Try `advance 5`, `ring cup`, `advance 1`, `unbind`, `natural`. Save before quitting to keep the cleanup. Or keep the last save and return to the moving water. To try the other bank, use a fresh file, `millbank` and `sketch even`. There the fan falls short. Try `spire spray` for ten seconds, then `ring cup`.

## Water, work and choices

The generated Coast reach supplies a measured stroke through Confluence. The shore exercise supplies the lantern, plot, loose branch, crystal and workshop fittings. The player recovers and assembles the staff. Kingfisher uses the installed mill and does not grant another intake, cell or crystal.

* Opening either nozzle uses 2 J from the equipped core. Gravity then supplies up to ten one-second strokes. The fan uses 200 mL/s and the spire 100 mL/s. A brake, missing probe, change of rules, full basin or insufficient available water closes the siphon. A dormant site pauses it. Stowing leaves it running.
* The one-square-metre tanks use the midpoint head of each transfer. The fictional nozzle response gives 20% or 70% of head as vertical rise, limited to 90 cm. Above the lip, the spring receives 60% of that jet energy up to 6 J. Remaining energy dissipates. The cup releases whole joules to the existing vibration receiver at 1 W. Fractional work stays in the spring. The display reports the physical state. No audible recording or sound playback is claimed.
* Return strokes lift 200, 100 or 50 mL according to the available space and peak watts. The staff pays the whole-joule ceiling of the required lift divided by 0.70. Wait one second between strokes. The basin, mill drive, [Afterrain](Afterrain.md) reservation and garden share the same water balance.

## Evidence

Interactive upper walk passed. After two seconds of fan, the saved spring held 1.88837 J and the basin held 400 mL. In a second executable I closed the valve, struck once and lifted that water back for 24 J. After watering and running the spire, binding 38 held 280 J and core 41 held 262 J at the second save. The spire ran out of usable water at 73 mL. The next strike lasted five seconds. Unbinding after one second returned the remaining 250 J to the core, giving 512 J.

```sh
python3 Tools/Aether.py
python3 Tools/Aether.py --sanitize
python3 Tests/Aether/Candidate.py
python3 Tests/Aether/KingfisherReturn.py
python3 Tests/Aether/KingfisherReturn.py --sanitize
python3 Tests/Aether/AfterrainReturn.py --sanitize
python3 Tests/Aether/FallReturn.py
python3 Tests/Aether/MillReturn.py --sanitize
```

Independent process checks restore the spire four seconds in. One litre of return costs 5 J at the lower fall and 60 J at the upper. The lower fall released 2.97633 J, with one second of vibration and 0.250058 J left in the spring. A 12 m pressure fixture forces 50 mL strokes at 15 W. Over 25 one-litre cycles the absolute residual was 2.73 × 10⁻¹² J against a 10⁻⁸ J tolerance for repeated floating-point sums. All volumes and staff debits are integral. Tests include partial seconds, a long absence, saturation, blocked focus, stale revisions, identity, retries, interrupted write, wrong site and depleted core.

A shared upper-bank run left the lamp at 240 J after ten seconds. The nozzle stopped at 900 mL in the basin to protect the lens. Pouring moved 100 mL into the roots exactly once, leaving 73 mL upstream. The Linux study invitation refused all five fountain controls and exposed only three resonance measurements. This is a local socket exercise. Independent PackGraph, IndividualHistory, Cultivation and ReachFields passed. ExplorerDrapeTest.cpp line 388 FAIL remains on unchanged code, with settlement differences 1.95, −0.60 and 0.32 cm.

The full builds started before the pressure-limit and idle-disconnect refinements. Focused builds repeated the changed model and clock checks with warnings, ASan/UBSan and the pinned owner overlay. With no other active equipment a disconnected spray now leaves even the journal bytes unchanged.

## Eligible host only

Native source adds Grimoire selectors, ink profiles, a spring gauge and twelve reusable spray beads on the existing mill. On an eligible isolated host run `Unwritten.Aether.Kingfisher` first. Then use the [Windward controls](Riverbank.md) on an opted-in solo Waymark with a placed unlit lamp, fitted wheel and measured local intake. Learn Dew Stitch, close the scope and open the Grimoire. Pick a nozzle, dismiss and confirm at the brass, equipping first. Check that Back alone never starts flow. Observe the arc, strike and return strokes. Record actual clock time, two restarts, blocked aim, removed probe, interrupted possession, travel, reduced motion and 130% text. Remove only the test saves.

Unreal compilation, actual inputs, rendering, audio, performance, native peers, vendor assets and package NOT RUN. Standing sweet cherry, ordinary long stock and mobile departure still require owner grants. No live submission. [Draft 203 and disabled handoff](https://github.com/Kgray44/The-Unwritten-Lands/pull/203)
