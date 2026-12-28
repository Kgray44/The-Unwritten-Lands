# Roadmap and parallel execution

[How the systems work together](SYSTEMS.md) · [Evidence and milestones](PROJECTS.md) · [Shared playtests](SHARED-PLAYTESTS.md)

Treat dates, launch prompts and release numbers below as planning history. Use the tracker for current evidence. Promote independent work through Core as each relevant test passes.

## Shared waypoints

A waypoint brings several projects together in one playable outing. The [tracker](PROJECTS.md#first-outings) records the evidence. Each project can ship useful work along the way.

| Waypoint | Shared goal | First test |
| --- | --- | --- |
| [01 · The First Homestead](Waypoints/01-The-First-Homestead.md) | Two players discover a ruined watermill in a cherry valley, make it their home and return together the following morning. | [Deliver one beam, repair the mill and rejoin after a cold restart.](Waypoints/01-The-First-Homestead.md#start-with-one-repaired-beam) |

## Project Aether · 27 December 2026

[The twelve proposed phases](Aether/README.md#delivery-sequence) begin with an unchanged Natural world and a metered source. [First Light](Aether/First-Light.md) brings one handmade staff and a lasting lantern to Willowbend. Player-authored patterns, shared wind, material changes, a cooperative lift, machines and a restored observatory build toward larger experiments. [Qualification](Aether/Qualification.md) keeps each result separate. These designs leave the first waypoint, Foundry queue and active delivery order intact.

## Related project priorities

**[Architect](Architect/Roadmap.md)** starts with the existing Waypoint 01 beam and extends through editable rooms, hand-cut joints, building services and [Willowbend](Architect/Willowbend.md). [Atelier](Atelier/README.md) tests designs in a separate world. A plan can travel home without importing experimental state. Both sequences describe future work.

> **[Under Sail](106-DRIFTWOOD-II.md)** extends Driftwood from the sailing canoe to a two-sail daysailer. Aim for a solo departure, real tack and safe return before the [wooded island voyage](113-UNDER-SAIL-FIRST-VOYAGE.md).

> **21 December 2026 · Current forest priority.** Retain motion checks. Deliver [one towering, multilayered spruce interior](78-LIVING-CANOPY.md#creative-targets-and-five-deliveries) and [a clearer approach](77-RADIANCE-III.md) independently, then together. Follow with mixed woodland, regeneration, edge and valley. [Current prompts](81-FOREST-ADDENDA.md) reuse the existing owners.

> **Project Radiance · 19 December 2026.** [One implementation lead](73-RADIANCE-INTEGRATION.md) coordinates three workstreams. First repair demonstrated motion defects. Follow with highlight recovery, valley and woodland light shafts, atmospheric particles, SDR and native HDR, then surface refinements. [Delivery order](69-RADIANCE.md) · [Original launch](75-RADIANCE-LAUNCH.md). Continue independently useful world and gameplay releases.

> [Wayfinder III · Ink & Earth](82-WAYFINDER-III-INK-AND-EARTH.md) sets the visual identity and interaction priorities for every player surface. Preserve [Wayfinder II](53-WAYFINDER-II.md) functionality, accessibility, privacy and acceptance tests.

> [The First Expedition](35-FIRST-EXPEDITION.md) · 18 December 2026 · The six-track and postponement entries below are historical. Seven more tracks are active. Aim for a discoverable landscape, a recorded outing, a fitted outfit, wildlife, a small camp, a working device and a paddled crossing. Release each usable increment independently.

## Founding estimates · historical

Dates below are rough cumulative engineering elapsed targets from an actual local implementation start, assuming installed compatible UE5, available template and usable SDK, licensed assets ready, no severe hardware/storage issues. Not measured Astra performance, deadline or promise. Agent speed cannot remove shader compilation, cook, downloads, human visual review or integration. Re-estimate after P0 and first cook.

| Checkpoint | Optimistic cumulative | Planning range | Result |
|---|---:|---:|---|
| P0 First Breath | 10–20 min | 15–60 min | PIE template movement |
| P1 dual cameras | 30–45 min | 30–90 min | same pawn view switch |
| P1 First Horizon | 1 h | 1–3 h | seeded finite terrain with collision |
| P2/P4 First Forest/Light | 2 h | 2–5 h | coherent materials, trees, sky |
| P3 First Shore | 2–3 h | 2–6 h | animated coast/ocean, simple waves |
| P5/P7 First World/Sunset | 4 h | 4–10 h | new/continue, attractive integrated environment |
| first Windows package | 1–2 h minimal | 1–4 h minimal / 4–10 h polished | executable + complete cooked content |
| P6 local co-op proof | 2 h | 2–8 h or longer | local listen server/test; not a gate |
| W1 water polish | same day | 1–3 days | better foam, reflections, shoreline, waves |
| W2 FFT prototype | 1–2 days | 2–7 days | experimental spectral ocean, not production |
| larger streamed world | several days | 1–3 weeks | chunking, persistence, coherent biomes |

Ranges overlap, not additive, and depend strongly on actual setup. First evening goal: play a seeded coastal world with both cameras, basic water, forest and good lighting; packaged if practical. If first boot or toolchain blocked, deliver earliest verified fallback and fix blocker. A polished commercial-scale game is months/years of iterative work, not a same-week promise.

## Parallel work allocation

Launch the [Genesis Core mission](18-REFINEMENT-MISSIONS.md). Core delegates both refinement roles as subagents, rather than asking the owner to maintain separate conversations. Core implements and integrates gameplay, world generation, controls, persistence and co-op. Fidelity owns environmental art and motion. Optimization owns measurement and efficiency. Coordinate ownership of every shared asset through the [assignment record](12-CONTINUOUS-DEVELOPMENT.md).

Each release below is a sequence of small playable changes. Queue each useful checkpoint independently through [background packaging](16-BUILD-PIPELINE.md). Windows delivery estimates describe worker time and can overlap development. Begin wind and interaction tests when the first consumers exist. Apply both refinement passes throughout, including to early prototypes.

## Original player-experience milestones

**Future design · [Project Quartermaster](115-QUARTERMASTER.md).** Q01–Q06 cover possessions, field equipment, the ledger, material processing, cargo and supply networks. Start with [First Delivery](122-QUARTERMASTER-PLAYTESTS.md) on a stable bank. Gate valuable vessel cargo on recovery. Preserve independent travel and creative building. This roadmap entry does not launch work or change release order.

The original eight pairs below trace the foundation. [Embodiment](20-EMBODIMENT.md) now includes E09–E14 alongside [Traverse](Traverse/README.md) and [Touchstone](Touchstone/README.md). The interface follows [guide 82](82-WAYFINDER-III-INK-AND-EARTH.md).

| Character | Interface |
|---|---|
| E01 Physical Presence | I01 The Front Door |
| E02 Natural Motion | I02 Quiet Interface |
| E03 Embodied Perspective | I03 Personal Settings |
| E04 Uneven Ground | I04 Journey Management |
| E05 The Wanderer | I05 Explorer's Journal |
| E06 Weathered Clothing | I06 Environmental Instruments |
| E07 Equipment and Expression | I07 Through the Lens |
| E08 Shared Presence | I08 Journey Together |

## Parallel optimization milestones
Run [O00–O11](24-OPTIMIZATION-CAMPAIGN.md) alongside world and player experience. Start Performance Observatory, Canopy, Resource Governor and Qualification together as capacity allows; then Living Horizon, Atmosphere, Ocean, Environmental Motion, Character & Interface, Adaptive Fidelity and Seamless Arrival according to measured costs and Core grants. [Architecture](25-PERFORMANCE-ARCHITECTURE.md) and [B01–B16 qualification](26-PERFORMANCE-QUALIFICATION.md) govern experiments; these are not completion claims. Core alone publishes.

The [Living Lens](27-LIVING-LENS.md) coordinates streaming, view relevance, prediction, culling, simulation LOD, adaptive quality, multiplayer interest and residency. [O11.0–O11.11](29-LIVING-LENS-QUALIFICATION.md) deliver incrementally alongside existing missions, starting with native audit, deterministic state model and local cosmetic trials. No dependency on finishing the whole series before playable releases.

## First gameplay expansion (historical initial priority, 2026-12-17)
Start [The Art of Discovery](30-ART-OF-DISCOVERY.md) now, with [Field Camera FC01–FC10](31-FIELD-CAMERA.md) and [Free Gaze FG01–FG10](32-FREE-GAZE.md) in parallel. The initial decision placed physical photography before full inventory, wardrobe/creator, wildlife, construction and engineering; the later First Expedition authorizes these new scoped systems to start now in parallel. Preserve existing quick photo and world progress. The release labels below are flexible, not gates.

## Project Headway · Natural progression

[Headway](Headway/README.md) spans discovery, making, travel and life at home. Start with [A Question at the Ford](Headway/Playtests.md#hw01--a-question-at-the-ford), a private thought attached to a real photograph across a cold restart. HW02–04 cover clues, invention and familiarity. HW05–08 extend personal projects, history, cooperative learning and long-term play. Deliver in useful increments alongside their owning systems. These phases impose no player unlock order or global release gate.

## Foundation · Project Keystone

[Ten increments](Keystone/Field-Tests.md) connect [material and object standards](Keystone/README.md) to the first tools, homesteads and mechanisms. Begin with two consumers of one twig definition, independent unit preferences and duplicate detection. Follow the same individual through drying, crafting, a shared installation and a cold restart. Continue unrelated releases independently.

## Music and audio engineering · 22 December 2026

[Cadence](Cadence/README.md) starts with a guitar and violin duet, then expands to six songs, six instruments, mixed assistance, original compositions, MIDI Studio and constructed instruments. [Songs Around the Fire](Cadence/Field-Tests.md) is the first complete outing. In parallel, [Ingenuity Audio Engineering](Ingenuity/Audio/README.md) starts with a powered cabinet. Bring the two routes together on a player-built stage. Track CD01–16 and AE01–09 separately. Both are design scope.

## Illustrative release themes

[Project Meridian](Meridian/README.md) extends Explorer’s Journey with ten [navigation phases](Meridian/Field-Tests.md). Start with a ford, a compass return and a photograph that survives restart. Give [each category its own depth](World-Rules/Gameplay-Depth.md) from the first measurement. Surveying, chartmaking, player-built aids and celestial fixes can advance as their physical inputs become available.

- 0.0.1 First Footsteps: generated region, movement, two views, first ocean, optional network test.
- 0.0.2 Living Landscapes: additional biomes, improved terrain/shorelines, authoring preview.
- 0.0.3 Living Sky: day/night, weather, responsive water/audio.
- 0.0.4 Beyond Horizon: chunk streaming, maps/discovery, durable saves.
- 0.0.5 First Tools: physical camera and reusable equipment interaction; see [Quartermaster](115-QUARTERMASTER.md) for the separate inventory track.
- 0.0.6 Somewhere to Call Home: placement/building, shared persistent structures.
- 0.0.7 Forgotten World: [modular ruins and optional restoration](Echoes/README.md), caves, [infrastructure](Causeway/README.md) and discovery.
- 0.0.8 Age of Mechanisms: waterwheel, shaft, gears, loads; optional simplified engineering.
- 0.0.9 Living Wilderness: wildlife, optional risk/combat, ecology.
- 0.1.0 First Adventure: coherent integrated co-op loop and a broader accessibility and performance review. Sailing and advanced engineering now have separate active development tracks; production-grade implementations remain incremental. Later settlements, advanced photography and optional romance. Reorder as owner desires. Multiplayer compatibility stays throughout; actual feature-dependent network verification before claiming that feature works online, not a blanket advancement gate.

> **Causeway · 22 December 2026 · Design.** Start with [The Workshop Road](Causeway/Field-Tests.md#the-workshop-road). Prove a reversible survey before committing formation, drainage, a crossing and a delivery. Expand through railways, waterways, harbors, lifts, utilities, freight and stewardship as individual dependencies qualify. CW01–11 can advance independently of ruin restoration and release numbering.

## 2026-12-18 · Tangible playable progress

**Earlier priority, 2026-12-18 (superseded for scope by the later First Expedition decision):** use six coordinated owner chats (Core, Embodiment, Optimization Campaign, Free Gaze, Field Camera, Wayfinder) and existing internal reviews. First mature already accessible Windward exploration, terrain/water/weather, movement and facial/cloth appearance, camera feel, reliable photography/gallery, contextual voluntary interactions and frame pacing. Compare to 093 when reproducible; prioritize noticeable coherent increments, not release count. Maintain milestone order flexibly; full character creator/wardrobe, wildlife, construction and engineering remain deferred. Canoe: water-query/force feasibility only for now. See the [shared owner playtest contract](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · The First Expedition expansion

**Authorized program at that date.** [The First Expedition](35-FIRST-EXPEDITION.md) and [shared expansion contracts](43-EXPANSION-INTEGRATION.md). Map new independent vertical slices to existing release labels flexibly; do not serialize prior phases or require final content completion. Start seven new tracks now alongside the six existing chats; preserve ordinary releases and internal refinement. Initial connected goals: scenic new geography/waterfall, landmark/map/photo/instrument, appearance and outfits, birds/grounded animal, campsite/cabin, waterwheel/shaft/load, canoe/paddling. Expand to richer ecology, construction, hydraulic/mechanical/electrical power and sailing with demonstrated dependencies.

## Project Kestrel · 21 December 2026

[The Art of Flight](95-KESTREL.md) starts with one stock back-mounted glider. [K01](99-KESTREL-01-FIRST-FLIGHT.md) compares a hop and a mountain launch, then two chosen landings from the same lip. K02–K04 deepen stall recovery, soaring in [Weatherglass · Living Air](Weatherglass/Living-Air/README.md) and physical presentation. First compare one walkable ridge with vertical flow absent, present and reversed. Extend the same field to a mast, sail and working mill. K05–K07 add workshop refits, powered towing and longer journeys together. Keep the first descent independent of those later systems. Use the [field card](100-KESTREL-QUALIFICATION.md) for each claim.

## 2026-12-19 · Project Tether

[First crossing and T00–T10](62-TETHER.md) add a handheld grapple in parallel with the existing work. Start [T00 and T01R](63-TETHER-ROPE.md#first-refit) immediately with the stock tool, physical gear, drum and rope changes, and a same-load retry. In parallel prove ordinary catch and recall, then a low ledge, brake and descent. Extend to swinging, loads, obstacle routing, refined handling, consensual rescue, boats and modular rigging. Each step uses the [shared Ingenuity line](63-TETHER-ROPE.md) and [separate qualification](66-TETHER-QUALIFICATION.md). Do not gate the crossing on canoe or workshop completion.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Schedule the physically assembled workshop and independent component placement/preview immediately alongside existing domain physics; follow guide 45's finite A–H scenarios, flexible transmissions, DC, wind and advanced controls/AC as qualified. Do not force an all-system gate or accumulate excess unintegrated work.

## 2026-12-19 · Project Verdant II

[The Living Wilderness](54-VERDANT-II.md) expands the four original disciplines with Ecoregions, Relics and Zephyr. [Prioritize](54-VERDANT-II.md#delivery-order) natural enclosure per measured cost, visually distinct regions on a continuous walk and complete scenery on entry and return. Keep successful dense travel as a regression control. Defer blanket population increases, additional biome families and full succession until the current forests are visibly distinct. Advance fallen wood, shelter, sound and weather response independently. Expand proven rules to additional regions. Use [60](60-VERDANT-II-LAUNCH.md) and [61](61-VERDANT-II-ADDENDA.md) to resume existing work. Core promotes bounded increments under [44](44-PRODUCTIVE-EXECUTION.md).

## Artisan · proposed seven-phase route

[AT01–AT07](123-ARTISAN.md) start with a paddle from a fallen billet, then a marked tree and a complete [dugout outing](132-ARTISAN-TREE-TO-WATER.md). Follow with prospecting, repeatable manufacturing, cultivation and inheritance. Credit each outcome against [observed trials](134-ARTISAN-PLAYTESTS.md). Keep the existing canoe, Quartermaster First Delivery and other approved work independently available.

## 2026-12-22 · Earthworks design

[Project Earthworks](Earthworks/README.md) adds twelve design phases for player-shaped geography. Test compatibility early with [Breaking Ground](Earthworks/Field-Tests.md#breaking-ground), a dry passage, material recovery and a restart. [The Garden by the Stream](Earthworks/Field-Tests.md#the-garden-by-the-stream) later joins grading, supplies, water, planting, underground storage and retaining walls in one ordinary outing. Preserve existing playable routes while testing.

## Shared design boundaries

[World Rules](World-Rules/README.md) governs shared consequences separately from personal choices. [Echoes](Echoes/README.md) proposes nine phases starting with a [mill and an untouched cottage](Echoes/Forgotten-Mill.md). Generate the past before arrival. Allow inspection, repair, reuse or a quiet walk without compulsory missions. [Soundtrack](SYSTEMS.md#soundtrack-and-music) ties the original score to live music and environmental sound. The tracker records these open scopes without assigning a release date.

## Living world · 22 December 2026

[The living world guide](Living-World/README.md) adds 18 design scopes to the [tracker](PROJECTS.md). Start with a working camp that survives a cold restart, a continuous river crossing and a shared transfer that survives reconnect. Use accessible, localizable controls from the first outing. Add the clock and a continuous reference run before claiming distant progress. [The First Week](Living-World/First-Week.md) connects those tests to a lasting home, outdoor travel and the next season. These are independent design targets under existing Core admission and release rules.
