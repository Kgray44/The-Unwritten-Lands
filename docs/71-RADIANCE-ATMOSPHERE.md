# 71 · Atmosphere, living air and material response

[Radiance](69-RADIANCE.md) · [Shared weather](15-ENVIRONMENTAL-SIMULATION.md) · [Aesthetica](50-VERDANT-AESTHETICA.md) · [Zephyr](57-VERDANT-II-ZEPHYR.md) · [Routes](74-RADIANCE-QUALIFICATION.md)

> **Forest transport.** Test [the conventional treatment and hardware arms](77-RADIANCE-III.md) under a fixed canopy. Trace a moving opening from cloud to terrain, then branch shadow to illuminated air. Separate fog occlusion from hardware indirect light. Compare sheltered motes with clear foreground air.

## Two kinds of sunlight

**Valley scale.** Choose an overlook with a near ridge, distant slope and water. Record the active map light, Sky Atmosphere, Volumetric Cloud layer and material, atmospheric light index, cloud shadow strength on surfaces and atmosphere, shadow extent, sampling and aerial perspective. Check sun and moon separately. Trace the shared time and weather inputs through Sunset.cpp and WindFront.cpp. An editor trial or moon setting cannot establish the active sun configuration.

Move a broken cloud bank across the sun using the admitted weather controls. Light the distant ground through genuine openings. Align the bright patch, shadow direction, cloud drift and visible shaft. Compare cloud shadows on and off, clear sky and overcast at fixed exposure. Tune coverage, optical density, scattering and shadow extent before increasing resolution or samples. Check distant mountain contrast, low sun, camera motion and the horizon. Reject painted shafts, screen-aligned streaks and permanent beams in overcast.

**Forest scale.** Pick an occupied gap with moving foliage, nearby moss and a darker background. Inspect volumetric fog enablement, density, height, start and view distance, scattering distribution, directional scattering and shadowed light. Test modest local moisture where supported. Verify occlusion from trunks and the canopy with the sun off screen. Close the gap, turn away, walk across the shaft and let branches move. Watch for temporal smears, grid steps, halos, shadow leaks and washed-out blacks. Keep clear air between layers. Screen bloom cannot substitute for scattered light.

Keep light travel and weather coherent between cameras and peers. Compare separate costs for clouds, cloud shadows, volumetric fog, shadow projection, skylight updates and reconstruction. Revisit Living Horizon O03 findings before increasing samples. Inspect initial weather transitions and two-view pressure separately from a warm solo walk.

| Condition | Look for | Reject |
| --- | --- | --- |
| Clear midday | Sparse shafts, crisp shade and natural greens | Constant orange haze |
| Damp morning | Low mist in sheltered ground, long shafts | Uniform fog at every height |
| Golden hour | Warm side light, cool open shade and translucent leaf edges | A yellow cast on skin, water and the UI |
| Deep canopy | Narrow changing pools and readable bark | Light through solid trunks |
| Post-rain | Broken cloud light, wet glints, lingering drops | Dry dust during soaking rain |
| High ridge | Long atmospheric rays and moving valley light | A beam following the camera |
| Moonlit woods | Restrained silver-blue separation | Daylight brightness and glowing pollen |

## Living air

The reviewed Horizon.h exposes WoodlandDriftBudget with a default and editor maximum of 24. Zephyr also clamps against its pool and requires suitable local state. This bounds a particular draw list. Measure emitted, simulated, visible, submitted and actually readable particles separately. Check canopy and valley prerequisites outside Wildwood. Raising one property may change nothing.

V7 owns source selection and motion. Use the same wind, gust phase, shelter, humidity, wetness, vegetation parents, water and foot contacts. Preserve grounded debris and real contacts. Compare the current batch to a separate lightweight cosmetic layer for fine airborne particles. Evaluate Niagara GPU simulation only where installed, supported, cookable and measurably useful. Keep an inexpensive fallback. No duplicate weather, gameplay collision or network replication for decorative grains.

| Candidate layer | Exploratory simultaneous population | Visual test |
| --- | ---: | --- |
| Detailed nearby leaves, seeds and twigs | 32–96 | Shed from a plausible source, tumble and settle |
| Nearby pollen and dust | 150–400 | Visible in backlight, almost absent in shade |
| Broader fine airborne motes | 500–2,000 | Patchy depth, quiet intervals, no luminous wall |
| Local insects | 10–60 | Sheltered clusters, brief changes of direction, no duplicate wildlife |
| Distant falling leaves | 50–200 | Small crown-driven bursts with distance fade |

Test one layer at a time against the existing baseline. These are exploration ranges, never minimums or simultaneous requirements. Reduce them when a smaller population reads better. Prefer a few legible particles crossing actual light to hundreds fighting the background. Vary size, phase, angular motion, lifetime and color. Use light direction, occlusion and scattering response, limited highlights, soft depth intersections and near-camera fade. No permanently emissive glitter. Avoid a camera-attached snow globe. Test with and without temporal accumulation, lens focus, rain, high wind and a fast turn.

Bound spawn work, translucent overdraw, update rate, pool memory and draw distance per quality level. Fade rather than pop across thresholds. Test density changes in a stationary world, during sprint and on return. Keep accessibility controls and reduced effects. Do not let cosmetic particles obscure terminal selection, faces or field photography.

## Shader work with domain owners

Begin with one backlit leaf cluster and one worn workshop fitting under the same moving sun. Compare baseline and candidate at arm's length, walking distance and the next LOD. Inspect base color, normals, roughness, shading model, mips, specular aliasing and final light. Separate material changes from exposure. Reuse editable parents and instances. Preserve provenance and native authoring.

| Family | Work | Failure to catch |
| --- | --- | --- |
| Foliage and grass | Thin transmission, vein masks, two-sided shading, directional variation and correct wind history | Wax, neon green and crawling tips |
| Bark, moss, rock, earth | Multiscale normals, breakup, embedded litter, mineral roughness and wet transitions | Repetition, plastic shine and floating moss |
| Cape, hair and skin | Woven fiber sheen, folds, anisotropy, restrained wet response and natural skin | Glittering threads, ghosted edges and orange faces |
| Leads, gears and metal | Stable insulation highlights, machining direction, wear and oxidation | Buzzing edges or illegible contacts |
| Water and snow | Fresnel response, absorption, underwater scattering, filtered snow glints and soft transmission | White sheets, unstable sparkles or broken water lighting |

Use the shared wetness response, existing Hydrology and material ownership. Verify shader permutations, instruction and texture pressure, streaming, first use, lighting cost and lower presets before promoting a family.

[Epic · Sky Atmosphere](https://dev.epicgames.com/documentation/en-us/unreal-engine/sky-atmosphere-component-in-unreal-engine) · [Volumetric clouds](https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-cloud-component-in-unreal-engine) · [Volumetric fog](https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-fog-in-unreal-engine)

## Visible air and physical air

Read shared wind for mist, shafts through moving particles and waterfall spray. Preserve diffuse shelter and dry interiors. Volumetric quality, glare, exposure and particle density cannot author heating or lift. Repeat one crossing on low and high effects with matching flight traces.

[Living Air · world responses](Weatherglass/Living-Air/Consumers.md)
