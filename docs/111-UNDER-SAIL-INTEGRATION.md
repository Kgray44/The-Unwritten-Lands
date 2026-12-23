# 111 · One boat in one world

[Under Sail](106-DRIFTWOOD-II.md) · [Expansion contracts](43-EXPANSION-INTEGRATION.md) · [Productive execution](44-PRODUCTIVE-EXECUTION.md)

## Ownership and boundaries

This is one Driftwood expansion. The specialties below describe interfaces and responsibilities. They do not start workers, reserve branches, assign new leases or change current release priorities.

| Owner | Supplies | Must remain true |
|---|---|---|
| Genesis Core | Canonical world, physics step, authority, input integration, saves, leases and releases | One accepted pose and load history per boat |
| Driftwood | Hull, vessel controls, rig state, load distribution, clearance, movement and contact diagnostics | Preserve dugout saves, boarding and paddle controls |
| Confluence and weather | Validated water and air batches, body semantics and time | No private ocean, duplicate gust or fabricated flow |
| Ingenuity | Shared ropes, blocks, cleats, gearing and force receipts | External endpoint loads accepted once |
| Homestead | Berth supports, launch geometry, ownership and construction | A removed dock cannot leave a permanent invisible tether |
| Embodiment and Free Gaze | Grip, seating, balance, deck movement and independent view | One crew mass and one movement base per rider |
| Wayfinder and Explorer | Remappable intents, prompts, chart, camera and instruments | Local preferences never change another player's controls |
| World, art, sound and performance owners | Navigable sites, assets, weather cues, scalability and capture | Detail levels cannot change sailing performance |

Use Core-approved leaves under `Source/UnwrittenLands/Driftwood/` and `Tests/Driftwood/`. Negotiate shared file changes and binary ownership before editing. Keep [the existing canoe](42-DRIFTWOOD.md) available for A/B checks. Proposed records below are semantic fields, not claims about existing APIs.

## Data crossing the boundaries

| Record | Minimum contents |
|---|---|
| Vessel definition | Stable hull/version, sections, collision, dry mass and inertia, rig and foil geometry, fittings, limits, load presets, visual identifiers |
| Control intent | Craft and rider IDs, role generation, monotonically ordered input, requested action or axis, context, local timestamp mapped to host tick |
| Environment batch | World ID, body identity where supported, revision, authoritative time, point positions, valid/dry/outside state, surface, bed, normal, local velocity and wind |
| Accepted state | Craft ID, step, transform, linear and angular motion, control positions, actual boom and foil angles, reef, active line lengths, role generations, contacts and attachments |
| Presentation sample | Timestamp, sail section shapes and flow, tension, boom sweep, impact events, hand targets, wake sources and optional diagnostic flags |
| Persistent state | Schema, definition version, world-relative location, accepted motion policy, parts, wear if enabled, contents, berth IDs, line topology, control state and last valid recovery reference |

Treat Confluence's combined particle velocity as supplied. Optional wave, drift, discharge and reach data may be unavailable. Request extensions through [Confluence](33-CONFLUENCE.md). Never back-compute missing conservation quantities from visible waves. Record water reaction diagnostically until the receiving system actually accepts it.

## Crew and authority

1. **Board.** Host validates range, seat, access, collision, relative speed and exit viability. Reserve a seat with a generation. Transition into the pose and transfer mass once. If cancelled, expire the reservation and restore view, movement and inputs.
2. **Claim.** One active writer per helm, mainsheet, jib pair or other controlled mechanism. The owner can offer a role. Host validates acceptance and increments its generation. Reject stale commands after transfer. A passenger can always give up an operation.
3. **Sail.** Send rate-limited intents. Host clamps reach, travel, load and legal transitions. Use prediction for local hand and helm feel with bounded reconciliation. Interpolate observers from timestamped snapshots. Correct hull, attachments and riders together. Never replicate every cloth vertex, wake particle or rope segment.
4. **Lose a player.** Cancel held actions and release only their claims. Recompute load and available hands. If occupied, let the remaining player take control or use permitted helpers. If empty, ease or lower sail, resolve mooring or passive drift under the agreed unloaded policy and preserve a recovery reference. Disconnect cannot manufacture an anchor.
5. **Leave.** Validate a dry landing or a supported recovery. Restore the on-foot input map, movement base, pose and camera. Never detach into unsupported swimming. Reject re-entry using an old seat token.

First use validated seats and transitions with swept clearance. Add walking decks only after moving-base replication, collision and re-entry are proven. Separate seats and walking paths from the boom's hazard volume. Accept a new passenger's mass before assigning trim assistance.

## Mooring, anchor and tow

Begin with one checked painter and a valid cleat at a dry landing. Capture only within a reach, load and relative-speed envelope. Let line length, fenders and water support constrain the hull. Check hull swing, piles, board and mast during water-level changes. A quick moor may operate the line, never snap a distant boat to a dock.

Later, model an anchor's descent, bottom contact, available rode, turning circle, holding limit, dragging and retrieval. An unsupported bottom cannot set it. A tow or [Tether](65-TETHER-INTEGRATION.md) pull uses authenticated endpoint positions and the shared reaction path. Compare two free vessels, a shore tie and an off-center tow. On support deletion or distance discontinuity invalidate the exact endpoint generation and resolve slack safely.

## Saving and coming back

Save a coherent host snapshot. Load the hull and compatible versioned parts before attaching lines or occupants. Validate the body, bed, clearance and attachment IDs against the restored world. Recompute mass and hydrostatics. Revalidate all seats. Never replay queued inputs or restore stale velocities into an unseen collision.

If the dock vanished, release its attachment and preserve the boat and contents at a validated location. If the route is unavailable, retain the original record and offer the last valid berth. Preserve unknown part data for migration and provide a reversible stock fallback. Keep far-away boats persistent. Explicitly define unloaded simulation or safe suspension before shipping long passages. Camera culling is never authority to freeze an occupied vessel.

## Cost and rollback

Measure fixed-step cost, queries by type, collision sweeps, cloth, material and shadow cost, audio voices, network bytes, memory and frame-time tails. Compare 0, 1 and 2 boats with the same route, camera and weather. Include a shore observer and a close first-person tack. Capture actual output and internal resolution. Trim invisible details, pool wake effects and lower remote visual frequency before sacrificing local controls or authoritative contacts.

Keep the sloop definition, advanced air sampling, animated rig and optional refits independently reversible. Preserve the stock canoe and the last playable route. When reverting a feature, retain its save payload and show a compatible fallback. No global packaging wait or release claim follows from this design.

## One headland crossing

Synchronize one mast, one moving sail and a sheltered shore instrument in LA06. Delay one observation and compare across a reconnect. Steering and aerodynamic authority follow physical samples even if the chart is stale.

[Living Air · field tests](Weatherglass/Living-Air/Qualification.md)
