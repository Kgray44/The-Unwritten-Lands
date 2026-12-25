# Hanami physically bounded atmospheric aerosol concentration study

Scope: new separate private native optical research, not ordinary Hanami or
Wildwood defaults, not an aesthetic tint or measured weather calibration.
No engine modifications, no asset edits, no active preview changes.

## Why this narrow test

Actual prior 9d08 combined Hanami logs report key 8.000 lux, 4900 K,
actual captured-sky multiplier 1, realtime capture enabled, fog density
.0096, extinction1, phase .20, volume1, 60m, dry owner (rain/wet0).
These are authored artistic values and real component settings, not
measured outdoor illuminance. Older actual ForestLight171 has one visible
SkyAtmosphere with main view atmosphere and clouds enabled; current exact
Hanami atmospheric scattering/art-direction values are NOT yet measured.
A visibly milky sky could be aerosol scattering, authoring factors,
sky geometry/clouds, or exposure. Do not presume any one cause.

Epic UE5.9 [Sky Atmosphere](https://dev.epicgames.com/documentation/en-us/unreal-engine/sky-atmosphere-component-in-unreal-engine)
separates molecule (Rayleigh) scattering and aerosol (Mie) scattering.
[Component properties](https://dev.epicgames.com/documentation/unreal-engine/sky-atmosphere-component-properties-in-unreal-engine?application_version=5.9)
specify both Mie scattering and absorption coefficients, and explain
Sky Luminance Factor affects captured sky. Installed UE5.9
SkyAtmosphereComponent.h and .cpp provide actual native setters
SetMieScatteringScale and SetMieAbsorptionScale; the renderer's cooked
LUT override is separately checked. Existing source SkyAtmosphere Mie
defaults .003996/.000444 are reference engine defaults, NOT asserted actual
authored values. No proprietary KappaPT implementation is reproduced.
Its public creator description motivates independent skylight occlusion,
directional light and atmospheric realism rather than global saturation.

The trial is one relative concentration variable, .65 of existing native
Mie coefficients for the same aerosol population. Scaling both sigma_s and
sigma_a keeps single-scattering albedo sigma_s/(sigma_s+sigma_a) unchanged,
and scales extinction proportionally, leaving Rayleigh, phase anisotropy,
ozone, ground albedo, sky factors, aerial range and all source lights intact.
.65 is a clearly labeled hypothetical clear-air sensitivity endpoint, not
an observed real-world concentration or an automatic weather judgment.
If actual sky factors are nonneutral, cooked LUT override active, no unique
visible SkyAtmosphere, invalid Mie coefficients or native setter refused,
HOLD and preserve actual authored readback. Do not normalize hidden values.

## Native private pair and exact evidence

New explicit flag StudioAtmosphereAerosol=baseline or clear65. Exact new
private profile starts WayfinderTest-Studio-Coverage-Biome-HanamiNative-Aerosol-
and retains SpringFloor-V8Habitat-V9Meadow-CResearch-IrregularMeadow tokens.
Repeat actual 9d08 combined route flags (V7, V8, V9, C, irregular, stable
stream, natural passage, Indy adult, spring floor, ground petals, primary
depth, V1 ground, main offscreen coverage, hydrology and existing readbacks).
Existing fixed EV -4.614979, HWGI/VSM mode0, same solar direction.
No attended profile, no other lighting or water trial. Exact new compiled
source/copy/DLL/private approvals/normal route+full8 required before native.
Root owner alone approves and runs fresh separate profiles.

Native source records actual author properties before acquisition, both
Mie scales and unchanged atmospheric fields each actual HanamiStation,
actual captured sky/light/fog/exposure and main render-family atmosphere
flags; returns only owned scales on teardown. Captured sky radiance may
physically respond, but no artificial capture multiplier. Actual GPU
atmospheric pass not inferred merely from properties.

Use existing strict native Hanami route/parser and actual camera, asset,
primary-depth and texture/pose witnesses. HanamiAerosolEvidence.py adds
strict actual source, fixed renderer/EV, dry owner, matched baseline
and only-two-scale change/readback/restoration. Preserve any failed
arm or unmatched camera. In separately matched actual station frames,
annotate baseline-only sky excluding bloom/obstructing foliage, distant
canopy, sunlit and shaded foliage/ground, bright blossom pigment and
shaft-adjacent mixed air; never infer tissue species or physical depth
from color alone. Measure encoded SDR clipping/chroma/luma/local contrast
and actual available pre-tonemap scene distribution separately. Require
clearer sky/horizon depth while maintaining natural rays, shadow detail
and no unacceptable loss of distinct canopy color. The no-ray VSM sun
stays fixed; previous .20/.45 phase test only subtle forward haze, not
clear carved shafts. Actual prior local exposure .60→.85 raised clipping,
direct key 8→6 did not produce desired vibrancy, GI screen sequence held
on repeated-state drift. Do not combine these variables.

No native execution, no UE compilation, no release or default promotion.
If the candidate only changes color, increases clip, makes forest less
readable or lacks a causal stable matched view, HOLD.
