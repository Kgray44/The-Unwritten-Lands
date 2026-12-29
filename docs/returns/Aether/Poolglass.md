# Poolglass · stars in the shallows

**Play on Linux.** Use Python 3 and a C++20 compiler in the private checkout. Keep the same shell for both visits.

```sh
D=$(mktemp -d)
python3 Tools/Aether.py --shore --play "$D/sky.ae"
```

Type one command per line. For a quick look, take just the first north step. For the deeper bend, follow all nine steps below.

```text
cascade
inspect
sketch
recover
gather 101
assemble
equip
north
east
north
east
east
north
east
east
north
sound pool
star 1
star 3
star 5
star 7
star 9
ripple
advance 1
light pool
stow
advance 4
book
share pool
save
quit
```

Run `python3 Tools/Aether.py --shore --play "$D/sky.ae"` again. Enter `resume`, `book`, `equip`. Repeat your north and east steps. Then use `fold pool` to take the remaining light back into the same core. Try `stars1 s2468`, `light pool`, `stow` for a still diamond. To clean up, equip, fold any remaining light, then `clear pool`, `stow`, `natural`, `save`, `quit`.

* Sounding costs 3 J. Each square shows measured depth in centimetres. An x marks a skipped reading. The nine points are 30 cm apart. Pick three to six. A star uses 1 W. Ripple adds 1 W and moves from shallow to deep, breaking ties by number. The pool takes twenty seconds of charge up front. Walking takes one second per metre. Reading and time outside the process cost nothing.
* The copy code contains only motion and numbered cells. To try it at another site, sound the new water and enter the code. You supply the local staff and energy. At the cascade, north then three east steps gives just three usable squares. Try `stars1 s123` there and then the larger shape. The refused edit preserves the first drawing.
* This is an optical effect. No water is removed or frozen. The depth sketch is a record of the survey. Never rely on it as a safe crossing.

## Reproduction and scope

The terminal uses the existing survey cursor over generated Coast v7 ground and Rill water. It returns to the fitting on resume. The fixture supplies the loose wood, crystal, fittings and lantern. The player selects the scarred branch and assembles the staff. No turbine, mill charge or fabricated tree grant is needed.

In the interactive upper walk I reached 5 m east and 4 m north, 211 cm below the fitting. The nine readings ranged from 8 to 24 cm. Study 18 spent 3 J surveying. Core 41 put 120 J into the five-star ripple. The fresh executable restored 96 J, refused remote folding and returned 42 J after the nine steps. The core held 519 J. I redrew a still diamond, walked back and bound the lantern. At the last save the pool was dark, binding 57 held 245 J and the staff held 139 J.

```sh
python3 Tests/Aether/PoolglassReturn.py
python3 Tests/Aether/PoolglassReturn.py --sanitize
python3 Tools/Aether.py
python3 Tools/Aether.py --sanitize
python3 Tests/Aether/Candidate.py
```

The two-site process tests check four-star returns of 75 J before walking, 70 J after one step or 30 J after nine. They cover private copies, a clipped drawing, lamp overlap, exact depletion, clearing and Natural. Model tests exercise the wrong owner and socket, stale item, torn journal, malformed codes, no sight, missing water, full core, duplicate receipt and a long absence. The full builds began before shape exchange was added. Focused builds repeated the changed cases with warnings, ASan/UBSan and the pinned owner overlay. Earlier Kingfisher, Afterrain, FallReturn and MillReturn journeys and independent owner regressions were retained. ExplorerDrapeTest.cpp line 388 still fails on unchanged code.

## Native qualification outstanding

On an eligible isolated host start with `Unwritten.Aether.Poolglass`. Then use the [shore controls](Riverbank.md) on an opted-in solo Windward Waymark. Keep the installed lamp available. Face the stream from dry ground 1–24 m from the brass. Close the scope and select Poolglass in the Grimoire. Dismiss and confirm equip, then confirm the sounding. Select numbered stars or enter `/stars1 r13579` and confirm in the world. Check the ink depths, glow, blocked tip and sight, reduced motion, Back, 130% text, two cold returns, changed water, moving away, unpossession and cleanup. A dry cell should hide its projection. Fold from the original bank with room in the core.

Unreal compilation, rendering, controls, native peers, performance, packaging and vendor mapping NOT RUN. Standing sweet cherry, ordinary long stock and mobile departure rights remain held. [Draft 203 and disabled handoff](https://github.com/Kgray44/The-Unwritten-Lands/pull/203)
