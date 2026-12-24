# Calm flare fixture: canonical sampling and bounded refinement

## Native 337 evidence (retired, not publication)
- Revision 88331657; all eleven editor flight routes and Artisan gate passed,
  cook/UAT completed, packaged Atmosphere and Cruise passed. Cruise actual visible
  heading max 0.46 degrees over 185 samples. No actual abrupt course event was
  observed in that run, so event-specific validation remains unmeasured.
- The editor and packaged FlareCalm routes loaded the same Windward geography
  (terrain digest 84a44bd3, 66049 vertices) and actual physical Fir/Boulder
  batches (7666/3000). Editor screened 40544 directions, qualified one lane,
  completed explicit S flare with 37.98-degree trailing flap and clean landing.
  Package screened 40256 directions, qualified none, exited before launch.
  Original reject counts dry 28496, clearance 9242, coverage 100, uphill 377,
  side-slope 1095, obstacles 946. Actual receipts remain held and unchanged.
- The former survey was anchored to the current pawn location on a coarse
  19 m grid and sampled 32 directions. It could hide the single narrow
  available lane when the pawn's position or mutable sampled conditions differ.
  Identical generation digest rules out changed terrain; differing candidate
  counts establish a fixture input/admission difference, not which individual
  candidate changed. Decorative Walk generation happened at different times
  but is noninteractive and explicitly creates no new collision; do not claim
  that decoration caused the failure.

## Narrow correction
For private FlareCalm only, anchor launch locations and distance ranking to
the actual canonical island origin and scan its deterministic 19 m lattice.
If no fully screened pre-flight lane qualifies, complete up to three further
half-cell offsets. Each phase is logged; zero lanes still fails before flight.
No mid-flight retry, hardcoded successful site, deleted obstacle, water
suppression, injected airspeed, changed normal player settings or weakened
flare / collision / ground contact / heading gate. No physical world alteration.
The actual calm native atmosphere witness and real explicit S key remain
mandatory, including genuine dry gentle touchdown. Other routes retain
their original sampling/ranking and are not changed.

## Qualification
Portable source/contract tests added; strict isolated C++ landing corridor
test and native compile/runtime require the shared worker admission.
Re-run the normal native qualification with actual FlareCalm preflight
receipts, compare editor and packaged phase/selected coordinates, require
real flap, landing, calm, heading, screenshot and all existing full package
gates. No pass asserted before this succeeds.
