# 37 · The Explorer’s Journey

[One Field Journal](SYSTEMS.md#what-becomes-a-memory) connects Journey, [Meridian](Meridian/README.md), [Headway](Headway/Field-Journal.md) and [Keepsake](Keepsake/README.md). Preserve separate rights for the observation, the original photograph and any shared copy.

> **Wayfinder** · Use [Ink & Earth](82-WAYFINDER-III-INK-AND-EARTH.md) for presentation and interaction. [Guide 53](53-WAYFINDER-II.md) governs the original field-journal and interactive cartographic surfaces: real discoveries, visual photo records, native pan/zoom, actual revealed geography, notes/waymarks and privacy, not generic navigation rows. Preserve Journey’s actual discovery and survey state; no fake map or second store.

Owner authorization, 18 December 2026. Active assignment under [The First Expedition](35-FIRST-EXPEDITION.md). See [the delivery log](STATUS.md) for actual availability.

## Field instrumentation · design addendum

Use the same [measurement model](Ingenuity/Instrumentation/Instruments.md) in a player's hand, on a mast and at the workshop. Journey owns observation intent, site history and private notes. Preserve capture time, site, units, uncertainty and instrument identity. [Weatherglass](Weatherglass/Forecasting.md) can use explicitly shared observations and present an accessible basic outlook without equipment. Preserve unexplored terrain and private photographs when another player connects a receiver.

## Project Meridian · 22 December 2026

[Meridian](Meridian/README.md) expands EJ01–05 and EJ07–08 into navigation as a playstyle. Preserve the ford walk below. [Atlas evidence](Meridian/Atlas.md) distinguishes a sighted skyline, a local visit, a measurement and a companion’s account. [The field instruments](Meridian/Navigation.md) use Journey’s original records, [three survey methods](Meridian/Survey.md) and [independent Navigation settings](Meridian/Settings.md). Follow the [ten field tests](Meridian/Field-Tests.md) for the expansion. The original eight EJ slices retain their own evidence.

## First playable route

Walk a route to the ford, mark a place, photograph it and reopen the Journal after returning. A player should recognize their route, elevation change and last recorded landmark without revealing unseen geography.

## Headway and the Field Journal

[Headway](Headway/Field-Journal.md) extends this same book with eight linked sections. Keep EJ01–08 and their evidence separate from HW01–08. A handwritten question can exist before any instrument, quest or landmark service. A suggestion needs observed evidence. A reported place, a planned route and a personal visit must remain distinct.

Use the ford outing to [reopen a private question](Headway/Playtests.md#hw01--a-question-at-the-ford) on the correct photograph after taking another. Verify that following a clue, ignoring it and closing the book all preserve the original print and leave unseen geography hidden.

## Integration

Own `Source/UnwrittenLands/Exploration/`, corresponding isolated tests and original assets. Request a shared hook through Core. Use the `journey` role on the existing Unreal lease.

Journey owns the observed trail, landmarks and instrument readings. Wayfinder draws the map, notes and controls. Use island-origin metres with north +X and east +Y. Break the line across travel, restarts and missing observations. Bind private observations to the world GUID and generation fingerprint. Validate verified photo references before opening. Field Camera owns optics and prints.

[Causeway surveys](Causeway/Survey.md) use the same observations, datum and map coverage. A player can publish construction stakes without publishing the private sketch, photographs or unvisited geography. A terrain revision marks affected stations stale.

## Evidence and follow-through

Verify two independent local profiles, hiding unvisited cells, travel to a different world, return, missing image, renaming and repeated visits. Cap survey growth and drawing work. No sharing of personal notes or routes by default.

Add a physical instrument through the common grip and equipment path. Compare an observed reading against a known mark. Server validate a bounded pebble or test float before showing its effect to a second player.

Return the exact revision, dependencies and activation, ordinary gameplay evidence, measured cost and rollback under [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md). Core publishes the combined build.

## Detailed design and milestone requirements

Owner-authorized, 2026-12-18. [35](35-FIRST-EXPEDITION.md) · [Art of Discovery](30-ART-OF-DISCOVERY.md) · [Wayfinder](21-WAYFINDER.md) · [Field Camera](31-FIELD-CAMERA.md) · [Free Gaze](32-FREE-GAZE.md) · [43](43-EXPANSION-INTEGRATION.md). Implement underlying exploration mechanics and data, not a second interface, equipment coordinator or persistence store.

### Experience

Notice a vista, follow a stream, discover a named natural feature, take a photo, reveal actual geography, mark a location, measure something with an instrument, take notes, optionally revisit or share. Exploration is voluntary; no checklist of forced missions, grind, achievements, reward economy or requirement to fill a map. Existing quick photo, waymarks, save/continue and standalone play survive.

### Discovery and map data

Core and Living Landscape expose stable landmarks and sampled geographic data through approved read-only adapters. A discovery describes world GUID, recipe/version, landmark/entity ID, discovery evidence (actual visit/observation and relevant rule), record time, safe location/bounds, user name/note and optional photo IDs. A private discovery record is not a mutation of global geography. Choose stable region/cell IDs, canonical world coordinate bounds and version; never use transient actor name as key. Generated and authored landmarks both supported. Distinguish landmarks discovered by real observation/visit from suggested or inferred locations. A record may be personal and independent of others' discovery. Duplicate discovery merges idempotently; edits, renaming, deletion and sharing are deliberate, not forced.

Develop revealed cartography:
- Track visited area and traveled route, confirmed line-of-sight/revealed region when supported; bounds and visibility policy explicit. Revisit dedup, invalid travel/teleport/failed loading no fabricated route.
- Elevation contours, coastline, topographic interpretation and distances/bearings from actual revealed samples; uncertainty for inferred distant outlines. Do not populate unrevealed regions with complete seed-derived data. Respect privacy even in developer exports.
- Player-created temporary waymarks, locations, named discoveries, bookmarks and revisit attempts via Core's safe travel or navigation (not unrestricted teleport).
- Local private records by default; opt-in shared discoveries with explicit owner/share scope, server validation of shared changes and consistent world/version. Independent reveal histories; don't confuse observer-dependent visibility with canonical terrain.
- Wayfinder owns native map presentation, zoom/pan, selection, layering, navigation and accessibility; no duplicated map UI. Wayfinder's existing local journal path stores personal records via versioned adapter. Avoid a competing photo/save store.

### Photographic atlas, field notes and expeditions

Connect stable photo references from Field Camera/Wayfinder to discovered locations, visited world/time, actual camera/weather metadata, player names/notes. Do not move or duplicate images. Map markers open actual photos, optionally return to compatible valid location; no hidden seed reveal, private notes transmission or public uploads. Preserve old photo records and handle orphaned references/missing image gracefully. Record optional expedition/session route, start/end, places, distance traveled computed from valid movement, elevation change, environmental samples with units/validity, photographs, personal notes and voluntary shared activities. No fabricated stats, passive achievements or telemetry collection beyond game records. Keep private journal distinct from persistent authoritative structures.

### Instruments

Reuse Field Camera's Core-approved equipment state, attachment/pose, input context, release, and Free Gaze local override semantics. Explorer owns specific gameplay/device logic and original/licensed models, Embodiment owns hand/body animation/IK, Wayfinder owns interface and real controls, Core validates shared state. No compulsory inventory or crafting unlock, no parallel camera coordinator.

| Device | Real modeled behavior and first proof |
|---|---|
| Compass | Meaningful geographic reference, local orientation/bearing; test turn and coordinate convention |
| Binoculars | Real projection/focal view, focus where supported through Free Gaze; independent local view and safe restore |
| Lantern | Actual local-world illumination and shadow budget, held or placed with Homestead; preserve time/weather |
| Anemometer | Shared wind speed/direction/gust at device position/time; units and approximation/validity |
| Surveying instrument | Actual distance, elevation difference and bearing from validated ray/terrain hit; no fake range beyond visibility |
| Field notebook | Actual local personal records through journal; not a duplicate data store |
| Telescope | Distant terrain/island observation, eventually supported celestial observation with actual projection and visibility; no reveal through solid objects |

Meter readings derived from actual samples; label absent values. Distinguish a sensor estimate, normalized value and real physical quantity. Integrate actual visible prop, grip, stow/raise and cancellation, independent view and safe fallback. No second full renderer; photo/telephoto readiness via Optimization.

### Small environmental interactions

Use Core's authoritative bounded physics, shared water queries and collision, interacting only with approved objects. Pick up/drop/throw small stones, skipping, release a floating object in a stream, move selected objects, sit on rock/log/ground via Embodiment, inspect interesting formations, measure water depth/flow and place temporary waymarks. Use one stable object ID, intent/authority checks, reach, obstructed contact, mass limits, release/cancel, event vs continuous replication, cleanup and bounded active object budget. Decorative grass/rocks need not all become rigid bodies. Stone skipping is a bounded contact/rebound experiment: actual relative velocity/angle and surface normal, contact impulse, dissipative bounce/drag with limits and coherent trajectory; cosmetic ripples from real contacts are not conserved water energy. Floating object consumes validated water surface/current; one-way force approximation labeled; authority remains Core. Do not quietly remove permanent landscape assets or make world state differ per observer. No PvP mechanic or mandatory combat.

### Ownership, milestones and checks

Proposed Exploration source/content roots, dedicated tests/return records; Core owns shared authority/input, collision, world/save, integration; inspection of actual paths precedes writes. Coordinate map with Wayfinder, landmark with Landscape, habitat observation with Wilds, optical/photo metadata with FC/FG, hand pose with Embodiment, hydrology with Confluence, readiness with Optimization.

| Slice | Playable result |
|---|---|
| EJ01 | Record/name a genuine landmark, persist, reject incompatible world |
| EJ02 | Revealed map and waymark with actual input, no unrevealed geography |
| EJ03 | Photo-to-discovery association and map marker; inspect and reopen after restart |
| EJ04 | Compass/lantern/binocular vertical slices, ordinary hold/use/stow |
| EJ05 | Wind and surveying instruments, depth/current observations and telescope when supported |
| EJ06 | Pick/drop/skip/float/inspect/sit/mark, bounded physics and authority |
| EJ07 | Expedition records and voluntary discovery sharing |
| EJ08 | Integrated First Expedition across varied geography and weather |

Start EJ01, EJ04 and bounded interaction fixtures now. For each integration verify ordinary controls, save/reload, hidden map, malformed input, missing assets, cancel/restore, collision and privacy, distinct local pair perspectives; LAN/internet separate. Photograph at least one actual discovery if available, show map reveal and real reading/interaction video, compare costs. Core publishes per [34](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Expose already validated field instruments and actual engineering measurements via Wayfinder; discovery/photo/journal can document meaningful player-built installations without fake telemetry or separate measurement stores; no mandatory engineering progression.

## Reading beside a companion · 22 December 2026

[Touchstone](Touchstone/Companionship.md) may request seated reading, a glance or an explicit offer to show a selected page. Explorer's Journey retains the private record. Render a neutral remote page by default. Share only a permitted item with the intended, accepting reader. Clear the disclosure on page change, withdrawal, expiry or departure. A seated pose, social setting or photographic pose cannot grant journal, map or gallery access. Keep the reader seated on the same page if the companion stands. See the [ridge test](Embodiment/Shared-Playtests.md).

## First observations and later returns · 22 December 2026

[Prologue](Prologue/README.md) offers the first voluntary observation. [Continuum](Continuum/README.md) links confirmed events to known places and selected photographs. [Hearth](Hearth/README.md) can display an approved album spread. A public event grants no new map reveal or media access. [Babel](Babel/README.md) localizes dates, measurements and system captions while preserving personal writing.

## 22 December 2026 · Design · EJ07 · Unfinished routes are real journeys

[Expedition](Expedition/README.md) contributes planning, shared kits, camp state and a return summary to this record. [Keepsake](Keepsake/README.md) links specimens, chosen photographs and inscriptions. Record where each participant actually went, distinguish skipped travel and support separate titles or redactions. Keep unvisited terrain hidden. A journey can end anywhere and still belong in the same journal. Keep [the lake we missed](Stories.md#the-lake-we-missed) after turning back.
