# Build a passenger hull and bring it home

For a workshop start, use [Make the two lift coils](LiftShop.md) before surveying the log. The route below supplies the complete kit.

**Portable bank practice on hosted Linux.** From the draft source root with Python 3 and a C++20 compiler, keep this shell for the restart.

```sh
D=$(mktemp -d)
python3 Tools/Aether.py --play "$D/yard"
```

Type one command per line. The bank supplies the staff materials, one detached timber lot, a gantry, a 12 kg sail and lift kit and 2,500 J in the existing practice rig. You must gather, move and shape the pieces. The two cuts have different flight limits. Use a fresh journal to compare them.

```text
awakening
bank
inspect
sketch
recover
gather 101
assemble
survey log
sling log
land log
saw billet
carve light
shape rudder
book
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

This route landed 0.689836 m from home at Coast ground elevation 8.26 m with 1,265 J left. Run `python3 Tools/Aether.py --play "$D/yard"` again. Enter `resume`, `haul home`, `pack hull`, `book`, `save`, `quit`. The rack now holds the same hull, steering blade and kit. Total manual handling was 2,117.29 J. Try `rig hull` for flat ground or `ridge hull` to return to Coast. Packing cannot refill the rig. After packing, `natural` returns to ordinary rules.

## Choices and recovery

* Before landing the trunk, `return log` backs out of the lift. Each 10 cm lift requires 2,060.1 J at the manual capstan. Cutting is irreversible. While working, `book` shows what to do next, the kerf and the available mass.
* Try `carve stout` for 30 mm walls and a 35 mm floor. The lighter 20/25 mm section leaves enough headroom for the 80 kg pilot and 60 kg passenger. No extra durability bonus is assumed.
* While sailing, try `breeze 200 0` (practice cm/s), `free yaw`, `turn starboard`, `bank right`, `climb` and `advance 1`. Watch the two station forces. Each must stay at or below 1,350 N with 5% extra required for climb. Use `straight`, `trim level`, `level` and `approach`. Terrain, energy and clearance can stop a flight. Allow time for descent.
* `lost footing` grounds the craft and clears occupancy. On a passenger disconnect the pilot must still `leave deck`. A tripped catch blocks boarding and packing until `reset catches` spends 5 J. If needed, `charge rig` with the staff stowed and `advance 10` transfers 80 J from 100 J in the core. Ground recovery on rollers moves at most a metre per `haul home`, checks ten segments and can refuse steep or unsupported ground. Fly closer if necessary. Save only when unoccupied and isolated. A crash returns to the last successful save.
* For two processes use [the private Linux socket instructions](FreeSail.md#the-crossing--wind-passengers-and-a-way-home) with an empty journal. Use the cut sequence above through boarding in the pilot terminal. Connect the passenger and enter `invite aboard` as pilot, then `accept deck` as passenger. Launch and spread sail. Banking right should fail with the passenger forward. Have them `walk right` then `walk aft`. Try banking again. The passenger cannot pack the hull, steer or haul it home.

## What actually changes hands

The survey uses the detached 4,600 mm ForestToBench test measurements with 1,750 kg dry wood and 350 kg water. Keystone checks length. Quartermaster cargo moves #810 from bank to hook to rack. Material claims and PackGraph transactions follow the saw, dugout and paddle operations through Artisan and BindPhysicalCraftHistory. The paddle becomes the steering blade. Mounting moves #813, #816 and kit #805 to frame #804. Recovery returns these three to rack #803. The activation journal replays these same calls. No rack refund creates a new tree.

| Cut | Hull g | Blade g | Retained remnants g | Kerf and shaping losses g | Total timber g | Fitted kg including kit |
|---|---:|---:|---:|---:|---:|---:|
| Light | 94,740 | 936 | 1,955,515 | 48,809 | 2,100,000 | 107.676 |
| Stout | 127,476 | 936 | 1,922,779 | 48,809 | 2,100,000 | 140.412 |

The fitted mass, hull inertia, steering blade offset and 2.4 m clearance envelope affect actual flight. The centre floor remains 3 × 1.5 m. Kit and support dimensions are developer assumptions. The 22 kN gantry, saw and carving station are supplied. This does not establish a generated timber supplier, powered sawmill, manufactured lift kit or ordinary world passenger deployment. The shore path refuses the survey. The generated canopy test found zero registered sweet cherries among 1,705 parents. Harvest stays closed pending an independent published identity and retirement transaction.

## Reproduce and qualify

* `python3 Tools/Aether.py` and `python3 Tools/Aether.py --sanitize` include Slipway, SlipwayLoads and the Linux passenger run. `python3 Tests/Aether/Candidate.py` also requires the three pinned Git objects in that script.
* **PASS** for 202 independent pilot weight checks from 40 through 140 kg across both cuts. 196 boardings plus 69 guest configurations produced 265 landings, 225 climb grants and 40 climb refusals. The vertical runs require balance within 1e-7 J for floating point rounding. Additional cases reject a pinned blank, modified mass, a blocked span, stale grant, premature pack, occupied save and repeated refund. On passenger loss the hull landed at (0.690083, 0.690391) m with 807 J and a tripped catch. A fresh host refused the previous grant.
* **PASS** for `python3 Tests/Aether/SlipwayReturn.py --sanitize`. A new executable invocation at each fabrication boundary independently checks section volumes, rejected commands and unchanged saves. The separate wind and yaw route retained 1,261 J light and 1,050 J stout after return and fitting again. Both cuts also returned from each of ten flat landing positions across process restarts. All 20 refits preserved charge and then accepted exactly 80 J from 100 J at the core. The independent Landings.py and SparReturn.py --sanitize regressions passed. ForestToBench, Dugout, SawStock and TimberTransport also passed standalone.
* **FAIL** unchanged ExplorerDrapeTest.cpp line 388 on GCC with C++17, -O2 and EXPLORER_TEST_MAIN. Settlement difference (1.95, −0.60, 0.32) missed the squared limit of 4.
* **NOT RUN** Unreal. On a verified hosted-only UE 5.9 machine build Editor and Development first. Check Shipping exclusion. Run `Unwritten.Aether.Slipway` for the in-memory case. Separately use F10 → Settings → Developer → First Light at the bank on dry level ground. Complete the staff and select Practice actions → Slipway. Proposed keys are semicolon to cycle, backslash to confirm, apostrophe to release. Face the bench scale, check Grimoire · First Light, rig the hull and step onto the brass plate 4.2 m to the right. The native proposal uses the low bank and local wind. Coast ridge controls are portable only.
* Check blocked ends, actual moving floor contact, menu interruption, charge isolation beside the moved craft, return, possession loss and repeated cold Save First Light / Resume. Capture the mass, station loads, remaining energy and absence of orphan collision. Compare reduced motion and 130% scale. Genuine peer play requires a network owner beyond the standalone bank. Rendering, packaging, peers and vendor assets remain unqualified. Use only disposable practice saves. No live dispatch.

[Phase and owner evidence](FirstLight.md#evidence-by-phase-and-owner) · [Ordinary shore limits](FieldSpar.md) · [Draft #203](https://github.com/Kgray44/The-Unwritten-Lands/pull/203)
