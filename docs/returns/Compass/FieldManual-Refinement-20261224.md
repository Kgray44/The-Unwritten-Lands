# Compass Field Manual visual and interaction refinement

Base: `ec6cef97313af44891b39534b9e9eb473d1a2f03`. Separate source branch; the exact native-review Compass candidate is unchanged.

## Changes

- A native parchment leaf opens with two short moving roll-edge highlights over an already readable paper surface, quiet fibres, ruled margins and brass/carbon ornament. It is paint-only: no animation clips, scales, moves or disables the interactive controls.
- Engraved category marks and page rules now reveal their original polyline in arc-length order, including separate strokes. This is a genuine drawing reveal, not a fading or collapsing imitation. Page headings/field notes restart drawing only when their identity changes, not on every value refresh.
- Real Slate action buttons have quiet paper/ink feedback and a small travelling nib. Hover/press targets reverse continuously, finish even if the mouse stops, and settle without a permanent timer. Reduced-motion presentation uses immediate states. The same original callbacks and native controls remain authoritative.
- Real `SSlider`, canonical numeric value, pointer capture and one-drag/one-draft behavior remain intact. A passive ink instrument track draws the same fraction with the native 14-pixel thumb geometry (no extra indent); the track redraws when the actual ephemeral drag changes. A field-note measurement plate uses distinct symbols for actual effective, saved request, pending and factory positions on the registered range. Unknown values remain absent. This is a range guide, not in-world footage or a guessed performance result.
- Current actual accessibility owner values for high contrast, reduced motion and interface scale are re-read on explicit refresh/apply/owner return. Confirmed changes rebuild the presentation at the new scale, retaining category, search, draft, selection and scroll. No preview or fake accessibility state replaces owner readback.
- Custom accessible field/button names include current values and pending/selection state. Actual reader announcement and platform screen-reader operation still require native tests.
- Compact layout includes recent/modified/pending/bookmarks and real legacy display/key-binding/owner routes rather than hiding them. Search retains a selected field if it survives narrowing. Search descendant and native text-editor focus are distinguished; Escape is left to the native text buffer before global back. Native instrument pages no longer consume controller movement as nonexistent registry-row adjustments, and read-only pages retain scrolling. Named pin groups remain and players can now reorder the actual individual bookmarks with two explicit actions.
- No alternate settings owner, no web mock, no fabricated native metrics, no change to pause/travel/legacy display confirmation.

## Verification

- `Tests/Compass/FolioMotion.cpp` passed strict MSVC x64 C++20 /W4 /WX /Od (exit 0): arc-length prefix geometry, multiple strokes, continuous reversal, finite opening and reduced motion.
- `python -B Tests/Compass/TestManualSource.py` passed, including existing owner routes, new passive paint/real-control binding, explicit accessibility owner refresh, focus and pin ordering assertions.
- Source review checked installed UE 5.9 Slate declarations for focus, slider indent geometry, button hover/press, rounded thumb style and accessible parameters. No native Unreal compilation, editor/game launch, cook, package, shader work or screenshots were performed on this refinement branch.

Qualify after the serialized original Compass route: screenshot 1280×720, 2560×1600, compact 960×540, scaled text; record opening through both roll edges; rapidly change section, hover then stop, reverse hover, press and release; drag a numeric slider and compare native thumb to painted fill; inspect range symbols and unknowns; toggle reduced motion/high contrast and Apply, verify immediate presentation and draft/scroll; keyboard/controller focus including search, numeric cancel, special pages, footer and legacy routes; screen-reader control names and actual announcements; bookmark reorder persistence. Review the actual visuals rather than treating structural and mathematical tests as the rendered proof.
