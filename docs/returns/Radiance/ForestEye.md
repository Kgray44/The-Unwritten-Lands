# Forest eye · the walk out of sunlight

## Owner direction and controls

Use Highwood.cmd. In F10 → Settings → Graphics, select **Scene → Scene preset → Hardware GI**, then **Light → Highwood shade**. Select **Forest eye · auto** one step left of 0.0000. Apply. If Hardware rays changed, close and restart. A changed shade setting can make the scene preset read Custom. The hardware and shadow choices remain in place.

One step right from Auto restores the original. Four steps left from zero select the Eye +3 reference, five select Eye +4. These are limits on the original continuous response. The optional ray-traced sun and fog preset is still one step right of Hardware GI on the Scene page. Choose the preset first because selecting it resets shade. No existing saved shade number is renumbered. No saved settings are migrated or forcibly activated.

From solo Windward open F10 → Explore Verdant Valleys → Wildwood. Turn around at arrival. Walk west for roughly 23 m and let the ground come into view over fifteen seconds. Look up, turn to face daylight between the trunks, turn back, then walk backwards out. T starts the evening transition. Compare the sloped ground and the dark tree on the left as well as the small bright opening on the right. V switches to third person. The comparison images are SDR. The PNGs preserve more shadow detail than the compressed video.

## Light and camera ownership

The [179 comparison](Highwood179.md) supplies the original hardware Lumen and virtual sun, fixed Eye limits, old fill controls, settings fallback and HDR caveats. Keep cached lighting, zero Lumen skylight leaking, no added gamma and the existing Highwood histogram range, local exposure, scattering, materials, occlusion and fog. The new mode changes only the walking camera's exposure compensation. A bright object in a dark view still receives the same exposure. There is no attempt to brighten individual objects or force a target pixel value.

The registered HighwoodMeter is the source for the local 2 m crown field. The eye also considers shelter four and eight metres along the horizontal gaze. This is inexpensive spatial context, not a visibility query. The render extension accepts only the local game's main, single, non-stereo scene. Photography, its lens blend, the opening view and other camera targets are excluded. Each camera owns its response. Island, pawn, camera cut, movement discontinuity and missing walking frames reset it. The grid is also scoped to the view key, dimensions, scene and render target. The presentation code does not modify a light, movement, a generator input or replicated data.

The two readings have different domains. UE 5.9 PostProcessHistogram.usf multiplies by View.OneOverPreExposure before histogram binning. PostProcessEyeAdaptation.usf stores AverageSceneLuminance separately from its smoothed exposure multiplier. GetLastAverageSceneLuminance therefore supplies a delayed, trimmed measure. Do not divide it by exposure again. By contrast, the primary scene color contains pre-exposure. The grid divides by the exact positive pre-exposure associated with its source frame. It never uses a display value or reads the next frame's exposure to normalize a previous image.

The grid samples 64 × 36 scene-color points before post processing, one 18 KiB RGBA16F payload every third frame. Two asynchronous readbacks are reused. A full queue drops a request. Only completed copies can be mapped. One small raster pass and one copy are requested in this mode. The log-space distribution uses 112 quarter-stop bins with interpolated quantiles. Scene-linear RGB weights are .2126, .7152 and .0722. The central half and lower centre are proxies for the view and the path. A rock, grass, first-person kit or the third-person character can obscure the sampled ground. Thin branches and narrow beams can fall between samples. Neither this statistic nor the canopy field establishes object identity.

Discard stale readings, large pose mismatches and transfer between unrelated cameras. A view turning into open light can release immediately from solar alignment even before a new grid arrives. Recovery on entry is deliberately slower. A stop doubles the pre-tonemap signal at steady exposure. The native meter and shading history still matter. For example on the original Eye +3 route from frame 1050, the two-stop request occurred 41 frames later and the observed gain crossed four times the original 58.08 multiplier after 87 frames. When turning toward the sun at 1240, the added request fell below 0.1 stops after 27 frames and effective gain crossed that line after 30 frames. These are observed thresholds at 24 Hz, not a fixed readback delay.

## Original evidence

The coordinates below describe review regions only. The same 1600 × 900 camera and original forest were used. Luma is the mean 8-bit SDR code. Trunk uses x 375–524 and y 50–499, grass uses x 1025–1474 and y 475–799. The upper-right gap uses x 1125–1574 and y 50–349. The individual pixel tests are not calibrated light measurements.

| Capture | Trunk under cover #08 | Trunk facing away #10 | Grass at evening #24 | Gap at evening #24 |
| --- | ---: | ---: | ---: | ---: |
| Cache | 0.0 | 0.4 | 0.2 | 2.2 |
| Original replay | 0.0 | 1.8 | 0.2 | 2.2 |
| Eye +2 | 0.9 | 2.7 | 16.5 | 5.5 |
| Eye +3 | 2.7 | 7.4 | 8.7 | 8.8 |
| Eye +4 | 6.1 | 63.4 | 11.7 | 12.5 |
| Adapt 2 | 7.2 | 18.7 | 7.2 | 6.3 |
| Adapt 3 | 17.5 | 17.0 | 17.1 | 7.2 |
| Ray sun and mist at zero | 0.0 | 0.1 | 0.2 | 2.5 |
| Earlier .250 fill | 79.8 | 95.2 | 68.6 | 48.3 |

At golden hour Eye +2 shows more light on the grass than +3 despite an observed multiplier of 206.22 versus 405.13. The shrub between x 850–1124 and y 375–599 moves from 10.88 to 21.57. The camera alone does not explain this inversion. Widespread missing samples in the earlier cache visualization merit separate investigation. These results cannot distinguish a material or normal defect from a moving shadow, view-dependent Lumen history, streaming or a change in the tracing representation. No asset changes were made to hide it.

## Measurement and decision

The A through G selector preserves Cache, GIA, Eye2, Eye3, Eye4, AutoA and AutoFloor in that order. The tables below use **G** for the original refined measurement AutoB. The additional AutoFloor repeat of that same response includes a correction for looking down, documented separately. This last run is the default right-hand comparison. The preferred **G** setting is an opt-in for review. It keeps the original hardware presentation and gives the exceptional stop less influence early in the walk. The old fill, virtual sun and separate traced sun and fog choices are intact. The new mode is deliberately limited to Highwood when hardware Lumen is active.

The ordinary response combines local and forward canopy, daylight, rain and scene darkness. It releases on visible daylight using opening area, centre and intense pixels as well as solar alignment. Time constants are 1.75 s entering and 0.32–0.21 s releasing. A second response needs high confidence from the darkest paths, centre and whole view, few bright openings, high sun, sustained darkness and an already adapted eye. Confidence builds over 1.2 s and decays over 0.25 s. Extra compensation builds over 3 s and decays over 0.24 s. The decision uses no screen-space bark labels, terrain coordinates or waypoint numbers.

For reproducibility, F used smooth ramps on sun elevation sine .13–.35, inverse native light .00195–.00227 and ordinary EV 2.78–2.97. Its final factor was ramp(.22,.85,confidence) times severity. G uses .18–.36, .00206–.00229, 2.92–2.997 and ramp(.42,.94,confidence) times ramp(.12,.62,severity). The latter reduces sensitivity to small fluctuations in the native meter. Strong openings still release quickly. The live 24 Hz replay of logged inputs agrees with each corresponding isolated response within 0.00001 EV. Constant synthetic extreme shade after 15 seconds yielded 3.9076–3.9088 EV across 12–240 Hz. Open views then fell below .02 within 1.17 s.

### Registered SDR walks

The main comparisons matched 12,530 tree and crown records, nine stops/aims and sampled lens positions against Cache. RADIANCE_DEVICE, RADIANCE_SUN, final WOOD_PP and GPU events verified hardware Lumen, cached lighting, virtual sunlight and no ray-traced fog shadow, indirect 1 and leak 0. WOOD_ADAPT reported shadow gamma 1. On G, 454 of the first 465 checked frames had usable measurements, typically five frames old (3–6, or 125–250 ms). Raw samples carry their own pre-exposure. Frames failing freshness or pose checks request release. The camera checks final bias separately from engine gain.

| View | F extra EV | G total EV | G extra EV | G effective gain |
| --- | ---: | ---: | ---: | ---: |
| Forest edge #02 | 0 | 0 | 0 | 56.66× |
| Arrival #05 | 0 | 2.396 | 0 | 173.4× |
| Under cover #07 | .107 | 2.891 | 0 | 354.3× |
| Under cover #08 | .422 | 3.288 | .307 | 472.6× |
| Into sun #09 | 0 | 0 | 0 | 58.1× |
| Turned away #10 | 0 | 2.680 | 0 | 239.5× |
| Looking out #12 | 0 | 0 | 0 | 58.1× |
| Golden interior #24 | 0 | 2.899 | 0 | 360.2× |
| Golden backlight #25 | 0 | 0 | 0 | 58.1× |

At #08 vs #10 the native scene averages were .00196 and .00168. Judging solely by the average would rank the second as darker. In fact 97.4% vs 63.0% of the grid counted as dark, with centre .000026 vs .000219. Only the first needed extra recovery. On the abrupt #09 turn the request dropped below .1 EV after 19 frames, effective gain after 22. The #12 turn took 23 and 26 frames respectively. Entry from frame 1050 crossed +2 stops at 15 frames and effective fourfold gain at 58, so the native adaptation still adds a visible lag. Both gains use the settled 58.08× sunward reading as reference, not a universal exposure calibration.

### Sunlight and variable surfaces

G requested zero at all eight protected views (00, 02, 09, 12, 17, 18, 20, 25). On original luma ≥160 interiors eroded four pixels, mean absolute RGB difference from Cache was .69, 8.22, .37, .51, .18, .40, .61 and .49 codes. At #09 the mean highlight shift was −.06, red minus blue +.06, original dark interiors +.92 and strong-edge contrast +.03. At #25 these were −.02, −.08, +1.70 and −.89. Contact shadows are not separately segmented.

**Edge exception.** #02 is visibly different. At frame 997 the 52,302 protected pixels gained 6.64 luma codes with −10.86 red minus blue. The native gain was 56.66× vs 43.84× on Cache. Additional compensation was still zero and first started at 1006. The movie pair also varies at this frame in the opposite direction, with mean absolute RGB differences of 7.46 for fixed and 2.02 for G vs Cache. These measurements do not establish identical sunlight or a causal change to forest light. This remains a regression watch.

| Capture | Trunk #08 | Trunk #10 | Grass #24 | Path below code 10 at #08 |
| --- | ---: | ---: | ---: | ---: |
| Eye +3 repeat | 2.45 | 9.98 | 5.05 | 76.42% |
| Eye +4 repeat | 5.78 | 27.54 | 15.79 | 54.60% |
| F | 3.23 | 19.00 | 10.26 | 68.47% |
| G | 3.17 | 41.63 | 5.27 | 71.99% |

The path crop spans x 500–1024 and y 525–824. G kept the #08 upper-right area above code 150 to 4.78%, vs 3.81% and 9.35% on the two repeats. The #10 foreground trunk still stands out. With identical 239.49× gain and zero exceptional adjustment, F and G have different 1 s median pre-exposure-corrected trunk midpoints (.000086 vs .000183). #24 grass p90 also varies from .000103 to .000057 with similar gain. #08 grass p90 is close at .000060 across both and the +3 repeat. This is not a uniform exposure feedback effect. Further attribution needs matched light transport, surface cache, geometry and foliage shadow evidence. Avoid a bark-specific compensation.

### Cost

RTX 5070 Laptop GPU, 1600 × 900 SDR, Development Editor, 304 moving frames per standard route excluding inputs, screenshots and their immediate neighbours. Frame times are wall measurements during fixed simulation, in ms. The recorded +3 and +4 repeats also ran the diagnostic grid.

| Run | GPU median | Frame median | Frame p95 | Frame p99 |
| --- | ---: | ---: | ---: | ---: |
| Hardware GI replay | 26.71 | 27.32 | 35.20 | 36.60 |
| Eye +3 repeat | 26.28 | 26.79 | 34.85 | 37.25 |
| Eye +4 repeat | 26.40 | 27.04 | 35.57 | 41.43 |
| F | 26.08 | 26.39 | 34.71 | 37.80 |
| G | 26.24 | 26.70 | 34.61 | 37.18 |

G peaked at 3624.53 MB local GPU memory in this subset. The range of observed times does not isolate a reliable cost or speedup from the new grid. Avoid inferring display latency, HDR performance or full-screen frame rates from these runs.

### Continuous movement

MovieFixed and MovieAuto passed the 12,530-row, 77-aim, lens pose, timing and jitter comparisons across 864 consecutive 1600 × 900 SDR captures each, 24 Hz. Both full-size videos and the 3200 × 900 combined movie decoded through frame 864 at 36 seconds. In the local Highwood179.html timeline select 15 s, then play through the turn. Times below start at the stop, 6.33 seconds into the movie.

| Under cover | Eye +3 limit | Forest eye | Additional stage | Fixed / auto engine gain |
| --- | ---: | ---: | ---: | ---: |
| 3 s | 2.911 | 2.857 | 0 | 368 / 328 |
| 6 s | 2.984 | 3.193 | .219 | 441 / 450 |
| 10 s | 2.998 | 3.774 | .777 | 462 / 699 |
| 15 s | 3.000 | 3.948 | .948 | 464 / 873 |
| Facing the sun | .006 | 0 | 0 | 58.38 / 58.08 |
| Back in clearing | 0 | 0 | 0 | 46.71 / 45.79 |

Extra compensation first exceeded .01 at 4.5 seconds into the hold. At fifteen seconds, 54.93% of the broad lower image remained below luma 10 versus 76.06% on fixed Eye +3. During the last four seconds at rest the largest frame-to-frame adjustment was .0023 EV. Mean luma in the centre path crop changed by at most .20 codes per frame. During the fast turn the biggest change reached .495 EV in one frame and up to 2.62% of pixels crossed code 235, vs .366 EV and 1.52% for fixed. Pure white peaked at .084% vs .073%. Inspect the brief flare as well as the settled view. No numerical check establishes subjective freedom from pumping. ForestMotion.py reports both stationary and moving windows separately.

On the same return, looking away from the sun before the eye adjusted made nearly all of the centre path temporarily dark for both choices. This preserves the initial transition by design. The movie and standard walk have different capture overhead and history. The fixed forest floor initially looks brighter in the movie, even though both cameras enter on their existing native curves. The gallery includes direct access to each PNG, which avoids H.264 compression of dark tones.

### Looking down

The first direction sweep (SweepB) **failed** at −35° into the path and −16° across the slope. The lower region in both captures was entirely below code 10. Despite 97% dark samples and a 90th percentile near .00006, the histogram reported .024349. That is the −5.36 EV native minimum expressed in linear units. In UE 5.9 PostProcessHistogramCommon.ush, ComputeAverageLuminanceWithoutOutlier returns that fallback when the trimmed weight vanishes. The exposure multiplier dropped to 10.46×.

The correction is confined to this walking mode. A nearly black, enclosed, current grid with virtually no visible daylight must independently contradict the meter. Only then can the camera extend the lower histogram boundary from −10 down to −16, retaining the wider bins while the grid still supports them. This keeps dark samples in the native measurement without moving the actual exposure limits or adding light. Limiting the decision to the meter alone would repeatedly reset it on recovery. A stale grid, significant bright opening or direct solar alignment ends the extension. The environment and manual optics remain untouched.

The repeat (Floor) **passed**. The first low view measured +3.13 EV, 439×, lower-region luma 6.50 and 79.70% below code 10. The second measured +3.08 EV, 427×, luma 6.46 and 79.24% below 10. Grass, ferns and ground are visible again. The low range ran for 407 frames across two intervals starting at 1456 and 1630. The gap is the direction change while old grid samples become invalid. Minimum gain during the two changes was 216× and 157×. The last look back out fell to +0.00 EV. Replaying the corrected code with the earlier MovieAuto and AutoB inputs agrees within .00001 EV. The matched movie predates this specific fix, which never engages on those inputs. See the separate low-angle pairs in the field viewer. No direction or frame ID is baked into the response.

The final standard walk (AutoFloor) used the last binary. It did not need the extended meter on any frame. The edge #02 was within 0.33 mean absolute RGB codes in the original highlight mask, compared with 8.22 on the earlier refined measurement. All eight protected views again requested zero. Error on the eight highlight masks ranged from .17 to 1.36 codes. Gain at #09 and #25 was 58.08× and mean highlight shifts +.03 and −.09. Arrival, three and six seconds gave +1.98, +2.82 and +3.10 EV. At #10 the foreground trunk averaged 25.91, #24 grass 5.18. Neither had additional recovery. GPU median 26.65 ms, frame median 27.39, p95 35.08 and p99 40.04. The differences across repeats are why we keep the earlier outlier in the gallery.

### Weather, optics and settings

**PASS** for the measured guards in the final ClimateB Development Editor walk. The first diagnostic stream stopped at 3,200 views. The isolated ForestClimate review now records up to 4,600 for the longer sequence. The field camera was physically equipped in the test, from kit 0 to 4 and back to 0. The walking response was absent at 1340, the final optical bias was +.5, and the walking eye restarted on return. The cold-start settings pair Output180Auto applied through the native widget, then verified the persisted selection, hardware Lumen, cache and original sun in the second process. This pair preceded the meter-only correction. The selector and saved representation did not change.

| Settled climate | Additional EV | Lower-region mean luma |
| --- | ---: | ---: |
| Morning mist | 2.00 | 2.08 |
| Noon | 2.96 | 6.43 |
| Overcast | 3.50 | 5.45 |
| Afternoon into light | .08 | .11 |
| Passing squall | .06 | 1.29 |
| Ocean tempest | 1.35 | 4.72 |
| Golden Coast | 2.99 | 5.25 |
| Sunset | 0 | 0 |
| Moonlit waters | inactive | 0 |

The native camera retained +1 bias at night, with gain 4.00×. Twilight had zero additional adjustment. This proves that the day response switches off. It does not establish navigability. **FAIL** for continuous ground readability across every condition. The afternoon sun alignment guard can reject almost the entire adjustment even with the sun behind trees. The squall remains very dark. The sunset and moonlit lower regions were entirely below code 10. These are deliberate limits of this opt-in review, not a reason to change the original sun or introduce fill. A follow-up should compare actual visible solar discs and occluded directions at the same low light before changing that guard.

**NOT RUN** for physical HDR, another GPU, co-op, human acceptance or the Windows 180 package in these editor tests. Windows 179 is the verified fallback. An unrelated local variable named near in CoastObstacle.h was renamed for Windows macro compatibility after the integrated build exposed the conflict. Its arithmetic is unchanged.

### Verification route

Run HeightStudy.py using a fresh Height179-prefixed key, arm 5, --clear --shelter --shade 3 --rays 3, under the normal Unreal review lease. The prefix identifies the matched reference family. It does not identify a packaged build.

- Use --bounce 0 for original, 21 for Eye +2, 22 for Eye +3, 23 for Eye +4 and 24 for Forest eye. Add --meter on fixed runs to observe the same grid without applying the new response. The original low-sun and return path have 27 stills.
- Use --journey in both 22 and 24 for 864 uninterrupted frames from 928–1791. This covers entry, a 15 s hold, a 132° turn, the reverse turn, backing into the clearing and sprinting. Movie recording changes timing, so use the other walk for GPU estimates.
- Use --sweep for the extended stationary directions including near-vertical sky and looking down. Use --climate for field optics and the five island profiles plus four editor daylight and sunset controls. None of these tests edit player data.
- ForestRead.py compares the original route, final view, renderer and camera records. ForestSurfaces.py keeps the screen masks fixed. ForestEye.cpp uses the same response in a small C++20 executable. ForestReplay.py checks it against actual recorded readings. Replay cannot predict the next rendered frame. ForestFilm.py verifies the input pairs before encoding. For the local release set use ForestPage.py ROOT Local/AutoA.json Local/AutoB.json Local/Movie.json Local/EyeRepeat.json Local/FourRepeat.json Local/AutoFloor.json --sweep Floor --climate ClimateB, with the two sweep reads (SweepB and Floor) and ClimateB in the same folder. ForestPage.py adds results to a local copy of the comparison while preserving the previous version and the original screenshots. VideoSettings.py --forest exercises the normal settings widget and a cold restart.

### Later destinations

Keep this scoped to registered Highwood. For a scanned-asset forest, provide a current shelter field with meaningful height and openings. Exclude roofs, caves and interiors with the destination's actual indoor state. Match engine luminance, weather, sun, shadow geometry, material response, wind, LOD changes and traversal before calibrating the response. Repeat reference, ordinary and exceptional shade, day and night, photo handoff, changes of world, per-client play and the physical HDR panel. Recheck the first turn into a clearing, brightly lit bark and the dark side of logs and roots. Hardware Lumen cache coverage and foliage geometry need independent validation. Neither a good Highwood screenshot nor a different mesh library is a grant to turn this on globally.
