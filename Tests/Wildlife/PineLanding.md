# The first landing on the fallen spruce

Original skin and clips, isolated source PASS. No assets saved, live
resident added, grant, native run, cooked game or performance result.

This study applies only to standing 101 parent 876185976927 beside 451
SpruceLog 9537249463941399647. It uses the same ground and log frame as
PineWindfall. No transfer from the existing 38 residents is possible.
The storm log, the rabbit refuges and a supported hollow have different
identities and rights.

## Motion

WindfallLeap covers a 74 by 80.5 cm diagonal to the 322.5 cm station.
It rotates into the log's running direction before impact and extends
the tail to balance in the air. WindfallBrace plants the forefeet,
flexes the arms and shoulders, collects the hind legs, then settles.
Both are one-second normalized clips with no root translation. A separate
offline transform places the 6.4 cm pivot in the tilted support frame.
The nominal leap lasts 0.338 s under 9.81 m/s² and the brace lasts 0.18 s.
Forward momentum at touchdown is still idealized. An actual load response
and interrupted departure require further work.

[Hunt and colleagues](https://pubmed.ncbi.nlm.nih.gov/40013580/) measured
forelimb energy management on a narrow branch. This motivates a distinct
front contact and braking interval. The timing, grip width and flexion
here are authored choices for the original rig on a broad log.
[Unreal Two Bone IK](https://dev.epicgames.com/documentation/en-us/unreal-engine/animation-blueprint-two-bone-ik-in-unreal-engine)
is a possible later contact correction. The source solves each chain with
a fixed bend direction, preserving limb lengths. There is no runtime IK.
Never use the current display LOD to change the landing or world position.

## Repeat

Take the original study scripts through c025a4c2 and PineWindfall.py
from e461e3c6 alongside these three files. No package import required.
Use NumPy, one idle CPU, assertions enabled and Python bytecode disabled.
ARBOR is Tools/Verdant/Arbor at d0e03186, BODIES_H is the unmodified
Relics d691ed3f header. The remaining arguments are the Live133B folder
and the real Fringe146C log used by PineWindfall.

```
python -B Tests/Wildlife/PineLandingCheck.py ARBOR BODIES_H LIVE133B FRINGE146C_LOG
```

This decodes the in-memory glTF skin, indices, joint rotations, weights
and inverse binds. It checks 194 keys and 192 shortest-arc midpoints.
All 4,128 animal triangles are tested against the four relevant A33 bole
tiers including pegs, forks and shelves. The plate and chamber at the
other end of the log are outside this test. Local dimensions are in cm.

| Measured quantity | Result |
| --- | --- |
| Bones, weighted vertices | 43, 2,150 |
| Anchor checks, maximum sampled drift | 606, 0.010 mm |
| Simple 19-capsule lower bound, complete skin | 5.50 mm |
| Tail lower bound, capped search | 50 mm |
| Minimum length and side margins after touchdown | 84.99 mm and 66.34 mm |
| Joint reach slack | 17.13 mm |
| Mean final vertical gap, common to individual offsets | 4.658 to 1.970 mm |
| Maximum final vertical gap, common to individual offsets | 6.452 to 4.402 mm |

A single fixed set of four contact offsets improves all 16 paw and
tier combinations. Gap is the nearest pad or digit vertex above the
highest local wood, not the distance of the whole paw to one fitted
plane. The remaining maximum is on the right forepaw at tier 3.
No sampled triangle intersection. Lowering the body 7.5 mm vetoes every
tier. The contact reader also rejects an injected 0.5 mm forefoot shift.
The sampled result cannot certify motion between probes, compressed
weights, brush contacts on nearby plants, movement around players or
body registration.

## Private Unreal seam for Core

After admission only, PineLandingImport.export() uses the existing
exclusive local shelf. The source is 268,804 bytes with SHA256
8e7aeca264d96c13e34cc1d47200cf9fbbdc3e1f4dac240ee728aff79807374b.
Run PineLandingImport.trial() in the existing private -OriginalStudy147
UE 5.9 review. It requires an empty PineLanding147 staging destination.
Check both source and compressed pose receipts, 194 keys and ten
additional cuts, 330 plant checks and a continuous join. Require separate
installed triangles and contact review at all four levels on the verified
generation with V6 and the PineWindfall diagnostic. No application to a
live animal until a new resident, return and interruption are authorized.
