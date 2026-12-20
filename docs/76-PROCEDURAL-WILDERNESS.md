# 76 · A believable wilderness from any seed

**Research and integration guide for The Unwritten Lands · Unreal Engine 5.9 · 20 December 2026**

A player rounding a bend should be able to tell why the cliff ends here, why a spruce leans out over the water and why the opposite bank stays green. Turn around, approach from above, return in different weather or bring a second player. The same explanation should still work.

**Recommendation.** Generate the drainage network and rock structure together. Give the river enough vertical relief to expose that structure. Let water, wind, light, time and competition determine what can survive on the resulting surfaces. Use Unreal to show that world at changing levels of detail. Give every load-bearing feature an identity and a physical representation independent of the camera.

This is a synthesis of engine guidance, production accounts, research and project observations. Sections labelled **proposed** describe experiments. Numbers in worked examples and trial plans are design choices unless attributed. A published paper, a successful compile and a playable result answer different questions.

[Production lessons](#production-lessons) · [Generation](#generation) · [Landforms](#landforms) · [Cliffs](#cliffs) · [Waterfalls](#waterfalls) · [Mist](#mist) · [Ecosystems](#ecosystems) · [Surface and light](#surface-and-light) · [Unreal workflow](#unreal-workflow) · [Testing](#testing) · [Continuation prompts](#continuation-prompts)

## Starting evidence

| Evidence | What it establishes | What remains open |
|---|---|---|
| [Windows 165](STATUS.md#crest-spray-and-mist) | Published solo survey with free fall, a more continuous crest and wind-carried spray. A Windows visit to 17437 generated an 8.975 m fall and restored the character on exit. | Very tall drops, a linked pair, thicker suspended mist and network play are separate tests. |
| Development Editor control Valley162CC | The same bank, tree, pose and walk checks passed for 232, 204 and 17437. The 17437 hold captured 72 consecutive frames at a fixed 24 Hz simulation step. | Screenshot capture includes overhead. It cannot establish shipping frame time. |
| [Forest comparison](STATUS.md#free-fall-into-the-pool) | The six adult grove and six dependent understory signatures disagree between editor and packaged Windows despite matching counts. | Isolate the first differing input before treating cross-target regeneration as identical. |
| [Project descriptor](../UnwrittenLands.uproject) and [render configuration](../Config/DefaultEngine.ini) | Native procedural meshes, mesh distance field generation, virtual shadows and Lumen settings are present. | Check the active scalability tier, cooked shaders, GPU representations and actual runtime coverage. Enabling a setting alone proves none of those. |

The walking controls expose a practical gap. The [existing plunge fit](../Source/UnwrittenLands/UI/WayfinderII/SurveyPlunge.h) accepts heads between 3.8 and 12 m over a short run. The [original river model](../Source/UnwrittenLands/Verdant/Terra/ProvinceDrops.h) picks a single event per reach. A 60 m veil drawn over that bed would leave the river, player, shadows and map describing different places. Start with a new terrain recipe and keep the former recipe available for saved visits.

## Production lessons

| Published practice | Transfer to this project | Limit of the comparison |
|---|---|---|
| [Ubisoft's Far Cry 5 world generation talk](https://www.gdcvault.com/play/1025215/Procedural-World-Generation-of-Far) covers biome tools, terrain textures, freshwater networks and cliff rocks. | Let several generators consume the same terrain facts. A new gorge should change shore material, vegetation and cliff exposure together. | A production authoring pipeline does not by itself establish runtime generation for arbitrary seeds. |
| [Guerrilla's Horizon placement talk](https://www.guerrilla-games.com/read/gpu-based-procedural-placement-in-horizon-zero-dawn) describes generating surrounding detail on the GPU. | Reconstruct low-consequence ground cover locally from stable sites and a thin persistent state. | A player can hook a trunk or hide behind it. Such geometry needs a separate durable record. |
| [Sucker Punch's procedural grass talk](https://www.gdcvault.com/play/1027033/Advanced-Graphics-Summit-Procedural-Grass) treats large moving fields as a rendering problem. | Judge broad wind waves and silhouettes at travel speed before spending triangles on every blade. | A single grass solution cannot price a layered forest with translucent water behind it. |
| [Epic's Electric Dreams sample](https://www.unrealengine.com/electric-dreams-environment) and its [PCG assembly breakdown](https://dev.epicgames.com/documentation/unreal-engine/procedural-content-generation-in-electric-dreams) show reusable authored examples, point data and nested arrangements. | Store the relationships in a root fan, rock fracture or fallen branch cluster as an editable example. Vary and fit the parts to actual terrain. | Repeating a finished arrangement transfers recognizable composition as well as detail. Test for recurring outlines. |
| [Epic's Open World asset workflow](https://www.unrealengine.com/blog/creating-assets-for-open-world-demo) explains how photographs become source geometry. | Use rights-cleared reference sets, known scale and neutralized illumination to learn how edges chip, bark splits and material roughness changes. An original procedural generator can reproduce those statistical characteristics. | The photographs or demo meshes are unnecessary for generation. Check rights separately before importing or publishing any source asset. |

The useful division of labor is between **an artist specifying distributions and relationships** and **a generator resolving each instance**. Give a designer a strike direction range, plausible spacing between joints, a response curve for shoot survival and a pool shape family. No designer should have to place a waterfall, repair a coastline or paint each seed.

## Generation

### Proposed order of operations

```mermaid
flowchart TD
    S[Seed and versioned rules] --> R[Regional relief and rock structure]
    R --> D[Catchments, channels, lakes and outlets]
    D --> B[Valley floors, ravines, lips and pools]
    R --> B
    B --> G[Registered rock, soil, banks and water]
    G --> C[Light, wind exposure, drainage and spray history]
    C --> F[Forest cohorts and individual crowns]
    G --> F
    F --> H[Hollows, fallen wood, litter and habitats]
    G --> P[Walking, hooks, hulls and cameras]
    H --> P
    P --> E[Persistent changes]
    E --> U[Rebuild affected ground, habitats and routes]
```

Keep feedback explicit. Evaluate canopy shade from a completed stand, grow its next cohort, then publish both with one generation number. A camera crossing a grid edge must never trigger a new competition result.

| Pass | Input and output | Suggested scale for the first experiment | Reject or repair |
|---|---|---|---|
| Regional | Seed, uplift, resistant units, fracture families, prevailing exposure → ridges, basins, common sea level | Full watershed including tributaries and outlet | Isolated raised noise, incompatible borders, unclassified sinks |
| Drainage | Basin graph, catchment area, outlet and reach controls → descending stations and explicit standing water | Whole reach, refined around major slope changes | Uphill flow on a free reach, inconsistent joins, a lake with no defined storage or outlet behavior |
| Local terrain | Ground, reach and rock → static bed, banks, cliffs, wet triangles, support and open approach | Existing 1 m local ground where available, finer faces only at consequential breaks | Stretched metre grid, cracked seams, hidden walkable parent inside a replacement |
| Ecology | Stable ground, prior disturbance, water exposure and insolation → stand ages, clearings, stems and habitat candidates | Whole interacting neighborhood with a halo at least as large as the maximum influence | Truncated crown, duplicate root, future occupied path or zero-light understory everywhere |
| Presentation | Accepted sites, time and actual views → distance tiers, moving branches, droplets, surface response and sound | Spend detail by projected size and cost | Changed collision, moving identity, missing reflection or contact at a tier transition |
| Persistence | Generator revision, object identity, state transitions and time → replayable changes | Record only durable changes plus enough context to reproduce the original | Reapplying an event, dangling grip, different collision after reload |

**Determinism.** [Salmon and colleagues' counter-based sampling work](https://www.thesalmons.org/john/random123/papers/random123sc11.pdf#page=1) illustrates how indexed random values can be produced independently. Use the project's existing deterministic primitives where possible. Address each draw by stable inputs such as world, recipe, watershed, feature, local index and purpose. A chipped-edge draw should not change a tree's age. Evaluate multiple random draws in separate statements. Resolve ties by stable keys, process shared boundaries in a canonical order and compare full values before quantizing anything. A stable random stream cannot guarantee identical floating-point calculations across compilers.

**Tile borders.** Let neighboring tiles propose overlapping candidates inside a halo. Resolve competition using the same complete candidate set on both sides. Only the home tile publishes a winning object. Retain neighboring claims while visible geometry streams, including root cones, swept crowns, safe landing volumes and potential branches above the path. A candidate whose neighbor is still unknown remains pending. Generate in reverse order, parallel order and after eviction to catch hidden dependencies.

**Persistence.** Store a typed transition such as standing → uprooted → resting against named supports. The event carries the original tree ID, old and new transforms, cause, time, affected footprint and revision. Validate all changed contacts before publishing. In multiplayer the server accepts that transition and clients display it according to [Epic's authority model](https://dev.epicgames.com/documentation/en-us/unreal-engine/networking-overview-for-unreal-engine). Cosmetic particles can vary. A canoe-blocking log cannot. Restore from the old recipe and event history or use an explicit migration with a backup.

## Landforms

### Shape a drainage basin before detailing its slopes

[Génevaux et al., Terrain Generation Using Procedural Models Based on Hydrology](https://www.cs.purdue.edu/homes/bbenes/papers/Genevaux13ToG.pdf#page=6) construct terrain around a river network. [Cordonnier et al., Large Scale Terrain Generation from Tectonic Uplift and Fluvial Erosion](https://onlinelibrary.wiley.com/doi/abs/10.1111/cgf.12820) relate uplift to a stream graph through erosion. These methods give different kinds of control. A network makes relationships between sources, joins and downstream mouths easy to specify. An uplift field explains why a coarse landform survives in one part of a watershed and gives way elsewhere.

**Proposed hybrid.** Retain [ProvinceGround](../Source/UnwrittenLands/Verdant/Terra/ProvinceGround.h) as the owner. Draw one coarse structural field per province, including grain, strength contrasts and the direction and spacing of fractures. Let that field cross tile and river boundaries. Divide the basin into contributing areas. Set the sea and downstream control elevations first. Fit an upstream profile with explicit height budgets for falls, pools and ordinary reaches. Cut the banks and then check the resulting flow graph against the actual bed.

A simple screening relation is `incision tendency = K × A^m × S^n`, with positive contributing area A, downstream grade S and erodibility K. Use reference units and clamp extreme inputs. Calibrate exponents on representative landscapes. This ranks potential long-term incision. It does not give present discharge, the speed of a canoe or the erosion rate inside a plunge pool.

**Height budget example.** Suppose available relief is 143 m. Reserve 54 m for a high drop and 17 m and 14 m for a pair downstream. That leaves 58 m for the rest of the profile, including ordinary channel losses between the drops, confluences and the outlet. If the downstream levels require another 70 m, revise the sequence, valley length or catchment before committing. Never raise the downstream water to hide a mismatch. Apply this check separately to every tributary at its join.

### A landscape should change character before the palette changes

These are possible outcomes of continuous controls. Treat them as reference compositions for judging samples, never as a row of levels every seed must contain.

| Landscape | Cause to generate | What should be visible in a walk | Repetition to catch |
|---|---|---|---|
| High headwall | Resistant unit cut across steep relief with a small hanging catchment | Sheer skyline, broken shoulder, long fall and a shadowed recess below the lip | Uniform picket fence of vertical columns |
| Narrow stepped ravine | Two resisting thresholds separated by a short erodible reach | Brief horizontal reflection followed immediately by a second drop, offset walls and a glimpse upstream | One stretched ribbon or identical stairs |
| Broad wooded valley | Lower gradient, converging tributaries, deposition and deep soil | Winding banks, alternating open bars and forest, views that open and close while walking | Constant tree clearance and mirrored banks |
| Windward spur | Exposed crest and thin, discontinuous soil above a wet slope | Bare skyline, flagged crowns at the margin, dense regeneration downwind | The same mature forest scaled down uniformly |
| Sheltered basin | Real outlet sill or defined closed storage, long residence time | Still water, graded littoral edge and wet ground near inflows | Calling a swollen river or a splash pool a lake |
| Rocky headland | Persistent bedding intersected by repeated wave exposure | Promontory, notch, bench, isolated stack and occasional pocket beach | An unbroken sand strip following every contour |

[Olympic National Park's rain-shadow account](https://www.nps.gov/olym/planyourvisit/weather.htm) gives an example of large differences over a single mountain barrier. [The National Park Service's rocky coast guide](https://home.nps.gov/articles/rocky-coast-landforms.htm) identifies features shaped by differential erosion. Use those processes to connect the mountains to the coast. Derive long-term exposure by sampling upwind relief across several distances. Sample direct sun from local horizons separately. A gust changes the spray immediately while canopy composition changes over years.

A closed depression needs a decision. Fill a numerical pit or cut its outlet before deriving flow. Keep an intentional basin with an identified spill elevation and a connected wet footprint. Flood outward only through submerged edges from its source. Two low vertices on opposite sides of a ridge do not imply one body of water.

## Cliffs

**Start with the skyline.** From the opposite bank, render an untextured silhouette. A wall that still reads as a smooth slope needs geometry. At boot height, inspect the lower return, contact shadow, angular fragments and small benches. A sharp ridge can coexist with a rounded weathered shoulder.

[Yosemite's rockfall geology](https://www.nps.gov/yose/learn/nature/rockfall.htm) describes fractures, exfoliating slabs and release. [Modeling Rocky Scenery using Implicit Blocks](https://perso.liris.cnrs.fr/apeytavi/website/publication/hal-04360946/) models fractures and rock volumes. [Wegner et al.'s study of rockfall deposits](https://nhess.copernicus.org/articles/21/1159/2021/index.html) found that gravitational sorting did not appear at every site. These observations support an asymmetric generator with missing blocks, attached faces and interrupted debris. They do not justify making all geology resemble Yosemite.

### Proposed construction for a sharp wall

1. **Detect a band of relief.** Sample profiles across and along contours. Require a meaningful height difference over a narrow horizontal span and persistence along strike. Use local slope breaks to find top and toe. Exclude a single steep grid triangle on grass.
2. **Choose the structure.** Carry one bedding surface across both banks. An example datum is `q = z − (a x + b y)` in metres. Follow a band of q across the gorge while allowing different exposure and retreat on each side. Two sides need not have the same number of ledges.
3. **Fracture the volume.** Intersect a major joint family with a less frequent cross family. Vary lengths and termination. Preserve broad intact panels beside a recess. Remove some wedges and leave others backed by parent rock. Use local oblique returns to break continuous tiled planes. Avoid identical row spacing or a repeated zigzag.
4. **Choose the representation.** Keep the height field where one height per XY is sufficient. Where a line intersects hanging rock and the floor below, use closed mesh geometry. An additive buttress may overlap solid parent terrain internally. A navigable notch or cave requires replacement of the obstructing parent faces in rendering, collision and CPU queries together.
5. **Seat the toe.** Follow actual descent to a catch bench or a legal deposit. Test the whole support footprint and buried base, including the downhill corner. Give fragments the source rock's material and fracture family. Leave transport corridors and water clear unless the physical simulation accepts an obstruction.
6. **Publish one rock surface.** Verify boundary loops and winding, outward normals, nonzero areas, per-face identity, collision queries from both sides, camera clearance, underside clearance and approach. A deep fracture may be visually credible but too weak or inaccessible for a grapple. Leave strength to the contact system.

**Three scales of sharpness.** A skyline turn belongs in geometry visible from afar. A missing wedge or overhang affects shadows, occlusion and player contact. A millimetre-scale mineral split can live in normal and roughness maps. Split vertex normals at convincing joints, interpolate within weathered slabs and derive tangents from a stable nonparallel direction. Test slopes facing both signs of every axis. A universal tangent projected parallel to the face normal can collapse.

**Review by cause.** Inspect a grey material with hard lighting first. Then inspect world normal, depth, contact and final lit color. If a repeated highlight persists at a fixed texture offset through several adjacent faces, compare alternate projections or a fracture turn. If it moves with the sun, inspect lighting and shadow representation. Return to the original camera and move sideways. A single still can hide flat cards and repeated silhouettes.

## Waterfalls

### Where a drop belongs

A resistant ledge can sustain a lip. [Scheingross, Lamb and Fuller](https://pubmed.ncbi.nlm.nih.gov/30867607/) also produced waterfalls in initially homogeneous experimental bedrock through interactions between water, sediment and the eroding bed. Give some reaches irregular steps without painting a different rock type at every drop. [Scheingross and Lamb's plunge-pool model](https://lamb.caltech.edu/documents/19686/Scheingross_et_al-JGR_2017.pdf#page=13) connects pool erosion to sediment acting as both tool and cover. A worked stone bowl, a boulder-choked corner and a clear deep strike are more informative than a circular crater replicated at different scales.

**Proposed event model.** Store an ordered list of events on a continuous reach. Each event identifies an upstream control cross-section, lip, lower impact station, pool low point and recovery. Keep separate values for water level, bed height, wetted extent and available flow. A pool low point is a bed measurement. The sheet terminates at the water surface above it. If flow has not been simulated, mark the presentation as a static-stage approximation and leave downstream gameplay power unset.

| Variant | Geometric signature | Why it can fail |
|---|---|---|
| Ordinary plunge | Short brink, daylight behind the accelerating sheet, impact inside a broader lower reach | A leftover interpolated river triangle reinstates a ramp under the sheet. |
| High plunge | Tall, exposed wall, upper catchment visible from above, detached water with increasingly broken edges | A wider and brighter copy of a short sheet leaves metre-long texture features and an implausibly narrow landing test. |
| Two quick drops | Upper sheet hits a bowl, the surface spreads briefly, crosses another brink and falls again | One capped surface erases the second lip. A continuous ribbon bypasses the middle pool. A camera too close to the toe hides the first fall. |
| Cascade | Successive rock contacts, short separated jets and broken whitewater | Suppressing every slope in every river would remove genuine rapids. Classify each local transition before choosing a surface. |

### An integration experiment for the high country

Terra's proposed **CAT1** selector uses a separate physical identity for new generation. Event 0 targets a 45–65 m plunge. Events 1 and 2 target two 12–23 m drops downstream. The first step's recovery meets the next brink. The initial design reserves at least 13 m along the intervening reach and 12 m directly between impact and the next lip. These are prototype feasibility bounds, neither natural constants nor required characteristics of every river. The first tests should include the view upstream from the lower approach, an oblique profile and a view over the upper lip. Legacy survey saves must select their original algorithm.

**How to reproduce a plausible trajectory.** With horizontal velocity u, downward launch speed w and head H above a level receiving surface, the no-drag estimate is

```text
g = 9.81 m/s²
t = (sqrt(w² + 2 g H) − w) / g
x = u t
downward speed at contact = w + g t
```

For u = 2.4 m/s and w = 0, 9 m gives about 1.35 s and 3.25 m of travel. At 54 m the same launch gives 3.32 s and 7.96 m. A fixed 3 m downstream catchment would miss the second example. These estimates bound the initial search for a wet landing. They omit drag, breakup and wind. Use local release positions across the width, solve the first intersection with the actual receiving faces and reject any earlier solid-rock hit. If a shelf intercepts the jet, it needs a real contact or a different trajectory.

[Free-falling rectangular jet experiments](https://www.mdpi.com/2073-4441/13/11/1593) distinguish gravitational thinning from spreading as air enters the flow. With a known discharge Q and bulk speed v, `Q/v` gives the cross-sectional area of the water before accounting for voids. The apparent white envelope may grow wider while the liquid core thins. Animate thick and thin packets by **release time**. At each sample evaluate the source at `now − time of flight to sample`. Otherwise vertical stripes crawl or the entire fall pulses together.

### Keep the pool visible

- Clip each original surface triangle against the relevant brink planes once. Keep the upstream reach, middle pool and downstream surface separately indexed. Do not draw connecting slope triangles across the air gap.
- Share exact edge positions between the lip and the first sheet row. Change the tangent rapidly over the lip while retaining the initial horizontal velocity. Resolve the sheet's lower edge against the animated contact line. Any hidden overlap used to prevent a visible seam stays out of depth and energy calculations.
- Size the search volume around the entire flight and receiving footprint. Check every level of detail for positive wet depth, valid winding, adequate width, released spray and walkable bank. Increase sampling where projected curvature or surface motion needs it. Confirm all consumers use the actual row stride, including audio and diagnostics.
- Keep opaque bed and rock, the reflective pool, airborne water and foam separately inspectable. [Epic's Single Layer Water documentation](https://dev.epicgames.com/documentation/unreal-engine/single-layer-water-shading-model-in-unreal-engine) describes a composite after opaque lighting and before regular translucency. A horizontal bright strip could come from water normals, the background, reflection or a later layer. Disable one layer at a time with identical light and camera. Check final normals and pre-tonemap buffers before changing exposure.
- A connected [Unreal Water System](https://dev.epicgames.com/documentation/en-us/unreal-engine/water-system-in-unreal-engine) river, lake and ocean workflow is useful for authored reference scenes. The survey already owns generated surfaces. Introducing a second authoritative spline or bed requires explicit reconciliation with ground, collision, the water query and saves.

## Mist

### Build a plume from impacts

| Population | Motion and termination | Visible check |
|---|---|---|
| White churn | Contact line on the receiving triangles, spreads with local surface transport and fades at shore | Rings break around rocks. A dry gap interrupts the foam. |
| Large drops | Short arcs with strong fall-back, varying rebound angle and lifetime | Individual highlights emerge and return to the water. |
| Fine spray | Smaller glints, decelerating into the current air mass | A moving fringe catches light beyond the dense central splash. |
| Suspended mist | Overlapping translucent wisps advected by wind, sheltered by walls and gradually settling | A broken cloud hangs above the strike while the waterline and pool reflection remain readable. |
| Wet microclimate | A slower record of deposits, humidity, shade and drying | A damp crevice persists after the plume shifts. Vegetation does not appear when a particle touches rock. |

**Proposed first visual comparison.** Stagger lifetimes around 1.5–2.2 s for airborne wisps. Keep the recycle interval long enough or use overlapping generations. Vary lean, width and opacity by impact. Integrate a changing wind over the existing cloud. A later strike never teleports an earlier particle. Face fine glints toward the active eye while retaining world-space motion. Check corners against rock and pool as well as the center. Use a soft cut at occluders. Retire a hidden, stale or unsupported emission and wait for a real new release.

When tuning for 1280 × 720, start by looking for roughly a metre of loft on these short falls. Compare the fringe against dark rock and white water separately. A smooth circular patch with a dark gap below it is a failed result even if every particle counter passes. Check backlighting, an upwind view, a crosswind view, a sudden wind reversal, a hidden interval longer than one cycle, whole-pool glare and image stability at low frame rates.

**Local comparison.** Editor runs Valley162CC and CE kept the controls, 12 photos, three walks and 27 river and rock probes. The mist trial recorded peak heights of 1.77, 1.70 and 1.69 m in the first 48 observations. In the 17437 three-second hold the median absolute frame-to-frame change in the fixed impact window rose from 2.44 to 2.76 SDR luma codes. Use this as a motion measure. Judge appearance separately. The 204 view exposed detached round lobes. A follow-up pass in Valley162CG softened the edges, with peaks of 1.62, 1.60 and 1.67 m. A smaller bright tuft remains on 204. The candidate still needs a capture-free performance pass. The trial did not generate a new high or stepped river.

**Runtime options.** Keep the existing bounded mesh as a control. If Niagara is tested, compare a shared system per visible fall with an effect type budget against per-emitter instances. [Niagara scalability guidance](https://dev.epicgames.com/documentation/unreal-engine/scalability-and-best-practices-for-niagara) covers simulation and instance overhead. [The Niagara Baker](https://dev.epicgames.com/documentation/en-us/unreal-engine/niagara-flipbook-baker-quick-start-guide-in-unreal-engine) can turn an offline volume into a flipbook for a distant accent. Place and animate it from local impacts rather than storing a complete waterfall movie. [Epic's volumetric fog guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-fog-in-unreal-engine) explains why rapid light changes can leave temporal trails. Reserve volumetric treatment for supported hardware and verify moving views, overlapping alpha cost and a lower-cost fallback.
## Ecosystems

### Decide what can live here

Keep separate fields for long-term climate, current weather, seasonal soil storage, wind exposure, time since disturbance and the local light environment. Store units, range, sample space and time scale. Never deduce the age of a tree from mesh size. Growth in a suppressed location can remain small for decades.

[Data-driven Authoring of Large-scale Ecosystems](https://showcase.sit.uct.ac.za/event/showcase-2020/data-driven-authoring-of-large-scale-ecosystems28) separates canopy reconstruction and species distributions from the synthesis of understory. [Palubicki et al.](https://algorithmicbotany.org/papers/selforg.sig2009.html) show how competition for light and space influences individual branching. [Epic's procedural foliage example](https://dev.epicgames.com/documentation/unreal-engine/procedural-foliage-tool-in-unreal-engine) demonstrates overlap and shade rules. Use these at different scales.

1. **Climate.** Compare upwind ridge height with the local site. Combine moisture supply with drainage, distance to actual water, exposure and soil depth. Distinguish sunny dry walls, wind-scoured tops, shaded wet recesses, recent scars and deep alluvial soil.
2. **Stands.** Choose interacting cohorts from suitability, seed source and events such as an old blowdown. Keep clearings where geology or disturbance explains them. Compare neighboring patches before deciding their edges.
3. **Individual trees.** Sample directional light around each crown, available space and prevailing strain. Let lit side branches persist and extend. Suppress lower limbs that spent years shaded. Retain dead stubs where appropriate. A new gap changes future growth, not yesterday's trunk.
4. **Small plants.** Evaluate establishment separately from survival. A young plant needs a viable rooting pocket, moisture and light. A fully exposed rock cap, an active scour zone and a narrow crack under a ledge should not all get the same moss or ferns. Check the whole root disc and available headroom.
5. **Litter.** Start at a real canopy or fallen branch. Use prevailing drift, slope and traps. Split dry litter that gathers behind a log from material washed into the river. A one-off animated needle may disappear. A persistent accumulation requires a bounded mass or coverage history.
6. **Habitat.** Give wildlife actual feeding sites, chambers and escape routes. Test the rendered wood, simple collision and the full moving animal separately. A valid location on the ground does not prove an animal can reach it.

For the forest view, count occupied directions at crouch, eye and canopy heights in near, middle and far ranges. For example, a dense canopy with a clear 5–20 m eye band needs investigation of regeneration, light or missing geometry. Adding more distant adults can increase cost and deepen shade without closing the gap. Check both a wildlife corridor and an intentional clearing before changing density.

### Waterfall microclimate

The [Wells Gray field report](https://nrs.objectstore.gov.bc.ca/kuwyyf/darwyn_coxson_waterfall_spray_zones_living_lab_final_report_2023_c1f6b105c8.pdf#page=5) compares stations around spray zones with neighboring sites, including temperature, humidity and wetting duration. Use this as a study design. Do not transplant one site's microclimate to every seed.

**Proposed local model.** At intervals, test exposure to actual impacts and to advected mist separately. Block direct paths on rock. Let more diffuse humidity extend downwind with declining density. Track whether wetting and shade coincide. Averaging them independently can give a sunlit wet wall and a shaded dry wall the same score as a continuously damp sheltered wall.

```text
next storage = clamp(previous + rain retained + spray intercepted + seepage
                     − evaporation − drainage, 0, local capacity)
```

Use compatible units such as millimetres of retained water over each interval. Normalize to capacity only for a shader parameter. Keep shaded wet duration, frost potential and measured substrate loss separate. Never infer moss from visible foam. On a wind reversal, fine spray changes first. Darkening and drying follow, while the distribution of established plants changes slowly.

Sample five controls at the same time of day and discharge setting. Use the lip upstream, the windward toe, the opposite wall, a screened ledge and a downstream bank. Compare two wind directions and a dry interval, tracking direct hits, occluded intervals, storage and eventual plant suitability.

### One spruce, a whole life

The test of integration is whether one named procedural object can pass through these transitions without a substitute tree. Attach records to a stable tree ID and generation. Keep the original ID as ancestry if the object breaks into multiple pieces.

| Transition | Data the next system must receive | Disqualifying shortcut |
|---|---|---|
| Establishment near granite | Actual root supports, soil pockets, rock surface and flood envelope | Floating roots driven by decoration alone |
| Asymmetric growth | Crown clearance and directional growth history, including past gaps | Rotating a finished symmetric tree toward the camera |
| Moss from the falls | Retained wetting, shelter and a stable local substrate | A circular green decal around every drop |
| Squirrel shelter | Real aperture, contact stations, body sweep, assigned resident and return path | Reusing an unrelated hollow or an occupied log |
| Shadows across water | The same animated canopy, sun direction and receiving water | Duplicate procedural darkening on a lit receiver |
| Needles and broken twigs | The actual tip transform, release velocity, wind and first hit on rock, soil or water | Spawning the particle in the river because the tree is nearby |
| Grapple | Identified structural member, condition, load direction, grip and updated support | Treating a decorative branch as a rated anchor |
| Storm failure | Condition, root support, gust history, fall path, swept volume and event time | Swapping meshes through the player or keeping a stale anchor |
| Bridge and canoe obstruction | One resting pose, supports, walk surface and hull/rider clearance | Separate invisible bridge and boat blocker |
| Player winch | Current grip and line, load, supports, swept path, energy and safe stop | Translating the log visually while leaving collision behind |
| Decay and recruitment | Exposure, decay stage, supporting wood, persistent new plant IDs | An instant switch to uniformly mossy wood |

[The USDA Forest Service's discussion of nurse logs](https://www.fs.usda.gov/pnw/pubs/pnw_rn576.pdf#page=6) supports using fallen wood as a possible seedbed. Keep adjacent mineral soil as a control. A log can also remain dry, suspend above soil or fail to recruit anything.

**Current negative control.** On 204 the nearest measured candidate needle tip was still 2.26 m horizontally from the sampled wetted reach at rest. On 232 the gap was 3.46 m. On 17437 the tree belonged to a different reach. Test wind and the intervening bank from a real endpoint before claiming transfer. This is a useful result even when no needle reaches water.

## Surface and light

### Material rules that travel across seeds

- **Calibrate first.** Use [Epic's measured base-color guidance](https://dev.epicgames.com/documentation/unreal-engine/physically-based-materials-in-unreal-engine). Compare representative dry rock, wet rock, bark and leaf references under neutral illumination. Separate albedo from direct light, deep shadows and reflections. Treat dielectric rock as nonmetallic. Match the color space of source photographs and packed masks to their intended use.
- **Use three spatial frequencies.** Put bed thickness and faults in geometry. Put mineral bands and fracture staining in metre-scale coordinates tied to local geology. Put grit and pore detail in smaller filtered maps. Preserve a stable real-world scale across near and far material variants.
- **Avoid stretched walls.** Derive an orthonormal basis from the local face and strike. Use a second projection where a dominant axis changes, with correct normal reorientation. Inspect vertical faces, undercuts and the seam between smooth parent and hard geometry. UV edits have no effect on a shader that samples world positions.
- **Measure repeats.** Compare gradients in aligned wall crops after a one-tile translation and after a small lateral move. Break large coplanar spans structurally first. For surviving texture repeats compare a limited stochastic treatment against the same geometry. [Mikkelsen's real-time hex tiling](https://jcgt.org/published/0011/03/05/paper-lowres.pdf#page=4) describes an option for varying texture samples and handling orientation. Account for extra reads, blending, normal strength and distant shimmer. Do not randomize bedding independently on every triangle.
- **Apply wetness once.** [Lagarde's measured and modeled wet-surface discussion](https://seblagarde.wordpress.com/2013/03/19/water-drop-3a-physically-based-wet-surfaces/) explains why porous darkening and reflection response require different controls. Use a stone-dependent response to storage, retain visibly rough fissures and test grazing light. A low roughness value everywhere makes an entire canyon look varnished.
- **Budget the cache.** [Runtime virtual texturing](https://dev.epicgames.com/documentation/unreal-engine/runtime-virtual-texturing-in-unreal-engine) can amortize static terrain blending. Probe it on a stable substrate with moving wetness in a separate material input. Avoid continuously writing moving spray, leaves or animals to a cache intended for relatively static surfaces. Check invalidation after edits and inspect the first frames of a rapid return.

### Preserve relief in motion

Start with a locked camera, exposure, sun, wind and white balance. Capture unlit color, normals, depth, shadow and final color from the same location. Then rotate the sun to rake across the joints. Finally restore normal exposure adaptation and walk from bright water into shade. This distinguishes a structural problem from a highlight, exposure or fog problem.

[Sky Atmosphere](https://dev.epicgames.com/documentation/en-us/unreal-engine/sky-atmosphere-component-in-unreal-engine) supplies aerial perspective over large distances. Give the far ridge lower contrast without filling a nearby black fissure with the same opacity. A local mist source should follow its impact point and disappear when the stream dries.

[Lumen's technical guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine) describes its Surface Cache. Review coverage in the appropriate visualization, including the underside of a ledge. [Mesh distance fields](https://dev.epicgames.com/documentation/unreal-engine/mesh-distance-fields-in-unreal-engine) for static meshes are generated offline. Do not assume newly assembled procedural triangles automatically have the same distance-field representation. Move the bright water off screen and inspect whether indirect light and reflections persist. Use prebuilt rock pieces with known representations where necessary and check their alignment against the real contact surface.

[Virtual Shadow Maps](https://dev.epicgames.com/documentation/unreal-engine/virtual-shadow-maps-in-unreal-engine?application_version=5.9) can invalidate cached pages when foliage deforms. Check a still camera in calm and gusting conditions. Bound displacement accurately, reduce distant motion where defensible and keep contact shadows near the player. [Temporal Super Resolution](https://dev.epicgames.com/documentation/unreal-engine/temporal-super-resolution-in-unreal-engine) needs appropriate motion information. Compare moving leaves, crossed thin branches and translucent streaks against a higher-resolution reference before blaming missing art. Check fast pans and camera cuts.
## Unreal workflow

### Choose a representation per job

| UE5 tool | Good fit | Integration boundary |
|---|---|---|
| [Landscape](https://dev.epicgames.com/documentation/unreal-engine/landscape-technical-guide-in-unreal-engine) and [Edit Layers](https://dev.epicgames.com/documentation/unreal-engine/landscape-edit-layers-in-unreal-engine) | Broad reference terrain and a reversible designer workflow for ridge and valley studies | Each component has CPU cost and each section contributes draws. Do not require an editor sculpt pass per seed. Keep a separate mesh for overhangs. |
| [World Partition](https://dev.epicgames.com/documentation/unreal-engine/world-partition-in-unreal-engine) and [hierarchical PCG](https://dev.epicgames.com/documentation/unreal-engine/hierarchical-generation) | Streaming authored regions and evaluating rules at different spatial scales | Align cell ownership and coordinates with the world generator. Runtime objects still require explicit lifetime management. |
| [Runtime hierarchical generation](https://dev.epicgames.com/documentation/en-us/unreal-engine/runtime-hierarchical-generation) and [PCG graph nodes](https://dev.epicgames.com/documentation/unreal-engine/procedural-content-generation-framework-node-reference-in-unreal-engine) | Local realization near designated sources and designer-readable rules for density, bounds and variation | Set stable source IDs before graph operations. Inspect duplicates on cell borders. A player's physical reach may extend behind them or beyond a camera. |
| [PCG Biome Core](https://dev.epicgames.com/documentation/en-us/unreal-engine/procedural-content-generation-pcg-biome-core-and-sample-plugins-quick-start-guide-in-unreal-engine) | A reference experiment for editable biome and assembly rules | Epic labels the documented sample experimental. Keep a native fallback and prove cooked behavior before depending on it. |
| [GPU PCG](https://dev.epicgames.com/documentation/unreal-engine/using-pcg-with-gpu-processing-in-unreal-engine) | Disposable microdetail with high instance counts and no required CPU interrogation | Epic lists limitations for GPU-spawned instances including physics, collision and navigation. Keep trunks, ledges, animal shelters, grip points and route exclusions in the authoritative representation. |
| [ISM and HISM](https://dev.epicgames.com/documentation/en-us/unreal-engine/instanced-static-mesh-component-in-unreal-engine) | Repeated species or modules sharing meshes and materials | Compare per-instance variation and culling on target hardware. Keep a map between persistent object ID and current instance index. Rebuild that map after removals or compaction. |
| [Nanite](https://dev.epicgames.com/documentation/unreal-engine/nanite-technical-details) | Dense, opaque, prebuilt rock variants and selected foliage assets | Inspect overdraw and actual representation. Enabling Nanite for a source mesh does not establish support for arbitrary runtime procedural sections. Test thin masked leaves and distant silhouettes separately. |
| Native procedural mesh components | Unique, freshly generated lips, cut rock faces, custom sheet profiles and physical surveys | Bound game-thread creation and collision work. Confirm render, CPU, collision and materials after registration. Do not assume lighting or streaming parity with a cooked static mesh. |

### Proposed authoring path

**Author once.** Use versioned native Data Assets for rock response, ecological ranges, compatible species, water presentation and quality limits. A designer should be able to change one response curve, regenerate a new preview and see a diagnostic overlay identifying the selected rule and its inputs. Keep known recipes immutable for existing visits. Preserve authored overrides with explicit scope and priority.

**Generate anywhere.** Use one root seed and local coordinates. Keep one convention for metres in the simulation and centimetres in Unreal. Bind the world origin and transform once at each interface. In the present survey the presentation offset is 5,000 m in X. A point may share a UWorld with the home island yet belong to a different terrain and river. Sample the visit's own ground, water and time.

**Schedule around play.** Compute immutable geometry, climate samples and candidate lists on workers. Retain bounded batches. Create and register engine objects on the game thread under a time budget. Keep the former surface until the replacement has material, render and collision readiness. If the owner changes, cancel the job, discard unpublished samples and leave the old world usable. Compare the decoded render transforms to the intended contacts before granting tight clearances.

**Expose controls.** A useful artist preview can select a drainage basin, scrub time, turn the wind, freeze a stand at an age, show blocked light paths, display wet depth and isolate roughness. These are design recommendations. They must use the same underlying data as play. Changing exposure must never regenerate a forest. Changing a material should not invalidate a physical ticket unless it also changes support.

### Performance is part of realism

Objects appearing late, a frozen canopy during a turn and a second of hitching on a river reveal can spoil the scene even if the still looks good.

1. Record build, platform, GPU, resolution, screen percentage, upscaler, frame cap, weather, seed, path and warm/cold state. Separate editor from packaged results. At 60 fps the entire frame is 16.67 ms. At 30 fps it is 33.33 ms. [Epic's Lumen budgets](https://dev.epicgames.com/documentation/unreal-engine/lumen-performance-guide-for-unreal-engine) are examples at specific platform and resolution targets. They are not measurements of this game.
2. Capture a timing-only run without photography, per-particle logs or GPU readbacks. Inspect frame, game thread, render thread, GPU and stalls with [Timing Insights](https://dev.epicgames.com/documentation/unreal-engine/timing-insights-in-unreal-engine). Compare median, p95, p99, maximum and long-frame count. Parallel thread durations do not add linearly.
3. Repeat with views toward the mist, away from it and across the forest. Increase one factor at a time. For mist compare translucent screen coverage and overdraw at fixed particle count. For trees compare shadow invalidations and masked overdraw at fixed visible stems. Count LOD transitions, collision bodies and actor registrations.
4. Track peak committed memory, resident GPU budget and texture demand separately. [Epic's streaming metrics](https://dev.epicgames.com/documentation/unreal-engine/texture-streaming-metrics-in-unreal-engine) distinguish pools and actual demand. Check a cold arrival, quick camera reversal, cancellation and repeated return. Account for simultaneous copies of a draft and its registered geometry.
5. Reduce distant decoration, redundant updates and screen coverage first. Preserve contact geometry, the visible skyline, major shadow relationships and near-field root placement. Compare a low setting with the highest setting at the same feet. The traversable world must be the same.

## Testing

### Show that the generator produces variety

[Smith and Whitehead's expressive range analysis](https://www.pcgworkshop.com/archive/smith2010analyzing.pdf#page=1) evaluates what a generator tends to produce and where it leaves gaps. Use paired distributions and representative walks. A large number of different seed values says little about perceptual diversity.

**Proposed initial sample.** Keep 232, 204 and 17437 as controls. Predeclare 32 additional distinct seeds for development and reserve a separate set of 16 for a blind review after parameters freeze. Use inexpensive field checks on every seed. Select the medians, both tails and failures for native inspection. Report attempts, timeouts, fallbacks, rejected routes and the denominators. Never quietly replace a failed seed with a prettier one.

| Pair to plot | What to measure | Warning sign |
|---|---|---|
| Relief × valley width | Elevation p95 minus p05 over fixed windows, then left-to-right span at a stated height above the channel | Every high valley has the same width or every lowland is flat |
| Cliff height × exposed area | Connected triangles with grade above a fixed diagnostic threshold, marked separately for overhangs, plus visible solid angle from trail | Tall walls that are buried, invisible or identical in profile |
| Fall height × spacing | Event head, direct and along-channel gap to next lip, wet pool depth and occluded fraction | All rivers have the same drop count, run, head or landing plan |
| Canopy × eye-level cover | Upward blocked fraction and horizontal occupied bearings at several ranges | Dense roof over uniformly empty ground, or a continuous hedge |
| Moisture × substrate | Shaded wet duration, dry-out time, actual exposed surface, plant cover and bare fraction | Moss rings, vegetation inside solid rock, unchanged banks after wind reversal |
| Traversal × beauty | Bank clearance, accessible viewpoints, visible fraction of both drops and return success | Only a flying camera ever sees the feature |

Measure at matched scales. For a height field, slope angle is `atan(sqrt((dz/dx)^2 + (dz/dy)^2))`. For 3D rock, use geometric triangle normals and area independently of smoothed shading. One diagnostic can bin faces above 70° from horizontal. Count downward normals separately. Exclude buried faces from visible coverage. An abundance of steep triangles can still be one repeated pattern.

**Blind review.** Randomize the seed order and hide labels. Give reviewers a short approach, a pause and a turn with unchanged lens and lighting. Ask which landscape they recall, what natural process they infer, and where the next safe path goes. Repeat under different light. A strong result keeps the geography recognizable while the mood changes. Record misidentifications and the common feature that caused them.

### Integration matrix

| Run | Hold fixed | Vary | Required evidence |
|---|---|---|---|
| Old world replay | Original version and saved viewpoint | Restart, stream out and back, reverse tile order | Original terrain, IDs, contact, visit restore and no silent migration |
| New high drop | Event and ground | Above, profile, base and distance | No connecting ramp, contact on real pool, no clipping, body can approach and leave |
| Pair | Catchment, both levels and event IDs | Upper and lower viewpoints | Individually verified landings, wet connecting bowl and visible second brink |
| Weather | Same camera, stand and water | Calm, crosswind, reversal, rain then clearing | Mist deflection, sheltered dry reference, gradual drying and unchanged roots |
| Real interaction | One spruce ID | Hook, storm, crossing, hull, line and decay as available | Same geometry and state across consumers. Mark unavailable actions NOT RUN. |
| Performance | Same build and route | Cold and warm, quality tiers | Frame distributions, cache, memory and tested feature costs |
| Co-op | Same seed, recipe and event log | Two independent viewpoints, late join and reconnection | Matching authoritative objects and contacts. Solo success cannot pass this row. |

For the existing [three-bank route](../Tests/WayfinderII/PlungeWalk.md), compare equal apertures and unchanged player inputs. Check all 12 poses, walk exits, wet faces, timing of releases and the actual lit image. Add a separate upward tilt for a tall fall. An 83° horizontal lens at 16:9 covers only about 53° vertically, so a 61° top-to-bottom view cannot fit without stepping back, changing the lens or panning. Retain the original camera as a control.

**Priority order.** First fix the slope, channel and silhouette. Next qualify both impacts, mist and landing. Then integrate climate, fracture deposits, forest edges and individual trees. Revisit sound, wildlife and physical interactions on that same accepted world. Run each change alone and in the combined build. Use the project's [Verdant qualification](51-VERDANT-QUALIFICATION.md) and [Verdant II checks](59-VERDANT-II-QUALIFICATION.md) for promotion.

## Continuation prompts

Use the shared [Verdant integration agreement](58-VERDANT-II-INTEGRATION.md) and [existing assignments](61-VERDANT-II-ADDENDA.md). Continue from the latest accepted work. Each group owns its implementation and evidence. Core integrates, runs Unreal, manages the build and publishes. Return a scoped revision, prerequisites, reproducible comparison, known failure, rollback and next useful test. Mark research, synthetic evidence, native measurements and playable outcomes separately.

### V1 Terra

Read [landforms](#landforms). Generate differing relief, valley widths, headwalls and coastlines from persistent rock and catchment structure. Show a complete elevation budget, downstream drainage, confluence levels and spill paths. In the high-drop trial prove the upper catchment, two distinct lower lips and the wet bowl. Include low-relief and no-fall controls. Test both approach events, terrain variation and an unseen seed where the preferred site fails.

### V2 Arbor

Read [ecosystems](#ecosystems). Compare the same spruce lineage on a wind-scoured ridge, a lit river opening and a sheltered stand. Report which buds or branches change, why they change and which trunk and habitat contacts stay fixed. Check all distance tiers and wind extremes, including a negative example on a different reach. Measure crown shape from the bank and the reverse approach.

### V3 Biosphere

Read [ecosystems](#ecosystems). Test slope, seed source, light and disturbance against the same adult roster. Compare occupied bearings at three heights along a trail and one exposed ledge. Preserve real clearings. Bind the exact approach event into occupancy checks. Return a missed opportunity and a correct rejection alongside the improved stand.

### V4 Aesthetica

Read [waterfalls](#waterfalls). Demonstrate an ordinary free plunge, a tall drop and a closely linked pair. Use independently measured wet contacts and an unbroken intermediate surface. Compare edge breakup in time, water normals and material repetition. Include the side view, the upstream tilt and a control with the surface layers isolated. Keep the old 24-row route reproducible.

### V5 Ecoregions

Read [landforms](#landforms). Separate long-term upwind relief, directional sun, soil storage and disturbance. Compare windward and leeward sites of similar elevation. Prove the transition at a boundary and over time. Report how many candidate sites change ecological suitability and how many survive competition. Leave lake claims out without measured basin margins.

### V6 Relics

Read [cliffs](#cliffs). Demonstrate a tall, irregular, jointed rock face beyond the waterfall corridor. Show the parent structure in profile, exposed area, a missing wedge and a physically plausible toe. Verify the underside, camera and clearance. Preserve old supports and reject floating fragments. Report an inland holdout where the generator correctly leaves the face bare.

### V7 Zephyr

Read [mist](#mist). Compare sustained mist and intermittent floating spray against the original impacts. Use a dark wall, bright water, wind reversal and a return after a hidden cycle. Eliminate detached discs and patterned crosshatching. Measure rise, offset, retirement, temporal continuity and overlap independently. Keep each stepped impact tied to its own receiving pool.

### Living Landscape

Read [surface and light](#surface-and-light). Make exposed caps, shaded ledges and debris toes distinguishable from the same connected stone. Separate stable substrate, fines, local occlusion, direct wetting and slow drying. Inspect registered faces and the actual shader inputs. Include a dry control, a sheltered control and bare stone. Preserve the ground recipe and camera.

### Living Wilds

Read [ecosystems](#ecosystems). Use the same signed cliff, water and tree contacts for wildlife habitat tests. Compare a reachable refuge and a tempting inaccessible cavity. Show approach, occupancy, player interruption and exit through the actual swept space. Test silhouette and cover separately. Do not introduce an animal just to fill a barren landscape.

### Radiance

Read [surface and light](#surface-and-light). Compare the same wall, falling veil and pool in locked exposure, then low-angle sun and a normal walk into shade. Separate geometry, normals, reflected light, mist and sky. Identify any missing indirect-light or shadow representation and propose a bounded control preserving the ordinary weather and camera.

### Optimization

Read [testing](#testing). Use the integrated seed, pose, event and weather controls. Propose a matched cold and warm measurement separating generation, registration, collision, shadow invalidations, translucency, memory and re-entry. Identify one player-visible bottleneck and its least destructive remedy. Preserve the same accepted bodies, offscreen readiness and rollback.

## Reading the evidence

Sources are linked where their findings are used. Production talks describe shipped workflows or sample projects. They do not demonstrate performance here. The geomorphology and ecology studies have specific field or laboratory conditions. They motivate relationships, controls and negative tests. They do not supply exact tuning values for these fictional watersheds. Epic's online documentation can change. Recheck feature availability, target platform support and experimental flags against the installed engine before enabling a new dependency.

A successful build should let a player identify a place by its landforms, rediscover it from another direction and predict where the water and wildlife might go next. That is the standard the tests are intended to protect.
