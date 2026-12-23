# Project Lifeline · Recovery and rescue

**Design · 22 December 2026 · LF01–LF05** · [Living world](../Living-World/README.md) · [Tracker](../PROJECTS.md) · [Shared contracts](../43-EXPANSION-INTEGRATION.md)

A loaded sailboat grounds at low water. The crew can lighten it, push together or rig a winch. If a dock seam has trapped the hull inside collision, **Pause → Get Unstuck** offers a safe recovery with a preview of the passengers, position and cargo it will move. The same menu must work without a companion, special tool or developer console.

## Help in the world

| Incident | Try physically | Assisted fallback |
| --- | --- | --- |
| Wedged player or failed teleport | Back away, crouch clear or take an offered hand | Nearest tested stance or recent safe position |
| Swimmer or trapped climber | Throw flotation, lower a rope, belay or pull aboard | Reachable air and a safe support with room |
| Grounded sailboat | Unload, push, winch or wait for a suitable tide | Valid water with sufficient draft and access |
| Capsized canoe | Right it with a partner or leverage | Upright stable hull with reconciled occupants |
| Stranded vehicle | Tow, clear obstacles or build temporary supports | Verified route or support point with attachment review |
| Lost grapple or trapped item | Retrieve with a hook or line | Return the same instance to accessible storage |
| Flooded workshop or broken bridge | Pump, shore up or install a temporary crossing | Recover people first, preserve deliberate world damage |
| Stalled action or invalid assembly | Release the handle, stop energy input and inspect | Cancel safely or restore the last compatible configuration |

Recovery remains available even when a physical solution exists. Distinguish an intended challenge from a technical failure. A storm under destructive rules can leave a bridge broken. Missing collision should never charge a player for replacing it.

## Choosing a place to return

Keep a small ring of recent server-validated safe contexts per player and vehicle. Record world, region revision, pose, support or vessel ID, relative transform, occupied space, movement mode, relevant depth and time. Record a new context after stable support and a usable route out. A passing collision hit, glider in flight or flooded room cannot replace the only reliable fallback.

1. Try releasing stale interactions and resolving a small overlap in place. Preserve legitimate movement when possible.
2. Search nearby connected support, a valid grip, air pocket, open deck or navigable water for the object being recovered. Verify destination data and collision are loaded. Check slope, room, draft, current, falling hazards, private spaces and a safe exit.
3. Re-evaluate older safe positions against today's terrain, ice, tide and edits. A demolished dock no longer qualifies. Prefer the smallest interruption over a distant spawn.
4. Offer the last known viable camp or an admitted starting refuge. Hold safely while loading. Explain unavailable options. If no context is valid, preserve the original save and offer a recovery copy or previous checkpoint.

## One rescue, one set of belongings

Show what failed, what will move, what stays, permission requirements and any genuine gameplay consequence. Support a readable controller route and a quick emergency action. The host validates current authority, reach where applicable, occupancy, ownership, target revision and unique request ID. Ask a responsive companion before relocating them. Apply agreed emergency policy for incapacitation. A passenger cannot seize or summon a stranger's vessel.

Collect the affected graph of people, seats, cargo, mounted parts, ropes, wires, tethers and moorings. Reserve the destination before releasing source claims. Resolve tension and stored energy safely. Detach an external anchor explicitly when permitted or decline hull recovery and offer passenger recovery. Preserve equipment identity and restore valid velocities relative to a moving support. Commit one relocation with [Continuum](../Continuum/README.md). If anything becomes invalid, roll back reservations and retry safely. Never duplicate an item by issuing a replacement while its original still exists.

For an invalid machine, isolate the faulty subassembly, preserve current inventory and compare the last valid connection graph against parts still owned. Restore compatible connections only. Keep an unavailable part in recoverable state. Never rewind consumed fuel, materials or completed outputs. Clear stale action tokens, held input, camera overrides, collision exceptions and animation constraints even on rejection.

## After the rescue

Give a brief location and reason, highlight accessible returned equipment and retain a diagnostic event with route, source revision and failure class. Suppress duplicate requests while one is pending. An interrupted rescue resolves exactly once on reconnect. Keep [Fellowship](../Fellowship/README.md) permissions intact and distinguish technical intervention from optional expedition loss. Recurrent incidents at one seam should be visible to [Evermore](../Evermore/README.md) tests.

## Delivery and evidence

| Phase | Deliverable | Demonstration required |
| --- | --- | --- |
| LF01 | Get Unstuck | Open from a blocked action with keyboard and controller, recover locally and regain both camera modes. |
| LF02 | Safe contexts | Remove the last dock, flood the next point and stream out the camp. Verify fallback ordering. |
| LF03 | Crew and vehicles | Right and refloat a loaded hull with two passengers and a mooring. Cancel once and repeat twice. |
| LF04 | Equipment and machinery | Recover a below-ground tool and a broken drive without cloning parts, rewinding output or creating energy. |
| LF05 | Fault recovery | Disconnect during commit, retry a stale request, deny a stranger and restore a damaged checkpoint in a copy. |
