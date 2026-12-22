# 114 · The Art of Effortless Realism

[Game design and feel](19-GAME-DESIGN-FEEL.md) · [Quartermaster](115-QUARTERMASTER.md) · [Playtests](122-QUARTERMASTER-PLAYTESTS.md)

**Game-wide design direction · 21 December 2026**  
*Realism of consequence. Simplicity of interaction.*

An explorer at the dock can feel the stern settle as a crate lands, hear the painter slip free and steer into a gust. The boat cares where the crate sits. The player can leave the knots to their character.

That distinction governs movement, gathering, building, crafting, inventory, machinery, navigation, photography, travel, maintenance and future systems. It preserves the freedom in [the vision](00-VISION.md). These are design goals for contributors. Timings below are starting hypotheses for playtests.

## What earns time on screen

Let a player notice something, imagine a use for it, prepare, try an idea, see its effects and find a new possibility. A mountain reveals a lake. The lake invites a cottage. A stream powers the workshop that equips a boat. The boat reaches another shore. Sitting on that dock all evening is also a complete way to play.

1. **Physical credibility.** Preserve effects a player can anticipate or learn. A crosswind, a wet slope and a long spar present different choices. Signal each before commitment.
2. **Simple interaction.** Express a familiar intention once. Let the character execute the known steps. A second prompt earns its place by resolving real ambiguity or protecting something important.
3. **Optional depth.** Offer a workable default and let players take over one operation at a time. Taking control should change what they can do, with no arbitrary reward for extra clicks.
4. **Respect for time.** Count preparation, waiting, menus, recovery and return trips. Keep short sessions worthwhile. Let players save midway.
5. **Meaningful decisions.** Ask what the player will decide differently because a property exists. Suppress properties that only oblige repeated acknowledgment.
6. **Intelligent assistance.** Use existing inputs, parts and reachable materials. Explain a failed action with a cause and a useful next choice.
7. **Natural progression.** First trips are already generous. Tools make new routes and bigger ambitions possible. Familiar work gets easier.
8. **Forgiving experiments.** Preview, cancel, undo when safe, salvage when committed and recover from broken placement. Protect other players' work.
9. **Freedom.** No compulsory hunger, timed upkeep, skill grind, transport empire or technology tree. Preserve free building and exploration.
10. **Wonder.** Give wind, wildlife, conversation and silence room. No boot-condition toast over a sunset.

## The decision test

Before adding a manual step, describe one scene where it changes the player's plan. Identify the cue, the consequence, the reversible action and the repeat path. Then remove the step in a playtest. If nobody misses the decision, sensory pleasure or mastery, keep it out of the default flow.

| Treatment | When it belongs | Example |
|---|---|---|
| Experience in real time | The journey or reaction is the attraction | Sail into a gust, glide a ridge, watch a tree settle, guide a suspended beam |
| Compress into a short gesture | The player chose the outcome and should feel it happen | Buckle a pack, set mooring lines, process a trunk, place a wall |
| Run in the background | Outputs can mature while the player leaves | Season boards, cut a batch, charge storage |
| Resolve immediately | No further information changes the decision | Sort eligible stock, count fittings, apply filters, allocate a reservation |
| Offer expert control | A different technique can produce an intelligible difference | Trim a sail, balance a load, choose grain, vary gear ratio |
| Remove | The only result is another interruption | Place every nail, sharpen every few cuts, eat on a timer, wait real weeks for timber |

A satisfying gesture may remain optional. Let people coil a line or arrange shelves because they enjoy it. Do not pay an efficiency bonus for doing chores manually.

## A single intention

An ordinary, unambiguous command acts on the focused target. Show the predicted object and destination before a move. Use a brief animation with an identifiable handoff. Repeated use can shorten the flourish. Leave movement, look and safe cancellation available wherever the action allows. Shortening presentation never credits unperformed physical work or bypasses a closed path.

| Intent | Default action | When to ask for a choice |
|---|---|---|
| Gather | Collect nearby loose items in one sweep | Protected growth, somebody's belongings or a bundle that will not fit |
| Prepare | Pack for expedition or equip preset | Required gear missing, occupied mount or proposed substitution |
| Move | Store bundle, load aboard, unload or deliver materials | Several plausible destinations, blocked route or changed ownership |
| Make | Build the selected plan from local permitted stock | Structural consequence, unique stock or irreversible cut |
| Maintain | Repair all eligible items at the bench | Scarce part, named heirloom, risky refit or change of specification |
| Depart | Ready vessel, cast off and sail | Obstruction, unsafe load, occupied control or crew still ashore |
| Return | Moor and put away supplies | Capacity, permission or protected equipment prevents completion |

The one-action rule applies after the decision is clear. It never authorizes destructive guesses or remote movement. Batch results summarize exceptions together. Show one actionable reason first. Avoid a modal for every item.

## What the same world offers different players

**Forestry.** Aim the fall, feel several axe impacts and watch branches react. Offer useful cuts or preserve the trunk. An interested shipwright can match curvature to a template and save the exact section. Nobody clears every twig.

**A waterwheel.** Place a complete working assembly at a suitable stream, see the available head or flow and connect a workshop. An enthusiast adjusts diameter, blade layout, transmission and load. A specialist can place shafts, gears, flywheel, generator, battery, governor, sensors, brake and automatic sluice individually. The preset instantiates inspectable parts under [physical engineering](45-PHYSICAL-ENGINEERING.md). A dry site, missing connection or overload has the same consequences in every case. Where live water coupling is unavailable, label the demonstration and keep it isolated.

**Sailing.** A prepared boat offers assisted rigging, sail raising, trim, steering, tack, docking, anchor and stowage. Individually take over sheets, halyards, tiller, mooring lines, anchor rode, cargo and rig design. Keep rudder authority, sail load, momentum, draft, clearance and genuine calm. Let a passenger sit, talk or take photographs without joining a crew minigame.

**Building and repair.** A wall takes a short placement action. The carpenter may choose joinery and exact timber. A batch of fasteners is one order. Maintenance should be occasional and foreseeable, with visible wear when useful, a batch repair option and no surprise destruction on returning after an absence. A worn tool can still help the player get home.

**Travel and photography.** Preserve immediate camera access, free gaze, first and third person. No unpacking prompt between a sighting and a photograph. Let the explorer set down a pack and climb. Offer assistance for climbing, mounting and steering. A poor packing choice never freezes the walker.

## Who controls what

| Scope | Examples | Rule |
|---|---|---|
| Personal | Automatic sorting, trim, balancing suggestions, climbing help, snapping, guidance, reduced motion, remapped actions, hold or toggle | Change independently, persist locally and respect input ownership |
| Shared object | Helm, winch brake, storage filter, cargo tie-down, destination, machine setting | The current authorized operator controls it. Hand off explicitly. Lose input safely on disconnect |
| World | Resource abundance, construction costs, creative supply, optional danger, material wear and processing pace | Show before joining. Host changes are visible, prospective and preserve existing possessions and reservations |

Assistance proposes or performs the same valid actions a skilled operator could perform. Never multiply force, ignore a collision, create finite stock, reveal hidden map data or silently rewrite another player's choices. An assisted skipper and a manual engineer can share one boat. An explorer can opt out of both jobs. Creative supply is an explicit world rule with separate accounting.

## Time is a design material

For a stocked lakeside cottage close to its dock, aim for roughly one minute from control to purposeful movement away. Budget about 15 seconds to pick and pack a preset, 15–30 seconds to reach the dock, 5–15 seconds to load and 10–20 seconds to ready and leave. Overlap compatible steps. The upper ends sum to 80 seconds, so measure the whole trip. No hidden cuts. A separate prepared-berth test starts at the dock and aims for 30 seconds under the [Under Sail proposal](https://github.com/Kgray44/The-Unwritten-Lands/pull/99).

| Available time | A welcome outcome |
|---|---|
| Five minutes | Enjoy the view, put a shelf to use or capture a photograph |
| Fifteen minutes | Finish a useful activity, take a short trip or improve equipment and save |
| Thirty minutes | Complete a small expedition or build a dock |
| One hour | Have a shared adventure with room for an unplanned detour |
| Three hours | Finish a substantial invention or distant outpost |
| A hundred hours | Recognize a personal history in the landscape and belongings |

These are opportunities. Never show a countdown or shorten a beautiful passage to satisfy a preparation metric. [Playtests](122-QUARTERMASTER-PLAYTESTS.md) separate voluntary lingering from forced delay and keep raw elapsed time visible.

## Review a new feature

Bring a fresh player, a returning player and a curious specialist through the same meaningful outcome. Record what each wanted, where control passed to the game, what surprised them, forced repetitions, the failure path and the quickest way to resume. Ask which moment they would happily repeat and which they would skip. A mechanically correct feature that people dread using needs another design pass. A faster version that erases the falling tree, gust or visible result also needs another pass.
