# Original pine squirrel rig

Source artwork, in-memory only. No external art, DCC, native asset writes or
gameplay activation. The earlier `-WildBrushTail` trial changes the current
procedural tail. This is a separate whole-body rig with a neutral bind.
Use `python -B Tests/Wildlife/PineReview.py` on 472c28a1 plus this change.
It uses the in-tree transform readers from BeaverMotion and StagImport.
Neither model file is needed.

PineBody.py defines the 43-joint skeleton and editable cross sections.
The rump, flank stripe, throat, brow and muzzle share one continuous surface.
Ears, eye rims, chin, whiskers, heels and claw groups have separate surfaces.
A vertex-colour coat keeps this first body independent of an asset library.
[Species proportions](https://animaldiversity.org/accounts/Tamiasciurus_hudsonicus/)
inform its 34.36 cm straight length, 15.6 cm articulated tail and dark lateral
band. [Track guide](https://www.hctfeducation.ca/file/tracks-and-scats-cards.pdf#page=12)
informs four front digits and five rear digits. A [comparative reversal study](https://www.eaglehill.us/NENAonline/articles/NENA-32-2/14-Etnier.shtml)
motivates separate hind pivots. Its species sample does not establish the
angles for this squirrel. The two endpoint angles follow the private grip
trial 2c080d52.

PineStage.package(PineBody.build()) returns in-memory glTF 2.0 binary bytes
with one skinned mesh, one material, a 12-link brush and two closed,
one-second stationary poses. 2,150 vertices, 4,128 triangles, 183,288
bytes in the reference run. No GLB is saved. Preserve vertex colours on
import. The mesh is a low-detail anatomy study. No texture maps, combed
coat, final eyes, ground run, flight, moving climb or hollow traversal
are implied. Overlapping components still require close inspection.

PineReview checks the packed joint transforms at all 25 keys of each hold,
including fore and hind soles, intended claw axes and tail lengths. Ten
samples of deformed digit, heel, pad and brush vertices stay clear of a
flat plane. The pad joint is the support target, with claw tips within
0.55 mm of it in height. These are local checks. No curved wood, real
trunk contact, lighting, animal clearance or camera coverage is proven.
Do not blend the two holds across planted feet.

Core may later admit a separate private staging GLB. On its already imported
UE mesh and sequences run PineReview.review(mesh, actions), keyed by
BarkWatch and HeadDownHold. Uses [ListBones](https://dev.epicgames.com/documentation/unreal-engine/API/Editor/SkeletalMeshEditor/USkeletalMeshEditorSubsystem/ListBones)
and [AnimPoseExtensions](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/AnimPoseExtensions?application_version=5.6)
to check bind within 0.03 cm and sampled landmarks within 0.10 cm.
Native check pending. Observe the brown trunk and white birch from
Fringe146C at walking and telephoto distances on a separate future trial.
Require actual curved pads and sequential release before a live descent.

## Separate preparation for descent

The optional extended study in PineTransfer.py lifts one heel at a time.
It turns that pad outward after release and plants it again before lifting
the other one. The reverse action swaps the order. It does not turn the
body or command the living resident. Both front supports and the opposite
hind pad remain fixed throughout. This is an isolated preparation test
against the tangent plane. No bark, twig, fur, limb intersection, pressure
or velocity under load is certified.

Run `python -B Tests/Wildlife/PineTransfer.py`. The original two-clip
PineStage.package output remains available. PineTransfer.extended(model)
adds PrepareDescent and RetakeUpright. At 97 samples per transfer including
interpolated subframes, the reversing claw marker has 1.1189 cm of clearance
when sweeping laterally. The lowest sampled moving foot surface is 0.0486
cm above the plane. Replacing the left lift with a planted sweep must fail.
PineTransfer.review(mesh, actions) checks all four sequences on existing
UE assets if Core admits a separate import. Actual sequential placements
on the host's two signed bark triangles per footprint remain required.
