# First alert on a rotated rig

Small isolated correction for the original private [approach](BrushArrival.md)
on 4752d38f. Keep the existing route and the pre-jump alert duration.
The source has a neutral upper chain at Bound zero. An importer can
reorient bone frames while leaving bind geometry and all evaluated clip
positions identical. UE 5.9 ConcatenateRotation postmultiplies. A fixed
local Y axis can therefore tilt the head or one ear along the wrong axis.
Use the evaluated component rotation to express lateral in each joint's
own frame, then concatenate. The earlier neck tilt preserves that axis.

Run `python -B Tests/Wildlife/TestAlertTilt.py Local/Fauna/BrushWalk-147.glb`
with NumPy. On the pinned mesh, 37 pulse phases across the original bind
and five equivalent synthetic reorientations passed. A 90 degree roll of
just the left ear produced up to 10.84 mm of vertex disagreement before
correction. Reorienting the neck alone gave 19.35 mm. The largest combined
case was 37.51 mm. Unmodified axes had zero disagreement. Corrected maximum
was below .000001 mm. All four paw sections, haunches and the tail held.
Minimum sampled floor distance was 1.4225 mm. No actual reorientation of
the installed animal was observed or assumed.

Core can run the extended Genesis.Wilds.BrushArrivalClock on the next
admitted build. On the existing -WarrenApproach and -WarrenRig private
route compare the planted front view, both ears and first bound. Check the
lateral return still has no invented pause. No new switch or assets.
Unreal compilation, import, rendered motion and playable approval pending.
