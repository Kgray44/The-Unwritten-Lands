# 96 · Kestrel flight model and living air

[Charter](95-KESTREL.md) · **Flight model** · [Workshop and tow](97-KESTREL-ENGINEERING.md) · [Integration](98-KESTREL-INTEGRATION.md) · [First Flight](99-KESTREL-01-FIRST-FLIGHT.md) · [Field tests](100-KESTREL-QUALIFICATION.md) · [Launch prompts](101-KESTREL-LAUNCH.md)

**Proposed simulation contract for UE5 gameplay.** Keep one bounded aerodynamic calculation per active rig and substep. Tune the experience in native assets. All examples below are test inputs, never measured game performance or aircraft specifications.

## One moving body for First Flight

K01 treats pilot, load and deployed rig as one translating mass with a rate-limited wing attitude. Character movement owns displacement, gravity and swept contact. The wing supplies an additional acceleration and updated attitude. Derive the visible weight shift from accepted motion. Later rotational dynamics can replace the attitude approximation without changing what the inputs mean.

| Input | Convention |
| --- | --- |
| Ground velocity v, wind w | World space, m/s, wind points **toward** travel. Use the same simulation time and location |
| Mass m, gravity g | kg for pilot, carried load and rig together. Use world gravity in m/s² once |
| S, b, ρ | Reference area in m², span in m and density in kg/m³. Use positive finite values |
| Attitude | Orthonormal chord forward, span right, normal up. Positive pitch raises the nose. Positive right bank lowers the right tip |
| Opening | Fraction over accepted deployment time. Expose effective area and drag curves for the opening phase |
| Coefficients | Dimensionless lift and drag against the same area. Store curve angle units explicitly and convert once |

Convert Unreal distances and velocities at the movement boundary. Return acceleration in the caller's units. Never scale time by camera frame rate or apply a second gravity term.

## Per substep

1. Resolve the current assembly revision and accepted controls. Sample air. Compute **u = v − w**, **V = |u|** and **q = ½ρV²**. Below a small speed tolerance, return zero aerodynamic force and retain finite attitude. No minimum speed injection.
2. Project u into the chord-normal plane. With forward travel, **α = atan2(−u·normal, u·chord)**. A nose above the path gives positive incidence. Handle nearly spanwise or reversed flow with bounded drag and reduced or zero lift, outside the forward curve. Never extrapolate a linear lift curve around the back.
3. Evaluate signed lift coefficient CL(α) and nonnegative drag coefficient CD(α). A useful attached-flow baseline is **CD = CD₀ + CL² / (π e AR)** with **AR = b²/S** and positive efficiency e. Use total drag curves instead when authored. Avoid counting induced drag twice. Blend into measured or deliberately authored high-incidence behavior.
4. For forward flow take lift direction along the normalized projection of wing normal onto the plane perpendicular to u. Suppress lift when that projection degenerates. Drag points along −u/V. With effective area A during opening, **L = q A CL** and **D = q A CD**. Sum the two directed forces, divide by m and pass the result to movement. At full opening A = S. Keep any folded body drag separate and counted once.
5. Integrate using bounded substeps, sweep pilot and the changing wing envelope, resolve the earliest contact and consume only the time remaining. Log step caps, corrections and fallback paths. Use the same sequence on replay. Never enable full wing force for geometry that failed to clear.

**Steering.** Pitch changes incidence through a bounded response. Banking tilts lift into a turn. Coordinate heading with the changing air path and limited yaw response. Holding a turn consumes vertical support unless the pilot develops more lift. Centered controls seek a stable trim attitude without setting velocity. Free look cannot rotate forces. Distinguish a dive from a stall by incidence, even at the same speed.

**Stall and recovery.** Let CL peak then fall while drag grows. Increase flutter and soften control response with margin to the peak. Permit unloading the wing and lowering the nose to regain attached flow. Blend recovery to avoid chatter. A flare converts remaining speed into a gentler arrival. An early flare can leave the pilot slow above ground. A late one can run out of space. Neither action sets downward velocity to zero.

## Numbers a test can check

For an artificial fully open test with ρ = 1.2, V = 10, S = 12, CL = 0.9 and total CD = 0.15, expect **q = 60 Pa, L = 648 N and D = 108 N**. Doubling relative speed at fixed coefficients quadruples both forces. Moving the air and rig together by the same velocity leaves those forces unchanged. A 10 m/s ground velocity with an 8 m/s tailwind gives only 2 m/s of airspeed.

In straight, steady, still-air descent the horizontal distance per height lost is **L/D**. A test ratio of 6 to 1 over 100 m of settled descent gives 600 m. Exclude opening, acceleration, turns and flare. Measure the actual route separately. Never multiply a jump's apex height by six to decide where to land.

For a fixed-mass calm airborne run, track **E = mgh + ½m|v|²**. Over a step, compare the change with integrated drag work **−∫ D V dt**. Lift should do approximately zero work in still air. Refine the timestep and inspect residuals. Repeated pitch cycles or opening and folding must never build energy. In moving air evaluate ground-frame power **F_air · v**, then add tow or other external work once. Log contacts and network corrections separately. A rising air mass can legitimately supply energy.

## Living Air

[Weatherglass · Living Air](Weatherglass/Living-Air/README.md) owns field formation. The following table describes pilot-facing comparisons. Use the shared [flow model](Weatherglass/Living-Air/Flow.md), [soaring rules](Weatherglass/Living-Air/Soaring.md) and [LA field card](Weatherglass/Living-Air/Qualification.md). Preserve one provider when adapting the existing Kestrel sampler.

Extend [guide 15](15-ENVIRONMENTAL-SIMULATION.md) through its owner. Preserve horizontal wind and add an optional vertical component with a zero default. Give the sample a time, world identity, weather revision and layer availability. Apply shelter and gusts once. A shader, a client frame or an individual grass blade cannot decide an updraft.

| Layer | Bounded approximation | Counterexample to test |
| --- | --- | --- |
| Ridge | Use smoothed terrain gradient dotted with incoming horizontal velocity. Limit slope, fade with height and blend over the crest | Reverse the wind. A formerly windward face should lose support |
| Thermal | Seed a sparse set of finite, drifting warm-air columns from shared heating, land cover and time. Surround rising cores with weaker sink | Fly straight through, circle, repeat under cloud and at night. Avoid permanent lift over every bright surface |
| Valley and coast | Use cached channel direction, exposure, upwind water fetch and cliff geometry | Cross a sheltered inlet and an exposed headland in the same weather |
| Wake and turbulence | Add bounded, continuous, space-time variation behind obstacles with altitude falloff | Repeat at different frame rates and graphics settings. Look for seam impulses and divergent paths |
| Fronts and storms | Vary gusts, vertical currents and visibility through the common weather schedule | Rain under shelter should look different without changing a distant pilot's physics |

Start calm. Add horizontal wind, then one vertical layer at a time. Explain an actual choice to the player through visible and audible signs. Cache coarse terrain inputs by world revision, sample locally, cap active influences and invalidate on edits or travel. Leave global fluid simulation outside the flight budget.

## Equation references

NASA Glenn's [lift equation](https://www1.grc.nasa.gov/beginners-guide-to-aeronautics/lift-equation/), [drag equation](https://www1.grc.nasa.gov/beginners-guide-to-aeronautics/drag-equation/), [induced drag term](https://www1.grc.nasa.gov/beginners-guide-to-aeronautics/modern-drag-equation/) and [steady glide geometry](https://www1.grc.nasa.gov/beginners-guide-to-aeronautics/drag-to-lift-ratio/) support the force and range checks. The air layers, handling curves and game tests are design proposals.
