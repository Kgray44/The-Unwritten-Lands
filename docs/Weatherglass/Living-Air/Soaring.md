# Kestrel 03 · Learn the ridge

[Living Air](README.md) · [Flight model](../../96-KESTREL-FLIGHT.md) · [Movement ownership](../../98-KESTREL-INTEGRATION.md) · [Field tests](Qualification.md)

**The first satisfying flight.** A walker reaches a familiar crest and can already see the meadow below. With a light tailwind the nearer field is a sensible choice. On another day, the pennant points uphill. The pilot turns along the face, stays level with a split rock for several seconds, then follows a circling bird over warm ground. On leaving the core the sound falls away. The pilot trades the new height for a longer trip home.

## From the shared query to one movement step

1. Preserve K01. Equip on foot, arm deliberately, sprint, jump and unfold only with actual clearance. Keep ordinary jumping, camera, line and equipment precedence. The short clearance wait grants neither thrust nor extra height. Confirm the same rig and payload both on the flat and at the lip.
2. Sample at the accepted aerodynamic center with world position, time and point velocity. For the initial single-body approximation document any center offset omitted. Use a center sample first. Add symmetric tip queries only when differential loading, torques, costs and structural limits have tests. Do not sum three full wing areas.
3. Use **u = v_point − windXYZ** in m/s. Compute incidence, sideslip, dynamic pressure, lift and drag through the existing polar. Supply the same air and density to airspeed, controls, load cues, flare limits and diagnostic history. Couple wing response to the resolved velocity, never apply vertical wind as a direct translation, second lift or speed floor.
4. Submit the bounded aerodynamic contribution once to accepted character movement. It owns gravity, displacement, contact, prediction and correction. Rate limits and assists can steer the wing or set trim. Keep ground track, visual heading, camera and air-relative incidence distinguishable in traces. Preserve the release velocity and line generation on [tow release](../../97-KESTREL-ENGINEERING.md).
5. Keep normal flight available if an advanced optional layer drops out. An invalid world, blocked physical opening or lost movement authority has its own recovery. Do not treat those as a missing weather layer.

## Controls and feel

The reviewed solo practice uses F3 for equip or stow, F4 or left click for arm, deploy and fold, W/S for trim and A/D for bank. Resolve current remaps and context before displaying hints. Mouse steering follows view pitch and yaw and ignores airborne WASD. In keyboard mode preserve free look. Test both perspectives, a changed binding, controller support where available, focus loss and accessible alternatives. Keep smoothing independent of the aerodynamic rate limit.

Measure sustained forward input, early release with centering, and released attitude hold separately. Auto-centering returns to neutral trim. With hold selected, a used axis can retain its angle. Do not tell every pilot to release W for range. Preserve saved choices and report the default actually tested. A suggestion to change a default requires its own settings decision.

Offer a short contextual introduction when the apparent wind or rising air first matters. Use a cloth edge, a wind sound, a bird or a drifting seed. A pilot may fly by feel, use an optional needle and tone or examine detailed telemetry. No compulsory thermal map, giant luminous cylinder, continuous warning loop or extra preparation before each jump.

## Reading the variometer

- **Climb rate** measures change of world altitude over simulation time. State the datum. Height above ground changes over a cliff even in level flight.
- **Air mass vertical speed** is the local field's vertical component. A diagnostic can show truth. An ordinary instrument must identify whether it measures, estimates or lacks this value. A pilot can descend in rising air.
- **Energy-compensated indication** can approximate the time derivative of specific energy height, h + V_air²/(2g), over a filtered interval at fixed gravity. A pull-up can trade airspeed for height. A compensated indication still includes sink, wind shear, changes of reference and external work. It cannot identify a thermal on its own.
- **Estimated air rise** may subtract expected glider sink with the correct sign, using a supported polar, speed, configuration and bank. Suppress unsupported estimates near stall, tow, rapidly changing trim or missing calibration. Label each mode and its lag.

Use a dead band and hysteresis around zero. Vary pulse interval and pitch for climb with a distinct optional sink cue. Offer vibration or an accessible contrasting shape, separate volume and full mute. Keep proximity audio spatial and respect Clean View. On contact, stow, travel, stale readings or correction reset the filter without an altitude spike. Test a dive and pull-up, a real core, a tow, a landing and a muted companion.

## Where movement can fail

| Hazard | Required response and evidence |
| --- | --- |
| Long frame | Coordinate bounded substeps with the real movement owner's accepted time. Preserve finite attitude and deployment on recoverable hitches. Account for skipped time explicitly. Never replay gravity or accumulate stale lift after pause. A 250 ms boundary needs tests on both sides and at 500 ms. |
| Rotating or unfolding wing | Sweep the physical envelope across translation, bank and changing span, with bounded angular refinement and a conservative fallback. Include thin branches with physical collision, cables, cliffs and moving structures. Test a nearby clear gap as well. Keep the capsule and visual fabric in their own roles. |
| Sloped or moving landing | At first supported contact compute relative point velocity against the moving surface. With outward normal n, approach speed is max(0, −dot(v_pilot − v_surface, n)). Record tangential speed, slope, normal energy estimate, footing and runout. A small world vertical speed can hide a fast hillside strike. |
| Flare | Use terrain-relative closing time, accepted airspeed and density. Arming retains approach trim until the trigger. Compare comparable surfaces and distinguish stall, balloon, hard contact and a walk-away. Model rough arrival with proportionate recovery and avoid surprise punishment. |
| Shore, water and tow | Water owns immersion, the line owner resolves tension and release once, and movement owns rescue. A rescue, teleport, invalid support or forced reset fails a dry-landing trial even if the final position is on grass. |

At adoption the practice adapter still has a long-frame fold and current-position box overlaps. Keep these risks visible until independently resolved. They are not findings of completed implementation.

## Work and energy

In a fixed-mass, fixed-gravity trial log the change in kinetic plus potential energy against aerodynamic work, tow work, contact work and the numerical residual. Use force dotted with point velocity in one inertial frame. Split aerodynamic work into force dotted with air-relative motion and force dotted with wind. The first term dissipates through drag while ideal lift is perpendicular. The second permits energy exchange with moving air. Do not add it a second time. Include torque work if independent rotations are later simulated. Segment mass or gravity changes. [Equilibrium](../../Equilibrium/README.md) records each exchange once, including externally prescribed weather. A calm unpowered cycle cannot finish higher at equal speed without an accounted source.
