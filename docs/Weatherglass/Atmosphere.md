# How the wind reaches the forest floor

[Weatherglass](README.md) · [Forecasting](Forecasting.md) · [Field tests](Approaching-Storm.md)

**Design contract for WG01–05.** Numerical values below are starting points for game tuning and controlled fixtures. They carry no claim of measured in-game performance or universal meteorological thresholds.

## The default day

Set the temperate reference at a documented exposed site and height, initially 10 m over level open ground. Measure time in bands using the sustained horizontal mean over a trailing simulated minute. Track peak gusts separately. Tune over many seeds and seasons. Pick persistent regimes with gradual changes, so quiet intervals last long enough to enjoy. Never redraw a wind class per frame, minute or player.

| Speed at reference, m/s | Initial share of time | Readable cue |
| --- | ---: | --- |
| 0 to below 1 | 18% | Include real zero and near-glass water below 0.3 after residual waves decay. |
| 1 to below 3 | 42% | Ordinary light breeze. A few leaves turn, the hem of a coat moves. |
| 3 to below 5 | 23% | A field ripples, rigging begins to hum. |
| 5 to below 8 | 11% | Branches move, lake chop develops with time and fetch. |
| 8 to below 12 | 5% | A bright windy day can be excellent for sailing. |
| 12 and above | 1% | Test 12–17, 17–25, 25–33 and 33+ separately for exposure, spray and damage. |

The last row measures high wind, not thunderstorm occurrence. A mountain pass, a wet coast and a sheltered garden should have different distributions. Preserve independent cases for sunny gale, steady drizzle in calm air, fog without rain, warm summer dusk, clear winter stillness and wind after a front.

## One world field, three scales

1. **Region.** Advance a bounded grid or moving air masses on the world clock. Carry pressure, temperature, moisture, cloud water, precipitation phase and velocity. Move and evolve fronts instead of fading the whole map to the same preset. Retain upwind boundary inputs as regions stream. Adjacent players can see the same distant rain band from opposite sides.
2. **Landscape.** Construct direction-dependent exposure from elevation, slopes, upwind canopy depth, crown porosity, obstacles, roughness and water fetch. Cache spatial tiles with overlapping borders. Blend adjacent direction sectors across north. Recompute dirty regions after editing, growing trees or opening doors. Cap acceleration through gaps and conserve plausible sources of motion.
3. **Site.** Sample at world position, height and simulation time. Add coherent gust fronts, wakes, local turbulence and supported vertical motion. Nearby samples share structure. Avoid unrelated per-object random wind. Small material motion may differ by leaf, species and stiffness.

Use the authority clock and history for advancing causes. Keep presentation interpolation independent of simulation frequency. A camera, an extra instrument or a forecast request cannot advance the weather. Never run fluid simulation per leaf.

### Sample contract

[Living Air](Living-Air/Sample.md) governs the local vector and availability. Its [flow model](Living-Air/Flow.md) specifies the order of terrain, thermal, gust and wake effects. This guide retains regional distributions, phase and weather consequences. Preserve the reference site when tuning local lift.

Extend [Guide 15](../15-ENVIRONMENTAL-SIMULATION.md) through a versioned adapter. Preserve its horizontal vector and normalized presentation channels for older consumers. New quantities use explicit physical units when supported. A normalized rain slider on its own has no measured mm/h.

| Group | Meaning |
| --- | --- |
| Key | World and generation identity, sample time and position, reference datum, profile and field revision, event IDs and quality per channel |
| Air | Vector toward motion in m/s, north +X, east +Y, up +Z. Include sustained component, local result, gust envelope, exposure and turbulence separately. Convert Unreal cm once. |
| Thermodynamics | °C air and surface temperature, absolute station pressure in Pa, moisture content with declared basis, relative humidity as a fraction, optional dew point and stability |
| Sky | Cloud fraction, incident irradiance in W/m², illumination in lux when modeled, visibility in m, lightning event time and position if supported |
| Precipitation | Sky rate and local received rate in mm/h liquid equivalent, rain/snow mix, shelter and interception. Distinguish accumulation from intensity and surface wetness. |
| Surface and water | Reference owner, soil saturation, standing depth, temperature, current and levels from their respective producers. Missing values stay explicitly unavailable. |

An unavailable field can use Guide 15's conservative visual fallback. Instruments retain the missing flag. Downstream devices must not interpret the fallback as a measured zero.

## Canopy, terrain and buildings

Think in layers. At a regional 10 m/s, try the following **one forest fixture** using synchronized time series. Tune by site, species, season, density, height and fetch.

| Site | Illustrative sustained speed |
| --- | ---: |
| Above canopy | 10 m/s |
| Upper crowns | 8–10 m/s |
| Mid-canopy | 4–7 m/s |
| Lower canopy | 2–4 m/s |
| Dense floor | 0.3–1.5 m/s |
| Clearing | 2–6 m/s |
| Open gap | 3–7 m/s |

Reduce the steady component deep under cover. Keep intermittent penetration, variable directions and quiet gaps. Judge the floor by its mean, peaks, direction changes and time below a quiet threshold. An evenly slowed loop fails. Sample crown and trunk separately. Upper branches can sway audibly above a nearly still listener. [CrownGain](../../Source/UnwrittenLands/Verdant/CanopyWind.h) shapes visual amplitude only. Never feed that gain into an anemometer or turbine, or apply the same shelter twice.

Use a stable world origin and positive propagation speed for traveling gusts. Project distance along travel to compute arrival time. With no traveling disturbance, disable propagation safely. Keep bounded eddies decaying after wind stops. Let a meadow wave reach flowers, birch, coat and treeline in order. Delay each material by its own inertia. Audio follows the sources and listener, including crown noise heard from shelter.

- Ridges can accelerate flow and provide lift on the windward side. Lee wakes can shelter, buffet or sink a glider. Bound vertical flow and mark unsupported lift unavailable. Passes, gorges, coasts, cave mouths and sun-warmed slopes need their own exposure tests.
- Rocks and walls cast directional wakes. A roof blocks direct rain while open sides admit angled spray. Closed rooms approach calm. Opening opposite windows can create a draft if there is a driving pressure difference. A chimney above the roof samples outside.
- A hedge can protect a home and starve a poorly sited windmill. Cutting it down changes the next field revision. Keep visible change and readings aligned without a one-frame impulse.
- Apply local relative air velocity to sails, wings, hair, fabric, ropes, suspended loads, windmills, smoke, flame, embers, wildlife and particles. Water integrates surface forcing. Existing waves and currents can persist after air goes still.

## Plausible weather with uncertain outcomes

Carry moisture independently of temperature. Derive relative humidity from local vapor pressure and saturation at air temperature. Cooling can bring a parcel to saturation. Condense excess into cloud, fog or dew as conditions permit. Budget cloud water, evaporation, ground storage, solar heating and precipitation. Account for imported or exported air and moisture at region edges. A simplified model must label its approximations.

A wet shower often raises near-surface humidity. Rain can also fall through a drier layer and evaporate. Keep sheltered air, wet clothing and soil moisture distinct. Compare pressure trends at fixed elevations. Horizontal pressure differences, moving air masses, terrain and stability help develop winds. A single pressure value or tendency never triggers tomorrow’s storm.

Use seeded, time-correlated perturbations for front track, mixing, cell growth and gust strength. Persist event identity, profile version and evolving state or sufficient history to reconstruct it. Separate cosmetic variation, forecast ensembles and device noise from physical randomness. A reload, another observer or a changed render rate cannot reroll the next front.

## What stays after the rain

| Source | While active | Afterward |
| --- | --- | --- |
| Meadow and exposed soil | Grass waves, pollen, seeds, grit and dust from dry source patches | Rain suppresses dust until the surface dries. |
| Forest and cherry grove | Gusts strip eligible petals, leaves, needles, spores and twigs. Wet branches release drops. | Collect in sheltered pockets, catch briefly on fabric, stick to wet paths or drift with water. |
| Cliffs, streams and coast | Wind displaces existing waterfall mist, whitecaps, foam and impact spray. | Swell, foam and dripping decay on different clocks. |
| Roof, stone, clothing and ground | Darkening, wet highlights, runoff, footsteps and puddles in depressions | Materials drain, evaporate and dry at different rates. Shafts can catch suspended mist. |
| Snow and ice | Accumulate, load branches, drift behind walls and blow powder from exposed patches | Track thaw, meltwater and remaining snow water equivalent. Never infer safe ice from a shader. |

Give particles an eligible source, release budget, residence time and resting or removal rule. Zephyr owns detailed debris, Radiance owns light and bounded fine effects. A decorative leaf never creates inventory. A harvestable branch has one authoritative identity regardless of particle quality.

### Catchments and damage

For each interval convert incident depth to volume once. A 10 mm storm on 100 m² supplies 1 m³ before losses. Reconcile incoming precipitation and upstream flow with changes in canopy, snow, soil, groundwater, surface and channel storage, evaporation, accepted withdrawals and outflow. Internal transfers cancel. A roof routes intercepted rain to edges or a barrel. A full barrel spills. Never deposit that litre again beneath the roof.

[Confluence](../33-CONFLUENCE.md) owns acceptance, routing, stage, current and travel time. Replace the legacy runoff proxy per catchment only when the volume path is proven. Test a dry valley below wet uplands, rising crossings, waterfall surges, undercut banks, debris transport, temporary channels and blocked culverts. A player ditch or spillway changes the routing. Devices read actual accepted head and discharge.

Evaluate exposed trees against species, height, diameter, crown area, health, rooting, saturation and accumulated gust loading. Model stages from dropped twigs to broken limbs, snapped stems or uprooting. An intact tree can survive beside a weakened one. Use stable event and part IDs to commit damage once. Update collision, routing, shelter and resource provenance together. A fallen trunk can become a bridge, decay in place or supply timber. Respect protection rules, recovery paths and co-op ownership. Save natural consequences even after the forecast expires.
