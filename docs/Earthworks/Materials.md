# From excavation to supplies

[Earthworks](README.md) · [Tools](Tools.md) · [Shared edits](Terrain.md) · [Field tests](Field-Tests.md)

**One shovel stroke has two visible results.** The bank changes shape and the player gains useful material. Direct redistribution counts too. When a rake takes down a high spot and fills a rut, the soil can move directly between them. A dust particle, a cosmetic pebble and a new inventory icon cannot each pay out the same rock.

## Read the ground

Use one shared material catalogue. Geology selects deposits, the tool and processing determine form, and a particular lot carries its own measured condition and history. Link to Material Science when available. Avoid parallel definitions of granite, gravel or a twig in different projects.

| What appears in a cut | Recoverable supply and response | Useful next step |
| --- | --- | --- |
| Leaf litter, roots and fallen twigs | Scoop loose organics, separate identifiable sticks and expose anchored roots | Mulch, compost, kindling or named crafting pieces |
| Humus and topsoil | Strip and stockpile fertile earth separately from subsoil | Flower beds, orchards, agriculture and restoring verges |
| Dense subsoil | Cut banks and compact selected fill | Embankments and graded ground |
| Clay | Cohesive when moist, holds a sharper edge under suitable conditions | Pond lining, pottery, bricks and sealing |
| Sand | Loose grains slump and drain | Glass feedstock, mortar and filtration |
| Rounded gravel | Loose permeable aggregate can be screened by size | Paths, drainage beds and foundations |
| Peat | Compressible organic deposit in wet ground | Soil conditioning and organic amendments |
| Weathered rock | Break along fractures, grade fragments | Rubble, crusher feed and aggregate |
| Granite bedrock | Split blocks or gather fragments according to the cut | Stonework, fireplaces and crushed aggregate |
| Limestone | Recover carbonate rock | Lime and cement feedstock through appropriate processing |
| Slate | Split along suitable bedding | Roofing, paving and decorative stone |
| Mineral-bearing seams | Keep host rock and ore grade together until separation | Refining, tailings and useful by-products |

These are possible local sequences, never a universal layer cake. Compare a deep alluvial riverbank, a ridge with centimetres of soil over granite and a forest cut threaded with roots. Lens-shaped clay, boulders, fractured seams and buried organic pockets can cross region boundaries. A cut across three strata returns their separate measured contributions. Tilling soil changes its suitability in place. Exposing ore reveals an opportunity, it does not harvest it.

## An ordinary dig

1. Aim at the bank. The preview can say **Topsoil → garden pile**. Inspect for depth, composition, moisture, destination, estimated quantity and remaining capacity. Indicate uncertain or concealed layers honestly.
2. Choose once where material should go. Offer the implement, a reachable container, wheelbarrow, marked pile, eligible local storage, direct fill or automatic collection. Remember the preference while valid. Keep valuable finds and pinned lots distinct.
3. At contact the host resolves the actual cut against current terrain, reach, tool capacity, rights and the legal receiving space. Take only the portion that can be delivered. If a smaller cut would break the plan or support, leave the bank intact. Explain **Cart full · set a pile here** and offer a nearby legal spot.
4. Move the measured result to its destination in the same durable change as the cut. A full pack never deletes earth. A pile needs stable free space, access and capacity. A cart moving away, a closed gate or another player reserving the pile triggers revalidation.
5. Show the new edge, a filling bucket or growing pile and a quiet optional receipt. Releasing a hold stops future strokes. Cancel before contact changes nothing. A partial job displays what remains and resumes from that state.

A spoil pile is physical stock with one custodian. Its visible shape follows its contents. If a player spreads it onto the landscape, debit the pile and credit the placed layers once. Digging that layer later draws only from the remaining deposit. Pouring the same gravel back into the barrow cannot pay twice.

## Mass, volume and water

Use a consistent accounting basis for dry solids per constituent, plus separately tracked water where simulated. State units and basis on catalogue values. Track in-place volume, loose volume and compacted volume independently. Fragmentation, porosity and compaction change bulk density. Transport limits check occupied volume and total wet mass, along with load balance.

For an ordinary transfer with no processing or outside input, the dry mass removed for each material must equal the sum of **distinct** final destinations, including new fill, loose stock, carried load and any tracked suspended or spilled solids. Derive moved quantities from the actual before/after solid intersection, never the nominal tool radius. Use bounded fixed units and carry rounding residuals against the source record so repeated tiny cuts cannot mint material. Define and publish any geometric approximation tolerance separately.

### A garden cut

The figures below are arithmetic test inputs, not calibrated geological constants.

| Step | Calculation | Required state |
| --- | --- | --- |
| Strip topsoil | 0.20 m³ × 1,200 kg/m³ dry bulk density | 240 kg dry topsoil reserved for beds |
| Cut clay beneath | 0.10 m³ × 1,600 kg/m³ | 160 kg dry clay |
| Loosen the clay | 160 kg ÷ 1,280 kg/m³ | 0.125 m³ of loose clay |
| Fill a barrow limited to 0.075 m³ with sufficient payload | 0.075 × 1,280 | 96 kg in the barrow and 64 kg on the spoil pad |
| Compact that load into the pond liner | 96 kg ÷ 1,600 kg/m³ | 0.060 m³ of liner and an empty barrow |
| Reconcile the site | 240 + 64 + 96 | 400 kg dry solids in three destinations |

This is a series of strokes. If the spoil pad is unavailable and the barrow is the only clay destination, stop after removing 96 kg of clay. The other 64 kg stay in the bank. Test both paths. Add 12 kg of carried water to the 96 kg load and the payload becomes 108 kg. Drainage must credit a receiving water store or an explicit boundary transfer. Never charge Confluence for the same water twice.

Grinding and sorting can yield several products. Record parent quantities, useful outputs and residual fines or tailings. Recipes that add water, binder or other inputs record them too. At an open boundary record incoming and outgoing stock. A creative source or deliberate disposal under an enabled rule gets its own visible receipt and must never acquire a fictional natural origin.

## Keep history through every transformation

Follow the proposed [Quartermaster individual history](https://github.com/Kgray44/The-Unwritten-Lands/blob/047e6df0dbc65d457c83db73bbcc47d2c40bf82e/docs/returns/Quartermaster/IndividualHistory-20261222.md) and [Artisan recipe receipt](https://github.com/Kgray44/The-Unwritten-Lands/blob/591759e40d9a7cbe69cdf75ee701fd1ec89929d6/docs/returns/Artisan/RecipeReceipt-20261222.md). These are integration targets on separate revisions. Core admits one shared transaction and save path.

- **Discrete pieces** such as a dressed block, specimen or twig retain stable identities and immutable history references inside stacks. Allow inspection, hand selection, pinning or automatic selection. Freeze the exact chosen members on the host before commit, including a randomized choice. Retries reuse that selection.
- **Bulk stock** such as soil, dust and gravel uses measured lots with source contributions. Record world, region, geological source or placed layer, location, material version, quantity and unit, condition, time, actor or natural process, event and parent references. Keep unknowns unknown. Never allocate an object per grain.
- **Split and blend** by measured contributions. Keep segregated lots selectable while they are separable. After true mixing, show the blend and apportion withdrawals from the recorded mixture. A history view must not magically separate components. Preserve ancestry through compaction and save migration.
- **Build and recover** through the same chain. Select a particular stone from a stack for the hearth. Inspect it in the fireplace, trace it to the quarry and see the unconsumed pieces still in the cart. Dismantling returns only the actual recoverable part or a linked transformed output. Permissions and private notes follow their owners.

### Assistance without inventory chores

For a guided job, reserve matching local supply, balance cut against fill by type and dry mass, and show surplus, shortfall and haul distance before starting. Never quietly substitute fertile soil for structural fill or raid somebody else's supplies. Offer **Keep topsoil**, **Send stone to crusher**, **Use within site** and **Choose manually**. A shovel and an assisted transfer use the same stock records. Hand carrying, carts, assisted local delivery and machinery differ in reach, effort and method.

A stopped conveyor keeps its load. A tipped cart transfers recoverable material to supported ground. A wet spill in a stream hands off measured solids to sediment or a recoverable deposit. If a transfer cannot yet be represented safely, block that action before removing the source. See [failure and undo rules](Terrain.md#undo-is-another-validated-change).
