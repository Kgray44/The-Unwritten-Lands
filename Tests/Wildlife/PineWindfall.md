# Pine squirrel and the signed Wildwood windfall

**Unreal Development Editor PASS for both routes on two visits.**
Pine156A used -PineSpring and -PineWindfall. The same 3303 mesh,
standing neighbour and all homes returned at generations 2 and 4.
This checks the body path without assigning a squirrel. The 38 actual
squirrels from Fringe146C stay in place. The nearest is 106.53 m from this
standing parent. A squirrel cannot travel here from any of those homes
within the existing 9.10 m limit. No resident is moved or added.

## Reproduce without Unreal

Use Python with assertions enabled. Pass the unedited Live133B folder
containing WildwoodMixed.csv, WildwoodMixedCm.bin and Wildwood-LiveClaims.txt,
then the original Fringe146C.log and Relics d691ed3f Bodies.h.

```
python -B Tests/Wildlife/PineWindfall.py LIVE133B FRINGE146C_LOG BODIES_H
```

The fixture pins inputs by digest and isolates the 91-group Wildwood visit.
It reconstructs the fitted frame from the seven lip discs, signed 4 m
triangles and 451 offset. Parent 876185976927 is a standing 101. Fallen
9537249463941399647 is a distinct 451. The ordinary key formula would
give site 4065573845 and member 2624965040 if a new resident were granted.
The 102 next to the storm log and all 454 dens remain separate.

The candidate's low grip at -2.993027 radians gives a reversible dry path
through (-184.518819,118.414989) to (-185.271336,119.550542) m. All six
covering discs retain at least 291 mm against 477 claims and nearby recorded
solid roots. The V6 target is at local (322.5,-1.5) cm over the upper bark.
Use the measured surface. The embedded keel and the centre of a collision
capsule are unsuitable for claw contact.

One nominal and nine alternate launches use the same 14 cm midpoint lift
and both signs of approach at five catch stations. Fore and hind offsets
stay on the four-tier V6 rails. Maximum sampled ground residual is 0.074 mm.
All ten lanes are checked in both directions. Turning swaps the front and
rear supports, so the return flight and the steps back to the tree use
their own fitted heights. The live diagnostic requires 86 sweeps per lane.

The existing eased chord envelope gives a 15.23 mm lower bound to the
19 simple bole, keel and peg capsules. Constant horizontal speed under
gravity gives 18.63 mm. Both bounds include curve-to-chord error for a
50 mm body sphere. Their difference includes more conservative curvature
padding for eased travel. It does not establish a smoother animation.
An obstructed lane, a log intercept, a 72 mm sphere and the occupied root
end all fail. No full skin, tail, installed clearance, entitlement, weather,
leg force or runtime cost is inferred.

[Hunt and colleagues](https://pubmed.ncbi.nlm.nih.gov/40013580/) measured
forelimb loading and foot torque in squirrels landing on a narrow branch.
Check front contact separately before accepting a hind plant on the broader
bole. The species and surface differ. The study supplies no dimensions
or timing for this asset. The diagnostic uses the existing Unreal
[object queries](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/Engine/UWorld/SweepTestByObjectType?application_version=5.5)
and V6 mesh inspection together. A clean sphere alone cannot certify paws.

## Optional disposable editor test for Core

Use the full private Wildwood post-plant trial with ForestVersion 2,
3303 and its installed derivatives. FTrial::Publish calls InspectWindfall
after the warren confirmation, installation and terrain check. It checks
the original generation, world, host and terrain again on return.

Add -PineWindfall -WildsAudit to the [two-visit Interrupt trial](InstalledWalk.md).
Use the original 3303 with no root bark option.

    python -B Tests/Wildlife/InstalledWalk.py LOG --revision 3303 --pine

Require one
WILDS_WINDFALL pass=1 diagnostic=1 per confirmed visit, four tiers, the
same IDs and all 38 original climbers. The diagnostic result never grants
occupancy or vetoes a rabbit grant. Repeat after withdrawal and rebuild.
A revoked ticket must fail at frame. A vetoed 3303, absent dependency,
changed root or blocked approach must never report a pass. An occupied
first stride should fail at floor or approach. Retain pre-existing body
withdrawal before teardown. No checks run on the ordinary route.

Even a native pass only nominates a location for a **fresh**, separately
authorized co-admission, after all existing residents. The installed
host, same-generation growth rights and actual trunk surface must remain
valid. Require an interruptible four-paw animation and a living return
route with player probes before occupancy. Never use a nearest-tree
substitute, assign a recorded squirrel a new origin, mask a collision
carrier in motion, or silently change an existing save.
