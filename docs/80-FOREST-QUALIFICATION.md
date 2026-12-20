# 80 · Proving the forest improvement

[Light](77-RADIANCE-III.md) · [Canopy](78-LIVING-CANOPY.md) · [Handoffs](79-FOREST-INTEGRATION.md) · [Verdant tests](59-VERDANT-II-QUALIFICATION.md) · [Radiance tests](74-RADIANCE-QUALIFICATION.md)

## Compare the same walk

Record revision, executable, render path, world identity, camera pose and FOV, time, wind, ground wetness, light, exposure mode, quality, actual internal and output dimensions, HDR state and display. Use stable anonymized sample IDs. Preserve controls and compare the same locations both ways. Keep clean timing separate from captures.

Start with F10 → Explore Verdant Valleys → Wildwood on a build where that route exists. Follow the path, change perspective near the white trunks, then turn slightly left and look up through the spruce. The 168Walk references are visual anchors for the approach and turn. Camera transforms and route timing matter more than filenames. If archives rotate, reconstruct and label the comparison. Do not claim a matched seed or pose that could not be reproduced.

| Comparison | Trees | Light | Decision |
| --- | --- | --- | --- |
| Control | Accepted roster and geometry | Moderated response | Establish the baseline at both views |
| Geometry only | One corrected cohort or coverage repair | Same as control | Did the ceiling close without losing useful gaps? |
| Lighting only | Same as control | One conventional change | Did the haze clear while the beams remained? |
| Combined | Accepted candidate | Accepted candidate | Does the complete walk hold up? |

Run the [hardware arms](77-RADIANCE-III.md#hardware-ray-tracing-trial) against the chosen conventional control, one variable at a time. Keep hardware, exposure and resolution differences out of a geometry claim.

## Measure stand, sky and sight independently

- Before reviewing outcomes, select regular route intervals, independent off-route points, a natural gap and edge sites. Keep rejected, sparse and inaccessible locations with reasons. Preserve the same declared stand classes and sample weights. Include another seed before generalizing. Use V02 and V06–V09 where appropriate.
- Record stems per area, live and dead basal area at a declared measurement height, age and diameter mix, directional crown width, vertical depth, gap distribution and establishment failures. Compare first rejected rule against actual unoccupied sites.
- At standing height sample the upper hemisphere with equal solid angles or solid-angle-weighted directions. Use the same angular mask. Classify visible first hits as foliage, branch or trunk, terrain or rock, other objects, sky and unknown. Test actual masked materials and distance tiers. A circular envelope, shadow map or collision sweep alone cannot establish visible cover.
- Report crown closure as the weighted share of directions intercepted by foliage or branches. Report trunks, terrain, other obstructions, open sky and unknown separately with the same denominator. Keep leaf and branch masks visible in the evidence. If unknowns matter, give a lower and upper bound and separate ambiguous samples. A fixed upward photograph can supply a comparable image measure but label its limited field of view.
- Per class report sample count, median, spread, fraction within the [creative range](78-LIVING-CANOPY.md#creative-targets-and-five-deliveries), outliers and length of connected shelter. Include the widest open gaps and the most enclosed locations. A high mean can hide a bare route.
- At 0.45, 1.6 and 3 m over local ground, use guide 76's proposed 72 azimuths. Classify first obstruction in 0–5, 5–20, 20–60 and beyond 60 m. Report the middle band both over all directions and over those clear at 5 m. If none survive, mark the conditional value unavailable. Separate terrain, wood and leaves. Compare a step sideways, a disjoint route, the opposite direction and actual eye and camera height.
- Measure visibility toward the sun separately from overhead closure. Sample shadowed ground and real opening size, compare moving and still crowns and follow one shaft across an occluding branch. Dense pockets may restrict sight to 5–20 m. Preserve navigation, quiet open floors and purposeful vistas. Sweep the player and camera for hard obstructions and note where a landmark disappears and reappears.

## Visual checks

Capture first-person and third-person walks, straight up, forward at eye height, toward the sun, approximately 20° and 45° away, side-lit, facing away, across the interior, both sides of the forest edge and an elevated crown-connectivity check. Test shifting wind, a wet clearing, a mountain overlook under broken cloud, sunset at the bank and moonlight. Follow the same gap through camera motion and distance transitions. Exercise the [five deliveries](78-LIVING-CANOPY.md#creative-targets-and-five-deliveries) incrementally.

Inspect lit versus occluded air, shadow detail, distant branch contrast, pale hillside, sky color, highlight texture, natural skin, readable depth and particle visibility. Use matched fixed exposure for diagnosis and actual automatic exposure for acceptance. Preserve independently labeled SDR and native HDR results. An SDR screenshot cannot verify an OLED.

Review normal-speed motion before crops. Recheck the ordinary shot, actual field camera, high-resolution redraws, movie output and perspective transitions. Compare cloth, rope, thin grass, boughs, drifting particles, shifting shadow edges and fog after an abrupt stop. Record measured rendered cadence, motion trails and recovery time. A 60 Hz simulation, an instrumented backbuffer and a presented frame are different evidence.

## Performance and release

Use guides [14](14-PERFORMANCE.md), [26](26-PERFORMANCE-QUALIFICATION.md) and [74](74-RADIANCE-QUALIFICATION.md). Run an uncapped baseline and candidate in both orders, warmed and cold, stationary and moving. Measure real rendered fps, CPU game and render time, GPU passes, frame p50/p95/p99 and worst, stalls, RAM, VRAM, first-use shaders, generation, streaming, overdraw and wind. Separate VSM, volume, sky, Lumen, reflections, acceleration structure and denoising costs. The prior 1600 × 900 stationary editor comparison reported 14.09 to 14.75 ms median GPU with unverified primary size. It does not predict native walking performance.

Protect the existing 60 fps ordinary objective. Explore 90 and 120 rendered fps where feasible. Keep generated frames and diagnostic overhead separate. Test a lower tier that preserves visible crown coverage, then check a second local view when available. State missing tests. Independently repeat the ordinary route on a verified Windows package with normal defaults and confirm prior saves. Report exact launch steps, limitations and rollback. Only the owner can give owner acceptance.

### Return with the evidence

~~~text
Revision, package or editor, route and pose IDs, effective settings, first visible change
Changed variable and frozen controls, prior and candidate evidence, missing or rejected samples
Stand class, closure distribution, gap sizes, sun access, sight bands, movement and contact
Approach, left turn, reverse and off-route verdicts, image sequence IDs and visible tradeoffs
Clean cost, supported fallback, regressions, saves and peer scope
Integration owner, exact files, player instructions, rollback and next decision
~~~
