# Split hoof contact in the Coastal146 editor preview

StagGround's single point looked good while a neighbouring edge of the
forefoot still clipped the bank by 13.09 mm. At the same stop the
unadjusted source skin clipped by 66.20 mm. Six points on each leg and a seventh on the left rear cover
the outer toes and heels. Choose the lowest signed clearance on the
actual terrain. Apply one vertical adjustment through the existing
two-link rotation solve. Preserve the hoof orientation, forefoot XY,
unchanged leader and path. A small downward correction fades out in
the first tenth of effort, upward relief fades to zero at full travel.
Clamp at 1 cm down and 7.5 cm up. Keep the 32 degree refusal and reject
the complete proposal if any limb fails.

[Unreal foot placement](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/FootPlacemenLegDefinition?application_version=5.7)
distinguishes the main contact from a second plant point. [Reindeer hoof
anatomy and contact](https://www.mdpi.com/2313-7673/8/8/600) motivates
looking at the distributed surface of a cervid hoof. The geometry and
all tolerances here come from this model and terrain. These are cosmetic
stance corrections. They do not model load transfer or gait mechanics.

## After mesh reduction

Run NativeDraft.py on a fresh private editor project with
`-AuthorCoastal146 -CoastalFootprint`. Genesis.CheckCoastalLods emits
each referenced soft vertex at or below 5 cm once per section for both
detail levels. Retain the log from that invocation. Replay with
`python -B Tests/Wildlife/StagPatch.py STAG.glb BED.bin WALK.log NATIVE.log`
using the same inputs as below. Omitting NATIVE.log exercises a source
control and the reader only. Reject partial captures, other limb
influences, sole crossings and gaps of 2.5 mm or more. This checks
quiet poses against the recorded terrain. It does not evaluate compressed
gait, rendered weights or detail changes in motion.

## Replay

Run `python -B Tests/Wildlife/StagRim.py Local/Fauna/CoastalStag-146.glb WildwoodMixedCm.bin Fringe146C.log`
from the same tree as the header. Keep the previous StagGround control.
The archived terrain, signed file hash, quiet leg assumptions, 989
recorded centre samples and inferred headings are the same as StagGround.
StagPatch averages the lowest support points and hock weights of the
source and both reductions for 321 directions through slope 0.20.
It selects the lowest point on level ground and adds the worst missed
point across 129 directions through slope 0.18 until each leg has its
allotment. The native log replay checks those positions and weights
against the header. StagRim checks leg ranges and the 1.65 mm target.

In Native155B the source-only selection left two crossings in 572
rotated leg placements at LOD1. The shared selection passed Native155B
and Native155C with 800 and 310 lower vertices respectively by level.
Each level passed 52 recorded, 572 rotated and 2,756 additional placements
at 53 new headings. Minimum to maximum clearance was 0.206 to 2.087 mm
at LOD0 and 0.328 to 2.443 mm at LOD1. This is a quiet stance replay.

The original 16 hand-picked probes missed a rear edge by 1.37 mm on
the eight-heading challenge. The last eleven headings were held back.

| Feet tested | Clipping with one point | With shared contacts | Lowest fitted clearance | Highest fitted clearance |
|---|---:|---:|---:|---:|
| 52 at recorded stops | 21 | 0 | 1.234 mm | 1.834 mm |
| 260 development | 118 | 0 | 0.557 mm | 2.025 mm |
| 416 challenge | 190 | 0 | 0.654 mm | 2.003 mm |
| 572 new headings | 276 | 0 | 0.397 mm | 1.996 mm |

Each result checks the minimum over the corresponding foot's vertices
in the bottom 5 cm of the rest model, 3,144 total across four feet.
Weight sums deviate from one by up to 0.000182. Normalize before applying
the hock rotation about the new foot origin. Largest shift 6.990 cm,
largest joint turn 21.34 degrees. Nine damaged log controls rejected.
Triangles crossing a terrain seam, other ground, imported weights,
rendered geometry, shadows, compression and moving gait remain open.

## Core comparison

After the private CoastalWalk and CheckCoastalLods gates, keep the same
control with `-WildStag -WildsAudit -WildTravel -WildHoofBed`.
Only for the candidate add `-WildHoofEdges`. This replaces the four
extra ground reads with at most 25 on the one preview leader. No asset
or release switch. Inspect both sides of the nearer front hoof and the
rear heels as the animal pauses, lowers its head and steps away. Use
`python -B Tests/Wildlife/StagRim.py --log LOG` for the candidate, and
StagGround.py for the control. The reader checks the selected patches,
bounded correction, fade, leader, journey and photo. It cannot establish
native vertex contact. The same glade, daylight, route and views are
needed for a visual comparison and a separate performance check.
