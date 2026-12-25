# Private ray-sun volumetric injection diagnostic

Ordinary HW Lumen/VSM preview and existing phase study unchanged. No engine
modifications or new GI algorithm.

Installed UE5.9 LightRendering.cpp 86–102: shadow support read-only default true.
VolumetricFog.cpp 202–207: injection defaults off, deprecated but implemented;
548–556 gates on shadow support, RayGen capability, actual ray occlusion type;
663–735 requires selected forward directional proxy and creates real shadow
volume RayGen dispatch. LightRendering.cpp 792–807: MegaLights may select
another occlusion type. Component settings alone do not prove actual GPU path.

Official documentation:
https://dev.epicgames.com/documentation/unreal-engine/volumetric-fog-in-unreal-engine?lang=en-US
https://dev.epicgames.com/documentation/en-us/unreal-engine/hardware-ray-tracing-in-unreal-engine

Existing FieldVideo owner already writes injection only if Hardware and Sun
are active. Use private profile, no new owner or console override.

Fresh private same compiled native source, root admission binds exact actual
copy, DLL, normal route/full8 and content approvals. Two profiles from
StudioRayFogInjectionEvidence.profile: RayFogOff vs RayFogOn. EXACTLY Fog=0/1
differs. Hardware=1, Lumen=1, Sun=1, Samples=1, Reflections=0, no unsupported
hit-lighting mode; VSM retained for other lights. Both use existing private
shaft route baseline, -StudioShaftPhaseStudy=baseline
-StudioRayFogInjectionWitness -StudioReferenceVolume -StudioMaterialMatched
-StudioLightTransport=baseline -StudioFixedEV=-4.614979, normal coverage and
readback flags, fresh separate Saved roots and hidden offscreen editor-game.
Same seed, fixed camera, solar shaft aim, V1 textures, 1280x720. Both phase=.20,
no other lighting/grade/weather changes. Do NOT use VSM sun as injection-off
control. Previous real .20/.45 result only modest haze, not clear carved beam.

Read actual device/component eligibility and all five camera images; strict
material/scene color/camera gates retained. Capture real UE gpu,frame trace,
with actual independent trace-aligned shot windows. TimingInsights.ExportTimingEvents
GPU0-* exact columns in gpu_pass_window. Retain trace and raw export hashes.
Each aligned window needs >=3 complete actual GPU fog scopes per arm, directional
injection pass consistently nested in trial, absent control. Missing GPU events
or ambiguous time correspondence HOLD; never substitute CPU scopes, duplicate
parent plus child timings, or infer GPU execution from settings. Historical
actual trace shows GPU VolumetricFog scope names, not this new trial dispatch.

Freeze baseline ROI before trial. Inspect actual shaft/adjacent air contrast,
deep foliage/ground, clipping, temporal noise and GPU p95/p99 under same quality.
Mixed leaf/air ROI is not a direct physical scattering measurement. Ray sun
itself may differ from user's preferred VSM; report separately, not attribution
to injection. No auto release or default promotion.
