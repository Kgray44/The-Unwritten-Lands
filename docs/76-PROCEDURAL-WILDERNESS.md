# 76 · A believable wilderness from any seed

**Research and integration guide for The Unwritten Lands · Unreal Engine 5.9 · 20 December 2026**

A player rounding a bend should be able to tell why the cliff ends here, why a spruce leans out over the water and why the opposite bank stays green. Turn around, approach from above, return in different weather or bring a second player. The same explanation should still work.

**Recommendation.** Generate the drainage network and rock structure together. Give the river enough vertical relief to expose that structure. Let water, wind, light, time and competition determine what can survive on the resulting surfaces. Use Unreal to show that world at changing levels of detail. Give every load-bearing feature an identity and a physical representation independent of the camera.

This is a synthesis of engine guidance, production accounts, research and project observations. Sections labelled **proposed** describe experiments. Numbers in worked examples and trial plans are design choices unless attributed. A published paper, a successful compile and a playable result answer different questions.

[Production lessons](#production-lessons) · [Generation](#generation) · [Landforms](#landforms) · [Cliffs](#cliffs) · [Waterfalls](#waterfalls) · [Mist](#mist) · [Ecosystems](#ecosystems) · [Surface and light](#surface-and-light) · [Unreal workflow](#unreal-workflow) · [Testing](#testing) · [Continuation prompts](#continuation-prompts)

**Field studies · proposed additions, 20 December.** Start with [one continuous walk](#one-continuous-walk) or use the symptom below. The common test is whether players can predict what lies around the bend from what they have already seen and heard.

| What the player notices | First comparison |
|---|---|
| Different seeds produce familiar hills with the same waterfall | [Valley history](#valley-history) · match the outlet and change the former ice extent |
| The big fall looks stretched or passes through a shelf | [High fall geometry](#high-fall-geometry) · separate launch, curvature and collision |
| Diverting a stream leaves every waterfall running at full strength | [Water and useful power](#water-and-useful-power) · follow a pulse from the catchment to the return pipe |
| The forest looks empty or every trunk has the same neighbors | [Forest history](#forest-history) · compare a sheltered stand with survivors, gaps and fallen crowns |
| Branches look sharp until the player moves | [Field references](#field-references) and [motion and sound](#motion-and-sound) · repeat the camera path, isolate one moving layer |
| The view changes after a reload or stutters on a turn | [Identity and cost](#identity-and-cost) · compare one object across targets, then time a cold return |

## Starting evidence

| Evidence | What it establishes | What remains open |
|---|---|---|
| [Windows 165](STATUS.md#crest-spray-and-mist) | Published solo survey with free fall, a more continuous crest and wind-carried spray. A Windows visit to 17437 generated an 8.975 m fall and restored the character on exit. | Very tall drops, a linked pair, thicker suspended mist and network play are separate tests. |
| Development Editor control Valley162CC | The same bank, tree, pose and walk checks passed for 232, 204 and 17437. The 17437 hold captured 72 consecutive frames at a fixed 24 Hz simulation step. | Screenshot capture includes overhead. It cannot establish shipping frame time. |
| [Forest comparison](STATUS.md#free-fall-into-the-pool) | The six adult grove and six dependent understory signatures disagree between editor and packaged Windows despite matching counts. | Isolate the first differing input before treating cross-target regeneration as identical. |
| [Project descriptor](../UnwrittenLands.uproject) and [render configuration](../Config/DefaultEngine.ini) | Native procedural meshes, mesh distance field generation, virtual shadows and Lumen settings are present. | Check the active scalability tier, cooked shaders, GPU representations and actual runtime coverage. Enabling a setting alone proves none of those. |

The walking controls expose a practical gap. The [existing plunge fit](../Source/UnwrittenLands/UI/WayfinderII/SurveyPlunge.h) accepts heads between 3.8 and 12 m over a short run. The [original river model](../Source/UnwrittenLands/Verdant/Terra/ProvinceDrops.h) picks a single event per reach. A 60 m veil drawn over that bed would leave the river, player, shadows and map describing different places. Start with a new terrain recipe and keep the former recipe available for saved visits.

**Evidence boundary for the field studies.** At [3b9b9b7e](https://github.com/Kgray44/The-Unwritten-Lands/commit/3b9b9b7ec7eda0174a1212c27b5420553cb1f925), [rolling mist](STATUS.md#mist-over-the-pool) had passed the three standalone editor walks. The packaged comparison for that revision, timing without captures and co-op remained open. [The bank visit](STATUS.md#on-foot-at-the-riverbank-spruce) demonstrates a character visit and return. Its shortcuts cannot establish continuous traversal from the start grove. All new comparisons and numerical fixtures below are proposals or calculations. None is a new Unreal measurement.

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

## Visual realization across seeds

[Lantern Hollow](135-LANTERN-HOLLOW.md) governs visual results for every seed. Resolve stable landform and habitat decisions first. Fit compatible asset families to strata, joints, transported debris, wetness and recruitment. Compare identical geography with a second art palette, then repeat on another seed. Check that changing the locally available art leaves gameplay unchanged.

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

## Valley history

### A tributary above a much older floor

The [National Park Service description of hanging valleys](https://www.nps.gov/articles/ushapedvalleysfjordshangingvalleys.htm) explains a useful source of tall waterfalls. A large glacier can carve a deeper trough than a small tributary glacier. When the ice retreats, a stream approaching the main valley may run out of floor. [Cordonnier and colleagues](https://pubs.cs.uct.ac.za/id/eprint/1581/) model glacial erosion across multiple time scales, including debris from cliffs. The following experiment approximates the resulting shapes from a former ice footprint. It makes no claim to simulate ice mechanics.

**Proposed Terra comparison.** Start from one coarse basin, fixed sea level, resistant units, upstream drainage areas and outlet. Make two new previews with separate recipe IDs. Preserve the existing survey recipe. Use the river-only preview as the control. On the second preview, record past ice extent, thickness proxy, axis and tributary junctions. Let that axis differ from the modern stream.

1. Sample cross-sections normal to the former ice path. Give the trunk a broad floor, steep shoulders and occasional overdeepened basins. Blend the floor width and shoulder height along the path. Preserve spurs that lie outside the ice footprint. A mirrored U repeated at every station fails the profile review.
2. At each former junction, measure both floors in a common datum. Let a perched tributary retain a broad upper valley behind its lip. Allocate the descent to intact bedrock, steps or a long incised gully according to local resistance and subsequent retreat. A high floor difference supplies potential relief. Check actual water levels again before assigning a drop.
3. Recompute drainage on the modified bed. Give an overdeepened basin a sill, connected area by elevation and an outlet or explicit closed storage. A [tarn](https://www.nps.gov/articles/tarns.htm) is plausible in a cirque. A low spot on the slope with no enclosing rim should drain. Keep former ice extent separate from the present snow line.
4. Let a younger river cut a narrow channel into the wide floor. Allow one wall to carry fans below gullies while the other meets deep water or exposed bedrock. Refit every channel join, wet contact and route on the final surface. Never preserve a test viewpoint by filling the gorge underneath it.

**Read the result on foot.** From below, look for an upper valley whose floor ends above the main river. From above, trace the small catchment back into the hills. Descend along a viable spur or record the lack of a route. Sample width at 5 m and 25 m above the local floor on both previews, wall asymmetry, tributary relief and the fraction of the floor occupied by the modern river. Report missing intersections where a wall is too low. Keep at least one deep trough whose tributary has already cut down and one upland without a lake.

### Other histories leave different evidence

| Origin and source | Proposed generator operation | What should survive a change of viewpoint |
|---|---|---|
| Mobile alluvial channel · [Paris et al.](https://aparis69.github.io/public_html/projects/paris2023_Meanders.html) | Migrate a low-gradient centerline within its sediment belt over coarse historical steps. Limit displacement at resistant banks. On a cutoff, retain the abandoned path and recompute water connections. | From ground level the old bend reads as a swale, a wet remnant or a separate pond according to its sill. A dry crescent has no active river current. |
| Cooled igneous unit · [NPS columnar jointing](https://www.nps.gov/subjects/volcanoes/columnar-jointing.htm) | Assign a cooling surface within one mapped unit. Orient long joints roughly normal to it, vary fracture spacing and remove sections where the river undercuts the face. | The joint direction turns with a curved cooling front. Adjacent unrelated stone keeps its own structure. Avoid a canyon made entirely of identical hexagons. |
| Soluble rock · [NPS karst landscapes](https://www.nps.gov/subjects/caves/karst-landscapes.htm) | As a separate trial, connect a losing reach to subsurface storage and a spring. Follow bedrock boundaries. Keep water transfer independent of whether a cave can be entered. | Flow lost upstream is accounted for at storage and discharge. A sink is never a silent deletion of water. A visible cave requires an actual open interior and collision. |
| Large wood in mountain channels · [Ryan et al.](https://www.fs.usda.gov/rm/pubs_other/rmrs_2014_ryan_s001.pdf) | Check whether a lodged trunk can retain a sediment wedge. Preserve source, support, deposit and downstream transport separately. | A suspended trunk can block a rider while admitting most water. A buried one can form a step. The Colorado field sites do not set a universal log density. |

For an abandoned bend, save the old bed **before** smoothing the new bank. Flood both from connected sources at low and high stage. Check that the dry neck separates the waters at low stage, that any reconnection crosses the measured sill, and that grass, drift lines and bank deposits respond to inundation history. Reject a cutoff that skips a tributary or creates a second copy of the outgoing flux. Run this pass during generation first. Live migration under an occupied bridge is a separate problem.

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

## High fall geometry

**Why the existing controls matter.** In the [survey implementation at the research baseline](https://github.com/Kgray44/The-Unwritten-Lands/blob/3b9b9b7ec7eda0174a1212c27b5420553cb1f925/Source/UnwrittenLands/UI/WayfinderII/SurveyPlunge.h#L104-L165), Throw sets a forward distance from the local run and the cross-stream position. Air travels that distance over a gravity-derived time. The fit accepts a run strictly between 1.9 and 4 m and head strictly between 3.8 and 12 m. The [terrain pass](https://github.com/Kgray44/The-Unwritten-Lands/blob/3b9b9b7ec7eda0174a1212c27b5420553cb1f925/Source/UnwrittenLands/Verdant/Terra/ProvinceDrops.h#L47-L65) records one drop for each reach. Raising a limit alone would let the implied horizontal speed fall as the drop grows at fixed throw.

### Three different sampling problems

For a horizontal release without drag, equal time intervals give downward displacement `zᵢ = H(i/N)²`. With N intervals the final vertical increment is `H(2N−1)/N²`. The largest **vertical deviation from the straight chord at the same time** within an interval is only `g Δt²/8 = H/(4N²)`. This follows by subtracting the quadratic trajectory from the line between its endpoints and evaluating the midpoint. Both numbers matter.

| Head | Flight at zero initial downward speed | Travel at 2.4 m/s | Last descent with 24 intervals | Maximum chord deviation |
|---|---:|---:|---:|---:|
| 9 m | 1.35 s | 3.25 m | 0.73 m | 3.9 mm |
| 54 m | 3.32 s | 7.96 m | 4.41 m | 23.4 mm |
| 65 m | 3.64 s | 8.74 m | 5.30 m | 28.2 mm |

The 54 m example can look smooth and still step past an entire rock shelf in a test that checks only vertices. Conversely, subdividing every metre of a visually straight fall wastes work without guaranteeing contact.

- **Collision.** For a ballistic interval, query the swept strip between adjacent trajectories against potentially intersecting bed, ledge and receiving faces. Expand its bounds by the curvature error and the stream thickness. Subdivide uncertain intervals and resolve the earliest actual hit in time. Include both edges and the space between them. A broad-phase overlap alone cannot classify a hit. Bound the work and return an unresolved candidate if exhausted. For wind or drag, recompute a conservative bound from the applicable acceleration model.
- **Rendering.** Refine where projected curvature, changing width or breakup demands it. A proposed 2 cm world-space chord tolerance needs at least 26 equal intervals at 54 m for the ideal parabola. Screen-space error still varies with distance. Share adjacent edge samples or stitch them. Keep physical contacts invariant under every visual tier.
- **Transport.** Carry release time, source strip, launch velocity and destination event independently of mesh row count. Sample a short dark pulse in the feed. It should travel down the fall, reach the correct pool after the flight delay and disperse. With a changing pool, solve against its stage at arrival. A visible disturbance can move at a different speed from the bulk liquid.

**Adversarial trial.** Place a narrow test shelf between two old sample heights, then move it just outside the wet strip. Also test a grazing contact, a dry side pocket, an overhang hiding a valid pool, a shelf between neighboring streams and a moving waterline. Compare against an independently refined trajectory and triangle search. For the linked pair, report the first hit and the next release separately. The lower jet must originate on the second lip. Preserve the [original walk and rollback](../Tests/WayfinderII/PlungeWalk.md) unchanged.

## Water and useful power

Use [Confluence](33-CONFLUENCE.md) C2, C3 and C7 for the physical model, [Ingenuity](45-PHYSICAL-ENGINEERING.md) for assembled machines and [Driftwood](42-DRIFTWOOD.md) for hull response. The survey can display a fall while discharge is unknown. In that state expose the missing value and leave power unavailable. The following fixtures extend those contracts without adding a water writer.

### Follow a storm through a diversion

[USGS stream measurement](https://www.usgs.gov/water-science-school/science/how-streamflow-measured) relates discharge to cross-sectional area and mean normal velocity. A [stage–discharge curve](https://www.usgs.gov/centers/wyoming-montana-water-science-center/creating-rating-curve) belongs to a particular site and period. A new rockfall or log jam can change that relation. The [USACE level-pool method](https://www.hec.usace.army.mil/confluence/hmsdocs/hmstrm/reservoir-modeling/reservoir-modeling-concepts-and-equations) treats storage in an impoundment with a nearly horizontal surface. A plunging jet and the turbulent region beneath it need separate treatment.

1. **Supply.** A hypothetical 3.6 km² basin contributing 0.5 mm of effective runoff in one hour supplies 1,800 m³, averaging 0.50 m³/s over that hour if it all arrives within it. Rain falling on the canopy is an earlier quantity. Delay and attenuate the input through soil and channel storage. A hydrograph redistributed over several hours must retain its integrated volume after declared losses.
2. **Gauge.** Divide each wetted cross-section into strips and sum `normal velocity × wet area` with signs. Two forward strips carrying 0.34 and 0.21 m³/s and one eddy returning 0.05 give 0.50 m³/s net. Repeating the measurement with absolute speeds gives 0.60 and invents water. Repeat after changing the bed.
3. **Split.** At steady state, send 0.15 m³/s through an intake and 0.35 over the natural lip. Limit intake by the actual opening, available supply, tailwater and machine state. Count each transfer once at withdrawal and once at receipt with opposite signs. During a transient, store water in transit. A 3.318 s ideal flight at 0.35 m³/s holds about 1.16 m³ in air at steady state, ignoring loss. Closing the feed leaves that last parcel falling.
4. **Return.** If the pipe rejoins below both falls, the second receives the bypass plus any tributaries and storage release. If it rejoins between the falls, the lower reach can recover the full 0.50 m³/s after delays. Model the return elevation before calculating usable head. Moving the outlet uphill changes the power budget.
5. **Close the balance.** Over an interval, report initial and final storage across soil, channels, pools, falling water and pipes, integrated boundary inputs, outputs and declared losses. Subtract the observed storage change from net boundary supply. Internal transfers cancel. Report the signed residual in m³ and relative to throughput when nonzero. Halve the step and compare residuals, peak stage and arrival time. A dry run uses an absolute check.

**A restart test with a known answer.** Isolate the ideal 54 m fall. Begin with no water in flight. Release 0.35 m³/s for 10 s, take a snapshot at 11 s and allow the last parcel to land. At the snapshot, about 2.689 m³ has reached the pool and 0.811 m³ is still falling. By approximately 13.318 s the pool should have received the full 3.5 m³, assuming no losses or other transfers. Repeat from the snapshot with the camera elsewhere. Saving the current zero inlet rate alone would lose almost a quarter of the pulse. Store enough release history or pending transfers to recover it.

### A turbine the player can diagnose

The [DOE Microhydropower Handbook, §2.5](https://www1.eere.energy.gov/water/pdfs/doewater-10107-vol.1-pt1.pdf#page=47) relates flow, head, efficiency and output. For a game fixture in SI units, assume two large open pools, negligible surface speeds, a 54 m level difference and 6 m of conveyance loss at the test flow. With 1,000 kg/m³ water, gravity 9.81 m/s² and combined turbine and generator efficiency of 0.75, the steady electrical potential at that operating point is

```text
net head          = 54 − 6 = 48 m
hydraulic input   = 1000 × 9.81 × 0.15 × 48 = 70,632 W
electrical output = 70,632 × 0.75 = 52,974 W
energy in 10 s    = 529,740 J at sustained load
```

The whole river at gross head carries 264,870 W of theoretical hydraulic power. Only part enters this machine. Track conveyance loss separately from conversion loss. At a different flow, recompute both losses and efficiency. At no load account for acceleration, governing, bypass or dissipation. At stall, shaft power is zero even with torque. Never divide by zero speed to invent starting torque. Two machines on the same head must share flow. Two in series can use the same water only over separately available energy drops.

**Proposed player test.** Open the intake, observe the thinning bypass and delayed return, connect a load, then partially close the gate. Compare shaft speed, measured output and the downstream stage after settling. Repeat with a blocked return and with the load removed. Save during the in-flight pulse and reload. The receiving pool should get the remainder exactly once. A second camera looking away must have no effect. Until the flow and device tests pass, report this as a numerical fixture only.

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

## Forest history

### Give two similar slopes different pasts

At [Bartlett Experimental Forest in New Hampshire](https://www.neonscience.org/field-sites/bart), NEON describes northern hardwoods alongside softwoods on cool steep slopes and poorly drained ground. [Keeton's Vermont experiment](https://www.uvm.edu/femc/attachments/project/137/Keeton_2006_FEM_StructuralComplexityEnhancementManagingLSOG.pdf) examined vertical canopy structure, variation in horizontal density, large stems, snags and downed wood together. It studied forest management at two sites. Use its measurement categories without treating its treatment targets as wilderness defaults.

A particularly useful result comes from [Harvard Forest's hurricane experiment](https://harvardforest.fas.harvard.edu/research/research-topics/large-experiments-and-permanent-plot-studies/hurricane-manipulation-experiment/). Some uprooted trees survived. A windthrow can leave a living crown, an overturned root plate, exposed mineral soil and a shaded cavity in the same footprint. [Pit and mound observations](https://harvardforest.fas.harvard.edu/notes/pits-and-mounds-diminished-elements-in-a-second-growth-landscape/) also show how long land-use history can influence the ground a player walks on.

**Proposed 150-year preview.** [LANDIS-II](https://www.landis-ii.org/) demonstrates landscape modeling of succession and disturbance over long periods. Use a small, deterministic history for generation. The dates below are a deliberately constructed comparison, with no implied storm recurrence rate. Run one control with the same initial cohort and no major storm.

| Time relative to first visit | State to change | Evidence at player height |
|---|---|---|
| 150 years earlier | Initialize multiple age classes and existing large survivors. Retain uncertain earlier history. | Some trees predate the simulated window. Old stands need not share a birthday. |
| 63 years earlier | A wind corridor crosses the ridge. Apply exposure, anchorage, species response and neighboring shelter. Resolve snaps, partial uprooting, full falls and survival. | A ragged boundary crosses the contour. Some old stems remain in the opening. Leaning trees can still carry foliage. |
| 62–15 years earlier | Advance survivors and recruitment in age groups. Track when light actually entered each gap, seed sources and decaying wood. | Lower growth follows earlier light patches. A closing canopy leaves suppressed young trees and old dead branches. |
| 8 years earlier | One additional canopy tree falls near the edge of the old gap. Record support, pit and a new light opening. | Saplings differ in height on adjacent patches. A partly buried old trunk crosses a much fresher fall. |
| Present | Freeze the prehistory and materialize accepted individuals, debris, shelter and ground features. Apply saved player events afterward. | Both ends of the log, the crown gap and the disturbed ground line up when visited from the opposite side. |

**Bounded implementation.** Ecoregions proposes patches of similar history. Freeze each prior state, compute light and resources, then publish the next cohort together. Use event-sized steps around disturbances and coarser steps in quiet periods. Repeat at half the quiet step and report changes in recruitment, mortality and gap area. Arbor resolves tree form from each site's history. Relics proposes the complete debris footprint. Biosphere resolves conflicts before Core publishes it under [the existing ownership rules](58-VERDANT-II-INTEGRATION.md). A streamed tile reads that result. It never rerolls the storm.

For an uprooting, pivot the root plate and preserve its connection to the trunk. Match excavated volume to the attached and displaced soil within the chosen compaction approximation. Where the ground mesh permits, cut the depression into the surface used for walking. A snapped trunk leaves a rooted stump and no excavated pit. Recompute drainage, capsule sweeps, small-plant establishment, underside clearance and animal entry after changing the surface. Reserve a path for the standing-to-fallen transition when a player or tether is present. If the interaction cannot be resolved, retain the accepted pose.

> **From diagnosis to a playable stand.** [Living Canopy](78-LIVING-CANOPY.md) applies this method to the mature spruce interior, mixed stand, recovery, edge and valley. Compare [light transport](77-RADIANCE-III.md) separately. Use [guide 80](80-FOREST-QUALIFICATION.md) for actual upper-hemisphere closure, sight bands, sun access and the walk connecting them. [Guide 81](81-FOREST-ADDENDA.md) routes the work to existing owners.

### Scale in the current Wildwood comparison

Use [the base-form measurements](78-LIVING-CANOPY.md#what-we-measured) to identify which cohort might be missing. [Current creative bands](78-LIVING-CANOPY.md#creative-targets-and-five-deliveries) distinguish an open meadow from a sheltered interior. Measure the shape and connectivity of gaps separately from total cover. A stand can have many stems and still lack a dominant canopy.

### Separate the causes of a sparse forest

At fixed distances along V06–V09, collect three different observations. Use the same positions in both directions and include a natural clearing. Proposed sampling uses 72 azimuths at 0.45, 1.6 and 3.0 m above local ground. These are diagnostic heights. Capture actual player cameras separately.

1. **Stand.** Record stem count per area, trunk diameter distribution at a declared height, live and dead basal area, crown depth, gap sizes and downed wood length by decay class. For circular stems, basal area is the sum of πd²/4 divided by plot area. With d in metres and plot area in hectares, report m²/ha. Define the uphill measurement point on slopes and flag forks.
2. **Sight.** Record first visible vegetation distance, ground or rock interception and open sky separately. Bin first hits into 0–5, 5–20 and 20–60 m, plus beyond range. Use the number of directions still clear at 5 m as the denominator for conditional 5–20 m occlusion. If no directions survive, mark that statistic unavailable. Use separate overhead views for crown gaps. Collision traces alone miss masked foliage.
3. **Movement.** Sweep the actual character and camera along the intended trail and a disjoint route. Record narrow spots, contacts, camera corrections and time spent unable to see a landmark. A brushable branch can hide the path without blocking the body. A waist-high stone can do the reverse.

**Worked diagnosis.** If 18 of 72 bearings hit foliage before 5 m and another 27 first hit it between 5 and 20 m, with no other obstruction before 5 m, the middle band accounts for 37.5% of all directions and 50% of those that reached it. Adding a hedge at 2 m could make the middle band look emptier by this measure. Compare both denominators and a side step before changing plant density.

Isolate one cause at a time on the same adult trees. First change only the undergrowth. Then restore it and change crown depth. Finally keep both fixed and inspect the rendered foliage across distance tiers. If the accepted plants exist but vanish in the image, investigate bounds, masks, culling and material coverage. If the sites are empty, inspect the first failed establishment or competition rule. If only the trail is sparse, inspect route exclusions. Preserve intentional open understories.

### Many individual trees at a bounded cost

[Deussen and colleagues](https://www.graphics.stanford.edu/papers/ecosys/) used approximate instancing of similar plant forms and organs. Test that idea below the scale of an individual spruce. Keep the tree's structural skeleton, root contacts, main forks, living crown outline and persistent breaks. Share terminal sprays or leaf clusters within species and age groups. Vary their attachment, inclination and growth direction from the actual parent branch.

Compare three realizations at the same feet and wind phase. Use the detailed reference, shared terminal modules and a distant crown representation. Inspect a side-lit opening, a dense interior and the river silhouette from both banks. Count repeated branch outlines, missing crown area, motion discontinuities, draw submissions, memory and shadow cost. A distant representation can omit a twig. It cannot move a rated grip, erase an occupied hollow or regrow a broken limb.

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
## Field references

### Compare a place from the trail and from above

Use [NPS repeat photography](https://www.nps.gov/articles/park-changes-over-time.htm) as a model for returning to the same viewpoint. A pair of real photographs taken over time answers a different question from a matched pair of game captures. Use field material to define a range of plausible relationships. Use registered game views to establish what a code or material change did.

| Field reference | What to extract | Misleading comparison |
|---|---|---|
| [Hanging valley and falls](https://www.nps.gov/articles/ushapedvalleysfjordshangingvalleys.htm) · V01 and V03 | Upper floor visible above the main trough, lip position relative to the shoulder, width of detached water relative to the wall | Matching a telephoto crop with a wide gameplay lens |
| [Bartlett mixed slopes](https://www.neonscience.org/field-sites/bart) · V02 and V06 | Shape of a crown gap, changes in species mix with slope, depth between silhouettes, proportion of exposed trunk | Copying one stocking density into every soil or comparing leaf-off to leaf-on |
| [Windthrow ground](https://harvardforest.fas.harvard.edu/notes/pits-and-mounds-diminished-elements-in-a-second-growth-landscape/) · V05, V08 and V09 | Root plate height relative to trunk diameter, exposed soil versus litter, path of the fallen crown | Using a freshly overturned root as the template for century-old relief |
| [Columnar rock exposures](https://www.nps.gov/subjects/volcanoes/columnar-jointing.htm) · V05 and V14 | Joint termination, changes of direction and how detached pieces sit at the foot | Grading individual cracks while the full silhouette remains a smooth ramp |

**From remote data to an original world.** [USGS explains bare-earth elevation models](https://www.usgs.gov/faqs/what-difference-between-lidar-data-and-a-digital-elevation-model-dem). [NEON lists discrete returns, ecosystem structure and elevation products](https://www.neonscience.org/data-collection/lidar). For a pilot, check overlapping acquisition dates and coverage at Bartlett before downloading data. Record product version, coordinates, vertical datum, units, cell size, leaf condition, quality flags, missing areas and reuse terms. Preserve credits. The suggested sources have not been sampled for this guide.

- Use ground elevations for the valley profile. Reproject to local metres and sample both the reference and the generated surfaces at the coarser effective resolution. Compare distributions over equal areas. Keep water and missing returns flagged. A single elevation per XY cannot validate an undercut.
- For a canopy comparison use a documented height-above-ground product or subtract the co-registered terrain elevation from suitable return heights exactly once. Exclude unreliable ground estimates and report coverage. Compare height percentiles, gap area and patch scale. Airborne returns cannot certify a clear eye-level path beneath a dense canopy.
- Reserve one reference plot and one viewpoint per landscape family until tuning ends. Transfer distributions and relationships into editable rules. Keep the fictional geography original. A reference image's availability does not grant redistribution rights.

**Repeatable photograph.** Record eye position above the ground, lens direction, horizontal field of view, aspect, crop, focus, sun direction, cloud, season and adaptation state. Use three landmarks at different depths to match repeat game captures. Keep a neutral still, a lateral move past the nearest object and a return under player exposure. If field lens data is missing, restrict comparison to qualitative cues. Avoid absolute albedo or luminance claims from auto-exposed imagery. Ask the reviewer to mark the first feature that looks artificial and the distance at which it becomes obvious. Repeat after one targeted change.

## Motion and sound

**Radiance comparison.** Extend [RQ02, RQ04 and RQ05](74-RADIANCE-QUALIFICATION.md) on one branch crossing the bright veil, a dark crevice and a backlit plume. Lock the route, frame interval, wind history and actual internal resolution. Preserve the ordinary presentation as the reference. Change one variable per replay.

| Observation | Controlled replay | Evidence to collect |
|---|---|---|
| Needles leave a trail when the camera stops | Still camera with gusts, then pan with wind frozen. Compare motion blur on and off at the same upscaler setting. | Previous and current tip positions, depth, velocity visualization and the number of frames a ghost outline survives |
| A gust causes the entire crown to smear | Compare time-only sway with a recorded gust parameter. Inspect [Previous Frame Switch](https://dev.epicgames.com/documentation/en-us/unreal-engine/utility-material-expressions-in-unreal-engine) for material-driven vertex displacement. | Confirm that the previous evaluation uses the previous gust and transform. Test a newly streamed instance and a camera cut separately. |
| Rock loses its shadow as the player turns | Freeze weather, move the occluder off screen and inspect Lumen Scene, Surface Cache and the direct shadow separately. | Missing representation versus a screen trace, moving exposure or an actual shadow change |
| Mist costs more at the base than at the overlook | Hold emissions fixed and change projected coverage. Compare the plume alone, foliage alone and both. | Translucency cost, overlapping pixels, frame times and the visibility of the far bank through the plume |

A correct vector for opaque leaves does not settle the behavior of translucent water crossing them. Compare those layers separately. In a still-camera wind test, use [Virtual Shadow Map diagnostics](https://dev.epicgames.com/documentation/unreal-engine/virtual-shadow-maps-in-unreal-engine?application_version=5.9) to locate page invalidations. Check conservative displacement bounds and the distance where fine deformation stops. A faster replay with frozen near shadows or clipped tips fails the visual comparison.

**Hear the bend before seeing it.** The [existing listening trial](../Tests/WayfinderII/PlungeWalk.md#whitewater-listening-trial) checks one component. For a linked pair, compare one source per physical impact with a merged distant source. Derive each position from its own pool, keep the nearer one audible around a bend and crossfade without summing duplicate full-volume loops. [Epic's attenuation controls](https://dev.epicgames.com/documentation/unreal-engine/sound-attenuation-in-unreal-engine) support distance, filtering and occlusion transitions. A blocked ray gives a useful control. It cannot establish realistic sound diffraction through a gorge.

Walk behind a rock rib, turn in place, emerge at the pool, climb above the lip and reverse. With the screen hidden during a separate listening pass, ask which side the lower fall is on and where the sound opens up. Log listener position, source gains, filter values and active voices alongside the answers. Keep human listening, component operation and performance as separate results. A muted or offline run leaves perceived balance untested.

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

## Identity and cost

### Find the first disagreement in a grove

[SurveyPrecision.py](../Tests/Verdant/Biosphere/SurveyPrecision.py) expects distinct repeated editor and Windows logs and compares both banks on 232, 204 and 17437. Its successful diagnostic means it reproduced the known split. [The C++ fixture](../Tests/Verdant/Biosphere/SurveyPrecision.cpp) supplies reference words and a mixed-object experiment. Neither establishes that the player sees different silhouettes, nor that a particular compiler option caused the original difference.

**Proposed narrowing order.** Keep the original logs and fixtures intact. Run the control twice per target at one revision. Record toolchain, configuration, floating-point options, recipe and cook inputs. Compare a clean repeat before changing anything.

1. Join by world, reach, bank, candidate ID and draw purpose. Keep evaluation order separately. Distinguish missing candidates, changed order and unequal values on the same candidate.
2. At the earliest differing stage capture input coordinates, substrate, sampled field, age or maturity, exposure, rejection reason, winner and parent ID. Compare full values and raw representations. If the first difference is already in the field, reduce to that sample before changing a tree rule.
3. In a minimal replay, vary one factor at a time, including object link order and floating-point evaluation. If the first changed bit precedes a threshold, record both margins and whether the winner, root, collision or only the stored signature changed. Never mask the disagreement by rounding the report.
4. Keep the failing historical reproduction. Use a separate prospective parity test for a fix. Recheck adults before understory, then old bookmarks, reversed tile order and an unseen bank. A recipe change needs an explicit compatibility decision. No equality claim based on matching counts.

### Budget the turn, including what is behind the player

| Scope | Work retained when unseen | Candidate reduction | Observable failure |
|---|---|---|---|
| Catchment and stand | Water balance, committed events, occupied sites and authoritative clock | Integrate quiet intervals over valid boundaries. Split at a gate action, storm or arrival. | A hidden pool fills twice or a storm occurs again on return. |
| Physical neighborhood | Supports, swept motion, offscreen rope span, returning hull and both players' needs | Share identical regions across observers. Prepare contact before admitting a new route. | A grapple loses the branch behind the camera or a log appears inside a boat. |
| Visual neighborhood | Continuity of skyline, reflection contributors, silhouettes and wind phase | Stream terminal foliage by projected size and fade distant spray with hysteresis. | A single turn reveals a bald ridge, missing reflection or frozen crown. |
| Transition | Old accepted surface until the replacement is ready | Cancel stale jobs and release rejected drafts promptly. | Duplicate collision, a frame with no ground, rising memory after each return. |

**Proposed timing fixture.** For a 60 Hz experiment, a 16.67 ms frame target and an illustrative 13.0 ms game-thread baseline with 1.5 ms reserved leave about 2.17 ms for additional serial game-thread work on that frame. This says nothing about GPU headroom. If one indivisible registration exceeds the allowance, reduce batch size or prepare earlier. Do not hide a stall by reporting only total generation time divided by frames.

Estimate lookahead along a route from reachable speed × measured end-to-end preparation latency plus braking or interaction distance and margin. A proposed 8 m/s run and 0.75 s preparation already consume 6 m before adding that margin. Test downhill travel, a 180° reversal and two players separating. Measure the tail of actual readiness, including collision. A fast travel jump needs its own validated arrival. Repeat with a cold cache and after eviction. Record missed deadlines, longest exposed fallback, peak overlapping allocations and the bottleneck thread alongside the [existing performance qualification](26-PERFORMANCE-QUALIFICATION.md).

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

## One continuous walk

[Project Odyssey](83-ODYSSEY.md) develops this walk into [The First Valley](85-ODYSSEY-01-FIRST-VALLEY.md), with a second approach, competing homesites and a return by landmark. See the [field tests](86-ODYSSEY-QUALIFICATION.md) and [launch prompts](87-ODYSSEY-LAUNCH.md).

[Stillwater 01](92-STILLWATER-01.md) supplies the inland-water mission for this walk. Use the [basin model](89-STILLWATER-HYDROLOGY.md) to evaluate the sill, underwater bed and connected shore, then check the [lake, ponds and tarn](93-STILLWATER-QUALIFICATION.md) on foot.

**First playable target.** From a valid ordinary start, follow a stream edge through mature trees, cross a windthrow opening, hear a fall behind rock, reach a safe bank with a view of the lip and find the way back. A short connected stretch can be reviewed before a high fall, a turbine or wildlife is available. Preserve the rest of [V15](59-VERDANT-II-QUALIFICATION.md) for full qualification.

| Pass | Player action | Minimum useful evidence |
|---|---|---|
| Survey control | On a fresh solo survey use F10 → Survey a world → 17437 → Walk the terrain, then F for the bank and E where supported. Repeat on 204 and 232. | State build, actual entry path and which shortcuts were used. Compare the old lip, spray, spruce and exit. A shortcut proves only the destination. |
| Connected approach | On a new eligible recipe start on foot. Follow the same water body to a visible impact without a jump, map relocation, free camera or special launch switch. | Continuous route trace, first audible and visible locations, time to arrival, denied crossings, view in both perspectives and a successful return. Name the real entry point. If access exists only in survey, label it survey. |
| Read the landscape | Leave the obvious path at a preselected fork. Identify a gap, an older trunk, exposed rock and one place where vegetation correctly stops. | Uncut approach and reverse, a low view, an upward view and the first implausible transition. Preserve the failed route if blocked. |
| Return | Save at a supported location, leave, reload and approach from downstream in changed weather. Repeat on a disjoint seed. | Same supports, event IDs, river connections and established stems. Different transient water or light must have a recorded cause. Distinguish a saved survey view from a journey save. |
| Interaction extension | Where supported, follow one fallen tree through a hull clearance test or a loaded line. Have another observer stay near the far support. | One object and one outcome across both views, a late join and a save. Mark unavailable actions individually as NOT RUN. |

**How to choose the next change.** If no path connects, repair terrain, streaming or access first. If the player walks it but every valley looks alike, compare cross-sections and gap history before adding detail. If the shapes read well while still and collapse during a turn, isolate motion, visibility and timing. If only a selected camera sees both drops, improve the approach or accept that this seed reveals them in sequence. Keep the full holdout set, including ordinary uneventful rivers.

**Compact record for Core.** Attach the baseline and candidate revisions, world type, recipe, seed, route and actual controls. Include one matched moving comparison and one separate timing run, the weakest off-route view, what changed for the player, the fallback and the next unresolved observation. Report survey, ordinary journey, package, co-op and human judgment separately under [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md). These studies add no global release gate.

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
