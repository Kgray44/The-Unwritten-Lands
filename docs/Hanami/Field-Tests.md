# Hanami · Delivery and field tests

[Project guide](README.md) · [First walk](Rosewater-Hollow.md) · [Living grove](Blossomfall.md) · [Tracker](../PROJECTS.md)

**Design baseline · All Hanami runtime checks NOT RUN.** The twelve phases describe scope. Begin by combining a small part of HA01–04 in the first walk. Show that walk as soon as it works. A missing lake, season or future system only limits claims about that part.

## What each phase must demonstrate

| Phase | Work | First convincing result |
| --- | --- | --- |
| HA01 | Cherry assets and botany | Compare a mature tree, young relation and a weeping form at eye, root and crown height. Check scale against the character, moving branches, shadow, collision and attachment points. Record asset rights and fallback. |
| HA02 | Regional generation | Walk out of mixed wood into related flowering stands and back. Repeat off the trail on an unfamiliar seed. Explain where trees fail to grow and preserve those gaps. |
| HA03 | Floor and understory | Inspect a root pocket, open flower patch, ledge and wet margin. Compare one randomly chosen square metre away from each path against the Lantern Hollow standard. |
| HA04 | Airborne life | Observe a quiet minute and a shower from the same position. Trace visible release to eligible branches. Walk backward and turn sharply. No cloud follows the camera. |
| HA05 | Wind and flight of petals | Record ridge, canopy, forest floor and clearing through calm, breeze, strong gust and recovery. Check lag, flutter, occasional lift and independent trajectories against the same weather samples. |
| HA06 | Deposits and disturbance | Walk, sprint, stop, turn and repeat across dry and rain-soaked deposits. Compare a windward step with a sheltered corner. Test a door open and closed. |
| HA07 | Watershed and floating petals | Walk the inlet, lake edge and outlet. Compare current, still pocket, bank capture and rain. Test paddle and hull contacts on a validated reach. |
| HA08 | Light and rendering | Hold geometry, weather and camera fixed across the control and candidate. Check shade, backlit white blossoms, golden-hour shafts, fast movement, water reflections and dusk. Inspect SDR and HDR separately. |
| HA09 | Seasons and Blossomfall | Compare all three modes on the same stand. Exhaust a cohort, interrupt a shower with rain, leave and return. Confirm no duplicate harvest or instant event replay. |
| HA10 | Wildlife and sound | Listen with music off at noon, after rain and at dusk. Move behind rock, under cover and beside the stream. Match insects, birds, ambience and silence to habitat. |
| HA11 | Harvest and cultivation | Reserve one identifiable fallen branch in a stack. Craft a frame, reload and verify the exact input. Plant a sapling and revisit it after a growth interval. |
| HA12 | Continuous world and performance | Enter by ordinary play, leave by a different route, return after a restart and repeat on a second seed. Check edits, two views, fallback settings, streaming and frame time. |

## Implementation boundaries

Follow [Verdant integration](../58-VERDANT-II-INTEGRATION.md), [shared world contracts](../43-EXPANSION-INTEGRATION.md) and [productive execution](../44-PRODUCTIVE-EXECUTION.md). Hanami coordinates an experience across the existing seven Verdant assignments. It creates no additional population writer, weather clock, audio mixer, save format or release authority.

| Existing responsibility | Hanami contribution and dependency |
| --- | --- |
| Terra, Living Landscape, Confluence and Odyssey | Find support, wet boundaries, real flow, settlement choices, uninterrupted approaches and a return route. Reuse existing terrain and water queries. |
| V5 Ecoregions, V2 Arbor, V3 Biosphere | Provide community influences, tree forms and real shed points. Resolve proposed vegetation once in the existing placement order. |
| V6 Relics and V4 Aesthetica | Supply supported fallen wood, material response, damp margins, organic deposits and local contact detail. |
| V7 Zephyr, Radiance and Wilds | Zephyr handles visible airborne and floating litter. Radiance handles transmission, exposure, fine light and motion clarity. Wilds owns interactive animals. |
| Current settings, time, audio and save owners | Share world rules and season, expose local presentation choices, route sound and retain meaningful changes. Proposed future systems can adopt those interfaces as they arrive. |
| [Quartermaster](https://github.com/Kgray44/The-Unwritten-Lands/pull/100), [Artisan](https://github.com/Kgray44/The-Unwritten-Lands/pull/102) and [Homestead](../40-HOMESTEAD.md) | Keep one item history, resource transaction and construction record. A decorative fleck cannot create a sellable item. |
| Core, Fidelity and Optimization | Admit actual shared changes. Check the same route and revision for appearance and cost independently. Core owns shared activation, native asset coordination, packaging and publication. |

Carry world and recipe identity, terrain and water revisions, accepted stand, source asset and profile versions, edits, weather time, units and validity through existing interfaces. Sample regional suitability before placement and shelter after it. Revalidate contacts on terrain or water changes. Reject stale results. Keep native presets editable and previous worlds readable. Use a separately versioned fresh world for changed placement rules. Old tree IDs, removed trees, builds and saved positions remain protected.

## A repeatable review

1. **Lock the comparison.** Record revision, actual entry, control bindings, world identity privately, route, views, weather samples, time, display mode, internal and output resolution, quality and frame generation state. Keep one matched control without the new effects. Use a separate untouched route as a holdout.
2. **Walk it.** Travel both directions in first and third person. Stop for 30–60 seconds beneath the tree and at the water. Look down, look up, cross the bank, turn into the sun and leave the path. Record what a player recognizes with place names hidden. Keep failed crossings and dull stretches in the notes.
3. **Challenge the illusion.** Disable airborne particles. The grove must still read through branch habit, foliage, terrain, sound and deposits. Restore particles and compare a sheltered corner with an exposed gap. Try an empty winter crown, a removed parent, dry rock beside water and a roof in rain. Confirm reduced motion preserves the same physical world.
4. **Exercise continuity.** Revisit after a save and cold restart, reverse tile load order and move an origin where supported. Interrupt loading, teleport away in a test environment and exhaust the effect pool. No delayed storm on return, floating deposits, stale callbacks or unbounded growth. A missing asset should preserve safe contact and report a fallback.
5. **Separate viewpoints.** Compare two clients with different detail settings when available. Match event phase, edited trees, resources, craft history, water and collisions. Permit different decorative petals. Test an observer joining mid-event. Report solo, local multiplayer and internet coverage separately.
6. **Record the verdict.** Use PASS, FAIL, NOT RUN or OWNER ACCEPTED LIMITATION per check. Distinguish isolated study, editor, integrated route, ordinary Windows package, performance, accessibility and human visual approval. State the most important missing observation and the next playable step. Update [the project row](../PROJECTS.md) when evidence changes.

## Performance and fallback

Use the [Verdant target](../54-VERDANT-II.md) of 60 FPS on the RTX 5070 Laptop GPU as a starting goal for the entire frame, about 16.7 ms. Measure total frame, game thread, render thread and GPU times separately. Report median, p95, p99, large hitches, resident memory, transient peak, overdraw, active sources, requests, admissions, drops, contact probes and teardown. Include time spent crossing a streaming edge. Separate capture sessions from timing runs.

Compare the same route with the layer off, ordinary breeze, peak Blossomfall and peak over reflective water. Repeat with rapid turns and a second view where available. Preserve the cost of the underlying forest in the report. Count and GPU cost can diverge dramatically when a few large translucent petals cross the lens.

If budget is exceeded, retain the route and real contacts. Reduce distant layers, expensive overlaps, secondary motion and probe frequency in that order as an initial experiment. Check for popping and thinning in the nearest useful view. Keep an expensive cinematic study opt-in until measured. Disable the affected presentation layer independently if needed. The earlier working world must still load.

**First handoff.** Supply the actual route to the leaning cherry, a matched off-path comparison at the roots, an upward view, a short moving sequence from shade to water and a frame-time comparison. Report anything simulated with fixed inputs. A private beauty shot can guide art direction, but only a tested ordinary entry earns a playable label.
