# Three ribbons in the Grimoire

Keep a little wind for the reeds, a rising column for the ridge and a light for the walk home. Tie a ribbon to an action. The ribbon follows your current working edition. To preserve an earlier pair of Light and Autumn patterns, use the existing manuscript bookmark or duplicate the edition first.

## Play now · Linux terminal

Use Python 3 and a C++20 compiler from the private checkout.

```sh
D=$(mktemp -d)
cat Tests/Aether/Ribbons.txt - | python3 Tools/Aether.py --shore --play "$D/book"
```

The [opening walk](../../../Tests/Aether/Ribbons.txt) chooses the generated lower Coast with practice bank materials and a lantern. It inspects and sketches the winding, searches for lift, ties Light, Whisper and Updraft, recovers crystal #41 and assembles the scarred #101 shaft. It stops at Whisper with all 600 J still in the stowed staff. To choose every step yourself, omit the pipe and enter the transcript by hand.

Type each line separately.

```text
confirm
confirm
advance 2
stow
draw 3
save
quit
```

The first press equips, the next starts Whisper. Two seconds cost 2 J. Stowing ends handheld wind. Drawing Updraft remembers your place and spends nothing.

Restart with `python3 Tools/Aether.py --shore --play "$D/book"` and enter

```text
resume
confirm
ribbons
draw 3
confirm
confirm
advance 20
stow
next ribbon
confirm
confirm
aim
cast
steer
bind
stow
save
quit
```

The first confirm after resume must ask you to draw again. Updraft commits 200 J once for its 20 s at 10 W. The next ribbon wraps to Light. Binding sends 300 J into the socket and leaves 98 J in the staff.

Launch once more with the same journal. Enter `resume`, `ribbons`, `advance 20`, `unbind`, `natural`, `save`, `quit`. The same socket burns 100 J and returns its remaining 200 J. Final core balance is 298 J. No additional energy arrives from saving or closing a book.

### Change the field kit

- Try `find water`, `find lift` or `find travel`. The ink gives discovery hints. Reading it does not advance time or spend charge.
- Use `ribbon 3 autumn`, `draw 3` or `ribbon 3 clear`. The three slots and last drawn slot belong to this solo journal. The public pattern code excludes them. A pending confirmation, keyboard state and target never travel with a save.
- Follow [the waterfall study](FallStudy.md) to unlock `ribbon 2 dew stitch`. In the lower millbank fixture, take all three readings and sketch even. A confirmed dose consumes 4 J, 100 mL and one nutrient. Restoring the bookmark cannot create a second supply.
- Cancel to drop a selection. Stow to stop a handheld effect. Return to the original receiver to recover a funded binding. A ribbon cannot authorize a guest, assemble missing parts, override a wall or bypass a receiver's placement checks.

## Proposed native controls · source only

In an opted-in standalone Windward world, use the existing bank discovery and craft route. Open F10 → The Explorer’s Journal → Grimoire. Choose a ribbon, turn through field spells, tie here, then draw the labelled ribbon. Three ink drawings have stitch counts and text equivalents. The reader can also enter `/find wind`, `/ribbon 2 whisper` or `/draw 2`. The book remains usable without holding a key.

Release the menu controls. Tap **Next** (default semicolon) for the existing action cycle. With a ribbon tied, hold Next at least 450 ms and release to draw the next available ribbon. Use **Confirm** (backslash) once to equip if needed, release and press again for the selected action. Light continues through aim, release, steer and bind. **Cancel** (apostrophe) clears the selection and stops handheld channels. All three use the existing AetherControls mappings and Horizon conflict checks.

The catalogue covers 22 field actions across Light, wind, echoes, irrigation, petal survey, Poolglass, sealed scores, Sunprint and Wayfold. Existing world handlers still decide work, geometry and permissions. Discovery checks are separate from a live target check. The native source resolves menu selections by action name and reaches the original handler after equipping, including wind actions without an adjacent equip row.

## Checks

- `python3 Tools/Aether.py` and `python3 Tools/Aether.py --sanitize` cover independent journal write and read, owner separation, retry, obstruction, focus removal, modified editions and a 1 J Wick variant with 397 J remaining.
- `python3 Tests/Aether/RibbonReturn.py --sanitize` exercises 1,000 release durations, four interruptions, cold terminal sessions, cancellation, missing focus, the 298 J route and the garden at 590 J after three readings and a dose.
- `python3 Tests/Aether/Candidate.py` uses the pinned private overlay dependencies. Earlier cold-return scripts remain separate. ExplorerDrapeTest line 388 still fails on unchanged source.
- Native automation source `Unwritten.Aether.Grimoire.Ribbons` checks catalogue resolution, the field selector, obstruction, two seconds of Whisper, restore and a 300 J lamp with 298 J left in the core. This shorter automation path skips Updraft. It uses a Reach fixture. Test actual Slate focus, dismissal, held control, gamepad bindings, motion, 130% scale, Waymark cold restart and owner permissions separately.

Unreal build, actual controls, native peers, rendered inspection, licensed effects and packaging remain **NOT RUN**. Standing cherry, long-stock and mobile departure grants remain held. No Foundry submission.
