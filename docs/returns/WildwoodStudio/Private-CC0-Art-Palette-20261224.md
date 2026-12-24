# Second Studio art palette: actual CC0 scan candidates

Current dense-layered Studio Walked frame is too pale and open at eye level.
Large foreground boulders and repeated low ferns dominate; broadleaf canopy
exists but visually distinct middle foliage, clustered forest herbs, aged
fallen wood and grounded root formations are missing. Adding more of the same
small fern or rock is not enough. Existing private scan roster already includes
Fern 02, Rock Moss Set 01, Pine Roots, Tree Stump 01 and Dead Tree Trunk.
Those were not redownloaded or counted as new material.

All six acquisitions are CC0, official Poly Haven model pages/API:
- [Nettle Plant](https://polyhaven.com/a/nettle_plant): six independent rooted
  pieces, 2.2–21.7 cm authored height, for damp disturbed soil and broken cover.
- [Shrub 04](https://polyhaven.com/a/shrub_04): one grouped source mesh,
  approximately 58.4 × 14.6 × 21.9 cm. Catalogue-only until actual source
  separation; do not scatter a presentation row as an individual shrub.
- [Moss 01](https://polyhaven.com/a/moss_01): twelve true source leaf/stem pieces,
  1.5–3.7 cm high. Use only in small irregular colonies on actual damp support
  surfaces; the downloadable FBX is not the authored Blender geometry-node carpet.
- [Dead Tree Trunk 02](https://polyhaven.com/a/dead_tree_trunk_02): one 4.05 m
  weathered log, actual 83,128 source triangles.
- [Root Cluster 01](https://polyhaven.com/a/root_cluster_01): one 4.12 × 2.68 ×
  1.51 m actual root cluster, 225,261 source triangles.
- [Shrub 02](https://polyhaven.com/a/shrub_02): four independent 5,188–9,234
  triangle shrubs, **122.9–168.9 cm** tall after actual source node rotations.
  Before rotation their local heights are 116.7–171.2 cm. This is the critical
  missing knee/waist/shoulder foliage tier, not a tentatively oversized herb.
  The imported assets must preserve source-authored node orientation.

[CC0 licence](https://polyhaven.com/license), [official API](https://polyhaven.com/our-api).
Exact provider file size and MD5 verified on all 49 files, then SHA-256 recorded
for independent native staging. 148,875,272 bytes total, including 2K FBX
required maps, official 2K packed ARM, and glTF source mesh/meta evidence.
Actual source geometry 25 independent entries; grouped Shrub 04 remains excluded
from prospective instancing. Binary assets are kept private outside Git; the
public source palette contains only official attribution, URLs, hashes and
quantified actual source mesh dimensions.

## Native author/import boundary

The source validator and UE-Python importer are in
`Tools/WildwoodStudio/CC0Source.py` and `RuntimeCC0Import.py`.
Native authoring is **NOT RUN**. Use only a fresh separate disposable D: native
author project, with actual existing Living Ground MPC and exact source files.
The importer requires explicit project and source-manifest environment,
validates every source hash, imports individual FBX meshes with no generated
collision, requires real named mesh counts and bounding dimensions within 5% (or
0.15cm at micro-scale) of actual glTF source geometry, and wires explicit scan
materials from diffuse, linear ORM, masked alpha where present and GL normal
converted via native green flip. Living roots are fixed by existing native
wind collection and custom primitive data slots 20–23, not whole-mesh rocking.
Fresh load/compiled material, real alpha silhouette, bounds, wind differential,
collision/contact, and performant actual scenes still required. Native package
names are discovered by actual importer, not fabricated before import.

## Art integration plan, separate from the importer
- Place genuine Shrub 02 between rooted saplings and ground herbs along irregular
  shady/moist clumps, with physical route openings and a restrained scale
  envelope; use its measured dimensions in vegetation exclusion and crown/ground
  coverage. Keep nettle small, near damp disturbed soil, not waist-high by scaling.
  Existing genuine spruce/aspen saplings give taller growth and actual branch wind.
- Aged trunk and root cluster are an **assembly**, not independent global scatter:
  at a site with naturally feasible ground/shoulder and no water/path conflict,
  align the log's long axis to measured terrain, seat its bark/ends partly in
  actual native soil, and align root cluster to one coherent anchor. Validate
  contact along both ends and intermediate trunk, avoid floating root wedges,
  use natural damp moss clumps on sampled soil near root buttress, not on timber
  without an explicit verified contact surface. Do not place complete root
  clusters inside conflicting generic boulders.
- Keep substantial visual scans and physical clearance independent of decorative
  micro-vegetation: a bounded trunk-only clearance proxy, fitted to actual scan
  geometry, not one giant bounding box over root arms or empty space. Require
  real player capsule and glide-wing collision traces and no encroachment on
  canonical paths. Root survey must demonstrate actual solid/contact shape.
- Use actual native material/geometry readiness, instanced rendering, finite
  density/stream distances, actual rooted gust readback and matched real images.
  Do not admit any new living model to runtime until the root/secondary branch
  motion and opacity receipts pass. No effect on baseline Wildwood geography,
  original Lantern Hollow, or other project artwork.

No source branch claims native integration, actual visual qualification, a
package, or a playable owner-approved forest. These private source assets are
now present; other work may continue without a native slot.
