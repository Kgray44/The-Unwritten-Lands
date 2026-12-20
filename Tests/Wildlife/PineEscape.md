# Curved-grip and escape animation trial

Source study with the original pine squirrel skin. The two- and four-clip
exports remain separate. No native import, contact admission or gameplay
activation. Run `python -B Tests/Wildlife/PineEscapeCheck.py` and optionally
append the Fringe146C log path to verify the recorded geometry.

PineEscape.study(PineEscape.art['build']()) returns a separate in-memory
glTF. For an admitted future trial review already loaded UE 5.9 clips with
PineEscapeCheck.review(mesh,actions). Place the neutral origin 6.4 cm below
the existing body centre in the animal's local frame. Never apply clip
root motion. Each clip is normalized to one second and keyed at 96 Hz.
Use the current host phase, including any stationary intervals at endpoints.

1. BarkDown faces down the shaft before movement. Each released diagonal
   pair reaches and settles while the other pair holds. Two-link rotations
   solve the marked wrists and hocks with a fixed anatomical bend direction.
   Rear claws point upwards. Transfer 16 cm down after the initial hold.
2. Drop unloads feet and folds the rear pads forward after release.
   Match the recorded 0.290 s drop and 14 cm lift. The head and brush
   counterbalance the transition to open ground.
3. Bound collects fingers and extends on landing. Use twice for the
   two observed 0.160 s legs with 8 cm lift. Preserve host endpoint rests.
4. Catch settles on the opposite face in 0.290 s with 14 cm lift.
   BarkUp uses the opposite climbing direction. The contact pair and
   travel profile repeat with forward hind pads. No change to habitat,
   sensor or escape decisions.

The replay checks the measured endpoint positions and durations from
3364502891 at 40.542 to 42.167. It reconstructs the nominal 16 cm
shared lower bole from WildBark.h and an aligned departure/arrival.
It uses the observed drop and catch height differences and local level
ground for the two bounds. It lacks per-paw transform logs, the exact
heading at release, tree instance scales, actual terrain and rendered
bark surfaces. The approach and return climbs are synthetic 16 cm
courses. Load here means opposing contact support, not solved forces.
The clips cannot replace arbitrary host routes or steer the animal.

The offline reader checks all 97 keys per action for reach, contact drift
in shaft coordinates and opposing support during climbs. At 25 frames per
action it checks the 2,150 skinned vertices against the local cylinder and
floor. It also compares every joint at all five clip joins. No swept face,
self-collision, leg compression under load, LOD, full-tree, visual or
timing pass is implied. Require comparisons to the actual installed wood,
feet, turn, drop and landing on the live return before use.
