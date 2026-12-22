# Living ground and engineering

[Earthworks](README.md) · [Terrain](Terrain.md) · [Materials](Materials.md) · [Field tests](Field-Tests.md)

## Watch a trail appear

A walk from a cabin to the dock should gradually leave a trace. Track effective pressure, repetitions, wheel paths, moisture, substrate, vegetation and elapsed time in bounded surface patches. Decay by ecological time. A camera, an idle foot or a high frame rate must never count as more traffic.

| Observed use | Response to look for |
| --- | --- |
| First crossing | Bent stems, shuffled leaves, fresh prints in mud or snow |
| Regular foot traffic | Thinner understory, gaps in litter and a narrow bare strip along the actual route |
| Sustained use | Compacted earth, worn corners and widening around puddles or obstacles |
| Loaded carts | Two local wheel tracks, ruts on susceptible wet ground and pooling where drainage is poor |
| Maintained path | Raked margins, added gravel, stone or planks, ditch and culvert. Vegetation can soften edges. |
| Years of disuse | Litter, grasses, then appropriate understory and saplings where conditions allow. Buried paving and deliberate earth cuts retain their history. |

Test two parallel routes on comparable ground, one used and one left alone. Pause traffic, introduce rain, then winter and spring. Compare active, abandoned and maintained segments. Track disturbance beyond the visible camera. Aging foliage and displaced mineral mass are different quantities. Ecological recovery cannot erase a cellar, invent soil, undo a road or refill a quarry without a source.

## A freshly cut bank

Use geological contacts, fracture directions, moisture and root distribution to produce exposed surfaces. A stream cut can reveal lenses of gravel under loam. A quarry should read as broken stone at arm's length and as part of the same ridge from across the lake. Blend new faces into the surrounding world with consistent scale, orientation, roughness, wet edges, shadows, drainage stains and contact detail. Give freshly cut soil time to weather.

Follow the [Lantern Hollow visual target](https://github.com/Kgray44/The-Unwritten-Lands/pull/96). Reuse licensed rocks, plants, ground scans and prop assets where suitable. An asset must have a plan for cutting, exposing, moving or replacing it. Keep matched visual and physical bounds. Preserve a recognizable boulder across the transition. Avoid a hidden intact cliff inside an excavated room.

- **At the tool** show irregular chips, cohesive clods, collecting mud, fine tine marks and stones rolling to a resting place. Keep dust brief, brighter in low sun and reduced in rain. Preserve the accessible view.
- **At walking distance** ground plants, stones, deadwood, roots, exposed banks and gravel in actual contact. Remove or transplant plants whose substrate was taken. Keep unaffected individuals stable. Re-evaluate burrow entrances and habitat. Give wildlife a safe exit.
- **At a distance** preserve changed silhouettes, openings, waterlines and shadows through detail transitions. Test a sunlit cut against shaded forest, a bright cave opening viewed from within and wet soil at dusk. Listen for the shift between open air and a chamber.
- **Reject** obvious grid steps, uniformly rounded rock, stretched or repeating textures, floating roots or boulders, grass through bare cuts, glowing seams, stale distant mountains, blocked holes and repeated hitches on each swing.

## Support and failure

Expose relevant roots when digging beside a tree. Compare remaining attachment, root spread, soil, lean and wind. On the protected setting, show the endangered area and suggest a smaller cut. With consequences enabled, progressive loss of anchorage can tilt and topple the tree. Hand off one persistent trunk and any recoverable parts to the existing tree and material systems. Never spawn a duplicate tree on reentry.

| Situation | Response and useful intervention |
| --- | --- |
| Dry loose sand at a steep edge | Redistribute toward a stable slope, conserve moved sand and leave a visible toe. Cut benches or use a retaining wall. |
| Moist clay or a saturated bank | Temporary cohesion and softening depend on condition. Give signs before a slump. Drain, terrace or reinforce. |
| Tunnel below fractured rock | Check spans, roof thickness, discontinuities and loads. Add timber sets, rock bolts or lining. Leave the surface above intact when supported. |
| Foundations or anchors above a proposed cut | Recheck pads, posts, loaded ropes, pipes, cables and adjacent builds. Underpin, move or deliberately detach through the owning system. |
| Exposed slope after clearing | Rain can mobilize sediment. Plant cover, build gabions, add culverts or intercept runoff. |
| Filled road or terrace | Added compaction changes height, permeability and support. Check drainage, embankment edges and structural interfaces. |

Use bounded local stability models with documented approximations. Major destructive failures are optional. Preserve protected places and other players' work by default. Forecast affected regions, offer remediation and stop unsafe operations when consequences cannot be resolved. Never entomb a player, silently destroy an assembly or duplicate equipment through rescue. Advanced stability is game simulation, with no claim of real-world structural prediction.

## A stream, an inlet and a pond

[Confluence](../33-CONFLUENCE.md) and Core Hydrology own water. Coordinate with [Stillwater](https://github.com/Kgray44/The-Unwritten-Lands/pull/94) for pond, lake and outlet identity. Earthworks proposes changed bed elevations, cavities, wetted boundaries, permeability and connection geometry. Let the water owner accept the change, compute fluxes and return a consistent new state.

1. Excavate a depression beside a stream. With no rain, seepage or connection it stays dry. Deepening it increases capacity. It does not create water.
2. Leave a lip of earth between channel and pond. Cut a high notch first. If the stream lies below its sill, nothing flows. Lower the sill under the upstream level and watch the inlet wet progressively. The diversion reduces available downstream flow.
3. Raise a bank or place an island. Displaced water goes into available storage or exits through reachable paths. A spillway controls overflow. Track downstream consequences before approving the last cut.
4. Block the inlet. Inflow stops unless an alternative exists. Test infiltration on porous ground against a compacted clay liner, seepage below a water table, evaporation and rain. An open drain needs an outlet and a sufficient gradient.
5. Build a small impoundment, route a mill race and then open a breach on a disposable test site. Rising upstream storage, restricted flow, overtopping, drawdown and a downstream pulse should agree with the finite supply. Preserve boats, moorings and occupied homes.
6. Follow sediment from an eroding bank to transport, deposition or a measured exit. Check water level, changing bed, mud, wetland plants, reflected light, splashes, sound, floating leaves and petal drift against the accepted state.

Keep a control-volume account for each interval. Final storage equals initial storage plus inflow, precipitation and groundwater contributions less outflow, evaporation, infiltration and withdrawals. Name the boundary. Internal transfers cancel when summed over connected regions. Record residuals, the solver tolerance and time step. Moving a bed changes capacity. Resolve displaced water without counting the geometry as inflow. Track sediment separately by constituent and dry mass.

Use detailed nearby flow where helpful and conservative storage and reach transfers at distance. Retain unprocessed time during bounded catch-up. Validate a quiet interval against a continuously observed run and reconcile both sides of a streamed boundary. Large disturbances need a resolved transition or an honest pending state. A prettier water surface cannot pass a storage test.

Extend the same rules to artificial waterfalls, irrigation, locks, aqueducts, canals, ponds, reservoirs, harbor dredging, boat channels and artificial islands. Test an underground stream below a dry floor, a sealed cellar below pond level and the same cellar after breaking into the pond.

### Engineering example · a hillside turbine

Divert a measured flow through a channel to a forebay, penstock and turbine, then discharge the same water into a tailrace. For **20 m net head**, **0.050 m³/s** and **75% combined efficiency**, the illustrative result is **1,000 × 9.81 × 0.050 × 20 × 0.75 = 7,357.5 W**, about **7.36 kW**. In one minute the turbine passes 3 m³. A finite reservoir must supply it. If 20 m is gross head, deduct losses before applying this example. Recompute as flow or level falls. Closing the valve stops sustained output. No perpetual power from circulating the same water uphill.

## Machines worth inventing

[Ingenuity](../45-PHYSICAL-ENGINEERING.md) owns parts, drive trains, power, lines and machine dynamics. Earthworks resolves the swept tool contact, resisting substrate, displaced quantities and newly exposed surface. A decorative bucket animation cannot authorize an excavation.

| Equipment | Work the player should be able to accomplish |
| --- | --- |
| Hand winch and bucket, dragline, cable shovel | Lift material out of a shaft, reach across a cut or excavate by rope |
| Hydraulic excavator, front-end loader | Cut a precise trench, load a truck and tip material into a hopper |
| Bulldozer, grader, roller | Push fill, form a crown, finish a cross slope and compact a road |
| Dump truck, conveyor | Carry measured batches to a site and keep material in transit during a stoppage |
| Trencher, tunnel boring machine | Hold a channel profile or bore a passage with clearance, support and spoil removal |
| Dredger | Deepen a berth and deliver wet sediment to a receiving site |
| Rock crusher | Transform feedstock into measured aggregate grades and fines |

A player-built excavator selects chassis, track geometry, counterweight, boom and arm lengths, bucket geometry, cylinder dimensions, pump displacement, pressure limit and motor power. Derive ideal cylinder force from pressure difference and effective area, speed from flow and area, and required hydraulic power from pressure drop and flow. Apply linkage leverage, losses, relief, traction, working angle, soil resistance, bucket capacity and tipping moments about the support edge. Account for carried water and material. Lifting force alone cannot guarantee stability.

Compare a short reach with a long reach and repeat with a counterweight. Show a stall, slip or tip where enabled, followed by a safe recovery retaining the load or recording a spill. Test a blocked conveyor and a crusher with no output space. Stop upstream work before losing material. Keep hand tools and assisted landscaping viable throughout.
