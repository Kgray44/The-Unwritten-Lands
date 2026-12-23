# Project Hollow · Caves and underground exploration

**Design · 22 December 2026 · HO01–HO06** · [Living world](../Living-World/README.md) · [Tracker](../PROJECTS.md) · [Shared contracts](../43-EXPANSION-INTEGRATION.md)

A stone dropped into a forest sinkhole strikes a ledge seconds later. The player anchors a line to a sound tree, lowers a lantern and descends into a chamber. Following an underground river through the mountain brings them out behind a waterfall. Surface geography, usable gear and sound should make that route understandable.

## Give caves a reason to be here

| Environment | Formation cue and recognizable play |
| --- | --- |
| Limestone | Soluble belts, fissures, dripstone, stalactites and stalagmites framing huge chambers |
| Lava tube | A former flow path, sloping gallery, crust collapse and winding side branches |
| Sea cave | Exposed cliff, wave-cut recess, changing access and audible tide |
| Ice cave | Translucent blue light, frozen falls, melt channels and season-dependent openings |
| Crystal chamber | Mineral-bearing seam, directional reflections and distinct recoverable formations |
| Underground river | A real inlet, downhill reaches, portage, navigable chamber and outlet |
| Sinkhole | Surface depression, vertical entrance, fallen debris and visible anchor options |
| Abandoned mine | Worked seams, historical supports, disconnected machinery and repairable lifts |
| Flooded passage | Air pockets, submerged sill, sediment plume and a visible retreat route |
| Root chamber | Shallow soil, exposed roots, animal access and shafts of forest light |

Compose these by geology, erosion, fracture direction, water and human history. Keep some shallow, some branching and some capable of crossing entire mountain ranges. Blind passages are legitimate discoveries. Distinguish them from supposedly traversable connections that lack clearance. Historical mines remain optional under world history rules.

## Design the volume before decorating it

[Atlas](../Atlas/README.md) reserves a sparse graph of chambers, connections, entrances, drainage and crossings. Each connection carries endpoint IDs, vertical profile, minimum clearance, possible water levels, travel modes and reverse access. A coarse plan can span many regions. Refine only needed volumes with deterministic borders, signed coordinates and explicit ties to the surface. Check roof thickness under lakes and structures. An overhang, road, tunnel and second tunnel can occupy one horizontal coordinate.

Keep ordinary terrain where appropriate and use compatible volumetric or carved sections where multiple heights matter. [Earthworks](https://github.com/Kgray44/The-Unwritten-Lands/pull/109) owns player excavation, recovered material and edit revisions. Rebuild collision, visibility, sound portals, navigation, water boundaries and support decisions from the same edit before accepting passage. Reject an unstable transition safely. Save local edits and extracted veins as deltas, including boundary crossings. Regenerating a neighbour cannot refill a mine.

## Find a way in and back out

Show a reachable anchor and a believable rope path. [Tether](../62-TETHER.md) handles the hook, Ingenuity the line, Traverse the body. Check capacity, drum length, rubbing edges, belay, landing space and a way back up. A thrown stone emits an impact only on actual contact. Let captions convey direction and delay. Light falls off at bends, dust catches a shaft of sunlight, roots suggest shallow soil and the waterfall grows audible through its opening. The map can separate levels and surveyed connections without revealing hidden chambers.

Use [Confluence](../33-CONFLUENCE.md) for inflow, elevation, storage, tides and outlet pressure. Pumping drains a finite volume to a named receiver. Cutting into a lake can admit water under the active world rules. Preserve the last safe air route, notify players of changing exits and offer [Undertow](../Undertow/README.md) assistance. With safety enabled, a tide or thaw must not silently strand a returning player. Recheck both support and air on resume.

## Build below ground

Let a player restore a mine elevator, construct rope lifts, route rails and conveyors, install lamps and ventilation, excavate stores and build an underground workshop. Drive hydraulic equipment from admitted pressure and flow. A cable or pipe passing through a streaming boundary must retain both attachments. Fans and ducts can clear modeled dust or heat where supported. Keep hazardous air optional and expose what the instruments can actually measure. A modest lantern and manual haul route keep early exploration accessible.

Stream along connected galleries, including vertical drops and acoustically relevant rooms. Occluded chambers can simplify rendering while water, lifts and occupants retain coherent state. Track surface and underground players separately. Never cull the floor beneath a descending rider.

## Delivery and evidence

| Phase | Deliverable | Demonstration required |
| --- | --- | --- |
| HO01 | Volume contract | Generate stacked passages under a road and compare borders, roofs and collision after reversed loading. |
| HO02 | The descent | Lower a player through the sinkhole, stop halfway, recover and climb out with the same line. |
| HO03 | Through the mountain | Enter the forest, follow water and emerge behind the falls. Repeat in reverse and at high water. |
| HO04 | Editable mine | Excavate across a seam, account for recovered ore, install a lift and save mid-journey. |
| HO05 | Flood and drain | Breach a test basin, pump to a receiver, lose power and verify total water and available escape. |
| HO06 | Regional endurance | Separate two players vertically, unload the midpoint and revisit after thaw. Inspect all ten environment families. |
