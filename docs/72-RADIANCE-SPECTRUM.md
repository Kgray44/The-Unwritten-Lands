# 72 · Spectrum, exposure and display output

[Radiance](69-RADIANCE.md) · [Wayfinder II](53-WAYFINDER-II.md) · [Clarity](70-RADIANCE-CLARITY.md) · [Tests](74-RADIANCE-QUALIFICATION.md)

> **Two exposures to protect.** Under [77](77-RADIANCE-III.md), retain leaf and pale bark detail on approach and warm distinct shafts on the turn. Diagnose with a fixed meter, then walk both ways using the player default. Verify SDR separately from the physical HDR display and UI.

## Art direction under a moving sun

Warm the illuminated side of a trunk while preserving cooler skylight on its shaded side. Separate meadow greens, olive needles and emerald moss. Keep bark brown, wet stone legible and coastal water deep blue to turquoise by depth. Cloud tops should retain shape. At sunset, let amber, peach, rose and violet coexist. Preserve natural skin and neutral text. At night aim for deep navy, silver edge light and readable near-black steps.

1. Inspect the actual view stack including map volumes, Horizon, WayfinderLens, Free Gaze, workshop, fitting room and Field Camera. Log the final settings at camera handoff. Check the existing Wildwood temperature blend in Sunset.cpp, rain response and day-to-night handoff before adding another modifier. The reviewed session already reached about 4565 K in Wildwood.
2. With the same camera, time and weather, hold exposure for diagnostic comparisons. Inspect scene-linear highlights, post-tonemap output, histogram and shadow steps. Check whether lost grass detail comes from albedo, lighting, metering, local exposure, bloom or the output transform. Isolate one change per pair.
3. Protect high values with a gentle highlight roll-off. Set the useful adaptation range and separate brightening and darkening speeds through a repeated forest exit and return. Avoid halos and visible pumping when sky, a dark cape or a menu enters the frame. Restore automatic metering for acceptance.
4. Compare the ungraded baseline to roughly 5% and 10% selective midtone chroma increases. Protect already saturated colors, skin, near-neutrals and highlight hue. Check grassy slopes, wet stone, deep water and the red and blue wires. Use restrained contrast and bloom. Avoid a permanent global warm filter and clipped primary colors.
5. Keep the grade coherent across output devices using the installed scene-referred pipeline. Preserve intentional photographic exposure, focus and saved-image appearance. Check a photograph viewed on a different output. Label any SDR preview conversion.

## Native HDR with a reliable SDR path

Record capability, request and effective output independently. The reviewed saved flag was off. An HDR-capable panel, a stored nit value or a screenshot alone cannot prove HDR presentation.

- Query the selected output, GPU path, OS state, window mode and engine support. Validate the installed GameUserSettings APIs, swap-chain format, color space and output transform. Avoid competing console overrides and double tone mapping. Leave OS and driver settings untouched.
- Through Wayfinder's native display flow provide an HDR toggle when supported, an actionable unavailable reason, and separate calibration of peak highlight, paper white, UI luminance and near-black visibility. Keep reset, preview, explicit confirmation, timed rollback and immediate cancel accessible by keyboard, pointer and controller.
- Use a highlight pattern with separable near-peak steps, neutral diffuse white, a dark ramp, a realistic forest and a bright menu overlay. Retain readable low grays without lifting intended black. Monitor modes differ. Never assume a universal OLED peak or mistake the engine's stored default for a measurement.
- Save confirmed preferences per stable display identity using existing settings ownership. Preserve SDR values, older profiles and intentional user choices. On unsupported output, failed apply, migration, sleep, focus loss or switching from OLED to laptop, restore a known readable mode. Test relaunch, reconnection, display movement and a cancelled change. A changed capability must not leave a black screen or a confirmation loop.
- Test HUD, emotes, wardrobe, Workshop, menus, accessibility, subtitles where present, Field Camera, private previews and exports. Keep interface luminance independent. Verify HDR-aware captures or clearly identified tone-mapped SDR derivatives. Never publish private captures.
- State separately whether the engine accepted HDR, the display path presented HDR, the physical OLED was inspected and the owner liked the result. Record missing hardware evidence and continue SDR work.

## Quality modes to evaluate

| Mode | Intended use | Qualification |
| --- | --- | --- |
| Performance | Responsive play at lower cost | Preserve legible fine objects, coherent shadows and required water lighting |
| Balanced | Everyday exploration | Stable pacing through canopy, weather and populated areas |
| Quality | Higher primary resolution and richer atmosphere | Demonstrate a visible benefit at measured cost |
| Ultra | Highest practical real-time settings | Validate memory, sustained frame times and transitions |
| Native AA | Verified native input and output with appropriate AA | Publish actual sizes and method, including any secondary scaling |
| Cinematic | Optional photography and high-detail presentation | Make cost clear and restore previous play settings on exit |

Coordinate these choices with existing quality controls and Living Horizon. AA can be an independent choice. HDR is a display setting and should survive a quality change when supported. Label effective settings honestly. Compare stock TSR with DLSS Super Resolution and DLAA only if compatible authorized support is already available or separately admitted. Confirm installed version, prerequisites, fallback, licensing and packaged behavior. Exclude frame generation from motion diagnosis. Never require a vendor plugin for the core repair.

[Epic · High Dynamic Range Display Output](https://dev.epicgames.com/documentation/en-us/unreal-engine/high-dynamic-range-display-output-in-unreal-engine)
