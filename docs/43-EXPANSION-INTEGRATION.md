# 43 · Expansion integration — shared contracts, ownership and qualification

[How the systems work together](SYSTEMS.md) · [World Rules](World-Rules/README.md) · [Shared playtests](SHARED-PLAYTESTS.md) · [Progress and evidence](PROJECTS.md)

> **[Under Sail integration](111-UNDER-SAIL-INTEGRATION.md)** extends the existing Driftwood assignment to sailing controls, shared rigging, crew authority, transferable roles and persistent vessels. [Qualification](112-UNDER-SAIL-QUALIFICATION.md) separates the canoe probe from playable sloop evidence.

> **Wayfinder** · Use [Ink & Earth](82-WAYFINDER-III-INK-AND-EARTH.md) for presentation and interaction. [Guide 53](53-WAYFINDER-II.md) retains the common functional requirements. One UI owner (the replacement Wayfinder chat); Core grants actual exclusive scopes and shared adapters, preserves domain ownership, and alone integrates and publishes. No reuse of the stopped uncommitted local redesign, no duplicate UI/input/data/physics systems, no global release gate. Preserve independently qualified gameplay, and verify visual/interaction/owner judgment separately.

Owner authorization · 2026-12-18. Governs all thirteen chats under [The First Expedition](35-FIRST-EXPEDITION.md), alongside [continuous development](12-CONTINUOUS-DEVELOPMENT.md), [player experience](22-PLAYER-EXPERIENCE-DELIVERY.md), [integration register](23-INTEGRATION.md), [resource coordination](17-RESOURCE-COORDINATION.md) and [Tangible Playable Progress](34-TANGIBLE-PLAYABLE-PROGRESS.md). No running service, granted physical desktop lease, integration, agent or implemented API is implied. These are proposed contracts to reconcile against actual current code; no new orchestration framework prerequisite.

> **Shared forest boundary.** [Guide 79](79-FOREST-INTEGRATION.md) maps current ownership and the first combined walk. Keep one roster, weather clock, support identity and Core release path. Use specific interface requests for equipment, cameras, UI and water.

## Start now; narrow shared authority

Core checks current main, actual repository/worktrees, in-progress owner edits, branch ownership, existing native classes/interfaces, asset entitlements, test windows and current published launcher. Assign immutable baseline and exclusive writable scope to every track; use small isolated source/test roots and shared read-only dependencies. One primary editor checkout, one writer per native binary asset. No full duplicate engine, project or renderer per track, no binary auto-merges or arbitrary cleanup. Existing Fidelity and slice-level Optimization refine the same immutable revision with bounded reviews, Living Landscape and Optimization Campaign implement new scoped work. Core owns all shared interfaces, default map, input registration, authority, world/save/replication, deployment and one publisher. Specialists may implement their specific schemas and validated gameplay but not independently mutate shared controller, pawn, world, default map, settings or package worker without Core grant. A new feature's missing dependency defers only its dependent path; continue other substantive authorized independent slices/fixtures only when actionable, otherwise park under guide 44.

| Owner | Distinct scope and proposed isolated roots (discover reality first) | Collaborators / shared adapter needs |
|---|---|---|
| Core | Horizon/shared world, Hydrology, descriptor/terrain/admission, shared commands/save/time, package | All |
| Embodiment | Character physical body, skeleton, locomotion/IK/face/hair/cloth and poses | Identity (appearance), FG (view), FC/EJ (equipment), HS (sit/furniture), LW (riding), DW (seated/paddle) |
| Optimization | Existing Performance/Perception, resource/adaptive/observatory | All consumers, not their authority |
| Free Gaze | Existing Camera, one local view coordinator/token | FC/EJ/HS/IW/DW/LW camera contexts; Wayfinder settings |
| Field Camera | Existing Equipment/photo-specific optics and capture | Core shared equipment adapter, EJ atlas, Wayfinder UI/storage, HS framed photo, LW observation |
| Wayfinder | Existing UI, journal/private photo path, action/settings schema and presentation | Actual command/view models from every track; no parallel authority |
| Living Landscape | Core-assigned Landscape root, negotiated content, terrain/asset proposals and dedicated test maps | Core canonical generator; Fidelity scoped review; LW habitat/EJ landmarks |
| Explorer's Journey | Core-assigned Exploration root, discovery/reveal/instruments/physical interaction intent | Core shared physics/identity, Wayfinder backing store/UI, FC/FG equipment/optics |
| Identity & Wardrobe | Core-assigned Identity root, catalog and clothing composition, customization data | Embodiment rig/solver, Wayfinder preview UI, Core permitted durable/replicated appearance |
| Living Wilds | Core-assigned Wildlife root, habitat/species, animal behavior/data | Core authority, Landscape habitat, Optimization relevance, EJ/WF records, FC/FG observations |
| Homestead | Core-assigned Homestead root, modular assets, placement/support/furnishing and validation of [Architect proposals](Architect/Integration.md) | Core authoritative placement/edit, Ingenuity mount/port, DW dock, FC/WF private photo selection |
| Ingenuity | Core-assigned Engineering root, devices and domain networks/fixtures | Core Confluence signed water ledger, HS construction support, EJ instruments and WF UI |
| [Tether](65-TETHER-INTEGRATION.md) | One proposed Tether leaf for handheld device, hook flight, catch and recall | Ingenuity shared line, Core movement and authority, existing equipment, pose, view and UI owners |
| Driftwood | Core-assigned Driftwood root, vessel dynamics, buoyancy/paddling/sailing data and tests | Core water/physics/authority, Embodiment pose, FG view, WF interaction, HS mooring |

Core's 095 assignment register (base 1d2b61d8) identifies the seven branches and lease roles below. Keep their source roots and assigned role names unless Core explicitly transfers ownership. Use actual current source paths, not invented class names or premature directory migrations.

| Track | Branch recorded by Core | Approved source root | Shared Unreal lease role |
|---|---|---|---|
| Landscape | codex/living-landscape | Source/UnwrittenLands/Landscape/ | landscape |
| Journey | codex/explorer-journey | Source/UnwrittenLands/Exploration/ | journey |
| Identity | codex/identity-wardrobe | Source/UnwrittenLands/Identity/ | identity |
| Wilds | codex/living-wilds | Source/UnwrittenLands/Wildlife/ | wildlife |
| Homestead | codex/homestead-h01 | Source/UnwrittenLands/Homestead/ | homestead |
| Ingenuity | codex/ingenuity | Source/UnwrittenLands/Engineering/ | ingenuity |
| Driftwood | codex/driftwood | Source/UnwrittenLands/Driftwood/ | driftwood |

These are recorded assignments, not proof that all branches, leases or agents remain active at the time of any future read. Unique names for test maps/tools/returns, e.g. docs/returns/LivingLandscape, ExplorersJourney, Identity, LivingWilds, Homestead, Ingenuity, Driftwood. Explicitly grant shared paths, resolve conflicts with owners and preserve existing code plus human edits. Append compact scope/assignment records to existing integration ledger; no claim of exclusive path ownership until Core confirms actual reservation.

## Versioned contract catalogue (concepts, not existing API signatures)

| Contract | Owner / consumers | Required semantics and tests |
|---|---|---|
| World descriptor / identity | Core → all | World GUID, recipe/version, profile digest, authored revision, stable region/entity keys; stable seed-based and persisted identities; no hidden seed exposure, old worlds remain on old recipes, cross-process agreement tested |
| [Keystone definitions](Keystone/Integration.md) | Keystone + Core → all physical systems | One versioned definition, bounded variation, stable individual and history references, qualified properties and typed SI quantities. Resolve shared material and component IDs before transactions. Check duplicate definitions, migration and two-player [unit independence](Keystone/Measurements.md). |
| Geography, terrain & habitat | Core + Landscape → EJ/LW/HS/DW | Canonical height/collider/region, stable landmark descriptor, suitability fields with units and validity, protected authored overlays; read-only until approved terrain edit |
| Environment & shelter | Core → all | Position/time/world-valid sample, wind/gust, rain/wetness, light, shelter/temperature where modeled; no secondary weather clocks; source semantics and invalid values |
| WaterQuery / hydraulic boundary | Core → DW/IN/EJ/LW/Embodiment | SI units; outside/dry/wet, bed/surface/depth/normal, combined/mean/wave semantics, shared timestamp, stable body/reach/port IDs; separate signed admitted flux/store/energy ledger; no discharge inference from one point; one authoritative conserved transfer |
| Interaction command / object | Core → all + Wayfinder | Identified actor/target/action, request/generation ID, reach/authority/collision/availability, input context, accepted/rejected/why, cancellation, idempotent cleanup and bounded cost; no hidden global pause or client authority shortcut |
| [T00 assembly and T01R refit](63-TETHER-ROPE.md#first-refit) | Ingenuity ↔ Core, Tether and Wayfinder | Persistent device, part instances, revision-checked atomic exchange and recalculation. Carry the same accepted parts into field use. |
| [Shared line](63-TETHER-ROPE.md) | Ingenuity ↔ Core, Tether, Driftwood and Homestead | Versioned endpoints, stable contacts, length, slack, brake, transfer at each body point, accepted work and generation-safe release. Shared presentation cannot apply force. |
| Equipment and poses | Core-approved existing FC contract → FC/EJ/Embodiment/HS/DW | Stable type, mount/socket, grip/IK/pose intent, state machine, supported action, camera/UI token, cancellation, presentation vs durable state; no second inventory/equipment manager |
| Camera final view | Free Gaze → all local views and Optimization | One local coordinator, accepted token with explicit owner, actual ray/projection, bounded transition, latest-state restore on cancel/travel/disconnect; independent per viewer, not authoritative physics |
| Appearance and clothing | Identity → Embodiment/Wayfinder/Core | Versioned stable catalog/slot IDs, rig compatibility, bounded supported morph/material parameters, fit/visibility/physics data, preview vs commit, compact validated appearance replication, safe fallback |
| [Headway · experience and legacy](Headway/Integration.md) | Domain owners + Core facts, EJ observation, WF private journal, FC prints | Separate experienced, reported and planned facts. Replaying an event cannot duplicate work. A drawing cannot grant physical output. A shared seat cannot expose a page. Test late join, selective sharing, stale estimates and interrupted writes. |
| Discovery, instruments and journal | EJ logic + WF storage/UI + FC capture | Revealed data only, stable record/photo refs, actual sensor samples/units/validity, private notes and local settings, explicit sharing/export, no duplicate photo store, safe reopen/revisit |
| Construction and mounting | HS → Core/IN/DW/Embodiment | Stable entity/port/mount IDs, canonical transform/revision, support/clearance/permissions, authoritative transaction and persistence, connect/disconnect and occupied removal safeguards |
| Device graph | IN → Core/HS/WF | Individual type/instance/route identity, actual geometry-based candidate/constraint evaluation, snap optional, read-only multi-candidate preview, typed ports/sign/units, stable topology/state/time, validated transfers, finite bounds, mass/energy residual and invalid states; graphics/instruments consume actual solved values |
| [Musical performance](Cadence/Integration.md) | Cadence with Core, Embodiment and Wayfinder | Single clock mapping per session, versioned score and part changes, hands and seat, consented takes, stop and rejoin. Soundtrack yields compatible layers. Resonance owns propagation. |
| [Audio signal path](Ingenuity/Audio/Systems.md) | Ingenuity Audio Engineering with Core | Typed connections, actual supplied work, bounded audio graph, one source per occurrence, separate private and public buses. Revoke grants before mixing. A listening preference never changes the device ledger. |
| Animal state | LW → Core/Optimization/EJ | Species/version, canonical ID, region/position, time, behavior/active state, population ledger and RNG/event history; local ambience distinguished from shared actor |
| Vessel state | DW → Core/FG/WF/Embodiment | Craft ID, physical state, valid water identity/time, stable seats/occupant permissions, approved forces and input, collision/recovery and save; one server force path |
| [Civil routes and services](Causeway/Integration.md) · design | Core with terrain, Homestead, Ingenuity, Confluence, Driftwood, inventory and Journey | Versioned alignment and stations, explicit junctions, occupied clearance, accepted formation and custody receipts, safe closure and restart. Keep private surveys separate. [CW01](Causeway/Survey.md) can prove cancellation before any terrain mutation. |
| Realization relevance | Optimization → all | S0–S5 independent channels, direct/predicted/indirect view, omnidirectional safety/authority, memory/IO/CPU/GPU budgets, bounded leases, fallback, no camera-driven truth |

Agree minimal interface version/adapter, owner, units, invalid/missing semantics, request and cleanup lifecycle, determinism and authority, dependencies and test before shared integration. Prefer narrow additive compatibility and optional fields. Use existing adapter signatures and no premature sweeping refactor. If dependency missing, portable or isolated fixture is useful but labeled; never silently invent successful live data or expose unsupported controls.

### Weather, observations and commands · design extension

[Weatherglass](Weatherglass/README.md), its [Living Air sample](Weatherglass/Living-Air/Sample.md) and [Instrumentation and Control](Ingenuity/Instrumentation/README.md) share a versioned boundary. Physical owners publish time-stamped local state. Ingenuity samples a mounted element, carries typed observations and requests actuator work. Journey records authorized observations. Weatherglass issues an outlook from available evidence. Core validates topology, clock, permissions, identity, save and replication. No additional world writer or separate player inventory is introduced.

Keep capture, arrival, forecast issue and actuation times distinct. A delayed report can fill a chart gap without reopening an old gate command. Join during a gust and restore the same physical state, sensor phase, outstanding trip and chart history within access rights. Compare [the storm walk](Weatherglass/Approaching-Storm.md) with [observatory trials](Ingenuity/Instrumentation/Observatory.md) on matching revisions.

## Meridian · observations and shared charts

[Meridian integration](Meridian/Integration.md) extends the Journey and Wayfinder agreement above. Build reader-specific observations before contouring, routing, comparison, co-editing or export. Retain independent visits, accepted reports, dated editions and raw measurements. World objects use Core authority. [Category depth](World-Rules/Gameplay-Depth.md) controls delegated steps per player. Do not derive world truth or consent from it. [The Way Home](Meridian/Field-Tests.md) tests restart, unknown ground and two independent maps.

## Save/replication and simulation

For future inventory, [Quartermaster integration](121-QUARTERMASTER-INTEGRATION.md) extends these contracts with one authoritative custody record, local access, claims, safe handoffs and recovery. Existing equipment, reel, tool, machine and vessel records must reconcile before any migration.

One versioned compatible world header and shared authoritative region/entity-delta path, with independently versioned local player appearance/outfit, settings and private journal. Core negotiates schema additions, stable identities, relationship integrity, unknown versions, migration/recovery and asset prerequisites. Atomic/recoverable writes, validate finite parameters, reject unauthorized edits, safe missing-asset fallback preserving durable data, protect existing saves/manual edits. Never rewrite an older recipe automatically. Store only approved durable data, not raw per-frame simulation or local file paths in public repository. Reuse existing private photo storage; explicit selected sharing/display only.

Authoritative state changes from validated host/standalone commands and simulation, not observer culling, camera, UI or per-client quality. Compact events/changed state with version/sequences and reconciliation; separate local prediction/cosmetic motion; no blanket per-frame RPC or global pause. Physics, wildlife, structures and network energy/volume continue appropriately with no camera; abstract/regional state, multi-rate update, bounded analytical quiet advancement only if validated against continuous history; preserve IDs, stored energy/mass, timestamps, RNG/forcing and corrections. Missing dependency does not establish conserved flow or complete ecosystem. Connect/disconnect topology changes atomically; maintain single source of transfer and fail conservative, don't discard unprocessed elapsed time.

## Admission and owner experience

All thirteen use [16–17](17-RESOURCE-COORDINATION.md). Core alone requests packages; one active and newest coherent pending, max four slots including staging, verified latest preserved. Shared host-local resource leases for heavyweight build/shader/cook, native map write, foreground/GPU capture; player and human editor priority, no focus stealing, no process termination or extra package copies. At least 30 GiB/stricter current reserve each affected volume, preflight actual peak including simultaneous outstanding reservations. Lightweight source, fixture, native asset prep where safely admitted, design, evidence and offline tests can overlap. No busy polling, no unnecessary manual handoff, no global barrier. No additional cleanup permission. If resource blocked report actual state and continue worthwhile independent work only if present; otherwise safely park. Wayfinder remains visually distinct, quiet, original and accessible; no redundant UI or decorative fake values.

## Dependency/promotion matrix

| Integration | Earliest valuable independent work | Promote when |
|---|---|---|
| Landscape → EJ/LW | stable sampled landmark/habitat fixture, new asset library | recipe compatibility, collision, actual landmark and real target habitat |
| EJ ↔ WF ↔ FC/FG | reveal journal schema, camera/equipment token and data fixtures | actual normal input, record/associate/reopen, hide unknown world, restore view |
| IW ↔ Embodiment ↔ WF | compatible catalog, rig/morph/garment assets, preview schema | actual character motion, fit, replica/fallback, persistence |
| LW ↔ O11 | isolated species/gait/population model | native habitat, grounded behavior and authority/state transition validation |
| HS ↔ Core ↔ IN | placement/support fixture + independent typed ports | actual durable placement, support/permissions, safe connectors and release |
| Confluence ↔ IN | signed store fixture, dry mechanical/electrical chain | authoritative live flux/stores, mass/energy ledger, matched observations before claiming live hydraulic device |
| Confluence ↔ DW | existing Float fixture, original craft, paddle & sail models | validated native hull/drag, seat/input/collision/recovery; controlled conditions first |
| HS ↔ DW ↔ FC | independent dock and frame assets, permitted photo reference | moor/unmoor actual craft; user-selected local photo displayed with permissions |
| Tether ↔ Ingenuity ↔ Core | Equipment edges, swept shot tests and existing free span | [T01](66-TETHER-QUALIFICATION.md) proves catch and recall. T02 needs accepted 3D response, blocked approach and safe release. |
| All ↔ O11 | instrument existing costs and conservative readiness | matched visuals, conserved/authority state, no worsening tails or memory instability from promotion |

No gate on unrelated tracks. Research, isolated math, editor, integrated opt-in, normal package and human review remain distinct. Build 093 is earlier comparison reference when reproducible; latest main or reports do not by themselves certify local launcher. Verify live path and actual evidence.

## Cross-track playtest and qualification matrix

Each applicable route versioned, with current revision/assets/settings, actual controls, map/world/recipe, weather/time, expected observation and assertion status PASS/FAIL/NOT RUN/OWNER ACCEPTED LIMITATION. Separate solo native/packaged, local pair editor, separate process/LAN/internet, and actual owner approval. Don't delay unrelated delivery to fill all optional routes.

- Normal Windward arrival, meadow/forest movement and rapid turning, creek/ford/coast, ridge, geology/waterfall, new/continue and prior recipe; Five Faces same world, motion and audio. Check visible terrain/vegetation/animal arrival, indirect contributors and resource cost.
- Character create/preview, real change, cancel/reset, outfit save/switch/reopen, both cameras, locomotion/IK, wet clothing and instrument grip; conflict and fallback for missing rig or asset.
- Discover/rename/reveal/map/waymark, actual photo association and persisted journal; compass/binocular/lantern/survey actual output and view restore; stone throw/skip/float with bounded collision/physics; social sit/wave/voluntary invitations.
- Observe birds/fish/grounded animal across weather/habitats, approach/flee behavior, record/photo, continuity and identity on leaving/returning, independent local views.
- Campsite and small shelter: valid/invalid place, rotate/snap, cancel, doors, furnishing/light, permitted photo, edit permissions, save/reload/stream, no unsupported deletion or occupied collision.
- Machine: typed link, input → actual solved output/work, stop/stall, invalid port/reversal/oversubscribed, finite states, mass/energy residual, live vs fixture distinction, connect/disconnect, unseen continuity/save/rejoin, true instrument values.
- Canoe: float/draft/drift, board/sit, actual paddle→motion, mirror turn/brake, collision/grounding/wave response and leave/recover; later two occupants and sail calibration. No claims beyond tested environment.
- Cross-use: camera while seated/on craft, equipment cancel and pose/focus restore, building light/shelter/engineering mounting, watercraft docks, wildlife photo tele readiness; physical state not changed by local UI. Respect owner privacy, consent and permission.
- Clean benchmark separate from photos/encoding, cold/warm startup, capture/event cost, frame tails/high refresh, memory/VRAM and sustained repeated travel, multiple visible and offscreen systems, paired views, disabled/enabled comparison where applicable. No capped-only uncapped claim, synthetic microbench not FPS, current matched baseline.

## Return schema

Extend guide 12 existing assignment/return. Base/current candidate and immutable head, owned paths/asset IDs/provenance, approved interfaces and dependency/activation, exact real controls/route, expected observable outcome, actual evidence mode and status, baseline/candidate matched images or motion/measurements, failure modes, limits, regressions, rollback/opt-in and next independent slice. Include **WHAT YOU WILL NOTICE IN THE GAME** after substantial integration and verify actual package/launcher. No redundant reports, extra copies, live test interruption or vanity milestones. Core coordinates next compatible change and publishes only verified packages.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Apply guide 44's execution/integration-state rules, safe parking, lightweight handoff and concrete resume trigger across every track. Add guide 45 versioned geometry compatibility / route / placement preview contract: candidate IDs and domain/validity/reasons from actual relative transforms, multiple candidates, snap optional and preview read-only; server revalidates world, support, permission, topology version; persistent individual components and routes, exactly-once cross-domain ledgers and atomic/recoverable save. Add A–H playable scenarios and actual ordinary workshop to validation; scope owners unchanged.

## 2026-12-19 · Project Verdant II

The [Verdant II integration contract](58-VERDANT-II-INTEGRATION.md) extends Terra, Arbor, Biosphere and Aesthetica with regional influences from Ecoregions, event proposals from Relics and bounded cosmetic realization from Zephyr. Core confirms branch and file grants in the existing register and retains shared world, terrain, hydrology, saves, network, configuration, native lease and publication. One writer per asset. Preserve Living Landscape and Wilds. Use [44](44-PRODUCTIVE-EXECUTION.md), [51](51-VERDANT-QUALIFICATION.md) and [59](59-VERDANT-II-QUALIFICATION.md).

## 2026-12-19 · Tether admission

Use [guide 65](65-TETHER-INTEGRATION.md) for the additional assignment. The recorded 095 branch table remains historical. Core confirms the live base, exclusive leaves, shared dependencies and lease access in [23](23-INTEGRATION.md). No implied activation. Preserve independent deliveries and require [guide 66](66-TETHER-QUALIFICATION.md) for each claim.

## Kestrel movement handoff

[Guide 98](98-KESTREL-INTEGRATION.md) separates rig forces from Core movement, equipment, shared air and the Ingenuity line. Confirm the admitted revision and exclusive scope in [23](23-INTEGRATION.md) before implementation. Test the [first descent](99-KESTREL-01-FIRST-FLIGHT.md) independently of powered towing. A launch prompt establishes no active writer.

## Artisan · proposed source and custody boundary

Use the [Artisan ownership table](133-ARTISAN-INTEGRATION.md) when a natural source becomes material, a workpiece or an installed component. The world delta, Quartermaster custody, accepted work and final receipt must reconcile through Core. Test a contested cut and a reload immediately after separation. No preview, photo, machine copy or local actor grants stock.

## Player action handoff · 22 December 2026

Keep one interaction command and one authoritative result. [Touchstone](Touchstone/README.md) selects the contextual verb, partner, grips and cancellation policy. [Traverse](Traverse/README.md) owns general emotes and poses and validates the body path, footing and movement handoff. [Embodiment](20-EMBODIMENT.md) resolves pose requests against the accepted action. A clip marker never becomes the authority for a transfer. Core and the relevant domain retain world state, permissions, simulation and persistence.

A seat, a companion contact and a book may coexist. Releasing one must not destroy the others. Keep [personal agreements](Touchstone/Companionship.md) outside shared world saves. Never persist transient grips or partner tickets. Test [interruption and recovery](Embodiment/Shared-Playtests.md) before crediting a cross-project route.

## 2026-12-22 · Earthworks design

[Earthworks](Earthworks/README.md) proposes edits through [one Core-authorized transaction](Earthworks/Terrain.md). Terrain, supports, water connections, material custody and history must resolve together. Share existing commands, rights, settings, saves and network ordering. The project proposes no independent world writer or package authority. [EW01–12](Earthworks/Field-Tests.md) distinguish the dry proof from the integrated garden and multiplayer qualification.

## Living world interfaces · 22 December 2026

[Design index](Living-World/README.md) · [Integrated outing](Living-World/First-Week.md). Extend the existing contracts through Core. The names below identify responsibility for design and validation. They confer no new write leases, publisher, UI owner or standalone simulation authority.

| Boundary | Input and result | Rejection or replay |
| --- | --- | --- |
| [Atlas](Atlas/README.md), [Continuum](Continuum/README.md) and [Fellowship](Fellowship/README.md) | One world, region generation, transaction, entity revisions, occupancy and permission set per accepted change | Missing collision holds admission. Replay returns the committed result even after a region handoff. |
| [Solstice](Solstice/README.md), [Succession](Succession/README.md), [Harvest](Harvest/README.md) and [Ember](Ember/README.md) | Ordered simulated interval, forcing, domain stores and accepted fluxes | Split at a threshold. Preserve unprocessed time and reject duplicate water, energy or yield. |
| [Hollow](Hollow/README.md), [Silverfin](Silverfin/README.md) and [Undertow](Undertow/README.md) | Shared terrain revision, connected water body, valid vertical support, local current and air access | A missing sample cannot spawn stock or declare a safe ascent. |
| [Vitality](Vitality/README.md), [Lifeline](Lifeline/README.md) and [Hearth](Hearth/README.md) | Authorized activity, subject, support, consent, exposure and restored control context | Cancel on lost occupancy. Verify exactly one holder and one recovery. |
| [Prologue](Prologue/README.md), [Open Doors](Open-Doors/README.md), [Babel](Babel/README.md) and [Resonance](Resonance/README.md) | Native presentation from admitted events and local profile | Rebinding, muting, skipping and changing language leave physical state alone. |
| [Evermore](Evermore/README.md) | Disposable reference worlds, actual commands, recorded inputs and first divergence | Unavailable features remain NOT RUN. Long runs cannot block unrelated releases. |

## 22 December 2026 · Design · Six connected design extensions

Use [First snow](Stories.md#first-snow) for a cross-project review. Continue delivering small independent pieces. This scene adds no packaging gate.

| Pair | Shared boundary | Try to break it |
|---|---|---|
| Wilds and [Menagerie](Menagerie/README.md) | One animal identity and authority through adoption, boarding and region changes | Change observer and unload home while carrying a toy |
| Field Camera, Journey and [Keepsake](Keepsake/README.md) | Approved stable references, private original, per-viewer grant | Revoke a page while two people read |
| Wardrobe, Embodiment and [Tailor](Tailor/README.md) | Verified garment geometry, material revision, layer and pose | Move a loaded pack across a wet jacket |
| Journey, Homestead and [Expedition](Expedition/README.md) | EJ07 route, physical shelter and reserved inventory | Disconnect during a shared pitch and decline sleep |
| Device owners and [Equilibrium](Equilibrium/README.md) | One signed exchange at a committed tick | Replay a transfer after crossing a region boundary |
| Ingenuity and [Daedalus](Daedalus/README.md) | Plan revision versus built instance | Try to build a second charged battery from a drawing |

Related design guides include [Touchstone and Traverse](Touchstone/README.md), [Hanami](Hanami/README.md), [Earthworks](Earthworks/README.md), [Weatherglass](Weatherglass/README.md), [Causeway](Causeway/README.md), [Headway](Headway/README.md), [Keystone](Keystone/README.md) and [Meridian](Meridian/README.md). Resolve dependencies against admitted revisions. These references confer no implementation status.

## Optional Aether exchanges

[Project Aether · design](Aether/Integration.md) — Route one authorized pattern through the established domain owners. Reserve supply, resolve accepted work and commit the physical effect and custody changes once. A visual event may be thinned or omitted without a second simulation. Preserve the Natural route and independent acceptance of ordinary systems.
