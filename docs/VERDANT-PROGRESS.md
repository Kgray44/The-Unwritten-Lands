# The Living Wilderness · 19 December field review

The morning review described Windows 128. This comparison separates the released forest, later game changes and experiments. [Delivery log](STATUS.md) · [Verdant II scope](54-VERDANT-II.md)

[Original field review · 19 December](VERDANT-FIELD-REVIEW-2026-12-19.md) preserves the earlier editor-era comparison supplied by the owner. This living report includes the subsequent Windows 138 evidence. Use the [delivery log](STATUS.md) for later publications.

## 21 December · Scale review

[Windows 172](STATUS.md#wildwood-hillside-maples) introduced wider hillside maple crowns. [Windows 177](STATUS.md#windows-177) adjusted daylight and waterfall spray. Neither establishes the new mature forest goal. See [the measured base forms](78-LIVING-CANOPY.md#what-we-measured) and [the next comparison](80-FOREST-QUALIFICATION.md#compare-tree-size-before-lighting). The results below retain their original dates, methods and targets.

## December 19 evening update

Windows 142 recorded 33 new alders and willows in Wildwood (17 left and 16 right), 34 in High Corrie (15 and 19) and 32 in Ridge (20 and 12). Their mature tree counts remained 8,922, 6,423 and 8,094. The three smoke runs recorded 8, 5 and 7 completed squirrel moves between different trees. All three used the warm 4565 K key light. The Ridge142A upstream and cross-bank views still show bare ground behind some of the young trees and a pale summit.

The separate Ridge generator at 16eb2669 changes the positions, competition and age of trees using local shelter and soil. It is inactive in ordinary play. The current test requires the ordinary forest to match before and after the new one, rejects mismatched tree positions and checks clear landings. Line144S passed the portable Ridge142 replay with the editor counters omitted from the landscape fixture. The fresh pattern produced 7,374 trees, including 5,267 on slopes, and 7,092 collision bodies. The ordinary replay returned to exactly 8,094 trees and both original signatures. The drop of 720 trees needs a coverage check before adoption. In-game views, steeper terrain and ordinary biome promotion remain open. Saved forests keep their existing population.

## What changed on the ground

The original dense landing failure is resolved. All three mixed forests passed ordinary Windows travel in 131. Windows 138 passed all nine destination tests and retained those tree IDs. The 278 ground samples per destination matched across Windows 128, 131 and 138. Select a fresh solo destination for this population. Loading an older journey retains its forest version.

| Destination | 128 trees | 131 trees | 131 hillside trees | 138 taller saplings | 138 small trees |
| --- | ---: | ---: | ---: | ---: | ---: |
| Wildwood | 1,608 | 8,922 | 6,268 | 262 | 3,667 |
| High Corrie | 1,008 | 6,423 | 4,523 | 221 | 2,791 |
| Wildwood Ridge | 1,446 | 8,094 | 5,634 | 276 | 2,570 |

Hillside trees belong to the stand. The last two columns are additional flexible growth in 138, with no new trunk collisions. The 23,439 total spans three separate destinations. The Spire form accounts for 5,502 of 8,922 Wildwood trees, or 61.7%, down from 83.5% in the earlier single-slope-form experiment. Several crown meshes share that form.

In packaged Wildwood, registered forked twig groups rose from 38 to 254, storm sticks from 203 to 851, decaying wood from 18 to 115 and moss hummocks from 636 to 2,652 between 128 and 131. Individual clusters can represent multiple pieces. The normal route still exposes smooth patches. To reproduce the Windows comparison, run `python -B Tests/Verdant/LivingWilderness.py <managed-root> <output.html> 128 131 138` with the retained test captures. Append later published numbers to compare those builds. The page reads the original local screenshots. It checks publication, forest identity, matched on-foot samples and nine corresponding scripted steps. Camera motion and lighting can still differ.

## Why the openings can still look alike

The signed mixed placement replay has 4,312 exact shared horizontal positions between Wildwood and Ridge, including 2,451 with the same tree form. In the 144 m by 96 m approach rectangle, 179 of 324 Wildwood and 334 Ridge placements coincide, including 108 with the same form. The original subset reproduces the morning result of 38 positions and 37 forms. The proportion has fallen, while the terrain, trail and many trees still line up. A separate placement pattern for a fresh Ridge population is under investigation.

In the separate Dense134 placement study only 2 of 96 dense sample points reached 70% overhead coverage. Mean modeled cover was 54.23%, 39.37% and 44.50% in table order. Adding 610 more saplings moved the mean share of horizontal rays intercepted by trees within 20 m from 33.92% to 34.44%. These are static mesh estimates for a proposed arrangement. They exclude much of the ground vegetation and cannot measure player visibility or frame rate. The next comparison should include all understory layers and test a continuous sheltered walk, with independently selected open and dense sites.

## What the next comparison has to explain

In the [Biosphere Sprays study](https://github.com/Kgray44/The-Unwritten-Lands/blob/09339fda7be38d367436a5d22bac9437e615163b/docs/returns/Verdant/Biosphere/Sprays.md), mean modeled overhead coverage at 96 selected dense viewpoints moved from 46.035% to 46.246%. Mean obstruction within 20 m rose by 2.218 percentage points and the median by 1.250 points versus its reference. Twenty viewpoints acquired a new plant centre within 1.4 m. The mean gain at the other 76 was 1.429 points. Keep these results separate from Dense134. Neither study measures the full rendered forest.

| Destination | Sprays additional level 1 triangles if all displayed | Windows frame p95, 131 → 138 | Windows GPU p95, 131 → 138 | 138 request to last young layer |
| --- | ---: | ---: | ---: | ---: |
| Wildwood | 15,217,531 | 12.52 → 20.05 ms | 11.67 → 13.63 ms | 8.092 s |
| High Corrie | 5,824,186 | 13.24 → 23.80 ms | 12.17 → 13.83 ms | 7.959 s |
| Wildwood Ridge | 8,296,064 | 12.49 → 17.92 ms | 11.09 → 10.80 ms | 6.997 s |

The triangle column is an offline upper scenario for an isolated proposal. **Sprays did not produce these Windows timing results.** The [Windows comparisons](STATUS.md) sampled 114 moving frames per walk at 1280 × 720 outside screenshot windows. The larger frame tails deserve investigation, particularly in Corrie. A single pair cannot identify a cause. [Registration times](23-INTEGRATION.md) do not tell us when movement or complete scenery became visible.

In the separate Wildwood Grove139A editor return, game-thread sapling work fell from 201.72 ms over 103 ticks to 3.15 ms over five ticks, with 313 ms of worker preparation. Young trees finished 19 frames before scripted movement, yet overall landscape readiness came 41 frames after movement started. Measure the entire request, first usable view and last visible layer on arrival and restore. Do not add concurrent worker and game-thread durations.

## The twelve priorities

| Priority | Verified or implemented | Remaining player test and owner |
| --- | --- | --- |
| P0 dense landing | All three forests entered in 131 and retained their IDs in Windows 138 | Core and Optimization retain saved identity checks and trace visible readiness through return |
| P0 botanical diversity | Mixed slope crowns, fir, hemlock, birch and younger pine and beech cohorts | Arbor and Biosphere need visibly distinct old growth and weathered edges |
| P0 ecological identity | Sixteen blended community weights guide sound, local drift and younger growth | Ecoregions and Terra need a recognizable continuous walk and distinct ridge approach |
| P0 vertical structure | Three taller and four shorter young tree types in 138 | Biosphere needs waist-to-head-height thickets with genuinely short views beside natural openings |
| P0 continuous floor | Canopy-aware organic material, debris clusters and moss | Aesthetica needs random square-metre checks across wet, dry and rocky surfaces |
| P1 history | An editor experiment reserved thirteen fallen logs and four entrances before planting | Relics and Terra still need installed collision, exposed root pits, decay communities and a walkable crossing |
| P1 atmosphere | Branch-sourced fragments, droplets, gnats and stream drift in a small local simulation | Zephyr needs sustained visible weather responses, meadow activity and measured cost |
| P1 habitats | Deer families, rabbits and climbing squirrels respond to proximity | Wilds needs verified shelter entry, evidence of use and repeat visits. Ordinary rabbits still flee above ground |
| P1 lighting | Broader crowns reduce visible sky in matched upward shots | Aesthetica and Core need sustained dappled shade, believable root contact and fewer dark silhouettes |
| P2 sound | Local vegetation, weather, ground cover and streams influence the mix | Core and Ecoregions need blind listening tests across woodland, meadow, water, ridge and night |
| P2 disturbance | Foliage bends, dry footfalls crunch and animals react | Living Landscape, Zephyr and Wilds need stronger body contact, litter scattering, temporary ground traces and recovery |
| P2 seasons | Age and disturbance are modeled site properties | Seasonal transformation and persistent succession remain future work |

[Current delivery order](54-VERDANT-II.md#delivery-order) · [Matched enclosure and readiness tests](59-VERDANT-II-QUALIFICATION.md#forest-comparison)

The proposed mature canopy and sight distances are artistic targets for selected places. Existing frame samples cover short 1280 × 720 routes. They do not qualify prolonged 2560 × 1600 play or synchronized two-player habitat use. Preserve physical geography, supported travel and saved populations across all quality settings.
