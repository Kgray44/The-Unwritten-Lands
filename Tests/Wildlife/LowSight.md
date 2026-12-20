# Seeing the explorer behind cover

Private source on 318462b4. No change to the survey, species list, save, pawn,
controller, camera or ownership of alarm decisions. No change to the number of
gameplay traces. The server takes the current capsule measurement once per
controlled pawn at each sensing update. Sight checks use navigation feet
plus 148 cm as before when standing and 68 + 35 cm for the current crouch.
This includes the candidate landing check for a fleeing rabbit. Local camera
motion, a pending crouch request and an unsuccessful attempt to stand have
no authority over this measurement.

[Epic describes crouch as a request](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/ACharacter/Crouch).
Checked ACharacter, APawn and CharacterMovement in the installed UE 5.9 source
and ExplorerPresence on this branch. Use actual bIsCrouched after movement,
including on a remote host. A quiet approach behind a mound could go
unnoticed. Simply crouching in a clear lane grants no concealment.
Footfalls, trout, proximity, quiet time at a den and occupied exits stay
independent of this change.

## Isolated checks

Run from the project root with the existing private evidence paths.

```
python -B Tests/Wildlife/LowSight.py Source/UnwrittenLands <WildwoodMixedCm.bin> <Den149G.log> <Den149H.log> <Live133B/WildwoodMixedPreviewBounds.csv>
```

Use the Canopy2e74 terrain with WildwoodMixed.csv alongside it. The shared
terrain triangles and the current 454 collision primitives support a
counterfactual comparison. The three archived visits yielded 648 matching
physical mask bits over 9 views with 18 targets repeated on four tiers.
These are collision results. Keep the 39 optical disagreements in the
separate silhouette test. The centred opening remained clear from the
17 cm rabbit eye to both postures for 87 sampled distances from 90 to 520 cm.
Never use this result to suppress escape or allow exit into the player.

On the first visit 12 stationary deer samples produced 2,304 eligible
terrain pairs of 2,592. Of those, 16 lost sight only at 103 cm, 20
were blocked at both heights. A single eye cannot establish a herd alarm.
For the herd at local (-87.949, 99.876) m use the three simultaneous
members on both G and H. The two sweeps are alternate bearings at
1 degree separation on concentric circles of 11 to 24 m. Assume a
one-second pause, full 22 m sight radius, no alarm. Apply each vertical
and planar cutoff before testing the union of all three sightlines.

| Bearings | No eligible member | Clear at both heights | Low blocked | Both blocked | Retained low-blocked candidates |
|---|---:|---:|---:|---:|---:|
| Even | 736 | 3987 | 63 | 74 | 8 |
| Odd | 735 | 3991 | 61 | 73 | 10 |

Retain only pairs with 50 cm free to the surveyed root and initial
disc edges at the feet, and 5 cm projected clearance past the initial
discs and conservative ForestPacking::BodyFits trunks on the best standing
ray. These exclusions are screening criteria. A disc is not a solid.
No live query, water, navigation, dynamic obstruction, foliage silhouette
or optical result follows from these samples. Neither sweep found a terrain
pair where only the standing ray was blocked.

## Core paired route, not run

Use fresh F10 Wildwood 204, digest 845b1ddb, mixed stand, normal residents,
same time and ground, with -WildTravel -WildsAudit -WildPosture in Development
Editor. Preserve the control without this commit. For each posture approach
on foot on a separate clean visit. Use the current C binding before reaching
the ridge. V changes perspective and B equips the field camera. Neither
should change the alarm target. Use these island-local metres as survey
points, subject to real support, water, body clearance and approach.
Do not force a destination, teleport an animal or substitute a herd.

| Ground XYZ in metres | Standing clearance | Lowered clearance | Minimum separation in perturbation test |
|---|---:|---:|---:|
| -86.277, 83.964, 49.070 | +11.01 cm | -11.21 cm | 5.28 cm |
| -84.801, 83.679, 48.885 | +12.00 cm | -9.83 cm | 3.95 cm |

Offsets use each combination of -5, 0, +5 cm per horizontal axis and 0
or 10 cm above the new terrain floor. Both controls rely on 2633566187
as the sole eligible deer, with companions 4277428831 and 3811590713 above
the vertical limit. Check WILDS_PATH for matching positions before
interpreting WILDS_SIGHT. The latter logs a site key and each original
query origin, including speculative rabbit landing probes. Compare aim_z
minus feet.z, actual hit, eligible herd and resulting alarm at equal speed
before habituation. Reject a route where a different member or sound
already triggered alarm. Repeat on clear ground and with another standing
player visible, then test a blocked uncrouch, return visit and a
controlled pawn swap. Repeat the 2712963596 shelter route with C held low
by toggle near the exit and verify the rabbit waits for a clear path.
Do not infer a drop in awareness from camera clipping or an animal leaving
the render budget. Watching.cpp adds portable assertions for the posture,
footfall, lane and water controls. Neither C++ nor native testing ran here.
