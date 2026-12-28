# Equilibrium · Where every watt goes

**Owner direction · 22 December 2026 · Design · 0% · Runtime checks NOT RUN**

[Worked examples and fault tests](Benchbook.md) · [Science and development showcase brief](Showcase.md) · [Stories](../Stories.md) · [Ingenuity](../41-INGENUITY.md) · [Physical engineering](../45-PHYSICAL-ENGINEERING.md)

A workshop lamp dims when the saw bites. The player follows a power trace upstream, hears a rough bearing, aligns the shaft and sees usable output recover. If the explanation ends in a guessed multiplier, we have more engineering to do.

Equilibrium specifies quantities, exchanges, accounting and evidence across the entire game. A domain solver decides what physically happens. The common record makes it possible to check that the resulting transfers agree, including during offline advancement, repairs, streaming and cooperative edits. This is a game model. Limits, authored substitutions and test fixtures must remain visible.

## What owns what

| Owner | Supplies | Equilibrium verifies |
|---|---|---|
| Keystone and Artisan | Material or lot revision, dimensions, composition, process yields, byproducts and waste | Consistent units, dry mass, water, additives, recovered and exported material |
| Confluence and weather | Water stores, ports, pressure and elevation datums, incident flow, wind and forcing history | Multiple devices cannot withdraw the same volume or claim the same incident power twice |
| Ingenuity and Tether | Component graph, shaft dynamics, contact, rope tension, circuits and device limits | Signed port work, stored energy, impulses, conversion losses and clipped requests |
| Ember and Resonance | Thermal storage, heat flow and supported acoustic effects | A loss routed to heat or sound has one destination per share. Playback volume never changes the balance |
| Driftwood, Kestrel and transport | Body motion, loads, air or water exchanges, passengers, control surfaces | Mass, inertia, forces and work change once when loading, boarding or detaching |
| Core and Continuum | World authority, identities, time, topology versions, checkpoint and recovery | Atomic boundaries, ordered transfers, no duplicated advancement and explicit sources for rule overrides |
| Daedalus and Quill | Test cases, overlays, design revisions and comparison tools | Read-only inspection, repeatable conditions and an explicit line between forecast and measured outcome |

Use [Guide 43](../43-EXPANSION-INTEGRATION.md) for integration. Extend existing typed ports and ledgers in place. A material definition, device graph, store and world clock each have one writer. A diagnostic is a reader.

## The accounting boundary

At [the mill](../Architect/Services.md#gutter-to-greenhouse) compare roof input, cistern change, pump draw and overflow on one interval. Check structural reactions against [the beam fixture](../Architect/Structures.md#a-reproducible-beam-check) separately. Keep [Atelier experiments](../Atelier/Experiments.md) outside ordinary balances.

Pick a system, interval, coordinate frame, reference origin, elevation datum and model revision before evaluating a claim. For each conserved quantity, record opening store, crossing inputs, crossing outputs and closing store. With nonnegative directed boundary totals the signed residual is

$$
r_X = X_0 + \sum X_{in} - \sum X_{out} - X_1.
$$

For vectors retain signed components in the declared frame. Internal transfers cancel in the enclosing report. Energy changes form. Include chemical, electrical, elastic, gravitational, kinetic and thermal stores where represented. When a domain models only a shaft, bearing heat leaves that boundary. When the bearing and room are included, the same heat may remain inside. Never book it again as unexplained waste.

| Quantity | Base accounting | Important boundary |
|---|---|---|
| Mass | kg by material or constituent. Track water separately from dry stock | Vapor, exhaust, chips, slag, loose spoil, cutoffs and recovered material belong somewhere |
| Energy | J, with W integrated over simulated seconds | Pumps can lift water. Gravity can return energy. Neither grants a second copy of the same head |
| Linear momentum | kg·m/s with external impulse in N·s and moving mass flux | A fixed support exchanges impulse with the world even when its point of contact does no work |
| Angular momentum | kg·m²/s about a specified fixed origin, torque impulse plus transported momentum | A gearbox housing bears reaction torque. Input and output torque need not match |
| Charge | C with signed current integrated over seconds | Track nodes, capacitive accumulation where supported and closed return paths. Battery capacity and stored energy have different units |
| Fluid continuity | Mass flow by constituent. For constant density, volume in m³ and flow in m³/s are sufficient | Compressible storage requires density state. A surface-height query grants no extraction right |

Derived units and display settings stay outside the solver. Convert cm to m, RPM to rad/s, degrees to radians and Wh to J at a named boundary. Label gauge versus absolute pressure and absolute temperature versus differences. Reject ambiguous units, incompatible endpoints, inconsistent frames, nonfinite input and unsupported operating regions before commit. Retain full precision until display. When gravity changes under [Compass experimental rules](../Compass/Physics.md), version the change and report the resulting state adjustment. Label measurements across that boundary in the [laboratory](../Compass/Laboratory.md).

## The smallest useful exchange

A directed transfer carries the world and epoch, island of connected components, topology revision, interval and substep, unique operation and transfer IDs, source and receiver ports, domain, unit, requested and accepted amount, signed orientation, solver and property revisions, and reason for curtailment. Record the physical basis such as effort and flow plus a method tag for integrated, measured, estimated, illustrative or unsupported. Record storage snapshots at the same committed boundaries. This is a data contract, independent of final C++ names.

**Transfer once.** The source posts a debit and the sink an equal credit for an accepted amount in a single transaction. Reversal changes direction consistently. No component invents the balancing entry on behalf of an absent neighbor. A retry of the same transfer returns the original result. Reject the same identity with different payload. One material conversion can group many postings with one commit ID.

**Example.** A reservoir owns 40 L available this interval. Two devices request 30 L each. Under an explicitly proportional policy, reserve 20 L for each before either computes work. The reservoir reports 40 L out. Each device reports 20 L in. Delivery to a common tailrace totals 40 L if neither retains or diverts water. If one stalls, re-solve allocation or release its unused reservation. Never charge for an unaccepted request.

## Solving a step

1. Read an immutable committed snapshot. Apply authorized topology changes at an interval boundary. Partition connected components and mark couplings that cross update rates.
2. Gather external conditions and capacities at aligned times. An actuator command requests a state. Actual RPM, current, pressure, speed and flow come from the loaded solution.
3. Resolve constraints, capacity, priority and feedback together. Coupled pump, generator, battery and motor loops need a bounded solve or a validated stateful partition. Track iteration count, residual and rejected demand. Never feed a guessed output back as a free input.
4. Integrate accepted effort times flow over common subintervals. Split at empty or full storage, clutch release, valve closure, contact changes and failure thresholds. For discontinuities, account for impulses and energy changes directly. Keep sample times so a coarse reader cannot multiply unrelated averages.
5. Validate finite values, material identities, signs, storage bounds, port pairs and whole-system balances. Commit all state, postings and event references together. Publish one sequence for visuals, diagnostics and replication.
6. On failure reject the candidate, preserve the last valid state and attempt a bounded smaller step. If still unresolved, isolate the affected connections, expose a stalled or unavailable state and record the failing interval. Never silently mint a correction, overwrite the last good save or hide a residual inside heat.

## Numerical contract

Define a scale from the largest of absolute store change, gross accepted input, gross accepted output and a quantity-specific minimum scale. For each quantity require

$$
|r| \leq a_X + b_X S_X .
$$

The absolute tolerance has the same units as the quantity. The relative tolerance is dimensionless. Publish both per fixture and precision. A large resting reservoir must not make a small missing transfer invisible. Test local pairs and the enclosing system. Monitor signed cumulative drift, sum of absolute residuals, worst interval, worst component and duration outside tolerance. A small global total can hide two opposing errors.

Use exact counts and integer stock subdivisions where representable. For an analytic double-precision energy example, start with 0.000001 J absolute and 0.000000001 relative as proposed test settings. Choose engine budgets from convergence studies, precision, scale and integration error. Report results at step size h, h/2 and h/4 against a known solution or finer baseline. Separate conservation, stability and agreement with the intended physical model. A perfectly balanced wrong model can still fail.

## Time, storage and network

- Split real time, simulated time, pause, sleep and intentionally accelerated recipes. Rate times elapsed world seconds must match the visible outcome. Disclose gameplay acceleration as a model parameter. An accelerated animation cannot create mechanical work.
- Advance distant machinery analytically only across intervals with supported forcing history and known limits. Stop at the first event such as an empty reservoir, full bin, battery cutoff or changed topology. Resume with the new state. If history is missing, retain uncertainty or stop and say why. Never multiply the last sunny sample by a winter.
- Save a common committed tick, store state, fractional carry, topology version, boundary inputs and replay watermark. An interrupted write must recover either the earlier or later complete transaction. Transfer between regions with one authoritative owner. Reload before, during and after a store boundary.
- Host or standalone solves. Clients can preview. Deduplicate late requests, reject stale topology edits, reconcile by sequence and test ownership handoff during a loaded transfer. Culling, display units, frame rate, graphic quality and the number of open inspection panels cannot change the outcome.
- Bound live histories by connected system and duration. Keep aggregate totals and interesting event windows. Profile solve, memory, retained postings, replication and inspection overhead separately. Expand individual traces on demand.

## What the player sees

Start with a physical clue and a plain explanation such as “the wheel has water, but the belt is slipping.” Follow the path upstream and downstream in the world. Reveal a live engineering overlay on demand with direction, accepted and requested values, stall reasons, speed, torque, mechanical power, efficiency, stored energy, heat, volume flow, pressure, voltage, current, material balance and residuals. Select a time interval for an energy-flow diagram with branch widths proportional to joules. Include storage changes, a table alternative, units, timestamp, uncertainty and sample source. Never hide a reverse flow behind an absolute value.

Use the shared settings panel for personal units, inspection depth and accessibility. Shared experimental rules may introduce an external supply or altered physics. Label their contribution and epoch in saves, comparisons and exports. Restoring realistic settings begins a new baseline without rewriting previous runs.

## Delivery

| Phase | Required proof |
|---|---|
| EQ01 | Typed units, two ends of one transfer, exact stock and invalid-input rejection |
| EQ02 | Crafting, water, spoil, dry and wet textile balances through save and retry |
| EQ03 | Rotor, gear, rope, reverse operation and reaction impulses with step refinement |
| EQ04 | DC supply, storage, motor, generator, disconnected return and a lossy closed loop |
| EQ05 | Reservoir to useful load, split consumers, thermal recovery and single-counted dissipation |
| EQ06 | Moving payloads, wind and water boundaries, stall, braking and coupling changes |
| EQ07 | Remote advancement, interruptions, rejoin, version changes and long-duration drift |
| EQ08 | Diagnose the dim lamp in play, compare two designs, capture an honest evidence package and profile overhead |

The [benchbook](Benchbook.md) defines expected values and failure injections. The [future showcase](Showcase.md) will explain science and development across the whole game. Neither a calculation on paper nor a future demonstration establishes a passing game test.

## Atmospheric work at a moving boundary

Separate air-relative dissipation and exchange with moving air. Record the net external work once in the world frame. Compare a pull-up, thermal climb and tow with matched endpoints. On a rotor compare incident flux, shaft work, heat and saturation. Mark prescribed weather as an external source and disclose unsupported overlapping extraction.

[Living Air · soaring and instruments](../Weatherglass/Living-Air/Soaring.md)

## Aether at a converter

[Project Aether · design](../Aether/Resonance.md) — Use the same balance across a field, crystal, winding and receiving domain. Record replenishment, extraction, accepted work, storage change and loss destinations. A 120 W input limit at 70% efficiency permits 84 W of useful output. Account for static holding losses independently of displacement. Test overlapping collectors and a loopback before crediting generation.
