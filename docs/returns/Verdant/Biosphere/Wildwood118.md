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

**PASS offline only for a fuller Whortle trial.** WhortleStudy.py preserves the signed mesh vertices and adds one low branch off each existing second joint with 45% larger leaves on the new shoots only. All four tiers retain the 3 cm root, 5 cm support, 7.6 cm burial and 30 cm tilted radius at unit scale. Largest swept projection bound is 43.152 cm against 44 cm. At rest, self-occluded leaf and fruit area rises from 7,164 to 17,152 px² at Grove L0 (recorded 83° eye, 2×2 samples) and from 102 to 231 px² at shoulder L2 (estimated 90° eye, 8×8). The test omits surroundings, wind, lighting, TAA and runtime tier choice. Recovery is partial. Triangles become 6594/4194/1285/600. For an isolated comparison use a separate optional asset with 8/8/5 cm native extension, same class, root, groups, fallback and grants. Measure cost and silhouettes at the same holds before adoption. No native asset or activation for this trial.

### Optional WhortleFull

**Ready for isolated authoring only.** Tools pin 122826ad includes the separate WhortleFullAuthor.py, WhortleFull.py and WhortleFull.json over the original Lowbush tools. Use -WhortleFull under a newly authorized private window. Output SM_Lowbush_WhortleFull in the same Biosphere root. Check the exact name and tier counts independently before the early prefix. Keep the existing class-1 stem MID, CullDistances 4400/6000 cm, groups, fallbacks and masks. Do not use the new mesh to derive ecological occupancy or require both replacements to load together. 3e0b5808 still pairs the original Lowbush admissions. Core owns any change there.

Review identified an abrupt loss of inner shoots at L3. The final recipe retains those leaves using tapered two-sided stalks. At the same 600 triangles, L3 projected area improved from 5,448 to 7,745 px² in Grove and 94 to 130 px² near the shoulder. WhortleMotion.py checked 1,056,000 vertex samples over three height ratios and 32 maximum lean bearings. Peak displacement 8.737 cm and sampled reach 39.300 cm, within the analytic envelope. WhortleStudy.py verifies the signed original and projected new growth. Use ValeTips.py <scratch-tests> WhortleFull and WhortleFull.cpp with the same four terrain fixtures as Seepage. At rest and eight maximum bends all 4,984,560 terminal samples remained buried at least 4.111 cm. The final L3 correction left every tested terminal identical.

Compared with Whortle, per-instance L0–3 triangle deltas are +2820/+1920/+585/+180. Drumlins with all 1,887 forced to L3 would add 339,660 triangles. At one-metre walk samples x 0–56 m within 12 m, at most 10 poses could add 28,200 close triangles. At 44/60 m including scaled .30 m envelopes, peaks were 76/115 along the walk, 46/105 at shot 14 and 58/81 at the Grove eye. These XY range counts omit clipping, occlusion, real LOD and temporal effects. No GPU, native appearance or gameplay claim.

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

Corries is a new occupancy replay. 1008 trees, 932 physical, identity b87cdc07da1d1bcb, 1537 boulders, 1453 shingle and 14988 prior roots including 11659 Vale. Origin, starts, forward, turn and resume XY gaps with .44 m sweep are 7.415, 3.896, 3.371, 4.972 and 4.873 m. The full parallel strip at y 3.5 has a −.127 m gap near (26.029,3.960). Turn at x 47.718 as tested. Live traversal, new native groups, cross-client equivalence, save mutation, mixture with future refined terrain, packaging and owner acceptance remain unverified. Core owns activation, integration, actual terrain, water, runtime, authority and the next lease.
