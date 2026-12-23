# Environment, lighting and rendering
Visual goal: a grounded, cinematic coastal wilderness with convincing scale and natural variety. Prioritize a beautiful walkable vista over quantity of biomes. Realistic shading and art direction, not gratuitous effects.

> **Physical Light.** Use [77](77-RADIANCE-III.md) for directional sunlight, volumetric occlusion, broken cloud, selective humid air and evening color. The [actual canopy](78-LIVING-CANOPY.md) shapes light. Require separate evidence for hardware shadows, volume shadowing and indirect lighting.

## Every slice

Use the [coastal walk](13-VISUAL-FIDELITY.md) to evaluate the experience from both cameras while moving. Drive foliage, waves, light and ambience from [shared weather inputs](15-ENVIRONMENTAL-SIMULATION.md). Compare image quality and [frame pacing](14-PERFORMANCE.md) at the same settings before and after integration. Start with the available route even if the ocean has yet to arrive.

## Environmental art minimum

Follow [Lantern Hollow](135-LANTERN-HOLLOW.md) from ground contact to the horizon. Fit licensed or original professional assets to local substrate, drainage and canopy. Blend soil into rocky shoulders, seat roots and outcrops, and give built objects credible supports and materials. Inspect shaded interiors, bright edges and exposed terrain under matched light before tuning exposure.

## First visual pass
Terrain: elevation/slope/blend masks, macro color variation, close detail normals, damp coastline, rock outcrops and sand where appropriate. Avoid checker patterns, tiled textures, uniform grass and harsh biome boundaries. Use native material master and instances, parameters and named texture slots. Geometry and collision independent of cosmetic displacement.
Vegetation: small compatible asset set (trees, grass, shrubs, rocks) with variations, clustered distribution, wind where available, scale bounds, slope exclusion and clear paths. Use HISM/PCG/foliage tools as appropriate; enforce collision for large trunks/rocks, not every grass blade. Cull/LOD by distance; use Nanite only where version and geometry support it; evaluate foliage overdraw and masked material cost.
Atmosphere: native Directional Light, SkyAtmosphere, SkyLight, ExponentialHeightFog, optional VolumetricCloud, exposure controls. Compose warm afternoon/golden hour, clear shadows, distant aerial perspective, readable ground. Lumen/VSM where supported and performant; native fallbacks. Avoid blown highlights, excessive fog, crushed shadows, forced motion blur or bloom.
Water: align sea level, horizon, foam/shore transitions and reflections with terrain; see water spec. Audio: use licensed ambient loops/native assets, footsteps tied to surface where feasible, wind and surf layers. Do not claim spatial audio or weather response until present.

## Editable profiles
DA_BiomeProfile: material, species entries with weights/scale/slope/elevation/density, moisture thresholds, sound references. DA_EnvironmentProfile: sun angle/color/intensity, sky/fog/cloud configuration, exposure, wind. BP_Atmosphere actor or native actors with editable parameters; owner can replace any visual asset normally. Use data-driven weather later (clear, overcast, rain, storm), replicate weather state and time not individual particles.

## Visual QA
Capture actual in-engine views at ground level, ridge, shoreline and close foliage; at least two seeds if generator ready; first/third person; check lighting consistency, horizon seams, floating trees, collision, z-fighting, temporal shimmer and camera clipping. Compare fixed camera captures before/after with identical settings. No screenshot-only acceptance. Record FPS/frame time and GPU memory when measurable. Optimize by disabling expensive features individually, not random changes.

## Performance presets
Performance, Balanced, High, Cinematic, Experimental optional. Expose resolution scale/upscaler choice, shadow quality, GI/reflections, foliage density, cloud/fog and water quality. Balanced aspirational 60 FPS at 2560x1600 using appropriate upscaling on RTX 5070-class laptop, not guarantee. 1080p/1200p performance fallback. Keep playable while shader compilation completes; measure warm/cold separately. Cinematic may run slower for photos; never make it default if unplayable. Use native scalability/TSR first; optional DLSS only via compatible, licensed plugin and explicit install rationale.

## 2026-12-18 · Tangible playable progress

Core and Fidelity prioritize terrain/material blends, plausible rock and vegetation distribution, atmospheric depth, cloud shadows, weather-dependent light, wetness and coherent wind in the existing Windward map. Compare stable viewpoints and moving routes across Morning Stillness, Golden Coast, Passing Squall, Ocean Tempest and Moonlit Waters; demonstrate what the player will see, hear and feel in ordinary gameplay. Preserve environmental scale and quality; added polygons/density are not a proxy for beauty. Record remaining defects (including water reflections) and matched costs. See [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · The First Expedition expansion (current scope)

Living Landscape ([guide 36](36-LIVING-LANDSCAPE.md)) builds major scenic regional content: meadows, woodland, gorge, coves/dunes, sea cliffs, glades and mountains, richer original/licensed vegetation/geology, waterfalls/pools and atmosphere. Differentiate water/forest/rain/shelter audio, dynamic fog/cloud-light/spray, optional rainbows under supported conditions; Five Faces remain one shared physical environment. Coordinate wildlife habitat, instruments, shelter/lantern and constructed lights without duplicate world simulation. Match costs and normal gameplay, not asset count.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Use actual machine rotation, hydrology discharge and water levels, lighting and spatial machine/fluid ambience. Shared environmental wind and lighting drive actual supported device effects; no separate climate or fake generation.

## 2026-12-18 · Project Verdant

[Arbor](48-VERDANT-ARBOR.md), [Biosphere](49-VERDANT-BIOSPHERE.md) and [Aesthetica](50-VERDANT-AESTHETICA.md) provide botanically credible native assets, ecologically placed vegetation, verified PBR detail and natural sky/cloud/fog/shadow/exposure. Consume one shared weather/time/wind/wetness; no separate renderer or sky system. Evaluate native UE features and fallbacks instead of presuming experimental features available. Match visual/performance evidence under [51](51-VERDANT-QUALIFICATION.md).

## 2026-12-19 · The Living Wilderness

[Zephyr](57-VERDANT-II-ZEPHYR.md) reads accepted crown and terrain sources, local weather and flow. Use capped ambient activity, neutral-light controls and honest quiet intervals. [Aesthetica](50-VERDANT-AESTHETICA.md) owns surface response. Check dry clearing, sheltered woodland, post-rain canopy and river separately.
