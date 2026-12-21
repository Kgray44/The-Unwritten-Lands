# 97 · Kestrel in the workshop and on the towline

[Charter](95-KESTREL.md) · [Flight model](96-KESTREL-FLIGHT.md) · **Workshop and tow** · [Integration](98-KESTREL-INTEGRATION.md) · [First Flight](99-KESTREL-01-FIRST-FLIGHT.md) · [Field tests](100-KESTREL-QUALIFICATION.md) · [Launch prompts](101-KESTREL-LAUNCH.md)

**Design for K01, K05 and K06.** Build the stock glider from a description that a future bench can change. [Ingenuity](45-PHYSICAL-ENGINEERING.md) owns physical assembly, [shared line mechanics](63-TETHER-ROPE.md) own tension and work, and [Tether](65-TETHER-INTEGRATION.md) owns the grapple. Flight consumes their accepted results.

## The first wing has a history

K01 can begin with one editable stock assembly. Record a stable rig identity, schema and revision, a part list with IDs and local frames, attachment relationships, mass properties, aerodynamic profile references and folded, opening and open envelopes. Derive a compact flight description when the assembly changes. Pin it for the flight. Save the inputs and validate a rebuild on load. Keep the bench, the pack and the equipped state as locations of one object.

K01 needs no finished workshop UI. Exercise a second configuration in an isolated fixture before claiming the data path works. A designer should be able to change a supported part input and predict a measured effect without editing movement code. Mark unsupported degrees of freedom explicitly.

| Physical change | Derived input | What to compare |
| --- | --- | --- |
| Wider spar pair and compatible sail | Span, projected area, aspect ratio, inertia and tip sweep | Glide, roll response and whether the new wing clears the same gap |
| Cloth cut, profile and tension | Lift and drag curves, stall onset and slack | Straight glide and sound at the first sign of separation |
| Bracing, hinge and latch | Mass, stiffness, allowable load, opening time and clearance | Height used in opening and response to a fast dive |
| Harness position or cargo | Total mass, center of mass and offset from the hang point | Trim and required speed at the same lift demand |
| Tail or control linkage | Restoring moment, travel and control authority where supported | Return to trim and turning response under the same input |

Sum mass and mass-weighted positions in one rig frame. Derive wing loading from weight divided by reference area. For a near-level comparison at fixed density and maximum lift coefficient, the speed required to support weight varies with the square root of wing loading. A 21 percent increase in mass therefore suggests about 10 percent more speed with the same wing. This alone does not imply a worse best lift-to-drag ratio. Model trim and structural effects separately.

## K05 · Make a prediction at the bench

1. Set the folded rig on a real support. Pick up a spar, rotate it, try a free fit and then try optional snap. Highlight compatible joints and show why the near miss binds. Keep actual offsets after placement.
2. Try a longer spar with the original cloth. Show the uncovered span or tension conflict, block invalid deployment and allow cancel without losing parts. Fit matching cloth and bracing. Never silently stretch the original sail to fit.
3. On a field sketch, compare old and new folded clearance, loading, expected trim and uncertainty. Let the player make a prediction before seeing a flight result. Keep units available and color secondary to shape and language.
4. Carry the same serialized rig back to the same lip. Fly the same approach in matched weather and compare distance, sink, turn response and opening loss. Save, reload, reinstall the original set and repeat. Record any tradeoff the sketch failed to predict.

**Three possible workshop sketches.** Sparrow folds small for tight clearings. Albatross explores span and reach at the cost of tip clearance. Peregrine explores reinforcement and speed at the cost of mass. Each uses the same solver. Names confer no bonuses. Keep them as hypotheses until side-by-side runs justify them.

## K06 · Two ways onto the wind

### Leave the cliff line

Begin with a proven grapple and an open fall path. Release under load. Movement preserves the actual tangential and vertical velocity at that instant. Retire the old attachment generation, check the unfolding volume and deploy on fresh intent. An occupied hand, hooked line or cliff inside the sweep can delay or prevent opening. Rejection keeps the real fall and the line's actual state. A stale release cannot detach a later tow.

Compare the same release with the wing stowed and opening. Before aerodynamic load develops the velocity histories should agree within integration tolerance. Return to the grapple only after the wing clears and a new aim is valid. Never let two systems each claim the same launch impulse.

### Launch from the meadow

The ambitious case starts at a mill wheel. Water drives a shaft, a clutch engages a gearbox, the drum winds line, a rated ground support takes the reaction and the pilot runs into moving air. The pilot can release before the meadow ends. Once clear, the flight is entirely theirs.

- Use an explicit tow fitting and a distinct tow mode. Ground roll still requires footing and clearance. Allow rigging under tow only on a validated, consented path. A casual grounded deploy remains unavailable.
- The drive supplies shaft torque and speed. At a fixed effective drum radius r, line speed follows **rω** without slip. At steady ideal drive, available pull is bounded by **τ/r**. Include inertia, gearing, losses, brake, slip and available line in the shared system. A stopped drum can hold tension while doing zero line work.
- For a synthetic steady case, 30 N·m at 4 rad/s on a 0.10 m drum gives 120 W, 0.40 m/s and 300 N ideally. A 0.20 m drum at the same shaft conditions gives 0.80 m/s and 150 N. This is a work check only. The speed may be entirely inadequate for takeoff.
- Apply the shared constraint at the accepted attachment and its reaction at the other end. Slack cannot push. Account for shaft input, stored energy, work at moving ends, slip and dissipation once. Wing lift comes from relative airspeed. The winch never commands altitude.
- Require fresh agreement from operator and pilot for each assisted launch. Show identity, line and readiness to both. Either can abort immediately. Loss of permission, disconnect, jam, break or blocked path removes drive safely and resolves line state once. Preserve pilot motion and provide independent release. Rejoining cannot restart the pull.

**Proof of a useful machine.** Show an underpowered attempt that remains on the grass. Change a real ratio, source or drum, show the revised work and demonstrate a sustained climb and clean release if the available power permits. Repeat with power removed and no stored energy. A success animation in that last case is a defect.
