# Formwork · Carve a wall at the scale of your hand

[Architect](README.md) · [Delivery phases](Roadmap.md) · [Field tests](Qualification.md) · **Design · NOT RUN**

Draw a thick limestone wall, cut a door through it and scoop a shallow shelf into the reveal. Round a garden corner. Extend the wall into a tower, hollow it, carve arrow slits, cut a stair and chip away the parapet to suggest an old ruin. Zoom back out. The tower must still read as one piece of masonry.

## Editing a solid

Choose add, subtract, intersect, hollow, bevel, round or sweep. Select a box, cylinder, wedge, arch, brush or closed profile, then a working plane. Show near and far surfaces. Depth stops include a measured distance, the next face and through the selected assembly. Require explicit expansion of scope before cutting another wall behind it. Use section and reverse views to check the result.

| Suggested increment | Typical use |
| --- | --- |
| 1 m | Block out a keep or a village |
| 50 cm | Foundations and heavy walls |
| 25 cm | Ordinary bays and openings |
| 10 cm | Steps and recesses |
| 5 cm | Carved moldings and trim |
| 1 cm or finer locally | A joint or a profiled edge |

These are editing targets. Measure usable tolerances on each representation. Show the attainable result before rounding. Keep original transforms and local working planes when precision changes. A shared face has one resolved boundary even when the tools on opposite sides used different increments.

## What gets cut

- Work on named structure and material layers. Distinguish a plaster recess from a missing stone core. Show a cross section through insulation, wiring, framing and any connection before removing material.
- Resolve additions against **net** new occupied space. For a cut, partition the removed solid by actual material. Account for recovered stock, process loss, rubble and approved destinations. A second cut over air yields nothing. A filled opening preserves the history of the repair.
- Give new faces plausible returns, continuous mortar courses and cut-edge finishes. Preserve the normals, material scale and weathering of surviving faces. Offer a deliberate seam between different construction campaigns.
- Revalidate supports, service paths, acoustic and shelter openings, collision and passage. Reject paper-thin remnants, ambiguous interiors and unbounded edits with a highlighted smaller operation. Keep a terrain cut in [Earthworks](../Earthworks/README.md).

## Test the boundary

Cut a 1 m wide, 2 m high rectangular through-opening in a uniform solid 0.3 m thick, clear of other voids. Expect 0.6 m³ removed before any process losses. Repeat over the same void for zero additional material. Straddle a region boundary and cut a small shelf on the far side. Verify both faces, the physical doorway, matching ledgers, cold restore and permission-aware undo. Test a filled pack, occupied far side, unsupported header and interrupted write. See [runtime options](Runtime.md) for geometry tradeoffs.
