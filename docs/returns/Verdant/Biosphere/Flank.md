# Hillside thickets in new provinces

**Source review only.** This is a separate fresh-world experiment. Existing visits, authored grants, valley controls, unqualified Sprays and earlier province recipes stay untouched. It needs no scene, camera, world tick or additional placement owner.

## What drives the shape

An opening can have no overhead shade and still lie immediately alongside a stand. For each original 8 m family centre, sum the directional influence of accepted crowns within 9 m. A crown's influence tapers with distance and projected radius. Opposing crowns cancel their directional influence. Current A55 exposure, age, enclosure and moisture adjust the spruce contribution. A missing or displaced paired model withholds the result. Young cohorts, broken trees, available light, shelter, soil and confirmed downed wood affect establishment. No player position enters any of these calculations.

A coherent one-sided signal turns the group along the stand and contour. Two shorter companions can occupy the light side. The other two continue along the rim. A broad five-cane mountain maple can anchor a sheltered opening. Narrow sites favour a compact stem. A higher first branch permits taller leaders on grades where the maple would intersect the hill. The selection estimate changes the proposed form only. Every root, branch, motion envelope, closed contact, water and external check still runs. Cohorts with fewer than two survivors fail. Both the original veto on open communities and the protected start remain.

### Design evidence

* Epic's [PCG Biome Core reference](https://dev.epicgames.com/documentation/unreal-engine/procedural-content-generation-pcg-biome-core-and-sample-plugins-reference-guide-in-unreal-engine?lang=en-US) describes child generation and priority-based differences. Keep an adult and event snapshot before family proposals and freeze those before herbs. No second PCG actor writes to this ledger.
* Epic's [PCG generation modes](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-pcg-generation-modes-in-unreal-engine) warn that coarse data can duplicate in finer cells. Consume neighbours but publish by half-open pivot owner. Verify cross-seam membership and reverse visit order. Streaming and frustum state have no authority over persistent growth.
* [Van Muijden's runtime placement presentation](https://www.gdcvault.com/play/1024120/GPU-Based-Run-Time-Procedural) covers artist rules and generating a local environment at runtime. [Ubisoft's procedural world talk](https://www.gdcvault.com/play/1025215/Procedural-World-Generation-of-Far) connects biome authoring to water and terrain. Keep the small, bounded detail pass separate from signed physical trees and use the actual shared site fields.
* [Reuling et al. on northern hardwood gaps](https://experts.umn.edu/en/publications/initial-tree-regeneration-response-to-natural-disturbance-based-s/) observed different shrub and tree responses to light, advance growth and seedbed treatment. Combine light and existing regeneration with substrate checks. [Marx and Walters on seedling survival](https://besjournals.onlinelibrary.wiley.com/doi/10.1111/j.1365-2745.2008.01360.x) found substrate effects varied with wood and species. A grounded event can bias nearby establishment only. No roots are permitted inside the log. No simulation of elapsed years or calibrated survival rates is claimed.

The chosen weights are art controls. Small analytical checks with three neighbours at offsets (5,−3), (5,0) and (5,3) m, swept radius 2.934 m and strength .78 give these proposal probabilities for the fixed .19 input in `FlankSurvey::Shapes`.

| Condition | Probability |
| --- | ---: |
| No neighbouring source | .10260 |
| Opposing rows of trees | .19000 |
| Lit margin, .19 grade | .57183 |
| Same with .85 nurse signal | .80132 |
| Same without nurse, .46 grade | .35893 |
| .52 grade | .19000 |
| Lower sun .21 | .40491 |
| Bedrock .60 | .19133 |

These are evaluations of the equation, before random selection, permission, physical seating, competition or rendering. The .90-scale mountain maple has only (.35−.02) / (1.48 + .024/.90) = .21903 planar grade before conservative uphill branch contact. Its .40 root-grade rating alone cannot guarantee this. The largest new outer-pair displacement is 3.052 m within 3.15 m. Two maximum spans including 24 mm on both sides reach 9.4856 m, below the minimum 10 m between nonadjacent families. There are still 144 centre attempts per tile, at most five proposals per family. At most 144 extra radius queries read four owners each, before the same fixed contest. Increased generation, competing groups and the cost of the remaining compact meshes need measurement.

## Integration

Over Core `582c870f`, use the private V3 [province files and dependencies](Province.md), the A55 changes in `d75fa597`, and the thicket changes in `d466caae`. Keep all ordinary paths. A55 needs Arbor `63bc41e3` TreeModel.h. Its actual Build requires TreeGraph.h and TreeGeometry.h from `0c1d115a`. No native mesh has been admitted by this experiment.

1. Bind fresh `Ticket::Ecology` to a new edition with unchanged complete ground, water and fixed claims. Use `ForestTiles::Individuals::Plan::Begin(fresh,control,x,y)`, bounded Step, and copy the two spans of its resolved Batch together. Only Canopy101 gets a 48-byte model. Keep the full-precision pose. Validate exact site and identity with `Individuals::Verify` against the emitted mesh before publishing. A51 and other forms keep their own authorization. A55 and A51 never inherit old vertical bands. Driver and materials must handle the entire family or withhold it.
2. A completed batch lookup returns `optional<Individuals::Batch>` by ticket and tile coordinates. Bind `Flanks::Adults parents{lookup}`. Preserve the backing storage until the trial ends. Use equal Forest, Events and Fringe for both thicket controls. Change Lower and set trailing Flank on the trial. Supply `Flanks::Rights bias{trial,control,masks,parents}`. Pass parents and bias directly to the existing Thickets::Plan. Masks owns Current, Clear and Bands plus `Nurse(key,x,y)` from V6 `3e068591` complete 451/452 grants. Unknown input must withhold. Keep full sweeps on the paired control too. Rebuild colonies under their own new stamp after actual packed validation. Revalidate actual host poses, rotated capsules, grade, stage and all previous permissions before reveal.
3. No release decision follows from a higher count. Prefer improved previously open 5–20 m directions across held-out grades at similar geometry and acceptable floor displacement. Require independent native path, cost, lighting and wind checks. Treat unverified geometry or permissions as missing.

## Paired measurement after a test slot

Compile the portable `Tests/Verdant/Biosphere/ForestSurvey.cpp` with assertions and `V3_FLANK V3_COLONIES V3_OPTICS` in C++20 mode using the same headers as above. Run one seed and an exclusive new output filename, redirecting stdout to a new file. Repeat only as authorized for the independent layouts 204, 232 and 17437. Per seed reserve up to 333,000,000 bytes for the binary plus 32 MiB for text, separate from any compiler or runtime overhead. A failed run can leave an incomplete file. The reader requires the complete trailer and exact slot, key and pose matches.

The harness reuses the same ground, checks adult receipts on an 8×8 tile neighbourhood and exports signed per-tile plan records. It prepares 6×6 thicket and 4×4 herb owners for a central 2×2 comparison. Use `python -B Tests/Verdant/Biosphere/FlankEyes.py <Arbor-root> <log> <binary>`. Compare A31 and A55 on identical stems. Then compare controlAll against flankAll with all tested herbs present, and A52 against the matching 206 placements only. The paired 48 m lines have four stations each and lie 64 m apart. South is holdout. All sites, including blocked and submerged samples, stay in the output. Up and down classify bearings by more than 1.6 m of terrain rise or fall at 8 m.

Read sky and horizontal angles, height bands, first hits between 5 and 20 m, the longest open arc, and the fraction of previously open bearings now blocked in that interval. A hit under 5 m never earns distant credit. The ground column counts terrain-first rays. Changed, lost and added rows span the whole central region, not the view. Path margin is only a conservative horizontal trunk screen for an 8 m segment. Mesh and triangle counts use the fixed L1 neighbourhood. They do not predict frame time or screen overdraw. The probe uses the unchanged static opacity model and omits native mips, gusts, weather, occlusion, structures, fauna, lighting and dynamic water. Its ledger is explicitly empty for events and artificial obstacles. The positive nurse case belongs to the arithmetic fixture only. No result grants traversal or physical admission.

## Optional spreading margin

`V3_SPREAD` adds a third arm to `V3_FLANK`. The original two stay on modes 3 and 4. Mode 5 sets the trailing `Thickets::Key::Spread` flag with Flank, a distinct Lower value and its own colony receipt. Keep the same forest and event keys, adult poses, Fringe state, protected start, water and complete fixed masks. No control canopy, registration policy or pre-existing world changes. On the private comparison alone, there are still five attempts per family at most. A 6×6 thicket study can visit up to 25,920 shoot candidates including repeated halo work. Each arm shares the single tree export. Allow 48 MiB for text with the extra arm.

A sheltered asymmetrical edge may send one earlier companion farther along the contour and the other toward a taller release. Use soil, light, renewal, signed fallen wood and neighbouring stand pressure. The shared centre stays in place. Both side shoots check their own plant community, position, whole terrain contact, existing rights and intra-family clearance. A broad upright 206 may occupy one side in suitable soil. Grade, branch height and root relief projections select an upright birch or conifer where suitable. The exact footprint tests still decide. A successfully seated large companion consumes its own outer position too. The remaining opening is intentional. Each pivot stays inside the existing 3.15 m family radius, including at the widest offset of 3.12873 m. All assets have to be authorized for the trial. A packed failure invalidates the family.

### Screening results

These are calculations on the signed geometry limits and level counts only. They do not establish visibility, support on a real island or frame rate. At each grade the 81 planar decisions vary centre and candidate scale over .90, 1.00 and 1.059 and both offset draws over zero, midpoint and one. The example has a 206 centre, sheltered lit hardwood, zero relative elevation along the contour and no obstacles.

| Terrain grade | Second 206 | Tall 311 | Compact 314 |
| --- | ---: | ---: | ---: |
| .15 | 53 | 28 | 0 |
| .23, .32 or .45, each | 0 | 81 | 0 |
| .52 | 0 | 0 | 81 |

The .52 row designates a compact proposal. It has no blanket permission. A uniform .52 incline would fail the guarded root relief check even for 314. A slope break under the footprint also needs the complete test.

| Illustrative group at unit scale | Width along contour, swept limits | L0 | L1 | L2 | L3 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Centre 206, companions 113, 114, 314, 315 | 6.11 m | 50,590 | 11,961 | 4,415 | 2,111 |
| Centre 206, companions 206, A35 311 | 8.73 m | 37,268 | 3,687 | 1,844 | 1,102 |

The width uses the midpoint longitudinal offset of 2.455 m or 3.01 m on each side and physical crown radii. The new centre-to-maple separation at .325 m lateral offset leaves 19.495 mm after both 24 mm reserves. This example assumes the four named compact forms, the A35 leader and the A47 shrub. It does not imply a larger real silhouette or universal saving. In particular a single 206 has a higher close-tier triangle count than several of the narrow forms individually.

### Measurements to compare

The same driver records `woodwork` and `herbwork` from the first solve only. These are generation operations, including halo work, excluding the one-step verification repeats. The `shoulder` strata count each accepted plant once over the middle 4×4 owners. Grade bins use ≤.22, (.22,.40] and above .40. Space is measured between guarded sweeps of the plant and nearest adult, grouped by <1 m, [1,4) m and ≥4 m.

`FlankEyes.py` accepts either two or three sealed arms. It reuses the terrain, adult geometry, masks and predetermined north and south lines. `PlacementFrom` and `PlacementTo` identify the paired rows behind the displacement columns. For spread the comparison is flank → spread. The optical `Against` column additionally isolates the leaf treatment on the same positions. `AdultFar`, `SaplingFar`, `StoolFar` and `HerbFar` break down first vegetation hits at 5–20 m before terrain. These count wood and leaves. `WaistHead` requires those hits at .90, 1.25, 1.58 and 1.90 m on the same bearing within a 3 m depth interval. `WallDeg` is the longest contiguous run of such bearings. The four-height values repeat on each height row. Count them once per arm and eye location. Report gains and losses, retained open arcs, visible sky, lower-plant displacement and full costs separately. A hedge immediately beside an observer earns no 5–20 m credit. This optical check cannot qualify an entrance or a walked path. Use the [registered passage checks](ProvincePassage.md) and an actual movement trial for access.
