# Studio inland clear-film study (source-only, not authoring or visual proof)

Primary: https://dev.epicgames.com/documentation/unreal-engine/single-layer-water-shading-model-in-unreal-engine
and https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-global-illumination-and-reflections-in-unreal-engine?application_version=5.9 .
UE Single Layer Water reads background scene depth and implements a volume plus
surface BRDF; Opacity weights that split, not a measured water depth. Native
Lumen Single Layer Water reflections can be forced mirror. Do not change
reflection CVars or pretend volume optical changes fix reflection sampling.

The exact actual original M_RiverOutlet graph has inverse-cm scattering
(.00012,.00038,.00044), absorption (.0033,.0016,.0011), phase .12,
seabed-light 1, unchanged source WPO/normal/roughness. Prior fresh native
graph receipt proved exact structural connections. Actual be4c Hanami native
mesh is 66,511 faces, LakeCenter 7.537687m, outlet .493978m, falls .670694m;
UV2.X genuinely tracks depth and B clamps at 11cm. Original HLSL assigns
surface opacity .10+.13*water plus actual foam and sparkle. In a calm
non-foamy test all depth >=.11m gets .23 surface BRDF weight; volume also
attenuates, so this candidate removes only that arbitrary clear base film
weight, retaining actual foam/sparkle effects and every other material output.
The analytic existing volume one-way extinction has RGB survival
(.966,.980,.985) at .1m and (.076,.225,.313) at 7.538m normal incidence.
This is a mathematical explanation, not a native pixel or calibrated
inland-water measurement.

Author and fresh in a new D-only isolated private descriptor using
Tools/StudioWaterClearFilmNative.py. Exact prior source graph author receipt
is required through STUDIO_CLEAR_FILM_ORIGINAL_GRAPH_RECEIPT, SHA-256
1a85aeeb1a29662f17833072b7c0e6e1f588a79a54920d506795d6947c724b3c.
Preserve original asset and derivative from older study. New unique output
M_StudioInlandWaterClearFilmStudy. Fresh native verifies every expression,
order, connections/outputs, non-surface shader and defaults. No normal
workflow change; no additive transfer without root qualification.

Future private actual paired native route (only after author+fresh and
exact compiled source/asset/additive seals). Separate process arms
-StudioWaterClearFilmArm=Original|Clear; existing -StudioWaterWeatherWitness
-StudioWaterWeather=calm (then separately breeze), -StudioHydraulicWitness
-StudioHydraulicCloseWitness, -StudioLightTransport=baseline
-StudioFixedEV=-4.614979, with existing fixed-weather private profile named
WayfinderTest-Studio-Coverage-WaterAB-ClearFilm-<unique>. Existing hydraulic
geometry/collision/section and material ABI remain authoritative. Live MID
reads actual same volume coefficients and existing neutral transport values
each stage with STUDIO_CLEAR_FILM_VOLUME. Strict original vs clear mode
path readback. Current route may not expose a suitably deep and shallow
bottom in frame: HOLD rather than label unrelated views.

Before native visual comparison, an actual dry camera seat and real wet
target must be established by existing adaptive terrain/water query and
physical section contact (do not move water or add fake stones). Sample
shallow .08-.25m and deeper >2m targets confirmed by world mesh queries;
hold if unavailable or occluded. Near-normal and grazing actual camera
bearings are independently matched within each A/B. Record target-local
depth, actual bed query/normal, clear geometry and water surface, view angle,
actual active renderer/fog/reflection settings, pre-exposure and fixed EV,
actual native full raster/texture ready. Use baseline-annotated ROI on
actual visible bed landmarks and reflected same sky/distant tree, report
raster contrast and temporal movement independently. If deep optical
comparison unavailable in the ordinary fixture, create separate scoped
Hanami camera witness later; don't pretend current Hanami walk bank view
is direct bottom proof. Never infer sub-water depth from ordinary scene-depth
water-surface readback. No arbitrary global tint, reflection gain or new
wave/current simulation; existing V5/V6 held motion cue and CPU wave
owner remain separate. No underwater camera or swimming claim.
