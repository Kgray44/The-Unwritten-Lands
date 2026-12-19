# 62 · Project Tether

**A grappling hook for The Unwritten Lands** · Owner direction, 19 December 2026 · Design and assignment. See [the delivery log](STATUS.md) for released behavior.

[Shared rope physics](63-TETHER-ROPE.md) · [Playing and handling](64-TETHER-GAMEPLAY.md) · [Ownership](65-TETHER-INTEGRATION.md) · [Proof routes](66-TETHER-QUALIFICATION.md) · [New chat](67-TETHER-LAUNCH.md) · [Core and Ingenuity](68-TETHER-ADDENDA.md)

## The first crossing

Walk to a low shelf above the ford. Raise a compact, weathered line thrower. A shot glances off smooth stone. Aim a little higher at a solid lip. Hear the hook seat, see the slack disappear, feel the pull through the explorer's shoulders. Let go of the trigger halfway up. The brake catches. Look back at the river, reel the last metre and plant a boot on the shelf. Stow the device and take a photograph.

That short trip is the first design test. Players should understand the catch, the load and the way out without opening a tutorial panel. Pick an actual reachable site in an admitted world and record it. If the ford lacks a suitable shelf, choose a comparable low bank. Preserve the geography and a walking route.

## Decisions

- One optional portable device, one new specialist and one shared rope framework. [Ingenuity](41-INGENUITY.md) owns reusable mechanics for the grapple, workshop, rigging and future structures. Improve that implementation upstream. No local fallback solver, independent cable particles, scripted pull or copied hoist.
- A free line can go slack. A taut line pulls along its path. Footing, inertia, resistance, attachment and drive limits determine what moves. Let a player feel acceleration and preserve release momentum. Keep the first catch forgiving, responsive and legible in either view.
- Start with the tool available for exploration. No mandatory crafting, combat, ammunition economy, progression unlock, partner, vessel or finished workshop. Give misses a fast recovery. Keep traversal optional and existing routes viable.
- Use original editable art, sound and animation. Ground catches in credible geometry and strength. Avoid universal glowing grapple points and blind adhesion to every triangle.
- One host controls attachments, accepted transfers and releases. Standalone uses the same rules. Another explorer always controls consent to a rescue. Avoid forced displacement or damage.
- Keep the existing world, camera, character, equipment, engineering, water, accessibility and performance priorities moving. Deliver each proven increment independently through Genesis Core.

## Playable increments

These are ordered goals. Sound, visuals, both views, authority, recovery and cost begin with the first shot. Later rows deepen them. Each row links to an observable test in [guide 66](66-TETHER-QUALIFICATION.md).

| ID | New action | What earns the claim |
| --- | --- | --- |
| T01 | Equip, aim, launch, miss, latch, recall and stow | In the ordinary world a visible shared line catches a valid fixed support and retracts cleanly. A miss allows an immediate retry. A latch alone claims no traversal. |
| T02 | Reel, brake, pay out and reach a ledge | Complete the low crossing under bounded pull, including a blocked landing and immediate release. First traversal target. |
| T03 | Hang, rappel, build a swing and let go | Compare short and long lines, tangential movement and different release times. Recover from a bad approach. |
| T04 | Recover a loose object | Pull a light load, stall on a resisted one, rotate an offset load and demonstrate both free ends moving. |
| T05 | Route around an obstacle | A trunk or lip changes line direction physically, then releases the wrap without a jump. Until supported, stop or safely detach on obstruction. |
| T06 | Read the load through the device | Grip, drum, rope, hook, sound, body and accessibility cues agree in motion and in each view. |
| T07 | Offer and accept a rescue | Two players demonstrate acceptance, refusal, revocation, obstruction and disconnect. |
| T08 | Recover and guide a canoe | Separate empty hull retrieval, braced onboard pull, off-centre yaw, current and two moving boats. |
| T09 | Mount the tool and reroute the line | Transfer the same device to an approved support, reeve a moving block and lift a load that stalled direct drive. |
| T10 | Modify and reuse the mechanism | Swap approved parts, compare capacity, speed and work, return the device to hand and restore a durable assembly without duplicating it. |

## Where this leads

A player standing on the bank can bring an empty canoe within reach. From a secured boat mount, the same shot at a tree can bring the boat in. Between free craft both can move. A pull near the bow can turn the hull. The target type never secretly selects a winner. [Driftwood](42-DRIFTWOOD.md) supplies the hull and water response.

Later, an explorer who cannot pull a load can fix the device to a tree, fit a pulley to the load and route the return to a rated anchor. A successful lift trades extra line travel for lower required pull. The same components could drive a lift, a temporary ferry or a sail control. Those are opportunities for [physical construction](45-PHYSICAL-ENGINEERING.md), outside first-crossing acceptance.

## Starting order

Send [Core and Ingenuity their addenda](68-TETHER-ADDENDA.md) and use [the launch prompt](67-TETHER-LAUNCH.md) for the single new Tether conversation. Record actual assignments in [23](23-INTEGRATION.md). Follow [34](34-TANGIBLE-PLAYABLE-PROGRESS.md) and [44](44-PRODUCTIVE-EXECUTION.md). A returned change, an active conversation and a published feature have different evidence.
