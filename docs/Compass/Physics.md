# Compass · Experimental physics

[Compass](README.md) · [World Rules](../World-Rules/README.md) · [Equilibrium](../Equilibrium/README.md) · [Laboratory](Laboratory.md)

## One way home

Default to **Earth Standard**. Keep **Experimental physics** opt-in, separate from difficulty, Expert visibility and Developer privileges. Show the altered-world badge, changed fields, capabilities and join warning before entry. A player can inspect a rule without permission to change it.

Keep **Restore Realistic Physics** visible beside the experiment switch whenever overrides exist, even if advanced fields are collapsed. One action requests removal of all experimental physical overrides, including inherited ones. Clear the experimental source and restore the versioned Earth models together. Offer individual resets too. If safe now, commit once. Otherwise explain the boundary, allow cancel and show Pending until all consumers agree. A disabled switch cannot hide an active change.

Reset preserves the seed, terrain edits, inventory, weather preferences, time scale, assistance, graphics, ordinary damage choices, memories and earlier observations. It restores laws going forward. A damaged bridge stays damaged. Explain this before a hazardous trial and offer a [test copy](Laboratory.md). Experiments that would make a return impossible in place belong in a separate compatible world.

## Physical reference and limits

Use [Keystone](../Keystone/README.md) quantities and the owning domains' validated models. These are design reference points for comparison fixtures. Local temperature, moisture, altitude, material condition and composition can change effective values. An Earth reset restores dynamic calculation rather than forcing sea-level conditions on a mountaintop.

| Family | Earth reference or behavior | Experimental choices once supported |
| --- | --- | --- |
| Planet | Standard gravity magnitude 9.80665 m/s², local down, prograde rotation, roughly 23.44° axial tilt and a 24-hour mean solar day | Gravity magnitude and direction, rotation rate and direction, axial tilt, solar input. Keep latitude and clock speed separate. |
| Atmosphere | Reference dry sea-level air at 101.325 kPa, 15 °C, about 1.225 kg/m³ and about 20.95% oxygen by volume | Pressure, temperature, composition, oxygen, density, air viscosity and aerodynamic drag multiplier. Identify the reference altitude. |
| Fluids | Material and state dependent | Density, dynamic viscosity, surface tension, buoyancy, resistance, wave propagation, evaporation, freezing and boiling behavior. |
| Mechanics | Physical contact and material responses, unit multipliers | Friction, restitution, elasticity, damping, bearing and drivetrain losses, rotational resistance, strength, deformation, vibration and rope compliance or fracture. |
| Heat | Material and environment dependent | Conductivity, heat capacity, convection, radiation, incident irradiance, cooling, insulation, combustion and expansion. |
| Electricity | Conductor, cell and machine models | Resistivity, field strength, conversion losses, battery efficiency, induction and conductor heating. Coordinate electrical loss and generated heat. |

Derive density from atmospheric state where supported. Display which values are inputs and which are derived. Offer explicit independent overrides only in labeled experiments. Changing density affects lift and drag. Changing the drag coefficient alone is a different experiment. Do not change solar heating twice through two labels for the same quantity.

Each solver declares its supported units, bounds, dependencies, resolution, time step limits and failure conditions. Validate the intersection for active and loadable consumers. Reject nonfinite inputs, unsupported zero or negative denominators, contradictory natural states and unstable combinations. Never fake zero gravity with a tiny positive number. Arbitrary down directions require compatible locomotion, buoyancy, terrain, cameras and recovery. Until then, keep these experiments in supported fixtures only. Identify deliberate nonphysical energy or mass sources explicitly.

## Who must agree

| Change | Required observations |
| --- | --- |
| Gravity | Same acceleration revision for walking, jumping, throwing, wildlife, leaves, falling water, waves, gliding, rope tension, swinging, structural weight, machinery and vessel stability. |
| Air | Common local state for gusts, windbreaks, sails, turbines, gliders, structures, vegetation and particle response. Decorative detail can vary locally. |
| Water | Consistent density and flow for flotation, drafts, paddling, pipes, pumps, leakage, reservoirs and waterwheels. |
| Losses and materials | Reconcile transmitted work, heat, belt slip, backlash, shaft or rope storage, deformation, battery output and wear across domains. |

Hold changes while a wing is deployed, a rope carries a load or a wheel is transmitting torque unless a coordinated transition is proven. Prepare all adapters, record a common effective tick, update together and mark external changes to stored energy in Equilibrium. Invalidate derived caches and wake affected bodies. Distant regions replay the same revision boundary before resuming. A reset follows the same route.

## The Floating Lands

With unchanged mass, wing area and maximum lift coefficient, an ideal steady level-flight estimate uses

$$
L = \tfrac12 \rho v^2 S C_L, \qquad
v_s = \sqrt{\frac{2mg}{\rho S C_{L,\max}}}.
$$

Here L is lift in N, ρ is air density in kg/m³, v is airspeed in m/s, S is wing area in m², m is mass in kg, g is gravity in m/s² and the lift coefficients are dimensionless. At quarter gravity and double reference density the speed ratio is √(0.25 / 2) ≈ 0.3536. A 10 m/s reference gives about 3.54 m/s. Drag rises at a given speed too. Launch distance, stall margins, wind and actual glide endurance require the flight model.

With identical vertical takeoff speed and no drag, height follows h = v₀²/(2g). A reference rise of 1.28 m becomes 5.12 m. A 100 kg gearbox still has 100 kg of inertial mass. Its static weight changes from about 981 N on Earth to 162 N at 1.62 m/s². Apply the same horizontal force on a frictionless test track and check the same acceleration.

## Experimental library

| Recipe | Intent and limits |
| --- | --- |
| Earth Standard | Realistic baseline and reset target. |
| Lunar Playground | Lunar-like gravity around 1.62 m/s² with breathable Earth air. A playful hybrid. |
| Martian Frontier | Lower gravity and thin air. Declare atmospheric assumptions and safe recovery. |
| Super-Earth | Greater weight at the same mass. Compare launch and lifting limits. |
| The Floating Lands | Quarter gravity and twice the reference density. Compare the same glider. |
| Heavy Seas | Denser water. Measure draft separately from the selected wave conditions. |
| Frictionless | Very low supported contact friction. Preserve a recovery action. |
| Rubber Universe | High restitution within solver limits. Track any deliberate extra energy. |
| Ideal Laboratory | Reduce losses within the supported model and reconcile the remaining dissipation. |
| The Tempest | Severe but supported atmospheric conditions. Distinguish weather forcing from a law change. |
| Custom Universe | Start from any reviewed configuration and show every deviation and dependent limit. |

Describe playful hybrids and consistent simulations distinctly. A template offers only the subset its consumers can honor. Never silently substitute Earth behavior for a named experiment.
