# 106 · Project Driftwood II — Under Sail

**Design brief · 21 December 2026** · Extension of [Driftwood DW07 and DW08](42-DRIFTWOOD.md). These are design decisions and proposed tuning targets. See [qualification](112-UNDER-SAIL-QUALIFICATION.md) for the limited evidence available today.

> Sail away from a timber dock, feel a gust arrive through the tiller and find a waterfall hidden behind an island. The first time, follow the ripples. The second time, get there faster because you know which side of the island has wind.

## Read by task

| I want to… | Start here |
|---|---|
| Take the helm, trim a sail or play with a friend | [107 · Handling, assistance and crew](107-UNDER-SAIL-HELM.md) |
| Model wind, water, heel, tacks and planing | [108 · Vessel dynamics](108-UNDER-SAIL-DYNAMICS.md) |
| Build a working rig or make the sail tell the truth | [109 · Rigging, cloth and refits](109-UNDER-SAIL-RIGGING.md) |
| Create a sailing lake, wind shadows and a convincing cockpit | [110 · World, light and sound](110-UNDER-SAIL-WORLD.md) |
| Connect the project to the live game and preserve a voyage | [111 · Integration, co-op and saves](111-UNDER-SAIL-INTEGRATION.md) |
| Reproduce the canoe experiment and judge handling | [112 · Qualification and evidence](112-UNDER-SAIL-QUALIFICATION.md) |
| Build the first playable crossing | [113 · First Voyage](113-UNDER-SAIL-FIRST-VOYAGE.md) |

## The promise

A new player makes a choice within seconds of boarding. A sailor can spend an evening refining the same crossing. Both experience the same boat. Wind, load, momentum and water determine what happens. Assistance handles routine work through the controls available to the crew.

1. **Leave quickly.** A prepared boat is available for the first outing. One action can cast off and set sail. No crafting chain, knot exam, packing checklist or repeated setup on return.
2. **Let the player feel the difference.** A clean tack carries speed. A poor one leaves the bow hanging in the wind. Give the player a way out and an intelligible reason to try again.
3. **Keep the water interesting.** Islands, eddies, shadows, shallow bars and anchorages change the route. A useful crossing should have at least one real decision beyond pointing at the destination.
4. **Respect quiet play.** A passenger can take a photograph, read the chart or do nothing. A solo player gets the whole voyage. No required second account or idle crew chores.
5. **Keep the canoe valuable.** A paddle is still the best tool in a narrow creek under branches. The daysailer earns its place on a long, open reach.
6. **Make depth voluntary.** The stock vessel works. Replace parts, change purchase, tune shape or learn a new maneuver because it changes how sailing feels. No recurring click-to-maintain tax.

## The first purpose-built boat

**Wayfarer** is a working name for an original small centerboard sloop. Use the [Day Sailer Association's design history](https://www.daysailer.org/Technical) as a scale and handling reference. Draw new lines, deck layout, fittings, insignia and materials. Do not import branded plans or imply measured performance of a production boat.

| Property | First design envelope | Why it matters |
|---|---|---|
| Length overall and beam | 5.1 m × 1.95 m | Two people can cross a cockpit, one can reach the controls |
| Empty sailing mass | 250–300 kg, including stock rig and fittings | Weigh the actual parts once. Add crew, gear and water separately |
| Sail plan | Roughly 13.5 m² total, initial split 9.6 main and 3.9 jib | Distinct controls and centers of effort. Record area after reefing |
| Appendages | Pivoting centerboard, kick-up rudder and tiller | Sailing to windward and landing at a shallow bank require different settings |
| Draft goals | Approximately 0.2 m up and 1.15 m down at design light load | Derive actual clearances from immersed geometry, heel and cargo |
| People | Prove solo and a pair first. Reserve layout for up to four | Admit further seats only after load, access, stability and recovery tests |
| Shore gear | Stowed oars, painter, fenders, accessible centerboard control | Calm departures and arrivals remain playable |
| Character | Red painted topsides, varnished rails, woven cream sails, small forward cuddy | Readable silhouette at distance and credible working details at arm's length |

Target a responsive displacement hull with a credible transition to planing under favorable conditions. Treat that transition as a later measured result. A hull that never planes during First Voyage can still pass. Determine stability from the new hull, including flooded and inverted cases before enabling capsize. Never scale the canoe's inertia or copy its small-angle stability limit into this boat.

## A voyage worth repeating

At launch the player notices water tapping the planks and the halyard tapping the mast. The boat trims down under their weight. A sheltered patch lets them push away with an oar. As they clear the trees the jib fills, the loaded sheet straightens and the bow begins cutting a distinct wake. A fan of ripples moves in from open water. A crew member shifts to the high side. The helm loads and then relaxes as the main eases.

The short path behind the island loses the breeze. The longer outside path may win. Beyond the island the waterfall becomes audible before its source is visible. Ease down, raise the board, coast in and secure the boat. Walk ashore with the camera. Returning to the same boat and finding the way home completes the experience.

The journal can preserve a hand-drawn course, a newly named cove and a photograph. Recording is voluntary. The player can put the chart away and read the landscape instead.

## Stages of delivery

All identifiers below extend the original DW series. They do not replace DW01–06 or mark anything as shipped. Deliver useful increments independently under [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md).

| ID | Observable result | Decision before widening scope |
|---|---|---|
| DW-S01 | Sail the canoe in protected water, lower the lug, paddle back | Establish the present envelope, controls and recovery |
| DW-S02 | Board a dedicated sloop, shift crew, float and ground | Verify mass, draft, righting, collision and one safe landing |
| DW-S03 | Set main and jib, steer and change board depth | Demonstrate drive, leeway, loss of steerage and a real no-go sector |
| DW-S04 | Depart, tack, gybe, recover from irons and return with assistance | First playable crossing. Include readable cloth and cues from the start |
| DW-S05 | Read luff, twist, tension and sail transfer up close | Agree on visible and simulated load in motion |
| DW-S06 | Pick the windier side of an island | Validate moving gusts, shelter and water response together |
| DW-S07 | Move to the rail, hike, duck and steer in either view | Hands, mass transfer, clearance and comfort agree |
| DW-S08 | Share helm and jib, swap roles, disconnect and rejoin | Prove two independent clients see one outcome |
| DW-S09 | Anchor, dock, leave, save and return | Verify durable attachments and dismount at multiple sites |
| DW-S10 | Reef, fly an optional spinnaker, encounter stronger weather | Validate load limits, recovery and large angles before hazardous states |
| DW-S11 | Refit tackle and compare two measured runs | Mechanical gain has a cost in travel, mass or losses |
| DW-S12 | Follow connected water to new anchorages | Verify passage, streaming and return before promising a route |

## Beyond the first lake

Retain the dugout and sailing canoe. Add a utility rowboat, lively training dinghy and simple catboat where their handling opens a different kind of trip. A lightweight catamaran needs separate immersed hulls and asymmetric hull lift. A pocket cruiser earns its berth through shelter and longer trips. A coastal sloop and cargo ketch bring ballast, draft and carrying tradeoffs. Each requires its own measured mass model, handling envelope and recovery.

A future boatyard can expose station shapes, beam, displacement, centerboard, ballast, mast step and rig. Preview trim, flotation, deck clearance, centers and estimated balance on a parchment drawing. Launch a reversible trial, compare it with the stock craft and let the builder refine it. No vessel editor, open ocean, procedural archipelago or industrial supply chain is required to ship the first crossing.

## The first gust offshore

Include a sheltered departure, an exposed headland and a moving gust in the first voyage. Compare mast and deck against a shore vane. Identify differences caused by boat motion, sampling height and shelter before tuning sail force.

[Living Air · world responses](Weatherglass/Living-Air/Consumers.md)
