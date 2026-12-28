# 115 · Project Quartermaster

[The Art of Effortless Realism](114-EFFORTLESS-REALISM.md) · [Integration](121-QUARTERMASTER-INTEGRATION.md) · [Playtests](122-QUARTERMASTER-PLAYTESTS.md)

**Inventory, materials and transport · Future design · 21 December 2026**  
*The things we carry. The places we build.*

You return from a creek with an awkward oak crook, a sack of fittings and a photograph. One action puts the fittings away. The crook stays by the bench under the name of a boat. The photograph stays yours. On the water weeks later, a glance beneath the deck shows exactly where that crooked branch went.

**The player decides what is worth carrying, where it belongs and what it might become. The character handles the bookkeeping.** A person who only wants a walk can leave home immediately. No pack, inventory tutorial or resource economy stands between them and the woods.

## Read by question

| Question | Guide |
|---|---|
| How much realism belongs in any activity? | [114 · The Art of Effortless Realism](114-EFFORTLESS-REALISM.md) |
| What can I carry, see, drop and recover? | [116 · The traveler](116-TRAVELER.md) |
| Where is it, who needs it and how do I put it away? | [117 · The Quartermaster's Ledger](117-QUARTERMASTERS-LEDGER.md) |
| Which piece should I cut and what survives the cut? | [118 · Materials and memory](118-MATERIALS-AND-MEMORY.md) |
| How do I get an intact load across a lake? | [119 · Cargo and passage](119-CARGO-AND-PASSAGE.md) |
| When is it worth building a transport system? | [120 · Supply networks](120-SUPPLY-NETWORKS.md) |
| How do equipment, storage, crafting and physics agree? | [121 · Integration and persistence](121-QUARTERMASTER-INTEGRATION.md) |
| What would prove this is fun, reliable and quick? | [122 · First Delivery and field trials](122-QUARTERMASTER-PLAYTESTS.md) |

## First Delivery

A small boathouse needs a peg rail to dry a coil of line. A crate on the bank contains a short board, two pegs and a spare fitting. Pick it up, deliver it to the adjacent bench, build the rail, hang the line and return the spare to its drawer. Walk away. Save, reload and find the same coil waiting. The rail is useful storage in the very first story.

Start with a stationary bank and a compact work area. Repeat the same trip from a moored canoe when durable vessel recovery exists. The first version can show the complete decision using a narrow set of objects. It does not require a forest economy, a working shipyard or a general factory simulator. [Guide 122](122-QUARTERMASTER-PLAYTESTS.md) specifies stock, transactions, clocks and negative tests.

## Six delivery phases

| Phase | What changes for the player | Evidence to bring back |
|---|---|---|
| Q01 · Possessions | Pick up one intact crate, use a local bench, keep the spare and retrieve the hung line | First Delivery with exact counts, save and interrupted-transfer recovery |
| Q02 · The Traveler | Pack a kit, see it on the body, set it down, climb, find it and recover it | Both perspectives, accessible input, conflicting mounts, blocked placement and reconnect |
| Q03 · The Quartermaster | Search physical stores, deposit once, stage supplies, protect a partner's stock and refill a preset | Before and after shelf views, two competing projects, one partial return and a repeat visit |
| Q04 · The Craftsman | Gather useful timber, choose a cut, fit a bend, season a batch and preserve a component's history | A traceable part and its offcuts, easy substitutes, a cancelled job and a recovered heirloom |
| Q05 · The Carrier | Move a sealed kit by cart, crane and water, feel trim, unload and resume after interruption | Same container across parents, physical response, vessel recovery and no double load |
| Q06 · The Supply Network | Turn repeated work into an optional route with stock limits and real machinery | Successful delivery, stop under fault, restart without duplication and measured time saved |

These phases describe integration order, with reusable parts introduced early where needed. They are never an unlock tree. A phase can ship in useful increments. Q05 depends on the admitted transport mode, Q06 on a reliable physical route. Do not hold the first walk, workshop, canoe or photography hostage to the full sequence.

**Project register handoff.** Keep Quartermaster Q01–Q06 and [Artisan · Gathering and crafting](123-ARTISAN.md) separate in the [project overview](PROJECTS.md). Quartermaster owns custody, claims and jobs. Artisan defines a feasible shape, process and functional outcome. A single accepted transformation can exercise both contracts. Record implementation evidence independently, including the [First Delivery return](https://github.com/Kgray44/The-Unwritten-Lands/pull/101). Neither design earns implementation credit on its own.

## The larger journey

1. **Leave.** Choose a photography or boatbuilding kit. A forgotten optional lens stays on the shelf. The player can still depart. Load a crate and let the canoe settle.
2. **Notice.** Find a forked oak above the river. Photograph it, compare a pattern, record a mark or pass by. No automatic marker gives away an undiscovered grove.
3. **Choose.** Take fallen material, cut a permitted section, choose a simpler joint using straight stock, or keep exploring. No rare fork blocks ordinary construction.
4. **Bring it home.** Select a manageable bundle, use a sled or ask a friend to guide a winch. A towable raft can carry a trunk that cannot fit the canoe.
5. **Make.** Deliver directly to a named project. Choose which surface to preserve, use local stock and let the ledger reconcile the offcuts.
6. **Remember.** Install the brace, sail with it and optionally add a note or a photograph. Later, salvage it for another build. The player owns the story.
7. **Improve.** A favorite route may acquire a trail, landing, cableway or warehouse. Each improvement leaves more time for the next destination.

## Boundaries

- **One world, one owner for each record.** Core validates every durable change, including in solo play. Quartermaster supplies the shared model. A preview, recipe, shelf, boat or UI never owns a second copy.
- **Distance stays meaningful.** Familiar work in one reachable area should take one command. A remote ledger entry supplies knowledge. Moving it still calls for a journey or a proven route.
- **Protect the exception.** Batch common stock. Preserve exact lengths, marked pieces, fitted tools, project claims and personal belongings. Bulk convenience cannot silently use a keepsake.
- **Keep the economy optional.** Free construction remains available. Do not retrofit costs onto an existing save, add mandatory hunger or force every traveler into logistics.
- **Respect native play.** Use the existing UE project, character, input, cameras, permissions and save contracts. This is prospective design. It assigns no active workers, changes no release priority and makes no claim of a shipped ledger, cargo service or automated settlement.

## Research that shaped the design

These are precedents for particular decisions. All presentation, art and implementation belong to this game.

| Evidence | Decision for this world |
|---|---|
| [Death Stranding field tips](https://blog.playstation.com/2019/11/07/hit-the-ground-running-with-these-day-one-death-stranding-tips/) and [Outward equipment](https://outward.wiki.gg/wiki/Inventory) | Give large cargo visible consequences and let the explorer set a pack down |
| [Vintage Story storage](https://wiki.vintagestory.at/Bags) and [Eco linked storage](https://wiki.play.eco/en/Storage) | Let material piles furnish a place and let nearby benches use stock |
| [Enshrouded storage update](https://enshrouded.com/zh-Hant/news/enshrouded-forging-the-path-is-live) and [Factorio logistic requests](https://wiki.factorio.com/Logistic_network) | Make return sorting one action. Allow optional replenishment rules |
| [Shipbuilding crooks](https://jervisbaymaritimemuseum.asn.au/crooks-and-knees-in-shipbuilding/) and [foresters' templates, figure 7](https://eprints.gla.ac.uk/294294/1/294294.pdf#page=45) | Let a boat plan change how a player looks at a tree |
| [Canoe trim](https://www.rei.com/learn/expert-advice/packing-your-boat.html) and [Keane Wonder Mine](https://home.nps.gov/places/keane-wonder-mine.htm) | Give a load a location in the boat and give a valley a reason for a tramway |

## Bound objects inside a stack

[Project Aether · design](Aether/Enchantment.md) — Group similar items for browsing while preserving each core’s charge, maker, binding and custody. Preview the exact member before irreversible work. A request for any compatible part excludes a protected keepsake unless the owner deliberately selects it. Test a gift and a recharge on two otherwise similar lanterns.
