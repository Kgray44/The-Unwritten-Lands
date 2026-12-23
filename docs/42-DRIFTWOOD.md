# 42 · Project Driftwood

> **[Driftwood II · Under Sail](106-DRIFTWOOD-II.md)** expands DW07 and DW08. Keep the lug-equipped canoe and add a separate centerboard sloop. Start with [the existing model checks](112-UNDER-SAIL-QUALIFICATION.md) and [First Voyage](113-UNDER-SAIL-FIRST-VOYAGE.md).

Owner authorization, 18 December 2026. Active assignment under [The First Expedition](35-FIRST-EXPEDITION.md). See [the delivery log](STATUS.md) for actual availability.

## First playable route

Float a small native canoe in protected water, board from a dry accessible edge, paddle left and right, coast, turn and step back onto the bank. Keep the explorer possessed with an upright capsule during the first trial.

Use [Stillwater 01](92-STILLWATER-01.md) for a future measured lake crossing. Start with the sheltered landing, sample the shallow shelf and deeper transect, then check the inlet and outlet separately. Record obstructions, draft and recovery under [SW12](93-STILLWATER-QUALIFICATION.md). Continue controlled trials independently.

## Integration

[Cargo and passage](119-CARGO-AND-PASSAGE.md) defines future secured loads, automatic stowage, individual control and a shore recovery requirement. Driftwood retains vessel physics. Verify custody and save recovery before carrying valuable stock. Keep existing solo canoe access independent.

Own `Source/UnwrittenLands/Driftwood/`, corresponding isolated tests and original assets. Request a shared hook through Core. Use the `driftwood` role on the existing Unreal lease.

Use a single world and instant for each bounded group of hull samples. Clip displacement at both waterline and bed. Apply drag to relative point velocity with angular motion. Record water reaction separately until accepted. Authority validates seat reservation, strokes, collision and safe dismount. Embodiment owns pose, Free Gaze owns ride framing and Wayfinder owns remapping.

[Causeway berths](Causeway/Anchorage.md) and [lock passages](Causeway/Waterway.md) use Driftwood’s actual hull, seats, draft and boarding state. Return measured clearance and mooring loads. Check both a moving gangway and an interrupted lock cycle before claiming a navigable service.

## Evidence and follow-through

Begin at four hull points plus one blade. Check draft, a dry contact, shallow grounding, drift, zero relative flow, mirrored yaw and outlet passage at two time steps. Reject mixed worlds and invalid samples. Check a second observer, disconnect and recovery. Report one-way coupling honestly.

Extend to load distribution, multiple occupants, docks and wind-driven sailing after separate righting, sail force and rudder tests. Keep ordinary walking and shore limits intact.

Return the exact revision, dependencies and activation, ordinary gameplay evidence, measured cost and rollback under [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md). Core publishes the combined build.

## Detailed design and milestone requirements

Owner-authorized, 2026-12-18. [35](35-FIRST-EXPEDITION.md) · [Confluence](33-CONFLUENCE.md) · [Free Gaze](32-FREE-GAZE.md) · [Embodiment](20-EMBODIMENT.md) · [43](43-EXPANSION-INTEGRATION.md). Development of real in-game canoeing starts now; sailing architecture and feasibility can begin concurrently. This is a game approximation and staged verification, not real craft safety or performance certification.

### First controlled flotation

Read current Confluence WaterQuery v1 and the first four-hull-point/one-blade feasibility fixture (do not overwrite the measured results or claim real hull proof). Use Core-approved water adapter on shared authoritative time/world: valid/dry/outside, body ID, bed surface, instantaneous depth/normal, local combined velocity and documented mean/wave approximations. Outside is unavailable, dry contributes no water force. Never infer discharge, independently separated orbital velocity or wave phase speed from the combined velocity. Batch stable sampling per physics step, avoid repeated query copies, handle travel/discontinuity and preserve wade policy. Use one world/water field, not a private visual ocean.

Design original or licensed editable wooden canoe, plausible dimensions, watertight displaced volumes/approximation, mass, center of mass and inertia tensor, center of buoyancy, non-overlapping hull sample volume, occupancy/load and draft. Compute upward buoyancy rho*g*submerged volume at submerged centroids (bounded by hull volume and valid bed/water). Moment r×F about center of mass. Compare equilibrium displaced mass, pitch/roll restoring moments, yaw, angular motion, hydrodynamic drag relative to water at hull points, damping, drag limiting and timestep stability; no duplicate force application at overlap or wave speed used as propulsion. Ground via actual collision, not hacked buoyancy or teleport. Distinguish one-way force model from conservation: diagnostic opposite impulse only until Confluence accepts actual transfer. Test multiple step sizes, calm water equilibrium, passive drift, zero relative motion, waves, cross-current, mirrored strokes and perturbations. Four hull points/one blade feasibility ceiling for existing fixture remains until measured new model cost justifies expansion; new craft representation incrementally verified.

### Actual canoe and boarding

Stable craft type/instance ID, hull assets and LOD, physical state, transform, linear/angular velocity, seat/occupant stable IDs, controls, ownership/access, water query validity, launch/dock and last authoritative time. Native rigid-body implementation compatible with Core authority. First unoccupied game hull, then ordinary player controls: approach/inspect → contextual board valid stationary/safe position → seat and grip pose → active paddle input → leave safely onto valid ground or appropriate recovery. Verify range, overlap, seat and permission server-side; cancel/reject without leaving camera locked, disabled movement or orphaned seat. Core coordinates possession/movement/collision, Embodiment actual seated balance and hands/boarding/exit, Free Gaze local camera comfort/horizon stability independent observation, Wayfinder prompts and real remappable controls. Avoid rigid camera attachment to every hull tilt. Restore ordinary character perspective and input on dismount, capsizing or missing assets; don't force player into unsupported deep-water swimming.

### Real paddling

Develop paddle geometry/hand pose, blade entry/exit and thrust from relative water/blade velocity including angular motion. Use blade-normal component, submerged area, physically bounded drag/impulse at blade, torque and direction, dissipative model; mirror stroke reverses yaw and port/starboard behavior. Apply force to hull via occupant/paddle constraint or explicit agreed model; not a predetermined movement animation. Stroke timing and direction, alternate sides, steering, braking, reverse, glide and inertia, collision, water impact/ripples/splash from actual contact. Correlate animation and force without tying physics to render frame rate. Two paddlers eventually independently input, server combines permitted forces, secure seats and disconnect recovery. Passenger mode where supported. Check no thrust out of water, cancellation, finite force, stall, co-moving drag and no energy gain due to timestep. A cosmetic wake is not conserved fluid impulse; label one-way coupling.

### Progress from calm to challenging water

Calm pond and sheltered cove first, stable waterline/draft and ordinary boarding; moving stream/drift, current gradients/cross-current, river mouth with valid water overlap, coastal waves and increasing roughness. Shallow grounding, gravel/rock collisions, beach launch/dock, appropriate wakes/displacement and spray. Test hull recovery and safe return; capsizing only with coherent recovery mechanism, not mandatory risky conditions. Physical accuracy claims limited to calibrated fixture/modes. Do not immediately expose Ocean Tempest boating without qualification. Future exploration of nearby islands only where world geography and streaming readiness support it. Homestead coordinates docks/mooring/launch/storage and future construction of vessels; no duplicate hull solver.

### Sailing architecture and bounded feasibility

Start design and offline models now using actual shared wind and water fields; promote after initial hull authority/collision/stability proof. Optional original sailboat geometry; no branded design requirement.

Track true local wind and apparent wind (wind velocity minus craft point velocity in consistent frame). Resolve aerodynamic forces from relative airflow, sail orientation/trim, bounded lift/drag coefficients and area, center of effort and moment, mast/rig and loads model where supported. Distinguish true/apparent wind and heading; hull drag and leeway, keel or centerboard lateral resistance/forces, rudder flow and torque, heel/restoring moment, trim and sail handling, tacking/jibing, points of sail, windward angle, waves/current and steering. Use explicit conventions, limits and calibration; apparent wind is not free motor thrust. Qualify no wind/calm, downwind, beam/broad reach, close reach, irons/no-go, mirrored tack, current-only drift, stall, sail ease/depower and safe turn. Do not claim fully realistic sailing physics from a single coefficient or visual sail animation. Reusable instruments (compass, anemometer, bearing/map) coordinate Explorer, with meaningful wind and boat readings exposed through Wayfinder. Preserve physically grounded, optional complexity and intuitive player controls.

### Authority, persistence and performance

Core/host owns canonical watercraft rigid-body motion and all force application/integration, boarding/seating and interactions, with appropriate input prediction/reconciliation. Local views/pose/cosmetic spray may remain independent, never override shared craft state. Validate separate player controls, mirrored views, host/peer state, join/reconnect, removal/access, seat cleanup and loss of occupancy; no per-frame high-detail water vertex replication. Save durable craft identity, version, valid transform/velocity where policy permits, occupants via validated re-entry, dock state, controls and last timestep; incompatible assets use safe fallback, preserve IDs. No invisible canoe dropping when camera away. Living Lens separates resident hull/animation/wake from active authoritative physics; bounded queries per step, pooling, physics relevance and safe no-camera/quiet-state policy with continuity. Measure 1/2 craft and observers, current/roughness, memory, body query time and whole-game tails.

### Delivery

Use Core-assigned Source/UnwrittenLands/Driftwood/, negotiated content roots and Tests/Driftwood, isolated controlled labs; Core owns Confluence, shared physics/input/world/save/replication and publication; verify existing classes and exclusive asset paths. Return pinned patches and documented narrow water adapter requests.

| Slice | Playable/qualification outcome |
|---|---|
| DW01 | Extend bounded float fixture and first ordinary unoccupied canoe in valid water |
| DW02 | Stable real hull draft, passive drift, ground contact, roll/pitch and timestep tests |
| DW03 | Contextual board/seat/leave, recovery, independent camera and validated occupant state |
| DW04 | Actual paddle forces, steer/stop/reverse in calm sheltered water |
| DW05 | Stream/current/wave/shore and obstacle response, real contact/wake |
| DW06 | Two occupants with independent strokes, saved craft, docking and pair authority |
| DW07 | Sailing force/rig/keel/rudder offline feasibility using actual wind sample semantics |
| DW08 | First controlled sailing craft/rig/trim, points of sail, tacking and later marine exploration |

Begin DW01–DW02 and paddle/pose and sailing fixtures now; live enablement requires corresponding physics/authority/input/recovery checks, not full watershed completion. Show actual normal-build launch, board/paddle/turn/return in video and data on craft state, current/wave conditions, timestep, uncertainty, CPU/GPU/queries and rollback. Controlled fixture and native play evidence stay separate.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Coordinate mooring, winches, ropes/cables, attachment supports and powered devices via Homestead/Ingenuity with approved vessel forces/authority; no duplicate rope/water/vessel solver, and no requirement to wait for all engineering before independent canoe/sail improvements.

## Future grapple loads · T08

For [Project Tether](65-TETHER-INTEGRATION.md), Driftwood applies the accepted impulse once at the approved hull point and retains ownership of yaw, grounding, water-relative resistance and seating. Require a supported load path onboard. Compare an empty hull pulled from shore, a fixed tree pulling a boat, two free boats and reversed bow offsets before adding currents. Preserve recovery and dismount. This integration is independent of first paddle acceptance.

## A boat from a particular tree

[From Tree to Water](132-ARTISAN-TREE-TO-WATER.md) first fits a made paddle to a ready canoe, then delivers a bounded hull from retained material. Driftwood validates displacement, mass distribution, stability, stroke and recovery. Compare changing retained mass and moving an unchanged load separately. Keep ready craft and ordinary boarding independent of manufacture.

## Shelter under sail

Sample local air at the moving rig. Enter a lee, slacken the sail and recover on open water while current and inherited swell continue. Keep ordinary canoe strokes available without aerodynamic layers.

[Living Air · world responses](Weatherglass/Living-Air/Consumers.md)
