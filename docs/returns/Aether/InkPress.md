# The scribe’s mill · two moons on one page

**Playable in the Linux terminal, using supplied practice materials.** Grind the first batch yourself. Let the guide handle the second and give it twice the exposure. Open the book and watch the shorter line go dark while its words stay readable.

## Play it

From this private checkout with Python 3 and a C++20 compiler, run the [opening walk](../../../Tests/Aether/InkPress.txt) and keep typing at the prompt.

```sh
D=$(mktemp -d)
cat Tests/Aether/InkPress.txt - | python3 Tools/Aether.py --play "$D/book"
```

1. Enter `folio`. The first line has spent all eight seconds of light. The reflection below has eight of sixteen left. The core holds 530 J.
2. Enter `close folio`, `save`, `quit`. Restart with `python3 Tools/Aether.py --play "$D/book"`. Enter `resume`, `advance 200`, `folio`. Covering the leaves protected the remaining eight joules.
3. Enter `open folio`, `advance 8`, `folio`. Try `reserve ink`. The two notes remain, the glow has ended and there is no third lot. Use `stow`, `natural` to leave the exercise.

For a **hands-on start** on a fresh journal, stop the walk after equipping the staff.

```sh
(head -8 Tests/Aether/InkPress.txt; cat) | python3 Tools/Aether.py --play "$D/hand"
```

* Use `note The moon in the millrace`, then `reserve ink`. Try `release ink` before the first stroke to return both clamped fragments. Reserve again. A paid grind is irreversible. Save and resume it at any point.
* Try `grind slow` four times or `grind fast` twice. Enter `advance 1` after every stroke. A slow stroke finishes a final 4 J without wasting a fast stroke. Check `folio` to read the job number and progress.
* Use `blend ink`, then `charge ink` and `advance 1` once or twice. Use `print ink`. The line records your note at printing. Change your note before the second print.
* For guided work, enter `ink1 short` or `ink1 long`, then repeat `guide ink` until the page is printed. Advance one second after each grind or charge. Either approach can take over an unfinished job. The two recipe commands describe a procedure only. They transfer no notes, stock, charge or rights.

## Custody and cost

[InkPress](../../../Source/UnwrittenLands/Aether/InkPress.h) runs inside the same Session as [First Light](FirstLight.md). Two issued practice lots share the original tray with `mix`, `expose`, `write`. A reservation blocks that competing route. Both consume the same limited stock. Each accepted step commits the candidate graph, work and charge together. Reading the page consumes nothing.

| Owner | Evidence on the opening walk |
| --- | --- |
| Quartermaster | Lots 420 and 424 each contain 10 g carrier, 2 g binder and two 1 g fragments. The 13 g cup receives one fine. The other goes to residue. Measured destinations are 26 g on node 412 and 2 g on node 411. |
| Artisan | Each cup job needs 16 J of grinding. The job records world, master, revision and work sequence. A cold restart after the first fast stroke preserves 8 J of progress and both clamps. |
| Ingenuity | A 12-tooth pair drives a 4 N·m load through one or two radians at 80% efficiency. Across two jobs 40 J supplies 32 J of grinding and 8 J drive loss. Grinding work dissipates in the practice heat account. |
| Aether | Three 10 J pulses add 24 J to the two pages and 6 J to heat. Each uncovered line spends 1 J/s until empty. Final balance is 600 J = 530 J core + 46 J dissipated + 24 J emitted. |

The history shown is the staff crystal powering the job. The loose fines are issued by the existing practice kit. They have no proven harvested parent. The world-bound shore constructor omits this kit. A real binder harvest, material retirement, ordinary processing lease, Ember thermal handoff, generated recess and standing sweet cherry remain held. The mill claims none of those rights. No geometry, stock definition or owner permission changed.

## Recheck

```sh
python3 Tests/Aether/InkPressReturn.py
python3 Tests/Aether/InkPressReturn.py --sanitize
python3 Tools/Aether.py
python3 Tools/Aether.py --sanitize
python3 Tests/Aether/Candidate.py
```

The [cold test](../../../Tests/Aether/InkPressReturn.py) compares one uninterrupted journal to a new process for every command. The [model checks](../../../Tests/Aether/InkPress.cpp) also exercise stale revisions, another actor, missing reach, locks, wrong world, insufficient capacity, damaged lot quantities, restricted peak, interrupted output, replay and conflicting work. The candidate uses the pinned private header overlays listed in its script.

### Hosted results

* **PASS** Interactive terminal and fresh processes. All 34 commands split across processes matched the uninterrupted journal byte for byte. Reopened after one fast stroke at 590 J, after the first exposure at 570 J and after both prints at 530 J. The covered second line retained 8 J after 200 seconds by hand and 3,600 in the cold script. The older tray and the guided mill shared two lots, leaving 550 J when only the second lot was ground.
* **PASS** All five commands above, 62 standard model programs including 38 write/read pairs, Linux process checks and all 17 earlier return scripts alongside the new one. Nightwatch and a charged cup saved by the preceding build at `290a9b689bf1f345aa979c862327198667474c43` re-saved byte for byte.
* **PASS** Independent Artisan Workshop, Quartermaster PackGraph, IndividualHistory and InstallationReceipt, and Ingenuity TestGearChain. The first transmission specification was invalid. Supplying both tooth counts fixed it and a compile-time assertion guards it.
* **FAIL** Unchanged ExplorerDrapeTest line 388, settlement distance squared must be under 4. The isolated C++17 control reported 1.95, −0.60 and 0.32 cm. The test and drape header match the base.

## Native qualification · NOT RUN

In standalone Windward use [the existing developer bank setup](FirstLight.md). Inspect, sketch, recover, gather and assemble. In F10 → Settings → Developer → Practice actions choose Scribe mill. Face the brass cup and use Backslash to confirm equip, short and repeated guided steps. Semicolon cycles steps. Wait one second after each powered step. Skip opening the first page, select long, finish the second and open both. Compare the two ochre bars, the permanent marks and the Grimoire figures. Cover, stow, save and resume through the same Waymark. Check the spent notes and the refused third lot. Remove the practice bank and leave ordinary play unchanged.

The registered editor case `Unwritten.Aether.Alchemy.ScribeMill` covers model replay only. UHT, compilation, editor execution, traces, menu fit, controls, art, performance, peers, packaging and the local optional effects pack remain unverified. The disabled PR handoff carries the exact head.
