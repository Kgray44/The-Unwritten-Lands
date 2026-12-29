# The crossing · Wind, passengers and a way home

See [A turn above the bank](Altitude.md) for the subsequent heading brake, height controls and shore guest session. This page covers the original locked-heading mode.
Hosted portable play. These are Linux practice processes using the production model. They do not establish Unreal multiplayer, rendering or physical contact.

## First flight

Start with a fresh file in a private directory. Python 3 and a C++20 compiler are required.

```sh
D=$(mktemp -d)
python3 Tools/Aether.py --play "$D/flight.ae"
```

Enter one command per line.

```text
awakening
prepared
rig deck
board deck 80
launch ship
spread sail
breeze 400 0
turn port
advance 10
land ship
leave deck
save
quit
```

Relaunch the same command and enter `resume`. The empty hull is at (5.24275, −0.840443) m. The lift rig retains 1296 J. Use `natural` to return to ordinary play. The practice supplies a fitted staff, a 100 kg hull, a 2500 J lift rig and an 80 kg pilot. The local test wind is in cm/s. Use `straight`, `turn starboard` or `reef sail` in flight. Try `advance 2` and `snub rope` instead of the ten-second run to catch the hull close to the departure bollard. The measured 14.9898 N pull uses 0.35 m of runout and 5 J of control energy. Outward motion, working load under or equal to 300 N, remaining line and reserve matter. The arrest is an integrated work estimate. There is no simulated rope mesh or persistent tether after arrest.

Sail motion integrates at 60 Hz within whole world seconds. The sail and stern foil use air velocity relative to the hull. A 4 m/s air mass transferred 689.264 J in the solo run. The moving hull held 84.5352 J before landing. The brake and aerodynamic losses account for the rest. The gravity and hover budget stays separate from the air. A 3 m/s safety catch ends flight. The fixed-heading frame supports continuous horizontal travel at 0.5 m height. Free yaw, pitch, climb and high-altitude flight remain open. The original [stroke controls](AirDeck.md) retain their own ten-pad limit.

## Two terminals on the same Linux host

Use a fresh directory. The second terminal needs the printed directory name. The private socket grants the single local passenger role. It never listens on a network. Use one pilot per journal.

```sh
D=$(mktemp -d)
echo "$D"
python3 Tools/Aether.py --play "$D/crew.ae" --crew "$D/deck"
```

After the pilot prints ready, run the following in the second terminal with the actual directory.

```sh
python3 Tests/Aether/Passenger.py /path/from/pilot/deck
```

| Turn | Player | Commands in order, one per line |
| --- | --- | --- |
| 1 | Pilot | `awakening`, `prepared`, `rig deck`, `board deck 80`, `invite aboard` |
| 2 | Passenger | `accept deck`, `walk aft` (occupied), `walk left` |
| 3 | Pilot | `launch ship`, `spread sail`, `breeze 400 0`, `turn starboard`, `advance 3` |
| 4 | Passenger | `look`, `walk aft`, `look` |
| 5 | Pilot | `snub rope`, `save` (refused aboard) |
| 6 | Passenger | `release` |
| 7 | Pilot | `leave deck`, `save`, `quit` |

This two-terminal run shifted support from 1088.91 / 1265.49 N to 1177.2 / 1177.2 N. The brake took 24.905 N. Restarting the pilot command restored (0.756014, 0.123871) m and 993 J without a passenger or helm grant. A private 60 kg practice load represents the live passenger process. Both people can move between nine local stations. Only the pilot supplies elapsed time and helm input. A declined invitation, `dismiss`, `release`, disconnect or lost footing removes the grant. After dismissal reconnect the passenger client before requesting another invitation. A new invitation is required after reconnect. Invitations expire for acceptance after ten world seconds. A failed invitation can be cleared with `dismiss`. Journals replay accepted load changes and work. They contain no socket or reusable connection grant.

The automated passenger case uses `equip`, `fairwind 0`, `stow` after rigging and before boarding instead of providing ambient wind. The anchor costs 200 J for 20 seconds. Disconnect at ten seconds landed at (0.315234, −0.051791) m with 928 J left in the rig. Rejoining with an obsolete ticket failed. Two fresh pilot processes independently read the empty deck.

## Private lamp bearing

Start `python3 Tools/Aether.py --shore --play "$D/shore.ae"`. Enter `awakening`, `inspect`, `sketch`, `recover`, `gather 101`, `assemble`, `equip`, `light`, `aim`, `cast`, `steer`, `bind`, `lamp bearing`. The fixture reads 180 degrees from the workshop. The pulse costs 2 J in the core and 1 J in the lit socket. A second immediate request fails, including after `stow`, `save`, `quit`, relaunch, `resume`, `equip`. Use `advance 1` and try again. An absent or incorrect host, wrong wearer, disabled link, depleted signal or distance above 30 m yields no direction. No person is tracked.

## Reproduction and limits

Run `python3 Tools/Aether.py`, `python3 Tools/Aether.py --sanitize`, `python3 Tests/Aether/Landings.py` and optionally `python3 Tests/Aether/Candidate.py` with the previously pinned private header revisions. The main Linux runner builds the passenger host and launches its separate Python client. Independently run this sweep.

```sh
g++ -std=c++20 -Wall -Wextra -Werror -O2 -DTUL_PORTABLE_HYDROLOGY=1 -I Source/UnwrittenLands Tests/Aether/SailSweep.cpp -o "$D/sweep"
"$D/sweep"
```

The 1521 mass, wind and rudder cases gave 822 speed catches and maximum energy residual 1.81899e−11 J. The 1e−8 J tolerance covers accumulated double rounding over 720 substeps. Separate ExplorerDrapeTest.cpp line 388 remains a known failure on both unchanged main and the preceding draft. No drape files changed.

## Hosted native qualification · NOT RUN

1. Verify a hosted-only UE 5.9 destination. Build both targets and run `Unwritten.Aether.DeckModel`. Compare the separate in-memory test with the terminal. Confirm Shipping excludes the practice bank.
2. Follow [the bank setup](AirDeck.md#native-qualification--not-run). In Walkable deck, take helm on the brass plate and launch. Select spread sail. Inspect the aft cloth and tiller. Compare port, straight and starboard with recorded island wind. Native samples use bank-local axes. The practice air anchor and world wind need alignment checks at rotated sites. Verify movement on the actual floor and attempted arrest near the original datum. A missed one-second observation, invalid wind, obstructed sweep, excessive horizontal step or menu interruption must release the helm. Inspect clipping and moving-base lag. Land and exit, then save and resume in another process.
3. In the separate ordinary Windward solo route bind a real Homestead lantern, equip the staff, move away, then cycle to lamp bearing and confirm. Compare camera-relative direction and residual charge. Test missing lamp, range, denied link, immediate retry and a fresh Waymark.
4. A native shared deck still needs the authority owner to supply authenticated seats, actual masses, floor contacts, swept passenger clearance, disconnect teardown and replicated poses. The existing bank remains solo. Do not use the local socket transport in a shipping target. Keep the standing sweet cherry grant held. Discard only disposable test saves.
