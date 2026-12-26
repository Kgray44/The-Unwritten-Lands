# 40 · Project Homestead

> **Wayfinder** · Use [Ink & Earth](82-WAYFINDER-III-INK-AND-EARTH.md) for presentation and interaction. [Guide 53](53-WAYFINDER-II.md) replaces prototype player-facing construction menus and F-key harness with a visual catalog, real world placement ghost and feedback, contextual object use, intuitive remappable controls, optional snapping/fine placement, edit/remove/recovery. Preserve the developer harness, validation, permissions, supports and save contracts; Wayfinder builds the presentation through approved Homestead adapters. Editor-trial coverage is not a shipped feature.

Owner authorization, 18 December 2026. Active assignment under [The First Expedition](35-FIRST-EXPEDITION.md). See [the delivery log](STATUS.md) for actual availability.

## First playable route

Choose dry ground for a small campsite, preview a shelter, rotate, place and remove it. Give a concrete reason for an invalid footprint. Verify a placed shelter can be found on return.

## Integration

[Architect](Architect/README.md) extends construction design with editable rooms, solids, members, furnishings and paths. Homestead retains placed records, stable anchors, support, use and removal. Route the [one-beam test](Architect/Willowbend.md#one-beam) through this same host and save path. [Atelier](Atelier/README.md) may supply an approved plan only. The new design adds no playable credit to HS01–08.

For future functional storage use [the ledger](117-QUARTERMASTERS-LEDGER.md) and [shared custody](121-QUARTERMASTER-INTEGRATION.md). A shelf is a real support. Local building honors reserved pieces and a dismantled shelf preserves its contents. Keep free construction available.

Own `Source/UnwrittenLands/Homestead/`, corresponding isolated tests and original assets. Request a shared hook through Core. Use the `homestead` role on the existing Unreal lease.

The host repeats footprint, headroom, substrate, overlap and support checks. Use the existing terrain and water samplers. Persist a bounded versioned record through Core’s Waymark path only after admission. Identify anchors by persistent structure GUID and fixed socket. Ask Ingenuity to veto removal while an attached assembly needs support. Keep any framed personal photograph private.

[Causeway bridges](Causeway/Span.md) and [harbor works](Causeway/Anchorage.md) extend the same support, placement and permission checks. Link the actual seats, foundations, moving decks and gangways to route clearance. Before removing a support, account for occupants, connected services and the remaining way out.

## Evidence and follow-through

Attempt placement on a steep face, in a channel, across a player, beside a valid structure and over a support seam. Exercise cancellation, stale request, removal, join and corrupt restore with rollback. Preserve older waymarks.

Build furnishings, framing, shelter response and dock clearance on the accepted support graph. Require a safe approach and egress before linking a watercraft.

Return the exact revision, dependencies and activation, ordinary gameplay evidence, measured cost and rollback under [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md). Core publishes the combined build.

## Detailed design and milestone requirements

Owner-authorized, 2026-12-18. [35](35-FIRST-EXPEDITION.md) · [world identity](03-WORLD.md) · [architecture](07-ARCHITECTURE.md) · [Ingenuity](41-INGENUITY.md) · [43](43-EXPANSION-INTEGRATION.md). A place to stop and spend time, and homes worth returning to. Construction and furnishing are now active development; no compulsory survival-crafting grind or prebuilt technology tree.

### First experience: temporary camps

Allow a voluntary campsite in plausible supported terrain. Place lantern, campfire, tent, sitting surface, small table and basic equipment. Actual placement, geometry, light, sound, shelter/ground response where modeled, interact/sit and persistent record. A fire is an in-game visual/heat/light feature, not a real-world fire guide; no mandatory warmth, hunger, thirst, exhaustion or sleep penalty. Avoid permanently changing protected geography for temporary equipment. Distinguish temporary, portable and durable items, owner/permission, placement limits and cleanup/cancellation. Explore, set camp, spend time together, view photographs and leave/revisit.

### Construction architecture

Use Core-approved authoritative placement command and persistent region/entity delta contract. Each buildable type has stable ID/version, geometry/material, bounds/collision, sockets/attachment/snap rules, support model, permission/edit policy, cost/limits where applicable, native editable asset, lifecycle and fallback. A placed instance has world/recipe ID, stable entity ID and revision, owner/access policy, canonical transform, connected IDs, durable configuration, last relevant simulation time and validity. Existing canonical terrain and authored overlays remain protected. Construction deltas may affect only authorized world regions; no automatic generator rerun on homes.

Player workflow: select → preview ghost → rotate/snap or free placement → evaluate support/terrain/clearance/overlap/permissions → explicit confirm → server validates current revision and applies atomically → visible feedback and persistence. Invalid preview explains actual reason; server rechecks range, finite transform, collision, budget and ownership; concurrent requests cannot place overlapping duplicates. Cancel leaves no orphan or locked input. Edit/relocate/removal explicitly authorized and validated; protect occupied, shared, load-bearing or connected structures, provide understandable confirmation and undo where safe. No arbitrary use of another player's home or silent deletion of dependent components. Use existing shared contextual controls and Wayfinder presentation. Placement preview is local; it does not grant authority.

### Architectural modules and materials

Original coherent architectural vocabulary (timeless wood, stone, metal, glass, other appropriate materials). Modular foundations, floors, walls, doors, windows, beams, columns, roofs, stairs, railings, decks, platforms, bridges and docks. Consider native connection/snap grids, attachment compatibility, material variants, rotation, dimensions, slope/terrain adaptation, waterproof setting and structural continuity. Support native editor authorability and asset manifests/LOD. Actual functional doors/window/light interaction, not simply visual prop where action claimed. Avoid copying building assets/menus from commercial games.

Structural approximations: explicit support graph, foundation contact, connection/load path, supported spans, material capacities/limits, stability and relevance. Start with plausible lightweight graph/rules, not finite-element model or claim building-code-grade structural analysis. Validate disconnected foundations and unsupported spans, removal/cascade behavior and collision, optionally expose margin as approximation. More detailed optional engineering can extend; later buoyant/anchored floating structures coordinate with Driftwood and Confluence. Keep unsafe placement rejected or explicit sandbox fixture, not accidental physics collapse into players.

### Reusing historical architecture

[Echoes](Echoes/Restoration.md) shares the construction kit with player homes. Identify a persistent slot separately from its installed part and mesh. Accept compatible supports and openings under the same rules for repair, new construction and salvage. Preserve material custody and record replacements. A surveyed [plan](Daedalus/README.md) grants no free stock or permission to claim a property. Protect player buildings by default. Leaving home is never consent to decay.

### Interior and furnishing

Allow chairs, tables, beds, shelves, storage, lights, decorations, functional equipment, framed player photographs, windows and views. Storage initially simple actual available containers/records under shared Core storage/permission contract, not a second inventory economy. Coordinate Embodiment for sitting, doors, manipulation, furniture poses and safe exit. Field Camera/Wayfinder provide explicit chosen photo reference or user-authorized display copy, no default publication of private journal/images, missing image placeholder with intact original record. Home layout, names and furnishings persist across saves. Interiors should show believable lighting and acoustic transitions, actual use of doors and windows, native collision and camera obstruction handling.

### Environment, engineering and watercraft

Coordinate Core's environmental shelter and exposure queries: rain interception, wind shelter, interior/exterior lighting and audio, moisture/drainage, ground/water suitability where supported. Distinguish physical shelter from visual rain suppression; don't implement competing climate or time. Construction interfaces provide approved mounts/ports, clearance and permissions to Ingenuity for aqueduct/channel, pipes, valves, pumps, machinery foundations, shafts/gears, water wheels, electrical conductors and workshop equipment. Homestead owns placement/support, Ingenuity device/physical networks; Core Confluence owns live hydraulic flux/stores and bed changes. Destroying a mount must safely disconnect/stop equipment via shared contract, never silently drop energy/state. Driftwood coordinates dock, mooring and watercraft storage/launch, future player-built craft; no duplicate vessel solver.

### Persistence, multiplayer and scaling

Version durable deltas; validate world ID/recipe/asset version, finite transform, relationship validity, missing asset fallback (preserve ID/configuration), atomic save/recovery, no loss of homes during generator change. Host validates operations, permissions, simultaneous edits and network replication deltas; join/reconnect consistent structure digest and collider readiness. Local previews/settings remain local. Preserve solo/offline, older saves and manual editor assets. Optional shared construction and home access by permission.

Living Lens: use spatial partitions, stable buildable identity, hierarchical representation, native mesh/material reuse, indoor/exterior and indirect shadow/audio relevance, resource admission, safe collider readiness, bounded lighting/shadow cost and stream/unload. Offscreen home and attached authoritative machinery persist; no camera-dependent deletion or loss of stored data. Coordinate quality tiers across players; compare stock/conservative fallback, travel/reentry and loss/reload.

### Milestones and evidence

Use Core-assigned Source/UnwrittenLands/Homestead/ and negotiated content roots, isolated maps/records. Core owns shared terrain/default map, authoritative schema and publication; Wayfinder placement UI and remapping; Embodiment interaction poses.

| Slice | First ordinary-play result |
|---|---|
| HS01 | Place and use temporary lantern/fire/tent/sit surface; cancel/remove safely |
| HS02 | Valid placement preview, rotate/snap/surface checks and actual floor/wall/foundation |
| HS03 | Small shelter/cabin with roof/door, enter/exit, supported structural rules |
| HS04 | Functional light, chairs/table/shelf and actual framed photo path where permitted |
| HS05 | Save/reload/move/edit/remove, shared permissions and conflict recovery |
| HS06 | Bridges, decks, stairs, docks and environmental shelter queries |
| HS07 | Engineering mounts/connections and watercraft mooring compatibility |
| HS08 | Larger persistent home and optimized representation, normal package and relevant pair |

Start HS01/HS02 immediately; expand architecture, structural models and furnishings concurrently when safe. Actual game video of place/rotate/confirm/enter/use → save/restart/return; reject invalid location and occupied/removal errors, show access and controls. Compare terrain/weather effects and frame/streaming/resource cost. Missing network or shelter factors remain explicit. Core publishes via existing worker.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Provide independently placed component/mount/support/clearance and host transaction interfaces to guide 45; free transform, optional grid/surface/axis/connection snapping, precision, multiple candidate highlights and edit/cancel/route/assembly templates. Ingenuity evaluates actual physical geometry/material/constraints rather than requiring snap; Homestead validates support/permissions and removal; don't duplicate solvers. Ropes/winches, anchors, pipes, wiring and loads can interact with structures through approved interfaces; no energy duplication on removal/undo.

## Mounting a portable winch

The later [Tether mounting route](65-TETHER-INTEGRATION.md) requires a rated support and authorized transfer of one device between hand and structure. Show actual orientation and load compatibility with optional snap. Revalidate under server control. Prevent removal that would orphan a hanging load. Test interrupted placement, reloading a permitted rig and returning the device to hand without duplication.

## Fitting a workshop to the site

In the [Artisan contour trial](127-ARTISAN-CRAFTSMANSHIP.md), register the drawing against the current wall and ledge. Recheck supports and clearances before installing a shaped board, a carving cradle or a reused mast. Keep fitted parts individually recoverable. A [living span](130-ARTISAN-CULTIVATION.md) requires an approved load path and independent passage during growth. Preserve simple placement.

## 2026-12-22 · Earthworks design

[Earthworks](Earthworks/README.md) proposes graded pads, post holes, retaining walls, root cellars and cliff homes. Keep site preparation deliberate. Revalidate substrate, headroom, occupants, connected loads, utilities and supports on the actual changed floor before approving adjacent or underground edits. Respect protected homes and offer reinforcement or a revised cut. Use [recovered stone](Earthworks/Materials.md) with its source history intact.

## After construction · 22 December 2026

[Hearth](Hearth/README.md) extends supported furnishings with persistent arrangements, cooperative seating, albums and cooking. [Harvest](Harvest/README.md) uses real movable planters and protected beds. [Ember](Ember/README.md) consumes admitted roof, wall, glazing and opening changes. Move a loaded shelf, close a window and reopen the home after a restart. Verify local transforms, guest access, heat and acoustic transitions together.

## What passes through the doorway

Publish openings and obstruction only after placement or door movement is accepted. Check a vane inside and a mast above the roof. A preview cannot change the neighbor’s wind, and closing the door cannot instantly silence the whole hillside.

[Living Air · local flow](Weatherglass/Living-Air/Flow.md)
