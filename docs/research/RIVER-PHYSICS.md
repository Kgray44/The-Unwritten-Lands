# Where the fast water actually goes

**The Unwritten Lands · River research · 17 December 2026**

A field and engineering review for Windward. The recommendations below are proposals for comparison. No speed multiplier or new bend rule has been adopted.

## The most consequential finding

A bend can put the fastest water on either side. At the entry, follow the water arriving from upstream. At the exit, look at where its momentum has carried it. At both places, look under the surface. A bar, a deep pool or a narrowing can redirect the fastest water more strongly than the outline of the bank suggests.

Our [current calculation](../../Source/UnwrittenLands/CoastCurrent.h) uses the local turn twice to favor the outside. The bed and local eddies add variation, but the fast current has no independent history of the previous reach. That makes the owner's observation particularly useful. An earlier proposal to simply slow the inside would reinforce a bias the game already has.

## 1. What has to balance

Discharge Q is the volume crossing a section per second. For a steady stream without tributaries, losses or storage changes, it stays approximately constant downstream. Divide the wet area into strips, multiply each strip's area by the velocity perpendicular to the section, and add the signed contributions. An upstream eddy counts negatively. This is the principle behind [USGS stream gauging](https://www.usgs.gov/water-science-school/science/how-streamflow-measured).

For a simple example, hold Q at 0.60 cubic metres per second.

| Cross-section | Wet area | Mean downstream velocity | Time to cover 3 m at that mean |
|---|---:|---:|---:|
| Constricted run | 0.30 m² | 2.00 m/s | 1.5 s |
| Open channel | 0.60 m² | 1.00 m/s | 3 s |
| Deep pool | 1.20 m² | 0.50 m/s | 6 s |

Doubling the area halves the mean speed at fixed discharge. Width alone cannot tell us the answer. A wide, shallow riffle can have less area than a narrow, deep slot. Any of these sections could contain both a fast jet and a nearly still pocket. The travel times illustrate the mean only.

Rain, inflows and changing storage matter. A pool filling behind an obstruction temporarily sends out less than arrives. A falling pool can do the reverse. At a tidal mouth even the local flow direction may change. A model must balance the change in stored water against inflow, outflow and local sources. [USACE shallow-water equations](https://www.hec.usace.army.mil/confluence/rasdocs/hecras/latest/technical-reference/hydraulic-equations/shallow-water-equations)

## 2. Why steep channels can run fast or rough

Elevation provides energy. Some goes into acceleration, some into depth changes, and some is dissipated through bed drag, obstacles, mixing and breaking. Distinguish **bed slope**, **water-surface slope** and **energy loss per unit distance**. They approximately coincide for steady uniform flow. They can differ sharply over a step, in a pool and near a downstream obstruction.

For a first estimate in a roughly uniform reach, Manning's SI relation is **U ≈ R^(2/3) √Sf / n**. R is the wet area divided by the wetted perimeter, Sf the friction slope, and n an empirical roughness coefficient. Quadrupling Sf would double speed if R and n stayed fixed. Holding Q fixed as well would then require a smaller flowing area. This is why a steeper section often draws down. A fixed waterline, fixed discharge and arbitrary faster mean are mutually inconsistent. [USACE hydraulic reference, bottom friction](https://www.hec.usace.army.mil/software/hec-ras/documentation/HEC-RAS%20Hydraulic%20Reference%20Manual-v6.4.1.pdf#page=73)

A Swiss field study followed the Riedbach over roughly one kilometre with gradients from 3% to 41%. Width and discharge remained roughly similar while the bed became much rougher. Boulders that protrude through shallow water consume much more of the flow depth than the same stones buried under a flood. A slope-only rule misses that change in resistance. [Schneider et al., 2015](https://seismo.berkeley.edu/~kirchner/reprints/2015_127_Schneider_self-adjustment_of_bed_roughness_and_flow_velocity.pdf)

**What to show** — A smooth chute should pull into a fast, relatively coherent tongue. A stair of boulders can spend the same fall in short jets, plunges, rolling water and slow pockets. On a nearly flat bed, momentum from upstream can carry a jet well into the next pool. An uphill patch of bed does not automatically reverse the river.

## 3. What bends really do

- **Field survey.** The Pearl River's high-speed core began on the inside of the upstream limb, shifted across near the upstream end of the point bar, and stayed outside into the exit. The greatest sideways displacement lagged peak curvature by an average of **2.4 channel widths** in one campaign and **1.6** in another. Those are offsets between peaks, not distances to cross the centreline. Narrow exits accelerated the current. [Konsoer et al., 2023, Figures 2–3, Table 1](https://agupubs.onlinelibrary.wiley.com/doi/full/10.1029/2023WR034804)
- **Different bends on the same river.** On Finland's Pulmanki River the fast water approached the inner bank ahead of Bend 6. Bend 2 showed strong outer-bank flow through much of the turn. Water level changes which parts of a bar carry flow. [Lotsari et al., 2014, Figures 4–5](https://agupubs.onlinelibrary.wiley.com/doi/full/10.1002/2013WR014106)
- **Controlled experiment.** In one 180° laboratory bend, researchers observed an inward shift at 10° and an outward shift by 60°. Flow continued adjusting beyond the bend. The speed maximum could be below the surface. The angles describe that apparatus. [Bai et al., 2019, Figures 3–4](https://www.mdpi.com/2073-4441/11/4/659)

The water surface commonly runs slightly higher on the outside of a curve. The resulting pressure gradient helps turn the flow. Differences in velocity with depth can set up a cross-channel circulation, often outward near the surface and inward near the bed. Additional cells can form. Sideways motion toward the inside is different from sustained upstream flow in a separated pocket. [Blanckaert, 2011](https://agupubs.onlinelibrary.wiley.com/doi/10.1029/2010JF001806)

### How one inside bank can have both a fast run and a back current

In a [sharp bend with a mobile bed](https://agupubs.onlinelibrary.wiley.com/doi/full/10.1029/2009WR008303), water accelerated along the inner half as it entered the turn. Farther around, a shallow deposit occupied much of that side. More water took the deeper route. The main stream pulled away from the inner bank, leaving a recirculating patch over the bar between the 40° and 120° sections of this particular bend.

Imagine releasing three leaves. One entering the fast lane could cut across the bend. One near the bar could loop back upstream along the bank. A third caught on the moving boundary between the two could spin briefly and then escape downstream. Those trajectories are an illustration. To predict them we need the surface velocity field, including the sign of the downstream component. A map of speed alone would give the same colour to water moving upstream and downstream at equal speed.

**What to show** — In an S-bend, foam should carry through the inflection. The bank called “outside” can become “inside” before the fastest water has crossed the river. Move the flow continuously with its incoming direction, bar height, depth and confinement. Avoid a fixed lag copied from a much larger river.

## 4. Rocks, boots and the surface

A fixed obstruction creates a pressure rise on the upstream face, faster flow around its shoulders, a sheltered wake, and mixing between that wake and the through-flow. The study below used a cube as a controlled obstacle. When exposed it produced a front crest and downstream surface irregularity. With shallow cover the surface dipped over its top. Under deeper cover the surface signature disappeared in that experiment even though flow below was disturbed. [Boulder flume study, Figure 6](https://www.mdpi.com/2073-4441/15/5/958)

For a stationary walker, each immersed shin is an obstruction. Use the water's velocity relative to the limb. The gap can carry a faster thread, or the upstream leg can shelter the downstream one. During a stride, separate continuous displacement from the short impact, lifted sheet and falling drops. A motionless leg in still water should settle. A motionless leg in moving water should keep bending the current. This is a game interpretation of obstacle flow. Real legs change shape, depth and spacing. [Open-channel cylinder experiments](https://ascelibrary.com/doi/10.1061/%28ASCE%290733-9399%282008%29134%3A1%2860%29)

Three different motions can appear at the same location.

| What the player follows | Physical interpretation | Visual test |
|---|---|---|
| Leaf, fine bubbles, broken foam | Surface transport with some slip | Track distance over time past two fixed stones |
| Ripple front | Wave propagation relative to moving water | Check upstream and downstream sides of a footstep |
| Bow crest or standing wave | A persistent pattern replenished by passing water | A leaf moves through while the crest stays near the rock |

A common estimate for converting surface to depth-mean velocity uses a factor near 0.857. It assumes a particular vertical profile and varies with depth and roughness. It gives no general license to speed up every effect by 17%. [WMO image velocimetry, section 6](https://etrp.wmo.int/pluginfile.php/99411/mod_resource/content/1/WMO%20image%20velocimetry%20guide.pdf#page=21) · [Surface dynamics and discharge](https://agupubs.onlinelibrary.wiley.com/doi/10.1029/2022WR032829)

## 5. Rapids, jumps and the sea

For shallow flow, compare mean speed U with the speed of a long, small gravity wave relative to the water. The Froude number is approximately **Fr = U / √(gD)**, with hydraulic depth D equal to area divided by surface width. In a wide rectangular reach D is the water depth. This is distinct from Manning's hydraulic radius.

At 10 cm depth the characteristic speed is about 0.99 m/s. At 40 cm it is about 1.98 m/s. Water travelling at 1.5 m/s is therefore supercritical in the first example and subcritical in the second. In the shallower example a long ripple cannot travel upstream against the current. In the deeper example it can. Tiny capillary ripples follow a different dispersion relation.

A hydraulic jump can form when fast, shallow flow is forced to slow and deepen, often by the water level below a chute. A mild transition can undulate. A stronger transition can produce a persistent roller, mixing and entrained air. A high local speed alone cannot place that roller. The downstream depth and geometry matter. The classic design curves refer to engineered channels. [US Bureau of Reclamation, Engineering Monograph 25](https://www.usbr.gov/tsc/techreferences/hydraulics_lab/pubs/EM/EM25.pdf) · [USACE treatment of downstream control](https://www.hec.usace.army.mil/software/hec-ras/documentation/HEC-RAS_Hydraulic_Reference_Manual_v6.5.pdf#page=222)

At the mouth, an opposing current can shorten and steepen incoming waves, redirect them or cause earlier breaking. Effects depend on wave period, direction and changes in the current. Strong blocking is a special case. A small creek should influence a limited part of the breaker. [Opposing currents and wave breaking](https://agupubs.onlinelibrary.wiley.com/doi/full/10.1029/2017JC013440)

**What to show** — Let the wetted outlet move up and down the bed as ocean level changes. Keep a connected channel through the exposed low-water path wherever freshwater still drains. Allow temporary backwater under incoming waves. Near a steep drop, distinguish a fixed line of breaking from bubbles leaving it and travelling into the pool.

## 6. What the Windward model actually does

Measured on 17 December. The [portable section test](../../Tests/Discharge.cpp) uses the v5 reference field, seed 1166, radius 512 m, relief 84 m, with 103 strips across each sampled cross-section and three stations per path segment. It excludes placed rock meshes, tides and rainfall for this table. Compile with RIVER_PROFILE defined to emit each station’s distance, grade, wet area, signed mean speed, fastest downstream strip and turn. The editor's separate 072-Stride log reported one rock candidate and a target 0.22997 m³/s at 685 fitting stations. These measurements describe the model. They do not measure pixel motion or identify the owner's exact standing position.

| Local channel fall per horizontal distance | Sample count | Median area | Median mean velocity | Median fastest strip |
|---|---:|---:|---:|---:|
| 2.5% to below 6% | 57 | 1.034 m² | 0.221 m/s | 0.318 m/s |
| 6% to below 12% | 207 | 1.000 m² | 0.230 m/s | 0.319 m/s |
| 12% to below 20% | 15 | 0.246 m² | 0.930 m/s | 1.449 m/s |
| 20% and steeper | 132 | 0.227 m² | 1.012 m/s | 1.727 m/s |

No sampled section fell below 2.5%. Each column is a separate median. These groups have different channel shapes and unequal lengths. They cannot isolate the causal effect of grade.

- The 411 sections ranged from 0.147 to 1.946 m². Mean absolute error in signed discharge was about 0.9%, with a peak of 6.7%. The full-rain target was 0.31045 m³/s under the current [runoff rule](../../Source/UnwrittenLands/CoastRunoff.h).
- At 11.89 m along the channel, the steepest sampled segment fell 49% and averaged 1.04 m/s. At 48.81 m, a narrower 31.1% segment averaged 1.57 m/s. At 179.40 m the broad section averaged only 0.119 m/s. At that last speed, one metre takes about 8.4 seconds.
- In a [controlled test](../../Tests/Current.cpp) with the same parabolic section and 0.65 m³/s discharge, grades of 2.5%, 12% and 28% gave peak speeds of 1.126, 1.285 and 1.422 m/s. The margins slowed. The stronger core largely redistributes the same water.
- [CoastDischarge.h](../../Source/UnwrittenLands/CoastDischarge.h) starts with a supply ceiling and reduces the whole reach to the most restrictive sampled section. Its pre-runoff speed limit is 1.975 m/s. [Creek.cpp](../../Source/UnwrittenLands/Creek.cpp) encodes signed velocity in two colour channels spanning roughly ±2 m/s. Raising the limit alone could clip velocity and change discharge for the entire river.
- The [river material](../../Tools/RiverMouth.py) blends short moving surface patterns. These lose their identity as they fade. A player may have no persistent object to follow through the bend. That remains a hypothesis until we track a visible feature and compare it with the local current.

## 7. What I recommend testing

1. **Measure before retuning.** On the same camera and weather, put timed surface tracers through a broad run, a chute, an S-bend, the boulder, both legs and the mouth. Record signed mean, local surface estimate and observed travel time separately. Repeat after rain.
2. **Let area change where the channel permits it.** Estimate depth from available discharge, cross-section and roughness. Allow local backwater upstream of a control. Reserve time-dependent shallow-water calculations for reaches where that approximation visibly fails. Keep the authoritative field reproducible across clients.
3. **Carry momentum through bends.** Compare successive cross-sections with an incoming velocity direction. Use the actual submerged bar and pool to steer it. Verify that two consecutive bends can put the fastest lane on different sides without an abrupt switch.
4. **Give the eye a reference.** Use sparse foam strands and floating debris that persist long enough to cross a reach. Hold pressure crests at obstacles, let the edges shed moving swirls, and fade the disturbance as cover deepens. Check both standing and walking upstream, downstream and across.
5. **Qualify the tradeoff.** Compare identical routes, native resolution and weather. Check conservation, clipping, visible crossings, shore continuity, CPU and GPU frame times, slowest frames and multiplayer agreement. A prettier surface with diverging gameplay velocity fails the comparison.

### A comparison that could disprove our assumptions

Keep incoming discharge, camera and lighting fixed for each pair. Compare at a settled water level in each run. These are predictions to check, not observations of Windward.

| Change one condition | Record | What would make us reconsider the model |
|---|---|---|
| Feed the same bend from a straight reach, then an opposing bend | Position of the fastest lane at entry, apex and exit | The lane switches banks with the sign of curvature regardless of how it entered |
| Raise a submerged bar in the path of the jet | Depth, signed discharge by strip and length of any reverse-flow patch | The jet travels through exposed ground, or the same back current appears with and without the bar |
| Exchange a smooth chute for a boulder staircase with the same drop | Travel time, local peak speed, pool depth and locations of breaking | The entire surface shows the same motion and the same whitewater |
| Raise the ocean at the outlet | Upstream water level, temporary storage and net volume leaving over several waves | Flow still drains at exactly the same speed through a submerged outlet under all conditions |

The leading decision is whether to change the depth and speed together in the broad runs. A global time multiplier would leave the bend bias, visual tracking problem and downstream controls unresolved. The measurements support a controlled comparison before choosing any new speed target.
