# Paper birch planning check

This fresh Province test asks whether individual paper birches can use the terrain and lateral light available to [spruce and maple](ModelTrial.md) while preserving every adult placement. The existing contest picks the species, age, location, scale and yaw. A63 describes the architecture of form 302 only. Form 301 keeps its previous role. No existing seed or visit selects this test.

## Trial

Use V3 `ForestTiles.h`, `ProvinceBirch.h`, `BirchSurvey.h` and `ForestSurvey.cpp` over the existing mixed planner. Include Arbor `BirchModel.h` at `7f0acfeb`, `MapleModel.h` at `09be18b1` and `TreeModel.h` at `63bc41e3`. With the matching Core terrain and district inputs, use `V3_BIRCH` on the portable ForestSurvey with assertions enabled, independently of the mesh and performance arms. Use seeds 204, 232 and 17437 when admitted. A distinct ecology ticket retains the layout, terrain, water and occupancy of the control.

* `BirchCohort::Plan` resolves immutable light and terrain before testing support and neighbours, including competing offers across the tile boundary. It leaves the earlier model choices unchanged. A full-disc switch to Escarpment drops the earlier 302 description.
* The protected root hold stays at 1.15 m before uniform scaling, with 1 m root art, 0.52 maximum grade, 0.52 m relief, 4.25 m moving crown and 2.35 m clearance. Apply the original capsule and every existing margin. No older height-band reduction applies to procedural birch.
* `BirchCohort::Matches` compares all three borrowed spans against the independently retained complete owner. It repeats the site and model checks against the same immutable surface. Missing tiles, shifted or omitted seats, stale water or a changed key fail. Keep both owners alive and immobile through the comparison.
* The fixture samples the same two-by-two tile blocks around Young and Hardwood as the earlier comparison, once per tile. An absent 302 is reported as incomplete coverage. Nothing is planted to satisfy that condition.

## Evidence and limits

PASS for an independent in-memory arithmetic check of ordered compaction. Every five-slot sequence of rejection, birch retention, steep replacement and other retention at both ends of a 400-slot array gave the expected output. The 2,048 sequences included 2,560 retained birches and 2,560 replacements. The C++ fixture also exercises stale, partial, corrupt and displaced rows. C++ and the seeds are NOT RUN.

The study supplies no mesh, material, registration, collision certificate or player exposure. `M_ProvinceBirch` is unbuilt. A later authorized display trial needs its own material, verified root and trunk grips, full post-pack measurements, real upper-water and prior claims, and a separate registration decision. Preserve the earlier two-material path.
