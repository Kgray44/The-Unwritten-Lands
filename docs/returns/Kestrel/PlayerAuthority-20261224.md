# Kestrel â€” player authority and efficient swoops

Source base: c51c254d (Lantern playable 297 source). Local isolated candidate, not packaged or accepted in native Unreal.

## Why the player felt overridden

The previous controller capped bank by the currently estimated one-g lift budget, independently reduced bank near a calculated bank stall, and used 3.5 seconds of recovery memory to override requested/held incidence. Actual player telemetry 13:32:27 UTC Dec 24 shows airspeed 11.70, 10.70, 9.71, 8.78, 7.83 m/s while bank goes 42.9, 43.0, 34.0, 23.7, 13.8 degrees; stall is flagged and recovery remains 3.50 seconds. This is consistent with commanded bank being taken away by the old supervisory controller, regardless of actual input (old telemetry did not log input). Other observed dives had near-zero or negative lift while descending.

## Focused implementation

- Ordinary player flight explicitly selects the new direct-authority controller. No stall recovery timer, bank/load-budget veto, forced bank centering, or bank-induced pitch command. Genuine loss of lift and stall indication remain. Physical roll rate is bounded but never reduces the requested bank angle because of airspeed.
- Manual pitch uses actual air-relative banked wing incidence, a dynamic-pressure-scaled command, and continuous bounded attitude response. This prevents ordinary bank demand from inadvertently producing an uncommanded load spike. Dive sheds aerodynamic lift, and pull-up converts existing velocity into altitude using the same force solver. Strong pull near the actual critical angle can still stall. No forced velocity, altitude or speed cap.
- Sparrow polar tweaks: efficiency .72 to .86, lower attached profile drag, CLmax 1.53 to 1.65, stall incidence .26 to .28 rad. Wing area and geometry unchanged. Calculated sea-level stall 8.662 to 8.341 m/s; best ratio 9.12, min sink 1.325 m/s. These are model predictions, not measured aircraft/packaged game performance.
- Preserve keyboard/mouse choice, independently held axes, optional autocenter and smoothing. Preserve deliberate landing flare when the player holds positive input near the terrain; actual native flare and input release must be requalified. Steering telemetry now reports raw pitch/bank, smoothed commands and hold flags alongside actual wing state.
- Existing legacy assisted laboratory controller retained for historical comparison and its prior exact polar fixture; gameplay uses PlayerAuthority=true and RecoverStall=false.

## Portable proof

Strict MSVC C++20 /W4 /WX tests. New production-path regression: low-speed bank remains commanded beyond 40 degrees and can be reversed, held incidence does not get silently overridden, a bank command does not inject flap/pitch trim, 60/120/240 Hz scripted actual force flight lands and conserves mechanical energy within numerical integration tolerance, and 125 ms presentation hitches do not change fixed-step results. From 175 m fixture with bank then dive and explicit pull, peak pre-pull 23.63â€“23.73 m/s; gains 17.35â€“17.63 m altitude while retaining >=12 m/s, peak pull load 1.98â€“1.99g. This is not a full native replay.

## Native qualification before publication

Use exact integration snapshot, separate disposable D: profiles and an unoccupied native slot. Re-run existing launch, ordinary glide, flare, stall-bank, hitch, equipment, collision and weather probes; add logged raw-input/actual-bank comparison during sustained and reversed turns at low airspeed, both keyboard and mouse, hold/autocenter settings, launch-heading stability, repeated moderate dive-and-pull (calm and living-air wind), deliberately excessive pull with actual stall and retained steering, landings from several approach slopes, and camera/carrier motion while banking. Require rendered flight evidence plus timestamped raw input and force/position telemetry, including frame-time hitches. Do not conflate portable plane fixture with terrain/player acceptance. If native low-speed launch or landing regression arises, repair the local candidate before packaging rather than restoring involuntary bank seizure.

## Gaming-mode qualification hardening (09:10 ET)

A historical false-pass could accept 42 degrees of peak bank with a 3.5-second automatic recovery and a tiny 0.35 m pull-up. The new native probe checks every held bank sample after reaching 35 degrees, rejects an involuntary drop below 30 degrees, verifies opposite input reaches -30 degrees, and checks 0.60 seconds of angle retention after release with auto-center off. Separate timestamped hold, reversal and release rows are independently checked by a portable verifier against continuous sampling, actual stall risk and carrier evidence. The new swoop gate demands a same-sample climb of at least 3 m (ordinary) or 5 m (high-speed) with >=12 m/s retained airspeed and a positive vertical velocity, plus physically consistent kinetic-to-potential energy and the existing dry landing and rendered screenshot gates. These are minimum gameplay qualification targets, not measured native results. Nine synthetic positive and negative parser tests guard the old false-pass shapes.

Owner gaming mode defers all native compile, rendering, shader, staging and packaged verification. The checks above are source-level and portable only until a real exact-head Unreal flight is available. The explicit persistent gaming-mode admission guard was also tested independently and must remain active until the owner ends gaming mode.

## Visual articulation cadence (gaming-mode source iteration)

The former wing and harness rebuilt their geometry on 30 Hz wall-clock timers while pilot/carrier transforms moved every frame. This could visibly step moving cloth, flap and strap geometry, and made accelerated fixed-time captures depend on host wall-clock timing. Active wing and moving harness now use a 60 Hz simulation-time phase accumulator (idle harness remains 30 Hz); the folded sail avoids periodic redraw, deployment/fold endpoints update immediately, and a hitch never queues multiple redraws in one frame. Carrier transforms remain per frame and all flight physics/collision authority remains unchanged. The strict standalone MSVC test passed at 30/60/120/165/240 FPS, inactive and forced endpoint cases, and a 500 ms hitch. Native rendering smoothness, wing mesh work, frame pacing and harness fit still require exact editor/playable verification after gaming mode ends. This is a source hypothesis to address geometry stepping, not a claim that the reported jitter is resolved.
