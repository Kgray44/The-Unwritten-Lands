# Project Touchstone · Hands, objects and companionship

**Design · 22 December 2026 · TS01–TS08**

[Companionship and settings](Companionship.md) · [Traverse](../Traverse/README.md) · [Embodiment](../20-EMBODIMENT.md) · [Shared playtests](../Embodiment/Shared-Playtests.md) · [Tracker](../PROJECTS.md)

A player carrying a lantern can wave with the other hand. A friend can take the lantern, freeing both hands for a climb. At the summit, the two can sit down, look through a field journal and return to the view. Each action should leave the player in a sensible position for the next one.

Touchstone chooses contextual actions, proximity responses and paired activities. Traverse gets the body there safely and supplies [general emotes and poses](../Traverse/README.md#general-emotes-and-poses). Embodiment fits the motion to the body and the world. The object’s owning system decides what actually changes. This guide assigns responsibilities for future work. It makes no claim of new playable features.

## First playable loop

Start with one loose lantern, a low bench and a fallen trunk. Walk up, pick up the lantern, wave, step over the trunk, sit, set the lantern within reach and stand. Try the same loop with a full right hand, a blocked landing and two players reaching for the same lantern. Ordinary input must work without a debug panel or purchased animation. Keep a plain test prop until there is a real inventory adapter. Record which one ran.

The basic action should be obvious from the object and the character's response. A player collecting ten twigs should see one continuous gathering motion and an accurate count. Give a collector who cares about one particular twig the option to inspect and select it. Never erase its identity for the sake of a short animation.

## Eight delivery phases

| Phase | Player result | Evidence needed to advance |
| --- | --- | --- |
| TS01 · Intent | Use a door, take a nearby item, sit or stand without opening a catalogue | Two overlapping targets, a camera switch, a remap and a stale selection all resolve correctly |
| TS02 · Handling | Lift, place, inspect, rotate, push, pull, drag, throw, pass and carry | A light prop, an awkward plank and a two-person load survive interruption without duplication |
| TS03 · Action timing | Reach, contact, work and recover from the current pose | Interrupt on both sides of the handoff and show the one authoritative result |
| TS04 · Concurrent activities | Check occupied hands, targets and contact while Traverse supplies a selected emote or pose | Wave during a walk, point from a seat and cancel a held pose on both input devices |
| TS05 · Companionship | Share a view, a seat or a permitted paired action | Pass both summit routes and the permission fault cases in [Companionship](Companionship.md) |
| TS06 · Environmental response | React subtly to local conditions | Compare gusts on a ridge and under cover with hands free, hands occupied and reactions disabled |
| TS07 · Continuous activities | Rest, cook, read, eat, drink, craft and work without standing between compatible actions | Open a journal in a shared seat, turn a page, close it and retain the seat |
| TS08 · Physical presence | Keep the same accepted action across perspectives and observers | Review hands, prop, face, clothing and contacts on both players and a late observer in motion |

These phases organize evidence. TS05 policy tests and TS07 seated transitions can start with temporary poses while TS02 develops.

## Choosing an action

1. **Find candidates.** Use the current interaction aim, reachable distance from the body, visibility and a short sweep. Include the thing held, the current seat and exits. A third-person camera looking over a wall grants no extra reach.
2. **Reject impossible choices.** Check permission, occupancy, valid support, available limbs, obstruction, tool suitability and current input owner. Show a useful reason such as “Free a hand” or “Move closer” when the intended target is clear.
3. **Keep focus stable.** Prefer a deliberate selection, then valid current focus, aim alignment and reach. Break ties by stable target ID. Require a meaningful change before switching. Lock the chosen ID and revision on press. If it disappears, release cancels instead of operating the thing behind it.
4. **Make the common action direct.** A short Use performs the displayed action. Hold or toggle reveals alternatives and precision handling. Show Stand while seated and Release while carrying. Provide an explicit alternative where holding or dragging is difficult. Never bind a new default over jump, shutter, camera, grapple, workshop or existing remaps.
5. **Ask authority.** Use the [shared interaction command](../43-EXPANSION-INTEGRATION.md). Include actor, action, target and revision, request ID, context, selected grip or seat and optional partner ticket. The host rechecks on admission, at irreversible contact and while sustained. Surface pending, accepted, declined, unavailable and cancelled honestly.

An open drawer can offer Take on an item inside and Close on the handle. A gear can offer Inspect and Install when near a compatible shaft. A rope can offer Grab, Tie, Coil or Release according to the actual line state. The primary verb must describe exactly what a tap will do.

## From input to contact

| Stage | Responsibility | On cancellation |
| --- | --- | --- |
| Preview | Local highlight, placement ghost or invitation | Remove preview and restore prior focus |
| Reserve | Authority grants a short claim on the exact grip, item, socket or seat | Expire or release the claim once |
| Approach | Traverse checks path and footing. Embodiment reaches within the allowed envelope | Stop safely with ownership unchanged |
| Contact | Domain owner validates and records one result for this request | Before commit retain original state. After commit preserve the accepted change |
| Sustain | Validate ongoing work, contact, access and shared constraints | Stop future work and retain completed units |
| Exit | Release hands, temporary targets, input context and partner links | Repeating exit is harmless. Restore the last still-valid pose |

A clip marker can request a contact check. It cannot mint an item or bypass authority. Duplicate replies return the same result. If a marker is skipped by a distant mesh, authority still completes or rejects the action on its own clock. If a player disconnects during a pass, keep one recorded owner or one verified world placement. Recover from the domain record before allowing a retry.

**Provisional feel targets.** Show feedback on the next drawn frame. Aim for 0.2–0.5 seconds for a reachable small pickup under local conditions. Measure press to feedback, feedback to commit and cancel to regained control separately. Allow a single continuous gather or batch loop with a visible partial result. Stop immediately on player interruption, blocked output or exhausted input. Give precision placement and quick placement the same collision and custody rules.

## Objects, hands and forces

Each object can expose stable grip points, usable sides, allowed verbs, grip orientation, mass, centre of mass, support footprint, clearance, load limits and occupied slots. Reference the existing material definition and item instance. A stack is a view over its contents. Splitting a stack, fitting a part or passing a tool must preserve the selected material history. Use [Quartermaster](../115-QUARTERMASTER.md) and [Artisan](../123-ARTISAN.md) through admitted interfaces. Keep experimental adapters distinguishable from integrated systems.

- **Small items.** Take, examine from several angles, stow, place, toss or skip. Limit turn and throw speeds to the actual object and player capability. Preview obstructions. Keep a controller-friendly rotate and reset.
- **Heavy or awkward items.** Carry low, brace, change grip, drag or invite help. Sweep the full board while turning. Ease against a door frame and show the blocked end. Never solve it by pushing the other player through a wall.
- **Two carriers.** Reserve opposite grips with an explicit invitation. For a stationary horizontal beam of mass m with supports L apart and centre x from A, use the check F_A = mg(L − x)/L and F_B = mgx/L. A 40 kg beam at x = L/4 gives approximately 294 N and 98 N under 9.81 m/s². Use world gravity. Reject zero span and tipping cases outside the supports for this simple model. Let the shared physics owner resolve motion, torque, impacts and slopes. Show who carries more through stance and pace.
- **Moving mechanisms.** Follow the actual crank angle, lever travel, rope tension or paddle shaft. A blocked mechanism arrests the hand or breaks grip safely. [Ingenuity](../45-PHYSICAL-ENGINEERING.md) owns machine state, [Tether](../64-TETHER-GAMEPLAY.md) the grapple, [Driftwood](../42-DRIFTWOOD.md) the boat and [Homestead](../40-HOMESTEAD.md) furniture and building permissions.
- **Letting go.** Either carrier can release. Stop the shared drive, transfer load only if support is valid, otherwise lower or drop under world physics. Clear both players' movement restrictions. A rescue or a helping hand needs its own accepted action.

## Expression and activity library

This joint reference shows how actions overlap. Traverse supplies deliberate solo communication, character emotes and solo portrait poses. Touchstone handles support use, ambient reactions, object interactions and invitations involving another person. A wave at a friend is a solo emote. A high five requests a partner. One shared wheel presents both.

| Family | Examples | Variation |
| --- | --- | --- |
| Communicate | Wave, greet, point, nod, shake head, stop, wait, follow, quiet, beckon, thumbs up or down | Upper body while moving, free hand when carrying, seated version at rest |
| Character | Laugh, clap, sigh, shrug, dance, celebrate, bow, salute, stretch, yawn, facepalm, scratch head, rub hands together | Face, gaze, amplitude and pace follow the selected mannerisms |
| Rest | Cross legs, knees up, legs out, lean against a tree or wall, sit astride a log, dangle feet, lie back, watch the sky | Fit the support, available space, equipment and view |
| Friendly | Fist bump, handshake, high five, shoulder pat, shared lookout, offer a flask, show a map | Distinguish ambient independent poses from invitations and item transfers |
| Portrait | Hands in pockets, look over shoulder, hold equipment, group pose, summit celebration, silly pose | Optional look target and hold until released. Keep the shutter and timer with Field Camera |
| Field work | Split wood, mine, garden, fish, inspect tracks, sharpen, heat, forge, quench, cook, enter a tent | The domain supplies tool, work surface, progress and actual outcome |
| Weather and effort | Shield eyes, wipe rain away, brace in wind, warm hands, shake off water, catch breath, brush leaves aside | Sample local exposure, shelter, exertion and availability. Skip a reaction that would hide a critical action |

For Sit, compare ground, trunk, chair, boat, dock, ledge and campfire candidates. Prefer a deliberately aimed support. Fit the pelvis, heels, hands and exit space. Face the apparent view or fire within comfortable limits. Feet may hang only when the support permits it. Offer another seat or independent rest if a neighbour does not fit. Never drag an already seated player into place.

## Controls and presentation

[Wayfinder](../53-WAYFINDER-II.md) presents a quick ink-drawn wheel with eight configurable favourites, recent actions, categories, paired invitations and a photographic pose library. Illustrate each action with an original small figure. Let a selected illustration move while the world remains unchanged until confirmation. Support hold and release, toggle and confirm, direct shortcuts, keyboard, stick and D-pad navigation, neutral cancellation, text labels, large targets, high contrast and reduced motion. Keep Use separate. No gesture fires merely because focus or a menu opened.

Let players disable ambient reactions, choose restrained or expressive mannerisms and limit motion without losing the action itself. No forced needs, surprise camera turn or compulsory performance. A raised camera, occupied pair of hands or balance recovery wins over an incidental gesture. Never queue a social action for surprising playback later.

## Where implementation starts

Reuse [ExplorerHands](../../Source/UnwrittenLands/Character/ExplorerHands.h) for request and ticket semantics, [ExplorerExpression](../../Source/UnwrittenLands/Character/ExplorerExpression.h) for observed state and [ExplorerInteraction](../../Source/UnwrittenLands/Character/ExplorerInteraction.h) for pose references. Extend one path with Core. Do not create a second input stack or put social preferences on a replicated pawn. Begin with selection, cancellation, seat fit, the friend and partner profiles and the journal using fallback poses. See [delivery and test cases](../Embodiment/Shared-Playtests.md).
