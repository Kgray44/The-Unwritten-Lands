# 64 · Handling the grappling hook

[First crossing](62-TETHER.md) · [Mechanics](63-TETHER-ROPE.md) · [Wayfinder II](53-WAYFINDER-II.md) · [Embodiment](20-EMBODIMENT.md) · [Free Gaze](32-FREE-GAZE.md)

## One hand on the brake

A visitor should make a useful first shot in seconds. An experienced player should be able to judge swing radius, pick a clean release and land on a narrow shelf. Favor a fast, readable launch, a distinct catch and progressive acceleration. Tune the response through native data while preserving weight, collision and limits.

| Intent | Proposed keyboard and mouse | Behavior |
| --- | --- | --- |
| Draw or stow | Existing equipment selection plus remappable shortcut | Switch from walking or another tool through the existing equipment owner. Give a loaded line a deliberate release path before stow. |
| Raise | Secondary, hold or toggle | Bring the sight to the current view. Lowering aim leaves a secured line attached. |
| Shoot | Primary press while raised and ready | Fire once per press. A tap latches and holds. A continuous hold may begin winding after a confirmed catch when supported. Never buffer a second shot across a miss. |
| Wind | Primary held while latched | Shorten the line within actual limits. Release to engage the brake. Offer a toggle with an obvious stop. |
| Trim or descend | Wheel up or down in attached context | Bounded fine take-up or controlled payout. Provide continuous alternatives without a wheel. Stop on neutral or focus loss. |
| Let go | Dedicated release, initially R if free | Kill pull immediately, detach once, recall the head and retain lawful velocity. Releasing the trigger alone is a brake. |
| Move | Directional movement and jump | Use footing to push off, steer within available movement and mantle with clearance. No unlimited airborne thrust. |
| Look | Existing look and V | Independent first/third-person view. No retarget, rope reset or forced roll. |

Bindings are proposals. Discover real mappings, reserve release in every loaded state and expose remapping, hold/toggle, sensitivity, controller equivalents, glyphs and accessible alternatives. Keep free-camera distance, lens zoom, photography, gestures, contextual interaction, menus, journal and developer controls intact outside their contexts. The same click must never fire and take a photo.

## From firing to landing

1. **Ready.** Take the existing equipment token. Use the final camera ray for intention, then check the actual launch path from the muzzle. Show a small shape change for plausible catch, uncertain surface, obstruction or range. The preview cannot promise acceptance. Behind cover, respect the muzzle even if the camera can see over it.
2. **In flight.** Feed line as the visible hook travels. Sweep across the distance covered on each step. Resolve the first solid obstruction, moving target motion, maximum length, timeout and invalid coordinates. Ignore only approved self geometry. A miss glances, drops or retracts with quick retry. No catch through a wall.
3. **Seated.** Host validates support, ownership, angle, rating, reach, world identity and current path. Keep the hit in support-local space. The hook visibly settles on the contact. The click announces latch, a separate sound marks tension. Slack must be perceptible before traction.
4. **Loaded.** Winding, holding, paying out and stalling are distinct. Permit looking down while suspended. Let a short line swing quickly and a long one carry wider. A low-speed close approach should settle. Give the player room to release early. Never automatically launch them over a ledge.
5. **Landing.** Sweep the capsule through the approach and check headroom, walkability, final footing and occupancy before transferring to the existing mantle or walking path. If blocked, hold within limits and offer payout or release. Never snap through rock, tunnel on a hitch or dangle forever after invalidation.
6. **Released.** Stop forces and clear claims immediately. A retracting visual cannot exert force, hit a second target or resurrect a prior line. Cancel a missed or broken shot in bounded time. Restore current movement, pose and input owners exactly once.

Menus and focus changes clear continuous input, cancel pending fire and brake a valid loaded line under host control. Keep release accessible on return. Do not drop a hanging explorer merely for opening settings. Reject ordinary equipment switches while loaded until a conscious release or supported handoff. On travel, deep-water recovery, death if supported, lost possession, disconnect or invalid support, end the line and invoke normal movement or recovery. No privileged escape through world boundaries.

## What will catch

| Candidate | Decision |
| --- | --- |
| Rock lip, timber beam, rated fixture, rooted mature trunk or strong fork | Require an approved support shape, catch geometry, stable identity and reachable path. Start narrow, then generalize across seeds. |
| Sheer smooth face, foliage card, grass, water surface, cosmetic branch, unloaded support | Reject and explain through a glance, soft deflection or short contextual cue. A visual instance index is insufficient. |
| Fallen log, loose supply, floating object | Resolve the actual movable body, permission and attachment point. Allow drag, yaw, blocked travel and stall. Preserve ownership. |
| Structure, rig, vehicle | Require a rated interface, compatible state and edit or use rights. Apply loads through its actual owner. |
| Explorer | Offer a deliberate rescue to a consenting partner. Neither a hit nor proximity grants permission. No damage, forced boarding or involuntary hauling. |

Reserve visible authored attachment fixtures for intentional machinery or accessibility aids. Choose ordinary strong geometry wherever the host has reliable support data. Do not change generation, cut vegetation or bake new landmarks to manufacture a successful test.

## Device direction

Design an original compact field instrument. A worn timber grip, blued steel cheeks, brass brake lever, visible grooved drum and folding hook should read at arm's length. Use real pivots, fairlead position and line feed. Make the moving parts readable at ordinary field of view. Keep the hand, body and clothing clear. A provisional native prop is fine if identified and replaceable.

- **Light load.** A dry latch, quick spool chatter and a moving drum. The supporting hand follows the fairlead. At the limit, sound and motion stop together.
- **Heavy load.** Slow the reel as the accepted drive slows. Show grip strain, planted boots, leaning or sliding and a rising tension needle. Separate stall, brake and slip. Derive cues from actual state. No spinning drum while the brake is holding.
- **Suspended.** Carry weight through shoulders and the support pose, relax the legs and prepare for landing. Keep the horizon usable. Match hand placement, hook position and contact beats across local and remote views.
- **Accessible feedback.** Distinct shapes, optional captions, adjustable vibration, reduced shake, stable horizon, scalable cues and clean-view support. No mandatory color discrimination or large persistent panels. Keep a clear emergency exit.

## Workbench interaction from the first slice

Set the unloaded tool on a bench and open the cheek plate. Show the fitted gears, drum and coil in place. Select a physical piece, preview its replacement and highlight interfering teeth or a full flange. Offer a matched gear-pair change, drum replacement and line replacement. Show the reason a proposed combination fails. Allow cancel and return the old parts on a successful swap.

Let the player turn the drum, see gear direction and hear the brake catch. Put useful comparisons beside the mechanism, including pull, loaded speed, reach and the limiting part. Use a small marked test load for an immediate retry. A stock stall and a successful lower gear should be legible with the readout hidden. Keep part choices available for this route without gathering materials. Confirm the same fitted parts remain on the tool in the field. See [T00 and T01R](63-TETHER-ROPE.md#first-refit).
