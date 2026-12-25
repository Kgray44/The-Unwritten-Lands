# Compass binding focus witness - actual native 340

Base: 2ea9ea6f5ef108f9a1ab06fc4849e9a04b3a106a. The existing isolated offscreen native result remains FAIL for settings/binding.

- Native editor compilation succeeded (204 actions); native local settings steps 0-30 and step31 terminal scope passed; actual bloom owner restored to 0.
- Binding steps 100 and 101 passed; step102 failed "actual native listening field"; actual failure screenshot shows Forward W and the footer "Binding capture ended; live keymap unchanged." No binding swap or display test occurred. The prior held scene comparison also reported focus/view lease unavailable.
- Only about 0.85 s elapsed between step101 and step102, far less than the 20 s deadline. The old combined Tick guard emits the same footer for an expired deadline, inactive Slate, absent application focus, or absent manual/descendant focus. The exact focus predicate cannot be recovered from old evidence. No reason is invented and no guard is relaxed.
- New source emits non-key-content focus lease bits at begin, interaction cancellation, widget focus loss, tick cancellation and step102. The UI now distinguishes timeout, foreground loss and keyboard focus loss. Existing owner/scope/deadline and capture/confirm protections are unchanged. The full strict parser remains unchanged and will fail an unadmitted route.
- Future foreground-native testing requires genuine application and Slate focus in an isolated profile and owner-coordinated desktop lease. An offscreen route unable to obtain focus cannot prove actual binding or display safety. Do not force/mock focus, auto-confirm, change monitor settings, or treat isolated owner plan tests as native pass.

Actual result SHA256 5d3ac5b3ce414e5bbccd0d8daee8c40c8b34c8fbeb8f081133eda984a12d97ba, settings log SHA256 c3643b329b8bc09cb332ff2e63f852c26f4823feb1a2d6fb966e3d40594788f1.

Separate motor manuscript route native scope passed with actual six state readbacks, including open free, free spin, closed loaded, reset, brake loaded, and reversed load. Actual 1280x720 free and reversed screenshots show a readable circuit schematic, signed values, energy strip, and no clipped controls; remaining visual polish is distinct from acceptance. This is an isolated memory-only production solver, not shared-world or packaging acceptance.
