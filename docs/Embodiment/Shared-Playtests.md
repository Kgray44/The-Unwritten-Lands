# Shared playtests · The ridge and the journal

**Design and acceptance plan · 22 December 2026 · New cases NOT RUN**

[Embodiment](../20-EMBODIMENT.md) · [Touchstone](../Touchstone/README.md) · [Companionship](../Touchstone/Companionship.md) · [Traverse](../Traverse/README.md) · [Delivery](../22-PLAYER-EXPERIENCE-DELIVERY.md)

**The first proof is small.** Two players sit on a slope. One reads, the other stands. The reader stays seated on the same page. Repeat with a different partner profile. This catches more design mistakes than a gallery of isolated animations.

## Work that can start with the current rig

| Order | Smallest useful change | Evidence it can establish |
| --- | --- | --- |
| 1 | Replay existing walk, sit, stand, invite, decline, handshake and high five. Record current contacts in both views | Baseline on the exact revision and modes exercised |
| 2 | Create synthetic support shapes and account labels. Exercise both consent directions and the weighted selection filter without meshes | Eligibility and reproducible selection only |
| 3 | Use an adjustable trunk and landing obstacle. Record selection and sweep diagnostics beside the existing movement route | Movement feasibility, failure reasons and input recovery |
| 4 | Give a test lantern a single grip, then allow a wave with the free hand and a deliberately incompatible grip | Channel arbitration, reach, cancellation and one object result |
| 5 | Add two seated roles, a lap target and a book with blank pages. Disable all vendor references | Pose continuity, privacy defaults and safe release |
| 6 | Connect a real journal page through the existing owner, then run the full route with two separate players | Actual private reading and narrow, revocable sharing in the mode tested |

Start with the existing [movement course](../../Source/UnwrittenLands/Character/Tests/ExplorerCourse.cpp), [social fixture](../../Source/UnwrittenLands/Character/Tests/EmbodimentSocial.py), [duet fixture](../../Source/UnwrittenLands/Character/Tests/EmbodimentDuet.py) and [Wayfinder pair fixture](../../Source/UnwrittenLands/UI/Tests/WayfinderPair.py). Check their current assumptions and authority before reusing them. A scripted pose, synthetic pairing, screenshot or editor pair cannot establish a full packaged multiplayer route. Never use personal accounts or real journal pages in fixtures.

## The ridge route

Use ordinary controls after the isolated tests. Include a reachable log, a sloping bank, a sheltered clearing, a clear overlook with two safe seats, a second narrower seat and a safe return. Record map, seed, positions and support IDs so another player can repeat it. Run the same geography in the two companion configurations.

1. **Leave camp.** Pick up the lantern and wave while walking. Swap views under branches. Neither the light nor the held item duplicates. The shutter and Use still work after closing the wheel.
2. **Reach the windfall.** Walk over the low end. Aim and sit on the same trunk. Stand, take the higher route, refuse a blocked vault, then take a valid route. Confirm the movement and interaction prompts agree.
3. **Ascend.** Compare a scramble with a free hand against a two-handed load. Turn back mid-route. Release safely on a changed hold. Check the actual landing and look direction.
4. **Choose the overlook.** Player A sits first. Player B deliberately sits alongside. No wheel selection. Record support, start time, matched roles and variation using synthetic IDs. Confirm that a bystander passing within reach did not join.
5. **Read.** Open a book without standing, turn the page and close it. Repeat with explicit sharing of one photograph. Inspect the non-recipient view. Repeat with the reader and observer roles swapped.
6. **Break the pose.** While the book is open, the companion stands. Repeat with Cancel, loss of support, a guest leaving and a permission change. Neither player loses control. No old ticket restores contact.
7. **Return.** Descend with ordinary input, use a real object and reload where supported. Personal settings survive, old reservations and shared pages do not. Report unsupported save or transport steps separately.

### Route F · Friends at the overlook

Use two recognized friends with default Friendly preferences. Expect separate comfortable positions, a common horizon, staggered shifts, an optional pointing response and an offered fist bump that can be declined. Repeat with just one side enabling every romantic setting, in both directions. No close embrace, shoulder cuddle, linked hand, kiss or romantic transition may occur. Inspect transitions as well as settled poses. Review whether the scene feels companionable with the entire romantic pack absent.

### Route P · Partners at the overlook

Use two synthetic recognized players with mutual seated affection, shoulder rest allowed and kisses disabled. Use a deterministic fixture with one matching shoulder-rest variant to prove eligibility, then restore the real weighted pool. Check that both players see the same chosen variation without a prompt. A separate independent rest remains valid in the weighted run. Open the book with the outside hand and keep comfortable contact. Free the incompatible hand only if needed. Repeat with unequal heights, a bulky pack, roles reversed and off-axis seats. A failed fit must choose a legal alternative.

### Route G · Three people, two different permissions

A and B enable automatic seated affection with each other. A and C are friends. C arrives closer than B during the book sequence. Keep the existing pair. When B leaves, A and C may sit as friends, with no transfer of the earlier ticket. A new account using B's old display name still receives no romantic action. Confirm the third view shows no private settings or journal content.

## Fault and variation matrix

| Case | Exercise | Pass condition |
| --- | --- | --- |
| P01 | Cross both master switches and all Off, Ask and Automatic category combinations | All 36 combinations per romantic category match the intersection rule. Reverse host and guest. Only one combination permits automatic contact |
| P02 | Decline, withdraw, duplicate, reorder or expire replies, reconnect, reuse a seat, switch identities | Stale tickets never start or renew contact. A new invitation cannot consume an old reply |
| P03 | Withdraw at approach, entry, touch, hold, transition, exit and while reading | Immediate local exit, clean authoritative separation, no automatic re-entry on the same cancelled intent |
| P04 | Change camera, time step, visible detail, observer arrival and packet timing during selection | One accepted variation and role assignment across views. No reroll, camera takeover or divergent partner |
| P05 | Remove a required role, invalidate a transition, leave zero or one legal pose, mix library versions | Conservative common fallback. No infinite retry, unsolicited contact or forced purchase |
| P06 | Use distinct synthetic private text and an unshared image on the next page. Inspect observer and recipient | Only the expressly shared snapshot is visible. No bleed on turn, cancel, disconnect, late join, log or save |
| P07 | Replay a fixed set of weighted draws with identical state, then vary environment and enabled categories | Repeatable results, zero excluded choices, recent-history effect and plausible variety. Record counts and inputs |
| P08 | Disable ambient motion, try Independent, remap controls, use toggle input and large text | Manual control, legible availability, neutral wheel cancellation and independent look remain |
| T01 | Ground, sloped log, moving bench, dock, chair, ledge, obstructed legs and deleted seat | Valid contacts or safe refusal. No suspension in air or unsafe exit |
| T02 | Duplicate pickup, abort before and after handoff, full inventory, pass and simultaneous claim | Exactly one item and custody record. No lost material history |
| T03 | Two carriers turn in a narrow doorway. One leaves while the beam is loaded | Full envelope stays clear or motion stops. Both recover. The beam has one physical outcome |
| V01 | Sweep step, vault, crouch exit, mantle and climb thresholds on either side and exactly at the limit | Stable classification, clear body path, no tunnelling, no repeated jumps |
| V02 | Change support velocity, rotate a platform and remove a hold during a correction | Retain appropriate momentum once, clear obsolete contacts and keep an independent recovery |
| V03 | Attempt unavailable boat, wing, rope and deep water handoffs | Existing protection remains. No invented transition or second movement driver |
| E01 | Repeat in both views with boots, capes, packs, height variation and reduced motion | Stable silhouettes, grips and footing, clear sightline, camera and local visibility restore |
| E02 | Throttle or hide a mesh, cancel during a contact marker, measure repeated transitions | One gameplay result, no replayed effects, no lingering channel reservation or growing allocations |

## Evidence and rollback

For each case record revision, content profile, actor configuration, controls, context, expected and observed outcome, authority role, first failing step and fallback. Use **PASS**, **FAIL**, **NOT RUN** or **OWNER ACCEPTED LIMITATION**. Keep simulation, native compile, solo editor, paired editor, separate processes, packaged solo, packaged pair, LAN, internet, visual review and owner acceptance distinct. Reverse host order for paired cases.

Report press-to-feedback and cancel-to-control times, hand and foot errors, accumulated slide, camera displacement, penetrations, movement corrections, packet counts, resident animation memory, frame-time distribution and worst transition on matched hardware and settings. Compare real-time clips with the same route and a separate clean profiling pass. Profile the current baseline before assigning tolerances. Count unsupported and fallback cases explicitly.

Reject any unauthorized frame of contact, unauthorized disclosure, duplicate transfer, stuck input or collision bypass. Disable only the responsible extension and retest the original walk, sit, gesture and exit. Retain the previous catalogue, equipment state and working release. Core admits only the tested scope. See [Guide 44](../44-PRODUCTIVE-EXECUTION.md) for a useful handoff and stopping point.
