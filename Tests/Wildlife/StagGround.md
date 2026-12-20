# Coastal hoof contact on Wildwood slopes

Optional editor candidate for Core after the Coastal146 source and
reduced mesh checks. No new binary or runtime activation. The existing
body follows the slope between two longitudinal and two lateral probes.
At two recorded stops one forefoot falls on another terrain triangle.
A change in body roll alone left the first signed error at −5.262 cm.

[Two Bone IK in UE 5.9](https://dev.epicgames.com/documentation/en-us/unreal-engine/animation-blueprint-two-bone-ik-in-unreal-engine)
provides the joint target and effector model. This manually posed stag
does not run an animation graph. Use the upper limb and the rigid lower
limb plus hock as two links, preserve the knee's side of the bend, and
counter-rotate the foot to keep its incoming orientation. The target is
a vertical displacement of one pinned sole point. No bone translations,
stretch, torso shifts or effects on authority. At most four additional
floor reads on one preview leader. The adjustment fades with travel
effort. Full travel uses the original animation.

Run `python -B Tests/Wildlife/StagGround.py Local/Fauna/CoastalStag-146.glb WildwoodMixedCm.bin Fringe146C.log`
with the archived Live133B terrain and the original 989 Wildwood leader
samples. StagSoles.py maps the source vertices. Rest, Browse and Watch
do not animate their leg chains. Infer initial heading from the signed
glade centre, then use each previous displacement as the settled heading.
This applies the candidate body to recorded paths. The original editor
capture showed the ordinary deer.

| Independent rest witnesses | Lowest before | Lowest fitted | Largest rotation | Highest after |
|---|---:|---:|---:|---:|
| 13 recorded stops, 52 hooves | −5.261 cm | 0.050 cm | 17.04° | 0.696 cm |
| Five alternate headings at each stop, 260 hooves | −5.810 cm | 0.050 cm | 18.03° | 1.019 cm |

These are individual weighted points. A positive height may still be a
floating hoof. The correction only lifts low contacts. All tested link
lengths and horizontal target positions matched within 0.000001 cm in
the uncompressed arithmetic. Singular bends, stretch and an extreme
turn were refused. Compressed animation, side-slip when moving, reduced
skin, ground under the whole hoof, shadows and cost remain open.

Follow CoastalWalk.md with the approved private preview, WildsAudit and
WildTravel. Record a control without the switch. Add `-WildHoofBed` to
the separate candidate. Observe the same glade from below the knees,
then approach and back away. Compare the forefoot on the high side in
the pause and first steps. Run `python -B Tests/Wildlife/StagGround.py --log LOG`.
The reader requires the existing photo and journey plus four measurements
for each non-cruise leader pose, a challenged quiet contact and no failed
fits. A walk that avoids the slope is insufficient. The solver rejects a
wrong rig, changed toe positions, singular chain, greater than 32 degree
turn, shifted hoof orientation or horizontal error. If any check fails the
unmodified animation remains in place. No ordinary release switch.
