# Rainproof · a field repair for the cherry staff

**Playable in a Linux terminal on the private draft.** The seam that stays dry at the mill leaks at the cascade. Catch the drip, listen to what the two probes tell you, then lace the same leather across the joint and carry your staff home.

## Try it

From the checkout, with Python 3 and a C++20 compiler, start a fresh shore journal. The [opening commands](../../../Tests/Aether/Cuff.txt) stop after the first paid measurement.

```sh
D=$(mktemp -d)
cat Tests/Aether/Cuff.txt - | python3 Tools/Aether.py --shore --play "$D/book"
```

1. Enter `scope`, `save`, `quit`. The grip is on the stand. Both probes show the same timestamps. The driven side reaches 8 W. The other side is silent. Look for 2 mL in the cup.
2. Restart with `python3 Tools/Aether.py --shore --play "$D/book"`. Enter `resume`, `cuff`, `freeze scope`, `drain cuff`, `advance 1`, `probe grip`. Compare `scope` with `live scope`. The joint slipped. Its output now trails by 45 degrees. Use `zoom` for the full cycle.
3. Enter `cross wrap`, `advance 1`, `wash grip`, `advance 1`, `probe grip`, `scope`, `refit grip`. The two traces line up. The core holds 588 J.
4. Try `equip`, `light`, `aim`, `cast`, `steer`, `bind`, `stow`, `save`, `quit`. Come back with the same journal, `resume`, `cuff`, `advance 2`. Expect 288 J in the staff and 290 J left in the lantern.
5. To lift both washes back uphill, enter `equip`, `pulse slow`, `advance 1`, `pulse even`, `advance 1`, `pulse quick`, `sketch slow`, `advance 1`, `return spray`, `stow`. Listening costs 6 J and pumping costs 6 J. Expect 276 J in the staff and all 1,073 mL above the wheel. A second pump cannot take water from an empty basin.

At any service step use `cancel cuff` at the brass to drain the cup and recover the original fit. Accepted work stays paid. Stow and choose `natural` for ordinary play. On a second journal, substitute `millbank` for `cascade` in the opening commands. Or insert `cross wrap` before the first wash at the cascade. Each avoids two extra pulses and a second wash.

## What the readings mean

The terminal uses Coast v7 seed 1166 and a surveyed practice bank. The two inlet spans, height, dry tray and withdrawal come from Course, Coast and RunOfRiver. The practice lamp, workshop kit and loose branch stock are supplied. The player inspects the brass, sketches it, recovers crystal 41, chooses a member, builds the staff, fits the wheel and stores a real model withdrawal. No standing tree or generated recess rights follow.

| Trial | Head drop | Mean pressure | Cup | Load per 4 J pulse |
| --- | ---: | ---: | ---: | ---: |
| Millbank, single seam | 321 mm | 2.98564 kPa | 0 mL | 4 J |
| Cascade, single seam | 4,041 mm | 39.3445 kPa | 2 mL | 0 J |
| Drain the leak, leave the joint loose | same | no new wash | 0 mL | 1.4 J |
| Cross wrap, second wash | 4,041 mm | 39.3435 kPa | 0 mL | 4 J |

* Pressure uses the mean head during a 50 mL stroke between the existing vented stores, with 30 mm clearance and 1 m² surfaces. In kPa this is 9.80665 times the height difference in metres. The cup sits inside the basin at its free surface. The ledger reserves room before the wash and includes trapped water. Each wash dissipates pressure times 0.05 L in joules. The 12 and 55 kPa limits and winding response are fictional calibration.
* Each isolated pulse commits one second of work up front with a one-second lockout. The stand dissipates the useful output and losses together. Integrate 32 synchronized pairs at 31.25 ms per sample. A sound joint falls through 2 W at zero-based sample 19. Reading and freezing do no work. Only the accepted trace persists across restart.
* Quartermaster moves leather 45 and insulation 46 together from staff 900 to stand 53 and back. The copper and crystal remain in the staff. Service binds to the gathered member and its assembly history. Reopening the same assembly retains the verified cross wrap. The journal replays accepted commands and never creates spare parts.

## Qualification

Use `python3 Tests/Aether/CuffReturn.py` and repeat with `--sanitize`. [Model cases](../../../Tests/Aether/Cuff.cpp) run in `python3 Tools/Aether.py` including separate writer and reader processes. The focused checks cover blocked reach, guest refusal, stale stock and core, altered history, insufficient peak or reserve, sensor loss, brake, competing withdrawals, duplicate receipts, frozen samples, failed refit, cancellation and energy residuals within 1e-8 J. The [terminal return](../../../Tests/Aether/CuffReturn.py) uses separate processes for each leg.

**Native source only · NOT RUN.** In standalone with Aether enabled, use the [shore route](Riverbank.md) and a host-built worktable. Fit the wheel and fill the header. Open the Grimoire, select Rainproof, close the page and confirm facing the brass within 3.5 m. Proposed defaults are backslash to confirm and semicolon to cycle. Wait one world second between drives. A missing bench, wet tray or absent original inlet holds the corresponding step. Cancel at the brass still recovers the parts if the worktable goes away. Inspect the crossed seam, catch cup, needle, inventory and Grimoire traces. Check dismissal, travel, unpossession and Waymark cold return. Run `Unwritten.Aether.Wandwright.Rainproof` separately for registered actions and an in-memory recovery using a fixture stroke. Actual native head will depend on the site.

No native sensor, Unreal compilation, input, peer, rendered, vendor or package proof. The existing ExplorerDrapeTest line 388 failure remains outside Aether. No queue submission. For rollback restore the prior draft and its original saves. Keep journals with new service commands separate from old executables.

### Hosted evidence · 29 December 2026

* PASS interactive PTY on the final portable sources, three launches through the wet joint, repair, lamp and paid water return. In a separate depletion walk, 21 washes moved 1,050 mL. The 22nd refused at 23 mL. The same grip remained recoverable after restart.
* PASS `python3 Tools/Aether.py` and `python3 Tools/Aether.py --sanitize` with GCC, 60 named model programs, 36 separate writer/reader pairs plus the terminal and passenger checks. PASS `python3 Tests/Aether/Candidate.py` with the pinned private overlay. PASS all 16 `Tests/Aether/*Return.py` scripts and the final Rainproof script under ASan/UBSan.
* PASS independent Quartermaster PackGraph, IndividualHistory and InstallationReceipt plus Confluence ReachFields (8,250 fitted rates). FAIL unchanged standalone ExplorerDrapeTest built with `-DEXPLORER_TEST_MAIN`, assertion `settled.Square()<4.f`.
* PASS byte-identical save after reading a journal from `dd8a50cc3bdc348ac422be7254373036d5e50035` with core 41 docked at 553 J. Rebuilt `da59d7f50eb4c5f5e8373ed7cd13164d32720474` separately and wrote a millbank journal with `fill high`. New reader preserved all 833 mL and the original bytes while refusing the remote source for this test.
