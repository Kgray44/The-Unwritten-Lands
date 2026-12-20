# RQ03 · Lines left by removed Workshop wires

## Extended deletion hold

For both editor passes use `python -B Tests/Equipment/RadianceWalk.py RQ03Hold --frames` with -RadianceReview and the ordinary RQ03 camera, continuity and three-lamp setup. The first output line gives the capture and scene arguments. The second is the input sequence. Undo and its confirmation move 84 ticks later, leaving the rest of the route and the total duration intact. At 24 Hz the deleted state spans four simulated seconds. Check all 100 images and the same log through RQ03Hold --verify with --log before comparing the two runs with LeadAfter. A synthetic replay checks the full interval and six negative controls. The integrated scene comparison is pending.

## Longer hold

Core cf362206 adds RQ03Hold. Under the same private controls use its 100-frame window 975–1074 and light count 100, with 96 absent frames. Verify the route and PNG sequence with RadianceWalk first. Then run `python -B Tools/Radiance/LeadDecay.py <local-capture-root> <run> [matched-trial]`. The comparison requires the same controls as LeadAfter and includes the wire probes. Simulation, CPU submission and physical presentation are distinct clocks.

The archived 146L/O logs repeat jitter every 11 frames over this window but restore the wires early. They do not contain long-hold evidence. Detect the period again on the actual run, requiring at least six complete cycles. Match every earlier sample to the median of the last three occurrences of its own jitter phase. For period 11 this uses f1042–1074. The largest absolute late deviation across phases is a within-shot reference band. Preserve the signed value of the reference, the raw initial excess and the flanks. Report a return to the late range only with a full additional cycle inside the band before the reference begins. Flag coherent late drift when every same-phase step has the same nonzero sign. This conservative flag can miss noisy trends. Inspect the underlying traces in LeadAfter.

An unchanged pale line can yield no excess over the late range. A return to that range does not establish a clean board, perceptual invisibility, shadow identity or disappearance. A true clean reference still needs identical lighting and a camera with the wire never present. The two stages have different units. Compare when each settles and check the retained blue wire and vertical joint before changing a control.

## Optional before-post comparison

Use the existing [private exposure review](Exposure.md) only under Core's editor lease. At 1280 × 720 add `-RadianceReview -RadianceField -RadianceLightWire -RadianceLightStart=975 -RadianceLightCount=16` to both 146-style diagnostic runs. Do not combine wet and wire sites. For other timings start four frames before deletion and end immediately before Undo. Hold the same viewport, pose, controls, jitter and empty duration in both arms. Keep these options out of timing. Omit the wire option and light range to disable. No new renderer pass, upload or actor. The two existing asynchronous 5 × 5 PF_FloatRGBA reads sample (768,365) and (787,247) instead of forest locations. They carry 400 bytes of texels per frame before alignment, resource, logging and scheduling costs. No native cost result.

Installed UE 5.9 DeferredShadingRenderer.cpp invokes the extension before AddPostProcessingPasses. The scene signal already includes upstream lighting and any earlier histories. `LeadAfter.py` returns optional `stripes` for these paired samples. Site A crosses 18 horizontally, B crosses 20 vertically. At each stage subtract the average at ±2 px from a central three-pixel line. Use the same 5 × 5 coordinates on each frame. Compare decay within stage only. Unscaled scene-linear values and output codes have different units. These narrower sites differ from the longer colour profiles below. The raw scene raster carries jitter. Prefer the absent interval and a longer settled reference. Never treat a missing read as zero. Check for moving shadows and reject comparisons with changed occlusion.

The new option records the three TSR switches per frame. Keep the material fixed during an individual TSR experiment. A disagreement already present before post redirects investigation towards lighting and its own history. If upstream contrast has cleared, test a single isolated rejection change first. A synthetic pre-post pair and the original output frames tested the join. Actual scene readback for this event remains unverified.

## Output measurement

Run `python -B Tools/Radiance/LeadAfter.py <local-capture-root> Radiance146L Radiance146O`. Uses the original 32 PNGs and logs. Ordinary route is Windward Workshop, fixed front with the switch and three lamps installed. Remove the switch and wait before Undo. Keep the same board, camera and installed wires. Check the image at normal speed and during a longer hold before acceptance.

**Observed.** 146L and 146O share a 1280 × 720 primary, secondary, output and buffer. SDR, AA 4, TSR history 200%, 16 samples, 66° FOV, zero blur, identical jitter sequence and step. Both have continuity. At f978, all four removed targets and blue control 19 match depth within 0.8 cm. They report velocity material requested/bound 0/0 in L and 1/1 in O. All four removed IDs vanish at 979. Three other lead centres stay within 0.5 px. Fixed frame IDs and installed layout validate correspondence. No camera cut. This does not establish identical world lighting or source revisions.

|Location|L red minus green|L weighted brightness|O red minus green|O weighted brightness|
|---|---|---|---|---|
|15 red|123.2 → 6.4 → −0.5|11.3 → 6.6 → 2.3|122.3 → 6.3 → −0.4|11.4 → 6.8 → 2.0|
|16 blue|−41.2 → −11.0 → −1.9|15.7 → 14.8 → 5.9|−41.1 → −10.8 → −1.8|15.4 → 14.9 → 5.5|
|18 red|107.3 → 6.1 → −1.9|3.3 → 15.8 → 6.8|107.0 → 6.3 → −1.9|3.3 → 15.7 → 6.9|
|20 red|104.9 → 8.5 → −1.5|1.6 → 13.1 → 5.0|104.2 → 10.3 → −1.0|1.8 → 12.8 → 4.5|
|19 retained|−35.1 → −37.1 → −35.5|5.0 → 5.9 → 4.0|−36.4 → −37.7 → −35.8|5.9 → 5.9 → 4.5|
|Board joint|25.0 → 25.6 → 25.4|16.1 → 18.3 → 13.8|24.4 → 25.8 → 24.4|16.4 → 18.8 → 14.0|

Numbers are median f975–978, first absent f979 and last absent f990. Each signal is the mean of five bilinear samples along the pre-edit line minus the mean at ±3 px perpendicular offsets. Signed 8-bit RGB code differences, brightness weights .2126/.7152/.0722. Centre coordinates, directions and board joint at 678.5,258.5 are locked in the tool. No sampling of the HUD, cursor or terminals. The two arms differ by at most 0.74 brightness codes on any of the four missing lines during these 12 frames.

The pale line at 18 remains measurable through the last frame before Undo. These 12 simulation steps span 500 ms from the last installed frame. CPU view submission spanned 1303 ms in L and 1418 ms in O under diagnostics. Neither is monitor cadence. The observation window ends before a clean board is established. This is asymmetric spatial contrast against neighbouring wood, without a matched empty-board reference. Variable lighting, a fading shadow, post-processing and the adjacent crossing near 16 remain possible influences. No human threshold or final lifetime is inferred.

**Decision.** Avoid using the velocity material to fix deletion. A removed object has no current surface to carry motion. This result is separate from continuity on surviving wires and motion on settling wires. Repeat with a longer empty hold, matched pre-post scene colour and a clean empty-board reference. Both logs set TSR flicker rejection and resurrection to 1 at startup. If the line appears only after post-processing, isolate one [TSR history control](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-in-unreal-engine) at a time. Inspect stationary stability, the adjacent wire and the board joint before accepting any reduction. No global settings, shadows, camera history, gauge or routing changes. The offline check can be omitted with no runtime effect.
