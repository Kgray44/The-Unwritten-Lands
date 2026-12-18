# Ingenuity · finite water workshop

See **[Millwright · IGE03](Forge.md)** for the separate player-built parts station and its qualification status.

See **[Millworks · IGE02](Mill.md)** for the expanded workshop, Wayfinder trial, playtest routes, quantitative checks and current qualification. The IGE01 captures and instructions below describe the earlier reference revision.

**PASS · private Unreal workshop at `29853bbe`.** IN01–04 and parts of IN05–08. Windward 097 at `fe1420c7` has no workshop. The published game, maps, player controls and saves are unchanged.

## WHAT YOU WILL NOTICE IN THE GAME

In the separate workshop, try to lift a 35 kg crate using water from the high tank. With the gate one quarter open the shaft stalls under load even as water runs out. Shift down or open the gate further. Close the gate and the flywheel coasts. The ratchet holds the crate. At the top the wheel cannot lift it further, but an open valve still wastes water.

1. In the built Ingenuity checkout run `powershell.exe -NoProfile -ExecutionPolicy Bypass -File Tests/Ingenuity/Review.ps1 Play`. This requests the shared Unreal lease for the engine Entry map with the workshop GameMode. A busy session defers with code 75. Use **Alt+F4** to leave. The interactive window is for manual review. The verified run used scripted inputs offscreen.
2. Choose a bench position with **Left / Right**. Press **Enter** four times to mount the tanks, connect the turbine, fit the winch and add the electrical module. The gold marker indicates the next connection. Press **K** to retain this state for the session.
3. Press **Up** once to see the stall. **G** selects the 6:1 low range. Press **Up** once more to see useful travel. **L** restores your checkpoint. Press **Up** four times for full flow in 3:1. Watch water leave the upper tank, the two gears rotate in opposite directions and the crate rise 1.5 m.
4. Press **Tab** to charge for six seconds. Press **Down** four times, then **Tab** again to power the lamp with the gate closed. After two seconds press **Tab** to pump water uphill. After one second press **Tab** for the belt-driven saw. Watch the linkage stop as the battery empties. Press **Tab** again to return to the winch. Changing service or ratio brakes the shaft and accounts for its remaining kinetic energy.
5. **Space** closes the gate, brakes and isolates the load. **Backspace** removes the last module when safe. Stored water, energy and load height stay with packed modules. Reassembly cannot refill the rig. **I** toggles the instrument. K/L never write a Waymark.

Only the private Entry controller uses these bindings. The scene uses runtime instances of installed UE basic shapes and a native adjustable timber colour. The stream indicates flow. The saw meters work against resistance without deforming a workpiece. Entry does not test construction collision.

For a second experiment, restore the fresh assembly, press **Tab** twice for Lamp and then **Up** four times. Leave the gate open. As head falls, water still passes through the stationary wheel. Only the battery keeps the lamp on. Check the high tank when the lamp goes out.

## Evidence

**PASS · Unreal 5.9.0 CL 61469031, Win64 Development Editor.** The local branch `codex/ingenuity` incorporates main `83e8d66c` including Core's `fed2d0dc` reservoir fix. The subsequent main change `d74e1a9f` updated documentation only. The tested source is `29853bbe881a38a8a65109e3200008a50aa7c77d`. The only additions to main are [Engineering](../../../Source/UnwrittenLands/Engineering), [tests](../../../Tests/Ingenuity) and this return. No assets imported.

On 18 December 2026 the separate shared admissions `IGE01-Build-20261218-133151` and `IGE01-Review-20261218-133333` both closed with code 0 and no contention. The module SHA-256 is `8286630042628bc7b6515c3803646c4e194de419dd4d960ec47156f3fdd10983`. The build warned about the Fab plugin's ToolsetRegistry dependency. Runtime warnings included missing profiler libraries and editor widget registrations. No fatal errors, assertions or ensures in the reviewed log.

**The recorded route** uses `UnrealEditor -game`, a private user directory, `/Engine/Maps/Entry?game=/Script/UnwrittenLands.IngenuityMode` and simulated key presses through the workshop controller. Simulation ran at fixed 60 Hz, with no sound. The [21 workshop log lines](Entry-29853bbe.txt) are extracted from the private log. To replay the automated checks, run `Tests/Ingenuity/Review.ps1 Review -Shots -Motion` under the same admission. The script requires the full log to pass [Audit.py](../../../Tests/Ingenuity/Audit.py). It confirms all 15 checkpoints, two hidden runs and the separate store transaction.

| Time in local film | Input and measured effect |
|---|---|
| 0–2 s | First bed on the left. Fit the runner, winch and electrical module. The controller rejects premature flow and later rejects removal under load. |
| 2–8.2 s | Full gate, 3:1. The 35 kg crate passes 0.5058 m at frame 275 and reaches 1.500 m. At frame 510 the wheel is stopped, lift energy is 514.8 J, and 19.15 L/s is still flowing. The open gate continues to drain after the lift. |
| 8.2–11.3 s | Select Charge. The ratchet holds the load. At frame 695, the cell holds 240.9814 J. |
| 11.3–14.2 s | Shut the gate. The lamp supplies 40 W, then the pump returns water at −3.1321 L/s at frame 805. At frame 861 the saw has done 38.5821 J and the cell holds 7.4406 J. |
| 14.2–17.23 s | Brake, remove the last module and recall the fresh session checkpoint. This deliberate reset explains the tank refill. A quarter-open gate gives 10.45 L/s and zero rpm. Shift to 6:1 and open to half. Frame 1045 records 0.0625 m lift. |

The private film `Local/Ingenuity-29853bbe.mp4` is 517 consecutive captures at every second simulation frame, numbered 020–1052, encoded at 1280 × 720, 30 fps. All frames decoded. SHA-256 `46fdde75eab17ebf250fea6bcdfd5f182cf1c15f860a3ff08153693b83aad630`. Capture cadence does not measure game performance. The tail tank is shadowed and repeated teeth can alias in motion. Read the tank values and use the red paddle to track direction. These are schematic workshop visuals.

After the film the same hidden actor ran twice from the same checkpoint for 120 frames each. One and two local instrument readers yielded identical device bytes and 165.874784 J stored. **NOT RUN** with network peers, a human player, a shared Waymark, a mounted island machine, live wind or a packaged workshop. No shared progression is enabled.

**PASS · separate native Confluence exchange.** One authority issued signed requests against two finite, vented stores. Total volume stayed at 1,000,000,000 µL. A transfer of 40.316738 L released 893.415804 J. The runner made 453.361185 J available, the shaft took 412.139098 J and the 0.43048 m lift retained 147.753252 J. Losses including final braking were 745.662552 J. The residual was 2e−12 J. Every step checks signed volume, head energy and torque times rotation. The test also rejects replay, stale and exhausted revisions, verifies zero-flow and reversed-head cases and divides the last 3 L between two distinct sinks (2 L and 1 L). The filmed apparatus uses its own closed pair for powered return. No island water is removed.

**PASS · portable C++20** rerun on `29853bbe`, MSVC x64 /O2 /fp:precise /W4 /WX, local evidence `Bench-20261218-132610.log`. Each .cpp in Tests/Ingenuity builds as a separate console test with assertions enabled. Views.cpp also requires the optional Living Lens provider on the include path.

| Test | Measured result | Interpretation |
|---|---|---|
| Hydraulics | 5,697.225095 J at 30, 60 and 120 Hz on the same drain schedule | Maximum recoverable work before shaft limits. Sealed, reverse, dry, full, zero head, bypass and competing demands checked. |
| Channel | 9.119884 L/s in the reference flume. At 5 s, donor volume differs by 0.038 L between 30 and 120 Hz. | Explicit quasi-steady request. Gate and Manning losses account for 0.100 m initial driving head. No stored reach water. |
| Machine | Full opening at first 60 Hz step gives 20.24935 L/s, 2.299663 m gross head, 1.672482 m net head, 232.483 W available, 53.471 N·m drive and 5.817 W accepted during startup. | The stationary wheel cannot immediately accept all available energy. |
| Lift | 514.8491 J of work in 5.8333 s at 3:1 with 115.0962 L transferred. At 6:1 the same lift takes 10.4000 s and 200.9661 L. | At 1 s the 30, 60 and 120 Hz heights were 161.398, 161.079 and 160.916 mm. The 0.482 mm spread estimates step sensitivity only. |
| Power | From a fresh fill, charging for 6 s stores 582.4818 J. Lamp at 23.6619 V and 1.6905 A consumes 80 J in 2 s. Pump returns 2.94826 L in 1 s at a 115.2628 J battery debit. | Tested against a closed gate. A simultaneous recirculating run depletes the source. DC in isolation over 600 s drifted 7.94e−9 J. A declared short trips open before delivery. |
| Reciprocator | Starting separately with 582.4818 J, 15 reversals, 2.40009 m slider travel and 204.0080 J cutting work before depletion. | The 30 cm connecting rod retains its length. No motion from a frame clock. |
| Conservation | Peak absolute coupled residuals 5.593e−11 J and 2.22e−15 m³. | Accounts for both stores, accelerated mass and flywheel, lift, battery, lamp, cutting work, heat, spill and braking. |
| Continuity | 3,600 simulated seconds, 3,634 accepted and 2,105 rejected commands, peak 2.264e−8 J and 4.33e−12 kg. | One reader at 120 Hz, two at 30 Hz and no viewer with one-second submissions matched after normalizing less than 1 ps of clock rounding. Prescribed wind held for each second. No network peers. |
| Record | 136 bytes, all 1,088 single-bit corruptions rejected, exact next 600 steps after round trip. | Version 2 adds the dry crank angle to the unpublished first prototype. Tests reject wrong world, structure, lengths, version, CRC and nonfinite or inconsistent quantities. Host must supply validated identity, recipe, supports, owner, transform and clock separately. |
| Cost | 60,000 isolated fixed steps each, 88.46 ns/step lifting, 431.99 ns/step pumping on the final run. | Concurrent host activity varied. Earlier run at `f3d872b7` measured 83.50 and 318.55 ns/step. Excludes UE scheduling, geometry, UI and rendering. |

**PASS · one fill to exhaustion** on `ef0f09fd`. MSVC logged 5,401 samples in 90 s of simulated time. Full gate and Lamp from rest at 60 Hz. Shaft stall at 34.267 s with 310.753 L and 1,095.102 J remaining. The battery ran out at 58.567 s with 19.770 L left. Drain stopped at 60.633 s. The run supplied 2,337.768 J to the lamp and dissipated 10,018.611 J. Peak absolute residuals were 3.643e−10 J and 4.441e−16 m³. Timing resolution is one step (16.67 ms). Lamp watts average the preceding step, including the final partial delivery. The interactive chart uses this separate measurement, independent of the editor route.

**PASS · two processes** on `bdc336d9`. A stand-alone writer recorded 136 bytes halfway between fixed steps with the saw running. A new reader finished the stroke, braked, removed every part, advanced 600 s packed, reassembled and pumped for 1 s. The ending record matched uninterrupted execution byte for byte at 746.758 L upper, 0.431 m lift, 242.557 J stored and 68.568 J saw work. Reusing the same output directory failed without changing the prior record. This exercises a private binary fixture only.

To repeat both tests, compile `Exhaustion.cpp` and `Restart.cpp` as above into Local. From cmd.exe use a new test directory and output names.

```bat
Local\Exhaustion.exe --csv > Local\Exhaustion.csv
python -B Tests\Ingenuity\Trace.py Local\Exhaustion.csv Local\Drain.html
Local\Restart.exe write Local\NewCycle
Local\Restart.exe read Local\NewCycle
```

**PASS · Living Lens** using `Views.cpp` with the Optimization Campaign's `Source/UnwrittenLands` directory from `96623651` on the compiler include path. The Expansion provider kept authority and continuity for 420 active steps with zero, one or two views of a scene containing the offscreen apparatus. Ending payloads matched byte for byte, including 0.38389 m lift, 80.0000 J of lamp service and 188.2895 J stored. Idle independent, connected, invalid identity and a turn back toward the rig are separate assertions. This is detached C++ replay, without real network connections or a renderer.

## Model and limits

- The one-metre-square tanks start with 900 and 100 L, floors 1.5 and 0 m. One signed transfer debits and credits both stores. The internal primed line area is 0.01 m². Pipe, gate and turbine resistance coefficients are 1, 2/opening² and 8. The separated runner head and volume-weighted stage change bound work at 70% efficiency. Static equivalent pressure means ρgΔh, never a local pressure tap. The checked return has a 15 L/s cap and 44 bisections at most. The optional overflow rating and gated channel are fixture calculations only. They do not build a live dam, aqueduct or flood simulation.
- The drive is a one-way clutch. The shaft integrates a 3 kg·m² flywheel plus reflected load inertia. An empirical torque envelope and 9 rad/s governor bound the response. The motor spends only delivered electrical work. The winch uses an 8:24 gear pair, optional 2:1 reduction, 0.1 m radius and 88% efficiency. The saw solves travel under 85 N resistance, 2 N·m drag and a 90% efficient open belt, with at most 36 iterations.
- The simplified DC source is regulated to 24 V, with a 0.2 Ω two-way conductor, 6 A limit, 150 W generator and 1,200 J buffer. Metered volts and amps are at the active load. There are no AC, chemistry, transient or temperature predictions.
- An attached wind clutch can read a valid Confluence sample. The local speed estimate multiplies the shared wind magnitude by 0.8 + 0.2 × normalized gust. The governed ideal yaw model uses 1 m² swept area, power coefficient 0.32, 2–25 m/s operating interval and a 180 W cap. Entry has no island and admits no wind. For long hitches the driver uses the last submitted wind across catch-up steps. Variable weather history needs qualification before persistence.
- A 60 Hz authority advances up to 16 steps per tick and retains unpaid time. Inert machines disable tick. Clients are excluded in this first solo fixture. Simulation never consults the camera. The presentation can be hidden independently.
- Design references for the approximations are the [USACE hydraulic reference, chapter 2](https://www.hec.usace.army.mil/software/hec-ras/documentation/HEC-RAS_6.0_Reference_Manual.pdf#page=76), the [DOE wind power relation](https://www.energy.gov/sites/prod/files/2015/05/f22/Enabling%20Wind%20Power%20Nationwide_18MAY2015_FINAL.pdf#page=19) and [Confluence C7](../../33-CONFLUENCE.md). Fixture ratings are design choices, not engineering equipment specifications.

## Core handoff

The [isolated two-bay trial](Joint.md) describes the later optional adapter and its evidence separately from the tested Entry binary.

Keep the workshop opt-in. The next joint test must instantiate `BindClearedBays` against Homestead `4c7a2a8b` or compatible. It requires `ClearMount` on two adjacent aligned 360 cm bays, the host serial, mount zero on each support and current references. Reserve 125 × 235 cm half extents and 300 cm height. Hold both GUIDs even when packed. On retirement the host must preserve device state, unbind the veto and remove the empty actor in one operation. Support loss brakes and isolates the drive, accounting for any unverified clock interval at rest. Template guards have a local mock check only. Entry checks mount geometry without spawning any Homestead structure. No new shared bindings or save field is installed.

Wayfinder and Explorer can consume `InspectFor` with named quantities, socket numbers, units and model provenance. `Request` rechecks the owner, 2.2 m reach, sight line, world, digest, device, support identities and revision. Emit one row only for a valid inspected bench. A supported mount and shared command route are pending Core review. The shared camera and equipment remain unchanged.

Fidelity and Optimization reviewed the same Entry route on `2cea53af`, `1177fd19` and `f3d872b7` before native review. Feedback led to revised camera framing, gear and pipe clearance, crank support, flow indication, motion capture timing, idle meter validity and support loss handling. Both reviews were source-only. The native result above includes the fixes.

To roll back, omit the scoped commits and rebuild. The existing default mode, world assets, older saves, package worker and launcher require no restoration. No user-managed package request or duplicate publisher.
