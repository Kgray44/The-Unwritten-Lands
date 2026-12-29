# Sunprint · a private atlas of the shallows

Walk to the pool and sound nine small patches of water. Back at the lamp, slide the staff lens into the workshop. Three strips of light pass over the page, one for each row of the survey. You can make out the deeper channel by its wider marks. A heavy slash means the exposure washed out the detail.

## Play in a Linux terminal

From the private checkout with Python 3 and a C++20 compiler, run

```sh
D=$(mktemp -d)
cat Tests/Aether/Sunprint.txt - | python3 Tools/Aether.py --shore --play "$D/book"
```

[The opening transcript](../../../Tests/Aether/Sunprint.txt) stops at the dry proof. To start on foot, omit the pipe and enter its lines one by one. You recover crystal 41, choose scarred branch 101, assemble the staff, walk north, sample the pool for 3 J, walk south, bind a 1 J wick and let it fade. The lower Coast depths come from the generated terrain. The shore station, stock, lamp and lens are test provisions.

Enter one command per line.

```text
expose
advance 4
scores
save
quit
```

Launch `python3 Tools/Aether.py --shore --play "$D/book"` in the same shell and enter `resume`. The original binding holds 9 J of the 18 J commitment. Lens 42 is in the workshop. The staff is stowed and cannot cast. Choose an ending.

* **Finish** with `advance 4`, then `scores`. The lens returns to the staff. All nine cells are readable. The study records the local survey, branch, crystal, binding, edition and time. The latest four completed studies stay on file even if you clear the pool.
* **Stop** with `end score`. The lens returns and the core rises from 578 to 587 J. The 9 J already exposed stay spent. The incomplete proof remains visible until the next exposure. A second stop returns nothing.

To finish the outing, use `equip`, `north`, `clear pool`, `south`, `stow`, `unbind`, `natural`, `save`, `quit`. The private pages return with `awakening`. Ordinary profiles use their own saves.

## Make the second page yours

After the first full exposure, enter `meter Umber`, then `scores`. The meter proposes three lamp cues without spending. It searches 1–10 W and 1–12 seconds per row within the peak limit. It favors more readable cells, then a dose near 950 mJ and finally lower energy. Each row has its own shutter. A second of darkness separates metered exposures.

* For a balanced second plate at the lower fall, use `seal score`, `equip`, `expose`, `advance 5`, `scores`. The meter chose 7, 7 and 6 J. The second page received 8,683 mJ and both editions remained in the journal. The core ended at 558 J.
* Try `replace cue 1 0 lamp 1 1` and `replace cue 3 4 lamp 14 1` **before sealing** that draft. The first row fades and the last clips. Use `discard score` to keep the earlier edition. Manual layouts allow gaps. Use exactly three lamp cues and no other channels. Choose `expose` to borrow the lens. Ordinary `perform` plays the lights alone.

## Read and teach

Each cell shows the surveyed depth in cm and delivered mJ. A dash marks an unread cell, a dot marks faint detail, a star marks 500–1,400 mJ and an exclamation mark means clipping. This fictional optical response uses a 75% lens and three equal paths across each row. A wet cell receives the row joules times the integer part of 5,000 / (20 + depth in cm) in mJ. The stop takes all remaining energy, including rounding and skipped cells. The page is a record of optical work. It contains no recoverable heat, water, paper stock or second power supply.

| Same 18 J Amber score | On page | Rejected at stop |
| --- | ---: | ---: |
| Lower millbank | 7,836 mJ | 10,164 mJ |
| Upper cascade | 8,028 mJ | 9,972 mJ |
| Uniform 20 cm test | 6,750 mJ | 11,250 mJ |

To teach, select Amber with `select score 1`, stow, save and quit. Use the [two-terminal lesson](Lanternfall.md) with separate private journals. The recipient can decline, and the author can dismiss. Only the named score and chosen settings travel. No raw depth readings, plates, location, inventory or private notes travel. Metered settings depend on the pool, so review `share score` before offering them. On the upper bank a reader with a dark bound wick must `select score 1`, `equip`, `north`, `sound pool`, `south`, `expose`. A copy alone confers no rights. Daedalus publication and authenticated attribution have no admitted implementation here.

## Verification and next native check

Run `python3 Tools/Aether.py` and `python3 Tests/Aether/ScoreReturn.py` with and without `--sanitize`. With the pinned owner objects available, run `python3 Tests/Aether/Candidate.py`. The [production model test](../../../Tests/Aether/Sunprint.cpp) checks 65 restart cuts, bulk versus split time, wrong actor, stale stock, blocked sight, missing lens, depleted core, mixed channels, repeated confirmation, album rollover and interruption. The [two-process lesson](../../../Tests/Aether/ScoreReturn.py) exercises the generated banks, local permissions, cold recovery and retained editions. Independent PackGraph, IndividualHistory, Cultivation and ReachFields passed. Unchanged ExplorerDrapeTest line 388 still fails at (1.95, −0.60, 0.32) cm.

Native source adds a one-second Wick control, a metered draft, ink marks, three shutter strips and a socket action. On an eligible isolated host start with `Unwritten.Aether.Sunprint` (fixture, in-process restore). In Windward sound a reachable pool, bind Wick to a player-built lantern, wait for darkness, enter `/meter Amber` in the Grimoire, seal and ready Sunprint. Close the book, equip and confirm at the original lamp. Check hand clearance, shutter alignment, stow, high-scale text, pause on lost support and a real Waymark restart. Unreal compilation, controls, rendering, peer play, vendor trial and packaging remain NOT RUN. Standing sweet cherry and ordinary long-stock and departure rights remain held. No live Foundry submission.

Regression found in the first full run at Keepsake.cpp line 16. The shore action intercepted the existing luminous ink command. Sunprint now handles `expose` only in a shore session with a host anchor. The practice laboratory keeps its earlier ink action and revision check.
