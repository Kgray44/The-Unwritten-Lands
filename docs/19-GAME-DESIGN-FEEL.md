# 19 · Game design and feel — a place worth inhabiting

Status: owner-requested design direction, 2026-12-16. This is a target, not a claim of implemented features. Read [vision](00-VISION.md), [player/network](04-PLAYER-NETWORK.md), [Embodiment](20-EMBODIMENT.md), [Wayfinder](21-WAYFINDER.md) and [parallel delivery](22-PLAYER-EXPERIENCE-DELIVERY.md). Existing implementation contract and owner decisions remain binding.

## The experience

A world not yet discovered. A story not yet written. Players should feel that they are visiting a real place together, not clearing a checklist. The world is the main attraction, the character is a physical inhabitant, and the interface helps the player notice, understand and remember what matters. Grounded cinematic realism, independent exploration, optional engineering, shared memories, and an unknown world are the identity. Do not copy any influence's art, UI, characters, maps, sounds or proprietary systems.

The emotional arc: arrive with curiosity, notice something distant, choose to investigate, encounter an unexpected landscape or change in weather, decide what to do, and optionally record or share it. A sunset walk, a photograph, a working waterwheel and a difficult expedition should all be legitimate reasons to play. No obligatory combat, hunger, romance, timed quests or grind. Optional challenge may arrive later, without turning peaceful exploration into a failure state.

## Feel principles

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

## Physics-based water engineering — optional, future gameplay

[Confluence](30-CONFLUENCE.md) defines the physical water foundations. Engineering is an optional creative pursuit and a reason to explore, not a mandatory technology tree. The world offers real opportunities: a ravine has usable head, a broad slow river may carry significant discharge, a sheltered cove offers boat access, and rainfall or a downstream obstruction changes what is possible.

**Discover → survey → design → build → observe → refine.** Walk the land, measure elevations, depths, current and discharge with accessible instruments, compare sites, sketch a route, place a modular structure and watch water actually respond. Wayfinder may show a simple available head/flow/power estimate and optional flow arrows; advanced players can inspect cross sections, stage, flow balance, losses, shaft speed and load. Clearly label estimates, actual simulation outputs and unavailable values. No permanent HUD or exposed private seed.

| Future activity | Meaningful physical outcome |
|---|---|
| Divert a stream into a hand-built channel or aqueduct | Route water within available head; deliver finite discharge to a garden, settlement or machine |
| Build a dam, reservoir, sluice or spillway | Store water, raise upstream stage, control releases and overflow |
| Construct culverts and penstocks | Convey water through terrain or to a lower machine using appropriate open-channel or pressurized models |
| Irrigate fields or split a water supply | Allocate finite water among branches; downstream users see the effects |
| Install a waterwheel or turbine | Convert available flow and head (or calibrated kinetic extraction for current-driven wheels) into bounded mechanical power |
| Connect shafts, gears, pumps and generators | Transmit torque/speed, lift water at an energy cost, or supply electrical loads; losses and capacity matter |
| Restore a ruined mill or develop a shared home | Discover infrastructure and make it useful; keep a persistent record of player work |

No automatic power merely because a machine touches a water material. Usable hydraulic power is approximately rho*g*Q*H*eta, with model-appropriate head, flow and efficiency. A machine with insufficient head/flow or excessive load slows or cannot meet demand. An undershot wheel need not be treated as an ideal head turbine. Closing a gate can cause storage/backwater and reduce downstream supply; pumps consume energy, reservoirs empty and outlets share available water. Keep models internally consistent but accessible, not certified engineering software.

Support premade assemblies and clear placement previews for casual players, with optional detailed construction/instrumentation for enthusiasts. Show predicted direction, blocked paths, plausible level changes and estimated capacity before committing edits. Offer understandable feedback for dry channels, leaks/overflow, reversed flow, insufficient head and overload; avoid mandatory upkeep or punishing timers. Structural safety/failure, erosion and flooding gameplay are later decisions, not permission for destructive world changes. Persist shared structures and water state with ownership, co-op permissions, preview/confirmation and undo or repair where appropriate. Upstream and downstream players share physical outcomes even out of view. Visual presets cannot change production or construction feasibility.

Example future journey: two explorers survey a hillside spring, route a gravity aqueduct to their home, construct a controlled storage pond and run water through a wheel to power a workshop. They observe changes after rain, tune a gate, and later choose to connect a generator or pump. They can also simply picnic beside the stream; engineering is never required.

**Scope boundary:** Confluence C7 prepares interfaces and controlled fixtures now. Full building tools, inventories, crafting, structural failure, economy, power grids, advanced pressurized machinery, agriculture and boat gameplay remain future scoped increments. The first engineering slice should be one small comprehensible mechanism or controlled channel connected to authoritative water, not an entire industrial simulator.

## Art direction and sensory language

Natural scale, weathered surfaces, uneven edges, believable material response, atmospheric depth, differentiated vegetation, quiet environmental audio. The explorer wears practical, timeless clothing; no compulsory fantasy armor or modern tactical uniform. The UI takes inspiration from cartography, expedition journals and finely made instruments: restrained brass/ink/glass accents, typography with excellent contrast, subtle ornament, not a steampunk cockpit or a pile of brown panels. Distinguish aesthetic material treatments from actual UI readability. Original/licensed assets only; public Git excludes restricted source assets and personal data.

Five Faces is a comparison route, not five separate worlds: Morning Stillness, Golden Coast, Passing Squall, Ocean Tempest and Moonlit Waters. Use all five to evaluate player silhouette, skin and textile response, readable focus/menus, exposure transitions, rain/wind behavior, quiet views and performance. Never bake a different character or UI palette into each face. The host owns shared weather; local presentation remains local.

## Experience acceptance

At every integrated milestone run a repeatable ordinary walk and the relevant Five Faces comparison where resources permit. Check from launch to arrival, movement, camera switches, stopping to admire the view, returning to menus/settings, saving and resuming. Include mouse/keyboard and controller where supported; a two-player run checks independent views/menus and shared world state. Mark actual coverage PASS/FAIL/NOT RUN. Visual approval requires looking at motion, not merely proving parameters are set. Capture no personal information, hidden seed or unnecessary debug in normal player screenshots.

Record time-to-first-input, input-to-motion behavior where measurable, camera collision, animation defects, visual readability, navigation failures, frame pacing and user feedback. Compare like-for-like, separate packaging and local/remote network evidence. Human acceptance remains separate from automation. Protect the last verified playable build. Stop the release only for regressions affecting its scope; do not hold unrelated world progress for aspirational polish.

## Decision boundaries

The three roles and two additional tracks in guide 22 own incremental delivery. The owner may revise the visual identity and feature order. Prefer reversible native Unreal assets, settings and focused patches. Do not silently change saved world identity, movement authority, normal gameplay rules, storage constraints or asset licensing. Do not claim any future feature as implemented without evidence.
