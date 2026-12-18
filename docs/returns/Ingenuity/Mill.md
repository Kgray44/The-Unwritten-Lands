# Millworks · a working mill on a finite water supply

**Private solo Development Editor trial on 9ac0ed64.** The ordinary Windward 101 release at `c7d3edb5` contains no mill. There are no new ordinary controls, water rights, saved worlds or packages. The earlier [IGE01 workshop](README.md) is the reference.

## WHAT YOU WILL NOTICE IN THE GAME

### The workshop

Use the private Development Editor checkout after the matching review passes. Run `powershell.exe -NoProfile -ExecutionPolicy Bypass -File Tests/Ingenuity/Review.ps1 Play`. The isolated Entry map has its own controls. Exit with **Alt+F4**. Code 75 means another session has priority.

1. **P** previews the next module. Try **Left / Right** to choose a mount or **R** to turn it 15°. Press **Enter** four times. Fit the tanks, runner, hoist and generator in order. **Q / E** orbit the bed. **I** hides the readings.
2. Press **K** with both tanks connected, then **Up** once. Water falls, but the 35 kg crate holds the wheel still. Use **G** to shift down. Press **L** to reset. Try **Up** four times in high gear. The pinion turns three times for each reverse turn of the big gear. The crate rises and stops at 1.5 m. Close the gate to prevent waste.
3. **L**, then **Tab**, then **Up** four times. Give the battery three seconds. **C** connects one light. Try **B**, **Delete**, then **1 3 4 5 6 2**. Watch the old light stay on while you wire a series pair. Press **Enter**. Both outer lights should be dim. Try a parallel pair with **B**, **Delete**, **1 3 4 2 1 5 6 2**, **Enter**. **Backspace** undoes a lead and **B** cancels the draft. Incomplete circuits cannot replace the running one.
4. Press **K** while both lights are bright. **C** selects a simulated short and trips the breaker. Try **B**, **Delete**, **Enter** to open the switch again. **L** restores the working installation, charge, water, position and wiring. **X** releases the load. The free shaft turns while the lamps drain the cell. Press **X** again to recouple. **F** arms the low-water stop. At 700 L the gate shuts and refuses to reopen until the level rises or the float is disabled.
5. Recall the working circuit with **L**. Press **A** once. The DC system is isolated and the alternator lights the outer pair. **A** again connects three lamps in wye and a third press reconnects them in delta. Watch the frequency fall as head declines. The panel shows RMS line voltage and current and per-lamp power.
6. Press **Down** four times, then **D**. The main wheel stops. Watch the sight glass move uphill on the left while the battery drives a separate motor. The pump slows or stops as supply fails. Try the same experiment with the gate still open. The glass can rise while the upper tank loses water.
7. **Space** sets the brake and closes the gate. **Tab** cycles through charge, single regulated lamp, simple return pump, belt-driven saw and winch. The saw moves against a modeled load without cutting scenery. **Backspace** packs the last module at rest. Reassembly retains its stored energy and water. K/L are in-session checkpoints only.

### Private Windward trial

The separate [Windward trial](Field.json) passed on the same module with the private Wayfinder adapter. Run `powershell.exe -NoProfile -ExecutionPolicy Bypass -File Tests/Ingenuity/Review.ps1 Walk` from that checkout. It uses a fresh disposable solo profile. There is no network or public-map action. Do not substitute a real profile.

At dry arrival, look around the explorer for the red handle. The stand needs six grounded feet, clear dry ground and an unobstructed approach. It tries alternate directions, then gives up if there is no safe site. Stay within 2.2 m of the handle with the camera stowed. Use **E → Inspect machine → Operate**. Try **Brake → Remove last module → Remove module → Fit next module**. Choose **Change circuit**, **Open gate one step** four times, then **Change circuit** twice more. Back out to watch. Return to **Inspect machine** and use **Readings** and **Refresh** to sample the changing measurements. A menu value is a snapshot.

With the gate shut, try **Wind clutch** and **Load clutch**. The reading depends on local weather. A weak breeze may only turn an unloaded rotor. **Brake** isolates wind. Reopen the gate, choose **Change load** to charge, then **Cycle alternator wiring**. After trying all three configurations, close the gate and choose **Drive pump with DC motor**. Use **Brake** before leaving. The stand is transient. A trip or exit retires it. Manual conductor editing and placement previews are confined to Entry.

## Authority and dependencies

- The specialist branch descends from `be02b64a` through the [H01 return](Joint.md) at `55e4aa7b` and includes Core `c7d3edb5`. Use only `Source/UnwrittenLands/Engineering`, `Tests/Ingenuity` and this return for review. Core owns shared integration and all publication of the game.
- Use the Wayfinder owner's **private** UI delta `c3d798a5..99c4dd7d5c49a5059a95f8aaeccb4bf38524a1c9` for the isolated field trial. No UI source is included in this delivery. The field subsystem stays disabled without the adapter. The trial requires a local controller, standalone editor game, private Saved directory, unique installation, current world, site, owner, reach, clear view and matching ticket for each operation. Player and camera collision retire with the stand.
- The independent H01 host still tests Engineering `e341baad` on two verified bays. This newer field demo creates no homes or occupied sockets and cannot save its payload. The host must retire or restore the entire installation atomically, including a fresh inspection incarnation. No shared Waymark or peer changes.
- Original procedural joinery uses the existing native `M_FieldFinish` read-only, plus installed engine primitives and materials. Vertex colors carry base reflectance and roughness. No imported imagery, audio or edits to the camera package. Verify cooked asset inclusion with Core before any promotion.
- The load-bearing bench has one fixed-step simulation, bounded to 16 steps per update with retained debt. Its actors sleep when quiet. Camera count and visibility never stop a flow. Command effects wake the rig immediately. Dematerializing the single authority on travel is limited to the disposable demonstration.
- Roll back by removing the opt-in flags and private UI overlay. The standalone Entry GameMode is never selected by the ordinary map. No ordinary save migration is required.

## What is modeled

The playable bench recirculates an isolated 900 L + 100 L inventory in two open tanks. A primed pressure line drives the runner. A stage estimate is labeled separately from the pump's pressure rise. An open-channel Manning fixture is tested separately. There is no withdrawal, terrain excavation, river diversion, pressure wave or live conduit.

Core's `Hydrology/PortV1.h` at `fed2d0dc` authorizes a different, paired finite-store boundary. [StoreDrive](../../../Source/UnwrittenLands/Engineering/StoreDrive.h) uses one serialized authority per installation. Positive microlitres debit A and credit B. Negative reverses the stores. It stages the signed actual receipt on copies, checks both observed deltas, both post-revisions, head, rate and work, then advances the load once. One commit publishes the two stores and machine. A zero-flow step can spend flywheel energy but earns no hydraulic work and consumes its sequence number. The host must retain exclusive ownership and issue a new incarnation on reload. No portable receipt can be submitted for credit. There is no uphill pump through this gravity-only interface.

The rigid train uses signed ratios and reflected inertia. Fixed torques, speed limits, gearing loss, bearing friction, a synchronizing brake and a ratchet bound transmitted work. Power is torque times actual angle over the step. The visible 8/24 gear mesh stays 3:1. A further 12/24 reduction is internal to low range. The solver rejects closed rigid cycles and duplicate shaft constraints. Disconnected islands do not acquire drive.

The DC model has a regulated 24 V bus, conductor resistance, 6 A protection, finite 1,200 J buffer and two lamps. Six posts accept only the supported harnesses. Resistance and terminal voltage determine each parallel or series lamp's power. The generator absorbs a controlled load with surplus sent to the brake or dump. The motor drive assumes ideal regulation after the line, quasisteady back EMF, current limit, torque balance, quadratic centrifugal head, a nonreturn valve and a pressure limit. Motor and pipe loss reduce restored potential.

The alternator uses four pole pairs and a 10:1 internal step-up. The steady sinusoidal model uses an ideal 1:2 transformer, winding loss, regulated excitation and a real input budget. Single phase uses two 18 Ω elements in parallel. The balanced wye and delta fixtures use three 18 Ω elements. The optional R–L solver measures reactive demand. No arbitrary polyphase network, switching transients, induction motor or magnetic history. Wind uses the shared environmental sample, estimated local exposure, ideal yaw, 1 m² area, constant coefficient 0.32, 2–25 m/s operating interval and a 180 W governor.

## Portable verification

MSVC C++20 optimized, precise floating point and warnings as errors. Run the named sources in [Tests/Ingenuity](../../../Tests/Ingenuity) with assertions enabled. The Store fixture adds the local `Tests/Ingenuity/Store` include directory for primitive type stand-ins and compiles the real Core header. These are isolated numerical results.

| Test | Observed result |
|---|---|
| Store/Store.cpp | 40.316738 L moved. 893.415804 J released, 453.361185 J available, 412.139098 J shaft, 147.753252 J lift. Total stayed 1,000,000,000 µL. Replays, wrong identity, late rollback and dry-flow reuse rejected. 300 mixed steps closed within 6.2 × 10⁻¹² J. |
| Transmission | Both ratios delivered 514.849125 J lift from 585.055824 J input. The low range halved the reflected load torque. |
| Switchboard and Controls | 64 lead sets tested. Five supported, 28 incomplete. A single lamp drew 38.91 W, series 9.86 W each and parallel 37.87 W each with adequate supply. Reader count 0/1/2 gave identical continuation. |
| Services | Float closed at 699.953986 L. Recall restored 438.115244 J. Single, wye and delta delivered 41.13, 19.94 and 53.96 W total at successive falling heads. Motor returned 2.597 L/s at 21.54 kPa. Peak discrepancy 1.36 × 10⁻¹¹ J or less. |
| PumpDrive | 11,088 operating points. At 2.3 m head, 100 W supplied 81.62 W at the shaft and 50.31 W of lifted water. The three-second gate trial released 1,316.95 J and restored just 139.63 J after generation, storage and pumping. |
| Alternator | At 8 rad/s, 50.93 Hz, 23.48 V RMS, 2.61 A, 61.25 W at unity power factor. Adding 35 mH reduced power factor to 0.626 and produced 30.71 var. |
| Continuity and Record | One simulated hour closed within 2.27 × 10⁻⁸ J. All 1,088 one-bit record corruptions failed. Separate Controls write/read processes resumed a 136-byte two-lamp save with half a step due through depletion. Legacy v2 records stay v2. New settings use v3, advanced loads v4. |
| MillSound | Original spatial synthesis, 32 kHz mono, 6,144-byte queue limit. PCM waveform checks only. Automated captures run without sound. |

**Paired-store restart.** Save the active AC device and its two host stores together. A fresh installation rejected the exact old sequence, then rejected a one-microlitre mismatch without moving either balance. The restored machine matched the uninterrupted bytes for 360 accepted steps, rejecting every repeat while switching from single phase to wye to delta. Additional lamp energy was 224.765270 J. The Store and Services tests also passed MSVC fast floating point.

**Scale diagnostic.** `Scale.cpp` compared full machine records and eighteen outputs every second for six seconds at 30, 60 and 120 Hz with and without instrument reads. Byte-exact continuation, maximum sampled residual 4.91 × 10⁻¹¹ J. Ryzen AI 7 350, one CPU thread, 60 Hz warmup for one second then 300 samples. Concurrent editor activity makes this a preliminary diagnostic. Variance dominates the difference between reader configurations. No rendering, audio, actors, network or FPS conclusion.

| Working + parked machines | Median / 95th percentile per update, µs | With instrument reads, µs |
|---|---:|---:|
| 0 + 256 | 0.4 / 0.5 | 6.5 / 9.6 |
| 1 + 1 | 0.3 / 0.3 | 0.4 / 0.4 |
| 32 + 32 | 16.2 / 24.3 | 26.0 / 28.1 |
| 256 + 256 | 157.5 / 213.9 | 121.7 / 205.1 |

## Private native evidence

Use the shared Core lease separately for `Review.ps1 Build`, `Review.ps1 Review -Shots -Motion` and `Review.ps1 Field`. The Entry script calls the private player's input handler. The field script chooses actual Wayfinder menu rows using the existing unattended dispatch. Neither verifies physical keyboard or controller input. Count captured frames as visual evidence only. The instrument offscreen comparison uses one then two local readers of the same authority. It does not test multiplayer.

The automated Entry review writes only one synthetic 136-byte device record to the new private Saved directory. It reads back these bytes twice before issuing L. The ordinary player's K/L remain session-only. Compile `Readback.cpp` separately and run `Evidence.py <review-profile> <full-source-sha> <full-adapter-sha> <editor-module> --reader <trusted-local-Readback-executable>`. The evidence reader checks file identity and CRC, invokes the reader on that specific checkpoint, checks its hash again and compares nine independently replayed checkpoints to the logged precision. It publishes no profile path, private record, raw log or image. The no-argument C++ self-test cannot satisfy this comparison.

PASS [9ac0ed64](https://github.com/Kgray44/The-Unwritten-Lands/commit/9ac0ed647ab03adefdcbb172878edbb124ae17b8) in Unreal 5.9 Win64 Development Editor with the private UI overlay. [Entry record](Entry.json) includes 26 ordered checks, 24 stills indexed by hash, 1,093 motion samples and nine independent continuation checks. The 35 kg crate passed 50.58 cm at 8.4935 rad/s. Parallel lamps each received 37.867 W. The low-water switch closed at 699.954 L. Wye and delta delivered 19.943 and 53.963 W at different speeds. The battery then powered a 2.597 L/s uphill return against 21.54 kPa with the wheel stopped.

The separate native Confluence test transferred 40.316738 L, retained exactly 1,000,000,000 microlitres and accounted for 893.416 J as 147.753 J of lift plus 745.663 J of losses. Binding, replay rejection, mismatch, atomic failure and zero-work checks passed. This test has no live world intake.

PASS private Windward. The menu removed and refitted the generator, rejected stale inspection and released the temporary stand. At the two-lamp capture the upper tank held 815.008 L, the shaft turned at 68.178 rpm, the DC source delivered 115.323 W and the cell held 128.465 J. With the gate closed and load detached, the wind rotor reached 23.994 rpm at 5.158 m/s while the upper tank stayed at 745.558 L. The battery later ran the pump at 2.717 L/s with the main shaft at rest. Ten original stills are identified in the field record.

The lamp spill washes out upper timber in daylight. The initial menu selection is removal, protected by confirmation. At 720p the pressure text is cramped. Keep those observations with the tested adapter. Both runs were automated, offscreen and silent. Physical input, audible output, co-op, ordinary release and owner acceptance remain untested.

## Continuing development

Keep this branch separate from ordinary play until Core verifies the combined owner path, site admission, placement support, cook references, persistence and authority. The next playable step is free placement of the individual gears, shafts, bearings and flexible transmissions. The H01 mounting and common save path remain separate host work.
