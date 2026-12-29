# Crossing the ridge and working the freight hook

**Portable controls exercised on hosted Linux.** The deck and cargo equipment are supplied. The ridge uses Coast geometry. The shore uses measured fixture coordinates and the production Reach command path. Unreal controls and visuals remain NOT RUN.

## Pilot a loaded deck

From the repository root with Python 3 and GCC supporting C++20, keep the journal outside the checkout.

```sh
D=$(mktemp -d)
python3 Tools/Aether.py --play "$D/flight"
```

Enter one command per line.

```text
awakening
prepared
rig ridge
board deck 80
launch ship
spread sail
nose down
bank right
advance 2
trim level
breeze 400 0
advance 12
approach
advance 8
leave deck
save
quit
```

Rerun the same launch command and enter `resume`. The empty deck rests at (13.4739, 8.76215) m relative to the launch site, ground 7.98 m, rig 1,141 J. A launch without boarding refuses. Enter `natural` for ordinary play. Use a fresh journal to repeat the supplied setup.

* After two seconds the deck is 0.690 m east and 0.690 m north. Clearance fell from 50 to 47 cm. At 14 seconds it reached 76 cm, still at 8.74 m altitude. Directly after spreading sail in a fresh run, try only `breeze 400 0` and `advance 150`. The unsupported route stops at 3.80844 m east.
* Use `nose up`, `nose down`, `bank left` and `bank right` in two-degree steps up to four degrees either way. `trim level` flattens thrust. `level` stops vertical commands. `climb` and `descend` move 5 cm per second subject to supply. The ridge climb ceiling is 4 m above ground, rarely reachable on the initial charge. `approach` brakes and lowers 10 cm per second. `lost footing` immediately catches and releases the crew. Saves require disembarkation.
* Repeat with [two local processes](FreeSail.md) using `rig ridge`. Invite before launch. A passenger can shift weight and withdraw. The pilot alone controls thrust, weather and persistence. Disconnect while banked forces a level catch. A new process needs a new grant. This exercises Unix sockets only.

The 180 kg craft and pilot use a 2,500 J rig. Each tilted second costs 4 J plus positive propulsive work divided by 0.8 rounded up, capped by refusal above 300 J. Hover draws 10 W. Net thrust work was 84.3933 J. Wind added 509.17 J. Braking and losses took 1,733.71 J and aerodynamic dissipation 593.564 J. The 26 cm lower endpoint accounts for −459.108 J of gravitational energy. Tests sum stored energy, signed terrain change, motion and losses against input plus wind within 1e-7 J to accommodate floating-point summation.

The 17 by 17 cache uses Coast field (1166, 512, 84), revision 7, centred at (−248, −240) m. Each 60 Hz path sample checks nine points over a 3.4 m square. Travel outside ±28 m, heights outside 2–100 m, ground spread over 85 cm or insufficient clearance reject the proposed second before propulsion debit. This tests terrain triangles only. Carved water, foliage, structures, a full rigid-body hull, passenger movement replication and ordinary-world airship deployment remain open.

## Move one parcel across the overhead span

```sh
python3 Tools/Aether.py --play "$D/shop" --shore
```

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
bank soil
bank soil
fit track
open breaker
rig cabin
load cart
trim cart
close breaker
raise cabin
advance 4
slide hook
advance 1
slide hook
save
quit
```

Repeat the launch command with the same journal. The immediate first stroke below must refuse while latching. The second unload must refuse because the parcel has left the car.

```text
resume
slide hook
advance 1
slide hook
advance 1
slide hook
advance 1
open breaker
lower cabin
advance 4
unload cart
unload cart
works
save
quit
```

The installed track uses the existing bogie #54. One kilogram from the two-kilogram site soil lot stabilizes the supports. No landscape excavation is implied. At full travel the loaded reactions are 4.905 and 14.715 N against a 20 N limit. Four 15 cm strokes at 2 J plus 44 J of lift leave 128 J after the two soil operations. Parcel #307 ends at #306. Use `return hook` at the upper stop for the reverse stroke. Midspan descent, obstruction, insufficient power or ballast and an occupied pad block the move. The hook is a discrete latched transfer. Continuous suspended-load swing is outstanding.

## Qualification

Run `python3 Tools/Aether.py`, repeat with `--sanitize`, then `python3 Tests/Aether/Landings.py`. The separate private candidate uses the pins in Tests/Aether/Candidate.py. Run the independent sampler from the repository root.

```sh
g++ -std=c++20 -Wall -Wextra -Werror -I Source/UnwrittenLands -DTUL_PORTABLE_HYDROLOGY=1 -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie Tests/Aether/TerrainSweep.cpp -o "$D/sweep"
"$D/sweep"
```

PASS 841 uncached comparisons and 675 trajectories, including 637 protective stops. Largest residual 2.72848e-12 J. The independent unchanged ExplorerDrape test still fails at line 388.

On a permitted hosted UE 5.9 build, run Unwritten.Aether.DeckModel. Use the Walkable deck leaf on dry bank practice ground. Check both tilt axes against walls and verify levelling before descent, menu interruption and travel cleanup. The native deck uses actual Island clearance and wind with the original low ceiling. The terminal ridge is deliberately separate. At the [ordinary shore](Riverbank.md), verify two dry pads, weather and collision sweeps, parcel and cabin alignment, support readings, save during latch and reload in a fresh process. Remove only disposable test saves. Ordinary inventory sourcing for the hull, standing sweet cherry registration, native peers, artist mapping and package qualification remain held.
