# RQ03 · Lines left by removed Workshop wires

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
