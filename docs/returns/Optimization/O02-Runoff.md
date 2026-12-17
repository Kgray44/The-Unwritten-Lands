# O02 and O05 · Indexed creek samples

Optimization lead on `codex/optimization-rill-pages`, reviewed [050](https://github.com/Kgray44/The-Unwritten-Lands/commit/e53fe364d568e5af688b13b981af7f1f1f6536b8) and [051](https://github.com/Kgray44/The-Unwritten-Lands/commit/cac59cef77def3fa1931961e137bce5a9bf4127d). This return owns Source/UnwrittenLands/Performance/Runoff and Tools/Performance/Runoff. Genesis Core owns the game, shared headers, integration, physics qualification and publication. See #9 for the ongoing register.

## Retain the original samples

A fine-ground sample in BedAt can consult three map entries. FloorAt, WaterAt, rain crossings, player movement and planting use that path. Selected soil impacts can ask for the floor again during WaterAt. Query frequency depends on camera, contact and location. Neither a rain hit count nor island build time measures this lookup cost. This experiment leaves both calls intact. It changes the way an exact integer key finds its four existing floats.

[Pages](../../../Source/UnwrittenLands/Performance/Runoff/Pages.h) precomputes a rectangle of two-byte page IDs around the refined cells. Each allocated block contains 8×8 values, a presence bit per slot and its signed origin. Most triangles can read all corners from the same page. At an edge the two other corners resolve independently. A pair of adjacent patches can supply a triangle even when the coarse patch beneath it is missing. All three corners must exist, including corners with zero interpolation weight. Never infer occupancy from depth.

Only the planned layout is eligible. Reject a sparse, oversize or unrecognized layout before inserting data. The allocation ceiling is 24 bytes per node, the size of two 32-bit coordinates and four 32-bit values with no padding. A missed store in the active experiment reconstructs the original map from occupied slots before continuing. ClearGenerated releases the index and invalidates occupancy. Nothing is serialized. The original stitch index, mouth-depth map, node order, triangle arithmetic, depth quantization, weather, waves, contact decisions and render data are untouched.

## Detached checks

**PASS** for MSVC x64 C++20 `/O2 /fp:precise /W4 /WX` on the [native replay](../../../Tools/Performance/Runoff/Replay.cpp). It uses the project's terrain, route, region, patch and vertex code. It compares a paged store with an independent map of packed signed keys. The portable array adapter follows the same operations but its allocation measurements are specific to this harness.

| Case | Observation |
|---|---|
| 25 fields for each of recipes 3 and 4 | 26 active, 24 with no course, no planned active fallbacks |
| Stored vertices | 1,711,578 exact payloads and 177,702 vacant slots inside pages |
| Triangle queries including edge cases | 16,767,268 checks, 16,359,906 hits, zero disagreements |
| Windward 1166 / 512 / 84, each recipe | 68,465 nodes, 1,195 pages, 2,247 directory entries, 8,015 empty slots |
| Windward bytes | 1,247,294 versus 1,643,160 raw coordinate and value bytes, 395,866 fewer (24.09%) |
| All active layouts combined | 30,821,240 versus 41,077,872 raw bytes, 24.97% less across separate builds |

Both Windward recipes had the same key set. 7,841 dry payloads differed between recipes. Each grid retained the original values from its own recipe. That count compares all four float bit patterns. It differs from counting only height changes above a tolerance. Tests include all D from 8 to 32, negative coordinates, signed zero, diagonals, bit 63, all eight corner occupancy patterns, the shared-patch exception, a one-node halo, reset, sparse and unsupported layouts. A returned miss must leave all output pointers unchanged.

These are storage arithmetic and detached query checks. They exclude Unreal's container slack, allocator bookkeeping, process peak, residency, actual authority travel and rendered comparisons. The raw bytes column is a deliberately minimal reference. Real TMap storage must be measured on the target.

## Core validation

The [generator](../../../Tools/Performance/Runoff/Trial.py) validates six source files as a complete group and prints an optional two- or four-file diff. Review both affected shared sources in the primary checkout and rebuild the editor with UHT. The field changes class layout. Never use a live replacement of the existing actor type.

| Independent switch | Purpose |
|---|---|
| -RillIndexStock | Original insertion and lookup, plus storage observations |
| -RillIndexReserve | Reserve the exact planned count in TMap and measure the same fields |
| -RillIndexVerify | Mirror every point and compare live face requests. Return original results. Suppress timing |
| -RillIndexPages | Use only the new index if eligible. Reject the result on any fallback |

Use one switch on the authorized unattended CreekReview or paired route. No flag leaves the original map in control. The [reader](../../../Tools/Performance/Runoff/Read.py) handles only closed ordinary or isolated paired logs. It verifies three builds, the recipe, section counts and the interval before join. It reports container allocation after insertion and the map storage retained from the previous reset. Keep preview, host and peer separate. Use fresh actors when comparing capacity and measure repeated travel independently. Include a clean binary without the wrapper as an additional control.

```powershell
python -B -m Tools.Performance.Runoff.Trial $core
python -B -m Tools.Performance.Runoff.Read $pair --arm baseline
python -B -m Tools.Performance.Runoff.Read $mirror --arm verify
python -B -m Tools.Performance.Runoff.Read $candidate --arm pages
python -B -m unittest Tools.Performance.Runoff.TestTrial Tools.Performance.Runoff.TestRead
```

**PASS** for six offline tests and seven existing baseline logs from 047 to 051. Initial 051 Pair creek intervals were 45.14 / 44.61 / 50.84 ms. Those logs have no direct map measurements. The reader leaves them unavailable. Full live verification needs the separate v3 and v4 bed and channel references, outlet, wet ford, dry save, paired movement, 1,611 wet / 44 reversing / 3,177 dry margin checks and v4 → v3 → v4 regeneration. Run verification first, then compare the active index alone. Independently inspect showers across the creek, wakes, shingle placement, camera turns, dry shelves and motion. Check at least three alternating pairs and review query-level traces before deciding.

**PASS** for 28 synthetic in-memory replays, each of four trial modes overlaid on seven closed logs. MSVC x64 C++20 syntax passed on a private copy of the 051 modified Creek.cpp and Horizon.h against installed UE 5.9 Development Editor headers. The first attempt failed because the extra include and field moved generated class declarations. The test copy uses line directives to retain the original UHT macro locations. The printed diff contains no such directives. Both the untouched and already-installed helper forms passed dry application. Changed 052 work in progress was refused as intended.

The optional replay argument `--time` compares 65,536 synthetic face requests in alternating order against a reserved std::unordered_map. It excludes construction, environmental sampling and Unreal overhead. Avoid interpreting timings collected alongside an editor launch. Use the three independent map configurations in the game to evaluate cost.

**NOT RUN** for a fresh UHT pass, linked editor, live allocator data, instrumented verification, material or movement acceptance and FPS impact. To return to the original lookup, omit the trial flags. To fully remove wrapper overhead, reverse only the generated changes and new helpers and rebuild through Core. No engine, asset, recipe or save changes are part of this diff.

## 052 · Gravel and tidal seams

[Core 052](https://github.com/Kgray44/The-Unwritten-Lands/commit/07444595d0def9d441040e4679dbcf886512a801) changed CoastRill.h among the six pinned files. The generator now also accepts that exact group. It still rejects subsequent edits. The reader rejects the extra Lens diagnostic, including malformed selectors. **PASS** for eight closed baselines through 052, 32 simulated instrumentation overlays and seven offline tests. 052-Pair's preview, host and peer creek intervals were 48.40, 44.72 and 42.41 ms. No live index change was present.

From an x64 developer prompt run `python -B -m Tools.Performance.Runoff.Banks` in a checkout containing the two reviewed Git commits. The temporary build places the original 051 declarations in a separate namespace. Both versions use the same dependencies, course inputs, first-visit order and synthetic world coordinates. The temporary sources and executable are released after the run.

**PASS** at ccbe5f2. Across 1,711,578 active vertices, the 051 and 052 versions agreed bit for bit on bed, wetness, signed depth, both velocity components, along and across coordinates and eddy. All v3 gravel values matched. On Windward v4, 1,962 dry corners changed gravel and 699 gained over 0.08, with a maximum gain of 0.633385. This comparison covers the two scalar inputs to the ground UV1 channel on the refined lattice. No rendered readback.

The seam test used 536 complete mixed wet/dry squares per recipe at 8×8 block boundaries. Each tested three positions on the diagonal and just to either side, both runoff endpoints and two wave phases. The 38,592 samples agreed exactly between packed keys and pages. At 2,520 samples at least one corner differed from runoff alone by over 0.0000001 cm. Per recipe, displacement yielded 384 wet and 246 dry samples without rain, 393 wet and 237 dry at full runoff. The test uses identity transform, wave gain 1 and the actual Runup and MouthShift functions. It stops before ocean selection. Actor transforms, final player contact, temporal highlights and meadow intersections remain **NOT RUN**.

The three timing processes summarized in [the campaign](https://github.com/Kgray44/The-Unwritten-Lands/blob/fb1136c9c5a4373f3f75600f6983e76f698bd2ed/docs/returns/Optimization/O02.md#051--fine-grid-water-lookup) favored pages on all 36 detached pairs. Median paired savings per process were 4.84, 6.51 and 7.34 ms per 65,536 requests against a reserved standard-library map. No Unreal time or FPS claim.

## 053 · Prepared segment compatibility

[Core 053](https://github.com/Kgray44/The-Unwritten-Lands/commit/44029faa03bd4a4e996c82a98852f9b9d278049d) integrated the segment table from #17 and retained the immediate projection as a Development control. This page trial now accepts the exact updated Creek.cpp and CoastRill.h only with the reviewed Terms.h. It preserves both projection paths, all verification and the release of the temporary rows before stitching. Keep the index flags independent of ReachAudit, ReachImmediate, ReachVerify, the cloud pulse and the camera checks.

**PASS** at ab81eee. Run `python -B -m Tools.Performance.Runoff.Banks --prepared` to compare 052 to both integrated projections while filling the grid from the prepared path. The two v3/v4 sets of 25 fields yielded 26 active courses and 24 dry fields. All nine fields matched bitwise across the three mathematical paths at all 1,711,578 sampled vertices, including gravel. Results matched for 16,767,268 triangle requests and the 38,592 additional seam contacts. Repeating without the option confirmed the original 051→052 dry gravel changes. Eight offline tests passed including a modified table rejection. A temporary combined 053 source rehearsal with #9 and #18 passed all 154 tests.

The detached replay uses synthetic contact inputs. No live query timing, actor-space ocean selection, UHT run or game result is inferred. **NOT RUN** for the integrated editor. Use the 053 prepared path unchanged for stock, reserved and paged arms. Check each against the mirror route before collecting costs. Roll back the optional wrapper independently of the segment change.
