# Connected woodland and the next mixed canopy

**Belt v1 in the editor · PASS for physical reconstruction. Mixed canopy and taller understory · READY FOR CORE REVIEW, offline only.** Biosphere branch `codex/verdant-biosphere`. Genesis Core owns permission, lifetime, wildlife, the Landscape writer, capture and publication. This return adds no world, terrain, collision, asset or save owner.

## WHAT YOU WILL NOTICE IN THE GAME

In Core's 118 editor BookRoute, use a fresh woodland destination with `-WoodlandBelt` on the corrected `a72f916e` source. Walk straight from the landing with W, switch to first person with V and follow the worn tread. Compare `ScreenShot00011.png` between `BookRoute-118-{Wildwood,Corrie,Ridge}WalkGroundA` and the corresponding `WalkBeltC` in the local Tests store, under `Saved/Screenshots/WindowsEditor`.

- Wildwood gains a stand across the left opening and up the right shoulder. Deer and a clear path are visible between trunks.
- High Corrie gains hillside cover but still shows lines of similar thin spruces over bare grass.
- On Wildwood Ridge, trees follow the shelf above the rock. The steep face remains open. The two 204 destinations still share a conspicuous spruce silhouette.

These are actual editor views of the first forest pass. Lighting and other changes between runs can affect the comparison. Windows 128 is the earlier population control. **NOT RUN here** for a new Windows build, co-op, two observers, arbitrary edited saves, or the mixed canopy and woody understory in engine. No human acceptance implied.

## Signed population

| Control | Windows 128 trees → Belt | Bodies | Slope recruits | Tree receipt | Stand area | Old-trunk neighbours | Crown estimate |
|---|---:|---:|---:|---|---:|---:|---:|
| Wildwood 204 · 54530107 / 845b1ddb | 1608 → 8922 | 8594 | 6268 | 31ed407bb990c6e7 | 8.0 → 46.5% | 5.94 → 9.50 | 46.4 → 71.8% |
| High Corrie 232 · 54530110 / 996ef6ce | 1008 → 6423 | 6062 | 4523 | 152a9ba990d7c5c1 | 3.9 → 34.7% | 4.25 → 7.52 | 35.8 → 60.0% |
| Wildwood Ridge 204 · 54530116 / cdc194a5 | 1446 → 8094 | 7701 | 5634 | 9df10d92daf25f0b | 7.0 → 43.6% | 5.34 → 8.90 | 42.8 → 67.7% |

Stand area samples positive-height 4 m nodes having at least four physical trees within 8 m. On the first 68 m, within 24 m of the route on either side, the count rises from 15, 100 and 14 to 179, 149 and 156 of 221. Neighbours are other physical trees within 8 m of each retained trunk. Crown estimates sample 48 equal-area points 2–8 m around each old trunk against other trees at 75% of their padded radius. This estimates potential overlap. It cannot establish visible foliage coverage.

Keep Core's corrected `Belt.h`. The earlier local `check` lambda collided with an Unreal macro and the early editor trial reported zero hillside recruits. The fixed test evaluates both triangle grades. The portable fixture now poisons Unreal assertion macro names. Preserve all three authorised seed, producer and digest pairs, 4 m ground, 0.64f and route masks. Only a fresh, versioned world can request the denser physical population. No implicit population change on load, asset failure, quality switch, return or edit. Keep a single current grant through retirement, invalidate stale jobs, and route persistent edits through Core.

`Belt::Build(w,density,clear,true)` preserves the original Grow rows, then fills gaps in fixed producer-specific order on the original 3.08 m signed lattice. The caller supplies the actual clearance function. A grade check covers every triangle meeting the scaled root disc. A bounded 5 by 5 cell query tests neighbouring roots, crowns and rotated trunk proxies across tile boundaries. Canonical ID order is independent of presentation and streaming order. No camera-dependent thinning. Upper bound 12,288 parents. Original roots, occupancy, existing physical placements and display growth survive. V1 uses the deep root 101 for slope rows only. Measured minimum new-to-other capsule edge gaps were 2.174 / 2.182 / 2.191 m. Minimum +X centreline margins to the 0.44 m player capsule including prior trunks were 1.590 / 0.366 / 1.590 m. These are trunk-only tests.

### Editor evidence

Core `118-{Wildwood,Corrie,Ridge}WalkBeltC.log` in Evidence recorded the same physical counts and hashes after K, N, B and a fresh reconstruction on the second visit. Check the original logs for the full route. First visits recorded the following in milliseconds.

| World | Placement / registration | Regrowth accumulated / peak | Return wait | Regrowth accepted | Final Brakes accepted |
|---|---:|---:|---:|---:|---:|
| Wildwood | 49.073 / 61.810 | 618.332 / 2.747 | 1250 | 33455 | 21614 |
| Corrie | 51.117 / 42.596 | 278.822 / 2.526 | 1042 | 25196 | 11579 |
| Ridge | 46.429 / 48.801 | 330.278 / 2.475 | 875 | 30680 | 14760 |

**FAIL for one portable-to-editor decoration comparison.** Both Corrie visits agree on 30,695 proposed and 25,196 accepted, `05452df934396486`. Portable runs see one additional CopperCurl. Omitting only 503 ID 999386981590, slot 6 of 302 parent 996446634061 at (−236.893, 195.177) m, reproduces that exact engine count and order hash. The portable chance of .378427 exceeds .316061, the species margin is .118618, and the nearest prior, trunk and earlier proposal clear by 3.500, 1.775 and 4.768 m. No evidence for loosening a threshold. The exact native veto remains unknown. Record the slot's site, chance, species and occupied-disc result in Core if investigating further. Do not special-case the plant. Keep the native receipts for comparison.

### Measured walk cost

UE 5.9.0-61469031, Windows editor game, offscreen D3D12 1280×720, Ryzen AI 7 350 and RTX 5070 Laptop. BeltC logged view distance and foliage quality 3. GroundA and BeltC use the same W and V command sequence. Each family has one route per world, no cold/warm separation. CSV files reside under each BookRoute folder's `Saved/Profiling/CSV/Profile(20261219_HHMMSS).csv`. Zero-based data rows 886–1097 include ten screenshot requests. Each has a >100 ms spike on the following row. The last column also reports p95 over the 160 rows at offsets +3 through +18 from each request. Use the same window for both. Figures are milliseconds, GroundA → BeltC.

| World | CSV times | Frame median | Frame p95 | GPU median | Between captures p95 |
|---|---|---:|---:|---:|---:|
| Wildwood | 053616 / 082626 | 9.05 → 11.16 | 26.07 → 17.35 | 7.81 → 9.85 | 13.00 → 13.36 |
| Corrie | 053525 / 082722 | 9.04 → 11.31 | 13.77 → 16.47 | 8.60 → 10.34 | 10.43 → 13.92 |
| Ridge | 053430 / 082814 | 8.72 → 11.44 | 10.38 → 34.49 | 7.58 → 9.87 | 9.89 → 16.82 |

Ridge misses the 16.67 ms target on 9/160 inter-shot rows near 1016–1031. Peak 31.27 ms. Keep establishment behind readiness, check this interval without captures and measure launch, sprint reversal, group upload, shadow and resident cost in Core. These comparisons cover the whole scene. They do not isolate the forest's GPU cost.

## Mixed canopy · portable

For a distinct future grant take `BeltMix.h` from `f2a54278` against Core's corrected Belt and widened indices. Use the same call with slope enabled and validate the new signed receipt before reveal. All earlier 128 anchors and species stay fixed. Only new hillside 101s can switch. Require Arbor's qualified upright root, clearance, class and wind envelopes for every slope mesh. Retain the full 1.15 m scaled 101 mask even for smaller roots. A wider crown must clear every neighbour. The proposed tilted-ground profiles are Arbor Hillside and Bankwood `92367ed4`. Use the original non-slope art. Regenerate canopy channels, ground plants, wildlife and presentation from the new population before publication.

| Destination | Ordered tree receipt | 102 / 202 / 203 / 302 | Wider vetoes | 513² RGBA receipt |
|---|---|---|---:|---|
| Wildwood | 2f28620e5b94821d | 426 / 955 / 305 / 263 | 2089 | 3531311e4caa503d |
| Corrie | bd81ec3a3c469280 | 412 / 135 / 55 / 1029 | 1733 | 448edf2d6c40f855 |
| Ridge | 0e1d287073a85e52 | 1520 / 46 / 20 / 589 | 2021 | 9f0e2c89e7f44004 |

Within each FP mode every tree position, scale, yaw, ID and proxy intent matches v1 exactly. Across MSVC fast and precise, the ordered receipts and all canopy pixels agree, as do the height grids. Position drift was at most 1.14e−13 m and scale drift below 6e−10. Raw floating snapshots may differ between modes. Those are local cache identities only.

## Taller woody groups · portable, opt-in

On Core `a72f916e` or the same underlying headers, take only `AdvanceGrowth.h` and `Brakes.h` from `67bfae0b`. Keep other Core files intact. The default remains two passes. On an authorised fresh mixed population, append `true` after shade in `Brakes::Begin`. Keep Step and Resolve, the exact same fixed stone index and token throughout, 2.4 ms planning cadence, bounded checks and prior fallback. Add `BrushEnd+1, BrushEnd+2, BrushEnd+3, GroundSlots+1, GroundSlots+2, GroundSlots+3` after the four existing Underwood ColonyModels. This supplies 442–444 and 522–524 alongside 441 and 521. Retain the ordinary class 1 contact response and short culling, no new physical bodies. Reject unknown grants, changed masks, incomplete registration or unsupported live water and terrain. Reuse the existing batched owner.

The third pass fills up to two interrupted contour arcs per mature tree. Each arc has 24 immutable stations and keeps two to five neighbours. The same 12-per-parent cap and memory cover all passes. Child IDs reserve 0xc0 in the high byte of the lower word, then 17 parent cell bits and seven original arc/slot bits. Broadleaf litter, shelter, light, soil, moisture, aspect and grove history affect composition. Open patches and the worn trail remain clear. Every earlier disc, including owner-vetoed proposals, stays reserved. Tilted shrubs use the full prior halo via Thicket, including large neighbouring discs. Live rejection can leave singletons.

| Mixed world | Added / proposed | Shrubs / juvenile | Nominal >75 cm | Groups / groups ≥3 | First 68 m | Combined accepted, receipt |
|---|---:|---:|---:|---:|---:|---|
| Wildwood | 2617 / 2617 | 492 / 2125 | 1145 | 1127 / 299 | 36 | 21510 · 31c5a59ed3517b6f |
| Corrie | 1810 / 1814 | 457 / 1353 | 948 | 780 / 199 | 24 | 12842 · 571e29c7ebe5b57c |
| Ridge | 1655 / 1660 | 372 / 1283 | 826 | 739 / 150 | 13 | 18438 · 4f89d4da43806ada |

First 68 m counts use |Y| <24 m. Stand 21's 3–10 m sector gets zero additions across the three replays. Retain that view as a control, use the walk for the next matched comparisons. Four Corrie and five Ridge grades vetoed, leaving four and five singletons. The tightest measured margin beyond the +X 3.55 m protected half-width including padding is .4145 m. The full original proposal prefix remains identical after changing chunk size.

In one idle single-core MSVC precise run, additional planning took 130.183 / 69.013 / 83.064 ms total, peak .705 / .103 / .103 ms per parent, excluding live fit, drawing and upload. Full Brakes allocation remained 9,933,412 / 7,169,518 / 9,017,644 bytes. Forcing every new Wildwood row to the same tier with Underspray would add 24,303,189 / 7,533,170 / 3,176,795 / 1,846,486 triangles. Six extra slots require their own upload and readiness checks. Measure before release.

### Reproduction

Use isolated sources and the [YoungReceipt and StandView fixture setup](Wildwood118.md), including the original WoodlandFloor extraction and measured footprints. Keep assertions enabled. Private test files are in `Tests/Verdant/Biosphere`. On MSVC use C++20, /W4 /WX /EHsc /Ox, /DBIOSPHERE_RIDGE and the Source/UnwrittenLands and Landscape include roots.

1. `BeltStudy.cpp` writes the three original, gentle and slope stand sets. `BeltNeighbours.py` reads the folder.
2. `BeltFloor.cpp` with BIOSPHERE_MARGIN produces ordered layer reports, height grids and canopy channels. Save stdout as BeltFloor.txt. The control used Core `488b3c1f` fast and `a72f916e` precise with the mixed header. Use the corrected headers in future. `BeltVerify.py` accepts study, precise, fast and Evidence directories in order. `CorrieFern.cpp` compares single-record omissions against BeltC.
3. For `67bfae0b` add BIOSPHERE_COPPICE, WITH_EDITOR=1 and UE_BUILD_DEVELOPMENT=1 to the precise integration. The mixed-only variant compares the old and extended plans, checks stale tokens and partial reads, independently screens every disc, checks the protected lane and writes each accepted MixedWood.csv. It reproduces the fern's local draws. Fast, native and packaged tests of this third pass remain outstanding.

The next integration trigger is a Core-authorised fresh mixed recipe with the complete native slope library and downstream readiness checks. No additional launch or writer is running in this scope.
