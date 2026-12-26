# Project Earthworks · A world you can reshape

**Design · 22 December 2026 · EW01–EW12**  
[Project overview](../PROJECTS.md) · [First integrated outing](Field-Tests.md#the-garden-by-the-stream) · [First engineering test](Field-Tests.md#breaking-ground)

Dig a pond with a shovel. Set the good topsoil aside for a garden. Use the clay beneath it to line the basin, crush the exposed rock for a path and open a narrow cut to the stream. The first trickle of water is the payoff for choosing the right level. Come back next spring and see where the bank held.

**The ground you remove becomes usable material.** Every accepted cut has a destination, even when your pack is full. Every ordinary fill has a source. A shovel, a rake and a machine work on the same land. You can inspect where the stone in your fireplace came from years after the quarry has grown over.

This is the target for The Unwritten Lands. The first proof is a small dry cut. There is no claim of a playable terrain editor, chosen plugin, new build or multiplayer support in this proposal.

## Read by question

| Question | Guide |
| --- | --- |
| How do I make a path in seconds or survey a road precisely? | [Tools, landscaping and surveying](Tools.md) |
| Where does my dirt go and how do I get it back? | [Materials, supplies and history](Materials.md) |
| How can the same mountain have a trail above a tunnel? | [Terrain, saves and shared edits](Terrain.md) |
| What happens to water, roots, buildings and machinery? | [Living ground and engineering](Living-Ground.md) |
| How much realism does my world need? | [World Rules and permissions](World-Rules.md) |
| What do we build first and what proves it works? | [Twelve phases and field tests](Field-Tests.md) |

## The promise across the whole world

For [Architect foundations](../Architect/Foundations.md), compare terracing, stilts and a basement before cutting. Reuse recovered stone only once. If a proposed cut would undermine a neighbor or open a water path, show the affected area and a revised plan before any commitment.

Aim for continuous editability throughout playable natural geography, from the loose litter under a fern to a rock shelf offshore. Regions gain the same capabilities as they stream in. A designated plot, special demo island or occasional mineable boulder cannot satisfy that goal. Allow work from above, below and the side. The surface trail, arch, cavern and shaft beneath it can all share one horizontal position.

- **At home** terrace a hillside, cut a root cellar, excavate foundation holes, transplant soil, restore the verge and open a window through a cliff.
- **On a journey** cut steps into rock, ease a bank for a canoe, clear a windfall, make a short mountain pass or simply follow a path worn by others.
- **Along the water** alter banks, dig ponds and canals, raise islands, dredge harbors, build spillways and divert a measured share of a stream.
- **At settlement scale** quarry a ridge, grade roads, route a railway through a mountain, drain a mine, build an underground workshop or reshape a valley in stages.

A protected authored feature, player permission, real world boundary or unsupported operation must explain its limit before a swing. Respect the world owner's rules and occupied homes. Large work can be staged. The goal is geographic freedom within those rules. Player changes survive leaving the area, network reconnection, a cold restart and compatible updates. Ordinary exploration stays available without taking up a tool.

## The feel of the work

A first-time gardener can point, hold and drag without learning soil mechanics. A surveyor can inspect the same job in metres, percentages and tonnes. Aim for a single uninterrupted gesture to make a useful stretch of path. Give the player visible control over how much changes, a quick way to stop and a safe correction. Keep the accounting behind the action until someone asks for it.

Choose the method that suits the evening. Move earth by hand for the feel of the tool, let nearby piles supply a guided terrace, or build a machine because making it work is half the fun. Creative supply is explicitly available. No mandatory hauling grind, engineering exam, survival penalty or restoration quest.

### A cherry garden

Begin under an existing flowering cherry. Keep a root island around the trunk, bend a gravel walk toward a pond and raise a little island using the spoil. Link it with an arched bridge. Terrace the bank for flowers, frame a small waterfall with local boulders and light a path to a gazebo. The inlet carries petals under the bridge. Grass grows between stones, damp rocks gain moss and the shadows still fall naturally across the new bank. The garden works with any suitable grove. [Hanami](../Hanami/README.md) is a proposed companion, never a required dependency.

### A mountain home

Keep a footpath on the summit while expanding a cave below. Cut a view through the cliff, support a balcony, fit glazing, hollow out a workshop and connect a lower mine to the harbor by narrow-gauge rail. A second player should be able to walk overhead while the first walks underneath. Neither should snap to the other's floor on reload.

### A photograph worth keeping

Return to the original overlook after building the reservoir, quarry, roads and settlement. Match a personal photograph of the untouched valley. Landmarks still identify the place, while the changes and the sources of their materials tell the story of that particular world. Keep photographs private unless deliberately shared.

## Development priority

Test terrain compatibility early, before depending on a surface-only assumption for new regions. Preserve current playable worlds throughout. [Breaking Ground](Field-Tests.md#breaking-ground) tests an overhang, contact, a real supply and recovery. [The Garden by the Stream](Field-Tests.md#the-garden-by-the-stream) brings the disciplines together. A complete machinery catalogue or mature erosion model can follow that outing.

[World generation](../03-WORLD.md), [architecture](../07-ARCHITECTURE.md), [integration](../43-EXPANSION-INTEGRATION.md) and [productive execution](../44-PRODUCTIVE-EXECUTION.md) continue to apply. Names for future systems describe responsibilities. This design grants no branch, asset, integration or publishing authority.

## Air after a terrain edit

Invalidate the changed broad slope, local openings and affected downstream cells, including adjacent regions. Compare a cut through a saddle with a shallow decorative scrape. Undo and reload must restore the same exposure without a duplicate plume.

[Living Air · runtime and rules](../Weatherglass/Living-Air/Runtime.md)
