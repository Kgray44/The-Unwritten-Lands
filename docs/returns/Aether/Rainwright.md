# Rainwright · teaching a garden to ring

At the lower fall a thin jet brushes the brass cup. The wick goes dark. One stroke of the bell marks the moment to water a shoot. When the lantern comes up again, look at the new growth. Take this page to a steeper fall and the same stroke rings four times as long.

## Play in a Linux terminal

From the private checkout with Python 3 and a C++20 compiler, run

```sh
D=$(mktemp -d)
cat Tests/Aether/Rainwright.txt - | python3 Tools/Aether.py --shore --play "$D/book"
```

[The opening inputs](../../../Tests/Aether/Rainwright.txt) take you through the lower Coast millbank to the sealed page. Omit the pipe and type those inputs individually to make each choice. The terrain and fall come from Coast. The bank, lamp, stock, wheel kit and bed are test provisions. You recover crystal 41, choose scarred branch 101, assemble, impound one local stroke, study three bands, sketch the strongest, bind a one-joule wick and let it expire. The original core has 593 J after the study and wick.

Enter one command per line.

```text
scores
rehearse 9
perform
advance 4
stow
save
quit
```

In the same shell launch a fresh process with `python3 Tools/Aether.py --shore --play "$D/book"`. Enter `resume`. The four-second mark holds 31 J including 12 J of lamp time, 400 mL in the basin and about 0.501 J in the spring. Choose either ending.

* **Stop early.** Enter `end score` to return the unused charge once. The core reaches 579 J. The basin keeps the water already delivered. Braking or disconnecting the probe at the station also ends the performance.
* **Let it finish.** Enter `advance 5`, then `scores`. Look for one second of bell. Enter `advance 1` to see 100 mL reach the roots, then `advance 3` and `scores`. The shoot grew from 10 to 12 cm³. One nutrient remains. The forecast below the readings describes the next performance. The lower water level can leave a second strike just short.

To recover water, `equip` and repeat `return spray` followed by `advance 1` once per 200 mL. After four strokes on the full route, 13,401 mL are back in the header and the core has 544 J. The plant keeps its dose. Use `stow`, `save`, `quit`. Leave this isolated journal to resume ordinary play.

## Rewrite the ending

A score has up to six ordered cues in 60 seconds. Light, air and water may overlap each other. A single nozzle, cup or root operation owns the water lane at a time. Rehearsal uses a copy of the same receivers and spends nothing. An invalid final cue prevents the entire commitment.

| Cue | Physical consequence |
| --- | --- |
| `cue 0 spire 8` | A 2 J opening pulse starts eight 100 mL strokes. Fall height and nozzle geometry determine spring capture. |
| `cue 0 lamp 3 8` | The wick uses 24 J during the jet. |
| `cue 8 chime 1` | At second nine the spring delivers its whole joules to a quiet cup. It keeps the fraction. |
| `cue 9 dew 1` | At second ten a 4 J pulse feeds the bed through the existing irrigation and Artisan growth actions. |
| `cue 10 lamp 5 3` | The final light uses 15 J. Total 45 J, peak 5 W. |

After pumping back the water, try `revise score 1`, `replace cue 1 0 fan 8`, `seal score`, `equip`, `perform`. The broad fan moves 200 mL/s but misses the cup here. No debit. Try `revise score 2`, `replace cue 1 0 fan 4`, `replace cue 3 8 lamp 1 1`, `seal score`, `perform`, `advance 10`, `end score`. This time light marks the change. The shoot reaches 14 cm³, both nutrients are spent, and 15 J return. A third dose is refused.

## Teach it at the upper fall

Use the [two-terminal lesson](Lanternfall.md) with the original Rainwright edition selected. The receiver begins with the first fourteen lines of **Lanternfall.txt** using `cascade`, then stows. Accept the invitation, `select score 1`, `equip` and try `perform`. The copy has no wheel or water rights. Stow, fit the wheel, fill the header and advance one second. Equip, repeat the three pulse readings as in Rainwright.txt and use `sketch slow` here. Advance one second and perform.

| Measured locally | Lower | Upper |
| --- | ---: | ---: |
| Initial header | 13,501 mL | 1,073 mL |
| Cup delivery after eight strokes | 1 J | 4 J |
| Header after growth | 12,601 mL | 173 mL |
| Pump work charged for 800 mL | 4 J | 48 J |
| Final core | 544 J | 500 J |

The canonical `score2` page carries only name and instructions. Existing light and air pages keep `score1`. Each local journal chooses its own edition. No stock, identity, notes or world rights cross the socket. This provides private local teaching. Daedalus registry publication, authenticated authorship and cross-account attribution still need an admitted owner.

## Evidence and native handoff

Run `python3 Tools/Aether.py`, repeat with `--sanitize`, and run `python3 Tests/Aether/ScoreReturn.py` with and without `--sanitize`. The [model checks](../../../Tests/Aether/Rainwright.cpp) use a declared lower-fall stroke. The [two-process lesson](../../../Tests/Aether/ScoreReturn.py) uses both generated sites. Tests cover consent, stale copies, blocked work, cancellation, wrong host, interrupted journal, 53 restart cuts, 1 ms versus bulk settlement and a drop, spring, lift and heat balance within 1e-10 J. The tolerance allows double rounding over eight strokes and four returns. Counted volumes and core debits are exact. An interactive two-launch terminal walk confirmed the lower readings.

The proposed native route uses the Windward journal, a player-built dark bound lamp and the original fitted channel. Enter slash-prefixed score and cue lines in the Grimoire. Seal, ready Perform and confirm at the lamp. The ink plate adds jet, fan, bell and leaf marks. The shore uses the existing beads, bell, needle and dew response. Missing inlet support pauses delivery. Recover at the original intact lamp. Run `Unwritten.Aether.Rainwright` first on an eligible host, then exercise actual Waymark reload, input, clearance, legibility and teardown. The automation uses a fixture and an in-process reader. Unreal compilation, rendering, native peers, packaging and vendor trials remain NOT RUN. Standing sweet cherry, long-stock and ordinary departure rights remain held. No live Foundry request.

Independent owner controls passed for Quartermaster PackGraph and IndividualHistory, Artisan Cultivation and Confluence ReachFields (8,250 fitted rates). The separate unchanged ExplorerDrapeTest still fails at line 388 with settlement difference (1.95, −0.60, 0.32) cm. For the optional combined candidate use `python3 Tests/Aether/Candidate.py` with the pinned Git objects available. Preserve the relative Artisan header layout in that script.
