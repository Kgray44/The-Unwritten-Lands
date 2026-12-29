# Lanternfall · write and teach a spell

At the mill, the lantern comes up with the first turn of the wind. The ring travels out over the bank. At four seconds the light goes dark, the air falls quiet and the wheel keeps its ordinary job. A gentler light marks the way back.

## Play in the Linux terminal

Use a private checkout, Python 3 and a C++20 compiler. Keep this shell open for the second visit.

```sh
D=$(mktemp -d)
cat Tests/Aether/Lanternfall.txt - | python3 Tools/Aether.py --shore --play "$D/book"
```

[The opening transcript](../../../Tests/Aether/Lanternfall.txt) goes as far as the rehearsal. To play from the fitting, omit the pipe and type its lines individually. This uses the generated lower Coast fall, the existing test lamp and bank stock. You recover crystal 41, choose scarred cherry 101, assemble a staff and bind a one-joule wick. After one second it is dark. You still own the socket and have 599 J.

Try these one line at a time.

```text
simple
advanced
engineering
rehearse 2
perform
advance 2
sample
stow
save
quit
```

Run `python3 Tools/Aether.py --shore --play "$D/book"` again. Enter `resume`, `scores`, `advance 3`, `sample`. Now choose.

* Use `end score` at five seconds. Still Air stops and the original core gets the unused 35 J back. The core should read 529 J. Another recovery is refused.
* Or enter `advance 2` to see the second light, then `advance 5`. The same lantern is dark, its original 1 W setting restored, with 494 J left in the staff.

Use `equip` and `perform` to repeat. After the last cue or deliberate recovery, use `unbind` to free the lamp, `natural` to return to ordinary play and `save` to keep the journal. Keep practice journals separate from ordinary saves.

## Write your own

Start with `arrange Dusk` to pair the current Light and Autumn designs. Light is trimmed to the ring duration, the chosen burn time or the socket limit, whichever is shortest. Or use `score Lanternfall` for a blank draft. Write timed cues in start order.

| Command | What it does | Input |
| --- | --- | ---: |
| `cue 0 lamp 5 4` | Light for four seconds | 20 J |
| `cue 0 ring 12 4 1` | Clockwise Autumn ring to 12 m in four seconds | 40 J |
| `cue 4 still 3` | Soften local wind for three seconds | 30 J |
| `cue 7 lamp 3 5` | Relight at 3 W for five seconds | 15 J |

The first number is the start time in seconds. Lamp takes watts and seconds. Ring takes metres, seconds and spin, with −1 for counterclockwise. Still, whisper, vortex and cushion take seconds. The optical and air channels can run together. Two cues on the same channel cannot overlap. Use up to six cues within 60 seconds, 600 J and the current world's power and complexity limits. There are twelve library slots, with a separate working draft. Paper copies use up to 90 characters.

`undo cue` removes the last cue. `discard score` leaves sealed pages intact. `seal score` saves and selects the new local edition. Try `revise score 1`, `replace cue 2 0 ring 12 4 -1`, `rehearse 2`, `seal score`. Switch back with `select score 1`. Unfinished drafts persist. Rehearsal uses the draft first unless a sealed score is running. It samples the actual wind model 6 m east and 1 m above the anchor with an open 2 m/s flow toward positive X. It changes no inventory or clock.

## Teach the first edition

Use `share score` to copy the selected design. Another explorer with a sketch can enter `learn ` followed by the full `score1` line. Imported pages never start or select themselves. Inspect with `scores`, then `select score 1` for a fresh library. Each explorer supplies their own staff and bound lamp.

For a live local exchange between two Linux processes, finish any active score, select the edition, stow, save and quit. Keep exactly one writer per journal.

1. The author runs `echo "$D"`, then `python3 Tools/Aether.py --shore --play "$D/book" --crew "$D/page.sock"`. Wait for ready.
2. A second terminal starts a new journal with `python3 Tools/Aether.py --shore --play "$(mktemp -d)/reader"`. Enter the first fourteen transcript lines using `cascade` instead of `millbank`. Stow. Enter `visit score /actual/private/directory/page.sock` using the author's printed directory.
3. When connected, the author types `offer score` within 30 seconds. The recipient sees the name and chooses `copy` or `decline`. The author can `dismiss` before acceptance. After transfer, the author can quit. No invitation survives disconnect.
4. The reader can inspect, select, equip, perform, stow and save independently. The wire format excludes notes, locations, charge, inventory, binding and account identifiers. Use a trusted local peer and private directory. This is a one-use Unix socket exercise with independent saves.

## Measurements and review

```sh
python3 Tools/Aether.py
python3 Tools/Aether.py --sanitize
python3 Tests/Aether/Candidate.py
python3 Tests/Aether/ScoreReturn.py
python3 Tests/Aether/ScoreReturn.py --sanitize
```

* The reference score reserves 105 J once from the held core. The selected cue's lamp charge is included in that reserve. The first four seconds draw 15 W, the next three draw 10 W and the last five draw 3 W. Cancellation derives the unspent amount directly from the finite interval. The same time projection handles a long frame and a cold return. Stowing leaves the anchor in charge.
* Interactive terminal walk at binding 14. I saved at two seconds, returned through the dark interval and recovered 12 J at eight seconds. Core 41 ended at 506 J. Repeated recovery failed. I used another terminal to accept and perform the same edition at the upper fall.
* The independent writer and reader split at 2,499 ms and tested the transition one millisecond either side. At two seconds the front is 6 m away. In the terminal sample the two editions give opposite northward velocities of −0.966667 and +0.966667 m/s. The closed-shelter check removes the local contribution. The receiver retained the clockwise edition after the author revised it.
* The timing sweep reloads 1,320 interruption points including delayed starts and dark gaps, one millisecond before each boundary. All balances match the independent integral of watts. Another 24 overlapping 16 W plans exceed the 15 W profile and fail before debit.
* Negative controls cover oversized and recursive input, invalid magnitudes, failed replacement, overlapping channels, stale revision, denied staff, duplicate serial, busy or obstructed lamp, low charge, over-budget imports, missing socket, interrupted read, repeated refund, decline, dismissal and unauthorized peer commands. Inspection and rehearsal leave the saved bytes unchanged.
* Portable source uses Quartermaster custody, the existing core, socket, world rules, Living Air and Waymark journal model. The local desk uses a small declarative format. Daedalus remains a design dependency for general publication. No authenticated authorship, network peer transport, standing-tree grant, ordinary long-stock source or arbitrary control graph is supplied. The shipped grammar here is limited to optical and air receivers, one manual trigger and bounded time cues.

## Native qualification still required

On an eligible isolated editor build first run `Unwritten.Aether.Lanternfall` for the model fixture. Then check an opted-in Windward shore with a player-built lantern. Use the Grimoire after learning the winding. Let the bound light burn down. Choose Pair Light and Autumn or type the score commands prefixed with a slash, then Seal a new edition. Check the two ink lanes, reading depth and rehearsal. Select Perform, dismiss, equip, face the original lantern and confirm. Test blocked tip, world pause, dark-interval movement lock, end and recovery, cold Waymark during a ring, missing host, possession, teardown, reduced motion and 130% UI. Demonstrate actual air response at reeds and a wing. Use the copy field and `/learn score1 …` for independent local import.

The hosted run included the full ordinary and pinned candidate suites. After rehearsal and in-place replacement, the focused rebuilds covered SpellScore and Swallow under GCC and ASan/UBSan, the pinned overlay with Reach and Compass, plus ScoreReturn in ordinary and sanitized processes. All nine previous return scripts passed. The independent PackGraph, IndividualHistory, Cultivation and ReachFields checks passed. ExplorerDrapeTest still reports settlement components 1.95, −0.60 and 0.32 cm.

Native controls, UHT, UE compilation, rendering, visible usability, peers, packaging and asset trials remain NOT RUN. No live Foundry request. Core retains integration authority. The unrelated ExplorerDrapeTest failure at line 388 remains open.
