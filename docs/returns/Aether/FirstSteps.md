# Homecoming · a first evening with a staff

How much light can you afford to leave behind? Watch the free mote for two seconds, then use what your staff spent to plan a lamp for the way home.

## Play in the hosted Linux terminal

Use Python 3 and a C++20 compiler in the private checkout. This shortcut plays the [opening walk](../../../Tests/Aether/FirstSteps.txt) through the first measurement and leaves the keyboard to you.

```sh
D=$(mktemp -d)
cat Tests/Aether/FirstSteps.txt - | python3 Tools/Aether.py --shore --play "$D/book"
```

To walk from the very beginning yourself, omit the pipe and run `python3 Tools/Aether.py --shore --play "$D/book"` on a fresh journal. Enter `millbank`, then `lesson`. Choose `follow hand smooth` or `follow hand scarred` to fit the staff yourself. Omit `hand` for assisted assembly. Use `next` for **one** suggested action at a time. Each line explains what to look for. Use `lesson` to read without acting. Ordinary commands remain available.

1. Inspect the brass. Sketch its spiral. Leave the crystal in place if you like. Recovering it takes the only loose #41.
2. Pick a branch. Scarred #101 and smooth #102 belong to this bank. The fitting kit supplies a lens, brass seat, copper wire, grip and insulation. The practice site supplies an ordinary test lamp. Both build methods settle against the same Quartermaster stock. No standing tree is harvested.
3. Trace the curve, mount, wind and grip. Try `save` and `quit` after the mount. Relaunch the same command and enter `resume`. The next fitting is the winding. Use `cancel` during fitting to keep the pieces loose. Choose another route or continue.
4. Assemble, equip, select Light, aim and release. From the start this takes 13 uses of `next` by hand or nine assisted. After release enter `advance 2`, then `stow`. The free mote drew 10 J. You can also skip the measurement and steer straight to the lamp.

### Choose how long the light should stay

Enter `study 120`. This keeps a copy of your earlier edition and writes Homecoming into the same manuscript that [the ribbons](Ribbons.md) read. Enter the following lines individually.

```text
next
next
next
next
next
next
next
advance 60
save
quit
```

These seven confirmations equip, select, aim, release, steer, bind and stow. Run `python3 Tools/Aether.py --shore --play "$D/book"` again. Enter `resume`, `lesson`, then `unbind` to take back the remaining 120 J. Or leave the lamp for another 60 seconds and see it go dark. Use `follow off` to put the guide away, or `natural` and `save` for ordinary play.

| Choice after the 5 W trial | Output | Socket transfer | Core after immediate binding |
|---|---:|---:|---:|
| study 60 | 5 W | 300 J | 290 J |
| study 120 | 2 W | 240 J | 350 J |
| study 300 | 1 W | 300 J | 290 J |

The planner takes whole seconds from 1 through 300. It picks the highest whole watts allowed by the measured rate, world peak, core balance and 300 J socket. It refuses if even 1 W will not fit. A preview reserves nothing. Delaying at the tip costs energy and can shorten the actual burn. At 120 seconds the observed balance after a minute and recovery was 470 J, from 600 J less 10 J of trial light and 120 J at the lamp.

The reading belongs to the fitted shaft and installation history. A one-second attempt still costs 5 J. Two interrupted attempts cannot earn one measurement. Removing the lens blocks inscription and reassembling the staff requires a new trial. A shared leaf conveys the recipe without that observation, private stock or any ownership claim.

## Native source · controls proposed

In standalone Windward place and switch off a Homestead lantern by a clear stream, stand within 4 m on dry ground and use F10 → Settings → World rules · Aether. Open The Explorer’s Journal → Grimoire. Before discovery, the leaf shows the water and empty setting. Choose the smooth or scarred guide, close the book and release the controls.

Confirm with backslash once per step. Face the brass or branch within 3.5 m. With the staff ready, aim into clear space and release once. Look for the measured draw caption. Open the book to stow, pick a Homecoming duration and return to the world. Face the original unlit lantern within 4.8 m to steer and bind. Confirm stow before saving a Waymark with K. Semicolon leaves the guided sequence for manual cycling. Apostrophe cancels. Reopen the journal and select Continue First Light to resume guidance. Old input is never replayed on load.

The notes show measured charge, fitting history and burn choices. The live preview uses the actual tip and socket, and confirmation checks clearance again. Screen visibility, controller focus, motion preferences, camera clipping, readability and physical aiming all require a rendered trial.

## Evidence

- `python3 Tools/Aether.py`, `python3 Tools/Aether.py --sanitize` and `python3 Tests/Aether/Candidate.py` exercise the production model, four dry-fit restart cuts, both assembly paths, protected stock, walls, non-owner and stale retries, interrupted measurement, all 300 requested durations, lens removal, changed installation history and exact depletion. Candidate requires the pins in that script.
- `python3 Tests/Aether/FirstStepsReturn.py --sanitize` uses separate terminal processes through the dry fitting, trial, inscription, binding, return, private reader and Natural control. An interactive four-process walk also retained binding 25 with 120 J and recovered 470 J total in #41. The receipt number depends on your command history.
- Native automation source `Unwritten.Aether.Grimoire.FirstSteps` exercises the field selector and in-memory Waymark encode, SaveGame, load and decode. Unreal compilation, controls, cold native return, rendering, peers, licensed effects and packaging are **NOT RUN**. No live Foundry request. The independent ExplorerDrapeTest settling assertion remains a baseline failure.

This is a guided shore route using existing bank materials. Generated waterfall workshop delivery, standing cherry rights, long structural stock and ordinary mobile departure remain open.
