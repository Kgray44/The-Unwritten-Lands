# Millwright · building a working transmission

**Private Development Editor candidate.** This is the individual parts station in `codex/ingenuity`, separate from the [IGE02 mill and Windward walk](Mill.md). The branch contains source for these controls. IGE03 editor launch, physical input, process restart, co-op, ordinary release and human acceptance are **NOT RUN**. The IGE02 captures do not show this station.

## WHAT YOU WILL NOTICE IN THE GAME

After the matching private build is admitted, run `powershell.exe -NoProfile -ExecutionPolicy Bypass -File Tests/Ingenuity/Review.ps1 Create` from that checkout. This opens a new solo profile in the Entry map. Exit with **Alt+F4**. The shared lease can return 75 when another session has priority. There are no new bindings in Windward.

**Start with an empty plate for each independent transmission.** Press a part key to preview. Press **Enter** to fit it. In the routes below, “fit 3” means **3, Enter**. **Tab** cycles parts, **V** edits, **D** copies, **Delete** removes, **Backspace** cancels, **U/I** undo and redo structural edits. To clear a plate, brake with **Space**, cancel any draft and tap **Delete** once per part. A new private session restores the starting cursor.

| Control | Effect on the mechanical plate |
|---|---|
| Arrows, Page Up/Down | Translate by 10 cm in the board plane or 1 cm along depth. **F** changes to 0.1 cm steps. |
| X, Y, Z | Rotate the selected blank. **Shift** reverses. **T** changes the translation frame. |
| +/−, M, J | Adjust size or teeth, swap gear module, advance by half a tooth. |
| S, G, O, P | Independently enable mating assistance, grid, 15° rotation or plate alignment. **Tab** cycles available mates during placement. |
| W, left click | Toggle pointer tracking. Click to select a fitted part or confirm a held part. |
| Q/E, H | Orbit for depth and switch between controls and instrument detail. |
| R, Space | Turn or stop the hand crank, or apply the brake. |
| K, L | Retain and recall a single in-session mechanical and electrical assembly. Finish drafts first. |

### A, B and H · mesh by eye, drive and restore

1. Fit **1**. Preview **1**, press **+** twice and **Right** six times. With snap off the teeth interfere. Toggle **S** to try automatic alignment. Cancel, toggle **S** off and repeat the preview, pressing **J** once to get full engagement by hand.
2. Use **Q** to see the faces. Press **Page Up** four times. The face overlap falls from 8 to 4 cm. **Left, Enter** attempts an obstructed placement. **Right** twice clears the pinion. **Left, Enter** seats the 40-tooth gear at half width.
3. Fit **3**, then **2**. Look for multiple contacts on the shaft preview. Fit **5** for the output generator. **Tab** goes back to the 20-tooth gear. Fit **4** and try **R**. The drive needs support. Fit **3** and **2**, then press **R**. The smaller wheel drives the larger one backwards at half speed and lights the generator's built-in test light.
4. Press **K** under load. **Tab** twice, **V**, **Page Up** eight times, **Enter**, **R**. The crank turns with the generator idle. **L** restores the driven assembly and continues its rotation. The manual checkpoint lasts only for this session.
5. To compound the train, press **Space**, **Tab** twice, **1**, **Page Up** 15 times and **Enter**. Press **1**, **+** twice, **Right** six times, **Page Up** 15 times, **J**, **Enter**. Fit **3**, **2**, **5** and press **R**. The last shaft turns forwards at one quarter speed.

### C · route the transmission

Fit **3**, **2**, **4**, **8**. Press **8**, **+** twice, **Right** eight times and **Enter**. Fit **3**, **2**, **5**. Press **Tab** four times, **B**, **Tab**, **B**. Inspect the preview. Two presses of **N** add excess links. Cancel with **Backspace**, press **B**, **Tab** seven times and **B** to route the opposite way. **Enter**, **R** fits and drives the chain. Press **Space**, **N**, **R** to see the loss of output.

For an open belt use the same empty-plate route with **9** in place of **8**. Press **N** once at the belt preview to increase length by 2 mm, then **Enter**, **R**. **Shift+N** tightens a draft. A driven route can cover up to six compatible rims. The editor fits external tangent runs. Crossed belts, derailment and dynamic belt slip are outside this model.

### F · light a separate lamp

1. Start with the running belt above. Press **Space**, **N** to remove it and **U** to restore it with the generator selected. Press **period**, **Up** seven times, **Enter** for a switch. Press **comma**, **Right** eight times, **Enter** for the lamp.
2. **Tab** eight times selects the generator. Press **[**, **B**, **Tab**, **Enter**. This connects the first posts of generator and switch.
3. Press **]**, **B**, **Tab**, **[**, **Enter** to connect the switch to the lamp. Press **]**, **B**, **Tab**, **Enter** to return to the second generator post.
4. Press **Tab**, **R**. With the switch open, the drive spins in darkness. Press **/** to close it. Press **Tab** for the lamp measurements. Press **]**, **N**, **R**. Removing the return lead interrupts power even though the pulley turns.

### E · fit a pressure line

Press **0** for the separate Waterworks plate. The initial vessels hold 216 and 24 L. Each row starts at the last fitted position. Keep the default 10 cm increment and assistance off.

| Piece | Keys before Enter | Final Y, Z in cm |
|---|---|---|
| Upper vessel | 1 | −130, 160 |
| Straight | 3, Right ×6 | −70, 160 |
| Gate | 5, Right ×4 | −30, 160 |
| Elbow | 4, Right ×4 | 10, 160 |
| Downpipe | 3, Down ×6, R, + ×4 | 10, 100 |
| Elbow | 4, Down ×6, R ×2 | 10, 40 |
| Straight | 3, Right ×4 | 50, 40 |
| Lower vessel | 2, Right ×6 | 110, 40 |

Press **Tab** three times to select the gate. **+** opens one quarter at a time. Observe both sight glasses. **H** shows head loss and lift accounting. While water flows, **V**, **Up** four times moves the preview away from both collars. The old route runs until **Enter**. Refit with **V**, **Down** four times and **Enter**. **6** selects a check valve. **R** turns an inline fitting or flips a tank outlet. **S** enables optional alignment. Removing a tank stows its actual liquid on the floor. **0** returns to gears.

### D · winch and moving block

From gears, **A** opens the hoist. Fit **1**, **2**, **4**. Press **B** to fit the line and **R** to try a direct lift. The 16 kg cargo exceeds the 125 N drum limit. **B** removes the line at rest. Press **Right, Enter** to move the cargo 10 cm farther out. Fit **3** above the cargo, then **5** to fix the return. Press **B**, **R**. The winch now takes up twice the lift distance. **Space** locks the brake and **T** lowers. Continue paying out at the cradle to see the slack. **R** first takes up slack. **+/−** changes the load in 2 kg steps with the rope removed. **0** returns to gears. Each number selects one reusable fitting in this kit.

## Solver and evidence boundaries

- The mechanical solver uses a single hand drive, a rigid tree, reflected inertia, an empirical 12 N·m starting torque and 120 Hz midpoint work. Closed hard loops, ambiguous mounts and unsupported driven shafts refuse operation. Edits arrest motion. A switch change preserves rotor speed. Coasting after physical separation, flexible shafts and structural bending are unmodeled.
- A 20/40 external spur mesh tested at 60 cm spacing carries a modeled 1,048.53 N across 8 cm or 524.26 N across 4 cm with the same −0.5 speed ratio. Tooth and shaft ratings are gameplay approximations. An open test jack uses a built-in light. Attaching a wire disables that path. Placed leads use explicit posts, automatic forward clearance runs and insulated crossings. No free wire waypoints yet.
- The portable wired test used 6.243014581 m of conductor at 0.02 Ω/m, a 0.5 Ω armature, a 0.02 Ω switch and a 12 Ω lamp. At 7.946241 rad/s on the crank and 0.5 ratio, the generator supplies about 0.942625 A and the lamp receives 10.6625 W. The open path and tripped circuit deliver zero. These are steady DC fixture calculations.
- The hydraulic plate uses one primed 80 mm line, equal 0.30 m² tank areas, 30 Hz signed Confluence transfers and integer microlitres. Flow consumes potential as dissipation. Head pressure is the free-surface equivalent. No local pressure taps, line inventory, live intake, branched flow or hydraulic shaft drive in this plate. The portable eight-piece test on `b32a8bfe` reached 8.09409 and 13.14813 L/s at the sampled quarter and full gate settings. Total potential dissipated was 2,372.424768 J on drainage.
- The hand winch uses a 10 cm pitch radius, constant 30 cm/s rope speed, a 2 kg moving block, 94% per sheave, vertical falls and a self-locking brake. It charges work on ascent and dissipates it on descent. The loose line bows to match paid-out length. It omits elastic shock, layer growth, swinging and shared-world structural ratings.
- Each plate runs independently while hidden. Water and hoist are session-only. The mechanical/electrical plate stores up to 32 parts, four loops and 24 leads. Portable records for gears, chain/belt and wired lamp were 585, 606 and 779 bytes. The gear and loop tests included 480 continuation frames. The wired test compared 120 steps. These are isolated checks. A single individually assembled water-to-generator-to-lamp installation remains open. The earlier working Millworks chain uses larger modules.

## Core handoff

**PASS · offline at [57abd38d](https://github.com/Kgray44/The-Unwritten-Lands/commit/57abd38d24480e254b4e7c0c1c69793a2723d364).** Build the standalone sources below one at a time with C++20, the Engineering folder on the include path and the test-only `Tests/Ingenuity/Store` shim for the water test. The MSVC check used precise floating point, no optimization, warnings as errors and no Unreal process.

| Check | Observation |
|---|---|
| [TestTackle](../../../Tests/Ingenuity/TestTackle.cpp) | Mirrored hoists, insufficient pull, brake, slack, upper travel, 30/60/120 Hz and refusal while paying out passed. At 90 cm lift the two-fall route took 179.795982 J. |
| [TestReeving](../../../Tests/Ingenuity/TestReeving.cpp) | 16 kg through one fixed sheave needed 166.921702 N. Adding the 2 kg moving block lowered winch pull to 99.886657 N. Winding 120 cm produced 60 cm lift. Lowering dissipated all 119.863988 J. Extra payout increased visible line length from 457.075457 to 477.075457 cm. |
| [TestWaterPlate](../../../Tests/Ingenuity/TestWaterPlate.cpp) | The 240 L inventory survived a preview, isolation, stow and refit. An unrelated edit preserved both half steps. The old path settled before valve removal. A rejected clock stopped the flow reading. Absolute residual at depletion was below 5×10⁻¹² J. |

A separate local rehearsal using extracted C++ key handlers, simulated keys and the 60 Hz review clock passed 25 dry and five hydraulic checkpoints. It omitted engine input routing, camera, file I/O and rendering. The belt-fed lamp went from 0 to 10.704931 W and back to 0 on disconnection. Flow sampled 0, 8.19288, 13.83327, 0 and 13.53120 L/s across the five gate and seal states. Use the independent [review audit](../../../Tests/Ingenuity/ForgeAudit.py) only on real closed editor runs.

The scoped source descends from `9ac0ed64` and preserves the private Wayfinder UI adapter `99c4dd7d` outside the Engineering commits. The gear return begins at `cd4ea6f0`, leads at `23b0fc85`, pressure line at `b32a8bfe`, hoist at `fe14b44d`. Current candidate `57abd38d` includes the fractional water clock and overload brake fixes. H01 independently owns the single two-bay validation with `2591ff11` and Engineering `e341baad`. No shared save, mount, UI, environmental, asset or packaging changes.

Use separate admitted `Review.ps1 Build`, `Review.ps1 Forge -Motion`, then `Review.ps1 Restart -FromRun <original-private-name>` processes with Core's current lease script. Review exercises A, B, C, F, E and partial H at 60 Hz using simulated key input through the controller. D requires its own manual check. Preserve the original 585-byte record. Use `ForgeAudit.py` with the exact module and a separate `TestReadForge` reader. A version mismatch or corruption must leave the current machine intact. These checks have no ordinary world save authority.

Promotion requires Homestead support and clearance for the full sweep, Core device and save transactions, a Wayfinder action surface with per-player focus and native render/cook review. Exclude this private station from ordinary interaction until those contracts are qualified. To roll back omit the scoped IGE03 files and rebuild the previous revision. The independent IGE02 trial and existing player worlds require no migration.
