# Independent Studio physical adaptive relief candidate

Source branch from first exact Studio 5289585e, first native copy untouched.
One physical UGenesisTerrain component, one triangle mesh/collision authority;
no overlapping overlay, WPO, PDO, Nanite claim, or manufactured scan data.

The 512m destination is partitioned into 1m base cells. Four-metre actual
habitat observations classify dry traversable coverage; deterministic
quantized priorities admit half-metre cells and bounded quarter-metre
pockets. Exact cost accountant includes every transition triangle and caps
the total at 1.5M (first source had 524288). Reserve 20% of the added budget
for quarter-metre pockets, return unused budget to half-metre coverage.
No claim all cells are quarter-metre. Wet/steep/outer areas can stay coarse.
One global integer 1/8m lattice deduplicates every shared boundary vertex.
Coarse subcells split boundary edges to match each finer neighbor and use a
real center fan only where stitched. No T-junction, gap, or skirts. Static
topology never shifts under the player or trees.

Each physical vertex samples the same existing Studio hydrology/analytic
surface once. Independent +/-5.5cm bound fine analytic relief at sub-metre
scales is suppressed by existing creek/wet buffers; does not change water
authority or old recipe default (zero). This is actual geometry, not scan
height displacement or arbitrary shader color. Area-weighted mesh vertex
normals and actual sample habitat feed source PBR. The per-1m face table
queries exact emitted float heights and water barycentrically; material
fields interpolate from same vertices and physical normals come from the
actual face. Art anchors, player spawn/landing, gameplay elevation/contact
and water clipping therefore use one mesh. Art still confirms actual
component trace. Native early gate independently samples mixed level faces
and transition seams; height delta <=1.5cm, interior normal dot >=.95;
no accepted native coverage claim until real trace evidence.

Portable tests: deterministic budget and levels, total projected area,
interior edges exactly twice/outer edges once, vertex/face/edge barycentric
height and water, material interpolation, bounded fine relief and unchanged
wet water/height. Optional actual small field full topology. Native first
5289585e parser has fixed 1m counts and remains untouched; successor native
qualification must accept version2 only when actual topology counts, seams,
collision and shader/landscape proof all pass. Actual full-size memory,
terrain generation cost, draw/shadow cost, loading time and performance
remain unverified. Relative scan heights still belong to source material
detail and real licensed debris, not uncalibrated global collision WPO.

The single-surface native art gate additionally rejects a tile if its actual
root/debris seating trace differs from the exact adaptive query by >1.5cm.
The build-only vertex map is released before normal accumulation. Redundant
height/water arrays were removed (water consumes the exact shared vertices).
A full-size actual habitat plan-only portable test reports level counts and
Euler vertex/portable-memory upper bound before any expensive full-size
mesh generation; native collision cook/render and memory remain actual gates.
