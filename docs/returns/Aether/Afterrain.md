# Afterrain · a light to walk home by

Start from the brass fitting at the mill. Try the rising bank west of the stream, then the hollow on the east. The staff draws ferns where the path rises, harebells where it drops and water stars on the gentler stretches. After dark a single light traces your steps back to the mill. Decide how long to leave it out and whether to pour its water into the roots.

## Play on Linux

Use Python 3 and a C++20 compiler in the private branch checkout. Keep the same shell for both launches.

```sh
D=$(mktemp -d)
python3 Tools/Aether.py --shore --play "$D/path.ae"
```

One line per action. If you have [already learned Dew Stitch](FallStudy.md), resume with a charged staff and a free socket instead. Keep at least 100 mL in the header. On a fresh outing try this westward walk.

```text
millbank
inspect
sketch
recover
gather 101
assemble
fit wheel
fill header
advance 1
equip
pulse slow
advance 1
pulse even
advance 1
pulse quick
sketch even
map
west
west
mark path
west
west
mark path
west
west
mark path
book
east
east
east
east
east
east
light
aim
cast
steer
bind
open path
stow
advance 5
map
save
quit
```

Run `python3 Tools/Aether.py --shore --play "$D/path.ae"` again. The asterisk on the map is the returning light. Watch it move every two seconds with `advance 2` and `map`, or follow this exact timing.

```text
resume
book
map
equip
pour path
advance 1
stow
book
save
equip
open path
stow
advance 44
advance 1
close path
erase path
unbind
natural
quit
```

Save before quitting to keep the final cleanup. Without another save this example keeps the watered plant and the remaining 265 J for another try. For the higher fall start a new journal with `cascade`, choose `sketch slow` and try east first. Marks are private. Closing releases the water in place. Erasing never refunds light. When the last spark dies, close the lens or pour the water, then unbind to free the socket.

## What the walk measures

* A portable survey cursor starts at the fitting on each entry. The Coast terrain and water feed the map. Each accepted metre takes one second. The staff draws three to eight marks, 1.5 to 4 m apart and within 24 m of the fitting. Each leg checks the centre and both sides every 25 cm or less. The cursor has no pawn collision or movement authority. Station work resumes at the origin.
* The shore fixture provides the site, loose wood and crystal, workshop supplies, plot and lantern. The player recovers the core, selects the scarred member and assembles the staff. The petals describe relief and supply no harvestable plants. There is no grant of standing sweet cherry, ordinary long stock, mobile support or passenger departure.
* Interactive west walk PASS. The last point was 83 cm above the brass. Three pulses cost 6 J and three marks cost 9 J. Core 41 retained 285 J after transferring 300 J to binding 38. After five seconds and an executable restart the same binding held 270 J. Light used 25 J and the guide 5 J. The lens reserved 100 mL within 13,501 mL. A 4 J pour used one nutrient, left 13,401 mL in the header and grew the shoot from 10 to 12 cm³. With the guide off the lamp used 5 J in the next second. Reopening left 1 J after 44 seconds and zero the next second. Returned to Natural.
* Two-site process tests PASS. Fresh writers and readers checked the east walk, rejected wet or steep steps, remote station actions, injected marks, repeated watering, unchanged read-only journals and erasure after depletion. Upper header dropped from 1,073 to 973 mL. A separate level fixture checks stale identities, conflicting retries, clearance failure, dormant time, split ticks, interrupted saves, nutrient exhaustion and exactly 250 J lamp plus 50 J guide. With a 5,050 mL boundary fixture the installed Ingenuity mill refused a 5 L turn while 100 mL was reserved. Releasing it let the same turn commit once, leaving 50 mL.

## Reproduce

```sh
python3 Tools/Aether.py
python3 Tools/Aether.py --sanitize
python3 Tests/Aether/Candidate.py
python3 Tests/Aether/AfterrainReturn.py
python3 Tests/Aether/AfterrainReturn.py --sanitize
python3 Tests/Aether/FallReturn.py --sanitize
```

The pinned candidate uses its documented draft dependencies. The water contention assertion was added after the full builds started and rerun in fresh ordinary, ASan/UBSan and pinned candidate builds of Afterrain. Independent PackGraph, IndividualHistory, Cultivation and ReachFields passed. Unchanged ExplorerDrapeTest.cpp line 388 FAIL at settled.Square() below 4, measured components 1.95, −0.60, 0.32 cm.

## Native qualification outstanding

On an eligible isolated host run Unwritten.Aether.Afterrain as a model fixture. Then use [the shore controls](Riverbank.md) on a solo Windward Waymark with a built lantern, usable bench, valid local channel and learned Dew Stitch. Close the scope. Select Afterrain in the Grimoire, dismiss, equip and confirm on dry ground. Repeat twice. Verify the ink map, blocked terrain and walls, lamp connection and a single returning spark. Confirm opening at the lamp and pouring at the brass. Stow, save, restart twice, try obstruction and travel, check Back, reduced motion, 130% type and cleanup. Record actual clock intervals. The spark reuses the existing light and can be hidden by visibility or mode changes. The guide is optical and never guarantees safe footing.

Unreal compilation, controls, generated Willowbend placement, displayed visuals, native peers, performance, packaging and vendor mapping NOT RUN. Disabled handoff in [draft 203](https://github.com/Kgray44/The-Unwritten-Lands/pull/203). No Foundry submission.
