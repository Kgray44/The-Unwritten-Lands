# Pine squirrel coat and tail motion

Source trial on 9b2faad2. Editor Development only, `-WildBrushTail`, fixed at
process start because the live group reuses indices. No asset replacement or
change to paw contacts, alarms, habitat, camera, simulation or saved state.
The current body, head and limb shapes remain. Do not present this as the
finished animal or full fur.

## Why this form

* [American red squirrel](https://animaldiversity.org/accounts/Tamiasciurus_hudsonicus/)
  has a relatively flat tail, often dark-banded, with reported lengths of
  9.2 to 15.8 cm. Use twelve 1.30 cm links as an upper-range study.
  The skin and guard hairs extend past the last joint. Recheck nose to rump,
  ear tufts, limb and head proportions on the complete rig. The existing
  roughly 30 cm nose-to-rump silhouette is large for this reference.
* [Righting study](https://pubmed.ncbi.nlm.nih.gov/33930150/) motivates an
  independent counterbalancing tail. It studies falls. The pitch, curl,
  lateral sweep and phase lag here are authored motion hypotheses for
  climbing and bounds. [Branch landings](https://pubmed.ncbi.nlm.nih.gov/40013580/)
  also involve active foot forces, so keep contact solving separate.
* In [Epic's developer interview](https://www.unrealengine.com/developer-interviews/squirrel-with-a-gun-evolved-from-quirky-test-video-to-unreal-engine-powered-light-hearted-action-game?lang=en-US)
  Danny DeEntremont describes studying bounds, bending the body into turns
  and growing radial, slightly uneven tail strands. His [production account](https://80.lv/articles/the-development-process-behind-squirrel-with-a-gun)
  discusses Blender rigging and Houdini fur work. This prototype applies
  the radial direction to 60 original guard locks over a swept skin.
* [Epic's groom cost guide](https://dev.epicgames.com/documentation/unreal-engine/groom-scalability-and-performance-with-unreal-engine?lang=en-US)
  describes interpolation, voxelization, shadows, decimation and geometry
  choices. Budget a mesh silhouette at walking distances. Evaluate combed
  cards or strands only in a separately profiled close camera tier, including
  shadow work and transition cost. No additional components or draw
  submissions are required by this trial.

## Evidence and next check

`python -B Tests/Wildlife/Brush.py` reads the header dimensions and evaluates
an independent scalar model. 288 poses passed positive winding, finite
nonzero triangles and constant length within 8e-15 cm. Minimum ideal tangent
margin was 6.10 cm. No test against an actual curved trunk, other trees,
terrain, or the player has run. Prior sum of tail chords varied from
31.90 to 36.09 cm. Twelve 6-sided ovals and 24 vanes cost 648 vertices and
960 triangles including degenerates. The trial uses 338 and 372. This is
a count comparison only. At 1280 wide, 90 degree horizontal field of view,
a 6.56 cm section would span about 5.7 pixels broadside at 7.343 m. This
estimate uses pawn range and a hypothetical lens, not image segmentation.

Core can run `Genesis.Wilds.BrushTail` under editor automation to check
the actual C++ section, winding, contact tangent and repeated topology.
Both that and an in-motion comparison are outstanding. Compare the
Fringe146C Wildwood return at the same settings with and without the
flag in separate sessions. Watch the first white birch, stop and look
down-left through descent, ground bound and regrip. Retain a straight run
for comparison. Inspect under-tail intersections, flicker, the pale rim
against birch, the close-up silhouette and WILDS_PULSE shape/update costs.
Keep the current version if visibility regresses. Skin dimensions alone
cannot establish whether the player can follow the escape.

The [rigged Fab Eurasian red squirrel](https://www.fab.com/listings/f4de0e97-a31f-4718-a3d3-85a3c42c631d)
advertises 19,024 triangles, 11 animations and no hair cards. Species,
grip coverage, price and public-source redistribution are unresolved for
this use. Exclude it from intake. The static [Grab3D candidate](https://grab3d.com/models/animals/squirrel/)
also requires separated forepaws and a full rig. No external model was acquired.
