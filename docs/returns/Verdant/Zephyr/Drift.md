# V7 Zephyr · crown fall and local weather

Private branch `codex/verdant-zephyr` based on Core `f8a5b6a2`. The Zephyr source and tests at Core `f73f5599` match that base. Core alone integrates and runs native routes. This pass uses the existing mesh, gust, ground, Hydrology, Ecoregions and Arbor seat contracts.

## December audit, sections 10 and 11

| Gap | Ordinary mixed Wildwood source at base | Experimental change and evidence route |
| --- | --- | --- |
| Species and wind | Occupied spruce, maple and birch seats. Maple samaras, spruce needles, birch blades. No cedar seat. | `Spruce` and `Birch` hold on signed roots. A mixed patch may also have nearby hardwood or conifer sources. |
| Post-storm drip | Core already carries the HighFork release fix. | `cd45397c` stores intercepted rain at up to six real tips. Shelter and humidity control drying, gusts shorten the wait. `V12`, `Maple` and `TrailRain` check new release after the live rain value reaches zero. Wet floor alone cannot fill a tip. |
| Meadow and humid shelter | Local pollen, dust, grit and gnats. Wilds owns butterflies and lantern beetles. | `0df26f3b` ties flight to fixed pockets, habitat, wind, temperature and daylight. `f1fa7b6f` suppresses dry dust and grit during rain and while ground film exceeds .08. Compare `V11` and post-storm holds. |
| Creek | Incoming fragments require creek flow and an upstream source. | `db3f3318` adds delayed rotation in bends, wet stranding and refloat. `V13`, `Bank` and `Upstream` observe real water. An eddy must be present in the supplied current. No synthetic vortex. |
| Sprint contact | Normal brush at the foot and local gust lift. | `f1fa7b6f` with Living Landscape Plant trial uses grounded sole events over 460 cm/s. Up to two resting leaves and three insects respond per event. On a dry step with no loose leaf, at most one matching local litter fragment every .36 s uses an ambient opportunity. `Sprint` fails its response check on a route with no eligible litter or insects. |
| Visiting a flower | No signed lupine visitor in the base. | `01751f15` with Living Landscape Bloom trial allows one cosmetic bee to approach, perch, depart and scatter. Up to 64 measured bud joins per submitted 64 m patch, 2,048 weak entries, at most 18 entries considered per ambient opportunity. A hidden, retired or overwritten owner invalidates its visit. No wildlife identity or replication. |

These are source distinctions. No inference about an installed package or acceptance follows. Local mist, season state, live vertex wind displacement at release, branch collisions, individual grass seed heads and persistent insect behavior remain outside this pass. The existing procedural fan batch reuses precise local support and weather at the small 24-slot budget. Niagara could help with larger soft mist or spray fields after material, profiling and ownership review. No plugin or asset change is needed here.

### Review routes

Use the Core offscreen mixed Wildwood BookRoute menu harness at 24 Hz with a new disposable profile and default budget 24. Supply the output of `python -B Tests/Verdant/Zephyr/Views.py V12` as the command sequence, or choose a view from the table. Keep Core's standard flags and add `-VerdantRoam -WoodlandSample -ZephyrAudit`. Use `-WildwoodReachReview` for Upstream. `Spruce`, `Birch` and `Maple` use signed tree views. Walker, TrailRain and Sprint retain the player camera. The other views use temporary cameras. Two ReadEye samples at 1192 and 2632 bound the minute. Storm starts at 1216, clearing starts at 1504, each with the existing three-second ramp. The rain commands require Core's gated v8 ReviewRegion additions. Resume at 2660.

For optional Development editor trials, Core applies Living Landscape's `Plant-f73f5599.patch` with `-ZephyrPlant` or `Bloom-f73f5599.patch` with `-ZephyrBlooms`. The macros in Zephyr.h indicate API availability. Keep both off for ordinary comparisons. Use `-ZephyrSight` with audit and `python -B Tests/Verdant/Zephyr/Views.py V12 --log <log> --sight` for the additional projection check from `09d75687`. It inspects the actual fan centre and projected extent of at least one pixel at 1920 × 1080. It identifies candidate shot times only. Inspect the game frames for occlusion, contrast, motion blur and scale. Exclude audit instrumentation from timing comparisons. A submitted kind mask alone does not establish a visible result.

The current private replay and route checks through `db37040f` are pending a guarded CPU slot. Native editor, ordinary package, multiplayer, performance and human acceptance remain NOT RUN for this pass.

## Existing Core hook

Forward-declare `namespace Verdant::Zephyr { struct FLocal; }` and keep one `TSharedPtr<Verdant::Zephyr::FLocal> ZephyrLocal;` on AIsland. Include `Verdant/Zephyr/Zephyr.h` in the calling translation units. Use a cooked two-sided vertex-RGB material with no position offset, e.g. the existing `/Game/UnwrittenLands/Wildlife/M_WildPlumage.M_WildPlumage` with Zephyr's zero emissive alpha. Hold the material through Core's normal asset references. No per-frame loads.

```cpp
// AIsland::Tick after UpdateShore(Time)
const auto Activity = Verdant::Zephyr::Update(ZephyrLocal,*this,Time,DeltaSeconds,Material,VisibleBudget,SeatProfiles);
// In Shore.cpp beside GrassLegs Put for shared boot scatter
Verdant::Zephyr::Brush(ZephyrLocal,F.Brush,F.Heading,F.Pressure);
// ClearGenerated and EndPlay before component sweep
Verdant::Zephyr::Release(ZephyrLocal);
```

Core supplies the stable display budget from 0 to 24 and a borrowed `const TArray<uint8>& SeatProfiles` aligned with the frozen canopy's Parent(index). Resolve the exact mesh stem after fallback and display selection. Record its zero-based Arbor::ShedPoints::Forms index, or 255 for an absent match. Rebuild the transient table on display changes and discard it with the canopy. A wrong table size suppresses all tree emission. A missing or out-of-range entry or wrong form excludes that parent before selection. Meadow activity remains independent. No profile index is saved or replicated. Zero or null material releases the component. Removing these hooks rolls back the effect. No game input binding. Requires a live ReadyCanopy and local view zero. Standalone Wildwood paths only at this base. Per-frame FStats gives ParentReads, Emitted, Contacts, Alive, Resting, Floating, Visible, SubmittedTriangles and CpuMs. Visible counts distance-selected fans before occlusion and framing. CpuMs is game-thread submission only. One transient section capped at 408 vertices, 384 triangles including collapsed unused slots. Maximum 24 active, one extra ecological surface probe per frame. No collision, shadows, nav, network or separate resource worker.

## Reproduction

With reserve and idle admission in an x64 MSVC developer shell, from the repository root, generate the existing Biosphere fixture in private scratch. Use one idle core, keep assertions on and direct compiler temporary files into the same folder.

```powershell
$work = 'Tests/Verdant/Zephyr/.build'
python -B Tests/Verdant/Biosphere/WalkReplay.py $work --passage
$env:TEMP = $env:TMP = (Resolve-Path $work).Path
cl.exe /nologo /EHsc /std:c++20 /O2 /utf-8 /W3 /I"$work" /ISource/UnwrittenLands /ISource/UnwrittenLands/Landscape /ITests/Verdant/Biosphere /Fo"$work/Motion.obj" /Fe"$work/Motion.exe" Tests/Verdant/Zephyr/Motion.cpp /link /incremental:no /stack:16777216
& "$work/Motion.exe"
```

The fixture rebuilds Wildwood BeltMix with rock and channel exclusions. The test supplies a table of alternating compatible profiles to exercise different variants independently of Core's actual loaded mesh selection. It inspects geometry for each admitted stem, then stands near every 743rd parent for one simulated minute. Terrain uses Valley samples. Controlled tests use synthetic weather and a prescribed water surface and current. No rendered image or native timing follows from these numbers.

## Historical evidence before this pass

PASS on `b7ab6260` with MSVC 14.44.35207. Of 8,922 one-draw samples from actual fixture parents, 1,366 were maple leaves, 970 birch, 6,190 spruce needles and 396 maple samaras. Thirteen stationary 60 s simulations at 60 Hz produced 1,033 emissions over 46,800 frames with 17 peak live slots and 348 peak parent reads. These are fixture counts, not a runtime performance measurement. Grit was exercised in a forced exposure case only.

Two bounded source reviews covered the stationary canopy to creek route. Revised motion consumes the previous particle contact's gust and rain and returns to flight over a retreating waterline. Short-range objects retire sooner and low display budgets select nearby movement first. No extra surface query for local weather.

PASS on `6848ebc6` and on the subsequent creek addition. Same 46,800 forest frames, 1,033 emissions, 17 peak live, 348 peak parent reads, 414,076 contacts (peak 17). At least one falling tree particle passed distance selection in 44,363 frames. No rendered visibility inference.

V13 adds incoming leaves, samaras and twigs on flowing creek water. One signed tree within 30 m on the upstream side must supply the local species. This models debris arriving from upstream, not the full journey from that branch. The existing nearby probe must find at least 4 cm of creek water flowing at least 0.1 m/s. At most three such fragments coexist in the original pool. Coastal water, dry banks and slack water cannot create them. Use the same adapter and hook.

PASS portable V13 at six inland Wildwood stations for 30 s each. The existing Rill vertex evaluator supplied fitted bed, depth and current, separate from the runtime triangle and waterline query. After review, incoming material must approach from at least 2.6 m away, with spacing and the cap checked before parent selection. A twig losing support retains flow momentum and falls under gravity. Three twigs and four other fragments entered the pool, with 1,997 floating particle-frames and one peak incoming fragment. The replay checked surface height and horizontal velocity each floating step. A separate transition case tests losing water support.

NOT RUN in Unreal, integrated game, package, multiplayer or owner acceptance. The native adapter is intended for Core's controlled integration window.

## Promotion

Core should match V06, V11, V12 and V13 views with budget 0 and 24 at equal weather, time, camera, quality and resolution. Walk off the opening route beneath maple and birch. Look up and hold still 30–60 s, turn, follow a leaf down, walk over resting litter, cross a meadow, watch canopy drips after a shower and check the creek during an onshore gust. Compare frame deltas, close scale, slope seating, wind, re-entry, long turns, water contact and menu/save transitions. No guaranteed leaf at a particular creek. The planting clearance keeps trunks back from water.

Crown releases use one of four measured LOD0 foliage points on the actual matching profile, scaled and rotated by the parent yaw, then translated to the frozen stem. These are rest poses. Live vertex wind offsets and lower LOD substitutions are not sampled. Meadow cues use local habitat suitability. Dust uses canopy sun and daylight proxies. The new six-tip film approximates retained canopy rain. The current surface query does not represent arbitrary loose props or rock tops. Fine objects may be subpixel. Wilds retains butterflies and lantern beetles. No mist material, seasonal input, foam replacement or durable debris. Next trigger is a Core integration or route finding. Verify the live display table at the matching mesh, especially slope variants and fallback.
