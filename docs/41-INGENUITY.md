# 41 · Project Ingenuity

> **Wayfinder** · Use [Ink & Earth](82-WAYFINDER-III-INK-AND-EARTH.md) for presentation and interaction. [Guide 53](53-WAYFINDER-II.md) requires a dedicated in-world assembly interface, actual visual pieces, candidate/axis/port highlights, free placement and optional snap, routing and inspect, live valid quantities with units, optional real schematic/diagnostics. No universal settings list for physical assembly; retain Ingenuity solver and host/shared authority, integrate Wayfinder and Homestead via approved adapters.

Owner authorization, 18 December 2026. Active assignment under [The First Expedition](35-FIRST-EXPEDITION.md). See [the delivery log](STATUS.md) for actual availability.

## Major addendum · Instrumentation and Control · 22 December 2026

[Instrumentation and Control](Ingenuity/Instrumentation/README.md) is a dedicated Ingenuity subproject with its own IC01–08 sequence. It expands the engineering graph from transferring power to measuring conditions, making decisions and demonstrating the consequences. Preserve the original IN01–09 sequence and the water-to-light route below. Start a useful measurement path as soon as a source is available.

**The first build** pairs an exposed anemometer with a sheltered one and routes a reading to an indoor needle. Unplug one lead in still air. An observer should identify a healthy calm reading, trace the fault, reconnect it and see the next gust move the needle. The larger target is a working observatory that can warn a sailor, protect a windmill and explain why an upstream gauge rose before local rain.

| Parent work | Extension and proof |
| --- | --- |
| IN01 · typed graph | [Instrument definitions](Ingenuity/Instrumentation/Instruments.md) add sensing points, quantities, frames, calibration, sample intervals, uncertainty and health. Preserve signed values and unresolved sources. |
| IN02–04 · hydraulic and mechanical | Install pressure taps, floats, torque pickups, counters and mechanical recorders on actual equipment. Demonstrate a counterweighted gate, measure work and show the reset cost. |
| IN05–06 · wind and electricity | [Signals and control](Ingenuity/Instrumentation/Signals-and-Control.md) cover analog, pulse and digital ports, a 4–20 mA wind loop, power loss and a measured mill shutdown with actuator feedback. |
| IN07 · physical assembly | Build, open and modify an assembled station using ordinary parts. Preserve independent cable routes, compatible branches, inspection, optional snap, undo and real support. |
| IN08 · persistence and authority | [Observatory trials](Ingenuity/Instrumentation/Observatory.md) include lost links, retained charts, a pending trip across reload, permission changes and off-camera continuity. |
| IN09 · networks and controls | Reuse one measurement and controller model for weather, machinery, navigation, buildings and agriculture. Keep a direct-read path for players who never wire a circuit. |

[Weatherglass](Weatherglass/README.md) owns physical atmospheric inputs and probabilistic estimates. Ingenuity owns the instrument's error, link, signal and control behavior. Journey owns the explorer's recorded observation. Core admits shared state. Any displayed value must trace to a source, a labeled calculation or an explicit missing state. A live signal can request mechanical work only through an installed actuator with a supply.

## First playable route

Give the player an accessible original workshop with a finite elevated reservoir → operated gate → moving wheel/turbine → shafts/gears → useful load → generator/switch/lamp, adding battery and pump as qualified. Show actual loss of drive as the source exhausts; if live water is unavailable, explicitly isolate the finite fixture. Enable individual component placement, snap OFF, physical compatibility highlight and real interaction at the earliest verified slice. Guide 45 extends this route.

## Shared rope deliverables · 19 December 2026

Ingenuity owns the reusable mechanics for [Project Tether](62-TETHER.md). Begin [component-derived refitting](63-TETHER-ROPE.md#first-refit) and expose existing span and mesh behavior independently of Forge. Support stock and rebuilt tools through the same computation. Provide a matched-load bench route to demonstrate the tradeoff now. Next extend the drive and rigging to free 3D endpoints, braking, payout, reaction and work through [guide 63](63-TETHER-ROPE.md). Keep existing workshop and hoist checks. Deliver a narrow dependency to Core and Tether at each step. See the [Ingenuity addendum](68-TETHER-ADDENDA.md#project-ingenuity).

## Audio Engineering · dedicated subproject · 22 December 2026

[Audio Engineering](Ingenuity/Audio/README.md) extends the device graph with pickups, microphones, signal processing, amplifiers, synthesis, recorders and speaker systems. Its nine phases start at [the listening bench](Ingenuity/Audio/Bench.md). Keep measurement and control, audio-rate signals and physical work distinct. [Cadence](Cadence/README.md) owns performance and scores. A mechanical instrument sounds from actual drive and contact. Share existing ports, placement, solver and save authority. The original IN01–09 remain the parent sequence.

## Integration

[Supply networks](120-SUPPLY-NETWORKS.md) give future machines domestic and industrial uses. A complete working assembly and a hand-built one follow the same work and load rules. Coordinate counted material, installed parts and occupied lines through [Quartermaster](121-QUARTERMASTER-INTEGRATION.md).

Own `Source/UnwrittenLands/Engineering/`, corresponding isolated tests and original assets. Request a shared hook through Core. Use the `ingenuity` role on the existing Unreal lease.

Use stable device and socket IDs, typed hydraulic, shaft and electrical connections, explicit SI units and common head datum. The host steps in a stable order. Homestead owns structural attachment and removal. Confluence owns accepted hydraulic exchange. A local flow estimate cannot supply unlimited energy. Reuse one contextual instrument display through Wayfinder.

[Causeway](Causeway/Integration.md) proposes service routes for physical machines. Ingenuity retains the line, device, port and power calculations. Use the [ore incline](Causeway/Ironway.md#the-ore-incline) to balance mechanical work, recovered electricity and braking when the receiver fills. Use [Lifelines](Causeway/Lifelines.md) to compare remote meter readings under load.

## Evidence and follow-through

Reverse the head, stall the shaft, fill the receiver, invalidate a port revision and repeat the same step. Account for source, delivery, storage, mechanical work and losses. Compare one and two observers with the machinery off screen. Keep open and pressurized interfaces separate.

Progress through gearing, power generation, loads and storage. Pumps need external work and a coupled boundary. Connect channels, pipes, reservoirs, diversions and aqueducts only after validating shared mass and energy accounting.

Return the exact revision, dependencies and activation, ordinary gameplay evidence, measured cost and rollback under [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md). Core publishes the combined build.

## Detailed design and milestone requirements

Owner-authorized, 2026-12-18. [35](35-FIRST-EXPEDITION.md) · [architecture](07-ARCHITECTURE.md) · [Confluence](33-CONFLUENCE.md) · [Homestead](40-HOMESTEAD.md) · [43](43-EXPANSION-INTEGRATION.md). This is game simulation design, not real-world equipment design, safety certification or a claim of current conserved implementation. Start meaningful fixtures and live-safe slices now, preserve optional engineering as an enjoyable creative activity.

### Design and component graph

Build independently selectable/placeable/persistent physical components, optional snap/free transforms, geometry-based contact/constraint evaluation and typed ports for identified validated connections (not mandatory snap attachment): open fluid/hydraulic, pressure fluid where validated, rotation, linear mechanical, electrical (initial bounded DC or power-domain representation), optional thermal energy and control/instrumentation. Each component has stable type/version, physical parameters and unit conventions, native representation, connection type/direction/limits, device state, boundary conditions, conservation/energy accounting and validity/fallback. Placed device stable ID, world/recipe, transform, owner/permissions, port and link IDs, persistent states/last authoritative time. Graph topology changes are validated transactions, not frame events; nearby geometric interactions can be valid, imperfect, interfering or incompatible, and explicit seals/mounts/terminals remain required where physical; incompatible ports reject, remove/disconnect releases safely and accounts for stored state. Avoid multiple network solvers for same connected domain. Core owns authoritative world edits and shared save/authority; Homestead mounts/support; Ingenuity device state and relevant network equations.

Use SI units internally for solver quantities, explicit coordinate conversions only at boundary. A component visual rotates/moves/glows according to actual solved state, not an animation masquerading as energy. Keep approximation type, valid ranges, errors/residuals, timestep and state variables explicit. Physical energy equation/control signal, not arbitrary game resource stats. Native Data Assets and editability, no engine fork.

### Hydraulic systems

Coordinate Confluence C2/C3/C7 and live query contracts. Build toward water channels, aqueducts, canals, gates, sluices, weirs, dams, reservoirs, pipes, pumps, valves, flow diversion, storage and turbines. Separate open-channel stage and pressure/head port semantics, do not infer pressure or discharge from local surface velocity. Confluence owns actual water body/reach/junction identifiers, authoritative stored volume/momentum/surface/bed, signed boundary transfer and water edits; Ingenuity device provides stable ports, opening/control and rating or bounded demand; one admitted transfer recorded with opposite signs at donor and receiver, no duplicate subtraction. Inter-domain ports require explicit coupling; unavailable live support means isolated tank/port fixture and visibly labeled preview only, not fake functioning in-world dam.

Use signed Q (m³/s), head H (m), density (kg/m³), gravity (m/s²), depth, pressure (Pa where supported), local velocity, storage V (m³), applied loss, available net head and energy budgets. For a control volume, ΔV = Δt(ΣQin−ΣQout+Qsource); bound dry donor, full receiver and rates/iterations to prevent negative volume. Available hydraulic power magnitude ≤ rho*g*abs(Q)*available net H; delivered shaft ≤ available power*efficiency (0–1). Pump requires supplied work; account bypass, losses, direction/reversal and dissipated/stored energy; zero flow/head no phantom power. For pressure domains P = Δp Q with consistent sign and units. Gate/free/submerged regime and stage/pressure coupling require validated rating solver and stability before live promotion. Use current C7 fixture as precursor, not proof of full watershed. Geometry/bed changes require Core versioned edits and collision/affected saves. Test dry/sealed, full receiver, low head, reverse, oversubscribed ports, loss, timestep/convergence, mass residual, saved history and no-camera state.

### Mechanical systems

Original functional waterwheels/turbines, shafts, bearings, gears/gearboxes, pulleys, belts, cranks/linkages, flywheels, linear motion/load, machines and workshop elements. Rotating ports sign convention shaft direction, torque (N·m), angular velocity (rad/s; RPM display conversion), inertia (kg·m²), power W and limits. P=τ ω; angular momentum update J dω/dt=Στ at a bounded timestep, where defined. Gear ratio relations by declared direction/sign; ideal magnitude power conservation, efficiency reduces delivered power; blocked shaft/no speed does not deliver endless energy. Linkages convert rotary/linear work (P=F v). Friction and damping dissipate, flywheel stores ½Jω², optional thermal ledger or labeled dissipated energy. Validate free/loaded spin, load changes, stalled/zero-frequency, reversed input, ideal ratio, efficiency/loss and restart. Animation from state; no per-frame RPC or unlimited energy.

Begin minimum chain controlled physical water supply or wind/motor fixture → wheel/turbine → shaft/gears → actual mechanical load/observable work (e.g., turning grinder or lifting a bounded load), with calibrated input and output. If no conserved live water exists, fixture explicitly isolated and do not pretend actual river drives it. Dry mechanical work can proceed independently. Then connect verified live Confluence transfer and render actual machinery where appropriate.

### Electrical, control and optional thermal

Design for generators, conductors, switches, loads, batteries, motors, lighting, instrumentation and controls. Start one simple bounded DC network or explicit lumped power balance: volts, amps, watts, ohms where actual circuit model, battery energy (J or Wh converted) and limits. P=VI; model direction, losses, storage, capacity, switching, efficiency, open/short/fault handling in simulated safe bounded fixtures, no phantom unloaded source consumption/production. A pure power-balance network cannot claim independent true voltage/current or circuit transients; mark unavailable. Simple validated DC circuits may use resistive network equations under defined source assumptions; advanced AC, power factor, frequency, synchronous/induction machines and machine characteristics, conversion, controls and more advanced topology follow independently proven models, not forced into first chain. Couple generator power out ≤ admitted mechanical power × efficiency and motor mechanical out ≤ admitted electrical power × efficiency; pumps require input. Optional thermal: bounded storage/heat/cooling/loss accounting and actual units; no fake temperature without model. Optional control signals distinct from transported energy, bounded sampling, stable safe state on invalid input. Design for switches, sensors, speed/flow controls and small automations.

### Renewable power and construction

Build toward water mills, hydro turbines, windmills/turbines, mechanical transmissions and storage, electrical generation, pumps and powered machinery. Consume actual local wind from Core: distinguish sampled wind and derived rotor-incident velocity, bounded aerodynamic power/drag, losses and stability; no decorative animation as power. Coordinate Homestead stable foundations, mounts and connectors, device placement/snap/rotate/inspect/remove, compatible connection previews and permission. Wayfinder presents control settings, network view and actual instrument readings. Inspector values: voltage/current (only when modeled), speed/torque/power, flow/head/pressure, energy, efficiency and error/validity; distinguish units, mean vs instantaneous, sign, estimate/unsupported. Explorer can measure real environmental values, no duplicate field-device system.

### Scheduling, persistence and authority

Server/standalone owns graph state on deterministic or authoritative fixed steps. Topology partitions by connectivity; multi-rate/event-driven update, analytic equilibrium/quiet advance only with validated residual and retained forcing history, aggregate slow nodes while active links maintain flow/power balance. Bound iterations, memory, work per tick, adaptive timestep/stability and substeps; if unable to advance accurately, retain time/debt or explicit safe conservative state rather than fabricating power. Store durable energies, rotor states, volume (owned by Confluence), controls, link identity, last time and relevant event/RNG history; atomic reload, rejoin and network correction. Living Lens must not disable hydraulic/energy chains when unseen; presentation can reduce detail/ticks, authoritative physics cannot disappear because the camera turns. Test continuous vs dormant equivalence, activation transfers and disconnected/unsupplied network behavior, multi-player same results despite quality. Preserve owner play and resource budget.

### Milestones

Proposed Engineering source/content and unique tests; review shared paths with Core, no direct competing Confluence writes.

| Slice | Proof and gate |
|---|---|
| IN01 | Typed graph, unit tests, finite states, port compatibility and energy/transfer ledger |
| IN02 | Controlled waterwheel/turbine → shaft → gear/load; physically observable work and measured cost |
| IN03 | Hydraulic store/gate/pipe/pump fixtures, loss/reversal, no live claims until Confluence permits |
| IN04 | Dry mechanical assemblies: torque/speed, gears/belts/crank/flywheel and actual animation |
| IN05 | Windmill and mechanical power, environmental wind input where approved |
| IN06 | Generator, electrical connection/load/light/motor/switch/battery, bounded DC or power-domain proof |
| IN07 | Actual player placement/connection/configuration and live-safe water-power adapter |
| IN08 | Persistent machines, shared permissions, connection visualization, reload and dormant/active checks |
| IN09 | Larger networks, controls, AC/advanced machines and thermal domains as validated |

Preserve completed IN01–IN04 foundations; verify current evidence and advance player placement plus independent electrical/physical transmission increments immediately where worthwhile, no waiting for full watersheds and no mandate to ship unsafe gameplay. Use actual logs/plots plus gameplay video of supported action, engineering values and useful output, source/timestep/tolerances, conservation and performance, save and pair modes. Explain resulting player behavior and limitations. Core publishes coherent integrated slices.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Guide 45 is mandatory design detail for every component, physically validated free placement, partial engagement, multi-candidate feedback, flexible transmission, ordinary workshop, wind/DC/AC/controls, useful devices, performance, persistence and tests. Preserve current proven foundation; publish exact existing return then advance only substantive independent increments. Do not delay player interaction until IN09 or claim live river use. Reconcile actual branch and Core readiness.

## A machine that makes another handle

[Artisan manufacturing](129-ARTISAN-MANUFACTURING.md) supplies a pattern, held stock, work requirement and output destination. Ingenuity supplies the drive, load, feedback and actual work performed. Demonstrate a stopped cutter, full rack and resumable partly worked blank. A hand tool or prepared station keeps a single useful part accessible.

## 22 December 2026 · Design · The installed machine and its drawing

[Equilibrium](Equilibrium/README.md) checks the signed transfers already required by this graph across domains, including heat recovery and storage. Use [the benchbook](Equilibrium/Benchbook.md) to compare an explicit fixture with an actual loaded drive. [Daedalus](Daedalus/README.md) captures permitted geometry, types, topology and settings from a consistent revision. A running shaft, charged store or occupied seat cannot be copied into an inventory by saving a drawing. Keep the physical workshop usable while a new revision is tested in isolation.

## Air as a workshop input

Raise an anemometer above a roof, then move the rotor. Separate measured wind, motion of the cups, incident flux, shaft output and load demand. Moving a display alone cannot recover lost shaft power.

[Living Air · world responses](Weatherglass/Living-Air/Consumers.md)

## Artifice at the mill

[Project Aether · design](Aether/Artifice.md) — Connect a real collector, capacitor, regulator, lamp and staff cradle on the existing assembly graph. Trace a loose contact and compare the ten-second 600 J split. Keep controllers, sensor validity, mechanical engagement and ordinary generation available when the field is absent.
