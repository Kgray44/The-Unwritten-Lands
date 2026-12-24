# Sparrow: body-fitted upper-leg straps (presentation only)

Base 4f3f8f89; isolated source refinement, not the pinned native flight retry.

## Actual visual evidence

Reviewed all 31 job312 KestrelMotion-000 through -030 frames as a contact sheet, with representative frames 000/006/010/014/020/030 inspected at full resolution from the successful direct player bank probe and the earlier native Build271 wearable walk/crouch captures. The wooden mount, articulated support stays and banked wing/pilot orientation remained connected. However, the thigh webbing visibly dangled away from the upper legs (particularly frames 000 and 006, and loop ends clearly below the packed equipment in the wearable walk). The existing fitted guide path spans approximately 43 cm front-to-back at the thigh and merely transforms those points around the relevant bone when animated. It cannot eliminate a loose rest-pose loop.

## Focused repair

- Compute the worn upper-thigh contact ring from actual evaluated hip and knee sockets, with forward/outer directions from the thigh bone delta. The ring station is 29% down each thigh length, with bounded length-scaled elliptical cloth/padding radii.
- Hardware board anchors remain exact; the strap return path wraps the actual upper-thigh plane and the curve is reprojected onto the elliptical envelope rather than crossing the interior. The transported surface frame does not flip through the ring.
- Reduce conspicuous shoulder-front stand-off by up to 4 cm at two contact guides using actual live upper-arm/chest span as a clothed torso envelope estimate. Keep the previously-tested shoulder return path and board anchors unchanged.
- Seat shoulder and leg buckles on the exterior of their moving strap frame rather than using an actor-axis box that can appear to pivot away from the leather.
- Preserve existing wing geometry, direct flight controls, aerodynamic forces, continuous supports/folding and 60 Hz presentation cadence. Unavailable/invalid bone fit falls back to the prior guide path; no claim to measured per-vertex body-surface dimensions.

Five strict MSVC focused suites passed: HarnessFit, MechanicalWing (101 posed meshes), WingClearance, PilotCarrier and PresentationCadence. New portable test covers 108 synthetic standing/walking/crouching/banked body transformations spanning thigh rotation, fixed board anchors, exact ellipse projection and no strap frame flip, exterior buckles, unchanged procedural mesh topology, and 60 Hz cadence. Native wearable/crouch and flight bank snapshots on this exact new revision are still required to judge body/clothing clipping, visible leg loop tension and motion quality. Do not confuse mathematically conformed test geometry with actual rendered clothing fit.

## Atmospheric cues

Existing FlightReadout supplies modeled local air, thermal identity/contribution, smoothed climb and energy vario, and truthful stall status. Zephyr's natural particle cue was previously rendered and matched in job289: 3 matched natural slots, warm/cold particle displacement +0.2703 m, warm thermal +0.348 m/s, four real captures at both full and low particle budgets; human visibility review remains separate. No redundant atmospheric HUD or visual particle system added in this refinement.
