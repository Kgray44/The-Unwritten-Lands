# Ferns, saplings and litter in the terrain survey

Private source against Core `6b16133d`. The original Valley159Q editor walk is the untreated control. Existing saves, adults, grass, paths, water and collision are unchanged. This return adds no new placement, asset or shared caller.

## Core connection

Take both `Landscape/SurveyFloor*.h` files with V3 `168f1477` (`Verdant/Biosphere/SurveyPatches.h`). That producer is absent from the control. Its const Plan supplies Stamp, Current, Read, Aligned and Validate. Each stamp retains the entire `Arbor::SpurGrove::Key`, including the adult generation, signature and art revision 6901. V3 owns dry fitting, competition, the meadow and path exclusions and final Recheck. Keep the plan and its exact owner window alive together for the whole visit. No regeneration on camera movement.

Edition 1 selects gaps **outside** the adults' swept crowns in the mixed stand. Expect discontinuous growth along edges. It cannot fill the ground directly under those crowns. The first 48 slots are available for live plants, with up to 24 litter pieces separately. Validate limits combined pivot and scaled-axis error to 0.4 mm for litter and 2 mm for living plants. A spruce parent requires needle cast, a paper birch parent requires birch litter and either maple requires maple litter.

1. In Core's `UI/WayfinderII/SurveyWalk.h`, include `../../Landscape/SurveyFloorUE.h` after SurveyForest.h. Keep two `Living::SurveyFloor::FDisplay` members on FSurveyWalk. Retain the registered grass component and the live Gate inputs for each window in Core. The current Prepare lambdas capture locals and cannot be saved for later use.
2. In Open, after both existing grove installs and before reporting install cost, use the same registered bed as the walker. For each installed window with Owners, invoke the equivalent below. Only use UpperGrove when HasFalls is true. The illustrative names Plan, Gate and Meadow refer to the matching V3 inputs. Require the current grass instance order, route, terrain and generation in the closure.

```cpp
const FContact C{Shape,*Mesh,Ground,Contact,Bed};
const bool shown=Display.Install(*Camera,Island,Origin(),C,Plan,Grove.Fingerprint,[&]{
    return Plan.Recheck(*Grove.Owners,Gate,Shape.Grid,Meadow);
});
```

3. If a window fails, keep that window's original forest and meadow. The display discards the optional groups together. Empty plans are legal. Clear each display on invalidation and in the walk destructor before destroying the camera. Use a new display or Clear before re-entry.
4. For editor Development SM6 qualification only, have the host gate `Display.Audit(Plan,FContact{Shape,*Floor.Get(),Ground,Contact,Bed})` on `-ProvinceFloorAudit` in Move after the existing ProvincePassage frame counter reaches 24. Call for the same windows on subsequent moves to consume the asynchronous receipt. This proposed switch requires the Core hook. Keep the normal player path free of audit flags. No wait or second renderer.

Each display uses [AddInstances](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UInstancedStaticMeshComponent/AddInstances) once per occupied form. [GetInstanceTransform](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UInstancedStaticMeshComponent/GetInstanceTransform) in world space provides the registered pose. The editor audit separately resolves the current component and render index through the existing CanopyReview module. It rejects stale, duplicated or missing renderer slots and calls V3 Validate with both frames. Each measured pivot needs the matching visual and collision faces and more than 1 cm clearance over the static water surface across the larger of support and sweep plus 2 mm. This verifies pre-wind transforms only. No GPU evidence exists for an interrupted or unsupported read.

## Bounded cost and appearance

At most 72 rows, seven instanced components and three shared M_HerbWind instances per window. Existing art only. Uniform pose and slope come from V3. No extra sink, collision, overlaps, navigation, cast shadows or per-plant ticks. MIDs sample the island wind and wetness on entry. No boots or changing weather binding here.

| Existing meshes | Codes | Stem class | Cull settings, metres |
| --- | --- | --- | --- |
| FiveNeedle, Goldstem | 114, 314 | 1 | 32 to 41 |
| CopperCurl, ForkedFan | 503, 504 | 3 | 24 to 32 |
| MapleCurl, BirchGold, NeedleCast | 401, 403, 405 | 0, static | 12 to 18 |

Minimum LOD 1 requests 3,149 and 4,001 triangles for the two young trees and 1,282 and 1,190 for the ferns at closest range. These are authored counts. Actual draws, transitions, cold synchronous loading of used assets, GPU time and cooked references need measurement.

## Repeatable comparison

The original Valley159Q.log contains 1,974 adult records and six forest stamps. At standing frames 24, 96 and 408, the adult pivots within 14 m and ±41.5° of the heading were 3/5/1 for 232, 4/5/1 for 204 and 3/2/0 for 17437. This is a bearing check only. Q06 and Q25 show bright runs of grass between trunks. Q16, Q34 and Q53 are useful sparse bank controls. Q44 is a menu.

Use the same solo survey menu, enter each seed and walk the terrain. Move with WASD, turn with arrows, use Space for the high view, F to switch to the bank and back, then Escape. F changes sites. This route cannot demonstrate continuous travel between them. For a paired editor capture use the existing BookRoute runner at 24 Hz with `-ProvincePassage -ProvinceFloorAudit` and these checks.

```text
python -B Tests/WayfinderII/SurveyWalk.py 232 204 17437
python -B Tests/WayfinderII/SurveyWalk.py 232 204 17437 --check candidate.log
node Tests/Landscape/SurveyFloor.mjs Valley159Q.log candidate.log
```

Inspect the same low views and an unselected heading. Look for varied fronds at tree bases, small litter caught around them and intermittent taller shoots. Keep clear paths, sparse banks and open patches. Reject floating litter, unsupported stems, repeating lanes or obvious popping. Compare startup and walking separately without readback or capture.

**PASS, isolated log analysis.** The JavaScript comparison ran in V8 on extracted control records. One simulated six-window input with 48 living plants and 24 litter pieces per window and remapped render indices passed. All 27 altered cases were rejected, including wrong parent species on each litter code and overflow on either quota. These exercise the checker only.

**NOT RUN.** The C++20 grouping fixture `Tests/Landscape/SurveyFloor.cpp` needs `Source/UnwrittenLands` on the include path with assertions enabled. V3 integration, UE compilation, actual plant registration and GPU readback, capture, performance, packaging and visual acceptance remain with Core.
