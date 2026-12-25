# Studio persistent-camera sequential light transport diagnostic (source only)

Actual 59c1547c production base and volume-only comparison did not visibly solve pale forest lighting; previous grade/key-only comparisons were also insufficient. No candidate is adopted as a production color grade. This branch only adds a bounded private native causal route for the exact same compiled source, palette and arrival camera before changing unrelated lighting/materials.

Run isolated direct Studio coverage profile with `-WildwoodStudioCoverage -StudioTransportSequence -StudioLightingReadback` (existing private D profile/save/offscreen/WaymarkTest/WayfinderReview flags). Do not combine with key/grade/volume or static transport mode/fixed-EV flags. Existing ordinary review and coverage routes are unchanged. Root driver must retain exact native source/asset/root-pin and native terminal validation, then call `Tests/WildwoodStudio/LightTransportSequence.py --log <actual> --profile <private> --commit <exact> --attempt <id> --exit-code <actual>`.

## Ordered eight-arm sequence in one actual process
1. AutoBaseline: actual untouched automatic exposure. Wait for actual resident foreground/canopy, capture stationary real walking-camera pose. Settle 240 render frames, collect twelve fresh actual renderer eye+scene observations.
2. FixedBaseline: derive one fixed EV from actual median settled renderer eye adaptation E and lens attenuation q, following installed UE5.9 eye-adaptation source: Lmax=.78/max(q,.01) with extended range, otherwise 1; EV=log2(1/(E*Lmax)). Require finite supported range and exposure p90/p10 <=1.2. Never assume an EV.
3. NoDirect: disable only actual private family's DirectLighting show flag.
4. NoDiffuse: disable only its LumenGlobalIllumination flag.
5. NoSky: disable only its SkyLighting flag.
6. NoFog: disable only its Fog flag.
7. RestoredFixedBaseline: restore all those family flags, same fixed EV.
8. RestoredAuto: restore auto exposure and full family flags, then dispose sequence.

Each arm uses a new transient epoch and actual render-family flag/EV readback. Existing async 64x36 scene sampler drops the old serial on epoch change; new samples must be from fresh epoch/start frame, current scene/viewport and exact submitted frame pre-exposure. Twelve unique scene/eye frames after 240-frame settle, one actual PNG capture after final sample (within the same settled arm), 96 sample records, eight PNGs total. Require stationary actual pawn and camera drift <=1cm, view-angle change <=.05 degrees, FOV unchanged. No global CVar writes, no light actor/fog/material/scene mutations, no postprocess saturation/gamma, no user setting changes. Family show flags/fixed exposure live for each private frame only. Other worlds and ordinary profile paths not admitted.

Technical boundaries: hardware/software GI fallback, screen traces, skylight and fog interact; these are causal perturbations, not independently additive light channels, even at matched fixed exposure. Do not interpret no-diffuse as pure direct or subtract final images to claim physical contributions. Parser reports actual pre-post scene-linear p10/p50/p90/ground75/centre75 medians, actual eye/pre values, actual output SDR code quantiles and image hashes. It holds transport attribution if restored fixed p10/p50/p90/ground/pre fail to return within 15% of fixed baseline. Screenshot code values are not display photometry; actual previous eye history is logged as prior history rather than current ground-truth exposure. If auto does not settle or actual flags/fixed EV are unsupported, fail explicitly rather than silently continue. This branch has no native compile/render and no release authority.
