# Make the two lift coils

**Playable as a hosted Linux terminal exercise.** Python 3 and C++20 are required. Run from the draft repository root, in one shell.

```sh
D=$(mktemp -d)
python3 Tools/Aether.py --play "$D/lift"
```

Enter one line at a time. This example deliberately winds the starboard coil backwards. The first test should refuse without spending anything. Read the winding diagnosis with `book`. Swap the leads, test again and check that core #41 reads 590 J.

```text
awakening
bank
inspect
sketch
recover
gather 101
assemble
loft log
clamp blank
turn form
turn form
clamp blank
turn form
turn form
wind port
reverse starboard
lace sail
prove coils
book
swap leads
prove coils
sling log
land log
saw billet
carve light
shape rudder
ridge hull
board deck 80
launch ship
spread sail
nose down
advance 2
trim level
approach
advance 8
leave deck
save
quit
```

Run `python3 Tools/Aether.py --play "$D/lift"` again. Enter `resume`, `haul home`, `pack hull`, `retire kit`, `book`. The rack holds the two turned forms, both cables, sail and cradle. A second retirement cannot produce more material.

To refit, enter `wind port`, `wind starboard`, `lace sail`, `prove coils`, `rig hull`, `charge rig`, `advance 10`. The rig should read **1,345 J** and the core **480 J**. Pack at home before switching to `natural`. Use `save` and `quit` when unoccupied and isolated. To pause at the lathe, save after a single stroke. A partially cut blank stays in the clamp until the second stroke. An uncut one can be returned with `release blank`.

## What the player makes

`loft log` replaces `survey log` for this journal. Both choices are exclusive. The old [supplied kit route](Slipway.md) remains available for prior journals. Neither command is authorized on the ordinary shore.

| Practice input | Work | Result |
|---|---|---|
| Two 1,000 g blanks, 200 mm long and 50 mm radius | Turn each against a 45 mm master | Two 810 g forms and two 190 g lots of shavings |
| Two 10 m insulated leads, 500 g each | Wind opposite stations and align polarity | Both original cables stay removable |
| 2,580 g sail and 6,800 g folding cradle | Lace the sail and fit both assemblies | 6,800 g shell with 5,200 g inside |
| Existing stowed staff | Commission with one 10 J discharge | 2.5 J cable heat and 7.5 J absorbed by the captive brake |

All **12,380 g** remain accounted for. Workshop machinery, master, detached stock, field kit components and 2,500 J in the shared lift rig are supplied. The practice lot IDs describe the exercise alone. There is no ore extraction, cable drawing, textile weaving, manufactured power cell or generated tree claim. A charged proof certifies the configuration. It does not refill the flight supply. The [existing hull controls](Slipway.md#choices-and-recovery) support trim, obstruction, passenger loss, passive landing, 5 J catch recovery and rollers.

Artisan FitCopy determines the volume ratio. AdvanceBatch accepts two useful 80 J strokes per unit. Ingenuity Transmission evaluates a 20 rad crank stroke through a 40-to-20 belt with 80% efficiency and a 2 Nm cutter load. Four manual strokes supply 400 J, with 320 J at the tool and 80 J lost. The practice values are assumptions for the exercise. The two standard leads use CopperStock resistance and the calibration pulse integrates 6.25 A²s. Quartermaster PackGraph, PlanPackTransform, BindTransformationHistory and TraceHistory carry custody and provenance. The work surface, claims and history commit together through the session proposal. Accepted journal actions reconstruct the job and the actual support graph on restart. No unattended crank work accrues.

## Check the ground without claiming it

Run `python3 Tools/Aether.py --shore --play "$D/site"`. Enter `river`, `inspect`, `sketch` and try these readings in metres.

| Command | Coast v7 seed 1166 |
|---|---|
| `survey berth -252 -228` | Dry terrain across 25 samples. Actor clearance unknown. |
| `survey berth -248 -240` | More than 23 cm of fall. The rough ridge flight study allows a wider range. |
| `survey berth 508 508` | Water |
| `survey berth -509 0` | Outside survey limits |
| `loft log` | No practice provisioning |

The terminal uses Coast terrain triangles and the generated stream bed and depth. The native shore Grimoire proposes a live 4.8 m square check 4.2 m ahead against Island samples, the active Homestead ledger, sight, pawn and visibility collision. It does not reserve a pad. A verified long timber delivery and retirement, durable deployed support, component stock handoff and mobile passenger owner are still required before ordinary-world deployment. A host-built camp table supports branch work but cannot supply a 4.6 m hull. The Verdant test reported zero registered sweet cherries among 1,705 generated parents. No rights were inferred from a species name or from Atelier workshop stock.

## Evidence and gates

* **PASS** `python3 Tools/Aether.py`, `python3 Tools/Aether.py --sanitize`, and `python3 Tests/Aether/Candidate.py` with the named Git objects in that script. A separate Linux passenger process could shift the trim and could not retire the kit. Disconnect landed at 807 J. A fresh process rejected the stale grant.
* **PASS** `python3 Tests/Aether/LoftReturn.py --sanitize` rebuilds the control sequence and terminal. It checks ten refits, the same #826 traced to #821, 11 fittings, 10 removals, a fresh process per workshop transition, refused actions with unchanged saves, the 1,265 J landing, two paid proofs, a 100 J to 80 J recharge and byte-identical shore journal. The control sequence exercises the action strings and part projection. Unreal widgets and player input remain untested.
* **PASS** standalone GCC C++20 with warnings as errors for Artisan Workshop, ForestToBench, Dugout, TimberTransport, SawStock, Ingenuity TestCableStock and TestWorkshopBelts, Quartermaster PackGraph, PackTransformation, TransformationHistory and IndividualHistory.
* **FAIL** unchanged ExplorerDrapeTest.cpp line 388 under GCC C++17 -O2 with EXPLORER_TEST_MAIN. Settlement difference (1.95, −0.60, 0.32) missed the squared threshold 4.
* **NOT RUN** UE 5.9, UHT, actual launch and controls, native save restart, peer endpoints, visual and performance review, optional assets and packaging. On an eligible hosted-only machine build Editor and Development, verify Shipping exclusion and run Unwritten.Aether.LiftShop and Unwritten.Aether.Slipway. In disposable solo practice use F10 → Settings → Developer → First Light at the bank. Craft and stow the staff. Choose Lift shop under Practice actions. Face the bench and use semicolon to cycle, backslash to confirm and apostrophe to cancel. Check the alignment markers and Lift shop · trace a part. After proof select Slipway and cycle to sling log. Use rig hull on level ground. Interrupt, recover, cold resume twice and inspect both parts. In a separate ordinary session select Survey · berth 4.2 m ahead in the Grimoire. Check an overhead obstruction, wet ground and a clear patch. Confirm unchanged inventory, release inputs and remove disposable journals only.

[Phase evidence](FirstLight.md#evidence-by-phase-and-owner) · [Draft #203 and disabled handoff](https://github.com/Kgray44/The-Unwritten-Lands/pull/203)
