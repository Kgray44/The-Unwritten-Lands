# Mixed forest and the missing middle

## WHAT YOU WILL NOTICE IN THE GAME

Core's Windows 130 at `c63622f8` is the verified mixed-forest comparison here. On dry ground save with **K**. Use **F10 → Explore Verdant Valleys** for a new solo visit. Walk with **W** and switch view with **V**. Earlier journeys keep their original forests. Wildwood has more maple above the trail, High Corrie has birch and Ridge has wind-shaped spruce. Compare `BookRoute-Wildwood{129,130}/Saved/Screenshots/Windows/ScreenShot00011.png`. Both trees flanking the right-hand white trunk and the far slope pick up stronger green silhouettes. The deer are still visible straight ahead. The pale wall and lack of a middle layer are conspicuous.

Core's published walk p95 frame times for 129 → 130 were 17.72 → 18.06, 32.43 → 16.41 and 22.71 → 15.12 ms respectively. Nine matched shot pairs and 114 moving frames per walk at 1280 × 720 with screenshots excluded. CPU loads differed. See `f126e182:docs/STATUS.md`. This does not establish sustained 60 FPS. The new site trials below are independent of this package.

## Editor game · 2e74f668

Core ran 118-{Wildwood,Corrie,Ridge}WalkMixedA. Compare the corresponding BeltC controls, in particular Wildwood 11 and 14. The mixed pass replaces eligible hillside forms in the live stand. On 11 the crowns framing the left slope and right edge are much fuller. The central animal sightline and bright slope remain open. There is still a wide view between ground plants and the branches. ForestEye 21 and 23 are separate, earlier controls. No A32 recruitment appears in any of these screenshots.

| World | Both visits, parents / bodies | Canopy ID and form | Mixed regrowth accepted | Mixed Brakes accepted |
|---|---:|---|---:|---:|
| Wildwood | 8,922 / 8,594 | 2f28620e5b94821d | 32,201 | 21,510 |
| High Corrie | 6,423 / 6,062 | bd81ec3a3c469280 | 24,712 | 12,839 |
| Ridge | 8,094 / 7,701 | 0e1d287073a85e52 | 29,194 | 18,437 |

**PASS** on native reentry and all three precise portable mixed receipts after a fixture correction. The omitted rights came from surface groups. Replay the original accepted rock face slots, including visually suppressed rows, and the eight strand groups before Regeneration. Wildwood, High Corrie and Ridge had 1,200 / 854 / 551 scarps and 215 / 326 / 215 strand holds. DressReach exits before selecting colonies in Wildwood mode.

* Corrie recovered 29,902 proposed and 24,712 added (`3703779b22eb19ca`), then 12,853 and 12,839 in Brakes (`f3fa72cde64f5667`). The incomplete replay had included 503 ID 999386981590 and a three-shoot group from parent 996436148365. Removing the fern alone did not fix the three-shoot difference.
* Ridge restored 18,446 proposed and 18,437 added (`f4364d7e86970d67`), dropping 443 ID 879403139084. Wildwood stayed at 21,510 (`31c5a59ed3517b6f`). No engine thresholds changed. `MixedAudit.cpp` is the old incomplete-control diagnostic. Use `HeldFaces.inl` in the integrated replay.

## Timing

Development editor game, offscreen D3D12 at 1280 × 720, UE 5.9, RTX 5070 Laptop, Ryzen AI 7 350. One route per condition. Raw Profile(20261219_HHMMSS).csv files under each BookRoute-118 folder's Saved/Profiling/CSV, logs under Evidence. Same ten walk shots as Belt.md. Zero-based data rows 886–1097 include screenshots and large readback spikes. Inter-shot rows use offsets +3 through +18 from logged frame numbers 886,907,…,1075. All times in ms. No isolated attribution to one mesh or layer.

| Destination | BeltC → MixedA CSV time | Whole window p95 | Between captures median / p95 | Median GPU between captures | Frames over 16.67 of 160 |
|---|---|---|---|---|---|
| Wildwood | 082626 → 090105 | 17.35 → 62.66 | 11.04 / 13.36 → 11.90 / 14.94 | 9.69 → 10.46 | 0 → 3 |
| High Corrie | 082722 → 090210 | 16.47 → 25.36 | 11.16 / 13.92 → 12.58 / 16.45 | 10.26 → 11.29 | 0 → 7 |
| Ridge | 082814 → 090315 | 34.49 → 18.61 | 11.33 / 16.82 → 11.46 / 13.50 | 9.74 → 10.04 | 9 → 1 |

No independent cold/warm, client, package or owner acceptance claim. Median draw calls between captures grew from 515.5 to 591, 538 to 620 and 497.5 to 548.

## Private site trials

The first strict test (Core cbdc9541) admitted only 4 / 20 / 14 existing 201 and 301 saplings and 185 / 160 / 189 A32 trees. Those numbers predate the fixture correction. The corrected replay tests 7,200 rights queries and keeps two admissions at most from 40 keyed slots per mature parent. Single and batched steps agree.

Enclosure.py samples static LOD1 geometry. Plan coverage uses 1,600 vertical tests in a 16 m square, starting 1.58 m above each local ground point. Sightlines use 360 directions at three heights (1.25, 1.58, 1.90 m) with the first triangle hit before terrain at 25 cm steps. Sprays use Arbor's resolved source masks, constant broadleaf phase .5 and no wind. No assumed opaque cards or crown discs. Trees and recruits only. Rocks, the lower herb and shrub layers, lighting, real mips, culling and actual traversal safety of sample eyes are outside the probe.


## Relative height and coverage

Keep three separate reporting groups. Each island contributes 32 independent 5–78 m elevation samples outside the approach without a canopy or slope filter, 16 mild locations with four adults within 10 m and four pockets selected for local recruit concentration from the remaining qualified sites. These are small geometry samples, not island area estimates. The unrestricted set can include steep terrain and stems at the eye. Report it separately. Use all A31 spruce for both comparison arms after the MixedA control. The fuller A35 geometry uses the same poses as the early A32 trial.

| Island | Overhead in stands, MixedA → A31 | Overhead at independent sites, MixedA → A31 | Stand sightlines intercepted within 20 m, A31 → late → early → fuller early | Selected pockets, A31 → fuller early |
|---|---:|---:|---:|---:|
| Wildwood | 34.12 → 54.39% | 22.23 → 32.44% | 39.15 → 39.50 → 39.59 → 39.99% | 38.31 → 41.18% |
| High Corrie | 31.24 → 46.39% | 10.03 → 14.65% | 27.93 → 28.17 → 28.80 → 29.57% | 19.93 → 25.93% |
| Ridge | 29.95 → 50.05% | 16.48 → 25.71% | 34.88 → 34.94 → 35.06 → 35.25% | 41.11 → 45.37% |

Of 48 stand probes, 25 reached 50% overhead with A31, none reached 70%. At the independent sites, 15 / 26 / 14 of 32 per island stayed below 25%. First hits on fuller new shoots at 5–20 m accounted for 0.26 / 0.87 / 0.41% of all stand rays, rising to 2.04 / 3.38 / 1.62% in selected pockets. The route controls at 32.37 and 43.66 m had no first recruit hits within ±41° of +X. At the forest survey eye there were no new saplings within 20 m. Do not use those holds to qualify the new shoots. Test High Corrie (52,88) and Ridge (−160,100) m only after actual clearance.

The editor's `118-WildwoodWalkWildernessA` and `C` retained the same five lower-layer receipts. C used all 5,502 A31 spruce. At (−156.6215,−8.5578,45.3485) m facing 82.235° yaw, −10.812° pitch, the tree ceiling is darker in shot 15 while the broad bare patch around the rock and sightline between stems remain. In zenith shot 16 the blue-sky classifier in `Tests/Verdant/Wilderness.py` dropped from 79.07% to 49.70% of the 83° view, from 96.20% to 58.77% in the middle quarter. The screen and the surrounding plan sample different areas. Neither measures owner acceptance.

## Fresh and retained site tests

| Island | Late, after Brakes | Early, before derived floor | Under an adult disc, early | Early fir / hemlock / birch | Early within 6 m of another shoot | Early LOD1 triangles A32 |
|---|---:|---:|---:|---:|---:|---:|
| Wildwood | 262 | 477 | 311 | 281 / 124 / 72 | 237 | 1,074,352 |
| High Corrie | 222 | 379 | 217 | 232 / 98 / 49 | 207 | 864,304 |
| Ridge | 276 | 496 | 304 | 349 / 101 / 46 | 258 | 1,179,652 |

Late preserves held and rejected proposals. Early starts after all original plants, surface and rock reservations, before regrowth. Never combine these mutually exclusive alternatives. Verify the sorted MixedA canopy, source rights and immutable edition, including all physical stems, before taking dependent rows. Certificates check 0.5 m local slabs over all LODs with 2 cm vertical and 7.5 cm horizontal separation in addition to wind. Smaller trees without a certified display retain their full disc. The original 1.15 m scaled physical support holds survive every hillside swap.

For new worlds only, pass the early reserved crowns with the horizontal separation to a **new** Regeneration prefix alongside the same prior rights and any separately admitted V6 holds. Run all five later passes again. Accepted regrowth became 31,996 / 24,555 / 29,041. The paired Brakes passes added 18,725+2,430 / 11,006+1,719 / 16,657+1,520. No new body, proxy ID, actor, view-dependent input or save remapping. The old recipe remains independently resolvable. Trial stepped one and 23 parents at a time with identical sorted early poses. Tested 7,200 extra clearance queries and 48 bearings at both root and swept crown. Arbor independently checked the 2,112 alternative mounts across tiers. Their worst dry branch height margins were 13.45 cm A32 and 7.16 cm A35.

The f612cc73 trial used MSVC /Ox /fp:precise on one idle-priority core. Early site work including parent validation took 323 / 163 / 211 ms, late 281 / 122 / 215 ms. Peak plan storage per island approximately 1.50 / 1.09 / 1.36 MB excluding shared inputs. Each step is bounded by parent count with at most 40 stations each. Keep an independent elapsed-time limit under Core. These are offline wall times with scheduling noise. No timing from the later CrownFilm window was used. No GPU time or frame budget is inferred. Hold mass A35 adoption given the small average effect. Shorter, spreading stems are a better candidate for the open spaces under low branches.

## Event order and freshwater

**PASS · independent vertical replay** with V6 `ac35baf2` event exports. Compare every closed island-space disc and low/high Z interval to all signed tree solids and all reserved plants. The current strict full-disc rule still excludes the original 42. The separate model-specific height certificates allow the following *individual* events. No shared grant changed.

| Input | Root and slab pass | After original plants, path and surfaces | After all plant rights |
|---|---|---|---|
| Original 19 / 9 / 14 | 15 / 8 / 12 | 9 / 4 / 5 | 0 / 0 / 1 |
| Edge alternatives 55 / 17 / 14 | 42 / 16 / 13 | 19 / 10 / 5 | 1 / 0 / 0 |
| Storm litter 2 / 14 / 11 | 2 / 14 / 11 | 2 / 14 / 11 | 2 / 14 / 11 |

For the narrow new version, use the original proposals only. `EventPriority.py` checks both input orders, takes complete 454 entrances first, then unique source stems in ascending event ID order. The 18 eligible groups all fit each other. Wildwood has three entrances and six fallen trees, Corrie four fallen trees, Ridge two entrances and three fallen trees. They add 477 / 292 / 230 discs and at most 53 / 53 / 50 per cell. These are increments to occupancy. Enforce the total limits of 128 per cell and 32,768 prior discs. Stage every part together, including approach and spoil. Discard an incomplete transaction.

**Do not merge lists.** Four, zero and two early sapling positions conflict with these events. The coupled trial above used the original strict event decision, with zero event admissions. After the owner grants specific events, screen the entire growth pass against those swept discs and rebuild all derived plants. Separately arbitrate the 96 litter parts after growth. The existing early sapling controls would veto one of the 27 litter groups on each island. The [fresh event preview](#fresh-event-preview--version-3) below tests the original 18 groups. Native acceptance still requires a fresh Core recipe and signed V6 intake. Original saves keep the old order.

**PASS · portable banks** on the fitted freshwater reaches with all ordinary lower layers, late saplings and a prior 431–434 bank control of 30 / 26 / 30. `FreshBank::BankThicket` reads the finished Reader's two-metre stations. It uses actual signed 25 cm triangles, a positive freshwater witness, full swept grade and at least 5 mm dry clearance at maximum modeled wetness. Require local live ground and positive Confluence supply again before exposure. Keep one whole-reach competitor set with `Yields` across seams. An unavailable node cancels the dependent result.

| Island | Offered | Alder / willow retained | Maximum grade | Ordered ID and form |
|---|---:|---:|---:|---|
| Wildwood | 80 | 8 / 25 | .49834 | `2feaeb3106566ccb` |
| High Corrie | 65 | 8 / 26 | .44511 | `ff3272d570000386` |
| Ridge | 56 | 8 / 24 | .47079 | `90a0b4234cccf8f5` |

Same poses in reverse station order. Each mount passed 64 root and 64 crown bearings. Explicitly map 312 speckled alder and 313 willow to distinct species, wind, litter and habitat descriptors. Shared birch shading does not imply birch habitat. The test has no populated V6 obstacles and confers no dry-land, navigation or player consent.

## Integration and repeatability

Use the `a7dc1a18` source in `codex/verdant-biosphere`. The portable build uses the [Belt fixture](Belt.md) with `2e74f668` dependencies and the Biosphere slice including `67bfae0b`. Use the unmodified early herb extraction. Add Arbor Midstory from `fb13be09`, CrownBands from `0e5c1f31`, YoungBands from `48545348`, Riparian from `cc6db5b7` and Ecoregions from `1156b3c6` to the isolated source view. Keep the current CrownBands selectors fixed. Compile `Tests/Verdant/Biosphere/BeltFloor.cpp` with assertions, MSVC C++20 /W4 /WX /Ox /fp:precise, WITH_EDITOR=1, UE_BUILD_DEVELOPMENT=1 and BIOSPHERE_RIDGE, BIOSPHERE_MARGIN, BIOSPHERE_COPPICE, BIOSPHERE_GAP, BIOSPHERE_RENEWAL, BIOSPHERE_CANOPY_LAYER. Supply `{Wildwood,Corrie,Ridge}-Holds.csv` from V6's signed MixedA export. Optional BIOSPHERE_SWEEP additionally reads the same named Sweep, Edge and Drift files. BIOSPHERE_RIPARIAN exercises the two woody margin forms. Run `python -B Enclosure.py <isolated Arbor source> --layers` beside the output CSVs and elevation grids, with A31 and the additional Layered.py from `97ec2b86`. Output is LayerCoverage.csv. Preserve the 20 m angular measures separately from overhead. Original evidence and private inputs stay off the public branch.

Use only the existing landscape intake. Borrow completed mixed rows and the frozen canopy for the entire operation. Late takes Woodland::Rights, early takes the canopy, World and fully retained, unstarted Regeneration. `Begin(mixed,token,matchingDisplay)` consumes a single-use ticket. Require the actual A31/A6/A30/A5 models and full support flags, no substitutions on an unverified display. `Inspect` advances sorted parent verification. While `Inspected` is true, use `ClearEvent` on every V6 support disc with its complete swept island Z interval. Only pass the final true flag if Whip and Switch use their exact ordinary meshes. Arbitrate the entire event with external masks before growth. Keep those reservations in both the dependent contact function and the final prefix. The optional result distinguishes unavailable from blocked. Never use presence alone as permission. `Step(token,contact,parentBudget)` closes the event window as soon as growth begins. Read the borrowed resolved span only under the same snapshot. On changed permission, edits, terrain, water coverage, asset set or supersession, retire and rebuild with a new token. Missing or failed coverage leaves existing stands intact. No per-client or per-quality thinning changes the receipts.

Core owns field, save and recipe binding, final support, physical authorizations, grouping by form after resolution, lifetime, collision, residency, motion MIDs, rendering, multiplayer, package and reveal. The proposed recruits are decorative and have no trunk bodies. One material instance per admitted form using Arbor leader height and compliance. Include every original tide, flow, movement, navigation, discovery and dwelling exclusion. No competing habitat, water, camera, asset generation or placement owner.

**NOT RUN** for these new rows in native traversal, streaming, multiplayer, edit persistence or a package. Require repeat visits, reversed work, two observers and quality changes, every fallback and a camera-independent accepted roster. Capture pending / accepted / uploaded / resident, peak memory, reversal, contact and reveal cost in Core. No release request until matched play images and route cost support it.

## Fresh event preview · version 3

**PASS** for a single portable MSVC /Ox /fp:precise replay of `6a2dab1d` on one idle-priority core, against the frozen `2e74f668` inputs. This preview tests a fresh recipe. No runtime activation, retroactive edits, build 131 changes or timing claim. Native play, physical bodies, display, multiplayer, travel and streaming for this version remain **NOT RUN**.

All 18 groups and 999 parts fit before A32. The retained v2 tree snapshots and earlier herb rights matched throughout. The strict v2 whole-crown control admitted zero groups. Before growth the test rejected a late or stale plan, unknown permission, missing parts, altered version, snapshot or producer, reordered parts and modified vertical bounds. After growth the same packet could no longer enter the plan.

| World | Entrances + wood | Parts | A32 retained / control | A32 ordered IDs and forms | Floor prefix / busiest cell |
|---|---:|---:|---:|---|---:|
| Wildwood | 3 + 6 | 477 | 473 / 477 | `e6b20b34dc009313` | 18,500 / 54 |
| High Corrie | 0 + 4 | 292 | 379 / 379 | `7dd1c1ec42907622` | 16,074 / 53 |
| Ridge | 2 + 3 | 230 | 494 / 496 | `8071c7f370cb864e` | 16,824 / 50 |

Only the six direct conflicts disappeared. All retained A32 placements matched the control at full precision. No additional sapling entered the plan. Rebuild the lower layers together. Counts below compare accepted rows against the original mixed v2 floor, so the differences include both the new midstory and the reserved events.

| World | v2 accepted | v3 accepted / proposed | Unchanged | Lost / gained | Shared IDs with changed fields |
|---|---:|---:|---:|---:|---:|
| Wildwood | 64,119 | 63,490 / 70,574 | 63,173 | 900 / 271 | 46 |
| High Corrie | 42,665 | 42,307 / 47,712 | 42,136 | 500 / 142 | 29 |
| Ridge | 57,063 | 56,559 / 63,894 | 55,898 | 1,100 / 596 | 65 |

All changed shared IDs belong to Brakes. Preserve version-specific identity on load. There were zero crossings between reserved events, A32 and the rebuilt lower rights, including proposals rejected at final contact. The closest residual separation after the extra pads was 0.000000226 / 0.000218875 / 0.002512610 m. In particular the first residual may disappear after coordinate rounding. Keep the signed double-precision rights, with separate validation on any packed representation. Do not introduce a tolerance that admits overlap.

| World | Events | Fixed floor + events | Through A32 | Final rights |
|---|---|---|---|---|
| Wildwood | `ae5910ce0b4625fd` | `c6c308349f073658` | `39ba5b83e24d5631` | `cb1c9385c0ddefdd` |
| High Corrie | `fba3cc9e3a8e10b2` | `27b4e5870e915b0e` | `d0bd8ebd4b9b3624` | `63bf3bf115d3599e` |
| Ridge | `6c880e7b6ae9e6c3` | `25f64afc6489e451` | `9d34c267e1bdda1e` | `b4da2c78a5a70fe7` |

| World | Events on walk / crossing / resume (m) | A32 on same segments (m) | Five plan bytes | Additional prefix, midstory and event bytes |
|---|---:|---:|---:|---:|
| Wildwood | 115.690 / 123.802 / 118.647 | 6.771 / 19.373 / 17.636 | 42,567,404 | 20,045,552 |
| High Corrie | 180.429 / 200.041 / 200.041 | 3.614 / 12.492 / 6.379 | 30,939,394 | 14,667,644 |
| Ridge | 34.027 / 47.921 / 43.723 | 3.613 / 9.995 / 13.443 | 38,686,756 | 18,221,816 |

Memory counts are plan and vector storage only. They exclude the fixed world, test oracles, verification indexes, bodies and rendering. The A32 screens visited 343,036 / 241,624 / 307,232 stations. Uniform tier 1 would submit 1,066,468 / 864,304 / 1,176,472 additional triangles if all A32 were visible.

**Separate Corrie15 alternative — veto.** The 15 cm inward variant for resident 1490971545 on tree 996436869249 passed the frozen canopy and original floor on all 24 discs. No contact with the four early wood groups or A32. The final floor blocked 23 of 24 discs through 38 intersections with accepted Brakes rows. Form 521 at 999540683716 and form 503 at 999540683725, 999540683727 and 999540683735 would lose their rights. Maximum overlap was 0.805885 m. Keep the existing residence fallback. This alternative was read-only throughout.

### Reproduction and intake

Use the same isolated 2e74f668 `BIOSPHERE_CANOPY_LAYER` study with `BIOSPHERE_EVENT_PREVIEW` alone in place of the sweep and riparian switches. In an empty scratch folder, keep the three original V6 `*-Holds.csv` files and the independent Corrie15 sweep. Run `python -B PreviewInputs.py <frozen-sweep-directory>` against the pinned original sweeps, verdicts and A32 controls. The test checks 9 / 4 / 5 whole events before any new midstory. Neither the extra Corrie mouth nor the edge variants participate in arbitration.

The proposed Core call is `EventRights::Accept(plan, token, world, canopy, envelope, parts, ordinaryPair, external)`. Require a fresh, fully inspected canopy plan and the unchanged fixed floor. The owner retains immutable inputs through commit. Supply complete 454 groups first, then original 451 and 452 groups, ascending event ID within each priority and ascending contiguous ordinal within each group. Bind the expected stamp independently of the received parts. It covers the version, seed, producer, digest, accepted canopy snapshot, counts, events, forms, ordinals, XY, radius and absolute low and high bounds. The caller's optional verdict certifies full external coverage including all V6 contacts and live masks. Reject unknowns and invalidate on any change of authority or occupancy.

Honor every disc during A32 contact. Index the same complete set, the original holds and the accepted A32 envelopes in a new Regeneration before the five downstream passes. Keep the earlier owner intact until the complete transaction is ready. Read `*MixedPreviewBounds.csv` with the matching mixed canopy. Rejected plant proposals still hold space. Event, prefix, midstory and full floor receipts are separate. Route margins measure horizontal distances from the tread, crossing and resume centre lines to the nearest disc edge, before subtracting the 0.44 m sweep. These checks do not qualify a physical route, a visible release or network behavior.
