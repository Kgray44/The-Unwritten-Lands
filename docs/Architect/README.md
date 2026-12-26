# Project Architect · From a window seat to a working village

**Design registered 26 December 2026 · 0% · AR01–AR20 · Playtests NOT RUN**

[Tracker](../PROJECTS.md#building-and-travel) · [Homestead](../40-HOMESTEAD.md) · [First shared home](../Waypoints/01-The-First-Homestead.md) · [Atelier](../Atelier/README.md)

Stand inside an old mill with the river at your back. Cut a window through the garden wall. Sit on the sill. The cherry tree is just out of view. Widen the opening by a handspan, move the brace, and sit down again. The view is the reason to learn the tools.

Architect gives players a quick way to make a home and enough control to design a cathedral, a harbor or a workshop down to its joints. **Anything the game builds for you should remain yours to edit.** Keep walking, camping and using ready equipment available. No compulsory crafting, settlement, story or technology tree.

## Start here

- **Try the tools.** [The builder’s fieldbook](Fieldbook.md) follows one cottage through three ways of working, three cameras and five construction methods. [Rules](Rules.md) separates personal assistance from shared consequences.
- **Build the first increment.** [One beam at the mill](Willowbend.md#one-beam) is the same return trip as Waypoint 01. [Integration](Integration.md) defines who can change the world and what survives a failure.
- **Plan the full build.** [Twenty phases](Roadmap.md) map each capability to evidence. [Implementation and scale](Runtime.md) covers the Unreal approach. [Qualification](Qualification.md) separates engineering checks, ordinary play and owner acceptance.
- **Experiment freely.** [Project Atelier](../Atelier/README.md) is the companion creative world. Bring a design home, check its fit and build it under the destination rules.

## The fifteen divisions

Each division describes a part of one project. Use the phase list for progress. A division can contribute to several phases without becoming a second tracker estimate or a new active assignment.

| Division | Question a player can answer |
| --- | --- |
| [Architect tools](Fieldbook.md) | How can I put a cottage together and then change one piece? |
| [Formwork](Formwork.md) | Can I carve a recess through a thick wall and keep the stone? |
| [Drafting](Drafting.md) | How do I resize a room, draw a spiral stair or repeat a custom arch? |
| [Framework](Framework.md) | Which parts did the automatic frame put above my door? |
| [Joinery](Joinery.md) | Can I cut the connection myself and reuse its design? |
| [Masonry](Masonry.md) | How do I build a round tower, arch or vaulted hall? |
| [Roofworks](Roofworks.md) | Where do the roofs meet and where does the rain go? |
| [Foundations](Foundations.md) | Can my workshop sit half inside a hill or float at a dock? |
| [Structural Mechanics](Structures.md) | Can I remove this column, and what happens in a storm? |
| [Finishes](Finishes.md) | Can I repaint one room without changing the other side? |
| [Interiors](Interiors.md) | Can I build shelving to fit the alcove and keep the books on it? |
| [Building Services](Services.md) | How do light, water, power, air, heat and sound cross this room? |
| [Restoration](Restoration.md) | What can I repair while preserving evidence of the original mill? |
| [Civic](Civic.md) | Can I plan a village around a stream and keep its roads usable? |
| [Architectural Drawings](Drawings.md) | Can I print a section, change a span and share the design? |

## Where the work lives

[Homestead](../40-HOMESTEAD.md) already has solo placement and interaction evidence. Its [runtime](../../Source/UnwrittenLands/Homestead/Homestead.cpp) contains cover queries, attachment ports and stored structure records. Keep that path working. Architect supplies editing tools and proposed changes. Homestead owns placed pieces, anchors and support relationships. Core admits world changes. The graph shows a design handoff, with all durable effects included in the same world transaction.

```mermaid
flowchart TD
    A["Earthworks · Terrain"] --> D["Architect · Construction"]
    B["Artisan · Manufactured materials"] --> D
    C["Daedalus · Blueprints"] --> D
    D --> E["Homestead · Structures"]
    E --> F["Hearth · Living spaces"]
    E --> G["Ingenuity · Machinery"]
    E --> H["Causeway · Infrastructure"]
    E --> I["Echoes · Restoration"]
    F --> J["Continuum · Persistence"]
    G --> J
    H --> J
    I --> J
    E --> J
```

## Creative direction

Learn from volumetric carving in Enshrouded, readable support in Valheim, room editing in The Sims 4, fine manipulation in Planet Zoo, repeated alignments in Satisfactory, open invention in Minecraft, mechanical building in Medieval Engineers, renovation in House Flipper, hand shaping in Vintage Story and working assemblies in Stormworks. Use original forms, controls, art and sounds grounded in this world. Keep the manuscript interface, tactile materials and credible scale at walking height.

The design aims for a cottage in roughly twenty minutes for someone who wants one and a whole evening of truss design for someone who enjoys it. Measure both. A quick builder and a meticulous builder must be able to work on the same house.
