# Running from the fallen spruce back to the first grip

**Base Spire study only.** See [the actual Saddle variant](Saddle.md) for the native result.
Applies only to a separately permitted future 4065573845 at standing 101
876185976927, with 3303 fallen 451 9537249463941399647. The nearest of
the actual 38 squirrels lives over 106 m away. Do not transfer a resident.

## Core hook

Keep the existing PineCrossing six actions including the 128 ms DryCatch
(47d367c2). Append `PineHome.actions(bind,0)` for a separate close study
only. This supplies three rootless actions at 96 intervals on the same
43-joint rig. No import, user asset, shared file or registration is needed
for the source test. Keep the original six-clip trial separate.

At ForestReady end on the far landing keep the centre on the dry plane
at the signed 396.5, −82 cm station. BankTurn takes 520 ms. Rotate forward
and lateral around the **bed normal** by PineHome.angle(t) radians using
normalized phase. It turns −88.317549° and finishes at the return bearing.
Use the existing escape Step distances of 59, 59, 59 and 44.017854 cm
with Bound at 160 ms each and the host 8 cm lift. Use SpireCatch at
290 ms with the existing 14 cm rise and shortest quaternion interpolation
to the original 56 cm portal at 2.8864262120194435 rad. The origin is
6.4 cm under the body in the local dorsal direction. The external path
must still be accepted by the host. Trail is a read-only replay.

Only tier zero is proposed for a close review. Freeze the chosen grip
throughout contact. Other meshes have different surface corrections.
Tier two leaves a 4.019 mm space on the left front paw where the authored
wood is behind the physical carrier. Do not present that pad as loaded.
Switching detail during contact, proceeding to higher bark, abrupt
redirection and a descending return have not been cleared here.

## Check

Put Tools/Verdant/Arbor on PYTHONPATH. Use one idle CPU, with NumPy.
Run `python -B Tests/Wildlife/PineHomeCheck.py Live133B Fringe146C.log`
using the same signed inputs as PineWindfall. The test reads the original
Arbor Spire lower bole, including its flares. It checks the printed
carrier geometry and the decoded skin. It does not establish live LOD,
branch, actor or nearby foliage clearance, or continuous collision.

* The six old clips reproduce d21dd70e. The three new close clips
  in memory give 318388 bytes, SHA256
  ae1b30bcc9cf9aac6607cf83c22e1655ade39cdd1a8e1a9ff7effdffe63bd351.
* All 2,150 vertices match at the six boundaries through the last
  Bound and first SpireCatch within 0.001 mm. At least two pads
  support the pivot. Across 420 key and midpoint anchors the maximum
  drift is 0.120 mm versus 12.591 mm for rigid rotation. On 206 further
  anchors at independent phases it is 0.169 mm versus 11.626 mm.
* The old Catch has 126, 125, 71 and 116 intersecting triangle pairs
  at the first grip. The fitted motion has zero in 289 sampled poses
  per tier. At the final close pose the closest surface under each pad
  is 0.58–0.80 mm away. The lowest sampled cylinder margin is 1.274 mm
  on the close tier and 0.451 mm over all four. Tail margin is at least
  77.55 mm. Validate the compressed skin in engine before promotion.

## Basis

[Red squirrel forelimb kinematics](https://pubmed.ncbi.nlm.nih.gov/21658923/)
motivate the slight forepaw lag. The particular diagonal steps, timing
and tail angles are authored hypotheses. [The Flame in the Flood GDC talk](https://www.gdcvault.com/play/1023209/Animating-Quadruped-Characters-in-The)
identifies foot slide across quadruped state blends. Hence the planted
pad and full-body join controls. [Epic's UE5 pose warping guide](https://dev.epicgames.com/documentation/unreal-engine/pose-warping-in-unreal-engine)
separates facing from stride and slope adjustments. Here the external
host controls travel and each foot has an explicit support frame. Do
not infer authority from an animation graph or observed camera distance.
