# Nightwatch · how late will the light last?

**Playable in a hosted Linux terminal.** Leave enough light to find the mill on the way home. Choose a bright start with a longer dim tail, or a low flame for the whole walk. The last few joules stay in the lantern until you return.

## Try it

From the private checkout, with Python 3 and a C++20 compiler, start a fresh journal. The [opening walk](../../../Tests/Aether/Nightwatch.txt) ends with two measured observations and a question.

```sh
D=$(mktemp -d)
cat Tests/Aether/Nightwatch.txt - | python3 Tools/Aether.py --shore --play "$D/book"
```

* **Observe.** Type `leaves` for your field notebook or `wick` for just this experiment. The opening walk surveyed the practice brass, gathered the loose crystal and scarred branch, assembled the staff and bound a 5 W light. Four bright seconds took 20 J. Four low seconds took 4 J.
* **Predict.** How much will four bright seconds followed by four low seconds use? Enter `predict high`, `predict low` or `predict split`. Try `advance 5`, `stow`, `save`, `quit` while the shutter is still open. Relaunch with `python3 Tools/Aether.py --shore --play "$D/book"`. Type `resume`, `advance 3`, `leaves`. A wrong prediction is crossed out. Equip again to try another. Each accepted experiment spends its actual lamp energy and a 2 J staff pulse, even if the prediction was wrong.
* **Use what you learned.** With the verified page saved, quit and relaunch again. Enter `resume`, `equip`, `watch 120`, `stow`, `advance 29`, `save`, `quit`. Reopen, then `resume`, `advance 1`, `wick`. On a correct first guess the lantern has just changed to 1 W with 102 J remaining. Enter `advance 90`, `unbind`, `natural`, `leaves`. The same core now holds 306 J. Only the private archive remains.
* **Change your mind.** Try `watch 240` in place of the shorter watch for four minutes at 1 W. A wrong trial can make this unaffordable. Use `stop watch` at the lamp to immediately resume the original draw, or `unbind` to recover the residual once. Advancing time after cutoff spends nothing there.

A manual start without the pipe uses the same opening commands. After binding, equip the staff if necessary, face the lantern and use `test bright`, `advance 4`, `test low`, `advance 4`. The trials can be repeated in either order. A completed trial closes the optical shutter so reading the book costs no lamp energy. A stopped partial trial grants no completed reading.

## What persists

[Field leaves](../../../Source/UnwrittenLands/Aether/FieldNotes.h) reads the existing personal manuscript and accepted evidence for hand light, both waterfall banks, Rainproof, Dew Stitch, Sunprint and Nightwatch. It counts imported diagrams separately. `share` exports the existing public pattern only. A previously opted-in world can reopen the archive in Natural. A new ordinary world has no archive.

[The controller](../../../Source/UnwrittenLands/Aether/Nightwatch.h) uses the existing lamp reserve and world intervals. It keeps the lamp edition, original socket, crystal history, binding, sample receipts, rejected high or low hypotheses and remaining high and low time. A compatible lamp can reuse knowledge, never an old charge. A changed edition needs new readings. This first implementation keeps one current calibration. Earlier commands remain in the journal. Timers run in connected simulation seconds. Disconnected time cannot complete an experiment.

| First successful attempt | Lamp | Staff |
| --- | ---: | ---: |
| Bound | 300 J | 300 J |
| Bright and low tests | 276 J | 296 J |
| Verified eight-second prediction | 252 J | 294 J |
| After 30 bright seconds | 102 J | 294 J |
| After another 90 low seconds | 12 J | 294 J |
| Unbound | 0 J | 306 J |

The planner chooses the longest whole-second bright lead that leaves at least 10 J after the requested interval. The default result uses 30 × 5 J plus 90 × 1 J. The three staff readings dissipate 6 J. The lantern emits 288 J in all. The controller keeps no second store, and has no standby draw in this model. The measured quantities are simulated work and elapsed time. No physical luminance or sensor calibration is claimed.

## Native qualification · NOT RUN

Use the existing [solo shore controls](Riverbank.md) in an opted-in Windward world with a host-built lantern. The practice terminal supplies the loose branch, brass, other fittings and lantern. No standing cherry, generated recess or ordinary workshop grant is inferred.

1. Open the Grimoire. Select a Nightwatch trial, close the book and confirm to equip, then face the original lamp within 4.8 m and confirm again. Backslash is the proposed default. Confirming through a wall, changing the host socket or using a guest identity must fail without charge.
2. Check the two ink strokes, written readings, crossed-out prediction, 120 and 240 second estimates, brightness change, shutter cutoff and ordinary release. Read Field leaves after switching back to Natural. Inspect at 130% scale and with high contrast. Test dismissal, remapping and unpossession.
3. Run `Unwritten.Aether.Grimoire.Nightwatch` for registration and in-memory Waymark reconstruction. Separately exit the game mid-watch and return in a new process to the original lantern. Observe remaining energy and time before recovery. No native compile, controls, display, network, package or vendor qualification on this host.

Keep the prior draft and its original saves for rollback. New watch commands need this reader. Handoff stays disabled in [draft #203](https://github.com/Kgray44/The-Unwritten-Lands/pull/203).

## Hosted receipts · 29 December 2026

* PASS interactive terminal across four launches. Binding 13, bright receipt 14, low receipt 16 and verified trial 18. Interrupted at 255 J with three seconds to run, returned at the 107 J dimming boundary and recovered 306 J in the staff. A separate copied diagram did not enable the watch. Both stores remained at 300 J on refusal.
* PASS [NightwatchReturn.py](../../../Tests/Aether/NightwatchReturn.py) normally and with `--sanitize`. Private note, imported claim, archived page, prior Rainproof measurement, wrong prediction, retry, unaffordable interval, late return and manual override. All 16 prior return scripts passed. A wet Rainproof journal from `84a79538c018b5adfb0d5f20c1ad31dbffd376db` and an Evening Shift journal at 553 J remained byte-identical through read and save.
* PASS `python3 Tools/Aether.py`, `python3 Tools/Aether.py --sanitize`, `python3 Tests/Aether/Candidate.py`. The default suite runs 61 named model programs, 37 writer/reader pairs, terminal and passenger checks. [Nightwatch.cpp](../../../Tests/Aether/Nightwatch.cpp) covers 602 reserve choices, six clock splits, disconnect, blocked aim, guest, stale core, conflicting retry, interrupted trial and isolation. The candidate adds pinned selected headers and Compass.
* PASS independent Quartermaster PackGraph, IndividualHistory, InstallationReceipt and 8,250 Confluence ReachFields cases. FAIL independent ExplorerDrapeTest line 388, `settled.Square()<4.f`, unchanged from the base. No alteration to the clothing owner.
