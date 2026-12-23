# 85 · Odyssey 01 · The First Valley

[Charter](83-ODYSSEY.md) · [Composition](84-ODYSSEY-COMPOSITION.md) · [First Valley](85-ODYSSEY-01-FIRST-VALLEY.md) · [Field tests](86-ODYSSEY-QUALIFICATION.md) · [Launch prompts](87-ODYSSEY-LAUNCH.md)

**First implementation mission · 20 December 2026 · Gameplay validation pending**

> You hear the falls through the rock. At the bend the lake opens beneath a familiar summit. A dry bench catches the afternoon light. Somewhere between the bank and the meadow, you start planning a workshop.

## What to deliver

One ordinary, freely explorable **1–2 km outward journey** in a generated valley. The player can leave the obvious route, approach the water from a second direction, choose between places to settle, save and return. Start with a shorter working approach and keep integrating toward the whole journey. A survey shortcut, a cinematic fly-through, an offline graph or an isolated map cannot close the mission.

[One continuous walk](76-PROCEDURAL-WILDERNESS.md#one-continuous-walk) is the starting test. Retain [V15](59-VERDANT-II-QUALIFICATION.md) as a separate Verdant requirement. Track the following increments on a specific revision.

## A · Get the player to the water

1. Check the current [delivery log](STATUS.md), [integration assignments](23-INTEGRATION.md) and actual entry and control bindings. Identify ordinary worlds, survey-only locations and work awaiting admission. Check who owns the start, river, collision, forest and saved world.
2. Use 17437, 204 and 232 as development controls. Reproduce the relevant [waterfall approach](../Tests/WayfinderII/PlungeWalk.md) where supported. Record every relocation. Find out whether the ordinary world can realize the same connected features. If the survey alone contains them, give Core the exact missing connection and a tested adapter or change proposal.
3. Follow supported ground beside a stream through mature trunks, a distinct patch of regeneration or moss and an opening. Hear the actual falls before the lip or impact is clearly visible. Reach a dry viewpoint, identify the source and impact, turn around and walk back. No required jump, teleport, debug switch, forced pose or automatic camera.
4. Deliver the first observable change and its evidence through Core immediately. A shorter valid route is a useful checkpoint. Record the distance still missing and continue through B–E.

## B · Make the landscape legible

| Moment | Desired player experience | How to check it |
|---|---|---|
| Enclosure | Crown shade overhead, space to walk below and cover beside the trail | Look up, down and back. Dense forest still has a traversable floor. |
| Glimpse | A distinctive rock shoulder or split summit appears in a plausible gap | Identify the same feature from another bearing without an icon. |
| Descent | The stream and slope offer a direction while a fork invites investigation | Take both options. Document the first closure or rejoin. |
| Anticipation | A spur masks the waterfall while the water grows audible | Record first sustained hearing and first clear view along the same walk. |
| Reveal | The near rock clears and leaves room to see water, shore and skyline together | Walk through without stopping, then step sideways. Repeat in the other perspective. |
| Choice | A raised meadow, a mill bank and a shore terrace suggest different futures | Walk onto each footprint. Explain what would make someone reject each one. |
| Return | The distant shoulder and a close landmark help the player find the way home | Start from the far side and retrace the route without visual guidance. |

Use three visibly distinct forest communities or stand conditions along the full outward route. Species totals alone are weak evidence. Show differences in age, crown closure, understory and the distance one can see between stems. Leave quiet passages between discoveries. The example order is a design study, never a universal recipe.

## C · Connect a whole watershed

Coordinate the featured receiving lake with [Stillwater 01](92-STILLWATER-01.md). Share the terrain revision, feature IDs, shore walk and downstream trace. Its woodland ponds and tarn are optional detours for Odyssey. Keep those distances out of the outward journey. [Stillwater field tests](93-STILLWATER-QUALIFICATION.md) cover water-specific evidence.

- Trace the stream over a real drop to the impact, receiving lake or sheltered basin and its downstream outlet. Check flow direction, contacts and continuity as the terrain streams. Record any gap in the downstream connection to the sea. A small impact pool alone does not establish the lake and outlet.
- Deliver a substantial waterfall reveal at human scale. Report actual drop, approach distance and apparent size in the normal camera. Use a proven short drop for A while a taller treatment is pending. A test-rig drop does not establish a scenic waterfall in play.
- Establish one recognizable regional landmark from two distinct viewpoints and at least one nearby reference at a fork. Find a second approach that meaningfully diverges and rejoins, plus a safe reverse. Let the ridge approach reveal the destination early.
- Measure unique outward travel along the connected route. Exclude the return, loops to inflate distance, detours to reframe pictures and every relocation. If the admitted world is too small, report the supported distance, identify the boundary and work with Core on the smallest contiguous extension.

## D · Give the player a reason to stay

Inspect three separate, accessible, plausible sites. For each include measured contiguous footprint, slope, access, flood margin or uncertainty, local resource access, shelter, view, water and one disadvantage. Reject a tempting unsafe parcel as a control. Label assumed building envelopes and any unavailable placement system.

Find one feasible water-powered installation site. Trace intake, usable head, measured or modeled available flow, losses, physical space and downstream return. Include a low-flow case and a zero-flow rejection. Use the [site method](84-ODYSSEY-COMPOSITION.md#5-read-a-place-as-a-builder). If a required input is missing, return the missing field to its owner and leave that test open. Building the machine, implementing sailing or shipping a new map interface is outside this mission.

## E · Prove that it lasts

Use the [field tests](86-ODYSSEY-QUALIFICATION.md) on all development controls and preselected unseen terrain. Test first and third person, a cold return, save and reload, different weather, off-route travel and a known earlier save. Keep geometry, feature IDs and actual player changes stable. Test independent observers where supported. Keep untested multiplayer modes explicit.

## When to call it complete

Deliver one qualifying valley in ordinary play with continuous outward and return evidence, both approaches, comparable cost data and a reproducible play card. Run the controls and holdouts and explain their differences, including valid worlds without a waterfall. The featured journey must meet A–E. Other seeds need coherent opportunities and honest negative results, never a duplicate tour. Keep broader claims about variety, co-op and packaged delivery separate from this single-player mission.

Core verifies the integrated revision. Preserve the working build while it progresses. If a shared dependency remains open, label the specialist return **ready for integration** or **blocked at the named dependency** and state exactly what would close it. A branch, a handoff and an accepted playable result are different milestones.
