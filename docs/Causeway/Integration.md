# Causeway · Shared systems and implementation boundaries

[Project guide](README.md) · [Field tests](Field-Tests.md) · [Expansion contracts](../43-EXPANSION-INTEGRATION.md)

Causeway describes how civil works connect places and provide a service. Use the existing native UE5 game, editor and world. The following records and responsibilities are proposed interfaces. Core confirms actual names, compatible versions, writers and branch scope before implementation. Linked PRs describe adjacent proposals. A mention of a future project does not grant a dependency, lease or running system.

## One owner for each fact

| Existing or planned partner | What Causeway requests or shares |
| --- | --- |
| Genesis Core, Continuum, Atlas and [Living Lens](../27-LIVING-LENS.md) | Authoritative world identity, region revisions, persistent changes, host commands, collision readiness, travel prediction, distant advancement and one integration and publication path. |
| [Living Landscape](../36-LIVING-LANDSCAPE.md), [Earthworks](https://github.com/Kgray44/The-Unwritten-Lands/pull/109), Underworld | Survey and formation targets, excavation receipts, geology, tunnel cover, spoil, revised terrain and multi-level contact. Causeway keeps the operating route. |
| [Homestead](../40-HOMESTEAD.md) | Individual parts, placement, foundations, support graph, permissions and removal. Return solved ratings and closures to the same assemblies, including bridges and docks. |
| [Ingenuity](../41-INGENUITY.md), [physical assembly](../45-PHYSICAL-ENGINEERING.md), [Tether](../63-TETHER-ROPE.md) | Machines, actual ports, optional snapping, compatibility, shafts, pipes, cables, gears, loads, circuits and power. All devices use Ingenuity's common line for lifts, cranes, cableways, restraint and mooring. Tether owns the field tool. |
| [Confluence](../33-CONFLUENCE.md), [Stillwater](https://github.com/Kgray44/The-Unwritten-Lands/pull/94), [Driftwood](../42-DRIFTWOOD.md) and [Under Sail](https://github.com/Kgray44/The-Unwritten-Lands/pull/99) | One water ledger, current stage, bed, wave and flow samples from the water owner. Driftwood owns vessel forces, occupants and handling. Share dock, channel and lock envelopes. |
| Material Science, [Quartermaster](https://github.com/Kgray44/The-Unwritten-Lands/pull/100), [Artisan](https://github.com/Kgray44/The-Unwritten-Lands/pull/102) | Common material keys, section properties, stock lots, dry mass, moisture, carriage, custody, fabrication, energy and byproducts. A bridge beam remains that individual beam after installation. |
| [Explorer’s Journey](../37-EXPLORERS-JOURNEY.md), Navigation, [Wayfinder](../53-WAYFINDER-II.md) | Authorized map coverage, station and elevation displays, shared construction geometry, fieldbook diagrams and contextual controls. Keep private journals, notes and photographs separate. |
| [Embodiment](../20-EMBODIMENT.md), [Touchstone and Traverse](https://github.com/Kgray44/The-Unwritten-Lands/pull/107), [Kestrel](https://github.com/Kgray44/The-Unwritten-Lands/pull/95) | Reach, hands, seats, moving contact, camera comfort, detachment and recovery, followed by an explicit glider launch handoff. |
| [Environment](../15-ENVIRONMENTAL-SIMULATION.md), Solstice, [Weatherglass and Instrumentation](https://github.com/Kgray44/The-Unwritten-Lands/pull/110) | Shared time and local wind, shelter, temperature, humidity, pressure, precipitation, stage and exposure. Read instruments with quality and timestamps. Forecast uncertainty differs from actual forcing. |
| [Verdant](../54-VERDANT-II.md), [Hanami](https://github.com/Kgray44/The-Unwritten-Lands/pull/108), Succession, wildlife and Echoes | Keep-out trees, roots, habitat crossings, desire paths, revegetation, abandoned works and optional restoration. Preserve natural alternatives to developed corridors. |
| Fellowship, World Rules, Accessibility and Recovery | Shared permissions for survey, build, dispatch, operation, damage and retirement. Local motion, input and assistance options. Explicit recovery for stranded occupants and equipment. |
| Resonance, Fidelity, Radiance and Optimization | Publish actual contact, wheel rate, tension, stage, load, operating state and occlusion references for sound and motion. Evaluate in ordinary travel, at distance, under storm light and after return. |

## Proposed durable records

| Record | Durable facts | Rebuild or validate on realization |
| --- | --- | --- |
| Survey / plan | World and datum, author and visibility, alignment revision, stations, control points, pinned features, units, sampled source revisions, rule version and accepted sections | Terrain and water samples, forecast, cost estimate, drawn sections and stakes |
| Route segment | Stable ID, endpoint IDs, direction, layer and vertical profile, type, assembly references, gauge or connection class, surface, speed and clearance restrictions, lifecycle and revision | Spatial lookup, sweep, contact, grade, neighbors and route cost |
| Junction / crossing | Explicit ports, allowed transitions, route conflicts, actuator references, lock state and occupancy tokens | Physical detection, signal indications and safe permission to proceed |
| Structure / service | Reference to support and device IDs, rating scope, condition, control mode, work orders, service priority, validated last event | Forces, current capacity and availability from domain owners |
| Carrier / order | Stable actor and manifest references, direction, position along link, service, next stop, custody transaction, seats, reservations and service clock | Actual fit, braking margin, boarding and cargo reconciliation |
| Regional handoff | Owner region, adjacent boundary IDs, last committed sequence, game time, pending transfer IDs and acknowledged revisions | Continuity, availability, stale events and outstanding receipts |

A road above a rail tunnel never creates an interchange just because two lines cross on a map. Connect through compatible ports and explicit junctions. Retain distinct water, traffic, support, power and signal graphs tied by references. If an edge splits, map old stations to successor IDs, remap orders and preserve lineage. Occupied pieces cannot disappear underneath a train.

Use SI internally with explicit conversions at engine and display boundaries. Distinguish projected and traveled distance, absolute and relative elevations, degrees and percent, force and mass, torque and work, power and energy, water stage and pressure. Include sign, time, validity and source on measurements. Reject nonfinite values, invalid dimensions and mismatched worlds. Preserve old recipe versions, editor-authored overrides and named locations.

## Commit work once

1. **Preview.** Query versioned data without mutation. Show changed terrain, assemblies, service interruptions, stock and the maximum known area of effect. Reject unsupported claims. A proposed culvert cannot certify flood safety.
2. **Reserve.** The standalone authority or host checks caller, reach or authorized remote station, role, consent, revision, rule set, compatibility, stock, access, capacity, occupancy, support, hydraulic consequences and escape. Use bounded reservations and a unique action ID. Reject stale inputs with a localized explanation.
3. **Apply.** Commit one manageable section with the world edit, material transfer, support links, downstream obligations and durable receipt together. If several owners participate, use a recoverable pending transaction followed by idempotent acceptance. Before commitment, release failed reservations. After commitment, finish or compensate explicitly. Do not silently roll back another player's later changes.
4. **Commission.** Verify terrain, collision, support, clearance, signals and domain readiness before marking the section open. Construction access can be narrower than public access. An incomplete or isolated study cannot appear as a working line.
5. **Operate.** Update occupancy, service, incident and custody by ordered changes. Repeat requests return their existing outcome. A stale client can predict a ghost, never grant passage. Shared cargo and assets have one owner even if several players see them.
6. **Save and recover.** Use Core's versioned atomic world save and prior recoverable checkpoint. Preserve IDs and references through migration. Reconcile pending receipts and reservations, restore current occupants and physical state, then enable service. Unknown schema or missing content preserves data, closes affected work and explains recovery. Never silently regenerate.

## One world at distance

Simulate active contact and moving loads in detail near players. Keep topology, occupancy, energy, water, wear, material, time and queued decisions in distant regions. Store one authoritative link owner across boundaries. Both neighbors refer to the same crossing transaction. Never integrate the same interval in both detailed and coarse representations.

Advance to the earliest event that can alter an assumption. Examples include a train entering a block, a tank filling, a gate reaching a stop, a downstream level change, a gust affecting an exposed cabin or a work order running out of bolts. Validate analytical steps against a continuous reference. When an interaction lacks a valid coarse approximation, retain necessary simulation or hold at the last consistent boundary with the reason recorded. Never manufacture flow, power or elapsed deliveries.

Predict ahead using current speed, downhill stopping envelope, switch options, network delay and realization time. Prepare collision and recovery on both sides of a moving support, including behind the camera and around other players. Slow to a verified stop before unavailable track. Reconcile without visible jumps or double-applied velocity. Never expose an unready crossing for a prettier view.

## Authoring and presentation

- Reuse high-quality lawful modular assets for timber, masonry, retaining walls, rails, rolling stock, cranes, lift cabins, dock hardware, vessels and machinery. Keep original art direction and the natural detail expected at Lantern Hollow. Record provenance, license, allowed distribution, dependencies, scale, pivots, sockets, collision, material variants, LOD and fallback. Keep restricted source art and personal paths out of the public repository.
- Expose native UE5 Data Assets, Blueprint assemblies, splines and editable material or PCG parameters. Preserve hand overrides. Validate templates against actual geometry, supports and compatible connectors. Replaceable parts remain selectable after instancing or distant simplification.
- Give the drawing an in-world counterpart. A staked curve, a sagging cable, a gate rod, a working semaphore and a lamp should agree with the diagram. Offer keyboard and controller parity, accessible units, high contrast, text alongside colors, captions, reduced motion and an uncluttered first-person view.
- Compare identical routes with and without the addition. Capture CPU and GPU frame times, hitch tails, memory, streaming, physics, draw and replication costs across a busy yard, moving cabin, water crossing and distant vista. Check moving cables, sleepers, spray and fine edges in motion. Agree thresholds with Core before qualification. Visual proxies never change authoritative operation.
