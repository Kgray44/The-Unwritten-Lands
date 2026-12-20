# RQ04 / RQ05 exposure and scene detail

Private source on `dbc7a1a9`. Apply the view changes from `f4c9c90f` and `fbcbf61d` first. Keep Core's newer cooked material and active resource checks. This addition has no shared hook, setting, material or launch. The only runtime path is a Development Editor standalone private field review. No new module or renderer-private header.

## Core validation

With the established isolated `-RadianceReview -RadianceField` game invocation, set both `-RadianceLightStart=N -RadianceLightCount=M` to a positive family frame and 1–512 samples within the review's 3,200-family lifetime. Leave several more rendered frames for readback. Use `-RadianceLightWet` only for the second camera. With all three extra arguments absent the existing map diagnostics continue alone. Roll back by omitting both interval arguments or reverting this change.

The existing pre-postprocessing callback requests two 5×5 regions from the resolved primary scene color, preserving RGB half words. Two asynchronous copies per sampled view, 400 requested bytes per pair before pitch, staging alignment, resource and graph overhead. At most eight pairs in flight. No additional flush or wait for unsignaled frames. A copy can affect scheduling and texture lifetimes. Exclude this path from timing. Unsupported formats, missing view state, edges outside the supported minimum view, invalid exposure, dropped reads or unresolved tail samples invalidate a review. A camera cut requires a fresh interval.

Run `python -B Tools/Radiance/Exposure.py <log> N M`, add `--site wet21` for the wet camera and `--rows` for per-frame measurements. Use the project default linear sRGB working space. Cross-check actual view rect, aim, eye, sun, forest, wind, weather and output. Each patch reports centre and median independently. Negative channels and the 65,504 half-float endpoint are counted. Non-positive luminance has no log estimate. Stop if the active working space differs. These are relative scene samples before post-processing. They do not identify surfaces, prove that separate translucency was composed, capture UI, measure panel nits or diagnose a clipped display without a registered output sample. When walking, the screen patches change their world content.

Installed UE 5.9 `PostProcessEyeAdaptation.cpp` stores the computed scaling on the view state before post. `SceneRendering.cpp` passes the same scaling to shaders. The public `FSceneViewStateInterface::GetPreExposure()` allows the sample to be divided by that value, including any vignette, tint or local exposure contribution. Using the last exposure readback as its substitute would conflate two different signals. [Epic on pre-exposure](https://dev.epicgames.com/documentation/en-us/unreal-engine/auto-exposure-in-unreal-engine) explains this remapping. [Sucker Punch's lighting talk](https://www.advances.realtimerendering.com/s2021/jpatry_advances2021/index.html) treats tone mapping separately from dynamic lighting. [Reinhard et al.](https://pages.cs.wisc.edu/~lizhang/courses/cs766-2007f/projects/hdr/Reinhard2002PTR.pdf) motivate measuring local contrast alongside a global key. The probe uses adjacent log ratios, with no custom tone mapper.

## Existing evidence

`--eye-only` on the 288 frames from 958 of each Wildwood log yields the following last-eye-gain variation. These records predate the scene readback. Their exposure changes alone cannot prove retained highlights.

|Run|Primary|Range in stops|Largest adjacent step|
|---|---|---:|---:|
|146G|1280×720|.2142|.01212|
|146N|1280×720|.2044|.01165|
|146R|1507×942|.2466|.01495|
|146S|2560×1600|.2525|.01578|

The archived 118 SunNoon and SunCloud runs at 1280×720 passed the existing forest and lighting checks. Compare hold 19 at (77,340) and (747,342). Hold 21 uses V4 `e0b4f928` wet square anchors (1049,119) and (1076,167), XYZ (−19286.97,13913.03,6014.00) cm, pitch −53.791°, yaw 45°, FOV 83°. Pixel centres scale with the actual primary rect. Different aspect ratios or new forest versions require fresh registration.

|Site|Noon centre, two frames|Noon 5×5 medians|Cloud centre|Cloud 5×5 medians|
|---|---:|---:|---:|---:|
|19 A|20.2 / 21.0|20.7 / 20.7|81.5 / 80.8|81.5 / 80.8|
|19 B|156.4 / 156.3|156.3 / 156.2|153.5 / 154.2|152.9 / 152.2|
|21 A|32.5 / 31.6|33.6 / 27.4|110.4 / 99.0|108.9 / 89.6|
|21 B|29.9 / 30.3|81.4 / 38.6|88.5 / 89.9|105.0 / 93.9|

These are weighted 8-bit output codes in separate holds. At wet B the noon centre moved .4 codes while the local median moved 42.8. Check foreground occlusion before attributing a change to material or exposure. Neither native compilation nor any live scene-color sample is established by these checks. No change to the ordinary exposure curve is warranted.
