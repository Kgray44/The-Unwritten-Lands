# Compass · Performance advisor and diagnostics

[Compass](README.md) · [Performance architecture](../25-PERFORMANCE-ARCHITECTURE.md) · [Qualification](../26-PERFORMANCE-QUALIFICATION.md) · [Radiance](../69-RADIANCE.md)

## See what changed

Offer a compact optional readout beside the focused setting and an expanded Developer → Performance view using the existing measurement owner. Permit keyboard, controller and accessible text comparison. Keep photographs clean. Start and stop recording explicitly. Display the overlay's measured overhead when known.

| Readout | Context the player needs |
| --- | --- |
| Frame pacing | Frame interval in ms, measured rate, median, p95 and p99, hitch count with threshold, sample count and interval. Separate engine, rendered, generated and presented rates by their actual source. |
| CPU and GPU | Game thread, render thread, GPU frame time, applicable utilization and bottleneck evidence. Timings overlap, so never total them as sequential stages. |
| Resources | VRAM used and budget, system memory, streaming pressure, GPU temperature and utilization only where exposed. Distinguish missing, stale and genuine zero values. |
| Picture | Output and internal render dimensions, upscaler, dynamic scale, frame generation, sync, cap, display, HDR or SDR, active lighting path and applied overrides. |
| Change | Previous and proposed values, affected scene, measurement window, frame-time delta, image evidence and uncertainty. Estimates stay labeled until measured. |

Use the existing performance channel. An engine frame interval cannot prove the displayed frame rate. Keep unavailable counters blank with a reason. Do not request privileged hardware access or change system configuration.

## Repeatable benchmark

Use a versioned route with stable camera, load, simulation state, conditions and capture settings. Declare a warm-up window and retain cold entry separately. Alternate baseline and candidate order. Repeat matching passes, report variation and label missing scenes. Use isolated copies for costly tests, leaving live saves and progression alone. Include the following segments as each becomes runnable.

| Segment | Watch for |
| --- | --- |
| Dense Highwood to a sunlit edge | Forest exposure, GI, shafts, shadow transitions and highlights |
| Lantern Hollow walk | Ground and rock detail, undergrowth, asset streaming and material stability |
| Open mountain vista | Distance detail, haze, clouds and terrain transitions |
| Waterfall and approach | Spray, transparency, water lighting and occlusion |
| Ocean storm | Waves, wind, rain, rigging and wet surfaces |
| Working workshop | Physics, wires, ropes, mechanical loads and audio |
| Large occupied settlement | Draw, animation, lighting, memory and simulation pressure |
| Fast glider flight | Streaming readiness, stable collision, wing edges and motion clarity |

Inspect actual motion in grass, cape, trees, rope and wing fabric. Match the camera and sun before attributing forest brightness to a slider. Preserve sunlight edges, readable shaded bark and the chosen GI path. HDR judgment requires appropriate display evidence. Label SDR captures accurately.

## Recommend, compare and restore

Let the player pick 60, 90, 120, 165 FPS or a custom feasible target. The nominal frame budget in milliseconds is 1000 divided by the target, approximately 16.67, 11.11, 8.33 or 6.06 ms respectively. State which rate and percentile the recommendation targets. A cap or output limit may make it unreachable.

1. Protect explicit choices such as hardware GI, ray-traced sun, dense foliage, HDR and motion clarity. Preserve accessibility, required water lighting, gameplay collision and simulation authority.
2. Identify the constrained resource. Test compatible, reversible local changes first. Avoid sacrificing picture detail to solve a game-thread bottleneck. Give a reason and expected effect for each candidate.
3. Show before and after tables with actual frame time, rate, VRAM, route and visual tradeoffs. Mark a difference within run variation inconclusive. Explain unmet targets and the cost of keeping protections.
4. Offer selective application, explicit opt-in automatic tuning within defined limits and easy restoration of the previous profile. Use bounded changes, stabilization time and separate thresholds to avoid oscillation. Never drop a protected field. Stop and roll back on instability.

## Diagnostic export

Preview a redacted report containing build, capabilities, active rendering path and dimensions, settings sources, modified fields, warnings, baseline and candidate, measurement units, missing channels and relevant recent changes. Compare with the last known good Highwood profile. Remove account and machine identifiers, file paths, world coordinates, endpoints, secrets, photos, chat and personal permissions. Export locally on request. Sharing is separate.
