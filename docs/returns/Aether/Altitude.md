# A turn above the bank

## Fly it on hosted Linux

Use a fresh journal and a C++20 compiler. Run the following at the repository root.

```sh
D=$(mktemp -d)
python3 Tools/Aether.py --play "$D/flight"
```

Enter each line. The first save should refuse while the deck is still 5 cm above the ground.

```text
awakening
prepared
rig deck
board deck 80
launch ship
spread sail
free yaw
breeze 400 0
turn port
climb
advance 5
lock yaw
level
descend
advance 2
approach
advance 6
save
advance 1
leave deck
save
quit
```

Restart with the same flight command, enter `resume`, test an unoccupied `launch ship`, then enter `natural`. The practice supplies the staff, hull and lift rig. The 80 kg rider and local 4 m/s breeze are test inputs. On the [two-process deck](FreeSail.md#two-terminals-on-the-same-linux-host) use these controls from the pilot terminal. The passenger can walk between stations and change the support reactions.

**Measured on the production portable model**

| Stage | Observation |
| --- | --- |
| Five seconds under sail | −20.2583° heading, 75 cm, 791 J lift reserve. Starboard mirrors the yaw. In calm air the rudder produces zero turn. |
| Two seconds of descent | 65 cm, 771 J. Locking the heading dissipates rotational energy. |
| Touchdown and cold restart | (2.70774, 0.20625) m, same heading, no pilot, zero spin, 771 J remaining and 1729 J spent. Net wind contribution 496.838 J, fully dissipated after braking. |

The sail and foil sample relative flow at 60 Hz. A released heading brake lets the foil apply torque 1.3 m aft. A locked brake retains the earlier lateral steering mode. Yaw inertia uses a uniform 3 × 1.5 m plate with the total loaded mass. Actual Quartermaster cargo moments and rider stations determine the two vertical reactions. Climb requires a 5% force margin at both 1350 N stations. If a passenger moves outside the climb margin, the next lift pulse stops. It does not spend the unused increment.

The practice rig supports 5 cm/s climbs and controlled descents in whole-second pulses, 10–100 cm above the bank. Each upward pulse costs the ceiling of mass × 9.81 × 0.05 / 0.8 joules plus 10 J hover. The separate rig supplies this mechanical work. `approach` brakes horizontal motion and lowers at up to 10 cm/s without drawing from the rig. Leave the helm only after touchdown. At the original 50 cm height `land ship` still uses the earlier immediate catch. Contact loss and passenger revocation retain emergency release. This is a low-altitude prototype with no pitch, roll, independent station batteries, persistent occupants or unrestricted terrain flight.

## Two processes for First Light

This uses the ordinary Reach model, Quartermaster custody, Orbit consent and BEND1 journal on measured shore fixtures. The developer socket runs only in the Linux harness. It is local to a private directory. No Unreal peer, live identity provider or generated site is asserted. This mode opens an opted-in shore. It refuses the supplied `prepared` shortcut.

```sh
D=$(mktemp -d)
echo "$D"
python3 Tools/Aether.py --shore --play "$D/bend" --crew "$D/link"
```

After ready, substitute the printed directory in a second terminal.

```sh
python3 Tests/Aether/Passenger.py /path/from/host/link
```

| Who | Enter one command per line |
| --- | --- |
| Host | `inspect`, `sketch`, `recover`, `gather 101`, `assemble`, `equip`, `light`, `aim`, `cast`, `invite` |
| Guest | `accept light`, `look`, `bind` (refused) |
| Host | `advance 2`, `save` (refused) |
| Guest | `release` |
| Host | `steer`, `bind`, `advance 20`, `stow`, `save`, `quit` |

Rerun the host command for a cold read. The interactive trial retained binding 17, lantern 200 J and core 290 J. Two seconds of handheld light used 10 J. The socket received 300 J once and spent 100 J. In the longer disconnect and regrant test the additional actions made the binding number 22. Both subsequent cold readers saw the same 22. Guest `release` before acceptance declines. A lost connection drops consent. A new connection needs a new invitation. The local handle incorporates a fresh process generation and is never serialized. The test waits for the disconnect acknowledgement before closing the host output, fixing an intermittent broken pipe on the last restart.

## Recovered heat and chime

Use `python3 Tools/Aether.py --shore --play "$D/kitchen"` without the socket. Enter `awakening`, `inspect`, `sketch`, `recover`, `gather 101`, `assemble`, `equip`, `fit wheel`, `feed`, `advance 14`, `stow`, `bank soil`, `pump`, `gate`, `fridge`, `warm plate`, `advance 3`, `save`, `quit`.

Relaunch and enter `resume`, `serve meal`, `serve meal`, `induce`, `bell`, `advance 4`, `sustain bell`, `damp bell`, `works`. The second serving refuses. Refrigeration rejects 30 J to the room. The plate receives 18 J from a 20 J draw, then loses 3 J before serving. The existing food heat store ends at 95 J and the room retains 10 J. The 200 J bench capacity leaves the core at 400 J. The chime requires an initial strike and a connected probe. A 5 J pulse adds 4 J vibration and 1 J heat. Damping dissipates the remaining 10 J. This models workshop heat and vibration, with visual and text feedback. Food inventory, audio and human comfort remain separate owner work.

## Checks and handoff

Run `python3 Tools/Aether.py`, `python3 Tools/Aether.py --sanitize`, the [pinned overlay](FirstLight.md) via `python3 Tests/Aether/Candidate.py`, and `python3 Tests/Aether/Landings.py`. Separate load check below.

```sh
g++ -std=c++20 -DTUL_PORTABLE_HYDROLOGY=1 -Wall -Wextra -Werror -I Source/UnwrittenLands -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie Tests/Aether/LoadEnvelope.cpp Source/UnwrittenLands/Aether/FirstLight.cpp -o "$D/loads"
"$D/loads"
```

The 3042 wind cases including free yaw produced 1866 speed or spin catches and a maximum 2.18279e−11 J residual. Of 1010 load cases, 342 refused boarding, 81 supported level flight only and 587 climbed. Peak rig balance error was 9.09495e−13 J. Each admitted case restored and unloaded the same cargo once. The independent cloth test remains a baseline failure at ExplorerDrapeTest.cpp line 388. No cloth source changed.

**Native qualification pending.** On a verified hosted-only UE 5.9 destination build both targets. Run `Unwritten.Aether.DeckModel` and `Unwritten.Aether.HeatRecovery` as editor model tests. Next use the [Walkable deck route](AirDeck.md) and the actual island wind. Check the rotating floor, 170 cm half-width clearance, overhead and water rejection, yaw lock, descent, camera and menu interruption, save refusal during movement and re-entry in a new process. The native bank remains solo. On the separate Windward route face the brass station, use the plate and chime actions, check the gauge and reduced motion, save a Waymark and reload before serving. Keep true network endpoints, rendering, packaging and the optional pack trial distinct. No live Foundry request.
