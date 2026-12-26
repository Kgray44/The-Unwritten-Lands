# Integration and tests · Project Echoes

[Design](README.md) · [Guide 43](../43-EXPANSION-INTEGRATION.md) · [Shared playtests](../SHARED-PLAYTESTS.md) · [The Forgotten Mill](Forgotten-Mill.md)

**Proposed interfaces.** Extend existing owners. No second save database, mission journal, NPC truth store, terrain generator, material registry, input dispatcher or water solver. Core admits the integration and publishes builds. Keep unsupported interactions visibly unavailable while allowing unrelated exploration.

## Which fact comes from where?

| Fact | Owner and agreement |
| --- | --- |
| Region, seed and crossing | [Core](../03-WORLD.md) pins identity, authored revision and generator. [Atlas](../Atlas/README.md) owns continuity. Echoes proposes historical sites and chronological relationships using admitted terrain and resources. [Odyssey](../83-ODYSSEY.md) shapes the view and route. |
| Surviving footprints and new edits | [Earthworks](../Earthworks/README.md) supplies terrain operations. [Hollow](../Hollow/README.md) handles underground voids. [Homestead](../40-HOMESTEAD.md) owns placed structures, anchors, load paths, shelter and attachments. [Causeway](../Causeway/Integration.md) verifies usable service. |
| Definition, custody and transformation | [Keystone](../Keystone/Registry.md) defines material, dimensions, tolerance and meaningful variation. [Quartermaster](../117-QUARTERMASTERS-LEDGER.md) owns specimen selection and custody. [Artisan](../133-ARTISAN-INTEGRATION.md) owns processing, losses and ancestry. [Daedalus](../Daedalus/README.md) keeps designs. |
| Water, machines and power | [Confluence](../33-CONFLUENCE.md), [Stillwater](../88-STILLWATER.md) and [Ocean](../06-WATER.md) supply connected water. [Ingenuity](../45-PHYSICAL-ENGINEERING.md) owns the mechanism, including loads and faults. [Equilibrium](../Equilibrium/README.md) reconciles transfers. [Ember](../Ember/README.md) owns fire and heat. |
| Calendar and reclamation | [Solstice](../Solstice/README.md) supplies time. [Weatherglass](../Weatherglass/README.md) supplies actual local weather. [Verdant](../58-VERDANT-II-INTEGRATION.md), [Relics](../56-VERDANT-II-RELICS.md), [Succession](../Succession/README.md), [Harvest](../Harvest/README.md) and [Wilds](../39-LIVING-WILDS.md) reconcile each opening, tree, crop, debris source and animal. |
| Reach and travel | [Traverse](../Traverse/README.md), [Embodiment](../20-EMBODIMENT.md) and [Touchstone](../Touchstone/README.md) handle motion, fit and interaction. Check [Tether](../65-TETHER-INTEGRATION.md) anchors, glider clearance, [Driftwood](../42-DRIFTWOOD.md) boarding and [Undertow](../Undertow/README.md) exits. [Lifeline](../Lifeline/README.md) preserves recovery. |
| Experience and record | [Explorer’s Journey](../37-EXPLORERS-JOURNEY.md), [Headway](../Headway/Field-Journal.md), [Meridian](../Meridian/README.md), [Field Camera](../31-FIELD-CAMERA.md) and [Keepsake](../Keepsake/README.md) reference the same observation. [Wayfinder](../82-WAYFINDER-III-INK-AND-EARTH.md) presents it. [Hearth](../Hearth/README.md) supports a lived-in restoration. |
| Persistence and sharing | [Continuum](../Continuum/README.md) persists admitted results and the Chronicle. [Fellowship](../Fellowship/README.md) carries host decisions to guests. [World Rules](../World-Rules/README.md) controls effective policy. History can explain an event. It grants no permissions. |

## Layers that must survive a return

1. **History before arrival.** Keep an immutable, versioned baseline or reproducible recipe plus pinned exceptions, event links, site IDs and original component slots. Generated history is distinct from the Chronicle of events experienced in play.
2. **Present world.** Store accepted changes keyed by world, site, assembly, slot and instance. Include removals, repairs, transforms, joint state, service links, protection, inventory references, processed time intervals and revision. Empty or salvaged slots need explicit removal records. A new installed part gets its own identity in the existing slot.
3. **Knowledge.** Preserve observations, authorized copies, reported claims, timestamps and corrections separately. A player's speculation never changes the baseline. Host synchronization must avoid sending undiscovered history, private media or a quest solution as ordinary presentation data.
4. **Appearance.** Choose compatible assets from the admitted palette. Rendering tiers and content availability cannot change physical decisions. A missing kit gets a compatible approved fallback with identical contact or a clearly bounded unavailable operation. Preserve the saved record. Refuse an unsafe load with recovery rather than silently deleting a home.

## Commit a single repair

Inspect a window in a damaged mill. The client previews a frame, clearance, cost and effect on remaining glazing. On confirmation send an operation ID, world and rules revisions, expected site and slot revision, selected part, desired state and actor credentials through existing commands. The standalone authority or host performs the following.

1. Check for an earlier receipt. Return the same outcome on retry. Validate authority, role, protection, distance, access, loaded dependencies, source custody, live power, water pressure, occupants, fit and support.
2. Reserve the selected inventory and affected slots. Compute supply, residue, routing and support changes together. If a cut changes water or an attachment, include the respective owners. Reject a stale revision, collision, blocked exit or full output path with a specific reason. Release reservations on rejection.
3. Publish one durable result with old and new revisions, source debit, installed instance, recovered stock, changed structure and service state, operation receipt and eligible history event. On interruption restore the complete before or after state. Trigger audio, journal suggestions and NPC observations only from the accepted result.
4. Rebuild affected collision, navigation, interaction targets, occlusion, lighting, shelter, flow access and service paths coherently. Remove obsolete grapple points and recheck occupied attachments before replacing their support. Keep players on a safe surface. Reconcile prediction and return input even on failure.

A race between salvage and repair has one winner. The losing player retains stock and receives the updated state. A repair consumes only the selected unit from a stack. Reopening the site never places an original behind its replacement.

## Unloaded work and long saves

Use Continuum's selected elapsed-time policy. A paused world does no offline work. Bound catch-up by recorded supply, flow, head, weather, outages, damage, storage and maintenance events. Split at a stopped wheel, full rack, depleted input or changed release. Advance only when the owners can account for the interval. Persist the last processed boundary with output. Never apply a hosted interval again at login. A silent mill can preserve a pending uncertainty instead of inventing production.

Separate old seeds from new generation rules. New history on an existing world requires a compatible, explicit migration or independent fork, with backup, dry run, occupancy conflicts and preserved IDs. Never spawn a castle over a cottage. Preserve private media permissions across branches. Missing content, disk failure or invalid schema must leave a recoverable prior save. Compare long-term growth using [Evermore](../Evermore/README.md).

## Qualification matrix

| Test | Vary or interrupt | Required result |
| --- | --- | --- |
| Seed and order | Reverse tile order, worker scheduling, land vs sea arrival, art tier, install optional art | Same normalized authoritative history, bounds and navigable connections. A second seed and an impossible site give explainable differences. |
| Architecture | Swap one module, flip hinge, remove roof, inspect from below | No floating debris, duplicate wall, ghost collision, stale shelter or blocked escape. Wrong thickness fails clearly. |
| Custody | Select one marked unit from 100, salvage, remelt, retry across disconnect | One debit, correct identity or descendant, accounted residue, no second collectible. |
| Shared repair | Race two guests and cut power before acceptance | One durable decision, reconciled stock and correct late join. Compare host migration only if supported. |
| Conservation | Divide 40 L between two requests for 30 L, stop one drive, run until storage fills | At most 40 L withdrawn. Track passing water separately. No duplicate energy, stock or downstream discharge. |
| Discovery | Remove a document, relocate an artifact, protect a photo, replay a recovered song | Another trace still works. The original stays moved. Knowledge and performance never duplicate a possession or recording right. |
| Optional play | Ignore every lead, establish another home, visit the old site a season later | No forced tasks, penalties, lost property or fabricated repair. Natural changes have causes. |
| Long return | Evict both banks, rejoin, roll a season, restart cold, fork before a flood | Restored and untouched sites retain distinct histories. Branches cannot exchange stock. |
| Presentation | Walk, run, sail, glide and turn inside a doorway on target hardware | Record streaming stalls, frame times, memory, draw cost, collision readiness, motion clarity, canopy contrast, shadow leaks and audio transitions. Compare against the same route without the site. |

Use [guide 34](../34-TANGIBLE-PLAYABLE-PROGRESS.md) and [performance qualification](../26-PERFORMANCE-QUALIFICATION.md). Record revision, build, mode, seed fixture and settings, steps, units, error tolerances, before and after values, failures and first unsupported step. Distinguish portable, editor, private build, published package, multiplayer and owner visual acceptance. All tests here are **NOT RUN**.
