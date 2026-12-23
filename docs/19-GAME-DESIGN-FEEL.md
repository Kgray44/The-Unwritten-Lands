# 19 · Game design and feel — a place worth inhabiting

> **[At the helm](107-UNDER-SAIL-HELM.md)** gives a first-time sailor a prepared boat and one-action departure. The same crossing supports manual sheets, hiking and voluntary crew roles. Measure first departure and handling separately.

> [Wayfinder III · Ink & Earth](82-WAYFINDER-III-INK-AND-EARTH.md) guides presentation and interaction. Keep [Wayfinder II](53-WAYFINDER-II.md) functional requirements. Design original cinematic naturalism and purpose-built native game interactions, not universal text-row menus. Preserve world-first calm, actual gameplay, user agency, accessibility and independent delivery. Visual/interaction/immersion and owner acceptance are separate from functional tests.

> [The First Expedition](35-FIRST-EXPEDITION.md) · 18 December 2026 · Make a first outing worth remembering. The explorer can choose clothes, notice animals, record a place, share a rest, build, experiment and paddle at their own pace. Keep these activities optional.

Status: owner-requested design direction, 2026-12-16. This is a target, not a claim of implemented features. Read [vision](00-VISION.md), [player/network](04-PLAYER-NETWORK.md), [Embodiment](20-EMBODIMENT.md), [Wayfinder](21-WAYFINDER.md) and [parallel delivery](22-PLAYER-EXPERIENCE-DELIVERY.md). Existing implementation contract and owner decisions remain binding.

## The experience

A world not yet discovered. A story not yet written. Players should feel that they are visiting a real place together, not clearing a checklist. The world is the main attraction, the character is a physical inhabitant, and the interface helps the player notice, understand and remember what matters. Grounded cinematic realism, independent exploration, optional engineering, shared memories, and an unknown world are the identity. Do not copy any influence's art, UI, characters, maps, sounds or proprietary systems.

The emotional arc: arrive with curiosity, notice something distant, choose to investigate, encounter an unexpected landscape or change in weather, decide what to do, and optionally record or share it. A sunset walk, a photograph, a working waterwheel and a difficult expedition should all be legitimate reasons to play. No obligatory combat, hunger, romance, timed quests or grind. Optional challenge may arrive later, without turning peaceful exploration into a failure state.

## What makes a return worthwhile

[Project Headway](Headway/README.md) adopts natural progression with optional discovery and teaching. Someone with the tools and understanding can invent immediately. A found drawing earns its place by explaining a technique or saving work. Test the same mechanism with identical inputs before and after finding the plan. Keep the result physically consistent.

Protect [three evenings](Headway/Playtests.md#the-three-evenings) equally. Power a workshop, change the curtains, or sit together listening to rain. The last can succeed with no new entries. Reject compulsory grind, attendance rewards, skill decay during absence, arbitrary equipment ranks and mandatory boss encounters. Use [the full boundaries](Headway/README.md#green-lights-and-hard-limits) when proposing rewards.

## Feel principles

Apply [The Art of Effortless Realism](114-EFFORTLESS-REALISM.md) across activities. Review the first encounter, assisted repeat and specialist takeover against the same physical outcome. Measure forced administration separately from chosen time in the world using the [field trials](122-QUARTERMASTER-PLAYTESTS.md).

| Principle | Player experience | Implementation consequence |
|---|---|---|
| Agency first | I can stop, look, wander, turn around | Responsive input; no forced objectives or cinematic locks |
| Physical continuity | Body, ground, wind and water belong together | Share environment queries and clocks; coherent scale, collision and animation |
| Quiet attention | I see the view, not a dashboard | Contextual HUD; clean-view and accessible alternatives |
| Discovery is earned | I do not already know the entire world | Hidden seeds by default; revealed geography and recorded discoveries |
| Companionship without obligation | A friend can share the moment | Local cameras/settings; authoritative shared actions; consent for paired gestures |
| Instruments reveal truth | Readings help me understand the world | Use actual simulation values; label estimates and unavailable data |
| Respect for time | Continue returns me somewhere meaningful | Explicit save/continue state, safe loading and understandable recovery |

Controls should communicate weight visually without making intent sluggish. Use motion that starts promptly, smooths transitions without swallowing input, and never creates unnecessary camera discomfort. Physical reactions should be proportionate rather than exaggerated. Avoid incessant shake, excessive motion blur, chromatic gimmicks, heavy vignette, slow menus, permanent waypoints and loud reward effects. Offer reduced motion, adjustable field of view, and immediate menu response.

## Core loops and horizons

**Now:** launch/continue/new journey; walk, sprint, jump, switch perspective, inspect, explore dry land and shallow coast, enjoy changing weather, save and photograph; local co-op where supported. Existing limitations remain visible. No requirement for a new inventory, online service, streaming world or character creator before these work.

**Next:** meaningful physical presence, accessible native menus, personal settings, journey management, journal/photography, field instruments and simple social presence. Exploration history should be based on actual visited space and player actions. A journal page may be a design prototype but must not pretend to contain functioning systems.

**Later:** map revelation, hand-authored and generated landmarks, shelter, gathering, building, engineering, travel by boat, optional ecology/risk, settlements, consent-based interactions. A meaningful home may accumulate photographs and practical machines. A functional windmill or sailing instrument should use environmental state instead of arbitrary stats. Engineering may be sophisticated but must remain optional and approachable. No premature decisions on lore, era, monetization, classes, economy or combat.

## Art direction and sensory language

Natural scale, weathered surfaces, uneven edges, believable material response, atmospheric depth, differentiated vegetation, quiet environmental audio. The explorer wears practical, timeless clothing; no compulsory fantasy armor or modern tactical uniform. The UI takes inspiration from cartography, expedition journals and finely made instruments: restrained brass/ink/glass accents, typography with excellent contrast, subtle ornament, not a steampunk cockpit or a pile of brown panels. Distinguish aesthetic material treatments from actual UI readability. Original/licensed assets only; public Git excludes restricted source assets and personal data.

Five Faces is a comparison route, not five separate worlds: Morning Stillness, Golden Coast, Passing Squall, Ocean Tempest and Moonlit Waters. Use all five to evaluate player silhouette, skin and textile response, readable focus/menus, exposure transitions, rain/wind behavior, quiet views and performance. Never bake a different character or UI palette into each face. The host owns shared weather; local presentation remains local.

## Experience acceptance

At every integrated milestone run a repeatable ordinary walk and the relevant Five Faces comparison where resources permit. Check from launch to arrival, movement, camera switches, stopping to admire the view, returning to menus/settings, saving and resuming. Include mouse/keyboard and controller where supported; a two-player run checks independent views/menus and shared world state. Mark actual coverage PASS/FAIL/NOT RUN. Visual approval requires looking at motion, not merely proving parameters are set. Capture no personal information, hidden seed or unnecessary debug in normal player screenshots.

Record time-to-first-input, input-to-motion behavior where measurable, camera collision, animation defects, visual readability, navigation failures, frame pacing and user feedback. Compare like-for-like, separate packaging and local/remote network evidence. Human acceptance remains separate from automation. Protect the last verified playable build. Stop the release only for regressions affecting its scope; do not hold unrelated world progress for aspirational polish.

## Decision boundaries

The three roles and scoped tracks in guides 22 and 30 own incremental delivery. The owner may revise the visual identity and feature order. Prefer reversible native Unreal assets, settings and focused patches. Do not silently change saved world identity, movement authority, normal gameplay rules, storage constraints or asset licensing. Do not claim any future feature as implemented without evidence.

## First gameplay priority (2026-12-17)
The owner prioritizes [The Art of Discovery](30-ART-OF-DISCOVERY.md): physical photography and natural first/third-person view as the first new meaningful activity. The camera is available without grinding, the world remains live, and pictures become private personal memories through the existing journal. At that date full identity/wardrobe, ambient wildlife, construction and engineering were deferred; the later 18 December First Expedition authorizes them in parallel.

## 2026-12-18 · Tangible playable progress

Playtest experience is the design review: a player can walk, stop, admire, sit where supported, observe weather/water, photograph, review memories and continue without hunting developer controls. Refine human body, perspective, sound, interface, smoothness and physical world as one experience; verify actual observable actions from normal input. Quiet controls and optional consent-based companionship take precedence over new grind systems. Start the newly authorized features including canoe and mechanical systems in independently qualified increments; none becomes a mandatory activity. [Guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md) governs the shared definition of meaningful progress.

## 2026-12-18 · The First Expedition expansion (current scope)

The First Expedition experience ([guide 35](35-FIRST-EXPEDITION.md)) connects place discovery, map/photo/journal, instruments, voluntary physical interactions, realistic character customization and clothing, peaceful wildlife, campsite/home, working engineering devices, and canoe/sailing. All new workstreams now active; optional features, no mandatory survival/combat/crafting grind. Quiet, physically legible, accessible native controls. Preserve observed behavior and owner-personal memories via consent/privacy.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Creative engineering should be emergent: individual gears, shafts, ropes, pulleys, pipes, wires and power sources can be combined into original inventions; assisted or completely free placement, meaningful imperfect assembly and accessible diagnostics. Never force crafting grind, arbitrary snap-only rules or opaque prefab-only placement.

## 2026-12-18 · Project Verdant (current owner priority)

[Verdant](46-VERDANT.md) raises environmental realism to immediate priority: exploration through plausible geology, lush but ecologically appropriate vegetation, rich ground-level material detail, varied natural horizons and unforced discoveries. Original world, not a specific commercial landscape copy. Achieve beauty alongside existing controls/photography/water/gameplay. Reference valley and ordinary route evidence per [51](51-VERDANT-QUALIFICATION.md).

## A legible pull

[Project Tether](64-TETHER-GAMEPLAY.md) lets the player judge a catch by the hook seating, slack disappearing, the brake engaging and the body taking weight. Favor responsive misses and voluntary release. Give the player room to look back at the river while suspended. Use natural geometry, restrained feedback and a walking alternative. Never require grappling to enjoy ordinary exploration.

## Earn the descent

In [Kestrel](95-KESTREL.md), let someone climb for the view and then choose a way home. Preserve the quiet step into space, the moment the canvas fills and the change from air noise to boots in grass. Give the pilot enough control to miss a landing and choose another. A hop on level ground should still feel like a hop. Compare the same wing from both heights with ordinary controls and a clean screen.

## The moment worth keeping

For [Artisan](124-ARTISAN-EFFORTLESS-CRAFT.md), keep the choice of which branch to preserve, the sound of release and the first stroke. Let one intention handle routine cuts, fittings and sorting. A precise intervention earns its place through a visible effect. Compare assisted and manual results on the same material and include search, hauling and recovery in [the clock](134-ARTISAN-PLAYTESTS.md).
