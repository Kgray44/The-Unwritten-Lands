# Local airflow from exposed rock to forest floor

[Living Air](README.md) · [Sample contract](Sample.md) · [Regional climate](../Atmosphere.md) · [Field tests](Qualification.md)

**Model intent.** Resolve directional choices a player can learn. Use bounded approximations. All numerical constants below describe the initial portable implementation or a test fixture. They are tunable and are not guarantees about the weather in every world.

## Build the field in order

1. Start with the shared prevailing vector, front progress, reference height, event epoch and accepted sun and weather history. Maintain the [temperate distribution](../Atmosphere.md#the-default-day), including ordinary 1–3 m/s breezes and extended stillness. A test at 6 or 10 m/s never raises the world default.
2. Gather upwind terrain, water fetch, physical canopy porosity and building openings. Resolve height response, channeling and coherent gust travel. Project the exposed flow onto terrain. Avoid counting the same shelter in a gust source, a wind query and a consumer.
3. Add supported vertical layers and wakes. Include a diagnostic record of displaced flow, wind shadow, uplift, sink, heating, variation and limiting. Respect configured magnitude and acceleration bounds through space and time.
4. Interpolate continuous contributions across neighboring cells, preserving phase and ownership. Only visual details can vary independently of physical simulation. Verify that leaving a tile, turning a camera or spawning another pilot cannot redraw the field.

## Ridges, passes and coast

For the first bounded ridge model let **U** be local horizontal air toward travel, **∇h** the smoothed world-space terrain gradient in m/m and **H** the nonnegative height above broad terrain in metres. The starting term in the [portable sampler](../../../Source/UnwrittenLands/Kestrel/LivingAir.h) is

    w_ridge = clamp(dot(U, ∇h), −4, 4) × exp(−H / 100)    m/s

A slope climbing in the flow direction gives a positive term. Reversing wind over a fixed face removes its advantage. Parallel ridge flow and flat terrain give zero in this term. Keep the broad gradient separate from the local triangle normal used at touchdown. Fit a neighbourhood at a documented terrain scale, reject absent samples, reduce noise and blend around the crest. A pebble, wall seam or trunk cannot become a launch tower.

For valleys, use continuous channel direction and upwind opening to steer part of the flow along a pass. Bound speed-up by gradient, breadth and exposure. A narrow ravine can shelter its floor while a saddle accelerates air above it. Resolve open-water fetch and cliffs across the shore with the same coordinates as the water surface. A wind shift can reach a headland before swell enters the cove. Sea-breeze circulation requires a supported land–water heating contrast. Without it, retain the regional vector.

In the lee, distinguish a directional velocity deficit, organized sink and irregular wake motion. Fade those effects with height and downstream distance. A negative slope term already counted as sink cannot be charged again as a second mandatory downdraft. Test both sides, the crest, an along-ridge pass and a wind reversal.

## Convection a pilot can follow

Use [Solstice](../../Solstice/README.md) for sun position and time. Weatherglass and surface owners supply prior heating, cloud, rain, wetness, land cover and stability where supported. A sun-facing outcrop can warm before a damp meadow. Rain and cloud can weaken a core after a delay. Night suppresses new solar thermals. An optional non-solar plume needs its own accepted source and budget.

Seed a sparse candidate set by world, region, physical surface and event interval. Admit by accumulated heating and stability, independent of player presence. A column keeps its identity through birth, growth, drift, peak and decay. Drift follows an accepted trajectory, so a later wind change cannot teleport a column by multiplying its entire age by the new velocity. Hand off crossing columns by stable ID and deduplicate them across cells.

For a column with age fraction **a**, normalized height **z** above its source and horizontal distance **r** in radii from the drifting center, the prototype uses this envelope inside its lifetime and height.

    life = sin(πa)
    vertical = sin(πz)
    radial = exp(−r²) − 0.15 × exp(−((r − 1.7) / 0.55)²)
    w = peak × heating × life × vertical × radial × edge

Fade the edge smoothly from 2.5 to 3 radii. Outside the volume its contribution is zero. The surrounding weak sink is a game approximation, with no claim of a mass-balanced fluid solution. The portable model accepts at most 16 local columns and limits their combined vertical contribution to −4…8 m/s and the final vertical speed to −8…10 m/s. For denser regions preselect deterministically with a smooth boundary and record omitted influence. Avoid flicker when candidates trade rank.

Prove a straight crossing, a circle that stays with the drift, an exit and a second visit after decay. Compare the same source in sun, beneath cloud, after wetting and at night. A thermal can help without guaranteeing a climb. At the wrong speed or bank the wing may still sink.

## Shelter, gusts and texture

| Place | Physical inputs and response | Adversarial comparison |
| --- | --- | --- |
| Forest | Canopy height, density by layer, porosity, edge distance and upwind gaps. Reduce floor exposure while retaining motion above the crown. | Turn off rendered understory. Fell an accepted tree separately. Only the physical edit changes flow. |
| Workshop | Wall orientation, door state, roof height, openings and distance to lee. Change shelter gradually as a door opens. | Compare open frame, enclosed room, doorway and mast above the roof. Prevent overlapping walls from multiplying one deficit indefinitely. |
| Gust front | Transport a coherent disturbance over shared coordinates and time. Add bounded directional variation and decay. | Compare a line of stations, pilot and sail with graphics and audio disabled. Arrival order should remain. |
| Rough air | Vary low-frequency eddies with shear, lee distance, canopy top and convective edge. Resolve only scales supported by movement steps. | Repeat at different frame rates and across seams. No white-noise acceleration, ground clipping or compulsory camera shake. |
| Storm | Use the parent front's winds, precipitation and supported vertical forcing. Retain ordinary calm between events. | Calm rain and windy clear weather must both be possible. Disabling structural damage never erases the gust. |

## Air density

Use local static pressure and air temperature when available. For the dry approximation use density = pressure / (287.05 × temperature in K) in SI. When vapor partial pressure is supported, sum dry and vapor densities using their respective partial pressures and gas constants. Reject physically inconsistent states. Never feed sea-level corrected pressure directly into a high-altitude calculation. Use either an accepted local state or a documented height approximation once. Pin density across forces, flare and instrumentation for one step. Verify density stays within the solver's supported range, including experimental rules. Unsupported extremes require a visible fallback or rejection before use.
