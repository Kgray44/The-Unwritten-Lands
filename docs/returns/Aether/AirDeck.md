# First Light · Solo airship deck

See [Free Sail](FreeSail.md) for the additional continuous mode and local passenger process. This page describes the original solo stroke exercise.
**Playable in the terminal on hosted Linux.** From the root of the draft branch run `python3 Tools/Aether.py --play /tmp/solo-airship.ae` with a fresh file. Do not add `--shore`. This is the separate developer bank. It supplies one practice staff, the same 100 kg hull as the captive hoist, an empty hold and the existing 2,500 J timber rig.

## Fly and return

Enter each line. The first save should refuse while the rider is aboard.

```text
awakening
prepared
rig deck
board deck 100
walk fore
walk left
launch ship
deck light
fly fore
advance 1
save
advance 1
fly right
advance 2
land ship
leave deck
save
quit
```

Relaunch with the same command and enter the following. The unattended launch should refuse. The last command returns to ordinary play.

```text
resume
launch ship
advance 26
charge rig
advance 10
natural
quit
```

Use `walk aft`, `walk right`, `fly aft` and `fly left` for the opposite directions. Each metre takes two seconds. Finish the stroke before landing. On a separate trial use `lost footing` to break contact during transit. The passive catch returns to the last committed position. No refund. Use `isolate rig` to stop charging. A charged `sun blind` runs for 20 seconds, leaves one quarter of the opening clear in bright sunlight and defaults open on missing input. `open blind` cancels early. Bring the empty craft home and wait for the beacon and blind to expire before `strike deck`. Do not expect unlimited trips on the original supply.

## Measurements

The test mass is a developer input. Native source reads the local character movement mass. No simulated guest or peer grant is involved.

| Step | Result |
| --- | --- |
| Walk toward bow | Support reactions 833.85 and 1128.15 N. Either station above 1350 N refuses the shift. Side load is checked separately. |
| Rise half a metre | 200 kg total. 981 J gravitational work. 1227 J withdrawn at nominal 80% efficiency, rounding input up to whole joules. Passive landing dissipates the stored work. |
| Two horizontal strokes | 125 J per metre for a symmetric acceleration and braking cycle with 1 m/s peak. Hover consumed another 40 J in four seconds. |
| First fresh read | Position (1, 1) m. No rider. Rig 953 J, spent 1521 J, beacon 26 J. Sum 2500 J. |
| Recharge | After 26 more seconds and a ten-second charge, rig 1033 J, core 500 J, combined losses and spent work 1567 J. Sum 3100 J. Interrupting after three seconds transfers 24 J, loses 6 J and leaves 570 J in the core. |

The lift unit has its own finite supply. The staff charges it at 10 W. The flight envelope is a low, untethered practice volume with ten landing sites in bank coordinates, fore/aft from −2 to 2 m and lateral from 0 to 1 m. The deck can move in two axes independently of the earlier track and captive hull. This is a bounded control model with prescribed strokes, discrete support positions and a passive catch. It has no continuous six-axis aircraft dynamics or coupled atmospheric propulsion. The separate [captive hull](FieldEquipment.md#try-the-captive-hull) still tests sail and rudder reaction to local air. The moving deck is solo only. A second person walking around a networked cabin remains open.

## Portable verification

Use `python3 Tools/Aether.py`, `python3 Tools/Aether.py --sanitize`, and the optional `python3 Tests/Aether/Candidate.py` with the [pinned dependencies](FirstLight.md). `Deck.cpp` writes and reads in separate processes. `DeckSafety.cpp` checks all integer rider masses from 40 to 140 kg, split time, interrupted transfer, blocked load shifts, exhausted power, unsupported worlds, cargo uniqueness and torn journals. The separate command `python3 Tests/Aether/Landings.py` rebuilds the production terminal, flies to each landing and checks two new process reads per site. Do not edit portable headers during a build.

## Native qualification · NOT RUN

1. On a verified hosted-only UE 5.9 destination build the editor and game targets. Run `Unwritten.Aether.DeckModel` in the editor as an in-memory check. Confirm Shipping excludes the developer bank actions. Keep loaded movement, packaged play and visual review separate.
2. Open a disposable solo practice bank from F10 → Settings → Developer → First Light at the bank. Use level, dry open ground with space to the right. Inspect, sketch, recover, gather and finish the staff. In Practice actions select Walkable deck. Proposed defaults are semicolon to cycle, backslash to confirm and apostrophe to release. Stow and rig the deck.
3. Walk onto the brass plate using ordinary movement. Confirm Take helm. Check the current walkable floor is the new movable component and that the local character owns it. The driver stays unattached with collision enabled. Walk fore, aft and across the floor. Compare station indicators and measured character mass. Verify a blocked edge, departure, jump, menu interruption, camera switch and possession loss. No other seat should acquire control.
4. Launch, use the beacon and blind, then fly two perpendicular strokes. Check overhead and ground sweeps, a newly blocked span, an obstructed pad, dark and bright sky, depletion and the passive landing. Confirm the rider follows the moving floor without camera pull or clipping. The side rails and canopy are visual only. Record actual accepted poses, support, load, input and energy. The real clock charges hover during player hesitation.
5. Attempt a save and bank removal aboard. Land and leave, wait for the floor to settle, walk off, save the isolated practice journal and quit completely. Start a separate process near the saved bank and resume. Check the location and remaining energy. A blocked restoration must leave the original journal intact. Compare the regular Natural and developer paths and remove only the disposable practice slots.

The desktop, live Foundry and vendor pack were not accessed. No engine build, physical movement, screenshot, multiplayer or packaging result is asserted. The [standing cherry limitation](FieldEquipment.md#standing-cherry) remains unchanged.
