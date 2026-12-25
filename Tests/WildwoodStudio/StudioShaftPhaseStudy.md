# Radiance III independent shaft phase witness

This test is a source-only additive study. No normal defaults, material, exposure,
surface-cache, hardware mode, density, sun intensity, or authored geometry are changed.
The user reference calls for distinct angular shafts in mostly clear woodland air.

Primary sources:
- https://rre36.com/kappapt
- https://rre36.com/projects/kappapt/supporter-updates-2023-09-kappapt-rework
- https://dev.epicgames.com/documentation/unreal-engine/volumetric-fog-in-unreal-engine
- https://dev.epicgames.com/documentation/unreal-engine/lumen-technical-details-in-unreal-engine?application_version=5.9

UE5.9 VolumetricFog.usf uses HenyeyGreensteinPhase. The trial changes only g
from .20 to .45, not the amount of energy scattered. At 23 degrees the
analytic phase ratio is approximately 2, at 90 degrees .67. This is not an
image prediction or solution to dark GI. Ray-traced sun, VSM and traced fog
are separately measured. Current actual Studio 241b ordinary HWGI/VSM mode0
has key 8 lux, 4900K, phase .2, density .0096, extinction1, volume distance
60m and directional scatter1. This matches the guarded baseline.

Future native: paired fresh private 1280x720 profiles, exact same retained
binary/source, seed/camera/geometry/time/weather and fixed EV -4.614979.
Use existing Studio coverage route with -StudioReferenceVolume
-StudioLightingReadback -StudioMaterialMatched -StudioLightTransport=baseline
-StudioFixedEV=-4.614979 and -StudioShaftPhaseStudy=baseline or phase45;
profile leaf WayfinderTest-Studio-Coverage-ShaftPhase-<unique>.
Require actual admitted, repeated stage expected=actual, all existing physical
owner and per-frame pre-tonemap/renderer/texture evidence, actual RT enabled,
HWGI and VSM active, hit mode0, ray sun0, identical actual fog grid/slices
and RT fog injection, same camera (including sun cosine). Fail on missing
or changed owner; no silent fallback. Compare actual shaft contrast within
matched adjacent ray/clear-air ROIs and dark woodland/bright sky clipping
at fixed pose, including across multiple view bearings; hold if side shafts
or air separation suffer. Do not infer shaft improvement from raw brightness.
Only then test movement and GPU cost; no HDR claim from SDR evidence.

Near-zero dark GI is independent: Epic documents skeletal Surface Cache
cards around pre-skinned bounds and screen-first tracing. Use actual same
camera/geometry/EV with final gather ScreenTraces on/off and independent
reflection screen tracing unchanged in a separate future diagnostic. No hide
geometry, fake GI, key/sky gain or hit mode1. Surface Cache coverage or
screen-dependent irradiance is evidence of representation limits, not a fix.
