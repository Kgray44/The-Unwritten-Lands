# Feeding marks beside the three Wildwood shelters

Private editor delta against 651f1cdf. Use the registered physical V10
bodies and latest approved installation. Do not layer the older sign
renderer over this one. No assets, ordinary presentation, network,
animal paths, land, cover, saves or vegetation are changed.

A registered rabbit's **feeding point** retains the marks when that
animal goes under cover. Each admitted site has its own four shallow
soil impressions with toes and seven clipped stems. These represent a
frequently used patch. They do not reconstruct earlier individual hops.
The bed uses nine current dry terrain and static collision checks. Only
one new patch may be attempted per frame, at most four attempts per
near encounter, within 16 m. Release beyond 18 m or after loss of the
generation. The material and procedural surface are shared with Wilds.
Visibility never enters population or behavior decisions.

Use the existing private 24 Hz Wildwood Interrupt route with
`-WarrenSigns -WarrenCover -WildTravel -WildsAudit` in addition to the
physical flags. Inspect the first-person downward photographs on both
visits before and after returning via the actual menu. The camera check
requires the deployed section, generation, material and placement, four
paw centres and seven stem bases in their deterministic positions and at
least three pads and three stems in the viewport with unobstructed
Visibility rays. It checks projection using the local player's real
viewport, following [Epic's world-to-screen API](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/Kismet/UGameplayStatics/ProjectWorldToScreen?application_version=5.5).
A projection or a registered section alone cannot establish pixels.
Check the relative heel and toe sizes, grass occlusion, soil contrast,
z-fighting and footprint legibility in the real images. A missing section
must stop the signs route. Preserve the physical-only run without these
flags as a control.

Run the current ShelterWalk reader from 947c6229 on that same log, then
`python -B Tests/Wildlife/FeedingMarks.py LOG 2712963596`. The reader
requires that the actual projected mesh match the signed submission on
each visit. It allows a different component ID on the next visit. Use
the ordinary ShelterRestore checks separately for the full process
restart. InstalledWalk and its extra face check are distinct.

Offline `python -B Tests/Wildlife/TestFeedingMarks.py PATH/Offers.csv PATH/WildwoodMixedCm.bin`
reconstructed the recorded surfaces for keys 2712963596, 1941026589 and
1394687182. Nine contact stations per site, 364 vertices for prints and
28 stem end points per patch fit the recorded ground. The 14 cambered
stem middle vertices still require native inspection. The synthetic eye
record passed and 15 invalid variations were rejected. No UE run here.
