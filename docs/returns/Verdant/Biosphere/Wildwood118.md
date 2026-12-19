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

**Lowbush pair.** Authoring code 8c2e00d3 plus 2d1dc024, tests 196b56be. The latter color adjustment fades radial spokes and retains every face, position, normal, UV, hinge and anchor. Run LowbushCheck.py. **PASS for native authoring only.** Asset-only commit 46166f0c, Lowbush2d1d.log and window-biosphere-1797666377094618900.json. UE 5.9 private LowbushAuthor.py with -Lowbush -unattended -RenderOffscreen, worktree 8edd3a45 and staged tool blobs verified at 2d1dc024. The editor and lease both returned 0 without contention. Whortle 296,859 bytes and FeatherMat 373,782 bytes, eight matching triangle counts, one section and two UV sets each, no simple or convex collision. M_HerbWind reference and package names checked on disk. Whortle L0 built with 3,042 vertices from 3,000 source vertices. Other levels matched vertex counts. No mesh warning seen. **NOT RUN** for in-game appearance, prefix transition cost or package validation. Check 14, 19–20 and 29–30 against the previous 118 C holds. Use the same validated M_HerbWind and lease as Vale. No asset overwrite. In the existing Wildwood batch select /Game/UnwrittenLands/Verdant/Biosphere/SM_Lowbush_ followed by the name, only after stock selection, with no change to ArtFor, Motion, masks, counts, transforms, save edits, cull policy or bounds used for ecological clearance. Preserve the original batch key K. The scarp Variant branch changes that key. Confirm complete asset and material readiness or retain the original for the whole group.

| Name | Old herb | Tier triangles | Support / tilted at unit scale | Material |
|---|---|---|---|---|
| Whortle | Bilberry | 3774/2274/700/420 | .05/.30 m | Existing Stems[0], class 1, WPO on |
| FeatherMat | Moss | 5998/1610/288/126 | .21/.22 m | DryMatter from Regrowth.Rigid, class 0, Response 0, shared Wetness, WPO off |

Bind the rigid MID explicitly in place of Leaves. Preserve the Tread display taper. Use one HISM per existing group, one section, no shadow, body or navigation. Keep the prefix consistent with the final append, with no second display of those rows. If choosing after full masking, avoid changing a live prefix except through a tested hidden transition. Validate gusts, lighting, culling, tier transitions and the low silhouette at the same cameras before adopting.

GroveLook.cpp replays 204/845b1ddb and fresh 232/996ef6ce. Bilberry totals 1887/1528, early 120/48. Across four tiers, rest plus eight max bends, 2,458,800 terminal checks gave minimum burial 4.112/4.459 cm. Moss totals 453/474, worn 2/1. Across normal and tapered poses, 396,756 skirt samples gave minimum burial 1.878/4.417 cm. Each mat retained a vertex above terrain at each tier. Worst maximum protrusion was 2.058 mm on the worn route. No contact test establishes screen visibility. Both fit the inherited .44 m stone radius at maximum size. Exact root attribution uses the matched floor code, not a new placement path.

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

### Short conifers

b6ed868e consumes Arbor Juvenile.h 4b7f7285. Use only after frozen Regeneration and Thicket, before any subsequent layers. Keep those instances alive at stable addresses. Use Woodland::AdvanceGrowth Begin(canopy,world,token,prior,brush), Step with the same arguments and 16 parent budget, then Resolve with the original arguments for a borrowed const Bud span. Replace the token on any edit, permission, footprint or population change. New proposals cannot evict an earlier grant. IDs use the original parent cell and unthinned ordinal. Three attempts per parent, 6,144 maximum. Neighbouring trees supply shelter. Regional seed source, organic matter, light, drainage, disturbance, soil, moisture and exposure determine a mixture of fir and hemlock. Keep class 1, four separate 441–444 slots, tangent contact and no sink. Reapply the same large discs, stone, flood, route, SupportsRootCone, actual surface, edit and water exclusions before accepting. Never use the coarse DryContact path on refined, carved or edited support. No new trunk proxy.

| Offline terrain | Screened / proposed | 441/442/443/444 | Digest | 12 m seams | Nearest swept edge to +X |
|---|---:|---|---|---:|---:|
| Drumlins | 202/210 | 49/32/70/51 | 7a989b0d0f5e7db5 | 35 | 4.513 m |
| Corries | 156/158 | 39/28/54/35 | 954bf9e5207372a5 | 39 | 3.943 m |

AdvanceGrowth.cpp passed independent distance checks, preserved prior spans, stale tokens, shuffled parents, one vs 16 work units. Suppressed plants averaged .22–.25 sun vs .43–.45 upright. At one-metre intervals on x 0–56 y 0, peak within 12 m was 2/10 plants, 12,379/65,972 triangles if all near. Planning 1.50–2.87 ms accumulated, peak .087 ms per step, extra capacity 442,464/280,464 bytes. Does not include live admission or GPU work.

Arbor independently checked all 204 bank and 358 juvenile rows at f933d7d4. Across four tiers and both bases, 18,172 piece checks passed. Minimum burial, support and spacing margins were 29.288/2.111/52.082 mm for banks and 37.477/4.019/20.489 mm for juveniles. For a future native comparison try Pool yaw +84°, pitch −19° toward Bluejoint 879193227754 and x 43.44 m yaw −66°, pitch −17° toward BowHemlock 879210318500 on Drumlins. These are projected targets.

### Reproduction and limits

Use the private fixture assembly in Wildwood.md and Copse.md. Add Terra Corries.h c8a56ee4 after 0fa00e9d, the indicated Arbor headers, current Biosphere files and test includes. Use WildwoodReplay.py <scratch-tests> Roam to extract db5178aa and ValeTips.py <scratch-tests> Lowbush. Compile each named study separately with MSVC x64 /W4 /WX /std:c++20 /Ox /MD and a 16 MiB stack, assertions enabled. EdgeRead.py consumes the folder with Walk118.csv and the three EdgeSurvey CSVs. MSVC /fp:precise and /fp:fast matched the new bank and conifer IDs, species, XY, yaw and size. Conifer heights differed up to 2.27e−14 m. Prior poses have small floating-point differences, not a bitwise transform guarantee.

Corries is a new occupancy replay. 1008 trees, 932 physical, identity b87cdc07da1d1bcb, 1537 boulders, 1453 shingle and 14988 prior roots including 11659 Vale. Origin, starts, forward, turn and resume XY gaps with .44 m sweep are 7.415, 3.896, 3.371, 4.972 and 4.873 m. The full parallel strip at y 3.5 has a −.127 m gap near (26.029,3.960). Turn at x 47.718 as tested. Live traversal, new native groups, cross-client equivalence, save mutation, mixture with future refined terrain, packaging and owner acceptance remain unverified. Core owns activation, integration, actual terrain, water, runtime, authority and the next lease.
