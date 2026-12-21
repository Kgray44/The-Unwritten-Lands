# Highwood lighting and display guide

This guide records Windows 179. The [subsequent Forest eye study](ForestEye.md) adds one step immediately to the left of zero. In that revision move left once more to reach each of the fixed Eye limits listed here.

## Playing the change

Use **Highwood.cmd** after Windows 179 passes its launch checks. Play.cmd retains the original world. F10 → Explore Verdant Valleys → Wildwood. Pick Wildwood itself. At arrival turn around to face west. Walk about 23 m (roughly 5.4 seconds at the tested speed), stop for six seconds, look towards the sun, turn away and look down at the grass. Turn east, walk out into the light and stop again. V changes perspective. T starts the ten-second evening change. Return beneath the same trees.

Hardware global illumination (GI) uses the GPU's tracing hardware to estimate bounced light. Direct sun shadows, fog shadows and specular reflections are separate rendering decisions. Highwood enables hardware GI and reflections, with virtual sun shadows and no additional skylight, on an RTX 5070 Laptop GPU at first launch if the engine allows hardware tracing, Lighting and Reflections are High or above and there is no saved hardware choice. This leaves the existing quality levels, resolution, save, terrain, crowns and equipment alone. A saved Off wins. Play.cmd retains its own settings. A different adapter needs explicit opt-in.

Open **F10 → Settings → Graphics → Light**. For the original look choose **Scene → Scene preset → Hardware GI** or **Light → Recommended**, then Apply. For configuration C, move right one step from Hardware GI on the Scene preset row. Select **Ray sun + mist · zero**. This keeps Epic, hardware Lumen and Surface cache, with one sun sample, ray-traced directional shadows and shadow injection in volumetric fog. Highwood shade stays at 0.0000. Apply and restart the game after changing Hardware rays. Switch back to Balanced and restart for software Lumen with virtual shadows. To recover from a bad launch run the managed Play.ps1 with -Highwood -SafeLighting. It starts in SDR without ray tracing for this session. A startup marker also requests a safe session after an interrupted first 30 seconds of a hardware or HDR start. This cannot recover failures before the game creates its HUD.

## Controls

Graphics tabs are Scene, Detail, Light, Air and Image. Click a tab or use [ and ] or gamepad X and Y. Page Up and Page Down or the shoulder buttons change settings categories. Apply saves the draft, Cancel discards it. Reset changes restores the saved draft. The Light, Air and Image category resets remove their overrides. An engine or launch override can take priority. A setting describes the request, while the Light status and last raster readout help check effective behavior.

| Page | Choices and effect |
| --- | --- |
| Scene preset | Performance uses Medium, Balanced High, Quality Epic, Ultra Epic with 4 px fog cells and 8 px probes, Cinematic the Cinematic groups. Hardware GI uses Epic, hardware Lumen, virtual sun shadows, surface cache and Highwood shade 0. RTX uses High, hardware Lumen, sun, mist, one sample, zero added skylight and surface cache. RTX Ultra uses Epic, two shadow samples and hit lighting for reflections. Custom indicates a mixed profile. Presets retain texture quality, render scale and calibration. |
| Scene and Detail | Low, Medium, High, Epic or Cinematic individually for shadows, lighting, reflections, effects, post processing, view distance, anti-aliasing, textures, foliage, material shading and landscape. Engine scalability and asset availability govern actual coverage. |
| Internal resolution | Auto, 75%, 85% or native. Auto can be lower. Check the last render and output sizes. Disable dynamic resolution before selecting a fixed scale. |
| Light | Hardware rays selects hardware acceleration after restart on supported devices. Ray traced sun controls the movable atmosphere light. One or two samples per pixel. Ray traced mist needs that sun and volumetric fog. Leaving mist off can produce luminous haze under the canopy. |
| Light → Hardware Lumen | Shared GI and reflection tracing switch. Use High or better for both. Hit lighting offers the surface cache or reflections-only hits. Diffuse GI remains cached. Quality can restrict full hits. Secondary bounces still use the cache. Separate water materials keep their own paths. |
| Highwood shade | Zero is the untouched artistic reference. Move left from zero for Eye +1, +2, +3 or +4 EV. These use only exposure compensation, without any skylight leak or extra shadow grading. Continuing left reaches the older Adapt 1, 2 and 3 choices with added light. Move right from zero for a fixed skylight contribution. Steps 1–16 request .0025, .005, .0075, .010, .015, .020, .025, .035, .050, .10, .25, .30, .35, .40, .45 or .50 times daylight. Daylight only, on the Highwood walking lens with hardware Lumen. The 4 m skylight contribution is artistic and can brighten other occluded surfaces. |
| Air | Auto or fog grid 16, 8, 4 px and cloud maximum 64, 128, 256 samples. Auto/off/on for contact shadows and Lumen short-range AO. Contact shadows need authored length. Shadow distance Auto, 65, 100 or 140% for distance-scaled paths. Virtual clipmaps have independent reach. Indirect detail Auto or 32, 16, 8 px probe spacing. |
| Image | Default, FXAA, TAA, TSR or off. Sharpen default, 0, .25, .50 or .75. Dynamic resolution default/off/on where supported. Walking lens default/off/on for depth of field (8 m focus), bloom (.25), flare (.35), grain (.15) and color fringe (.4). Photography retains its own lens. |
| Display | Windowed, borderless or fullscreen. Available resolutions depend on mode and screen. VSync on/off. Frame limit unlimited, 30, 45, 60, 90, 120, 144, 165 or 240. Monitor and refresh selection stay with Windows. |
| Display → HDR calibration | SDR brightness −10 to +10 for midtones. Native HDR off/on when detected. Peak 300–2000 nits in 50-nit steps. Paper white 80–300 and interface white 60–300 in tens. Near black −4 to +4 and HDR exposure −1 to +1 EV in tenths. Recommended uses the monitor estimate when available, otherwise 600 nits, paper 200, UI 160, neutral shadow and EV. Restore previous before applying, or Esc during preview. |

## Output and fallback

The game matches the window to an active Windows monitor, consults Windows color state, Unreal support and DXGI, and stores confirmed calibration under a hash of the display path. Apply opens a 15-second preview with Revert focused. Keep changes explicitly. Loss of focus or screen mismatch during calibration cancels it. A failed HDR transition has a four-second grace period. A changed or unsupported output falls back to SDR. The confirmation checks engine HDR, viewport HDR, output encoding and matching buffer format (10-bit PQ or FP16 scRGB). Desktop color space is a separate monitor observation. The neutral steps are rendered after tone mapping with near-black, diffuse and peak references. Check these on the physical panel. SDR images cannot certify HDR.

On the AERO the active NE160QDM-NYJ internal panel reported 2560 × 1600, 165 Hz, 8 bits and SDR. Windows did not report an active HDR path. No MSI OLED was connected. The saved Highwood preference was borderless 2048 × 1280, 100% scale and Epic groups. The offscreen editor tests rendered on an RTX 5070 Laptop GPU, Direct3D 12, SM6 and DXR tier 1.1 at 1600 × 900. The adapter reported 8151 MiB dedicated memory. Offscreen tests had no physical presentation window. The live OLED adapter, swap chain, luminance, UI, hot plug, mode changes, sleep and reconnect remain unverified. No system display, driver or engine changes.

For the OLED use the monitor's currently selected mode and its calibrated peak, start at paper 200 and UI 160, then check bark, bright clouds and text against the reference steps. Use the Windows HDR setting on the intended panel before launching. Leave fallback SDR enabled when HDR is unavailable.

## What changed beneath the trees

The new forest still has 8,922 originals, 8,594 physical carriers and 3,608 higher crowns. Two things made it look brighter than expected. The histogram meter compensated when we reduced skylight, and local contrast lifted the shadows. In direct ray-shadow tests without directional fog injection, haze also appeared bright inside the trees. The conventional correction blends the daylight minimum from −10 to −5.36 EV and local shadow contrast from .73 to .96 with canopy cover. It leaves the sky intensity, highlight scale .60, threshold .15 and strength .75 intact. The 2 m coverage estimate falls off with altitude, weather and night. The same meter applies in the hardware versions.

At the 6-second pause, the conventional change reduced the exposure multiplier from 149.45 to 58.08 even as measured scene luminance rose from .001696 to .001750. Halving sky light alone yielded .001450 and a multiplier of 174.66. The five separate Bend views changed from 123–141 to 85–98 in lower-window luma. See [Shelter](../../STATUS.md#shelter).

### Matched development editor trials

Actual 1600 × 900 SDR frames. Luma is a mean 0–255 code over the same lower rectangle, not illuminance. Each timing uses 304 movement samples, excluding inputs and capture frames with three neighboring frames each side. Worst 1% is the reciprocal of the mean of the four longest frames. All times in ms, memory in MiB, local usage from the CSV. Instruments and an extra settled GPU capture on hardware runs affect cost. Single runs cannot predict full-panel frame rates.

| Test | Shaded luma | Frame median / p95 / p99 | Worst 1% fps | Median GPU | Local |
| --- | ---: | --- | ---: | ---: | ---: |
| 178 exposure replay | 122.53 | 32.09 / 40.13 / 42.33 | 22.8 | 31.53 | 3542 |
| Shelter, software GI | 66.53 | 33.00 / 44.68 / 49.77 | 18.9 | 32.84 | 3548 |
| Ray sun only | 133.52 | 26.03 / 33.11 / 36.55 | 26.6 | 24.57 | 3089 |
| Ray sun and mist, software GI | 66.81 | 31.36 / 37.48 / 39.56 | 24.8 | 30.11 | 3085 |
| Original Hardware GI | 0.19 | 31.00 / 40.47 / 46.03 | 13.3 | 29.72 | 3626 |
| Hit reflections, virtual shadows, .02 sky | 5.90 | 33.17 / 44.85 / 65.36 | 13.2 | 31.43 | 3741 |
| Hardware GI, ray sun and mist, .10 sky | 35.80 | 30.17 / 36.06 / 37.69 | 25.8 | 29.30 | 2969 |
| Hardware GI, ray sun and mist, .25 sky | 73.90 | 31.38 / 35.90 / 37.55 | 25.8 | 29.98 | 2938 |

Original Hardware GI is the owner's preferred appearance. In the deepest view 99.936% of the sample fell below code 10. That still fails the independent dark-detail test. The adaptive choices are intentionally opt-in. The .10 combination missed the same 1% threshold at 1.022%. The .25 combination passed but the owner disliked its look. The conventional clearing changed 136.15 → 135.92 and evening shade 120.47 → 65.73. At .25 the corresponding results were 140.09 and 71.86.

The Windows project compiles ray shaders and compute skin cache and retains software distance fields. Traces included scene building, Lumen direct and screen-probe hardware passes, inline dispatch and cached reflection tracing. A separate hit-lighting run used ReflectionHardwareRayTracingRGS. The .25 combined settled profile included a 6.64 ms single-sample directional shadow and a 4.24 ms ray-traced directional fog shadow. Median resident tracing geometry was 72.3 MiB, peak 98.4 in that walk. These are individual GPU observations. They do not certify each moving mask, skin, procedural component or off-camera caster. No assumption of identical wind deformation, contact, denoising or distance transitions across representations. Water-specific reflections, photo and winch presentation, remote play and OLED output still need separate qualification. No vendor reconstruction plugin was added.

### Controlled Highwood walks

All eight walks used the same executable, Epic groups, lighting mode 0, ShadeMode 3, 1600 × 900 output, the same 12,530 placement records and nine aiming events, and a repeatable input timeline. Read **A–H** in the viewer by effective values. For the matched A replay use GIA. GIB disables fog shadow injection. GIC restores it. GID, GIF, GIG, GIH and GII test .005, .010, .015, .020 and .025. GIE is an extra .0075 check. Run IDs are historical, so use the effective value rather than inferring it from the last letter. The original Cache images are retained unchanged. There is no independent ray-traced fog shadow for the virtual sun in this path.

GPU evidence comes from the actual D3D12 profile rather than the requested mode. At frame 1186, B spent 8.999 ms on a single-sample shadow and 1.408 ms on the shadow denoiser. C measured 7.276 ms shadow, 1.653 ms denoiser and 5.153 ms on the ray-shadowed directional light in fog. These are individual events. Different scheduling and overlapping GPU work mean that adding event times is not a frame-time estimate. The complete walks include moving foliage, turns, 1P and 3P, a return trip and sunset. Individual motion clips focus on entry and settling.

| Walk | Edge | Under cover | Towards sun | Away | Looking out | Golden edge | Golden cover | Golden sun | GPU median | Frame p95 | Peak local |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Cache | 42.42 | 0.19 | 32.45 | 3.26 | 53.42 | 103.83 | 0.19 | 21.27 | 29.72 | 40.47 | 3626.4 |
| GIA | 40.3 | 1.18 | 35.82 | 4.01 | 53.18 | 104.25 | 0.29 | 22.3 | 26.71 | 35.2 | 3623.46 |
| GIB | 92.84 | 26.61 | 113.59 | 26.8 | 142.98 | 126.95 | 11.35 | 136.56 | 24.59 | 31.35 | 2933.57 |
| GIC | 48.36 | 0.21 | 35.03 | 1.38 | 54.58 | 104.0 | 0.2 | 24.14 | 30.7 | 37.7 | 2963.2 |
| GID | 51.84 | 0.98 | 37.27 | 7.82 | 57.61 | 106.29 | 1.49 | 26.99 | 26.32 | 31.55 | 2938.7 |
| GIE | 51.13 | 1.61 | 37.73 | 3.95 | 58.02 | 107.57 | 1.87 | 27.0 | 26.37 | 32.21 | 2972.27 |
| GIF | 52.48 | 2.36 | 38.22 | 4.55 | 58.3 | 108.42 | 3.38 | 29.35 | 27.83 | 35.44 | 2934.33 |
| GIG | 55.33 | 4.05 | 41.25 | 6.94 | 59.19 | 110.28 | 3.99 | 30.0 | 27.88 | 32.89 | 2968.57 |
| GIH | 72.59 | 5.87 | 42.22 | 9.6 | 59.35 | 112.25 | 5.87 | 31.78 | 27.51 | 33.65 | 2937.96 |
| GII | 63.3 | 7.83 | 47.67 | 10.48 | 61.68 | 113.8 | 7.79 | 34.05 | 26.56 | 32.53 | 2932.4 |
| Eye2 | 43.34 | 2.22 | 33.15 | 9.18 | 52.79 | 104.47 | 7.77 | 24.52 | 26.85 | 36.89 | 3625.46 |
| Eye3 | 38.36 | 5.48 | 32.27 | 17.81 | 53.02 | 103.95 | 9.07 | 22.89 | 28.36 | 37.01 | 3652.84 |
| Eye4 | 52.49 | 15.17 | 33.35 | 26.15 | 53.04 | 104.01 | 10.13 | 22.11 | 26.71 | 34.75 | 3655.59 |
| EyeMist | 47.86 | 5.48 | 34.79 | 11.72 | 54.79 | 104.05 | 5.28 | 24.15 | 26.05 | 30.9 | 2939.78 |
| Faint | 40.21 | 2.4 | 33.22 | 4.75 | 52.22 | 104.13 | 2.57 | 22.95 | 27.74 | 34.97 | 3591.84 |
| Soft | 50.11 | 7.39 | 32.44 | 17.5 | 53.13 | 104.41 | 6.72 | 20.89 | 28.24 | 38.92 | 3657.03 |
| Dusk | 45.53 | 19.6 | 33.77 | 18.12 | 52.93 | 103.82 | 16.67 | 21.03 | 27.1 | 37.99 | 3625.96 |
| Mist | 50.42 | 16.56 | 35.49 | 24.22 | 54.38 | 103.95 | 17.11 | 26.17 | 26.75 | 33.02 | 2933.59 |
| DeepEye | 58.59 | 16.64 | 32.98 | 22.73 | 53.56 | 104.08 | 15.82 | 42.58 | 27.14 | 36.71 | 3592.71 |
| AllEye | 57.01 | 17.97 | 35.15 | 21.93 | 55.07 | 103.99 | 16.52 | 25.79 | 27.02 | 31.97 | 2966.89 |
| HitFill | 57.66 | 5.9 | 42.71 | 8.63 | 57.84 | 112.12 | 6.4 | 29.83 | 31.43 | 44.85 | 3746.51 |
| Rich | 92.0 | 35.8 | 71.87 | 39.72 | 77.54 | 130.83 | 35.15 | 57.4 | 29.3 | 36.06 | 2969.31 |
| Together | 124.92 | 73.9 | 106.28 | 78.26 | 103.04 | 140.12 | 71.86 | 91.14 | 29.98 | 35.9 | 2966.32 |
| Original | 46.55 | 1.81 | 34.34 | 7.39 | 52.93 | 104.78 | 0.2 | 23.14 | 31.56 | 42.37 | 3590.78 |

### Separating the lost detail from exposure

The original and Shade 5 both expose the toward-sun image at about 58.08×. The older Rich run reports .100, Together reports .250 and HitFill .020. Those are the actual camera settings. Reusing historical command indices would be misleading because the test scale changed. Sky is an additive Lumen approximation. It is independent of shadow type.

The daylight stop has near-zero scene-linear signal before the tone curve. The original probe at (96,425) averaged 0.00000639 after removing pre-exposure, and (934,428) averaged 0.0000247. In the separate stationary controls the lower-region mean moved from 0.19 to 0.14 without screen traces, 0.31 without short-range AO, and 116.6 with all instanced geometry removed from the ray scene. The return had not settled a second later. Those exclusions are diagnostics only. They implicate instanced occlusion and history, without resolving which leaf, instance, material, acceleration geometry or surface card is responsible. Switching to software GI changes the representation as well. A general brightness change would leave that question unresolved.

The same held view at zero, .0025, .005, .0075, .010, .015, .020, .025, .035 and .050 returned 0.15, 0.49, 1.03, 1.77, 2.59, 4.37, 5.98, 8.11, 13.27 and 19.95 respectively. At .025, ranges 1, 2, 4, 8, 16 and 20 m gave 11.18, 10.31, 9.06, 7.4, 3.72 and 3.0. Each interval lasted 90 frames. Foliage motion and changing histories limit precision.

### Exposure only

The first four steps left of zero change only the walking camera's transient compensation. On a dark view beneath dense canopy, the engine bias increases by up to the selected number of stops, multiplied by the smoothed response and current daylight. A stop doubles the light multiplier before the filmic transform. No new light, leakage, gamma correction, toe, histogram range, local contrast, ambient occlusion, minimum or maximum changes are made by Eye. The owner disliked the added glow on trunks in Adapt 3. Keep the original at zero, and compare exposure first.

The Eye3 test held the near-black air and silhouette effect better than the added sky trial, with 5.48 under cover and 17.81 facing away. At the six-second stop the active renderer showed 3.46406 bias, 417.64× exposure, returning to the .5 baseline and 58.08× facing the sun. Reducing the amount inside a darker view also limits how strongly small gaps brighten. Camera exposure still changes every pixel while active. Bright spots within a very dark image may clip or bloom. Turning into a bright clearing takes time to settle. This is a gradual control, not a per-pixel exemption.

### Earlier adaptive light study

The 2 m crown field saturates both near the edge and deeper inside. The optional walking camera also reads the most recent single main-view scene luminance, discarding stale, resized, different-world and unrelated views. A 0.60 to 0.98 smooth coverage threshold and a falling 0.00230 to 0.00280 scene-luminance weight work together. The stored response approaches darkness over 1.75 s per time constant and releases toward daylight over 0.32 s. Cover tapers it again at the exit. An interruption or a new island resets the response. The nominal caps are .0075, .015 and .025. The small indirect contribution can still reach lit pixels during adaptation. The separate color correction blends over the shadow portion only, ending at 0.14 on the engine's grading curve. It has no black-level offset and changes neither global gamma nor the exposure guard. No extra light, fog or world edit. This is perceptual compensation, not a correction of the underlying Lumen geometry.

During the first adaptive trial the mean scene reading alone failed to identify a shaded view straight into the low sun. The foreground at sunset rose from 21.27 to 42.58. The final test also fades out recovery when facing the live atmosphere sun, using a smoothly increasing weight from a view-to-sun dot product of .48 to .82. This conservative protection can keep a dark patch unassisted when facing a completely obscured sun. Neither world position nor a test angle selects a shot.

The stationary Eyes experiment kept the original ray hardware and virtual shadows. In five-second intervals it alternated the unchanged eye (0.18–0.25) with separate treatments. Lumen sky .025 produced 8.11, strong shadow grading alone 5.30, local contrast alone 0.27, a .55 EV lower minimum 0.50, a softer toe 0.49, the paired .025 and lighter grading 18.93. Eye leaves the minimum, toe and grading alone.

**FAIL · diffuse hit lighting.** The independent FullHit test requested lighting mode 1 with no sun or mist rays and no skylight lift. The driver returned DXGI_ERROR_DEVICE_HUNG on frame 7, before forest entry. No image or performance result. The cause is unresolved. That mode was removed from the menu, disabled in the review launcher, and is ignored in saved preferences. The reflection-only hit path uses mode 2. A, C and the adaptive trials use mode 0 for hardware GI and reflections.

### Cache coverage

In Detail, first move to third person to clear the hidden first-person head. The final lit image shows the pawn and ground at shot 09. The next six captures are Lumen Scene, cache coverage, albedo, direct lighting, indirect lighting and geometry normals. The normals contain the tree silhouettes, terrain and character. In the coverage view 97.17% of pixels were yellow-like (R and G >160, B <100) and 0.02% pink-like. The installed UE 5.9 card-sampling shader uses yellow for no sample with an invalid mesh-card index. The alternate world cache also uses yellow for missing entries. This is an image diagnostic at one instant, not a count of missing objects. The lighting and albedo images show very little except the pawn. Investigate Lumen registration, valid mesh cards and cache data on these specific procedural, foliage and terrain components before attributing the problem to leaf opacity or replacing geometry. The cached hardware path remains available as requested.

The third-person view after returning to normal averaged 1.122. Two-sided foliage backface diffuse off/on gave 1.186/1.185. Changing the two-sided skip distance and returning it gave 1.101/1.110. This did not establish a material or ray-distance repair. Neither exclusion is applied to play. No claim of complete per-instance card, Nanite fallback or offscreen visibility coverage.

### Exposure and the trunk

The fixed near-trunk patch in Under cover (x387–449, y210–489) averaged 0.02 in Cache and the A replay, 18.50 with Adapt 3, 0.69 at Eye +2, 2.23 at +3 and 5.70 at +4. The nearby ground patch (x690–1074, y520–794) rose from 0.23 in Cache to 7.15 at +3 and 16.23 at +4. The tradeoff is visible in the far opening at x1190–1579, y120–410. Its share at code 250 or above rose from 0.01% to 0.14% and 0.24% respectively.

At the eight protected stops, zero exposure compensation was added by Eye +3 and +4. Absolute RGB error in bright interiors for Eye +3 versus Cache was 0.40, 2.24, 0.41, 0.57, 0.18, 0.47, 0.81 and 0.48. With +4 these values were 0.58, 4.34, 0.45, 0.44, 0.16, 0.30, 1.13 and 0.53. The brighter edge in +4 (lower-region luma +10.07) occurs before the lift activates. Keep that as a regression to investigate. Timing of canopy entry, view changes and streaming can matter. Neither trial establishes exact frame parity.

### Traced sun sampling

On the first 92 eligible movement frames, Var1 and Var2 measured 26.67 and 31.35 ms GPU medians. Background compiler-cache compression overlapped the first run, so treat those as descriptive only. At frame 1186 the 1600 × 900 GPU profile reported shadow / denoise / mist times of 6.126 / 1.363 / 3.998 ms for one ray and 10.742 / 0.914 / 4.275 for two. These are different events from the later temporal sample. All three test starts had a corresponding sample count on the active light.

HighwoodSamples.py aligned 24 frames of sunlit moving foliage, including identical jitter. In x690–1289 y570–835, consecutive-frame absolute SDR luma changes were 9.805 and 9.618. The fraction changing by over ten rose from 19.07% to 20.45%. In x0–329 y40–366 the mean delta increased from 1.794 to 1.829. Leaf motion, slight camera sway, scene differences and render history all contribute. The evidence does not support paying for two everywhere. C retains one.

**FAIL · four samples.** The Var4 log recorded an effective four, then DXGI_ERROR_DEVICE_HUNG at frame 27 before entering the forest. No cost or quality verdict. Four was removed from settings, startup and the review launcher. The final restricted settings passed another menu start and restart in Output179Final. The separate failure for diffuse hit lighting has no proven common cause.

### Matched footage

HighwoodMotion verified matched entry and settling for five 264-frame walks at 24 fps. In the Highwood179 viewer the original Hardware GI replay is on the left. Use the right side for Eye +3, Eye +4, Adapt 3 or C. In the last two seconds, the largest step in the motion test region was 0.18 luma codes at +3 and 0.20 at +4. These walks do not establish stability on abrupt turns or in other weather. Use the lossless stills for the darkest tones.

EyeMist combined C with Eye +3. The device reported sun, fog and hardware Lumen active with lighting mode 0. The lens reported zero leakage and gamma 1.000, with bias 3.40878 at frame 1188. Under cover the measured mean was 5.48 compared with 0.21 for C. The CPU video encoder was active during part of this walk. Its timings are included for context only.

The Eye and C choices each passed a separate settings apply and restart in the development editor. Windows 179 package smoke and human acceptance remain separate.

### Sunlight regression

The original Cache folder remains the reference. The pre-correction DeepEye trial darkened correctly at midday but failed the low-sun silhouette test. Dusk retains the earlier Adapt 3 fill with virtual sunlight and a sunset guard. Mist pairs that fill with C's shadow choices. Both are comparison options. Full-frame comparisons still vary. For example the automatic Highwood startup replay had the expected device and eye settings but failed the strict OriginalGI image test, reaching 6.253 mean absolute RGB code difference on the first steps. Variation around forest entry exists even with the additional response exactly zero.

HighwoodSun.py measures the original frame's bright interiors (all 9 × 9 samples ≥160), dark interiors (≤12), and sharp horizontal transitions (absolute change over 5 pixels >50). It uses those coordinates unchanged on the second image. Bright interiors are a proxy for lit color and detail, not a light classification. Warmth is red minus blue. Edge change is at fixed coordinates so a moving branch can change the score.

| Dusk vs Cache | Mean luma change, entire frame | Bright region mean absolute RGB error | Bright warmth change | Dark mean change | Edge change |
| --- | ---: | ---: | ---: | ---: | ---: |
| Clearing on entry | +7.27 | 1.97 | −2.76 | +2.25 | −2.44 |
| Daylight edge | +2.73 | 2.29 | −2.72 | +1.96 | +0.80 |
| Toward sun | +0.84 | 0.40 | +0.05 | +0.84 | −0.68 |
| Looking out | −0.89 | 0.49 | −0.02 | +0.05 | +0.02 |
| Clearing on return | −0.13 | 0.18 | +0.02 | +0.01 | −0.14 |
| Sunlit grass | −0.24 | 0.39 | +0.13 | −0.19 | +0.30 |
| Golden edge | −0.10 | 0.82 | −0.54 | +0.10 | +0.02 |
| Golden into light | −0.07 | 0.58 | −0.11 | +0.75 | −2.42 |

The measured response at all eight stops was zero. The first clearing remains a mismatch. Only 132 bright interiors survived at the golden edge, compared with 52,302 at the daylight edge. Changing the sun technology itself alters shadow placement even with zero sky lift. C's bright-region RGB errors were 11.42 at the edge, 8.36 toward sun and 18.20 into the golden light. The traced option remains available independently. No default switch to ray sun.

Daylight under cover in Dusk had 17.67% of lower pixels below 10, compared with 99.94% at the reference. A third-person view measured 19.12. Individual grasses, bark and the sloping path emerge while dark gaps remain. The older automated <1% near-black criterion still fails. Owner acceptance, continuous head turns, other weather, other forests and a complete subjective assessment of temporal stability remain open.

### Reproduction

Use separate fresh profiles for each capture, in sequence under the shared Unreal lease. The HighwoodMatrix reader accepts actual Height179 suffixes. Use HighwoodSun for the protected views, HighwoodSamples for the three variance captures, and HighwoodMotion for the films. The Highwood179 page is a local template filled from matching runs. No player save or graphics preferences are inputs to these tests.

- HeightStudy.py uses arm 5 with --clear --shelter --shade 3. For A use --rays 3, B uses 7, C–H use 4. For A–C use --bounce 0. D–H use 2, 4, 5, 6, 7. Use --bounce 19, 18 or 17 for Adapt 1, 2 or 3. Eye +1 through +4 use --bounce 20 through 23. EyeMist combines --rays 4 with --bounce 22. Set --rays 0 only for an automatic startup check, without a bounce override.
- VideoSettings.py Output179Eye --eye exercised the Highwood shade control at Eye +3 and verified its restart.
- VideoSettings.py Output179Sun --sun activated the actual scene preset through native menu input, applied it, then reopened the same isolated profile. The active sun reported requested=1 actual=1 samples=1 fog=1 and the device reported enabled=1 sun=1 lumen=1 lighting=0 fog=1 safe=0. Saved Shelter=0. Menu cancel, timed display confirmation and abort were included. The Hardware GI control used Output179C. Output captures are SDR.
- See the engine background on [hardware ray tracing](https://dev.epicgames.com/documentation/en-us/unreal-engine/hardware-ray-tracing-in-unreal-engine) and [HDR display output](https://dev.epicgames.com/documentation/en-us/unreal-engine/high-dynamic-range-display-output-in-unreal-engine). The runtime results above are specific to these trials.
