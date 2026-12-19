# First shelter beneath established crowns

## What you will notice in the game

**Hold the new placement variant.** It helps a few woodland pockets. At 73 of the 96 dense viewpoints, giving trees priority over tentative herbs left the same proportion of directions blocked within 20 m. The more promising display treatment is [Arbor's lower spruce branches](#adult-spruce). Neither change is enabled. No controls, saves or physical bodies change.

The reference is Core `698b4e23` on the three `118-<world>WalkEarly135A` editor routes. Each visited its destination twice. Both sets of WOODLAND_PRIOR and WOODLAND_EARLY lines match the survey, event count and initial ordered midstory IDs used here. The earlier shrub comparison remains visible on Ridge BrushWalk in [Bower](CompactGrowth.md). Frame 16 of Wildwood Early135A shows how much open space remains between ground cover and the lower branches. None of these screenshots shows the proposed priority change or the new spruce art.

| Control | Initial survey | V6 events / parts | Initial young trees | Ordered IDs | Native work ticks, first / return |
|---|---:|---:|---:|---|---:|
| Wildwood | 17,550 | 9 / 477 | 473 | `e6b20b34dc009313` | 84 / 101 |
| High Corrie | 15,403 | 4 / 292 | 378 | `4c0e4997680bd5bb` | 47 / 47 |
| Wildwood Ridge | 16,100 | 4 / 206 | 494 | `8071c7f370cb864e` | 62 / 65 |

## Fresh placement only

Biosphere `061db7bb` compares the same candidate addresses in two fresh solves. The fixed treatment protects every survey disc. The other allows a narrow set of **ungranted** inland herbs to yield only to accepted trees. Preserve the whole overstory, initial young trees, all events including approach and spoil, signed ground and water, rocks, occupied sites and wildlife lanes. Use the [corrected four-event Ridge input](ReleaseGrowth.md). Exclude the withdrawn 24-part arch, prior compact trial and prior release trial. No new spawner.

Each parent samples up to 64 stable stations, admitting at most two in an independent address domain. The Ecoregions closure and density targets, young or storm-damaged habitat and local breakage favour regeneration. Mature stands, coast, meadow, marsh, bare rock, exposed ridges and very deep shade constrain it. Linked 34 m and 10 m noise fields form pockets. Soil, humidity, light, species of nearby trees and shelter influence the mix of balsam fir, hemlock and yellow birch. Whole-crown slope, limb rise, swept crown bands and radial support veto unsuitable mounts. No observed view contributes to a placement decision.

| World | Extra trees holding every disc | Extra trees giving priority | Fir / hemlock / birch | Unselected tentative herbs | Derived plants before → after | Through derived plants |
|---|---:|---:|---:|---:|---:|---|
| Wildwood | 291 | 365 | 185 / 111 / 69 | 157 | 63,490 → 62,971 | `84fc697d77d1ea0b` |
| High Corrie | 147 | 197 | 110 / 56 / 31 | 98 | 42,307 → 42,031 | `21b4207a0d3f6ef4` |
| Wildwood Ridge | 180 | 228 | 123 / 70 / 35 | 86 | 56,561 → 56,222 | `9c0b5cde68815ff4` |

**Portable PASS** with MSVC /Ox /fp:precise /W4 /WX. The first run stopped in High Corrie. A hemlock at parent 996447289402 station 8 rounded to .974 above its local .9738942283 ceiling. A diagnostic on the corrected run witnessed that branch in both treatments. Only this new selector rounds down a thousandth on such overflow. The same ordered control midstory and retained prior discs matched independently. Every declined herb met a new swept crown. All 17 event groups survived. Zero downstream crossings. Minimum route margins after pads were 3.978 / 3.614 / 3.613 m. Closest sibling margin after two 7.5 cm buffers was 0.013 mm in High Corrie. Require a packed-pose check before any future use.

The priority solves evaluated 549,287 / 387,577 / 492,708 stations. Reported extra planner storage was 1.51 / 1.10 / 1.38 MB. Added all-visible level 1 triangles would be 1,079,897 / 597,141 / 687,851. These are workload estimates. No Unreal timing, delivery, GPU cost or multiplayer result for these variants.

## Fixed off-route sightlines

`PriorityEyes.py` compares 264 fixed stations from Dense134 with exactly the same adult and first-growth geometry. Each world contributes 32 dense, 32 mixed and 24 low-closure-target stations, selected before the extra plants. Dense and mixed require at least three adults within 10 m. The low-target group may contain existing trees. The strata describe only those samples. The 20 m measure counts directions whose first tree hit precedes the dry ground at 1.25, 1.58 or 1.90 m eye height. Each station has 1,080 such rays. The 5–20 m net column includes only rays that switched between open and blocked within 20 m and whose blocking hit was at least 5 m away. It excludes changes of depth on already blocked rays.

| Dense target | Reference | All discs protected | Herb priority | Net new 5–20 m vs protected | Reference overhead → priority |
|---|---:|---:|---:|---:|---:|
| Wildwood | 39.991% | 40.379% | 40.466% | +0.026 pp | 54.234 → 54.400% |
| High Corrie | 27.951% | 28.267% | 28.400% | +0.098 pp | 39.373 → 39.500% |
| Wildwood Ridge | 33.817% | 34.546% | 34.789% | +0.127 pp | 44.496 → 44.664% |

Priority alone improved 21 dense stations and reduced two. At the strongest Ridge example (−326.625, −109.875), the priority arm raised total blocked directions relative to the reference from 46.67% to 50.56%. Two mixed stations had new centres within 1.4 m and are unsuitable as clear camera proposals. Among low-target eyes the 20 m difference relative to reference was +0.251 pp on Wildwood and zero on the other two.

## Adult spruce

Biosphere `aa9e1792`, Arbor `88f15d70`. `UnderboughEyes.py` holds the 96 dense stations and first A35 positions constant. It substitutes only the eligible 101 display, retaining the A31 slot. Use the steepest dry triangle over the whole 2.91 m scaled radius. Keep A31 when scale × (2.17 − 2.91 × max(0, grade − .46)) is below 1.92 m.

| World | Eligible / all 101 | Same reference → lower branches at 20 m | New 5–20 m rays of 34,560 | Stations gaining | Strongest XY in m |
|---|---:|---:|---:|---:|---|
| Wildwood | 4,832 / 5,502 | 39.991 → 40.891% | 297 | 28 / 32 | −190.625, −133.875 |
| High Corrie | 2,792 / 3,561 | 27.951 → 28.582% | 201 | 24 / 32 | 193.375, 26.125 |
| Wildwood Ridge | 3,722 / 4,474 | 33.817 → 34.630% | 266 | 27 / 32 | −302.625, 218.125 |

**Static PASS.** All 96 reference overhead and horizontal readings reproduced. No previously blocked direction became open. The original Wildwood and Corrie example stations gained five and nine rays in 5–20 m. No priority trees contributed. Use these results only for comparing the actual level 1 rest meshes with source opacity masks. Both studies omit grass, stones, wind, lighting, terrain carving and gameplay movement. A41 still needs Arbor's clearance proof, native render cost and a matched route. None of the measured gains warrants a claim of dense forest closure.

## Integration boundary

**Hold the experiment on the source branch.** Core owns the only writer. There is no change to the ordinary route, current grants, v2 worlds, saves, fallback art or streaming. Physical, reserved, edited, permanent, unknown and committed rows remain fixed. This is a selection among earlier uncommitted proposals in a new version, never an operation on a running population.

1. Retain the complete Survey133B order and radii, immutable mixed canopy, A31 display and verified V6 packet. Use the original CanopyLayer dry prefix with all rights and A35 accepted before considering any new candidates. Freeze all owner eligibility decisions first.
2. `a3d84de0` adds a separate permission receipt because geometry alone cannot identify a stale vegetation slot or a newly granted plant. In `FirstShelter.h` use `StartPolicy` with the first and new tickets, ordered survey receipt and V6 event stamp, then `AppendPolicy` in survey order for slot and uncommitted status. Supply the independently frozen value to `Begin`. Invalidate both tickets on any change to land, masks, rights, authority, art or policy. The stamp checks consistency. Authority remains with Core.
3. Call `Consider` once per exact disc, passing true only on an eligible ungranted herb in the 133B layout (5–6, 13–16, 31–42, 47–48). Keep current and unclassified rows fixed. `Step` uses bounded parent batches. Its callback must recheck all hard holds, live water, substrate, lanes and all event parts. Unknown or failed checks invalidate the proposal. Only read `Retain` and `Resolve` after completion, then recalculate all later plants against the resulting ordered prefix. Reject an incomplete solve as a whole.
4. For the portable fixture use the Survey133B overlay, signed offers and the Ridge-FreshClaims packet with `BIOSPHERE_SITE134`, `BIOSPHERE_RELEASE134` and `BIOSPHERE_PRIORITY`. Use `PriorityEyes.py` beside those outputs with the Arbor tree, Dense134, Compact133 and Site134R folders in that order. `UnderboughEyes.py` takes Arbor and Dense134 only, including Arbor's CheckBelt and WindField dependencies.

**NOT RUN** for the separate permission receipt added after the geometry test. The new negative cases change the survey, slot, uncommitted flag and event stamp one at a time. Require rejection before the first candidate and the same positive control outcomes above. Resume this test only on a clear portable window from Core.
