# Ingenuity · finite water workshop

**Scope.** IN01–04 and parts of IN05–08. This is an isolated apparatus. The ordinary 096 Windward launcher at `c01c0ded` has no machine. Keep Core's world, package, input and save paths untouched.

## WHAT YOU WILL NOTICE IN THE GAME

In the separate workshop, try to lift a 35 kg crate using water from the high tank. With the gate one quarter open the shaft stalls under load even as water runs out. Shift down or open the gate further. Close the gate and the flywheel coasts. The ratchet holds the crate. At the top the wheel cannot lift it further, but an open valve still wastes water.

1. With the isolated Development Editor module built, use `Tests/Ingenuity/Review.ps1 Play` from the project root under normal player and resource admission. This launches the engine Entry map with the workshop GameMode. No Windward map changes, account, custom editor or asset import.
2. Choose a bench position with **Left / Right**. Press **Enter** four times to mount the tanks, connect the turbine, fit the winch and add the electrical module. The gold marker indicates the next connection. Press **K** to retain this state for the session.
3. Press **Up** once to see the stall. **G** selects the 6:1 low range. Press **Up** once more to see useful travel. **L** restores your checkpoint. Press **Up** four times for full flow in 3:1. Watch water leave the upper tank, the two gears rotate in opposite directions and the crate rise 1.5 m.
4. Press **Tab** to charge for six seconds. Press **Down** four times, then **Tab** again to power the lamp with the gate closed. After two seconds press **Tab** to pump water uphill. After one second press **Tab** for the belt-driven saw. Watch the linkage stop as the battery empties. Press **Tab** again to return to the winch. Changing service or ratio brakes the shaft and accounts for its remaining kinetic energy.
5. **Space** closes the gate, brakes and isolates the load. **Backspace** removes the last module when safe. Stored water, energy and load height stay with packed modules. Reassembly cannot refill the rig. **I** toggles the instrument. K/L never write a Waymark.

Only the private Entry controller uses these bindings. The scene uses runtime instances of installed UE basic shapes and a native adjustable timber colour. The stream indicates flow. The saw meters work against resistance without deforming a workpiece. Entry does not test construction collision.

For a second experiment, restore the fresh assembly, press **Tab** twice for Lamp and then **Up** four times. Leave the gate open. As head falls, water still passes through the stationary wheel. Only the battery keeps the lamp on. Check the high tank when the lamp goes out.

## Evidence

Base `1d2b61d8`, updated to 096 and `b2001252` with Core's approved `1a1c92bc` water headers. Local branch `codex/ingenuity`. Owned files are [Engineering](../../../Source/UnwrittenLands/Engineering), [tests](../../../Tests/Ingenuity) and this return. No assets imported. Keep the return commits separate from the Core dependency when cherry-picking.

**PASS · portable C++20** on `dd5ded12`, MSVC x64 /O2 /fp:precise /W4 /WX, local evidence `Bench-20261218-124935.log`. Each .cpp in Tests/Ingenuity builds as a separate console test with assertions enabled. Views.cpp also requires the optional Living Lens provider on the include path.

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
| Cost | 60,000 isolated fixed steps each, 56.42 ns/step lifting, 286.16 ns/step pumping. | One run with other work on the host. Excludes UE scheduling, geometry, UI and rendering. No FPS claim. |

**PASS · one fill to exhaustion** on `ef0f09fd`. MSVC logged 5,401 samples in 90 s of simulated time. Full gate and Lamp from rest at 60 Hz. Shaft stall at 34.267 s with 310.753 L and 1,095.102 J remaining. The battery ran out at 58.567 s with 19.770 L left. Drain stopped at 60.633 s. The run supplied 2,337.768 J to the lamp and dissipated 10,018.611 J. Peak absolute residuals were 3.643e−10 J and 4.441e−16 m³. Timing resolution is one step (16.67 ms). Lamp watts average the preceding step, including the final partial delivery. The interactive chart uses this separate measurement, independent of the editor route.

**PASS · two processes** on `bdc336d9`. A stand-alone writer recorded 136 bytes halfway between fixed steps with the saw running. A new reader finished the stroke, braked, removed every part, advanced 600 s packed, reassembled and pumped for 1 s. The ending record matched uninterrupted execution byte for byte at 746.758 L upper, 0.431 m lift, 242.557 J stored and 68.568 J saw work. Reusing the same output directory failed without changing the prior record. This exercises a private binary fixture only.

To repeat both tests, compile `Exhaustion.cpp` and `Restart.cpp` as above into Local. From cmd.exe use a new test directory and output names.

```bat
Local\Exhaustion.exe --csv > Local\Exhaustion.csv
python -B Tests\Ingenuity\Trace.py Local\Exhaustion.csv Local\Drain.html
Local\Restart.exe write Local\NewCycle
Local\Restart.exe read Local\NewCycle
```

**PASS · Living Lens** using `Views.cpp` with the Optimization Campaign's `Source/UnwrittenLands` directory from `cab88464` on the compiler include path. The Expansion provider kept authority and continuity for 420 active steps with the apparatus outside zero, one or two view frusta. Ending payloads matched byte for byte, including 0.38389 m lift, 80.0000 J of lamp service and 188.2895 J stored. Idle independent, connected, invalid identity and a turn back toward the rig are separate assertions. This is detached C++ replay, without real network connections or a renderer.

**PASS · separate Core header rehearsal** using local MSVC with minimal type stand-ins. The real PortV1 commit code retained 1,000,000,000 µL across two stores. It raised the load 0.43048 m with residual 2e−12 J. The driver checked reversed direction, stale revisions, replay including zero transfer, full receiver and ordered diversions. The private workshop uses its own closed two-store boundary for the powered return. Core's open pair has no pump or river transaction.

## Model and limits

- The one-metre-square tanks start with 900 and 100 L, floors 1.5 and 0 m. One signed transfer debits and credits both stores. The internal primed line area is 0.01 m². Pipe, gate and turbine resistance coefficients are 1, 2/opening² and 8. The separated runner head and volume-weighted stage change bound work at 70% efficiency. Static equivalent pressure means ρgΔh, never a local pressure tap. The checked return has a 15 L/s cap and 44 bisections at most. The optional overflow rating and gated channel are fixture calculations only. They do not build a live dam, aqueduct or flood simulation.
- The drive is a one-way clutch. The shaft integrates a 3 kg·m² flywheel plus reflected load inertia. An empirical torque envelope and 9 rad/s governor bound the response. The motor spends only delivered electrical work. The winch uses an 8:24 gear pair, optional 2:1 reduction, 0.1 m radius and 88% efficiency. The saw solves travel under 85 N resistance, 2 N·m drag and a 90% efficient open belt, with at most 36 iterations.
- The simplified DC source is regulated to 24 V, with a 0.2 Ω two-way conductor, 6 A limit, 150 W generator and 1,200 J buffer. Metered volts and amps are at the active load. There are no AC, chemistry, transient or temperature predictions.
- An attached wind clutch can read a valid Confluence sample. The local speed estimate multiplies the shared wind magnitude by 0.8 + 0.2 × normalized gust. The governed ideal yaw model uses 1 m² swept area, power coefficient 0.32, 2–25 m/s operating interval and a 180 W cap. Entry has no island and admits no wind. For long hitches the driver uses the last submitted wind across catch-up steps. Variable weather history needs qualification before persistence.
- A 60 Hz authority advances up to 16 steps per tick and retains unpaid time. Inert machines disable tick. Clients are excluded in this first solo fixture. Simulation never consults the camera. The presentation can be hidden independently.
- Design references for the approximations are the [USACE hydraulic reference, chapter 2](https://www.hec.usace.army.mil/software/hec-ras/documentation/HEC-RAS_6.0_Reference_Manual.pdf#page=76), the [DOE wind power relation](https://www.energy.gov/sites/prod/files/2015/05/f22/Enabling%20Wind%20Power%20Nationwide_18MAY2015_FINAL.pdf#page=19) and [Confluence C7](../../33-CONFLUENCE.md). Fixture ratings are design choices, not engineering equipment specifications.

## Core handoff

Keep the workshop opt-in. Homestead must validate two adjacent aligned 360 cm bays, owner, clearance, collision and approach before spawning the apparatus. `BindClearedBays` checks the host serial, mount zero on each support, alignment and current references. The single veto delegate protects both GUIDs while assembled. Core owns the lifetime of the empty mount and must retire it on travel or support removal. The session record is a device payload only. No new shared bindings or save field is installed.

Wayfinder and Explorer can consume `InspectFor` with named quantities, socket numbers, units and model provenance. `Request` rechecks the owner, 2.2 m reach, sight line, world, digest, device, support identities and revision. Emit one row only for a valid inspected bench. A supported mount and shared command route are pending Core review. The shared camera and equipment remain unchanged.

The two internal reviews ran on `2cea53af` and `1177fd19` using the same Entry input route. Fidelity (hydraulics agent) identified camera framing, gear clearance, crank support and flow indication. Optimization (power agent) identified fixed-clock capture timing, idle display validity and support loss handling. Source fixes are included. The reviews were read-only, without a second Unreal session.

To roll back, omit the scoped commits and rebuild. The existing default mode, world assets, older saves, package worker and launcher require no restoration. No user-managed package request or duplicate publisher.
