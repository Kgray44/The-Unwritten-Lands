# Roadmap and parallel execution

> **21 December 2026 · Current forest priority.** Retain motion checks. Deliver [one towering, multilayered spruce interior](78-LIVING-CANOPY.md#creative-targets-and-five-deliveries) and [a clearer approach](77-RADIANCE-III.md) independently, then together. Follow with mixed woodland, regeneration, edge and valley. [Current prompts](81-FOREST-ADDENDA.md) reuse the existing owners.

> **Project Radiance · 19 December 2026.** [One implementation lead](73-RADIANCE-INTEGRATION.md) coordinates three workstreams. First repair demonstrated motion defects. Follow with highlight recovery, valley and woodland light shafts, atmospheric particles, SDR and native HDR, then surface refinements. [Delivery order](69-RADIANCE.md) · [Original launch](75-RADIANCE-LAUNCH.md). Continue independently useful world and gameplay releases.

> **Wayfinder II — immediate owner priority:** [Guide 53 · Wayfinder II](53-WAYFINDER-II.md) replaces the rejected general-purpose menu UX with purpose-specific game interfaces, beginning gestures/context actions, Homestead and character/wardrobe; follow with main/pause/HUD/settings, journal/map/camera and physical engineering. Existing Wayfinder remit is replaced, not multiplied. Continue verified world/Verdant progress and qualified individual UI returns; guide 44 applies.

> [The First Expedition](35-FIRST-EXPEDITION.md) · 18 December 2026 · The six-track and postponement entries below are historical. Seven more tracks are active. Aim for a discoverable landscape, a recorded outing, a fitted outfit, wildlife, a small camp, a working device and a paddled crossing. Release each usable increment independently.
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

## Parallel player-experience milestones

Start [Embodiment](20-EMBODIMENT.md) and [Wayfinder](21-WAYFINDER.md) now, following [game feel](19-GAME-DESIGN-FEEL.md) and [guide 22](22-PLAYER-EXPERIENCE-DELIVERY.md). Core remains integration and packaging authority; world development continues. These are independent playable increments, not dates or claims of completion.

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

## Incremental releases
0.0.1 First Footsteps: generated region, movement, two views, first ocean, optional network test.
0.0.2 Living Landscapes: additional biomes, improved terrain/shorelines, authoring preview.
0.0.3 Living Sky: day/night, weather, responsive water/audio.
0.0.4 Beyond Horizon: chunk streaming, maps/discovery, durable saves.
0.0.5 First Tools: physical camera and reusable equipment interaction; resources and inventory later.
0.0.6 Somewhere to Call Home: placement/building, shared persistent structures.
0.0.7 Forgotten World: modular ruins, caves, infrastructure and discovery.
0.0.8 Age of Mechanisms: waterwheel, shaft, gears, loads; optional simplified engineering.
0.0.9 Living Wilderness: wildlife, optional risk/combat, ecology.
0.1.0 First Adventure: coherent integrated co-op loop and a broader accessibility and performance review. Sailing and advanced engineering now have separate active development tracks; production-grade implementations remain incremental. Later settlements, advanced photography and optional romance. Reorder as owner desires. Multiplayer compatibility stays throughout; actual feature-dependent network verification before claiming that feature works online, not a blanket advancement gate.

## 2026-12-18 · Tangible playable progress

**Earlier priority, 2026-12-18 (superseded for scope by the later First Expedition decision):** use six coordinated owner chats (Core, Embodiment, Optimization Campaign, Free Gaze, Field Camera, Wayfinder) and existing internal reviews. First mature already accessible Windward exploration, terrain/water/weather, movement and facial/cloth appearance, camera feel, reliable photography/gallery, contextual voluntary interactions and frame pacing. Compare to 093 when reproducible; prioritize noticeable coherent increments, not release count. Maintain milestone order flexibly; full character creator/wardrobe, wildlife, construction and engineering remain deferred. Canoe: water-query/force feasibility only for now. See the [shared owner playtest contract](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · The First Expedition expansion (current scope)

**Current active program:** [The First Expedition](35-FIRST-EXPEDITION.md) and [shared expansion contracts](43-EXPANSION-INTEGRATION.md). Map new independent vertical slices to existing release labels flexibly; do not serialize prior phases or require final content completion. Start seven new tracks now alongside the six existing chats; preserve ordinary releases and internal refinement. Initial connected goals: scenic new geography/waterfall, landmark/map/photo/instrument, appearance and outfits, birds/grounded animal, campsite/cabin, waterwheel/shaft/load, canoe/paddling. Expand to richer ecology, construction, hydraulic/mechanical/electrical power and sailing with demonstrated dependencies.

## 2026-12-19 · Project Tether

[First crossing and T00–T10](62-TETHER.md) add a handheld grapple in parallel with the existing work. Start [T00 and T01R](63-TETHER-ROPE.md#first-refit) immediately with the stock tool, physical gear, drum and rope changes, and a same-load retry. In parallel prove ordinary catch and recall, then a low ledge, brake and descent. Extend to swinging, loads, obstacle routing, refined handling, consensual rescue, boats and modular rigging. Each step uses the [shared Ingenuity line](63-TETHER-ROPE.md) and [separate qualification](66-TETHER-QUALIFICATION.md). Do not gate the crossing on canoe or workshop completion.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Schedule the physically assembled workshop and independent component placement/preview immediately alongside existing domain physics; follow guide 45's finite A–H scenarios, flexible transmissions, DC, wind and advanced controls/AC as qualified. Do not force an all-system gate or accumulate excess unintegrated work.

## 2026-12-19 · Project Verdant II

[The Living Wilderness](54-VERDANT-II.md) expands the four original disciplines with Ecoregions, Relics and Zephyr. [Prioritize](54-VERDANT-II.md#delivery-order) natural enclosure per measured cost, visually distinct regions on a continuous walk and complete scenery on entry and return. Keep successful dense travel as a regression control. Defer blanket population increases, additional biome families and full succession until the current forests are visibly distinct. Advance fallen wood, shelter, sound and weather response independently. Expand proven rules to additional regions. Use [60](60-VERDANT-II-LAUNCH.md) and [61](61-VERDANT-II-ADDENDA.md) to resume existing work. Core promotes bounded increments under [44](44-PRODUCTIVE-EXECUTION.md).
