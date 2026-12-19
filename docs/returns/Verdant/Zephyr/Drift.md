# V7 Zephyr · crown fall and local weather

Local branch `codex/verdant-zephyr` from `cbdc9541`. Core alone integrates. Original C++ geometry. No new assets, world writer, save fields, persistent wildlife, Niagara or build dependency.

## Core hook

Forward-declare `namespace Verdant::Zephyr { struct FLocal; }` and keep one `TSharedPtr<Verdant::Zephyr::FLocal> ZephyrLocal;` on AIsland. Include `Verdant/Zephyr/Zephyr.h` in the calling translation units. Use a cooked two-sided vertex-RGB material with no position offset, e.g. the existing `/Game/UnwrittenLands/Wildlife/M_WildPlumage.M_WildPlumage` with Zephyr's zero emissive alpha. Hold the material through Core's normal asset references. No per-frame loads.

```cpp
// AIsland::Tick after UpdateShore(Time)
const auto Activity = Verdant::Zephyr::Update(ZephyrLocal,*this,Time,DeltaSeconds,Material);
// Optional in Shore.cpp beside GrassLegs Put for shared boot scatter
Verdant::Zephyr::Brush(ZephyrLocal,F.Brush,F.Heading,F.Pressure);
// ClearGenerated and EndPlay before component sweep
Verdant::Zephyr::Release(ZephyrLocal);
```

Final optional Update argument is a stable display budget from 0 to 24. Zero or null material releases the component. Removing these hooks rolls back the effect. No game input binding. Requires a live ReadyCanopy and local view zero. Standalone Wildwood paths only at this base. Per-frame FStats gives ParentReads, Emitted, Contacts, Alive, Resting, Floating, Visible, SubmittedTriangles and CpuMs. Visible counts distance-selected fans before occlusion and framing. CpuMs is game-thread submission only. One transient section capped at 408 vertices, 384 triangles including collapsed unused slots. Maximum 24 active, one extra ecological surface probe per frame. No collision, shadows, nav, network or separate resource worker.

## Reproduction

With reserve and idle admission in an x64 MSVC developer shell, from the repository root, generate the existing Biosphere fixture in private scratch. Use one idle core, keep assertions on and direct compiler temporary files into the same folder.

```powershell
$work = 'Tests/Verdant/Zephyr/.build'
python -B Tests/Verdant/Biosphere/WalkReplay.py $work --passage
$env:TEMP = $env:TMP = (Resolve-Path $work).Path
cl.exe /nologo /EHsc /std:c++20 /O2 /utf-8 /W3 /I"$work" /ISource/UnwrittenLands /ISource/UnwrittenLands/Landscape /ITests/Verdant/Biosphere /Fo"$work/Motion.obj" /Fe"$work/Motion.exe" Tests/Verdant/Zephyr/Motion.cpp /link /incremental:no /stack:16777216
& "$work/Motion.exe"
```

The fixture rebuilds Wildwood BeltMix with rock and channel exclusions. It inspects geometry for each admitted stem, then stands near every 743rd parent for one simulated minute. Terrain uses Valley samples. Controlled tests use synthetic weather and a prescribed water surface and current. No rendered image or native timing follows from these numbers.

## Evidence

PASS on `b7ab6260` with MSVC 14.44.35207. Of 8,922 one-draw samples from actual fixture parents, 1,366 were maple leaves, 970 birch, 6,190 spruce needles and 396 maple samaras. Thirteen stationary 60 s simulations at 60 Hz produced 1,033 emissions over 46,800 frames with 17 peak live slots and 348 peak parent reads. These are fixture counts, not a runtime performance measurement. Grit was exercised in a forced exposure case only.

Two bounded source reviews covered the stationary canopy to creek route. Revised motion consumes the previous particle contact's gust and rain and returns to flight over a retreating waterline. Short-range objects retire sooner and low display budgets select nearby movement first. No extra surface query for local weather.

Revised portable regression pending a clear single-core test window. Keep the earlier pin available until the new replay passes.

NOT RUN in Unreal, integrated game, package, multiplayer or owner acceptance. The native adapter is intended for Core's controlled integration window.

## Promotion

Core should match V06, V11, V12 and V13 views with budget 0 and 24 at equal weather, time, camera, quality and resolution. Walk off the opening route beneath maple and birch. Look up and hold still 30–60 s, turn, follow a leaf down, walk over resting litter, cross a meadow, watch canopy drips after a shower and check the creek during an onshore gust. Compare frame deltas, close scale, slope seating, wind, re-entry, long turns, water contact and menu/save transitions. No guaranteed leaf at a particular creek. The planting clearance keeps trunks back from water.

Origins use frozen parent positions and scaled lower crown envelopes, not sampled occupied branches. Meadow cues use local habitat suitability. Dust uses canopy sun and daylight proxies. Wetness approximates retained canopy rain. The current surface query does not represent arbitrary loose props or rock tops. Fine objects may be subpixel. Wilds retains butterflies and lantern beetles. No mist material, seasonal input, foam replacement or durable debris. Next trigger is admitted Arbor occupied-cluster data or a Core integration or route finding.
