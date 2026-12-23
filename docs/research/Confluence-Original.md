# Confluence · Original hydrology proposal

Historical reference from [#45](https://github.com/Kgray44/The-Unwritten-Lands/pull/45). The [current water guide](../33-CONFLUENCE.md) governs implementation. The original number 30 now belongs to the Art of Discovery. Earlier scope limits and launch instructions below are historical.

## docs/30-CONFLUENCE.md

### 30 · Confluence — connected hydrology and physical water

Status: owner-authorized design direction, 2026-12-17, following the Genesis Confluence addendum. This governs incremental water development, not a claim that a dynamic solver or engineering gameplay already ships. Read [water foundations](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/06-WATER.md), [river physics evidence](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/research/RIVER-PHYSICS.md), [environment](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/15-ENVIRONMENTAL-SIMULATION.md), [game feel](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/19-GAME-DESIGN-FEEL.md), [architecture](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/07-ARCHITECTURE.md), [Living Lens](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/27-LIVING-LENS.md), [realization](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/28-VISIBILITY-AND-REALIZATION.md) and [qualification](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/26-PERFORMANCE-QUALIFICATION.md). Core owns integration and packaging under [AGENTS](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/AGENTS.md).

#### Purpose and boundaries

Water should feel like a continuous part of a real landscape: visible material travels through currents, pressure crests stand near obstructions, rainfall alters connected waters, and the sea interacts with river mouths. In future, players can survey and construct functioning hydraulic infrastructure whose outputs derive from physical state. Make ordinary exploration beautiful now; do not make engineering, survival or maintenance compulsory.

Use hybrid multiresolution models, not full-world three-dimensional CFD. Prefer a simple model with measured accuracy and excellent perceptual results to sophistication without evidence. Preserve the existing Gerstner, shared water query, native water materials, continuous limb interaction, wetness and bounded surface transport unless a qualified replacement earns promotion. The owner authorizes physical-model experiments beyond the previous rate hold, not arbitrary speed multipliers or immediate full engineering gameplay. Existing saves, recipe identity, playable checkpoints and owner-authored assets remain protected.

#### Baseline and known limitations

The December 17 research measured 411 Windward cross-sections on v5 seed 1166. Median signed mean speeds for 2.5–6%, 6–12%, 12–20% and ≥20% grade bins were 0.221, 0.230, 0.930 and 1.012 m/s. These unequal groups differ in geometry and do not isolate slope. The broad cited slow section averaged 0.119 m/s. The report documents about 0.9% mean absolute discharge error and 6.7% maximum in its portable fixture, excluding placed rocks, tides and rain. The existing model fits signed flux including returning eddies but limits the whole reach according to the most restrictive sampled section. The pre-runoff magnitude cap is 1.975 m/s and material velocity encoding spans approximately ±2 m/s per component. Local curvature favors the outside in multiple terms; independent incoming momentum history is absent.

Relevant sources: [CoastDischarge](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/Source/UnwrittenLands/CoastDischarge.h), [CoastCurrent](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/Source/UnwrittenLands/CoastCurrent.h), [Creek](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/Source/UnwrittenLands/Creek.cpp), [StreamFoam](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/Source/UnwrittenLands/StreamFoam.cpp). Build 076's documented editor trial used up to 48 local four-quad clusters, midpoint integration, independent randomness and dry/solid retirement. It recorded 5,838/5,838 direction-consistent intervals and longest sampled displacement 4.998 m over 6.73 s. Matched brightness evidence supports visible movement, not physical accuracy of all trajectories. Prior continuous leg wakes passed 3,574 wet intervals. Owner-supplied execution report described 076 packaged and 077 wetness reuse underway; confirm live receipts/current sources before asserting present status. See [STATUS](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/STATUS.md). Native sustained performance and external network qualification remain separate from deterministic editor evidence.

#### Layered architecture and authority

| Layer | Data and responsibility | Candidate work strategy |
|---|---|---|
| Watershed | Catchments, sources, sinks, rainfall/runoff, soil storage | Coarse and event-driven |
| Water network | Stable body/reach/node IDs, topology, volume, boundary flux | Authoritative connected graph |
| Reach hydraulics | Cross-section geometry, stage, depth, roughness, discharge, momentum | Steady/quasi-steady or 1D unsteady |
| Dynamic regions | Local bed, wet/dry state, depth and horizontal momentum | Sparse conservative 2D solver where justified |
| Waves | Swell, dispersion, wave phase, pressure crests, ripples | Analytic or bounded spectral/local state |
| Surface transport | Foam, bubbles, debris, turbulence indicators | Bounded advection; cosmetic where appropriate |
| Optics | Absorption/scattering, reflection/refraction, caustics | Visible native materials/tiles/pixels |
| Environment | Weather forcing, immersion, sound, wet soil, clothing | Shared environment queries |
| Geology | Drainage, scour, bars and deposits, slow terrain deltas | Generation-time first; event-driven later |
| Structures | Open-channel ports, gates, reservoirs, pressure and power ports | Authoritative graph/local boundaries |
| Realization | Scheduling, streaming, LOD, memory and budget | Living Lens shared scheduler; no competing governor |

Define ownership, units, input/output schemas, error bounds, lifecycle, persistence and dependencies per layer. Keep the smallest suitable native Unreal implementation; use immutable data snapshots for jobs, native editor controls, stable keys and explicit thread ownership.

##### Shared water sample

Evolve WaterAt/CreekAt compatibly. Canonical hydraulic math uses SI; convert explicitly at the Unreal boundary (cm, cm/s). Define world/body/reach identity, sample time, wet/valid flags, bed elevation, mean stage, instantaneous surface, mean and instantaneous depth, signed horizontal depth-mean flow, estimated surface transport velocity, wave-induced orbital motion, surface normal, discharge where defined (section rather than arbitrary point), roughness, turbulence/aeration proxies, wetness and approximation/quality flags. Distinguish wave phase speed, material transport and gameplay velocity. Never invent an unavailable quantity.

Persistent state is server-owned: topology, volume/stage, boundary conditions, structure edits, world version and time. Derive transient cosmetic fields locally. Version hydraulic recipes and dynamic-state schema where justified; existing saves remain on compatible models until explicit migration. Persist enough state to reconstruct flows after reload; do not serialize every bubble. Support standalone without services.

#### Hydraulic model selection

Mass balance per reach/control volume: dV/dt = sum(Q_in) - sum(Q_out) + sources - sinks. Signed Q is the integral of normal velocity over wet cross-section; Q = A U for the mean. A restriction must allow physically consistent adjustment of area, stage, storage, momentum and outflow instead of silently throttling all source water. Record mass residual, wet/dry thresholds and units.

Start with stage-area/storage curves, roughness, Manning normal depth (U ≈ R^(2/3) sqrt(S_f)/n under steady uniform assumptions), gradually varied flow and stage-discharge controls. Distinguish bed, water-surface and friction slopes. Compare inexpensive reach momentum transport and 1D Saint-Venant formulations for unsteady cases. Handle downstream backwater, sources, tributaries and settling; avoid forcing normal depth through critical transitions. Retain baseline comparison switch.

Carry upstream direction, momentum and lateral jet location through successive cross-sections. Use actual bed/bar geometry, depth, width changes and roughness, not a universal outside-bank or fixed study-derived lag rule. Test straight-to-bend, opposing S-bends, bars, expanding and narrowing sections, pools and return lanes. Distinguish cross-stream secondary circulation from upstream recirculation.

Prototype sparse shallow-water patches only where simpler models visibly fail or affect gameplay. Candidate state (h, hu, hv), hydrostatic pressure, gravity/topography, friction, sources and boundary flux. Compare conservative finite-volume, well-balanced, positivity-preserving schemes, wet/dry handling, stable friction and adaptive CFL-limited timesteps. For explicit 2D methods use the chosen solver's multidimensional stability bound involving |u|+sqrt(gh), |v|+sqrt(gh) and cell spacing. Couple coarse/fine boundaries via consistent flux and storage; activation, sleeping, migration and retirement cannot create water or change gameplay truth. Compare CPU vs GPU only with evidence; no ordinary synchronous GPU readback. Heightfields cannot resolve overturning jets, deep vertical circulation or airborne waterfalls; use labeled specialized approximations.

Hydraulic depth D=A/top width and Fr=U/sqrt(gD) inform wave travel and critical flow. Hydraulic jumps require upstream and downstream conditions, not speed alone. Compare a smooth chute against rough boulders at matched head/discharge. For obstacles use submergence, pressure rise, shoulders, wake separation, sheltered recirculation and relative motion of immersed actors. Avoid identical foam on deeply submerged and exposed rocks. Use spatial indexing and bounded local influence.

#### Surface, coast and rendering

- Retain analytical ocean waves; separate low-frequency displacement, wave normals, capillary detail and transport. Finite-depth dispersion omega²=gk tanh(kh); optional FFT cascades are isolated experiments, not delivery gates.
- Couple river mouth with downstream ocean stage/current and locally opposing waves, including backwater/reversal, shoaling, breaking and low-water drainage. Maintain shared elevation/depth continuity and avoid seams. Limit a small creek's influence appropriately.
- Generate signed flow fields from hydraulic state; compare vertex precision, packed or floating-point textures and tiled fields. Measure quantization, clipping, interpolation, bandwidth, memory and shader cost before replacing ±2 m/s encoding. Do not let shading invent contrary flow.
- Advect foam/debris with surface velocity; allow stretch, rotation, aeration, dissipation and shedding. Standing crests are not advected particles; ripple fronts propagate relative to water. Use separate budgets for surface flecks, rain, spray, impacts and mist. Maintain paths through camera turns and slow frames. Compare shared environmental samples, spatial queries, persistent buffers/batched updates, GPU instancing or advection textures when measured useful.
- Preserve animated boot/leg contact and dry-bank cleanup. Use relative water/limb velocity and pose-consistent intersection with depth-dependent effects. Clothing/hair and sound consume shared state.
- Native Single Layer Water where suitable: depth/path-length dependent absorption (T=exp(-sigma_a d)), scattering/turbidity, Fresnel, reflection/refraction, filtered normals and inexpensive caustics. Aeration and sediment are distinct from arbitrary whiteness. Preserve clear shallows and underwater readability. Fix broad white limb trails, repeating dots/streaks, excessive glare, checkerboards and shimmer through motion comparisons.
- Waterfalls and cascades may use coherent falling sheets, depth-dependent ribbons, local plunge-pool turbulence and bounded spray; no volumetric simulation for every drop.

#### Adaptive water fidelity

Follow Living Lens O11; Confluence supplies hydraulic dependencies and water-specific consumers, not a separate governor. Rendering uses visibility, projected size, distance, frustum, conservative occlusion and measured demand. Physical relevance uses connected topology, player/structure interest, changing conditions, boundary travel and safety independently of camera. Offscreen gates still affect downstream wheels. Gameplay samples never depend on cosmetic LOD.

Candidate rates for experiments only: regional sources 0.1–1 Hz; network 1–5 Hz; active reaches 5–15 Hz or on demand; dynamic patches 15–60 Hz with required internal stability substeps; cosmetic tracers 15–60 Hz with interpolation; render at display cadence. These are neither performance targets nor solver timestep guarantees. Choose from error bounds, CFL, responsiveness and profiling.

Use sparse tiles, shared coarse fallback, conservative seams, hysteresis, predictive prefetch, event wakeup and analytically maintained dormant state where valid. Preserve phase/time and flux through cuts, teleports, fast motion and multiple distant players. Preserve reflections, indirect visibility and physical readiness per O11. Bound jobs, bytes, queues, allocations and submission cost. No unbounded tile caches or per-particle network traffic. Clients may choose different detail but must agree on physical fields and structures. No silent quality downgrade.

#### Future physics-based engineering contract

Gameplay vision is in [19](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/19-GAME-DESIGN-FEEL.md). Define simulation seams now; production construction is later.

A hydraulic component has a stable ID, permissions, geometry, typed ports, controllable settings, state, limits and conserved transfers. Open-channel ports exchange discharge and stage/head; pressurized conduit ports exchange pressure/head and flow; mechanical ports torque and angular speed; electrical ports voltage/current. Head includes elevation, pressure and velocity terms as applicable; losses reduce available head. Hydraulic power P=rho*g*Q*H*eta; mechanical P=tau*omega; electrical P=V*I (DC or appropriate real-power definition). Enforce efficiency in [0,1], storage and energy balance, capacity, backflow, loss and load limits. Never create energy independently of available water or count the same extraction twice. Pumps consume power; gravity-fed aqueducts obey available head. No claim of engineering-grade precision.

Future components: dams/embankments, reservoirs, gates/spillways, channels/aqueducts, junctions, irrigation outlets, culverts, penstocks/pipes, pumps, waterwheels/turbines, shafts/gears, generators and loads. Boats and buoyant objects sample physical water. Prototype a gate or controlled boundary in a fixture now if useful, not a complete construction/inventory/economy system. Preserve versioned region deltas, safe rollback and co-op permissions.

#### Geology and environment

Generate drainage, tributaries, channels, scour pools, roughness, gravel bars, sediment sorting and floodplain shapes coherently at generation time. Explore slow/event-driven sediment and bank evolution later only when useful, including structure-induced changes. Bound mutation and collision readiness; use stable recipe versions and explicit migration; never silently erase a home. Weather supplies spatial/time rainfall, runoff forcing and wind; hydrology owns storage and flow. Wetness has documented semantics and is not a replacement for volume balance.

#### Verification and qualification

Use analytic solutions or trusted references where possible; choose explicit tolerances before evaluation. Pin historical fixtures and verify current code independently.

| Fixture | Required evidence |
|---|---|
| Uniform channel, contraction, expansion, pool | Signed Q, depth, stage, velocity, continuity residual |
| Lake at rest on uneven bed, wet/dry front | Nonnegative h, no spurious motion, volume residual |
| Barrier/gate fill, controlled drain, tributary | In/out/source balance, storage, downstream response |
| Straight, S-bend, opposing bend, bar | Momentum history, signed lanes, fastest-core position |
| Exposed/submerged boulder, two legs standing/turning | Pressure crest vs advected tracers, solid/dry retirement, depth/pose response |
| Chute, staircase, jump, waterfall | Fr and boundaries, stable transitions, justified approximations |
| Estuary, tide/runoff, Five Faces | Connected drainage, wave-current seams, matched motion and color |
| Long session, variable frame rates, cuts | Phase continuity, trajectory magnitude, finite state, activation/hysteresis |
| Host/client, distant players, late join, save/reload | Authoritative topology/fields within declared error; no view dependence |
| Low/high fidelity, offscreen connected region | Conserved volume/flux across transitions, no physical or visual discontinuity |

Use direction AND displacement magnitude against independent transport references, matched optical controls with projection/aspect-ratio checks, and actual repeatable play. Track numerical error, solver stability, clipping, source digests, fixed seed/time/route, materials and configuration. Label local PIE, separate process, packaged, external co-op and owner acceptance independently. PASS/FAIL/NOT RUN; no test weakening.

Instrument hydraulic generation, updates, active cells/reaches, substeps, boundary work, query counts/cost/cache, foam/rain, mesh/uploads, allocations, CPU/game/render threads, GPU water/refraction/reflection, RAM/VRAM, network bytes, activation latency and long-session growth. Report frame-time p50/p95/p99/max and relevant 1% low definitions. Compare matched native resolution, quality, hardware power/thermal state, warmup and workload; separate tracing, screenshots, startup, shader compilation and unrelated character/vegetation costs. Establish measured budgets with Core and O11, not invented speedups or fixed ms promises. Preserve negative results and fallback.

#### Delivery workstreams

| ID | Scope | Promotion evidence |
|---|---|---|
| C0 Baseline/contracts | Live audit, reference fixtures, schemas and ownership | Reproducible baseline, limits and interfaces |
| C1 Observable water | Foam/wetness optimization, wake optics, instrumentation | Independent visual paths and timing |
| C2 Reach hydraulics | Supply, depth, storage, roughness, momentum, encoding | Conservation, bend and boundary comparisons |
| C3 Local dynamics | Sparse solver, obstacles, controlled barrier, wet/dry | Stable tests and coarse/fine continuity |
| C4 Surface fidelity | Rapids, falls, optics, wave/current coupling | Matched motion and cost |
| C5 Adaptive water | O11 scheduler, LOD, interpolation, relevance | Seamless activation, no view-dependent authority |
| C6 Connected qualification | Network, saves, weather, scalability, long sessions | Scoped native/packaged/network evidence |
| C7 Engineering foundations | Ports and minimal test boundary/load interfaces | Conserved test flows and head/power; gameplay future |

Overlapping scoped workstreams, not a serial gate to ordinary world releases. Core owns interfaces, integration, maps/binary assets and packaging; Fidelity handles optics/rendered comparisons; Living Horizon resource/realization qualification; Embodiment physical presence; Wayfinder instruments. No independent worker or duplicate locks. Maintain player priority, four-slot limit, ≥30 GiB reserves or stricter owner policy, verified fallback, independent refinement and STATUS evidence. If delegation capacity is unavailable follow existing fallback. Continue unrelated Genesis slices.

#### Research and licensing

Use [river physics review](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/research/RIVER-PHYSICS.md) for field observations, USGS discharge, HEC-RAS shallow-water references and fixture limits. Study [GPU Gems: Effective Water Simulation from Physical Models](https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-1-effective-water-simulation-physical-models), Alex Vlachos' SIGGRAPH 2010 Water Flow in Portal 2 (see [Advances in Real-Time Rendering 2010](https://advances.realtimerendering.com/s2010/)), Chentanez and Müller's *Real-time Simulation of Large Bodies of Water with Small Scale Details* and *Real-Time Eulerian Water Simulation Using a Restricted Tall Cell Grid*, [Epic Single Layer Water](https://dev.epicgames.com/documentation/en-us/unreal-engine/single-layer-water-shading-model-in-unreal-engine) and [Epic Water System](https://dev.epicgames.com/documentation/en-us/unreal-engine/water-system-in-unreal-engine). Compare applicability, errors, integration effort, cost and licensing before adoption. Research inspiration is not permission to copy restricted code/assets. Verify installed engine APIs.

## AGENTS.md

- [Confluence](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/30-CONFLUENCE.md) is the owner-authorized connected-water workstream within Genesis, coordinated with Living Horizon O11, Fidelity, Embodiment and Wayfinder. Advance C0–C7 incrementally while preserving qualified water, physical authority, saves, resource limits and ordinary playable delivery. Full hydraulic construction gameplay remains future; isolated interface/solver fixtures may proceed now. Core remains sole integration and packaging authority.

## README.md

| [30 · Confluence](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/30-CONFLUENCE.md) | Connected hydrology, adaptive water, physical surface fidelity and future water engineering |

Confluence C0–C7 is a parallel design and implementation direction, not a claim of completed dynamic hydraulics. Future optional engineering will connect actual flow, head, storage and energy conversion to player-built channels, aqueducts, dams and machines. [Gameplay direction](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/19-GAME-DESIGN-FEEL.md#physics-based-water-engineering--optional-future-gameplay) and [river evidence](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/research/RIVER-PHYSICS.md) describe the intent and current limitations.

## docs/06-WATER.md

#### Confluence expansion (2026-12-17)

[Confluence](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/30-CONFLUENCE.md) governs connected hydrology, reach-scale storage and momentum, selective shallow-water patches, surface transport, adaptive realization and future hydraulic engineering. W0–W5 below remain the ocean progression; qualified implementations and rollback controls are preserved. See [river evidence](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/research/RIVER-PHYSICS.md). The owner has authorized physically motivated candidate comparisons, not arbitrary global velocity changes. Distinguish depth-mean flow, surface transport, wave phase and orbital velocity; preserve authoritative queries independently of visual LOD.

## docs/07-ARCHITECTURE.md

Water: profile, simulation/query interface and render adapter. [Confluence](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/30-CONFLUENCE.md) extends this boundary into a versioned connected watershed/reach graph, authoritative storage and momentum, selective dynamic regions and derived cosmetic fields. Hydrology owns physical flow/stage; weather supplies forcing; renderer and Wayfinder consume queries; Living Lens schedules realization without camera-dependent hydraulic authority.
Energy networks modeled as graph of typed ports (mechanical torque/speed, electrical voltage/current, fluid pressure/flow). Component parameters in Data Assets; simulation timestep and units explicit; server authority; visual animations derive from solved state. Mechanical power P=torque*angular velocity, electrical P=V*I, hydraulic P=pressure difference*flow, losses and limits approximate but internally consistent. Start with simple power source/load, shafts and gear ratios before complex solving; premade assemblies for casual players. Construction uses stable replicated entity IDs, snap rules, ownership/permissions and saves; optional social actions require mutual acceptance. Confluence C7 may prototype minimal hydraulic ports and controlled boundaries in isolated fixtures during Genesis; full player construction and machinery remain future gameplay. Open-channel stage/discharge ports and pressurized pressure/flow ports remain distinct but connectable; account for head, storage, losses, backflow and energy conversion. See [gameplay](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/19-GAME-DESIGN-FEEL.md#physics-based-water-engineering--optional-future-gameplay) and [Confluence](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/30-CONFLUENCE.md).

## docs/09-ROADMAP.md

#### Parallel hydrology milestones

[Confluence C0–C7](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/30-CONFLUENCE.md) advances observable water, reach hydraulics, localized dynamics, surface fidelity, O11 adaptive realization, connected qualification and future engineering interfaces alongside Genesis. Core owns integration; no independent package worker or dependency on the entire campaign for ordinary releases. Full construction/engineering remains a later increment. For Age of Mechanisms, begin with one physically functioning water-control or power conversion loop; expand to channels, dams, aqueducts, pumps, power networks and irrigation as foundations qualify.

0.0.8 Age of Mechanisms: optional physics-based water control and power; begin with a functioning channel/gate or waterwheel, then shaft, gears and loads. Available discharge/head and losses constrain output; premade assemblies support casual play. Larger hydraulic works and electrical systems follow as qualified.

## docs/15-ENVIRONMENTAL-SIMULATION.md

#### Connected hydrology

[Confluence](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/30-CONFLUENCE.md) consumes spatial rainfall, wind, exposure, runoff forcing and shared time. Weather owns forcing; hydrology owns connected water storage, stage, signed flow and hydraulic responses. Soil wetness, water rise and cosmetic rain impacts have distinct meanings; use documented source/sink terms rather than treating every wetness change as discharge. Water-dependent clothing, vegetation, sound and instruments read consistent samples. Distant connected reaches must respond to consequential changes even when no camera sees them. Render cadence and local spray/foam budgets remain independent.

## docs/19-GAME-DESIGN-FEEL.md

#### Physics-based water engineering — optional, future gameplay

[Confluence](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/30-CONFLUENCE.md) defines the physical water foundations. Engineering is an optional creative pursuit and a reason to explore, not a mandatory technology tree. The world offers real opportunities: a ravine has usable head, a broad slow river may carry significant discharge, a sheltered cove offers boat access, and rainfall or a downstream obstruction changes what is possible.

**Discover → survey → design → build → observe → refine.** Walk the land, measure elevations, depths, current and discharge with accessible instruments, compare sites, sketch a route, place a modular structure and watch water actually respond. Wayfinder may show a simple available head/flow/power estimate and optional flow arrows; advanced players can inspect cross sections, stage, flow balance, losses, shaft speed and load. Clearly label estimates, actual simulation outputs and unavailable values. No permanent HUD or exposed private seed.

| Future activity | Meaningful physical outcome |
|---|---|
| Divert a stream into a hand-built channel or aqueduct | Route water within available head; deliver finite discharge to a garden, settlement or machine |
| Build a dam, reservoir, sluice or spillway | Store water, raise upstream stage, control releases and overflow |
| Construct culverts and penstocks | Convey water through terrain or to a lower machine using appropriate open-channel or pressurized models |
| Irrigate fields or split a water supply | Allocate finite water among branches; downstream users see the effects |
| Install a waterwheel or turbine | Convert available flow and head (or calibrated kinetic extraction for current-driven wheels) into bounded mechanical power |
| Connect shafts, gears, pumps and generators | Transmit torque/speed, lift water at an energy cost, or supply electrical loads; losses and capacity matter |
| Restore a ruined mill or develop a shared home | Discover infrastructure and make it useful; keep a persistent record of player work |

No automatic power merely because a machine touches a water material. Usable hydraulic power is approximately rho*g*Q*H*eta, with model-appropriate head, flow and efficiency. A machine with insufficient head/flow or excessive load slows or cannot meet demand. An undershot wheel need not be treated as an ideal head turbine. Closing a gate can cause storage/backwater and reduce downstream supply; pumps consume energy, reservoirs empty and outlets share available water. Keep models internally consistent but accessible, not certified engineering software.

Support premade assemblies and clear placement previews for casual players, with optional detailed construction/instrumentation for enthusiasts. Show predicted direction, blocked paths, plausible level changes and estimated capacity before committing edits. Offer understandable feedback for dry channels, leaks/overflow, reversed flow, insufficient head and overload; avoid mandatory upkeep or punishing timers. Structural safety/failure, erosion and flooding gameplay are later decisions, not permission for destructive world changes. Persist shared structures and water state with ownership, co-op permissions, preview/confirmation and undo or repair where appropriate. Upstream and downstream players share physical outcomes even out of view. Visual presets cannot change production or construction feasibility.

Example future journey: two explorers survey a hillside spring, route a gravity aqueduct to their home, construct a controlled storage pond and run water through a wheel to power a workshop. They observe changes after rain, tune a gate, and later choose to connect a generator or pump. They can also simply picnic beside the stream; engineering is never required.

**Scope boundary:** Confluence C7 prepares interfaces and controlled fixtures now. Full building tools, inventories, crafting, structural failure, economy, power grids, advanced pressurized machinery, agriculture and boat gameplay remain future scoped increments. The first engineering slice should be one small comprehensible mechanism or controlled channel connected to authoritative water, not an entire industrial simulator.

## docs/28-VISIBILITY-AND-REALIZATION.md

| Ocean/river | Analytic wave clock, connected hydraulic volume/flux/stage/momentum, canonical terrain/query | Multi-resolution visual surface, foam, reflection, local impacts; no camera-dependent WaterAt/FloorAt; [Confluence](https://github.com/Kgray44/The-Unwritten-Lands/blob/afb21163079405bb75e324cebeb13abfecd5cc1d/docs/30-CONFLUENCE.md) uses hydraulic dependency closure and conservative coarse/fine transitions independent of view |
