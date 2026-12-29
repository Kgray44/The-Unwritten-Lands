# A second life for the smooth branch

**Portable shore route exercised on hosted Linux.** The station can use a whole gathered branch as a stationary crane jib or a powered shuttle over two landing pads. The shuttle carries one parcel. It cannot carry a passenger. [Passenger flight](Ridge.md) still uses the separate developer hull.

## Build, deliver, dismantle

From the repository root with Python 3 and a C++20 compiler, choose a fresh journal.

```sh
D=$(mktemp -d)
python3 Tools/Aether.py --play "$D/shore" --shore
```

Enter one command per line. The measured terminal site supplies the lantern, brass, loose cherry specimens, fitting kit, regulator, mill hardware, parcel and site stock. Neither command to mount a spar creates a branch. The shore rejects `prepared` and free recharge.

```text
awakening
inspect
sketch
recover
gather 101
assemble
fit wheel
equip
feed
advance 14
stow
gather 102
mount courier 102
sling parcel
unknown sky
cross span
calm
cross span
advance 1
save
quit
```

Unknown weather must refuse without spending. The second crossing reserves 14 J. Relaunch the same command in the same shell. The empty-handed return costs another 11 J.

```text
resume
unlash
advance 2
receive parcel
receive parcel
cross span
advance 3
unlash
disassemble
gather 102
assemble
save
quit
```

Early removal and duplicate unloading must refuse. The final staff uses smooth cherry #102, the original scarred #101 is loose, #307 is on the far pad, and 175 J remains at the bench with 400 J in the core. Run again with `resume`. Enter `natural` to suspend after landing. Use another path to repeat.

To make a crane, replace `mount courier 102` with two `bank soil` actions and `mount crane 102`. The jib stays fixed and the hook moves. Each 500 g of ballast costs 10 J to place. The first loaded crossing costs 7 J. The empty return costs 3 J. Use `catch spar` to arrest a stroke at its departure pad. Paid energy dissipates. Receive the parcel there or retry with enough charge. When the empty rig returns home, `unlash` restores exactly the original branch. No soil, electricity or other hardware is refunded.

## Custody, energy and permissions

* Session uses the same field card, history and PackGraph as the staff. Keystone checks a 1,400 × 38 × 38 mm, 720 g specimen against its recorded measurements. Quartermaster InstallMember and RemoveMember stage the selected whole item, stack, assembly #53 and history before publishing with MovePack. A later staff installation advances that member's history even when its previous assembly has a larger sequence number. The mount and wheel share the existing station. The track and linked shipment cannot claim its active pads.
* For a 500 g parcel and 720 g flying spar, the 40 cm rise and 60 cm triangular stroke at 1.2 m/s peak require 5.66568 J useful. Divide by 0.75, round up and add 6 J for control. The stationary jib uses only parcel mass and 3 J of control. The model checks the 15 N lift limit, world power limit, and crane moment against 1 kg of soil at 35 cm. The work reading counts completed strokes. The prepaid packet stays reserved until brake or touchdown, then becomes heat. There is no regeneration.
* On Linux add `--crew "$D/socket"` to a fresh shore launch. This host opens the measured shore automatically. Enter the first route from `inspect` through `sling parcel`, then `cross span` and `advance 3`. In another terminal run `python3 Tests/Aether/Passenger.py /actual/path/to/socket` using that same socket path. At the host enter `offer parcel`. At the guest enter `receive parcel`. This permits only unloading to the far pad. It conveys no stock ownership, spending, helm or save rights. Disconnect, host actions, stale revision or restart invalidate the grant. Tests use separate local processes and fixed role identities. No Unreal peer claim.

## Native route for Core · NOT RUN

Use the [ordinary shore](Riverbank.md) with a host-built lantern in standalone Awakening. Place a camp table near the brass fitting. The regular catalog offers Table. The longer Bench is available only when Homestead enables it. The 124 cm table supports a centred spar with 8 cm overhang per side. Stand within 3 m of the top and 3.5 m of the fitting. Keep 140 cm clear along the tabletop and leave the dry span beside the wheel unobstructed.

Sketch, then select the corresponding actions in F10 → The Explorer's Journal → Grimoire. Close and face the actual branch for gathering or the brass for work. Backslash confirms, semicolon cycles and apostrophe catches. The table is a reusable work surface. Construction validates the live host ledger, piece ownership, reach, visibility and clearance. The station stays anchored to the original shore survey. During travel check both tips, the inclined parcel approaches, obstacles, wind and water. Check reduced motion, lost possession, interruption, missing lantern, cold Waymark return, final inventory and teardown. A missing lantern permits local unloading and an empty trip home when safe. Run Unwritten.Aether.FieldSpar on an eligible isolated editor before the live walk. The case tests Reach internally and cannot establish real input or placement.

## Reproduction

```sh
python3 Tools/Aether.py
python3 Tools/Aether.py --sanitize
python3 Tests/Aether/SparReturn.py --sanitize
python3 Tests/Aether/Candidate.py
```

The candidate requires the private object pins recorded in Candidate.py. The independent cold test starts a new terminal for each transaction, compares journal bytes after refusals and repeats with branches #101 and #102 in both roles. With an extra paid catch, both cranes ended at 163 J and both couriers at 161 J. The separate unchanged ExplorerDrape baseline still fails at line 388.

The shore uses site-provided loose members and an existing assembly kit. A standing cherry harvest, a landscape timber supplier, manufacturing the wheel and station from raw lots, a full-size aircraft frame, a gorge-scale freight route and native shared control remain open. No ordinary-world passenger hull or new tree record was granted.
