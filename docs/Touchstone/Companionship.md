# Touchstone · Companionship and shared activities

**TS05 and TS07 · Owner direction, 22 December 2026**

[Touchstone](README.md) · [Player and network](../04-PLAYER-NETWORK.md) · [Embodiment](../20-EMBODIMENT.md) · [Acceptance routes](../Embodiment/Shared-Playtests.md)

## The same summit, two good evenings

Two friends reach a ridge and sit down facing the lake. One stretches his legs, the other leans on his hands. One points towards a questionable bridge downstream. They watch in companionable silence. On another visit one might take out a flask or offer a fist bump. The friendship route needs its own authored motion and timing. It should feel complete even if romantic content is never installed.

On the same ridge, two partners who have both enabled automatic affection sit beside one another. The game picks a fitting variation. They might settle shoulder to shoulder, rest a head on a shoulder or simply enjoy the view. One opens a journal with the free hand. Both remain seated. The reader turns a page, shows a photograph, closes the cover and settles back. They can stay as long as they want.

**Both players choose to sit. The game can choose how they settle.** Neither player has to find a particular emote. Merely walking past someone, spawning nearby or opening a menu never starts a paired action.

## Personal settings within the common settings system

Use **Settings → Social → Companionship → Recognized Players**. Wayfinder presents the same definitions as the central settings system. Keep these controls under the local player's private profile. World rules may limit supported interactions. Hosts, world presets, mods, character traits and difficulty cannot grant a personal permission.

Identify a peer using the authenticated, stable player identity, scoped to the identity provider. Show the current name and a distinguishing account hint for duplicates. A new name keeps the same identity. A new account with an old name inherits nothing. Unknown, offline-unverified, ambiguous, blocked, removed or unresolved identities cannot qualify for automatic romantic animation. A guest slot, controller index, save owner, display name or avatar is insufficient.

| Settings depth | What the player controls |
| --- | --- |
| Quick | Independent, Friendly, Affectionate, Romantic or Custom for the selected peer. A global pause for all automatic contact and a return to Friendly |
| Detailed | Shared seating, gestures, invitations, contact types, automatic versus invitation-only, proximity, frequency, gaze, variation and photography behaviour |
| Engineering | Per-activity choices for walking, seated, standing and lying positions. Repeat avoidance, cooldown, transition intensity, reduced movement, reaction frequency and privacy controls |

The side panel explains the highlighted choice, its effect, default, scope, counterparty requirement, incompatible states, reset and a local preview with neutral stand-ins. Mark the effective status in words. **Mutual** appears only for an enabled intersection. Otherwise show the player's own setting and “Automatic contact unavailable.” Never report who declined, whose option is off or whether somebody selected you privately. Applying a preset previews the exact changes and requires a deliberate save for that person. No global romantic enable, bulk import or silent expansion when a new clip arrives.

| Permission | Initial state | Result |
| --- | --- | --- |
| Independent paired scenery poses | Friendly for recognized friends | Coordinate separate, non-contact resting poses when both allow. Independent remains available |
| Friendly contact | Ask | Offer a high five, fist bump, handshake or friendly hug. Each physical invitation still needs acceptance |
| Romantic animations with this person | Off | Both must turn this on for this exact pair before any romantic interaction |
| Affectionate seated variations | Off until deliberately included | Affectionate preset may include close seating, linked arms and shoulder rest. Show each choice |
| Hand-holding, embraces, dancing, lying close, kisses | Off individually | Offer separate Off, Ask or Automatic per category. Automatic kisses require a separate explicit choice by both players |
| Showing a page, photograph or map | Private | Explicitly share a selected permitted item. Romantic permission never grants access |
| Helping, carrying, rescue, transferring property | Separate action | Use the relevant invitation or transaction. Relationship status confers no authority |

Friendly is the default. Independent suppresses coordinated ambient choices. Romantic offers the broader list for review, with kisses initially off. Custom permits individual choices. A player may allow comforting hugs with one friend and decline every automatic contact with another. Classify each variation as authored. A friendly greeting can never follow a linked transition into a romantic pose.

## Permission decision

For each category use the most restrictive common setting. A romantic category also requires both master switches for this particular pair, a verified live session, matching category definitions and valid context. Unknown categories default to Off.

| A and B for this category | Automatic choice | Direct invitation |
| --- | --- | --- |
| Either Off or missing | Exclude | Unavailable |
| Ask and Ask, or Ask and Automatic | Exclude | Use a fresh, explicit offer and acceptance |
| Automatic and Automatic | Eligible in the allowed activity | Still cancellable. A manual invitation always requires a reply |

A standing mutual choice covers **only** the specified automatic ambient variation. It does not accept a pending offer. Preserve [Wayfinder's invitation rules](../53-WAYFINDER-II.md) for intentionally requested pair actions. Never offer romantic contact through a friendly category. Owner-defined settings should work in either host order and across restarts. Persist private choices, never live pose tickets, in-progress contact or a journal share.

### Authority and withdrawal

1. Resolve both authenticated identities and current session generations. Each client privately checks its local choice. Use an approved private matching path to evaluate the specific pair. A trusted service is one option. Keep the interface usable with a local test provider. Never distribute preference tables or one-sided selections to peers or observers.
2. Issue a short-lived agreement scoped to the two identities, current connection generations, allowed activity and categories, policy revisions and expiry. A listen server controlled by another player is not a private store for unilateral choices. Until confidential mutual matching is available, keep automatic romance unavailable on that path. Use synthetic pairs for offline tests.
3. Authority verifies the current agreement, both eligible seats, occupancy, separation, common clip support and available limbs. Reserve the pair once. Send one accepted presentation record with an opaque pair ticket, role mapping, safe variation, support-relative anchors, phase, start time and revision. Observers can see the public pose. They never receive private configuration, eligibility lists or page contents.
4. Recheck on every contact transition, pose change, policy revision and loss of support. Either player moving away, pressing Cancel, blocking, switching off a relevant option or leaving immediately clears their local contact and invalidates the joint authorization. Authority releases both roles, suppresses stale replies and prevents re-entry until renewed intent. No exit animation may hold a player in contact.
5. A timeout, incompatible version, reconnect or missing identity returns to separate poses. Re-resolve permissions on the next deliberate opportunity. Never replay an old agreement. For explicit invitations, the existing partner, kind and ticket must all match. Rate-limit repeated offers and give decline and cancel equal prominence.

Only the two participants see the reconciled settings status. Do not record names, private choices, photographs or page text in traces. Use synthetic account labels in testing. An observer's reduced-motion setting may simplify rendering without changing the accepted action.

## Picking a natural variation

Trigger selection when the second player has actually settled within a compatible outdoor seating arrangement. Both players must be available, facing a plausible shared sightline, with no pending action, UI capture, or earlier cancellation for this sitting. Never pair across intervening geometry. Use common support geometry and available space on slopes, benches, rocks, logs, docks and boats. If there is no confident pairing in a group, retain independent poses or let a player deliberately choose a neighbour. Do not replace an existing partner when somebody walks closer.

1. Filter by **permission first**, then by activity, common assets, body fit, support, carried gear, hand occupancy, environment and exit clearance. Test both role assignments where permitted. Discard unsafe transitions as well as unsafe end poses.
2. Score the remaining variants using authored weights, sightline, weather, time, selected mannerisms, duration, recent poses and surrounding group. On a clear summit prefer outward-facing poses. Around a fire favour warmth and conversation. Avoid mirrored motion and identical timing for friends.
3. Draw once on authority from a stable ordered list, using a session draw ID and the accepted seat generation. Record the chosen variant for both roles. A replay fixture with the same inputs should reproduce it. Frame rate, camera changes and late join must never reroll it.
4. Keep a small recent history per session. Downweight repeats, use a minimum dwell and allow stillness. When only one legal variation remains, hold it. Empty lists fall back to independent rest. Never loosen a permission to improve variety.
5. Natural changes may occur after a quiet interval, on finishing a book or as the weather changes. No escalating timer. A portrait hold freezes incidental changes. Moving, cancelling or choosing a separate pose wins immediately.

**Illustrative tuning only.** With every relevant permission and fitting clip available, try weights of 25 for sitting close, 20 for a shoulder rest, 20 for an arm around a companion, 15 for holding hands, 15 for independent rest and 5 for a brief kiss. Remove ineligible entries and renormalize. For friends give full weight to independent variations such as leaning back, drawing up a knee, taking in the horizon or following a point. The romantic weight for friends is always zero. A flask requires an actual available flask. A stone toss is a deliberate gameplay action.

## The journal without a pose reset

Maintain the seat as the base activity. Contact, gaze, a held object and a private reading surface occupy separate channels. [Embodiment](../20-EMBODIMENT.md) solves their fit. [Explorer's Journey](../37-EXPLORERS-JOURNEY.md) owns entries and disclosure. [Field Camera](../31-FIELD-CAMERA.md) owns the image. [Free Gaze](../32-FREE-GAZE.md) retains each view.

| Beat | Visible behaviour | What stays true |
| --- | --- | --- |
| Settle | Approach a free spot, sit and settle into a selected pose | Neither capsule moves to fake a fit. Both cameras remain independent |
| Reach | Open the journal with the outer hand, support its spine on a knee | Keep a compatible shoulder contact. If both hands are needed, release only the conflicting grip |
| Read | Tilt the cover naturally. A companion may glance at the book | Remote pages show a neutral illustration. Free look and privacy remain available |
| Share | Choose Show this page and the intended reader. Let them accept or ignore | Share only a permitted snapshot or page reference. No access to unrelated entries, hidden terrain, full gallery or future pages |
| Turn | The reader turns a page without standing. The other player may look away | End the previous disclosure. Each new private page stays private until shared. Clear remote page data on expiry or withdrawal |
| Close | Return the book and resume the still-valid shared or independent rest | Recheck current permissions and occupied hands. No fresh invitation for unchanged permitted ambient contact |
| Interrupt | Either player stands, switches tasks or loses connection | End shared gaze and disclosure. The remaining player can keep reading independently if supported |

If no suitable holding pose exists, keep both seated, relax the touching arm and use a lap pose or a local reading surface. Show an unavailable reason for an unsupported handoff. Never open the other player's journal or take control of their camera. Use the same layering for stargazing, shared maps, listening to music, watching wildlife, sitting under shelter, a picnic and riding as passengers. Secure boarding and other safety-critical duties always take precedence.

**Photographic extension.** A player sets up a tripod and timer when the camera supports them, joins a seat and lets the natural variation settle. Hold the pose only by choice. Capture permissions, saving, framing, gallery sharing and displaying a print at home remain separate actions. A declined portrait never changes the friendship or relationship settings.

## Release gate

Run the [two summit routes and fault matrix](../Embodiment/Shared-Playtests.md) with both host orders. A single unauthorized romantic pose, including an entry or exit frame, or a private page visible to an unauthorized observer fails this feature. Disable the paired extension and retain ordinary seating while correcting it.
