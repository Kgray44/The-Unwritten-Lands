# Project Traverse · Moving through the landscape

**Design · 22 December 2026 · TR01–TR08**

[Embodiment](../20-EMBODIMENT.md) · [Touchstone](../Touchstone/README.md) · [Player and network](../04-PLAYER-NETWORK.md) · [Shared playtests](../Embodiment/Shared-Playtests.md) · [Tracker](../PROJECTS.md)

A windfall blocks a narrow forest path. At a walk the explorer steps over a low branch. A larger trunk offers a vault with a clear landing or a scramble onto the bark. With a long beam across both hands the same gap becomes a reason to put the beam down, pass it over or walk round. The player should be able to predict the result from the landscape.

Traverse owns the choice and execution of land movement, obstacle traversal, locomotion variations and recovery. [Embodiment](../20-EMBODIMENT.md) owns the shared rig, animation evaluation, contact placement and blending. Touchstone owns contextual hand use, ambient responses, partner interactions and use of the destination. Core retains the single pawn, admitted movement component, collision, prediction, validation and recovery boundaries. This is a scope extension. Existing walking, sprinting, jumping and shore protection are the regression baseline.

## General emotes and poses

Use the existing gesture wheel and remappable actions for deliberate solo gestures, expressions and held photographic poses. Include a wave, nod, point, stretch, dance and portrait hold. Use the [joint activity examples](../Touchstone/README.md#expression-and-activity-library). A gesture may address someone without controlling them. Request a paired action through Touchstone only when another participant is needed. Embodiment resolves the available pose. Field Camera retains the shutter.

During TR01, wave while walking, cancel a held pose and resume ordinary movement. During TR05, carry a lantern and wave with the free hand. With both hands occupied, explain the conflict or offer a nod. Never drop the load or play a delayed gesture. During TR08, verify a remap, controller cancel, view switch and reconnect without replay.

## Eight phases and first proofs

| Phase | Playable increment | Proof |
| --- | --- | --- |
| TR01 · Footing | Walk, jog, sprint, turn, brake, crouch, jump and land on mixed ground | Compare ordinary route, analog gait, stopping distance, jump apex and view switches before and after |
| TR02 · Windfall | Natural low step, deliberate vault, mantle, crawl and undergrowth passage | A small branch, trunk and low arch each admit the appropriate action. A hidden rock blocks the landing |
| TR03 · Steep ground | Scramble, brace, controlled slide, stumble, recover and balance across narrow support | Cross a sloped log in both directions, stop halfway, turn back and recover downslope without forced camera roll |
| TR04 · Vertical routes | Climb eligible trees, rock faces, ladders and ropes. Hang, traverse a ledge, pull up or release | Reach the same shelf by two routes, withdraw mid-climb and reject a wet or broken hold when the surface rules require it |
| TR05 · Load and company | Move with tools, a crate or a shared beam. Walk hand in hand when permitted. Help someone up | Confirm actual load, free hands, turning clearance, interruption and independent release |
| TR06 · Moving supports | Walk from land to a dock or admitted vessel, ride a platform, move on deck and disembark | Stop relative to a moving support, change heading and depart without snapping or doubling inherited velocity |
| TR07 · Transitions | Join ground movement to grapple, glide, water entry, bank exit and rescue | Exactly one movement owner per transition. Refusal or missing subsystem leaves a safe supported state |
| TR08 · Field qualification | A continuous forest-to-summit route with two players and a return trip | Compare host and guest, both perspectives, controls, changing equipment, visibility, saved return and adverse network conditions |

## What ordinary movement should feel like

- **Walking** follows small irregularities under the feet. A slight change in stride should clear a twig while the player's heading stays steady. Ferns can brush aside. A load-bearing trunk must have real collision.
- **Running** carries momentum into a plausible landing. Allow a short, configurable input buffer for a deliberate jump or vault. Consume it once. A missed press must never fire a delayed jump at a cliff edge.
- **Crouching and crawling** use actual swept clearance for the body and pack. Test standing room again on exit. When a ceiling is too low, remain low and allow backing out. Offer toggle and hold alternatives.
- **Scrambling** can add a hand to a slope where a free hand and support exist. Crouched descent, sliding and recovering require a verified surface and an exit. Preserve steering within traction limits. Avoid random falls from a cosmetic wetness effect.
- **Climbing** uses real holds or validated continuous surfaces with hand and foot reach. Separate a bark-covered tree with reachable branches from an unclimbable stem. Support pausing, moving sideways, reversing, climbing down, pulling onto a clear shelf and a deliberate let-go.
- **Balancing** on logs and narrow planks reads support width, speed and load. Offer steadying assistance. Avoid recurring quick-time checks. The player can stop and back out. The camera stays level unless the player chooses otherwise.
- **Landing** distinguishes a small step, ordinary jump and serious fall by actual relative impact and support. A stumble may soften the pose. Do not add injury, exhaustion or compulsory survival mechanics as hidden movement costs.

## Decision model

Evaluate nearby obstacles when the movement direction and distance make a decision useful. Prefer existing movement floor information. A visibility trace alone is insufficient.

| Question | Test and fallback |
| --- | --- |
| What is in front? | Sweep the approach volume along intended travel. Resolve the first blocking component, surface normal, support ID and revision. Ignore decorative plants on the nonblocking channel |
| Can the body fit? | Measure rise from the support plane, thickness, overhead clearance, side room, landing depth and drop. Check the full swept capsule plus carried envelope over the proposed path |
| What bears the load? | Validate top surface and exit with movement walkability rules. Check stability, edge distance, velocity, usable grips, slope, traction and an unoccupied destination |
| What did the player request? | Separate ordinary walking from jump, climb, crouch, release and Use. Prefer the least disruptive safe movement that satisfies the request. Aimed Sit belongs to Touchstone |
| Can this player do it now? | Include actual collision dimensions, approved reach, occupied hands, equipment, partner and support motion. Require an explicit choice to stow, drop or transfer a load |
| Is the exit still safe? | Recheck before takeoff, grip, change of support and exit. Reject missing collision, unloaded landing, replaced geometry, an occupied top or an invalid handoff |

Start from the current movement component's step and walkable-floor limits. Express reach as calibrated rig data and clearances in centimetres. Use separate entry and exit tolerances to avoid alternating between walk and mantle on uneven ground. Keep speed, gravity and time units explicit. Validate every threshold just below, at and just above its boundary on small and large bodies. No visual skeleton may silently grant a longer competitive reach.

**Automatic by default** covers ordinary grounded steps and low, reversible adjustments with safe footing. A jump, exposed vault, climb, slide over a drop, release or transfer onto a moving craft needs meaningful player direction. Offer Assisted, Deliberate and Custom presets through the common settings system. Expose low-step help, jump versus contextual vault, balance assistance, hold or toggle, reduced camera movement and cue visibility. Keep remaps, analog dead zones and one-handed alternatives. Assistance cannot waive collision or world permissions.

### Example at a fallen trunk

| Situation | Expected choice |
| --- | --- |
| Ankle-height branch on continuous ground | Continue walking with a raised foot |
| Knee-high trunk, clear far side, purposeful vault input | Cross to the validated landing |
| Same trunk, far side hidden above a ravine | Reject the vault. Offer a safe mount or another direction |
| Aim at the top and choose Sit | Stop at the approach. Hand the seat to Touchstone |
| Climb onto the trunk and walk along it | Balance using the top support, independent of seating |
| Long plank hits a neighbouring tree during the turn | Block the turn into the tree, allow backing out or placing the plank |
| A companion moves into the exit | Cancel before launch or choose a verified safe recovery after commitment |

## Movement transaction

1. **Approach.** Build a short-lived candidate with action ID, support identity and revision, start and exit transforms relative to the support, required hands, clearance result and expected duration. Report useful blockers without filling the HUD.
2. **Admit.** Core rechecks against current collision, movement state, equipment and world rules. Reserve exclusive holds or exits only where needed. Accept or reject exactly once. A preview cannot teleport a pawn.
3. **Execute.** Use ordinary CharacterMovement where possible. For a bounded traversal, move through collision-checked segments with one admitted movement driver. Embodiment supplies the locomotion pose and adapts limbs to those contacts. Never integrate authored root displacement on top of a second movement path.
4. **Transfer.** On each support change release the old constraint only once the new state is accepted or a controlled fall begins. Preserve the relevant momentum and clear stale targets. Hands are released only for the correct action generation.
5. **Recover.** Before commitment stop on the approach. After commitment prefer a valid hold, lower ledge, safe stance or physical fall. Keep the normal Core recovery path for invalid world bounds or unsupported deep water. Never snap upward through a ceiling or silently move the player past an obstacle.

### Moving platforms and rope work

Store contact points relative to the moving component and reconstruct them at the current simulation time. At release, the point velocity is the support's linear velocity plus its angular velocity crossed with the offset from its pivot. Use radians per second and compatible distance units. Add relative walking velocity once. Check the existing movement component's imparted velocity before applying any correction. Test the pivot, bow, stern and a rapid reversal.

A static ladder exposes rungs, top and bottom exits and occupancy. A moving rope exposes positions and tension from its existing solver. Traverse chooses climb, hang and release. [Tether](../65-TETHER-INTEGRATION.md) and [Ingenuity](../63-TETHER-ROPE.md) retain powered pull, load and rope dynamics. No decorative hand target may become a second anchor.

## Movement handoffs

| Boundary | Rule |
| --- | --- |
| Traverse and Touchstone | Reserve hands before committing. Permit a wave while walking. Release an optional linked hand before a two-handed climb. Stop and ask before altering item custody |
| [Driftwood](../42-DRIFTWOOD.md) | Boarding requires the vessel's admission and stable support. Seat or helm control and deck walking are distinct. Never drive both modes |
| [Kestrel](../95-KESTREL.md) | Supply actual launch velocity, clearance and stance. Flight takes over only on acceptance. Receive actual touchdown speed and normal. An unavailable wing leaves normal airborne movement |
| Water and future Undertow | Use the authoritative shore, depth and current. Keep wading and recovery until swimming is admitted. A bank mantle needs reachable hands, a clear top and agreement to leave water |
| Assistance | A helping hand, rope rescue or cooperative lift requires the correct live agreement. Validate both stances and the weight path. On interruption each player has an independent recovery |
| Streaming and edits | Revalidate changed trees, terrain, bridges and platform supports. Avoid entering unready regions. Restore only a checked pose on reload, never a stale hang or partner constraint |

## Ownership, replication and cost

Use the existing [movement and network path](../04-PLAYER-NETWORK.md). Send intent with sequence and support revision. Validate on authority, reconcile predicted movement and reject delayed duplicate requests. Replicate accepted movement phase, compact contacts and timing for observers. Reconstruct the current pose on join. Never transmit a skeleton per frame. Keep camera, action hints and motion comfort local. A correction must release obsolete grip targets without granting a second jump.

Profile approach queries, sweeps, animation cost, corrections and frame tails at ordinary speed and in fast travel. Bound look-ahead, cache stable geometry only while its revision holds and reduce distant cosmetic work. Collision checks and gameplay never depend on visibility or mesh tick rate. Compare the existing [motion](../../Source/UnwrittenLands/Character/ExplorerMotion.h) and [foot contact](../../Source/UnwrittenLands/Character/ExplorerFoot.h) paths before adding new ones.

**First development pass without purchased clips.** Take baseline traces, build a small adjustable windfall course, test the selection table with synthetic clearances, then demonstrate an ordinary step and a deliberate blocked vault on the real pawn. Use simple poses and labelled debug contacts. Record logic, native movement and visual quality separately with the [shared test protocol](../Embodiment/Shared-Playtests.md).
