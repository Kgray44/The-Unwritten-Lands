# Verdant V3 · Biosphere

**Province** · [Fresh woodland, thickets, low colonies and paired sightlines](Province.md). Source trial. The first Core terrain run reached a forest assertion. The corrected reader compiled and awaits replay.

**Province extensions** · [Individual spruce and maple](ModelTrial.md), [sheltered thickets and optical controls](Flank.md), [regeneration next to logs](Recruitment.md) and [water and traversal checks](ProvincePassage.md). Optional source trials only. Existing saves and released populations stay unchanged.

**Bower** · [Four denser shrub meshes and a measured space comparison for young trees](Bower.md). Private authoring passed. Native play review is separate.

**Survey133B** · [Native footprint corrections and the matched placement replay](Survey133.md) supersede estimated radii for these inputs.

**Mixed forests** · [Windows 130, the corrected three-world replay and new midstory, log and riverbank trials](Midstory.md). The mixed forest is playable. The [event-first replay](Midstory.md#fresh-event-preview--version-3) fit all 18 groups on new-world inputs. It remains a private portable test. Core owns activation and publication.

**Connected forests** · [Earlier three-world populations, editor comparisons, measured traversal and taller understory](Belt.md). The later mixed replay resolves the outstanding mask discrepancy.

**Wildwood** · [Vale meshes, canopy masks, connected low colonies and nursery](Wildwood.md) are ready for Core review. Core owns activation and the shared writer. Earlier builds below remain separate.

## Historical Windward understory

**READY FOR CORE REVIEW · 107 walk confirmed in the editor, ford in Core source, B3 meadow separate. Execution parked for native admission.** Branch `codex/verdant-biosphere` from `38d60c69`. Work confined to the Biosphere leaves. No map, asset, plugin, launcher, package or save writes. No Unreal lease held. Core owns builds, activation, shared contracts, captures and the one Landscape writer.

## WHAT YOU WILL NOTICE IN THE GAME

Core published 106 with the single clearing and F1 surfaces. Core queued 107 at `81ae86c1` with the 72 m walk, A1C canopy and original 7,666 physical trees. Publication of 107 is unverified here. In the 107 editor comparison V02-path-024 the sunlit trail opens between trunks, with low scattered growth and a pink patch on the right. Continue to V04-024 for the meadow edge and a clear view of the water. Comparing both controls includes canopy changes. No extra controls. Check the existing path from arrival with W, mouse look, V for first person, Shift for sprint. Look right on entering the trees. The near pink flower group appears beside the worn path, leaving the bright opening ahead. The left trunk base still looks exposed. The two earlier matched **editor** images are `106-ValleyBaseA` and `106-ValleyFloorA`, `Saved/Screenshots/WindowsEditor/Valley-V02-path-000.png`. Follow to 024, turn and compare 072 then 096. At `V03-048` the open channel and shingle are visible between existing reeds. These images cover the first clearing, F1 and Terra together. These controls do not isolate foliage cost. Field camera zoom and human acceptance are unverified.

## Connected walk, ford and meadow

- Core took the maple screen `44fed873`, walk `597c76a7` and row budgets `35d1933d` through `41061043`. Keep `ee9b6dc3` for the 31-slot single-grove control. **FAIL** at `107-ValleyLiveA` on `cc929d34` before the first scan. The admission check used GrassCover 1.0 from the class. Map blob `764cdbc7` saves 2.35, confirmed by `107-ValleyLiveB` with TreeCover .64, 151 course points and 24 control plants. Correction `6f0b5883` is in Core `0fe3720f`. Earlier 217-root predictions are superseded.
- Existing `ContinueWalk` is exclusive with `PreviewGrove` at the end of StrandPass. In the existing unattended standalone Development editor Valley review use `-VerdantReview -WaymarkTest -GroveTrial` for the single tile, add `-GroveWalk` for both shoulders X [0,72), Y [−12,12) m. Default gameplay has no new key or command. Core separately controls `bValleyPlants` and `bValleyWalk`. Omit GroveWalk or turn off bValleyWalk to restore the one tile. Omit GroveTrial or turn off bValleyPlants to restore the prior floor.
- **Separate optional patch** on Core `0fe3720f` or `81ae86c1` in order `0700e443`, `ef2836a6`, `8fadea43`, `56e6f6b1`. Last two are tests only. Applied in isolation on the 107 source. Add `-FordBanks` only to the walk review. No caller change. Clear X and Y [−24,0) m and the same 10 m exclusion halo first. The nearest fitted reach proposes a probe. Verdant::Sample obtains channel depth, current modeled discharge and surface from Confluence::AtReach. Require the same region, dry centre and eight dry rim probes. Wetness and rain never seed a plant. Missing bank tile, overflow or contact failure withholds the four bank tiles together. Changed region, cancellation or changed original group sizes reject the submission. Omit FordBanks for rollback.
- Preserve all 31 group prefixes in the original order. Do not populate before the stock StrandPass has finished or alter it while a plan is pending. Verify the mask snapshot, world, revision, tree settings, water, load state, stale cancellation, earlier scenery and edits before promotion. A single offer appends to the existing Landscape arrays. `VERDANT_WALK` reports checked, offered, identity and pose digests, elapsed, peak, append and plan bytes. `VERDANT_BANKS` should report withheld 0 and eight dry rim checks per channel contact. An offer cannot establish upload, residency or visibility.
- Arbor A2G stays a separate, private visual test on original cells (1,−2) and (9,3), Vault and Reach. Mixed.cpp screened 46 V02 trees, five passed terrain criteria, two separated anchors selected. Retain stock roots and physical bodies even at lower fidelity. No decorative substitution for the adult tree. A2 floor forms still need their support and footprint gates below.

### B3 · Photographed meadow trial

Core `6b0e53ee` already has the bank source. This standalone pair `8dc187ab` and `0396c359` leaves ordinary 107 unchanged. Add only `-MeadowDrifts` to the existing Valley review with `-GroveTrial -GroveWalk`. Test with or without `-FordBanks`. Omit MeadowDrifts to restore either baseline. No additional hook, asset, authority or writer. Require `VERDANT_MEADOW withheld=0 offered=59 reason=0 check=0` with a successful VERDANT_WALK and the expected signed prefix. A nonzero reason identifies coverage, survey, missing removal, capacity or validation in that order. Check retains the corresponding stock validation failure. Do not infer a meadow pass from a valid walk alone.

**PASS in the precision replay, NOT RUN in Unreal.** Only the shoulders X 44–72 m and |Y| under 12 m. Twenty candidate parents follow contours with gaps under trees and on thin soils. A permanent stage, signed 6 m parent cell and member slot identify each plant. Shorter companions draw on Mosaic::Margin. Six stock species contribute 20 sorrel, 13 sedges, eight yarrow, eight fireweed, five oats and five fescues. Mean proxy moisture is .714 for sedges and .530 for oats and yarrow. Twelve surviving patches include three longer than the original 3.44 m maximum clump diameter. Longest measured span 5.84 m versus 3.09 m for the grove. No additions in the existing track taper. 36 on +Y, 23 on −Y. Minimum centreline clearance including spacing 2.308 m, gap to a retained footprint 49.3 mm, minimum gap to another proposal 0.918 mm. These are root disks. Fine foliage may interleave.

| Condition | Total | Ordered IDs | Full projected bits |
|---|---:|---|---|
| Walk and meadow | 275 | 33949a0facb6637f | 33681aa4314cda80 |
| Walk, banks and meadow | 296 | 8a792f54428d106e | 1dc77b6e7bd2fd0d |

Replayed both in the original append order, with shuffled parent generation, reversed retained arrays, removal on either layer, lost snapshot, capacity and failed last validation. Retain a cut plant's footprint against later seed drifts, count only accepted roots in the half-open owner tile and withhold the whole extra layer on late failure. No field reader is connected to an edited save. Each extra quantum examines one parent, at most 24 contenders against at most 320, or 12 validations. The first combined precision replay in an isolated Core export took 0.897 ms additional CPU work over 29 quanta, peak 0.167 ms and 0.015 ms total thinning. Without banks it took 1.195 ms, peak 0.235 ms. Plan plus reserved vectors 176,704 bytes, excluding native storage. Timing under uncontrolled host load establishes no frame budget pass. Source triangles before culling 17,950/15,972 near/far.

V04 000–096 projects 29–55 added pivots per sampled view, 13/13 before occlusion. The actual 106-ResponseA/B fireweed pivot (62.4438239, 1.64837832 m) is 32.4 cm from the reference aim. The fixture matched its XY to 1 mm. Using stock geometry with the safety margin below gives minimum XY gaps of 1.535 m to the V04 aim line, 1.864 m to the 52° response close-up aim line and 2.235 m to the stem. Neither aim line proves the whole subject remains visible. Compare V04 steps 24/48/72 and the existing wind response close-up with identical canopy and controls. Check the open sea gap, pink focal cluster, lower outer swaths, motion and ground contact. Build Meadow.cpp with the Walk flags and fresh WalkReplay.py includes, save Meadow.exe manifest to a text file and supply it as the second argument to Sightlines.py.

### 107 editor walk and precision check

**PASS editor route on Core 0fe3720f.** Local Evidence/107-ValleyBaseC.log compared with 107-ValleyLiveC.log. Same 104 poses including reversal, 149 water contacts, 41-point transects with 11 wet at all three steps, hardware, quality and capture conditions as recorded for these two arms. Both use ValleyDuff and GroveTrial. LiveC adds GroveWalk and ArborReview, so canopy, lighting, batch and cost changes cannot be assigned to the understory alone. The base offered 24. The walk offered all 216 in eight steps with 809 retained, CPU work 4.2136 ms cumulative, peak 0.8848 ms, final append 0.0318 ms and plan 140,176 bytes. Landscape trees 7,666 in both. Ready count 17,705 → 17,897. Landscape work 95.008 → 96.762 ms, submit 8.139 → 7.611 ms, peak 5.074 → 5.550 ms, elapsed 2,147.338 → 2,341.542 ms. This is generation during editor startup. No claim of upload latency or first-visible timing.

At V02-path-024 the luminous gap and pink verge remain legible. The revised canopy exposes the river-side boulder and more trunks. At V04-024 the bloom remains in front of the seaward opening, with an additional pink pocket on the far right. Source images in Tests/<arm>/Saved/Screenshots/WindowsEditor/Valley-<pose>.png. Raw CSV in Tests/<arm>/Saved/Profiling/CSV, Profile(20261218_202310).csv and Profile(20261218_202412).csv respectively. Same UE 5.9 Development D3D12 settings as 106 below. Compare.py pre-shot 40-frame stationary V02-path median / p95 / p99 (= worst) in ms.

| Metric | BaseC | LiveC |
|---|---|---|
| Game thread | 8.618 / 10.552 / 11.145 | 7.675 / 8.511 / 8.953 |
| Render thread | 12.763 / 14.823 / 15.261 | 12.248 / 14.360 / 14.658 |
| GPU | 12.038 / 14.098 / 14.586 | 11.749 / 13.664 / 14.145 |
| Frame | 12.818 / 14.607 / 15.377 | 12.274 / 14.422 / 14.613 |

Median calls 287 → 304, GPU local use 4,951 → 4,986 MB, physical use 4,414 → 4,466 MB. V04 p95 frame 12.658 → 11.649 ms. **FAIL 16.67 ms at V03** with frame p95 17.535 → 17.627 ms before the bank trial. The deterministic editor clock and screenshot readbacks preclude a native player FPS claim.

**PASS exact placement digest.** Run Precision.cpp with the Walk flags. Starting at the portable walk digest b1cdd5e5680f276f, replaying Water.cpp's uncarved triangles and Creek.cpp's float surface minus depth in centimetres gives b3b0b778f1eb6392. Applying Landscape's stock centimetre conversion, root neighbourhood and distance arithmetic gives **9df34a0a4d031e5c**, the full LiveC receipt. All three give ordered IDs d4249be093f4ba08. All 216 agree exactly in ID, kind, XY, bearing, horizontal scale, pad and competition radius. Across the two models the maximum absolute differences were 0.000132 mm vertical position, 3.61e−7 fitted slope vector, 8.28e−8 vertical scale and 6.11e−8 suitability. Keep exact native comparisons and the unrounded payload. No runtime change needed.

**PARTIAL traversal.** Core's standalone 107-MeadowEditor on the selected defaults reproduced both digests and 216 of 216 with 809 retained. Work 5.4393 ms over nine steps, peak 1.0099 ms, append 0.0326 ms. Landscape reached 17,897 in 2,256 ms. The player took priority after 27.35 m according to Core `425e3b22`. The retained log and 160 frames do not cover the whole return. No further launch requested.

### Portable replay on the saved map settings

**PASS** at `8fadea43` on Windows x64 MSVC 14.44 C++20 /O2 /W4 /WX /fp:precise. Replayed five original `cc929d34` methods, 31 stock groups and v7 Rill triangles. Rock bounds and loaded transforms are approximated by source geometry and portable carriers. Run `python -B Tests/Verdant/Biosphere/WalkReplay.py <scratch>` with the Core commit available. Use the compiler flags below plus /WX, /I<scratch> and /I Source/UnwrittenLands/Landscape for Walk.cpp. Run Walk.exe manifest to a text file, then `python -B Tests/Verdant/Biosphere/Sightlines.py <file>`.

| Reference | Retained | Offered | Ordered IDs | Full placement bits | Quanta |
|---|---:|---:|---|---|---:|
| Single clearing | local | 24 | — | — | — |
| Walk | 809 | 216 | d4249be093f4ba08 | b1cdd5e5680f276f | 55 |
| Walk and banks | 980 | 237 | 2cd7db2742090b2f | d32ee00c44db1a83 | 88 |

Exact replay with reordered tiles, reversed stock arrays, signed seams and saturated versus dry inland depth limits. Removed one root without replacing its neighbours. Injected first and last contact failures, unavailable tile, full sedge batch and lost snapshot. Original 216 remained identical on bank-only failures. Stale inputs submitted nothing. Of 216, 87 roots were within 2.5 m of a trunk at cover above .5. Minimum free path and flower distances were 1.454 and 3.091 m. The additional 21 are ten sedges, six moss patches, two reeds, fern, litter and bilberry. Nearest footprint 5.784 m from the crossing. 21 projected wet probes and 168 dry rims passed the inland replay. Native hydrology, discharge and live support remain mandatory.

**PASS portable ford precision and reach projection at `56e6f6b1`.** Regenerate WalkReplay.py headers before compiling Precision.cpp. With the numeric path that reproduces 107 LiveC, the combined prediction is 237 plants, 980 retained, IDs `2cd7db2742090b2f` and native-style full digest `cca16c112f5ccec7`. This is a projection before native contact checks. At each of five wetness settings 0, .25, .5, .75 and 1, all 21 centreline probes were wet on nine distinct reaches and all 189 dry probes passed. Core's rock-free Catchment, Discharge and ProjectSection give 0.358717–0.359315 m³/s dry and 0.484268–0.485075 saturated. No live flow claim. Missing supply returns no reach. Each bank footprint clears its nearest retained plant by at least 1.2167 m. The 12 sedge and reed roots average .5366 normalized sunlight compared with .1485 across the nine duff and woodland roots. Sunlight is a long-term artistic proxy. Check the shingle, wet margins and low view at V03 steps 24, 48 and 72. Require native VERDANT_BANKS and a matched comparison before changing defaults.

At 13 forward/reverse poses each, 83° horizontal and 16:9, V02-path includes 126–168 walk pivots, V04 13–53, V03 15–20 bank pivots before occlusion. Stock vertices across all authored detail levels plus a conservative margin using the 11/11/3 cm bounds extensions left 2.58 m to the upstream aim line and 1.31 m to the bloom line over all 97 poses. Source triangles near/far before culling are 81,081/60,157 for the walk and 7,184/4,302 for the banks.

The first walk with an empty vertex cache took 15.74 ms total, 1.115 ms peak quantum, then 6.74/0.358 warm. The combined pass with a partially warm cache took 15.00/0.878 and 10.88/0.477 on saturated reentry. Plan plus reserved vectors 140,800 bytes. These timings include fixture queries, exclude native collision, append, upload, rendering and residency. One quantum can exceed the 1 ms check interval. CPU load uncontrolled. Limits are 2,048 retained transforms, two parent rows, 12 central validations or one bank validation per quantum and 768 maximum staged additions. Full comparison requires native cold and warm player sprint reversal with the same controls.

### Core editor evidence for the earlier clearing

**PASS matched input**, 106-ValleyBaseA vs 106-ValleyFloorA. Tests/Verdant/Compare.py and FrameAudit.py matched all 104 poses, time, weather, 149 river contacts and the 41-point ford transect at steps 0, 48, 96 with 11 wet samples on reach 59 each. Both use ArborReview and ArborControl. FloorA also uses ValleyDuff, TerraTrial and GroveTrial. The floor control offered 24 in 0.4319 ms. Landscape reported 17,681 → 17,705 total with 7,666 trees in both. Actor setup, motion, material and scenery costs are combined.

Local evidence under the managed UnwrittenLands root, Evidence/<arm>.log and Tests/<arm>/Saved/Profiling/CSV/Profile(20261218_195614).csv for BaseA, Profile(20261218_195848).csv for FloorA. UE 5.9.0 CL 61469031 Development, D3D12 RTX 5070 Laptop driver 621.01, quality groups 3, 1280×720 captures, deterministic 24 Hz simulation. Upscaling, frame generation, power and thermals unverified. Stationary V02-path 40 frames per arm from the existing pre-shot window. Median / p95 / p99 in ms, p99 equals worst at this sample size.

| Metric | BaseA | FloorA |
|---|---|---|
| Game thread | 8.467 / 9.643 / 10.688 | 10.344 / 12.084 / 13.115 |
| Render thread | 13.882 / 16.155 / 16.719 | 13.814 / 16.102 / 16.978 |
| GPU | 13.095 / 15.364 / 16.065 | 12.884 / 15.088 / 15.262 |
| Frame | 13.756 / 16.075 / 17.203 | 13.765 / 16.062 / 16.366 |

Median draw calls 288 in both, GPU local use 4,987 → 4,950 MB, physical use 4,401 → 4,421 MB. V03 p95 frame 17.247 → 19.643 ms exceeds 16.67 ms. V04 12.816 → 15.377 ms. No player performance pass inferred. Compare current tests with their own controls. The two later stages still need native movement, residency and upload evidence.

## Earlier B1–B4 work

### Baseline ecology and assets

- Mosaic::Survey and HabitatAt supply the terrain and potential vegetation. Correlated regional, grove, opening and local patch weights drive 16 existing herbs, shrubs and debris types, including moist deadfall margins. Slope, aspect, substrate, soil, drainage, salt, long-term moisture, exposure, coverage and warmth affect the blend. Windward light, soil, climate, succession and static bank reach are proxies. No continuous ecological simulation.
- Seven slots per 4 m parent cell, one-cell halo, half-open 12 m ownership. All valid neighbours compete, even if themselves suppressed. No order-dependent winner chain. Mosaic::Seat uses the actual floor and rejects poor contact. Immutable IDs combine Core world, complete recipe and placement revision with biased signed cell and original slot. Mesh choice, camera and HISM index never identify the plant. Removals are applied after arbitration. Current geometry is decorative, with **no** new authoritative resources or colliders.
- Existing library subtree `d2407a8796a7e374e4f2491283f768d58e0dc079` at base. Original meshes from Tools/Landscape/Flora.py. Library revision 1 accepts only matching stock mesh paths and pivots. Example from the portable survey, local key `4253017ffa7ffd00`, cell (−3,−6), slot 0, SM_Reed at (−9.250365, −21.152792, 9.622141) m, yaw 150.374°, XY scale .851251, Z .894240, pad .255375 m. This sample uses fitted widths, separate from the fixed-buffer preview.
- Installed UE 5.9.0 CL 61469031 has PCG runtime/editor modules enabled by default in PCG.uplugin, point-array data, attribute filters, distance, self-pruning and HiGen grids. The project does not explicitly request PCG. [Epic's generation modes](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-pcg-generation-modes-in-unreal-engine) support coarse and fine graph authoring. A future editor graph can inspect attributes and filter points. Live proposals use the existing Landscape HISM writer, which already owns arrival, wind, material state, roots and batch limits. No duplicate mesh spawner, PCG scheduler, live plugin test or renderer changes.

## Tests and costs

**PASS · C++20 portable.** Windows x64, Ryzen AI 7 350, MSVC 14.44, /O2 /fp:precise, assertions on. V7 512 m radius, 84 m relief. Real Coast terrain, TraceCreek, Rill and triangle interpolation with controlled masks for stock roots, rock, structure and cleared area. Survey spans 48 central tiles plus fitted-channel samples per seed. Reversed and shuffled regeneration exactly matched all ordered plant fields and full-bit digests. No duplicate keys or overlapping accepted root spaces. Tests include negative cells, unknown fields, invalid versions, all masked, missing halo, late cancellation, edits, restore, stale tokens, all-or-none capacity and regional transitions.

| Fixture seed | Tiles / plants | Ordered FNV-1a 64 | First µs p50 / p95 / p99 / max | Reentry µs p50 / p95 / p99 / max |
|---|---|---|---|---|
| 1166 | 58 / 1095 | e99af84327796534 | 688 / 1252 / 1280 / 1280 | 354 / 617 / 693 / 730 |
| 31 | 60 / 1073 | f5e94232fe406410 | 690 / 1256 / 1608 / 1608 | 331 / 646 / 836 / 1084 |
| 109 | 59 / 1095 | cc2989bdb6f44911 | 499 / 1017 / 1399 / 1399 | 353 / 562 / 603 / 627 |

The table records the original survey at `189b5041`. First visit has one sample per tile and reentry two. Includes fixture bed lookup and lazy vertex cache, excludes world setup, graphics, native collision, submission and uploads. Ambient work uncontrolled. A 1.61 ms sample exceeds Landscape's 1.2 ms check interval. With the input fix, all three digests and counts matched again. First / reentry p95 ranges were 1.22–1.45 / 0.55–0.65 ms in the regression run and 2.68–3.73 / 1.63–1.78 ms during the A2 manifest run, with a worst first sample of 6.32 ms. The machine load was uncontrolled. No timing improvement or frame budget pass inferred. Never run an island sweep on the game thread. Bounds are 175 candidates, 19,600 bytes of prospect array, 18,240 bytes per tile, 18,384 bytes with the ticket. These are object sizes, not total memory high water.

**PASS · isolated reentry.** Matching 4.35 m conservative Landscape floodplain, 8,100 distance samples over four tiles checked within 1e-10 m against exhaustive scans. Of 150 segments, 32 / 13 / 12 needed for upstream ford / grove / meadow. Fixture returned 17 / 31 / 13 plants, including eight ford sedges, seven grove ferns and six bilberries, before actual stock batch exclusions. Three-window forward/reverse replay plus reentry checked O11 zero, one and two conservative views and a second player, lighting, cancellation, dependency hold and release. This is neither actual streaming latency nor native multi-client play.

**PASS · upstream framing regression.** Reentry uses the Valley.py stations from Core `de93c1ea`, interpolating actual fixture floor heights at the endpoints and aim, 13 poses per station, horizontal FOV 83°, assumed 16:9. The original ford (−1,−2) gave three reeds but zero root pivots in frame at all 13 poses. The new upstream tile has 6–14 in frame per pose, 13/13, including reversal. Grove V02-path and meadow V04 each had at least one pivot at 8/13 poses. Inspect steps 0–24 and 72–96 there. These are point projections before occlusion, mesh extent and native masks.

**PASS · snapshot rejection.** Before the fix, a valid seed 1167 ticket and request could publish roots computed on terrain 1166. Prepared snapshots now require `Covers(r)`. Landscape checks exact seed, radius, relief and mask coverage before sampling. The trial bank index also binds signed tile, recipe, profile and library. Reentry rejects a foreign field and a mismatched bank even when reusing a previously successful result. The Terra pair checks both tiles with Wilds::CurrentLand against the expected complete keys, rejecting a stale overlay even on the opposite bank. Core must still bind same-recipe worlds and edits to distinct epochs and immutable input snapshots.

**PASS · independent joint fixtures.** Terra `c258147c` fine triangles and artistic environmental fields, synthetic boundary inputs, six tiles, 253 shared-edge samples and 149 accepted roots. Wilds `55536e75` GeographicGlade consumed six matching sites and rejected stale overlays and absent revisions. Survey's 955 central roots had 106,277 buried source vertex checks at authored detail levels, zero protrusions. All 1,095 reference placements total 389,855 / 300,685 source triangles at finest / coarsest authored levels before culling. Arbor `8aaa657e` Spire, Gale and Break authored models were sampled at every tier. Gale's rest radius changes from 441 to 397 cm, so retain the canonical crown envelope. Aesthetica `6134bf1f` F1/F2 descriptors agree on 128 cm / 1024 pixels. Only material scale was checked. O08 offline pressure protected forest and meadow motion and lighting, recommending clouds. No quality control applied to game settings.

**FAIL · A2 direct substitution.** No stock sapling changed. Arbor `dd30dcf5` Whip is the only decorative sugar maple form. Of 28 accepted saplings in the 1166 manifest, none met its artistic drainage minimum .42 (highest proxy .382). Substituting its 88 cm rest disk individually would conflict with a recorded neighbour's spacing at 15 sites. This is a conservative spacing test, not a mesh collision claim. Whip source height is 211.3 / 210.2 cm near / far with 17,253 / 717 triangles versus stock 106.2 cm and 77 triangles. Keep the existing library. A future maple requires its own approved site and clearance evaluation before competition. Crown, Elder and Windfall require authority.

Reproduce with one admitted source tree on the named dependency revisions. Use the Windows storage guard and a bounded temporary output directory. Compile each Tests/Verdant/Biosphere CPP individually with `cl /std:c++20 /EHsc /W4 /O2 /fp:precise /I Source\UnwrittenLands`. Run Survey with argument `manifest` and capture stdout in survey.txt. Run Reentry and TerraPair. With the updated manifest, run `python -B Tests/Verdant/Biosphere/MapleFit.py survey.txt Tools/Verdant/Arbor` against the A2 revision. Assets.py takes survey.txt, Contacts.exe, Tools/Verdant/Arbor, Tools/Verdant/Aesthetica and output.html in order. It feeds Contacts the source root probes. The resulting data plot shows positions and measured mesh extents only.

### Shore groups and forest floor

**PASS · retained masks.** The previous slot check refused all 31-group stands. The repair applies independently to Core `75fd144e`. Retained.cpp passed both 25 and 31 slots, including empty optional groups, 1,536 selections from Mosaic::Form, the 8,192 group and 2,048 local limits and invalid inputs. Wrack and Scarp remain 23 and 24. Beach groups 25–30 preserve survey scale on Z. The shared shale slot conservatively uses the greater of X and Z. Array and transform carriers in this test stand in for Unreal.

**FAIL · blanket A2 floor replacement.** Run `python -B Tests/Verdant/Biosphere/FloorFit.py survey.txt <arbor-checkout>` with NumPy, Survey manifest from this revision and Arbor `dea42fe2`. The test reads the eight ForestFloor.h profiles and projects vertices from all four source levels using each existing seat, bearing, width and height. A cross-product basis independently checked the fitted axes. Test the authored local padding box on flexible vertices only. This is an upper bound on XY reach, not measured wind, penetration or occlusion.

| Form | Stock poses | Over spacing at rest | Over with padding | Within spacing and proxy preferences |
|---|---:|---:|---:|---:|
| Christmas | 37 | 0 | 11 | 0 |
| Cushion | 34 | 0 | 0 | 6 |
| Dog | 34 | 0 | 0 | 3 |
| Orange | 8 | 0 | 0 | 4 |
| Lowbush | 78 | 0 | 0 | 0 |
| WakeRobin | 66 | 0 | 0 | 8 |
| Rye | 156 | 43 | 154 | 1 |
| Plume | 78 | 29 | 51 | 12 |

All 491 form/pose checks fit the projected root pad. Cushion and Dog share the same 34 Moss sites. No measured moisture or authenticated support is available in this fixture. No substitutions authorized. Keep FProfile beside its FAsset and validate the exact support, site moisture, terrain contact, scale, tilt, fallback and all-tier clearance before admission. Orange requires exposed deciduous wood, Dog mossy soil. Neither follows from a generic dry hit. Keep stock where evidence is missing or a candidate exceeds the existing footprint. The added proxy rows leave all three placement digests unchanged.

## Admission and resumption

**NOT RUN** here for package smoke, human acceptance, co-op, persistence, full streaming or live ford contacts. No change to recipes, existing saves, discovery, resource authority or collision. The present gate is stock standalone revision 1. For production edits bind a Core-owned immutable region and edit snapshot, full protected footprints and removal reader. The trial reader assumes clearance. Never use that assumption to regenerate over an edited world. Retain Prepared with existing O11 epochs and tickets for worker use. The legacy O02 terrain queue supports v1–3 only.

TerraSites needs Terra’s v1 Tile.h. Spruce consumes Arbor’s RedSpruce.h and Core Contracts.h for existing proxies. ObservedGrove accepts the existing Journey record and GeographyId after observation. No new reveal key. Wildlife can read the submitted revision-1 mix only for a completed tile. Missing and empty remain distinct. Keep Aesthetica materials with the existing owner. Resume on a specific capture result, defect or authorized integration for masks, assets or broader admission.
