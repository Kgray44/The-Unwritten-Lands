# 99 · Kestrel 01 — First Flight

[Charter](95-KESTREL.md) · [Flight model](96-KESTREL-FLIGHT.md) · [Workshop and tow](97-KESTREL-ENGINEERING.md) · [Integration](98-KESTREL-INTEGRATION.md) · **First Flight** · [Field tests](100-KESTREL-QUALIFICATION.md) · [Launch prompts](101-KESTREL-LAUNCH.md)

**First implementation brief · full outing unverified.** The player should be able to walk up with the device on their back, jump, open it, choose where to go, touch down and walk away in ordinary play. The best demonstration is a second flight from the same lip that ends somewhere else.

## Find the route before tuning the wing

Scout an accessible meadow and a naturally steep, unobstructed drop with a lower clearing on the admitted world. Look for a fork in the river, a pale stand of trees or a split rock that can guide a pilot without markers. Record the build, world identity, generator revision, weather and reproducible approach privately for testing. Give players walking directions from a normal start. Keep seeds and developer coordinates out of the default view.

Choose a near landing and a second reachable area off the straight line. If the world lacks a useful drop, isolate the model on a test slope and return the missing terrain case to Core. A debug spawn, staged platform or scripted camera can establish a fixture only. Do not change every seed to fit a test.

## Controls to prototype

[Private practice evidence](PROJECTS.md#evidence-notes--23-december-2026) distinguishes an assisted test start from the walk above. The later development branch reports F3 for equipment and F4 or primary click for the wing in its active context. Verify actual bindings on the tested revision. Keep F11 available for fullscreen.

Use the existing remappable action system. Confirm actual keyboard, mouse and gamepad conflicts on the admitted build before choosing keys. No binding below is a shipped control.

| Intent | Response |
| --- | --- |
| Equip or stow while standing | Fit the folded rig onto the back and preserve incompatible items through the existing equipment owner |
| Jump | Keep the ordinary jump, including a jump with no plan to fly |
| Deploy while airborne | A fresh action starts unfolding if clear. Holding jump across takeoff cannot accidentally open it |
| Bank and pitch | Lateral input banks. Forward lowers the nose and back rounds out. Offer inversion, dead zones and accessible alternatives |
| Look or change perspective | Maintain travel direction and accepted controls while looking around. Preserve orientation through the switch |
| Fold in flight | Deliberate separate intent returns to the real fall. Reopening takes time and space |
| Flare, land and move | Pitch trades speed for a gentler arrival. Restore grounded control and fold on supported touchdown |

Resolve camera, placement, emotes, seats and active lines before changing state. Reject conflicts with a short understandable reason. Never discard a photo, cut a line, erase an item or steal another action to make deployment succeed.

## Build in playable increments

### A · The two jumps

Use one editable [stock rig](97-KESTREL-ENGINEERING.md) and the [flight model](96-KESTREL-FLIGHT.md). Implement folded carry, free fall, opening, loaded glide and supported landing. Display an original, readable folded and open shape, opening motion and a cue when the harness takes load. Use the same solver from either starting point.

On the flat, alternate ordinary jumps and attempts to open. At the ridge, repeat the same input timing and speed. Compare no wing, immediate opening and delayed opening. The meadow should offer little benefit and the drop should allow sustained steering. Check the opening sweep against the lip. A fixed fall-speed cap, invisible upward impulse or automatic forward boost fails the comparison.

### B · Choose the other bank

Start with the same approach. Fly straight once. On a second pass, bank around the landmark, lower the nose to gain speed and flare toward the other clearing. Look back uphill during the turn, switch perspective and finish the approach. A player should be able to miss the clearing by making a poor choice. Capture a real miss as well as the successful landing.

Keep the wing readable through a small number of moving parts, taut cloth and changes in air sound. Show the pilot's weight transfer as the wing loads. Preserve the horizon and sight of the ground during flare. Avoid a hard camera cut, heavy blur or compulsory roll. Leave detailed fabric simulation for K04.

### C · Get out of trouble

| From | Event | Required outcome |
| --- | --- | --- |
| Folded or falling | No rig, held input, occupied line, blocked sweep or invalid state | Keep the current valid action. No delayed surprise deployment |
| Opening | Tip meets stone, player cancels or boots touch early | Stop the blocked motion. Fold or resolve supported contact. Never award full lift |
| Loaded | Low speed, steep bank or over-pull | Lose support progressively. Lowering the nose can recover only with sufficient room |
| Loaded | Fold and reopen repeatedly | Retain velocity across each edge, pay opening time each time and never gain free height |
| Approach | Ground slopes away or a wing clips a tree | Sweep the real contact, continue falling if unsupported and use existing impact recovery when needed |
| Any airborne phase | Water, invalid bounds, unload or travel | Relinquish the wing through one cleanup path. Defer immersion or safe recovery to existing owners |
| Grounded again | Jump, crouch, change view, use field camera or equip another tool | Normal bindings, poses, collision and camera return. No stuck glide, dangling tow or duplicate pack |

### D · Bring a companion

Run standalone first. Then, where available, fly as host and as client, watch from the meadow, join during opening and land apart. Compare accepted phase and contact on both ends. Test independent looks, differing graphics settings and a refused deployment. Report untested network paths separately. An isolated math test, local PIE session and remote player session answer different questions.

## Return and stopping point

Return A when genuinely playable and keep advancing B–D while independent. For full K01, use [the field card](100-KESTREL-QUALIFICATION.md) and [integration boundaries](98-KESTREL-INTEGRATION.md). Include ordinary entry, actual controls, route, revision, footage or precise observed evidence, comparison measurements, performance, rollback and open failures. Mark incomplete cases. Solo progress can stand on its own.

K01 has no dependency on a completed workshop, thermal field, rope launch, new biome, final cloth simulation or packaged build. Keep ordinary play available while Core evaluates the return. Later missions build on this same device.
