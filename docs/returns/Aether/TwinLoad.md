# Evening shift · one battery, two loads

**Keep the kitchen light on while the staff charges.** Open the lamp switch for a faster return to the woods. Or trim the coil and spend the remaining light reading the Grimoire.

## Play in a Linux terminal

From the private checkout, use Python 3 and a C++20 compiler. The [opening walk](../../../Tests/Aether/TwinLoad.txt) stops with the controls in your hands. Use a new journal.

```sh
D=$(mktemp -d)
cat Tests/Aether/TwinLoad.txt - | python3 Tools/Aether.py --shore --play "$D/book"
```

The walk inspects and sketches the brass, recovers the loose crystal, chooses the scarred branch and assembles a staff. Ten seconds of free Light take the core from 600 to 550 J. Stow, fit the wheel, lay the pair and dock the core. A single `run stream` and two manual `crank` strokes leave 64.8 J in the cell. For a manual start, omit the pipe and enter the commands on the opening card one per line.

1. Enter `turn coil`, then `advance 1`. Try `trace trigger`, `regulator`, `save`, `quit`. The lamp is still lit. The core has gained 3 J. The upper trace measures combined useful work per second. The lower trace measures battery draw.
2. Run `python3 Tools/Aether.py --shore --play "$D/book"` again. Enter `resume`, `regulator`, `align coil`, `advance 1`. The same input now adds 7 J. Try `trim coil`, `advance 1`, `regulator`. See what changed at the lamp.
3. Enter `release pair`, `unplug line`, `equip`, `provenance`. The same #41 is back in staff #900 with 563 J. The cell retains 6.21795 J. Use `stow`, `natural`, `save` for ordinary play.

### Try another evening

| Choice | What to watch |
|---|---|
| `open lamp`, `advance 1` | Lamp switch opens. The cradle keeps charging, including across a save. `close lamp` restores shared use. |
| `trim coil` or `raise coil` | Choose a 5 or 10 W input ceiling. A lower world limit can block the coil. |
| `turn coil` or `align coil` | Compare the next charge and heat before paying. Inspecting never spends energy. |
| `disconnect probe` or `brake` | The charger stops. The independent lamp branch stays live. Use `attach probe` or `release brake`. |
| `trace hold`, `trace live`, `trace zoom` | Freeze a sample, resume or change the time window. Missing measurements add no zero samples. |
| `release pair` | Return the actual core once. A connected lamp stays wired. An isolated lamp stays dark and the cable is recovered. |

## What was measured

The terminal uses Coast v7 seed 1166, an existing dry tray check and the actual fitted spring budget. The return was 1,073 mL downstream. The practice kit supplies the bank stock, lamp, mounting hardware, installed regulator and cable. The wheel moves from its kit to installation #53. The loose crystal has an individual source history. Docking moves it from the assembled staff to socket #48 in Quartermaster. A mounted courier, active channel, stale revision, guest, missing probe or obstructed focus can refuse docking. No new resource, extra battery or standing tree is granted.

Ingenuity StorageDC solves a common 12 V cell and two real electrical branches in one proposal. One feeds the existing lamp through the five-metre lead pair across the 260 cm span. The other is the local cradle winding at 14.5 or 29 ohms. Fictional coupling converts 80% aligned or 40% turned to whole useful joules. The heat ledger receives conversion, quantization, internal and lead losses once. Full cores cut off. A fraction too small for one useful joule stays available to the lamp or cell.

| One-second measurement from the same initial charge | Battery draw | Lamp | Core | Heat |
|---|---:|---:|---:|---:|
| High, aligned | 21.0975 J | 10.9394 J | 7 J | 3.15808 J |
| High, turned | 21.0975 J | 10.9394 J | 3 J | 7.15808 J |
| Low, aligned | 16.3871 J | 11.0873 J | 3 J | 2.29982 J |
| Lamp isolated, high and aligned | 9.79592 J | 0 J | 7 J | 2.79592 J |

The opening strokes deliver 102 J of mechanical input. Generation loses 37.2 J. The three-second walk above delivers 32.9661 J of light and 13 J to the core, loses another 12.616 J and leaves 6.21795 J stored. Display values are rounded. Balance checks use 1e-7 J. The separate ideal 600 J distribution control in Field.cpp remains a different fixture.

## Qualification

* `python3 Tools/Aether.py`, `python3 Tools/Aether.py --sanitize` and `python3 Tests/Aether/Candidate.py` include [the regulator test](../../../Tests/Aether/TwinLoad.cpp). The optional candidate needs the owner pins in that script. Cases include a half-second cold remainder, four tick rates, 1,204 long-interval and saturation combinations, occupied custody, stale and duplicate inputs, dormant contact, profile release and frozen inspection.
* `python3 Tests/Aether/TwinLoadReturn.py` runs separate processes for the controls above. The previous two-bank build's wired-lamp journal reopened and saved byte-identically. Older readers are not expected to understand the new commands. Preserve new journals on rollback.
* Independent checks ran Quartermaster PackGraph and IndividualHistory, plus Ingenuity TestCableCircuit, TestLaidCircuit and TestCableMeter. The separate ExplorerDrapeTest line 388 baseline failure is outside this change.
* **Native source only.** On an eligible host run `Unwritten.Aether.Artifice.TwinLoad` for the selector and in-memory Waymark fixture. Then use isolated standalone Windward. Opt in at an ordinary unlit bank lamp. Assemble, spend charge, stow and check the level tray and cable path. Select Prepare · fit wheel, Prepare · regulator, then Dock pair in the Grimoire. Close the page and confirm at the brass after each choice. Inspect the physical bracket and copper ring. Hold confirm to crank. Compare both traces, coil angle and the isolated lamp. Save midway, quit completely, reload, interrupt the lead, return the core and recover the cable. Record actual clock times separately from the terminal steps.
* Unreal compilation, control exercise, collision, appearance, cold native re-entry, peers, vendor effects and packaging are **NOT RUN**. This uses the existing shore practice regulator. Ordinary manufacturing rights, the waterfall recess and generated workshop admission remain held. No live Foundry request.
