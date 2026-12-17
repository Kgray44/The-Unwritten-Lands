# The Field Camera · Windward trial

Base 8212cf43c98d524dbdc54c1f53f334d84fec686d on codex/field-camera. Design #42 at c5dc0b52f1fb87f381e0263702d0dccdf535c311.
Ownership is Source/UnwrittenLands/Equipment including tests, Content/UnwrittenLands/Equipment and this return. No default activation, package, world edits or profile migration. Use the primary UnrealLease.run with role fieldcamera and separate build and editor admissions. Allow 24 GiB C and 2 GiB D per phase, including receipts. Local High template, Core LFS assets, UE 5.9.0 CL 61469031, VS 2022 14.44, SDK 26100.

First route with -FieldCamera in the editor on L_Windward. Walk, C, raise with Inspect, compose, left click, verify the local PNG, lower, C, walk. Repeat from V. Test interrupted raise, conflicting remaps, menu, quick O, P and travel. Remove the flag for baseline. Core alone selects defaults and publishes.

## Integration requests

- Free Gaze FG08, please expose a local lease keyed by pawn and generation. Accept, update and release an eye view, report ready and effective horizontal FOV. Apply photographic settings to the transient final view after everyday preferences. Preserve the latest V intent. No shared spring-arm writes. Until combined review use a mutually exclusive stock trial.
- Core, please install the replicated component only on admitted authority walkers. Route Inspect context before stock inspection, dispatch recovery before teleport and grant a scoped clean HUD frame through Photograph. Keep O and V. Register equipment actions in Keybinds with Wayfinder conflict handling before promotion.
- Embodiment, consume two world-space hand targets and equip/raise weights after locomotion. Retain sole skeleton, cloth and gesture ownership. Reject conflicting gestures. The trial has no mandate to edit the character assets.
- Wayfinder, retain ownership of settings, focus and the numeric ScreenShot PNG album. Request a release on menu open and a versioned optional capture record callback. No journal migration or separate directory.
- Living Lens, consume actual view, intended horizontal angle, output dimensions and bounded capture intent. No pinning or high-resolution admission in the stock trial.

## Editor trial controls

Launch the branch's UnwrittenLandsEditor with the project and `-FieldCamera`, then start PIE on L_Windward. Use `-WayfinderSkipFront` to skip the existing arrival menu. This flag is an experiment on the UE editor target only. Neither the map nor the packaged controls are changed.

| While walking or holding | Action |
|---|---|
| C or D-pad up | Equip or stow |
| Inspect (default RMB) or left trigger | Raise or lower, toggle by default |
| Backspace or gamepad face right | Lower |
| V | Stock experiment exits the finder to third person. With FG08 the coordinator retains the latest requested perspective until release |
| P, H, O, F10 | Ordinary clean view, help, quick photograph and menu |

| In the finder | Action |
|---|---|
| Left click or right trigger | Save an ordinary local PNG through Core |
| Wheel or D-pad horizontal | 5 mm focal steps, 24–200 mm |
| Right Shift or right shoulder with a step | ±⅓ stop exposure bias, capped at ±5 EV |
| Left Ctrl or left shoulder with a step | Aperture in third stops, f/1.8–16 |
| F or gamepad face left | Center visibility ray, retain previous distance on a miss |
| Z / X | Focus closer or farther |
| End | Scene white balance, 3200 K, 5600 K, 7000 K |
| Home | Reset optics |
| Tab or gamepad face top | Brackets, minimal, finder off |
| Insert | Thirds grid |

Use the normal field menu's Photography album for optional review and field notes. Field actions yield to existing rebound physical keys. Right Shift avoids the default sprint key. The trial reads Wayfinder's reduced motion, scale, high contrast and initial grid. Tune field keys and grip defaults via UHandheldDefinition. The full Settings UI still requires the shared registration above.

The lens uses 36 mm horizontal sensor width, 2 atan(18 / focal length) and native viewport aspect. This is an optical angle, not a percentage. Positive bias is additive on the transient view. UE 5.9 desktop exposure multiplies by 2 raised to the bias in PostProcessEyeAdaptation.cpp. Depth of field depends on post-processing quality. No meter reading, simulated shutter duration or ISO is claimed.

The stock trial handles its temporary eye through ToggleView. When FreeGazeCamera.h is present at compile time and both flags are set, only the coordinator can grant the eye. The instrument never moves the player or writes spring-arm state. Grip fitting is an isolated editor test adapter for the current skeleton. The production pose must come from Embodiment. The instrument assets are original, editable static mesh and material assets under Equipment. FieldInstrument.py refuses replacement.

The shutter tags the owning HUD frame and waits for that exact game viewport before calling Photograph. The readback and file write remain Unreal's stock synchronous path. One bounded asynchronous check validates PNG structure, dimensions and decoding before success. Stowing or interruption invalidates feedback. Once committed, a photograph is never deleted on cancellation. The test rejects split-screen output and HDR. Ordinary O remains unchanged. High-resolution capture, temporal integration and automatic exposure programs are absent.
