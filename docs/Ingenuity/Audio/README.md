# Ingenuity · Audio Engineering

**Dedicated subproject · Owner direction · 22 December 2026 · Design · AE01–AE09**  
[Ingenuity](../../41-INGENUITY.md) · [Construction](../../45-PHYSICAL-ENGINEERING.md) · [Cadence](../../Cadence/README.md) · [Systems](Systems.md) · [The listening bench](Bench.md)

Build an amplifier, design a loudspeaker and hear what changes when the cabinet moves into a corner. Trace a silent stage from the guitar pickup to the last loose terminal. Make a workshop intercom, a home listening room, a battery radio or an outdoor concert. These devices should remain useful even in a world where nobody ever opens a songbook.

## What belongs here

| Owner | Owns | Exchanges |
| --- | --- | --- |
| Audio Engineering within Ingenuity | Audio connections, signal processing, transduction, powered stages, physical recorders, speaker behavior, monitoring and bench diagnostics | Accepted devices and controls in, bounded sound sources and diagnostic data out |
| Parent Ingenuity | Actual placements, graph edits, shafts, circuits, admitted energy, failures and heat where supported | One device ID, topology revision, timestamped load and power agreement |
| [Instrumentation and Control proposal](https://github.com/Kgray44/The-Unwritten-Lands/pull/110) | Sensors, calibration, control logic, telemetry, recorders of measurements and actuator interfaces | A measurement or cue can drive a control. A low-rate meter cannot substitute for an audio stream. |
| [Cadence](../../Cadence/README.md) | Notes, repertoire, instrument technique, ensemble clock, arrangements, compositions and performer permissions | Excitation, dry voices, authorized events and performance state |
| Resonance and environment | Propagation from each admitted emitter to each listener, obstruction, reflections and room response | Position, directivity, spectrum, level reference, room and listener |
| Soundtrack and mix | Original score, compatible layers, ducking and player controls | Musical transitions, independent player safety mix and accessible cues |
| Keystone, Artisan, Quartermaster and Homestead | Material profiles, manufacture, inventory and mounted support | Actual stocked parts, item identity, occupancy and return receipts |

Honor [Resonance’s single-source rule](https://github.com/Kgray44/The-Unwritten-Lands/blob/65d60b58ecfd30391afdba59e04269dd8f2c7138/docs/Resonance/README.md) and [Equilibrium’s common accounting](https://github.com/Kgray44/The-Unwritten-Lands/blob/43b08f3f5650536df2b76c6c9ea085119a41fb27/docs/Equilibrium/README.md). Assign one source ID to each physical occurrence. Do not leave a stock sample playing under its replacement. Split energy losses once across supported destinations.

Reuse the shared control ports and physical devices whenever one exists. A meter, a valve and a microphone each have one identity across the projects. The [Artisan harp prototype](https://github.com/Kgray44/The-Unwritten-Lands/pull/103) belongs at the excitation boundary. This subproject covers the rest of the path when a pickup, recorder or loudspeaker is attached.

## The first afternoon in the workshop

Choose **Build a small practice amp**. A cutaway shows the source, preamp, volume, power stage and cabinet with the expected leads. Fit the suggested parts or place them individually. Play one chord. A lamp shows available power, a small meter shows input and the cone responds only to a driven output. Unplug the input. Hear the acoustic guitar itself if present and watch the meter fall. Reconnect. Remove supply and hear the amplifier fade according to modeled reserve. Restore it and compare two cabinets at equal listening level.

Do the same operation in free placement. Snap is optional. Show all compatible nearby ports, actual cable reach, polarity, loading, return path, invalid direction and the next fix before committing. Multiple receivers are permitted when the connection and load allow. Flexible leads have slack, end strain and useful routing. On authorized deletion, preview and detach the affected leads together, return recoverable parts once and update the graph atomically. A hidden lead must never prevent ordinary removal or leave a ghost sound.

## Independent depth

**Settings → Gameplay → Depth by category → Audio Engineering** is separate from Music. Easy setup offers proven assemblies and one-action compatible wiring. Guided exposes gain, patch points, A/B comparison and fault hints. Manual offers component configuration, filter design, calibrated measurements, supply constraints and diagnostic traces. All operate the same installed devices. An engineer can play automatic music and a concert pianist can choose a preset amplifier.

Hide unavailable measurements. Preserve unit choices, accessibility, gain limits and current physical state across depth changes. Reset a view without dismantling the installation. World Rules can bound shared machinery, public performance, recording and simulation complexity. A personal mute, limiter or silent visual meter is always local. Experimental laws use an explicitly labeled model revision and invalidate stale predictions.

## Program and proof

| Phase | Scope | First convincing demonstration |
| --- | --- | --- |
| AE01 | Port profiles, permissions and reference sources | Patch a calibrated test source to a meter. Reject reversed, incompatible and stale links cleanly. |
| AE02 | Pickups, microphones, preamps and monitoring | Compare dry and monitored guitar. Find input overload and a muted channel. |
| AE03 | Powered amp and first cabinet | Complete the first afternoon with audible load response and measured energy limits. |
| AE04 | Processing, mix and synthesis | Repatch a filter, envelope, delay and return. Save and restore the same audible patch. |
| AE05 | Drivers, crossovers and enclosures | Compare two matched-level boxes, a reversed driver and a crossover change against a response trace. |
| AE06 | Recording and communications | Record a permitted phrase, play it on a physical device and route an intercom without a privacy leak. |
| AE07 | Mechanical and electrical automation | Drive an actual key, interrupt its supply and recover it. Show signal, work and heat separately. |
| AE08 | Distributed installation | Set up a hall or harbor PA. Check synchronization, owner edits, distant listeners and power loss. |
| AE09 | Endurance and acceptance | Pass [bench and field trials](Bench.md) through restart, bad assets, network loss and overload. |

The first audible cabinet can proceed with an original reference phrase before MIDI, organ hydraulics or final material data are available. A calibrated test source is useful evidence for the bench. It cannot establish that a finished guitar or the physical room is already working.
