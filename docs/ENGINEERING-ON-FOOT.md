# Engineering in Windward

These are default keyboard controls for **solo Windward** on Windows 172. The ground rig and laid runs last for this visit. The Workshop board and the ground rig are separate installations.

## What changes in the next engineering build

These changes are in the Unreal test build after 172. The original controls below describe 172. Cable joints are a later addition.

- **8** or **F10 → Workshop → Ground rig** starts the same placement preview. Turn toward any visible, supported patch of dry ground and press **E**. You can set a stand across a clearing. Walk over to use it. A blocked view, steep slope or incompatible belt can still prevent placement.
- Take a roll in Cable design and press **V** to see it in hand. Lay a turn across grass with two clicks after the first point. Check the remaining metres as you add slack. Plain ground turns round off. Fixed clips hold the line in place.
- Finish with **U**, then press **/**. With your hands free, aim at the laid jacket within **3.5 m**. The highlight and panel identify the section. Use the arrows to read individual cores. To remove it, stop the drive and press **Delete** while aiming. Check metres and clips, then press **Enter** or **Backspace**. Looking at a different section cancels the quote.
- **Shift+8** is still the way to split a line. Aim between the ends. For a short wire directly between field posts, equip the cutter and get within **1.85 m**. Crouching before equipping helps. A running rig permits inspection only. The action follows the aim point even when the character's hand falls short.

## Start on the ground

1. Close the board and press **8** on the number row. Use **Left / Right** to select a crank, generator, switch or lamp.
2. Aim at clear, dry, fairly level ground close to your feet. Press **E** when the footing preview is valid. Press **8** again for the next stand. Keep a generator near its crank and align the pulleys for the belt.
3. To make a short connection, aim at the first post, press **E**, then aim at the second and press **E**. **/** cancels an unfinished connection.

## Lay a longer line

Open **F10 → Workshop → Cable design** while stopped. Choose **1** for one wire or **2** for the whole cable. In the field, use **left click** or **E** at the start and each new point. Each roll has **24 m**. Tap an existing span to add a point. Hold for a quarter second, then drag away from the straight line to pay out or toward it to tighten. Release to set it.

**U** finishes laying. At each end, pick the end, choose the conductor with the arrows and use **E** on a post. Repeat for the matching conductor at the other end. **/** leaves terminal mode. Pressing **/** before finishing cancels the draft.

## Join two runs or add a branch

This is for solo Windward field wiring in the combined build after 175. Stop the drive first. You can join runs before placing a machine.

1. Lay two wires or cables with their ends near each other. After each run press **U** to finish and **/** to put it down.
2. Stand within **3.5 m** of both exposed ends. Aim at a coloured tip and press **E**. Use the arrows to pick the source core.
3. Aim at the desired tip on the second cable. Check both core numbers in **Join** and press **E**. Keep the path between them clear.
4. To share that connection, keep the first core selected and aim at a free tip on a third cable. Press **E** when **Branch** appears. You can also start with a free tip and aim at a joined one.
5. Repeat for each conductor, including the return path. Press **/** to leave. A joint connects just the selected conductors.

To disconnect, select the leg with **E**, look just off the ends while staying close, then press **U**. A three-way joint keeps its other two legs connected. For a branch in the middle of a line, split it with **Shift+8**, stow the cutters with **/**, rejoin the two fresh ends and add the third. The wiring lasts for this visit.

## Inspect, split or remove

Stow the roll with **/**. Try first person with **V** and crouch with **C** before equipping the cutter. Hold **Shift** and press **8**. Aim at the middle of the installed line, away from the posts and end caps. On 172 the cutter needs to be within **1.85 m from the character's eyes** to edit a laid run. Tall grass can make the target hard to find.

- Read the length and use **Left / Right** to inspect conductors. Stop the rig before making changes.
- **Left click** or **E** splits at the aimed point. To remove just the middle, cut at both ends of the unwanted length.
- Aim at the section to remove. Press **Delete**, check the quoted length and clips, and press **Enter** to remove the whole section or **Backspace** to keep it. Keep aiming at the same piece. **/** stows the cutter.

Direct post jumpers on the ground rig are outside the 172 cutter controls. A Workshop board wire is edited on the board.

## Raise and lower the guided load

The winch and guided load belong on the **Workshop board**. Start on an empty board with **Starter** and enable **Winch guide**. Follow the highlighted positions. **W** enters Wire, **Esc** leaves the tool, and **C** starts the crank or applies the brake.

1. Starter supplies the crank and generator. Check that the belt links their shafts. Add an open charge switch and a battery. Connect generator + to charge +, charge − to battery +, and battery − to generator −. Close the charge switch, crank for about 75 seconds and check that battery joules rise. Open the charge switch, brake and wait for the shafts to stop.
2. Fit the motor on a separate shaft at Y 195, Z 142 cm. Mesh a 20-tooth motor gear with a 40-tooth output gear at Y 135, Z 142 cm. Mount the 5 cm drum on the output shaft at depth −15 cm.
3. Hang the guided load below the **left rim**, at the same depth, Y 130, Z 35 cm. Fit the top limit at Y 130, Z 85 cm. Add the open up-feed switch, then the second limit 22 cm right of the load at Y 152, Z 35 cm. Fit the other three open switches as prompted.
4. Wire each row below. Click both posts for each lead and select **Confirm**. The letters name physical handles on the board. Leave the charging circuit open.

| Circuit | Feed through the roller | Return |
| --- | --- | --- |
| Up | Battery + → U +, U − → top 0, top 1 → motor + | Motor − → V −, V + → battery − |
| Down | Battery + → D +, D − → bed 0 (right), bed 1 (left) → motor − | Motor + → R −, R + → battery − |

Leave Wire mode. **Close V then U** to lift. When the roller trips, **open U then V**. Wait for the load to stop. **Close R then D** to lower. At the bed, **open D then R**. Wait before raising again. Inspect the load for height and tension. If the motor stalls, isolate both pairs and check the charge, gear mesh and load alignment.
