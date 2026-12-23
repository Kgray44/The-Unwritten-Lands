# 108 · Vessel dynamics

[Under Sail](106-DRIFTWOOD-II.md) · [Working rig](109-UNDER-SAIL-RIGGING.md) · [Tests](112-UNDER-SAIL-QUALIFICATION.md)

## Model and limits

Use a time-domain rigid body with six degrees of freedom. Evaluate separate hull, appendage, sail, crew and contact contributions. Start with bounded coefficient tables and immersed sections. Reserve expensive flow simulation for offline calibration if needed. A steady velocity prediction program provides equilibrium checks. It cannot establish the quality of a tack.

Keep the canoe's existing model available for comparison. The sloop requires new sections, mass properties and finite-angle hydrostatics. The canoe's small-angle approximations and raised-sail condition for appendage forces are unsuitable for a coasting sloop.

## Coordinate contract

- At the Driftwood boundary retain X forward, Y starboard and Z up. Use SI internally. Convert Unreal centimeters at entry and exit only. Record angles in radians internally. Use degrees, knots and meters in the optional sailing instruments. One knot is 1852/3600 m/s.
- For cross products use one consistent right-handed calculation frame, for example X forward, Y port, Z up at identity. Convert polar vectors, rotations and axial vectors correctly at the boundary. For a reflection S = diag(1, −1, 1), polar vectors transform by S, axial vectors by det(S) S and rotation matrices by S R S⁻¹. Never negate an arbitrary quaternion component to fix a visible turn.
- Report heading clockwise from chart north and wind bearings as directions **from**. The physics air vector points **toward**. Label apparent wind, ground-referenced true wind, wind over water, heading and course over ground separately. Hide angles when speed is too low to define them.
- Unit tests start at identity. Push the bow to starboard and watch the heading increase. Push the high mast to starboard and the starboard rail must descend. Mirror every fixture. Verify axes again with a turned, heeled hull.

## Fixed-step sequence

1. Capture one authoritative world, timestamp and environment revision for all contact queries. Resolve occupancy, control requests, rig state and valid attachments. Collect forces in one accumulator about the current loaded center of mass.
2. Query the water surface, bed, normal and local particle velocity at immersed sections and appendages. Query the same world's air at sail strips. Reject mixed epochs or invalid regions, report the discontinuity and use Core recovery. A dry sample provides zero hydrodynamic force.
3. Transform body-fixed offsets into the calculation frame. For a moving point use `vP = vG + ω × r + vRelative`. Include boom rotation, steering or moving appendages where material. For a fixed hull point the final term is zero.
4. Form `air = windAtP − vP` and `water = particleVelocityAtP − vP`. A boat drifting with a uniform current sees zero local water flow, but can still feel apparent wind. Keep wave orbital motion out of inferred river discharge.
5. Resolve external loads and their moments `r × F`. Solve coupled lines and constraints once. Integrate linear and angular momentum with the accepted Core stepper. Use a normalized orientation and body inertia tensor, including the gyroscopic term. Sweep hull, rig, foils and crew for collision.
6. Publish the accepted pose, motion, loads, sail state and contact cues together. Discard effects from rejected steps. Interpolate rendering separately. Compare step sizes under [qualification](112-UNDER-SAIL-QUALIFICATION.md).

## Mass, draft and heel

Calculate mass, center and inertia from the shell, fixed parts, inventory and occupants with the parallel-axis theorem. Count each rider once. A seat change follows a bounded path. Conserve momentum for internal shifts and apply external boarding impulses consistently. Never apply a second virtual hiking torque on top of the moved mass.

Represent the hull by closed, non-overlapping volumes. Intersect them with the local surface and bed, accumulate displaced volume and first moments, and apply buoyancy at the immersed centroid. In calm water `B = ρwater g Vimmersed` acts vertically. Separate bed collision from displacement. In waves, document the local plane approximation and compare progressively finer sampling. Avoid applying wave slope acceleration twice.

At each tested load, solve equilibrium and tabulate signed righting arm GZ versus heel with free trim and heave. Righting moment magnitude is `mass × g × |GZ|`. Track deck-edge immersion, opening heights, reserve buoyancy and any loss of stability. Verify the curve in both directions. Moving an 80 kg point mass 0.65 m horizontally adds about 510 N·m of gravity moment about a fixed upright axis. The boat's final equilibrium still needs solving.

Before flooding or capsize is supported, confine play to a demonstrated recoverable envelope. Ease early based on heel rate, sheet load and available righting margin. If the envelope is violated, preserve the craft and crew through the established recovery path and record a failure. Never extrapolate a small-angle spring through inversion.

## Sails

Start with independent main and jib strips. Store height, area, chord, twist, camber, local velocity, center of pressure and flow state. The integrated strip area must equal deployed area after reefing. Resolve signed incidence from the incoming flow and local chord, projecting across the span as appropriate.

- Dynamic pressure `q = ½ ρair |air|²`. Use the same effective velocity basis as the coefficient table. Compute `L = q A CL` and `D = q A CD`. Drag follows relative air. Lift is perpendicular with sign from incidence. Drag coefficients remain nonnegative. At near-zero flow, fade forces to zero before normalizing.
- Keep attached, luffing, separated, backed and deep-running states distinct. Smooth noisy transitions over bounded time. Make a deliberately backed jib possible. Model blanketing and interaction conservatively, keeping the isolated-sail baseline for comparison. Avoid summing a whole-rig coefficient and two full independent sails.
- Apply each force at its moving center of pressure. The vertical arm contributes to heel. The fore-aft arm and underwater response govern helm balance. A freed sheet allows the sail to rotate or collapse under wind. Angle is an outcome of geometry and tension.
- Example check at density 1.225 kg/m³, area 13.5 m² and fixed CL = 1.0 yields about 219 N at 10 kn and 492 N at 15 kn. This is lift magnitude under idealized constant coefficients. Only the forward component contributes directly to drive.

Record provenance, units, reference area, aspect ratio assumptions, curve bounds and valid incidence range for every table. Label initial curves synthetic until compared with relevant measured data. Reaching speed, upwind angles and sail balance are predictions to test.

## Hull, centerboard and rudder

Use water-relative flow at each submerged surface. Separate longitudinal viscous and wave-making resistance, crossflow, rotational damping and foil lift/drag. Calibrate the bare hull first, then board, then rudder. Remove overlapping crossflow terms before adding foil lift. Passive drag must oppose motion relative to water.

Compute immersed span, projected area, effective aspect ratio, incidence including yaw velocity and local inflow, bounded lift, induced drag and stall for the board and rudder. Reduce effect on emergence and reverse flow correctly when moving astern. A stopped rudder in still water cannot turn the boat in place. **Keep submerged steering and lateral resistance active under bare poles.** Sweep the physical pivot path against the bed, resolve kick-up and recheck actual clearance before lowering.

Balance the rig and foils so weather helm can emerge under load. Excess helm should cost drag. Diagnose with separate yaw moments and tiller torque about the stock. Distinguish leeway through water from cross-current set over ground.

For planing, first measure displacement resistance versus speed and trim. Introduce dynamic bottom pressure, changing wetted footprint and center of pressure across a smooth overlap. Reconcile hydrostatic support with dynamic lift and energy loss. Reject a scripted speed step, permanent bow lift or double-counted vertical support. Qualify acceleration and deceleration, then following seas, before enabling the effect.

## Calibration references

- [ORC velocity prediction methodology](https://orc.org/organization/velocity-prediction-program-vpp) informs equilibrium and polar checks. Its yacht coefficients cannot simply be transferred to a dinghy.
- [Dynamic six-degree-of-freedom velocity prediction study](https://www.sciencedirect.com/science/article/pii/S0029801820306624) supports combining time-dependent component loads and precomputed data.
- [Development of a Sailing Dinghy Simulator](https://journals.sagepub.com/doi/10.1177/003754970007400304) provides a useful precedent for evaluating human maneuvers alongside model behavior.

These models serve a game. They carry no real-world stability, construction or seamanship certification.

## Where true wind comes from

Read a coherent batch at moving centers of pressure. Subtract each point velocity once to form apparent flow. State whether the rig uses XYZ or a supported projection. A second gust multiplier or an atmospheric shelter modifier on the sheet duplicates the local field. Keep water velocity independent.

[Living Air · sample contract](Weatherglass/Living-Air/Sample.md)
