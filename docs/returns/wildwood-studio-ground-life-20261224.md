# Wildwood Studio � ground life, first real local interaction source

Independent Studio visit only. Main/ordinary Wildwood, the Lantern visual twin,
existing recipes and journey saves are not altered.

## Why the previous floor did not respond

The Studio actor takes an early Tick route through AdvanceStudio. The existing
Zephyr Update and Shore sole event path require the legacy canopy/valley. They
were not called by Studio, even though current HISM fern/grass/flower batches
already have GroundContactRooted and live material parameters. Reusing the
entire old canopy/shore simulation would be a false authority.

## Implementation

- Consume the actual local UExplorerMotion contact serial, not synthetic
  distance footsteps. Confirm continuous player motion, actual grounded
  movement, local owner, exact adaptive terrain component, actual sole support
  trace, no standing on an obstacle, no water/channel and bounded local groups.
- Reuse the existing FGroundContact root bend, exact temporary mesh/material
  proxy, heel anchor, copied live WPO root inputs, natural damp/load response,
  and finite active/resting caps. The Studio only queries resident near HISM
  groups. Before retiring any tile, restore exact source poses and destroy its
  transient proxies; no persistence across visits.
- Add a separate deterministic tiny contact debris layer: five existing
  authored tracked Arbor assets BirchTorn, NeedleCast, ForkedTwig, StormStick
  and BarkScroll. These are existing authored leaf/twig/wood meshes rather
  than licensed scans, not new invented placeholders. They supplement, never
  replace, actual scanned vegetation. Exact mesh/material/render data loading,
  physical adaptive terrain seating and eight-point footprint relief are
  required. Missing assets are logged and omitted, never fabricated.
- The existing exact twig fracture mesh path and triangle/dimension/sole
  gate are reused. Only a confirmed fracture may play the existing owned snap
  sound. No arbitrary sound on proximity. Actual loose transforms and root
  recovery are read back after motion, with actual native instance restoration.
- Use a Studio-only instance of existing Spindrift bounded to 48 foot dust
  particles, with dry soil/moisture and actual local rain/wet gates, local
  velocity direction, real terrain intersection; no old coastline waves,
  foam, rain, outflow or audio owner writes. This does not disable Studio wind.
- No new global cvar, renderer, wind, terrain, collision or gameplay inventory
  changes. No save writes or imported external binary assets.

## Validation

Portable Tests/WildwoodStudio/StudioGroundLife.cpp isolates deterministic signed
tile planning, true plane/footprint/water exclusions, bounded debris count,
load/moisture/dust gating and actual shared brittle logic. Source and parser
fixtures are separate from native verification.

Native qualification: add -StudioGroundLifeWitness to a private D-only
WayfinderTest-Studio-* offscreen route. Collect exact source/mat IDs, actual
native HISM pose/count, actual physical sole events, rooted wind/recovery and
actual loose displacement/real fracture gap when present, no leaked handles.
StudioLifeEvidence.inspect rejects no actual movement, missing rooted
recovery, invalid source restoration, no actual loose displacement, or fracture
count without an actual gap. Dry dust and twig snaps must be independently seen
before calling those categories proven. Typical route may not naturally hit a
twig; use real player steering/foot contacts on an admitted loose twig rather
than invoking contact logic with a synthetic position. Render close ground in
motion, with matched wet/dry conditions. Native compile/run, rendered visual
proof, audible actual snap and frame pacing still pending.

For package admission, explicitly add the five exact tracked source mesh paths
to required cook folders and verify source/material on actual cooked load.
Do not claim newly acquired CC0 scans have been imported by this source.

Ambient airborne Zephyr Drift currently derives real parent/branch seating
from legacy ReadyCanopy/ReadyValley. Studio requires a separate actual parent
geometry supplier to qualify that system, rather than emit arbitrary toy motes.

Actual serial portable verification after normal Build339 terminal:
strict MSVC C++20 /O2 /W4 /WX /EHsc compiled and actual executable exit
0; stdout SHA256 64c0b8ea2ab5575d26a863385b49db721be24775a8797d45886846d6f61700d1,
stderr SHA256 e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855
(empty), exact test executable SHA256
80ccc0ee1e011c9ef73f782d0c1b8b085749917a9604d24fa3c13f91210e0e14.
Native/rendered qualification still pending. The separate ecological hierarchy
assertion failure is not a GroundLife test failure or a claimed pass.

## Surface litter moisture refinement (separate source successor)

Actual a5fbb237 native evidence (result SHA256
06150c863af620c4978fbc8e67fc7f5f25a4cb5cb1b92e536b184906c7a654b3)
recorded eight actual planted soles, three movements, one rooted recovery,
and two loose displacements. The leaves displaced 10.42 cm and actual
StormStick (407/408 family) moved 4.158 cm without snapping at a measured
430 cm/s. The surface weather was dry (rain/wetness zero) but the old
combined wet value was .292 because of deeper substrate moisture.

Rooted vegetation retains its previous substrate-dependent damp value.
Loose exposed litter now takes the maximum of actual wetness, rain and
15% of substrate moisture; a dry exposed twig above moist soil can fracture
when the existing physical eligibility gate permits. Rain and wet surfaces
remain protected. Dust still uses the original substrate moisture and
weather gating; no extra dust, snap force or synthetic planted sole was
introduced. Existing non-Studio contact callers keep the old default.

Portable fixture cases cover substrate-moist/dry-surface eligibility,
wet/raining inhibition, insufficient load and unchanged dust rejection on
moist soil. Native evidence parser requires an actual exact authored
ForkedTwig or StormStick source, measured load/wetness and actual fracture
gap, not a reported count alone. Source and parser Python tests passed.
Strict C++ compiler slot remains pending during the active serial native
diagnostic, and no actual fracture/dust render or sound acceptance is claimed.
