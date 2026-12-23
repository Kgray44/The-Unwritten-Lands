# Ingenuity · Instrumentation and Control

**Ingenuity subproject · Design · IC01–08 · 22 December 2026**  
[Parent project](../../41-INGENUITY.md) · [Physical assembly](../../45-PHYSICAL-ENGINEERING.md) · [Weatherglass](../../Weatherglass/README.md) · [Tracker](../../PROJECTS.md)

Start with a cup anemometer and a moving needle. Move the cups behind a wall and watch the needle fall. Carry the meter into the workshop, leave the sensor outside and route a cable through the wall. A second player can now read the wind from indoors. Tomorrow the same signal can feather a working windmill.

**Build one family of instruments for the entire game.** Weather is the first customer. A gearbox, winch, pump, sailboat and greenhouse use the same mounting, measurement, signal, logging and control rules.

| Need | Guide |
| --- | --- |
| Select a sensor, place it well and understand its errors | [Instruments and measurements](Instruments.md) |
| Wire a loop, process a reading or protect a machine | [Signals and control](Signals-and-Control.md) |
| Build a network, fit out a boat and prove the system | [The workshop observatory](Observatory.md) |

## How it feels to build

- **Ready to use.** Pick up a handheld meter or place a complete weather station. Compatible parts connect with one action. The display selects its scale, explains the units and reports the first useful measurement. Ordinary play requires no electrical calculations.
- **Custom assembly.** Open the station to see individual parts, use optional snapping or free placement, rotate the vane, reposition the shield, branch a compatible cable, replace a gauge, route a pipe or drive a switch. Preserve identity and configuration during a move.
- **Detailed engineering.** Inspect supply, burden, range, transfer curve, calibration, sample schedule, latency, filters, control and actuator feedback. Save a reusable assembly with explicit dependencies. A prefab expands to the same parts a player could install by hand.

The physical view stays primary. Show connection candidates at terminals, an inline reading beside the selected part and a short reason for a failed connection. Trace a signal backward to the sensing point or forward to every consumer. A schematic is a second view of those installed IDs. Use keyboard, controller, first and third person with consistent cancel, undo and inspection. Never require a full-screen wiring table to find a dead battery.

## Boundaries

| Owner | Responsibility |
| --- | --- |
| Physical domain | Provides versioned, time-stamped truth at the actual sensing point and accepts validated physical work. A pressure tap reads its pipe, a strain gauge its member and a rain collector its opening. |
| Instrumentation and Control | Owns sensing geometry, conversion and uncertainty, compatible ports, signal transport, indicator response, recorders, telemetry devices, controller state and diagnostics. |
| Ingenuity parent | Owns installed parts, topology, mechanical engagement, fluid and electrical networks, drive energy, load limits, supports and physical actuation. |
| Weatherglass | Consumes authorized weather observations for forecasts. A station cannot write a gust, a pressure front or a flood into existence. |
| Journey, Wayfinder and field equipment | Handle grip, interaction, field notes, private history and accessible presentation. A portable meter and a mounted meter share the same channel definitions. |
| Core | Owns the clock, authority, identity, persistence, migration, replication and admissions under [Guide 43](../../43-EXPANSION-INTEGRATION.md). |

## Build on what exists

Inspect [electrical probes](../../../Source/UnwrittenLands/Engineering/Probes.h) first. They already distinguish a reading from disconnected, floating, invalid and overrange states and follow installed identities. Map those statuses without reducing a fault to zero. Reuse [field device requests](../../../Source/UnwrittenLands/Engineering/FieldDevices.h) for displayed offers and input arbitration. [Machine records](../../../Source/UnwrittenLands/Engineering/MachineRecord.h) describe portable jig records. They are a starting point for identity checks, not proof of a saved observatory.

IC expands IN01, IN05–09 and physical tests A–H. Retain the existing nine parent milestones, ordinary waterwheel route, shared rope and workshop work. A weather dependency can defer a specific channel while the same instrument is proven on a live shaft or an explicitly labeled bench source.

## Subproject phases

| Phase | What to deliver | Acceptance |
| --- | --- | --- |
| IC01 | Shared quantities, units, sample health and a visible meter | Connect an existing voltage probe and a wind channel through the same readout model. A real zero differs from a missing signal. |
| IC02 | Portable and installed sensing, mounting and calibration | Compare co-located meters, move one behind a wall, then move it back. Show exposure and lag. |
| IC03 | Mechanical instruments, linkages and passive controls | A real float, line and lever release a counterweighted gate. Demonstrate the energy source and reset. |
| IC04 | Analog, pulse and digital signals with physical loads | Drive a meter over a current loop. Insert load, lose supply, restore operation and count rain tips once. |
| IC05 | Processing, recorders and controllers | Filter jitter, warn, latch and recover a mill with dwell times and position feedback. |
| IC06 | Distributed stations, power, telemetry and receivers | Compare local and remote traces, disconnect a repeater and recover buffered history without replaying commands. |
| IC07 | Reusable machinery and mobile installations | Read a shaft, circuit, water boundary and moving mast. Swap compatible instruments without rewriting the display. |
| IC08 | Durable networks, co-op and scale | Reload a pending trip, restore routes, revoke access and prove comparable dormant behavior with bounded costs. |

## The first useful return

Build one complete measurement path before a catalogue of decorative panels. Give the player a wind meter at an exposed site, route its indication indoors and place a second sensor in shelter. Show signal age, units and why they differ. Unplug one lead while the air is calm. The player must be able to tell which wire to repair without developer tools. Record the actual controls and walk, plus paired source, sensor and display traces.

## One field for several instruments

Compare the rooftop vane, a hand meter at the door and the pilot overhead. Separate sample location and transport delay. A failed cable leaves the air intact. Verify that a late reconnect cannot replay a mill trip.

[Living Air · world responses](../../Weatherglass/Living-Air/Consumers.md)
