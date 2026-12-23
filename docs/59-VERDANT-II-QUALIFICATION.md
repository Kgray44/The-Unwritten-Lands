# 59 · Verdant II qualification · V06–V15

[Charter](54-VERDANT-II.md) · [Original V01–V05](51-VERDANT-QUALIFICATION.md) · [Integration](58-VERDANT-II-INTEGRATION.md) · [Performance](26-PERFORMANCE-QUALIFICATION.md) · [Player report](34-TANGIBLE-PLAYABLE-PROGRESS.md)

Keep V01 mountain overlook, V02 dense forest, V03 riverbank/ford, V04 meadow and V05 forest floor/cliff. V1–V7 identify owners. Two-digit V01–V15 identify scenes. The scenarios below are test specifications. A missing scene remains untested and cannot be represented as shipped.

> **Closure measurement.** Use [80](80-FOREST-QUALIFICATION.md#measure-stand-sky-and-sight-independently) to interpret the current ranges. Sample the visible upper hemisphere at standing height. Keep foliage and branches distinct from trunks, rock and unknowns. Report sky, directional sunlight and eye-level sight separately on and off the path.

## Field routes

| ID | Action and evidence | Fail or investigate |
| --- | --- | --- |
| V06 · Old growth | Walk past a dominant trunk, stop, look straight up, turn and walk back. Capture crown gaps, protected ground and layered silhouettes | Repeated spires, crown holes, identical bases, distant layers vanishing |
| V07 · Regeneration | Enter a dense young patch, sprint, turn 180°, back out, change perspective and revisit | Waist-high voids, impassable uniform wall, late saplings or camera clipping |
| V08 · Windthrow | Circle a trunk at both ends, inspect underside, plate, pit and decay, leave and reload | Unsupported log, floating roots, detached debris or changed physical ID |
| V09 · Damp floor | Inspect a shaded square metre, move obliquely into sunlight and compare wet and dry states | Uniform painted mat, exposed seams, scale jumps or plastic glare |
| V10 · Shelter | Follow an animal toward cover, observe a full entrance, shelter and exit, return from another angle | Animal disappears at an unchecked hole, clips through wood or loses identity |
| V11 · Meadow | Hold still for 30–60 s in calm and gusts then cross into shade. Record motion and listen | Screen-locked particles, constant emission, wrong season or missing source |
| V12 · After rain | Watch one occupied crown and an exposed control before, during and after rain. Brush the shrub | Drips from empty air, dust in saturated ground, perpetual spray or doubled sound |
| V13 · Stream edge | Follow dry bench to flood line and gravel. Cross a proven ford and reverse. Test any physical log separately | Plants in fast water, debris moving uphill, inaccessible bank or obstruction |
| V14 · Treeline | Climb from sheltered wood to exposed ridge, turn back toward the valley and compare silhouettes | Sharp biome stripe, uniformly barren slopes or mature woodland on every crest |
| V15 · Continuous walk | Walk stream margin, forest interior, young or mossy pocket, opening and upland without teleporting. Repeat a disjoint holdout and reverse viable links | Missing transition, repeated scenery, invalid footing or a jump between staged shots |

### Controls and visual judgment

- Freeze candidate and baseline, destination, seed, terrain and forest versions, edits, route, camera, FOV, exposure, sun, wind, weather, preset and machine. Compare neutral noon or overcast first. Use the Five Faces where relevant. Explicitly label altered geography or population and isolate material or form changes on fixed anchors where possible.
- **Random square metre.** Preselect off-route coordinates from signed eligible terrain before looking at images. Keep empty and rejected samples. Record why an inaccessible point was rejected. Capture eye level, down, low oblique and overhead. Compare a second seed when claiming generality.
- **Look up and get lost.** At standing height distinguish visible sky, foliage and terrain occlusion. Keep the same lens and angular mask. Compare overhead gaps with actual walking sightlines in several directions. A crown radius cannot prove closure. Apply [the 21 December bands](78-LIVING-CANOPY.md#creative-targets-and-five-deliveries). Report the widest connected opening in the same angular mask and label hemisphere results separately. Explore 5–20 m sightlines in dense pockets. Keep natural clearings and safe navigation. These are tuning hypotheses.
- **Blind recognition.** Hide names and HUD. Shuffle stills and short walks from different regions under comparable light. Record guesses, confidence and cues such as species, age, floor and sound. Include confusion between Wildwood and Ridge. Self-review and the owner's judgment are separate.
- **History and silence.** Find plausible cause and consequence away from the showcase. Observe 30–60 seconds undisturbed. Check relative wind, wildlife, sound, quiet intervals and effects before intervening. Check player contact separately.
- **Consistency.** Repeat after leaving and restoring, reverse patch order, cancel a load, test edited rights and an earlier save. For shared changes compare two observers at different settings and distances. Check trunks, supports, shelter IDs, water access and collisions. Solo testing cannot establish network behavior.

For V06 pair a measured explorer with an entire rooted tree and a [matched stand comparison](80-FOREST-QUALIFICATION.md#compare-tree-size-before-lighting). Return cohort heights and crown widths, scale ratios, closure spread, largest connected sky patch, continuous shelter length and the first visible failure. Use V07 for low screening, V08 for the opening after loss, V09 for ground light and V15 for an unfamiliar region.

## Forest comparison

The [December field report](VERDANT-PROGRESS.md) motivates a more enclosed mature forest and a dense regeneration pocket beside a natural opening. Retain the original measurements as baselines. Static ray estimates and photographed canopy gaps answer different questions.

1. **Choose the sample before tuning.** Retain independently selected dense and open stations, off-route square metres and a disjoint walk. Include ordinary and difficult sites, not just the strongest examples. Freeze the route and preset for each pair. Keep blocked stations in the denominator with a reason. Never place foliage using a review camera.
2. **Separate the causes.** Compare the admitted stand, wider or fuller crowns on fixed supported anchors, a different arrangement of unchanged forms and a combined candidate. Log any changed terrain, population or weather and label comparisons that cannot isolate one variable. Recheck actual packed transforms and support before accepting narrow clearances.
3. **Measure useful enclosure.** Record visible sky and overhead foliage separately from terrain. At eye heights 1.25, 1.58 and 1.90 m, compare the first obstruction by direction within 20 m. Split close screening below 5 m from useful 5–20 m cover. Flag stations newly inside a crown sweep or within 1.4 m of a new centre. Report counts, mean and median gains, losses and open controls. Verify the rendered walk with grass, understory, trunks, rocks, wind, light and all active detail tiers.
4. **Judge the trade.** Compare visible foliage area and sustained cover with added geometry by tier, displaced ground plants, overdraw, shadow work, GPU and total frame tails. Report costs and gains side by side. Hold a high-cost candidate with weak average benefit for rework. Favor spreading crowns or connected brush if they achieve equal enclosure with lower cost. Do not conceal gaps with fog, global exposure or arbitrary thinning.
5. **Check identity without cues.** Hide labels and obvious starting landmarks. Use an unfamiliar route and independent observer where available. Score shuffled visuals, audio alone and then the complete walk. Record recognition and confidence for each, including confusion. A reviewer who knows the scene is a disclosed familiar control. Muted runs establish no listening verdict.

### Entry and return

Use one time origin per travel request. Record destination, requested and actual world, forest version, first accepted input, first movement, worker start and finish, admission, collision ready, registration, uploads, first visible and fully visible layers. Measure residual delay after input and record visible pop-in. Never equate registration with display. Separate critical path from work overlapped on other threads.

Compare each of Wildwood, High Corrie and Ridge on a new visit, return and rapid cancellation. Verify late work cannot attach to the wrong visit. Keep the previous save population and unaffected routes intact. Report total time to a usable view alongside the longest frame and steady traversal. Investigate the Windows 138 frame tails before attributing cost to any single subsystem. Repeat only where changed inputs or missing coverage justify it.

## Lantern Hollow comparison

Apply [guide 135](135-LANTERN-HOLLOW.md#acceptance-on-the-same-walk) across V01–V15 and later locations. Keep the original control, a matched asset candidate and a separately identified private visual reference. Include at least one unscripted detour, a reverse walk, near-ground inspection, stream-in and return. Report visible stock substitutions, physical parity, preset costs and owner assessment separately in the existing return.

## Performance and promotion

Use existing O00–O11. Start with projected size and these experimental distance bands. Preserve readable silhouettes, smooth transitions and physical state at every distance.

| Distance | Candidate realization |
| --- | --- |
| 0–5 m | Contact, curled debris, fine surface relief and nearby motion |
| 5–20 m | Dense brush, shrubs, small wildlife and source-bound effects |
| 20–60 m | Layered forest, clustered ground cover and selective animation |
| 60–200 m | Simplified understory, persistent canopy, economical shadows |
| 200–1,000 m | Canopy groups, landforms and large transitions |
| Beyond 1 km | Regional silhouettes, atmospheric separation and horizon continuity |

Collect traversal timing separately from screenshot capture. Include cold entry, return, readiness and worst hitch alongside steady movement. Record resolution rendered and displayed, upscaler, frame generation, sample counts, hardware, power, quality and test method. Measure game and render threads, GPU, total frame median/p95/p99 and worst, memory/VRAM, streaming, uploads, generation, overdraw, shadow and particle costs where available. Do not sum parallel thread timings. Compare against an agreed preset budget. The 60 FPS target gives nominal 16.67 ms on the RTX 5070 Laptop GPU. A 720p editor hold cannot establish native 2560 × 1600 performance.

### Copy into the existing return

| Evidence | Fill with actual result |
| --- | --- |
| Identity | Branch, base, head, asset revisions, world, recipe, forest, visit and save state |
| Scope | Scene, controls, expected player change, actual visibility, source and fallback |
| Capture | Matched paths, route, durations, camera, weather, blind results and failures |
| Timing | Settings, samples, tails, arrival and return, memory, tradeoff and missing counters |
| Independent verdicts | Isolated, editor, integrated, Windows smoke, multiplayer, visual review and owner acceptance |
| Decision | PASS, FAIL, NOT RUN or explicitly OWNER ACCEPTED LIMITATION for each relevant verdict. Include blocker, rollback and resume trigger |

Publish qualified increments independently. Report verified build, controls, location, observable change and limitations under **WHAT YOU WILL NOTICE IN THE GAME**. Preserve the last working build.
