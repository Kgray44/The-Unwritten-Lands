# Wildwood ground layer and bank return

## WHAT YOU WILL NOTICE IN THE GAME

**PASS for Core's 118 editor walks at db5178aa.** A and C are matched offscreen BookRoute runs, separate from Windows 118. From the Drumlins arrival walk forward with W, switch perspective with V and look past the pale trunks toward the boulder on the right. Grass and ferns frame the opening in shots 7 and 11. At 14 the tiny flowering stems are difficult to see against the slope. C shows more exposed ground at several shaded edges. The Worn path, Grove and channel cameras are scripted checks. No extra player controls.

- Underfoot 17–18 and 21–22 show close soil, shade and grass. In Grove 19–20 a pale, angular shrub dominates both runs. Exact replay gives Bilberry, the sole accepted herb within 1.4 m of the target, cell (−38,−26,5) at (−268.06378,−180.42642,33.5343) m. The stock model uses nine straight canes with large pointed leaves. Another at (49.09,3.47) m matches the foreground in 14.
- Crag 23–24 is too close to rock to judge understory. Summit 25–26 and Divide 35–36 show gaps between scattered stands. Shore 27–28 and Mouth 33–34 show little or no vegetation in the wet strip. Pool 29–30 and Bank 31–32 show sparse, largely bare water margins. The conspicuous dark clumps in 29 occur in A too. Original Moss poses (−13.98,−38.59) and (−12.94,−38.48) project to approximately (1219,131) and (1203,110) using the recorded 83° horizontal eye. Six more predict x 525–613, y 21–52. The new 411 layer cannot account for A. The straight ground shading seam on the right of 29 remains visible.
- Both runs have 120 early Bilberry plus 1,767 appended, 453 Moss and the same signed counts for Vale 502/506/509 of 167/931/1296. C applies wear to two cushions. C added 7,121 of 7,741 regrowth drafts (0ef2fa39f77a9418), including 636 nursery moss, plus 328 Copse (173/35/17/103). Registration alone does not show which specimens can be seen.
- **PASS for native authoring of Copse only.** UE 5.9 private Copse3480, source 3480f962, asset-only ca288307. Four packages, 2,673,740 bytes, 16/16 levels with signed triangle counts, one section, two UV sets, no simple or convex collision. Copse3480.log and window-biosphere-1797663826314871600.json. The lease returned cleanly. Editor integration is represented by C. No claim of packaged promotion or owner acceptance.

### Measured frame time

UE 5.9 Development, Ryzen AI 7 350, RTX 5070 Laptop, Windows, D3D12, 1280×720, RenderOffscreen WaymarkTest. C adds WildwoodLitter, WildwoodScarps, WildwoodRegrowth, WildwoodWater, WildwoodSward and WildwoodCopse together. A and C predate the new Lowbush assets. Cold cache status and a named scalability preset are unconfirmed. Under the managed evidence root use Evidence/118-WildwoodWalkRoam{A,C}.log and Tests/BookRoute-118-WildwoodWalkRoam{A,C}/Saved/ with Screenshots/WindowsEditor or Profiling/CSV/Profile(20261219_020631).csv for A and Profile(20261219_020833).csv for C. Parse FrameTime from the final CSV header and retain rows with fewer trailing counters. Zero-based intervals include captures except the two explicitly before ReadEye.

| Interval | Frame count | p95 ms A / C | Over 16.67 ms A / C |
|---|---:|---:|---:|
| Whole file | 2200 | 14.986 / 20.977 | 84 / 159 |
| Enter to first shot [407,819) | 412 | 13.089 / 14.745 | 1 / 10 |
| Forward input to Across [830,1119) | 289 | 14.775 / 15.629 | 12 / 13 |
| Twelve holds [1119,2175) | 1056 | 11.847 / 13.734 | 26 / 36 |
| Grove before ReadEye [1295,1357) | 62 | 10.127 / 10.418 | 0 / 1 |
| Pool before ReadEye [1735,1797) | 62 | 10.392 / 11.233 | 0 / 0 |

**FAIL for a 16.67 ms whole-run p95 on C.** C frames 411 and 415 took 712.882 and 377.176 ms. Capture spikes also affect tails. Regrowth reports 43.201 ms accumulated, .925 ms peak. Litter bound at frame 771 with 14.846 ms pending, 56.756 ms accumulated. Bilberry final append A/C was .2597/.2204 ms with 241,536 logged instance bytes. Multiple simultaneous changes prevent causal attribution. Do not promote these timings as steady 60 fps, cancellation, multiplayer or isolated mesh cost.

## Ready for separate integration

**Lowbush pair.** Authoring code 8c2e00d3 plus 2d1dc024, tests 196b56be. The latter color adjustment fades radial spokes and retains every face, position, normal, UV, hinge and anchor. Run LowbushCheck.py. **PASS for native authoring.** Asset-only commit 46166f0c, Lowbush2d1d.log and window-biosphere-1797666377094618900.json. UE 5.9 private LowbushAuthor.py with -Lowbush -unattended -RenderOffscreen, worktree 8edd3a45 and staged tool blobs verified at 2d1dc024. The editor and lease both returned 0 without contention. Whortle 296,859 bytes and FeatherMat 373,782 bytes, eight matching triangle counts, one section and two UV sets each, no simple or convex collision. M_HerbWind reference and package names checked on disk. Whortle L0 built with 3,042 vertices from 3,000 source vertices. Other levels matched vertex counts. No mesh warning seen. See Roam D/E below for the editor comparison. **NOT RUN** for isolated prefix transition cost or package validation. Use the same validated M_HerbWind and lease as Vale. No asset overwrite. In the existing Wildwood batch select /Game/UnwrittenLands/Verdant/Biosphere/SM_Lowbush_ followed by the name, only after stock selection, with no change to ArtFor, Motion, masks, counts, transforms, save edits, cull policy or bounds used for ecological clearance. Preserve the original batch key K. The scarp Variant branch changes that key. Confirm complete asset and material readiness or retain the original for the whole group.

| Name | Old herb | Tier triangles | Support / tilted at unit scale | Material |
|---|---|---|---|---|
| Whortle | Bilberry | 3774/2274/700/420 | .05/.30 m | Existing Stems[0], class 1, WPO on |
| FeatherMat | Moss | 5998/1610/288/126 | .21/.22 m | DryMatter from Regrowth.Rigid, class 0, Response 0, shared Wetness, WPO off |

Bind the rigid MID explicitly in place of Leaves. Preserve the Tread display taper. Use one HISM per existing group, one section, no shadow, body or navigation. Keep the prefix consistent with the final append, with no second display of those rows. If choosing after full masking, avoid changing a live prefix except through a tested hidden transition. Validate gusts, lighting, culling, tier transitions and the low silhouette at the same cameras before adopting.

GroveLook.cpp replays 204/845b1ddb and fresh 232/996ef6ce. Bilberry totals 1887/1528, early 120/48. Across four tiers, rest plus eight max bends, 2,458,800 terminal checks gave minimum burial 4.112/4.459 cm. Moss totals 453/474, worn 2/1. Across normal and tapered poses, 396,756 skirt samples gave minimum burial 1.878/4.417 cm. Each mat retained a vertex above terrain at each tier. Worst maximum protrusion was 2.058 mm on the worn route. No contact test establishes screen visibility. Both fit the inherited .44 m stone radius at maximum size. Exact root attribution uses the matched floor code, not a new placement path.

### Roam D and E on Drumlins

**PASS for editor display and counts, mixed visual result.** In Core's 118-WildwoodWalkRoamE at 6993e286 look right on the approach at 14, then compare the scripted Grove at 19–20 and Pool at 29–30 with D. Whortle resolves into small leaves in place of the triangular mass. It leaves too much bare grass at Grove and almost disappears on the right shoulder. Keep FeatherMat. The dark clumps that stood above the bank and across the footpath are substantially reduced. A small yellow highlight remains on the trail. The separate nursery 411 layer has 636 of the same 7,121 regrowth grants (0ef2fa39f77a9418) in both runs. E uses class 1 for all 1,887 Whortle including 120 early, and class 0 for 453 FeatherMat including two worn. This is consistent with a silhouette change at existing roots.

Use the same BookRoute paths as A/C with D/E suffixes. WhortleStudy.py takes Grove.csv from GroveLook, then the two Screenshots/WindowsEditor directories in that order. At 1280×720 it reads the following half-open sRGB boxes from the original captures. Green requires G ≥ R and G−B > 14. Dark requires max(R,G,B) < 45. They count all matching pixels including background. Neither threshold identifies a species.

| Frames and box (x, y) | Signal | D | E |
|---|---|---:|---:|
| 14 shoulder (980–1090, 530–618) | green | 1547 | 56 |
| 14 path (622–667, 685–720) | dark | 315 | 0 |
| 19 / 20 Grove (44–815, 55–682) | green | 148259 / 148931 | 18014 / 16309 |
| 29 / 30 upper Pool (516–629, 9–63) | dark | 305 / 310 | 0 / 0 |
| 29 / 30 right Pool (1166–1260, 96–152) | dark | 477 / 479 | 117 / 118 |

Profile(20261219_021642).csv D and Profile(20261219_025823).csv E, same intervals and method as A/C. Whole file p95 was 20.690 / 14.298 ms with 199 / 68 frames over budget. Forward p95 19.895 / 11.722 ms, 27 / 11 over. Pre-read Grove 11.130 / 15.378 ms, 0 / 2 over. Pre-read Pool 12.801 / 11.829 ms, neither over. E whole-run p99 reached 121.46 ms including loading and captures. Bilberry append .2132 / .1899 ms and Moss .2680 / .2412 ms. Drift and Spire also changed. These measurements cannot isolate Lowbush cost or establish stutter-free play.

**Original offline WhortleFull study.** WhortleStudy.py preserves the signed mesh vertices and adds one low branch off each existing second joint with 45% larger leaves on the new shoots only. All four tiers retain the 3 cm root, 5 cm support, 7.6 cm burial and 30 cm tilted radius at unit scale. Largest swept projection bound is 43.152 cm against 44 cm. At rest, self-occluded leaf and fruit area rises from 7,164 to 17,152 px² at Grove L0 (recorded 83° eye, 2×2 samples) and from 102 to 231 px² at shoulder L2 (estimated 90° eye, 8×8). The test omits surroundings, wind, lighting, TAA and runtime tier choice. Recovery is partial. Triangles become 6594/4194/1285/600. For an isolated comparison use a separate optional asset with 8/8/5 cm native extension, same class, root, groups, fallback and grants. Measure cost and silhouettes at the same holds before adoption. No native asset or activation for this trial.

### Optional WhortleFull

**PASS for native authoring and editor display.** Tools 122826ad, asset-only 30648dff, private UE 5.9 WhortleFull1228.log and window-biosphere-1797670252681961300.json. The editor and lease returned 0 without contention. SM_Lowbush_WhortleFull is 514,725 bytes with 6594/4194/1285/600 triangles and 5377/3610/1366/690 built vertices. Each level has one section and two UVs. No simple or convex collision. Retain M_HerbWind class 1 and the original bilberry occupancy.

Review identified an abrupt loss of inner shoots at L3. The final recipe retains those leaves using tapered two-sided stalks. At the same 600 triangles, L3 projected area improved from 5,448 to 7,745 px² in Grove and 94 to 130 px² near the shoulder. WhortleMotion.py checked 1,056,000 vertex samples over three height ratios and 32 maximum lean bearings. Peak displacement 8.737 cm and sampled reach 39.300 cm, within the analytic envelope. WhortleStudy.py verifies the signed original and projected new growth. Use ValeTips.py <scratch-tests> WhortleFull and WhortleFull.cpp with the same four terrain fixtures as Seepage. At rest and eight maximum bends all 4,984,560 terminal samples remained buried at least 4.111 cm. The final L3 correction left every tested terminal identical.

Compared with Whortle, per-instance L0–3 triangle deltas are +2820/+1920/+585/+180. Drumlins with all 1,887 forced to L3 would add 339,660 triangles. At one-metre walk samples x 0–56 m within 12 m, at most 10 poses could add 28,200 close triangles. At 44/60 m including scaled .30 m envelopes, peaks were 76/115 along the walk, 46/105 at shot 14 and 58/81 at the Grove eye. These XY range counts omit clipping, occlusion, real LOD and temporal effects. No isolated GPU cost or gameplay claim.

### Roam F and G

**PASS in 118 editor captures.** All twelve ReadEye poses match E on Drumlins. F adds Swale. G also changes SpruceFlush and WhortleFull. All three log the same 7,121 regrowth, 328 shrubs, 453 FeatherMat and 1,887 bilberry, including 120 early bilberry. WhortleFull in G restores the low sprays at Grove and a visible shoulder plant without the angular mass in D. The following signals use the same boxes as D/E. Changes in other foliage and lighting also contribute.

| Frame | Signal | E | F | G |
|---|---|---:|---:|---:|
| 14 shoulder | green | 56 | 55 | 174 |
| 19 / 20 Grove | green | 18014 / 16309 | 18019 / 16275 | 26674 / 24986 |
| 29 / 30 upper Pool | dark | 0 / 0 | 0 / 0 | 0 / 0 |
| 29 / 30 right Pool | dark | 117 / 118 | 117 / 116 | 118 / 118 |

Within the tighter Grove box [392,603) × [318,518) with G > R+6 and G > B+18, F to G increases from 6244 to 14178 pixels on 19 and 6081 to 14062 on 20. The shoulder [1016,1065) × [565,619) increases from 21 to 103 pixels. The combined regrowth peak was .922 ms in F and 2.301 ms in G, both above .85 ms. The logs cannot isolate this mesh's cost.

### SaplingsA and MarginsA

**PASS for integrated contact replay, mixed visual result.** Core 0585fa59, Dev editor BookRoute 118-WildwoodWalkSaplingsA and 118-WildwoodWalkMarginsA. Use the A/C evidence paths above with those suffixes. The initial W and V walk is followed by scripted Fir, Hemlock, Rush and Bluejoint holds at images 16, 18, 20 and 22. Needles are very faint, particularly against open soil on 18. Arbor reports denser needles at source 8716bdba, pending separate native review. Broad golden blades obscure much of the lower rush and bluejoint on Drumlins. Corries 20 shows the rush base clearly. No definite lifted plant is visible. The logged Confluence gates require a supplied fresh channel and a dry root. The replay independently checks both rain extremes. Reconstructed target positions from camera pose and the 26/43 cm offsets match all eight ranks and positions within .2 mm. This does not establish contact for every rendered vertex in motion.

| Signed result | Drumlins 204 | Corries 232 |
|---|---|---|
| Regrowth | 7121 / 0ef2fa39f77a9418 | 4674 / e70442f97960024f |
| Copse | 328 / 0e6c006cc7e1ab8d | 206 / 5cab9a77bdf3450f |
| 441–444 | 53/32/66/50 / f2d44a499bf48a63 | 36/24/51/33 / 9df4eb3d10e1d4d7 |
| 431–434 | 9/0/1/20 / ee45e26cd112e554 | 9/0/3/14 / 37d3b1bef78c2348 |
| Fir / Hemlock plane residual | 0 / 0 mm | 0 / 0 mm |
| Rush / Bluejoint plane residual | 1.083 / 3.488 mm | 1.622 / 8.136 mm |

Test 360ff5af reconstructs original flora bounds with the seated axes, nonuniform height, motion and padding, root cone checks and integrated ClearMargin. The prior .62 m screening approximation gave 202 juveniles and 35 bank plants on Drumlins. Use the integrated receipts above for these two routes. Both precise and fast MSVC builds match all eight ordered ID/form hashes at 16 units and one unit. The editor job added the last layer by frame 299 on Drumlins, peak 1.082 ms for combined regrowth, and 314 on Corries, peak 1.032 ms. Keep screenshot frames and the four following frames out of timing comparisons. Both runs are standalone editor trials only.

In scratch use Core 0585fa59 Source/UnwrittenLands and Tests/Verdant/Terra. Include this branch's Tests/Verdant/Biosphere headers and MarginReplay.cpp. Supply LivingReplay.inl from WalkReplay.py --passage in another empty folder, copying just that file. Run WildwoodReplay.py with the scratch Biosphere tests folder and Saplings, then BankExample.py with the scratch Terra tests folder. Define BIOSPHERE_MARGIN, WITH_EDITOR=1 and UE_BUILD_DEVELOPMENT=1. Use C++20 with assertions, /W4 /WX /Ox /MD /link /stack:16777216 and include Source/UnwrittenLands, Landscape and Hydrology. Run MarginViews.py with the evidence folder and private output directory containing Margins204.csv and Margins232.csv. Each invocation needs a separate output directory.

### Bank grass clearance

**PASS offline only.** Source d6faa65f, GrassTaper.h, add BIOSPHERE_TAPER to the replay. This optional display hint takes an entire confirmed bank of at most 64 plants, 1,568 bytes in the MSVC trial. After live verification and successful display registration and before releasing the reader, call FreshBank::GrassTaper::Build with the current world, canopy, River->Ticket, River->Plan, Wetland.Count and Wetland.Ids. Missing, partial, changed or oversized sets preserve the original. Discard the hint on retirement, occupancy change or rollback. Preserve the same owner and ticket lifetime.

Apply At to a display copy of each original seated SM_Marram pose, with the same world, canopy, ticket, island pivot XY in metres and original Z scale. On a valid result, replace only Z scale with HeightScale and add the original unit up vector times ShiftAlongUpCm to translation in cm. This holds the entire local z = −6 cm plane fixed. Height bottoms at 47% under the strongest neighbour and fades to full over its tilted radius plus .70 m. Keep the unmodified transform for residency, future lookups and rollback. Drumlins tile (1,−4) was already present by frame 24 and regenerated at 474. Refresh affected resident copies on activation as well as future loads. Keep the original display if the owner cannot cover both. Never feed this into placement, water, collision, persistence or wildlife.

Main grass candidates before final rock pruning and fringe additions at 2.35f cover gave 73 affected in 18 surveyed tiles on Drumlins and 48 in 19 on Corries. Five and seven respectively crossed tile boundaries. The two photographed banks had 4/4 and 1/2 affected candidates. Reverse traversal matched. The root plane and MarramSeat correction were unchanged at both test slopes. Precise / fast peak query time per sampled tile was .0077 / .0053 ms and .0040 / .0046 ms respectively. These are offline CPU samples. Actual instance counts, resident update cost, native visibility and in-motion comparison remain unmeasured. No shared source edits or activation.

### Further isolated proposals

**Edge.** 9279e9e5 staged separately. fb53271c adds EdgeRead.py and EdgeSurvey.cpp. Windows 117→118 shot 14 had 27→0 pink pixels in inclusive x 1000–1062 y 320–375 for R>150, R−G>32, B>G. Repeating on editor 118 A/C gives 0/0. At the projected 509 root the L3 coverage rises 1.94→4.36 px², zero→three half-covered pixels. Unlit linear pigment over measured 118 median RGB (141,119,83) gave zero qualifying pixels at unit gain, one at double. The isolated variant cannot promise the old pink signal. Median size tests per early/late group at fixed relative eyes across 205, 222 and 232 give L1 fern area within 2.1% of L0. L3 violet area rises 1.25–1.89 to 3.00–4.45 px². No camera or quality dependence in admission.

### Freshwater margins

78024027 requires Arbor Wetland.h 2043dde5. Use Woodland::FreshBank::Propose on the fixed fitted channel every 2 m from headwater, distinct station index under 512, unit tangent and real half-width in metres. Use the signed 25 cm post-carve inland nodes only. Node carries Z, minimum and maximum signed depth over the full weather range, gravel and wetness. Require actual freshwater identity, approved edits, token, producer, digest, current canopy and prior occupancy throughout. Unknown or tidal data never grants open ground. The live owner must supply prior clearances, floodplain, shore, ford, water, stock, stones and protected views. Reserve drafts before batching. Resolve Loses against all proposals in a 2 m halo including losers. Use half-open 12 m ownership. A veto leaves a gap. Six attempts per station maximum. Scale uniformly, no extra sink, MakeFromZX from (−East,−North,1) and yaw. Class 1 for 431/432, class 2 for 433/434. Dry bank proposals use moisture, elevation relative to the verified water surface and local ground. No aquatic placement, debit or river modification.

| Offline terrain | 431/432/433/434 | Seam crossings | ID and code digest |
|---|---|---:|---|
| Drumlins, Till and Storm independently | 9/0/2/24 each | 5 | e8da53083ae0e35d |
| Corries | 9/0/3/16 | 8 | a18b9dc98e27b408 |
| Shelf | 20/3/4/15 | 8 | 962f16bef5f95637 |
| Gorge | 11/2/2/14 | 5 | fbe5ad9f493427f5 |

FreshBank.cpp passed shuffled order, tile halos, signed witnesses in dry and full rain, clipped-plane bounds, missing coverage and interior defect tests. Maximum support departure 17.61 mm. Minimum modelled dry clearance 127.728 mm. First pass 3.78–5.55 ms, cached 1.88–3.65 ms across 101–114 stations in the precise trial, excluding owner work and rendering. Distribute station work over the existing time budget. These previews use prior discs as in Copse.md and the full frozen nursery and shrub proposals. Actual engine bounds and edits can reject more.

### Read-only bank consumer

**PASS offline on Core 3e0b5808.** c617f97c adds BankRead.h. Supply FreshBank.h from 78024027 and Arbor Wetland.h at 2043dde5. Keep Core's own Woodland and DryContact, including their trial guards. Reader::Capture(world,token,Course,Mouth) borrows the actual Coast::Rill in BuildCreek, using the original final index before any tidal tail. TraceCreekCourse alone lacks half-width. Use only the approved signed 25 cm channel. Store or expose each existing Key's Banks[Offset+Id] gravel and wetness at the point where CreekNodes is filled. Pair those with the same node's surface W and signed depth X in centimetres. Call FreshBank::Packed(W,X,gravel,wet,mouth). A complete survey outside the cut or in the tidal area returns Node{}. Missing coverage is nullopt. Never substitute zero dry depth for absent data.

After final clearance masks and the canopy are ready, use Step(world,canopy,token,4,read,clear) within the existing owner budget. Read uses signed node indices. Clear requires all occupied envelopes, including large and deferred groups, ford and travel windows, stones, floodplain and saved exclusions. Incomplete callbacks abort release. Count and Get require the same token after Ready. Reissue the token for any world, producer, terrain, edit, mask or lifetime change. Recheck each returned dry seat and corresponding freshwater witness through the owner. A veto after competition leaves a gap. No UE objects retained or spawned.

BankExample.cpp compiles with WITH_EDITOR=1 and UE_BUILD_DEVELOPMENT=1, MSVC precise and fast. In the detached fixture use Core's Source and Tests/Verdant/Terra at 3e0b5808, the headers above and Biosphere tests. Generate LivingReplay.inl with WalkReplay.py --passage in scratch. Extract WoodlandFloor with WildwoodReplay.py <scratch-tests> RoamE, unchanged in this slice. Run BankExample.py <scratch-terra-tests> to extract Terra's Mesh fixture and scope out only the unused legacy logging. The Corries trial stages actual CorriesJob geometry with Core's ten tiles and the independent empty-external test grant. Shape 962f9de9, 997 trees, 14,989 primary plants of which 11,665 Vale. This grant has no runtime authority.

Drumlins kept 35 and both Corries surfaces kept 28 with the receipts above. Mean rise over the signed centreline for rush, sedge and bluejoint was .253/.119/.425 m on Drumlins and .273/.228/.411 m on Corries. No eligible reedmace on these reaches. Tests compare budgets 1 and 4, stale trial identity, missing reads and masks, known complete blockage and signed depth extremes. Reader work 2.40–4.18 ms accumulated, peak .359 ms for four units and up to 113,168 bytes excluding the host's node index. These are CPU fixture measurements. UE submission and the final game view remain untested.

### Headwall on fresh Corries 232

**PASS offline.** Use the bank fixture with Core 23f24561, including its CorriesFloor.h. Add only Terrain.h, TerrainCoverage.h and Headwall.inl from Terra fdf075cd. Use the same Wetland and Biosphere pins as above. Run ValeTips.py in the scratch Biosphere tests directory for the default forms, Lowbush and WhortleFull. Define BIOSPHERE_HEADWALL with both editor flags. The trial stages the explicit 14 tiles from HeadwallSight, terrain producer 54530110 / height 996ef6ce, separate relief 54530113 / layout fcff4eba / shape b8b9f9b5. Require a new occupancy grant even if the base height digest matches a previous world.

Both precise and fast on 1,239 refined cells yielded 987 trees, 911 physical, 6bb0b0e4bac0387c. All 14,981 primary floor roots matched the final mesh within .05 mm. Of the 11,668 Vale, 1,531 berry and 477 moss poses, respectively 560, 69 and 62 had .30 × size seat boxes outside the unchanged set. The replay prioritizes BedAt faces and now checks the actual trial floor for modified dry ground. Across four tiers including maximum bends on eight bearings for flexible plants and normal and worn moss, all 14,355,162 sampled terminal points remained buried. Minimum depth 3.365 cm Vale, 4.459 cm WhortleFull and 4.373 cm FeatherMat. These are authored geometry checks. No native appearance claim.

The new grant retained the 28 bank proposals and a18b9dc98e27b408. Precise / fast four-unit work 3.126 / 3.343 ms, peaks .234 / .292 ms. Warm single-unit peaks .083 / .053 ms with identical rows. The initial idle-priority test before adding the full mesh cross-check took 21.239 ms with one 8.868 ms step, exceeding .85 ms. Timings are wall samples with unequal cache state, not an isolated speed comparison. Start at one unit between budget checks and profile the real owner before promotion. No old occupancy, live edits, package or new launch.

### Aretes 204 on fresh terrain

**PASS offline only.** Use the SaplingsA replay with Core 0585fa59 and overlay only Terra Crags.h, Couloirs.h, Tors.h, Aretes.h, Terrain.h, TerrainCoverage.h, Headwall.inl and CorriesFloor.h from 09ddb4ae. Use ValeTips.py three times with the scratch Biosphere test folder and, respectively, no form, WhortleFull and Lowbush. Define BIOSPHERE_ARETES alongside BIOSPHERE_MARGIN and the editor flags. Run in a separate directory. Aretes204.csv contains only the optional 441–444 and 431–434 rows. The occupancy and external survey in this replay are private fixtures.

The new world uses producer 54530116 / cdc194a5 and 64 selected tiles under 54530117 / 0b17c1a0 / f63f6d30. The pass reconstructed 1,901 supported boulders, 956 shingle and 1,437 trees including 1,358 bodies and 14 tree supports crossing changed terrain. Tree signature 9d1649c3ad0c67aa. All 16,290 primary sites matched final indexed terrain within .05 mm, including 1,718 refined pivots. These include 12,344 Vale, 1,735 bilberry, 610 moss and 631 spikes. Four-tier terminal checks for Vale, WhortleFull and unworn FeatherMat found no exposures in 14,980,504 samples. Minimum burial in cm was 3.324 / 4.399 / 4.593 respectively. No equivalent mesh contact claim for the other initial plants.

MSVC precise and fast matched regrowth 6340/7054 (2850cdf7e5ba5b75), Copse 306/326 (3dd3f13e9320d184), juveniles 194/199 (a2896f6c2b8b7856) and 30 bank plants (ee45e26cd112e554). Fresh bank ID/form results agree with Drumlins despite a distinct terrain stamp. No grants were transferred. The current terrain veto skips 85 additional regrowth and 2 juvenile candidates during screening. A diagnostic using the final triangle slot at all four corners of the support square expanded by .1 mm, plus the full radius grade guard, found 45 and 2 respectively on a single supporting face. They remain excluded. Crossing a face needs a full clipped support check. No activation, save change or UE comparison.

### Short conifers

b6ed868e consumes Arbor Juvenile.h 4b7f7285. Use only after frozen Regeneration and Thicket, before any subsequent layers. Keep those instances alive at stable addresses. Use Woodland::AdvanceGrowth Begin(canopy,world,token,prior,brush), Step with the same arguments and 16 parent budget, then Resolve with the original arguments for a borrowed const Bud span. Replace the token on any edit, permission, footprint or population change. New proposals cannot evict an earlier grant. IDs use the original parent cell and unthinned ordinal. Three attempts per parent, 6,144 maximum. Neighbouring trees supply shelter. Regional seed source, organic matter, light, drainage, disturbance, soil, moisture and exposure determine a mixture of fir and hemlock. Keep class 1, four separate 441–444 slots, tangent contact and no sink. Reapply the same large discs, stone, flood, route, SupportsRootCone, actual surface, edit and water exclusions before accepting. Never use the coarse DryContact path on refined, carved or edited support. No new trunk proxy.

| Offline terrain | Screened / proposed | 441/442/443/444 | Digest | 12 m seams | Nearest swept edge to +X |
|---|---:|---|---|---:|---:|
| Drumlins | 202/210 | 49/32/70/51 | 7a989b0d0f5e7db5 | 35 | 4.513 m |
| Corries | 156/158 | 39/28/54/35 | 954bf9e5207372a5 | 39 | 3.943 m |

AdvanceGrowth.cpp passed independent distance checks, preserved prior spans, stale tokens, shuffled parents, one vs 16 work units. Suppressed plants averaged .22–.25 sun vs .43–.45 upright. At one-metre intervals on x 0–56 y 0, peak within 12 m was 2/10 plants, 12,379/65,972 triangles if all near. Planning 1.50–2.87 ms accumulated, peak .087 ms per step, extra capacity 442,464/280,464 bytes. Does not include live admission or GPU work.

Arbor independently checked all 204 bank and 358 juvenile rows at f933d7d4. Across four tiers and both bases, 18,172 piece checks passed. Minimum burial, support and spacing margins were 29.288/2.111/52.082 mm for banks and 37.477/4.019/20.489 mm for juveniles. For a future native comparison try Pool yaw +84°, pitch −19° toward Bluejoint 879193227754 and x 43.44 m yaw −66°, pitch −17° toward BowHemlock 879210318500 on Drumlins. These are projected targets.

### Litter companions

**PASS offline.** 1f62dfe7 adds Woodland::ForestDetail and one read-only friendship on Thicket. Use the 6993e286 Seepage fixture below plus Arbor WoodlandDetail.h from 2043dde5. ForestDetail.cpp tests both controls and both fresh moisture variants. After frozen Regeneration and Thicket, call Begin(trees,world,token,prior,brush), then Step with the same arguments followed by budget 16, accepted and clear. Each query returns optional bool. Accepted checks the exact post-edit litter grant, independent of display. Clear must check all additional reservations including juveniles, large masks, structures, water, channel and current dry support. Unknown coverage rejects the optional batch. Resolve with the original arguments only while all inputs remain frozen. The test omits optional juveniles and uses the same approximate non-Vale masks as the soil replay. Use unaltered 4 m support only. Codes 435–438 use the existing rigid material, class 0, response 0, shared wetness, no collision or additional sink. Body positions are on the ground next to the source. No contact with a log or edible interaction is implied.

Each tree has at most two potential source slots fixed before thinning, with up to three companions per slot. Their IDs preserve the original tree cell and litter ordinal, plus a fixed companion ordinal. Reserving before removal prevents a harvested deposit or a vetoed fruiting body from releasing a competing neighbour. Earlier grants stay unchanged. Shuffled inputs and 1 vs 16 units yielded equal rows. Withheld ownership, cut deposits, individual vetoes, missing coverage, stale tokens, independent spacing and preserved prior rows were tested. Both MSVC modes produced these ID and code receipts.

| Island | 435 / 436 fungi | 437 / 438 lichens | Deposits | 12 m seams | Receipt |
|---|---|---|---:|---:|---|
| Drumlins | 102 / 234 | 6 / 4 | 180 | 12 | 5d724923ec196ffe |
| Corries | 85 / 127 | 4 / 2 | 108 | 5 | c0d64845a0738816 |
| Drumlins Seepage | 116 / 190 | 14 / 4 | 166 | 12 | 1d0f4565416246c1 |
| Corries Seepage | 81 / 112 | 6 / 2 | 103 | 3 | eb7b4f4fba86b102 |

Mean shade .698–.738 for fungi and .381–.500 for lichens. Nearest swept margin from the +X centreline 3.765 m. 1.47–3.32 ms per island with the two fixture predicates, observed peak .085 ms per step, up to 1,190,640 bytes. Source only. Native authoring, actual occupied masks and display remain separate.

### Moisture revision on fresh islands

**PASS offline on Core 6993e286 and Terra 61f9f83c.** Compile SeepageFloor.cpp using the same settings below, Core Source from 6993e286 and only Seepage.h from the Terra commit. Generate WildwoodReplay.py <scratch-tests> RoamE. This uses the exact .62 × size + .36 m flowering spike reservation and the established approximate stock masks for other non-Vale groups. Results for the new 54530112 producer matched under MSVC precise and fast. Still validate Terra's FieldStamp before making *any* rows and rebuild the whole population under a new permission. A pre-existing frozen canopy, Regeneration and Thicket all rejected the other producer. The membership of a newly supplied set of trunks is up to the owner. Never relabel an old set.

| Fresh island | Height / field | Trees / bodies | Floor / Vale | Berry / moss | Screened regrowth / shrubs | Sorted floor / RGBA8 receipts |
|---|---|---:|---:|---:|---:|---|
| Drumlins 204 | 845b1ddb / 1f1d6eba | 1604 / 1539 | 17094 / 13085 | 1905 / 427 | 7382 / 343 | bef84017e2c44ab4 / 88e2da2c9f31f48f |
| Corries 232 | 996ef6ce / aa577d69 | 1011 / 933 | 15008 / 11769 | 1603 / 368 | 4802 / 219 | a2a3d4f13feaa3ee / 0d304e56a5654f7d |

Moisture changed on 15,991 / 13,926 nodes, none within the protected 20 m of creek or shore. Relative to the corresponding controls, 32 / 23 physical tree slots disappeared, 30 / 24 appeared and 25 / 15 changed form. Floor ordinals lost 92 / 57, gained 64 / 77 and changed kind at 243 / 522 common sites. Across 513² texels, needles, leaves, moss and disturbance changed on 1191/1477/39917/1581 and 597/1151/35184/1216 respectively. The test hashes sorted cell, original ordinal and kind, then the row-major RGBA8 grid separately. It does not guarantee bitwise transforms.

New plans including prior insertions took 16.80–21.32 ms on 204 and 9.07–12.11 ms on 232. Peak observed Step(16) .454 ms, capacities 5,101,504 / 3,556,996 bytes. These are CPU samples, excluding terrain, canopy, fit screening, grid upload and rendering. The fixture screens 7392 regrowth and 341 shrubs on the 204 control versus 7121 and 328 in Roam E. Expect live masks and contact vetoes to differ. No claim of corrected visual banding or native support.

### Reproduction and limits

Use the private fixture assembly in Wildwood.md and Copse.md. Add Terra Corries.h c8a56ee4 after 0fa00e9d, the indicated Arbor headers, current Biosphere files and test includes. Use WildwoodReplay.py <scratch-tests> Roam to extract db5178aa and ValeTips.py <scratch-tests> Lowbush. Compile each named study separately with MSVC x64 /W4 /WX /std:c++20 /Ox /MD and a 16 MiB stack, assertions enabled. EdgeRead.py consumes the folder with Walk118.csv and the three EdgeSurvey CSVs. MSVC /fp:precise and /fp:fast matched the new bank and conifer IDs, species, XY, yaw and size. Conifer heights differed up to 2.27e−14 m. Prior poses have small floating-point differences, not a bitwise transform guarantee.

Corries is a new occupancy replay. 1008 trees, 932 physical, identity b87cdc07da1d1bcb, 1537 boulders, 1453 shingle and 14988 prior roots including 11659 Vale. Origin, starts, forward, turn and resume XY gaps with .44 m sweep are 7.415, 3.896, 3.371, 4.972 and 4.873 m. The full parallel strip at y 3.5 has a −.127 m gap near (26.029,3.960). Turn at x 47.718 as tested. Outside the editor checks above, live traversal, further native groups, cross-client equivalence, save mutation, mixture with future refined terrain, packaging and owner acceptance remain unverified. Core owns activation, integration, actual terrain, water, runtime, authority and the next lease.

### AreteA grass at the foot of the slope

Core 489fcdd8, Development editor 118-WildwoodWalkAreteA, 1280×720. In the A/C evidence paths above use suffix AreteA. Follow W along +X, switch to first person with V and look just below the boulder on the right. Compare ScreenShot00009/10/11 at frames 1033/1054/1075. The pawn is at X=35.951/39.714/43.476 m, Y=0. The lower sloping gaps stay fixed on approach. The two thin stems in the nearer one are consistent with Vale 515 BronzeDrop at (49.077,1.831) and (48.860,2.698). The match is spatial. An engine object-ID mask was unavailable.

**PASS for offline diagnosis.** The parallel appearance has contributions from the low-frequency woodland field and the 2.4 m tuft field. Even without tree shade, potential woods suppress cover. In signed metre cells X [47,52) Y [1,5), all 20 roots pass soil and slope, with grade at most .195, bedrock at most .404 and no actual canopy shade. Mean tuft weight is .037 and mean potential woods .716. Only three rolls survive the 1.26 upper bound. Swale leaves zero before any rock fit or seat. The route gap, legitimate cliff cutoff and sparser ground under tree shade need different treatment. Main-root counts on 3/−1, 4/−1 and 5/−1 exactly match native sampled/kept 103/89, 121/103 and 102/58. On 4/0 they are 86/63 against 89/64 including fringe and fitting. Both native visits agree.

**Optional correction.** Sward.h gives thin grass a second direction through the original tuft field on moist, lit ground. It adds at most one noise sample per primary candidate. It adds at most .1 of the same rooting term before cover and density scaling. All centres and random draws stay fixed and the calculation has no camera input. The first trial put a new centre within the swept radius of a BronzeDrop. Fade the increase out below .90 stature, reaching zero at .60 to respect worn or suppressed patches. Preserve every existing grass acceptance and all physical grants.

Core-only change to PlaceMeadow if admitted, behind an opt-in display flag fixed for the meadow residency. Include Verdant/Biosphere/Sward.h, make Chance mutable and put this inside the existing Parents branch in place of the 1.26 guard and sample. Keep the prior MaxGrass guard, final Roll test, ordinary height and every stone, bank and root check. Leave missing samples on their old fallback.

```cpp
const double Extra = Enabled && !Part
    ? Verdant::Biosphere::Sward::Gap(Field,X,Y,Z*.01,Grade,SoilSample->Moisture,
                                   Bend,GrassCover,Chance,Roll) : 0.;
if (Roll>=1.26*(Chance+Extra)) continue;
if (const auto Sample=Parents->At(*Woodland,X,Y))
{
    ++GroundReads;
    const auto Site=Verdant::Wildwood::Swale(Field,X,Y,*Sample);
    Chance+=Verdant::Biosphere::Sward::Lit(Extra,Sample->Shade,Site.Stature);
    GrassChance=Site.Density;
    Growth=Site.Stature;
}
```

**PASS for primary acceptance before fitting.** Reverse enumeration, tiles across both axes and MSVC /fp:precise and /fp:fast agree on both occupancy masks. The near gap goes from 0 to 3 of 20, the nearest new centre 1.297 m beyond the two BronzeDrop discs. The next band at [56,60) × [1,10) goes from 10 to 11 of 36. The upper slope at [42,60) × [12,16) stays 0 of 72. On six approach tiles [36,72) × [−12,12), 457 → 467. The earlier terrain survey, seats and four signed populations still pass MarginReplay.

| Test region [−48,144) × [−48,48) | Accepted | Canopy reads | Most additional centres / reads per 12 m tile | Primary masks |
|---|---|---|---|---|
| Aretes 204 with relief | 6,018 → 6,209 | 7,727 → 8,110 | 11 / 14 | 27b3d786b71624a4 → 7863a319538d7d89 |
| Corries 232 original | 4,429 → 4,646 | 5,946 → 6,595 | 10 / 18 | d618ce6fd95ee127 → 4690ed12243a3a9c |

Use Sward.cpp and Sward.h with the SaplingsA test setup above. Use Core 489fcdd8 directly for Source and Terra tests, plus BIOSPHERE_ARETES. No tip exports needed. For the separate fast diagnostic only add BIOSPHERE_FAST_STUDY. Existing raw canopy transform snapshots differ between precise and fast at the same tree IDs and form receipt. For 204 the editor matches precise 4582a3e09e605875, fast is afdb25cc8aec62d1. For 232 they are 620447cf45bbd9c4 and 4f98c093d6fc181a. Keep snapshot checks exact per build. No portable transform or save compatibility claim follows from the grass masks.

One interleaved warm CPU sample per tile on 128 tiles per world, Ryzen AI 7 350, MSVC /Ox /fp:precise, idle process priority under concurrent work. Median µs per tile 108.5 → 113.8 and 93.7 → 98.8, respectively. P95 199.4 → 196.6 and 645.6 → 285.5 was particularly noisy. Treat only as an offline cost indication. **NOT RUN** for corrected UE imagery, final fringe, fit, seating, upload, rendering, game timing or network tests. Compare the same three walking shots and native tile receipts before enabling. Watch for added grass hiding the sedges, especially in wind.

### Wildwood Ridge 4 m only

**PASS offline and RockA editor correspondence, Windows prediction only.** Core 490d17ed, RockA direct walk, 204 / 54530116 / cdc194a5. No trial floor. Use the SaplingsA scratch setup with 490d17ed, BIOSPHERE_RIDGE in place of BIOSPHERE_ARETES, BIOSPHERE_MARGIN, UE_BUILD_DEVELOPMENT=1. Run MarginReplay in RidgeReplay_precise with /fp:precise WITH_EDITOR=1, and in RidgeReplay_fast with /fp:fast WITH_EDITOR=0. Run RidgeReceipt.py with their parent directory followed by the original 118-WildwoodWalkRockA.log. It compares direct walk rows and exercises mutations separately from any menu, travel or package admission.

Both passes reproduce 1,446 trees, 1,366 proxies, 1,406 outer, 13 groups, IDs 128116e085d8e493 and spruce 222/223/226. Editor and precise canopy and litter snapshot b9fac58170fe6347. Fast predicts bd64c81665605191. Of the matched transforms, 962 differ numerically, max XY 1.14e−13 m, Z 2.85e−14 m, scale 3.34e−16 and identical yaw. Preserve the exact build-specific checks. Regrowth 7,106 proposed / 6,464 accepted 61e30bfaf0a332ea. Copse 332 / 312 2f034c04d7e7e877. Floor 16,268 including 12,320 Vale, 15,505 outside, 627 lupines, 610 FeatherMat with one worn cushion and 1,739 WhortleFull including prefix 100. The direct editor walk has 250,566 flower faces, 101 patches and scarps 551/483/68. The optional bank and juvenile exercises in MarginReplay are independent of ordinary admission.

Journey rejects stale recipe, swapped producer, digest, seed and shape in the tested combinations. Seed-only 204 still resolves to Drumlins. RockA lacks a menu arrival. Core's existing private ridge check explicitly disallows Windows and requires an actual successful arrival. A parser-only simulated arrival revealed that the 490d17ed private walk check alone admits a changed shrub hash, unmarked mesh substitution, altered prefix, moss count or litter snapshot. These fail RidgeReceipt. Core owns ordinary admission and must validate actual arrival, return and first Windows smoke.

### AreteB/C, BronzeDrop at the grass edge

**PASS for the actual gap comparison and isolated 515 test.** Core 490d17ed, 118-WildwoodWalkAreteB/C, same W and V walk, 9–11. Sward fills some of the shoulder on 9 and 10. On 11 only 4 pixels change by over 24 in any RGB channel in [770,1020) × [575,695), against 6,960 in [1020,1280) × [550,720). Tile 4/0 returns with 69 versus 64. Avoid further blanket grass additions.

Optional SM_ValeTiller_BronzeDrop at 515 only. Three unequal fans of younger outward leaves from the existing sedge axils. Upper spikes, all buried hinges, support and motion bounds remain unchanged. L0–3 triangles 3,128 / 802 / 263 / 229. At 93 plants the uniform tier deltas are +22,320 / +4,464 / 0 / 0. Render base min XY changes from −14/−18 to −19/−22 cm within the same 47 cm tilted envelope. The closer swept disc stays .272 m beyond the 1.06 m tread. Use ValeTiller.py --test and TillerStudy.py. For the shot 11 crop, projected blade area of both plants combined after self and ground masking goes from 381.7 to 645.7, 375.5 to 614.2, 352.5 to 555.8 and 345.3 to 533.1 px². Seed head coverage stays equal. The two poses in the test are measurements of InitialFloor::Captured after AreteFixture::Stage, independent of placement. This is a modest local gain using the same roots. Approximate eye, 90° horizontal, static rest without scene obstruction, shading, wind, antialiasing or native LOD selection.

**NOT RUN native.** ValeTillerAuthor.py with -ValeTiller in a separately granted window. Core may choose the one alternative for accepted 515 only after checking all four tiers. Keep the actual Vale form profile, material, class 2, wind, occupancy, HISM and original mesh fallback. Recheck those three views for repeated shapes and the right seed head against grass.

### DuneBent grass display trial

Core 490d17ed, seed 204 Drumlins. Actual 118-WildwoodWalkDuffC 16 NeedleFloor (pitch −53.791°, yaw 45.507°) has abrupt blade elbows and pale straw in direct sun. SaplingsB 18 Hemlock (−35.785°, 18°) exposes the hard bases and wide top segments against soil. The original mesh does have point vertices. Its last wide row and short flat terminal segments can read like cut ends.

The optional SM_DuneBent builds new quadratic arcs between the original Marram edge and tip. Curved shoots get one extra row, upright ones keep the cheaper topology. Subtle twisting, a weathered sheath, variable green hearts and dry blades replace the uniform brightening toward the apex. The existing shader still controls age, transmission and weather. No new plant grants.

**PASS offline** with python -B Tests/Verdant/Biosphere/BentStudy.py and an optional Content directory to check both source package hashes. The bundled Python 3.13 interpreter independently reproduced DuneBent.json without loading UE. All three float32 boxes match, as do 798 root vertices at −6 cm, 399 terminal positions and flex values across 19 crowns, 228/114/57 blades. A shifted edge and altered inner flex were rejected. P95 of the largest turn on each L0 blade falls from 27.74° to 13.69° at rest, 44.56° to 29.97° under wind and 73.10° to 58.23° with contacts. The 64 poses per tier use prescribed wind loads, two contact fields, slopes and rim strips with the existing weight law and 43 cm or smaller rim cap. They do not reconstruct exact gusts. The last L0 row narrows from .784 to .527 cm mean. Linear tip pigment Y95 falls from .3024 to .1214. Check for excessive darkening in shade. Summed projected area in the two sight directions at twelve patch yaws stays within 94.2–96.1%, 95.0–97.7% and 100% of stock. These exclude occlusion and shading.

**Integration** requires a separate private author turn for Tools/Verdant/Biosphere/DuneBentAuthor.py with -DuneBent, -unattended and -RenderOffscreen, existing Tools/Fir.py, GroveArt.py, Marram.py and Biosphere dependencies, pinned SM_Marram and M_StoneGrass. Refuse overwrites. Core may supply a resident /Game/UnwrittenLands/Verdant/Biosphere/SM_DuneBent.SM_DuneBent only to Batch->SetStaticMesh in AIsland::AddMeadowTile for that exact stock pair. Keep AIsland::Grass on SM_Marram for slope fit, seating, recovery, survey, scale .70 and identity. Preserve MeadowWind, GrassOverride, wind and contact inputs, seeds, 20 cm XY pad, 1.55 component bounds, no shadows or bodies, culling and screens 1/.18/.075. On missing or unverified display retain stock. No duplicate batch or synchronous tile load.

**FAIL** first isolated author turn DuneBentd3c8, window-biosphere-1797676774559617400, released uncontended before creation. No asset saved. The stock check compared rendered triangles with source counts. The pinned SM_Marram package contains source counts 1,140/342/57 but has BaseLODModel 0/0/0 and PercentTriangles 1/.50/.25. The corrected check reads the three source meshes explicitly, logs actual rendered counts and compares the distant budgets against those counts. Offline regression controls passed. No change to DuneBent geometry.

**NOT RUN** corrected author, runtime, package and GPU timing. The nearest tier adds 188 triangles and 188 input vertices per patch (1,140 → 1,328 triangles). Middle and far keep the authored 342/57. The logs recorded 1,923 and 1,418 resident patches near the respective holds, with no visible tier counts. Compare the same two views, both shade and sun, and watch for visible switches or wind creases in motion before promotion.

### DuneBent native result

**PASS isolated UE 5.9 authoring** at c76c4636 in DuneBentc76c.log, window-biosphere-1797677172985990900.json. Editor and lease exited 0, uncontended. This supersedes the corrected author status above. Native asset only at 3366ca10c6f342d10f1b66aa93798893b00fac26. SM_DuneBent.uasset, 125,648 bytes, LFS a5fe544c5dd627c572a97787a8706f6873c9244c850e5318506200919c150ba5.

Marram source models read back 1,140 / 342 / 57 triangles. UE rendered 1,140 / 570 / 285. DuneBent rendered 1,328 / 342 / 57 triangles and 1,784 / 570 / 171 vertices. The asset retains the authored levels individually, one section and one UV per level, M_StoneGrass only, no simple or convex collision. Screen thresholds 1 / .18 / .075 and original bounds passed native checks. No caller edits. **NOT RUN** integrated traversal, package, GPU timing and matched visuals. Compare RidgeWalkGroundA 7 and CorrieWalkGroundA 10 against the same views with the optional mesh. Watch near grass in both direct sun and shadow, and the change to fewer, wider blades at the first distance switch.

### A22 juvenile-only, Windows 126 admission inputs

**PASS portable** Core a3bfaf10, original 4 m surfaces only. YoungReceipt.cpp replays prior floor, regrowth and shrubs without a margin pass. YoungReceipt.py confirmed portable receipts against the existing 118 Ridge, Wildwood and Corrie WalkGroundA editor runs (both visits) and the three 125 Windows Smoke logs for the prior decks. Also matched the juvenile sections of 118 WildwoodWalkSaplingsB and WildwoodWalkMarginsB, including first IDs and four group counts. **NOT RUN** Windows 126 or an integrated 4 m Ridge A22 reveal. The portable test models ground, floodplain, channel and dry support with captured inputs. Live GUID, owner and water confirmation remain Core requirements.

Codes 441–444 in order are CandleFir, ShadeFir, BowHemlock and LayerHemlock. Each table entry gives proposals / accepted. The two hashes apply to the entire layer in original order, feeding ID then code exactly as StoreExtra. YoungReceipt.py prints the corresponding per-form hashes.

| 4 m deck | 441 | 442 | 443 | 444 | All | Proposed IDs | Accepted IDs |
|---|---|---|---|---|---|---|---|
| Ridge cdc194a5 | 52/52 | 25/25 | 71/69 | 53/52 | 201/198 | c27c7bb0282a0aa0 | 3d21fe42f05b2e8b |
| Wildwood 845b1ddb | 53/53 | 32/32 | 70/66 | 53/50 | 208/201 | 7217f76fb29ae9bd | f2d44a499bf48a63 |
| Corrie 996ef6ce | 37/36 | 24/24 | 52/51 | 33/33 | 146/144 | c24bf7941d2affa1 | 9df4eb3d10e1d4d7 |

All 555 proposal rows, masks, parent IDs, positions XY, scale, yaw and radius matched byte-for-byte. All 12 vetoes were stones. No empty forms across an island. Within 12 m of the first 48 m along +X there are 4, 4 and 13 accepted centres. In the original six-patch opening the counts by form are 0/0/7/0, 0/0/5/2 and 4/4/15/7. Preserve empty local groups. At a3bfaf10 Underwood still gates growth and requests to editor review. Bind all four SM_Underspray assets consistently through request, residency, triangle validation and reveal. Arbor is already included by DefaultGame.ini. Preserve the previous grants on missing assets or rejection. Do not activate the separate margin reader.

Use the SaplingsA setup with Source/UnwrittenLands at a3bfaf10 and WildwoodReplay.py Young in place of Saplings. Scope WITH_EDITOR=0 to LivingReplay.inl alone around the five legacy method declarations, restoring it at end of file. Compile YoungReceipt.cpp with BIOSPHERE_RIDGE and BIOSPHERE_MARGIN using both RidgeReplay configurations. Execute in separate fast and precise directories, capturing stdout as log.txt alongside Young.csv in each. The executable also compares 16-parent and single-parent steps and tests stale tokens. Run YoungReceipt.py with the parent of both output directories and the Evidence directory.

### Light and DuneBent comparison, SunBent alternative

**FAIL for DuneBent release appearance.** The StrideWildwoodGrassA and StrideWildwoodBentA proofs under the b677e8b6 editor gate agree on all 89 tile coordinates, 6,323 patch transforms by installed CRC, stock input, wind binding and .70 scale. These are separate from the four LightNoon, BentNoon, LightCloud and BentCloud image runs under 118-WildwoodWalk. The image runs share the frame 14 pawn location (43.47604,0,8.66845) m and frame 19 Grove eye (−269.132,−180.4811,35.30) m, pitch −53.791°, yaw 23.025°. At 14 the hilly grass becomes a dark band, and at 19 pale blades among the green above the shrub lose definition.

| Actual capture | Left Y709 below 45 | Right Y709 below 45 | Above shrub Y709 p05 |
|---|---:|---:|---:|
| Original noon | 0.58% | 0.82% | 81.87 |
| DuneBent noon | 13.55% | 8.87% | 68.92 |
| Original cloud | 0.10% | 0.09% | 122.52 |
| DuneBent cloud | 3.39% | 5.49% | 106.11 |

The first two columns use frame 14 windows [100,440) × [515,561) and [1180,1270) × [448,498). The third uses frame 19 [327,600) × [10,315). The grass-free comparison at [816,1080) × [210,440) moved by less than one code value in p05. Regions include soil. SunStudy.py with the parent of Evidence and Tests checks the logs and computes these statistics.

**PASS offline for SM_SunBent.** Two mesh inputs changed the brightness. At L0 the area-weighted mean linear pigment Y fell from .1196 to .0815 and mean normal Z from .509 to .388. For a diagnostic overhead cosine, mean Y times normal Z fell from .0616 to .0335. On the identical DuneBent geometry correcting RGB alone gives .0525 and normals alone .0427. SunBent uses both. It recovers blade-by-blade brightness and the original green and fawn distribution, limits tip pigment to 82–90% of original and rolls the folded normals toward the sky. Across tiers the overhead result is .0645–.0675. Projected p05 at a representative −12° and the Grove pitch is .0363–.0392, against .0333–.0337 for original L0 and .0083–.0100 for DuneBent. This is a linear mesh diagnostic. Captured pixel outcomes and the relative contributions of shading, masking and native LOD changes remain unverified.

DuneBent points, indices, UVs and flex were preserved exactly across all tiers. All 192 wind and contact probes match. Same one section, 1,328/342/57 triangles, screens, bounds, output material and root query. Keep original Marram as the fallback. **NOT RUN** native author or game. A separate granted window can use DuneBentAuthor.py with -SunBent instead of -DuneBent, plus SunBent.py and SunBent.json. Core can select /Game/UnwrittenLands/Verdant/Biosphere/SM_SunBent.SM_SunBent under the same display-only guard for a matched study. Check 14 and 19 under both skies, including contrast at the distance switch and pale tips in direct light.

### WoodlandSample eligibility on 06d9547c

**PASS offline** on the three ordinary 4 m surfaces. MSVC precise and fast produced the same forest IDs, eligible totals and first choices below. Each entry gives eligible count / selected BookRoute index. TurnBank ranks by the largest unsigned key, the other three use the first passing grid entry.

| World | Stand | Slope | Margin | TurnBank |
|---|---:|---:|---:|---:|
| Ridge cdc194a5 | 1215 / 64 | 4398 / 14 | 309 / 319 | 11 / 122 |
| Wildwood 845b1ddb | 1238 / 3 | 5279 / 4 | 251 / 199 | 11 / 84 |
| Corrie 996ef6ce | 525 / 113 | 4005 / 0 | 487 / 335 | 7 / 95 |

Corrie's stand grid has 1,281 potential sites. After the eye and 1 m tree exclusions, a further 581 have fewer than four parents within 12 m. The passing sites still span 48 distinct 48 m patches. Margin spans 65, 49 and 71 patches respectively. The TurnBank alternatives occupy only four, four and three contiguous runs of course indices. Six of Corrie's thirteen bends finish below the 1.55 m cutoff even with the 3 cm rise. The same inland picks passed with wetness 0 and 1. Tidal motion and live Confluence remain outside this test.

SampleSites.cpp reconstructs accepted canopies, signed sections, the diagonal ground triangles including 25 cm bed, eye exclusions and 7 cm sphere sweeps against terrain, offset trunk capsules and supported boulder hulls. Shingle counts only for the eye disk check. Margin uses a single eye floor probe without a sightline sweep, as in BookRoute. Wildwood's first Stand has 29 parents within 12 m, eye (−156.622,−8.558,45.348) and grid 32601. A padded oriented box alone falsely vetoes that sightline and moves the choice to index 103 with four parents. SiteHull.py derives the one unsimplified L0 convex hull specified in RockFit.py and checks the closed surface. **NOT RUN** Chaos contacts, other live blockers, actual image visibility or player acceptance. Core can compare REGION_SAMPLE records in its existing guarded WoodlandSample editor route. No route, population or author inputs changed.

Reproduce the portable test with Source/UnwrittenLands from 06d9547c, this branch's test headers and the same wrapped LivingReplay.inl as YoungReceipt above. Only ground, channel, rock and tree data are consumed. With NumPy and the matching Tools/GroveArt.py, redirect python -B SiteHull.py stdout as ASCII to SiteHull.inl beside SampleSites.cpp in scratch. Build SampleSites.cpp with the YoungReceipt flags and assertions enabled. The fast configuration tests portable math only. ReviewLayer is editor-only.

### DryShade and SurveyA, 0080b3d3

**PASS portable** from aee4f5b4 and dc030401. **NOT RUN** DryShade in engine. SurveyA logged the twelve predicted choices above according to Core. Wildwood Stand frames 21 and 22 show a prominent stone, a few short fans and broad exposed ground between spruces. The recorded eye at (−156.6215,−8.5578,45.3485) m looks towards (−156,−4,44.47), FOV 83°. Starting cull distances are 14.5 m for debris and 26 m for flexible additions. In the 3–10 m horizontal viewing sector, nine main attempts lose four at the stone/flood test and one to timber. Three ferns and moss remain. The recorded 7,121 regrowth, 328 Copse and 201 juvenile receipts reproduce. These layers contribute seven pieces of debris, one spruce seedling, two CopperCurl, nine LowTuft, one Bluehill and no juvenile here. Of 26 small plant attempts, seven fail the stochastic suitability threshold, two the species choice and six the reservation or final fit. Ten shrub attempts lose two at the site, five to chance and two to space. The streamed grass is separate. Near tiles (−14,−1) and (−13,−1) report 17/33 and 13/30 kept/sampled. That log covers whole tiles.

Across 265 half-metre probes in this sector, mean moisture .210, soil .747, shade .659, needle deposition .586 and grade .106. With a .25 m reservation, rock masks reject 27, tree roots another 98 and other prior holds 67. The remaining 73 support a small fern before juvenile occupancy. These are diagnostic points, never planting coordinates.

DryShade reads the signed spruce canopy, requiring sheltered soil, accumulated duff and needles. Drifts break along contours. At most two seedlings can rise over each low drift. Each parent has 40 fixed ordinals, at most eight surviving proposals, with the 0xb7 ID domain and 16,384 maximum rows. Coordinates, ordinal and parent are independent of the camera. Retain all earlier drafts, even their post-fit exclusions. Across the three cameras the dry Wildwood sector gains nine projected roots with seven unobstructed probes at height 12 cm. Five are CopperCurl, one LowTuft and one spruce seedling. Two are obstructed by trunks. The wetter Corrie and Ridge sectors get zero. This checks static geometry only, excluding grass, crown occlusion, motion, individual frond shape, shading and final LOD.

| Ordinary 4 m | Proposed / fitted | ID and code | 414 / 503 / 504 / 518 | 12 m tiles / crossing roots | Plan ms precise / fast |
|---|---:|---|---:|---:|---:|
| Wildwood | 1478 / 1453 | e4e574ee6f7d4059 | 445 / 896 / 15 / 97 | 225 / 164 | 8.508 / 6.446 |
| Corrie | 608 / 597 | f51e83a9ee56e2fc | 184 / 353 / 5 / 55 | 139 / 54 | 3.666 / 3.226 |
| Ridge | 1156 / 1146 | db42e83bf294250c | 377 / 691 / 9 / 69 | 183 / 126 | 5.105 / 5.945 |

One local sample per configuration, excluding owner fit, submission and rendering. Largest single-parent step .071 ms, largest plan 1,190,640 bytes. Forced all-visible Wildwood tier triangle sums 6,101,805 / 1,988,680 / 877,981 / 438,030. Compare the real cost before admission. Exact IDs, XY, size, yaw and rejections across modes. Maximum fitted Z difference below 3e−14 m. Reversed input order and 1 versus 17 parent steps reproduce identical proposals within each mode. Independent checks cover collisions with earlier plans and adjacent tiles, route clearance, canceled and stale grants.

Core should take AdvanceGrowth.h and DryShade.h only. Use Woodland::DryShade Begin, Step and Resolve with Trees, Terrain, Token, Work, *Thicket and *Growth in that order. Step takes one extra budget parameter. Use one parent at a time under the existing deadline. Require the same successful juvenile plan before Growth.Reset. Apply all live Underwood::Fit vetoes. Separate the four optional groups within the existing owner, reuse assets and MIDs and preserve original counters, reveal and rollback. Appending to published ground arrays would invalidate instance counts. Do not combine with independent wetland or edited/detail trials without a complete new occupancy review.

For reproduction use the SampleSites setup above against 0080b3d3 plus the YoungReceipt floor files in a disposable scratch export with core.tar. Overlay DryShade.h, copy DryStudy.cpp, run python -B DryInputs.py with the scratch root to instrument the local copies. It takes AdvanceGrowth.h from this branch, the other placement code from 0080b3d3 and the portable test helpers from SampleSites and YoungReceipt. Compile DryStudy.cpp with the same two configurations. The three CSV files list every proposed pose and owner fit outcome. Clearance −1 means outside the sector, 0 clear, 1 outside the frame, 2 terrain, 3 trunk and 4 rock.

### SunBent1200 asset

**PASS native authoring** under window-biosphere-1797681215414749000.json with 19 verified inputs at 12009798, checkout 02a35740. Native-only pin 0a2fe124, SM_SunBent 125,678 bytes. Triangles 1,328 / 342 / 57, vertices 1,784 / 570 / 171, one section and UV. Core subsequently tested b037d544. Keep the published fallback pending visual review of blade mass.

### TillerBent, 4a0e64c5 and 9ccf8f26

**PASS matched SunBent controls** on 118-WildwoodWalk LightNoon, SunNoon, LightCloud and SunCloud. The 12 actual frames cover holds 7, 14 and 19. SunBent restores blade lightness but the slope looks thin and the foreground fans repeat. In 14 left, share below Y709 45 goes from .58 to .40% at noon and .10 to .09% under cloud, Light to Sun. At 19 above the shrub, fifth percentile goes from 81.87 to 87.28 and 122.52 to 124.01. At 7 on the slope it goes from 61.13 to 65.35 and 65.56 to 68.19.

**PASS offline only** for the new optional TillerBent. Run python -B Tests/Verdant/Biosphere/TillerBentStudy.py with the capture root as sole argument to include those controls. Standalone Unreal Python also verified the generated buffers. TillerBent adds 95 / 57 / 38 short shoots to 19 crowns, with 72% of the parent heel width and a second arc through the main blades. All tier bounds, 798 original root vertices and 399 main tips retained. Original tip motion matches in 192 probes. The near 95th percentile of each main blade's sharpest turn goes from 27.74 to 20.55 degrees at rest, 44.56 to 36.17 in wind and 73.10 to 63.85 under forced contact, Marram to TillerBent. Check hard bends underfoot in game.

Projecting above-ground triangles at 12 bearings, two scales and two pitches gives far coverage 94.8–95.9% of near versus about 39–49% on SunBent. Mid and far lower 12 cm retain 99.3–102.2% of near. At −12 degrees with 224 samples across 240 cm, averages in occupied pixels are 2,128 on native Marram geometry at near, 1,953 / 1,596 / 957 on SunBent and 2,240 / 2,192 / 2,129 on TillerBent. Lower near cover increases 19% over SunBent. These masks omit lighting, scene occlusion and camera processing.

**NOT RUN** native TillerBent, in-game appearance and frame cost. Triangles 1,641 / 513 / 285 against rendered Marram 1,140 / 570 / 285 and SunBent 1,328 / 342 / 57. Budget for 44% more near triangles than Marram and wider distant blades. Keep published grass. A separate author window would use DuneBentAuthor.py -TillerBent with TillerBent.py and its JSON. Core would select SM_TillerBent only in a dedicated meadow study, retaining the stock material, 20 cm XY pad, scale, tier distances, root transforms, wind, contact and culling. Compare the walk in both directions, especially 7 and 14 under both skies, and inspect fan repetition at 19 before activation.

### ShadeA and mixed understory on 22c8600d

**PASS editor control.** Core's 118 Wildwood, Corrie and Ridge WalkShadeA logs reproduce the three earlier DryShade receipts in 16, 9 and 13 ticks. The owner reports combined regrowth work 51.580 / 36.882 / 43.225 ms. These totals span multiple frames. The paired WalkSurveyA and WalkShadeA stand views have the same logged eyes, 83° FOV and 1280 × 720 output. At y 255 through 499, a channel changes by more than 24 in both frames 21 and 22 at 10,814 / 0 / 2,351 of 313,600 pixels. This includes light and motion. In Wildwood the added ferns left of the boulder remain small and scattered. ShadeA 39–40 shows thin spruce needles against duff. The broad blades in 41–42 hide much of the fern. Corrie gives the fern more open ground and Ridge makes the sparse spruce conspicuous even without grass. SurveyA lacks matched stops for these two close views.

**PASS portable, NOT RUN in engine** for Brakes 660c757d, tests 36fc0c72. A broken crown or an earlier dry drift can shelter a new group. Woody recruitment has priority across the stand. A second pass grows compact colonies in remaining space. Cool needle beds admit firs, brighter well-drained edges admit Bluehill and wetter sheltered pockets admit ForkedFan. Each group needs two new members at an existing bed or three in an unoccupied pocket. Earlier reservations, including vetoes, remain fixed. The original 308 × 308 parent cell and ten bits for the original drift and trial ordinal form a separate 0xb8–0xbf range. IDs carry the seed, never the species, size, view or accepted index. Keep the world and recipe scope. At most six plants per group, twelve per parent and 24,576 per island.

| 4 m world | Proposed / fitted | Ordered ID and code | 441 / 521 / 503 / 504 | Groups / tiles / crossing roots | Plan ms precise / fast |
|---|---:|---|---:|---:|---:|
| Wildwood | 3285 / 3285 | 68073a2815ca17fe | 291 / 252 / 2143 / 599 | 986 / 401 / 400 | 17.698 / 14.188 |
| Corrie | 1896 / 1894 | 29bf351850a91e7f | 179 / 138 / 1043 / 534 | 526 / 302 / 215 | 8.539 / 7.422 |
| Ridge | 2781 / 2781 | 90922c19e8026011 | 249 / 201 / 1810 / 521 | 830 / 360 / 321 | 12.139 / 11.704 |

The two Corrie vetoes are steep support cells. Maximum observed single-parent work .0651 ms and 1,772,768 bytes for the plan. One local sample per mode. These measurements exclude the final live fit, uploads, readiness and drawing. Wildwood forcing every added plant to the same tier would total 18,588,969 / 5,783,120 / 2,728,280 / 1,287,301 triangles. Preserve short-range culling. Check the actual incremental frame cost.

BrakesStudy confirms original dry IDs, unchanged prior reservations, reverse traversal of the incoming inventory, 1 versus 17 parent budgets, canceled plans, wrong sources, route and seam clearance, and independent contact checks. Fast and precise match every ID, code, size, yaw, XY and fit decision. Peak Z difference below 5e−14 m. Some float soil values differ by up to 5.3e−8. The earlier three DryStudy CSVs still reproduce byte for byte.

The Wildwood stand sector from 3–10 m gains eight roots. Static rays to 60% of each model's scaled height leave five ferns and a .79 m CandleFir clear. Two roots lie behind trunks. Both control sectors stay open. Projecting those six actual model recipes at the logged eye gives 3,196 / 2,916 / 3,051 / 2,852 summed pixel areas by tier. Within 3 m of the close cameras at 39 / 41, near-tier sums are Wildwood 28,187 / 25,767, Corrie 29,043 / 10,700 and Ridge 4,264 / 0. These are individual two-sided projections with self-overlap removed. Between-plant overlap, grass, ground, branch occlusion, wind, light, camera processing and actual LOD decisions can reduce or change visibility. Ridge 41 is a useful negative control.

Core integration requires only Brakes.h and the const query in DryShade.h. Run a separate optional section after successful Shade and before releasing Drifts or Growth. Begin, Resolve and Current take Trees, Terrain, Token, Work, *Thicket, *Growth, *Drifts. Step appends the same stand S for its frozen OnStone query and a one-parent budget under the existing .85 ms deadline. Renew the token on any footprint change. Require live Fit on each proposal. Keep the original four shade slots fixed. The next four map to BrushEnd, GroundSlots, 14, 15 with models 441, 521, 503, 504. Reuse existing materials, weather and culling. Give the new section separate checked, sent, ready, timeout and rollback state. Restrict NeedleBedReview to the original four slots for matched cameras. No bank combination, saves, new bodies or shared code included.

Reproduce on an isolated 22c8600d source export plus the two source headers. Use the uninstrumented YoungReceipt setup and original WoodlandFloor.inl, the SiteHull.inl from SampleSites and Probe.inl generated by DryInputs in the separate 0080b3d3 scratch run. Copy StandView.inl with BrakesStudy.cpp. Build both YoungReceipt configurations with /Ox /W4 /WX, assertions on and the two Source/UnwrittenLands and Landscape include roots. Run in precise and fast folders. Include Tools/Verdant/Arbor/{Underspray,Juvenile,Litter,Nursery}.py at 8716bdba in the scratch tree. Run python -B Tests/Verdant/Biosphere/BrakesViews.py with the scratch root and the directory containing Evidence and Tests. NumPy and Pillow required.
