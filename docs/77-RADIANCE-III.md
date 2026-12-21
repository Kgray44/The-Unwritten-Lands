# 77 · Project Radiance III · Physical Light

**Owner direction · 20 December 2026**

[Living Canopy](78-LIVING-CANOPY.md) · [Who integrates what](79-FOREST-INTEGRATION.md) · [Field comparisons](80-FOREST-QUALIFICATION.md) · [Chat addenda](81-FOREST-ADDENDA.md)

## The first walk

From the white trunks in Wildwood, follow the path in first person. Keep the green of the shaded grass, texture in pale bark and detail in the hillside. Ahead, a gap should read as bright sky framed by dark needles. Turn a little left and up. Bands of low sunlight should become distinct against the trunks, break as branches move and fade into the shade. Turn away. A cooler forest should still have depth even when no beam points toward the camera.

The owner prefers **ForestLight168Walk shot 00009**. Use **00004** to expose the broad wash on the approach. Both came from the same lighting treatment. The camera moved and turned about 23° and the exposure adapted. Compare each pose to itself under a new treatment. Judge the walk connecting them. A dramatic shaft at every angle would be an artificial result.

## Preserve the known baseline

The [Core delivery record](STATUS.md#golden-light-in-wildwood) distinguishes ordinary standalone editor Wildwood from the separately lit survey and Windows packages. Keep the earlier 55% woodland response as a historical reference and record the live settings for the new control. It combines volumetric lighting, cloud shadow response, SDR walk highlights and existing local particles. Its full-strength comparison lost distant foliage contrast. The control is a useful implementation and still misses the visual target on the approach.

In the reviewed 167LiveB route the sun was 24° high at about 4565 K. Fog density was 0.012, extinction 1.774, scattering distribution 0.414, directional volumetric intensity 1.547, cloud shadow strength 0.609 and fog distance 60 m with an 8-pixel grid and 128 depth slices. These are route observations, not defaults to impose on another biome. The 168Native editor log recorded an RTX 5070 Laptop GPU and hardware RT disabled by the project. Recheck the admitted head and current build before using any of these values.

## Light beneath a taller canopy

[Windows 177](STATUS.md#windows-177) lowered the stock clear fog density from 0.012 to 0.0096, daylight local highlight scale from 0.72 to 0.60 and bloom from 0.21 to 0.15. The selected sky patch improved but the owner still found the change too slight. Preserve this build as evidence of the starting condition.

At full daylight [WayfinderLens](../Source/UnwrittenLands/UI/WayfinderLens.cpp) now supplies 0.60 while [ShapeDaylight](../Source/UnwrittenLands/Radiance/Shoulder.h) checks a curve ending at 0.72. In the eligible solo SDR walking view log the actual incoming value, method, guard result, threshold overrides and final grade. Compare the current path to a deliberately reconciled curve. Keep the guard against unrelated profiles and avoid applying compensation twice. Treat the visible impact as unverified. Check dusk, transitions, menu, field optics and HDR exclusions.

Run [the four matched comparisons](80-FOREST-QUALIFICATION.md#compare-the-same-walk) after the scale trials. In ordinary daylight follow a branch shadow from crown to moss as it moves. Separate direct occlusion, sky fill, indirect bounce, leaf transmission, volumetric scattering and local exposure. Preserve sunlit leaf edges, dark readable spruce, pale bark texture, moving shafts and detail on the far slope. Cross the clearing both ways under natural adaptation. Repeat in low sun. Reject a result that works only at sunset or relies on global darkening.

## First intervention on the existing renderer

1. **Find the excess light.** On the same trees compare sky, sun-facing hillside, one white trunk, a shaded bark patch, grass and two adjacent lit and occluded air paths. Record final metering, scene-linear samples, final SDR codes and visible texture. Separate excessive sky or material brightness from air scatter, bloom, automatic exposure, skylight fill and local tone mapping. Change one term at a time. A darker whole image alone earns no credit.
2. **Clear the air between beams.** With Virtual Shadow Maps (VSM) and unchanged canopy, compare the current extinction with 1.0–1.35 at the same base density. Independently try directional scattering intensity 1.5–3.0 and distribution 0.45–0.85. Include the lower baseline for side views. A more forward lobe may brighten the sun-facing angle while weakening side shafts. Restore the original night, heavy-rain and authored map response. Use the shared daylight and weather transitions.
3. **Keep useful light local.** Evaluate native local fog volumes, volume materials or bounded volume particles for sheltered humid pockets. Derive eligibility from actual canopy shelter, terrain concavity, wind, height, temperature where available, wetness, creek proximity, dawn, receding rain and waterfall spray. Compare dry ridge, wet hollow and open meadow. Avoid a second climate, universal yellow veil or camera-following cones. Preserve the path beyond the beam.
4. **Test sampling separately.** Inspect real grid size, shadow resolution, distance, jitter, disocclusion and fog history. Compare supported 8, 6 and 4 pixel grids and 128–192 slices only where coarse sampling limits the result. Smaller cells can greatly increase cost. Keep the current fallback. Separate volumetric reprojection from TSR, Lumen, cloud and shadow history in motion.
5. **Recover the sky.** Check Sky Atmosphere, aerosol and molecular scattering, absorption, skylight capture and intensity, aerial perspective, sun disk, cloud optical depth, erosion, underside lighting, edge highlights, self-shadow and atmospheric occlusion. Track one real opening from a valley overlook to the same moving patch on water and terrain. Compare clear, broken, overcast, storm clearing, blue midday, amber evening and moonlit conditions. Cloud shadow maps describe broad weather patterns. Branch-scale shafts need the canopy's actual directional shadows.
6. **Grade after transport.** Compare relative daylight changes of −0.2 to −0.6 EV only after a fixed-meter comparison. Check adaptation both ways. Retain warm direct light, cool legible shade, olive spruce, emerald moss, neutral rock, warm grass, natural skin, defined blue sky and cloud edges. Keep highlight roll-off gentle and bloom restrained. Preserve [Spectrum](72-RADIANCE-SPECTRUM.md), accurate photographic exposure and independent UI luminance. Test a separate Golden Coast temperature change only after the ordinary walk holds up.

These ranges are experiments. Select the smallest effective adjustment on actual footage. Keep improvements to the conventional path moving while hardware work is pending.

## Hardware ray tracing trial

The owner requests a real hardware comparison on the target laptop. Core owns an isolated project configuration, shader build and rollback. Radiance owns the comparison with Living Horizon. Verify DX12, SM6, hardware and driver support, skin cache, shader permutations, project settings, restart requirements and actual pass execution on the installed engine. Use project-local changes. Preserve the playable fallback, settings, editor assets and shared install.

| Arm | Change from the recorded baseline | Question |
| --- | --- | --- |
| A | Current moderated VSM | Where do shadows or highlights fail today? |
| B | Best conventional treatment, VSM retained | How much does selective scattering fix? |
| C | B with ray-traced directional shadows | Do leaves, moving boughs and ground agree better? |
| D | C with verified directional volume shadow tracing, if supported | Does the fog receive better occlusion? |
| E | B with hardware Lumen and conventional sunlight shadows | Does indirect light improve without losing forest depth? |
| F | Best measured combination | Does the walk justify the combined cost on this GPU? |

Compare hardware reflections separately on river, wet rocks, workshop metal and the waterfall. Keep reflectance, water motion and camera identical. Test ambient occlusion only where the active lighting path supports it without double-darkening. Document any coupled renderer changes and mark unavailable combinations.

In the inspected UE 5.9 source, VolumetricFog.cpp contained RenderRaytracedDirectionalShadowVolume and the RayTracedShadowedDirectionalLight event. The injection control had deprecation guidance. Verify the actual installed source, supported configuration, lights, shader availability and GPU event or equivalent evidence. Hardware Lumen alone proves neither ray-traced sunlight nor fog shadowing. If the pass is unavailable, record the exact reason and advance B or E independently.

Check raster versus ray geometry for masked needles, instance transforms, wind and previous displacement, procedural branches, skinned cloth, Nanite fallback, support proxies, off-camera casters, culling and moving clouds. Reject frozen shadows, light through trunks, missing foliage or lagging silhouettes. Measure acceleration structure builds and updates, traversal, denoising, fog, Lumen, shadow passes, memory and shader hitching. See [80](80-FOREST-QUALIFICATION.md).

Map existing Performance, Balanced, Quality, Ultra and Cinematic choices to measured costs. Evaluate optional RTX and RTX Ultra only when meaningful and supported. Consider path tracing as an offline lighting reference with documented geometry and feature gaps. Evaluate DLAA, DLSS Super Resolution and Ray Reconstruction individually only with authorized compatible support. Keep a stock path and qualify frame generation separately. Preserve SDR even when the display, renderer or HDR changes.

## Motion stays in scope

Keep the [Clarity](70-RADIANCE-CLARITY.md) tests. In the local review, 143 earlier screenshot requests coincided with an unintended 0.12 blur frame. The corrected 168Walk recorded zero on all 13 shots and the 748 surrounding observations. Recheck playback, continuous movie capture and actual packaged controls. The correction addresses capture. Investigate residual softness in continuous play separately.

Test rigid motion, local deformation and camera motion independently. Compare native no-AA and FXAA diagnostic references, native TAA, stock and tuned TSR, automatic input, 75%, 85% and native. Inspect previous wind, gust phase, per-instance state, velocity, resets, history rejection, thin geometry, disocclusion, exposure, mip coverage and subpixel highlights before tuning sharpening. Keep moving branches, fine particles and the cape clear against the new light. Retain explicit blur choices and intentional optical effects.

## Technical references

[Epic · Volumetric Fog](https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-fog-in-unreal-engine) · [Hardware Ray Tracing](https://dev.epicgames.com/documentation/en-us/unreal-engine/hardware-ray-tracing-in-unreal-engine) · [Lumen technical details](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine) · [Temporal Super Resolution](https://dev.epicgames.com/documentation/unreal-engine/temporal-super-resolution-in-unreal-engine) · [Sky Atmosphere](https://dev.epicgames.com/documentation/en-us/unreal-engine/sky-atmosphere-component-in-unreal-engine). Confirm compatibility on the installed build.
