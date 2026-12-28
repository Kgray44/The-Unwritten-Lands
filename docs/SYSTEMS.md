# How the systems work together

[Project tracker](PROJECTS.md) · [Shared playtests](SHARED-PLAYTESTS.md) · [Compass](Compass/README.md) · [World Rules](World-Rules/README.md) · [Delivery record](STATUS.md)

A player cuts a channel above a mill, takes a canoe downstream and comes home to find the wheel turning. Three things have to agree. The channel changed the land, the water reached the wheel, and the mill had a load to drive. If the player returns tomorrow, their save has to explain all three.

This guide connects design responsibilities. [Guide 43](43-EXPANSION-INTEGRATION.md) gives the detailed interfaces. The [tracker](PROJECTS.md) separates designs from playable evidence. An assignment, a launch prompt or an example below supplies no runtime evidence.

**System maps** · [The physical world](#the-landscape-from-seed-to-return-visit) · [Materials and engineering](#from-a-loose-twig-to-a-working-machine) · [Life in the world](#what-becomes-a-memory)

Arrows show selected design relationships. Read them as “contributes to.” The tables and linked guides identify who can change each fact. See the [tracker](PROJECTS.md) for what works today.

## Where to start

- **Deciding how something should feel?** Start with [Vision](00-VISION.md), [game feel](19-GAME-DESIGN-FEEL.md) and [Effortless Realism](114-EFFORTLESS-REALISM.md). Let the character handle routine steps. Preserve meaningful consequences, the ability to ask for detail and a simple way back. A walk or an evening at home is a complete session.
- **Introducing a setting?** [Compass](Compass/README.md) gives every project one registry and Apply path. Follow the [domain checklist](Compass/Integration.md). Keep personal assistance, display, permissions, consequences and experimental laws independent. [World Rules](World-Rules/README.md) stays the shared policy within Compass.
- **Drawing or binding a control?** [Ink & Earth](82-WAYFINDER-III-INK-AND-EARTH.md) leads visual identity and interaction. [Wayfinder II](53-WAYFINDER-II.md) retains functional, accessibility and review requirements. [World Rules](World-Rules/README.md) separates the detail shown from the work a player delegates. Use one remappable action in its active context.
- **Changing the world?** Follow [Core's contracts](../AGENTS.md), [architecture](07-ARCHITECTURE.md) and the table below. Identify the one owner allowed to change each fact. Use the standalone authority in solo play and the host in co-op. A preview may explain an outcome without committing it.
- **Checking availability?** Use the exact revision, build, mode and route. A [developer preview](102-QUILL.md), editor test, isolated simulation, local development package and published journey answer different questions. [Core](16-BUILD-PIPELINE.md) alone admits and publishes the game. Keep [independent work](44-PRODUCTIVE-EXECUTION.md) moving.

## The landscape from seed to return visit

Follow a gust from a wooded ridge to a lake. A glider above the canopy and a sail near the bank sample the same weather at different heights. The shore can shelter one while the other catches the gust.

```mermaid
flowchart TD
    A["Solstice · Time and seasons"]
    B["Weatherglass · Weather"]
    C["Terra · Terrain"]
    D["Living Air"]
    E["Confluence · Water"]
    F["Kestrel · Flight"]
    G["Driftwood · Sailing"]
    H["Verdant · Ecosystems"]
    I["Living Wilds"]
    J["Artisan · Resources"]
    A --> B
    B --> D
    B --> E
    C --> E
    C --> H
    D --> F
    D --> G
    D --> H
    E --> G
    E --> H
    H --> I
    H --> J
```

Shared playtest · [Follow the same storm from ridge to lake](SHARED-PLAYTESTS.md#follow-the-same-storm-from-ridge-to-lake)

| Question | Who decides | What other systems may do |
| --- | --- | --- |
| Where is the valley? | [Core](03-WORLD.md) pins the seed, generator version and world identity. [Landscape](36-LIVING-LANDSCAPE.md) and [Terra](47-VERDANT-TERRA.md) shape the land. [Atlas](Atlas/README.md) keeps regions continuous. | [Odyssey](83-ODYSSEY.md) composes a walk through those features. [Meridian](Meridian/README.md) charts what someone observed. Neither map visibility nor the chosen route can regenerate a valley. |
| What has changed? | [Earthworks](Earthworks/README.md) proposes cuts, fills and recovered material. Core commits the accepted edit, connected water, supports and supply changes together. [Hollow](Hollow/README.md) describes underground space and access. | [Causeway](Causeway/Integration.md) uses those edits for a road or bridge. [Homestead](40-HOMESTEAD.md) owns placed structures. A road plan, cave preview or unloaded region cannot spend the soil again. |
| Where does water go? | [Confluence](33-CONFLUENCE.md) reconciles inland stores, connections, flows and the coastal boundary. [Stillwater](88-STILLWATER.md) describes basins and shores. [Ocean](06-WATER.md) supplies the marine surface. | The [First Valley](85-ODYSSEY-01-FIRST-VALLEY.md) and [First Waters](92-STILLWATER-01.md) share the receiving lake. Boats, fish, swimmers, irrigation, wheels and rescue query the same water at the relevant location and time. A waterfall effect adds no discharge. |
| Which way is the wind blowing? | [Solstice](Solstice/README.md) supplies calendar and sun inputs. [Weatherglass](Weatherglass/README.md) evolves weather through the [shared environment](15-ENVIRONMENTAL-SIMULATION.md). [Living Air](Weatherglass/Living-Air/README.md) resolves the local 3D vector at the physical point from terrain, heating, canopy and structures. A thermal belongs to the world even when no pilot is nearby. | [Zephyr](57-VERDANT-II-ZEPHYR.md), cloth, petals, sails, wings and sound sample the field. A mast and a sheltered walker may disagree for physical reasons. [Sensors](Ingenuity/Instrumentation/README.md) add lag and uncertainty. A forecast cannot feed back as observed weather. |
| What grows back? | [Verdant](58-VERDANT-II-INTEGRATION.md) supplies habitat and physical placements. [Succession](Succession/README.md) advances ecological changes. [Harvest](Harvest/README.md) handles managed plots. [Hanami](Hanami/README.md) describes a regional expression of those rules. | A cut tree remains cut after streaming. [Artisan](126-ARTISAN-HARVEST.md) takes a source once. A petal effect can fade freely. A flower committed to a keepsake needs a persistent source and custody. |
| Which animal came back? | [Living Wilds](39-LIVING-WILDS.md) owns wildlife identity and behavior. [Silverfin](Silverfin/README.md) adds aquatic behavior and fishing. [Menagerie](Menagerie/README.md) adds relationships, care and work to the same animal. | A distant population, a photograph, a pet record and a visible actor must agree about an individual. Dismissing a companion cannot create a second wild animal. |

[Lantern Hollow](135-LANTERN-HOLLOW.md) sets the visual minimum across destinations. [Living Canopy](78-LIVING-CANOPY.md) defines enclosure and [Radiance III](77-RADIANCE-III.md) defines lighting checks. Compare the same approach, canopy interior, clearing edge and return in motion. Keep [Living Lens](27-LIVING-LENS.md) free to reduce drawing work while preserving collision, shade inputs, audible events and safe arrivals behind the viewer. Check [performance](26-PERFORMANCE-QUALIFICATION.md) on that same route.

## From a loose twig to a working machine

A mill needs both a plan and real parts. Daedalus supplies the drawing. Quartermaster tracks which timber the builder can use. After Artisan shapes it, the same stock cannot also be spent on the bridge.

```mermaid
flowchart TD
    A["Keystone · Material definitions"]
    B["Quartermaster · Inventory"]
    C["Daedalus · Blueprints"]
    D["Artisan · Manufacturing"]
    E["Ingenuity · Machines"]
    F["Homestead · Construction"]
    G["Causeway · Infrastructure"]
    H["Equilibrium · Physical accounting"]
    A --> B
    B --> D
    C --> E
    C --> F
    D --> E
    D --> F
    E --> G
    F --> G
    E --> H
    G --> H
```

Shared playtest · [Build the workshop road](SHARED-PLAYTESTS.md#build-the-workshop-road)

| Responsibility | Boundary |
| --- | --- |
| Definition and measurement | [Keystone](Keystone/Registry.md) defines the object, material and allowed variation. [Babel](Babel/README.md) formats quantities and language. The same wet twig can be displayed in inches or millimetres. Preserve the underlying mass, moisture basis and fit. |
| Identity and custody | [Quartermaster](117-QUARTERMASTERS-LEDGER.md) keeps the specimen, stack membership, claims, reservations, transport and custody. One item can appear in a journal and a workbench view. Only one custodian can spend it. |
| Transformation | [Artisan](133-ARTISAN-INTEGRATION.md) decides whether a process is feasible and identifies inputs, outputs, residue and provenance. [Tailor](Tailor/README.md) supplies textile behavior and patterns. [Wardrobe](38-IDENTITY-WARDROBE.md) equips the resulting garment. A material sample or saved pattern supplies no free fabric. |
| Plan and construction | [Daedalus](Daedalus/README.md) is the blueprint project formerly called Workshop. It captures intent and revisions. [Architect](Architect/README.md) proposes the shape, cuts and joints. [Homestead](40-HOMESTEAD.md) anchors the work. [Ingenuity](45-PHYSICAL-ENGINEERING.md) owns real connections, machines and the [common line](63-TETHER-ROPE.md). [Causeway](Causeway/README.md) combines them into services. A copied plan starts with no stored energy, private cargo or live connections. |
| Work and heat | Each solver owns its state. [Ember](Ember/README.md) describes heat and combustion. [Equilibrium](Equilibrium/README.md) reconciles signed transfers across boundaries. Debit the accepted flow once, then derive output, losses and storage change from that amount. Keep external supplies explicit. |

**One practical check.** Give a reservoir 40 L for an interval. Let two consumers request 30 L each. With proportional allocation each gets 20 L. With priority allocation the split may differ. Across both, the total withdrawal is at most 40 L. A downstream wheel can use the passing water, but its energy comes from the available head. Count the tailwater once. Reopen the save between allocation and delivery and require the same final balance.

### When a drawing becomes a home

[Atelier](Atelier/README.md) isolates a trial from the home. Bring back a Daedalus drawing, check the actual site and show the stock required. [One transaction](Architect/Integration.md) couples the installed member, stock, terrain and affected services. Test that boundary at [Willowbend](Architect/Willowbend.md#one-beam) by losing the acknowledgement, then rejoining. The second bay should still be broken.

## One explorer and one set of hands

[Traverse](Traverse/README.md) handles land movement and deliberate general emotes or poses. [Touchstone](Touchstone/README.md) handles contextual use, proximity, invitations and ambient behavior. [Embodiment](20-EMBODIMENT.md) fits the accepted action to the body. [Free Gaze](32-FREE-GAZE.md) controls the local view. [Field Camera](31-FIELD-CAMERA.md) owns optics and shutter. A raised camera may displace a wave. It cannot release an occupied mount, fire a winch or grant permission to show a photo.

| Transition | Keep continuous | If the next action fails |
| --- | --- | --- |
| Walk → [Tether](65-TETHER-INTEGRATION.md) → [Kestrel](98-KESTREL-INTEGRATION.md) | One pawn, velocity, load, clearance, local wind and accepted release. Ingenuity solves the line once. An intentional tow retains an explicit connection. | Reject an unsafe opening before it steals the existing movement state. After a committed release use the actual airborne state. Never resurrect a detached line. |
| Bank → [Driftwood](42-DRIFTWOOD.md) → [Under Sail](111-UNDER-SAIL-INTEGRATION.md) | Moving support, passenger role, cargo mass, apparent wind, crew controls and local view. | Refuse a stale seat. If already overboard, enter [Undertow](Undertow/README.md) with actual water and motion. [Lifeline](Lifeline/README.md) handles recovery without copying cargo. |
| Journey → [Expedition](Expedition/README.md) → [Hearth](Hearth/README.md) | The same kit, shelter, companions, return point and optional [Vitality](Vitality/README.md) rules. | Preserve a usable exit and explain missing support. The First Expedition is the earlier [development program](35-FIRST-EXPEDITION.md). Camping remains optional. |

## What becomes a memory

A walk can leave a journal entry. A flower pressed at home can become a keepsake. Both can mark the same day in the chronicle while the original photograph stays private. Continuum also preserves changes that never appear in a journal.

```mermaid
flowchart TD
    A["Traverse · Movement"]
    B["Touchstone · Interaction"]
    C["Embodiment · Physical presence"]
    D["Expedition · Adventures"]
    E["Hearth · Home life"]
    F["Explorer's Journal"]
    G["Keepsake · Memories"]
    H["Headway · Progression"]
    I["Continuum · World history"]
    A --> C
    B --> C
    C --> D
    C --> E
    D --> F
    E --> G
    F --> H
    G --> H
    H --> I
```

Shared playtest · [Sit down with a book](SHARED-PLAYTESTS.md#sit-down-with-a-book)

[Prologue](Prologue/README.md) introduces a place. [Explorer’s Journey](37-EXPLORERS-JOURNEY.md) records observations. [Headway](Headway/Field-Journal.md) organizes natural progression in the same Field Journal. Meridian adds charts and [Keepsake](Keepsake/README.md) connects meaningful possessions. Wayfinder displays the journal. A photograph, chart pin and album entry may point to one event. A retry adds no second discovery, reward or specimen.

[Continuum](Continuum/README.md) specifies persistence and recovery under Core. [Fellowship](Fellowship/README.md) governs shared commands. Save durable results, world identity, rules version and accepted operation IDs. Keep private originals, settings and personal permissions outside shared state. On reconnect, restore the seat only if still valid. Recheck contact separately. Showing one page grants no access to the next page, the underlying photograph or a future session.

### Echoes and restoration

[Project Echoes](Echoes/README.md) derives settlements, ruins, artifacts and recovered songs from [regional history](Echoes/History.md). Keep original site identities, present physical changes and personal discoveries separate. [Homestead](40-HOMESTEAD.md) uses the same modular parts and support rules for an old roof and a new one. [People and opportunities](Echoes/People.md) limits future witnesses to what they could learn. A ferry can solve a transport need while the old bridge stays broken. Leave every opportunity optional.

At [The Forgotten Mill](Echoes/Forgotten-Mill.md), compare an untouched visit with an actual repair after a season and a cold restart. The [integration guide](Echoes/Integration.md) assigns ownership and interruption tests. The [asset shortlist](Echoes/Assets.md) creates no purchase requirement.

### Soundtrack and music

**Design boundary.** [Soundtrack](Soundtrack/README.md) owns original themes, introduction, adaptive score and musical transitions. [Cadence](Cadence/README.md) owns performed notes, ensemble timing and Studio. [Audio Engineering](Ingenuity/Audio/README.md) owns microphones, circuits, speakers and routing. [Resonance](Resonance/README.md) propagates the actual sound through the surroundings. One note at the source may reach the listener directly and through a powered speaker. Give those paths distinct delays and gains. Avoid a second dry copy from the mix.

Let the score make room for a nearby duet and return at a musical boundary when it ends. Preserve instrument response even when background music is muted. A recording needs its own permission. Provide [Open Doors](Open-Doors/README.md) alternatives for important audible cues. See the [Echoes interface](#echoes-and-restoration) for recovered songs.

[Symphony](Soundtrack/Production.md) preserves the [five-volume catalogue](Soundtrack/Catalogue.md), scoring sessions and individual editions. [Conductor](Soundtrack/Conductor.md) selects compatible sections on a shared audio timeline for each listener. Never delay a played note or a game action for a transition. Verify [first arrival and the return to quiet](Soundtrack/Listening-Tests.md) separately from approval of a recording.

## From a floating pebble to a workshop lamp

[Project Aether](Aether/README.md) introduces an optional field. A player recovers one crystal, fits it into one staff, guides a light to the mill and gives the lantern a supply. [The integration guide](Aether/Integration.md) follows the accepted action through inventory, energy, illumination and return. A second observer sees the same result without a second debit.

In [Natural](Aether/World-Rules.md) the ordinary mill works without magical equipment. In Awakening a gust changes the common air, a cooler exports heat and an enchanted hoist must support the real load. Check [First Light](Aether/First-Light.md) separately from the ordinary beam repair.

## How to change a shared rule

Update the owning guide, the consumer that would otherwise disagree and the [tracker](PROJECTS.md) together. Use [the shared tests](SHARED-PLAYTESTS.md) to name one normal result and one interruption. Record local versus shared scope, the last accepted state, and what survives reload. Keep historical build notes tied to their original version. Follow [Evermore](Evermore/README.md) for longer comparisons and [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md) for playable evidence.
