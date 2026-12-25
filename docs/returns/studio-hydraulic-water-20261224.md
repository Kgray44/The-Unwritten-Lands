# Studio hydraulics | 2026-12-24

Actual owner-independent Bank coverage screenshot from native 59c1547c at
(32,24)m, terrain digest 19500586, showed an angular reflective water sheet.
Original source assigned sea level to dry bank vertices beside elevated
streams, then triangulated and clipped those incompatible stages; source
water vertex input also used world UV as coastal swash coordinate and
encoded depth in the signed velocity channel, B depth=0 and false A eddy=1.

The initial stage-support-only portable result measured Bank max grade
70.192 to 2.213, but failed steep-area criterion: 11.862 to 20.616 m2 on
four actual field patches. Exact residual readback showed every >45 degree
face at dry clipping edges, not true longitudinal rapids (0m2 of actual
source grade >45 degrees). Bank example old actual water12.41m, dry terrain
12.03m, falsely pulled stage down 0.38m across 0.24m. Simply lowering stage
without recarving the bed also failed real continuity: 300 to217 wet route
centres against strict >=75%.

## Tested checkpoint

Published exact 6a6a083074bcbc6f98b1e3ec2c6a7573af8fd46a
(`gibbs/studio-hydraulic-water-repair-20261224`). In the new independent
Studio geography, actual bankfull stage is measured at the outer carved
bank (width+1.3m), connected receiver stages stay downhill, and the real
terrain bed is recarved from those stages/depth. Shared stage interpolation
mixes only actual adjacent graph sections. The physical query and rendered
indexed/area-weighted water mesh share the same adaptive terrain faces and
corrected signed depth. No synthetic flat decal/normal or fake current.
Existing creek film receives inland UV, actual depth/area and zero unsolved
flow/eddy/swell/runoff; rain ripple updates remain enabled.

Actual strict MSVC C++20 /O2 /W4 /WX tests:
- Existing 300/300 routed wet centres retained, 202 bankfull corrected nodes,
  maximum stage drop 1.197m.
- Local comparison terrain topology unchanged, 2863 real height vertices
  corrected (max 0.752m), local portable geometry hash
  a4123a553ce4834b to e467e58eb5322600; native full SHA/digest still needs
  actual compilation/playable render evidence.
- 252 explicitly newly wet vertices within physically recarved shoulder;
  no arbitrary dry-land flooding. Prior Bank (32,24) and arrival (-36,-92)
  remain dry. Far terrain identity, actual shared physical water/mesh
  vertex and triangle centre agreement preserved.
- Total steep area 11.862 to 5.147m2 (-56.6%); wet area1328.112 to1483.165m2.
  Existing StudioTerrain 6000 probes and AdaptiveStudioMesh synthetic,
  fine relief and actual small mesh all passed.
- Remaining Bank defect: a connected pond level11.30m adjacent to corrected
  stream10.36m, 3.875m2 fully-wet and5.146m2 cross-steep. This is not an
  approved waterfall, and rendered visual qualification remains pending.

## Separate pond refinement

The subsequent source-only branch groups actual priority-flood depression
cells into connected equal filled-level basins including shallow boundary
cells. A finite graph stage propagation reconciles genuine immediate
spill/outlet equality and downstream non-rise, with basin floor regraded
only inside its own depression. Strict native-free follow-up passed all three C++ suites (new hydraulic,
existing StudioTerrain and AdaptiveStudioMesh actual small field). Native-free
Bank max grade 70.192 to 0.342; all false cross-steep, fully wet and clipped
edge >45-degree Bank area zero. Across actual sampled patches total steep area
11.862 to 0.001m2 (-99.99%); one residual 0.001m2 clip near a shallow edge
outside Bank remains, not a visual release claim. Wet area1328.112 to1368.690;
all300/300 routed centres wet. 10 actual connected basins,235 adjusted pond
nodes max1.028m and233 adjusted channel nodes max1.197m. Local real terrain
5677 corrected vertices max0.941m, patch geometry hash a4123a553ce4834b to
77d8c208da91f7bb and far terrain unchanged. 251 newly wet vertices all inside
actual carved shoulder. Both original dry anchors remain dry. Immediate
outlet/basin stage equality, downstream monotonicity, shared water mesh and
physical query at all emitted vertices and triangle centroids passed.
Native full-world terrain digest, rendered bank/pond comparisons, actual
walk/river crossings and package material checks remain required.

Normal Wildwood, old private reference scene and previous packaged builds
were not edited. This is not a release or actual GPU visual claim.
